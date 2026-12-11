#include "sim/Advisories.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <utility>

namespace sc2k::sim {
namespace {
std::int32_t Signed(std::uint32_t v){return v<=0x7fffffffu?static_cast<std::int32_t>(v):-1-static_cast<std::int32_t>(0xffffffffu-v);}
}
bool UpdateAdvisories(SimulationState& state,Random& random,const AdvisoryInputs& inputs,std::string& error)
{
    auto messages=state.messages;Random next(random.State());
    if(!AgeNotices(messages,inputs.decayRates,inputs.insertion.resourcesUnavailable,error))return false;
    const auto notice=[&](int id,unsigned parameter){
        return InsertNotice(messages,inputs.insertion,static_cast<std::int16_t>(id),static_cast<std::uint8_t>(parameter),error);
    };
    if(!notice(1,0))return false;
    const auto choice=next.Crt()%6;
    if(choice==0){
        if((next.Crt()&3u)==0&&!notice(6,0))return false;
        if((next.Crt()&3u)==0&&!notice(7,state.regionalDemand.controlB))return false;
    }
    else if(!notice(10+choice,0))return false;
    if(state.buildingTileCounts[0xd7]>0){
        const auto sector=next.Crt()%5;
        if((state.feedback.sectorMask&(1u<<sector))!=0&&!notice(8,sector))return false;
    }
    const unsigned graphIndices[]={4,5,7};const int bad[]={17,18,16},good[]={62,63,61};
    for(unsigned i=0;i<3;++i){
        const auto value=state.graphHistory[graphIndices[i]][0];
        if(static_cast<int>(next.Crt()&127u)<value&&!notice(bad[i],0))return false;
        if(static_cast<int>(next.Crt()&15u)>value&&!notice(good[i],0))return false;
    }
    const auto abandoned=Signed(state.support.native004B31F8);
    if(static_cast<int>(next.Crt()&63u)<abandoned&&!notice(21,0))return false;
    if(static_cast<int>(next.Crt()&3u)>abandoned&&!notice(66,0))return false;
    const auto supportA=state.demographics.selectedSupportAverageA;
    const auto drawA=next.Crt()%80u;
    if(supportA<80u){if(drawA>supportA&&!notice(19,0))return false;}
    else if(drawA<supportA-80u&&!notice(64,0))return false;
    const auto supportB=state.demographics.selectedSupportAverageB;
    const auto drawB=next.Crt()%60u;
    if(supportB<60u){if(drawB>supportB&&!notice(20,0))return false;}
    else if(drawB<supportB-60u&&!notice(65,0))return false;
    state.messages=std::move(messages);random=next;error.clear();return true;
}
}
