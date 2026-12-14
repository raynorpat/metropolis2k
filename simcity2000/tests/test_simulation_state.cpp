#include "data/CityFile.h"
#include "sim/SimulationState.h"

#include <climits>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>

#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "FAIL state:%d: %s\n", __LINE__, #condition); return 1; } } while (0)

namespace {
void Word(sc2k::sim::CityModel& city, std::size_t index, std::uint32_t value)
{
    for (int byte = 3; byte >= 0; --byte) {
        city.misc[index * 4 + byte] = static_cast<std::uint8_t>(value);
        value >>= 8;
    }
}

void ValidClock(sc2k::sim::CityModel& city)
{
    Word(city, 0, 0x122);
    Word(city, 3, 1950);
    Word(city, 4, 9610);
    Word(city, 1019, 4);
}

int FiscalDecode()
{
    sc2k::sim::CityModel city;
    ValidClock(city);
    Word(city, 5, 0xfffffff9u); // -7 currency units
    Word(city, 6, 2);
    Word(city, 388, 0xabcd0004u); // native signed16 narrowing
    Word(city, 389, 0x1234ffffu);
    Word(city, 437, 0x8000u); // final unused record still retained
    for (unsigned account = 0; account < 16; ++account) {
        const auto start = 479 + account * 27;
        Word(city, start, static_cast<std::uint32_t>(-1000 - static_cast<int>(account)));
        Word(city, start + 1, 7 + account);
        Word(city, start + 2, 0x80000000u + account);
        for (unsigned month = 0; month < 12; ++month) {
            Word(city, start + 3 + month * 2,
                 static_cast<std::uint32_t>(-1 - static_cast<int>(account * 100 + month)));
            Word(city, start + 4 + month * 2, 1000 + account * 100 + month);
        }
    }
    const auto snapshot = city.misc;
    sc2k::sim::SimulationState state;
    std::string error;
    CHECK(state.Load(city, error));
    CHECK(error.empty());
    CHECK(state.controls.rememberedSpeed == 4); // Calendar/pacing ownership is tested by SimulationSession.
    CHECK(state.treasury == -7);
    CHECK(state.bondCount == 2);
    CHECK(state.bondInterestRates[0] == 4 && state.bondInterestRates[1] == -1);
    CHECK(state.bondInterestRates[49] == -32768);
    CHECK(state.bondInterestRateSum == 3);
    for (unsigned account = 0; account < 16; ++account) {
        const auto& value = state.accounts[account];
        CHECK(value.amount == -1000 - static_cast<int>(account));
        CHECK(value.rate == 7 + static_cast<int>(account));
        CHECK(value.accrual == INT_MIN + static_cast<int>(account));
        for (unsigned month = 0; month < 12; ++month) {
            CHECK(value.amountHistory[month] == -1 - static_cast<int>(account * 100 + month));
            CHECK(value.rateHistory[month] == 1000 + static_cast<int>(account * 100 + month));
        }
    }
    CHECK(city.misc == snapshot);
    return 0;
}

int LimitsAndTransactionalLoad()
{
    sc2k::sim::CityModel city;
    ValidClock(city);
    sc2k::sim::SimulationState state;
    std::string error;
    for (const auto bits : {0x80000000u, 0x7fffffffu}) {
        Word(city, 5, bits);
        CHECK(state.Load(city, error));
        CHECK(state.treasury == (bits == 0x80000000u ? INT_MIN : INT_MAX));
    }
    Word(city, 5, 123);
    Word(city, 6, 50);
    Word(city, 479, 77);
    Word(city, 480, 91);
    Word(city, 481, 1234);
    Word(city, 505, 88); // account0's final rate-history entry
    for (unsigned record = 0; record < 50; ++record) Word(city, 388 + record, 0x8000);
    CHECK(state.Load(city, error));
    CHECK(state.bondCount == 50 && state.bondInterestRateSum == -1638400);
    for (const auto badCount : {51u, 0xffffffffu}) {
        Word(city, 6, badCount);
        Word(city, 5, 999);
        Word(city, 388, 1);
        Word(city, 479, 999);
        CHECK(!state.Load(city, error));
        CHECK(!error.empty());
        CHECK(state.treasury == 123 && state.bondCount == 50);
        CHECK(state.bondInterestRateSum == -1638400);
        CHECK(state.bondInterestRates[0] == -32768 && state.bondInterestRates[49] == -32768);
        CHECK(state.accounts[0].amount == 77 && state.accounts[0].rate == 91);
        CHECK(state.accounts[0].accrual == 1234 && state.accounts[0].rateHistory[11] == 88);
        CHECK(state.controls.rememberedSpeed == 4); // Failed reload pacing is checked at its session owner.
    }
    Word(city, 6, 0);
    Word(city, 0, 0);
    CHECK(!state.Load(city, error));
    CHECK(state.treasury == 123);
    return 0;
}

int DemandInputs()
{
    sc2k::sim::CityModel city;
    ValidClock(city);
    // Marker-heavy maps do not reconstruct the independent native connection
    // counter: original load clears it, and only later edits change it.
    city.xtxt.emplace();city.xtxt->fill(0xfa);city.xbld.fill(0x19);
    sc2k::sim::SimulationState state;
    std::string error;
    CHECK(state.Load(city,error));
    CHECK(state.native004B2FF0==0);
    state.native004B2FF0=65535;
    state.RecountBuildingTiles(city);
    CHECK(state.native004B2FF0==65535);
    Word(city,6,51);
    CHECK(!state.Load(city,error));
    CHECK(state.native004B2FF0==65535);
    Word(city,6,0);
    CHECK(state.Load(city,error));
    CHECK(state.native004B2FF0==0);
    const auto tables=sc2k::sim::OriginalDemandTables();
    const auto regional=sc2k::sim::OriginalRegionalTables();
    const auto industry=sc2k::sim::OriginalIndustryTables();
    const auto weather=sc2k::sim::OriginalWeatherTables();
    const auto priorities=sc2k::sim::OriginalNoticePriorities();
    const auto decays=sc2k::sim::OriginalNoticeDecayRates();
#ifdef SC2K_DEMO_DIR
    CHECK(tables && regional && industry && weather);
    const auto assetDirectory=std::filesystem::path(SC2K_DEMO_DIR);
    const bool noticeInputPresent=std::filesystem::is_regular_file(assetDirectory/"DATA_USA.IDX") &&
        std::filesystem::is_regular_file(assetDirectory/"DATA_USA.DAT");
    CHECK(priorities.has_value()==noticeInputPresent);
    CHECK(decays.has_value()==noticeInputPresent);
    const auto hash=[](const auto& values) {
        std::uint32_t h=2166136261u;
        for(const auto& value:values) {
            unsigned char bytes[sizeof(value)];std::memcpy(bytes,&value,sizeof(value));
            for(auto byte:bytes)h=(h^byte)*16777619u;
        }
        return h;
    };
    // Full native byte fingerprints also prove emitted decimal double literals
    // round-trip through the C++ compiler, not just the Python extractor.
    CHECK(hash(tables->taxResponse)==0x13afd72au);
    CHECK(hash(tables->industryFactors)==0xd43cf1cbu);
    CHECK(hash(tables->coefficients)==0x75b61086u);
    CHECK(hash(regional->controlFactors)==0x1b3d68e0u);
    CHECK(hash(regional->coefficients)==0xd2b1e34bu);
    CHECK(hash(industry->targets)==0x395fcaebu);
    CHECK(hash(industry->coefficients)==0xd90a5bd5u);
    CHECK(hash(weather->transitions)==0x4bfbb3bau);
    CHECK(hash(weather->supportA)==0xb74a0a74u);
    CHECK(hash(weather->supportB)==0xdf8a42c0u);
    CHECK(hash(weather->supportC)==0x37f39dc8u);
    if(priorities)CHECK(hash(*priorities)==0xebfcb157u);
    if(decays)CHECK(hash(*decays)==0xf9e2923cu);
#else
    CHECK(!tables && !regional && !industry && !weather && !priorities && !decays);
#endif
    return 0;
}

int SettingsDecode()
{
    sc2k::sim::CityModel city;
    ValidClock(city);
    Word(city, 1000, 0x89abcdefu);
    for (unsigned i = 0; i < 7; ++i) Word(city, 1020 + i, 0x80000000u + i);
    Word(city, 1027, 0xabcdffffu);
    const auto snapshot = city.misc;
    sc2k::sim::SimulationState state;
    std::string error;
    CHECK(state.Load(city, error));
    CHECK(state.settings.policies == 0x89abcdefu);
    CHECK(state.settings.automaticBudget == 0x80000000u);
    CHECK(state.settings.autoGoto == 0x80000001u);
    CHECK(state.settings.sound == 0x80000002u);
    CHECK(state.settings.music == 0x80000003u);
    CHECK(state.settings.eventSuppression == 0x80000004u);
    CHECK(state.settings.newspaperSubscription == 0x80000005u);
    CHECK(state.settings.newspaperExtra == 0x80000006u);
    CHECK(state.settings.newspaperSelection == 0xffffu);
    CHECK(city.misc == snapshot);
    for (unsigned i = 0; i < 7; ++i) Word(city, 1020 + i, 0);
    Word(city, 1000, 0);
    Word(city, 1027, 0);
    Word(city, 6, 51);
    CHECK(!state.Load(city, error));
    CHECK(state.settings.policies == 0x89abcdefu);
    CHECK(state.settings.automaticBudget == 0x80000000u);
    CHECK(state.settings.newspaperExtra == 0x80000006u);
    CHECK(state.settings.newspaperSelection == 0xffffu);
    Word(city, 6, 0);
    CHECK(state.Load(city, error));
    CHECK(state.settings.policies == 0 && state.settings.automaticBudget == 0);
    CHECK(state.settings.autoGoto == 0 && state.settings.sound == 0 && state.settings.music == 0);
    CHECK(state.settings.eventSuppression == 0 && state.settings.newspaperSubscription == 0);
    CHECK(state.settings.newspaperExtra == 0 && state.settings.newspaperSelection == 0);
    return 0;
}

int CensusDecode()
{
    sc2k::sim::CityModel city;
    ValidClock(city);
    Word(city, 16, 0x80000000u);
    Word(city, 1035, 0xffffffffu);
    for (unsigned i = 0; i < 8; ++i) Word(city, 380 + i, 0x80000100u + i);
    Word(city, 454, 0xabcd8000u);
    Word(city, 455, 0x12347fffu);
    Word(city, 456, 0xffffu);
    Word(city, 457, 123); // not a fourth RCI demand value
    const auto snapshot = city.misc;
    sc2k::sim::SimulationState state;
    std::string error;
    CHECK(state.Load(city, error));
    CHECK(state.census.population == 0xffffffffu);
    CHECK(state.census.populationAccumulator == 0x80000000u);
    for (unsigned i = 0; i < 8; ++i) CHECK(state.census.scanTotals[i] == 0x80000100u + i);
    CHECK(state.census.demand[0] == -32768);
    CHECK(state.census.demand[1] == 32767 && state.census.demand[2] == -1);
    CHECK(city.misc == snapshot);
    Word(city, 16, 0);
    Word(city, 1035, 0);
    Word(city, 380, 0);
    Word(city, 454, 0);
    Word(city, 6, 51);
    CHECK(!state.Load(city, error));
    CHECK(state.census.population == 0xffffffffu);
    CHECK(state.census.populationAccumulator == 0x80000000u);
    CHECK(state.census.scanTotals[0] == 0x80000100u && state.census.demand[0] == -32768);
    Word(city, 6, 0);
    CHECK(state.Load(city, error));
    CHECK(state.census.population == 0 && state.census.populationAccumulator == 0);
    CHECK(state.census.scanTotals[0] == 0 && state.census.demand[0] == 0);
    return 0;
}

int IndustryDecode()
{
    sc2k::sim::CityModel city;
    ValidClock(city);
    for (unsigned i = 0; i < 11; ++i) {
        Word(city, 91 + i * 3, 0xabcd8000u + i);
        Word(city, 92 + i * 3, 0x12347fffu - i);
        Word(city, 93 + i * 3, 0x80000000u + i);
    }
    Word(city, 533 + 1, 19); // account2 rate is saved separately, not recalculated
    const auto snapshot = city.misc;
    sc2k::sim::SimulationState state;
    std::string error;
    CHECK(state.Load(city, error));
    for (unsigned i = 0; i < 11; ++i) {
        CHECK(state.industries[i].smoothedDemand == -32768 + static_cast<int>(i));
        CHECK(state.industries[i].taxRatePercent == 32767 - static_cast<int>(i));
        CHECK(state.industries[i].quantity == 0x80000000u + i);
    }
    CHECK(state.accounts[2].rate == 19);
    CHECK(city.misc == snapshot);
    Word(city, 91, 0);
    Word(city, 92, 0);
    Word(city, 93, 0);
    Word(city, 0, 0);
    CHECK(!state.Load(city, error));
    CHECK(state.industries[0].smoothedDemand == -32768);
    CHECK(state.industries[0].taxRatePercent == 32767);
    CHECK(state.industries[0].quantity == 0x80000000u);
    Word(city, 0, 0x122);
    CHECK(state.Load(city, error));
    CHECK(state.industries[0].smoothedDemand == 0 && state.industries[0].taxRatePercent == 0);
    CHECK(state.industries[0].quantity == 0);
    CHECK(state.industries[10].quantity == 0x8000000au);
    return 0;
}

int BuildingCounts()
{
    sc2k::sim::CityModel city;
    ValidClock(city);
    for (unsigned i = 0; i < 256; ++i) Word(city, 124 + i, 0xabcd8000u + i);
    Word(city, 124 + 128, 0x12347fffu);
    sc2k::sim::SimulationState state;
    std::string error;
    CHECK(state.Load(city, error));
    for (unsigned i = 0; i < 256; ++i)
        CHECK(state.buildingTileCounts[i] == (i == 128 ? 32767 : -32768 + static_cast<int>(i)));
    Word(city, 124, 9);
    Word(city, 6, 51);
    CHECK(!state.Load(city, error));
    CHECK(state.buildingTileCounts[0] == -32768 && state.buildingTileCounts[255] == -32513);
    for (std::size_t i = 0; i < city.xbld.size(); ++i)
        city.xbld[i] = static_cast<std::uint8_t>(i); // every ID occurs exactly64 times
    city.xzon[0] = 0x17;
    city.xzon.back() = 0xf7;
    city.xzon[1] = 0xa6;
    city.xzon[128] = 0x80;
    const auto buildings = city.xbld;
    const auto zones = city.xzon;
    state.RecountBuildingTiles(city);
    for (unsigned i = 0; i < 256; ++i)
        CHECK(state.buildingTileCounts[i] == (i == 0 || i == 255 ? 63 : 64));
    CHECK(city.xbld == buildings && city.xzon == zones);
    city.xzon.back() = 0x16;
    state.RecountBuildingTiles(city);
    CHECK(state.buildingTileCounts[0] == 63 && state.buildingTileCounts[255] == 64);
    city.xbld.fill(0);
    city.xzon.fill(0);
    state.RecountBuildingTiles(city);
    CHECK(state.buildingTileCounts[0] == 16384); // empty tiles count too
    for (unsigned i = 1; i < 256; ++i) CHECK(state.buildingTileCounts[i] == 0);
    return 0;
}

std::uint32_t CountHash(const sc2k::sim::SimulationState& state)
{
    std::uint32_t hash = 2166136261u;
    for (auto count : state.buildingTileCounts) {
        const auto bits = static_cast<std::uint16_t>(count);
        hash = (hash ^ (bits & 0xffu)) * 16777619u;
        hash = (hash ^ (bits >> 8)) * 16777619u;
    }
    return hash;
}

int WeatherDecode()
{
    sc2k::sim::CityModel city;
    ValidClock(city);
    Word(city, 24, 0x12345600u);
    Word(city, 25, 0xabcd01ffu);
    Word(city, 26, 0x80000080u);
    Word(city, 27, 0xffff000bu);
    const auto snapshot = city.misc;
    sc2k::sim::SimulationState state;
    std::string error;
    CHECK(state.Load(city, error));
    CHECK(state.weather.supportA == 0 && state.weather.supportB == 255);
    CHECK(state.weather.supportC == 128 && state.weather.condition == 11);
    CHECK(city.misc == snapshot);
    Word(city, 24, 0xff);
    Word(city, 25, 0);
    Word(city, 26, 0xff);
    Word(city, 27, 0xff);
    Word(city, 6, 51);
    CHECK(!state.Load(city, error));
    CHECK(state.weather.supportA == 0 && state.weather.supportB == 255);
    CHECK(state.weather.supportC == 128 && state.weather.condition == 11);
    Word(city, 6, 0);
    CHECK(state.Load(city, error));
    CHECK(state.weather.supportA == 255 && state.weather.supportB == 0);
    CHECK(state.weather.supportC == 255 && state.weather.condition == 255);
    // Assignment contract only: transition-index safety belongs to its future pass.
    return 0;
}

int GraphHistoryDecode()
{
    sc2k::sim::CityModel city;
    ValidClock(city);
    sc2k::sim::SimulationState state;
    std::string error;
    CHECK(state.Load(city, error));
    for (const auto& series : state.graphHistory)
        for (auto sample : series) CHECK(sample == 0);
    city.xgrp.emplace();
    for (unsigned i = 0; i < 16 * 52; ++i) {
        auto value = i % 2 ? 0x7fffffffu - i : 0x80000000u + i;
        if (i == 16 * 52 - 1) value = 0x7fffffffu;
        for (int byte = 3; byte >= 0; --byte) {
            (*city.xgrp)[i * 4 + byte] = static_cast<std::uint8_t>(value);
            value >>= 8;
        }
    }
    const auto raw = *city.xgrp;
    const auto misc = city.misc;
    CHECK(state.Load(city, error));
    for (unsigned series = 0; series < 16; ++series) {
        for (unsigned sample = 0; sample < 52; ++sample) {
            const auto i = series * 52 + sample;
            const auto expected = i == 16 * 52 - 1 ? INT_MAX
                : i % 2 ? INT_MAX - static_cast<int>(i) : INT_MIN + static_cast<int>(i);
            CHECK(state.graphHistory[series][sample] == expected);
        }
    }
    CHECK(*city.xgrp == raw && city.misc == misc);
    Word(city, 6, 51);
    city.xgrp->fill(0);
    CHECK(!state.Load(city, error));
    CHECK(state.graphHistory[0][0] == INT_MIN);
    CHECK(state.graphHistory[0][1] == INT_MAX - 1);
    CHECK(state.graphHistory[15][51] == INT_MAX);
    Word(city, 6, 0);
    city.xgrp.reset();
    CHECK(state.Load(city, error));
    for (const auto& series : state.graphHistory)
        for (auto sample : series) CHECK(sample == 0);
    CHECK(!city.xgrp); // runtime defaults do not invent a source chunk
    return 0;
}

std::uint32_t GraphHash(const sc2k::sim::SimulationState& state)
{
    std::uint32_t hash = 2166136261u;
    for (const auto& series : state.graphHistory) {
        for (auto sample : series) {
            const auto bits = static_cast<std::uint32_t>(sample);
            for (unsigned shift = 0; shift < 32; shift += 8)
                hash = (hash ^ ((bits >> shift) & 0xffu)) * 16777619u;
        }
    }
    return hash;
}

std::uint32_t MaximaHash(const sc2k::sim::GraphSeriesValues& maxima)
{
    std::uint32_t hash = 2166136261u;
    for (auto maximum : maxima) {
        const auto bits = static_cast<std::uint32_t>(maximum);
        for (unsigned shift = 0; shift < 32; shift += 8)
            hash = (hash ^ ((bits >> shift) & 0xffu)) * 16777619u;
    }
    return hash;
}

int GraphMaxima()
{
    sc2k::sim::SimulationState state;
    std::string error = "stale error";
    sc2k::sim::GraphSeriesValues minima;
    minima.fill(10);
    minima[0] = 5;
    minima[4] = minima[5] = INT_MIN;
    minima[6] = INT_MAX;
    state.graphHistory[0][51] = 20;
    state.graphHistory[1][0] = 999;
    state.graphHistory[2][10] = INT_MAX;
    state.graphHistory[3][51] = 1000;
    state.graphHistory[4].fill(-100);
    state.graphHistory[4][51] = -2;
    state.graphHistory[5].fill(INT_MIN);
    state.graphHistory[15][51] = 123;
    const auto history = state.graphHistory;
    CHECK(state.InitializeGraphMaxima(minima, error));
    CHECK(error.empty() && state.graphMaxima);
    for (unsigned i = 0; i < 4; ++i) CHECK((*state.graphMaxima)[i] == 20);
    CHECK((*state.graphMaxima)[4] == -2 && (*state.graphMaxima)[5] == INT_MIN);
    CHECK((*state.graphMaxima)[6] == INT_MAX && (*state.graphMaxima)[15] == 123);
    CHECK(state.graphHistory == history);
    const auto before = state.graphMaxima;
    CHECK(!state.InitializeGraphMaxima(std::nullopt, error));
    CHECK(!error.empty() && state.graphMaxima == before && state.graphHistory == history);
    sc2k::sim::CityModel city;
    ValidClock(city); // no XGRP: all native history samples start at0
    CHECK(state.Load(city, error));
#ifdef SC2K_DEMO_DIR
    CHECK(sc2k::sim::OriginalGraphMinima());
    CHECK(state.graphMaxima);
    CHECK(MaximaHash(*state.graphMaxima) == 0x24dfd0c9u); // native absent-XGRP capture
#else
    CHECK(!sc2k::sim::OriginalGraphMinima() && !state.graphMaxima);
#endif
    return 0;
}

std::uint32_t LabelHash(const sc2k::sim::SimulationState& state)
{
    std::uint32_t hash = 2166136261u;
    for (const auto& record : state.labels)
        for (auto byte : record) hash = (hash ^ byte) * 16777619u;
    return hash;
}

int LabelDecode()
{
    sc2k::sim::CityModel city;
    ValidClock(city);
    city.xlab.emplace();
    const std::uint8_t lengths[] = {0, 1, 23, 24, 255, 7};
    for (std::size_t record = 0; record < 256; ++record) {
        const auto start = record * 25;
        for (std::size_t byte = 0; byte < 25; ++byte)
            (*city.xlab)[start + byte] = static_cast<std::uint8_t>(record + byte * 17);
        (*city.xlab)[start] = lengths[record % 6];
    }
    (*city.xlab)[5 * 25 + 3] = 0; // Embedded NUL does not shorten the native copy.
    const auto input = city.xlab;
    sc2k::sim::SimulationState state;
    std::string error;
    CHECK(state.Load(city, error));
    CHECK(error.empty() && city.xlab == input);
    for (std::size_t record = 0; record < 256; ++record) {
        const auto start = record * 25;
        const auto length = (*input)[start] > 23 ? 23 : (*input)[start];
        for (std::size_t byte = 0; byte < 25; ++byte) {
            const auto expected = byte < length ? (*input)[start + byte + 1] :
                byte == length ? 0 : (*input)[start + byte];
            CHECK(state.labels[record][byte] == expected);
        }
    }
    const auto previous = state.labels;
    Word(city, 6, 51);
    CHECK(!state.Load(city, error));
    CHECK(state.labels == previous && city.xlab == input);
    Word(city, 6, 0);
    city.xlab.reset();
    CHECK(state.Load(city, error));
    CHECK(!city.xlab && error.empty());
    CHECK(LabelHash(state) == 0xf4deb1c5u); // Native absent XLAB clear, all6400 bytes.
    return 0;
}

int StatisticsDecode()
{
    sc2k::sim::CityModel city;
    ValidClock(city);
    sc2k::sim::SimulationState state;
    std::string error;
    const std::uint32_t patterns[] = {0, 0x7fffffffu, 0x80000000u, 0xffffffffu};
    for (unsigned shift = 0; shift < 4; ++shift) {
        for (unsigned field = 0; field < 4; ++field)
            Word(city, 10 + field, patterns[(shift + field) % 4]);
        const auto input = city.misc;
        CHECK(state.Load(city, error));
        CHECK(error.empty() && city.misc == input);
        CHECK(state.statistics.landValue == patterns[shift]);
        CHECK(state.statistics.crime == patterns[(shift + 1) % 4]);
        CHECK(state.statistics.traffic == patterns[(shift + 2) % 4]);
        CHECK(state.statistics.pollution == patterns[(shift + 3) % 4]);
    }
    Word(city, 6, 51);
    CHECK(!state.Load(city, error));
    CHECK(state.statistics.landValue == 0xffffffffu && state.statistics.crime == 0);
    CHECK(state.statistics.traffic == 0x7fffffffu && state.statistics.pollution == 0x80000000u);
    Word(city, 6, 0);
    for (unsigned field = 0; field < 4; ++field) Word(city, 10 + field, 0);
    CHECK(state.Load(city, error));
    CHECK(state.statistics.landValue == 0 && state.statistics.crime == 0);
    CHECK(state.statistics.traffic == 0 && state.statistics.pollution == 0);
    return 0;
}

int AvailabilityDecode()
{
    sc2k::sim::CityModel city;
    ValidClock(city);
    for (unsigned index = 0; index < 17; ++index)
        Word(city, 462 + index, 0xabcd0000u | (index % 2 ? 0x8000u + index : 1950u + index));
    Word(city, 30, 0x12348005u);
    Word(city, 915, 0x123403u);
    const auto input = city.misc;
    sc2k::sim::SimulationState state;
    std::string error;
    CHECK(state.Load(city, error));
    CHECK(error.empty() && city.misc == input);
    for (unsigned index = 0; index < 17; ++index)
        CHECK(state.availability.years[index] == (index % 2 ? -32768 + static_cast<int>(index) : 1950 + index));
    CHECK(state.availability.specialAreaState == 3);
    CHECK(state.availability.masks[5] == 0xffff8005u);
#ifdef SC2K_DEMO_DIR
    CHECK(state.availability.initialized && sc2k::sim::OriginalAvailabilityMasks());
#else
    CHECK(!state.availability.initialized && !sc2k::sim::OriginalAvailabilityMasks());
#endif
    sc2k::sim::AvailabilityMasks base;
    base.fill(0xa5a50000u);
    CHECK(state.InitializeAvailability(base, error));
    CHECK(state.availability.initialized && error.empty());
    CHECK(state.availability.additionalMask == 7 && state.availability.unlockedGroupCount == 0);
    CHECK(state.availability.masks[5] == 0xffff8005u);
    CHECK(state.availability.masks[2] == 0xa5a50004u); // special states2/3/4
    CHECK(state.availability.masks[17] == 0xa5a50000u);
    const auto previous = state.availability;
    CHECK(!state.InitializeAvailability(std::nullopt, error) && !error.empty());
    CHECK(state.availability.masks == previous.masks && state.availability.initialized);
    CHECK(state.availability.years == previous.years);
    CHECK(state.availability.additionalMask == previous.additionalMask && state.availability.unlockedGroupCount == previous.unlockedGroupCount);
    Word(city, 6, 51);
    CHECK(!state.Load(city, error));
    CHECK(state.availability.masks == previous.masks && state.availability.years == previous.years);
    Word(city, 6, 0);
    Word(city, 30, 0xffff7fffu);
    Word(city, 915, 0x100u);
    CHECK(state.Load(city, error));
    CHECK(state.availability.masks[5] == 0x7fffu && state.availability.specialAreaState == 0);
    const std::uint32_t bits[] = {0, 0x7fff, 0x8000, 0xffff};
    const int narrowed[] = {0, 32767, -32768, -1};
    for (unsigned shift = 0; shift < 4; ++shift) {
        for (unsigned index = 0; index < 17; ++index)
            Word(city, 462 + index, 0xdead0000u | bits[(index + shift) % 4]);
        CHECK(state.Load(city, error));
        for (unsigned index = 0; index < 17; ++index)
            CHECK(state.availability.years[index] == narrowed[(index + shift) % 4]);
    }
    return 0;
}

int NativeAvailability()
{
#ifdef SC2K_DEMO_DIR
    const auto base = sc2k::sim::OriginalAvailabilityMasks();
    CHECK(base);
    std::uint32_t hash = 2166136261u;
    const auto observe = [&](const sc2k::sim::SimulationState& state) {
        const auto word = [&](std::uint32_t value, unsigned bytes) {
            for (unsigned byte = 0; byte < bytes; ++byte) {
                hash = (hash ^ (value & 0xff)) * 16777619u;
                value >>= 8;
            }
        };
        for (auto mask : state.availability.masks) word(mask, 4);
        word(state.availability.additionalMask, 2);
        word(static_cast<std::uint16_t>(state.availability.unlockedGroupCount), 2);
    };
    sc2k::sim::SimulationState state;
    std::string error;
    state.availability.years.fill(1950);
    state.availability.masks.fill(0xa5a5a5a5u);
    state.availability.masks[5] = 0x12345678u;
    CHECK(state.InitializeAvailability(base, error));
    observe(state);
    for (const auto policy : {0u, 0x20000u}) {
        for (unsigned special = 0; special < 256; ++special) {
            state.availability.years.fill(0);
            state.settings.policies = policy;
            state.availability.specialAreaState = static_cast<std::uint8_t>(special);
            state.availability.masks[5] = 0xffff8000u | special;
            CHECK(state.InitializeAvailability(base, error));
            CHECK(state.availability.unlockedGroupCount == 4);
            observe(state);
        }
    }
    state.settings.policies = 0;
    state.availability.specialAreaState = 0;
    for (unsigned index = 0; index < 17; ++index) {
        state.availability.years.fill(-1);
        state.availability.years[index] = 0;
        state.availability.masks[5] = 0x80000000u | index;
        CHECK(state.InitializeAvailability(base, error));
        observe(state);
    }
    CHECK(hash == 0x5835faa8u); // 530 repeated native pre-UI cases, all76 output bytes each.
#endif
    return 0;
}

std::uint32_t DemographicHash(const sc2k::sim::SimulationState& state)
{
    std::uint32_t hash = 2166136261u;
    const auto word = [&](std::uint32_t value) {
        for (unsigned byte = 0; byte < 4; ++byte) {
            hash = (hash ^ (value & 0xff)) * 16777619u;
            value >>= 8;
        }
    };
    for (const auto& cohort : state.demographics.cohorts) {
        word(cohort.population); word(cohort.supportTotalA); word(cohort.supportTotalB);
    }
    word(state.demographics.selectedPopulationPercent);
    word(state.demographics.selectedSupportAverageB);
    word(state.demographics.selectedSupportAverageA);
    return hash;
}

int DemographicDecode()
{
    sc2k::sim::CityModel city;
    ValidClock(city);
    const std::uint32_t patterns[] = {0, 0x7fffffffu, 0x80000000u, 0xffffffffu};
    for (unsigned record = 0; record < 20; ++record) {
        Word(city, 31 + record * 3, patterns[record % 4]);
        Word(city, 32 + record * 3, 0x80000000u + record);
        Word(city, 33 + record * 3, 0xffffffffu - record);
    }
    Word(city, 17, 0xffffffffu);
    Word(city, 18, 0x80000000u);
    Word(city, 19, 0x7fffffffu);
    const auto input = city.misc;
    sc2k::sim::SimulationState state;
    std::string error;
    CHECK(state.Load(city, error));
    CHECK(error.empty() && city.misc == input);
    for (unsigned record = 0; record < 20; ++record) {
        const auto& cohort = state.demographics.cohorts[record];
        CHECK(cohort.population == patterns[record % 4]);
        CHECK(cohort.supportTotalA == 0x80000000u + record);
        CHECK(cohort.supportTotalB == 0xffffffffu - record);
    }
    CHECK(state.demographics.selectedPopulationPercent == 0xffffffffu);
    CHECK(state.demographics.selectedSupportAverageB == 0x80000000u);
    CHECK(state.demographics.selectedSupportAverageA == 0x7fffffffu);
    const auto previousHash = DemographicHash(state);
    Word(city, 6, 51);
    CHECK(!state.Load(city, error));
    CHECK(DemographicHash(state) == previousHash);
    Word(city, 6, 0);
    for (unsigned index = 17; index < 20; ++index) Word(city, index, 0);
    for (unsigned index = 31; index <= 90; ++index) Word(city, index, 0);
    CHECK(state.Load(city, error));
    for (const auto& cohort : state.demographics.cohorts)
        CHECK(cohort.population == 0 && cohort.supportTotalA == 0 && cohort.supportTotalB == 0);
    CHECK(state.demographics.selectedPopulationPercent == 0);
    CHECK(state.demographics.selectedSupportAverageA == 0 && state.demographics.selectedSupportAverageB == 0);
    return 0;
}

std::uint32_t MessageHash(const sc2k::sim::SimulationState& state)
{
    std::uint32_t hash = 2166136261u;
    const auto byte = [&](std::uint8_t value) { hash = (hash ^ value) * 16777619u; };
    for (const auto& article : state.messages.articles)
        for (auto value : article) byte(value);
    for (const auto& notice : state.messages.notices) {
        for (auto value : notice.words) { byte(static_cast<std::uint8_t>(value)); byte(static_cast<std::uint8_t>(value >> 8)); }
        for (auto value : notice.bytes) byte(value);
    }
    return hash;
}

int MessageDecode()
{
    sc2k::sim::CityModel city;
    ValidClock(city);
    for (unsigned record = 0; record < 6; ++record)
        for (unsigned field = 0; field < 5; ++field)
            Word(city, 916 + record * 5 + field, 0xdead0080u + record * 5 + field);
    for (unsigned record = 0; record < 9; ++record) {
        Word(city, 946 + record * 6, 0xabcd8000u + record);
        Word(city, 947 + record * 6, 0x1234ffffu - record);
        for (unsigned field = 0; field < 4; ++field)
            Word(city, 948 + record * 6 + field, 0xabcdefc0u + record * 4 + field);
    }
    Word(city, 916, 0xffffff00u); // Low8 zero, despite nonzero high bits.
    Word(city, 945, 0x1234ffffu); // Last article byte.
    Word(city, 999, 0x1234ffffu); // Last notice byte, directly before policies.
    Word(city, 1000, 0x55aa1234u);
    const auto input = city.misc;
    sc2k::sim::SimulationState state;
    std::string error;
    CHECK(state.Load(city, error));
    CHECK(error.empty() && city.misc == input);
    for (unsigned record = 0; record < 6; ++record)
        for (unsigned field = 0; field < 5; ++field) {
            const auto expected = record == 0 && field == 0 ? 0 :
                record == 5 && field == 4 ? 255 : 128 + record * 5 + field;
            CHECK(state.messages.articles[record][field] == expected);
        }
    for (unsigned record = 0; record < 9; ++record) {
        CHECK(state.messages.notices[record].words[0] == 0x8000u + record);
        CHECK(state.messages.notices[record].words[1] == 0xffffu - record);
        for (unsigned field = 0; field < 4; ++field)
            CHECK(state.messages.notices[record].bytes[field] ==
                (record == 8 && field == 3 ? 255 : 192 + record * 4 + field));
    }
    CHECK(state.settings.policies == 0x55aa1234u);
    const auto previousHash = MessageHash(state);
    Word(city, 6, 51);
    CHECK(!state.Load(city, error));
    CHECK(MessageHash(state) == previousHash);
    Word(city, 6, 0);
    for (unsigned index = 916; index <= 999; ++index) Word(city, index, 0);
    CHECK(state.Load(city, error));
    for (const auto& article : state.messages.articles)
        for (auto value : article) CHECK(value == 0);
    for (const auto& notice : state.messages.notices) {
        for (auto value : notice.words) CHECK(value == 0);
        for (auto value : notice.bytes) CHECK(value == 0);
    }
    return 0;
}

std::uint32_t RegionalHash(const sc2k::sim::SimulationState& state)
{
    std::uint32_t hash = 2166136261u;
    const auto word = [&](std::uint32_t value, unsigned bytes) {
        for (unsigned byte = 0; byte < bytes; ++byte) {
            hash = (hash ^ (value & 0xff)) * 16777619u;
            value >>= 8;
        }
    };
    const auto& regional = state.regionalDemand;
    word(regional.quantityA, 4); word(regional.quantityB, 4);
    word(regional.controlA, 2); word(regional.controlB, 2);
    word(regional.previousSectorTotal, 4);
    for (const auto& neighbour : regional.neighbours) {
        word(neighbour.kind, 2); word(neighbour.quantityA, 4);
        word(neighbour.quantityB, 4); word(neighbour.quantityC, 4);
    }
    return hash;
}

int RegionalDecode()
{
    sc2k::sim::CityModel city;
    ValidClock(city);
    const std::uint32_t values[] = {0, 0x7fffffffu, 0x80000000u, 0xffffffffu};
    const std::uint16_t kinds[] = {0, 0x7fff, 0x8000, 0xffff};
    Word(city, 20, 0xffffffffu);
    Word(city, 21, 0x80000000u);
    Word(city, 22, 0x12348000u);
    Word(city, 23, 0xabcdffffu);
    Word(city, 29, 0x7fffffffu);
    for (unsigned record = 0; record < 4; ++record) {
        Word(city, 438 + record * 4, 0xabcd0000u | kinds[record]);
        for (unsigned field = 0; field < 3; ++field)
            Word(city, 439 + record * 4 + field, values[(record + field) % 4]);
    }
    Word(city, 437, 0x8000u); // Previous bond-record boundary.
    Word(city, 454, 0x7fffu); // Following RCI-demand boundary.
    const auto input = city.misc;
    sc2k::sim::SimulationState state;
    std::string error;
    CHECK(state.Load(city, error));
    CHECK(error.empty() && city.misc == input);
    const auto& regional = state.regionalDemand;
    CHECK(regional.quantityA == 0xffffffffu && regional.quantityB == 0x80000000u);
    CHECK(regional.controlA == 0x8000u && regional.controlB == 0xffffu);
    CHECK(regional.previousSectorTotal == 0x7fffffffu);
    for (unsigned record = 0; record < 4; ++record) {
        const auto& neighbour = regional.neighbours[record];
        CHECK(neighbour.kind == kinds[record]);
        CHECK(neighbour.quantityA == values[record]);
        CHECK(neighbour.quantityB == values[(record + 1) % 4]);
        CHECK(neighbour.quantityC == values[(record + 2) % 4]);
    }
    CHECK(state.bondInterestRates[49] == -32768 && state.census.demand[0] == 32767);
    const auto previousHash = RegionalHash(state);
    Word(city, 6, 51);
    CHECK(!state.Load(city, error));
    CHECK(RegionalHash(state) == previousHash);
    Word(city, 6, 0);
    for (unsigned index = 20; index <= 23; ++index) Word(city, index, 0);
    Word(city, 29, 0);
    for (unsigned index = 438; index <= 453; ++index) Word(city, index, 0);
    CHECK(state.Load(city, error));
    CHECK(regional.quantityA == 0 && regional.quantityB == 0);
    CHECK(regional.controlA == 0 && regional.controlB == 0 && regional.previousSectorTotal == 0);
    for (const auto& neighbour : regional.neighbours)
        CHECK(neighbour.kind == 0 && neighbour.quantityA == 0 && neighbour.quantityB == 0 && neighbour.quantityC == 0);
    return 0;
}

int WaterLevelDecode()
{
    sc2k::sim::CityModel city;
    ValidClock(city);
    sc2k::sim::SimulationState state;
    std::string error;
    const std::uint32_t inputs[] = {0, 0x12347fff, 0xabcd8000, 0xffffffff, 0xabcd0005};
    const int expected[] = {0, 32767, -32768, -1, 5};
    for (unsigned index = 0; index < 5; ++index) {
        Word(city, 912, inputs[index]);
        const auto input = city.misc;
        CHECK(state.Load(city, error));
        CHECK(state.waterLevel == expected[index] && error.empty() && city.misc == input);
    }
    Word(city, 6, 51);
    CHECK(!state.Load(city, error));
    CHECK(state.waterLevel == 5);
    Word(city, 6, 0);
    Word(city, 912, 0);
    CHECK(state.Load(city, error) && state.waterLevel == 0);
    return 0;
}

std::uint32_t RemainingMetadataHash(const sc2k::sim::SimulationState& state)
{
    std::uint32_t hash = 2166136261u;
    const auto add = [&](std::uint32_t value, int size) {
        for (int i = 0; i < size; ++i) { hash = (hash ^ (value & 255u)) * 16777619u; value >>= 8; }
    };
    add(state.controls.mode,2); add(state.controls.rotation,2);
    add(state.controls.difficulty,2); add(state.controls.milestoneIndex,2);
    add(state.support.native004B30D0,4); add(state.support.native004B3928,4); add(state.support.native004B3C18,4);
    add(state.events.pending,2);
    for (auto value : state.census.demandAdjacent) add(value,2);
    add(state.settlementLatch,4); add(state.support.native004B20C0,4); add(state.support.native004B3FF8,4);
    add(state.support.native004B31F8,4);
    for (auto value : state.census.sectorCounts) add(value,2);
    add(state.support.native004B301C,2);
    add(state.viewport.x,2); add(static_cast<std::uint16_t>(state.viewport.y),2); add(state.viewport.zoom,2);
    add(static_cast<std::uint16_t>(state.viewport.centreX),2); add(static_cast<std::uint16_t>(state.viewport.centreY),2);
    add(state.feedback.native004B20C4,4); add(state.feedback.native004B39DC,2); add(state.feedback.sectorMask,2);
    add(static_cast<std::uint16_t>(state.feedback.industryPeakModifier),2);
    add(static_cast<std::uint16_t>(state.feedback.pollutionIndustryModifier),2);
    add(state.feedback.native004B3030,2); add(state.events.native004B341C,2); add(state.events.last,2);
    add(state.events.active,4); add(state.feedback.waterCapacityPredicate,2);
    return hash;
}

int RemainingMetadataDecode()
{
    sc2k::sim::CityModel city;
    ValidClock(city);
    sc2k::sim::SimulationState state;
    std::string error;
    const struct { unsigned word; std::uint16_t* output; } shorts[] = {
        {1,&state.controls.mode}, {2,&state.controls.rotation}, {7,&state.controls.difficulty},
        {8,&state.controls.milestoneIndex}, {28,&state.events.pending}, {1018,&state.support.native004B301C},
        {1029,&state.viewport.zoom}, {1033,&state.feedback.native004B39DC}, {1034,&state.feedback.sectorMask},
        {1038,&state.feedback.native004B3030}, {1040,&state.events.native004B341C},
        {1041,&state.events.last}, {1043,&state.feedback.waterCapacityPredicate},
    };
    const struct { unsigned word; std::int16_t* output; } signedShorts[] = {
        {1030,&state.viewport.centreX}, {1031,&state.viewport.centreY},
        {1036,&state.feedback.industryPeakModifier}, {1037,&state.feedback.pollutionIndustryModifier},
    };
    const struct { unsigned word; std::uint32_t* output; } longs[] = {
        {9,&state.support.native004B30D0}, {14,&state.support.native004B3928}, {15,&state.support.native004B3C18},
        {911,&state.settlementLatch}, {913,&state.support.native004B20C0}, {914,&state.support.native004B3FF8},
        {1001,&state.support.native004B31F8}, {1032,&state.feedback.native004B20C4}, {1042,&state.events.active},
    };
    const std::uint32_t inputs[] = {0,0xabcd7fff,0x12348000,0xffffffff,0x12345678};
    const unsigned expected[] = {0,32767,32768,65535,22136};
    const int signedExpected[] = {0,32767,-32768,-1,22136};
    for (unsigned variant = 0; variant < 5; ++variant) {
        for (const auto& item : shorts) Word(city,item.word,inputs[(variant+item.word)%5]);
        for (const auto& item : signedShorts) Word(city,item.word,inputs[(variant+item.word)%5]);
        for (const auto& item : longs) Word(city,item.word,inputs[(variant+item.word)%5]);
        for (unsigned i = 0; i < 5; ++i) Word(city,457+i,inputs[(variant+i)%5]);
        for (unsigned i = 0; i < 16; ++i) Word(city,1002+i,inputs[(variant+i)%5]);
        const auto raw = city.misc;
        CHECK(state.Load(city,error) && error.empty() && city.misc == raw);
        for (const auto& item : shorts) CHECK(*item.output == expected[(variant+item.word)%5]);
        for (const auto& item : signedShorts) CHECK(*item.output == signedExpected[(variant+item.word)%5]);
        for (const auto& item : longs) CHECK(*item.output == inputs[(variant+item.word)%5]);
        for (unsigned i = 0; i < 5; ++i) CHECK(state.census.demandAdjacent[i] == expected[(variant+i)%5]);
        for (unsigned i = 0; i < 16; ++i) CHECK(state.census.sectorCounts[i] == expected[(variant+i)%5]);
    }
    const struct { std::uint32_t word; unsigned x; int y; } viewCases[] = {
        {0,0,0}, {0xffff,64,128}, {0xabcdffff,64,128}, {0x12347fff,127,127},
        {0xabcd8000,0,-128}, {0x12345678,120,86}, {0xffffff80,0,-1}, {0x123400ff,127,0},
    };
    for (const auto& item : viewCases) {
        Word(city,1028,item.word);
        CHECK(state.Load(city,error));
        CHECK(state.viewport.x == item.x && state.viewport.y == item.y);
    }
    const auto previous = RemainingMetadataHash(state);
    Word(city,6,51);
    CHECK(!state.Load(city,error) && RemainingMetadataHash(state) == previous);
    city.misc.fill(0); ValidClock(city);
    CHECK(state.Load(city,error));
    for (const auto& item : shorts) CHECK(*item.output == 0);
    for (const auto& item : signedShorts) CHECK(*item.output == 0);
    for (const auto& item : longs) CHECK(*item.output == 0);
    for (auto value : state.census.demandAdjacent) CHECK(value == 0);
    for (auto value : state.census.sectorCounts) CHECK(value == 0);
    CHECK(state.viewport.x == 0 && state.viewport.y == 0);
    return 0;
}

int GoldenFiscalState()
{
#ifdef SC2K_DEMO_DIR
    const auto path = std::filesystem::path(SC2K_DEMO_DIR) / "DEMOCITY.SC2";
    if (!std::filesystem::exists(path)) {
        std::printf("SKIP: demo fiscal state (city absent)\n");
        return 0;
    }
    const auto loaded = sc2k::data::CityFile::Load(path);
    CHECK(loaded.ok);
    sc2k::sim::SimulationState state;
    std::string error;
    CHECK(state.Load(loaded.city, error));
    CHECK(RemainingMetadataHash(state) == 0x2f3f07aeu); //116 native misc-assigned bytes.
    // Original runtime file-open return snapshots, not inferred settlement data.
    CHECK(state.treasury == 967006 && state.bondCount == 0 && state.bondInterestRateSum == 0);
    CHECK(state.bondInterestRates[0] == 4);
    CHECK(state.accounts[0].amount == 4670 && state.accounts[0].rate == 7);
    CHECK(state.accounts[0].accrual == 32690);
    CHECK(state.accounts[3].amount == -16698 && state.accounts[3].accrual == -16754);
    CHECK(state.accounts[5].amount == 3 && state.accounts[5].rate == 70);
    CHECK(state.accounts[5].accrual == 210);
    CHECK(state.census.population == 9330);
    CHECK(state.waterLevel == 4); // Native MISC912, signed16.
    CHECK(RegionalHash(state) == 0xd3eb52e5u); // All72 native regional/neighbour input bytes.
    CHECK(MessageHash(state) == 0x88d30269u); // Native30 article bytes and72 notice bytes.
    CHECK(DemographicHash(state) == 0xfb977210u); // All252 native demographic input bytes.
    CHECK(state.statistics.landValue == 40477 && state.statistics.crime == 2253);
    CHECK(state.statistics.traffic == 9592 && state.statistics.pollution == 9302);
    std::uint32_t availabilityInputHash = 2166136261u;
    const auto addAvailabilityInput = [&](std::uint32_t value, unsigned bytes) {
        for (unsigned byte = 0; byte < bytes; ++byte) {
            availabilityInputHash = (availabilityInputHash ^ (value & 0xff)) * 16777619u;
            value >>= 8;
        }
    };
    for (auto year : state.availability.years) addAvailabilityInput(static_cast<std::uint16_t>(year), 2);
    addAvailabilityInput(state.availability.masks[5], 4);
    addAvailabilityInput(state.availability.specialAreaState, 1);
    CHECK(availabilityInputHash == 0x8d440276u); // 39 native loaded input bytes.

    CHECK(state.weather.supportA == 133 && state.weather.supportB == 6);
    CHECK(state.weather.supportC == 15 && state.weather.condition == 3);
    CHECK(GraphHash(state) == 0xe099901du); // all832 native signed history samples
    CHECK(LabelHash(state) == 0x0fa1267eu); // Native normalized demo XLAB, all6400 bytes.
    CHECK(state.graphMaxima);
    CHECK(MaximaHash(*state.graphMaxima) == 0x43753644u); // native loaded-history maxima
    // Original runtime-load-13 snapshots, all256 native counters in LE byte order.
    CHECK(CountHash(state) == 0x8cb6e5ccu);
    state.RecountBuildingTiles(loaded.city);
    CHECK(CountHash(state) == 0x2199a53eu);
#else
    std::printf("SKIP: demo fiscal state (SC2K_DEMO_DIR not configured)\n");
#endif
    return 0;
}
} // namespace

int main()
{
    if (FiscalDecode() || LimitsAndTransactionalLoad() || DemandInputs() || SettingsDecode() || CensusDecode() || IndustryDecode() ||
        BuildingCounts() || WeatherDecode() || GraphHistoryDecode() || GraphMaxima() || LabelDecode() || StatisticsDecode() || AvailabilityDecode() || NativeAvailability() || DemographicDecode() || MessageDecode() || RegionalDecode() || WaterLevelDecode() || RemainingMetadataDecode() || GoldenFiscalState()) return 1;
    std::printf("simulation state tests passed\n");
    return 0;
}
