#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include "SimcityDoc.h"
#include "SimcityApp.h"
#include "data/CitySave.h"
#include "CityFileDialog.h"

namespace {
namespace fs = std::filesystem;

bool SameFile(const fs::path& a, const fs::path& b)
{
    std::error_code ec;
    return !_wcsicmp(a.c_str(),b.c_str()) || fs::equivalent(a,b,ec);
}

bool ProtectedSource(const fs::path& path,const CString& scenario)
{
    return path.empty() || _wcsicmp(path.extension().c_str(),L".sc2") ||
           (!scenario.IsEmpty() && SameFile(path,fs::path(scenario.GetString()))) ||
           SameFile(path,theApp.DataDirectory()/"DEMOCITY.SC2");
}

class SaveGuard {
public:
    explicit SaveGuard(bool& saving) : flag_(saving) { flag_=true; }
    ~SaveGuard() { flag_=false; }
private:
    bool& flag_;
};
}

bool CSimcityDoc::CanSaveCity() const
{
    if (saving_ || (!EditingMap() && !CanRunCityCommands()) || theApp.RemovalInProgress()) return false;
    const auto& state=Session().State();
    const auto& phase=Session().Phase22State();
    return state.controls.mode!=2 && !state.events.active && !state.events.pending &&
           !(phase && phase->terminal.scenarioActive);
}

BOOL CSimcityDoc::CanCloseFrame(CFrameWnd* frame)
{
    // MFC uses numbered visible windows. Count the actual attached frames
    // so a hidden or not-yet-numbered second view also keeps the city open.
    POSITION pos=GetFirstViewPosition();
    while (pos) {
        auto* owner=GetNextView(pos)->GetParentFrame();
        if (owner && owner!=frame) return TRUE;
    }
    return SaveModified();
}

BOOL CSimcityDoc::DoFileSave()
{
    const auto& path=GetPathName();
    const fs::path current(path.GetString());
    return DoSave(ProtectedSource(current,scenarioSource_) ? nullptr : path.GetString());
}

// Use our writer even if MFC routes a standard File command. CDocument's
// default DoSave may remove the selected file when OnSaveDocument fails.
BOOL CSimcityDoc::DoSave(LPCTSTR path, BOOL replace)
{
    if (!CanSaveCity()) {
        if (!saving_) AfxMessageBox("This city cannot be saved right now.",MB_ICONEXCLAMATION);
        return FALSE;
    }
    SaveGuard guard(saving_);
    CString selected(path ? path : "");
    bool overwrite=!selected.IsEmpty() && !GetPathName().IsEmpty() &&
        SameFile(fs::path(selected.GetString()),fs::path(GetPathName().GetString()));
    if (selected.IsEmpty()) {
        CString suggestion=cityLabel_;
        for (int i=0;i<suggestion.GetLength();++i)
            if (_tcschr(_T("\\/:*?\"<>|"),suggestion[i])) suggestion.SetAt(i,'_');
        suggestion+=".sc2";
        const fs::path current(GetPathName().GetString());
        if (!ProtectedSource(current,scenarioSource_)) suggestion=GetPathName();
        if (!theApp.saveTestPath_.IsEmpty()) suggestion=theApp.saveTestPath_;
        CityFileDialog dialog(FALSE,suggestion,theApp.saveTestPath_.IsEmpty());
        if (dialog.DoModal()!=IDOK) return FALSE;
        selected=dialog.GetPathName();
    }
    const fs::path destination(selected.GetString());
    if (ProtectedSource(destination,scenarioSource_)) {
        AfxMessageBox("Choose a different .SC2 file. The bundled city and scenarios are protected.",MB_ICONEXCLAMATION);
        return FALSE;
    }
    auto* documents=GetDocTemplate();
    POSITION pos=documents->GetFirstDocPosition();
    while (pos) {
        const auto* other=documents->GetNextDoc(pos);
        if (other!=this && !other->GetPathName().IsEmpty() &&
            SameFile(destination,fs::path(other->GetPathName().GetString()))) {
            AfxMessageBox("That city is open in another document. Choose a different file.",MB_ICONEXCLAMATION);
            return FALSE;
        }
    }
    std::error_code ec;
    if (!overwrite && fs::exists(destination,ec)) {
        CString prompt;
        prompt.Format("Replace the existing city file?\n\n%s",selected.GetString());
        if (AfxMessageBox(prompt,MB_YESNO | MB_DEFBUTTON2 | MB_ICONQUESTION)!=IDYES) return FALSE;
        overwrite=true;
    }
    if (!WriteCity(selected,overwrite)) return FALSE;
    if (replace) {
        SetPathName(selected,FALSE);
        SetModifiedFlag(FALSE);
        UpdateDateTitle();
    }
    return TRUE;
}

BOOL CSimcityDoc::OnSaveDocument(LPCTSTR path)
{
    return path && *path && DoSave(path);
}

BOOL CSimcityDoc::WriteCity(LPCTSTR path, bool overwrite)
{
    using namespace sc2k::data;
    std::string error;
    const CitySaveTarget target{fs::path(path),overwrite ? CitySaveMode::Replace : CitySaveMode::CreateNew};
    if (SaveCity(Session(),target,error)==CitySaveResult::Saved) return TRUE;
    CString message;
    message.Format("Unable to save %s\n\n%s",path,error.c_str());
    AfxMessageBox(message,MB_ICONERROR);
    return FALSE;
}

#endif // WIN32 && SIMCITY2K_WIN32_MFC
