#pragma once

#ifdef WIN32

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdint>
#include <functional>
namespace sc2k::platform {
// Call on the UI thread. The required filter is the actual app/thread
// PreTranslateMessage service; it may mutate the MSG or execute nested waits.
// PeekMessage's WM_QUIT and nonqueued sent-message behavior is not overridden.
void WaitForTimerMessages(std::uint32_t& busy,std::int32_t milliseconds,
    const std::function<bool(MSG&)>& preTranslate);
}

#endif // WIN32
