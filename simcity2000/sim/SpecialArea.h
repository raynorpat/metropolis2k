#pragma once
#include <array>
#include <cstdint>
#include <string>
namespace sc2k::sim {
struct CityModel;
class SimulationState;
class Random;
enum class SpecialAreaEffectKind : std::uint8_t { Message,Center };
struct SpecialAreaEffect
{
    SpecialAreaEffectKind kind=SpecialAreaEffectKind::Message;
    std::int16_t first=0,second=0; // Message resource ID, or center x/y.
};
struct SpecialAreaEffects
{
    std::array<SpecialAreaEffect,2> items{};
    unsigned count=0; // Consume in order; the initial decision is already resolved.
};
// Complete native0040F806 numeric behavior after an explicit initial dialog
// response: only raw answer7 declines. Other responses follow the native accept
// path. Decline needs no map input and sets special state1 without RNG draws.
// Acceptance requires retained XUND; no implicit absence default is supplied.
// Commits XZON/counts/special/Game RNG and ordered presentation effects together.
// Does not show/repeat the offer, refresh availability or complete phase22.
bool ResolveSpecialAreaOffer(CityModel& city,SimulationState& state,Random& random,
    std::uint32_t answer,SpecialAreaEffects& effects,std::string& error);
}
