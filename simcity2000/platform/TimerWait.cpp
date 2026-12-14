#ifdef WIN32

#include "platform/TimerWait.h"
#include "sim/TimerWait.h"
namespace sc2k::platform {
namespace {
struct Win32TimerApi
{
    using Message=MSG;
    const std::function<bool(MSG&)>& filter;
    std::uint32_t TickCount(){return ::GetTickCount();}
    bool PeekTimer(MSG& message){return ::PeekMessageA(&message,nullptr,WM_TIMER,WM_TIMER,PM_REMOVE)!=FALSE;}
    bool PreTranslate(MSG& message){return filter(message);}
    void Translate(MSG& message){::TranslateMessage(&message);}
    void Dispatch(MSG& message){::DispatchMessageA(&message);}
};
}
void WaitForTimerMessages(std::uint32_t& busy,std::int32_t milliseconds,
    const std::function<bool(MSG&)>& preTranslate)
{
    Win32TimerApi api{preTranslate};sim::WaitForTimerMessages(busy,milliseconds,api);
}
}

#endif // WIN32
