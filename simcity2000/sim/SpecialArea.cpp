#include "sim/SpecialArea.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <memory>
#include <utility>

namespace sc2k::sim {
namespace {
std::int16_t Word(unsigned v)
{
    v&=65535u;return static_cast<std::int16_t>(v<32768u?int(v):int(v)-65536);
}
}
bool ResolveSpecialAreaOffer(CityModel& city,SimulationState& state,Random& random,
    std::uint32_t answer,SpecialAreaEffects& effects,std::string& error)
{
    if(answer==7){state.availability.specialAreaState=1;effects={};error.clear();return true;}
    if(!city.xund){error="Special-area reservation requires retained XUND";return false;}
    auto candidate=std::make_unique<CityModel>(city);
    auto metadata=std::make_unique<SimulationState>(state);Random next(random.State());SpecialAreaEffects output;
    const auto event=[&](SpecialAreaEffectKind kind,int first,int second=0){
        output.items[output.count++]={kind,static_cast<std::int16_t>(first),static_cast<std::int16_t>(second)};
    };
    const auto eligible=[&](unsigned index){
        return candidate->xbld[index]<13&&candidate->xter[index]==0&&(candidate->xbit[index]&4)==0;
    };
    const auto reserve=[&](unsigned index){
        auto& count=metadata->buildingTileCounts[candidate->xbld[index]];
        count=Word(static_cast<unsigned>(count)-1u);
        candidate->xzon[index]=static_cast<std::uint8_t>((candidate->xzon[index]&0xf7u)|7u);
        ++metadata->census.sectorCounts[0];
    };
    unsigned x=0,y=0,height=0,total=0,matching=0;
    for(unsigned attempt=0;attempt<24;++attempt){
        x=next.Game(119);y=next.Game(119);height=candidate->altm[x*128+y]&31u;total=matching=0;
        for(unsigned a=x;a<x+8;++a)for(unsigned b=y;b<y+8;++b){
            const unsigned index=a*128+b;
            if(eligible(index)){++total;if((candidate->altm[index]&31u)==height)++matching;}
        }
        if(total>=40)break; // Count gate, not the same-height count.
    }
    if(matching>=40){
        metadata->availability.specialAreaState=static_cast<std::uint8_t>(total==matching?3:2);
        event(SpecialAreaEffectKind::Message,total==matching?0xf2:0xf1);
        for(unsigned a=x;a<x+8;++a)for(unsigned b=y;b<y+8;++b){const unsigned index=a*128+b;
            // Original uses the origin's XUND for every candidate tile and
            // does not repeat the same-height test during reservation.
            if(eligible(index)&&(candidate->xzon[index]&15u)==0&&(*candidate->xund)[x*128+y]==0)reserve(index);
        }
        event(SpecialAreaEffectKind::Center,x+4,y+4);
    }else{
        std::array<std::pair<unsigned,unsigned>,6> sites{};unsigned count=0;
        if(total<40){
            for(unsigned attempt=0;attempt<40&&count<6;++attempt){
                x=next.Game(124);y=next.Game(124);unsigned valid=0;
                for(unsigned a=x;a<x+3;++a)for(unsigned b=y;b<y+3;++b){const unsigned index=a*128+b;
                    if(eligible(index)&&(candidate->altm[index]&31u)==height&&
                       (candidate->xzon[index]&15u)!=7&&(*candidate->xund)[x*128+y]==0)++valid;
                }
                if(valid==9)sites[count++]={x,y};
            }
        }
        if(count==6){
            metadata->availability.specialAreaState=5;
            // Collect first, then reserve all six; no deduplication or new
            // eligibility test after earlier sites change overlapping zones.
            for(const auto& site:sites)for(unsigned a=site.first;a<site.first+3;++a)
                for(unsigned b=site.second;b<site.second+3;++b)reserve(a*128+b);
            event(SpecialAreaEffectKind::Center,sites.back().first,sites.back().second);
            event(SpecialAreaEffectKind::Message,0xf4);
        }else{
            metadata->availability.specialAreaState=1;event(SpecialAreaEffectKind::Message,0x19b);
        }
    }
    city=std::move(*candidate);state=std::move(*metadata);random=next;effects=output;error.clear();return true;
}
}
