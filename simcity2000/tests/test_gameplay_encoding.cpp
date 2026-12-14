#include "tools/GameplayEncoding.h"
#include "tools/ReportHash.h"
#include <cstdio>
#include <algorithm>
#include <functional>
#include <memory>
#define CHECK(c) do { if (!(c)) { std::fprintf(stderr,"FAIL gameplay encoding:%d: %s\n",__LINE__,#c); return 1; } } while(0)
using namespace sc2k;
struct Fixture {
    sim::CityModel city;
    sim::SimulationState state;
    sim::StatisticsScratch scratch{sim::StatisticsScratch::Storage{}};
    sim::NeighbourNameRecords names{};
    tools::GameplayStateView View() const { return {city,state,scratch,names}; }
};
int main()
{
    auto fixture=std::make_unique<Fixture>();
    auto view=fixture->View();
    const auto baseline=tools::EncodeGameplayState(view);
    CHECK(baseline==tools::EncodeGameplayState(view));
    std::string wireError;
    // Independently assembled with Python struct/hashlib from the inventory.
    CHECK(baseline.size()==145612);
    auto decoded=tools::DecodeGameplayState(baseline,wireError);CHECK(decoded && wireError.empty());
    CHECK(tools::EncodeGameplayState(decoded->View())==baseline);
    for(auto count:{std::size_t{0},std::size_t{19},baseline.size()-1}) {
        tools::CanonicalBytes cut(baseline.begin(),baseline.begin()+count);CHECK(!tools::DecodeGameplayState(cut,wireError) && !wireError.empty());
    }
    auto corrupt=baseline;corrupt.push_back(0);CHECK(!tools::DecodeGameplayState(corrupt,wireError));
    corrupt=baseline;corrupt[4]='X';CHECK(!tools::DecodeGameplayState(corrupt,wireError));
    corrupt=baseline;corrupt[50]=1;CHECK(!tools::DecodeGameplayState(corrupt,wireError));
    corrupt=baseline;corrupt[98374]=2;CHECK(!tools::DecodeGameplayState(corrupt,wireError));
    CHECK(tools::Sha256(baseline,wireError)=="18efdb009e1e3e65ff8186479f989e43529c2b3139bfd42f43ce6c67f6432062");
    auto tagged=view;tagged.calendar={0x01020304,0x11121314,0x21222324,0x31323334,0x41424344};
    tagged.random={0x51525354,0x61626364,0x7172};
    const tools::CanonicalBytes prefix={16,0,0,0,'s','c','2','k','-','g','a','m','e','p','l','a','y','-','v','1',
        4,3,2,1,0x14,0x13,0x12,0x11,0x24,0x23,0x22,0x21,0x34,0x33,0x32,0x31,0x44,0x43,0x42,0x41,
        0x54,0x53,0x52,0x51,0x64,0x63,0x62,0x61,0x72,0x71};
    const auto taggedBytes=tools::EncodeGameplayState(tagged);
    CHECK(std::equal(prefix.begin(),prefix.end(),taggedBytes.begin()));
    // These are load snapshots/display details, with authoritative numeric
    // owners represented elsewhere. They must not make equal-step runs differ.
    fixture->city.chunkCount=99;fixture->city.name="another name";
    fixture->city.misc.fill(255);fixture->city.cnam.emplace().fill(17);
    fixture->city.xlab.emplace().fill(18);fixture->city.xgrp.emplace().fill(19);
    fixture->state.controls.rememberedSpeed=5;
    fixture->state.viewport.x=27;fixture->state.viewport.y=-15;fixture->state.viewport.zoom=2;
    CHECK(baseline==tools::EncodeGameplayState(view));
    const std::function<void(Fixture&)> edits[]={
        [](auto& f){f.city.altm.back()=0x8001;},[](auto& f){f.city.xter.back()=1;},
        [](auto& f){f.city.xbld.back()=1;},[](auto& f){f.city.xzon.back()=1;},[](auto& f){f.city.xbit.back()=1;},
        [](auto& f){f.city.xund.emplace();},[](auto& f){f.city.xtxt.emplace();},
        [](auto& f){f.city.xmic.emplace().back()=1;},[](auto& f){f.city.xthg.emplace().back()=1;},
        [](auto& f){f.city.xtrf.emplace().back()=1;},[](auto& f){f.city.xplt.emplace().back()=1;},
        [](auto& f){f.city.xval.emplace().back()=1;},[](auto& f){f.city.xcrm.emplace().back()=1;},
        [](auto& f){f.city.xplc.emplace().back()=1;},[](auto& f){f.city.xfir.emplace().back()=1;},
        [](auto& f){f.city.xpop.emplace().back()=1;},[](auto& f){f.city.xrog.emplace().back()=1;},
        [](auto& f){f.state.settings.policies=1;},[](auto& f){f.state.controls.rotation=1;},
        [](auto& f){f.state.viewport.centreX=1;},[](auto& f){f.state.viewport.centreY=-1;},
        [](auto& f){f.state.events.native004B341C=1;},[](auto& f){f.state.feedback.native004B3030=1;},
        [](auto& f){f.state.support.native004B301C=1;},[](auto& f){f.state.census.population=1;},
        [](auto& f){f.state.census.period.emplace();},[](auto& f){f.state.demographics.cohorts.back().supportTotalB=1;},
        [](auto& f){f.state.messages.notices.back().bytes.back()=1;},
        [](auto& f){f.state.regionalDemand.neighbours.back().quantityC=1;},
        [](auto& f){f.state.native004B2FF0=1;},[](auto& f){f.state.weather.supportC=1;},
        [](auto& f){f.state.utilities.emplace();},[](auto& f){f.state.waterLevel=-1;},
        [](auto& f){f.state.statistics.traffic=1;},[](auto& f){f.state.availability.initialized=true;},
        [](auto& f){f.state.graphHistory.back().back()=-1;},[](auto& f){f.state.labels.back().back()=1;},
        [](auto& f){f.state.graphMaxima.emplace().back()=1;},[](auto& f){f.state.buildingTileCounts.back()=-1;},
        [](auto& f){f.state.industries.back().quantity=1;},[](auto& f){f.state.treasury=-1;},
        [](auto& f){f.state.settlementLatch=1;},[](auto& f){f.state.bondCount=1;},
        [](auto& f){f.state.bondInterestRates.back()=-1;},[](auto& f){f.state.bondInterestRateSum=-1;},
        [](auto& f){f.state.accounts.back().rateHistory.back()=-1;},[](auto& f){f.state.policeStrengthModifier=-1;},
        [](auto& f){f.names.back().back()=1;},
        [](auto& f){f.scratch.Write(sim::ScratchView::Full128,127,127,-1);}
    };
    for(const auto& edit:edits) {auto changed=std::make_unique<Fixture>();edit(*changed);CHECK(tools::EncodeGameplayState(changed->View())!=baseline);}
    // Distinguish contents of two engaged optional owners, not just presence.
    const std::function<void(Fixture&)> contents[]={
        [](auto& f){f.city.xund->back()=1;},[](auto& f){f.city.xtxt->back()=1;},
        [](auto& f){f.city.xmic->back()=1;},[](auto& f){f.city.xthg->back()=1;},
        [](auto& f){f.city.xtrf->back()=1;},[](auto& f){f.city.xplt->back()=1;},
        [](auto& f){f.city.xval->back()=1;},[](auto& f){f.city.xcrm->back()=1;},
        [](auto& f){f.city.xplc->back()=1;},[](auto& f){f.city.xfir->back()=1;},
        [](auto& f){f.city.xpop->back()=1;},[](auto& f){f.city.xrog->back()=1;},
        [](auto& f){f.state.utilities->native004B1FA8=1;},
        [](auto& f){f.state.census.period->increase=1;},
        [](auto& f){f.state.graphMaxima->back()=1;}
    };
    auto engaged=std::make_unique<Fixture>();
    engaged->city.xund.emplace();engaged->city.xtxt.emplace();engaged->city.xmic.emplace();engaged->city.xthg.emplace();
    engaged->city.xtrf.emplace();engaged->city.xplt.emplace();engaged->city.xval.emplace();engaged->city.xcrm.emplace();
    engaged->city.xplc.emplace();engaged->city.xfir.emplace();engaged->city.xpop.emplace();engaged->city.xrog.emplace();
    engaged->state.utilities.emplace();engaged->state.census.period.emplace();engaged->state.graphMaxima.emplace();
    const auto engagedBytes=tools::EncodeGameplayState(engaged->View());
    decoded=tools::DecodeGameplayState(engagedBytes,wireError);CHECK(decoded);
    CHECK(tools::EncodeGameplayState(decoded->View())==engagedBytes);
    for(const auto& edit:contents){auto changed=std::make_unique<Fixture>(*engaged);edit(*changed);CHECK(tools::EncodeGameplayState(changed->View())!=engagedBytes);}
    view.random.feedback=0;CHECK(tools::EncodeGameplayState(view)!=baseline);view.random={};
    view.calendar.phase=1;CHECK(tools::EncodeGameplayState(view)!=baseline);view.calendar={};
    view.phase0.emplace();view.phase0->annual={0,""};
    const auto annual=tools::EncodeGameplayState(view);CHECK(annual!=baseline);
    view.phase0->annual.locale="USA";CHECK(tools::EncodeGameplayState(view)!=annual);view.phase0.reset();
    view.growth.emplace();const auto growth=tools::EncodeGameplayState(view);CHECK(growth!=baseline);
    view.growth->vehicles.trains=1;CHECK(tools::EncodeGameplayState(view)!=growth);
    view.growth->vehicles.trains=0;view.growth->redraw.bufferBound=true;
    CHECK(tools::EncodeGameplayState(view)==growth);
    view.growth->redraw.dirty.top=-1000;CHECK(tools::EncodeGameplayState(view)!=growth);view.growth.reset();
    view.phase22.emplace();const auto terminal=tools::EncodeGameplayState(view);CHECK(terminal!=baseline);
    view.phase22->scenario.goals.maximumStatistics.back()=1;CHECK(tools::EncodeGameplayState(view)!=terminal);view.phase22.reset();
    view.phase23.emplace();const auto phase23=tools::EncodeGameplayState(view);CHECK(phase23!=baseline);
    view.phase23->shadowMode=1;CHECK(tools::EncodeGameplayState(view)!=phase23);view.phase23.reset();
    view.phase24.emplace();const auto event=tools::EncodeGameplayState(view);CHECK(event!=baseline);
    view.phase24->x=-1;CHECK(tools::EncodeGameplayState(view)!=event);
    sim::SimulationSession unloaded;std::string error;
    CHECK(!tools::EncodeSessionGameplay(unloaded,error) && !error.empty());
    const auto identity=tools::CompiledTableManifestSha256();
#ifdef REPORT_TABLE_MANIFEST
    CHECK(identity);const auto expected=tools::Sha256File(REPORT_TABLE_MANIFEST,error);
    CHECK(expected && identity==expected);
    const auto word=[&](unsigned index,unsigned value){for(int b=3;b>=0;--b){engaged->city.misc[index*4+b]=static_cast<std::uint8_t>(value);value>>=8;}};
    word(0,0x122);word(3,1950);word(4,24);word(5,100000);word(7,1);word(1019,4);word(25,6);word(26,15);
    sim::SimulationInputs inputs({7,3,9},sim::StatisticsScratch::Storage{});
    inputs.phase0.emplace();inputs.phase0->annual={123,"USA"};inputs.growth.emplace();inputs.phase22.emplace();inputs.phase23.emplace();inputs.phase24.emplace();
    inputs.growth->vehicles.trains=7;inputs.phase22->scenario.countdown=10;inputs.phase24->x=19;
    sim::SimulationSession loaded;CHECK(loaded.Load(engaged->city,inputs,error));
    const auto captured=tools::EncodeSessionGameplay(loaded,error);CHECK(captured && error.empty());
    decoded=tools::DecodeGameplayState(*captured,error);CHECK(decoded && error.empty());
    CHECK(tools::EncodeGameplayState(decoded->View())==captured);
    tools::GameplayStateView expectedView{loaded.City(),loaded.State(),loaded.Scratch(),loaded.NeighbourNames(),loaded.Calendar(),loaded.RandomStreams(),
        loaded.Phase0State(),loaded.GrowthState(),loaded.Phase22State(),loaded.Phase23State(),loaded.Phase24State()};
    CHECK(*captured==tools::EncodeGameplayState(expectedView));
    CHECK(expectedView.growth && expectedView.growth->vehicles.trains==7);
    expectedView.growth.reset();CHECK(*captured!=tools::EncodeGameplayState(expectedView));
    loaded.SetSpeed(sim::Speed::Pause);loaded.Heartbeat();
    CHECK(captured==tools::EncodeSessionGameplay(loaded,error));
#else
    CHECK(!identity);
#endif
    return 0;
}
