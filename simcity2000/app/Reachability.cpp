#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include "SimcityApp.h"
#include "MainFrame.h"
#include "CityDialogs.h"
#include "SimcityView.h"
#include "ToolPalette.h"
#include "resource.h"
#include <commctrl.h>
#include <cstdio>
#include <set>
#include <vector>

namespace {
INT_PTR CALLBACK ProbeDialog(HWND,UINT,WPARAM,LPARAM) { return FALSE; }

bool ProbeTemplate(HWND owner,LPCTSTR key)
{
    // Exercise the loaded dialog and control classes without showing the
    // original WS_VISIBLE templates or modifying their resource pages.
    auto instance=AfxGetResourceHandle();
    auto resource=::FindResource(instance,key,RT_DIALOG);
    if (!resource) return false;
    const auto size=::SizeofResource(instance,resource);
    auto* data=static_cast<const BYTE*>(::LockResource(::LoadResource(instance,resource)));
    if (!data || size<18) return false;
    std::vector<BYTE> copy(data,data+size);
    const bool extended=copy[2]==255 && copy[3]==255;
    copy[extended?11:3]&=0xef; // clear WS_VISIBLE in the high byte of style
    auto window=::CreateDialogIndirectParamW(instance,reinterpret_cast<DLGTEMPLATE*>(copy.data()),
                                              owner,ProbeDialog,0);
    return window && ::DestroyWindow(window) && !::IsWindow(window);
}

void Collect(HMENU menu,std::multiset<UINT>& commands)
{
    for (int i=0;i<::GetMenuItemCount(menu);++i) {
        if (auto sub=::GetSubMenu(menu,i)) Collect(sub,commands);
        else if (UINT id=::GetMenuItemID(menu,i)) commands.insert(id);
    }
}

bool Inventory()
{
    std::multiset<UINT> actual,expected;
    for (UINT id:{2,3,136,185,222,223,243}) {
        CMenu menu;
        if (!menu.LoadMenu(id)) return false;
        Collect(menu.GetSafeHmenu(),actual);
    }
    auto range=[&](UINT first,UINT last) {
        for (UINT id=first;id<=last;++id) expected.insert(id);
    };
    range(57664,57667); range(57664,57667); range(32768,32789);
    range(32791,32792); range(32801,32806); range(32831,32883);
    range(32893,32911); range(32919,32920); range(32922,32928);
    range(32931,32932); range(32938,32940);
    expected.insert(32917); expected.insert(32934);
    for (int i=0;i<8;++i) expected.insert(65535);
    if (actual!=expected) return false;
    auto table=::LoadAccelerators(AfxGetResourceHandle(),MAKEINTRESOURCE(2));
    ACCEL entries[23]{};
    if (!table || ::CopyAcceleratorTable(table,entries,23)!=22) return false;
    const char keys[]="1234BCEGHILMNOPSTTUFXZ";
    constexpr UINT commands[]={32769,32770,32771,32934,32784,32786,32803,32788,32789,
        32787,32801,32783,32802,32785,32768,32805,32790,32908,32908,57669,57665,32804};
    for (unsigned i=0;i<22;++i) {
        const auto& a=entries[i];
        const int flags=FVIRTKEY|(i==19?0:FCONTROL)|((i==17 || i==18)?FALT:0);
        if (a.cmd!=commands[i] || a.key!=(i==19?VK_F1:keys[i]) ||
            (a.fVirt&(FVIRTKEY|FCONTROL|FALT|FSHIFT))!=flags) return false;
    }
    return true;
}
}

bool CSimcityApp::CheckReachability(CSimcityDoc* city)
{
    auto fail=[](const char* reason,int id=0) {
        std::fprintf(stderr,"Reachability failed at %s (%d)\n",reason,id);
        return false;
    };
    auto& frame=*static_cast<CMainFrame*>(m_pMainWnd);
    POSITION pos=city->GetFirstViewPosition();
    auto* view=static_cast<CSimcityView*>(city->GetNextView(pos));
    frame.MDIActivate(static_cast<CMDIChildWnd*>(view->GetParentFrame()));
    if (!CheckCityDialogs(*city) || !CheckLandUseDialog(*city)) return fail("city dialogs");
    if (!Inventory()) return fail("menu or accelerator inventory");
    INITCOMMONCONTROLSEX controls{sizeof(controls),ICC_TAB_CLASSES};
    if (!::InitCommonControlsEx(&controls)) return fail("common controls");
    for (int id : {100,101,102,103,104,106,113,119,120,121,125,126,127,128,142,145,
                   151,152,153,154,157,160,162,163,183,184,187,190,219,221,232,246,
                   255,30721,IDD_TILE_QUERY,IDD_ARTICLE})
        if (!ProbeTemplate(frame.m_hWnd,MAKEINTRESOURCE(id))) return fail("dialog",id);
    if (!ProbeTemplate(frame.m_hWnd,"IDD_MAPGRAPH1")) return fail("named dialog");

    const auto steps=city->Session().Calendar().steps;
    if (!frame.SendMessage(WM_COMMAND,ID_CITY_LOAD) || frame.ActiveCity()!=city)
        return fail("cancel Load City");
    for (UINT id:{57664,57666,32893,57669,32908,32911,57667,32790}) {
        auto prior=frame.helpVisits;
        frame.SendMessage(WM_COMMAND,id);
        if (frame.HelpBusy() || frame.helpVisits!=prior+(id!=57667 && id!=32790) ||
            steps!=city->Session().Calendar().steps) return fail("Help",id);
    }
    const int count=frame.GetMenu()->GetMenuItemCount();
    for (int repeat=0;repeat<2;++repeat)
        for (char key:std::string("PRISCILLA")) view->SendMessage(WM_KEYDOWN,key);
    if (frame.GetMenu()->GetMenuItemCount()!=count+1) return fail("Debug menu insertion");
    const auto& session=city->Session();
    const auto funds=session.State().treasury;
    frame.SendMessage(WM_COMMAND,32909);
    if (session.State().treasury!=funds+500000) return fail("More Money");
    frame.SendMessage(WM_COMMAND,32910);
    if (session.State().treasury!=funds+1000000 || session.State().controls.milestoneIndex!=6)
        return fail("Gifts");
    for (auto year:session.State().availability.years) if (year) return fail("unlock");
    auto* menu=frame.GetMenu();
    bool papers=false;
    for (int i=0;i<menu->GetMenuItemCount();++i) {
        auto* popup=menu->GetSubMenu(i);
        if (!popup || popup->GetMenuItemID(0)!=ID_SUBSCRIPTION) continue;
        for (int refresh=0;refresh<2;++refresh)
            frame.SendMessage(WM_INITMENUPOPUP,reinterpret_cast<WPARAM>(popup->m_hMenu),MAKELPARAM(i,0));
        if (popup->GetMenuItemCount()!=9) return fail("publication count");
        for (unsigned j=0;j<6;++j) {
            if (popup->GetMenuItemID(j+3)!=ID_PAPER_FIRST+j) return fail("publication ID",j);
            frame.SendMessage(WM_COMMAND,ID_PAPER_FIRST+j);
            if (session.State().settings.newspaperSelection!=j) return fail("publication",j);
        }
        papers=true;
    }
    if (!papers || smokePapers!=6) return fail("publication dialogs",smokePapers);
    auto& palette=view->Palette();
    if (!palette.Place(*view,false,{0,0})) return fail("palette");
    palette.Refresh();
    for (int slot:{3,5}) {
        CMenu choices;
        if (!palette.BuildFlyout(slot,choices)) return fail("facility flyout",slot);
        std::multiset<UINT> commands;
        Collect(choices.m_hMenu,commands);
        if (!commands.count(slot==3?32839:32849) || !palette.CheckFacilityDialog(slot))
            return fail("facility types",slot);
    }
    constexpr int events[]={13,11,4,12,9,10,14};
    for (int i=0;i<7;++i) {
        frame.SendMessage(WM_COMMAND,32922+i);
        if (session.State().events.pending!=events[i]) return fail("Debug event",i);
    }
    frame.SendMessage(WM_COMMAND,32931);
    if (!session.State().graphMaxima) return fail("Graphs");
    const HWND child=view->GetParentFrame()->m_hWnd;
    city->OnCloseDocument();
    if (::IsWindow(child) || ::GetCapture() || frame.ActiveCity()) return fail("document shutdown");
    const HWND root=frame.m_hWnd;
    ::SendMessage(root,WM_COMMAND,ID_APP_EXIT,0);
    MSG close{};
    if (::IsWindow(root) && ::PeekMessage(&close,root,WM_CLOSE,WM_CLOSE,PM_REMOVE))
        ::DispatchMessage(&close);
    if (::IsWindow(root) || m_pMainWnd) return fail("Exit");
    return true;
}

#endif // WIN32 && SIMCITY2K_WIN32_MFC
