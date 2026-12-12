#include "SimcityApp.h"
#include "MainFrame.h"
#include "SimcityDoc.h"
#include "resource.h"
#include <cstdio>

namespace {
bool Enabled(CMainFrame& frame, UINT id, bool expected)
{
    const auto bar = frame.GetMenu()->GetSafeHmenu();
    for (int i = 0; i < ::GetMenuItemCount(bar); ++i) {
        const auto menu = ::GetSubMenu(bar, i);
        if (!menu || ::GetMenuState(menu, id, MF_BYCOMMAND) == UINT(-1)) continue;
        frame.SendMessage(WM_INITMENUPOPUP, reinterpret_cast<WPARAM>(menu), MAKELPARAM(i, FALSE));
        const auto state = ::GetMenuState(menu, id, MF_BYCOMMAND);
        if (state != UINT(-1) && bool(state & (MF_DISABLED | MF_GRAYED)) != expected) return true;
        std::fprintf(stderr, "Command %u expected enabled=%d, flags=%x\n", id, expected, state);
        return false;
    }
    return false;
}

// Exercise the actual loaded accelerator table without injecting desktop input.
bool ControlKey(CMainFrame& frame, UINT key, bool requireHandled = true)
{
    BYTE previous[256], keys[256]{};
    if (!::GetKeyboardState(previous)) return false;
    keys[VK_CONTROL] = keys[VK_LCONTROL] = 0x80;
    if (!::SetKeyboardState(keys)) return false;
    MSG msg{};
    msg.hwnd = frame.GetSafeHwnd();
    msg.message = WM_KEYDOWN;
    msg.wParam = key;
    const auto handled = frame.PreTranslateMessage(&msg);
    return ::SetKeyboardState(previous) && (!requireHandled || handled);
}
}

bool CSimcityApp::CheckCommandRouting(CSimcityDoc* city)
{
    auto& frame = *static_cast<CMainFrame*>(m_pMainWnd);
    auto fail = [](const char* reason) { std::fprintf(stderr, "%s\n", reason); return false; };
    POSITION pos = city->GetFirstViewPosition();
    auto* view = city->GetNextView(pos);
    frame.MDIActivate(static_cast<CMDIChildWnd*>(view->GetParentFrame()));
    const auto check = [&](bool present, bool running) {
        for (UINT id : {ID_SPEED_PAUSE, ID_SPEED_TURTLE, ID_SPEED_LLAMA, ID_SPEED_CHEETAH, ID_SPEED_SWALLOW})
            if (!Enabled(frame, id, running)) return false;
        return Enabled(frame, ID_CITY_MAP, present) && Enabled(frame, ID_CITY_LOAD, true) &&
            Enabled(frame, ID_APP_EXIT, true) && Enabled(frame, ID_CITY_SAVE, present) && Enabled(frame, ID_CITY_SAVE_AS, present);
    };
    if (frame.ActiveCity() != city || !check(true, true)) return fail("Active command state mismatch");
    const UINT keys[] = {'P', '1', '2', '3', '4'};
    for (unsigned i = 0; i < 5; ++i)
        if (!ControlKey(frame, keys[i]) || unsigned(city->Session().CurrentSpeed()) != i + 1)
            return fail("Speed accelerator mismatch");
    const auto trySave = [&](bool present) {
        frame.SendMessage(WM_COMMAND, ID_CITY_SAVE);
        frame.SendMessage(WM_COMMAND, ID_CITY_SAVE_AS);
        return ControlKey(frame, 'S', present);
    };
    if (!trySave(true)) return fail("Active save routing failed");
    if (!ControlKey(frame, 'M')) return fail("Map accelerator was not handled");
    pos = city->GetFirstViewPosition();
    unsigned views = 0;
    while (pos) { city->GetNextView(pos); ++views; }
    if (views != 2 || frame.ActiveCity() != city) return fail("Map accelerator lost the active document");
    frame.SendMessage(WM_TIMER, 1);
    if (OnIdle(1) || !check(true, false)) return fail("Stopped command state mismatch");
    frame.SendMessage(WM_COMMAND, ID_SPEED_TURTLE);
    if (!ControlKey(frame, 'P', false)) return fail("Stopped speed key setup failed");
    std::puts("SC2K stopped");
    if (!trySave(true)) return fail("Stopped save routing failed");
    if (city->Session().CurrentSpeed() != sc2k::sim::Speed::Swallow ||
        city->Session().Calendar().steps != 9623) return fail("Stopped document accepted speed or time change");
    city->OnCloseDocument();
    if (frame.ActiveCity() || !check(false, false)) return fail("Empty workspace command state mismatch");
    std::puts("SC2K empty");
    if (!trySave(false) || !ControlKey(frame, 'M', false)) return fail("Empty workspace key setup failed");
    if (frame.ActiveCity()) return fail("Empty workspace created a document");
    std::puts("SC2K command routing OK");
    return true;
}
