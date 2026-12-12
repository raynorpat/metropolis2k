#pragma once

#include "sim/CityModel.h"

namespace sc2k::render {

// 0042FB8D dispatch order. Growth exposes both the raw byte and its trend.
enum class DataLayer {
    Off, Traffic, Population, Growth, Crime, Police, Pollution, LandValue,
    Fire, Power, Water, GrowthTrend
};

struct DataBand {
    int last; // inclusive upper bound, or utility category 0..2
    int sprite; // before zoom offset
    const char* label;
};

struct DataLegend {
    const char* name;
    const DataBand* bands;
    int count;
};

DataLegend Legend(DataLayer layer);
std::optional<int> DataSprite(const sim::CityModel& city, DataLayer layer, int x, int y);

}
