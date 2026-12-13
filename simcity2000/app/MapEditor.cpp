#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include "MapEditor.h"
#include "SimcityDoc.h"
#include "SimcityApp.h"
#include <algorithm>

BEGIN_MESSAGE_MAP(CMapEditor,CDialog)
    ON_CONTROL_RANGE(BN_CLICKED,64,73,&CMapEditor::Command)
    ON_CONTROL_RANGE(BN_CLICKED,793,794,&CMapEditor::Command)
    ON_WM_HSCROLL()
END_MESSAGE_MAP()

bool CMapEditor::Open(CWnd& parent,CSimcityDoc& city)
{
    city_=&city;
    if (!Create(4500,&parent)) return false;
    SetWindowPos(&wndTop,4,4,0,0,SWP_NOSIZE|SWP_NOACTIVATE|SWP_SHOWWINDOW);
    return true;
}

BOOL CMapEditor::OnInitDialog()
{
    CDialog::OnInitDialog();
    for (int id=64;id<=73;++id) {
        CString label;
        if (label.LoadString(id)) SetDlgItemText(id,label);
    }
    CheckRadioButton(64,73,64);
    const sc2k::sim::Landscape p;
    CheckDlgButton(791,p.coast);
    CheckDlgButton(792,p.river);
    SetAmount(0,p.hills);
    SetAmount(1,p.water);
    SetAmount(2,p.trees);
    return TRUE;
}

void CMapEditor::SetAmount(int index,int amount)
{
    static const char* names[]={"Hills","Water","Trees"};
    auto* bar=GetDlgItem(820+index);
    bar->SetScrollRange(SB_CTL,0,47,FALSE);
    bar->SetScrollPos(SB_CTL,amount);
    CString label;
    label.Format("%s %d%%",names[index],amount*100/47);
    SetDlgItemText(810+index,label);
}

void CMapEditor::OnHScroll(UINT code,UINT position,CScrollBar* bar)
{
    if (!bar) return;
    int value=bar->GetScrollPos();
    switch (code) {
    case SB_LINELEFT: --value; break;
    case SB_LINERIGHT: ++value; break;
    case SB_PAGELEFT: value-=5; break;
    case SB_PAGERIGHT: value+=5; break;
    case SB_THUMBTRACK: case SB_THUMBPOSITION: value=position; break;
    default: return;
    }
    SetAmount(bar->GetDlgCtrlID()-820,std::clamp(value,0,47));
}

void CMapEditor::Command(UINT id)
{
    using sc2k::sim::MapBrush;
    if (!city_->EditingMap()) return;
    if (id==794) {
        city_->FinishMap();
    } else if (id==793) {
        if (!theApp.SmokeTest() && AfxMessageBox("Replace the current terrain with a new map?",
                MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES) return;
        auto amount=[this](int i){return GetDlgItem(820+i)->GetScrollPos(SB_CTL);};
        if (!city_->MakeMap({amount(0),amount(1),amount(2),IsDlgButtonChecked(791)!=0,
                             IsDlgButtonChecked(792)!=0}))
            AfxMessageBox("Could not generate terrain.");
    } else if (id==68 || id==69) {
        city_->Paint(id==68?MapBrush::SeaUp:MapBrush::SeaDown,0,0);
    } else {
        brush_=static_cast<MapBrush>(id-64);
        CheckRadioButton(64,73,id);
    }
    GetParent()->SetFocus();
}

#endif // WIN32 && SIMCITY2K_WIN32_MFC
