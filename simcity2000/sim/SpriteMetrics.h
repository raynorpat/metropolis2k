#pragma once
#include "sim/MarkerSprite.h"
namespace sc2k::data { struct SpriteBankResult; }
namespace sc2k::sim {
// Original metadata import order: bank2 SPECIAL, bank0 LARGE, bank1 SMALLMED.
// Reads directory metadata only, retaining no raster/bank references. Later
// records replace earlier IDs. Unfilled slots remain explicitly unknown.
// Failure preserves output. Only fields representable by the original keyed
// 1500-slot table and signed-word record count are accepted; no clamping.
bool BuildSpriteMetrics(const data::SpriteBankResult& special,
    const data::SpriteBankResult& large,const data::SpriteBankResult& smallmed,
    std::vector<MarkerSpriteMetrics>& metrics,std::string& error);
}
