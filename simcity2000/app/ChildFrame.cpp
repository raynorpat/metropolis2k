#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include "ChildFrame.h"
#include "MainFrame.h"
#include "SimcityDoc.h"
IMPLEMENT_DYNCREATE(CMyMDIChildWnd, CMDIChildWnd)

BEGIN_MESSAGE_MAP(CMyMDIChildWnd, CMDIChildWnd)
    ON_WM_MDIACTIVATE()
END_MESSAGE_MAP()

void CMyMDIChildWnd::OnMDIActivate(BOOL active, CWnd* next, CWnd* previous)
{
    CMDIChildWnd::OnMDIActivate(active, next, previous);
    if (auto* city=DYNAMIC_DOWNCAST(CSimcityDoc,GetActiveDocument()))
        city->ActivateInformation(active!=FALSE);
    if (active || !next)
        static_cast<CMainFrame*>(GetMDIFrame())->RefreshStatus();
}

#endif // WIN32 && SIMCITY2K_WIN32_MFC
