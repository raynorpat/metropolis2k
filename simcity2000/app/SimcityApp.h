#pragma once

#include <afxwin.h>
#include "data/Palette.h"
#include "data/SpriteBank.h"
#include "data/TextBank.h"
#include <filesystem>

// Immutable runtime banks are shared by the documents and their views.
class CSimcityApp : public CWinApp
{
public:
    CSimcityApp() = default;
    ~CSimcityApp() override = default;

    BOOL InitInstance() override;
    int ExitInstance() override;
    sc2k::data::PaletteResult palette;
    sc2k::data::SpriteBankResult large, smallmed, special;
    sc2k::data::TextBankResult text;
    void ReportFailure(const CString& message);

private:
    bool LoadAssets();
    afx_msg void OnLoadCity();
    CMultiDocTemplate* cityTemplate_ = nullptr; // owned by MFC's document manager
    std::filesystem::path dataDirectory_;
    int exitCode_ = 0;
    DECLARE_MESSAGE_MAP()
};

extern CSimcityApp theApp;
