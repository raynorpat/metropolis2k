#pragma once
#include "City.h"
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
    void Reset() { dirty_=true; selection.reset(); anchor_.reset(); tool={}; message.clear(); }

    void Apply(City& city,Tile a,Tile b)
    {
        using namespace sim;
        auto& session=city.session;
        selection=b;
        if (!tool.index()) return;
        EditResult result{EditStatus::Blocked};
        if (auto edit=std::get_if<EditTool>(&tool))
            result=session.CommitEdit({*edit,b.x,b.y,false,0,city.view.Viewport().BelowGround()});
        if (auto route=std::get_if<TransportTool>(&tool))
            result=session.CommitTransport({*route,a.x,a.y,b.x,b.y});
        if (auto facility=std::get_if<FacilityKind>(&tool))
            result=session.CommitFacility({*facility,b.x,b.y});
        if (auto zone=std::get_if<int>(&tool))
            result=session.CommitZone({*zone,a.x,a.y,b.x,b.y,a.x!=b.x || a.y!=b.y});
        if (result.status==EditStatus::Committed) {
            city.changed=dirty_=true;
            message="Cost  $"+std::to_string(result.charge);
            Audio::Effect(result.removalSound?result.removalSound:500);
        } else {
            message=result.status==EditStatus::InsufficientFunds?"Insufficient funds":"Cannot build here";
            Audio::Effect(501);
        }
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

    void Draw(Audio& audio,SDL_Renderer* renderer,const Assets& assets,City& city)
    {
        auto& nav=city.view;
        const auto& model=city.session.City();
        auto size=ImGui::GetContentRegionAvail();
        if (size.x<1 || size.y<1) return;
        const int w=int(size.x), h=int(size.y);
        nav.Resize(w,h);
        const auto pos=ImGui::GetCursorScreenPos();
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
        const SDL_FRect rect{pos.x,pos.y,float(w),float(h)};
        if (!SDL_RenderTexture(renderer,texture_.get(),nullptr,&rect))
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
        if (selection) outline(*selection,IM_COL32(69,245,228,255));
        if (hit) {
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
    }
};
} // namespace sc2k::sdl
