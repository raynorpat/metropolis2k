// Plain C++ test harness for the SimCity 2000 reconstruction. It has no MFC or
// third-party dependency so it can run headless; the format tests live in the
// companion test_*.cpp files.
#include <cstdint>
#include <cstdio>

int RunCityFileTests();
int RunPaletteTests();
int RunSpriteBankTests();

namespace {

int Fail(const char* message)
{
    std::fprintf(stderr, "FAIL: %s\n", message);
    return 1;
}

} // namespace

int main()
{
    // A couple of harness sanity checks; real loader tests arrive with Task 5.
    const std::uint32_t kCityDimension = 128;
    const std::uint32_t cityWidth = 128;
    const std::uint32_t cityHeight = 128;

    if (cityWidth != kCityDimension)
        return Fail("city width is not 128 tiles");
    if (cityHeight != kCityDimension)
        return Fail("city height is not 128 tiles");
    if (sizeof(std::uint32_t) != 4)
        return Fail("uint32_t is not 4 bytes");

    if (RunCityFileTests() != 0)
        return Fail("CityFile tests failed");
    if (RunPaletteTests() != 0)
        return Fail("Palette tests failed");
    if (RunSpriteBankTests() != 0)
        return Fail("SpriteBank tests failed");

    std::puts("simcity2000_tests: all checks passed");
    return 0;
}
