#pragma once

#include <afxwin.h>

class CSimcityDoc;

// MDI frame (Task 2: CMainFrame bases CMDIFrameWnd).
class CMainFrame : public CMDIFrameWnd
{
    DECLARE_DYNAMIC(CMainFrame)

public:
    CMainFrame() = default;
    ~CMainFrame() override = default;
    CSimcityDoc* ActiveCity();

protected:
    afx_msg int OnCreate(LPCREATESTRUCT create);
    afx_msg void OnDestroy();
    afx_msg void OnTimer(UINT_PTR timer);
    afx_msg void OnUpdateSpeed(CCmdUI* command);
    HMENU GetWindowMenuPopup(HMENU menuBar) override;
    afx_msg void OnCityMap();
    afx_msg void OnUpdateCityMap(CCmdUI* command);

    DECLARE_MESSAGE_MAP()
};
