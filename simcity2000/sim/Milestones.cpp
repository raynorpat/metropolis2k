#include "sim/Milestones.h"
#include "sim/SpecialArea.h"
#include "sim/Availability.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <memory>
#include <utility>

namespace sc2k::sim {
bool UpdateMilestoneProgression(CityModel& city,SimulationState& state,Random& random,
    std::uint32_t answer,const NoticeInsertionInputs& notices,MilestoneEffects& effects,std::string& error)
{
    const auto tables=OriginalMilestoneThresholds();
    if(!tables){error="Original milestone thresholds are unavailable";return false;}
    const auto raw=state.controls.milestoneIndex;const int index=raw<32768u?int(raw):int(raw)-65536;
    if(index<0||static_cast<unsigned>(index)>=tables->size()){
        error="Milestone index is outside the verified original interval";return false;
    }
    const auto threshold=(*tables)[static_cast<unsigned>(index)];
    if(threshold==0||threshold>=state.census.population){effects={};error.clear();return true;}
    auto candidate=std::make_unique<CityModel>(city);auto metadata=std::make_unique<SimulationState>(state);
    Random next(random.State());MilestoneEffects output;output.oldIndex=raw;
    const auto event=[&](MilestoneEffectKind kind,int first=0,int second=0){
        output.events[output.count++]={kind,static_cast<std::int16_t>(first),static_cast<std::int16_t>(second),
                                      metadata->availability.masks[5],metadata->controls.milestoneIndex};
    };
    const auto availabilityEvent=[&](MilestoneEffectKind kind,std::uint32_t mask){
        event(kind);output.events[output.count-1].mask5=mask;
    };
    event(MilestoneEffectKind::Cursor,24);
    ++metadata->controls.milestoneIndex;
    if(!InsertNotice(metadata->messages,notices,3,static_cast<std::uint8_t>(raw),error))return false;
    event(MilestoneEffectKind::NewspaperMenu);
    const auto current=metadata->controls.milestoneIndex;
    if(current<4||current==5){
        const auto setter=SetAvailabilityFeature(*metadata,static_cast<std::int16_t>(current==5?3:current-1),1);
        for(unsigned i=0;i<setter.count;++i){const auto& request=setter.events[i];
            const auto kind=request.kind==AvailabilitySetterEffectKind::Mark5?MilestoneEffectKind::Mark5:
                request.kind==AvailabilitySetterEffectKind::Menu?MilestoneEffectKind::Menu:MilestoneEffectKind::Selection21;
            availabilityEvent(kind,request.mask5);
        }
    }else if(current==4){
        SpecialAreaEffects special;
        if(!ResolveSpecialAreaOffer(*candidate,*metadata,next,answer,special,error))return false;
        for(unsigned i=0;i<special.count;++i){const auto& request=special.items[i];
            event(request.kind==SpecialAreaEffectKind::Message?MilestoneEffectKind::Message:MilestoneEffectKind::Center,
                  request.first,request.second);
        }
    }
    const auto beforeRefresh=metadata->availability.masks[5];AvailabilityRefreshEffects refresh;
    if(!RefreshAvailability(*metadata,OriginalAvailabilityMasks(),refresh,error))return false;
    if(refresh.markToolbarItem5)availabilityEvent(MilestoneEffectKind::Mark5,beforeRefresh);
    for(unsigned i=0;i<refresh.menuRefreshCount;++i)event(MilestoneEffectKind::Menu);
    event(MilestoneEffectKind::NewspaperMenu);event(MilestoneEffectKind::Cursor,0);
    city=std::move(*candidate);state=std::move(*metadata);random=next;effects=output;error.clear();return true;
}
}
