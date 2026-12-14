#pragma once
#include "City.h"
#include "Classic.h"
#include "sim/MapLabel.h"
#include "sim/FacilityEdits.h"
#include "sim/TransportEdits.h"
#include "sim/Zoning.h"
#include "imgui.h"
#include <variant>
#include <algorithm>

namespace sc2k::sdl {
using Tile=render::MapTile;
using Tool=std::variant<std::monostate,sim::EditTool,sim::TransportTool,sim::FacilityKind,int>;

class Map {
    render::Dib dib_;
    std::unique_ptr<SDL_Texture,decltype(&SDL_DestroyTexture)> texture_{nullptr,SDL_DestroyTexture};
    std::vector<std::uint32_t> rgba_;
    std::optional<Tile> anchor_;
    ImVec2 origin_{};
    bool dirty_=true;
public:
    Tool tool;
    int action=21;
    int targetHeight=0,stretch=0;
    std::optional<sim::TransportDrag> pending;
    void Finish(City& city,sim::EditResult result)
    {
        if (result.status==sim::EditStatus::Committed) {
            city.changed=dirty_=true;
            message="Cost  $"+std::to_string(result.charge);
            Audio::Effect(result.removalSound?result.removalSound:500);
        } else {
            message=result.status==sim::EditStatus::InsufficientFunds?"Insufficient funds":"Cannot build here";
            Audio::Effect(501);
        }
    }

    std::optional<int> clicked;
    unsigned dispatchNotice=0;
    bool visible[4]={true,true,true,true};
    std::optional<Tile> selection;
    std::string message;
    bool drawn=false;
    bool CheckFrame(SDL_Renderer* renderer) const
    {
        // Sample both halves of the actual SDL output, away from the tile cursor.
        if (!drawn) return false;
        for (int x:{dib_.Width()/4,3*dib_.Width()/4}) {
            const int y=dib_.Height()/2;
            SDL_Rect region{int(origin_.x)+x,int(origin_.y)+y,1,1};
            auto* surface=SDL_RenderReadPixels(renderer,&region);
            if (!surface) return false;
            Uint8 r,g,b,a;
            const bool ok=SDL_ReadSurfacePixel(surface,0,0,&r,&g,&b,&a);
            SDL_DestroySurface(surface);
            if (!ok || (rgba_[y*dib_.Width()+x]&0xffffff)!=((r<<16)|(g<<8)|b)) return false;
        }
        return true;
    }
    int Width() const { return dib_.Width(); }
    int Height() const { return dib_.Height(); }
    void Invalidate() { dirty_=true; }
    void Reset() { dirty_=true; selection.reset(); anchor_.reset(); tool={}; action=21; clicked.reset(); dispatchNotice=0; message.clear(); }

    void Apply(City& city,Tile a,Tile b)
    {
        using namespace sim;
        auto& session=city.session;
        selection=b;
        targetHeight=session.City().altm[a.x*128+a.y]&31;
        stretch=a.y-b.y;
        if (!tool.index()) {
            if (action==21) {
                auto point=render::MapRenderer::Project(b.x,b.y,session.City().altm[b.x*128+b.y],
                    session.City().xter[b.x*128+b.y],city.view.Viewport());
                const int scale=1<<int(city.view.Viewport().zoom);
                city.view.Pan(Width()/2-int(point.x)-4*scale,Height()/2-int(point.y)+2*scale);
                dirty_=true;
            } else if (action>=32850 && action<=32852) {
                unsigned service=action-32850;
                auto status=session.Dispatch(service,b.x,b.y);
                if (status==DispatchStatus::Placed) {
                    constexpr int sounds[]={506,509,525};
                    Audio::Effect(sounds[service]);
                    dirty_=city.changed=true;
                }
                if (status==DispatchStatus::InvalidTarget || status==DispatchStatus::RepeatedWarning)
                    Audio::Effect(501);
                if (status==DispatchStatus::Unavailable) dispatchNotice=120+2*service;
                if (status==DispatchStatus::InvalidTarget) dispatchNotice=121+2*service;
            } else clicked=action;
            return;
        }
        if (city.view.Viewport().dataLayer!=render::DataLayer::Off) return;
        EditResult result{EditStatus::Blocked};
        if (auto edit=std::get_if<EditTool>(&tool))
            result=session.CommitEdit({*edit,b.x,b.y,false,session.City().altm[a.x*128+a.y]&31,city.view.Viewport().BelowGround()});
        if (auto route=std::get_if<TransportTool>(&tool)) {
            TransportDrag drag{*route,a.x,a.y,b.x,b.y};
            auto plan=PlanTransport(session.City(),session.State(),drag);
            if (plan && (plan->bridge || (plan->connectionPrice &&
                session.State().treasury>=plan->charge+plan->connectionPrice))) {
                pending=drag;
                clicked=153;
                return;
            }
            result=session.CommitTransport(drag);
        }
        if (auto facility=std::get_if<FacilityKind>(&tool))
            result=session.CommitFacility({*facility,b.x,b.y});
        if (auto zone=std::get_if<int>(&tool))
            result=session.CommitZone({*zone,a.x,a.y,b.x,b.y,a.x!=b.x || a.y!=b.y});
        Finish(city,result);
        if (result.status==sim::EditStatus::Committed && std::get_if<FacilityKind>(&tool) &&
            std::get<FacilityKind>(tool)==FacilityKind::Stadium) clicked=190;
    }

    void Upload(SDL_Renderer* renderer,const Assets& assets,City& city,int width,int height)
    {
        if (width!=dib_.Width() || height!=dib_.Height()) {
            if (!dib_.Create(width,height,assets.palette)) throw std::runtime_error("Cannot allocate map");
            texture_.reset(SDL_CreateTexture(renderer,SDL_PIXELFORMAT_ARGB8888,
                                             SDL_TEXTUREACCESS_STREAMING,width,height));
            if (!texture_ || !SDL_SetTextureScaleMode(texture_.get(),SDL_SCALEMODE_NEAREST))
                throw std::runtime_error(SDL_GetError());
            rgba_.resize(std::size_t(width)*height);
            dirty_=true;
        }
        if (!dirty_) return;
        auto view=city.view.Viewport();
        view.showBuildings=visible[0];
        view.showInfrastructure=visible[2];
        view.showZones=visible[3];
        view.markerFrame=city.session.HeartbeatTicks();
        auto result=render::MapRenderer::Render(city.session.City(),dib_,assets.large,assets.medium,view,assets.special);
        if (!result) throw std::runtime_error(result.error);
        std::uint32_t colors[256];
        for (int i=0;i<256;++i) {
            auto c=assets.palette.colors[i];
            colors[i]=0xff000000u | (unsigned(c.r)<<16) | (unsigned(c.g)<<8) | c.b;
        }
        for (int y=0;y<height;++y) {
            auto* src=dib_.Pixels()+y*dib_.Stride();
            auto* dst=rgba_.data()+std::size_t(y)*width;
            for (int x=0;x<width;++x) dst[x]=colors[src[x]];
        }
        if (!SDL_UpdateTexture(texture_.get(),nullptr,rgba_.data(),width*4))
            throw std::runtime_error(SDL_GetError());
        drawn=result.spritesDrawn>0;
        dirty_=false;
    }

    // Match the MFC view timer without advancing the simulation or moving the camera.
    static ImVec2 Shake(std::uint64_t elapsed)
    {
        if (elapsed>=1200) return {};
        constexpr int offsets[]={-3,2,-1,3,-2,1,2,-3,1,-2,3,-1,2};
        int frame=int(elapsed/32), strength=1+int((1199-elapsed)/400);
        return {float(offsets[frame%13]*strength),float(offsets[(frame*5+2)%13]*strength/2)};
    }

    void DrawEmergency(const City& city,ImVec2 pos) const
    {
        const auto& response=city.session.Disasters();
        if (!response.Mask()) return;
        auto* list=ImGui::GetWindowDrawList();
        auto label=[&](float x,float y,const char* text,ImU32 color) {
            auto size=ImGui::CalcTextSize(text);
            float left=pos.x+x-int(size.x/2);
            list->AddRectFilled({left,pos.y+y},{left+size.x,pos.y+y+size.y},color);
            list->AddText({left,pos.y+y},white,text);
        };
        const auto& model=city.session.City();
        const auto& view=city.view.Viewport();
        int scale=1<<int(view.zoom);
        if (model.xthg) for (int slot=1;slot<40;++slot) {
            const auto* unit=model.xthg->data()+12*slot;
            int x=unit[3],y=unit[4];
            if (x>=128 || y>=128 || !unit[0]) continue;
            auto mark=[&](const char* text,ImU32 color) {
                int i=x*128+y;
                auto p=render::MapRenderer::Project(x,y,model.altm[i],model.xter[i],view);
                label(p.x+4*scale,p.y-2*scale-8,text,color);
            };
            switch (unit[0]) {
            case 1: if (unit[2]==7) mark(" Air ",shade); break;
            case 5: mark(" Monster ",IM_COL32(20,85,30,255)); break;
            case 6: mark(" ! ",IM_COL32(190,40,0,255)); break;
            case 7: mark(" P ",IM_COL32(0,45,140,255)); break;
            case 8: mark(" F ",IM_COL32(185,45,0,255)); break;
            case 14: mark(" M ",IM_COL32(40,85,25,255)); break;
            case 15: mark(" Tornado ",IM_COL32(60,65,80,255)); break;
            }
        }
        constexpr const char* names[]={"Emergency","Fire","Flood","Rioters","Pollution","Emergency",
            "Earthquake","Tornado","Monster","Meltdown","Microwave accident","Volcano","Fire storm",
            "Mass riots","Major flood","Contamination","Hurricane","Emergency","Air Crash"};
        auto type=response.start.type;
        auto name=type<std::size(names)?names[type]:names[0];
        auto banner=std::string("  ")+name+"  |  Dispatch emergency services  ";
        label(Width()/2,6,banner.c_str(),IM_COL32(132,0,0,255));
    }

    void DrawLegend(const Assets& assets,render::DataLayer layer,ImVec2 origin,ImVec2 toolbox) const
    {
        const auto legend=render::Legend(layer);
        if (!legend.count) return;
        float row=std::max(15.f,ImGui::GetFontSize()+3);
        float width=ImGui::CalcTextSize(legend.name).x;
        for (int i=0;i<legend.count;++i)
            width=std::max(width,22+ImGui::CalcTextSize(legend.bands[i].label).x);
        width+=16;
        float height=14+row*(legend.count+1);
        ImVec2 p{origin.x+8,origin.y+8};
        // A floating palette can cover the normal upper-left position.
        if (toolbox.x<p.x+width && toolbox.x+96>p.x && toolbox.y<p.y+height && toolbox.y+393>p.y)
            p.x=std::min(toolbox.x+104,origin.x+Width()-width-8);
        auto* list=ImGui::GetWindowDrawList();
        list->AddRectFilled(p,{p.x+width,p.y+height},face);
        Edge(p,width,height);
        list->AddText({p.x+8,p.y+6},ink,legend.name);
        for (int i=0;i<legend.count;++i) {
            const auto& band=legend.bands[i];
            float top=p.y+6+row*(i+1);
            list->AddText({p.x+30,top},ink,band.label);
            auto sprite=assets.medium.Find(500+band.sprite);
            if (!sprite || sprite->width!=16 || sprite->height!=9) continue;
            for (int y=0;y<9;++y) for (int x=0;x<16;++x) {
                if (!sprite->Opaque(x,y)) continue;
                auto color=assets.palette.colors[sprite->Pixel(x,y)];
                float left=p.x+8+x, line=top+int((row-9)/2)+y;
                list->AddRectFilled({left,line},{left+1,line+1},IM_COL32(color.r,color.g,color.b,255));
            }
        }
    }

    void Draw(Audio& audio,SDL_Renderer* renderer,const Assets& assets,City& city,ImVec2 toolbox)
    {
        auto& nav=city.view;
        const auto& model=city.session.City();
        auto size=ImGui::GetContentRegionAvail();
        if (size.x<1 || size.y<1) return;
        const int w=int(size.x), h=int(size.y);
        nav.Resize(w,h);
        const auto origin=ImGui::GetCursorScreenPos();
        auto pos=origin;
        ImVec2 shake{};
        if (city.quakeStart) {
            auto elapsed=SDL_GetTicks()-*city.quakeStart;
            shake=Shake(elapsed);
            if (elapsed>=1200) city.quakeStart.reset();
            pos.x+=shake.x;
            pos.y+=shake.y;
        }
        origin_=pos;
        ImGui::InvisibleButton("map",size,ImGuiButtonFlags_MouseButtonLeft|ImGuiButtonFlags_MouseButtonRight);
        auto& io=ImGui::GetIO();
        bool over=ImGui::IsItemHovered();
        const int x=int(io.MousePos.x-pos.x), y=int(io.MousePos.y-pos.y);
        if (over && io.MouseWheel) {
            nav.Zoom(io.MouseWheel>0?1:-1,x,y);
            dirty_=true;
        }
        if (ImGui::IsItemActive() && ImGui::IsMouseDragging(1)) {
            nav.Pan(int(io.MouseDelta.x),int(io.MouseDelta.y));
            dirty_=true;
        }
        auto hit=over?nav.Pick(model,x,y):std::nullopt;
        if (hit && ImGui::IsMouseClicked(0)) {
            anchor_=hit;
            if (std::holds_alternative<sim::TransportTool>(tool)) Audio::Effect(508);
        }
        if (anchor_ && ImGui::IsMouseReleased(0)) {
            audio.EndTerrain();
            if (hit) Apply(city,*anchor_,*hit);
            anchor_.reset();
        }
        Upload(renderer,assets,city,w,h);
        auto* list=ImGui::GetWindowDrawList();
        // SDL's software geometry path can drop one of an image quad's
        // triangles. Copy the entire city directly, under the ImGui overlays.
        // Crop the translated texture to the map. The uncovered edge stays black.
        const SDL_FRect src{std::max(0.f,-shake.x),std::max(0.f,-shake.y),
                            w-std::abs(shake.x),h-std::abs(shake.y)};
        if (src.w<=0 || src.h<=0) return;
        const SDL_FRect rect{pos.x+src.x,pos.y+src.y,src.w,src.h};
        if (!SDL_RenderTexture(renderer,texture_.get(),&src,&rect))
            throw std::runtime_error(SDL_GetError());
        const auto& view=nav.Viewport();
        const float s=float(1<<int(view.zoom));
        auto outline=[&](Tile t,ImU32 color) {
            const int i=t.x*128+t.y;
            const auto& current=city.session.City();
            auto p=render::MapRenderer::Project(t.x,t.y,current.altm[i],current.xter[i],view);
            const float cx=pos.x+float(p.x)+4*s, cy=pos.y+float(p.y)-2*s;
            list->AddQuad({cx-4*s,cy},{cx,cy-2*s},{cx+4*s,cy},{cx,cy+2*s},color,1.6f);
        };
        const auto& current=city.session.City();
        if (visible[1] && current.xtxt && !view.BelowGround() && view.dataLayer==render::DataLayer::Off) {
            const auto& state=city.session.State();
            sim::MapLabelEnvironment env{1,state.controls.rotation};
            std::optional<sim::MapLabelRecords> scratch;
            std::string error;
            for (int i=0;i<128*128;++i) {
                unsigned tag=(*current.xtxt)[i];
                if (!tag || (tag>50 && tag!=250)) continue;
                if (tag==250) {
                    if (!scratch) {
                        std::array<std::uint16_t,4> kinds{};
                        sim::NeighbourNameResources names;
                        for (int j=0;j<4;++j) {
                            kinds[j]=state.regionalDemand.neighbours[j].kind;
                            names[547+kinds[j]]=String(547+kinds[j]);
                        }
                        if (!sim::InitializeNeighbourNames(kinds,names,env.names.emplace(),error)) continue;
                        scratch=state.labels;
                    }
                    sim::MapLabelEffects effect;
                    if (!sim::PrepareMapLabel(*scratch,i/128,i%128,250,env,effect,error) || !effect.draw) continue;
                }
                const auto& chars=tag==250?(*scratch)[tag]:state.labels[tag];
                std::string label(chars.begin(),std::find(chars.begin(),chars.end(),0));
                if (label.empty()) continue;
                auto pt=render::MapRenderer::Project(i/128,i%128,current.altm[i],current.xter[i],view);
                float x=pos.x+pt.x+4*s, y=pos.y+pt.y-2*s;
                float width=ImGui::CalcTextSize(label.c_str()).x/2+3;
                list->AddLine({x,y},{x,y-15},IM_COL32_BLACK);
                list->AddRectFilled({x-width,y-32},{x+width,y-15},IM_COL32(175,0,0,255));
                list->AddText({x-width+3,y-30},IM_COL32_WHITE,label.c_str());
            }
        }
        bool preview=tool.index() || (action!=21 && (action<32850 || action>32852));
        if (preview && selection) outline(*selection,IM_COL32(69,245,228,255));
        if (preview && hit) {
            constexpr auto white=IM_COL32(255,240,145,255);
            auto a=anchor_.value_or(*hit);
            if (std::holds_alternative<int>(tool)) {
                for (int i=std::min(a.x,hit->x);i<=std::max(a.x,hit->x);++i)
                    for (int j=std::min(a.y,hit->y);j<=std::max(a.y,hit->y);++j)
                        outline({i,j},white);
            } else if (auto route=std::get_if<sim::TransportTool>(&tool)) {
                auto plan=sim::PlanTransport(city.session.City(),city.session.State(),{*route,a.x,a.y,hit->x,hit->y});
                if (plan) for (int i:plan->tiles) outline({i/128,i%128},white);
                else outline(*hit,IM_COL32(255,90,70,255));
            } else if (auto f=std::get_if<sim::FacilityKind>(&tool)) {
                auto tiles=sim::FacilityFootprint(city.session.City(),city.session.State(),{*f,hit->x,hit->y});
                if (tiles) for (auto i:*tiles) outline({i/128,i%128},white);
                else outline(*hit,IM_COL32(255,90,70,255));
            } else {
                outline(*hit,white);
                if (anchor_) outline(a,white);
            }
        }
        DrawEmergency(city,pos);
        DrawLegend(assets,view.dataLayer,origin,toolbox);
    }
};
} // namespace sc2k::sdl
