#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include "SimcityApp.h"
#include "DialogPlacement.h"
#include "MainFrame.h"
#include "SimcityDoc.h"
#include "SimcityView.h"
#include "resource.h"
#include <cstdio>
#include <commctrl.h>
#include <algorithm>

namespace {
// 004763A6, state 7. Paint the MDI workspace only for the lifetime of
// dialog 103. Keep the original title bitmap out of the resource script.
class WelcomeBackground {
public:
    explicit WelcomeBackground(HWND client):client_(client) {
        const auto path=theApp.DataDirectory()/"TITLESCR.BMP";
        auto bitmap=static_cast<HBITMAP>(::LoadImageW(nullptr,path.c_str(),IMAGE_BITMAP,
                                                     0,0,LR_LOADFROMFILE|LR_CREATEDIBSECTION));
        if (!bitmap) return;
        image_.Attach(bitmap);
        if (!image_.GetBitmap(&size_) || !::SetWindowSubclass(client_,Paint,1,
                reinterpret_cast<DWORD_PTR>(this))) return;
        installed_=true;
        ::RedrawWindow(client_,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_UPDATENOW);
    }
    ~WelcomeBackground() {
        if (!installed_ || !::IsWindow(client_)) return;
        ::RemoveWindowSubclass(client_,Paint,1);
        ::InvalidateRect(client_,nullptr,TRUE);
    }
    bool Check() const {
        if (!installed_) return false;
        CRect area;
        ::GetClientRect(client_,&area);
        CClientDC screen(nullptr);
        CDC output;
        CBitmap buffer;
        if (!output.CreateCompatibleDC(&screen) ||
            !buffer.CreateCompatibleBitmap(&screen,area.Width(),area.Height())) return false;
        auto* old=output.SelectObject(&buffer);
        const auto painted=::SendMessage(client_,WM_ERASEBKGND,
            reinterpret_cast<WPARAM>(output.GetSafeHdc()),0);
        unsigned colors=0;
        for (int x=0;x<area.Width();x+=13)
            for (int y=0;y<area.Height();y+=13) {
                auto c=output.GetPixel(x,y);
                if (GetRValue(c)>150 && GetBValue(c)<100) colors|=1;
                if (GetBValue(c)>80 && GetRValue(c)<60) colors|=2;
            }
        output.SelectObject(old);
        return painted && colors==3;
    }
private:
    static LRESULT CALLBACK Paint(HWND window,UINT message,WPARAM w,LPARAM l,
                                  UINT_PTR id,DWORD_PTR data) {
        if (message==WM_NCDESTROY) ::RemoveWindowSubclass(window,Paint,id);
        if (message==WM_SIZE) ::InvalidateRect(window,nullptr,TRUE);
        if (message==WM_ERASEBKGND && w) {
            auto& self=*reinterpret_cast<WelcomeBackground*>(data);
            CRect area;
            ::GetClientRect(window,&area);
            auto target=reinterpret_cast<HDC>(w);
            CDC source;
            if (!area.IsRectEmpty() && source.CreateCompatibleDC(nullptr)) {
                auto* old=source.SelectObject(&self.image_);
                const auto& b=self.size_;
                const double scale=(std::min)(double(area.Width())/b.bmWidth,double(area.Height())/b.bmHeight);
                const int width=int(b.bmWidth*scale),height=int(b.bmHeight*scale);
                const int saved=::SaveDC(target);
                ::FillRect(target,&area,static_cast<HBRUSH>(::GetStockObject(BLACK_BRUSH)));
                ::SetStretchBltMode(target,COLORONCOLOR);
                const BOOL drawn=::StretchBlt(target,(area.Width()-width)/2,(area.Height()-height)/2,
                    width,height,source.GetSafeHdc(),0,0,b.bmWidth,b.bmHeight,SRCCOPY);
                ::RestoreDC(target,saved);
                source.SelectObject(old);
                if (drawn) return TRUE;
            }
        }
        return ::DefSubclassProc(window,message,w,l);
    }
    HWND client_;
    CBitmap image_;
    BITMAP size_{};
    bool installed_=false;
};

class WelcomeDialog final : public CDialog {
public:
    WelcomeDialog(CWnd* owner,UINT choice):CDialog(103,owner),choice_(choice) {}
    BOOL OnInitDialog() override {
        CDialog::OnInitDialog();
#ifdef SIMCITY2K_DEMO
        const bool demo=true;
#else
        const bool demo=false;
#endif
        SetDlgItemText(111,demo?"Load Demo City":"Load City");
        GetDlgItem(114)->EnableWindow(!demo);
        GetDlgItem(116)->ShowWindow(SW_HIDE);
        GetDlgItem(112)->SetFocus();
        SetDefID(112);
        sc2k::ui::CenterGameDialog(*this);
        if (choice_) {
            CString label;
            GetDlgItemText(111,label);
            if (label!=(demo?"Load Demo City":"Load City") ||
                bool(GetDlgItem(114)->IsWindowEnabled())==demo || (GetDlgItem(116)->GetStyle()&WS_VISIBLE))
                EndDialog(-1);
            else PostMessage(WM_COMMAND,choice_);
        }
        return FALSE;
    }
    BOOL OnCommand(WPARAM w,LPARAM l) override {
        switch (LOWORD(w)) {
        case 111: case 112: case 113: case 115: EndDialog(LOWORD(w)); return TRUE;
        case 114:
#ifndef SIMCITY2K_DEMO
            EndDialog(114);
#endif
            return TRUE;
        case 116: return TRUE;
        }
        return CDialog::OnCommand(w,l);
    }
    void OnOK() override { EndDialog(112); }
    void OnCancel() override { EndDialog(115); }
private:
    UINT choice_;
};

class Registration final : public CDialog {
public:
    Registration():CDialog(106) {}
    BOOL OnInitDialog() override {
        CDialog::OnInitDialog();
        SetDlgItemText(139,theApp.GetProfileString("REGISTRATION","MAYOR NAME","Marvin Maxis"));
        SetDlgItemText(140,theApp.GetProfileString("REGISTRATION","COMPANY NAME","Q37 Space Modulator Mfg."));
        sc2k::ui::CenterGameDialog(*this);
        if (theApp.SmokeTest() || !SetTimer(1,5001,nullptr)) PostMessage(WM_COMMAND,IDOK);
        return TRUE;
    }
    BOOL PreTranslateMessage(MSG* msg) override {
        if (msg->message==WM_KEYDOWN || msg->message==WM_LBUTTONDOWN ||
            msg->message==WM_RBUTTONDOWN || msg->message==WM_TIMER && msg->wParam==1) {
            EndDialog(IDOK);
            return TRUE;
        }
        return CDialog::PreTranslateMessage(msg);
    }
};

class CitySetup final : public CDialog {
public:
    explicit CitySetup(bool fromEditor=false):CDialog(101),finishing(fromEditor) { name.LoadString(895); }
    bool finishing;
    CString name;
    int year=1900,difficulty=1;
    BOOL OnInitDialog() override {
        CDialog::OnInitDialog();
        SetDlgItemText(101,name);
        SendDlgItemMessage(101,EM_SETLIMITTEXT,31);
        CheckRadioButton(104,107,104);
        CheckRadioButton(109,111,109);
        if (theApp.SmokeTest() && finishing) {
            SetDlgItemText(101,"  Hill Valley  ");
            CheckRadioButton(104,107,107);
            CheckRadioButton(109,111,111);
        }
        sc2k::ui::CenterGameDialog(*this);
        if (theApp.SmokeTest()) PostMessage(WM_COMMAND,IDOK);
        return TRUE;
    }
    void OnOK() override {
        GetDlgItemText(101,name);
        name.Trim();
        if (name.IsEmpty()) name.LoadString(895);
        year=1900+50*(GetCheckedRadioButton(104,107)-104);
        difficulty=GetCheckedRadioButton(109,111)-108;
        CDialog::OnOK();
    }
};

void Word(sc2k::sim::CityModel& city,unsigned index,unsigned value)
{
    for (int i=3;i>=0;--i,value>>=8) city.misc[4*index+i]=static_cast<unsigned char>(value);
}
}

BOOL CSimcityDoc::OnNewDocument()
{
    if (!CDocument::OnNewDocument()) return FALSE;
    CitySetup setup;
    const bool editor=theApp.StartingEditor();
    if (!editor && setup.DoModal()!=IDOK) return FALSE;
    CDialog progress(104,AfxGetMainWnd());
    if (!progress.Create(104,AfxGetMainWnd())) return FALSE;
    progress.SetDlgItemText(116,setup.name);
    CString message;
    message.LoadString(801);
    progress.SetDlgItemText(117,message);
    sc2k::ui::CenterGameDialog(progress);
    progress.ShowWindow(SW_SHOWNOACTIVATE);
    progress.UpdateWindow();
    const unsigned seed=theApp.SmokeTest()?42u:GetTickCount();
    auto map=sc2k::sim::GenerateMap({},seed);
    if (!map) { progress.DestroyWindow(); return FALSE; }
    if (editor) map->name=setup.name.GetString();
    else sc2k::sim::ConfigureCity(*map,setup.name.GetString(),setup.year,setup.difficulty,seed);
    progress.SetDlgItemText(117,"Starting city");
    progress.UpdateWindow();
    const BOOL started=StartCity(*map,setup.name);
    if (started) MarkChanged();
    progress.DestroyWindow();
    return started;
}

bool CSimcityDoc::FinishMap()
{
    if (!EditingMap()) return false;
    CitySetup setup(true);
    if (setup.DoModal()!=IDOK) return false;
    auto map=std::make_unique<sc2k::sim::CityModel>(City());
    sc2k::sim::ConfigureCity(*map,setup.name.GetString(),setup.year,setup.difficulty,
                             theApp.SmokeTest()?42u:GetTickCount());
    const int turns=Turns();
    if (!StartCity(*map,setup.name)) return false;
    turns_=turns;
    MarkChanged();
    UpdateDateTitle();
    UpdateAllViews(nullptr,ToolsChanged);
    UpdateAllViews(nullptr,MapChanged);
    static_cast<CMainFrame*>(theApp.m_pMainWnd)->RefreshStatus();
    return true;
}

#ifdef SIMCITY2K_DEMO
void CSimcityApp::OnScenario() { AfxMessageBox(IDS_DEMO_SAVE); }
#endif
void CSimcityApp::DisableUnavailable(CCmdUI* ui) { ui->Enable(FALSE); }

void CSimcityApp::OnNewMap(UINT id)
{
    startingEditor_=id==ID_EDIT_MAP;
    auto* doc=cityTemplate_->OpenDocumentFile(nullptr,!smokeTest_);
    startingEditor_=false;
    if (!doc && !static_cast<CMainFrame*>(m_pMainWnd)->ActiveCity()) welcomePending_=true;
}

bool CSimcityApp::Welcome(UINT choice)
{
    auto* frame=static_cast<CMainFrame*>(m_pMainWnd);
    if (!registrationShown_) {
        registrationShown_=true;
        Registration registration;
        if (registration.DoModal()==-1) return false;
    }
    INT_PTR selection;
    {
        WelcomeBackground background(frame->m_hWndMDIClient);
        if (choice && !background.Check()) {
            std::fprintf(stderr,"Welcome background unavailable or empty.\n");
            return false;
        }
        WelcomeDialog dialog(frame,choice);
        selection=dialog.DoModal();
    }
    switch (selection) {
    case 111:
#ifndef SIMCITY2K_DEMO
        if (!smokeTest_) {
            OnLoadCity();
            welcomePending_=frame->ActiveCity()==nullptr;
            break;
        }
#endif
        if (!cityTemplate_->OpenDocumentFile(CString((dataDirectory_/"DEMOCITY.SC2").c_str()),!smokeTest_))
            return false;
        break;
    case 112: OnNewMap(ID_CITY_NEW); break;
    case 113: OnNewMap(ID_EDIT_MAP); break;
#ifndef SIMCITY2K_DEMO
    case 114:
        OnScenario();
        welcomePending_=frame->ActiveCity()==nullptr;
        break;
#endif
    case 115: frame->PostMessage(WM_CLOSE); return false;
    default: ReportFailure("Unable to open the welcome dialog."); return false;
    }
    if (!smokeTest_)
        if (auto* child=frame->MDIGetActive()) frame->MDIMaximize(child);
    return true;
}

bool CSimcityApp::CheckDemoLifecycle(CSimcityDoc* city)
{
    auto fail=[](const char* what){ std::fprintf(stderr,"DemoLifecycle: %s\n",what); return false; };
    auto* frame=static_cast<CMainFrame*>(m_pMainWnd);
    POSITION pos=city->GetFirstViewPosition();
    frame->MDIActivate(static_cast<CMDIChildWnd*>(city->GetNextView(pos)->GetParentFrame()));
    for (UINT id : {ID_LOAD_SCENARIO,ID_CITY_SAVE,ID_CITY_SAVE_AS})
        frame->SendMessage(WM_COMMAND,id);
#ifdef SIMCITY2K_DEMO
    if (demoNotices_[83]!=3) return fail("restriction notices");
#else
    if (demoNotices_[83]) return fail("unexpected restriction");
#endif
    auto fixture=std::make_unique<sc2k::sim::CityModel>(city->City());
    Word(*fixture,4,9621);
    Word(*fixture,1019,5);
    sc2k::sim::ScenarioProgression scenario;
    scenario.countdown=1;
    for (int code : {1,0,2}) {
        scenario.goals.minimumPopulation=code==1?0:0xffffffffu;
        if (code==2) Word(*fixture,5,static_cast<unsigned>(-100001));
        if (!city->StartCity(*fixture,"fixture",code==2?nullptr:&scenario)) return fail("fixture");
        city->Heartbeat();
        city->AdvanceSimulation();
        if (city->DemoEnded()!=(code!=1) || demoNotices_[code==1?285:code==0?286:287]!=1 ||
            city->Session().Phase22State()->terminal.scenarioActive) return fail("phase 22 ending");
    }
    city->OnCloseDocument();
    if (!Welcome(111)) return fail("load demo");
    auto latest=[&] {
        POSITION cursor=cityTemplate_->GetFirstDocPosition();
        return cursor?static_cast<CSimcityDoc*>(cityTemplate_->GetNextDoc(cursor)):nullptr;
    };
    city=latest();
#ifdef SIMCITY2K_DEMO
    if (!city || city->DemoRemaining()!=9000 || city->DemoEnded()) return fail("reset");
    city->OnCmdMsg(ID_SPEED_PAUSE,CN_COMMAND,nullptr,nullptr);
    const auto steps=city->Session().Calendar().steps;
    for (unsigned left=9000;left>0;) {
        city->Heartbeat();
        if (city->DemoRemaining()!=--left) return fail("timer");
        if (left<=1500 && left%100==0) {
            const auto before=city->Session().RandomStreams().crt;
            city->AdvanceSimulation();
            if (left && (city->Session().RandomStreams().crt==before ||
                !city->Session().State().events.pending ||
                city->Session().State().settings.newspaperExtra)) return fail("showcase");
        }
    }
    if (!city->DemoEnded() || demoNotices_[81]!=1 || demoNotices_[82]!=1 ||
        city->Session().Calendar().steps!=steps) return fail("timeout");
    pos=city->GetFirstViewPosition();
    frame->MDIActivate(static_cast<CMDIChildWnd*>(city->GetNextView(pos)->GetParentFrame()));
    if (!OnIdle(2) || !welcomePending_ || latest()) return fail("return to welcome");
    welcomePending_=false;
#else
    if (!city || city->DemoEnded()) return fail("reset");
    city->OnCmdMsg(ID_SPEED_PAUSE,CN_COMMAND,nullptr,nullptr);
    const auto before=city->Session().RandomStreams().crt;
    for (unsigned i=0;i<=9000;++i) {
        city->Heartbeat();
        if (i%100==0) city->AdvanceSimulation();
    }
    if (city->DemoEnded() || city->Session().RandomStreams().crt!=before ||
        demoNotices_[81] || demoNotices_[82]) return fail("unexpected timer");
    city->OnCloseDocument();
#endif
    for (UINT choice : {112u,113u}) {
        if (!Welcome(choice)) return fail("new map route");
        city=latest();
        if (!city || city->Session().State().treasury!=20000 || city->Session().Calendar().year!=1900)
            return fail("new city");
        city->Heartbeat();
#ifdef SIMCITY2K_DEMO
        if (city->DemoRemaining()!=(choice==113?9000:8999)) return fail("editor timer");
#endif
        if (choice==113) {
            auto viewPos=city->GetFirstViewPosition();
            auto* view=static_cast<CSimcityView*>(city->GetNextView(viewPos));
            view->MoveWindow(0,0,800,600);
            if (!view->Palette().GetSafeHwnd()) view->OnInitialUpdate();
            auto& panel=view->Editor();
            if (!city->EditingMap() || !panel.GetSafeHwnd() || (view->Palette().GetStyle()&WS_VISIBLE) ||
                city->CanRunCityCommands() || city->AdvanceSimulation()) return fail("editor isolation");
            auto click=[&](int id){ panel.SendDlgItemMessage(id,BM_CLICK); };
            click(792);
            for (int id=820;id<=822;++id)
                panel.SendMessage(WM_HSCROLL,MAKEWPARAM(SB_THUMBPOSITION,0),
                                  reinterpret_cast<LPARAM>(panel.GetDlgItem(id)->m_hWnd));
            click(793);
            if (city->Session().State().waterLevel || std::any_of(city->City().xbld.begin(),
                city->City().xbld.end(),[](int v){return v!=0;})) return fail("editor make");
            click(68);
            if (city->Session().State().waterLevel!=1) return fail("editor sea");
            click(69);
            click(72);
            view->SendMessage(WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(400,300));
            view->SendMessage(WM_LBUTTONUP,0,MAKELPARAM(400,300));
            const auto tile=view->LastPick();
            if (!tile || city->City().xbld[tile->x*128+tile->y]!=6 || city->Session().State().treasury!=20000)
                return fail("editor tree");
            click(794);
            if (city->City().name!="Hill Valley" || city->Session().Calendar().year!=2050 ||
                city->Session().State().treasury!=10000 || city->Session().State().bondCount!=1)
                return fail("editor city setup");
            if (city->EditingMap() || !(view->Palette().GetStyle()&WS_VISIBLE) ||
                (panel.GetStyle()&WS_VISIBLE) || city->City().xbld[tile->x*128+tile->y]!=6)
                return fail("editor done");
        }
        city->OnCmdMsg(ID_SPEED_SWALLOW,CN_COMMAND,nullptr,nullptr);
        for (int step=1;step<=25;++step) {
            city->Heartbeat();
            city->AdvanceSimulation();
            if (city->Session().Calendar().steps!=step) return fail("new map first month");
        }
        city->OnCloseDocument();
    }
    return true;
}

#endif // WIN32 && SIMCITY2K_WIN32_MFC
