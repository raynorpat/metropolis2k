#include "tools/HeadlessNumericProfile.h"
#include <type_traits>
#include <utility>
namespace sc2k::tools {
namespace {
using namespace sim;
SimulationInputs BuildInputs(RandomState random,std::vector<MarkerSpriteMetrics> metrics){
    SimulationInputs inputs(random,StatisticsScratch::Storage{});
    inputs.phase0=Phase0Inputs{};inputs.phase0->annual={0,"USA"};
    inputs.growth=GrowthInputs{};inputs.phase22=Phase22Runtime{};inputs.phase22->terminal.cityActive=1;
    inputs.phase23=Phase23Inputs{};inputs.phase23->metrics=std::move(metrics);
    inputs.phase24=EventSelectionRuntime{};return inputs;
}
SimulationEnvironment BuildEnvironment(std::optional<std::uint8_t> root){
    SimulationEnvironment env{1,AdvisoryInputs{NoticeInsertionInputs{OriginalNoticePriorities(),0,0},OriginalNoticeDecayRates()}};
    Phase0RemovalInput receiver{};receiver.receiverToken=1;receiver.environment.activeViewToken=1;
    env.phase0=Phase0Environment{};env.phase0->minimized=false;env.phase0->annualView=AnnualMicroView{1,false};env.phase0->removal=receiver;
    env.growth=GrowthEnvironment{};env.growth->receiver=RemovalReceiver{1,false};env.growth->removalReceivers.push_back(receiver);env.growth->transportRootCost=root;
    env.phase23=Phase23Environment{};return env;
}
// Decimal field map: no native memory serialization. RLE is computed from the
// actual array, so a changed cell changes the record rather than a fixed label.
class Configuration {
public:
    std::map<std::string,std::string> values;
    template<class T> void Number(const std::string& k,T value){static_assert(std::is_integral_v<T>);values.emplace(k,std::to_string(value));}
    template<class T> void Array(const std::string& k,const T& array){
        Number(k+".count",array.size());std::string encoded;
        for(std::size_t i=0;i<array.size();){std::size_t end=i+1;while(end<array.size()&&array[end]==array[i])++end;
            if(!encoded.empty())encoded+=",";encoded+=std::to_string(end-i)+"*"+std::to_string(array[i]);i=end;}
        values.emplace(k+".rle",std::move(encoded));
    }
    template<class T,class F> void Optional(const std::string& k,const std::optional<T>& value,F visit){Number(k+".present",bool(value));if(value)visit(*value);}
#define FIELD(member) Number(k+"." #member,v.member)
    void Rectangle(const std::string& k,const MarkerRectangle& v){FIELD(left);FIELD(top);FIELD(right);FIELD(bottom);}
    void RedrawRuntime(const std::string& k,const DirtyRedrawRuntime& v){
        Rectangle(k+".dirty",v.dirty);Rectangle(k+".traversalClip",v.traversalClip);Rectangle(k+".rasterClip",v.rasterClip);
        FIELD(shadowMode);FIELD(redrawWord);Array(k+".diagonalBounds",v.diagonalBounds);FIELD(bufferBound);
    }
    void SpriteView(const std::string& k,const EntitySpriteEnvironment& v){
        Number(k+".view.zoom",v.view.zoom);Number(k+".view.originX",v.view.originX);Number(k+".view.originY",v.view.originY);
        FIELD(underground);FIELD(trainDrawEnabled);FIELD(animationPhase);
    }
    void Tile(const std::string& k,const TileDirtyEnvironment& v){
        Number(k+".view.zoom",v.view.zoom);Number(k+".view.originX",v.view.originX);Number(k+".view.originY",v.view.originY);
        Rectangle(k+".view.clip",v.view.clip);Number(k+".view.automaticInvalidate",v.view.automaticInvalidate);Number(k+".view.dirtyAliasesClip",v.view.dirtyAliasesClip);
        FIELD(underground);FIELD(labelsEnabled);FIELD(rotation);
    }
    void View(const std::string& k,const ViewRenderInputs& v){
        FIELD(hasBackingStore);FIELD(hasBitmap);FIELD(initializeSucceeded);FIELD(iconic);FIELD(statisticsEnabled);FIELD(statisticsMode);FIELD(underground);FIELD(zoom);
    }
    void RedrawEnvironment(const std::string& k,const DirtyRedrawEnvironment& v){
        View(k+".view",v.view);Rectangle(k+".viewClip",v.viewClip);Rectangle(k+".client",v.client);FIELD(mainReceiver);SpriteView(k+".activeView",v.activeView);FIELD(labelsEnabled);
    }
    void Receiver(const std::string& k,const RemovalReceiver& v){FIELD(receiverToken);FIELD(mainReceiver);}
    void Removal(const std::string& k,const Phase0RemovalInput& v){
        FIELD(receiverToken);FIELD(receiverZoom);FIELD(mainReceiver);Number(k+".environment.activeViewToken",v.environment.activeViewToken);
        Tile(k+".environment.tile",v.environment.tile);RedrawEnvironment(k+".environment.redraw",v.environment.redraw);
    }
    void Receivers(const std::string& k,const std::vector<Phase0RemovalInput>& rows){Number(k+".count",rows.size());for(std::size_t i=0;i<rows.size();++i)Removal(k+"."+std::to_string(i),rows[i]);}
    void Vehicles(const std::string& k,const EntityCreationRuntime& v){FIELD(airplanes);FIELD(helicopters);FIELD(ships);FIELD(native004D1864);FIELD(helicopterTimer);FIELD(shipX);FIELD(shipY);FIELD(ferries);FIELD(trains);}
    void Goals(const std::string& k,const ScenarioGoals& v){
        FIELD(minimumPopulation);Array(k+".minimumAccountAmounts",v.minimumAccountAmounts);FIELD(minimumBalance);FIELD(minimumLandValue);
        FIELD(minimumSupportB);FIELD(minimumSupportA);Array(k+".maximumStatistics",v.maximumStatistics);Array(k+".buildingIds",v.buildingIds);Array(k+".minimumBuildingCounts",v.minimumBuildingCounts);
    }
    void Terminal(const std::string& k,const TerminalRuntime& v){FIELD(scenarioActive);FIELD(cityActive);FIELD(requestedAppState);FIELD(pendingAppChange);FIELD(modal);}
    void InputOwners(const SimulationInputs& input){
        Number("inputs.random.game",input.random.game);Number("inputs.random.crt",input.random.crt);Number("inputs.random.feedback",input.random.feedback);Array("inputs.scratch",input.scratch);
        Optional("inputs.phase0",input.phase0,[&](const auto& v){Number("inputs.phase0.annual.native004D1794",v.annual.native004D1794);values.emplace("inputs.phase0.annual.locale",v.annual.locale);RedrawRuntime("inputs.phase0.redraw",v.redraw);});
        Optional("inputs.growth",input.growth,[&](const auto& v){Vehicles("inputs.growth.vehicles",v.vehicles);RedrawRuntime("inputs.growth.redraw",v.redraw);});
        Optional("inputs.phase22",input.phase22,[&](const auto& v){Number("inputs.phase22.scenario.countdown",v.scenario.countdown);Goals("inputs.phase22.scenario.goals",v.scenario.goals);Terminal("inputs.phase22.terminal",v.terminal);});
        Optional("inputs.phase23",input.phase23,[&](const auto& v){Number("inputs.phase23.runtime.shadowMode",v.runtime.shadowMode);Rectangle("inputs.phase23.runtime.dirty",v.runtime.dirty);
            Number("inputs.phase23.metrics.count",v.metrics.size());std::string encoded;for(const auto& metric:v.metrics){if(!encoded.empty())encoded+=",";encoded+=std::to_string(metric.present)+":"+std::to_string(metric.height)+":"+std::to_string(metric.width);}values.emplace("inputs.phase23.metrics",std::move(encoded));});
        Optional("inputs.phase24",input.phase24,[&](const auto& v){Number("inputs.phase24.x",v.x);Number("inputs.phase24.y",v.y);});
    }
    void EnvironmentOwners(const SimulationEnvironment& env){
        Number("environment.playbackState",env.playbackState);Number("environment.notices.resourcesUnavailable",env.notices.insertion.resourcesUnavailable);Number("environment.notices.suppressed",env.notices.insertion.suppressed);
        Optional("environment.notices.priorities",env.notices.insertion.priorities,[&](const auto& v){Array("environment.notices.priorities.values",v);});
        Optional("environment.notices.decay",env.notices.decayRates,[&](const auto& v){Array("environment.notices.decay.values",v);});
        Optional("environment.phase0",env.phase0,[&](const auto& v){
            Optional("environment.phase0.minimized",v.minimized,[&](bool b){Number("environment.phase0.minimized.value",b);});
            Optional("environment.phase0.annualView",v.annualView,[&](const auto& r){Receiver("environment.phase0.annualView",r);});
            Optional("environment.phase0.removal",v.removal,[&](const auto& r){Removal("environment.phase0.removal",r);});Receivers("environment.phase0.additionalReceivers",v.removalReceivers);
        });
        Optional("environment.growth",env.growth,[&](const auto& v){
            Optional("environment.growth.receiver",v.receiver,[&](const auto& r){Receiver("environment.growth.receiver",r);});Tile("environment.growth.tile",v.tile);
            Number("environment.growth.transportScratch.count",v.transportScratch.size());for(std::size_t i=0;i<v.transportScratch.size();++i){const auto& cell=v.transportScratch[i];const auto k="environment.growth.transportScratch."+std::to_string(i);Number(k+".x",cell.x);Number(k+".y",cell.y);Number(k+".cost",cell.cost);}
            Receivers("environment.growth.receivers",v.removalReceivers);values.emplace("environment.growth.root.source",v.transportRootCost?"constant":"absent");
            Optional("environment.growth.root",v.transportRootCost,[&](auto value){Number("environment.growth.root.value",value);});
        });
        Optional("environment.phase23",env.phase23,[&](const auto& v){
            Number("environment.phase23.documentUpdatesBlocked",v.documentUpdatesBlocked);SpriteView("environment.phase23.activeView",v.activeView);
            Number("environment.phase23.labelsEnabled",v.labelsEnabled);Number("environment.phase23.statisticsEnabled",v.statisticsEnabled);Number("environment.phase23.statisticsMode",v.statisticsMode);
            Number("environment.phase23.views.count",v.views.size());for(std::size_t i=0;i<v.views.size();++i){const auto& view=v.views[i];const auto k="environment.phase23.views."+std::to_string(i);
                Number(k+".hasBackingStore",view.hasBackingStore);Number(k+".hasBitmap",view.hasBitmap);Number(k+".initializeSucceeded",view.initializeSucceeded);Number(k+".iconic",view.iconic);Number(k+".zoom",view.zoom);Rectangle(k+".clip",view.clip);}
        });
    }
#undef FIELD
};
std::map<std::string,std::string> Describe(const SimulationInputs& inputs,const SimulationEnvironment& environment){
    Configuration config;config.values={{"policy",HeadlessNumericProfile::Policy},{"callbacks.budget","unchanged-no-message-pump"},{"callbacks.newspaper","logical-lifecycle-and-extra-edition-no-message-pump"},{"callbacks.center","no-physical-viewport-edit"},{"callbacks.presentWait","no-message-pump-no-sleep"},{"callbacks.bitmap","logical-stack"},{"callbacks.repair","refuse-missing-resource"}};
    config.InputOwners(inputs);config.EnvironmentOwners(environment);return std::move(config.values);
}
}
HeadlessNumericProfile::HeadlessNumericProfile(sim::RandomState random,std::vector<sim::MarkerSpriteMetrics> metrics,std::optional<std::uint8_t> root):
    inputs_(BuildInputs(random,std::move(metrics))),environment_(BuildEnvironment(root)),configuration_(Describe(inputs_,environment_)){}
}
