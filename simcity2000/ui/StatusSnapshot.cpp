#include "ui/StatusSnapshot.h"
#include "sim/SimulationSession.h"
#include <algorithm>

namespace sc2k::ui {
namespace {
std::string Grouped(std::int64_t value)
{
    auto digits = std::to_string(value);
    for (auto pos = digits.size(); pos > 3; pos -= 3)
        digits.insert(pos - 3, 1, ',');
    return digits;
}
}

StatusSnapshot StatusSnapshot::Read(const sim::SimulationSession* session)
{
    if (!session || !session->Ready()) return {};
    const auto date = session->Calendar();
    const auto& state = session->State();
    return {date.year, date.month, state.census.population, state.treasury, state.census.demand,
            session->CurrentSpeed() == sim::Speed::Pause};
}

std::string StatusSnapshot::Date() const
{
    static constexpr const char* months[] = {
        "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    if (month >= 12) return {};
    return std::string(months[month]) + " " + std::to_string(year);
}

std::string StatusSnapshot::Text() const
{
    if (month >= 12) return {};
    const std::int64_t cash = funds;
    auto text = (paused ? "*PAUSED*    " : "") + Date() + "    Population " + Grouped(population)
              + "    Funds " + (cash < 0 ? "-$" : "$") + Grouped(cash < 0 ? -cash : cash);
    text += " ";
    for (unsigned i = 0; i < demand.size(); ++i) {
        text += "   ";
        text += "RCI"[i];
        text += demand[i] > 0 ? " +" : " ";
        text += std::to_string(demand[i]);
    }
    return text;
}

int StatusSnapshot::BarHeight(unsigned sector, int extent) const
{
    // 0041CCB1 truncates toward zero. Loaded values can exceed the census limits.
    if (sector >= demand.size() || extent <= 0) return 0;
    const auto value = std::clamp<int>(demand[sector], -2000, 2000);
    return static_cast<int>(std::int64_t(value) * extent / 2000);
}
}
