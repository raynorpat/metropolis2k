#pragma once
#include "Classic.h"
#include "HelpTopics.h"
#include <fstream>
#include <algorithm>
#include <vector>
#include <map>
#include <cstdlib>

namespace sc2k::sdl {
struct Help {
    ImGuiTextFilter filter;
    std::vector<int> back;
    int current=0;
    bool scroll=true,version=false;
    std::string release;

    std::map<int,Surface> cache;
    int glossary=0;

    SDL_Surface* Picture(int id)
    {
        if (id<0 || id>=int(std::size(illustrations))-1) return nullptr;
        auto it=cache.find(id);
        if (it!=cache.end()) return it->second.get();
        auto info=illustrations[id];
        std::ifstream file(std::filesystem::path(SC2K_TOOL_BITMAP).parent_path()/"HelpImages.bin",std::ios::binary);
        std::vector<char> bytes(info.size);
        Surface bmp(nullptr,SDL_DestroySurface);
        if (file.seekg(info.offset).read(bytes.data(),info.size)) {
            auto* io=SDL_IOFromConstMem(bytes.data(),bytes.size());
            if (io) bmp.reset(SDL_LoadBMP_IO(io,true));
        }
        return cache.emplace(id,std::move(bmp)).first->second.get();
    }

    void Page()
    {
        auto* draw=ImGui::GetWindowDrawList();
        auto start=ImGui::GetCursorScreenPos();
        const float width=ImGui::GetWindowWidth()-ImGui::GetStyle().WindowPadding.x*2-ImGui::GetStyle().ScrollbarSize;
        const float line=ImGui::GetTextLineHeight()+2;
        float x=0,y=0,height=line,extent=width;
        auto newline=[&]{ y+=height; x=0; height=line; };
        int target=-1;
        bool popup=false;
        const char* p=manual[current].body;
        while (*p) {
            unsigned char code=*p;
            if (code<=4) {
                ++p;
                if (code==4) { target=-1; continue; }
                char* end=nullptr;
                int id=int(std::strtol(p,&end,10));
                if (*end!=';') break;
                p=end+1;
                if (code!=1) { target=id; popup=code==2; continue; }
                if (auto* image=Picture(id)) {
                    if (x && x+image->w>width) newline();
                    ImVec2 pos{start.x+x,start.y+y};
                    if (ImGui::IsRectVisible(pos,{pos.x+image->w,pos.y+image->h}))
                        Blit(image,pos,0,image->w,image->h);
                    x+=image->w;
                    extent=std::max(x,extent);
                    height=std::max(height,image->h+3.f);
                }
                continue;
            }
            if (*p=='\n') { newline(); ++p; continue; }
            const char* word=p++;
            if (code>32) while (static_cast<unsigned char>(*p)>32) ++p;
            float w=ImGui::CalcTextSize(word,p).x;
            if (x && x+w>width) { newline(); if (code==' ') continue; }
            ImVec2 pos{start.x+x,start.y+y};
            bool link=target>=0 && target<int(std::size(manual));
            auto color=link?IM_COL32(0,104,46,255):ink;
            draw->AddText(pos,color,word,p);
            if (link) {
                if (popup) {
                    for (float i=0;i<w;i+=3) draw->AddRectFilled({pos.x+i,pos.y+line-2},{pos.x+i+1,pos.y+line-1},color);
                } else draw->AddLine({pos.x,pos.y+line-2},{pos.x+w,pos.y+line-2},color);
                if (ImGui::IsWindowHovered() && ImGui::IsMouseHoveringRect(pos,{pos.x+w,pos.y+line})) {
                    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                    if (ImGui::IsMouseClicked(0)) {
                        if (popup) { glossary=target; ImGui::OpenPopup("Definition"); }
                        else Visit(target);
                    }
                }
            }
            x+=w;
        }
        ImGui::Dummy({extent,y+height});
        if (ImGui::BeginPopup("Definition")) {
            ImGui::PushTextWrapPos(300);
            ImGui::TextUnformatted(manual[glossary].title);
            ImGui::Separator();
            ImGui::TextUnformatted(manual[glossary].search);
            ImGui::PopTextWrapPos();
            ImGui::EndPopup();
        }
    }

    void Visit(int page)
    {
        if (page==current) return;
        back.push_back(current);
        current=page;
        scroll=true;
    }

    void Open(bool showVersion=false)
    {
        version=showVersion;
        back.clear();
        filter.Clear();
        current=0;
        scroll=true;
    }

    void Draw()
    {
        if (version) {
            ImGui::TextUnformatted(release.c_str());
            return;
        }
        if (ImGui::Button("Contents")) { filter.Clear(); Visit(0); }
        ImGui::SameLine();
        ImGui::BeginDisabled(back.empty());
        if (ImGui::Button("Back")) { current=back.back(); back.pop_back(); scroll=true; }
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::TextUnformatted("Find");
        ImGui::SameLine();
        filter.Draw("##find",-1);
        float height=std::min(385.f,ImGui::GetIO().DisplaySize.y-155);
        if (ImGui::BeginListBox("##topics",{242,height})) {
            for (int i=0;i<int(std::size(manual));++i) {
                auto& topic=manual[i];
                if (!filter.PassFilter(topic.title) && !filter.PassFilter(topic.search)) continue;
                ImGui::PushID(i);
                if (ImGui::Selectable(topic.title,i==current)) Visit(i);
                if (i==current && scroll) ImGui::SetScrollHereY();
                ImGui::PopID();
            }
            ImGui::EndListBox();
        }
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_ChildBg,white);
        ImGui::BeginChild("page",{-1,height},ImGuiChildFlags_Borders,ImGuiWindowFlags_HorizontalScrollbar);
        if (scroll) { ImGui::SetScrollY(0); ImGui::SetScrollX(0); scroll=false; }
        ImGui::TextColored(ImVec4(0,0,.5f,1),"%s",manual[current].title);
        ImGui::Separator();
        Page();
        ImGui::EndChild();
        ImGui::PopStyleColor();
    }
};
}
