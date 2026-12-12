#include "ToolPalette.h"

using sc2k::ui::ToolLayout;

BEGIN_MESSAGE_MAP(CToolPalette, CWnd)
    ON_WM_MOUSEACTIVATE()
    ON_WM_LBUTTONDOWN()
    ON_WM_LBUTTONUP()
    ON_WM_CANCELMODE()
    ON_WM_CAPTURECHANGED()
    ON_WM_DESTROY()
END_MESSAGE_MAP()

bool CToolPalette::Place(CView& view, bool floating, CPoint position)
{
    const bool visible = m_hWnd && (GetStyle() & WS_VISIBLE);
    if (m_hWnd && !DestroyWindow()) return false;
    const auto name = AfxRegisterWndClass(0, ::LoadCursor(nullptr, IDC_ARROW));
    const CRect rect(position, CSize(ToolLayout::CityWidth, ToolLayout::CityHeight));
    if (!CreateEx(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, name, "",
                  floating ? WS_POPUP : WS_CHILD, rect, &view, 0)) return false;
    if (visible) ShowWindow(SW_SHOWNOACTIVATE);
    return true;
}

std::optional<ToolLayout> CToolPalette::ReadMapControls(CDialog& dialog)
{
    std::array<sc2k::ui::ToolRect, 10> controls;
    for (int i = 0; i < 10; ++i) {
        auto* control = dialog.GetDlgItem(316 + i);
        if (!control) return std::nullopt;
        CRect rect;
        control->GetWindowRect(&rect);
        dialog.ScreenToClient(&rect);
        controls[i] = {rect.left, rect.top, rect.right, rect.bottom};
    }
    auto layout = ToolLayout::MapDialog(controls);
    for (int i = 0; i < layout.Count(); ++i)
        layout.SetEnabled(i, dialog.GetDlgItem(316 + i)->IsWindowEnabled() != FALSE);
    return layout;
}

void CToolPalette::OnLButtonDown(UINT, CPoint point)
{
    Cancel();
    dragging_ = layout_.InGrip(point.x, point.y);
    if (!dragging_) {
        pressed_ = layout_.Hit(point.x, point.y);
        if (pressed_ < 0) return;
    }
    anchor_ = point;
    SetCapture();
    if (::GetCapture() != m_hWnd) Cancel();
}

void CToolPalette::OnLButtonUp(UINT, CPoint point)
{
    const bool move = dragging_ && ::GetCapture() == m_hWnd;
    Cancel();
    if (!move) return;
    ClientToScreen(&point);
    if (GetStyle() & WS_CHILD) GetParent()->ScreenToClient(&point);
    SetWindowPos(nullptr, point.x - anchor_.x, point.y - anchor_.y, 0, 0,
                 SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void CToolPalette::Cancel()
{
    dragging_ = false;
    pressed_ = -1;
    if (::GetCapture() == m_hWnd) ::ReleaseCapture();
}

void CToolPalette::OnCancelMode()
{
    Cancel();
    CWnd::OnCancelMode();
}

void CToolPalette::OnCaptureChanged(CWnd* next)
{
    dragging_ = false;
    pressed_ = -1;
    CWnd::OnCaptureChanged(next);
}

void CToolPalette::OnDestroy()
{
    Cancel();
    CWnd::OnDestroy();
}
