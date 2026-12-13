#pragma once

#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include <afxwin.h>
#include "sim/NewCity.h"

class CSimcityDoc;
class CMapEditor : public CDialog {
public:
    bool Open(CWnd& parent,CSimcityDoc& city);
    sc2k::sim::MapBrush Brush() const { return brush_; }
private:
    BOOL OnInitDialog() override;
    void OnOK() override {}
    void OnCancel() override {}
    afx_msg void Command(UINT id);
    afx_msg void OnHScroll(UINT code,UINT position,CScrollBar* bar);
    DECLARE_MESSAGE_MAP()
    void SetAmount(int index,int amount);
    CSimcityDoc* city_=nullptr;
    sc2k::sim::MapBrush brush_=sc2k::sim::MapBrush::Raise;
};

#endif // WIN32 && SIMCITY2K_WIN32_MFC
