#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include "SimcityApp.h"
#include "SimcityDoc.h"
#include "SimcityView.h"
#include "tools/GameplayEncoding.h"
#include "tools/ReportHash.h"
#include <vector>
#include <algorithm>
#include "MainFrame.h"
#include "resource.h"
#include <climits>
#include <cstdio>
#include <cstring>
#include <afxext.h>

namespace {
bool CheckDemandGraph(CStatusBar& status)
{
    if (!(status.GetPaneStyle(1) & SBPS_OWNERDRAW)) return false;
    CDC dc;
    CBitmap bitmap;
    if (!dc.CreateCompatibleDC(nullptr) || !bitmap.CreateBitmap(48, 24, 1, 32, nullptr)) return false;
    auto* old = dc.SelectObject(&bitmap);
    if (!old) return false;
    DRAWITEMSTRUCT draw{};
    draw.itemID = 1;
    draw.rcItem = {0, 0, 48, 24};
    draw.hDC = dc.GetSafeHdc();
    status.DrawItem(&draw);
    // DEMOCITY starts with demand 1277, 1865, 2000. At extent 10 that is 6, 9, 10 pixels.
    const bool matches = dc.GetPixel(12,6) == RGB(0,255,0) && dc.GetPixel(12,5) == ::GetSysColor(COLOR_BTNFACE) &&
        dc.GetPixel(24,3) == RGB(0,0,255) && dc.GetPixel(36,2) == RGB(233,233,74);
    dc.SelectObject(old);
    return matches;
}

// Paint through the view's normal cache into an offscreen 32-bit target.
// Hidden MDI children do not receive the usual visible WM_PAINT sequence.
std::vector<DWORD> PaintMap(CSimcityView& view)
{
    constexpr int width = 800, height = 600;
    CRect client;
    view.GetClientRect(&client);
    if (client.Width() != width || client.Height() != height)
        view.SetWindowPos(nullptr, 0, 0, width, height, SWP_NOZORDER | SWP_NOACTIVATE);
    CDC dc;
    if (!dc.CreateCompatibleDC(nullptr)) return {};
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = width;
    info.bmiHeader.biHeight = -height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    void* pixels = nullptr;
    CBitmap bitmap;
    if (!bitmap.Attach(::CreateDIBSection(dc, &info, DIB_RGB_COLORS, &pixels, nullptr, 0))) return {};
    auto* old = dc.SelectObject(&bitmap);
    if (!old) return {};
    view.OnDraw(&dc);
    ::GdiFlush();
    dc.SelectObject(old);
    auto* start = static_cast<DWORD*>(pixels);
    if (std::all_of(start, start + width * height, [start](DWORD pixel) { return pixel == *start; }))
        return {};
    return {start, start + width * height};
}

class ModalClockCheck : public CDialog
{
public:
    ModalClockCheck(CMainFrame* frame, CSimcityDoc* city) : frame_(frame), city_(city) {}
    bool unchanged = false;
protected:
    BOOL OnInitDialog() override
    {
        CDialog::OnInitDialog();
        PostMessage(WM_APP + 2); // handled by the real modal message loop
        return TRUE;
    }
    afx_msg LRESULT OnProbe(WPARAM, LPARAM)
    {
        before_ = city_->Session().Calendar().steps;
        for (int i = 0; i < 8; ++i) frame_->SendMessage(WM_TIMER, 1);
        // Return to the modal pump and allow it to become idle before a later
        // timer checks the date. A synchronous assertion would not test this.
        if (!SetTimer(2, 50, nullptr)) EndDialog(IDCANCEL);
        return 0;
    }
    afx_msg void OnTimer(UINT_PTR timer)
    {
        if (timer != 2) { CDialog::OnTimer(timer); return; }
        KillTimer(2);
        unchanged = city_->Session().Calendar().steps == before_;
        EndDialog(IDOK);
    }
    DECLARE_MESSAGE_MAP()
private:
    CMainFrame* frame_;
    CSimcityDoc* city_;
    std::uint32_t before_ = 0;
};
BEGIN_MESSAGE_MAP(ModalClockCheck, CDialog)
    ON_MESSAGE(WM_APP + 2, &ModalClockCheck::OnProbe)
    ON_WM_TIMER()
END_MESSAGE_MAP()

bool CheckFacility(CSimcityDoc& city, CSimcityView& first, CSimcityView& second)
{
    const auto place=[&](int id,int price) {
        const auto before=PaintMap(first);
        const auto funds=city.Session().State().treasury;
        if (before.empty() || before!=PaintMap(second)) return false;
        for (int py=180;py<440;py+=5) for (int px=160;px<680;px+=9) {
            const auto point=MAKELPARAM(px,py);
            first.SendMessage(WM_LBUTTONDOWN,MK_LBUTTON,point);
            if (::GetCapture()!=first.m_hWnd) continue;
            const auto pick=first.LastPick();
            if (!pick || PaintMap(first)==before || PaintMap(second)!=before ||
                city.Session().State().treasury!=funds) return false;
            first.SendMessage(WM_LBUTTONUP,0,point);
            const auto after=PaintMap(first);
            return !::GetCapture() && city.City().xbld[pick->x*128+pick->y]==id &&
                city.Session().State().treasury==funds-price && after!=before && after==PaintMap(second);
        }
        return false;
    };
    if (!first.Palette().Choose(14,32879) || city.Underground() || !place(13,20)) return false;
    if (!first.Palette().Choose(5,32847) || !second.Palette().Choose(5,32847) || !place(219,0))
        return false;
    return first.Palette().Selected()==21 && second.Palette().Selected()==21 &&
        !first.Palette().Choose(5,32847) && !second.Palette().Choose(5,32847);
}

bool CheckEdit(CSimcityDoc& city, CSimcityView& first, CSimcityView& second)
{
    using namespace sc2k::sim;
    for (auto* view : {&first,&second}) {
        if (!view->Palette().Choose(19)) return false;
        view->SendMessage(WM_KEYDOWN,VK_HOME);
    }
    const auto before = PaintMap(first);
    if (before.empty() || PaintMap(second) != before) return false;
    const auto a = first.MapUpdates(), b = second.MapUpdates();
    const auto funds = city.Session().State().treasury;
    if (city.CommitEdit({EditTool::Trees,0,0,true}).status != EditStatus::Cancelled ||
        first.MapUpdates()!=a || second.MapUpdates()!=b ||
        PaintMap(first)!=before || PaintMap(second)!=before) return false;
    // Try a bare edge tile visible at small zoom. Use the real pick and capture path.
    if (!first.Palette().Choose(1,32836)) return false;
    const sc2k::render::Viewport viewport{sc2k::render::Zoom::Small,396,56};
    for (int x=0; x<128; ++x) {
        const int i=x*128+127;
        if (city.City().xbld[i] || city.City().xter[i] || (city.City().xbit[i]&4)) continue;
        const auto p=sc2k::render::MapRenderer::Project(x,127,city.City().altm[i],0,viewport);
        for (int dy=-5; dy<=1; ++dy) {
            const auto point=MAKELPARAM(p.x+4,p.y+dy);
            const auto picked=sc2k::render::MapRenderer::Pick(city.City(),viewport,int(p.x+4),int(p.y+dy));
            if (!picked || picked->x!=x || picked->y!=127 || p.x+4<0) continue;
            first.SendMessage(WM_LBUTTONDOWN,MK_LBUTTON|MK_CONTROL,point);
            if (PaintMap(first)==PaintMap(second)) return false; // Captured bulldozer outline.
            first.SendMessage(WM_LBUTTONUP,MK_CONTROL,point);
            if (city.Session().State().treasury!=funds) return false;
            first.SendMessage(WM_LBUTTONDOWN,MK_LBUTTON,point);
            const int tree = city.City().xbld[i];
            CRect palette;
            first.Palette().GetWindowRect(&palette);
            first.ScreenToClient(&palette);
            first.Palette().SetWindowPos(nullptr,int(p.x),int(p.y+dy)-1,0,0,
                SWP_NOZORDER|SWP_NOSIZE|SWP_NOACTIVATE);
            first.SendMessage(WM_MOUSEMOVE,MK_LBUTTON,point);
            first.Palette().SetWindowPos(nullptr,palette.left,palette.top,0,0,
                SWP_NOZORDER|SWP_NOSIZE|SWP_NOACTIVATE);
            if (city.Session().State().treasury!=funds-3) return false;
            first.SendMessage(WM_MBUTTONDOWN,MK_LBUTTON|MK_MBUTTON,point);
            first.SendMessage(WM_MBUTTONUP,MK_LBUTTON,point);
            if (::GetCapture()!=first.m_hWnd) return false;
            first.SendMessage(WM_MOUSEMOVE,MK_LBUTTON,point);
            first.SendMessage(WM_KEYDOWN,VK_ESCAPE);
            first.SendMessage(WM_MOUSEMOVE,MK_LBUTTON,point);
            if (::GetCapture() || city.Session().State().treasury!=funds-6 || city.City().xbld[i]!=tree+1 ||
                first.MapUpdates()!=a+2 || second.MapUpdates()!=b+2 ||
                first.EditPatches()!=2 || second.EditPatches()!=2) return false;
            const auto edited=PaintMap(first);
            if (edited==before || PaintMap(second)!=edited) return false;
            first.SendMessage(WM_KEYDOWN,VK_HOME);
            second.SendMessage(WM_KEYDOWN,VK_HOME);
            if (PaintMap(first)!=edited || PaintMap(second)!=edited) return false;
            if (!first.Palette().Choose(1,32837)) return false;
            first.SendMessage(WM_LBUTTONDOWN,MK_LBUTTON,point);
            first.SendMessage(WM_LBUTTONUP,0,point);
            if (!(city.City().xbit[i]&4) || city.Session().State().treasury!=funds-106 ||
                PaintMap(first)==edited || PaintMap(second)!=PaintMap(first)) return false;
            first.SendMessage(WM_LBUTTONDOWN,MK_CONTROL|MK_LBUTTON,point);
            if (PaintMap(first)==PaintMap(second)) return false; // Captured bulldozer outline.
            first.SendMessage(WM_LBUTTONUP,MK_CONTROL,point);
            const auto cleared=PaintMap(first);
            if (::GetCapture() || (city.City().xbit[i]&4) ||
                city.Session().State().treasury!=funds-107 || cleared!=PaintMap(second)) return false;
            if (!first.Palette().Choose(9,32866)) return false;
            const auto start=first.MapUpdates(),other=second.MapUpdates();
            first.SendMessage(WM_LBUTTONDOWN,MK_LBUTTON,point);
            first.SendMessage(WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(400,300));
            if (::GetCapture()!=first.m_hWnd || PaintMap(first)==cleared || PaintMap(second)!=cleared ||
                city.Session().State().treasury!=funds-107) return false;
            first.SendMessage(WM_KEYDOWN,VK_ESCAPE);
            first.SendMessage(WM_LBUTTONUP,0,point);
            if (::GetCapture() || PaintMap(first)!=cleared || first.MapUpdates()!=start ||
                second.MapUpdates()!=other || !first.Palette().Choose(9,32866)) return false;
            first.SendMessage(WM_LBUTTONDOWN,MK_LBUTTON,point);
            first.SendMessage(WM_LBUTTONUP,0,point);
            if ((city.City().xzon[i]&15)!=2 || city.Session().State().treasury!=funds-117 ||
                first.MapUpdates()!=start+1 || second.MapUpdates()!=other+1 ||
                PaintMap(first)==cleared || PaintMap(first)!=PaintMap(second)) return false;
            // A matching first pick still has a visible outline. Losing capture cancels the charge.
            const auto zoned=PaintMap(first);
            first.SendMessage(WM_LBUTTONDOWN,MK_LBUTTON,point);
            const auto preview=PaintMap(first);
            if (preview.size()!=zoned.size() || preview.empty()) return false;
            bool outlined=false;
            for (int row=int(p.y)-4;row<=p.y;++row) for (int col=int(p.x);col<=p.x+8;++col) {
                if (row>=0 && row<600 && col>=0 && col<800 && preview[row*800+col]!=zoned[row*800+col])
                    outlined=true;
            }
            second.SetCapture();
            first.SendMessage(WM_LBUTTONUP,0,point);
            ::ReleaseCapture();
            if (!outlined || PaintMap(first)!=zoned || city.Session().State().treasury!=funds-117 ||
                first.MapUpdates()!=start+1 || second.MapUpdates()!=other+1) return false;
            if (!first.Palette().Choose(0,32835)) return false;
            first.SendMessage(WM_LBUTTONDOWN,MK_LBUTTON,point);
            first.SendMessage(WM_LBUTTONUP,0,point);
            if (::GetCapture() || (city.City().xzon[i]&15) || city.Session().State().treasury!=funds-118 ||
                PaintMap(first)!=cleared || PaintMap(second)!=cleared) return false;
            if (!first.Palette().Choose(10,32867)) return false;
            // Select the endpoint through the captured view, including child-window clipping.
            first.SendMessage(WM_LBUTTONDOWN,MK_LBUTTON,point);
            if (!first.LastPick() || first.LastPick()->x!=x || first.LastPick()->y!=127) return false;
            for (int row=int(p.y)-12;row<int(p.y);++row) for (int col=int(p.x)+8;col<int(p.x)+120;++col) {
                first.SendMessage(WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(col,row));
                const auto end=first.LastPick();
                if (!end || !ZoneEligible(city.City(),end->x,end->y)) continue;
                const int j=end->x*128+end->y;
                if (i==j || (city.City().xbit[j]&4) || (city.City().xzon[j]&15)==3) continue;
                const auto price=ZonePrice(city.City(),{3,x,127,end->x,end->y,true});
                if (!price || *price<10 || *price>funds-118) continue;
                first.SendMessage(WM_LBUTTONUP,0,MAKELPARAM(col,row));
                if (::GetCapture() || (city.City().xzon[i]&15)!=3 || (city.City().xzon[j]&15)!=3 ||
                    city.Session().State().treasury!=funds-118-*price || first.MapUpdates()!=start+3 ||
                    second.MapUpdates()!=other+3 || PaintMap(first)!=PaintMap(second)) return false;
                if (!first.Palette().Choose(6,32853)) return false;
                const auto commercial=PaintMap(first);
                const auto balance=city.Session().State().treasury;
                const auto road=PlanTransport(city.City(),city.Session().State(),
                    {TransportTool::Road,x,127,end->x,end->y});
                if (!road || road->tiles.size()<2) return false;
                for (bool cancel : {true,false}) {
                    first.SendMessage(WM_LBUTTONDOWN,MK_LBUTTON,point);
                    first.SendMessage(WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(col,row));
                    if (::GetCapture()!=first.m_hWnd || PaintMap(first)==commercial ||
                        PaintMap(second)!=commercial || city.Session().State().treasury!=balance) return false;
                    if (cancel) first.SendMessage(WM_KEYDOWN,VK_ESCAPE);
                    first.SendMessage(WM_LBUTTONUP,0,MAKELPARAM(col,row));
                    if (::GetCapture()) return false;
                    if (cancel && (PaintMap(first)!=commercial || !first.Palette().Choose(6,32853))) return false;
                }
                for (int tile : road->tiles)
                    if (city.City().xbld[tile]<29 || city.City().xbld[tile]>43) return false;
                if (city.Session().State().treasury!=balance-road->charge ||
                    first.MapUpdates()!=start+4 || second.MapUpdates()!=other+4 ||
                    PaintMap(first)==commercial || PaintMap(first)!=PaintMap(second)) return false;
                CMenu power;
                if (!first.Palette().BuildFlyout(3,power)) return false;
                if (power.GetMenuItemID(1)!=32839 || !first.Palette().CheckFacilityDialog(3) ||
                    !first.Palette().Choose(3,50000+int(FacilityKind::Hydro)) ||
                    first.Palette().SelectedFacility()!=FacilityKind::Hydro ||
                    !first.Palette().Choose(3,32838) || city.Underground()) return false;
                const auto cash=city.Session().State().treasury;
                first.SendMessage(WM_LBUTTONDOWN,MK_LBUTTON,point);
                first.SendMessage(WM_LBUTTONUP,0,point);
                if (!(city.City().xbit[i]&0x80) || city.Session().State().treasury!=cash-2 ||
                    PaintMap(first)!=PaintMap(second)) return false;
                if (!first.Palette().Choose(4,32840) || !city.Underground()) return false;
                const auto underground=PaintMap(first);
                if (underground.empty() || underground!=PaintMap(second)) return false;
                for (int py=220;py<380;py+=4) for (int px=220;px<580;px+=8) {
                    const auto sample=MAKELPARAM(px,py);
                    first.SendMessage(WM_LBUTTONDOWN,MK_LBUTTON,sample);
                    const auto pick=first.LastPick();
                    if (::GetCapture()!=first.m_hWnd) continue;
                    if (!pick || (*city.City().xund)[pick->x*128+pick->y] ||
                        city.City().xter[pick->x*128+pick->y]) {
                        first.SendMessage(WM_KEYDOWN,VK_ESCAPE);
                        if (!first.Palette().Choose(4,32840)) return false;
                        continue;
                    }
                    const int tile=pick->x*128+pick->y;
                    const int surface=city.City().xbld[tile];
                    if (PaintMap(first)==underground || PaintMap(second)!=underground) return false;
                    first.SendMessage(WM_LBUTTONUP,0,sample);
                    return !::GetCapture() && (*city.City().xund)[tile]>=16 &&
                        (city.City().xbit[tile]&0x20) && city.City().xbld[tile]==surface &&
                        city.Session().State().treasury==cash-5 && PaintMap(first)!=underground &&
                        PaintMap(first)==PaintMap(second);
                }
                return false;
            }
            return false;
        }
    }
    return false;
}

// Drive the actual modal command through its nested message pump.
class QueryCheck : public CWnd
{
public:
    ~QueryCheck() { if (GetSafeHwnd()) DestroyWindow(); }
    CString tile, power, crime;
    bool observed = false;
protected:
    static BOOL CALLBACK Inspect(HWND window, LPARAM param)
    {
        auto& check = *reinterpret_cast<QueryCheck*>(param);
        auto* dialog = CWnd::FromHandle(window);
        CString title, where, service, rating;
        dialog->GetWindowText(title);
        if (title != "Query Tile") return TRUE;
        dialog->GetDlgItemText(IDC_QUERY_TILE, where);
        dialog->GetDlgItemText(IDC_QUERY_POWER, service);
        dialog->GetDlgItemText(IDC_QUERY_CRIME, rating);
        check.observed = where == check.tile && service == check.power && rating.Find(check.crime) >= 0;
        dialog->PostMessage(WM_COMMAND, check.dismiss_);
        return FALSE;
    }
    afx_msg void OnTimer(UINT_PTR id)
    {
        dismiss_ = static_cast<UINT>(id);
        ::EnumThreadWindows(::GetCurrentThreadId(), Inspect, reinterpret_cast<LPARAM>(this));
    }
    DECLARE_MESSAGE_MAP()
private:
    UINT dismiss_ = IDCANCEL;
};
BEGIN_MESSAGE_MAP(QueryCheck, CWnd)
    ON_WM_TIMER()
END_MESSAGE_MAP()

class RemovalWaitClockCheck : public CWnd
{
public:
    RemovalWaitClockCheck(CSimcityApp& app,CMainFrame& frame,CSimcityDoc& city)
        :app_(app),frame_(frame),city_(city),before_(city.Session().Calendar().steps){}
    ~RemovalWaitClockCheck(){if(GetSafeHwnd())DestroyWindow();}
    bool observed=true;
    unsigned callbacks=0;
protected:
    afx_msg void OnTimer(UINT_PTR timer)
    {
        ++callbacks;observed&=app_.RemovalInProgress();
        frame_.SendMessage(WM_TIMER,1);app_.OnIdle(1);
        observed&=city_.Session().Calendar().steps==before_;
        if(timer==1){
            observed&=PostMessage(WM_TIMER,2)!=FALSE;
            for(unsigned attempt=0;attempt<32&&callbacks<2;++attempt)app_.WaitForRemovalAnimation(0);
            observed&=callbacks==2&&app_.RemovalInProgress();
        }
    }
    DECLARE_MESSAGE_MAP()
private:
    CSimcityApp& app_;CMainFrame& frame_;CSimcityDoc& city_;std::uint32_t before_;
};
BEGIN_MESSAGE_MAP(RemovalWaitClockCheck,CWnd)
    ON_WM_TIMER()
END_MESSAGE_MAP()
} // namespace

// Extend the existing bounded startup check through real MFC routing. No
// private clock mutation or alternate scheduling path is used by the check.
bool CSimcityApp::CancelAnnualBudgetForSmoke()
{
    if (!smokeTest_) return false;
    ++smokeBudgets_;
    return true;
}

bool CSimcityApp::CheckLiveClock(CSimcityDoc* city)
{
    const auto master = palette.colors;
    auto fail = [this](const char* message) { ReportFailure(message); return false; };
    auto* frame = static_cast<CMainFrame*>(m_pMainWnd);
    POSITION position = city->GetFirstViewPosition();
    auto* view = city->GetNextView(position);
    frame->MDIActivate(static_cast<CMDIChildWnd*>(view->GetParentFrame()));
    auto* status = DYNAMIC_DOWNCAST(CStatusBar, frame->GetDlgItem(AFX_IDW_STATUS_BAR));
    if (!status || status->GetPaneText(0).IsEmpty())
        return fail("Status area did not show the active city.");
    if (city->Session().Calendar().steps == 9623 && city->Session().State().controls.difficulty == 0) {
        for (int attempt = 0; attempt < 3; ++attempt) {
            frame->SendMessage(WM_TIMER, 1);
            if (OnIdle(1) || city->Session().Calendar().steps != 9623)
                return fail("Failed simulation published state or retried idle.");
        }
        std::puts("SC2K failed tick remained stopped");
        return true;
    }
    const auto loadedBuildings = city->City().xbld;
    if (city->Session().Calendar().steps == INT_MAX) {
        frame->SendMessage(WM_TIMER, 1);
        if (city->Session().CurrentSpeed() != sc2k::sim::Speed::Swallow || OnIdle(1) ||
            city->Session().Calendar().steps != INT_MAX)
            return fail("Clock check: saturated Swallow did not terminate idle work.");
        std::puts("SC2K clock limit OK: Swallow stops at INT_MAX");
        std::fflush(stdout);
        return true;
    }
    if (frame->ActiveCity() != city || city->Session().Calendar().steps != 9610 ||
        city->Session().Calendar().year != 1982 || city->Session().Calendar().month != 0 ||
        city->Session().CurrentSpeed() != sc2k::sim::Speed::Cheetah)
        return fail("Clock check: initial demo clock or active document is wrong.");

    if (status->GetPaneText(0) != "Jan 1982    Population 9,330    Funds $967,006    R +1277   C +1865   I +2000")
        return fail("Status area disagrees with demo MISC values.");
    if (!CheckDemandGraph(*status)) return fail("Status demand graph has incorrect colors or heights.");
    const UINT commands[] = {ID_SPEED_PAUSE, ID_SPEED_TURTLE, ID_SPEED_LLAMA,
                            ID_SPEED_CHEETAH, ID_SPEED_SWALLOW};
    auto menuState = [&](UINT selected, bool enabled) {
        auto* menu = frame->GetMenu();
        for (int i = 0; menu && i < menu->GetMenuItemCount(); ++i) {
            HMENU popup = ::GetSubMenu(menu->GetSafeHmenu(), i);
            if (::GetMenuState(popup, ID_SPEED_PAUSE, MF_BYCOMMAND) == UINT(-1)) continue;
            frame->SendMessage(WM_INITMENUPOPUP, reinterpret_cast<WPARAM>(popup), MAKELPARAM(i, FALSE));
            for (UINT command : commands) {
                const auto state = ::GetMenuState(popup, command, MF_BYCOMMAND);
                if (state == UINT(-1) || bool(state & (MF_DISABLED | MF_GRAYED)) == enabled ||
                    bool(state & MF_CHECKED) != (enabled && command == selected)) return false;
            }
            return true;
        }
        return false;
    };
    for (unsigned i = 0; i < 5; ++i) {
        frame->SendMessage(WM_COMMAND, commands[i]);
        if (city->Session().CurrentSpeed() != static_cast<sc2k::sim::Speed>(i + 1) ||
            !menuState(commands[i], true))
            return fail("Clock check: speed command or checked menu state is wrong.");
    }
    frame->SendMessage(WM_COMMAND, ID_SPEED_CHEETAH);
    auto beat = [&] { frame->SendMessage(WM_TIMER, 1); OnIdle(1); };
    // Observe actual timer creation/delivery, not just a synthetic message.
    bool receivedTimer = false;
    const auto deadline = ::GetTickCount64() + 1500;
    while (::GetTickCount64() < deadline) {
        MSG message{};
        if (::PeekMessage(&message, frame->GetSafeHwnd(), WM_TIMER, WM_TIMER, PM_REMOVE)) {
            if (message.wParam != 1) continue;
            ::DispatchMessage(&message);
            receivedTimer = true;
            break;
        }
        ::MsgWaitForMultipleObjects(0, nullptr, FALSE, 20, QS_TIMER);
    }
    if (!receivedTimer) return fail("Clock check: no real simulation timer arrived.");
    if (!OnIdle(0) || city->Session().Calendar().steps != 9610)
        return fail("Clock check: simulation ran before base MFC idle work finished.");
    OnIdle(1);
    if (city->Session().Calendar().steps != 9611)
        return fail("Clock check: timer/idle routing did not advance exactly once.");
    frame->SendMessage(WM_COMMAND, ID_SPEED_PAUSE);
    const auto pausedText = status->GetPaneText(0);
    if (pausedText.Find("*PAUSED*") != 0) return fail("Status missed pause.");
    for (int i = 0; i < 8; ++i) {
        beat();
        const auto& colors = city->MapPalette().colors;
        const auto fast = 171 + city->Session().HeartbeatTicks();
        const auto slow = i < 6 ? 224 : 225; // One timer already arrived before pause.
        if (std::memcmp(&colors[171], &master[fast], sizeof(master[0])) ||
            std::memcmp(&colors[224], &master[slow], sizeof(master[0])))
            return fail("Palette timing drifted while paused.");
    }
    if (city->Session().Calendar().steps != 9611 || OnIdle(1) || status->GetPaneText(0) != pausedText)
        return fail("Clock check: pause advanced or kept requesting idle work.");
    frame->SendMessage(WM_COMMAND, ID_SPEED_CHEETAH);
    OnIdle(1);
    if (city->Session().Calendar().steps != 9612)
        return fail("Clock check: resume lost coalesced pending work.");

    // Use the actual MFC modal loop with a resource-free, immediately completed
    // dialog. App idle processing must not run while its messages are handled.
    struct {
        DLGTEMPLATE dialog{};
        WORD menu = 0, windowClass = 0, title = 0;
    } modalTemplate;
    modalTemplate.dialog.style = WS_POPUP;
    ModalClockCheck modal(frame, city);
    if (!modal.InitModalIndirect(&modalTemplate.dialog, frame) ||
        modal.DoModal() != IDOK || !modal.unchanged)
        return fail("Clock check: the modal loop advanced or failed to run.");
    OnIdle(1);
    if (city->Session().Calendar().steps != 9613 || OnIdle(1))
        return fail("Clock check: modal timer work did not coalesce to one step.");

    // Open a separate document through the template's normal creation path.
    // OpenDocumentFile would intentionally reuse the already-open same path.
    const auto runningStatus = status->GetPaneText(0);
    auto* other = DYNAMIC_DOWNCAST(CSimcityDoc, cityTemplate_->CreateNewDocument());
    const CString demoPath((dataDirectory_ / "DEMOCITY.SC2").c_str());
    if (!other || !other->OnOpenDocument(demoPath))
        return fail("Clock check: independent document could not load.");
    auto* otherFrame = static_cast<CMDIChildWnd*>(cityTemplate_->CreateNewFrame(other, nullptr));
    if (!otherFrame) return fail("Clock check: independent document frame could not load.");
    cityTemplate_->InitialUpdateFrame(otherFrame, other, FALSE);
    frame->MDIActivate(otherFrame);
    frame->SendMessage(WM_COMMAND, ID_SPEED_PAUSE);
    const auto otherStatus = status->GetPaneText(0);
    frame->MDIActivate(static_cast<CMDIChildWnd*>(view->GetParentFrame()));
    if (status->GetPaneText(0) != runningStatus)
        return fail("Inactive document left its pause indicator on the active city.");
    frame->MDIActivate(otherFrame);
    if (otherStatus.Find("*PAUSED*") != 0 || status->GetPaneText(0) != otherStatus)
        return fail("Activating a paused document did not restore its status.");
    frame->SendMessage(WM_COMMAND, ID_SPEED_CHEETAH);
    for (int i = 0; i < 3; ++i) beat();
    if (city->Session().Calendar().steps != 9613 || other->Session().Calendar().steps != 9613)
        return fail("Clock check: inactive or independent document stepped incorrectly.");
    frame->MDIActivate(static_cast<CMDIChildWnd*>(view->GetParentFrame()));
    if (OnIdle(1) || city->Session().Calendar().steps != 9613)
        return fail("Clock check: inactive document accumulated catch-up work.");
    other->OnCloseDocument();

    frame->SendMessage(WM_COMMAND, ID_WINDOW_NEW);
    unsigned views = 0;
    position = city->GetFirstViewPosition();
    while (position) {
        if (city->GetNextView(position)->GetDocument() != city)
            return fail("Clock check: map view has a different document.");
        ++views;
    }
    if (views != 2 || frame->ActiveCity() != city || city->Session().Calendar().steps != 9613)
        return fail("Clock check: new map view reset or duplicated the clock.");
    beat();
    if (city->Session().Calendar().steps != 9614)
        return fail("Clock check: two views advanced more than one clock step.");
    for (int i = 0; i < 11; ++i) beat();
    if (city->Session().Calendar().month != 1 || city->Session().Calendar().year != 1982 ||
        city->GetTitle().Find("Feb 1982") < 0 || status->GetPaneText(0).Find("Feb 1982") != 0)
        return fail("Clock check: month transition did not update the document title.");
    position = city->GetFirstViewPosition();
    while (position) {
        CString title;
        auto* child = city->GetNextView(position)->GetParentFrame();
        // CDocument::UpdateFrameCounts intentionally skips hidden frames.
        // Exercise their normal title-refresh path explicitly in headless mode.
        child->OnUpdateFrameTitle(TRUE);
        child->GetWindowText(title);
        if (title.Find("Feb 1982") < 0)
            return fail("Clock check: a shared map frame has a stale date.");
    }
    frame->SendMessage(WM_COMMAND, ID_SPEED_SWALLOW);
    beat();
    const auto before = city->Session().Calendar().steps;
    if (!OnIdle(0) || city->Session().Calendar().steps != before)
        return fail("Clock check: Swallow bypassed base MFC idle processing.");
    for (LONG count = 1; count <= 3; ++count)
        if (!OnIdle(count) || city->Session().Calendar().steps != before + count)
            return fail("Clock check: increasing idle counts did not take one Swallow step each.");

    RemovalWaitClockCheck wait(*this,*frame,*city);
    if(!wait.CreateEx(0,AfxRegisterWndClass(0),"",0,0,0,0,0,HWND_MESSAGE,nullptr)||
        !wait.PostMessage(WM_TIMER,1))return fail("Removal wait check: unable to create timer probe.");
    const auto beforeWait=city->Session().Calendar().steps;
    for(unsigned attempt=0;attempt<32&&wait.callbacks<2;++attempt)WaitForRemovalAnimation(0);
    if(!wait.observed||wait.callbacks!=2||RemovalInProgress()||city->Session().Calendar().steps!=beforeWait)
        return fail("Removal wait check: nested timer dispatch ran simulation idle or lost busy state.");
    if(!OnIdle(1)||city->Session().Calendar().steps!=beforeWait+1)
        return fail("Removal wait check: simulation idle did not resume after the outer wait.");
    wait.DestroyWindow();
    std::puts("SC2K removal wait OK: real MFC filtering, nested timers, busy idle gate and resume");

    position = city->GetFirstViewPosition();
    auto* first = static_cast<CSimcityView*>(city->GetNextView(position));
    auto* second = static_cast<CSimcityView*>(city->GetNextView(position));
    // Hidden MDI children can skip WM_INITIALUPDATE.
    for (auto* view : {first,second}) {
        if (!view->Palette().GetSafeHwnd()) view->OnInitialUpdate();
        if (!view->Palette().GetSafeHwnd()) return fail("Cannot create city palette.");
    }
    PaintMap(*first);
    PaintMap(*second);
    first->SendMessage(WM_KEYDOWN, VK_HOME);
    second->SendMessage(WM_KEYDOWN, VK_HOME);
    const auto uncycled = PaintMap(*first);
    const auto updatesBeforeCycle = first->MapUpdates();
    std::string cycleError;
    const auto beforeCycle = sc2k::tools::EncodeSessionGameplay(city->Session(), cycleError);
    if (!beforeCycle) return fail(cycleError.c_str());
    frame->SendMessage(WM_TIMER, 1);
    if (sc2k::tools::EncodeSessionGameplay(city->Session(), cycleError) != beforeCycle)
        return fail("Color cycling changed gameplay state.");
    const auto cycled = PaintMap(*first);
    if (uncycled.empty() || cycled == uncycled || first->MapUpdates() != updatesBeforeCycle)
        return fail("Palette beat did not recolor the cached map independently of city updates.");
    if (cycled.empty() || PaintMap(*second) != cycled)
        return fail("Shared views did not paint the same cycled map.");
    {
        if (!first->Palette().Choose(4,32840) || !city->Underground() ||
            !first->Palette().Choose(6,32853) || city->Underground() ||
            second->Palette().Selected() != 21) return fail("Palette utility routing failed.");
        first->SendMessage(WM_KEYDOWN,VK_ESCAPE);
        first->SendMessage(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(400,300));
        const auto picked = first->LastPick();
        if (!picked || !city->City().xcrm) return fail("Missing query target.");
        const auto [x,y] = *picked;
        QueryCheck check;
        if (!check.CreateEx(0,AfxRegisterWndClass(0),"",0,0,0,0,0,HWND_MESSAGE,nullptr))
            return fail("Cannot create query check.");
        check.tile.Format("%d, %d", x, y);
        check.power = city->City().xbit[x*128+y] & 0x40 ? "Yes" : "No";
        check.crime.Format("(%d)", int((*city->City().xcrm)[x/2*64+y/2]));
        for (UINT route : {0u,1u,2u}) {
            const UINT button = route == 1 ? IDCANCEL : IDOK;
            if (route == 2 && !first->Palette().Choose(16)) return fail("Cannot select Query.");
            check.observed = false;
            if (!check.PostMessage(WM_TIMER,button)) return fail("Cannot schedule query check.");
            if (route == 0) first->SendMessage(WM_COMMAND,ID_QUERY_TILE);
            else if (route == 1) first->SendMessage(WM_KEYDOWN,'Q');
            else first->SendMessage(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(400,300));
            if (!check.observed || sc2k::tools::EncodeSessionGameplay(city->Session(), cycleError) != beforeCycle)
                return fail("Query dialog missed the selected cell or changed gameplay.");
        }
        first->SendMessage(WM_KEYDOWN,VK_ESCAPE);
    }
    // The nested modal pump may have delivered another palette heartbeat.
    const auto initial = PaintMap(*first);
    if (initial.empty() || PaintMap(*second) != initial)
        return fail("Shared views diverged after the tile query.");
    CPoint center(400, 300);
    second->ClientToScreen(&center);
    const auto wheelPoint = MAKELPARAM(center.x, center.y);
    second->SendMessage(WM_MOUSEWHEEL, MAKEWPARAM(0, WHEEL_DELTA), wheelPoint);
    const auto wheelZoom = PaintMap(*second);
    if (wheelZoom.empty() || wheelZoom == initial || PaintMap(*first) != initial)
        return fail("Mouse wheel zoom did not stay in the second view.");
    second->SendMessage(WM_MOUSEWHEEL, MAKEWPARAM(0, -WHEEL_DELTA), wheelPoint);
    if (PaintMap(*second) != initial) return fail("Wheel zoom did not restore the cycled frame.");
    {
        std::string error;
        const auto prior = sc2k::tools::EncodeSessionGameplay(city->Session(), error);
        if (!prior) return fail(error.c_str());
        first->SendMessage(WM_KEYDOWN, 'D');
        const auto traffic = PaintMap(*first);
        if (traffic.empty() || traffic == initial || PaintMap(*second) != initial)
            return fail("Data map selection did not stay view-local.");
        second->SendMessage(WM_KEYDOWN, 'D');
        if (PaintMap(*second) != traffic) return fail("Traffic views disagree.");
        second->SendMessage(WM_KEYDOWN, 'D');
        if (PaintMap(*second) == traffic || PaintMap(*first) != traffic)
            return fail("Independent data map choices interfered.");
        first->SendMessage(WM_KEYDOWN, VK_ESCAPE);
        for (int i = 2; i < 12; ++i) second->SendMessage(WM_KEYDOWN, 'D');
        if (PaintMap(*first) != initial || PaintMap(*second) != initial ||
            sc2k::tools::EncodeSessionGameplay(city->Session(), error) != prior)
            return fail("Data maps did not restore the surface or preserve gameplay.");
    }
    for (UINT speed : {ID_SPEED_PAUSE, ID_SPEED_SWALLOW}) {
        frame->SendMessage(WM_COMMAND, speed);
        std::string error;
        const auto prior = sc2k::tools::EncodeSessionGameplay(city->Session(), error);
        if (!prior) return fail(error.c_str());
        first->SendMessage(WM_KEYDOWN, 'U');
        const auto underground = PaintMap(*first);
        if (underground.empty() || underground == initial || PaintMap(*second) != underground)
            return fail("Underground toggle did not repaint both views.");
        second->SendMessage(WM_KEYDOWN, 'U');
        if (PaintMap(*first) != initial || PaintMap(*second) != initial ||
            sc2k::tools::EncodeSessionGameplay(city->Session(), error) != prior)
            return fail("Underground toggle changed surface pixels or simulation state.");
    }
    first->SendMessage(WM_KEYDOWN, VK_RIGHT);
    const auto panned = PaintMap(*first);
    if (panned.empty() || panned == initial || PaintMap(*second) != initial)
        return fail("Pan failed to remain view-local.");
    first->SendMessage(WM_KEYDOWN, VK_ADD);
    const auto zoomed = PaintMap(*first);
    if (zoomed.empty() || zoomed == panned || PaintMap(*second) != initial)
        return fail("Zoom failed to remain view-local.");
    {
        std::string error;
        const auto before = sc2k::tools::EncodeSessionGameplay(city->Session(), error);
        if (!before) return fail(error.c_str());
        for (int turn = 1; turn <= 4; ++turn) {
            first->SendMessage(WM_KEYDOWN, VK_OEM_4);
            const auto a = PaintMap(*first), b = PaintMap(*second);
            if (a.empty() || b.empty() || a == b || (a == zoomed) != (turn == 4) ||
                (b == initial) != (turn == 4)) return fail("Rotation or four-turn restoration failed.");
        }
        second->SendMessage(WM_KEYDOWN, VK_OEM_6);
        if (PaintMap(*first) == zoomed) return fail("Clockwise rotation did not reach both views.");
        first->SendMessage(WM_KEYDOWN, VK_OEM_4);
        if (PaintMap(*first) != zoomed || PaintMap(*second) != initial ||
            sc2k::tools::EncodeSessionGameplay(city->Session(), error) != before)
            return fail("Inverse rotation changed view or simulation state.");
    }
    first->SendMessage(WM_KEYDOWN, VK_SUBTRACT);
    first->SendMessage(WM_KEYDOWN, VK_HOME);
    if (PaintMap(*first) != initial) return fail("Reset failed to restore the original viewport.");
    {
        const auto a = first->MapUpdates(), b = second->MapUpdates();
        city->UpdateAllViews(nullptr, CSimcityDoc::StatisticsChanged);
        if (first->MapUpdates() != a + 1 || second->MapUpdates() != b + 1)
            return fail("Surface roads did not refresh after a traffic change.");
    }
    bool changed = false, quiet = false, statisticsOnly = false;
    first->SendMessage(WM_KEYDOWN, 'U');
    const auto below = PaintMap(*first);
    if (below.empty() || below == initial) return fail("Missing underground map before advancing.");
    first->SendMessage(WM_KEYDOWN, 'D');
    const auto trafficBefore = PaintMap(*first);
    if (trafficBefore.empty() || trafficBefore == below || PaintMap(*second) != below)
        return fail("Data maps did not take precedence over underground mode.");
    while (city->Session().Calendar().steps < 9910) {
        const auto prior = std::make_unique<sc2k::sim::CityModel>(city->City());
        const auto a = first->MapUpdates(), b = second->MapUpdates();
        const auto step = city->Session().Calendar().steps;
        if (!OnIdle(1) || city->Session().Calendar().steps != step + 1)
            return fail("Live year stopped before completing its next tick.");
        const auto& state = city->Session().State();
        const auto date = city->Session().Calendar();
        const sc2k::ui::StatusSnapshot expected{date.year, date.month, state.census.population,
            state.treasury, state.census.demand, false};
        if (status->GetPaneText(0) != expected.Text().c_str())
            return fail("Status area did not follow the committed city.");
        const auto updates = second->MapUpdates() - b;
        const auto& current = city->City();
        const bool mapChanged = prior->xbld != current.xbld || prior->xzon != current.xzon ||
            prior->altm != current.altm || prior->xter != current.xter || prior->xbit != current.xbit ||
            prior->xund != current.xund;
        const bool statsChanged = prior->xtrf != current.xtrf || prior->xplt != current.xplt ||
            prior->xval != current.xval || prior->xcrm != current.xcrm || prior->xplc != current.xplc ||
            prior->xfir != current.xfir || prior->xpop != current.xpop || prior->xrog != current.xrog;
        if (updates != unsigned(mapChanged) || first->MapUpdates() - a != unsigned(mapChanged || statsChanged))
            return fail("Map invalidation disagrees with committed layers.");
        if (statsChanged && !mapChanged) statisticsOnly = true;
        if (prior->xbld != current.xbld) {
            if (!updates) return fail("Committed building change left a stale view.");
            changed = true;
        }
        if (!updates && city->Session().Calendar().phase == 0) quiet = true;
    }
    if (smokeBudgets_!=1) return fail("Expected exactly one annual budget.");
    if (!changed || !quiet) return fail("Live year lacked changed or unchanged map steps.");
    if (!statisticsOnly) return fail("Live year lacked a statistics-only update.");
    if (PaintMap(*first) == trafficBefore) return fail("Live traffic did not refresh.");
    first->SendMessage(WM_KEYDOWN, VK_ESCAPE);
    const auto evolvedBelow = PaintMap(*first);
    if (evolvedBelow.empty() || PaintMap(*second) != evolvedBelow)
        return fail("Underground views diverged during simulation.");
    second->SendMessage(WM_KEYDOWN, 'U');
    const auto finalMap = PaintMap(*first);
    if (finalMap.empty() || finalMap == initial || finalMap == evolvedBelow || PaintMap(*second) != finalMap)
        return fail("Shared views did not paint the same evolved city.");
    std::puts("SC2K shared map updates OK");
    std::string error;
    const auto bytes = sc2k::tools::EncodeSessionGameplay(city->Session(), error);
    if (!bytes) return fail(error.c_str());
    const auto hash = sc2k::tools::Sha256(*bytes, error);
    if (!hash) return fail(error.c_str());
    std::printf("SC2K live year %s\n", hash->c_str());
    if (!CheckEdit(*city,*first,*second)) return fail("Shared edit redraw mismatch.");
    if (!CheckFacility(*city,*first,*second)) return fail("Facility preview or placement mismatch.");
    city->OnCloseDocument(); // deletes the document and both map frames
    if (!status->GetPaneText(0).IsEmpty()) return fail("Closed city left stale status text.");
    if (frame->ActiveCity() || !menuState(0, false))
        return fail("Clock check: empty workspace retains an active city or speed command.");
    beat();
    if (OnIdle(1)) return fail("Clock check: empty workspace kept requesting idle work.");
    auto* reloaded = DYNAMIC_DOWNCAST(CSimcityDoc, cityTemplate_->OpenDocumentFile(demoPath, FALSE));
    if (std::memcmp(palette.colors.data(), master.data(), sizeof(master)) ||
        (reloaded && std::memcmp(reloaded->MapPalette().colors.data(), master.data(), sizeof(master))))
        return fail("Reopening inherited the prior document's palette.");
    if (!reloaded || !reloaded->Ready() || reloaded->City().xbld != loadedBuildings ||
        reloaded->Session().Calendar().steps != 9610 ||
        reloaded->Session().CurrentSpeed() != sc2k::sim::Speed::Cheetah)
        return fail("Clock check: reopening the city did not reset its clock.");
    std::puts("SC2K live clock OK: timer, commands, modal, documents, shared views, dates, close/reload");
    std::fflush(stdout);
    return true;
}

#endif // WIN32 && SIMCITY2K_WIN32_MFC
