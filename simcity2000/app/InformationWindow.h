#pragma once

#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include <afxwin.h>
#include <afxcmn.h>
#include "resource.h"
#include "render/DataMap.h"

class CSimcityDoc;

// One modeless dialog per command and document, shared across all editing views.
class CInformationWindow final : public CDialog {
public:
    // 00407587 maps the menu commands to palette slots 22..26.
    static constexpr UINT Commands[]={ID_CITY_MAP,ID_POPULATION,ID_NEIGHBORS,ID_GRAPHS,ID_INDUSTRY};
    CInformationWindow(CSimcityDoc& city,UINT command):city_(city),command_(command) {}
    ~CInformationWindow() override;
    bool Open();
    CString Readout() const;
    bool shown=false;
private:
    CSimcityDoc& city_;
    const UINT command_;
    CRect chart_;
    CTabCtrl tabs_;
    CImageList icons_;
    CBitmap artwork_;
    int mapMode_=0;
    sc2k::render::DataLayer layer_=sc2k::render::DataLayer::Off;
    BOOL OnInitDialog() override;
    void OnOK() override { OnCancel(); }
    void OnCancel() override;
    BOOL OnCommand(WPARAM,LPARAM) override;
    afx_msg void OnClose() { OnCancel(); }
    afx_msg void OnPaint();
    afx_msg void OnTab(NMHDR*,LRESULT*);
    afx_msg void OnLButtonDown(UINT,CPoint);
    afx_msg BOOL OnEraseBkgnd(CDC*) { return TRUE; }
    DECLARE_MESSAGE_MAP()
    void FillLayers();
    void ApplyLayer();
    afx_msg void OnDrawItem(int,LPDRAWITEMSTRUCT);
    void DrawGraphs(CDC&);
    void DrawPopulation(CDC&);
    void DrawIndustry(CDC&);
    void DrawNeighbors(CDC&);
};

#endif // WIN32 && SIMCITY2K_WIN32_MFC
