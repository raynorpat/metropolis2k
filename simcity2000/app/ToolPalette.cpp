#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include "ToolPalette.h"
#include "DialogPlacement.h"
#include "ChoiceArt.h"
#include "SimcityApp.h"
#include "ui/StatusSnapshot.h"
#include "InformationWindow.h"
#include "SimcityView.h"
#include "SimcityDoc.h"
#include <algorithm>

using sc2k::ui::ToolLayout;
namespace {
// Private selection codes returned by dialogs 113 and 151.
using Kind=sc2k::sim::FacilityKind;
constexpr int arcologyBase=50100;
constexpr int arcologies=int(Kind::Launch)-int(Kind::Plymouth)+1;
constexpr int plantBase=50000;
constexpr int plants=int(sc2k::sim::FacilityKind::Pump);

class FacilityDialog final : public CDialog {
    const sc2k::sim::SimulationState& state_;
    bool arc_;
    int Count() const { return arc_ ? arcologies : plants; }
    int Button() const { return arc_ ? 256 : 120; }
    int Info() const { return arc_ ? 260 : 3; }
    const sc2k::sim::FacilitySpec* Option(int i) const {
        return FacilityOption(state_,Kind((arc_?int(Kind::Plymouth):0)+i));
    }
    BOOL OnInitDialog() override {
        CDialog::OnInitDialog();
        for (int i=0;i<Count();++i) {
            const auto* spec=Option(i);
            if (!arc_) {
                auto* frame=GetDlgItem(331+i+(i>=3));
                frame->ShowWindow(spec?SW_SHOW:SW_HIDE);
                if (spec) frame->SetWindowText(spec->name);
            }
            if (!spec) continue;
            GetDlgItem(Button()+i)->SetWindowText(spec->name);
            GetDlgItem(Button()+i)->ShowWindow(SW_SHOW);
            GetDlgItem(Info()+i)->ShowWindow(SW_SHOW);
        }
        sc2k::ui::CenterGameDialog(*this);
        return TRUE;
    }
    afx_msg void OnDrawItem(int id,LPDRAWITEMSTRUCT item) {
        const int i=id-Button();
        if (i<0 || i>=Count()) { CDialog::OnDrawItem(id,item); return; }
        const auto* spec=Option(i);
        if (!spec) return;
        auto* dc=CDC::FromHandle(item->hDC);
        int save=dc->SaveDC();
        CRect rect(item->rcItem);
        dc->FillSolidRect(rect,GetSysColor(COLOR_BTNFACE));
        dc->DrawEdge(rect,item->itemState&ODS_SELECTED?EDGE_SUNKEN:EDGE_RAISED,BF_RECT|BF_ADJUST);
        dc->SelectObject(GetFont());
        dc->SetBkMode(TRANSPARENT);
        if (arc_) {
            dc->DrawText(spec->name,rect,DT_CENTER|DT_TOP|DT_SINGLELINE);
            rect.top+=dc->GetTextExtent("M").cy;
        }
        CString cost;
        cost.Format("$%d",spec->cost);
        dc->DrawText(cost,rect,DT_CENTER|DT_BOTTOM|DT_SINGLELINE);
        if (item->itemState&ODS_FOCUS) dc->DrawFocusRect(rect);
        rect.bottom-=dc->GetTextExtent(cost).cy;
        DrawChoiceTile(*dc,rect,spec->id);
        dc->RestoreDC(save);
    }
    BOOL OnCommand(WPARAM w,LPARAM l) override {
        int id=LOWORD(w);
        for (int i=0;i<Count();++i) {
            const auto* spec=Option(i);
            if (!spec) continue;
            if (id==Button()+i) { EndDialog((arc_?arcologyBase:plantBase)+i); return TRUE; }
            if (id==Info()+i) {
                CString text;
                text.Format("%d x %d tiles, $%d",spec->size,spec->size,spec->cost);
                MessageBox(text,spec->name);
                return TRUE;
            }
        }
        return CDialog::OnCommand(w,l);
    }
    DECLARE_MESSAGE_MAP()
public:
    FacilityDialog(const sc2k::sim::SimulationState& state,bool arc)
        :CDialog(arc?151:113),state_(state),arc_(arc) {}
};
BEGIN_MESSAGE_MAP(FacilityDialog,CDialog)
    ON_WM_DRAWITEM()
END_MESSAGE_MAP()
}

BEGIN_MESSAGE_MAP(CToolPalette, CWnd)
    ON_WM_MOUSEACTIVATE()
    ON_WM_LBUTTONDOWN()
    ON_WM_LBUTTONUP()
    ON_WM_RBUTTONUP()
    ON_WM_TIMER()
    ON_WM_PAINT()
    ON_WM_MOUSEWHEEL()
    ON_WM_CANCELMODE()
    ON_WM_CAPTURECHANGED()
    ON_WM_DESTROY()
END_MESSAGE_MAP()

bool CToolPalette::Place(CSimcityView& view, bool floating, CPoint position)
{
    if (!icons_.GetSafeHandle() && !icons_.LoadBitmap(2)) return false;
    if (!choices_.GetSafeHmenu() && !choices_.LoadMenu(136)) return false;
    const bool visible = m_hWnd && (GetStyle() & WS_VISIBLE);
    if (m_hWnd && !DestroyWindow()) return false;
    view_ = &view;
    positioned_ = false;
    const auto name = AfxRegisterWndClass(0, ::LoadCursor(nullptr, IDC_ARROW));
    const CRect rect(position, CSize(ToolLayout::CityWidth, ToolLayout::CityHeight));
    if (!CreateEx(WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, name, "",
                  floating ? WS_POPUP : WS_CHILD, rect, &view, 0)) return false;
    if (!tips_.Create(this,TTS_ALWAYSTIP)) return false;
    tips_.SetMaxTipWidth(250);
    Refresh();
    if (visible) ShowWindow(SW_SHOWNOACTIVATE);
    return true;
}

void CToolPalette::Refresh()
{
    if (!m_hWnd) return;
    const auto* doc = static_cast<CSimcityDoc*>(view_->GetDocument());
    if (!doc || !doc->Ready()) return;
    const auto& availability = doc->Session().State().availability;
    const int previous = Selected();
    if (availability.initialized) {
        auto masks=availability.masks;
        masks[2]=doc->Session().Disasters().Mask();
        tools_.SetMasks(masks);
    }
    if (previous==5 && Selected()<0) tools_.Select(21); // 004353DD consumes a reward.
    if (previous != Selected()) view_->RefreshToolCursor();
    const auto zoom = view_->MapZoom();
    tools_.ZoomLimits(zoom != sc2k::render::Zoom::Small, zoom != sc2k::render::Zoom::Large);
    underground_ = doc->Underground();
    UpdateTips();
    Invalidate(FALSE);
}

void CToolPalette::UpdateTips()
{
    constexpr UINT names[] = {8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,28,29,
                               30,31,33,32,34,35,37,235,36,38,39,40,41,42,43,44,45};
    if (!tips_.GetSafeHwnd()) return;
    for (int i=0; i<tools_.Layout().Count(); ++i) {
        CString label;
        label.LoadString(names[i]);
        if (!tools_.Layout().Enabled(i)) label += " (unavailable)";
        else if (tools_.Count(i)) {
            CString choice;
            choices_.GetSubMenu(i)->GetMenuString(tools_.Command(i), choice, MF_BYCOMMAND);
            label += " - " + choice + "\nHold or right-click for choices.";
        }
        const auto r = tools_.Layout().Bounds(i);
        const CRect rect(r.left,r.top,r.right,r.bottom);
        tips_.DelTool(this,i+1);
        tips_.AddTool(this,label,rect,i+1);
    }
}

void CToolPalette::OnPaint()
{
    CPaintDC dc(this);
    CDC src;
    src.CreateCompatibleDC(&dc);
    auto* old = src.SelectObject(&icons_);
    const auto* doc=static_cast<CSimcityDoc*>(view_->GetDocument());
    const COLORREF face = RGB(192,192,192), light = RGB(255,255,255), shadow = RGB(70,70,70);
    CRect client;
    GetClientRect(&client);
    dc.FillSolidRect(client,face);
    dc.Draw3dRect(client,light,shadow);
    for (int y : {3,6,9}) dc.Draw3dRect(5,y,85,2,shadow,light);
    for (int i=0; i<tools_.Layout().Count(); ++i) {
        const auto r = tools_.Layout().Bounds(i);
        const auto icon = tools_.Icon(i);
        const int w = icon.right-icon.left, h = icon.bottom;
        const bool down = (i>=22 && i<=26 && doc && doc->InformationWindow(CInformationWindow::Commands[i-22])) ||
                          (view_ && view_->LayerVisible(i)) || i == Pressed() || i == Selected() || (i == 32 && underground_);
        const int x = (r.left+r.right-w)/2 + down, y = (r.top+r.bottom-h)/2 + down;
        dc.BitBlt(x,y,w,h,&src,icon.left,0,SRCCOPY);
        if (!tools_.Layout().Enabled(i)) {
            for (int row=0; row<h; ++row)
                for (int col=row%2; col<w; col+=2) dc.SetPixelV(x+col,y+row,face);
        }
        const CRect rect(r.left,r.top,r.right,r.bottom);
        dc.Draw3dRect(rect,down ? shadow : light,down ? light : shadow);
        if (tools_.Count(i) && tools_.Layout().Enabled(i))
            for (int n=1; n<=4; ++n) dc.FillSolidRect(r.right-2-n,r.bottom-6+n,n,1,shadow);
    }
    src.SelectObject(old);
    if (doc && doc->Ready()) {
        // 0041CCB1 reserves (66,256)-(92,320) beside palette slots 22..27.
        const auto status=sc2k::ui::StatusSnapshot::Read(&doc->Session());
        constexpr COLORREF colors[]={RGB(0,255,0),RGB(0,0,255),RGB(233,233,74)};
        constexpr int centers[]={72,79,86};
        for (int i=0;i<3;++i) {
            const int height=status.BarHeight(i,24);
            if (height) dc.FillSolidRect(centers[i]-2,height>0 ? 280-height : 297,
                                         4,abs(height),colors[i]);
        }
        CRect label(66,281,92,297);
        dc.Draw3dRect(label,shadow,light);
        auto* font=dc.SelectStockObject(DEFAULT_GUI_FONT);
        dc.SetBkMode(TRANSPARENT);
        dc.SetTextColor(RGB(0,0,0));
        dc.DrawText("RCI",label,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        dc.SelectObject(font);
    }
}

void CToolPalette::Fit(int width, int height)
{
    if (!m_hWnd || !(GetStyle() & WS_CHILD) || width <= 0 || height <= 0) return;
    CRect r;
    GetWindowRect(&r);
    view_->ScreenToClient(&r);
    const int right = (std::max)(0,width-r.Width());
    const int bottom = height-r.Height();
    const int x = positioned_ ? std::clamp<int>(r.left,0,right) : (std::max)(0,right-8);
    const int y = std::clamp<int>(positioned_ ? r.top : 8,(std::min)(0,bottom),(std::max)(0,bottom));
    SetWindowPos(nullptr,x,y,0,0,SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

BOOL CToolPalette::OnMouseWheel(UINT, short delta, CPoint)
{
    return Scroll(delta);
}

bool CToolPalette::Scroll(short delta)
{
    if (!delta) return false;
    CRect client, r;
    view_->GetClientRect(&client);
    if (!(GetStyle() & WS_CHILD) || client.Height() >= ToolLayout::CityHeight) return false;
    GetWindowRect(&r);
    view_->ScreenToClient(&r);
    positioned_ = true;
    SetWindowPos(nullptr,r.left,r.top+(delta > 0 ? 60 : -60),0,0,SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    Fit(client.Width(),client.Height());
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
    dragging_ = tools_.Layout().InGrip(point.x, point.y);
    if (!dragging_ && !tools_.Press(point.x,point.y)) return;
    if (!dragging_) theApp.PlayEffect(505);
    anchor_ = point;
    SetCapture();
    if (::GetCapture() != m_hWnd) Cancel();
    else if (tools_.Count(Pressed())) SetTimer(1,500,nullptr);
    Invalidate(FALSE);
}

void CToolPalette::OnLButtonUp(UINT, CPoint point)
{
    if (::GetCapture() != m_hWnd) return;
    const bool move = dragging_;
    const int slot = tools_.Release(point.x,point.y);
    Cancel();
    if (!move) {
        if (slot >= 0) Choose(slot);
        return;
    }
    positioned_ = true;
    ClientToScreen(&point);
    if (GetStyle() & WS_CHILD) GetParent()->ScreenToClient(&point);
    SetWindowPos(nullptr, point.x - anchor_.x, point.y - anchor_.y, 0, 0,
                 SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    CRect client;
    view_->GetClientRect(&client);
    Fit(client.Width(),client.Height());
}

BOOL CToolPalette::PreTranslateMessage(MSG* message)
{
    if (tips_.GetSafeHwnd() && message->message == WM_MOUSEMOVE) tips_.RelayEvent(message);
    return CWnd::PreTranslateMessage(message);
}

std::optional<Kind> CToolPalette::SelectedFacility() const
{
    const int command=SelectedCommand();
    if (command==32839) return plant_;
    if (command==32849) return arcology_;
    if (!command) return {};
    return sc2k::sim::FacilityChoice(Selected(),command-tools_.CommandAt(Selected(),0));
}

bool CToolPalette::Choose(int slot, int command)
{
    if (!m_hWnd) return false;
    const bool arc=slot==5 && command>=arcologyBase && command<arcologyBase+arcologies;
    if (arc || (slot==3 && command>=plantBase && command<plantBase+plants)) {
        const auto kind=arc ? Kind(int(Kind::Plymouth)+command-arcologyBase) : Kind(command-plantBase);
        const auto* doc=static_cast<CSimcityDoc*>(view_->GetDocument());
        if (!doc || !doc->Ready() || !FacilityOption(doc->Session().State(),kind) ||
            !tools_.Select(slot,arc ? 32849 : 32839)) return false;
        (arc ? arcology_ : plant_)=kind;
    } else if (!tools_.Select(slot,command)) return false;
    view_->ApplyTool(slot,tools_.Underground());
    UpdateTips();
    Invalidate(FALSE);
    return true;
}

bool CToolPalette::BuildFlyout(int slot, CMenu& menu) const
{
    if (!tools_.Count(slot) || !tools_.Layout().Enabled(slot) || !menu.CreatePopupMenu()) return false;
    auto* source = choices_.GetSubMenu(slot);
    if (!source || source->GetMenuItemCount() != tools_.Count(slot)) return false;
    for (int i=0; i<tools_.Count(slot); ++i) {
        if (!tools_.Available(slot,i)) continue;
        const auto id = source->GetMenuItemID(i);
        CString label;
        if (id != UINT(tools_.CommandAt(slot,i)) || !source->GetMenuString(i,label,MF_BYPOSITION))
            return false;
        const UINT flags = id == UINT(tools_.Command(slot)) ? MF_CHECKED : MF_UNCHECKED;
        if (!menu.AppendMenu(flags,id,label)) return false;
    }
    return menu.GetMenuItemCount() > 0;
}

void CToolPalette::Flyout(int slot)
{
    Cancel();
    CMenu menu;
    if (!BuildFlyout(slot,menu)) return;
    const auto r = tools_.Layout().Bounds(slot);
    CPoint pos(r.right,r.top);
    ClientToScreen(&pos);
    const HWND owner = m_hWnd;
    int command = ::TrackPopupMenu(menu.GetSafeHmenu(),TPM_RETURNCMD | TPM_NONOTIFY |
        TPM_RIGHTBUTTON,pos.x,pos.y,0,owner,nullptr);
    if (!command || !::IsWindow(owner)) return;
    if (command==32839 || command==32849) {
        auto* doc=static_cast<CSimcityDoc*>(view_->GetDocument());
        if (!doc || !doc->Ready()) return;
        command=int(FacilityDialog(doc->Session().State(),command==32849).DoModal());
        if (command<plantBase || !::IsWindow(owner)) return;
    }
    Choose(slot,command);
}

void CToolPalette::OnTimer(UINT_PTR timer)
{
    if (timer != 1) { CWnd::OnTimer(timer); return; }
    if (::GetCapture() != m_hWnd || Pressed() < 0) return;
    CPoint point;
    ::GetCursorPos(&point);
    ScreenToClient(&point);
    if (tools_.Layout().Hit(point.x,point.y) == Pressed()) Flyout(Pressed());
    else Cancel();
}

void CToolPalette::OnRButtonUp(UINT, CPoint point)
{
    Flyout(tools_.Layout().Hit(point.x,point.y));
}

void CToolPalette::Escape()
{
    if (m_hWnd) Cancel();
    tools_.Escape();
}

void CToolPalette::Cancel()
{
    dragging_ = false;
    tools_.Cancel();
    KillTimer(1);
    Invalidate(FALSE);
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
    tools_.Cancel();
    KillTimer(1);
    Invalidate(FALSE);
    CWnd::OnCaptureChanged(next);
}

void CToolPalette::OnDestroy()
{
    Cancel();
    if (tips_.GetSafeHwnd()) tips_.DestroyWindow();
    CWnd::OnDestroy();
}

bool CToolPalette::CheckFacilityDialog(int slot)
{
    const bool arc=slot==5;
    auto* doc=static_cast<CSimcityDoc*>(view_->GetDocument());
    FacilityDialog dialog(doc->Session().State(),arc);
    if (!dialog.Create(arc?151:113,this)) return false;
    int count=0;
    for (int i=0;i<(arc?arcologies:plants);++i) {
        if (!(dialog.GetDlgItem((arc?256:120)+i)->GetStyle()&WS_VISIBLE)) continue;
        if (!Choose(slot,(arc?arcologyBase:plantBase)+i)) return false;
        ++count;
    }
    dialog.DestroyWindow();
    return count>0;
}

#endif // WIN32 && SIMCITY2K_WIN32_MFC
