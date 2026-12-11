#pragma once
#include <array>
#include <cstdint>
namespace sc2k::sim {
// Explicit owners at the ending callback boundary. These are raw32-bit fields,
// not Boolean-normalized values or another live pacing clock.
struct TerminalRuntime
{
    std::uint32_t scenarioActive=0;    // 004B3944
    std::uint32_t cityActive=0;        // 004B6B70
    std::uint32_t requestedAppState=0; // 004B6D90
    std::uint32_t pendingAppChange=0;  // 004B6BB8
    std::uint32_t modal=0;             // 004D27D0
};
enum class TerminalEffectKind : std::uint8_t { Sound,Text,Dialog };
struct TerminalEvent
{
    TerminalEffectKind kind=TerminalEffectKind::Sound;
    std::uint16_t resource=0,messageResource=0;
    TerminalRuntime visible; // Original state at the outgoing request.
};
struct TerminalEffects
{
    std::array<TerminalEvent,3> events{};
    unsigned count=0;
    bool stopsCity=false; // A new request, independent of incoming cityActive bits.
};
// Complete numeric0040FE6C:0 scenario failure,1 success,2 bankruptcy; other
// signed16 codes have no requests and only clear the modal field. Sound/text/
// dialog effects are returned in original order, with pre-clear state snapshots.
// Actual frontend playback/resource allocation/modal dispatch remain external.
// The caller owns runtime and consumes effects once after its enclosing commit.
TerminalEffects ApplyTerminalCallback(TerminalRuntime& runtime,std::int16_t code) noexcept;
}
