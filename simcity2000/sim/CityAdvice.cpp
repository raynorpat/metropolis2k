#include "sim/CityAdvice.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <limits>
#include <utility>
namespace sc2k::sim {
namespace {
std::int32_t Signed(std::uint32_t bits)
{
    return bits<=static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max())?
        static_cast<std::int32_t>(bits):-1-static_cast<std::int32_t>(std::numeric_limits<std::uint32_t>::max()-bits);
}
std::int32_t Subtract(std::int32_t a,std::int32_t b)
{
    return Signed(static_cast<std::uint32_t>(a)-static_cast<std::uint32_t>(b));
}
}
bool UpdateCityAdvice(SimulationState& state,Random& random,
    const std::optional<CityAdviceTables>& tables,const NoticeInsertionInputs& notices,
    CityAdviceEffects& effects,std::string& error)
{
    CityAdviceEffects output;Random next(random.State());
    const auto offset=Signed(state.feedback.native004B20C4)/12;
    if(state.weather.condition>=9){
        if(state.weather.condition>11){error="City advice weather resource index is outside the verified interval";return false;}
        if(!tables){error="Original city advice resource tables are unavailable";return false;}
        output.code=-2;output.statusResource=tables->severeWeatherResources[state.weather.condition-9];
    }else{
        if(!state.utilities){error="City advice requires initialized utilities";return false;}
        const auto& utilities=*state.utilities;const auto population=state.census.population;
        const auto count=[&](unsigned id){return static_cast<int>(state.buildingTileCounts[id]);};
        const auto amount=[&](unsigned id){return state.accounts[id].amount;};
        const auto populationSupport=static_cast<std::uint32_t>(count(0xe9))+static_cast<std::uint32_t>(count(0xed))+
            static_cast<std::uint32_t>(amount(10));
        const auto per20000=population/20000;
        if(utilities.powerMetric>=99)output.code=0;
        else if(population/100>=populationSupport)output.code=1;
        else if(population<1000)output.code=-1;
        else if(per20000>=static_cast<std::uint32_t>(count(0xd2)/9+count(0xd8)/16))output.code=2;
        else if(per20000>=static_cast<std::uint32_t>(count(0xd3)/9))output.code=3;
        else if(utilities.waterMetric>=99)output.code=4;
        else if(population<3000)output.code=-1;
        else if(population/25000>=static_cast<std::uint32_t>(count(0xd1)/9))output.code=5;
        else if(per20000>=static_cast<std::uint32_t>(count(0xd6)/9))output.code=6;
        else if(population<8000)output.code=-1;
        else if(count(0xe0)+state.native004B2FF0<Subtract(amount(2),offset)/10000)
            output.code=state.support.native004B20C0!=0||state.support.native004B3FF8!=0?7:13;
        else if(count(0xdd)+count(0xde)+utilities.markedTransportTiles<Subtract(amount(1),offset)/2000){
            if(!state.availability.initialized){error="City advice requires initialized availability for the transport branch";return false;}
            output.code=(state.availability.masks[8]&2)!=0?8:14;
        }else if(count(0xd5)/3+count(0xd7)+count(0xda)+count(0xf8)<Subtract(amount(0),offset*2)/1000){
            output.code=static_cast<std::int16_t>(9+(next.Crt()&3));output.crtDraws=1;
        }
        if(output.code>=0){
            if(!tables){error="Original city advice resource tables are unavailable";return false;}
            output.statusResource=tables->resources[output.code];
        }
    }
    auto messages=state.messages;
    if(output.code>=0&&!InsertNotice(messages,notices,static_cast<std::int16_t>(output.code+46),0,error))return false;
    state.messages=std::move(messages);random=next;effects=output;error.clear();return true;
}
}
