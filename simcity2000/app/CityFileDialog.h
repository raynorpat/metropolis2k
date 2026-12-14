#pragma once

#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include "SimcityApp.h"
#include <afxdlgs.h>
#include <dlgs.h>

class CityFileDialog final : public CFileDialog {
public:
    CityFileDialog(BOOL open, const CString& suggestion, bool cancel)
        : CFileDialog(open,"sc2",suggestion,OFN_HIDEREADONLY | OFN_NOCHANGEDIR |
                      (open ? OFN_FILEMUSTEXIST : OFN_PATHMUSTEXIST | OFN_NOREADONLYRETURN),
                      "SimCity 2000 Cities (*.sc2)|*.sc2||",nullptr,0,!theApp.SmokeTest()),
          suggestion_(suggestion), cancel_(cancel)
    {
        m_ofn.lpstrTitle=open ? "Load City" : "Save City As";
    }

    void OnInitDone() override
    {
        CFileDialog::OnInitDone();
        if (!theApp.SmokeTest()) return;
        if (cancel_) GetParent()->PostMessage(WM_COMMAND,IDCANCEL);
        else SetTimer(1,250,nullptr);
    }
    LRESULT WindowProc(UINT message, WPARAM w, LPARAM l) override
    {
        if (message==WM_TIMER && w==1 && theApp.SmokeTest()) {
            KillTimer(1);
            // Let the shell finish changing folders before choosing the test file.
            SetControlText(edt1,suggestion_);
            if (auto* ok=GetParent()->GetDlgItem(IDOK)) ok->PostMessage(BM_CLICK);
            else GetParent()->PostMessage(WM_COMMAND,IDCANCEL);
            return 0;
        }
        return CFileDialog::WindowProc(message,w,l);
    }
private:
    CString suggestion_;
    bool cancel_;
};

#endif // WIN32 && SIMCITY2K_WIN32_MFC
