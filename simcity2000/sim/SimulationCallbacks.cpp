#include "sim/SimulationCallbacks.h"
#include "sim/Random.h"

namespace sc2k::sim {
std::uint32_t Phase21MusicCallback(Random& random,std::int16_t liveSpeed,std::uint32_t playbackState)
{
    if(playbackState!=0)return playbackState;
    const int speed=liveSpeed==1 ? 2 : liveSpeed;
    const int divisor=(speed-1)*24; // Nonzero for every signed16 input after remapping1.
    const int draw=random.Crt();
    if(draw%divisor!=0)return static_cast<std::uint32_t>(draw/divisor);
    // The selected rand%19 value is discarded by native playback's ID gate,
    // but consuming this second draw is observable by subsequent simulation.
    random.Crt();
    return 1;
}
}
