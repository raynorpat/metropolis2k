#include "tools/HeadlessNumericProfile.h"
#include "sim/OriginalTables.h"
#include "tools/HeadlessSimulationHost.h"
#include "tools/GameplayEncoding.h"
#include <memory>
#include <sstream>
#include "headless_profile_expected.h"
#include <cstdio>
#include <type_traits>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL headless profile:%d: %s\n",__LINE__,#c);return 1;}}while(0)
using namespace sc2k::sim;
using namespace sc2k::tools;
std::vector<int> Expand(const std::string& text){
    std::vector<int> values;std::istringstream parts(text);std::string part;
    while(std::getline(parts,part,',')){const auto star=part.find('*');values.insert(values.end(),std::stoul(part.substr(0,star)),std::stoi(part.substr(star+1)));}return values;
}
void Word(CityModel& city,unsigned index,std::uint32_t value){for(int b=3;b>=0;--b){city.misc[index*4+b]=static_cast<std::uint8_t>(value);value>>=8;}}
int SessionProfile(const HeadlessNumericProfile& profile)
{
    if(!OriginalGraphMinima()){std::puts("SKIP profile month trajectory: original tables unavailable");return 0;}
    std::string error;auto city=std::make_unique<CityModel>();
    Word(*city,0,0x122);Word(*city,3,1950);Word(*city,4,274);Word(*city,5,100000);Word(*city,7,1);Word(*city,1019,4);Word(*city,1020,1);Word(*city,25,6);Word(*city,26,15);Word(*city,912,4);
    city->xtrf.emplace();city->xplt.emplace();city->xval.emplace();city->xcrm.emplace();city->xplc.emplace();city->xfir.emplace();city->xpop.emplace();city->xrog.emplace();city->xmic.emplace();city->xthg.emplace();city->xtxt.emplace();city->xund.emplace();
    CanonicalBytes first;
    for(unsigned run=0;run<2;++run){
        SimulationSession session;CHECK(session.Load(*city,profile.Inputs(),error));
        HeadlessSimulationHost host(profile.Environment());Phase0CallbackDriver driver(session,host);
        session.SetSpeed(Speed::Swallow);session.Heartbeat();std::array<unsigned,25> phases{};
        for(unsigned tick=0;tick<50;++tick){
            auto result=driver.Advance();
            for(unsigned guard=0;result&&result->status==AdvanceStatus::NeedsCallback&&guard<200;++guard){
                CHECK(session.Calendar().steps==274+tick);CHECK(driver.DispatchPending(error)==Phase0DispatchStatus::Handled);result=driver.Advance();
            }
            if(result&&!result->completed)std::fprintf(stderr,"profile step%u: %s\n",275+tick,result->error.c_str());
            CHECK(result&&result->completed&&result->status==AdvanceStatus::Advanced&&result->step==275+tick);++phases[result->phase];
        }
        for(auto count:phases)CHECK(count==2);
        CHECK(session.Calendar().steps==324&&session.Calendar().year==1951&&session.Calendar().month==0);
        CHECK(host.RemovalEffects().OutstandingBindings()==0);
        auto bytes=EncodeSessionGameplay(session,error);CHECK(bytes);
        if(run==0)first=*bytes;else CHECK(first==*bytes);
        CHECK(profile.Inputs().phase0->redraw.dirty.top==0&&profile.Inputs().phase22->terminal.cityActive==1);
    }
    return 0;
}
int main(){try{
    std::vector<MarkerSpriteMetrics> metrics{{8,9,true},{0,0,false}};
    HeadlessNumericProfile absent({0,0,0},metrics,std::nullopt);
    HeadlessNumericProfile zero({0,0,0},metrics,std::uint8_t{0});
    HeadlessNumericProfile high({0xffffffffu,0xffffffffu,0xffffu},metrics,std::uint8_t{255});
    static_assert(std::is_same_v<decltype(absent.Inputs()),const SimulationInputs&>);
    static_assert(std::is_same_v<decltype(absent.Environment()),const SimulationEnvironment&>);
    const auto& in=absent.Inputs();const auto& env=absent.Environment();const auto& config=absent.Configuration();
    CHECK(in.phase0&&in.growth&&in.phase22&&in.phase23&&in.phase24);
    CHECK(in.random.game==0&&in.random.crt==0&&in.random.feedback==0);
    CHECK(in.phase0->annual.native004D1794==0&&in.phase0->annual.locale=="USA");
    CHECK(in.phase22->terminal.cityActive==1&&in.phase22->terminal.scenarioActive==0);
    CHECK(in.phase23->metrics.size()==2&&!in.phase23->metrics[1].present);
    metrics[0]={99,98};CHECK(in.phase23->metrics[0].height==8&&in.phase23->metrics[0].width==9);
    for(auto v:in.scratch)CHECK(v==0);
    CHECK(env.playbackState==1&&env.notices.insertion.resourcesUnavailable==0&&env.notices.insertion.suppressed==0);
    CHECK(env.phase23&&env.phase23->views.empty()&&env.phase0&&env.phase0->minimized==false&&env.growth);
    CHECK(env.phase0->annualView->receiverToken==1&&!env.phase0->annualView->mainReceiver);
    CHECK(env.phase0->removal->receiverToken==1&&env.phase0->removal->environment.activeViewToken==1);
    CHECK(env.growth->receiver->receiverToken==1&&env.growth->removalReceivers.size()==1&&env.growth->transportScratch.empty());
    CHECK(!env.growth->transportRootCost&&zero.Environment().growth->transportRootCost==0&&high.Environment().growth->transportRootCost==255);
    CHECK(config.at("policy")=="canonical-headless-v1");
    CHECK(config.at("inputs.scratch.rle")=="16384*0");
    CHECK(config.at("inputs.phase0.annual.locale")=="USA");
    CHECK(config.at("inputs.phase23.metrics")=="1:8:9,0:0:0");
    CHECK(config.at("environment.growth.root.source")=="absent"&&zero.Configuration().at("environment.growth.root.source")=="constant");
    CHECK(zero.Configuration().at("environment.growth.root.value")=="0"&&high.Configuration().at("environment.growth.root.value")=="255");
    CHECK(config.at("environment.phase23.views.count")=="0"&&config.at("environment.phase0.additionalReceivers.count")=="0");
    CHECK(config.at("environment.growth.receivers.0.environment.redraw.view.initializeSucceeded")=="0");
    CHECK(config.at("environment.notices.priorities.present")==std::to_string(bool(OriginalNoticePriorities())));
    CHECK(config.at("environment.notices.decay.present")==std::to_string(bool(OriginalNoticeDecayRates())));
    CHECK(high.Configuration().at("inputs.random.game")=="4294967295"&&high.Configuration().at("inputs.random.feedback")=="65535");
    CHECK(config!=zero.Configuration());
    CHECK(config.count("callbacks.newspaper")&&config.at("callbacks.newspaper")=="logical-lifecycle-and-extra-edition-no-message-pump");
    auto fixed=config;for(auto it=fixed.begin();it!=fixed.end();){
        if(it->first.find("environment.notices.priorities")==0||it->first.find("environment.notices.decay")==0)it=fixed.erase(it);else ++it;
    }
    const auto expected=ExpectedHeadlessProfile();
    for(const auto& field:expected){if(fixed.find(field.first)==fixed.end()||fixed.at(field.first)!=field.second)std::fprintf(stderr,"profile mismatch %s expected %s\n",field.first.c_str(),field.second.c_str());}
    CHECK(fixed==expected);
    if(const auto table=OriginalNoticePriorities()){CHECK(config.at("environment.notices.priorities.values.count")=="80");CHECK(Expand(config.at("environment.notices.priorities.values.rle"))==std::vector<int>(table->begin(),table->end()));}
    else CHECK(config.count("environment.notices.priorities.values.rle")==0);
    if(const auto table=OriginalNoticeDecayRates()){CHECK(config.at("environment.notices.decay.values.count")=="80");CHECK(Expand(config.at("environment.notices.decay.values.rle"))==std::vector<int>(table->begin(),table->end()));}
    else CHECK(config.count("environment.notices.decay.values.rle")==0);
    HeadlessNumericProfile distinct({7,11,9},{{8,9,true},{0,0,false}},std::uint8_t{0});
    CHECK(distinct.Inputs().random.game==7&&distinct.Inputs().random.crt==11&&distinct.Inputs().random.feedback==9);
    CHECK(distinct.Configuration().at("inputs.random.game")=="7"&&distinct.Configuration().at("inputs.random.crt")=="11"&&distinct.Configuration().at("inputs.random.feedback")=="9");
    CHECK(SessionProfile(distinct)==0);
    return 0;
}catch(const std::exception& e){std::fprintf(stderr,"profile test exception: %s\n",e.what());return 1;}
}
