#include "MainFrame.h"
#include "resource.h"
#include "SimcityDoc.h"
#include "SimcityApp.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

IMPLEMENT_DYNAMIC(CMainFrame, CMDIFrameWnd)

BEGIN_MESSAGE_MAP(CMainFrame, CMDIFrameWnd)
    ON_WM_CREATE()
    ON_WM_DESTROY()
    ON_WM_TIMER()
    ON_UPDATE_COMMAND_UI_RANGE(ID_SPEED_PAUSE, ID_SPEED_CHEETAH, &CMainFrame::OnUpdateSpeed)
    ON_UPDATE_COMMAND_UI_RANGE(ID_SPEED_SWALLOW, ID_SPEED_SWALLOW, &CMainFrame::OnUpdateSpeed)
    ON_COMMAND(ID_CITY_MAP, &CMainFrame::OnCityMap)
    ON_UPDATE_COMMAND_UI(ID_CITY_MAP, &CMainFrame::OnUpdateCityMap)
END_MESSAGE_MAP()

int CMainFrame::OnCreate(LPCREATESTRUCT create)
{
    if (CMDIFrameWnd::OnCreate(create) == -1) return -1;
    if (!SetTimer(1, sc2k::sim::SimulationClock::kHeartbeatMilliseconds, nullptr)) {
        theApp.ReportFailure("Unable to start the simulation timer.");
        return -1;
    }
    return 0;
}

void CMainFrame::OnDestroy()
{
    KillTimer(1);
    CMDIFrameWnd::OnDestroy();
}

CSimcityDoc* CMainFrame::ActiveCity()
{
    auto* child = MDIGetActive();
    auto* city = child ? DYNAMIC_DOWNCAST(CSimcityDoc, child->GetActiveDocument()) : nullptr;
    return city && city->Ready() ? city : nullptr;
}

void CMainFrame::OnTimer(UINT_PTR timer)
{
    if (timer == 1) {
        if (auto* city = ActiveCity()) city->Heartbeat();
    }
    CMDIFrameWnd::OnTimer(timer);
}

void CMainFrame::OnUpdateSpeed(CCmdUI* command)
{
    // Active documents handle their own command UI before this fallback.
    command->Enable(FALSE);
    command->SetRadio(FALSE);
}

HMENU CMainFrame::GetWindowMenuPopup(HMENU menuBar)
{
    // Newspaper follows Windows, and the original popup has no standard MFC
    // Window command IDs. Its Map command identifies it even when a maximized
    // child inserts a system popup at the start of the menu bar.
    for (int i = 0; i < ::GetMenuItemCount(menuBar); ++i) {
        HMENU popup = ::GetSubMenu(menuBar, i);
        if (popup && ::GetMenuState(popup, ID_CITY_MAP, MF_BYCOMMAND) != UINT(-1))
            return popup;
    }
    return CMDIFrameWnd::GetWindowMenuPopup(menuBar);
}

void CMainFrame::OnCityMap()
{
    if (MDIGetActive() && MDIGetActive()->GetActiveDocument()) OnWindowNew();
}

void CMainFrame::OnUpdateCityMap(CCmdUI* command)
{
    auto* child = MDIGetActive();
    command->Enable(child && child->GetActiveDocument());
}
