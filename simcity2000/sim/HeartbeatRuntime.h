#pragma once
#include <cstdint>
namespace sc2k::sim {
struct HeartbeatRuntime
{
    std::uint32_t ticks=0,modalLatch=0,countdown=0xffffffff; // 004CE12C/128,004B6A68.
    std::uint16_t appMode=0,speed=3,trialParity=0; // 004B302C,004B6D74,004CE130.
    std::uint32_t paletteEnabled=0,fastPaletteDirty=0,cyclePaletteDirty=0; // 004B6D88/84/80.
    std::uint32_t pending=0,audioCountdown=0; // 004B6D78,004D2774.
    std::uint32_t status=0xffffffff,statusDirty=0,sessionFlag=0; // 004B6D90,004B6BB8,004B6B70.
    std::uint32_t mainFrameToken=0; // Opaque owner identity from004CE560, never a host pointer.
};
// Source00407C7E..00407CB8, after countdown/status but before palette callbacks.
void UpdateHeartbeatTickFlags(HeartbeatRuntime& runtime) noexcept;
// Source00407D41..00407DDA. Caller supplies the native cached/reloaded mode word,
// not a second read of appMode. No tick increment, callback or calendar advance.
void UpdateHeartbeatPacing(HeartbeatRuntime& runtime,std::uint16_t cachedMode) noexcept;
}
