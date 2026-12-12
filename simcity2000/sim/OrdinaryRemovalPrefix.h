#pragma once
#include "sim/Availability.h"
namespace sc2k::sim {
struct CityModel;
struct OrdinaryRemovalPrefixInput
{
    std::int16_t x=0,y=0; // Cached resolved origin, not original click.
    std::uint8_t originalBuilding=0; // Cached entry type, not current XBLD.
};
struct OrdinaryRemovalPrefixEffects
{
    std::optional<AvailabilitySetterEffects> availability;
    bool sectorAdjusted=false; // Reached native word write, including zero delta.
};
// Exact0044B256..exclusive0044B2FE, after all animation callbacks and before
// footprint mutation. F3/D0/DB/FF enable features0/1/2/3 with ordered frontend
// intents. D7 uses current XTXT/XMIC at cached origin, including records51..60.
// Sector adjustment is wrapping subtraction, not a bit clear. Unreached owners
// and coordinates are not validated. Failed reads preserve state/prior effects;
// successful no-op replaces stale effects. This helper does not run animation,
// footprint/terrain/redraw or actual frontend handlers. Those remain caller work.
bool ApplyOrdinaryRemovalPrefix(const CityModel&,SimulationState&,
    OrdinaryRemovalPrefixInput,OrdinaryRemovalPrefixEffects&,std::string& error);
}
