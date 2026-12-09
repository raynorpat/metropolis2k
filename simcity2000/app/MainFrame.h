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
    BOOL OnCreateClient(LPCREATESTRUCT lpcs, CCreateContext* pContext) override;

    DECLARE_MESSAGE_MAP()
};
