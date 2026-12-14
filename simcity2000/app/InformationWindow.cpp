#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include "InformationWindow.h"
#include "DialogPlacement.h"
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
// Menu 185 and strings 327..344. Feature-only filters are local to the overview.
constexpr int mapGroups[]={0,2,5,6,7,9,12,13,14,18};
constexpr DataLayer mapLayers[]={
    DataLayer::Off,DataLayer::Off,DataLayer::Off,DataLayer::Off,DataLayer::Traffic,
    DataLayer::Power,DataLayer::Water,DataLayer::Population,DataLayer::GrowthTrend,
    DataLayer::Crime,DataLayer::Police,DataLayer::Off,DataLayer::Pollution,
    DataLayer::LandValue,DataLayer::Fire,DataLayer::Off,DataLayer::Off,DataLayer::Off
};
constexpr UINT templates[]={246,128,157,152,160};
constexpr COLORREF ink=RGB(33,39,48), blue=RGB(0,0,144);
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
    if (!Ready() || EditingMap() || i<0) return;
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
    if (frame->IsWindowVisible()) sc2k::ui::CenterGameDialog(*this);
    else {
        // Keep hidden startup checks off the desktop.
        CRect bounds;
        GetWindowRect(bounds);
        SetWindowPos(nullptr,::GetSystemMetrics(SM_XVIRTUALSCREEN)-bounds.Width()-1,0,
                     0,0,SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOZORDER);
    }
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
        artwork_.LoadBitmap(178);
        CheckRadioButton(291,293,291);
    } else if (command_==ID_GRAPHS) {
        chart_=area(283);
        area(284);
        CheckRadioButton(280,282,280);
        for (int id=264;id<=267;++id) CheckDlgButton(id,BST_CHECKED);
    } else if (command_==ID_CITY_MAP) {
        auto* map=GetDlgItem(445);
        auto* list=GetDlgItem(449);
        auto* check=GetDlgItem(457);
        tabs_.SubclassDlgItem(448,this);
        tabs_.ModifyStyle(0,TCS_MULTILINE|TCS_FIXEDWIDTH|WS_CLIPSIBLINGS);
        if (icons_.Create(247,26,1,RGB(192,192,192))) {
            tabs_.SetImageList(&icons_);
            for (int index=0;index<9;++index) tabs_.InsertItem(index,"",index);
        } else {
            for (int index=0;index<9;++index) {
                CString name;
                name.LoadString(327+mapGroups[index]);
                tabs_.InsertItem(index,name);
            }
        }
        tabs_.SetCurSel(0);
        // Use the actual tab header metrics, including wrapped rows at high DPI.
        CRect client,outer,box,checkBox,units(0,0,4,4);
        GetClientRect(client);
        GetWindowRect(outer);
        list->GetWindowRect(box);
        check->GetWindowRect(checkBox);
        MapDialogRect(units);
        // Preserve the template's 8-unit tab and 16-unit map margins.
        CRect tabBounds,mapBounds;
        tabs_.GetWindowRect(tabBounds);
        map->GetWindowRect(mapBounds);
        ScreenToClient(tabBounds);
        ScreenToClient(mapBounds);
        const int gap=units.Width(),width=tabBounds.Width();
        tabs_.SetWindowPos(&wndBottom,tabBounds.left,tabBounds.top,width,client.Height(),SWP_NOACTIVATE);
        tabs_.SetItemSize(CSize((width-6)/3,23));
        CRect page;
        tabs_.GetClientRect(page);
        tabs_.AdjustRect(FALSE,page);
        const int side=(std::min)(mapBounds.Width(),page.Width()-2*gap);
        const int top=(std::max)(int(mapBounds.top),int(tabBounds.top+page.top+gap));
        const int listTop=top+side+gap;
        const int listHeight=std::max<int>(box.Height(),4*list->SendMessage(LB_GETITEMHEIGHT)+4);
        map->ModifyStyle(SS_TYPEMASK,SS_OWNERDRAW|WS_CLIPSIBLINGS);
        map->SetWindowPos(&wndTop,(client.Width()-side)/2,top,side,side,SWP_NOACTIVATE);
        list->ModifyStyle(0,WS_CLIPSIBLINGS|LBS_NOINTEGRALHEIGHT);
        list->SetWindowPos(&wndTop,(client.Width()-box.Width())/2,listTop,box.Width(),listHeight,SWP_NOACTIVATE);
        const int bottom=listTop+listHeight+2*gap;
        tabs_.MoveWindow(tabBounds.left,tabBounds.top,width,bottom-tabBounds.top);
        ScreenToClient(checkBox);
        check->MoveWindow(checkBox.left,bottom+gap,checkBox.Width(),checkBox.Height());
        SetWindowPos(nullptr,0,0,outer.Width(),outer.Height()-client.Height()+bottom+2*gap+checkBox.Height(),
                     SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
        FillLayers();
    } else {
        const auto path=theApp.DataDirectory()/"NEIGHBOR.BMP";
        if (auto image=::LoadImageW(nullptr,path.c_str(),IMAGE_BITMAP,0,0,LR_LOADFROMFILE))
            artwork_.Attach(image);
        CRect r(0,0,146,116),outer,client;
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
        const int selected=int(list->SendMessage(LB_GETCURSEL));
        if (selected==LB_ERR) return TRUE;
        mapMode_=int(list->SendMessage(LB_GETITEMDATA,selected));
        layer_=mapLayers[mapMode_];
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
    // 0045DE70 through 0045DF3C store heights in a common 90-unit
    // chart. Health is a mean, education is scaled by 15/25.
    dc.Draw3dRect(chart_,ink,ink);
    for (int i=0;i<20;++i) {
        const auto& g=groups[i];
        std::uint64_t units=0;
        if (g.population && state.census.population) {
            if (mode==252) units=(std::max)(std::uint64_t(1),
                std::uint64_t(g.population)*600/state.census.population);
            else if (mode==253) units=g.supportTotalB/g.population;
            else units=std::uint64_t(g.supportTotalA)*15/(25ULL*g.population);
        }
        const int h=int((std::min)(units,std::uint64_t(90))*(chart_.Height()-1)/90);
        const int x=chart_.left+(2*i+1)*chart_.Width()/40;
        const int w=(std::max)(2,chart_.Width()/40);
        if (h) {
            dc.FillSolidRect(x-w/2,chart_.bottom-h,w,h,RGB(0,0,0));
            if (h>2 && w>4) dc.FillSolidRect(x-w/2+2,chart_.bottom-h+2,w-4,h-2,RGB(0,200,65));
        }
        if (i%2==0) {
            const int tick=chart_.left+i*chart_.Width()/20;
            Text(dc,{tick-11,chart_.bottom,tick+11,chart_.bottom+16},Number(5*i),DT_CENTER);
        }
    }
    const int ticks=mode==252?3:6;
    for (int i=0;i<=ticks;++i) {
        const int y=chart_.bottom-i*chart_.Height()/ticks;
        Text(dc,{0,y-8,chart_.left-2,y+8},mode==252 ? Number(i*5)+"%" : Number(i*(mode==253?15:25)),DT_RIGHT);
    }
    const int left=chart_.left+chart_.Width()*4/20,right=chart_.left+chart_.Width()*11/20;
    const int y=chart_.top+4;
    dc.FillSolidRect(left,y,right-left,1,blue);
    for (int x:{left,right}) dc.FillSolidRect(x,y,1,chart_.bottom-y,blue);
    dc.FillSolidRect((left+right)/2,y-12,1,12,blue);
    const auto& demo=state.demographics;
    const unsigned stat=mode==252?demo.selectedPopulationPercent:
                        mode==253?demo.selectedSupportAverageB:demo.selectedSupportAverageA;
    CString caption,metric;
    if (mode==252) metric="%";
    else metric.LoadString(415+mode-252);
    caption.Format(418,metric.GetString(),int(stat));
    Text(dc,{chart_.left,0,chart_.right,chart_.top},caption,DT_RIGHT);
    Text(dc,{chart_.left,chart_.bottom+15,chart_.right,chart_.bottom+33},"Resident Age",DT_CENTER);
}

void CInformationWindow::DrawIndustry(CDC& dc)
{
    const auto& industries=city_.Session().State().industries;
    const int mode=GetCheckedRadioButton(291,293);
    std::int64_t total=0,peak=1,largest=1;
    for (auto& i:industries) {
        total+=i.quantity;
        largest=(std::max)(largest,std::int64_t(i.quantity));
        peak=(std::max)(peak,std::int64_t(std::abs(int(i.smoothedDemand))));
    }
    CDC icons;
    CBitmap* old=artwork_.GetSafeHandle() && icons.CreateCompatibleDC(&dc) ? icons.SelectObject(&artwork_) : nullptr;
    dc.Draw3dRect(chart_,ink,ink);
    for (int i=0;i<11;++i) {
        const int top=chart_.top+i*chart_.Height()/11;
        const int bottom=chart_.top+(i+1)*chart_.Height()/11;
        const auto& data=industries[i];
        const auto value=mode==291 ? (total ? 100LL*data.quantity/total : 0LL) :
                         mode==292 ? int(data.taxRatePercent) : int(data.smoothedDemand);
        const int origin=mode==293 ? chart_.CenterPoint().x : chart_.left;
        const int length=chart_.right-origin;
        const auto scale=mode==291 ? (std::max)(std::int64_t(1),100*largest/(total ? total : 1)) : mode==292 ? 20 : peak;
        const int end=origin+int(std::clamp<long long>(value,mode==293 ? -scale : 0,scale)*length/scale);
        dc.FillSolidRect((std::min)(origin,end),top+2,std::abs(end-origin),bottom-top-4,
                         value<0 ? RGB(185,60,50) : blue);
        CString label;
        label.LoadString(422+i);
        const int edge=chart_.left-20;
        const int start=dc.GetTextExtent(label).cx+7;
        if (start<edge) dc.FillSolidRect(start,(top+bottom)/2,edge-start,1,blue);
        Text(dc,{4,top,edge,bottom},label);
        if (old) dc.BitBlt(edge+3,(top+bottom)/2-7,14,14,&icons,0,i*14,SRCCOPY);
    }
    if (old) icons.SelectObject(old);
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
    const auto date=city_.Session().Calendar();
    constexpr const char* months[]={"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
    struct Annotation { int y; COLORREF color; CString text; };
    std::vector<Annotation> notes;
    const int right=chart_.right-(std::max)(int(chart_.Width()/6),int(dc.GetTextExtent("M:000000").cx)+8);
    CRect axis(chart_.left,chart_.bottom,chart_.right,chart_.bottom+20);
    dc.FillSolidRect(chart_,RGB(255,255,255));
    dc.FillSolidRect(axis,RGB(255,255,255));
    dc.Draw3dRect(chart_,ink,ink);
    dc.Draw3dRect(axis,ink,ink);
    for (int y=chart_.top;y<chart_.bottom-2;y+=5) dc.FillSolidRect(right,y,1,2,ink);
    const auto position=[&](int j) {return right-j*(right-chart_.left-1)/(count-1);};
    for (int j=0;j<count;j+=range==280 ? 1 : 4) {
        const int x=position(j);
        const CString tick=range==280 ? CString(months[(int(date.month)+12-j)%12]) :
            Number(int(date.year)-(range==281 ? j/2 : 5*j));
        Text(dc,{(std::max)(int(chart_.left),x-18),axis.top,x+22,axis.bottom},tick,DT_CENTER);
    }
    std::int64_t shared=1;
    for (int i=0;i<4;++i) if (IsDlgButtonChecked(264+i))
        for (int j=start;j<start+count;++j)
            shared=(std::max)(shared,std::int64_t(state.graphHistory[i][j]));
    shared+=shared/10;
    constexpr COLORREF colors[]={RGB(0,0,0),RGB(0,150,0),RGB(0,0,130),RGB(160,160,0),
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
        if (i<4) hi=shared;
        CPen pen(PS_SOLID,1,colors[i]);
        auto* old=dc.SelectObject(&pen);
        for (int j=0;j<count;++j) {
            const int x=position(j);
            const int y=chart_.top+2+int((hi-row[start+j])*(chart_.Height()-4)/(hi-lo));
            if (!j) {
                dc.MoveTo(x,y);
                CString name;
                GetDlgItemText(264+i,name);
                notes.push_back({y,colors[i],name.Left(1)+":"+Number(row[start])});
            } else dc.LineTo(x,y);
        }
        dc.SelectObject(old);
    }
    if (notes.empty()) return;
    std::stable_sort(notes.begin(),notes.end(),[](const auto& a,const auto& b) { return a.y<b.y; });
    const int spacing=(std::min)(16,int((chart_.Height()-2)/notes.size()));
    int next=chart_.top+spacing/2+1;
    int latest=chart_.bottom-1-spacing/2-spacing*(int(notes.size())-1);
    for (const auto& note:notes) {
        const int mid=std::clamp(note.y,next,latest);
        dc.SetTextColor(note.color);
        Text(dc,{right+4,mid-8,chart_.right,mid+8},note.text);
        next=mid+spacing;
        latest+=spacing;
    }
}

void CInformationWindow::DrawNeighbors(CDC& dc)
{
    const auto& state=city_.Session().State();
    const auto& region=state.regionalDemand;
    CRect client;
    GetClientRect(client);
    const int w=client.Width(),h=client.Height();
    dc.FillSolidRect(client,RGB(71,36,13));
    CDC source;
    CBitmap* old=artwork_.GetSafeHandle() && source.CreateCompatibleDC(&dc) ? source.SelectObject(&artwork_) : nullptr;
    const auto label=[&](int x,int y,const CString& name) {
        const int half=y>h*4/5 ? w/2 : w/5;
        CRect box(x-half,y-8,x+half,y+8);
        dc.SetTextColor(RGB(0,0,0));
        for (int shift:{-1,1}) {
            auto shadow=box;
            shadow.OffsetRect(shift,1);
            Text(dc,shadow,name,DT_CENTER);
        }
        dc.SetTextColor(RGB(255,255,255));
        Text(dc,box,name,DT_CENTER);
    };
    // NEIGHBOR.BMP is a vertical strip of seven 128 by 64 diamonds.
    constexpr int cols[]={1,-1,-1,1,0},rows[]={1,1,-1,-1,0};
    for (int i=0;i<5;++i) {
        // The native offscreen image uses a 204 by 160 coordinate system.
        const int x=MulDiv(102+cols[i]*64,w,204),y=MulDiv(63+rows[i]*32,h,160);
        CString name=city_.City().name.c_str();
        unsigned pop=state.census.population;
        bool ocean=false;
        if (i<4) {
            const auto& n=region.neighbours[(i+state.controls.rotation+city_.Turns())&3];
            ocean=!n.quantityA;
            if (!n.kind) name="Ocean";
            else if (n.kind>36 || !name.LoadString(547+n.kind)) name="Unknown";
            pop=n.quantityA;
        }
        // 0045CA20 adds the resident bonus for arcologies beyond 140.
        if (i==4) {
            const auto& counts=state.buildingTileCounts;
            const int arcs=(counts[251]+counts[252]+counts[253]+counts[254])/16;
            pop+=state.feedback.native004B20C4+20000u*(std::max)(0,arcs-140);
        }
        const int frame=ocean ? 0 : pop<2000 ? 1 : pop<10000 ? 2 : pop<50000 ? 3 :
                        pop<100000 ? 4 : 5;
        const int a=MulDiv(64,w,204),b=MulDiv(32,h,160);
        const int saved=dc.SaveDC();
        POINT points[]={{x-a,y},{x,y-b},{x+a,y},{x,y+b}};
        CRgn diamond;
        diamond.CreatePolygonRgn(points,4,WINDING);
        dc.SelectClipRgn(&diamond);
        if (old) dc.StretchBlt(x-a,y-b,2*a,2*b,&source,0,64*frame,128,64,SRCCOPY);
        dc.RestoreDC(saved);
        if (!ocean) label(x,y+4,Number(pop));
        label(x,y+19,name);
    }
    if (old) source.SelectObject(old);
    CString total;
    total.Format(421,static_cast<unsigned long>(region.quantityA));
    label(MulDiv(100,w,204),MulDiv(143,h,160),total);
}

void CInformationWindow::FillLayers()
{
    auto* list=GetDlgItem(449);
    list->SendMessage(LB_RESETCONTENT);
    const int tab=tabs_.GetCurSel();
    if (tab<0 || tab>=9) return;
    for (int i=mapGroups[tab];i<mapGroups[tab+1];++i) {
        CString label;
        label.LoadString(327+i);
        const auto n=list->SendMessage(LB_ADDSTRING,0,reinterpret_cast<LPARAM>(LPCSTR(label)));
        list->SendMessage(LB_SETITEMDATA,n,i);
    }
    list->SendMessage(LB_SETCURSEL,0);
    mapMode_=mapGroups[tab];
    layer_=mapLayers[mapMode_];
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
        const DWORD terrain=(city.xbit[i]&4) ? 0x0000cd : b>=6 && b<=12 ? 0x00dd00 : 0x805532;
        DWORD color=b>=14 ? 0x000000 : terrain;
        if (mapMode_==1) {
            constexpr DWORD zones[]={0,0x60ca50,0x00aa00,0x65acff,0x1855df,0xffee80,
                                     0xffd000,0x777777,0x9955bb,0xdd6655};
            const unsigned zone=city.xzon[i]&15;
            color=zone && zone<std::size(zones) ? zones[zone] : terrain;
        } else if (mapMode_==2 || mapMode_==3) {
            const bool road=(b>=29 && b<=43) || (b>=63 && b<=70) || (b>=73 && b<=89) ||
                            (b>=93 && b<=107);
            const bool rail=(b>=44 && b<=62) || (b>=69 && b<=72) || b==77 || b==78 ||
                            b==90 || b==91 || (b>=108 && b<=111);
            color=(mapMode_==2 ? road : rail) ? 0xffffff : terrain;
        } else if (mapMode_==11 || mapMode_>=15) {
            const int id=mapMode_==11 ? 0xd2 : mapMode_==15 ? 0xd3 : mapMode_==16 ? 0xd6 : 0xd9;
            color=b==id ? 0xffff00 : terrain;
        }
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
        int col=x,row=y;
        for (int turn=0;turn<city_.Turns();++turn) {
            const int old=col;
            col=row;
            row=127-old;
        }
        pixels[row*128+col]=color;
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

#endif // WIN32 && SIMCITY2K_WIN32_MFC
