#pragma once

#include <afxwin.h>

// Application object. Task 2 confirmed the original is a CWinApp-derived MDI
// application; document templates are wired in Task 9 once the original
// resources (IDs 3 and 0x4D) are available from Task 4.
class CSimcityApp : public CWinApp
{
public:
    CSimcityApp() = default;
    ~CSimcityApp() override = default;

    BOOL InitInstance() override;
};

extern CSimcityApp theApp;
