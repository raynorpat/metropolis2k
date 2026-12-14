#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include "SimcityView.h"
#include "CityDialogs.h"
#include "sim/MapLabel.h"
#include "sim/MapLayers.h"
#include "InformationWindow.h"
#include "SimcityDoc.h"
#include "SimcityApp.h"
#include "MainFrame.h"
#include "resource.h"
#include <algorithm>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

IMPLEMENT_DYNCREATE(CSimcityView, CView)

BEGIN_MESSAGE_MAP(CSimcityView, CView)
    ON_WM_DESTROY()
    ON_WM_SIZE()
    ON_WM_ERASEBKGND()
    ON_WM_SETCURSOR()
    ON_WM_KEYDOWN()
    ON_WM_MOUSEWHEEL()
    ON_WM_LBUTTONDOWN()
    ON_WM_LBUTTONUP()
    ON_WM_CONTEXTMENU()
    ON_COMMAND_RANGE(32776,32782,&CSimcityView::OnDisaster)
    ON_COMMAND_RANGE(32919,32920,&CSimcityView::OnDisaster)
    ON_UPDATE_COMMAND_UI_RANGE(32776,32782,&CSimcityView::OnUpdateDisaster)
    ON_UPDATE_COMMAND_UI_RANGE(32919,32920,&CSimcityView::OnUpdateDisaster)
    ON_COMMAND(ID_QUERY_TILE, &CSimcityView::OnQueryTile)
    ON_WM_MBUTTONDOWN()
    ON_WM_MBUTTONUP()
    ON_WM_MOUSEMOVE()
    ON_WM_MOUSELEAVE()
    ON_WM_TIMER()
    ON_WM_CAPTURECHANGED()
    ON_MESSAGE(WM_APP + 1, &CSimcityView::OnRenderFailure)
END_MESSAGE_MAP()

void CSimcityView::OnDestroy()
{
    if (editor_.GetSafeHwnd()) editor_.DestroyWindow();
    if (palette_.GetSafeHwnd()) palette_.DestroyWindow();
    CView::OnDestroy();
}

void CSimcityView::OnInitialUpdate()
{
    CView::OnInitialUpdate();
    static_cast<CSimcityDoc*>(GetDocument())->UpdateDateTitle();
    CRect client;
    GetClientRect(&client);
    navigation_.Resize(client.Width(), client.Height());
    const auto* doc = static_cast<CSimcityDoc*>(GetDocument());
    navigation_.SetUnderground(doc->Underground());
    if (doc->Ready()) navigation_.SetTurns(doc->City(), doc->Turns());
    ModifyStyle(0,WS_CLIPCHILDREN);
    if (!palette_.Place(*this,false,{0,0})) {
        theApp.ReportFailure("Unable to create the city tool palette.");
        return;
    }
    palette_.Fit(client.Width(),client.Height());
    if (doc->EditingMap()) {
        palette_.ShowWindow(SW_HIDE);
        if (!editor_.Open(*this,*static_cast<CSimcityDoc*>(GetDocument())))
            theApp.ReportFailure("Unable to open the map editor.");
    } else palette_.ShowWindow(SW_SHOWNOACTIVATE);
    Changed();
}

void CSimcityView::Changed()
{
    dirty_=true;
    if (hover_) {
        CPoint point;
        if (::GetCursorPos(&point)) {
            ScreenToClient(&point);
            hover_=PickTile(point);
        }
    }
    Invalidate(FALSE);
}

void CSimcityView::RedrawTree(int x, int y)
{
    auto viewport = RenderViewport();
    if (viewport.underground || viewport.dataLayer != sc2k::render::DataLayer::Off) return;
    ++mapUpdates_;
    if (dirty_ || !dib_.Pixels()) { Changed(); return; }
    const auto* doc = static_cast<CSimcityDoc*>(GetDocument());
    const auto& city = doc->City();
    const int i = x*128+y;
    const auto p = sc2k::render::MapRenderer::Project(x,y,city.altm[i],city.xter[i],viewport);
    // Include both old and new rubble/tree sprites, plus the raised slope offset.
    const auto& bank = viewport.zoom == sc2k::render::Zoom::Large ? theApp.large : theApp.smallmed;
    const int base = viewport.zoom == sc2k::render::Zoom::Large ? 1000 :
                     viewport.zoom == sc2k::render::Zoom::Medium ? 500 : 0;
    int width = 0, height = 0;
    const auto& special = theApp.special;
    for (const auto* source : {&bank,&special}) {
        for (const auto& sprite : source->sprites) {
            if (sprite.id <= base || sprite.id > base+12) continue;
            width = (std::max)(width,int(sprite.width));
            height = (std::max)(height,int(sprite.height));
        }
    }
    if (p.x >= dib_.Width() || p.y <= 0 || p.x+width <= 0 || p.y-height-12 >= dib_.Height()) return;
    CRect rect(int(p.x),int(p.y)-height-12,int(p.x)+width,int(p.y));
    rect.IntersectRect(rect,CRect(0,0,dib_.Width(),dib_.Height()));
    viewport.markerFrame=doc->Session().HeartbeatTicks();
    viewport.originX -= rect.left;
    viewport.originY -= rect.top;
    sc2k::render::Dib patch;
    if (!patch.Create(rect.Width(),rect.Height(),doc->MapPalette()) ||
        !sc2k::render::MapRenderer::Render(city,patch,theApp.large,theApp.smallmed,viewport,theApp.special)) {
        Changed();
        return;
    }
    for (int row=0;row<rect.Height();++row)
        std::copy_n(patch.Pixels()+row*patch.Stride(),rect.Width(),
                    dib_.Pixels()+(row+rect.top)*dib_.Stride()+rect.left);
    ++editPatches_;
    InvalidateRect(rect,FALSE);
}

void CSimcityView::OnUpdate(CView*, LPARAM hint, CObject* object)
{
    if (hint==CSimcityDoc::QuakeStarted) {
        shakeStart_=::GetTickCount();
        if (!shakeTimer_) shakeTimer_=SetTimer(31,32,nullptr);
        return;
    }
    if (preview_ && (hint==CSimcityDoc::UndergroundChanged || hint==CSimcityDoc::RotationChanged)
        && GetCapture()==this) ReleaseCapture();
    if (hint == CSimcityDoc::TreeChanged) {
        const auto* tile = static_cast<CSimcityDoc::TileHint*>(object);
        RedrawTree(tile->x,tile->y);
        return;
    }
    if (hint == CSimcityDoc::ToolsChanged) {
        if (editor_.GetSafeHwnd() && !static_cast<CSimcityDoc*>(GetDocument())->EditingMap()) {
            editor_.ShowWindow(SW_HIDE);
            palette_.ShowWindow(SW_SHOWNOACTIVATE);
        }
        palette_.Refresh();
        return;
    }
    if (hint == CSimcityDoc::PaletteChanged) {
        const auto* doc = static_cast<CSimcityDoc*>(GetDocument());
        if (dib_.Pixels() && !dib_.SetPalette(doc->MapPalette())) {
            renderError_ = "Unable to update map colors.";
            PostMessage(WM_APP + 1);
            return;
        }
        Invalidate(FALSE);
        return;
    }
    if (hint==CSimcityDoc::MapChanged || hint==CSimcityDoc::StatisticsChanged) {
        if (palette_.GetSafeHwnd()) palette_.InvalidateRect(CRect(66,256,92,321),FALSE);
    }
    // Surface roads consume XTRF even with the data overlay switched off.
    if (hint == CSimcityDoc::StatisticsChanged && navigation_.Viewport().BelowGround()) return;
    if (hint == CSimcityDoc::MapChanged || hint == CSimcityDoc::StatisticsChanged) ++mapUpdates_;
    if (hint == CSimcityDoc::UndergroundChanged) {
        navigation_.SetUnderground(static_cast<CSimcityDoc*>(GetDocument())->Underground());
        palette_.Refresh();
        lastPick_.reset();
    }
    if (hint == CSimcityDoc::RotationChanged) {
        const auto* doc = static_cast<CSimcityDoc*>(GetDocument());
        navigation_.SetTurns(doc->City(), doc->Turns());
    }
    Changed();
}

sc2k::render::Viewport CSimcityView::RenderViewport() const
{
    auto v=navigation_.Viewport();
    v.showBuildings=LayerVisible(28);
    v.showInfrastructure=LayerVisible(30);
    v.showZones=LayerVisible(31);
    return v;
}

void CSimcityView::DrawSigns(CDC& dc) const
{
    const auto& v=navigation_.Viewport();
    if (!LayerVisible(29) || v.underground || v.dataLayer!=sc2k::render::DataLayer::Off) return;
    const auto* doc=static_cast<CSimcityDoc*>(GetDocument());
    const auto& city=doc->City();
    if (!city.xtxt) return;
    const int saved=dc.SaveDC();
    dc.SelectStockObject(DEFAULT_GUI_FONT);
    dc.SelectStockObject(BLACK_PEN);
    const auto& state=doc->Session().State();
    sc2k::sim::MapLabelEnvironment env{1,state.controls.rotation};
    std::optional<sc2k::sim::MapLabelRecords> scratch;
    std::string error;
    dc.SetBkMode(TRANSPARENT);
    dc.SetTextColor(RGB(255,255,255));
    for (int i=0;i<128*128;++i) {
        int tag=(*city.xtxt)[i];
        if (!tag || (tag>50 && tag!=250)) continue;
        if (tag==250) {
            if (!scratch) {
                std::array<std::uint16_t,4> kinds{};
                sc2k::sim::NeighbourNameResources resources;
                for (int j=0;j<4;++j) {
                    kinds[j]=state.regionalDemand.neighbours[j].kind;
                    CString name;
                    if (kinds[j] && name.LoadString(547+kinds[j])) resources[547+kinds[j]]=name.GetString();
                }
                if (!sc2k::sim::InitializeNeighbourNames(kinds,resources,env.names.emplace(),error)) continue;
                scratch=state.labels;
            }
            sc2k::sim::MapLabelEffects effects;
            if (!sc2k::sim::PrepareMapLabel(*scratch,i/128,i%128,250,env,effects,error) || !effects.draw) continue;
        }
        const auto& bytes=tag==250 ? (*scratch)[tag] : state.labels[tag];
        CString label(reinterpret_cast<const char*>(bytes.data()),
                      int(std::find(bytes.begin(),bytes.end(),0)-bytes.begin()));
        if (label.IsEmpty()) continue;
        auto p=sc2k::render::MapRenderer::Project(i/128,i%128,city.altm[i],city.xter[i],v);
        int scale=v.zoom==sc2k::render::Zoom::Large?4:v.zoom==sc2k::render::Zoom::Medium?2:1;
        int x=int(p.x)+4*scale,y=int(p.y)-2*scale;
        auto size=dc.GetTextExtent(label);
        CRect box(x-size.cx/2-4,y-size.cy-22,x+(size.cx+1)/2+4,y-16);
        dc.MoveTo(x,y);
        dc.LineTo(x,box.bottom);
        dc.FillSolidRect(box,RGB(175,0,0));
        dc.Draw3dRect(box,RGB(255,220,180),RGB(55,0,0));
        dc.DrawText(label,box,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
    }
    dc.RestoreDC(saved);
}

void CSimcityView::OnTimer(UINT_PTR id)
{
    if (!shakeTimer_ || id!=shakeTimer_) { CView::OnTimer(id); return; }
    // No simulation draws or camera changes. Use elapsed time even on slow frames.
    const DWORD elapsed=::GetTickCount()-shakeStart_;
    if (elapsed>=1200) {
        KillTimer(shakeTimer_);
        shakeTimer_=0;
        shake_=CPoint(0,0);
    } else {
        constexpr int offsets[]={-3,2,-1,3,-2,1,2,-3,1,-2,3,-1,2};
        const unsigned frame=elapsed/32;
        const int strength=1+int((1199-elapsed)/400);
        shake_=CPoint(offsets[frame%13]*strength,offsets[(frame*5+2)%13]*strength/2);
    }
    Invalidate(FALSE);
}

void CSimcityView::OnDraw(CDC* dc)
{
    const auto* doc = static_cast<CSimcityDoc*>(GetDocument());
    CRect client;
    GetClientRect(&client);
    if (!doc || !doc->Ready() || client.IsRectEmpty() || !renderError_.IsEmpty()) return;
    if (dib_.Width() != client.Width() || dib_.Height() != client.Height()) {
        if (!dib_.Create(client.Width(), client.Height(), doc->MapPalette()))
            renderError_ = "Unable to allocate the map's offscreen bitmap.";
        dirty_ = true;
    }
    if (renderError_.IsEmpty() && dirty_) {
        auto viewport=RenderViewport();
        viewport.markerFrame=doc->Session().HeartbeatTicks();
        const auto result = sc2k::render::MapRenderer::Render(doc->City(), dib_, theApp.large,
            theApp.smallmed, viewport, theApp.special);
        if (!result) renderError_ = CString(result.error.c_str());
        dirty_ = false;
    }
    if (shake_.x || shake_.y) {
        if (shake_.x) dc->FillSolidRect(shake_.x>0 ? 0 : client.right+shake_.x,0,
                                      abs(shake_.x),client.Height(),RGB(0,0,0));
        if (shake_.y) dc->FillSolidRect(0,shake_.y>0 ? 0 : client.bottom+shake_.y,
                                      client.Width(),abs(shake_.y),RGB(0,0,0));
    }
    if (renderError_.IsEmpty() && !dib_.BlitTo(dc->GetSafeHdc(),shake_.x,shake_.y))
        renderError_ = "Unable to copy the rendered map to the window.";
    if (!renderError_.IsEmpty()) PostMessage(WM_APP + 1);
    else {
        const auto origin=dc->OffsetViewportOrg(shake_.x,shake_.y);
        DrawDisaster(*dc);
        DrawSigns(*dc);
        if (preview_ || stroke_ || (hover_ && !dragging_)) DrawPreview(*dc);
        dc->SetViewportOrg(origin);
        DrawLegend(*dc);
    }
}

void CSimcityView::GoToTile(int x,int y)
{
    if (unsigned(x)>=128 || unsigned(y)>=128) return;
    const auto& city=static_cast<CSimcityDoc*>(GetDocument())->City();
    const int i=x*128+y;
    const auto p=sc2k::render::MapRenderer::Project(x,y,city.altm[i],city.xter[i],navigation_.Viewport());
    CRect client;
    GetClientRect(client);
    navigation_.Pan(client.Width()/2-int(p.x),client.Height()/2-int(p.y));
    Changed();
}

void CSimcityView::DrawDisaster(CDC& dc)
{
    const auto& session=static_cast<CSimcityDoc*>(GetDocument())->Session();
    const auto& response=session.Disasters();

    const auto& city=session.City();
    const auto& view=navigation_.Viewport();
    const int scale=1<<static_cast<int>(view.zoom);
    const int saved=dc.SaveDC();
    dc.SetTextAlign(TA_CENTER|TA_TOP);
    dc.SetTextColor(RGB(255,255,255));
    auto mark=[&](int x,int y,const char* text,COLORREF color) {
        if (unsigned(x)>=128 || unsigned(y)>=128) return;
        const int i=x*128+y;
        const auto p=sc2k::render::MapRenderer::Project(x,y,city.altm[i],city.xter[i],view);
        dc.SetBkColor(color);
        dc.TextOut(int(p.x)+4*scale,int(p.y)-2*scale-8,text);
    };
    if (!response.Mask()) { dc.RestoreDC(saved); return; }
    const auto& start=response.start;
    if (city.xthg) for (int slot=1;slot<40;++slot) {
        const auto* unit=city.xthg->data()+slot*12;
        if (unit[0]==1 && unit[2]==7) mark(unit[3],unit[4]," Air ",RGB(70,70,70));
        if (unit[0]==6) mark(unit[3],unit[4]," ! ",RGB(190,40,0));
        if (unit[0]==5) mark(unit[3],unit[4]," Monster ",RGB(20,85,30));
        if (unit[0]==15) mark(unit[3],unit[4]," Tornado ",RGB(60,65,80));
        if (unit[0]==7) mark(unit[3],unit[4]," P ",RGB(0,45,140));
        if (unit[0]==8) mark(unit[3],unit[4]," F ",RGB(185,45,0));
        if (unit[0]==14) mark(unit[3],unit[4]," M ",RGB(40,85,25));
    }
    CString label="Emergency";
    switch (start.type) {
    case 1: label="Fire"; break;
    case 2: label="Flood"; break;
    case 3: label="Rioters"; break;
    case 4: label="Pollution"; break;
    case 6: label="Earthquake"; break;
    case 9: label="Meltdown"; break;
    case 10: label="Microwave accident"; break;
    case 11: label="Volcano"; break;
    case 12: label="Fire storm"; break;
    case 13: label="Mass riots"; break;
    case 14: label="Major flood"; break;
    case 15: label="Contamination"; break;
    case 7: label="Tornado"; break;
    case 8: label="Monster"; break;
    case 16: label="Hurricane"; break;
    case 18: label="Air Crash"; break;
    }
    dc.SetBkColor(RGB(132,0,0));
    dc.TextOut(dib_.Width()/2,6,"  "+label+"  |  Dispatch emergency services  ");
    dc.RestoreDC(saved);
}

static std::optional<sc2k::sim::TransportTool> TransportCommand(int command)
{
    using sc2k::sim::TransportTool;
    if (command!=32838 && command!=32840 && (command<32853 || command>32856) &&
        command!=32858 && command!=32859 && command!=32862) return {};
    return command==32838 ? TransportTool::PowerLine :
           command==32840 ? TransportTool::Pipe :
           command==32853 ? TransportTool::Road :
           command==32854 ? TransportTool::Highway :
           command==32855 ? TransportTool::Tunnel :
           command==32856 ? TransportTool::Ramp :
           command==32858 ? TransportTool::Rail :
           command==32859 ? TransportTool::Subway : TransportTool::Link;
}

void CSimcityView::DrawPreview(CDC& dc)
{
    using namespace sc2k;
    const auto* doc=static_cast<CSimcityDoc*>(GetDocument());
    const auto& city=doc->City();
    std::vector<int> tiles;
    int price=0;
    bool valid=true;
    const auto& view=navigation_.Viewport();
    const auto& state=doc->Session().State();
    auto facility=[&](sim::FacilitySite site) {
        const auto* spec=sim::FacilityOption(state,site.kind);
        if (!spec) return;
        price=spec->cost;
        if (auto footprint=sim::FacilityFootprint(city,state,site)) tiles=std::move(*footprint);
        else {
            valid=false;
            const int offset=spec->size>2;
            for (int x=site.x-offset;x<site.x-offset+spec->size;++x)
                for (int y=site.y-offset;y<site.y-offset+spec->size;++y)
                    if (auto i=sim::TileIndex(x,y)) tiles.push_back(int(*i));
        }
    };
    if (doc->EditingMap() && hover_) {
        tiles.push_back(hover_->x*128+hover_->y);
    } else if (!stroke_ && !preview_) {
        if (view.dataLayer!=render::DataLayer::Off) return;
        const auto [x,y]=*hover_;
        const int cmd=hoverClear_ ? 32831 : palette_.SelectedCommand();
        if (!cmd && palette_.Selected()!=15) return;
        if (view.underground && cmd!=32831 && cmd!=32840 && cmd!=32841 &&
            cmd!=32859 && cmd!=32861 && cmd!=32862) return;
        if (!view.underground && (cmd==32840 || cmd==32859)) return;
        if (auto kind=hoverClear_ ? std::nullopt : palette_.SelectedFacility()) {
            facility({*kind,x,y});
        } else if (auto tool=TransportCommand(cmd)) {
            if (auto route=sim::PlanTransport(city,state,{*tool,x,y,x,y})) {
                price=route->charge;
                tiles=std::move(route->tiles);
            } else {
                valid=false;
                if (*tool==sim::TransportTool::Highway) {
                    const int root=(x&~1)*128+(y&~1);
                    tiles={root,root+1,root+128,root+129};
                }
            }
        }
        if (tiles.empty()) tiles.push_back(x*128+y);
    } else if (stroke_) {
        tiles.push_back(stroke_->x*128+stroke_->y);
    } else if (const auto* zone=std::get_if<sim::ZoneDrag>(&*preview_)) {
        const auto quote=sim::ZonePrice(city,*zone);
        if (!quote) return;
        price=*quote;
        for (int x=(std::min)(zone->x,zone->endX);x<=(std::max)(zone->x,zone->endX);++x)
            for (int y=(std::min)(zone->y,zone->endY);y<=(std::max)(zone->y,zone->endY);++y)
                if ((x==zone->x && y==zone->y) || sim::ZoneEligible(city,x,y)) tiles.push_back(x*128+y);
    } else if (const auto* site=std::get_if<sim::FacilitySite>(&*preview_)) {
        facility(*site);
    } else {
        auto route=sim::PlanTransport(city,doc->Session().State(),std::get<sim::TransportDrag>(*preview_));
        if (!route) return;
        price=route->charge;
        tiles=std::move(route->tiles);
    }
    const int scale=1<<static_cast<int>(view.zoom);
    const int saved=dc.SaveDC();
    if (!saved) return;
    const bool affordable=price<=doc->Session().State().treasury;
    const COLORREF color=valid && affordable ? RGB(255,255,100) : RGB(255,90,80);
    CPen pen(PS_SOLID,1,color);
    dc.SelectObject(&pen);
    dc.SelectStockObject(HOLLOW_BRUSH);
    for (int i : tiles) {
        const int x=i/128,y=i%128;
        const auto p=render::MapRenderer::Project(x,y,city.altm[i],city.xter[i],view);
        // The first pick stays highlighted even on a non-writable slope.
        if (city.xter[i] && !view.underground) {
            const auto id=render::MapRenderer::SurfaceSpriteId(city.xter[i],view);
            const auto& bank=view.zoom==render::Zoom::Large ? theApp.large : theApp.smallmed;
            for (const auto& sprite : bank.sprites) {
                if (sprite.id!=id) continue;
                const auto top=p.y-sprite.height;
                if (p.x+sprite.width<=0 || p.y<=0 || p.x>=dib_.Width() || top>=dib_.Height()) break;
                for (int v=0;v<sprite.height;++v) for (int u=0;u<sprite.width;++u) {
                    if (sprite.Opaque(u,v) && (!sprite.Opaque(u-1,v) || !sprite.Opaque(u+1,v) ||
                        !sprite.Opaque(u,v-1) || !sprite.Opaque(u,v+1)))
                        dc.SetPixelV(int(p.x)+u,int(top)+v,color);
                }
                break;
            }
            continue;
        }
        if (p.x+8*scale<0 || p.y<0 || p.x>=dib_.Width() || p.y-4*scale>=dib_.Height()) continue;
        const int left=int(p.x),bottom=int(p.y);
        CPoint diamond[]={{left,bottom-2*scale},{left+4*scale,bottom-4*scale},
                          {left+8*scale,bottom-2*scale},{left+4*scale,bottom}};
        dc.Polygon(diamond,4);
    }
    if (!preview_ || !valid) { dc.RestoreDC(saved); return; }
    CString label;
    label.Format(affordable ? " $%d " : " $%d - Insufficient funds ",price);
    dc.SelectStockObject(DEFAULT_GUI_FONT);
    dc.SetBkColor(RGB(0,0,0));
    dc.SetBkMode(OPAQUE);
    dc.SetTextColor(color);
    dc.TextOut(8,8,label);
    dc.RestoreDC(saved);
}

void CSimcityView::DrawLegend(CDC& dc)
{
    legendRect_.SetRectEmpty();
    const auto legend = sc2k::render::Legend(navigation_.Viewport().dataLayer);
    if (!legend.count) return;
    const int saved = dc.SaveDC();
    if (!saved) return;
    dc.SelectStockObject(DEFAULT_GUI_FONT);
    dc.SetBkMode(TRANSPARENT);
    dc.SetTextColor(::GetSysColor(COLOR_BTNTEXT));
    const auto title = dc.GetTextExtent(legend.name);
    const int row = (std::max)(15, int(title.cy) + 3);
    int width = title.cx;
    for (int i = 0; i < legend.count; ++i)
        width = (std::max)(width, 22 + int(dc.GetTextExtent(legend.bands[i].label).cx));
    legendRect_.SetRect(8, 8, 24 + width, 22 + row*(legend.count + 1));
    dc.FillSolidRect(legendRect_, ::GetSysColor(COLOR_BTNFACE));
    dc.Draw3dRect(legendRect_, ::GetSysColor(COLOR_BTNHIGHLIGHT), ::GetSysColor(COLOR_BTNSHADOW));
    dc.TextOut(16, 14, legend.name);
    const auto& colors = static_cast<CSimcityDoc*>(GetDocument())->MapPalette().colors;
    for (int i = 0; i < legend.count; ++i) {
        const auto& band = legend.bands[i];
        const int top = 14 + row*(i+1);
        dc.TextOut(38, top, band.label);
        // Show the medium tile itself, including the growth arrows.
        const auto& sprites = theApp.smallmed.sprites;
        const auto it = std::find_if(sprites.rbegin(), sprites.rend(),
            [&](const auto& s) { return s.id == 500 + band.sprite; });
        if (it == sprites.rend() || it->width != 16 || it->height != 9) continue;
        for (int y = 0; y < 9; ++y) {
            for (int x = 0; x < 16; ++x) {
                const int j = y*16+x;
                if (!it->mask[j]) continue;
                const auto& color = colors[it->pixels[j]];
                dc.SetPixelV(16+x, top+(row-9)/2+y, RGB(color.r,color.g,color.b));
            }
        }
    }
    dc.RestoreDC(saved);
}

LRESULT CSimcityView::OnRenderFailure(WPARAM, LPARAM)
{
    theApp.ReportFailure(renderError_);
    return 0;
}

void CSimcityView::OnSize(UINT type, int width, int height)
{
    CView::OnSize(type, width, height);
    navigation_.Resize(width, height);
    palette_.Fit(width,height);
    Changed();
}

BOOL CSimcityView::OnEraseBkgnd(CDC*) { return TRUE; }

void CSimcityView::Zoom(int direction, CPoint anchor)
{
    navigation_.Zoom(direction, anchor.x, anchor.y);
    palette_.Refresh();
    Changed();
}

void CSimcityView::RefreshToolCursor()
{
    CPoint point;
    if (::GetCursorPos(&point) && ::WindowFromPoint(point) == m_hWnd && !::GetCapture())
        SendMessage(WM_SETCURSOR,reinterpret_cast<WPARAM>(m_hWnd),MAKELPARAM(HTCLIENT,WM_MOUSEMOVE));
}

BOOL CSimcityView::OnSetCursor(CWnd* window, UINT hit, UINT message)
{
    if (hit == HTCLIENT && window == this && !dragging_) {
        if (static_cast<CSimcityDoc*>(GetDocument())->EditingMap()) {
            ::SetCursor(::LoadCursor(nullptr,IDC_CROSS));
            return TRUE;
        }
        const int id = palette_.Cursor();
        if (id) {
            if (auto cursor = theApp.LoadCursor(id)) {
                ::SetCursor(cursor);
                return TRUE;
            }
        }
    }
    return CView::OnSetCursor(window,hit,message);
}

void CSimcityView::ApplyTool(int slot, std::optional<bool> underground)
{
    auto* doc = static_cast<CSimcityDoc*>(GetDocument());
    if (!doc || !doc->Ready()) return;
    lastPick_.reset();
    RefreshToolCursor();
    if (slot == 17 || slot == 18) doc->Rotate(slot == 18);
    else if (slot == 19 || slot == 20) {
        CRect client;
        GetClientRect(&client);
        Zoom(slot == 19 ? -1 : 1,client.CenterPoint());
    } else if (slot>=22 && slot<=26) doc->ToggleInformation(CInformationWindow::Commands[slot-22]);
    else if (slot==27) AfxGetMainWnd()->SendMessage(WM_COMMAND,ID_BUDGET);
    else if (slot>=28 && slot<=31) {
        visible_[slot-28]=!visible_[slot-28];
        Changed();
    } else if (slot==33) AfxGetMainWnd()->SendMessage(WM_COMMAND,57666);
    else if (slot == 32 || (slot < 15 && underground)) {
        if (navigation_.Viewport().dataLayer != sc2k::render::DataLayer::Off) {
            navigation_.SetDataLayer(sc2k::render::DataLayer::Off);
            legendRect_.SetRectEmpty();
            Changed();
        }
        if (slot == 32 || doc->Underground() != *underground) doc->ToggleUnderground();
    }
}

void CSimcityView::OnKeyDown(UINT key, UINT repeat, UINT flags)
{
    if (!(flags & KF_REPEAT) && !(::GetKeyState(VK_CONTROL)&0x8000))
        static_cast<CMainFrame*>(theApp.m_pMainWnd)->ObserveDebugKey(key);
    const int step = (::GetKeyState(VK_SHIFT) & 0x8000) ? 128 : 32;
    switch (key) {
    case VK_SHIFT:
        if (preview_ && GetCapture()==this) ReleaseCapture();
        return;
    case 'Q':
        if (!(flags & KF_REPEAT) && !(::GetKeyState(VK_CONTROL) & 0x8000)) OnQueryTile();
        return;
    case 'D':
        if (static_cast<CSimcityDoc*>(GetDocument())->EditingMap()) return;
        [[fallthrough]];
    case VK_ESCAPE: {
        if (paintTile_ && GetCapture()==this) ReleaseCapture();
        using sc2k::render::DataLayer;
        const auto current = navigation_.Viewport().dataLayer;
        if (preview_ && GetCapture()==this) ReleaseCapture();
        if (key == VK_ESCAPE) {
            if (stroke_ && GetCapture()==this) ReleaseCapture();
            OnMouseLeave();
            palette_.Escape();
            RefreshToolCursor();
            if (current == DataLayer::Off) return;
        }
        if (flags & KF_REPEAT) return;
        const int count = static_cast<int>(DataLayer::GrowthTrend) + 1;
        const auto next = static_cast<DataLayer>((static_cast<int>(current) + 1) % count);
        navigation_.SetDataLayer(key == VK_ESCAPE ? DataLayer::Off : next);
        lastPick_.reset();
        legendRect_.SetRectEmpty();
        break;
    }
    case 'U':
        if (!(flags & KF_REPEAT) && !(::GetKeyState(VK_CONTROL) & 0x8000))
            static_cast<CSimcityDoc*>(GetDocument())->ToggleUnderground();
        return;
    case VK_OEM_4: case VK_OEM_6:
        static_cast<CSimcityDoc*>(GetDocument())->Rotate(key == VK_OEM_6);
        return;
    case VK_LEFT: navigation_.Pan(step, 0); break;
    case VK_RIGHT: navigation_.Pan(-step, 0); break;
    case VK_UP: navigation_.Pan(0, step); break;
    case VK_DOWN: navigation_.Pan(0, -step); break;
    case VK_HOME: navigation_.Reset(); break;
    case VK_ADD: case VK_OEM_PLUS:
    case VK_SUBTRACT: case VK_OEM_MINUS: {
        CRect client; GetClientRect(&client);
        Zoom((key == VK_ADD || key == VK_OEM_PLUS) ? 1 : -1, client.CenterPoint());
        return;
    }
    default: CView::OnKeyDown(key, repeat, flags); return;
    }
    Changed();
}

BOOL CSimcityView::OnMouseWheel(UINT, short delta, CPoint point)
{
    if (palette_.GetSafeHwnd()) {
        CRect bounds;
        palette_.GetWindowRect(&bounds);
        if (bounds.PtInRect(point) && palette_.Scroll(delta)) return TRUE;
    }
    ScreenToClient(&point);
    if (delta) Zoom(delta > 0 ? 1 : -1, point);
    return TRUE;
}

std::optional<sc2k::render::MapTile> CSimcityView::PickTile(CPoint point)
{
    if (editor_.GetSafeHwnd() && (editor_.GetStyle()&WS_VISIBLE)) {
        CRect bounds;
        editor_.GetWindowRect(&bounds);
        ScreenToClient(&bounds);
        if (bounds.PtInRect(point)) return {};
    }
    // Capture delivers moves to the view even above its child or popup.
    if (palette_.GetSafeHwnd() && (palette_.GetStyle() & WS_VISIBLE)) {
        CRect bounds;
        palette_.GetWindowRect(&bounds);
        ScreenToClient(&bounds);
        if (bounds.PtInRect(point)) return {};
    }
    const auto* doc = static_cast<CSimcityDoc*>(GetDocument());
    if (doc && doc->Ready() && !dragging_ && renderError_.IsEmpty() && !legendRect_.PtInRect(point))
        return navigation_.Pick(doc->City(),point.x-shake_.x,point.y-shake_.y);
    return {};
}

void CSimcityView::OnUpdateDisaster(CCmdUI* ui)
{
    const auto* doc=static_cast<CSimcityDoc*>(GetDocument());
    ui->Enable(doc && doc->CanRunCityCommands());
    if (ui->m_nID==32782)
        ui->SetCheck(doc && doc->Ready() && doc->Session().State().settings.eventSuppression!=0);
}

void CSimcityView::OnDisaster(UINT id)
{
    auto* doc=static_cast<CSimcityDoc*>(GetDocument());
    if (!doc || !doc->CanRunCityCommands()) return;
    CRect client;
    GetClientRect(client);
    const auto centre=client.CenterPoint();
    const auto tile=navigation_.Pick(doc->City(),centre.x,centre.y);
    const auto& saved=doc->Session().State().viewport;
    doc->DisasterCommand(id,{tile ? tile->x : saved.centreX,tile ? tile->y : saved.centreY});
}

void CSimcityView::OnLButtonDown(UINT flags, CPoint point)
{
    OnMouseLeave();
    SelectTile(point);
    CView::OnLButtonDown(flags, point);
    if (!lastPick_) return;
    if (flags & MK_SHIFT) { OnQueryTile(); return; }
    auto* cityDoc=static_cast<CSimcityDoc*>(GetDocument());
    if (cityDoc->EditingMap()) {
        using sc2k::sim::MapBrush;
        const auto [x,y]=*lastPick_;
        paintTile_=lastPick_;
        paintHeight_=cityDoc->City().altm[x*128+y]&31;
        paintY_=point.y;
        SetFocus();
        SetCapture();
        if (editor_.Brush()!=MapBrush::Stretch && editor_.Brush()!=MapBrush::Level)
            cityDoc->Paint(editor_.Brush(),x,y);
        return;
    }
    using sc2k::sim::EditTool;
    std::optional<EditTool> tool;
    const int command=(flags & MK_CONTROL) ? 32831 : palette_.SelectedCommand();
    if (!(flags&MK_CONTROL) && palette_.Selected()==15) {
        EditSign(*static_cast<CSimcityDoc*>(GetDocument()),lastPick_->x,lastPick_->y);
        return;
    }
    if (command>=32850 && command<=32852) {
        static_cast<CSimcityDoc*>(GetDocument())->Dispatch(command-32850,lastPick_->x,lastPick_->y);
        return;
    }
    if (const auto kind=(flags & MK_CONTROL) ? std::nullopt : palette_.SelectedFacility()) {
        using namespace sc2k::sim;
        const auto& view=navigation_.Viewport();
        if (view.dataLayer!=sc2k::render::DataLayer::Off || (view.underground && command!=32841 && command!=32861)) return;
        const FacilitySite site{*kind,lastPick_->x,lastPick_->y};
        const auto* doc=static_cast<CSimcityDoc*>(GetDocument());
        if (!FacilityFootprint(doc->City(),doc->Session().State(),site)) {
            theApp.PlayEffect(501);
            return;
        }
        SetCapture();
        if (GetCapture()==this) {
            preview_=site;
            Invalidate(FALSE);
        }
        return;
    }
    switch (command) {
    case 32838: case 32840:
    case 32853: case 32854: case 32855: case 32856: case 32858: case 32859: case 32862: {
        using namespace sc2k::sim;
        const auto& view=navigation_.Viewport();
        if (view.dataLayer!=sc2k::render::DataLayer::Off) return;
        if (command!=32862 && view.underground!=(command==32859 || command==32840)) return;
        const auto tool=*TransportCommand(command);
        const auto [x,y]=*lastPick_;
        const TransportDrag drag{tool,x,y,x,y};
        const auto* doc=static_cast<CSimcityDoc*>(GetDocument());
        if (tool!=TransportTool::Highway && !PlanTransport(doc->City(),doc->Session().State(),drag)) {
            theApp.PlayEffect(501);
            return;
        }
        SetCapture();
        if (GetCapture()==this) {
            preview_=drag;
            Invalidate(FALSE);
        }
        return;
    }
    case 32835: case 32863: case 32864:
    case 32865: case 32866: case 32867: case 32868: case 32869: case 32870: {
        const auto& view=navigation_.Viewport();
        if (view.underground || view.dataLayer!=sc2k::render::DataLayer::Off) return;
        const int zone=command==32835 ? 0 : command==32863 ? 9 : command==32864 ? 8 : command-32864;
        const auto [x,y]=*lastPick_;
        const sc2k::sim::ZoneDrag drag{zone,x,y,x,y};
        if (!sc2k::sim::ZonePrice(static_cast<CSimcityDoc*>(GetDocument())->City(),drag)) {
            theApp.PlayEffect(501);
            return;
        }
        SetCapture();
        if (GetCapture()==this) {
            preview_=drag;
            if (!zone) theApp.PlayEffect(508);
            Invalidate(FALSE);
        }
        return;
    }
    case 32831: tool=EditTool::Clear; break;
    case 32832: tool=EditTool::Level; break;
    case 32833: tool=EditTool::Raise; break;
    case 32834: tool=EditTool::Lower; break;
    case 32836: tool=EditTool::Trees; break;
    case 32837: tool=EditTool::Water; break;
    }
    if (tool) {
        const auto& view=navigation_.Viewport();
        if (view.dataLayer!=sc2k::render::DataLayer::Off || (view.underground && *tool!=EditTool::Clear)) return;
        const auto& city=static_cast<CSimcityDoc*>(GetDocument())->City();
        const int level=city.altm[lastPick_->x*128+lastPick_->y]&31;
        SetCapture();
        if (GetCapture()!=this) return;
        stroke_=sc2k::sim::EditRequest{*tool,lastPick_->x,lastPick_->y,false,level,view.underground};
        if (*tool!=EditTool::Trees && *tool!=EditTool::Water) theApp.PlayEffect(508);
        ApplyStroke();
    }
    else if (palette_.Selected() == 16) OnQueryTile();
    else if (palette_.Selected() == 21) {
        theApp.PlayEffect(505);
        CRect client;
        GetClientRect(&client);
        if (point == client.CenterPoint()) return;
        navigation_.Pan(client.Width()/2-point.x,client.Height()/2-point.y);
        Changed();
    }
}

void CSimcityView::ApplyStroke()
{
    stroke_->x=lastPick_->x;
    stroke_->y=lastPick_->y;
    stroke_->overrideProtection=(::GetKeyState(VK_MENU)&0x8000)!=0;
    static_cast<CSimcityDoc*>(GetDocument())->CommitEdit(*stroke_);
    if (stroke_) Invalidate(FALSE);
}

void CSimcityView::UpdateDragEnd(CPoint point)
{
    SelectTile(point);
    if (!lastPick_) return;
    if (auto* site=std::get_if<sc2k::sim::FacilitySite>(&*preview_)) {
        site->x=lastPick_->x;
        site->y=lastPick_->y;
    } else if (auto* zone=std::get_if<sc2k::sim::ZoneDrag>(&*preview_)) {
        if (lastPick_->x==zone->endX && lastPick_->y==zone->endY) return;
        zone->endX=lastPick_->x;
        zone->endY=lastPick_->y;
        zone->moved=true;
    } else {
        auto& route=std::get<sc2k::sim::TransportDrag>(*preview_);
        if (lastPick_->x==route.endX && lastPick_->y==route.endY) return;
        route.endX=lastPick_->x;
        route.endY=lastPick_->y;
    }
    Invalidate(FALSE);
}

void CSimcityView::OnLButtonUp(UINT flags, CPoint point)
{
    if (paintTile_ && GetCapture()==this) ReleaseCapture();
    if (preview_ && GetCapture()==this) {
        UpdateDragEnd(point);
        auto drag=*preview_;
        ReleaseCapture();
        if (!(flags & MK_SHIFT)) {
            auto& doc=*static_cast<CSimcityDoc*>(GetDocument());
            using namespace sc2k::sim;
            auto* road=std::get_if<TransportDrag>(&drag);
            if (!road || ConfirmTransport(doc,*road)) {
                const auto result=doc.CommitDrag(drag);
                const auto* site=std::get_if<FacilitySite>(&drag);
                if (result.status==EditStatus::Committed && site && site->kind==FacilityKind::Stadium)
                    NameTeam(doc,site->x,site->y);
            }
        }
    }
    if (stroke_ && GetCapture()==this) ReleaseCapture();
    CView::OnLButtonUp(flags,point);
}

void CSimcityView::OnContextMenu(CWnd*, CPoint screen)
{
    if (dragging_ || preview_ || stroke_ || static_cast<CSimcityDoc*>(GetDocument())->EditingMap()) return;
    if (screen == CPoint(-1,-1)) {
        if (!lastPick_) return;
        const auto& city=static_cast<CSimcityDoc*>(GetDocument())->City();
        const int x=lastPick_->x,y=lastPick_->y,i=x*128+y;
        const auto p=sc2k::render::MapRenderer::Project(x,y,city.altm[i],city.xter[i],navigation_.Viewport());
        screen=CPoint(int(p.x),int(p.y));
        ClientToScreen(&screen);
    } else {
        auto point = screen;
        ScreenToClient(&point);
        SelectTile(point);
    }
    if (!lastPick_) return;
    CMenu menu;
    if (!menu.LoadMenu(IDR_TILE_SHORTCUT)) return;
    auto* popup = menu.GetSubMenu(0);
    if (!popup) return;
    const auto tile=*lastPick_;
    const auto view=navigation_.Viewport();
    auto anchor=screen;
    ScreenToClient(&anchor);
    for (int i = 0; i < popup->GetMenuItemCount(); ++i)
        if (popup->GetMenuItemID(i) != ID_QUERY_TILE && popup->GetMenuItemID(i)!=ID_CENTER_TILE &&
            !(popup->GetMenuItemID(i)==ID_BULLDOZE_TILE && view.dataLayer==sc2k::render::DataLayer::Off))
            popup->EnableMenuItem(i, MF_BYPOSITION | MF_GRAYED);
    const auto command = ::TrackPopupMenu(popup->GetSafeHmenu(), TPM_RIGHTBUTTON | TPM_RETURNCMD |
        TPM_NONOTIFY, screen.x, screen.y, 0, GetSafeHwnd(), nullptr);
    if (command==ID_CENTER_TILE) {
        theApp.PlayEffect(505);
        CRect r;
        GetClientRect(&r);
        navigation_.Pan(r.Width()/2-anchor.x,r.Height()/2-anchor.y);
        Changed();
    }
    if (command == ID_QUERY_TILE) OnQueryTile();
    if (command == ID_BULLDOZE_TILE)
        static_cast<CSimcityDoc*>(GetDocument())->CommitEdit(
            {sc2k::sim::EditTool::Clear,tile.x,tile.y,false,0,view.underground,(::GetKeyState(VK_MENU)&0x8000)!=0});
}

void CSimcityView::OnMButtonDown(UINT, CPoint point)
{
    if (stroke_ || preview_ || paintTile_) return;
    SetFocus();
    SetCapture();
    dragging_ = true;
    dragPoint_ = point;
}

void CSimcityView::OnMButtonUp(UINT, CPoint)
{
    if (!dragging_) return;
    dragging_ = false;
    if (GetCapture() == this) ReleaseCapture();
}

void CSimcityView::OnMouseLeave()
{
    if (hover_) {
        hover_.reset();
        Invalidate(FALSE);
    }
}

void CSimcityView::OnMouseMove(UINT flags, CPoint point)
{
    if (paintTile_ && GetCapture()==this) {
        auto* doc=static_cast<CSimcityDoc*>(GetDocument());
        if (!(flags&MK_LBUTTON) || !doc->EditingMap()) ReleaseCapture();
        else if (editor_.Brush()==sc2k::sim::MapBrush::Stretch) {
            int height=std::clamp<int>(paintHeight_+(paintY_-point.y)/8,0,31);
            auto [x,y]=*paintTile_;
            if (height!=(doc->City().altm[x*128+y]&31)) doc->Paint(editor_.Brush(),x,y,height);
        } else if (auto tile=PickTile(point);tile && (tile->x!=paintTile_->x || tile->y!=paintTile_->y)) {
            paintTile_=tile;
            doc->Paint(editor_.Brush(),tile->x,tile->y,paintHeight_);
        }
    }
    if (!dragging_ && !stroke_ && !preview_) {
        const auto picked=(flags&MK_SHIFT) ? std::nullopt : PickTile(point);
        const bool clear=(flags&MK_CONTROL)!=0;
        if (picked && !hover_) {
            TRACKMOUSEEVENT event{sizeof(event),TME_LEAVE,m_hWnd,0};
            ::TrackMouseEvent(&event);
        }
        if (bool(picked)!=bool(hover_) || (picked && (picked->x!=hover_->x ||
                picked->y!=hover_->y || clear!=hoverClear_))) {
            hover_=picked;
            hoverClear_=clear;
            Invalidate(FALSE);
        }
    }
    if (preview_ && GetCapture()==this) {
        if (!(flags & MK_LBUTTON) || (flags & MK_SHIFT)) ReleaseCapture();
        else UpdateDragEnd(point);
    }
    if (stroke_ && GetCapture()==this) {
        using sc2k::sim::EditTool;
        if (!(flags & MK_LBUTTON) || stroke_->underground!=navigation_.Viewport().underground ||
            navigation_.Viewport().dataLayer!=sc2k::render::DataLayer::Off)
            ReleaseCapture();
        else if (!(flags & MK_SHIFT)) {
            SelectTile(point);
            const bool brush=stroke_->tool==EditTool::Trees || stroke_->tool==EditTool::Water;
            if (!lastPick_) {
                if (!brush) ReleaseCapture();
            } else if (brush || lastPick_->x!=stroke_->x || lastPick_->y!=stroke_->y) ApplyStroke();
        }
    }
    if (dragging_ && GetCapture() == this) {
        navigation_.Pan(point.x - dragPoint_.x, point.y - dragPoint_.y);
        dragPoint_ = point;
        Changed();
    }
    CView::OnMouseMove(flags, point);
}

void CSimcityView::OnCaptureChanged(CWnd* window)
{
    paintTile_.reset();
    if (preview_) {
        preview_.reset();
        Invalidate(FALSE);
    }
    theApp.EndTerrainSound();
    if (stroke_) Invalidate(FALSE);
    stroke_.reset();
    dragging_ = false;
    CView::OnCaptureChanged(window);
}

#endif // WIN32 && SIMCITY2K_WIN32_MFC
