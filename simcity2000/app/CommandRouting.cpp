#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include "SimcityApp.h"
#include "BudgetDialog.h"
#include "InformationWindow.h"
#include "MainFrame.h"
#include "SimcityDoc.h"
#include "ToolPalette.h"
#include "SimcityView.h"
#include "resource.h"
#include <cstdio>
#include <vector>

namespace {
#ifdef SIMCITY2K_DEMO
constexpr bool demo=true;
#else
constexpr bool demo=false;
#endif
bool CheckMapControls(CWnd& owner)
{
    for (auto tools : {sc2k::ui::ToolLayout::City(), sc2k::ui::ToolLayout::MapDialog()}) {
        CMenu menu;
        if (!menu.LoadMenu(tools.MenuItem(0).menu)) return false;
        if (menu.GetMenuItemCount() != (tools.MenuItem(0).menu == 136 ? 18 : 10)) return false;
        for (int i = 0; i < menu.GetMenuItemCount(); ++i) {
            auto item = tools.MenuItem(i);
            if (item.position != i || (item.sentinel ? menu.GetMenuItemID(i) != 65535
                                                     : !menu.GetSubMenu(i))) return false;
        }
    }
    CDialog dialog("IDD_MAPGRAPH1", &owner);
    if (!dialog.Create("IDD_MAPGRAPH1", &owner)) return false;
    const auto layout = CToolPalette::ReadMapControls(dialog);
    bool ok = layout.has_value();
    for (int i = 0; ok && i < 10; ++i) {
        auto r = sc2k::ui::ToolLayout::MapDialog().Bounds(i);
        CRect expected(r.left, r.top, r.right, r.bottom);
        dialog.MapDialogRect(&expected);
        const auto point = expected.CenterPoint();
        ok = layout->Hit(point.x, point.y) == i;
    }
    if (ok) {
        dialog.GetDlgItem(318)->EnableWindow(FALSE);
        const auto disabled = CToolPalette::ReadMapControls(dialog);
        const auto r = layout->Bounds(2);
        ok = disabled && disabled->Hit(r.left, r.top) == -1;
    }
    dialog.DestroyWindow();
    return ok;
}

bool CheckMapFeedback(CSimcityView& view)
{
    CRect bounds;
    view.GetClientRect(bounds);
    CDC dc;
    CBitmap frame;
    if (!dc.CreateCompatibleDC(nullptr) || !frame.CreateBitmap(bounds.Width(),bounds.Height(),1,32,nullptr))
        return false;
    auto snapshot=[&]() {
        auto* previous=dc.SelectObject(&frame);
        view.OnDraw(&dc);
        dc.SelectObject(previous);
        std::vector<DWORD> pixels(bounds.Width()*bounds.Height());
        const auto bytes=DWORD(pixels.size()*sizeof(DWORD));
        if (frame.GetBitmapBits(bytes,pixels.data())!=LONG(bytes)) pixels.clear();
        return pixels;
    };
    const auto original=snapshot();
    if (original.empty()) return false;
    const auto point=bounds.CenterPoint();
    for (int command:{32871,32875,32877,32853,32854,32865,32836}) {
        const int slot=command>=32875 ? 13 : command==32871 ? 12 : command==32865 ? 9 :
                       command==32836 ? 1 : 6;
        if (!view.Palette().Choose(slot,command)) {
            std::fprintf(stderr,"Cannot select placement command %d\n",command);
            return false;
        }
        view.SendMessage(WM_MOUSEMOVE,0,MAKELPARAM(point.x,point.y));
        const auto hover=snapshot();
        view.SendMessage(WM_MOUSELEAVE);
        if (hover.empty() || hover==original || snapshot()!=original) {
            std::fprintf(stderr,"Hover paint or cleanup failed for %d\n",command);
            return false;
        }
    }
    view.OnUpdate(nullptr,CSimcityDoc::QuakeStarted,nullptr);
    view.SendMessage(WM_TIMER,31);
    const auto shaken=snapshot();
    return !shaken.empty() && shaken!=original;
}

bool CheckPalette(CToolPalette& palette, CSimcityView& view)
{
    const HWND focus = ::GetFocus();
    if (!palette.Place(view, false, {0,0})) return false;
    for (int slot=28;slot<=31;++slot) {
        if (!view.LayerVisible(slot) || !palette.Choose(slot) || view.LayerVisible(slot) ||
            !palette.Choose(slot) || !view.LayerVisible(slot)) return false;
    }
    palette.ShowWindow(SW_SHOWNOACTIVATE);
    CMenu choices, checked;
    if (!palette.BuildFlyout(1,choices) || choices.GetMenuItemCount() != 2 ||
        choices.GetMenuItemID(1) != 32837 || !palette.Choose(1,32837) ||
        !palette.BuildFlyout(1,checked) || !(checked.GetMenuState(32837,MF_BYCOMMAND) & MF_CHECKED))
        return false;
    CPoint wheel(4,12);
    palette.ClientToScreen(&wheel);
    view.SendMessage(WM_MOUSEWHEEL,MAKEWPARAM(0,WHEEL_DELTA),MAKELPARAM(wheel.x,wheel.y));
    if (view.MapZoom() != sc2k::render::Zoom::Large || !palette.Choose(19) ||
        view.MapZoom() != sc2k::render::Zoom::Medium || palette.Selected() != 1) return false;
    const auto click = [&](int x, int y) {
        palette.SendMessage(WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x,y));
        palette.SendMessage(WM_LBUTTONUP,0,MAKELPARAM(x,y));
    };
    click(50,170);
    if (palette.Selected() != 16 || ::GetCapture()) return false;
    view.SendMessage(WM_SETCURSOR, reinterpret_cast<WPARAM>(view.m_hWnd), MAKELPARAM(HTCLIENT,WM_MOUSEMOVE));
    const int width = ::GetSystemMetrics(SM_CXSCREEN);
    const int cursor = (width < 800 ? 3000 : width < 1024 ? 2000 : 1000) + 23;
    if (!::GetCursor() || ::GetCursor() != AfxGetApp()->LoadCursor(cursor)) return false;
    palette.SendMessage(WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(4,12));
    view.SetCapture();
    palette.SendMessage(WM_LBUTTONUP,0,MAKELPARAM(4,12));
    if (palette.Pressed() != -1 || palette.Selected() != 16 || ::GetCapture() != view.m_hWnd) return false;
    ::ReleaseCapture();
    click(4,12);
    if (palette.Selected() != 0) return false;
    palette.SendMessage(WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(33,12));
    view.SendMessage(WM_KEYDOWN,VK_ESCAPE);
    if (::GetCapture() || palette.Pressed() != -1 || palette.Selected() != -1) return false;
    if (palette.SendMessage(WM_MOUSEACTIVATE) != MA_NOACTIVATE) return false;
    palette.SendMessage(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(61,12));
    if (::GetCapture() == palette.m_hWnd) return false;
    palette.SendMessage(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(4,12));
    if (::GetCapture() != palette.m_hWnd || palette.Pressed() != 0) return false;
    // Exercise a shown popup without putting it on a user's monitor.
    const int x = ::GetSystemMetrics(SM_XVIRTUALSCREEN) - 300;
    if (!palette.Place(view, true, {x,100}) || ::GetCapture() || palette.Pressed() != -1 ||
        !(palette.GetStyle() & WS_VISIBLE) || ::GetFocus() != focus) return false;
    palette.SendMessage(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(4,11));
    if (::GetCapture() != palette.m_hWnd) return false;
    palette.SendMessage(WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(15,32));
    palette.SendMessage(WM_LBUTTONUP, 0, MAKELPARAM(15,32));
    CRect bounds;
    palette.GetWindowRect(&bounds);
    if (bounds.TopLeft() != CPoint(x + 11,121) || ::GetCapture() || ::GetFocus() != focus) return false;
    palette.SendMessage(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(5,10));
    palette.SendMessage(WM_CANCELMODE);
    if (::GetCapture() || !CheckMapFeedback(view)) return false;
    palette.SendMessage(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(5,10));
    return ::GetCapture() == palette.m_hWnd;
}

bool Enabled(CMainFrame& frame, UINT id, bool expected, int checked=-1)
{
    const auto bar = frame.GetMenu()->GetSafeHmenu();
    for (int i = 0; i < ::GetMenuItemCount(bar); ++i) {
        const auto menu = ::GetSubMenu(bar, i);
        if (!menu || ::GetMenuState(menu, id, MF_BYCOMMAND) == UINT(-1)) continue;
        frame.SendMessage(WM_INITMENUPOPUP, reinterpret_cast<WPARAM>(menu), MAKELPARAM(i, FALSE));
        const auto state = ::GetMenuState(menu, id, MF_BYCOMMAND);
        if (state != UINT(-1) && bool(state & (MF_DISABLED | MF_GRAYED)) != expected &&
            (checked<0 || bool(state & MF_CHECKED)==bool(checked))) return true;
        std::fprintf(stderr, "Command %u expected enabled=%d, flags=%x\n", id, expected, state);
        return false;
    }
    return false;
}

// Exercise the actual loaded accelerator table without injecting desktop input.
bool ControlKey(CMainFrame& frame, UINT key, bool requireHandled = true)
{
    BYTE previous[256], keys[256]{};
    if (!::GetKeyboardState(previous)) return false;
    keys[VK_CONTROL] = keys[VK_LCONTROL] = 0x80;
    if (!::SetKeyboardState(keys)) return false;
    MSG msg{};
    msg.hwnd = frame.GetSafeHwnd();
    msg.message = WM_KEYDOWN;
    msg.wParam = key;
    const auto handled = frame.PreTranslateMessage(&msg);
    return ::SetKeyboardState(previous) && (!requireHandled || handled);
}
}

bool CSimcityApp::CheckWindows(CSimcityDoc* city)
{
    auto& frame=*static_cast<CMainFrame*>(m_pMainWnd);
    auto pos=city->GetFirstViewPosition();
    auto* view=static_cast<CSimcityView*>(city->GetNextView(pos));
    frame.MDIActivate(static_cast<CMDIChildWnd*>(view->GetParentFrame()));
    const auto paperStep=city->Session().Calendar().steps;
    if (!Enabled(frame,ID_SUBSCRIPTION,true,false) || !Enabled(frame,ID_EXTRA_EDITION,true,true) ||
        !Enabled(frame,ID_PAPER_FIRST,true,true) || !Enabled(frame,ID_PAPER_FIRST+2,true,false)) return false;
    for (UINT id:{ID_SUBSCRIPTION,ID_EXTRA_EDITION}) {
        frame.SendMessage(WM_COMMAND,id);
        if (!Enabled(frame,id,true,id==ID_SUBSCRIPTION)) return false;
        frame.SendMessage(WM_COMMAND,id);
    }
    frame.SendMessage(WM_COMMAND,ID_PAPER_FIRST+1);
    if (smokePapers!=1 || !Enabled(frame,ID_PAPER_FIRST+1,true,true) ||
        city->Session().Calendar().steps!=paperStep || frame.ActiveCity()!=city) {
        std::fprintf(stderr,"WindowLifecycle: newspaper modal, timer or selection failed (%u)\n",smokePapers);
        return false;
    }
    constexpr UINT ids[]={32783,32786,32789,32788,32787};
    constexpr UINT keys[]={'M','C','H','G','I'};
    HWND windows[5]{};
    auto fail=[](const char* why){std::fprintf(stderr,"WindowLifecycle: %s\n",why);return false;};
    for (int i=0;i<5;++i) {
        if (!Enabled(frame,ids[i],true,false) || !ControlKey(frame,keys[i]))
            return fail("Shortcut unavailable");
        windows[i]=city->InformationWindow(ids[i]);
        if (!windows[i] || !Enabled(frame,ids[i],true,true) ||
            frame.ActiveCity()!=city) return fail("Window owner or checked state");
        if (::GetActiveWindow()!=windows[i]) return fail("Opened window did not receive activation");
        ::UpdateWindow(windows[i]);
        ::SendMessage(windows[i],WM_CLOSE,0,0);
        if (city->InformationWindow(ids[i])) return fail("Close left the dialog open");
        if (!Enabled(frame,ids[i],true,false)) return fail("Close did not clear the check");
        frame.SendMessage(WM_COMMAND,ids[i]);
        if (city->InformationWindow(ids[i])!=windows[i]) return fail("Duplicate window");
    }
    auto readout=[&](int i) {
        return static_cast<CInformationWindow*>(CWnd::FromHandlePermanent(windows[i]))->Readout();
    };
    auto checkData=[&](int start) {
        const auto& state=city->Session().State();
        CString graph,region,population;
        graph.Format("City Size %d     Residents %d     Commerce %d     Industry %d",
                     state.graphHistory[0][start],state.graphHistory[1][start],
                     state.graphHistory[2][start],state.graphHistory[3][start]);
        region.Format("GNP %u",state.regionalDemand.quantityB);
        population.Format("Population %u",state.census.population);
        return readout(3)==graph && readout(2).Find(region)>=0 && readout(1).Find(population)==0;
    };
    if (!checkData(0)) return fail("Monthly data");
    ::SendDlgItemMessage(windows[3],281,BM_CLICK,0,0);
    if (!checkData(12)) return fail("Ten-year data");
    auto list=::GetDlgItem(windows[0],449);
    const auto tabs=::GetDlgItem(windows[0],448);
    CRect page,map,layers,check;
    ::GetClientRect(tabs,page);
    ::SendMessage(tabs,TCM_ADJUSTRECT,FALSE,reinterpret_cast<LPARAM>(&page));
    ::MapWindowPoints(tabs,nullptr,reinterpret_cast<LPPOINT>(&page),2);
    ::GetWindowRect(::GetDlgItem(windows[0],445),map);
    ::GetWindowRect(list,layers);
    ::GetWindowRect(::GetDlgItem(windows[0],457),check);
    if (map.Width()!=map.Height() || map.Width()<128 || map.top<page.top ||
        map.left<page.left || map.right>page.right || map.bottom>=layers.top ||
        layers.bottom>page.bottom || page.bottom>=check.top) return fail("City Map layout");
    constexpr int counts[]={2,3,1,1,2,3,1,1,4};
    if (::SendMessage(tabs,TCM_GETITEMCOUNT,0,0)!=9 || !::SendMessage(tabs,TCM_GETIMAGELIST,0,0)) return fail("Map icons");
    NMHDR notify{tabs,448,TCN_SELCHANGE};
    for (int tab:{0,2,3,4,5,6,7,8,1}) {
        ::SendMessage(tabs,TCM_SETCURSEL,tab,0);
        ::SendMessage(windows[0],WM_NOTIFY,448,reinterpret_cast<LPARAM>(&notify));
        if (::SendMessage(list,LB_GETCOUNT,0,0)!=counts[tab] ||
            ::SendMessage(list,LB_GETCURSEL,0,0)!=0) return fail("City Map tab layers");
    }
    ::SendMessage(list,LB_SETCURSEL,2,0);
    ::SendMessage(windows[0],WM_COMMAND,MAKEWPARAM(449,LBN_SELCHANGE),reinterpret_cast<LPARAM>(list));
    ::SendDlgItemMessage(windows[0],457,BM_CLICK,0,0);
    if (view->CurrentLayer()!=sc2k::render::DataLayer::Traffic) return fail("Map overlay");
    ::SendDlgItemMessage(windows[0],457,BM_CLICK,0,0);
    if (view->CurrentLayer()!=sc2k::render::DataLayer::Off) return fail("Map overlay clear");
    ::SendDlgItemMessage(windows[1],253,BM_CLICK,0,0);
    ::SendDlgItemMessage(windows[3],282,BM_CLICK,0,0);
    ::SendDlgItemMessage(windows[4],292,BM_CLICK,0,0);
    RECT bar{};
    ::GetWindowRect(::GetDlgItem(windows[4],295),&bar);
    ::MapWindowPoints(nullptr,windows[4],reinterpret_cast<POINT*>(&bar),2);
    const int oldTax=city->Session().State().industries[0].taxRatePercent;
    const int nextTax=oldTax ? 0 : 20;
    const auto point=MAKELPARAM(nextTax ? bar.right-1 : bar.left,bar.top+1);
    ::SendMessage(windows[4],WM_LBUTTONDOWN,MK_LBUTTON,point);
    ::SendMessage(windows[4],WM_LBUTTONUP,0,point);
    if (city->Session().State().industries[0].taxRatePercent!=nextTax)
        return fail("Industry tax bar did not edit the selected rate");
    city->SetIndustryTax(0,oldTax,false);
    ::SendDlgItemMessage(windows[4],293,BM_CLICK,0,0);
    if (!::IsDlgButtonChecked(windows[1],253) || !::IsDlgButtonChecked(windows[3],282) ||
        !::IsDlgButtonChecked(windows[4],293)) return fail("Chart mode");
    if (!checkData(32)) return fail("Hundred-year data");
    for (auto window:windows) ::UpdateWindow(window);
    const bool suppressed=city->Session().State().settings.eventSuppression!=0;
    if (!Enabled(frame,32782,true,suppressed)) return fail("Suppression state");
    frame.SendMessage(WM_COMMAND,32782);
    if (!Enabled(frame,32782,true,!suppressed)) return fail("Suppression toggle");
    const unsigned commands[]={32776,32777,32778,32780,32781,32919,32920,32779};
    const unsigned types[]={1,2,18,6,8,16,3,7};
    for (int i=0;i<8;++i) {
        if (!Enabled(frame,commands[i],true)) return fail("Disaster menu unavailable");
        frame.SendMessage(WM_COMMAND,commands[i]);
        if (city->Session().State().events.pending!=types[i]) return fail("Disaster command mapping");
    }
    frame.SendMessage(WM_COMMAND,32782);
    const auto before=city->Session().Calendar().steps;
    frame.SendMessage(WM_COMMAND,ID_SPEED_SWALLOW);
    frame.SendMessage(WM_TIMER,1);
    if (!city->AdvanceSimulation() || city->Session().Calendar().steps==before)
        return fail("Modeless tick");
    if (city->Session().State().events.pending || city->Session().Disasters().start.type!=7 ||
        !city->Session().Disasters().Mask()) return fail("Disaster routing after tick");
    const auto emergencyDate=city->Session().Calendar().steps;
    const auto scans=city->Session().Disasters().scans;
    frame.SendMessage(WM_COMMAND,ID_SPEED_PAUSE);
    frame.SendMessage(WM_TIMER,1);
    city->AdvanceSimulation();
    if (city->Session().Disasters().scans!=scans) return fail("Paused disaster advanced");
    frame.SendMessage(WM_COMMAND,ID_SPEED_CHEETAH);
    frame.SendMessage(WM_TIMER,1);
    city->AdvanceSimulation();
    if (city->Session().Calendar().steps!=emergencyDate || city->Session().Disasters().scans!=scans+1)
        return fail("Emergency scan advanced the calendar or missed a heartbeat");
    for (auto window:windows) {
        if (!::GetUpdateRect(window,nullptr,FALSE)) return fail("Missing redraw");
        ::UpdateWindow(window);
    }
    if (!checkData(32)) return fail("Stale readings after tick");
    const CString path=city->GetPathName();
    auto* other=DYNAMIC_DOWNCAST(CSimcityDoc,cityTemplate_->CreateNewDocument());
    if (!other || !other->OnOpenDocument(path)) return fail("Second city");
    auto* child=static_cast<CMDIChildWnd*>(cityTemplate_->CreateNewFrame(other,nullptr));
    if (!child) return fail("Second frame");
    cityTemplate_->InitialUpdateFrame(child,other,FALSE);
    frame.MDIActivate(child);
    if (frame.ActiveCity()!=other || !Enabled(frame,ID_GRAPHS,true,false))
        return fail("Inactive city selection leaked");
    for (auto window:windows) if (::IsWindowVisible(window)) return fail("Inactive window visible");
    frame.MDIActivate(static_cast<CMDIChildWnd*>(view->GetParentFrame()));
    for (auto window:windows) if (!::IsWindowVisible(window)) return fail("Window not restored");
    other->OnCloseDocument();
    if (!view->Palette().Place(*view,false,{0,0})) return fail("Palette unavailable");
    view->Palette().Refresh();
    for (int service=0;service<3;++service)
        if (view->Palette().Choose(2,32850+service)!=bool(city->Session().Disasters().Mask()&(1<<service)))
            return fail("Dispatch service availability");
    for (int i=0;i<5;++i) {
        if (!view->Palette().Choose(22+i) || city->InformationWindow(ids[i]) ||
            !view->Palette().Choose(22+i) || city->InformationWindow(ids[i])!=windows[i])
            return fail("Palette toggle");
    }
    city->OnCloseDocument();
    for (auto window:windows) if (::IsWindow(window)) return fail("Orphan after close");
    auto* reload=static_cast<CSimcityDoc*>(cityTemplate_->OpenDocumentFile(path,FALSE));
    if (!reload) return fail("Reload");
    if (reload->Session().Disasters().Mask() || reload->Session().State().events.pending)
        return fail("Emergency state leaked across reload");
    for (auto id:ids) if (reload->InformationWindow(id)) return fail("Stale selection");
    reload->OnCloseDocument();
    return true;
}

bool CSimcityApp::CheckCommandRouting(CSimcityDoc* city)
{
    auto& frame = *static_cast<CMainFrame*>(m_pMainWnd);
    auto fail = [](const char* reason) { std::fprintf(stderr, "%s\n", reason); return false; };
    POSITION pos = city->GetFirstViewPosition();
    auto* view = city->GetNextView(pos);
    frame.MDIActivate(static_cast<CMDIChildWnd*>(view->GetParentFrame()));
    const auto check = [&](bool present, bool running) {
        for (UINT id : {ID_SPEED_PAUSE, ID_SPEED_TURTLE, ID_SPEED_LLAMA, ID_SPEED_CHEETAH, ID_SPEED_SWALLOW})
            if (!Enabled(frame, id, running)) return false;
        return Enabled(frame, ID_BUDGET, running) && Enabled(frame, ID_ORDINANCES, running) &&
            Enabled(frame, ID_AUTO_BUDGET, running, false) && Enabled(frame, ID_AUTO_GOTO, running, present) &&
            Enabled(frame, ID_MUSIC, true, true) && Enabled(frame, ID_SOUND_EFFECTS, true, true) &&
            Enabled(frame, ID_CITY_NEW, true) && Enabled(frame, ID_EDIT_MAP, true) &&
            Enabled(frame, ID_LOAD_SCENARIO, true) && Enabled(frame, ID_LOAD_TILE_SET, false) &&
            Enabled(frame, ID_CITY_MAP, present) && Enabled(frame, ID_CITY_LOAD, true) &&
            Enabled(frame, ID_APP_EXIT, true) && Enabled(frame, ID_CITY_SAVE, demo ? present : running) && Enabled(frame, ID_CITY_SAVE_AS, demo ? present : running);
    };
    if (frame.ActiveCity() != city || !check(true, true)) return fail("Active command state mismatch");
    // Exercise the same menu and frame gates without opening a MIDI device.
    musicReady_=true;
    SetMusicActive(true,true);
    if (smokeTrack_!=10001) return fail("Initial music rotation failed");
    CueMusic(sc2k::audio::MusicEvent::Disaster);
    SetMusicActive(true,true);
    if (smokeTrack_!=10004) return fail("Active disaster music was replaced");
    SetMusicActive(false,true);
    CueMusic(sc2k::audio::MusicEvent::About);
    if (MusicPlaying()) return fail("Inactive music request escaped");
    SetMusicActive(true,true);
    if (smokeTrack_!=10004) return fail("Reactivation skipped a track");
    // Verify the packaged WAVs and menu against a silent WinMM stand-in.
    if (!PlayEffect(508)) return fail("Terrain effect missing");
    frame.SendMessage(WM_COMMAND,ID_MUSIC);
    CueMusic(sc2k::audio::MusicEvent::Resume);
    if (MusicPlaying() || effects_.Active()!=508) return fail("Music mute failed");
    frame.SendMessage(WM_COMMAND,ID_MUSIC);
    if (smokeTrack_!=10008) return fail("Music toggle did not advance the rotation");
    frame.SendMessage(WM_COMMAND,ID_SOUND_EFFECTS);
    if (effects_.Active() || PlayEffect(505)) return fail("Effects mute failed");
    frame.SendMessage(WM_COMMAND,ID_SOUND_EFFECTS);
    CDialog controls;
    CEdit edit;
    if (!controls.Create("IDD_MAPGRAPH1",&frame) ||
        !edit.Create(WS_CHILD,CRect(0,0,40,20),&controls,900)) return fail("Click fixture");
    MSG press{edit.GetSafeHwnd(),WM_LBUTTONDOWN};
    PreTranslateMessage(&press);
    const bool quiet=!effects_.Active();
    press.hwnd=::GetDlgItem(controls.GetSafeHwnd(),318);
    PreTranslateMessage(&press);
    controls.DestroyWindow();
    if (!quiet || effects_.Active()!=505) return fail("Dialog effect routing failed");
    using namespace sc2k::sim;
    if (city->CommitDrag(FacilitySite{FacilityKind::Coal,0,0}).status!=EditStatus::Blocked ||
        effects_.Active()!=501) return fail("Blocked placement sound failed");
    effects_.Stop();
    for (UINT id : {ID_AUTO_BUDGET, ID_AUTO_GOTO, ID_MUSIC, ID_SOUND_EFFECTS}) {
        frame.SendMessage(WM_COMMAND,id);
        if (!Enabled(frame,id,true,id==ID_AUTO_BUDGET)) return fail("Option check did not toggle");
        frame.SendMessage(WM_COMMAND,id);
    }
    if (!check(true,true) || !CheckBudgetControls(city->Session().State()))
        return fail("Budget or ordinance controls failed");
    const UINT keys[] = {'P', '1', '2', '3', '4'};
    for (unsigned i = 0; i < 5; ++i)
        if (!ControlKey(frame, keys[i]) || unsigned(city->Session().CurrentSpeed()) != i + 1)
            return fail("Speed accelerator mismatch");
    const auto trySave = [&](bool present) {
        frame.SendMessage(WM_COMMAND, ID_CITY_SAVE);
        frame.SendMessage(WM_COMMAND, ID_CITY_SAVE_AS);
        return ControlKey(frame, 'S', present && (demo || city->CanRunCityCommands()));
    };
    if (!trySave(true)) return fail("Active save routing failed");
    if (!ControlKey(frame, 'M') || !city->InformationWindow(ID_CITY_MAP) ||
        !ControlKey(frame, 'M') || city->InformationWindow(ID_CITY_MAP))
        return fail("Map accelerator was not handled");
    frame.SendMessage(WM_COMMAND,ID_WINDOW_NEW);
    pos = city->GetFirstViewPosition();
    unsigned views = 0;
    CSimcityView* other = nullptr;
    while (pos) {
        auto* candidate = city->GetNextView(pos);
        if (candidate != view) other = static_cast<CSimcityView*>(candidate);
        ++views;
    }
    if (views != 2 || frame.ActiveCity() != city) return fail("New Window lost the active document");
    auto* first = static_cast<CSimcityView*>(view);
    first->SetWindowPos(nullptr, 0, 0, 800, 600, SWP_NOZORDER | SWP_NOACTIVATE);
    first->SendMessage(WM_KEYDOWN, VK_HOME);
    first->SendMessage(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(400,300));
    const auto hit = first->LastPick();
    const auto expected = sc2k::render::MapRenderer::Pick(city->City(),
        {sc2k::render::Zoom::Medium, 392, -188}, 400, 300);
    if (!other || other->LastPick() || !hit || !expected ||
        hit->x != expected->x || hit->y != expected->y) return fail("Shared view pick mismatch");
    first->SendMessage(WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(-1,300));
    if (first->LastPick()) return fail("Off-client click retained a stale pick");
    frame.SendMessage(WM_TIMER, 1);
    if (OnIdle(1) || !check(true, false)) return fail("Stopped command state mismatch");
    frame.SendMessage(WM_COMMAND, ID_SPEED_TURTLE);
    if (!ControlKey(frame, 'P', false)) return fail("Stopped speed key setup failed");
    std::puts("SC2K stopped");
    if (!trySave(true)) return fail("Stopped save routing failed");
    if (city->Session().CurrentSpeed() != sc2k::sim::Speed::Swallow ||
        city->Session().Calendar().steps != 9623) return fail("Stopped document accepted speed or time change");
    auto& palette = static_cast<CSimcityView*>(view)->Palette();
    if (!CheckMapControls(frame)) return fail("Palette menus or map controls failed");
    if (!CheckPalette(palette, *first)) return fail("Palette selection, cursor or capture failed");
    const HWND popup = palette.GetSafeHwnd();
    city->OnCloseDocument();
    if (::IsWindow(popup) || ::GetCapture()) return fail("Palette survived owner close");
    if (frame.ActiveCity() || !check(false, false)) return fail("Empty workspace command state mismatch");
    std::puts("SC2K empty");
    if (!trySave(false) || !ControlKey(frame, 'M', false)) return fail("Empty workspace key setup failed");
    if (frame.ActiveCity()) return fail("Empty workspace created a document");
    std::puts("SC2K command routing OK");
    return true;
}

#endif // WIN32 && SIMCITY2K_WIN32_MFC
