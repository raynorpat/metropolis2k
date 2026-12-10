#include "SimcityApp.h"

#include "MainFrame.h"
#include "resource.h"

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

    // Attach the extracted Win32 menu when the resources are available (the
    // SC2K_DEMO_DIR build embeds them; a resource-free configure still runs).
    LPCTSTR menu_name = nullptr;
    if (::FindResource(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDR_MAINFRAME),
                       RT_MENU) != nullptr)
    {
        menu_name = MAKEINTRESOURCE(IDR_MAINFRAME);
    }

    if (!pFrame->Create(nullptr, _T("SimCity 2000"), WS_OVERLAPPEDWINDOW,
                        CFrameWnd::rectDefault, nullptr, menu_name))
    {
        delete pFrame;
        return FALSE;
    }

    HICON large_icon = static_cast<HICON>(::LoadImage(
        AfxGetInstanceHandle(), MAKEINTRESOURCE(IDR_MAINFRAME_ICON),
        IMAGE_ICON, 0, 0, LR_DEFAULTSIZE | LR_SHARED));
    HICON small_icon = static_cast<HICON>(::LoadImage(
        AfxGetInstanceHandle(), MAKEINTRESOURCE(IDR_MAINFRAME_ICON),
        IMAGE_ICON, 16, 16, LR_SHARED));
    if (small_icon == nullptr)
        small_icon = large_icon;
    if (large_icon != nullptr)
        pFrame->SetIcon(large_icon, TRUE);
    if (small_icon != nullptr)
        pFrame->SetIcon(small_icon, FALSE);

    m_pMainWnd = pFrame;
    pFrame->ShowWindow(m_nCmdShow);
    pFrame->UpdateWindow();
    return TRUE;
}
