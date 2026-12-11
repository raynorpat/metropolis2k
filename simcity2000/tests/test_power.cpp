#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "sim/Power.h"
#include "sim/TraversalQueue.h"

#include <cstdio>
#include <vector>

#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "FAIL power:%d: %s\n", __LINE__, #condition); return 1; } } while (0)

namespace {
int QueueReferences()
{
    using namespace sc2k::sim::detail;
    const int counts[] = {0,510,511,512,1026};
    const std::uint32_t expected[] = {0x0b4ed38du,0x25fc5ba6u,0x3d84d8d5u,0x9f0642c5u,0xc4406ce1u};
    TraversalQueue queue;
    for (int which=0; which<5; ++which) {
        queue.Reset({63,64});
        for (int n=0; n<counts[which]; ++n) queue.Push({(n*37+1)%128,(n*53+7)%128});
        std::vector<TilePoint> points;
        while (!queue.Empty()) {
            CHECK(points.size() <= static_cast<std::size_t>(counts[which]));
            points.push_back(queue.Pop());
        }
        std::uint32_t hash = 2166136261u;
        const auto byte = [&](unsigned value) { hash = (hash ^ (value & 255u)) * 16777619u; };
        const auto word = [&](unsigned value) { byte(value); byte(value >> 8); };
        word(static_cast<unsigned>(points.size()));
        for (const auto& point : points) { word(point.x); word(point.y); }
        byte(queue.Empty());
        queue.Push({9,13}); queue.Push({10,14});
        queue.Reset({7,11}); byte(queue.Empty());
        const auto reset = queue.Pop(); word(reset.x); word(reset.y); byte(queue.Empty());
        CHECK(hash == expected[which]); // Original reset/push/pop observations, not private indices.
    }
    return 0;
}

void Word(sc2k::sim::CityModel& city, unsigned index, std::uint32_t value)
{
    for (int byte = 3; byte >= 0; --byte) { city.misc[index*4+byte] = static_cast<std::uint8_t>(value); value >>= 8; }
}

std::uint32_t Fixture(sc2k::sim::CityModel& city, int which)
{
    city = {};
    city.xbit.fill(0x5f);
    Word(city,0,0x122); Word(city,3,1950); Word(city,4,9610); Word(city,1019,4);
    Word(city,25,6); Word(city,26,15);
    const auto tile = [&](int x, int y, int building = 0x70, int flags = 0x95, int altitude = 0x123f) {
        const auto index = static_cast<std::size_t>(x*128+y); // Independent native fixture axes.
        city.xbld[index] = static_cast<std::uint8_t>(building);
        city.xbit[index] = static_cast<std::uint8_t>(flags);
        city.altm[index] = static_cast<std::uint16_t>(altitude);
    };
    switch (which) {
    case 0: tile(64,64); break;
    case 1: tile(64,64,0xc6,0x5f); break;
    case 2:
        for (int y=54; y<75; ++y) tile(64,y);
        tile(64,64,0xc6); break;
    case 3: case 9: case 10:
        for (int offset=-15; offset<=15; ++offset) { tile(64,64+offset); tile(64+offset,64); }
        tile(64,64,which==3 ? 0xc9 : 0xc6);
        Word(city,1000,which==10 ? 0x10000 : 0); break;
    case 4:
        for (int y=10; y<20; ++y) tile(10,y);
        tile(10,10,0xc6); tile(80,80); break;
    case 5:
        for (int offset=0; offset<16; ++offset) {
            tile(0,offset); tile(offset,0); tile(127,127-offset); tile(127-offset,127);
        }
        tile(0,0,0xc6); tile(127,127,0xc9); tile(0,127); tile(127,0); break;
    case 6:
        for (int y=20; y<101; ++y) tile(50,y);
        tile(50,20,0xc9); tile(50,100,0xc9); break;
    case 7:
        for (int x=60; x<64; ++x) for (int y=60; y<64; ++y) tile(x,y,0xc9);
        for (int y=64; y<76; ++y) tile(63,y);
        break;
    case 8: case 16:
        for (int y=60; y<68; ++y) tile(64,y);
        tile(64,63,0xc8); tile(64,64,0xcc);
        if (which==16) { Word(city,25,0x1234ffff); Word(city,26,0xabcdffff); }
        break;
    case 11: case 15:
        for (int x=0; x<128; ++x) for (int y=0; y<128; ++y)
            tile(x,y,0x70,which==15 && (x+2*y)%7==0 ? 0x15 : 0x95);
        tile(64,64,0xc6); break;
    case 12: tile(64,64,0xc6); tile(65,65); break;
    case 13:
        for (int offset=-15; offset<=15; ++offset) { tile(64,64+offset,0x1d); tile(64+offset,64,0x1d); }
        tile(64,49,0xc6); tile(49,64); tile(79,64); tile(64,79); break;
    case 14: tile(64,64,0xc8,0x95,0); tile(64,65); Word(city,25,0); break;
    }
    return which==8 || which==16 ? 0xf01bf641u : 1u;
}

std::uint32_t Hash(const sc2k::sim::PowerResult& result, const sc2k::sim::Random& random,
    const sc2k::sim::CityModel& city)
{
    std::uint32_t hash = 2166136261u;
    const auto byte = [&](unsigned value) { hash = (hash ^ (value & 255u)) * 16777619u; };
    for (auto word : {result.unboostedCapacity,result.loadMetricPercent,random.State().crt})
        for (int i=0; i<4; ++i) { byte(word); word >>= 8; }
    for (auto flags : city.xbit) byte(flags);
    return hash;
}

int NativeReferences()
{
    using namespace sc2k::sim;
    const std::uint32_t hashes[] = {0xabcb6202u,0x52b61380u,0x46c60970u,0xd61adb59u,
        0xce3c1800u,0x5a530127u,0x18958a9eu,0xb76f5412u,0xb8b393a4u,0x537d572au,
        0x48d8946au,0x1e73fae8u,0x7e469c74u,0xf8978149u,0xdb5c53d2u,0x6c6398e8u,0x16795cf6u};
    for (int which=0; which<17; ++which) {
        CityModel city;
        const auto seed = Fixture(city,which);
        const auto building = city.xbld, flags = city.xbit;
        const auto misc = city.misc;
        const auto altitude = city.altm;
        SimulationState state;
        Random random({0x12345678,seed,0xabcd});
        std::string error;
        CHECK(state.Load(city,error));
        error = "old error";
        const auto result = RebuildPower(city,state,random,error);
        CHECK(result && error.empty());
        CHECK(Hash(*result,random,city) == hashes[which]);
        CHECK(city.xbld == building && city.altm == altitude && city.misc == misc);
        CHECK(random.State().game == 0x12345678 && random.State().feedback == 0xabcd);
        for (std::size_t i=0; i<flags.size(); ++i) CHECK((flags[i]&0xb7) == (city.xbit[i]&0xb7));
    }
    return 0;
}

int FailureRollback()
{
    using namespace sc2k::sim;
    CityModel city;
    const auto seed = Fixture(city,8);
    Word(city,26,100); // Wind draws and flag work precede the undefined solar operation.
    SimulationState state;
    std::string error;
    CHECK(state.Load(city,error));
    Random random({7,seed,9});
    const auto flags = city.xbit;
    CHECK(!RebuildPower(city,state,random,error));
    CHECK(!error.empty() && city.xbit == flags);
    CHECK(random.State().game == 7 && random.State().crt == seed && random.State().feedback == 9);
    Word(city,26,15); CHECK(state.Load(city,error));
    const auto result = RebuildPower(city,state,random,error);
    CHECK(result && error.empty() && Hash(*result,random,city) == 0xb8b393a4u);
    // The invalid byte is harmless when no conductive solar tile is evaluated.
    Fixture(city,1); city.xbld[64*128+64] = 0xcc; Word(city,26,100);
    CHECK(state.Load(city,error)); random = Random({7,1,9});
    const auto ignored = RebuildPower(city,state,random,error);
    CHECK(ignored && ignored->unboostedCapacity == 0 && ignored->loadMetricPercent == 100);
    CHECK(error.empty() && random.State().crt == 1);
    return 0;
}
}

int main()
{
    if (QueueReferences() || NativeReferences() || FailureRollback()) return 1;
    std::printf("power native reference tests passed\n");
    return 0;
}
