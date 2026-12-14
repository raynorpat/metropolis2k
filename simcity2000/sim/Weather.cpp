#include "sim/Weather.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"

namespace sc2k::sim {
bool UpdateWeather(WeatherState& weather,Random& random,std::int16_t season,std::string& error)
{
    const auto tables=OriginalWeatherTables();
    if(!tables){error="Original weather tables are unavailable";return false;}
    const int row=int(season)*12+weather.condition;
    if(row<0||row>=48){error="Weather transition row is outside the verified original interval";return false;}
    Random next(random.State());WeatherState candidate=weather;
    const auto condition=tables->transitions[static_cast<unsigned>(row)*8+(next.Crt()&7u)];
    if(condition>=tables->supportA.size()){
        error="Weather support index is outside the verified original interval";return false;
    }
    candidate.condition=condition;
    candidate.supportA=static_cast<std::uint8_t>((unsigned(weather.supportA)+tables->supportA[condition])/2u);
    candidate.supportB=static_cast<std::uint8_t>((unsigned(weather.supportB)+tables->supportB[condition])/2u);
    candidate.supportC=static_cast<std::uint8_t>((unsigned(weather.supportC)+tables->supportC[condition])/2u);
    weather=candidate;random=next;error.clear();return true;
}
}
