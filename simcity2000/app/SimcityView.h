#pragma once

#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include <afxwin.h>
#include "render/Dib.h"
#include "ui/MapNavigation.h"
#include "ToolPalette.h"
#include "MapEditor.h"
#include "SimcityDoc.h"

// Each view has its own viewport and cached offscreen frame.
class CSimcityView : public CView
{
    DECLARE_DYNCREATE(CSimcityView)

public:
    CSimcityView() = default;
    ~CSimcityView() override = default;

    void OnDraw(CDC* pDC) override;
    void GoToTile(int x,int y);
    void OnInitialUpdate() override;
    void OnUpdate(CView* sender, LPARAM hint, CObject* object) override;
    unsigned MapUpdates() const { return mapUpdates_; }
    unsigned EditPatches() const { return editPatches_; }
    std::optional<sc2k::render::MapTile> LastPick() const { return lastPick_; }
    bool LayerVisible(int slot) const { return slot>=28 && slot<=31 && visible_[slot-28]; }
    CMapEditor& Editor() { return editor_; }
    CToolPalette& Palette() { return palette_; }
    sc2k::render::Zoom MapZoom() const { return navigation_.Viewport().zoom; }
    sc2k::render::DataLayer CurrentLayer() const { return navigation_.Viewport().dataLayer; }
    void ShowDataLayer(sc2k::render::DataLayer layer)
    {
        navigation_.SetDataLayer(layer);
        lastPick_.reset();
        legendRect_.SetRectEmpty();
        Changed();
    }
    void ApplyTool(int slot, std::optional<bool> underground);
    void RefreshToolCursor();

protected:
    afx_msg void OnDestroy();
    afx_msg void OnSize(UINT type, int width, int height);
    afx_msg BOOL OnEraseBkgnd(CDC* dc);
    afx_msg BOOL OnSetCursor(CWnd*, UINT, UINT);
    afx_msg void OnKeyDown(UINT key, UINT repeat, UINT flags);
    afx_msg BOOL OnMouseWheel(UINT flags, short delta, CPoint point);
    afx_msg void OnLButtonDown(UINT flags, CPoint point);
    afx_msg void OnLButtonUp(UINT flags, CPoint point);
    afx_msg void OnContextMenu(CWnd* window, CPoint screen);
    afx_msg void OnQueryTile();
    afx_msg void OnDisaster(UINT);
    afx_msg void OnUpdateDisaster(CCmdUI*);
    void DrawDisaster(CDC& dc);
    afx_msg void OnMButtonDown(UINT flags, CPoint point);
    afx_msg void OnMButtonUp(UINT flags, CPoint point);
    afx_msg void OnMouseMove(UINT flags, CPoint point);
    afx_msg void OnCaptureChanged(CWnd* window);
    afx_msg LRESULT OnRenderFailure(WPARAM, LPARAM);
    DECLARE_MESSAGE_MAP()
private:
    void Changed();
    std::optional<sc2k::render::MapTile> PickTile(CPoint point);
    void SelectTile(CPoint point) { lastPick_=PickTile(point); }
    afx_msg void OnMouseLeave();
    afx_msg void OnTimer(UINT_PTR id);
    UINT_PTR shakeTimer_=0;
    DWORD shakeStart_=0;
    CPoint shake_{0,0};
    std::optional<sc2k::render::MapTile> hover_;
    bool hoverClear_=false;
    void ApplyStroke();
    void DrawPreview(CDC& dc);
    void UpdateDragEnd(CPoint point);
    std::optional<CSimcityDoc::Drag> preview_;
    void RedrawTree(int x, int y);
    std::optional<sc2k::sim::EditRequest> stroke_;
    unsigned editPatches_ = 0;
    void DrawLegend(CDC& dc);
    CRect legendRect_{0,0,0,0};
    void Zoom(int direction, CPoint anchor);
    sc2k::render::Dib dib_;
    sc2k::ui::MapNavigation navigation_;
    std::optional<sc2k::render::MapTile> lastPick_;
    bool visible_[4]={true,true,true,true};
    void DrawSigns(CDC& dc) const;
    sc2k::render::Viewport RenderViewport() const;
    CToolPalette palette_;
    CMapEditor editor_;
    std::optional<sc2k::render::MapTile> paintTile_;
    int paintHeight_=0,paintY_=0;
    bool dirty_ = true;
    unsigned mapUpdates_ = 0;
    bool dragging_ = false;
    CPoint dragPoint_;
    CString renderError_;
};

#endif // WIN32 && SIMCITY2K_WIN32_MFC
