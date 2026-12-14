#pragma once
#include <cstdint>
namespace sc2k::sim {
// Complete0044C72D protocol over a syscall port. Api owns Message and supplies
// TickCount, PeekTimer, PreTranslate, Translate and Dispatch. The same mutable
// message flows through all three callbacks. Production uses actual Win32/MFC.
// Preserve the original unsigned absolute deadline (including wrap behavior),
// mandatory first iteration and raw busy restoration on normal return only.
// Do not add idle work, Sleep, WM_QUIT handling or exception-time restoration.
template<class Api>
void WaitForTimerMessages(std::uint32_t& busy,std::int32_t milliseconds,Api& api)
{
    const auto saved=busy;busy=1;
    const std::uint32_t deadline=api.TickCount()+static_cast<std::uint32_t>(milliseconds);
    typename Api::Message message;
    do{
        if(api.PeekTimer(message)&&!api.PreTranslate(message)){
            api.Translate(message);api.Dispatch(message);
        }
    }while(api.TickCount()<deadline);
    busy=saved;
}
}
