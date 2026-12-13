#include "SimcityApp.h"
#include "MainFrame.h"
#include "SimcityDoc.h"
#include "resource.h"
#include <cstdio>

namespace {
class WelcomeDialog final : public CDialog {
public:
    WelcomeDialog(CWnd* owner,UINT choice):CDialog(103,owner),choice_(choice) {}
    BOOL OnInitDialog() override {
        CDialog::OnInitDialog();
#ifdef SIMCITY2K_DEMO
        SetDlgItemText(111,"Load Demo City");
#else
        SetDlgItemText(111,"Load City");
#endif
        GetDlgItem(114)->EnableWindow(FALSE);
        GetDlgItem(116)->ShowWindow(SW_HIDE);
        GetDlgItem(111)->SetFocus();
        SetDefID(111);
        CenterWindow();
        if (choice_) {
            if (GetDlgItem(114)->IsWindowEnabled() || (GetDlgItem(116)->GetStyle()&WS_VISIBLE))
                EndDialog(-1);
            else PostMessage(WM_COMMAND,choice_);
        }
        return FALSE;
    }
    BOOL OnCommand(WPARAM w,LPARAM l) override {
        switch (LOWORD(w)) {
        case 111: case 112: case 113: case 115: EndDialog(LOWORD(w)); return TRUE;
        case 114: case 116: return TRUE;
        }
        return CDialog::OnCommand(w,l);
    }
    void OnOK() override { EndDialog(111); }
    void OnCancel() override { EndDialog(115); }
private:
    UINT choice_;
};

class CitySetup final : public CDialog {
public:
    CitySetup():CDialog(101) { name.LoadString(895); }
    CString name;
    int year=1900,difficulty=1;
    BOOL OnInitDialog() override {
        CDialog::OnInitDialog();
        SetDlgItemText(101,name);
        SendDlgItemMessage(101,EM_SETLIMITTEXT,31);
        CheckRadioButton(104,107,104);
        CheckRadioButton(109,111,109);
        CenterWindow();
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
    auto map=std::make_unique<sc2k::sim::CityModel>();
    map->name=setup.name.GetString();
    map->altm.fill(4);
    map->xund.emplace(); map->xtxt.emplace(); map->xlab.emplace();
    map->xmic.emplace(); map->xthg.emplace(); map->xtrf.emplace();
    map->xplt.emplace(); map->xval.emplace(); map->xcrm.emplace();
    map->xplc.emplace(); map->xfir.emplace(); map->xpop.emplace(); map->xrog.emplace();
    // 004266A2 startup choices. Use an empty plain for the terrain workspace.
    Word(*map,0,0x122); Word(*map,1,1); Word(*map,3,setup.year);
    Word(*map,5,setup.difficulty==1?20000:10000);
    Word(*map,7,setup.difficulty);
    if (setup.difficulty==3) { Word(*map,6,1); Word(*map,388,3); }
    for (int i=0;i<11;++i) Word(*map,92+i*3,7);
    for (int i=0;i<16;++i) Word(*map,480+i*27,i<3?7:100);
    Word(*map,912,2); Word(*map,1019,editor?1:3); Word(*map,1020,1);
    Word(*map,1028,0x4040); Word(*map,1029,2);
    Word(*map,1030,64); Word(*map,1031,64);
    return StartCity(*map,setup.name);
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
    WelcomeDialog dialog(frame,choice);
    switch (dialog.DoModal()) {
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
