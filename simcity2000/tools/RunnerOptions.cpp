#include "RunnerOptions.h"
#include <algorithm>
#include <array>
#include <climits>
#include <string_view>

namespace sc2k::tools {
namespace {
bool Matches(const RunnerArgument& argument, std::string_view ascii)
{
    return argument.size() == ascii.size() && std::equal(ascii.begin(), ascii.end(), argument.begin());
}
bool PathToken(const RunnerArgument& value)
{
    return !value.empty() && value.find(RunnerArgument::value_type{}) == RunnerArgument::npos &&
        (value.size() < 2 || value[0] != '-' || value[1] != '-');
}
bool Decimal(const RunnerArgument& text, std::uint32_t limit, std::uint32_t& value)
{
    if (text.empty()) return false;
    value = 0;
    for (auto c : text) {
        if (c < '0' || c > '9') return false;
        const auto digit = static_cast<std::uint32_t>(c - '0');
        if (value > limit / 10 || (value == limit / 10 && digit > limit % 10)) return false;
        value = value * 10 + digit;
    }
    return true;
}
RunnerOptionsResult Fail(const char* message) { return {std::nullopt, message}; }
} // namespace
RunnerOptionsResult ParseRunnerOptions(const std::vector<RunnerArgument>& arguments)
{
    RunnerOptions result;
    if (arguments.size() == 1 && Matches(arguments[0], "--help")) {
        result.mode = RunnerMode::Help;
        return {result, {}};
    }
    if (!arguments.empty() && Matches(arguments[0], "--compare")) {
        if (arguments.size() != 3 || !PathToken(arguments[1]) || !PathToken(arguments[2]))
            return Fail("compare requires exactly two nonempty paths");
        result.mode = RunnerMode::Compare;
        result.compareLeft = arguments[1]; result.compareRight = arguments[2];
        return {result, {}};
    }
    constexpr std::array<std::string_view, 10> names = {
        "--city", "--ticks", "--seed-game", "--seed-crt", "--seed-feedback",
        "--report", "--assets", "--decision-script", "--growth-root-cost", "--trace-limit"};
    std::array<bool, names.size()> seen{};
    for (std::size_t i = 0; i < arguments.size(); i += 2) {
        std::size_t option = 0;
        while (option < names.size() && !Matches(arguments[i], names[option])) ++option;
        if (option == names.size()) return Fail("unknown option or mixed command modes");
        if (seen[option]) return Fail("duplicate option");
        seen[option] = true;
        if (i + 1 == arguments.size()) return Fail("missing option value");
        const auto& value = arguments[i + 1];
        if (option == 0 || option == 5 || option == 6 || option == 7) {
            if (!PathToken(value)) return Fail("path must be nonempty, contain no NUL and not start with --");
            switch (option) {
            case 0: result.city = value; break;
            case 5: result.report = value; break;
            case 6: result.assets = value; break;
            case 7: result.decisionScript = value; break;
            }
            continue;
        }
        const std::uint32_t limit = option == 1 ? static_cast<std::uint32_t>(INT_MAX) :
            option == 4 ? 65535u : option == 8 ? 255u : option == 9 ? 1000000u : UINT32_MAX;
        std::uint32_t number = 0;
        if (!Decimal(value, limit, number)) return Fail("numeric value must be decimal digits within range");
        switch (option) {
        case 1: result.ticks = static_cast<int>(number); break;
        case 2: result.seeds.game = number; break;
        case 3: result.seeds.crt = number; break;
        case 4: result.seeds.feedback = static_cast<std::uint16_t>(number); break;
        case 8: result.growthRootCost = static_cast<std::uint8_t>(number); break;
        case 9: result.traceLimit = number; break;
        }
    }
    for (std::size_t i = 0; i < 6; ++i) if (!seen[i]) return Fail("missing required run option");
    if (!seen[6]) {
        result.assets = result.city.parent_path();
        if (result.assets.empty()) result.assets = ".";
    }
    return {result, {}};
}
} // namespace sc2k::tools
