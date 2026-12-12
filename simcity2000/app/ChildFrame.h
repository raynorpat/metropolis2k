#pragma once
#include <afxwin.h>

class CMyMDIChildWnd : public CMDIChildWnd
{
    DECLARE_DYNCREATE(CMyMDIChildWnd)
    afx_msg void OnMDIActivate(BOOL active, CWnd* next, CWnd* previous);
    DECLARE_MESSAGE_MAP()
};
