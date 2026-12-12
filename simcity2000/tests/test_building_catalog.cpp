#include "sim/BuildingCatalog.h"
#include "sim/CityModel.h"
#include "sim/Random.h"
#include "sim/Funding.h"
#include "origin_fast_paths_expected.h"

#include <climits>
#include <cstdio>
#include <cstdint>

#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "FAIL catalog:%d: %s\n", __LINE__, #condition); return 1; } } while (0)

int OriginLimits()
{
    const sc2k::sim::BuildingCatalog catalog;
    sc2k::sim::CityModel city;
    city.xbld[63 * 128 + 62] = 0x49;
    for (int rotation = 0; rotation < 4; ++rotation) {
        const auto origin = catalog.QueryOrigin(city, 63, 62, rotation);
        CHECK(origin && origin->x == 62 && origin->y == 63 && origin->size == 2);
    }
    for (int outside : {-1, 128, INT_MIN, INT_MAX}) {
        CHECK(!catalog.QueryOrigin(city, outside, 0, 0));
        CHECK(!catalog.QueryOrigin(city, 0, outside, 0));
    }
    CHECK(!catalog.QueryOrigin(city, 63, 62, -1));
    CHECK(!catalog.QueryOrigin(city, 63, 62, 4));
#ifndef SC2K_DEMO_DIR
    city.xbld[63 * 128 + 62] = 0x70;
    CHECK(!catalog.QueryOrigin(city, 63, 62, 0));
    CHECK(!sc2k::sim::OriginalCornerMarkers());
#endif
    return 0;
}

int OriginFastPaths()
{
    using namespace sc2k::sim;
    CityModel city;city.xbld[127*128+127]=0xfb;city.xzon.fill(0xf0);
    BuildingSizes sizes;sizes.fill(0);BuildingCatalog zeroCatalog(sizes,std::nullopt,std::nullopt);
    const auto zero=zeroCatalog.QueryOrigin(city,127,127,0);
    CHECK(zero&&zero->x==127&&zero->y==127&&zero->size==0);
    CHECK(!zeroCatalog.QueryOrigin(city,127,127,4)); // Bounded public rotation contract.
    static_assert(std::size(originFastPathsExpected)==4,"All native fast-path groups required");
    const int rawSizes[]={-1,0,1,5},rotations[]={65535,4,32768,3},positions[][2]={{127,127},{0,0},{63,62},{17,29}};
    for(unsigned family=0;family<4;++family){
        for(unsigned i=0;i<sizes.size();++i)sizes[i]=static_cast<std::int16_t>(family==0?-1-int(i):rawSizes[family]);
        BuildingCatalog catalog(sizes,std::nullopt,std::nullopt);
        unsigned hash=2166136261u;const auto word=[&](int n){const auto value=static_cast<unsigned>(n);hash=(hash^(value&255))*16777619u;hash=(hash^((value>>8)&255))*16777619u;};
        for(unsigned tile=0;tile<256;++tile){const int x=positions[family][0],y=positions[family][1];city.xbld[x*128+y]=static_cast<std::uint8_t>(tile);
            const auto result=catalog.QueryRemovalOrigin(city,x,y,rotations[family]);CHECK(result);
            if(family==0&&tile==0x70)CHECK(result->size==-1); // Signed result, not just matching low bits.
            word(result->size);word(result->x);word(result->y);
        }
        CHECK(hash==originFastPathsExpected[family]);
    }
    for(int outside:{-1,128,INT_MIN,INT_MAX}){
        CHECK(!zeroCatalog.QueryRemovalOrigin(city,outside,0,65535));
        CHECK(!zeroCatalog.QueryRemovalOrigin(city,0,outside,65535));
    }
    CornerMarkers corners;corners.fill(0xf0);
    city.xbld[64*128+64]=0x70;
    for(int size:{2,3,4}){sizes.fill(static_cast<std::int16_t>(size));BuildingCatalog catalog(sizes,corners,std::nullopt);
        for(int rotation:{-1,4,65535})CHECK(!catalog.QueryRemovalOrigin(city,64,64,rotation));
    }
    return 0;
}

int NativeOrigins()
{
#ifdef SC2K_DEMO_DIR
    const auto corners = sc2k::sim::OriginalCornerMarkers();
    const auto sizes = sc2k::sim::OriginalBuildingSizes();
    CHECK(corners && sizes);
    // The fixture also uses this provider. Check its32 native bytes separately
    // so a consistent provider permutation cannot change both input and query.
    std::uint32_t cornerHash = 2166136261u;
    for (auto marker : *corners) {
        cornerHash = (cornerHash ^ (marker & 0xff)) * 16777619u;
        cornerHash = (cornerHash ^ (marker >> 8)) * 16777619u;
    }
    CHECK(cornerHash == 0x7e15f185u);
    const sc2k::sim::BuildingCatalog catalog;
    sc2k::sim::CityModel city;
    enum class Layout { Empty, Corners, Missing, Repeated, AllBits };
    std::uint32_t hash = 2166136261u;
    unsigned total = 0, unavailable = 0;
    const auto byte = [&](unsigned value) { hash = (hash ^ (value & 0xff)) * 16777619u; };
    const auto word = [&](int value) { byte(static_cast<unsigned>(value)); byte(static_cast<unsigned>(value) >> 8); };
    const auto run = [&](int tile, int rotation, int qx, int qy, int ox, int oy,
                         int size, int zone, Layout layout, bool controlled) -> int {
        city.xzon.fill(0);
        city.xbld.fill(0);
        // Fixture offsets follow independently recovered native row-pointer order.
        // Do not call the production index helper while constructing this input.
        if (layout == Layout::Empty) {
            city.xbld[qx * 128 + qy] = static_cast<std::uint8_t>(tile);
        } else {
            for (int dx = 0; dx < size; ++dx)
                for (int dy = 0; dy < size; ++dy) {
                    city.xzon[(ox + dx) * 128 + oy + dy] = static_cast<std::uint8_t>(zone);
                    city.xbld[(ox + dx) * 128 + oy + dy] = static_cast<std::uint8_t>(tile);
                }
            if (size == 1 && layout == Layout::Corners) {
                city.xzon[ox * 128 + oy] |= 0xf0;
            } else {
                const int positions[4][2] = {{ox, oy}, {ox + size - 1, oy},
                    {ox + size - 1, oy + size - 1}, {ox, oy + size - 1}};
                for (int corner = 0; corner < 4; ++corner) {
                    unsigned marker = (*corners)[rotation * 4 + corner];
                    if (layout == Layout::Missing && corner == 0) marker = 0;
                    else if (layout == Layout::Repeated) marker = (*corners)[rotation * 4];
                    else if (layout == Layout::AllBits) marker = 0xf0;
                    city.xzon[positions[corner][0] * 128 + positions[corner][1]] =
                        static_cast<std::uint8_t>(zone | marker);
                }
            }
        }
        const auto sourceZones = city.xzon;
        const auto sourceBuildings = city.xbld;
        const auto result = catalog.QueryOrigin(city, qx, qy, rotation);
        CHECK(city.xzon == sourceZones && city.xbld == sourceBuildings);
        if (controlled) CHECK(result && result->size == size && result->x == ox && result->y == oy + size - 1);
        ++total;
        if (!result) { byte(1); ++unavailable; }
        else { byte(0); word(result->size); word(result->x); word(result->y); }
        return 0;
    };
    for (int rotation = 0; rotation < 4; ++rotation)
        for (int tile = 0; tile < 256; ++tile)
            if (run(tile, rotation, 64, 64, 0, 0, 0, 0, Layout::Empty, false)) return 1;
    for (int size = 1; size <= 4; ++size) {
        int tile = -1;
        for (unsigned index = 0; index < sizes->size(); ++index)
            if ((*sizes)[index] == size) { tile = 0x70 + static_cast<int>(index); break; }
        CHECK(tile >= 0);
        for (int rotation = 0; rotation < 4; ++rotation) {
            for (int zone = 0; zone < 16; ++zone)
                for (int dx = 0; dx < size; ++dx)
                    for (int dy = 0; dy < size; ++dy)
                        if (run(tile, rotation, 60 + dx, 60 + dy, 60, 60, size, zone, Layout::Corners, true)) return 1;
            const int edges[4][2] = {{0, 0}, {128 - size, 0}, {0, 128 - size}, {128 - size, 128 - size}};
            for (const auto& edge : edges)
                for (int dx = 0; dx < size; ++dx)
                    for (int dy = 0; dy < size; ++dy)
                        if (run(tile, rotation, edge[0] + dx, edge[1] + dy, edge[0], edge[1], size, 7, Layout::Corners, false)) return 1;
            for (auto layout : {Layout::Missing, Layout::Repeated, Layout::AllBits})
                for (int dx = 0; dx < size; ++dx)
                    for (int dy = 0; dy < size; ++dy)
                        if (run(tile, rotation, 60 + dx, 60 + dy, 60, 60, size, 5, layout, false)) return 1;
        }
    }
    const int parities[6][2] = {{0, 0}, {1, 1}, {126, 126}, {127, 127}, {62, 63}, {63, 62}};
    for (int tile : {0x49, 0x50, 0x61, 0x6b})
        for (int rotation = 0; rotation < 4; ++rotation)
            for (const auto& query : parities)
                if (run(tile, rotation, query[0], query[1], 0, 0, 0, 0, Layout::Empty, false)) return 1;
    CHECK(total == 3880 && unavailable == 276);
    CHECK(hash == 0x9ef665ddu); // Native status byte, then returned signed16 size/x/y LE.
#endif
    return 0;
}

int ZoneDefinitions()
{
    const sc2k::sim::BuildingCatalog catalog;
    for (int id : {-1, 256, INT_MIN, INT_MAX}) CHECK(!catalog.ZoneBuilding(id));
    for (int id = 0; id < 256; ++id)
        if (id < 0x70 || id >= 0xc6) CHECK(!catalog.ZoneBuilding(id));
#ifdef SC2K_DEMO_DIR
    CHECK(sc2k::sim::OriginalZoneBuildingTables());
    std::uint32_t hash = 2166136261u;
    const auto byte = [&](unsigned value) { hash = (hash ^ (value & 0xff)) * 16777619u; };
    const auto word = [&](int value) { byte(static_cast<unsigned>(value)); byte(static_cast<unsigned>(value) >> 8); };
    for (int id = 0x70; id < 0xc6; ++id) {
        const auto definition = catalog.ZoneBuilding(id);
        CHECK(definition && definition->growthClass >= 1 && definition->growthClass <= 4);
        CHECK(static_cast<unsigned>(definition->state) <= 2 && definition->baseScanWeight > 0);
        word(definition->growthClass);
        byte(static_cast<unsigned>(definition->state));
        word(definition->baseScanWeight);
    }
    // Native class/weight loads and state branches for all86 zone-building IDs.
    CHECK(hash == 0x7767918eu); //430 bytes: class16,state8,base weight16, little-endian.
#else
    CHECK(!sc2k::sim::OriginalZoneBuildingTables());
    for (int id = 0x70; id < 0xc6; ++id) CHECK(!catalog.ZoneBuilding(id));
#endif
    return 0;
}

int PlantPower()
{
    using Catalog = sc2k::sim::BuildingCatalog;
    using Status = sc2k::sim::PlantPowerStatus;
    CHECK(Catalog::PowerPlantContribution(0xc8, 0, 0, 15).status == Status::DrawRequired);
    const auto zero = Catalog::PowerPlantContribution(0xc8, 0, 0, 15, 0);
    CHECK(zero.status == Status::Ready && zero.units == 0);
    CHECK(Catalog::PowerPlantContribution(0xcc, 0, 0, 105).status == Status::InvalidWeather);
    const auto unaffected = Catalog::PowerPlantContribution(0xc6, 0, 0, 105);
    CHECK(unaffected.status == Status::Ready && unaffected.units == 40);
    for (int id : {-1, 256, INT_MIN, INT_MAX})
        CHECK(Catalog::PowerPlantContribution(id, 0, 0, 15).status == Status::NotPlant);
    std::uint32_t hash = 2166136261u;
    unsigned count = 0, invalid = 0, requestedDraws = 0;
    const auto byte = [&](unsigned value) { hash = (hash ^ (value & 0xff)) * 16777619u; };
    const auto run = [&](int tile, std::uint16_t altitude, std::uint8_t weatherB,
                         std::uint8_t weatherC, std::uint32_t seed) -> int {
        auto contribution = Catalog::PowerPlantContribution(tile, altitude, weatherB, weatherC);
        if (contribution.status == Status::DrawRequired) {
            sc2k::sim::Random random(sc2k::sim::RandomState{1, seed, 1});
            contribution = Catalog::PowerPlantContribution(tile, altitude, weatherB, weatherC, random.Crt());
            ++requestedDraws;
        }
        CHECK(contribution.status != Status::DrawRequired);
        ++count;
        if (contribution.status == Status::InvalidWeather) ++invalid;
        byte(static_cast<unsigned>(contribution.status));
        if (contribution.status == Status::Ready)
            for (unsigned shift = 0; shift < 32; shift += 8)
                byte(static_cast<std::uint32_t>(contribution.units) >> shift);
        return 0;
    };
    for (int tile = 0; tile < 256; ++tile)
        if (run(tile, 0x1234, 6, 15, 1)) return 1;
    const std::uint32_t seeds[] = {1, 0, 0xffffffffu, 0x80000000u, 0xa170f641u, 0xf01bf641u};
    for (std::uint16_t altitude : {0, 1, 15, 31, 0xffe0, 0xffff}) {
        for (unsigned weatherB = 0; weatherB < 256; weatherB += 8)
            for (auto seed : seeds)
                if (run(0xc8, altitude, static_cast<std::uint8_t>(weatherB), 15, seed)) return 1;
        for (unsigned weatherB : {7, 255})
            for (auto seed : seeds)
                if (run(0xc8, altitude, static_cast<std::uint8_t>(weatherB), 15, seed)) return 1;
    }
    for (unsigned weatherC = 0; weatherC < 256; ++weatherC)
        for (auto seed : seeds)
            if (run(0xcc, 0xffff, 255, static_cast<std::uint8_t>(weatherC), seed)) return 1;
    CHECK(count == 3016 && invalid == 114 && requestedDraws == 2648);
    CHECK(hash == 0xc9aac99bu); // Native status; ready contributions as signed32 LE.
    return 0;
}

int WaterInputs()
{
    using Catalog = sc2k::sim::BuildingCatalog;
    sc2k::sim::CityModel city;
    city.xbld[129] = 0xeb;
    city.xbit[129] = 0x50;
    const auto stored = Catalog::WaterContribution(city, 1, 1, 15, 4);
    CHECK(stored && stored->supply == 100 && stored->demand == 0 && stored->storageCapacity == 100);
    CHECK(stored->clearXbitBits == 0x10 && city.xbit[129] == 0x50);
    for (int outside : {-1, 128, INT_MIN, INT_MAX}) {
        CHECK(!Catalog::WaterContribution(city, outside, 0, 15, 4));
        CHECK(!Catalog::WaterContribution(city, 0, outside, 15, 4));
    }
    const auto patternValue = [](int pattern, int index) -> unsigned {
        if (pattern == 0) return 0;
        if (pattern == 1) return 4;
        if (pattern == 2) return 5;
        const unsigned mixed[] = {0, 4, 5, 1, 0xc4, 0xc5, 0xff, 0x84, 0x85};
        return mixed[index];
    };
    std::uint32_t hash = 2166136261u;
    unsigned count = 0;
    const auto byte = [&](unsigned value) { hash = (hash ^ (value & 0xff)) * 16777619u; };
    const auto word = [&](std::uint32_t value) { for (unsigned shift = 0; shift < 32; shift += 8) byte(value >> shift); };
    const auto run = [&](int tile, unsigned flags, unsigned weather, int level,
                         int x, int y, int pattern) -> int {
        city.xbit.fill(0);
        city.xbld.fill(0);
        // Independent native fixture offsets, not the production TileIndex.
        for (int dx = -1; dx <= 1; ++dx)
            for (int dy = -1; dy <= 1; ++dy)
                if (x + dx >= 0 && x + dx < 128 && y + dy >= 0 && y + dy < 128)
                    city.xbit[(x + dx) * 128 + y + dy] = static_cast<std::uint8_t>(patternValue(pattern, (dx + 1) * 3 + dy + 1));
        city.xbit[x * 128 + y] = static_cast<std::uint8_t>(flags);
        city.xbld[x * 128 + y] = static_cast<std::uint8_t>(tile);
        const auto bits = city.xbit;
        const auto buildings = city.xbld;
        const auto effect = Catalog::WaterContribution(city, x, y, static_cast<std::uint8_t>(weather), static_cast<std::int16_t>(level));
        CHECK(effect && city.xbit == bits && city.xbld == buildings);
        word(effect->supply); word(effect->demand); word(effect->storageCapacity);
        byte(flags & ~effect->clearXbitBits);
        ++count;
        return 0;
    };
    for (int tile = 0; tile < 256; ++tile)
        for (unsigned flags : {0, 0x40, 0x10, 0x50})
            if (run(tile, flags, 15, 4, 64, 64, 3)) return 1;
    for (int tile : {0xdc, 0xfa, 0xeb})
        for (unsigned flags = 0; flags < 256; ++flags)
            if (run(tile, flags, 255, 31, 64, 64, 0)) return 1;
    const int positions[9][2] = {{64, 64}, {0, 0}, {127, 0}, {0, 127}, {127, 127},
        {0, 64}, {127, 64}, {64, 0}, {64, 127}};
    for (int level : {0, 1, 15, 31, -1, -32768, 32767})
        for (unsigned weather : {0, 1, 15, 254, 255})
            for (const auto& position : positions)
                for (int pattern = 0; pattern < 4; ++pattern)
                    if (run(0xdc, 0x40 | (patternValue(pattern, 4) & 5), weather, level,
                            position[0], position[1], pattern)) return 1;
    for (const auto& position : positions)
        for (int pattern = 0; pattern < 4; ++pattern)
            if (run(0xfa, 0x40 | (patternValue(pattern, 4) & 5), 255, -32768,
                    position[0], position[1], pattern)) return 1;
    CHECK(count == 3088);
    CHECK(hash == 0x465c0a2du); // Native supply/demand/storage/flags, 3088 cases.
    return 0;
}

int StationSources()
{
    using Catalog = sc2k::sim::BuildingCatalog;
    sc2k::sim::CityModel city;
    city.xbld[4 * 128 + 7] = 0xd2;
    city.xzon[4 * 128 + 7] = 0x80;
    city.xbit[4 * 128 + 7] = 0x40;
    const auto source = Catalog::CoverageSource(city, 4, 7);
    CHECK(source && source->kind == sc2k::sim::CoverageStationKind::Police);
    CHECK(source->x == 1 && source->y == 1 && source->powered);
    for (int edge : {0, 127}) {
        city.xbld[edge * 128 + 7] = city.xbld[4 * 128 + edge] = 0xd2;
        city.xzon[edge * 128 + 7] = city.xzon[4 * 128 + edge] = 0x80;
        city.xbit[edge * 128 + 7] = city.xbit[4 * 128 + edge] = 0x40;
    }
    for (int outside : {INT_MIN, -1, 0, 127, 128, INT_MAX}) {
        CHECK(!Catalog::CoverageSource(city, outside, 7));
        CHECK(!Catalog::CoverageSource(city, 4, outside));
    }
    std::uint32_t hash = 2166136261u;
    int count = 0;
    const auto byte = [&](unsigned value) { hash = (hash ^ (value & 255u)) * 16777619u; };
    const auto word = [&](unsigned value) { byte(value); byte(value >> 8); };
    const auto run = [&](int tile, int zone, int flags, int x, int y) -> int {
        city.xbld.fill(0); city.xzon.fill(0); city.xbit.fill(0);
        const auto index = static_cast<std::size_t>(x * 128 + y);
        city.xbld[index] = static_cast<std::uint8_t>(tile);
        city.xzon[index] = static_cast<std::uint8_t>(zone);
        city.xbit[index] = static_cast<std::uint8_t>(flags);
        const auto beforeBld = city.xbld, beforeZone = city.xzon, beforeBit = city.xbit;
        const auto result = Catalog::CoverageSource(city, x, y);
        CHECK(city.xbld == beforeBld && city.xzon == beforeZone && city.xbit == beforeBit);
        byte(result ? static_cast<unsigned>(result->kind) : 0);
        if (result) {
            word(static_cast<unsigned>(result->x)); word(static_cast<unsigned>(result->y));
            const auto strength = result->kind == sc2k::sim::CoverageStationKind::Police
                ? sc2k::sim::PoliceStrength(100, 5, result->powered)
                : sc2k::sim::FireStrength(100, result->powered);
            word(static_cast<std::uint16_t>(strength));
        }
        ++count;
        return 0;
    };
    for (int tile = 0; tile < 256; ++tile)
        for (int zone : {0, 0x7f, 0x80, 0xff}) CHECK(run(tile, zone, 0x40, 63, 64) == 0);
    for (int tile : {0xd2, 0xd3})
        for (int zone = 0; zone < 256; ++zone)
            for (int flags : {0, 0x40}) CHECK(run(tile, zone, flags, 63, 64) == 0);
    for (int tile : {0xd2, 0xd3})
        for (int flags = 0; flags < 256; ++flags) CHECK(run(tile, 0x80, flags, 63, 64) == 0);
    const int positions[][2] = {{1,1}, {126,126}, {3,4}, {4,3}, {63,64}, {64,63}, {126,1}, {1,126}};
    for (const auto& position : positions)
        for (int tile : {0xd2, 0xd3})
            for (int zone : {0, 0x7f, 0x80, 0xff})
                for (int flags : {0, 0x40}) CHECK(run(tile, zone, flags, position[0], position[1]) == 0);
    CHECK(count == 2688);
    CHECK(hash == 0x351e31cdu); // Independent native call-argument capture.
    return 0;
}

int main()
{
    if (OriginLimits() || OriginFastPaths() || NativeOrigins() || ZoneDefinitions() || PlantPower() || WaterInputs() || StationSources()) return 1;
    const sc2k::sim::BuildingCatalog catalog;
    for (int id : {-1, 256, INT_MIN, INT_MAX}) CHECK(!catalog.FootprintSize(id));

    // Independent native query results for every byte ID, not a copied size table.
    // FNV-1a uses each returned signed16 size in little-endian byte order.
    std::uint32_t hash = 2166136261u;
    for (int id = 0; id < 112; ++id) {
        const auto size = catalog.FootprintSize(id);
        CHECK(size && *size >= 1 && *size <= 4);
        hash = (hash ^ (*size & 0xff)) * 16777619u;
        hash = (hash ^ ((*size >> 8) & 0xff)) * 16777619u;
    }
    CHECK(hash == 0x03dd09d6u); // All112 native low-ID size branches.
#ifdef SC2K_DEMO_DIR
    CHECK(sc2k::sim::OriginalBuildingSizes());
    for (int id = 112; id < 256; ++id) {
        const auto size = catalog.FootprintSize(id);
        CHECK(size && *size >= 1 && *size <= 4);
        hash = (hash ^ (*size & 0xff)) * 16777619u;
        hash = (hash ^ ((*size >> 8) & 0xff)) * 16777619u;
    }
    CHECK(hash == 0xaf7f579du); // All256 independently executed native sizes.
#else
    CHECK(!sc2k::sim::OriginalBuildingSizes());
    for (int id = 112; id < 256; ++id) CHECK(!catalog.FootprintSize(id));
#endif
    std::printf("building catalog tests passed\n");
    return 0;
}
