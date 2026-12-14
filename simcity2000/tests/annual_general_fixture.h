#pragma once
#include "sim/AnnualMicro.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
// The modeled Center callback replaces the nominal plant with a supplied
// component fixture. It is an actual writable callback boundary, not a receipt
// for removal work. Native whole annual compositions are tested separately.
inline std::unique_ptr<sc2k::sim::AnnualMicroOperation> GeneralAnnualFixture(
    const sc2k::sim::CityModel& city,const sc2k::sim::SimulationState& state,const sc2k::sim::Random& random,
    const sc2k::sim::DirtyRedrawRuntime& redraw,int x,int y,std::string& error){
    using namespace sc2k::sim;auto c=std::make_unique<CityModel>(city);auto s=std::make_unique<SimulationState>(state);
    c->xmic.emplace();(*c->xmic)[8]=0xc9;(*c->xmic)[9]=50;if(!c->xtxt)c->xtxt.emplace();(*c->xtxt)[x*128+y]=52;s->utilities.emplace();s->settings.autoGoto=1;
    auto w=AnnualMicroOperation::Begin(*c,*s,random,{0,""},redraw,{123,false},error);
    if(!w||!w->Advance(std::nullopt,{std::nullopt,1,0},error)||w->Stage()!=AnnualMicroStage::NeedsCenter)return {};
    w->City()=city;if(!w->City().xmic)w->City().xmic.emplace();(*w->City().xmic)[8]=0xc9;
    w->State()=state;if(!w->State().utilities)w->State().utilities.emplace();w->Streams()=random;w->Redraw()=redraw;
    if(!w->ResumeAfterCallback(error))return {};return w;
}
