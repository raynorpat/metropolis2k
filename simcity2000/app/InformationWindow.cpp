#include "InformationWindow.h"
#include "MainFrame.h"
#include "SimcityView.h"
#include "SimcityApp.h"
#include "sim/Budget.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <vector>

using sc2k::render::DataLayer;
namespace {
constexpr UINT templates[]={246,128,157,152,160};
constexpr COLORREF ink=RGB(33,39,48), paper=RGB(255,255,245), blue=RGB(28,82,154);
int Index(UINT id)
{
    for (int i=0;i<5;++i) if (CInformationWindow::Commands[i]==id) return i;
    return -1;
}
void Text(CDC& dc,CRect r,const CString& label,UINT align=DT_LEFT)
{
    dc.DrawText(label,r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS|align);
}
CString Number(long long value)
{
    CString label;
    label.Format("%lld",value);
    return label;
}
CSimcityView* ActiveView(CSimcityDoc& doc)
{
    auto* frame=static_cast<CMainFrame*>(AfxGetMainWnd());
    auto* child=frame ? frame->MDIGetActive() : nullptr;
    if (!child || child->GetActiveDocument()!=&doc) return nullptr;
    return static_cast<CSimcityView*>(child->GetActiveView());
}
}

HWND CSimcityDoc::InformationWindow(UINT command) const
{
    const auto i=Index(command);
    if (i<0 || !information_[i] || !information_[i]->shown) return nullptr;
    return information_[i]->GetSafeHwnd();
}

void CSimcityDoc::ToggleInformation(UINT command)
{
    const auto i=Index(command);
    if (!Ready() || i<0) return;
    auto& window=information_[i];
    if (!window) {
        window=std::make_unique<CInformationWindow>(*this,command);
        if (!window->Open()) {
            window.reset();
            theApp.ReportFailure("Unable to create the information window.");
            return;
        }
    }
    window->shown=!window->shown;
    window->ShowWindow(window->shown ? SW_SHOW : SW_HIDE);
    if (window->shown) {
        window->Invalidate(FALSE);
        window->SetActiveWindow();
    } else if (auto* view=ActiveView(*this)) view->SetFocus();
    UpdateAllViews(nullptr,ToolsChanged);
}

void CSimcityDoc::ActivateInformation(bool active)
{
    for (auto& w:information_)
        if (w && w->shown && w->GetSafeHwnd()) w->ShowWindow(active ? SW_SHOWNOACTIVATE : SW_HIDE);
}

void CSimcityDoc::RefreshInformation()
{
    for (auto& w:information_) if (w && w->shown) w->Invalidate(FALSE);
}

BEGIN_MESSAGE_MAP(CInformationWindow,CDialog)
    ON_WM_CLOSE()
    ON_WM_PAINT()
    ON_WM_ERASEBKGND()
    ON_WM_LBUTTONDOWN()
    ON_WM_DRAWITEM()
    ON_NOTIFY(TCN_SELCHANGE,448,&CInformationWindow::OnTab)
END_MESSAGE_MAP()

CInformationWindow::~CInformationWindow()
{
    if (GetSafeHwnd()) DestroyWindow();
}

bool CInformationWindow::Open()
{
    const int i=Index(command_);
    if (i<0 || !Create(templates[i],AfxGetMainWnd())) return false;
    auto* frame=AfxGetMainWnd();
    CRect r;
    frame->GetWindowRect(r);
    // Keep hidden startup checks off the desktop.
    CRect bounds;
    GetWindowRect(bounds);
    MONITORINFO info{sizeof(info)};
    ::GetMonitorInfo(::MonitorFromWindow(frame->m_hWnd,MONITOR_DEFAULTTONEAREST),&info);
    const auto& work=info.rcWork;
    const int x=frame->IsWindowVisible() ?
        (std::max)(work.left,(std::min)(r.left+110+i*28,work.right-bounds.Width())) :
        ::GetSystemMetrics(SM_XVIRTUALSCREEN)-bounds.Width()-1;
    const int y=(std::max)(work.top,(std::min)(r.top+70+i*24,work.bottom-bounds.Height()));
    SetWindowPos(nullptr,x,y,0,0,SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOZORDER);
    return true;
}

BOOL CInformationWindow::OnInitDialog()
{
    CDialog::OnInitDialog();
    ModifyStyle(0,WS_CLIPCHILDREN);
    const auto area=[&](int id) {
        auto* control=GetDlgItem(id);
        CRect r;
        control->GetWindowRect(r);
        ScreenToClient(r);
        control->ShowWindow(SW_HIDE);
        return r;
    };
    if (command_==ID_POPULATION) {
        chart_=area(289);
        CheckRadioButton(252,254,252);
    } else if (command_==ID_INDUSTRY) {
        chart_=area(295);
        area(294);
        CheckRadioButton(291,293,291);
    } else if (command_==ID_GRAPHS) {
        chart_=area(283);
        area(284);
        CheckRadioButton(280,282,280);
        CheckDlgButton(264,BST_CHECKED);
    } else if (command_==ID_CITY_MAP) {
        auto* map=GetDlgItem(445);
        auto* list=GetDlgItem(449);
        auto* check=GetDlgItem(457);
        tabs_.SubclassDlgItem(448,this);
        tabs_.ModifyStyle(0,TCS_MULTILINE|WS_CLIPSIBLINGS);
        int index=0;
        for (auto name:{"City","People","Services","Environment"}) tabs_.InsertItem(index++,name);
        tabs_.SetCurSel(0);
        // Use the actual tab header metrics, including wrapped rows at high DPI.
        CRect client,outer,box,checkBox,units(0,0,4,4);
        GetClientRect(client);
        GetWindowRect(outer);
        list->GetWindowRect(box);
        check->GetWindowRect(checkBox);
        MapDialogRect(units);
        const int gap=units.Width(),width=client.Width()-2*gap;
        tabs_.SetWindowPos(&wndBottom,gap,gap,width,client.Height(),SWP_NOACTIVATE);
        CRect page;
        tabs_.GetClientRect(page);
        tabs_.AdjustRect(FALSE,page);
        const int side=page.Width()-2*gap;
        const int top=gap+page.top+gap;
        const int listTop=top+side+gap;
        const int listHeight=std::max<int>(box.Height(),4*list->SendMessage(LB_GETITEMHEIGHT)+4);
        map->ModifyStyle(SS_TYPEMASK,SS_OWNERDRAW|WS_CLIPSIBLINGS);
        map->SetWindowPos(&wndTop,(client.Width()-side)/2,top,side,side,SWP_NOACTIVATE);
        list->ModifyStyle(0,WS_CLIPSIBLINGS|LBS_NOINTEGRALHEIGHT);
        list->SetWindowPos(&wndTop,(client.Width()-box.Width())/2,listTop,box.Width(),listHeight,SWP_NOACTIVATE);
        const int bottom=listTop+listHeight+2*gap;
        tabs_.MoveWindow(gap,gap,width,bottom-gap);
        check->MoveWindow(2*gap,bottom+gap,width-gap,checkBox.Height());
        SetWindowPos(nullptr,0,0,outer.Width(),outer.Height()-client.Height()+bottom+2*gap+checkBox.Height(),
                     SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
        FillLayers();
    } else {
        // Template 157 supplies the caption. Size the client for all four cities.
        CRect r(0,0,252,122),outer,client;
        MapDialogRect(r);
        GetWindowRect(outer);
        GetClientRect(client);
        SetWindowPos(nullptr,0,0,r.Width()+outer.Width()-client.Width(),
            r.Height()+outer.Height()-client.Height(),SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
    }
    return TRUE;
}

void CInformationWindow::OnCancel()
{
    if (shown) city_.ToggleInformation(command_);
}

BOOL CInformationWindow::OnCommand(WPARAM w,LPARAM l)
{
    const auto id=LOWORD(w);
    if (id==449 && HIWORD(w)==LBN_SELCHANGE) {
        auto* list=GetDlgItem(449);
        layer_=DataLayer(list->SendMessage(LB_GETITEMDATA,list->SendMessage(LB_GETCURSEL)));
        if (IsDlgButtonChecked(457)) ApplyLayer();
    } else if (id==457 && HIWORD(w)==BN_CLICKED) ApplyLayer();
    else if (HIWORD(w)==BN_CLICKED && id>=252 && id<=254) CheckRadioButton(252,254,id);
    else if (HIWORD(w)==BN_CLICKED && id>=291 && id<=293) CheckRadioButton(291,293,id);
    else if (HIWORD(w)==BN_CLICKED && id>=280 && id<=282) CheckRadioButton(280,282,id);
    else if (HIWORD(w)!=BN_CLICKED || id<264 || id>279) return CDialog::OnCommand(w,l);
    Invalidate(FALSE);
    return TRUE;
}

void CInformationWindow::OnPaint()
{
    CPaintDC target(this);
    if (!city_.Ready()) return;
    CRect r;
    GetClientRect(r);
    CDC dc;
    CBitmap buffer;
    if (!dc.CreateCompatibleDC(&target) || !buffer.CreateCompatibleBitmap(&target,r.Width(),r.Height())) return;
    auto* oldBitmap=dc.SelectObject(&buffer);
    auto* oldFont=dc.SelectObject(GetFont());
    dc.SetBkMode(TRANSPARENT);
    dc.SetTextColor(ink);
    dc.FillSolidRect(r,::GetSysColor(COLOR_BTNFACE));
    switch (command_) {
    case ID_POPULATION: DrawPopulation(dc); break;
    case ID_INDUSTRY: DrawIndustry(dc); break;
    case ID_NEIGHBORS: DrawNeighbors(dc); break;
    case ID_GRAPHS: DrawGraphs(dc); break;
    case ID_CITY_MAP: GetDlgItem(445)->Invalidate(FALSE); break;
    }
    target.BitBlt(0,0,r.Width(),r.Height(),&dc,0,0,SRCCOPY);
    dc.SelectObject(oldFont);
    dc.SelectObject(oldBitmap);
}

void CInformationWindow::DrawPopulation(CDC& dc)
{
    const auto& state=city_.Session().State();
    const int mode=GetCheckedRadioButton(252,254);
    const auto& groups=state.demographics.cohorts;
    const auto value=[&](int i) {
        const auto& group=groups[i];
        if (mode==252 || !group.population) return group.population;
        return (mode==253 ? group.supportTotalB : group.supportTotalA)/group.population;
    };
    unsigned peak=1;
    for (int i=0;i<20;++i) peak=(std::max)(peak,unsigned(value(i)));
    dc.FillSolidRect(chart_,paper);
    for (int i=0;i<20;++i) {
        const int h=int(std::uint64_t(value(i))*(chart_.Height()-2)/peak);
        const int x=chart_.left+i*chart_.Width()/20;
        const int right=chart_.left+(i+1)*chart_.Width()/20;
        dc.FillSolidRect(x+1,chart_.bottom-h,right-x-1,h,i>=4 && i<=10 ? blue : RGB(75,144,110));
    }
    CRect client;
    GetClientRect(client);
    Text(dc,{0,0,client.right,chart_.top},Readout(),DT_CENTER);
    Text(dc,{0,chart_.top-8,chart_.left-2,chart_.top+12},Number(peak),DT_RIGHT);
    Text(dc,{chart_.left,chart_.bottom,chart_.right,chart_.bottom+20},"0               Resident age               100",DT_CENTER);
}

void CInformationWindow::DrawIndustry(CDC& dc)
{
    const auto& industries=city_.Session().State().industries;
    const int mode=GetCheckedRadioButton(291,293);
    std::int64_t total=0,peak=1;
    for (auto& i:industries) {
        total+=i.quantity;
        peak=(std::max)(peak,std::int64_t(std::abs(int(i.smoothedDemand))));
    }
    dc.FillSolidRect(chart_,paper);
    for (int i=0;i<11;++i) {
        const int top=chart_.top+i*chart_.Height()/11;
        const int bottom=chart_.top+(i+1)*chart_.Height()/11;
        const auto& data=industries[i];
        const auto value=mode==291 ? (total ? 100LL*data.quantity/total : 0LL) :
                         mode==292 ? int(data.taxRatePercent) : int(data.smoothedDemand);
        const int origin=mode==293 ? chart_.CenterPoint().x : chart_.left;
        const int length=chart_.right-origin;
        const auto scale=mode==291 ? 100 : mode==292 ? 20 : peak;
        const int end=origin+int(std::clamp<long long>(value,mode==293 ? -scale : 0,scale)*length/scale);
        dc.FillSolidRect((std::min)(origin,end),top+2,std::abs(end-origin),bottom-top-4,
                         value<0 ? RGB(185,60,50) : blue);
        CString label;
        label.LoadString(422+i);
        Text(dc,{4,top,chart_.left-42,bottom},label);
        Text(dc,{chart_.left-42,top,chart_.left-3,bottom},Number(value)+(mode==293 ? "" : "%"),DT_RIGHT);
    }
}

void CInformationWindow::OnLButtonDown(UINT flags,CPoint point)
{
    if (command_==ID_INDUSTRY && IsDlgButtonChecked(292) && chart_.PtInRect(point)) {
        const int index=((point.y-chart_.top+1)*11-1)/chart_.Height();
        const int tax=MulDiv(point.x-chart_.left,20,chart_.Width()-1);
        city_.SetIndustryTax(index,tax,(::GetKeyState(VK_MENU)&0x8000)!=0);
        return;
    }
    CDialog::OnLButtonDown(flags,point);
}

CString CInformationWindow::Readout() const
{
    const auto& s=city_.Session().State();
    CString text;
    if (command_==ID_NEIGHBORS) {
        const auto& region=s.regionalDemand;
        text.Format("National population %u,000     GNP %u     Federal rate %d%%",
                    region.quantityA,region.quantityB,short(region.controlA));
    } else if (command_==ID_GRAPHS) {
        const int range=GetCheckedRadioButton(280,282);
        const int start=range==280 ? 0 : range==281 ? 12 : 32;
        for (int i=0;i<16;++i) {
            if (!IsDlgButtonChecked(264+i)) continue;
            CString label;
            GetDlgItemText(264+i,label);
            if (!text.IsEmpty()) text+="     ";
            text+=label+" "+Number(s.graphHistory[i][start]);
        }
        if (text.IsEmpty()) text="Select a series below.";
    } else if (command_==ID_POPULATION)
        text.Format("Population %u     Work force %u%%",s.census.population,s.demographics.selectedPopulationPercent);
    return text;
}

void CInformationWindow::DrawGraphs(CDC& dc)
{
    const auto& state=city_.Session().State();
    const int range=GetCheckedRadioButton(280,282);
    const int start=range==280 ? 0 : range==281 ? 12 : 32;
    const int count=range==280 ? 12 : 20;
    dc.FillSolidRect(chart_,paper);
    for (int i=1;i<5;++i)
        dc.FillSolidRect(chart_.left,chart_.top+i*chart_.Height()/5,chart_.Width(),1,RGB(213,213,202));
    constexpr COLORREF colors[]={RGB(12,35,100),RGB(0,135,34),RGB(50,85,210),RGB(163,120,0),
        RGB(160,24,35),RGB(125,68,0),RGB(12,126,126),RGB(100,20,120),
        RGB(242,100,0),RGB(55,163,232),RGB(186,39,124),RGB(75,84,22),
        RGB(222,24,20),RGB(92,54,132),RGB(32,113,99),RGB(28,28,28)};
    for (int i=0;i<16;++i) {
        if (!IsDlgButtonChecked(264+i)) continue;
        const auto& row=state.graphHistory[i];
        std::int64_t hi=state.graphMaxima ? (std::max)(1,int((*state.graphMaxima)[i])) : 1,lo=0;
        for (int j=start;j<start+count;++j) {
            hi=(std::max)(hi,std::int64_t(row[j]));
            lo=(std::min)(lo,std::int64_t(row[j]));
        }
        CPen pen(PS_SOLID,2,colors[i]);
        auto* old=dc.SelectObject(&pen);
        for (int j=0;j<count;++j) {
            const int x=chart_.right-2-j*(chart_.Width()-4)/(count-1);
            const int y=chart_.top+2+int((hi-row[start+j])*(chart_.Height()-4)/(hi-lo));
            if (!j) dc.MoveTo(x,y); else dc.LineTo(x,y);
        }
        dc.SelectObject(old);
        CRect box;
        GetDlgItem(264+i)->GetWindowRect(box);
        ScreenToClient(box);
        dc.FillSolidRect(box.left-5,box.top+2,3,box.Height()-4,colors[i]);
    }
    Text(dc,{chart_.left,chart_.bottom,chart_.right,chart_.bottom+20},Readout());
}

void CInformationWindow::DrawNeighbors(CDC& dc)
{
    const auto& region=city_.Session().State().regionalDemand;
    CRect client;
    GetClientRect(client);
    const int w=client.Width(),h=client.Height()/7;
    dc.FillSolidRect(client,paper);
    dc.FillSolidRect(0,0,w,h,blue);
    dc.SetTextColor(RGB(255,255,255));
    Text(dc,{7,0,w/3,h},"Neighbors");
    for (int col=0;col<2;++col) {
        constexpr const char* labels[]={"Population","Output"};
        Text(dc,{w*(1+col)/3,0,w*(2+col)/3-6,h},labels[col],DT_RIGHT);
    }
    dc.SetTextColor(ink);
    for (int i=0;i<4;++i) {
        const int y=(i+1)*h;
        const auto& n=region.neighbours[i];
        if (i%2) dc.FillSolidRect(0,y,w,h,RGB(228,235,235));
        CString name="Ocean";
        if (n.kind && (n.kind>36 || !name.LoadString(547+n.kind))) name="Unknown";
        Text(dc,{7,y,w/3,y+h},name);
        if (!n.kind) continue;
        const unsigned values[]={n.quantityA,n.quantityB};
        for (int col=0;col<2;++col)
            Text(dc,{w*(1+col)/3,y,w*(2+col)/3-6,y+h},Number(values[col]),DT_RIGHT);
    }
    Text(dc,{6,5*h,w-6,7*h},Readout(),DT_CENTER);
}

void CInformationWindow::FillLayers()
{
    auto* list=GetDlgItem(449);
    list->SendMessage(LB_RESETCONTENT);
    const auto add=[&](DataLayer layer) {
        const auto label=layer==DataLayer::Off ? "Surface" : sc2k::render::Legend(layer).name;
        const auto n=list->SendMessage(LB_ADDSTRING,0,reinterpret_cast<LPARAM>(label));
        list->SendMessage(LB_SETITEMDATA,n,int(layer));
    };
    switch (tabs_.GetCurSel()) {
    case 0: add(DataLayer::Off); add(DataLayer::Traffic); add(DataLayer::LandValue); break;
    case 1: add(DataLayer::Population); add(DataLayer::Growth); add(DataLayer::GrowthTrend); break;
    case 2: add(DataLayer::Power); add(DataLayer::Water); add(DataLayer::Police); add(DataLayer::Fire); break;
    default: add(DataLayer::Pollution); add(DataLayer::Crime); break;
    }
    list->SendMessage(LB_SETCURSEL,0);
    layer_=DataLayer(list->SendMessage(LB_GETITEMDATA,0));
}

void CInformationWindow::OnTab(NMHDR*,LRESULT* result)
{
    FillLayers();
    if (IsDlgButtonChecked(457)) ApplyLayer();
    Invalidate(FALSE);
    *result=0;
}

void CInformationWindow::ApplyLayer()
{
    if (auto* view=ActiveView(city_))
        view->ShowDataLayer(IsDlgButtonChecked(457) ? layer_ : DataLayer::Off);
}

void CInformationWindow::OnDrawItem(int id,LPDRAWITEMSTRUCT item)
{
    if (command_!=ID_CITY_MAP || id!=445) {
        CDialog::OnDrawItem(id,item);
        return;
    }
    const CRect bounds(item->rcItem);
    const auto& city=city_.City();
    const auto legend=sc2k::render::Legend(layer_);
    constexpr DWORD colors[]={0xe3e5cf,0xc3daa0,0x8bb678,0x499c77,0x35809a,0x515ea3,0x963f79,0xc23932,0xf59e22};
    std::vector<DWORD> pixels(128*128);
    for (int y=0;y<128;++y) for (int x=0;x<128;++x) {
        const int i=x*128+y;
        const auto b=city.xbld[i];
        DWORD color=(city.xbit[i]&4) ? 0x387daf : b>=14 && b<112 ? 0x54545c :
            b>=112 ? 0xe4d4b8 : b ? 0x35794d : 0x98b36d;
        if (layer_!=DataLayer::Off) {
            const auto sprite=sc2k::render::DataSprite(city,layer_,x,y);
            for (int j=0;j<legend.count;++j) if (sprite==legend.bands[j].sprite) {
                if (layer_==DataLayer::GrowthTrend)
                    color=j==0 ? 0xc23932 : j==1 ? 0xe3e5cf : 0x35834a;
                else if (legend.count==3) color=j==0 ? 0xe3e5cf : j==1 ? 0x35834a : 0xc23932;
                else color=colors[j];
                break;
            }
        }
        pixels[y*128+x]=color;
    }
    BITMAPINFO info{};
    auto& h=info.bmiHeader;
    h.biSize=sizeof(h);
    h.biWidth=128;
    h.biHeight=-128;
    h.biPlanes=1;
    h.biBitCount=32;
    ::StretchDIBits(item->hDC,bounds.left,bounds.top,bounds.Width(),bounds.Height(),
                    0,0,128,128,pixels.data(),&info,DIB_RGB_COLORS,SRCCOPY);
}
