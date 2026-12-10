#include "MainFrame.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

IMPLEMENT_DYNAMIC(CMainFrame, CMDIFrameWnd)

BEGIN_MESSAGE_MAP(CMainFrame, CMDIFrameWnd)
END_MESSAGE_MAP()

BOOL CMainFrame::OnCreateClient(LPCREATESTRUCT lpcs, CCreateContext* /*pContext*/)
{
    // TEMPORARY (Task 3 only): remove this override once Task 4 supplies the
    // original menu resources. The default CMDIFrameWnd::OnCreateClient asserts
    // unless a menu bar with at least two items is attached, because it guesses
    // which submenu is the legacy Window menu. Task 9 must delete this override,
    // let the default path run, and verify Window-menu integration:
    // m_hMenuWindow, the MDI child list, and menu enable/update behavior.
    return CreateClient(lpcs, nullptr);
}
