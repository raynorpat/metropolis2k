#pragma once
#include "imgui.h"
#include "CityStrings.h"
#include <SDL3/SDL.h>
#include <memory>
#include <filesystem>

namespace sc2k::sdl {
constexpr auto face=IM_COL32(240,240,240,255), ink=IM_COL32(0,0,0,255),
               white=IM_COL32(255,255,255,255), shade=IM_COL32(70,70,70,255),
               navy=IM_COL32(0,0,128,255);
inline ImFont* newspaperFont=nullptr;
inline ImFont* ledgerFont=nullptr;
inline void ClassicStyle()
{
    auto& s=ImGui::GetStyle();
    s.FontSizeBase=13;
    s.FramePadding={6,4};
    s.ItemSpacing={5,4};
    s.FrameBorderSize=1;
    s.ScrollbarRounding=s.GrabRounding=s.FrameRounding=s.WindowRounding=0;
    auto set=[&](int id,ImU32 c){s.Colors[id]=ImGui::ColorConvertU32ToFloat4(c);};
    for (int id:{ImGuiCol_Button,ImGuiCol_WindowBg,ImGuiCol_PopupBg,ImGuiCol_MenuBarBg,
                 ImGuiCol_ScrollbarBg,ImGuiCol_Header,ImGuiCol_Tab}) set(id,face);
    for (int id:{ImGuiCol_Text,ImGuiCol_CheckMark,ImGuiCol_PlotLines,ImGuiCol_PlotHistogram}) set(id,ink);
    for (int id:{ImGuiCol_Border,ImGuiCol_Separator,ImGuiCol_ScrollbarGrab,ImGuiCol_TextDisabled}) set(id,shade);
    for (int id:{ImGuiCol_FrameBg,ImGuiCol_BorderShadow}) set(id,white);
    for (int id:{ImGuiCol_ButtonHovered,ImGuiCol_FrameBgHovered,ImGuiCol_HeaderHovered,
                 ImGuiCol_TabHovered,ImGuiCol_TabSelected}) set(id,IM_COL32(218,228,248,255));
    for (int id:{ImGuiCol_ButtonActive,ImGuiCol_FrameBgActive,ImGuiCol_HeaderActive,
                 ImGuiCol_ScrollbarGrabHovered}) set(id,IM_COL32(150,173,204,255));
    set(ImGuiCol_TitleBg,face);
    set(ImGuiCol_TitleBgActive,IM_COL32(245,245,245,255));
    set(ImGuiCol_SliderGrab,IM_COL32(135,159,200,255));
    set(ImGuiCol_TableHeaderBg,IM_COL32(207,207,207,255));
    set(ImGuiCol_TableBorderLight,IM_COL32(142,142,142,255));
    set(ImGuiCol_TableBorderStrong,shade);
    s.Colors[ImGuiCol_ModalWindowDimBg]={0,0,0,.08f};
}

inline void Edge(ImVec2 p,float w,float h,bool down=false)
{
    auto* d=ImGui::GetWindowDrawList();
    d->AddRectFilled(p,{p.x+w,p.y+1},down?shade:white);
    d->AddRectFilled(p,{p.x+1,p.y+h},down?shade:white);
    d->AddRectFilled({p.x,p.y+h-1},{p.x+w,p.y+h},down?white:shade);
    d->AddRectFilled({p.x+w-1,p.y},{p.x+w,p.y+h},down?white:shade);
}

inline bool RaisedButton(const char* label,float w,float h=23)
{
    auto pos=ImGui::GetCursorScreenPos();
    bool hit=ImGui::Button(label,{w,h});
    Edge(pos,w,h,ImGui::IsItemActive());
    return hit;
}

using Surface=std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)>;
inline Surface Bitmap(const std::filesystem::path& path)
{
    Surface source(SDL_LoadBMP(path.c_str()),SDL_DestroySurface);
    if (!source) return source;
    return Surface(SDL_ConvertSurface(source.get(),SDL_PIXELFORMAT_RGBA32),SDL_DestroySurface);
}

inline Surface ControlBitmap(const char* name)
{
    return Bitmap(std::filesystem::path(SC2K_TOOL_BITMAP).parent_path()/name);
}

// Draw horizontal color runs for small paletted controls. These participate in
// ImGui clipping and popup ordering even with the SDL software backend.
inline void Blit(SDL_Surface* image,ImVec2 p,int src,int w,int h,bool disabled=false,int row=0,float scale=1,float scaleY=1)
{
    auto* d=ImGui::GetWindowDrawList();
    for (int y=0;y<h;++y) {
        ImU32 color=0;
        int start=0;
        for (int x=0;x<=w;++x) {
            Uint8 r=0,g=0,b=0,a=0;
            if (x<w) SDL_ReadSurfacePixel(image,src+x,row+y,&r,&g,&b,&a);
            ImU32 c=disabled && x<w && (x+y)%2==0 ? face : IM_COL32(r,g,b,a);
            if (c!=color) {
                if (color) d->AddRectFilled({p.x+start*scale,p.y+y*scaleY},{p.x+x*scale,p.y+(y+1)*scaleY},color);
                color=c;
                start=x;
            }
        }
    }
}
}
