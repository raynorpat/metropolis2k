#pragma once

#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include <afxwin.h>

namespace sc2k::ui {
inline CPoint DialogOrigin(CWnd& dialog)
{
    const auto* frame=AfxGetMainWnd();
    const HWND owner=frame ? frame->GetSafeHwnd() : dialog.GetSafeHwnd();
    MONITORINFO info{sizeof(info)};
    if (!::GetMonitorInfo(::MonitorFromWindow(owner,MONITOR_DEFAULTTONEAREST),&info))
        ::SystemParametersInfo(SPI_GETWORKAREA,0,&info.rcWork,0);
    const CRect work(info.rcWork);
    CRect bounds;
    dialog.GetWindowRect(bounds);
    // Keep the close button accessible even on a small display.
    return CPoint(work.left+(work.Width()>bounds.Width() ? (work.Width()-bounds.Width())/2 : 0),
                  work.top+(work.Height()>bounds.Height() ? (work.Height()-bounds.Height())/2 : 0));
}

inline void CenterGameDialog(CWnd& dialog)
{
    const auto origin=DialogOrigin(dialog);
    dialog.SetWindowPos(nullptr,origin.x,origin.y,0,0,SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOZORDER);
}
}

#endif // WIN32 && SIMCITY2K_WIN32_MFC
