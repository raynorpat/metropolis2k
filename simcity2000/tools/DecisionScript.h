#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
namespace sc2k::tools {
struct DecisionRecord {std::uint32_t step=0,answer=0;};
struct DecisionScript {std::vector<DecisionRecord> records;};
// Strict ASCII grammar (therefore UTF-8): exact version header, LF/CRLF,
// increasing decimal elapsed steps0..INT_MAX, raw uint32 answers. Final newline
// optional. No BOM, blank records, comments or whitespace other than one TAB.
// Returns owned values, never pointers into the supplied lease buffer.
std::optional<DecisionScript> ParseDecisionScript(const std::vector<std::uint8_t>& bytes,std::string& error);
}
