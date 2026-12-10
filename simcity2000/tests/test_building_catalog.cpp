#include "sim/BuildingCatalog.h"

#include <climits>
#include <cstdio>
#include <cstdint>

#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "FAIL catalog:%d: %s\n", __LINE__, #condition); return 1; } } while (0)

int main()
{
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
    std::printf("building catalog size tests passed\n");
    return 0;
}
