#pragma once
#include "sim/CityModel.h"
#include <memory>

namespace sc2k::sim {
struct Landscape {
    int hills=12, water=5, trees=15;
    bool coast=false, river=true;
};
enum class MapBrush { Raise, Lower, Stretch, Level, SeaUp, SeaDown, Water, Stream, Tree, Forest };
std::unique_ptr<CityModel> GenerateMap(const Landscape&, unsigned seed);
void ConfigureCity(CityModel&, const std::string& name, int year, int difficulty, unsigned seed);
bool PaintMap(CityModel&, MapBrush, int x, int y, int target, unsigned seed);
}
