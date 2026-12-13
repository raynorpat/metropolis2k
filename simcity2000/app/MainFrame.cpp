#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include "MainFrame.h"
#include "SimcityView.h"
#include "sim/DisasterEffects.h"
#include "resource.h"
#include "SimcityDoc.h"
#include "SimcityApp.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

IMPLEMENT_DYNAMIC(CMainFrame, CMDIFrameWnd)

bool CCityStatusBar::Initialize(CWnd* frame)
{
    if (!Create(frame) || !SetIndicators(nullptr, 2)) return false;
    // MFC reserves pane ID zero for temporary menu and idle messages.
    SetPaneInfo(0, 0xE740, SBPS_STRETCH, 1);
    SetPaneInfo(1, 0xE741, SBPS_OWNERDRAW, 48);
    SetPaneText(1, "");
    return true;
}

void CCityStatusBar::Present(const sc2k::ui::StatusSnapshot& snapshot)
{
    const bool redraw = current_.demand != snapshot.demand || current_.month != snapshot.month;
    if (!redraw && current_.year == snapshot.year && current_.population == snapshot.population &&
        current_.funds == snapshot.funds && current_.paused == snapshot.paused) return;
    current_ = snapshot;
    SetPaneText(0, current_.Text().c_str());
    if (redraw) {
        CRect graph;
        GetItemRect(1, &graph);
        InvalidateRect(graph, FALSE);
    }
}

void CCityStatusBar::DrawItem(LPDRAWITEMSTRUCT item)
{
    auto* dc = CDC::FromHandle(item->hDC);
    CRect r(item->rcItem);
    dc->FillSolidRect(r, ::GetSysColor(COLOR_BTNFACE));
    if (current_.month >= 12 || r.Height() < 5 || r.Width() < 12) return;
    const int mid = r.CenterPoint().y;
    const int extent = (r.Height() - 3) / 2;
    const int halfWidth = r.Width() / 12;
    // RGB components from 004CEE90, in residential, commercial, industrial order.
    const COLORREF colors[] = {RGB(0,255,0), RGB(0,0,255), RGB(233,233,74)};
    dc->FillSolidRect(r.left + 2, mid, r.Width() - 4, 1, ::GetSysColor(COLOR_BTNSHADOW));
    for (int i = 0; i < 3; ++i) {
        const int height = current_.BarHeight(i, extent);
        if (!height) continue;
        const int x = r.left + (i + 1) * r.Width() / 4;
        dc->FillSolidRect(x - halfWidth, height > 0 ? mid - height : mid + 1,
                          2 * halfWidth, abs(height), colors[i]);
    }
}

BEGIN_MESSAGE_MAP(CMainFrame, CMDIFrameWnd)
    ON_COMMAND_RANGE(57664,57664,&CMainFrame::OnHelpRoute)
    ON_COMMAND_RANGE(57666,57667,&CMainFrame::OnHelpRoute)
    ON_COMMAND_RANGE(57669,57669,&CMainFrame::OnHelpRoute)
    ON_COMMAND_RANGE(32893,32893,&CMainFrame::OnHelpRoute)
    ON_COMMAND_RANGE(32908,32908,&CMainFrame::OnHelpRoute)
    ON_COMMAND_RANGE(32911,32911,&CMainFrame::OnHelpRoute)
    ON_COMMAND_RANGE(32790,32790,&CMainFrame::OnHelpRoute)
    ON_COMMAND(120,&CMainFrame::OnGotoIncident)
    ON_WM_CREATE()
    ON_WM_DESTROY()
    ON_WM_ACTIVATEAPP()
    ON_WM_SIZE()
    ON_WM_TIMER()
    ON_WM_INITMENUPOPUP()
    ON_UPDATE_COMMAND_UI_RANGE(32776,32782,&CMainFrame::OnUpdateEmptyOption)
    ON_UPDATE_COMMAND_UI_RANGE(32919,32920,&CMainFrame::OnUpdateEmptyOption)
    ON_UPDATE_COMMAND_UI_RANGE(ID_SUBSCRIPTION, ID_PAPER_LAST, &CMainFrame::OnUpdateEmptyOption)
    ON_UPDATE_COMMAND_UI_RANGE(ID_AUTO_BUDGET, ID_AUTO_GOTO, &CMainFrame::OnUpdateEmptyOption)
    ON_UPDATE_COMMAND_UI_RANGE(ID_BUDGET, ID_ORDINANCES, &CMainFrame::OnUpdateEmptyOption)
    ON_UPDATE_COMMAND_UI_RANGE(ID_SPEED_PAUSE, ID_SPEED_CHEETAH, &CMainFrame::OnUpdateSpeed)
    ON_UPDATE_COMMAND_UI_RANGE(ID_SPEED_SWALLOW, ID_SPEED_SWALLOW, &CMainFrame::OnUpdateSpeed)
    ON_COMMAND_RANGE(ID_CITY_MAP, ID_CITY_MAP, &CMainFrame::OnInformation)
    ON_COMMAND_RANGE(ID_POPULATION, ID_NEIGHBORS, &CMainFrame::OnInformation)
    ON_UPDATE_COMMAND_UI(ID_CITY_MAP, &CMainFrame::OnUpdateInformation)
    ON_UPDATE_COMMAND_UI_RANGE(ID_POPULATION, ID_NEIGHBORS, &CMainFrame::OnUpdateInformation)
END_MESSAGE_MAP()

int CMainFrame::OnCreate(LPCREATESTRUCT create)
{
    if (CMDIFrameWnd::OnCreate(create) == -1) return -1;
    if (!gotoBar_.Create(this,255,CBRS_BOTTOM|CBRS_TOOLTIPS,111)) return -1;
    ShowControlBar(&gotoBar_,FALSE,FALSE);
    if (!status_.Initialize(this)) {
        theApp.ReportFailure("Unable to create the city status bar.");
        return -1;
    }
    if (!SetTimer(1, sc2k::sim::SimulationClock::kHeartbeatMilliseconds, nullptr)) {
        theApp.ReportFailure("Unable to start the simulation timer.");
        return -1;
    }
    return 0;
}

void CMainFrame::OnActivateApp(BOOL active,DWORD thread)
{
    CMDIFrameWnd::OnActivateApp(active,thread);
    theApp.SetMusicActive(active && !IsIconic(),m_hWndMDIClient && ActiveCity());
}

void CMainFrame::OnSize(UINT type,int cx,int cy)
{
    CMDIFrameWnd::OnSize(type,cx,cy);
    if (minimized_==(type==SIZE_MINIMIZED)) return;
    minimized_=type==SIZE_MINIMIZED;
    if (minimized_) theApp.SetMusicActive(false,false);
    else if (::GetActiveWindow()==m_hWnd) theApp.SetMusicActive(true,m_hWndMDIClient && ActiveCity());
}

void CMainFrame::OnDestroy()
{
    theApp.SetMusicActive(false,false);
    KillTimer(1);
    if (motionTimer_) KillTimer(2);
    CMDIFrameWnd::OnDestroy();
}

CSimcityDoc* CMainFrame::ActiveCity()
{
    auto* child = MDIGetActive();
    auto* city = child ? DYNAMIC_DOWNCAST(CSimcityDoc, child->GetActiveDocument()) : nullptr;
    return city && city->Ready() ? city : nullptr;
}

void CMainFrame::OnGotoIncident()
{
    theApp.PlayEffect(505);
    CenterIncident();
}

void CMainFrame::CenterIncident()
{
    auto* child=MDIGetActive();
    auto* view=child?DYNAMIC_DOWNCAST(CSimcityView,child->GetActiveView()):nullptr;
    if (view && gotoCity_==ActiveCity() && gotoCity_) view->GoToTile(gotoX_,gotoY_);
}

void CMainFrame::RefreshStatus()
{
    if (!status_.GetSafeHwnd() || !::IsWindow(m_hWndMDIClient)) return;
    auto* city = ActiveCity();
    if (gotoBar_.GetSafeHwnd()) {
        const auto* event=city?&city->Session().Disasters().start:nullptr;
        const bool visible=event && event->count && city->Session().State().controls.mode==2;
        const int x=visible?event->targets[0].x:-1,y=visible?event->targets[0].y:-1;
        const bool changed=gotoCity_!=city || gotoX_!=x || gotoY_!=y;
        gotoCity_=city;
        gotoX_=x;
        gotoY_=y;
        if (bool(gotoBar_.GetStyle()&WS_VISIBLE)!=visible)
            ShowControlBar(&gotoBar_,visible,FALSE);
        if (visible && changed && city->Session().State().settings.autoGoto) CenterIncident();
    }
    const bool emergency=city && city->Ready() && city->Session().State().controls.mode==2 &&
        city->Session().CurrentSpeed()!=sc2k::sim::Speed::Pause && sc2k::sim::HasDisasterMotion(city->City());
    if (emergency && !motionTimer_) motionTimer_=SetTimer(2,31,nullptr)!=0;
    if (!emergency && motionTimer_) { KillTimer(2); motionTimer_=false; }
    status_.Present(sc2k::ui::StatusSnapshot::Read(city ? &city->Session() : nullptr));
}

void CMainFrame::OnTimer(UINT_PTR timer)
{
    if (timer == 1) {
        theApp.PumpEffects();
        if (auto* city = ActiveCity()) city->Heartbeat();
    }
    if (timer==2 && motionTimer_ && IsWindowEnabled() && !theApp.RemovalInProgress()) {
        auto* city=ActiveCity();
        if (city && city->Ready() && city->Session().State().controls.mode==2)
            city->AdvanceSimulation();
    }
    CMDIFrameWnd::OnTimer(timer);
}

void CMainFrame::OnInitMenuPopup(CMenu* menu,UINT index,BOOL system)
{
    if (!system && menu && menu->GetMenuItemID(0)==ID_SUBSCRIPTION) {
        // 004771C6 retains both toggles and the blank third row.
        while (menu->GetMenuItemCount()>3 && menu->DeleteMenu(3,MF_BYPOSITION)) {}
        if (auto* city=ActiveCity(); city && city->Ready()) {
            const auto& state=city->Session().State();
            for (unsigned i=0;i<sc2k::sim::PublicationCount(state);++i) {
                CString name;
                const auto title=state.messages.articles[i][0];
                if (title<6 && name.LoadString(360+title))
                    menu->AppendMenu(MF_STRING,ID_PAPER_FIRST+i,name);
            }
        }
    }
    CMDIFrameWnd::OnInitMenuPopup(menu,index,system);
}

void CMainFrame::OnUpdateEmptyOption(CCmdUI* command)
{
    command->Enable(FALSE);
    command->SetCheck(FALSE);
}

void CMainFrame::OnUpdateSpeed(CCmdUI* command)
{
    // Active documents handle their own command UI before this fallback.
    command->Enable(FALSE);
    command->SetRadio(FALSE);
}

HMENU CMainFrame::GetWindowMenuPopup(HMENU menuBar)
{
    // Newspaper follows Windows, and the original popup has no standard MFC
    // Window command IDs. Its Map command identifies it even when a maximized
    // child inserts a system popup at the start of the menu bar.
    for (int i = 0; i < ::GetMenuItemCount(menuBar); ++i) {
        HMENU popup = ::GetSubMenu(menuBar, i);
        if (popup && ::GetMenuState(popup, ID_CITY_MAP, MF_BYCOMMAND) != UINT(-1))
            return popup;
    }
    return CMDIFrameWnd::GetWindowMenuPopup(menuBar);
}

void CMainFrame::OnInformation(UINT id)
{
    if (auto* city=ActiveCity()) city->ToggleInformation(id);
}

void CMainFrame::OnUpdateInformation(CCmdUI* command)
{
    auto* city=ActiveCity();
    command->Enable(city && !city->EditingMap());
    command->SetCheck(city && city->InformationWindow(command->m_nID));
}

#endif // WIN32 && SIMCITY2K_WIN32_MFC
