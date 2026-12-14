#pragma once

#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include <afxwin.h>

class CMyMDIChildWnd : public CMDIChildWnd
{
    DECLARE_DYNCREATE(CMyMDIChildWnd)
    afx_msg void OnMDIActivate(BOOL active, CWnd* next, CWnd* previous);
    DECLARE_MESSAGE_MAP()
};

#endif // WIN32 && SIMCITY2K_WIN32_MFC
