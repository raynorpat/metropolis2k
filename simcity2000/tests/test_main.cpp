// Plain C++ test harness for the SimCity 2000 reconstruction. It has no MFC or
// third-party dependency so it can run headless. argv[1] selects a suite
// (city, palette, sprites, text, render, map, navigation) or defaults to all;
// CTest uses the selectors
// so a failure names the loader that broke.
#include <cstdint>
#include <cstdio>
#include <cstring>

int RunCityFileTests();
int RunPaletteTests();
int RunSpriteBankTests();
int RunTextBankTests();
int RunRenderTests();
int RunMapRendererTests();
int RunMapNavigationTests();

namespace {

int Fail(const char* message)
{
    std::fprintf(stderr, "FAIL: %s\n", message);
    return 1;
}

} // namespace

int main(int argc, char** argv)
{
    const char* selector = argc > 1 ? argv[1] : "all";
    const bool runCity =
        std::strcmp(selector, "all") == 0 || std::strcmp(selector, "city") == 0;
    const bool runPalette = std::strcmp(selector, "all") == 0 ||
                            std::strcmp(selector, "palette") == 0;
    const bool runSprites = std::strcmp(selector, "all") == 0 ||
                            std::strcmp(selector, "sprites") == 0;
    const bool runText = std::strcmp(selector, "all") == 0 ||
                         std::strcmp(selector, "text") == 0;

    const bool runRender = std::strcmp(selector, "all") == 0 ||
                           std::strcmp(selector, "render") == 0;
    const bool runMap = std::strcmp(selector, "all") == 0 ||
                        std::strcmp(selector, "map") == 0;
    const bool runNavigation = std::strcmp(selector, "all") == 0 ||
                               std::strcmp(selector, "navigation") == 0;
    if (!runCity && !runPalette && !runSprites && !runText && !runRender && !runMap && !runNavigation) {
        std::fprintf(stderr,
                     "unknown test suite '%s' (expected all, city, palette, "
                     "sprites, text, render, map or navigation)\n",
                     selector);
        return 2;
    }

    // Harness sanity checks; the loader suites are selected by argv[1].
    const std::uint32_t kCityDimension = 128;
    const std::uint32_t cityWidth = 128;
    const std::uint32_t cityHeight = 128;

    if (cityWidth != kCityDimension)
        return Fail("city width is not 128 tiles");
    if (cityHeight != kCityDimension)
        return Fail("city height is not 128 tiles");
    if (sizeof(std::uint32_t) != 4)
        return Fail("uint32_t is not 4 bytes");

    int failures = 0;
    if (runCity)
        failures += RunCityFileTests();
    if (runPalette)
        failures += RunPaletteTests();
    if (runSprites)
        failures += RunSpriteBankTests();
    if (runText)
        failures += RunTextBankTests();
    if (runRender)
        failures += RunRenderTests();
    if (runMap)
        failures += RunMapRendererTests();
    if (runNavigation)
        failures += RunMapNavigationTests();

    if (failures != 0)
        return Fail("one or more test suites failed");

    std::puts("simcity2000_tests: all checks passed");
    return 0;
}
