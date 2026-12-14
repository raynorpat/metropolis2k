#pragma once
#include "Classic.h"
#include "Map.h"
#include "sim/Budget.h"

namespace sc2k::sdl {
using render::DataLayer;
constexpr int mapGroups[]={0,2,5,6,7,9,12,13,14,18};
constexpr DataLayer mapLayers[]={
    DataLayer::Off,DataLayer::Off,DataLayer::Off,DataLayer::Off,DataLayer::Traffic,
    DataLayer::Power,DataLayer::Water,DataLayer::Population,DataLayer::GrowthTrend,
    DataLayer::Crime,DataLayer::Police,DataLayer::Off,DataLayer::Pollution,
    DataLayer::LandValue,DataLayer::Fire,DataLayer::Off,DataLayer::Off,DataLayer::Off
};

// Same thresholds, filters and rotation as the Win32 owner-drawn overview.
inline std::vector<ImU32> Overview(const sim::CityModel& city,int turns,int mapMode_)
{
    auto layer_=mapLayers[mapMode_];
    const auto legend=sc2k::render::Legend(layer_);
    constexpr std::uint32_t colors[]={0xe3e5cf,0xc3daa0,0x8bb678,0x499c77,0x35809a,0x515ea3,0x963f79,0xc23932,0xf59e22};
    std::vector<std::uint32_t> pixels(128*128);
    for (int y=0;y<128;++y) for (int x=0;x<128;++x) {
        const int i=x*128+y;
        const auto b=city.xbld[i];
        const std::uint32_t terrain=(city.xbit[i]&4) ? 0x0000cd : b>=6 && b<=12 ? 0x00dd00 : 0x805532;
        std::uint32_t color=b>=14 ? 0x000000 : terrain;
        if (mapMode_==1) {
            constexpr std::uint32_t zones[]={0,0x60ca50,0x00aa00,0x65acff,0x1855df,0xffee80,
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
        for (int turn=0;turn<turns;++turn) {
            const int old=col;
            col=row;
            row=127-old;
        }
        pixels[row*128+col]=IM_COL32(color>>16,(color>>8)&255,color&255,255);
    }
    return pixels;
}

struct Information {
    Surface terrain{nullptr,SDL_DestroySurface};
    Surface sectors=ControlBitmap("178.bmp");
    Surface tabs=Bitmap(SC2K_TABS);
    bool open[5]{};
    int mode=0,group=0,range=0,demographic=0,industry=0;
    bool apply=false;
    int series=15;

    void Layer(City& city,Map& map)
    {
        city.view.SetDataLayer(apply?mapLayers[mode]:DataLayer::Off);
        map.Invalidate();
    }
    void OverviewWindow(City& city,Map& map)
    {
        // Move the selected tab row next to the page, like the multiline MFC control.
        int selected=group/3;
        for (int row=0;row<3;++row) for (int col=0;col<3;++col) {
            int i=3*((selected+row+1)%3)+col;
            if (col) ImGui::SameLine(0,0);
            auto pos=ImGui::GetCursorScreenPos();
            ImGui::PushID(i);
            if (ImGui::InvisibleButton("tab",{70,23})) {
                group=i;
                mode=mapGroups[i];
                Layer(city,map);
            }
            if (tabs) Blit(tabs.get(),{pos.x+22,pos.y+1},26*i,26,20);
            Edge(pos,70,23);
            if (i==group) ImGui::GetWindowDrawList()->AddLine({pos.x,pos.y+22},{pos.x+69,pos.y+22},face,2);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s",String(327+mapGroups[i]));
            ImGui::PopID();
        }
        ImGui::Spacing();
        ImGui::Dummy({1,10});
        ImGui::SetCursorPosX(19);
        const int turns=city.view.Viewport().turns;
        auto pixels=Overview(city.session.City(),turns,mode);
        auto p=ImGui::GetCursorScreenPos();
        auto* d=ImGui::GetWindowDrawList();
        for (int y=0;y<128;++y) for (int x=0;x<128;) {
            auto color=pixels[128*y+x];
            int end=x+1;
            while (end<128 && pixels[128*y+end]==color) ++end;
            d->AddRectFilled({p.x+x*3/2,p.y+y*3/2},{p.x+end*3/2,p.y+(y+1)*3/2},color);
            x=end;
        }
        Edge(p,192,192,true);
        if (ImGui::InvisibleButton("Overview",{192,192})) {
            auto mouse=ImGui::GetIO().MousePos;
            int x=int(mouse.x-p.x)*2/3,y=int(mouse.y-p.y)*2/3;
            for (int i=0;i<turns;++i) { int old=x; x=127-y; y=old; }
            if (x>=0 && x<128 && y>=0 && y<128) {
                auto& model=city.session.City();
                auto& view=city.view.Viewport();
                auto pt=render::MapRenderer::Project(x,y,model.altm[x*128+y],model.xter[x*128+y],view);
                city.view.Pan(map.Width()/2-int(pt.x),map.Height()/2-int(pt.y));
                map.Invalidate();
            }
        }
        ImGui::SetCursorPosX(48);
        ImGui::PushStyleColor(ImGuiCol_Header,IM_COL32(0,110,195,255));
        if (ImGui::BeginListBox("##layers",{136,65})) {
            for (int i=mapGroups[group];i<mapGroups[group+1];++i) {
                bool selected=mode==i;
                if (selected) ImGui::PushStyleColor(ImGuiCol_Text,white);
                if (ImGui::Selectable(String(327+i),selected)) { mode=i; Layer(city,map); }
                if (selected) ImGui::PopStyleColor();
            }
            ImGui::EndListBox();
        }
        ImGui::PopStyleColor();
        ImGui::Spacing();
        if (ImGui::Checkbox("Show City In Window",&apply)) Layer(city,map);
    }

    // Pixel-aligned strokes keep the SDL software backend from dropping
    // portions of thin lines when it rasterizes ImGui triangles.
    static void Stroke(ImVec2 a,ImVec2 b,ImU32 color)
    {
        auto* d=ImGui::GetWindowDrawList();
        int x=int(a.x),y=int(a.y),endX=int(b.x),endY=int(b.y);
        int dx=std::abs(endX-x),dy=-std::abs(endY-y),err=dx+dy;
        for (;;) {
            d->AddRectFilled({float(x),float(y)},{float(x+1),float(y+1)},color);
            if (x==endX && y==endY) break;
            int e=2*err;
            if (e>=dy) { err+=dy; x+=x<endX?1:-1; }
            if (e<=dx) { err+=dx; y+=y<endY?1:-1; }
        }
    }

    static void Frame(ImVec2 a,ImVec2 b)
    {
        auto* d=ImGui::GetWindowDrawList();
        d->AddRectFilled(a,{b.x,a.y+1},ink);
        d->AddRectFilled(a,{a.x+1,b.y},ink);
        d->AddRectFilled({b.x-1,a.y},b,ink);
        d->AddRectFilled({a.x,b.y-1},b,ink);
    }

    static void Label(float x,float y,const std::string& text,ImU32 color=ink,float align=.5f)
    {
        float left=x-align*ImGui::CalcTextSize(text.c_str()).x;
        ImGui::GetWindowDrawList()->AddText({left,y},color,text.c_str());
    }

    void Population(const sim::SimulationState& s)
    {
        auto& demo=s.demographics;
        auto p=ImGui::GetCursorScreenPos();
        auto* d=ImGui::GetWindowDrawList();
        ImGui::Dummy({282,194});
        const float x=p.x+34,y=p.y+21;
        unsigned stat=demographic==0?demo.selectedPopulationPercent:
                      demographic==1?demo.selectedSupportAverageB:demo.selectedSupportAverageA;
        Label(x+246,p.y,std::string("Work Force ")+(demographic?String(415+demographic):"%")+" "+std::to_string(stat),ink,1);
        Frame({x,y},{x+246,y+139});
        for (int i=0;i<20;++i) {
            auto& g=demo.cohorts[i];
            std::uint64_t units=0;
            if (g.population && s.census.population) {
                if (!demographic) units=std::max<std::uint64_t>(1,600ULL*g.population/s.census.population);
                else if (demographic==1) units=g.supportTotalB/g.population;
                else units=15ULL*g.supportTotalA/(25ULL*g.population);
            }
            float h=float(std::min<std::uint64_t>(90,units)*138/90);
            float left=x+(2*i+1)*246/40-3;
            if (h) d->AddRectFilled({left,y+139-h},{left+6,y+139},ink);
            if (h>2) d->AddRectFilled({left+2,y+141-h},{left+4,y+139},IM_COL32(0,200,65,255));
            if (!(i%2)) Label(x+i*246/20,y+140,std::to_string(5*i));
        }
        int ticks=demographic?6:3;
        for (int i=0;i<=ticks;++i)
            Label(x-2,y+132-i*139/ticks,std::to_string(i*(demographic==0?5:demographic==1?15:25))+
                  (demographic?"":"%"),ink,1);
        for (int dx:{49,135}) Stroke({x+dx,y+4},{x+dx,y+139},navy);
        Stroke({x+49,y+4},{x+135,y+4},navy);
        Stroke({x+92,y-8},{x+92,y+4},navy);
        Label(x+123,y+157,"Resident Age");
        ImGui::SetCursorPosX(35);
        ImGui::RadioButton("Population",&demographic,0); ImGui::SameLine();
        ImGui::RadioButton("Health",&demographic,1); ImGui::SameLine();
        ImGui::RadioButton("Education",&demographic,2);
    }

    void Neighbors(City& city)
    {
        auto& s=city.session.State();
        auto& region=s.regionalDemand;
        auto p=ImGui::GetCursorScreenPos();
        ImGui::Dummy({220,189});
        auto* d=ImGui::GetWindowDrawList();
        d->PushClipRect(p,{p.x+220,p.y+189},true);
        d->AddRectFilled(p,{p.x+220,p.y+189},IM_COL32(71,36,13,255));
        constexpr int cols[]={1,-1,-1,1,0},rows[]={1,1,-1,-1,0};
        for (int i=0;i<5;++i) {
            auto& n=region.neighbours[(i+s.controls.rotation+city.view.Viewport().turns)&3];
            const char* name=i==4?city.session.City().name.c_str():n.kind?String(547+n.kind):"Ocean";
            ImVec2 pos{p.x+110+69*cols[i],p.y+74+38*rows[i]};
            unsigned pop=n.quantityA;
            if (i==4) {
                auto& counts=s.buildingTileCounts;
                int arcs=(counts[251]+counts[252]+counts[253]+counts[254])/16;
                pop=s.census.population+s.feedback.native004B20C4+20000u*std::max(0,arcs-140);
            }
            const bool ocean=i<4 && !pop;
            int frame=ocean?0:pop<2000?1:pop<10000?2:pop<50000?3:pop<100000?4:5;
            if (terrain) {
                // NEIGHBOR.BMP stores seven diamonds in a vertical strip.
                constexpr float scale=69.f/64;
                for (int y=0;y<64;++y) {
                    int half=2*std::min(y+1,64-y);
                    Blit(terrain.get(),{pos.x-half*scale,pos.y+(y-32)*76.f/64},
                         64-half,2*half,1,false,64*frame+y,scale,76.f/64);
                }
            }
            auto label=[&](const char* text,float y) {
                float x=pos.x-ImGui::CalcTextSize(text).x/2;
                d->AddText({x+1,pos.y+y+1},ink,text);
                d->AddText({x,pos.y+y},white,text);
            };
            if (!ocean) label(std::to_string(pop).c_str(),-3);
            label(name,12);
        }
        auto total="Nat. Pop: "+std::to_string(region.quantityA)+"000";
        Label(p.x+111,p.y+163,total);
        Label(p.x+110,p.y+162,total,white);
        d->PopClipRect();
    }

    void Graphs(City& city)
    {
        auto& s=city.session.State();
        auto date=city.session.Calendar();
        constexpr const char* months[]={"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
        constexpr ImU32 colors[]={ink,IM_COL32(0,150,0,255),navy,IM_COL32(160,160,0,255),
            IM_COL32(160,24,35,255),IM_COL32(125,68,0,255),IM_COL32(12,126,126,255),IM_COL32(100,20,120,255),
            IM_COL32(242,100,0,255),IM_COL32(55,163,232,255),IM_COL32(186,39,124,255),IM_COL32(75,84,22,255),
            IM_COL32(222,24,20,255),IM_COL32(92,54,132,255),IM_COL32(32,113,99,255),IM_COL32(28,28,28,255)};
        int start=range==0?0:range==1?12:32, count=range==0?12:20;
        auto p=ImGui::GetCursorScreenPos();
        auto* d=ImGui::GetWindowDrawList();
        ImGui::Dummy({412,201});
        d->AddRectFilled(p,{p.x+412,p.y+189},white);
        Frame(p,{p.x+412,p.y+189});
        Stroke({p.x,p.y+169},{p.x+412,p.y+169},ink);
        for (int y=0;y<169;y+=5) d->AddRectFilled({p.x+338,p.y+y},{p.x+339,p.y+y+2},ink);
        auto x=[&](int j){return p.x+338-j*337/(count-1);};
        for (int j=0;j<count;j+=range?4:1) {
            std::string tick=range?std::to_string(int(date.year)-(range==1?j/2:5*j)):months[(date.month+12-j)%12];
            Label(std::max(x(j)+4,p.x+13),p.y+172,tick);
        }
        std::int64_t shared=1;
        for (int i=0;i<4;++i) if (series&(1<<i))
            for (int j=0;j<count;++j) shared=std::max<std::int64_t>(shared,s.graphHistory[i][start+j]);
        shared+=shared/10;
        std::vector<std::pair<int,int>> notes;
        for (int i=0;i<16;++i) if (series&(1<<i)) {
            auto& row=s.graphHistory[i];
            std::int64_t hi=s.graphMaxima?std::max(1,int((*s.graphMaxima)[i])):1,lo=0;
            for (int j=0;j<count;++j) {
                hi=std::max<std::int64_t>(hi,row[start+j]);
                lo=std::min<std::int64_t>(lo,row[start+j]);
            }
            if (i<4) hi=shared;
            ImVec2 last;
            for (int j=0;j<count;++j) {
                int y=2+int((hi-row[start+j])*165/(hi-lo));
                ImVec2 point{x(j),p.y+y};
                if (j) Stroke(last,point,colors[i]);
                else notes.emplace_back(y,i);
                last=point;
            }
        }
        std::sort(notes.begin(),notes.end());
        int spacing=std::min(16,167/std::max(1,int(notes.size())));
        int low=spacing/2+1,high=168-spacing/2-spacing*(int(notes.size())-1);
        for (auto [y,i]:notes) {
            int mid=std::clamp(y,low,high);
            Label(p.x+342,p.y+mid-7,std::string(GraphName(i),1)+":"+std::to_string(s.graphHistory[i][start]),colors[i],0);
            low=mid+spacing;
            high+=spacing;
        }
        float columns[]={0,79,153,239,344};
        auto base=ImGui::GetCursorScreenPos();
        for (int i=0;i<16;++i) {
            ImGui::SetCursorScreenPos({base.x+columns[i/4],base.y+17*(i%4)});
            ImGui::CheckboxFlags(GraphName(i),&series,1<<i);
            if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayNormal)) ImGui::SetTooltip("%d",s.graphHistory[i][start]);
        }
        constexpr const char* ranges[]={"1 Year","10 Years","100 Yrs"};
        for (int i=0;i<3;++i) {
            ImGui::SetCursorScreenPos({base.x+columns[4],base.y+18*i});
            ImGui::RadioButton(ranges[i],&range,i);
        }
    }

    void Industries(City& city)
    {
        const auto& s=city.session.State();
        std::int64_t total=0,peak=1,largest=1;
        for (auto& sector:s.industries) {
            total+=sector.quantity;
            largest=std::max<std::int64_t>(largest,sector.quantity);
            peak=std::max<std::int64_t>(peak,std::abs(int(sector.smoothedDemand)));
        }
        auto p=ImGui::GetCursorScreenPos();
        auto* d=ImGui::GetWindowDrawList();
        ImGui::InvisibleButton("sectors",{238,205});
        Frame({p.x+136,p.y},{p.x+238,p.y+205});
        for (int i=0;i<11;++i) {
            auto& v=s.industries[i];
            int top=i*205/11,bottom=(i+1)*205/11;
            auto value=industry==0?(total?100LL*v.quantity/total:0):industry==1?int(v.taxRatePercent):int(v.smoothedDemand);
            auto scale=industry==0?std::max<std::int64_t>(1,100*largest/std::max<std::int64_t>(1,total)):industry==1?20:peak;
            int origin=industry==2?187:136;
            int end=origin+int(value*(238-origin)/scale);
            d->AddRectFilled({p.x+std::min(origin,end),p.y+top+2},{p.x+std::max(origin,end),p.y+bottom-2},
                             value<0?IM_COL32(185,60,50,255):navy);
            float middle=p.y+(top+bottom)/2;
            auto name=String(422+i);
            Label(p.x,middle-7,name,ink,0);
            float left=ImGui::CalcTextSize(name).x+3;
            if (left<116) Stroke({p.x+left,middle},{p.x+116,middle},navy);
            if (sectors) Blit(sectors.get(),{p.x+119,middle-7},0,14,14,false,14*i);
            auto mouse=ImGui::GetIO().MousePos;
            if (ImGui::IsItemHovered() && mouse.y>=p.y+top && mouse.y<p.y+bottom) {
                ImGui::SetTooltip("%lld%s",static_cast<long long>(value),industry==2?"":"%");
                if (industry==1 && mouse.x>=p.x+136 && ImGui::IsMouseClicked(0)) {
                    int tax=std::clamp(int((mouse.x-p.x-136)*20/101+.5f),0,20);
                    sim::BudgetDraft draft(s);
                    if (draft.SetIndustryTax(i,tax,ImGui::GetIO().KeyAlt) && city.session.CommitBudget(draft))
                        city.changed=true;
                    break;
                }
            }
        }
        ImGui::RadioButton("Ratios",&industry,0); ImGui::SameLine();
        ImGui::RadioButton("Tax Rates",&industry,1); ImGui::SameLine();
        ImGui::RadioButton("Demand",&industry,2);
    }

    void Draw(City& city,Map& map)
    {
        constexpr const char* names[]={"City Map","Population","SimNation","Graph Window","City Industry"};
        for (int i=0;i<5;++i) if (open[i]) {
            ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(),ImGuiCond_Appearing,{.5f,.5f});
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,i==2?ImVec2(0,0):ImVec2(8,6));
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,ImVec2(4,7));
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,ImVec2(5,i==0?1.f:4.f));
            if (!i) ImGui::SetNextWindowSize({232,0});
            if (ImGui::Begin(names[i],&open[i],ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoCollapse)) {
                ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,ImVec2(2,0));
                switch (i) {
                case 0: OverviewWindow(city,map); break;
                case 1: Population(city.session.State()); break;
                case 2: Neighbors(city); break;
                case 3: Graphs(city); break;
                case 4: Industries(city); break;
                }
                ImGui::PopStyleVar();
            }
            ImGui::End();
            ImGui::PopStyleVar(3);
        }
    }
};
}
