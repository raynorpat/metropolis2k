#pragma once
#include "sim/Notices.h"
namespace sc2k::sim {
class SimulationState;
class Random;
struct CityAdviceEffects
{
    std::int16_t code=-1; // Native selection: -2severe weather, -1clear,0..14advice.
    std::optional<std::uint32_t> statusResource; // No value means clear status text.
    std::uint8_t crtDraws=0;
};
// Numeric004623EE..004626D1, before status refresh and random-event selection.
// Status CString load/clear is returned as an intent, not executed here. Notice
// insertion is included. Mixed signed/unsigned tests and wrapping subtraction
// preserve the original raw inputs. Utilities/availability/tables are required
// only when reached. Weather resource indices beyond9..11 remain unverified.
// Failure preserves message history, every stream and effects; other state is read-only.
bool UpdateCityAdvice(SimulationState& state,Random& random,
    const std::optional<CityAdviceTables>& tables,const NoticeInsertionInputs& notices,
    CityAdviceEffects& effects,std::string& error);
}
