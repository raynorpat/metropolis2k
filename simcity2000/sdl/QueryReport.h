#pragma once
#include "Classic.h"
#include "data/TextBank.h"
#include "sim/SimulationState.h"

namespace sc2k::sdl {
// Special records expose a second report via the query dialog's More button.
struct QueryReport {
    data::TextBankResult text;
    int page=0;

    static void LandUse(const sim::SimulationState& state)
    {
        if (ImGui::BeginTable("land",3,ImGuiTableFlags_Borders|ImGuiTableFlags_SizingStretchSame)) {
            constexpr struct { int end,category; } ranges[]={
                {14,10},{29,2},{112,1},{124,4},{132,5},{136,6},{140,0},{148,4},
                {158,5},{166,6},{174,0},{178,4},{188,5},{194,6},{198,0},{208,2},
                {212,9},{213,8},{214,10},{215,8},{216,10},{217,9},{218,8},{220,10},
                {221,3},{233,7},{235,1},{236,3},{238,1},{243,7},{244,0},{245,3},
                {246,8},{247,7},{248,4},{249,10},{250,7},{251,3},{255,11}
            };
            int acres[12]{},total=0,tile=13;
            const auto& counts=state.buildingTileCounts;
            for (auto range:ranges) for (;tile<range.end;++tile) {
                acres[range.category]+=counts[tile];
                if (range.category) total+=counts[tile];
            }
            ImGui::TableSetupColumn("LAND USE");
            ImGui::TableSetupColumn("ACRES");
            ImGui::TableSetupColumn("% of CITY");
            ImGui::TableHeadersRow();
            for (int i=1;i<=11;++i) {
                ImGui::TableNextColumn(); ImGui::TextUnformatted(String(988+i));
                ImGui::TableNextColumn(); ImGui::Text("%d",acres[i]);
                ImGui::TableNextColumn(); ImGui::Text("%d%%",total?100*acres[i]/total:0);
            }
            ImGui::EndTable();
        }
    }

    bool Draw(unsigned type,const sim::SimulationState& state)
    {
        if (type!=208 && type!=245) return false;
        const char* title=type==208?"Land Use":"SimCity 2000";
        if (ImGui::Button("More...")) {
            page=0;
            ImGui::OpenPopup(title);
        }
        ImGui::SameLine();
        ImGui::SetNextWindowSize({420,0});
        ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(),ImGuiCond_Always,{.5f,.5f});
        if (!ImGui::BeginPopupModal(title,nullptr,ImGuiWindowFlags_AlwaysAutoResize)) return false;
        if (type==208) LandUse(state);
        else {
            auto message=text.GetText(3000+page);
            if (message) ImGui::TextWrapped("%.*s",int(message.text.size()),message.text.data());
            else ImGui::TextUnformatted("Cannot open TEXT_USA.DAT.");
        }
        if (ImGui::IsKeyPressed(ImGuiKey_Escape)) ImGui::CloseCurrentPopup();
        else if (ImGui::Button("OK",{80,24}) && (type==208 || ++page==4)) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
        return true;
    }
};
}
