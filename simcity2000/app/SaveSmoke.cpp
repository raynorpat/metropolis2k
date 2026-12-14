#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include "SimcityApp.h"
#include "MainFrame.h"
#include "SimcityDoc.h"
#include "resource.h"
#include <cstdio>

namespace fs=std::filesystem;
#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr,"SaveLifecycle %d: %s\n",__LINE__,#condition); return false; } } while (0)

bool CSimcityApp::CheckCitySave(CSimcityDoc* city, bool reopen)
{
    std::fprintf(stderr,"SaveLifecycle: %s\n",reopen ? "restart" : "save");
    const auto* folder=_wgetenv(L"SC2K_SAVE_FIXTURE");
    CHECK(folder && *folder);
    const fs::path root(folder);
    const CString first((root/"First city.sc2").c_str()), second((root/"Second city.sc2").c_str());
    auto& frame=*static_cast<CMainFrame*>(m_pMainWnd);
    auto activate=[&](CSimcityDoc* doc) {
        auto pos=doc->GetFirstViewPosition();
        auto* child=static_cast<CMDIChildWnd*>(doc->GetNextView(pos)->GetParentFrame());
        frame.MDIActivate(child);
        return child;
    };
    if (reopen) {
        saveTestPath_=second;
        frame.SendMessage(WM_COMMAND,ID_CITY_LOAD);
        auto* doc=frame.ActiveCity();
        CHECK(doc && doc!=city && !doc->IsModified());
        CHECK(doc->GetPathName().CompareNoCase(second)==0);
        frame.SendMessage(WM_COMMAND,ID_CITY_LOAD);
        CHECK(frame.ActiveCity()==doc);
        CHECK(doc->Session().CurrentSpeed()==sc2k::sim::Speed::Pause);
        const auto tag=(*doc->City().xtxt)[30*128+47];
        CHECK(tag && !strcmp(reinterpret_cast<const char*>(doc->Session().State().labels[tag].data()),"Close save"));
        CHECK(doc->City().xbld[30*128+47]);
        frame.SendMessage(WM_COMMAND,ID_SPEED_SWALLOW);
        CHECK(doc->DoFileSave() && !doc->IsModified());
        const auto steps=doc->Session().Calendar().steps;
        doc->Heartbeat();
        doc->AdvanceSimulation();
        CHECK(doc->Session().Calendar().steps>steps && doc->IsModified());
        doc->OnCloseDocument();
        return true;
    }
    CHECK(fs::is_empty(root));
    auto* original=activate(city);
    const CString bundled=city->GetPathName();
    CHECK(frame.ActiveCity()==city && !city->IsModified());
    frame.SendMessage(WM_COMMAND,ID_SPEED_PAUSE);
    CHECK(city->CommitDrag(sc2k::sim::TransportDrag{sc2k::sim::TransportTool::Road,30,47,35,47}).status==
          sc2k::sim::EditStatus::Committed);
    CHECK(city->IsModified());
    frame.SendMessage(WM_COMMAND,ID_CITY_SAVE); // Cancel the real first-save dialog.
    CHECK(city->GetPathName()==bundled && city->IsModified() && fs::is_empty(root));
    saveTestPath_=first;
    frame.SendMessage(WM_COMMAND,ID_CITY_SAVE);
    CHECK(city->GetPathName().CompareNoCase(first)==0 && !city->IsModified());
    CHECK(city->SetLabel(30,47,0,"First save") && city->IsModified());
    saveTestPath_.Empty();
    frame.SendMessage(WM_COMMAND,ID_CITY_SAVE_AS);
    CHECK(city->GetPathName().CompareNoCase(first)==0 && city->IsModified());
    frame.SendMessage(WM_COMMAND,ID_CITY_SAVE);
    CHECK(!city->IsModified());

    saveTestPath_=second;
    frame.SendMessage(WM_COMMAND,ID_CITY_SAVE_AS);
    CHECK(city->GetPathName().CompareNoCase(second)==0 && !city->IsModified());
    const auto tag=(*city->City().xtxt)[30*128+47];
    CHECK(city->SetLabel(30,47,tag,"Pending"));
    saveTestPath_=first;
    saveAnswer_=IDNO;
    frame.SendMessage(WM_COMMAND,ID_CITY_SAVE_AS);
    CHECK(saveQuestions_==1 && city->IsModified() && city->GetPathName().CompareNoCase(second)==0);
    expectedSaveError_="Choose a different";
    CHECK(!city->DoSave(bundled) && expectedSaveError_.IsEmpty());

    auto* other=static_cast<CSimcityDoc*>(cityTemplate_->OpenDocumentFile(first,FALSE));
    CHECK(other && other!=city && !other->IsModified());
    activate(city);
    expectedSaveError_="That city is open";
    CHECK(!city->DoSave(first) && expectedSaveError_.IsEmpty());
    CHECK(city->IsModified() && !other->IsModified());
    other->OnCloseDocument();

    std::fprintf(stderr,"SaveLifecycle: locked file\n");
    const auto locked=CreateFile(second,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    CHECK(locked!=INVALID_HANDLE_VALUE);
    expectedSaveError_="Unable to save";
    const auto saved=city->DoFileSave();
    CloseHandle(locked);
    CHECK(!saved && expectedSaveError_.IsEmpty() && city->IsModified());
    CHECK(city->GetPathName().CompareNoCase(second)==0);

    std::fprintf(stderr,"SaveLifecycle: duplicate frame\n");
    frame.SendMessage(WM_COMMAND,ID_WINDOW_NEW);
    auto* duplicate=frame.MDIGetActive();
    CHECK(duplicate && duplicate!=original && frame.ActiveCity()==city);
    saveAnswer_=IDCANCEL;
    const HWND duplicateWindow=duplicate->GetSafeHwnd();
    duplicate->SendMessage(WM_CLOSE);
    CHECK(!::IsWindow(duplicateWindow));
    frame.MDIActivate(original);
    CHECK(saveQuestions_==1 && frame.ActiveCity()==city && city->IsModified());
    original->SendMessage(WM_CLOSE);
    CHECK(saveQuestions_==2 && frame.ActiveCity()==city && city->IsModified());
    CHECK(city->SetLabel(30,47,tag,"Close save"));
    saveAnswer_=IDYES;
    original->SendMessage(WM_CLOSE);
    CHECK(saveQuestions_==3 && !frame.ActiveCity());

    std::fprintf(stderr,"SaveLifecycle: new city\n");
    auto* fresh=static_cast<CSimcityDoc*>(cityTemplate_->OpenDocumentFile(nullptr,FALSE));
    CHECK(fresh && fresh->GetPathName().IsEmpty() && fresh->IsModified());
    auto* child=activate(fresh);
    saveTestPath_.Empty();
    child->SendMessage(WM_CLOSE); // Yes followed by cancelled Save As.
    CHECK(saveQuestions_==4 && frame.ActiveCity()==fresh && fresh->IsModified());
    saveTestPath_=CString((root/"New city.sc2").c_str());
    frame.SendMessage(WM_COMMAND,ID_CITY_SAVE);
    CHECK(!fresh->IsModified() && fresh->GetPathName().CompareNoCase(saveTestPath_)==0);
    frame.SendMessage(WM_COMMAND,ID_AUTO_GOTO);
    CHECK(fresh->IsModified());
    saveAnswer_=IDNO;
    child->SendMessage(WM_CLOSE);
    CHECK(saveQuestions_==5 && !frame.ActiveCity());
    startingEditor_=true;
    auto* editor=static_cast<CSimcityDoc*>(cityTemplate_->OpenDocumentFile(nullptr,FALSE));
    startingEditor_=false;
    CHECK(editor && editor->EditingMap());
    activate(editor);
    CHECK(editor->MakeMap({12,0,0,false,false}));
    CHECK(editor->Paint(sc2k::sim::MapBrush::Forest,45,45));
    auto terrain=std::make_unique<sc2k::sim::CityModel>(editor->City());
    saveTestPath_=CString((root/"Terrain.sc2").c_str());
    CHECK(editor->DoFileSave() && !editor->IsModified());
    const CString terrainPath=editor->GetPathName();
    editor->OnCloseDocument();
    editor=static_cast<CSimcityDoc*>(cityTemplate_->OpenDocumentFile(terrainPath,FALSE));
    CHECK(editor && editor->EditingMap() && editor->City().altm==terrain->altm &&
          editor->City().xbld==terrain->xbld && editor->City().xter==terrain->xter);
    activate(editor);
    editor->OnCmdMsg(ID_SPEED_SWALLOW,CN_COMMAND,nullptr,nullptr);
    CHECK(!editor->EditingMap() && editor->IsModified() && editor->DoFileSave());
    editor->OnCloseDocument();
    auto* playable=static_cast<CSimcityDoc*>(cityTemplate_->OpenDocumentFile(terrainPath,FALSE));
    CHECK(playable && !playable->EditingMap() && playable->City().xbld==terrain->xbld);
    playable->OnCloseDocument();
    return true;
}

#endif // WIN32 && SIMCITY2K_WIN32_MFC
