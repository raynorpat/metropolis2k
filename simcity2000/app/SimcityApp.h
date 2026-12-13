#pragma once

#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include <afxwin.h>
#include "audio/Music.h"
#include "audio/SoundEffects.h"
#include "data/Palette.h"
#include "data/SpriteBank.h"
#include "data/TextBank.h"
#include "ui/Newspaper.h"
#include <filesystem>

class CSimcityDoc;

// Immutable runtime banks are shared by the documents and their views.
class CSimcityApp : public CWinApp
{
public:
    CSimcityApp() = default;
    ~CSimcityApp() override = default;

    BOOL InitInstance() override;
    BOOL OnIdle(LONG count) override;
    BOOL PreTranslateMessage(MSG* message) override;
    int ExitInstance() override;
    int DoMessageBox(LPCTSTR prompt, UINT type, UINT promptId) override;
    sc2k::data::PaletteResult palette;
    sc2k::data::SpriteBankResult large, smallmed, special;
    sc2k::data::TextBankResult text;
    sc2k::ui::NewspaperBank newspapers;
    const std::filesystem::path& DataDirectory() const { return dataDirectory_; }
    void CueMusic(sc2k::audio::MusicEvent event,int budgetId=0);
    bool MusicPlaying() const { return routingTest_ ? smokeTrack_!=0 : player_.Playing(); }
    void SetMusicActive(bool active,bool city);
    bool PlayEffect(int id);
    void EndTerrainSound() { effects_.EndTerrain(); }
    void PumpEffects();
    void ShowCityResult(unsigned image,unsigned message);
    bool SmokeTest() const { return smokeTest_; }
    bool StartingEditor() const { return startingEditor_; }
    unsigned smokePapers=0;
    bool CancelAnnualBudgetForSmoke();
    void ReportFailure(const CString& message);
    void WaitForRemovalAnimation(std::int32_t milliseconds);
    bool RemovalInProgress() const{return removalBusy_!=0;}

private:
    bool LoadAssets();
#ifndef SIMCITY2K_DEMO
    bool CheckScenario();
    bool CheckCitySave(CSimcityDoc* city, bool reopen);
    int saveAnswer_=0;
    unsigned saveQuestions_=0;
    CString saveTestPath_, expectedSaveError_;
    friend class CSimcityDoc;
#endif
    bool CheckReachability(CSimcityDoc*);
    bool CheckDemoLifecycle(CSimcityDoc* city);
    bool Welcome(UINT choice=0);
    bool registrationShown_=false;
    bool demoTest_=false, welcomePending_=false, startingEditor_=false;
    unsigned demoNotices_[288]{};
    afx_msg void OnNewMap(UINT id);
    afx_msg void OnScenario();
    afx_msg void DisableUnavailable(CCmdUI* ui);
    bool CheckStartup(CDocument* document);
    bool CheckLiveClock(CSimcityDoc* city);
    bool CheckWindows(CSimcityDoc* city);
    bool CheckCommandRouting(CSimcityDoc* city);
    sc2k::audio::SoundEffects effects_;
    sc2k::audio::Music player_;
    sc2k::audio::MusicSequence sequence_;
    bool musicActive_=true, musicReady_=false;
    sc2k::audio::Output output_=sc2k::audio::Output::Automatic;
    bool music_=true, sound_=true;
    afx_msg void OnAudio(UINT);
    afx_msg void OnUpdateAudio(CCmdUI*);
    afx_msg void OnLoadCity();
    afx_msg void OnCitySave(UINT id);
    afx_msg void OnUpdateCitySave(CCmdUI* command);
    CMultiDocTemplate* cityTemplate_ = nullptr; // owned by MFC's document manager
    std::filesystem::path dataDirectory_;
    int exitCode_ = 0;
    unsigned smokeBudgets_=0;
    int smokeTrack_=0;
    bool smokeTest_ = false;
    bool routingTest_ = false;
    std::uint32_t removalBusy_=0; // Native004B6B64, application-lifetime raw busy word.
    DECLARE_MESSAGE_MAP()
};

extern CSimcityApp theApp;

#endif // WIN32 && SIMCITY2K_WIN32_MFC
