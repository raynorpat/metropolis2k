#include "ChildFrame.h"
#include "MainFrame.h"
IMPLEMENT_DYNCREATE(CMyMDIChildWnd, CMDIChildWnd)

BEGIN_MESSAGE_MAP(CMyMDIChildWnd, CMDIChildWnd)
    ON_WM_MDIACTIVATE()
END_MESSAGE_MAP()

void CMyMDIChildWnd::OnMDIActivate(BOOL active, CWnd* next, CWnd* previous)
{
    CMDIChildWnd::OnMDIActivate(active, next, previous);
    if (active || !next)
        static_cast<CMainFrame*>(GetMDIFrame())->RefreshStatus();
}
