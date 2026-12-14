#include "sim/DisasterEffects.h"
#include "sim/OriginalTables.h"
#include "sim/SimulationSession.h"
#include "sim/Power.h"
#include "sim/Water.h"
#include <memory>
#include <cstdio>
using namespace sc2k::sim;
#define CHECK(x) do { if (!(x)) {std::fprintf(stderr,"DisasterEffects %d: %s (%s)\n",__LINE__,#x,error.c_str());return 1;} } while(0)
namespace {
constexpr int centre=64*128+64;
struct Fixture {
    CityModel city;
    SimulationState state;
    DisasterRuntime runtime;
    Random rng{{7,1,9}};
    EventSelectionRuntime location{64,64};
    Fixture() {
        city.xtxt.emplace();city.xthg.emplace();city.xmic.emplace();city.xtrf.emplace();
        city.xfir.emplace();city.xplc.emplace();city.xund.emplace();
        state.utilities.emplace();state.controls.mode=2;state.events.active=1;
        state.viewport.centreX=64;state.viewport.centreY=64;
        InitializeDispatch(city,state,runtime);
    }
    bool Apply(unsigned type,bool motion,bool scan,std::string& error) {
        if (type) {
            runtime.start={static_cast<std::uint16_t>(type),{{location}},1};
            state.events.last=runtime.start.type;
        }
        return UpdateDisasterEffects(city,state,rng,location,runtime,type!=0,motion,scan,error);
    }
};
}
int main()
{
    std::string error;
    // Measured by tools/probe_win32_disaster_frame.py. Compare the complete
    // marker plane, including newly visited and already visited neighbours.
    struct Scan { unsigned tag,seed,timer,service,crt,feedback; int offset; };
    for (auto test: { Scan{255,2415,0,0,2990603105u,9,-128}, Scan{252,3,60,0,471647893,9,-128},
        Scan{254,1,0,0,3357800067u,9,0},Scan{253,1,0,7,415139642,18,0},
        Scan{251,3,0,0,471647893,18,-1},Scan{0,1,0,0,1,9,0} }) {
        auto f=std::make_unique<Fixture>();
        f->city.xbld[centre-128]=29;
        auto& tags=*f->city.xtxt;
        tags[centre]=std::uint8_t(test.tag);
        if (test.service) {tags[centre-128]=202;(*f->city.xthg)[12]=7;}
        auto expected=tags;
        if (test.tag==251) expected[centre]=0;
        expected[centre+test.offset]=std::uint8_t(test.tag);
        f->rng=Random({7,test.seed,9});
        f->runtime.floodTicks=test.timer;
        CHECK(f->Apply(0,false,true,error));
        CHECK(tags==expected && f->rng.State().crt==test.crt && f->rng.State().feedback==test.feedback);
        CHECK(bool(f->state.events.active)==bool(test.tag));
    }
    {
        auto flight=std::make_unique<Fixture>();
        auto& tags=*flight->city.xtxt;
        tags[centre]=3;tags[centre-1]=252;tags[centre-2]=9;
        CHECK(flight->Apply(18,false,false,error));
        CHECK(flight->Apply(0,true,false,error));
        const auto* unit=flight->city.xthg->data()+12;
        CHECK(unit[3]==64 && unit[4]==62 && unit[6]==8 && unit[7]==8 && unit[10]==9);
        CHECK(tags[centre]==3 && tags[centre-1]==252 && tags[centre-2]==202);
    }
    DisasterRuntime timing;
    CHECK(DisasterMotionDue(timing,100) && !DisasterMotionDue(timing,130));
    CHECK(DisasterMotionDue(timing,131) && !DisasterMotionDue(timing,131));
    timing.nextMotion.reset();
    CHECK(DisasterMotionDue(timing,0xfffffff0u) && !DisasterMotionDue(timing,14) && DisasterMotionDue(timing,15));
    for (unsigned type:{1,2,3,4,6,7,8,9,10,11,12,13,14,15,16,18}) {
        auto f=std::make_unique<Fixture>();
        auto& city=f->city;
        auto& tags=*city.xtxt;
        // Keep the same map from launch through cleanup. The central district
        // is surrounded by clear ground so spread has a natural boundary.
        for (int x=52;x<=76;++x) for (int y=52;y<=76;++y)
            city.xbld[x*128+y]=type==3 || type==13 ? 29 : 112;
        if (type==16) for (int y=0;y<128;++y) city.xbld[125*128+y]=29;
        if (type==9 || type==10) city.xbld[centre]=type==9 ? 203 : 205;
        f->state.RecountBuildingTiles(city);
        CHECK(f->Apply(type,false,false,error));
        if (type==1) CHECK(tags[centre]==255);
        if (type==12) CHECK(tags[centre-1]==255);
        if (type==2) CHECK(tags[centre]==252 && f->runtime.floodTicks==60);
        if (type==3) CHECK(tags[centre]==253 || tags[centre]==254);
        if (type==4) CHECK(tags[centre]==251);
        if (type==6) CHECK(f->runtime.damage>0);
        if (type==6 || type==11) CHECK(f->runtime.sounds==std::vector<int>{504});
        if (type==10) CHECK(f->runtime.sounds==std::vector<int>{514});
        if (type==16) CHECK(f->runtime.hurricaneTicks==50);
        if (type==7 || type==8 || type==18) {
            const auto* unit=city.xthg->data()+12;
            CHECK(unit[0]==(type==7 ? 15 : type==8 ? 5 : 1) && tags[centre]==202);
            CHECK(f->Apply(0,true,false,error));
            if (type==18) CHECK(unit[5]==15 && unit[4]==63 && unit[1]==1);
            if (type==7) CHECK(f->runtime.damage>0);
            if (type==8) CHECK(unit[5]==14);
        }
        bool seen=false;
        for (auto tag:tags) seen|=tag>=201;
        CHECK(seen || f->runtime.damage);
        if (type==18) {
            for (int i=1;i<16;++i) CHECK(f->Apply(0,true,false,error));
            CHECK((*city.xthg)[12]==1 && (*city.xthg)[17]==0);
            CHECK(f->Apply(0,true,false,error) && (*city.xthg)[12]==6);
            for (int i=0;i<3;++i) {
                CHECK(f->Apply(0,true,false,error));
                if (!i) CHECK(f->runtime.sounds==std::vector<int>{504});
                else CHECK(f->runtime.sounds.empty());
            }
            CHECK((*city.xthg)[12]==0);
        }
        for (int step=0;step<4096 && f->state.events.active;++step)
            CHECK(f->Apply(0,true,true,error));
        if (f->state.events.active) std::fprintf(stderr,"Still active: %u\n",type);
        CHECK(!f->state.events.active && !f->runtime.Mask());
        const auto counts=f->state.buildingTileCounts;
        f->state.RecountBuildingTiles(city);
        CHECK(counts==f->state.buildingTileCounts);
        for (auto tag:tags) CHECK(tag<201);
    }
    auto f=std::make_unique<Fixture>();
    f->city.xbld[centre]=29;
    f->state.RecountBuildingTiles(f->city);
    (*f->city.xtxt)[centre]=255;
    // Put the engine before the fire in scan order and direct it east.
    f->runtime.capacity[1]=1;
    CHECK(DispatchUnit(f->city,f->runtime,1,63,64)==DispatchStatus::Placed);
    f->rng=Random({7,6,9});
    CHECK(f->Apply(0,false,true,error));
    CHECK(!(*f->city.xtxt)[centre] && f->city.xbld[centre]>=1 && f->city.xbld[centre]<=4);
    CHECK(!f->state.events.active && f->state.controls.mode==1 && !f->runtime.Mask());
    CHECK(!(*f->city.xtxt)[centre-128] && !(*f->city.xthg)[12]);
    // Resume a saved emergency with a fire engine west of a generating tile.
    auto& city=f->city;
    auto word=[&](int i,unsigned v) {
        for (int b=3;b>=0;--b) {city.misc[4*i+b]=std::uint8_t(v);v>>=8;}
    };
    word(0,0x122);word(1,2);word(3,1950);word(4,74);word(1019,4);word(25,6);word(26,15);
    word(1041,1);word(1042,1);
    city.xplt.emplace();city.xval.emplace();city.xcrm.emplace();city.xpop.emplace();city.xrog.emplace();
    city.xbld[centre]=198;
    city.xbit[centre]=0x80;
    city.xzon[centre]=0xf0;
    city.xbld[centre+1]=220;
    city.xbit[centre+1]=0xa0;
    (*city.xtxt)[centre]=255;
    (*city.xtxt)[centre-128]=202;
    (*city.xthg)[12]=8;(*city.xthg)[15]=63;(*city.xthg)[16]=64;
    SimulationSession session;
    SimulationInputs inputs({7,6,9},StatisticsScratch::Storage{});
    inputs.phase24=EventSelectionRuntime{64,64};
    if (!OriginalGraphMinima()) {
        CHECK(!session.Load(city,inputs,error));
        CHECK(error=="Simulation requires verified original table assets");
        return 0;
    }
    CHECK(session.Load(city,inputs,error));
    using Step=SimulationSession::EmergencyStep;
    CHECK(session.State().utilities->powerCapacity>0);
    session.SetSpeed(Speed::Pause);
    session.Heartbeat();
    CHECK(session.AdvanceEmergency(100,false,error)==Step::Idle);
    session.SetSpeed(Speed::Cheetah);
    session.Heartbeat();
    CHECK(session.AdvanceEmergency(200,false,error)==Step::Finished);
    CHECK(session.Calendar().steps==74 && !session.State().events.active && !session.Disasters().Mask());
    CHECK(session.State().utilities->powerCapacity==0 && session.State().buildingTileCounts[198]==0);
    auto check=std::make_unique<CityModel>(session.City());
    Random checkRng(session.RandomStreams());
    auto power=RebuildPower(*check,session.State(),checkRng,error);
    CHECK(power && power->unboostedCapacity==session.State().utilities->powerCapacity);
    const auto water=RebuildWater(*check,session.State());
    CHECK(water.rawSupply==session.State().utilities->waterSupply && check->xbit==session.City().xbit);
    CHECK(session.State().messages.notices[0].words[0]==22);
    CHECK(session.AdvanceEmergency(250,false,error)==Step::Idle);
    word(1,1);word(28,11);word(1042,0);
    city.xbld.fill(0);city.xzon.fill(0);city.xbit.fill(0);
    city.xtxt->fill(0);city.xthg->fill(0);
    inputs.phase24=EventSelectionRuntime{64,64};
    CHECK(session.Load(city,inputs,error));
    const auto funds=session.State().treasury;
    CHECK(session.AdvanceEmergency(400,true,error)==Step::Advanced);
    CHECK(session.State().treasury==funds && session.City().altm!=city.altm);
    CHECK(session.State().controls.mode==2 && !session.State().events.pending);
    return 0;
}
