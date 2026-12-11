#pragma once
#include "sim/OriginalTables.h"
#include <cstdint>
#include <string>
namespace sc2k::sim {
struct MessageHistory;
struct NoticeInsertionInputs
{
    NoticeInsertionInputs(std::optional<NoticePriorities> priorities,std::uint32_t resourcesUnavailable,
        std::uint32_t suppressed):priorities(priorities),resourcesUnavailable(resourcesUnavailable),suppressed(suppressed){}
    const std::optional<NoticePriorities> priorities;
    const std::uint32_t resourcesUnavailable; // Native004B6B74
    const std::uint32_t suppressed; // Native004B3914
};
// Native0046B500 numeric queue insertion. Suppression precedes resource/ID
// lookup. New records precede equal priority; only slots0..6 participate.
bool InsertNotice(MessageHistory& messages,const NoticeInsertionInputs& inputs,
                  std::int16_t id,std::uint8_t parameter,std::string& error);
// Complete native00469DBA. Ages and sorts slots0..6 only; does not consume RNG.
// The raw resource-unavailable flag bypasses all table/ID checks. Otherwise
// missing rates and signed IDs outside0..79 fail without publishing changes.
bool AgeNotices(MessageHistory& messages,const std::optional<NoticeDecayRates>& rates,
                std::uint32_t resourcesUnavailable,std::string& error);
}
