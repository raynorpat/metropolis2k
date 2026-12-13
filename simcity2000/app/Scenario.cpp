#include "SimcityApp.h"
#include "DialogPlacement.h"
#include "SimcityDoc.h"
#include "data/CityFile.h"
#include <afxdlgs.h>
#include <set>

#ifndef SIMCITY2K_DEMO
namespace {
namespace fs=std::filesystem;
class ScenarioPicker final : public CDialog {
    std::vector<fs::path> paths_;
    fs::path fixture_;
    CButton browse_;
    CStatic description_;
    CListBox* List() { return static_cast<CListBox*>(GetDlgItem(245)); }
    void Select() {
        const int row=List()->GetCurSel();
        GetDlgItem(IDOK)->EnableWindow(FALSE);
        if (row==LB_ERR) {
            description_.SetWindowText("Browse for a SimCity 2000 scenario (*.SCN).");
            return;
        }
        selected=paths_.at(List()->GetItemData(row));
        const auto result=sc2k::data::CityFile::Load(selected);
        if (!result || !result.scenario.present) {
            description_.SetWindowText("This file does not contain a valid scenario.");
            return;
        }
        description_.SetWindowText(result.scenario.summary.empty()?result.city.name.c_str():
                                   result.scenario.summary.c_str());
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
        description_.Create("",WS_CHILD|WS_VISIBLE|SS_NOPREFIX,
            CRect(r.left+6,r.CenterPoint().y+4,r.right-6,r.bottom-4),this);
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
    return phase->scenario.countdown==37 && g.minimumPopulation==12345 &&
        g.minimumAccountAmounts[2]==456 && g.minimumBalance==-100 && g.minimumLandValue==75 &&
        g.maximumStatistics[2]==91 && g.buildingIds[1]==215 && g.minimumBuildingCounts[1]==16;
}

void CSimcityApp::OnScenario()
{
    ScenarioPicker dialog;
    if (dialog.DoModal()==IDOK)
        cityTemplate_->OpenDocumentFile(CString(dialog.selected.c_str()),!smokeTest_);
}
#endif
