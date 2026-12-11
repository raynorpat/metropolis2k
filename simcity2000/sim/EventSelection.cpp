#include "sim/EventSelection.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
namespace sc2k::sim {
namespace {
int Signed32(std::uint32_t value)
{
    return value<=0x7fffffffu?static_cast<int>(value):-1-static_cast<int>(0xffffffffu-value);
}
int Word(int value)
{
    const auto bits=static_cast<std::uint16_t>(value);
    return bits<32768?int(bits):int(bits)-65536;
}
}
bool UpdateEventSelection(const CityModel& city,SimulationState& state,Random& random,
    EventSelectionRuntime& runtime,std::int32_t elapsedSteps,const std::optional<EventDivisors>& divisors,
    EventSelectionEffects& effects,std::string& error)
{
    Random next(random.State());auto location=runtime;auto pending=state.events.pending;EventSelectionEffects output;
    const auto commit=[&](){state.events.pending=pending;runtime=location;random=next;effects=output;error.clear();return true;};
    const auto crt=[&](){++output.crtDraws;return int(next.Crt());};
    const auto feedback=[&](){++output.feedbackDraws;return int(next.Feedback(10));};
    const auto queue=[&](unsigned type){pending=static_cast<std::uint16_t>(type);output.queued=pending;};
    const auto uniform=[&](){const int y=crt()%126+1,x=crt()%126+1;location={x,y};};
    const auto centered=[&](int offset){const int y=Word((crt()&31)+state.viewport.centreY-offset);
        const int x=Word((crt()&31)+state.viewport.centreX-offset);location={x,y};};
    if(state.settings.eventSuppression!=0||pending!=0)return commit();
    const int difficulty=Word(state.controls.difficulty);
    if(difficulty<0||difficulty>=4){error="Event difficulty index is outside the verified interval";return false;}
    if(!divisors){error="Original event divisors are unavailable";return false;}
    const int divisor=(*divisors)[difficulty];
    if(elapsedSteps/25<divisor)return commit();
    const int chanceValue=crt();
    if(divisor==0){error="Event selection reached a zero native divisor";return false;}
    const int chance=chanceValue%divisor;
    if(state.weather.condition==10&&state.support.native004B20C0!=0&&chance<15){queue(16);return commit();}
    if(state.weather.condition==11&&chance<15){queue(7);uniform();return commit();}
    if(chance!=0)return commit();
    const auto type=static_cast<unsigned>(crt()%19);
    switch(type){
    case 1:
        if(int(state.weather.supportA)<(crt()&127)+127)return commit();
        uniform();break;
    case 14:
        if(state.weather.condition<9)return commit();
        [[fallthrough]];
    case 2:
        if((state.support.native004B3FF8==0&&state.support.native004B20C0==0)||state.weather.condition<3)return commit();
        uniform();break;
    case 13:
        if(state.census.population<30000)return commit();
        [[fallthrough]];
    case 3:
        if(Signed32(state.support.native004B31F8)<10||state.weather.supportA<170)return commit();
        centered(16);break;
    case 4:{
        if(!city.xplt){error="Pollution event selection requires retained XPLT";return false;}
        location.x=-1;unsigned peak=0;std::optional<EventSelectionRuntime> chosen;
        for(int x=0;x<64;++x)for(int y=0;y<64;++y){
            const auto score=(*city.xplt)[static_cast<unsigned>(x*64+y)];
            if(score>=150&&score>peak&&feedback()==0){
                peak=score;const int candidateX=feedback()-5+x*2,candidateY=feedback()-5+y*2;
                chosen=EventSelectionRuntime{candidateX,candidateY};
            }
        }
        if(!chosen){error="Pollution event selection reads uninitialized native coordinates without an accepted cell";return false;}
        if(chosen->x<0||chosen->x>=128||chosen->y<0||chosen->y>=128)return commit();
        location=*chosen;break;
    }
    case 6:uniform();break;
    case 7:
        if(state.weather.condition<8)return commit();
        uniform();break;
    case 8:
        if(state.census.population<45000)return commit();
        centered(15);break;
    case 9:
        if(state.buildingTileCounts[0xcb]==0)return commit();
        break;
    case 10:
        if(state.buildingTileCounts[0xcd]==0)return commit();
        break;
    case 15:
        if(state.accounts[2].amount<10000)return commit();
        centered(15);break;
    case 16:
        if(state.weather.condition<8||state.support.native004B20C0==0)return commit();
        break;
    case 18:
        if(state.buildingTileCounts[0xdd]==0)return commit();
        uniform();break;
    default:return commit();
    }
    queue(type);return commit();
}
}
