#pragma once
#include "Classic.h"
#include "HelpTopics.h"
#include <fstream>
#include <algorithm>
#include <vector>

namespace sc2k::sdl {
struct Help {
    ImGuiTextFilter filter;
    std::vector<int> back;
    int current=0;
    bool scroll=true,version=false;
    std::string release;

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
                if (!filter.PassFilter(topic.title) && !filter.PassFilter(topic.body)) continue;
                ImGui::PushID(i);
                if (ImGui::Selectable(topic.title,i==current)) Visit(i);
                if (i==current && scroll) ImGui::SetScrollHereY();
                ImGui::PopID();
            }
            ImGui::EndListBox();
        }
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_ChildBg,white);
        ImGui::BeginChild("page",{-1,height},ImGuiChildFlags_Borders);
        if (scroll) { ImGui::SetScrollY(0); scroll=false; }
        ImGui::TextColored(ImVec4(0,0,.5f,1),"%s",manual[current].title);
        ImGui::Separator();
        if (!current && std::size(manual)>1) {
            for (int i=1;i<int(std::size(manual));++i) {
                ImGui::PushID(i);
                if (ImGui::TextLink(manual[i].title)) Visit(i);
                ImGui::PopID();
            }
        } else ImGui::TextWrapped("%s",manual[current].body);
        ImGui::EndChild();
        ImGui::PopStyleColor();
    }
};
}
