#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include "SimcityApp.h"
#include "DialogPlacement.h"
#include "SimcityDoc.h"
#include "data/CityFile.h"
#include <afxdlgs.h>
#include <set>
#include "resource.h"

#ifndef SIMCITY2K_DEMO
namespace {
namespace fs=std::filesystem;
class ScenarioPicture final : public CStatic {
    std::vector<sc2k::data::BgrQuad> pixels_;
    unsigned width_=0,height_=0;
    void DrawItem(LPDRAWITEMSTRUCT item) override {
        ::FillRect(item->hDC,&item->rcItem,::GetSysColorBrush(COLOR_3DFACE));
        if (pixels_.empty()) return;
        BITMAPINFO dib{};
        dib.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
        dib.bmiHeader.biWidth=width_;
        dib.bmiHeader.biHeight=-static_cast<LONG>(height_);
        dib.bmiHeader.biPlanes=1;
        dib.bmiHeader.biBitCount=32;
        CRect bounds(item->rcItem);
        ::StretchDIBits(item->hDC,0,0,bounds.Width(),bounds.Height(),0,0,width_,height_,
                        pixels_.data(),&dib,DIB_RGB_COLORS,SRCCOPY);
    }
public:
    void SetImage(const sc2k::data::ScenarioData& data) {
        pixels_.clear();
        width_=data.width;
        height_=data.height;
        const auto palette=theApp.palette.ToRgbQuad();
        for (unsigned index:data.picture) {
            if (index==0) pixels_.push_back({0,0,0,0});
            else if (index==254) pixels_.push_back({127,127,127,0});
            else pixels_.push_back(palette[(index+16)%256]);
        }
        Invalidate(FALSE);
    }
};

class ScenarioPicker final : public CDialog {
    std::vector<fs::path> paths_;
    fs::path fixture_;
    CButton browse_;
    CStatic description_;
    ScenarioPicture picture_;
    CRect brief_;
    void Layout(bool image) {
        auto text=brief_;
        if (image) text.left+=brief_.Height()+6;
        description_.MoveWindow(text);
        picture_.ShowWindow(image?SW_SHOWNA:SW_HIDE);
    }
    CListBox* List() { return static_cast<CListBox*>(GetDlgItem(245)); }
    void Select() {
        Layout(false);
        const int row=List()->GetCurSel();
        GetDlgItem(IDOK)->EnableWindow(FALSE);
        if (row==LB_ERR) {
            description_.SetWindowText("Browse for a SimCity 2000 scenario (*.SCN).");
            return;
        }
        selected=paths_.at(List()->GetItemData(row));
        const auto result=sc2k::data::CityFile::Load(selected);
        if (!result || !result.scenario.Playable()) {
            description_.SetWindowText("This file does not contain a valid scenario.");
            return;
        }
        const auto& data=result.scenario;
        picture_.SetImage(data);
        Layout(!data.picture.empty());
        CString text;
        text.Format("Time limit: %u month%s\r\n\r\n%s",data.Months(),data.Months()==1?"":"s",
                    data.summary.empty()?result.city.name.c_str():data.summary.c_str());
        description_.SetWindowText(text);
        GetDlgItem(IDOK)->EnableWindow(TRUE);
    }
    void Add(const fs::path& p) {
        const int row=List()->AddString(CString(p.filename().c_str()));
        if (row<0) return;
        List()->SetItemData(row,paths_.size());
        paths_.push_back(p);
        List()->SetCurSel(row);
    }
    BOOL OnInitDialog() override {
        CDialog::OnInitDialog();
        sc2k::ui::CenterGameDialog(*this);
        // The demo list is owner-drawn without LBS_HASSTRINGS. Replace it
        // with a sorted text list and reserve space for the scenario brief.
        CRect r; List()->GetWindowRect(r); ScreenToClient(r);
        List()->DestroyWindow();
        list_.Create(WS_CHILD|WS_VISIBLE|WS_BORDER|WS_VSCROLL|WS_TABSTOP|LBS_NOTIFY|LBS_SORT,
                     CRect(r.left,r.top,r.right,r.CenterPoint().y),this,245);
        list_.SetFont(GetFont());
        brief_.SetRect(r.left+6,r.CenterPoint().y+4,r.right-6,r.bottom-4);
        picture_.Create("",WS_CHILD|SS_OWNERDRAW,
            CRect(brief_.TopLeft(),CSize(brief_.Height(),brief_.Height())),this,248);
        description_.Create("",WS_CHILD|WS_VISIBLE|SS_NOPREFIX,brief_,this,247);
        description_.SetFont(GetFont());
        CRect b; GetDlgItem(IDCANCEL)->GetWindowRect(b); ScreenToClient(b);
        b.OffsetRect(6-b.left,0);
        b.right=b.left+int(b.Width()*0.66);
        browse_.Create("&Browse...",WS_CHILD|WS_VISIBLE|WS_TABSTOP,b,this,246);
        browse_.SetFont(GetFont());
        const auto root=theApp.DataDirectory();
        std::set<fs::path> files;
        for (const auto& dir:{root,root/"SCENARIOS",root/"SCEN",root.parent_path()/"SCENARIOS"}) {
            std::error_code ec;
            for (fs::directory_iterator it(dir,ec),end;!ec && it!=end;it.increment(ec))
                if (it->is_regular_file(ec) && !_wcsicmp(it->path().extension().c_str(),L".scn"))
                    files.insert(it->path());
        }
        for (const auto& path:files) Add(path);
        if (!paths_.empty()) List()->SetCurSel(0);
        Select();
        if (!fixture_.empty()) {
            Add(fixture_);
            Select();
            PostMessage(WM_COMMAND,GetDlgItem(IDOK)->IsWindowEnabled()?IDOK:IDCANCEL);
        } else if (theApp.SmokeTest()) PostMessage(WM_COMMAND,IDCANCEL);
        return TRUE;
    }
    CListBox list_;
    BOOL OnCommand(WPARAM w,LPARAM l) override {
        if (LOWORD(w)==246 && HIWORD(w)==BN_CLICKED) {
            CFileDialog file(TRUE,"scn",nullptr,OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR,
                             "SimCity 2000 scenarios (*.scn)|*.scn||",this);
            if (file.DoModal()==IDOK) { Add(file.GetPathName().GetString()); Select(); }
            return TRUE;
        }
        if (LOWORD(w)==245 && HIWORD(w)==LBN_SELCHANGE) { Select(); return TRUE; }
        if (LOWORD(w)==245 && HIWORD(w)==LBN_DBLCLK) { OnOK(); return TRUE; }
        return CDialog::OnCommand(w,l);
    }
    void OnOK() override {
        if (GetDlgItem(IDOK)->IsWindowEnabled()) CDialog::OnOK();
    }
public:
    fs::path selected;
    explicit ScenarioPicker(fs::path fixture={}):CDialog(145),fixture_(std::move(fixture)) {}
};
}

bool CSimcityApp::CheckScenario()
{
    const auto* file=_wgetenv(L"SC2K_SCENARIO_FIXTURE");
    if (!file) return false;
    ScenarioPicker picker(file);
    if (picker.DoModal()!=IDOK || picker.selected!=fs::path(file)) return false;
    auto* city=static_cast<CSimcityDoc*>(cityTemplate_->OpenDocumentFile(CString(file),FALSE));
    if (!city || !city->Ready()) return false;
    const auto& phase=city->Session().Phase22State();
    if (!phase || !phase->terminal.scenarioActive) return false;
    const auto& g=phase->scenario.goals;
    const bool valid=phase->scenario.countdown==37 && g.minimumPopulation==12345 &&
        g.minimumAccountAmounts[2]==456 && g.minimumBalance==-100 && g.minimumLandValue==75 &&
        g.maximumStatistics[2]==91 && g.buildingIds[1]==215 && g.minimumBuildingCounts[1]==16;
    if (!valid || city->CanSaveCity()) return false;
    city->OnCloseDocument();
    const auto root=fs::path(file).parent_path();
    ScenarioPicker invalid(root/"Invalid.SCN");
    if (invalid.DoModal()!=IDCANCEL) return false;
    for (bool win:{false,true}) {
        const auto path=root/(win?"Victory.SCN":"Deadline.SCN");
        auto* game=static_cast<CSimcityDoc*>(cityTemplate_->OpenDocumentFile(CString(path.c_str()),FALSE));
        if (!game || game->CanSaveCity()) return false;
        game->UpdateDateTitle();
        if (game->GetTitle().Find("2 months left")<0) return false;
        game->OnCmdMsg(ID_SPEED_SWALLOW,CN_COMMAND,nullptr,nullptr);
        bool lastMonth=false;
        for (int i=0;i<55 && game->Session().Phase22State()->terminal.scenarioActive;++i) {
            game->Heartbeat();
            game->AdvanceSimulation();
            if (game->GetTitle().Find("1 month left")>=0) lastMonth=true;
        }
        if (game->Session().Phase22State()->terminal.scenarioActive || game->DemoEnded()==win ||
            demoNotices_[win?285:286]!=1 || game->CanSaveCity()!=win ||
            game->GetTitle().Find("month")>=0 || (!win && !lastMonth)) return false;
        if (win) {
            const auto saved=root/"Won.sc2";
            if (!game->OnSaveDocument(CString(saved.c_str()))) return false;
            auto result=sc2k::data::CityFile::Load(saved);
            if (!result || result.scenario.present || result.scenario.metadataChunks ||
                result.city.xbld!=game->City().xbld) return false;
        }
        game->OnCloseDocument();
    }
    auto* resumed=static_cast<CSimcityDoc*>(cityTemplate_->OpenDocumentFile(
        CString((root/"Won.sc2").c_str()),FALSE));
    if (!resumed || !resumed->CanSaveCity() || resumed->Session().Phase22State()->terminal.scenarioActive)
        return false;
    const auto steps=resumed->Session().Calendar().steps;
    resumed->Heartbeat();
    resumed->AdvanceSimulation();
    const bool continued=resumed->Session().Calendar().steps==steps+1;
    resumed->OnCloseDocument();
    return continued;
}

void CSimcityApp::OnScenario()
{
    ScenarioPicker dialog;
    if (dialog.DoModal()==IDOK)
        cityTemplate_->OpenDocumentFile(CString(dialog.selected.c_str()),!smokeTest_);
}
#endif

#endif // WIN32 && SIMCITY2K_WIN32_MFC
