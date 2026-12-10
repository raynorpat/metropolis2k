#pragma once

#include <afxwin.h>
#include "data/Palette.h"
#include "data/SpriteBank.h"
#include "data/TextBank.h"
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
    int ExitInstance() override;
    int DoMessageBox(LPCTSTR prompt, UINT type, UINT promptId) override;
    sc2k::data::PaletteResult palette;
    sc2k::data::SpriteBankResult large, smallmed, special;
    sc2k::data::TextBankResult text;
    void ReportFailure(const CString& message);

private:
    bool LoadAssets();
    bool CheckStartup(CDocument* document);
    bool CheckLiveClock(CSimcityDoc* city);
    afx_msg void OnLoadCity();
    CMultiDocTemplate* cityTemplate_ = nullptr; // owned by MFC's document manager
    std::filesystem::path dataDirectory_;
    int exitCode_ = 0;
    bool smokeTest_ = false;
    DECLARE_MESSAGE_MAP()
};

extern CSimcityApp theApp;
