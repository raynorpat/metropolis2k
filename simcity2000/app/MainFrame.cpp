#include "MainFrame.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

IMPLEMENT_DYNAMIC(CMainFrame, CMDIFrameWnd)

BEGIN_MESSAGE_MAP(CMainFrame, CMDIFrameWnd)
END_MESSAGE_MAP()

BOOL CMainFrame::OnCreateClient(LPCREATESTRUCT lpcs, CCreateContext* /*pContext*/)
{
    // The default CMDIFrameWnd::OnCreateClient asserts unless a menu bar with
    // at least two items is attached, because it guesses which submenu is the
    // legacy Window menu. The original menu resources arrive in Task 4, and
    // Task 9 creates the document templates; until then create the MDI client
    // without a Window menu.
    return CreateClient(lpcs, nullptr);
}
