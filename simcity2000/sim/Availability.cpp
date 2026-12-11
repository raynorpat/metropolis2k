#include "sim/Availability.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <memory>
#include <utility>

namespace sc2k::sim {
AvailabilitySetterEffects SetAvailabilityFeature(SimulationState& state,
    std::int16_t feature,std::int32_t enabled)
{
    AvailabilitySetterEffects effects;
    const auto raw=state.controls.milestoneIndex;
    const int milestone=raw<32768u?int(raw):int(raw)-65536;
    if(feature==4&&(milestone<6||state.availability.unlockedGroupCount==0))return effects;
    auto& mask=state.availability.masks[5];const auto before=mask;
    const auto bit=1u<<(static_cast<std::uint16_t>(feature)&31u);
    const auto after=enabled!=0?before|bit:before&~bit;
    const auto request=[&](AvailabilitySetterEffectKind kind){effects.events[effects.count++]={kind,mask};};
    if(enabled==0){request(AvailabilitySetterEffectKind::Selection21);request(AvailabilitySetterEffectKind::Menu);}
    if((before==0)!=(after==0))request(AvailabilitySetterEffectKind::Mark5);
    mask=after;request(AvailabilitySetterEffectKind::Menu);return effects;
}
bool RefreshAvailability(SimulationState& state,const std::optional<AvailabilityMasks>& base,
                         AvailabilityRefreshEffects& effects,std::string& error)
{
    if(!state.InitializeAvailability(base,error))return false;
    AvailabilityRefreshEffects candidate{1,false}; // Outer0045A5E2 menu call.
    const auto setter=SetAvailabilityFeature(state,4,1);
    for(unsigned i=0;i<setter.count;++i){
        if(setter.events[i].kind==AvailabilitySetterEffectKind::Mark5)candidate.markToolbarItem5=true;
        else if(setter.events[i].kind==AvailabilitySetterEffectKind::Menu)++candidate.menuRefreshCount;
    }
    effects=candidate;error.clear();return true;
}
bool UpdateScheduledUnlocks(SimulationState& state,Random& random,std::int16_t baseYear,
    std::int16_t elapsedYears,const NoticeInsertionInputs& notices,UnlockEffects& effects,std::string& error)
{
    auto candidate=std::make_unique<SimulationState>(state);Random next(random.State());UnlockEffects output;
    if((next.Crt()&7u)==0){
        const int currentYear=int(baseYear)+int(elapsedYears);
        for(unsigned i=0;i<candidate->availability.years.size();++i){
            const int year=candidate->availability.years[i];
            if(year==0||year>currentYear)continue;
            if(!InsertNotice(candidate->messages,notices,i<7?4:5,static_cast<std::uint8_t>(i<7?i:i-7),error))return false;
            candidate->availability.years[i]=0;
            if(!RefreshAvailability(*candidate,OriginalAvailabilityMasks(),output.presentation,error))return false;
            output.index=i;break;
        }
    }
    state=std::move(*candidate);random=next;effects=output;error.clear();return true;
}
}
