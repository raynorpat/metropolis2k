#include "sim/SimulationSession.h"
#include "sim/OriginalTables.h"
#include <array>
#include <cstdio>
#include <memory>
#include <vector>

using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL complete month:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
namespace {
void Word(CityModel& c,unsigned index,unsigned value){for(int b=3;b>=0;--b){c.misc[index*4+b]=static_cast<std::uint8_t>(value);value>>=8;}}
struct Sample{unsigned x,y,zone;};
}

int SimulationMonthTests()
{
    if(!OriginalGraphMinima())return 0;
    std::string error;const auto rules=OriginalZoneBuildingTables();const auto tiles=OriginalTileDirtyTables();CHECK(rules&&tiles);
    unsigned occupied=0,abandoned=0;
    while(occupied<86&&(rules->states[occupied]!=0||rules->growthClasses[occupied]!=1))++occupied;
    while(abandoned<86&&(rules->states[abandoned]!=2||rules->growthClasses[abandoned]!=1))++abandoned;
    CHECK(occupied<86&&abandoned<86&&rules->scanWeights[1]>0);
    auto city=std::make_unique<CityModel>();Word(*city,0,0x122);Word(*city,3,1950);Word(*city,4,274);Word(*city,5,100000);Word(*city,7,1);Word(*city,1019,4);Word(*city,1020,1);Word(*city,25,6);Word(*city,26,15);Word(*city,912,4);
    city->xtrf.emplace();city->xplt.emplace();city->xval.emplace();city->xcrm.emplace();city->xplc.emplace();city->xfir.emplace();city->xpop.emplace();city->xrog.emplace();city->xmic.emplace();city->xthg.emplace();city->xtxt.emplace();city->xund.emplace();
    std::vector<Sample> samples;
    for(unsigned group=0;group<7;++group)for(unsigned copy=0;copy<(group==6?16u:3u);++copy)for(unsigned offset=0;offset<16;++offset){
        if(group==6&&copy>offset)continue;
        const unsigned block=group*3+copy,x=4+(block%6)*20+(offset/4)*5,y=4+(block/6)*20+(offset%4)*5,zone=group<6?group+1:2;
        city->xbld[x*128+y]=static_cast<std::uint8_t>(0x70+(group<6?occupied:abandoned));city->xzon[x*128+y]=static_cast<std::uint8_t>(tiles->corners[0]|zone);samples.push_back({x,y,zone});
    }
    city->xbld[5*128+7]=0x51;
    std::array<unsigned,256> counts{};for(auto id:city->xbld)++counts[id];for(unsigned i=0;i<256;++i)Word(*city,124+i,counts[i]);
    for(unsigned i=0;i<8;++i)Word(*city,380+i,1000+i);
    SimulationInputs inputs({7,3,0},StatisticsScratch::Storage{});inputs.phase0.emplace();inputs.phase0->annual={123,"USA"};inputs.growth.emplace();inputs.phase22.emplace();inputs.phase23.emplace();inputs.phase23->metrics.assign(1500,MarkerSpriteMetrics{8,8});inputs.phase24.emplace();
    SimulationEnvironment env{0,AdvisoryInputs{NoticeInsertionInputs{OriginalNoticePriorities(),1,0},OriginalNoticeDecayRates()}};
    env.phase0.emplace();env.phase0->minimized=false;env.phase0->annualView=AnnualMicroView{123,false};env.phase23.emplace();env.growth.emplace();env.growth->receiver=RemovalReceiver{123,false};env.growth->removalReceivers.push_back({123,0,{},false});
    SimulationSession session;CHECK(session.Load(*city,inputs,error));CHECK(session.Calendar().steps==274);for(unsigned i=0;i<8;++i)CHECK(session.State().census.scanTotals[i]==1000+i);std::uint64_t lastCallback=0;bool pausedOuter=false,pausedGrowth=false;unsigned phase0Callbacks=0,growthCallbacks=0;
    std::array<std::array<std::uint32_t,8>,16> contributions{};std::array<std::uint32_t,8> accumulated{};std::vector<unsigned> phases;
    const char* calls[]={"004091CB","00458117","0045AD35","00429D26","00429D26","00429D26","00429D26","00429D26","00429D26","00429D26","00429D26","00429D26","00429D26","00429D26","00429D26","00429D26","00429D26","00429D26","00429D26","00449DD0","00454F2E","00458959","0040EE54","00497662","00407FB7"};
    for(unsigned tick=0;tick<50;++tick){
        const unsigned step=275+tick,phase=tick%25;const auto prior=session.Calendar();const auto priorCounters=session.State().census.scanTotals;
        const auto unchanged=[&](){const auto now=session.Calendar();return now.steps==prior.steps&&now.phase==prior.phase&&now.year==prior.year&&now.month==prior.month&&now.season==prior.season;};
        session.Heartbeat();auto result=session.TryAdvance(env);std::uint64_t operation=0;unsigned callbacks=0;bool pausedTick=false;
        while(result.status==AdvanceStatus::NeedsCallback){
            CHECK(++callbacks<300&&unchanged()&&session.State().census.scanTotals==priorCounters&&!result.completed);
            if(result.callback){const auto c=*result.callback;CHECK(phase==0&&c.step==step&&c.id>lastCallback&&!result.growthCallback);lastCallback=c.id;if(!operation)operation=c.operationId;CHECK(operation==c.operationId);CHECK(session.ClaimCallback(c.id,error));++phase0Callbacks;
                CHECK(c.kind==Phase0CallbackKind::Outer||c.kind==Phase0CallbackKind::Finance||c.kind==Phase0CallbackKind::Annual);
                if(!pausedOuter){session.SetSpeed(Speed::Pause);pausedOuter=pausedTick=true;}
                CHECK(unchanged()&&session.State().census.scanTotals==priorCounters);CHECK(session.ResolveCallback(c.id,error));CHECK(unchanged()&&session.State().census.scanTotals==priorCounters);result=session.TryAdvance(env);
            }else if(result.growthCallback){const auto c=*result.growthCallback;CHECK(phase==10&&c.step==step&&c.id>lastCallback);lastCallback=c.id;if(!operation)operation=c.operationId;CHECK(operation==c.operationId);CHECK(session.ClaimGrowthCallback(c.id,error));++growthCallbacks;
                if(c.kind==GrowthCallbackKind::Center){CHECK(c.location&&(*c.location==std::array<std::int16_t,2>{5,7}));session.GrowthCallbackCity(c.id).xbld[5*128+7]=0;session.SetSpeed(Speed::Pause);pausedGrowth=pausedTick=true;}
                else CHECK(c.kind==GrowthCallbackKind::Entry||c.kind==GrowthCallbackKind::Tail);
                CHECK(unchanged()&&session.State().census.scanTotals==priorCounters);CHECK(session.ResolveGrowthCallback(c.id,error));CHECK(unchanged()&&session.State().census.scanTotals==priorCounters);result=session.TryAdvance(env);
            }else CHECK(false);
        }
        if(!result.completed)std::fprintf(stderr,"month step%u phase%u: %s\n",step,phase,result.error.c_str());CHECK(result.completed&&result.status==AdvanceStatus::Advanced&&result.step==step&&result.phase==phase&&result.call==calls[phase]);phases.push_back(result.phase);
        const auto calendar=session.Calendar();CHECK(calendar.steps==step&&calendar.phase==phase&&calendar.year==1950+step/300&&calendar.month==(step/25)%12&&calendar.season==((calendar.month+1)%12)/3);CHECK(result.calendarChanged==(phase==0));
        CHECK(!session.PendingGrowthCallback()&&!session.PendingPhase0Callback()&&!session.PendingGrowthOperationId()&&!session.PendingPhase0OperationId()&&!session.PendingChoice());
        if(pausedTick){CHECK(session.CurrentSpeed()==Speed::Pause&&session.TryAdvance(env).status==AdvanceStatus::Paused&&session.Calendar().steps==step);session.SetSpeed(Speed::Cheetah);}
        CHECK(session.TryAdvance(env).status==AdvanceStatus::NotDue&&session.Calendar().steps==step);
        if(phase==0){CHECK(callbacks>0);CHECK((session.State().census.scanTotals==std::array<std::uint32_t,8>{}));accumulated.fill(0);for(auto& row:contributions)row.fill(0);
            // Only known singleton fixture buildings contribute. Class/state
            // lookup determines next month's occupied vs abandoned buckets;
            // no growth decision or random branch is duplicated here.
            for(const auto& s:samples){const auto id=session.City().xbld[s.x*128+s.y];CHECK(id>=0x70&&id<=0xc5&&rules->growthClasses[id-0x70]==1);const auto state=rules->states[id-0x70];CHECK(state==0||state==2);const auto offset=(s.x%4)*4+s.y%4;contributions[offset][state==2?7:s.zone]+=rules->scanWeights[1];}
            if(tick==0)for(unsigned offset=0;offset<16;++offset)CHECK(contributions[offset][7]==(offset+1)*rules->scanWeights[1]);
        }else if(phase>=3&&phase<=18){for(unsigned i=0;i<8;++i)accumulated[i]+=contributions[phase-3][i];CHECK(result.growthEffects.tiles==1024&&session.State().census.scanTotals==accumulated);}
        else if(phase<21)CHECK(session.State().census.scanTotals==accumulated);
        else{auto finalized=accumulated;unsigned units=0;for(unsigned i=1;i<=6;++i)units+=accumulated[i];finalized[0]=units;CHECK(session.State().census.scanTotals==finalized&&session.State().census.population==units*10&&session.State().census.period);for(unsigned sector=0;sector<3;++sector)CHECK(session.State().census.period->sectorUnits[sector]==accumulated[1+sector*2]+accumulated[2+sector*2]);if(phase==21){const auto abandonedPercent=accumulated[7]*100/(units+accumulated[7]+1);CHECK(abandonedPercent>0&&session.State().support.native004B31F8==abandonedPercent&&session.State().graphHistory[12][0]==static_cast<std::int32_t>(abandonedPercent));CHECK(session.State().graphHistory[0][0]==static_cast<std::int32_t>(units*10));}}
    }
    CHECK(phases.size()==50&&phase0Callbacks>0&&growthCallbacks==3&&pausedOuter&&pausedGrowth);return 0;
}
