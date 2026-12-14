#pragma once
#include <cstdint>
namespace sc2k::sim {
class Random;
// Original0041E9FA(this,0), returning raw EAX bits. Both environment inputs
// are required: live004B6D74 speed and music-object+42 playback DWORD.
// Preserves conditional CRT draws even when presentation is disabled. Random
// selectors0..18 cannot reach native playback's accepted10000..10018 range.
// No default playback policy, MCI lifecycle or full phase21 execution implied.
std::uint32_t Phase21MusicCallback(Random& random,std::int16_t liveSpeed,std::uint32_t playbackState);
}
