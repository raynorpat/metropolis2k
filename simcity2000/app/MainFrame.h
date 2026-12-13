#pragma once

#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include <afxwin.h>
#include <afxext.h>
#include "ui/StatusSnapshot.h"

class CSimcityDoc;

class CCityStatusBar : public CStatusBar
{
public:
    bool Initialize(CWnd* frame);
    void Present(const sc2k::ui::StatusSnapshot& snapshot);
    void DrawItem(LPDRAWITEMSTRUCT item) override;
private:
    sc2k::ui::StatusSnapshot current_;
};

// MDI frame (Task 2: CMainFrame bases CMDIFrameWnd).
class CMainFrame : public CMDIFrameWnd
{
    DECLARE_DYNAMIC(CMainFrame)

public:
    CMainFrame() = default;
    ~CMainFrame() override = default;
    CSimcityDoc* ActiveCity();
    void RefreshStatus();
    void ObserveDebugKey(UINT key);
    unsigned helpVisits=0;
    bool HelpBusy() const { return helpBusy_; }

protected:
    afx_msg int OnCreate(LPCREATESTRUCT create);
    afx_msg void OnDestroy();
    afx_msg void OnActivateApp(BOOL active,DWORD thread);
    afx_msg void OnSize(UINT type,int cx,int cy);
    afx_msg void OnTimer(UINT_PTR timer);
    afx_msg void OnInitMenuPopup(CMenu*,UINT,BOOL);
    afx_msg void OnUpdateEmptyOption(CCmdUI* command);
    afx_msg void OnUpdateSpeed(CCmdUI* command);
    HMENU GetWindowMenuPopup(HMENU menuBar) override;
    afx_msg void OnHelpRoute(UINT id);
    afx_msg void OnInformation(UINT);
    afx_msg void OnUpdateInformation(CCmdUI* command);

    DECLARE_MESSAGE_MAP()
private:
    bool minimized_=false;
    CCityStatusBar status_;
    CDialogBar gotoBar_;
    CSimcityDoc* gotoCity_=nullptr;
    int gotoX_=-1,gotoY_=-1;
    void CenterIncident();
    afx_msg void OnGotoIncident();
    unsigned debugPrefix_=0;
    bool helpBusy_=false;
    bool motionTimer_=false;
};

#endif // WIN32 && SIMCITY2K_WIN32_MFC
