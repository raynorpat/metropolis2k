#pragma once
#include <cstdint>
#include <string>
namespace sc2k::sim {
struct WeatherState;
class Random;
// Native00459181..004591FF. Season comes from the live clock. The native
// lookup combines signed16 season and saved condition into one row; accept
// verified row aliases, reject out-of-table access without advancing CRT.
bool UpdateWeather(WeatherState& weather,Random& random,std::int16_t season,std::string& error);
}
