#include "MainFrame.h"
#include "resource.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

IMPLEMENT_DYNAMIC(CMainFrame, CMDIFrameWnd)

BEGIN_MESSAGE_MAP(CMainFrame, CMDIFrameWnd)
    ON_COMMAND(ID_CITY_MAP, &CMainFrame::OnCityMap)
    ON_UPDATE_COMMAND_UI(ID_CITY_MAP, &CMainFrame::OnUpdateCityMap)
END_MESSAGE_MAP()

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
