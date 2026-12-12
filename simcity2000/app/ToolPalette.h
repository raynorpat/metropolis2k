#pragma once

#include <afxwin.h>
#include "ui/ToolLayout.h"
#include <optional>

// Owned by one view even when Windows promotes the popup owner to the frame.
class CToolPalette : public CWnd
{
public:
    // Child coordinates when docked, screen coordinates when floating.
    bool Place(CView& view, bool floating, CPoint position);
    static std::optional<sc2k::ui::ToolLayout> ReadMapControls(CDialog& dialog);
    int Pressed() const { return pressed_; }

private:
    afx_msg int OnMouseActivate(CWnd*, UINT, UINT) { return MA_NOACTIVATE; }
    afx_msg void OnLButtonDown(UINT, CPoint point);
    afx_msg void OnLButtonUp(UINT, CPoint point);
    afx_msg void OnCancelMode();
    afx_msg void OnCaptureChanged(CWnd*);
    afx_msg void OnDestroy();
    DECLARE_MESSAGE_MAP()
    void Cancel();
    sc2k::ui::ToolLayout layout_ = sc2k::ui::ToolLayout::City();
    int pressed_ = -1;
    bool dragging_ = false;
    CPoint anchor_{0,0};
};
