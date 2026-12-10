#include "SimcityApp.h"

#include "MainFrame.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

CSimcityApp theApp;

BOOL CSimcityApp::InitInstance()
{
    if (!CWinApp::InitInstance())
        return FALSE;

    // Skeleton shell: create the MDI frame directly. Task 9 replaces this with
    // the two CMultiDocTemplate objects (resource IDs 3 and 0x4D) and the
    // document/view wiring recovered by Task 2.
    auto* pFrame = new CMainFrame;
    if (!pFrame->Create(NULL, _T("SimCity 2000")))
    {
        delete pFrame;
        return FALSE;
    }

    m_pMainWnd = pFrame;
    pFrame->ShowWindow(m_nCmdShow);
    pFrame->UpdateWindow();
    return TRUE;
}
