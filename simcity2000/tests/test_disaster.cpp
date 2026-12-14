#include "sim/SimulationSession.h"
#include "ui/PaletteRouting.h"
#include <cstdio>
#include <memory>
using namespace sc2k::sim;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"DisasterCommands %d: %s\n",__LINE__,#x); return 1; } } while(0)
int main()
{
    auto city=std::make_unique<CityModel>();
    city->xthg.emplace();
    city->xtxt.emplace();
    SimulationState state;
    state.controls.mode=1;
    state.settings.eventSuppression=255;
    state.viewport.centreX=65;
    state.viewport.centreY=61;
    EventSelectionRuntime xy{31,29};
    Random rng({7,1,9});
    struct Command { Disaster kind; unsigned type; int x,y; unsigned draws; };
    // MS CRT seed 1 yields 41 then 18467. The menu draws Y before X.
    const Command table[]={
        {Disaster::Fire,1,9,-16,2},{Disaster::Flood,2,2,3,0},
        {Disaster::AirCrash,18,31,29,0},{Disaster::Tornado,7,72,42,2},
        {Disaster::Earthquake,6,72,42,2},{Disaster::Monster,8,-10,-3,2},
        {Disaster::Hurricane,16,31,29,0},{Disaster::Riot,3,-10,-3,2}};
    for (const auto& cmd:table) {
        xy={31,29};
        rng=Random({7,1,9});
        CHECK(QueueDisaster(state,rng,xy,cmd.kind,{2,3}));
        CHECK(state.events.pending==cmd.type && state.settings.eventSuppression==255);
        CHECK(xy.x==cmd.x && xy.y==cmd.y);
        // Measured at return from the eight native handlers (CRT seed 1).
        CHECK(rng.State().crt==(cmd.draws ? 3357800067u : 1u) && rng.State().feedback==9 && rng.State().game==7);
    }
    EventSelectionEffects effects;
    std::string error;
    state.weather.condition=11;
    auto select=[&] {return UpdateEventSelection(*city,state,rng,xy,10000,EventDivisors{1,1,1,1},effects,error);};
    CHECK(select() && !effects.crtDraws && state.events.pending==3);
    state.events.pending=0;
    CHECK(select() && !effects.crtDraws && !state.events.pending);
    state.settings.eventSuppression=0;
    CHECK(select() && effects.queued==7 && effects.crtDraws==3);
    CHECK(select() && !effects.queued && !effects.crtDraws && state.events.pending==7);
    DisasterRuntime runtime;
    auto route=[&]{return RouteDisaster(*city,state,rng,xy,runtime);};
    CHECK(route() && !state.events.pending && state.events.last==7 && state.events.active);
    CHECK(state.controls.mode==2 && runtime.Mask()==4 && runtime.capacity[2]==1);
    CHECK(!route());
    state.events.pending=7;
    (*city->xthg)[12]=15;
    CHECK(!route() && !state.events.pending && runtime.start.type==7);
    (*city->xthg)[12]=0;
    state.events.pending=8;
    xy={-12,135};
    CHECK(route() && runtime.start.targets[0].x==0 && runtime.start.targets[0].y==127);
    state.events.pending=2;
    xy={40,40};
    city->xter[39*128+41]=32;
    city->xter[40*128+39]=47;
    CHECK(route() && xy.x==39 && xy.y==41);
    state.events.pending=3;
    CHECK(!route() && !state.events.pending && state.events.last==2);
    state.events.pending=3;
    xy={40,40};
    for (int y=37;y<=39;++y) city->xbld[40*128+y]=29;
    CHECK(route() && runtime.start.count==3 && xy.y==37);
    state.events.pending=1;
    rng=Random({7,1,9});
    city->xbld[46*128+67]=112;
    CHECK(route() && xy.x==46 && xy.y==67);
    state.events.pending=18;
    rng=Random({7,1,0});
    (*city->xtxt)[32*128+32]=1;
    CHECK(!route() && !state.events.pending);
    (*city->xtxt)[32*128+32]=0;
    state.events.pending=18;
    CHECK(route() && xy.x==32 && xy.y==32);
    state.events.pending=16;
    CHECK(route() && runtime.start.count==0);
    state.events.pending=6;
    CHECK(route() && runtime.start.type==6);
    CHECK(DispatchUnit(*city,runtime,0,0,0)==DispatchStatus::Unavailable);
    state.buildingTileCounts[210]=8;
    state.buildingTileCounts[211]=16;
    state.availability.specialAreaState=3;
    InitializeDispatch(*city,state,runtime);
    CHECK(runtime.Mask()==7 && runtime.capacity[1]==2 && runtime.capacity[2]==2);
    sc2k::ui::PaletteRouting palette;
    AvailabilityMasks masks{};
    masks[2]=runtime.Mask();
    palette.SetMasks(masks);
    for (int i=0;i<3;++i) CHECK(palette.Select(2,32850+i) && palette.Command(2)==32850+i);
    masks[2]=0;
    palette.SetMasks(masks);
    CHECK(!palette.Select(2) && palette.Selected()==-1);
    city->xbit[1]=4;
    CHECK(DispatchUnit(*city,runtime,0,0,1)==DispatchStatus::InvalidTarget);
    CHECK(DispatchUnit(*city,runtime,0,-1,1)==DispatchStatus::RepeatedWarning);
    CHECK(DispatchUnit(*city,runtime,0,0,2)==DispatchStatus::Placed);
    CHECK((*city->xthg)[12]==7 && (*city->xtxt)[2]==202);
    CHECK(DispatchUnit(*city,runtime,1,0,2)==DispatchStatus::InvalidTarget);
    CHECK(DispatchUnit(*city,runtime,0,0,3)==DispatchStatus::Placed);
    CHECK(!(*city->xtxt)[2] && (*city->xtxt)[3]==202);
    CHECK(DispatchUnit(*city,runtime,1,0,4)==DispatchStatus::Placed && (*city->xthg)[24]==8);
    CHECK(DispatchUnit(*city,runtime,2,0,5)==DispatchStatus::Placed && (*city->xthg)[36]==14);
    DisasterRuntime restored;
    RestoreDispatch(*city,state,restored);
    CHECK(restored.deployed[0][0]==3 && restored.deployed[1][0]==4 && restored.deployed[2][0]==5);
    CHECK((*city->xtxt)[3]==202 && (*city->xthg)[36]==14);
    InitializeDispatch(*city,state,runtime);
    CHECK(!(*city->xtxt)[3] && !(*city->xtxt)[4] && !(*city->xtxt)[5] && !(*city->xthg)[36]);
    return 0;
}
