// Plain C++ harness smoke check for the SimCity 2000 reconstruction. This is
// not format coverage: real loader/golden tests replace it in Task 5 onward. It
// has no MFC or third-party dependency so it can run headless.
#include <cstdint>
#include <cstdio>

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

    std::puts("harness_smoke: placeholder checks OK (real loader tests arrive in Task 5)");
    return 0;
}
