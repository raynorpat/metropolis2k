#pragma once

#include <afxwin.h>

// City view (Task 2: CSimcityView bases CView; the MDI child frame is a
// separate class). Rendering is added in Task 8 and wired up in Task 9.
class CSimcityView : public CView
{
    DECLARE_DYNCREATE(CSimcityView)

public:
    CSimcityView() = default;
    ~CSimcityView() override = default;

    void OnDraw(CDC* pDC) override;

protected:
    DECLARE_MESSAGE_MAP()
};
