#include "SimcityView.h"
#include "SimcityDoc.h"
#include "SimcityApp.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

IMPLEMENT_DYNCREATE(CSimcityView, CView)

BEGIN_MESSAGE_MAP(CSimcityView, CView)
    ON_WM_DESTROY()
    ON_WM_SIZE()
    ON_WM_ERASEBKGND()
    ON_WM_KEYDOWN()
    ON_WM_MOUSEWHEEL()
    ON_WM_LBUTTONDOWN()
    ON_WM_MBUTTONDOWN()
    ON_WM_MBUTTONUP()
    ON_WM_MOUSEMOVE()
    ON_WM_CAPTURECHANGED()
    ON_MESSAGE(WM_APP + 1, &CSimcityView::OnRenderFailure)
END_MESSAGE_MAP()

void CSimcityView::OnDestroy()
{
    if (palette_.GetSafeHwnd()) palette_.DestroyWindow();
    CView::OnDestroy();
}

void CSimcityView::OnInitialUpdate()
{
    CView::OnInitialUpdate();
    static_cast<CSimcityDoc*>(GetDocument())->UpdateDateTitle();
    CRect client;
    GetClientRect(&client);
    navigation_.Resize(client.Width(), client.Height());
    const auto* doc = static_cast<CSimcityDoc*>(GetDocument());
    navigation_.SetUnderground(doc->Underground());
    if (doc->Ready()) navigation_.SetTurns(doc->City(), doc->Turns());
    Changed();
}

void CSimcityView::Changed() { dirty_ = true; Invalidate(FALSE); }

void CSimcityView::OnUpdate(CView*, LPARAM hint, CObject*)
{
    if (hint == CSimcityDoc::MapChanged) ++mapUpdates_;
    if (hint == CSimcityDoc::UndergroundChanged) {
        navigation_.SetUnderground(static_cast<CSimcityDoc*>(GetDocument())->Underground());
        lastPick_.reset();
    }
    if (hint == CSimcityDoc::RotationChanged) {
        const auto* doc = static_cast<CSimcityDoc*>(GetDocument());
        navigation_.SetTurns(doc->City(), doc->Turns());
    }
    Changed();
}

void CSimcityView::OnDraw(CDC* dc)
{
    const auto* doc = static_cast<CSimcityDoc*>(GetDocument());
    CRect client;
    GetClientRect(&client);
    if (!doc || !doc->Ready() || client.IsRectEmpty() || !renderError_.IsEmpty()) return;
    if (dib_.Width() != client.Width() || dib_.Height() != client.Height()) {
        if (!dib_.Create(client.Width(), client.Height(), theApp.palette))
            renderError_ = "Unable to allocate the map's offscreen bitmap.";
        dirty_ = true;
    }
    if (renderError_.IsEmpty() && dirty_) {
        const auto result = sc2k::render::MapRenderer::Render(doc->City(), dib_, theApp.large,
            theApp.smallmed, navigation_.Viewport(), theApp.special);
        if (!result) renderError_ = CString(result.error.c_str());
        dirty_ = false;
    }
    if (renderError_.IsEmpty() && !dib_.BlitTo(dc->GetSafeHdc()))
        renderError_ = "Unable to copy the rendered map to the window.";
    if (!renderError_.IsEmpty()) PostMessage(WM_APP + 1);
}

LRESULT CSimcityView::OnRenderFailure(WPARAM, LPARAM)
{
    theApp.ReportFailure(renderError_);
    return 0;
}

void CSimcityView::OnSize(UINT type, int width, int height)
{
    CView::OnSize(type, width, height);
    navigation_.Resize(width, height);
    Changed();
}

BOOL CSimcityView::OnEraseBkgnd(CDC*) { return TRUE; }

void CSimcityView::Zoom(int direction, CPoint anchor)
{
    navigation_.Zoom(direction, anchor.x, anchor.y);
    Changed();
}

void CSimcityView::OnKeyDown(UINT key, UINT repeat, UINT flags)
{
    const int step = (::GetKeyState(VK_SHIFT) & 0x8000) ? 128 : 32;
    switch (key) {
    case 'U':
        if (!(flags & KF_REPEAT) && !(::GetKeyState(VK_CONTROL) & 0x8000))
            static_cast<CSimcityDoc*>(GetDocument())->ToggleUnderground();
        return;
    case VK_OEM_4: case VK_OEM_6:
        static_cast<CSimcityDoc*>(GetDocument())->Rotate(key == VK_OEM_6);
        return;
    case VK_LEFT: navigation_.Pan(step, 0); break;
    case VK_RIGHT: navigation_.Pan(-step, 0); break;
    case VK_UP: navigation_.Pan(0, step); break;
    case VK_DOWN: navigation_.Pan(0, -step); break;
    case VK_HOME: navigation_.Reset(); break;
    case VK_ADD: case VK_OEM_PLUS:
    case VK_SUBTRACT: case VK_OEM_MINUS: {
        CRect client; GetClientRect(&client);
        Zoom((key == VK_ADD || key == VK_OEM_PLUS) ? 1 : -1, client.CenterPoint());
        return;
    }
    default: CView::OnKeyDown(key, repeat, flags); return;
    }
    Changed();
}

BOOL CSimcityView::OnMouseWheel(UINT, short delta, CPoint point)
{
    ScreenToClient(&point);
    if (delta) Zoom(delta > 0 ? 1 : -1, point);
    return TRUE;
}

void CSimcityView::OnLButtonDown(UINT flags, CPoint point)
{
    lastPick_.reset();
    const auto* doc = static_cast<CSimcityDoc*>(GetDocument());
    if (doc && doc->Ready() && !dragging_ && renderError_.IsEmpty())
        lastPick_ = navigation_.Pick(doc->City(), point.x, point.y);
    CView::OnLButtonDown(flags, point);
}

void CSimcityView::OnMButtonDown(UINT, CPoint point)
{
    SetFocus();
    SetCapture();
    dragging_ = true;
    dragPoint_ = point;
}

void CSimcityView::OnMButtonUp(UINT, CPoint)
{
    dragging_ = false;
    if (GetCapture() == this) ReleaseCapture();
}

void CSimcityView::OnMouseMove(UINT flags, CPoint point)
{
    if (dragging_ && GetCapture() == this) {
        navigation_.Pan(point.x - dragPoint_.x, point.y - dragPoint_.y);
        dragPoint_ = point;
        Changed();
    }
    CView::OnMouseMove(flags, point);
}

void CSimcityView::OnCaptureChanged(CWnd* window)
{
    dragging_ = false;
    CView::OnCaptureChanged(window);
}
