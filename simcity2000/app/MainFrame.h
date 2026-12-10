#pragma once

#include <afxwin.h>

// MDI frame (Task 2: CMainFrame bases CMDIFrameWnd).
class CMainFrame : public CMDIFrameWnd
{
    DECLARE_DYNAMIC(CMainFrame)

public:
    CMainFrame() = default;
    ~CMainFrame() override = default;

protected:
    HMENU GetWindowMenuPopup(HMENU menuBar) override;
    afx_msg void OnCityMap();
    afx_msg void OnUpdateCityMap(CCmdUI* command);

    DECLARE_MESSAGE_MAP()
};
