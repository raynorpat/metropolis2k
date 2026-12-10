#include "SimcityApp.h"
#include <afxdlgs.h>
#include "MainFrame.h"
#include "ChildFrame.h"
#include "SimcityDoc.h"
#include "SimcityView.h"
#include "resource.h"
#include <vector>

CSimcityApp theApp;

BEGIN_MESSAGE_MAP(CSimcityApp, CWinApp)
    ON_COMMAND(ID_CITY_LOAD, &CSimcityApp::OnLoadCity)
END_MESSAGE_MAP()

void CSimcityApp::ReportFailure(const CString& message)
{
    if (exitCode_ != 0) return;
    exitCode_ = 1;
    AfxMessageBox(message, MB_OK | MB_ICONERROR);
    if (m_pMainWnd) m_pMainWnd->PostMessage(WM_CLOSE);
}

int CSimcityApp::ExitInstance()
{
    const int result = CWinApp::ExitInstance();
    return exitCode_ ? exitCode_ : result;
}

bool CSimcityApp::LoadAssets()
{
    auto failed = [this](const char* name, const std::string& error) {
        const CString path((dataDirectory_ / name).c_str());
        CString message;
        message.Format("Unable to load %s\n\n%s", path.GetString(), error.c_str());
        ReportFailure(message);
        return false;
    };
    palette = sc2k::data::Palette::Load(dataDirectory_ / "PAL_MSTR.BMP");
    if (!palette) return failed("PAL_MSTR.BMP", palette.error.Format());
    large = sc2k::data::SpriteBank::Load(dataDirectory_ / "LARGE.DAT");
    if (!large) return failed("LARGE.DAT", large.error.Format());
    smallmed = sc2k::data::SpriteBank::Load(dataDirectory_ / "SMALLMED.DAT");
    if (!smallmed) return failed("SMALLMED.DAT", smallmed.error.Format());
    special = sc2k::data::SpriteBank::Load(dataDirectory_ / "SPECIAL.DAT");
    if (!special) return failed("SPECIAL.DAT", special.error.Format());
    text = sc2k::data::TextBank::Load(dataDirectory_ / "TEXT_USA.IDX", dataDirectory_ / "TEXT_USA.DAT");
    if (!text) return failed("TEXT_USA.IDX / TEXT_USA.DAT", text.error.Format());
    return true;
}

BOOL CSimcityApp::InitInstance()
{
    if (!CWinApp::InitInstance()) return FALSE;
    std::vector<wchar_t> path(32768);
    const DWORD length = ::GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (!length || length == path.size()) {
        ReportFailure("Unable to locate the executable's data_files directory.");
        return FALSE;
    }
    dataDirectory_ = std::filesystem::path(path.data()).parent_path() / "data_files";
    if (!LoadAssets()) return FALSE;
    if (!::FindResource(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDR_MAINFRAME), RT_MENU)) {
        ReportFailure("The original menus are missing. Rebuild with SC2K_DEMO_DIR set.");
        return FALSE;
    }
    if (HRSRC custom = ::FindResource(AfxGetInstanceHandle(), MAKEINTRESOURCE(190), MAKEINTRESOURCE(240))) {
        CString message;
        message.Format("SimCity 2000: preserved unsupported custom resource 240/190 (%lu bytes).\n",
                       ::SizeofResource(AfxGetInstanceHandle(), custom));
        ::OutputDebugString(message);
    }
    cityTemplate_ = new CMultiDocTemplate(IDR_MAINFRAME, RUNTIME_CLASS(CSimcityDoc),
        RUNTIME_CLASS(CMyMDIChildWnd), RUNTIME_CLASS(CSimcityView));
    AddDocTemplate(cityTemplate_);
    // Preserve the original scenario type; its editing/UI belongs to M2.
    AddDocTemplate(new CMultiDocTemplate(IDR_SCENARIO, RUNTIME_CLASS(CSimcityDoc),
        RUNTIME_CLASS(CMyMDIChildWnd), RUNTIME_CLASS(CSimcityView)));

    auto* frame = new CMainFrame;
    // LoadFrame establishes m_hMenuDefault for normal MDI menu updates.
    // Failed window creation deletes the heap frame through PostNcDestroy.
    if (!frame->LoadFrame(IDR_MAINFRAME)) {
        ReportFailure("Unable to create the main window.");
        return FALSE;
    }
    m_pMainWnd = frame;
    frame->SetTitle("SimCity 2000");
    // Loader errors use this frame as their modal owner. Show it before
    // opening a document so startup failures cannot hide behind an invisible
    // owner.
    frame->ShowWindow(m_nCmdShow);
    if (!frame->LoadAccelTable(MAKEINTRESOURCE(IDR_ACCELERATOR))) {
        ReportFailure("The original accelerator table (resource 2) is missing.");
        frame->DestroyWindow();
        return FALSE;
    }
    const CString demoPath((dataDirectory_ / "DEMOCITY.SC2").c_str());
    if (!cityTemplate_->OpenDocumentFile(demoPath)) {
        if (!exitCode_) ReportFailure("Unable to create the demo city document/view.");
        frame->DestroyWindow();
        return FALSE;
    }
    if (auto* child = frame->MDIGetActive()) frame->MDIMaximize(child);
    frame->UpdateWindow();
    return TRUE;
}

void CSimcityApp::OnLoadCity()
{
    CFileDialog dialog(TRUE, "sc2", nullptr, OFN_FILEMUSTEXIST | OFN_HIDEREADONLY,
                       "SimCity 2000 Cities (*.sc2)|*.sc2||");
    if (dialog.DoModal() == IDOK) cityTemplate_->OpenDocumentFile(dialog.GetPathName());
}
