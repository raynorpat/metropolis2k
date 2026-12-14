#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include "SimcityApp.h"
#include "CityFileDialog.h"
#include "MainFrame.h"
#include "ChildFrame.h"
#include "SimcityDoc.h"
#include "SimcityView.h"
#include "resource.h"
#include "platform/TimerWait.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <vector>

CSimcityApp theApp;

BEGIN_MESSAGE_MAP(CSimcityApp, CWinApp)
    ON_COMMAND_RANGE(ID_SOUND_EFFECTS, ID_MUSIC, &CSimcityApp::OnAudio)
    ON_UPDATE_COMMAND_UI_RANGE(ID_SOUND_EFFECTS, ID_MUSIC, &CSimcityApp::OnUpdateAudio)
    ON_COMMAND_RANGE(ID_CITY_NEW, ID_EDIT_MAP, &CSimcityApp::OnNewMap)
    ON_COMMAND(ID_LOAD_SCENARIO, &CSimcityApp::OnScenario)
    ON_UPDATE_COMMAND_UI(ID_LOAD_TILE_SET, &CSimcityApp::DisableUnavailable)
    ON_COMMAND(ID_CITY_LOAD, &CSimcityApp::OnLoadCity)
    ON_COMMAND_RANGE(ID_CITY_SAVE, ID_CITY_SAVE_AS, &CSimcityApp::OnCitySave)
    ON_UPDATE_COMMAND_UI_RANGE(ID_CITY_SAVE, ID_CITY_SAVE_AS, &CSimcityApp::OnUpdateCitySave)
END_MESSAGE_MAP()

BOOL CSimcityApp::PreTranslateMessage(MSG* message)
{
    // 00470CC8 handles mouse presses on child controls except CEdit.
    if (message->message==WM_LBUTTONDOWN && message->hwnd &&
        (::GetWindowLong(message->hwnd,GWL_STYLE)&WS_CHILD)) {
        auto* parent=CWnd::FromHandlePermanent(::GetParent(message->hwnd));
        TCHAR name[32]{};
        if (parent && parent->IsKindOf(RUNTIME_CLASS(CDialog)) &&
            !parent->IsKindOf(RUNTIME_CLASS(CCommonDialog)) &&
            ::GetClassName(message->hwnd,name,_countof(name)) && _tcsicmp(name,_T("Edit"))!=0)
            PlayEffect(505);
    }
    return CWinApp::PreTranslateMessage(message);
}

bool CSimcityApp::PlayEffect(int id)
{
    if (!sound_ || (smokeTest_ && !routingTest_) || !m_pMainWnd || (id!=520 && m_pMainWnd->IsIconic())) return false;
    return effects_.Play(id,::GetTickCount64());
}

void CSimcityApp::PumpEffects()
{
    if (m_pMainWnd->IsIconic()) effects_.Stop();
    else effects_.Pump(::GetTickCount64());
}

void CSimcityApp::CueMusic(sc2k::audio::MusicEvent event,int budgetId)
{
    if (!musicReady_ || !music_ || !musicActive_ || !m_pMainWnd || m_pMainWnd->IsIconic()) return;
    const int id=sequence_.Select(event,MusicPlaying(),budgetId);
    if (!id) return;
    if (routingTest_) smokeTrack_=id;
    else player_.Play(dataDirectory_,id,output_);
}

void CSimcityApp::SetMusicActive(bool active,bool city)
{
    musicActive_=active;
    if (!active) { smokeTrack_=0; player_.Stop(); }
    else if (city) CueMusic(sc2k::audio::MusicEvent::Resume);
}

void CSimcityApp::OnAudio(UINT id)
{
    auto& enabled=id==ID_MUSIC ? music_ : sound_;
    enabled=!enabled;
    if (id==ID_SOUND_EFFECTS && !sound_) effects_.Stop();
    if (id==ID_MUSIC) {
        if (music_) CueMusic(sc2k::audio::MusicEvent::Enable);
        else { smokeTrack_=0; player_.Stop(); }
    }
}

void CSimcityApp::OnUpdateAudio(CCmdUI* ui)
{
    ui->Enable(TRUE);
    ui->SetCheck(ui->m_nID==ID_MUSIC ? music_ : sound_);
}

int CSimcityApp::DoMessageBox(LPCTSTR prompt, UINT type, UINT promptId)
{
    // Includes messages raised by MFC itself, e.g. failed document/frame
    // creation. Self-checks must never leave CTest waiting for a modal UI.
    if (smokeTest_) {
#ifndef SIMCITY2K_DEMO
        if (!expectedSaveError_.IsEmpty() && CString(prompt).Find(expectedSaveError_)==0) {
            expectedSaveError_.Empty();
            return IDOK;
        }
        if (saveAnswer_ && ((type & MB_TYPEMASK)==MB_YESNOCANCEL || (type & MB_TYPEMASK)==MB_YESNO)) {
            ++saveQuestions_;
            return saveAnswer_;
        }
#endif
        CString notice;
        if (demoTest_) {
            for (UINT id : {81u,82u,83u})
                if (notice.LoadString(id) && notice==prompt) {
                    ++demoNotices_[id];
                    return IDOK;
                }
        }
#ifdef SIMCITY2K_DEMO
        if (routingTest_ && notice.LoadString(IDS_DEMO_SAVE) && notice == prompt) {
            std::puts("SC2K demo notice 83");
            return IDOK;
        }
#endif
        exitCode_ = 1;
        std::fprintf(stderr, "%s\n", prompt);
        std::fflush(stderr);
        return IDCANCEL;
    }
    return CWinApp::DoMessageBox(prompt, type, promptId);
}

void CSimcityApp::ReportFailure(const CString& message)
{
    if (exitCode_ != 0) return;
    exitCode_ = 1;
    AfxMessageBox(message, MB_OK | MB_ICONERROR);
    if (m_pMainWnd) m_pMainWnd->PostMessage(WM_CLOSE);
}

int CSimcityApp::ExitInstance()
{
    musicReady_=false;
    effects_.Stop();
    player_.Stop();
    const int result = CWinApp::ExitInstance();
    // The self-check exits from InitInstance, before a WM_QUIT supplies MFC's
    // normal result. A modal probe may leave a timer ID in the current wParam.
    return (smokeTest_ || exitCode_) ? exitCode_ : result;
}

BOOL CSimcityApp::OnIdle(LONG count)
{
    // Complete MFC command updates and temporary-object cleanup first.
    if (CWinApp::OnIdle(count)) return TRUE;
    if (RemovalInProgress()) return FALSE;
    auto* frame = DYNAMIC_DOWNCAST(CMainFrame, m_pMainWnd);
    auto* city = frame ? frame->ActiveCity() : nullptr;
    if (frame && (frame->HelpBusy() || !frame->IsWindowEnabled())) return FALSE;
    if (city && city->DemoEnded()) {
        city->OnCloseDocument();
        effects_.Stop();
        welcomePending_=true;
        return TRUE;
    }
    if (welcomePending_) {
        welcomePending_=false;
        return Welcome();
    }
    return city && city->AdvanceSimulation();
}

void CSimcityApp::WaitForRemovalAnimation(std::int32_t milliseconds)
{
    sc2k::platform::WaitForTimerMessages(removalBusy_,milliseconds,
        [this](MSG& message){return PreTranslateMessage(&message)!=FALSE;});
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
    newspapers.Load(sc2k::data::TextBank::Load(dataDirectory_ / "DATA_USA.IDX", dataDirectory_ / "DATA_USA.DAT"));
    text = sc2k::data::TextBank::Load(dataDirectory_ / "TEXT_USA.IDX", dataDirectory_ / "TEXT_USA.DAT");
    if (!text) return failed("TEXT_USA.IDX / TEXT_USA.DAT", text.error.Format());
    return true;
}

BOOL CSimcityApp::InitInstance()
{
    CString arguments(m_lpCmdLine);
    arguments.Trim();
    routingTest_ = arguments.CompareNoCase("--command-routing") == 0;
    const bool windowsTest=arguments.CompareNoCase("--window-lifecycle")==0;
    demoTest_=arguments.CompareNoCase("--demo-lifecycle")==0;
    const bool audit=arguments.CompareNoCase("--reachability")==0; // Desktop resource and command audit.
    smokeTest_ = audit || demoTest_ || windowsTest || routingTest_ || arguments.CompareNoCase("--smoke-test") == 0;
#ifndef SIMCITY2K_DEMO
    const bool scenarioTest=arguments.CompareNoCase("--scenario-test")==0;
    const bool reopen=arguments.CompareNoCase("--save-reopen")==0;
    const bool saveTest=reopen || arguments.CompareNoCase("--save-lifecycle")==0;
    smokeTest_=smokeTest_ || scenarioTest || saveTest;
#endif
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
    // Preserve the document type. Demo action 0042704F only displays notice 83.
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
    if (!smokeTest_) frame->ShowWindow(m_nCmdShow);
    if (!frame->LoadAccelTable(MAKEINTRESOURCE(IDR_ACCELERATOR))) {
        ReportFailure("The original accelerator table (resource 2) is missing.");
        frame->DestroyWindow();
        return FALSE;
    }
    if (routingTest_) effects_.Load(dataDirectory_,[](const char*,bool) { return true; });
    if (!smokeTest_) {
        effects_.Load(dataDirectory_);
        welcomePending_=true;
        if (arguments.CompareNoCase("--music=opl3")==0) output_=sc2k::audio::Output::Opl3;
        if (arguments.CompareNoCase("--music=winmm")==0) output_=sc2k::audio::Output::WinMM;
        musicReady_=true;
        CueMusic(sc2k::audio::MusicEvent::Resume);
        frame->UpdateWindow();
        return TRUE;
    }
    const CString demoPath((dataDirectory_ / "DEMOCITY.SC2").c_str());
    auto* document = cityTemplate_->OpenDocumentFile(demoPath, FALSE);
    if (!document) {
        if (!exitCode_) ReportFailure("Unable to create the demo city document/view.");
        frame->DestroyWindow();
        return FALSE;
    }
    auto* city=static_cast<CSimcityDoc*>(document);
#ifndef SIMCITY2K_DEMO
    if (saveTest) {
        if (!CheckCitySave(city,reopen)) exitCode_=2;
    } else if (scenarioTest) {
        if (!CheckScenario()) exitCode_=2;
    } else
#endif
    if (audit) {
        if (!CheckReachability(city)) exitCode_=2;
    }
    else if (demoTest_) {
        if (!CheckDemoLifecycle(city)) exitCode_=2;
    }
    else if (windowsTest) {
        if (!CheckWindows(city)) exitCode_=2;
    }
    else if (routingTest_) {
        if (!CheckCommandRouting(city)) exitCode_=2;
    }
    else CheckStartup(document);
    if (m_pMainWnd) m_pMainWnd->DestroyWindow();
    return FALSE; // ExitInstance returns the self-check's status.
}

bool CSimcityApp::CheckStartup(CDocument* document)
{
    auto fail = [this](const char* message) { ReportFailure(message); return false; };
    auto* city = DYNAMIC_DOWNCAST(CSimcityDoc, document);
    if (!city || !city->Ready() || city->GetDocTemplate() != cityTemplate_)
        return fail("Startup check: the demo city document is not ready.");
    POSITION position = city->GetFirstViewPosition();
    auto* view = position ? city->GetNextView(position) : nullptr;
    if (!view || !view->IsKindOf(RUNTIME_CLASS(CSimcityView)) || !::IsWindow(view->GetSafeHwnd()) ||
        !view->GetParentFrame()->IsKindOf(RUNTIME_CLASS(CMyMDIChildWnd)))
        return fail("Startup check: the MDI document/view was not created.");
    auto* menu = m_pMainWnd->GetMenu();
    if (!menu || menu->GetMenuItemCount() != 7 || !menu->GetSubMenu(4) ||
        menu->GetSubMenu(4)->GetMenuState(ID_CITY_MAP, MF_BYCOMMAND) == UINT(-1))
        return fail("Startup check: the original main/Windows menus are missing.");
    // Render the actual MFC-loaded document with the same runtime banks as
    // the interactive view. This works even without a visible desktop window.
    sc2k::render::Dib dib;
    if (!dib.Create(640, 480, palette)) return fail("Startup check: DIB creation failed.");
    sc2k::ui::MapNavigation navigation;
    navigation.Resize(640, 480);
    const auto rendered = sc2k::render::MapRenderer::Render(city->City(), dib, large,
        smallmed, navigation.Viewport(), special);
    if (!rendered) return fail(rendered.error.c_str());
    std::array<bool, 256> colors{};
    for (int y = 0; y < dib.Height(); ++y)
        for (int x = 0; x < dib.Width(); ++x) colors[dib.Pixels()[y * dib.Stride() + x]] = true;
    const auto count = std::count(colors.begin(), colors.end(), true);
    if (rendered.tilesVisited != sc2k::sim::kTileCount || rendered.spritesDrawn == 0 || count < 16)
        return fail("Startup check: the rendered demo frame is empty or uniform.");
    if (!CheckLiveClock(city)) return false;
    std::printf("SC2K startup/render OK: %zu tiles, %zu sprites, %lld colors\n",
        rendered.tilesVisited, rendered.spritesDrawn, static_cast<long long>(count));
    std::fflush(stdout);
    return true;
}

void CSimcityApp::OnUpdateCitySave(CCmdUI* command)
{
    auto* frame = DYNAMIC_DOWNCAST(CMainFrame, m_pMainWnd);
    auto* city = frame ? frame->ActiveCity() : nullptr;
#ifdef SIMCITY2K_DEMO
    command->Enable(city!=nullptr);
#else
    command->Enable(city && city->CanSaveCity());
#endif
}

void CSimcityApp::OnCitySave(UINT id)
{
    auto* frame = DYNAMIC_DOWNCAST(CMainFrame, m_pMainWnd);
    auto* city = frame ? frame->ActiveCity() : nullptr;
    if (!city) return;
#ifdef SIMCITY2K_DEMO
    // Original 00427150 and 004271E7 only present the demo restriction.
    AfxMessageBox(IDS_DEMO_SAVE);
#else
    if (!city->CanSaveCity()) return;
    if (id==ID_CITY_SAVE) city->DoFileSave();
    else city->DoSave(nullptr);
#endif
}

void CSimcityApp::OnLoadCity()
{
    CString selection;
#ifndef SIMCITY2K_DEMO
    if (smokeTest_) selection=saveTestPath_;
#endif
    CityFileDialog dialog(TRUE,selection,selection.IsEmpty());
    if (dialog.DoModal()!=IDOK) return;
    if (dialog.GetFileExt().CompareNoCase("scn")==0) {
#ifdef SIMCITY2K_DEMO
        OnScenario();
#else
        OpenDocumentFile(dialog.GetPathName());
#endif
        return;
    }
    OpenDocumentFile(dialog.GetPathName());
}

#endif // WIN32 && SIMCITY2K_WIN32_MFC
