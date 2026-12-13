#pragma once

#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include <afxwin.h>
#include <afxcmn.h>
#include "ui/PaletteRouting.h"
#include "sim/FacilityEdits.h"
#include <optional>

class CSimcityView;

// Owned by one view even when Windows promotes the popup owner to the frame.
class CToolPalette : public CWnd
{
public:
    // Child coordinates when docked, screen coordinates when floating.
    bool Place(CSimcityView& view, bool floating, CPoint position);
    static std::optional<sc2k::ui::ToolLayout> ReadMapControls(CDialog& dialog);
    int Pressed() const { return tools_.Pressed(); }
    int Selected() const { return tools_.Selected(); }
    int SelectedCommand() const { return tools_.Command(Selected()); }
    int Cursor() const { return tools_.Cursor(::GetSystemMetrics(SM_CXSCREEN)); }
    void Escape();
    void Refresh();
    void Fit(int width, int height);
    bool Scroll(short delta);
    bool Choose(int slot, int command = 0);
    std::optional<sc2k::sim::FacilityKind> SelectedFacility() const;
    bool CheckFacilityDialog(int slot);
    bool BuildFlyout(int slot, CMenu& menu) const;
    BOOL PreTranslateMessage(MSG* message) override;

private:
    afx_msg int OnMouseActivate(CWnd*, UINT, UINT) { return MA_NOACTIVATE; }
    afx_msg void OnLButtonDown(UINT, CPoint point);
    afx_msg void OnLButtonUp(UINT, CPoint point);
    afx_msg void OnRButtonUp(UINT, CPoint point);
    afx_msg void OnTimer(UINT_PTR timer);
    afx_msg void OnPaint();
    afx_msg BOOL OnMouseWheel(UINT, short delta, CPoint);
    afx_msg void OnCancelMode();
    afx_msg void OnCaptureChanged(CWnd*);
    afx_msg void OnDestroy();
    DECLARE_MESSAGE_MAP()
    void Cancel();
    void Flyout(int slot);
    void UpdateTips();
    CSimcityView* view_ = nullptr;
    sc2k::ui::PaletteRouting tools_;
    sc2k::sim::FacilityKind arcology_=sc2k::sim::FacilityKind::Plymouth;
    sc2k::sim::FacilityKind plant_=sc2k::sim::FacilityKind::Coal;
    CBitmap icons_;
    CMenu choices_;
    CToolTipCtrl tips_;
    bool positioned_ = false;
    bool underground_ = false;
    bool dragging_ = false;
    CPoint anchor_{0,0};
};

#endif // WIN32 && SIMCITY2K_WIN32_MFC
