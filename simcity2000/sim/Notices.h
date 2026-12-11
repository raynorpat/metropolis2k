#pragma once
#include "sim/OriginalTables.h"
#include <cstdint>
#include <string>
namespace sc2k::sim {
struct MessageHistory;
// Complete native00469DBA. Ages and sorts slots0..6 only; does not consume RNG.
// The raw resource-unavailable flag bypasses all table/ID checks. Otherwise
// missing rates and signed IDs outside0..79 fail without publishing changes.
bool AgeNotices(MessageHistory& messages,const std::optional<NoticeDecayRates>& rates,
                std::uint32_t resourcesUnavailable,std::string& error);
}
