#include "sim/Notices.h"
#include "sim/SimulationState.h"
#include <utility>

namespace sc2k::sim {
namespace {
int SignedShort(std::uint16_t value){return value<32768u?int(value):int(value)-65536;}
}
bool AgeNotices(MessageHistory& messages,const std::optional<NoticeDecayRates>& rates,
                std::uint32_t resourcesUnavailable,std::string& error)
{
    if(resourcesUnavailable!=0){error.clear();return true;}
    if(!rates){error="Notice decay rates are unavailable";return false;}
    auto candidate=messages;auto& notices=candidate.notices;
    for(unsigned i=0;i<7;++i){
        const int id=SignedShort(notices[i].words[0]);
        if(id<0||static_cast<unsigned>(id)>=rates->size()){
            error="Notice decay index is outside the verified original interval";return false;
        }
        const int decay=(*rates)[id],priority=SignedShort(notices[i].words[1]);
        notices[i].words[1]=decay<priority?static_cast<std::uint16_t>(priority-decay):0;
    }
    // Native nested swaps can reorder ties through an intervening larger
    // priority. A stable sort would produce different notice records.
    for(unsigned i=0;i<6;++i)for(unsigned j=i+1;j<7;++j)
        if(SignedShort(notices[i].words[1])<SignedShort(notices[j].words[1]))std::swap(notices[i],notices[j]);
    messages=std::move(candidate);error.clear();return true;
}
}
