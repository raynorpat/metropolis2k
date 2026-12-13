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
        for (int i=0;i<9;++i) {
            if (i) ImGui::SameLine(0,0);
            auto pos=ImGui::GetCursorScreenPos();
            ImGui::PushID(i);
            if (ImGui::InvisibleButton("tab",{28,30})) {
                group=i;
                mode=mapGroups[i];
                Layer(city,map);
            }
            if (tabs) Blit(tabs.get(),{pos.x+1,pos.y+2},26*i,26,std::min(26,tabs->h));
            Edge(pos,28,30,i==group);
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s",String(327+mapGroups[i]));
            ImGui::PopID();
        }
        const int turns=city.view.Viewport().turns;
        auto pixels=Overview(city.session.City(),turns,mode);
        auto p=ImGui::GetCursorScreenPos();
        auto* d=ImGui::GetWindowDrawList();
        for (int y=0;y<128;++y) for (int x=0;x<128;) {
            auto color=pixels[128*y+x];
            int end=x+1;
            while (end<128 && pixels[128*y+end]==color) ++end;
            d->AddRectFilled({p.x+2*x,p.y+2*y},{p.x+2*end,p.y+2*y+2},color);
            x=end;
        }
        Edge(p,256,256,true);
        if (ImGui::InvisibleButton("Overview",{256,256})) {
            auto mouse=ImGui::GetIO().MousePos;
            int x=int(mouse.x-p.x)/2,y=int(mouse.y-p.y)/2;
            for (int i=0;i<turns;++i) { int old=x; x=127-y; y=old; }
            if (x>=0 && x<128 && y>=0 && y<128) {
                auto& model=city.session.City();
                auto& view=city.view.Viewport();
                auto pt=render::MapRenderer::Project(x,y,model.altm[x*128+y],model.xter[x*128+y],view);
                city.view.Pan(map.Width()/2-int(pt.x),map.Height()/2-int(pt.y));
                map.Invalidate();
            }
        }
        if (ImGui::BeginListBox("##layers",{-1,70})) {
            for (int i=mapGroups[group];i<mapGroups[group+1];++i)
                if (ImGui::Selectable(String(327+i),mode==i)) { mode=i; Layer(city,map); }
            ImGui::EndListBox();
        }
        if (ImGui::Checkbox("Show City In Window",&apply)) Layer(city,map);
    }

    void Population(const sim::SimulationState& s)
    {
        auto& demo=s.demographics;
        float bars[20]{};
        for (int i=0;i<20;++i) {
            auto& g=demo.cohorts[i];
            if (!g.population || !s.census.population) continue;
            bars[i]=demographic==0?100.f*g.population/s.census.population:
                    demographic==1?float(g.supportTotalB)/g.population:float(g.supportTotalA)/g.population;
        }
        ImGui::TextUnformatted(demographic==0?"Age distribution":demographic==1?"Health by age":"Education by age");
        ImGui::PlotHistogram("##ages",bars,20,0,nullptr,0,FLT_MAX,{360,180});
        ImGui::Text("0               20                40                60                80          100");
        ImGui::Text("Population %u      Work force %u%%",s.census.population,demo.selectedPopulationPercent);
        ImGui::RadioButton("Population",&demographic,0); ImGui::SameLine();
        ImGui::RadioButton("Health",&demographic,1); ImGui::SameLine();
        ImGui::RadioButton("Education",&demographic,2);
    }

    void Neighbors(City& city)
    {
        auto& s=city.session.State();
        auto& region=s.regionalDemand;
        ImGui::Text("National population %u,000      GNP %u      Federal rate %d%%",
                    region.quantityA,region.quantityB,short(region.controlA));
        auto p=ImGui::GetCursorScreenPos();
        ImGui::Dummy({420,255});
        auto* d=ImGui::GetWindowDrawList();
        d->AddRectFilled(p,{p.x+420,p.y+255},IM_COL32(90,142,109,255));
        constexpr int cols[]={1,-1,-1,1,0},rows[]={1,1,-1,-1,0};
        for (int i=0;i<5;++i) {
            auto& n=region.neighbours[(i+s.controls.rotation+city.view.Viewport().turns)&3];
            const char* name=i==4?city.session.City().name.c_str():n.kind?String(547+n.kind):"Ocean";
            ImVec2 pos{p.x+210+100*cols[i],p.y+117+50*rows[i]};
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
                constexpr float scale=100.f/64;
                for (int y=0;y<64;++y) {
                    int half=2*std::min(y+1,64-y);
                    Blit(terrain.get(),{pos.x-half*scale,pos.y+(y-32)*scale},
                         64-half,2*half,1,false,64*frame+y,scale);
                }
            }
            auto label=[&](const char* text,float y) {
                float x=pos.x-ImGui::CalcTextSize(text).x/2;
                d->AddText({x+1,pos.y+y+1},ink,text);
                d->AddText({x,pos.y+y},white,text);
            };
            if (!ocean) label(std::to_string(pop).c_str(),4);
            label(name,19);
        }
    }

    void Graphs(const sim::SimulationState& s)
    {
        constexpr ImU32 colors[]={ink,IM_COL32(0,150,0,255),navy,IM_COL32(160,160,0,255),
            IM_COL32(220,0,0,255),IM_COL32(130,50,130,255),IM_COL32(0,130,180,255),shade};
        int start=range==0?0:range==1?12:32, count=range==0?12:20;
        auto p=ImGui::GetCursorScreenPos();
        auto* list=ImGui::GetWindowDrawList();
        ImGui::Dummy({480,192});
        list->AddRectFilled(p,{p.x+480,p.y+192},white);
        for (int i=1;i<8;++i) list->AddLine({p.x,p.y+i*24},{p.x+480,p.y+i*24},face);
        for (int i=0;i<16;++i) if (series&(1<<i)) {
            auto& row=s.graphHistory[i];
            float hi=1,lo=0;
            for (int j=0;j<count;++j) { hi=std::max(hi,float(row[start+j])); lo=std::min(lo,float(row[start+j])); }
            ImVec2 last;
            for (int j=0;j<count;++j) {
                ImVec2 point{p.x+479-478.f*j/(count-1),p.y+190-188*(row[start+j]-lo)/(hi-lo)};
                if (j) list->AddLine(last,point,colors[i%8],1.5f);
                last=point;
            }
        }
        Edge(p,480,192,true);
        if (ImGui::BeginTable("series",4)) {
            for (int i=0;i<16;++i) {
                ImGui::TableNextColumn();
                ImGui::PushStyleColor(ImGuiCol_CheckMark,colors[i%8]);
                ImGui::CheckboxFlags(GraphName(i),&series,1<<i);
                ImGui::PopStyleColor();
                if (ImGui::IsItemHovered()) ImGui::SetTooltip("%d",s.graphHistory[i][start]);
            }
            ImGui::EndTable();
        }
        ImGui::RadioButton("1 Year",&range,0); ImGui::SameLine();
        ImGui::RadioButton("10 Years",&range,1); ImGui::SameLine();
        ImGui::RadioButton("100 Yrs",&range,2);
    }

    void Industries(City& city)
    {
        const auto& s=city.session.State();
        float total=0,peak=1;
        for (auto& sector:s.industries) {
            total+=sector.quantity;
            peak=std::max(peak,std::abs(float(sector.smoothedDemand)));
        }
        for (int i=0;i<11;++i) {
            auto& v=s.industries[i];
            ImGui::PushID(i);
            if (sectors) {
                Blit(sectors.get(),ImGui::GetCursorScreenPos(),0,14,14,false,14*i);
                ImGui::Dummy({14,14});
                ImGui::SameLine();
            }
            ImGui::TextUnformatted(String(422+i)); ImGui::SameLine(140);
            if (industry==1) {
                int tax=v.taxRatePercent;
                ImGui::SetNextItemWidth(230);
                if (ImGui::SliderInt("##rate",&tax,0,20,"%d%%")) {
                    sim::BudgetDraft draft(s);
                    if (draft.SetIndustryTax(i,tax,ImGui::GetIO().KeyAlt) && city.session.CommitBudget(draft))
                        city.changed=true;
                    ImGui::PopID();
                    break;
                }
            } else if (industry==0) ImGui::ProgressBar(v.quantity/std::max(1.f,total),{230,16});
            else {
                auto p=ImGui::GetCursorScreenPos();
                ImGui::Dummy({230,16});
                auto d=ImGui::GetWindowDrawList();
                float offset=110*v.smoothedDemand/peak;
                d->AddRectFilled({p.x+115+std::min(offset,0.f),p.y},{p.x+115+std::max(offset,0.f),p.y+16},
                                 offset>=0?navy:IM_COL32(160,0,0,255));
                d->AddLine({p.x+115,p.y},{p.x+115,p.y+16},ink);
            }
            ImGui::PopID();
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
            if (!i) ImGui::SetNextWindowSize({274,0});
            if (ImGui::Begin(names[i],&open[i],ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoCollapse)) {
                switch (i) {
                case 0: OverviewWindow(city,map); break;
                case 1: Population(city.session.State()); break;
                case 2: Neighbors(city); break;
                case 3: Graphs(city.session.State()); break;
                case 4: Industries(city); break;
                }
            }
            ImGui::End();
        }
    }
};
}
