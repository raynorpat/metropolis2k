#pragma once
#include "sim/Notices.h"
#include <optional>
namespace sc2k::sim {
class SimulationState;
class Random;
std::int32_t OrdinanceAmount(const SimulationState&,unsigned id);
struct MonthlyLedgerEffects
{
    std::uint8_t crtDraws=0;
    std::optional<std::uint8_t> selectedPolicy; // Selected even if already enabled or notice suppressed.
};
// Original00463FAC..00464303, after the conditional January settlement and
// its callbacks. Stores current-month histories/accruals BEFORE replacing
// forecast/inventory amounts. Does not settle cash or execute XMIC production.
// Month must be0..11. Accounts, latch, policies, notices, RNG and effects are atomic.
bool UpdateMonthlyLedger(SimulationState& state,Random& random,unsigned month,
    const NoticeInsertionInputs& notices,MonthlyLedgerEffects& effects,std::string& error);
}
