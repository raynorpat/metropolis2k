#pragma once
#include "Classic.h"
#include "data/CityFile.h"
#include "data/Palette.h"
#include <cstdio>
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <vector>

namespace sc2k::sdl {
struct FilePicker {
    using Path=std::filesystem::path;
    struct Entry { Path name; bool folder; };
    Path folder,assets;
    std::vector<Entry> entries;
    char name[4096]{};
    std::vector<Path> scenarios;
    Path selected;
    bool browsing=false;
    std::string brief;
    data::ScenarioData preview;
    bool scenario=false,save=false,hidden=false;
    int filter=0;

    bool Matches(const Path& file) const
    {
        auto ext=file.extension().string();
        for (auto& c:ext) c=char(std::tolower(static_cast<unsigned char>(c)));
        return !filter?ext==(scenario?".scn":".sc2"):true;
    }

    void Browse(Path dir,std::string& error)
    {
        std::error_code ec;
        auto absolute=std::filesystem::absolute(dir,ec);
        std::vector<Entry> next;
        if (!ec) {
            std::filesystem::directory_iterator it(absolute,ec),end;
            for (;!ec && it!=end;it.increment(ec)) {
                auto file=it->path().filename();
                if (!hidden && file.native()[0]=='.') continue;
                std::error_code status;
                bool sub=it->is_directory(status);
                if (sub || (Matches(file) && it->is_regular_file(status))) next.push_back({file,sub});
            }
        }
        if (ec) { error=ec.message(); return; }
        std::sort(next.begin(),next.end(),[](auto& a,auto& b){
            return a.folder!=b.folder?a.folder>b.folder:a.name<b.name;
        });
        if (!save && folder!=absolute) name[0]=0;
        folder=absolute;
        entries=std::move(next);
        error.clear();
    }

    void Open(Path root,Path initial,bool saving,bool pickingScenario,std::string& error)
    {
        assets=root;
        save=saving;
        scenario=pickingScenario;
        filter=0;
        auto dir=initial.parent_path();
        if (scenario) {
            browsing=false;
            scenarios.clear();
            dir=root;
            for (auto path:{root,root/"SCENARIOS",root/"SCEN",root.parent_path()/"SCENARIOS"}) {
                std::error_code ec;
                for (std::filesystem::directory_iterator it(path,ec),end;!ec && it!=end;it.increment(ec)) {
                    std::error_code status;
                    if (Matches(it->path()) && it->is_regular_file(status)) scenarios.push_back(it->path());
                }
            }
            SortScenarios();
            SelectScenario(scenarios.empty()?Path{}:scenarios.front());
        }
        Browse(dir.empty()?Path("."):dir,error);
        std::snprintf(name,sizeof name,"%s",initial.filename().c_str());
    }

    Path Target() const
    {
        if (scenario && !browsing) return selected;
        if (!*name) return {};
        auto path=folder/name;
        std::error_code ec;
        if (save && !path.has_extension() && !std::filesystem::is_directory(path,ec)) path+=".sc2";
        return path;
    }

    void SortScenarios()
    {
        std::sort(scenarios.begin(),scenarios.end(),[](const Path& a,const Path& b){
            return a.filename()==b.filename()?a<b:a.filename()<b.filename();
        });
        scenarios.erase(std::unique(scenarios.begin(),scenarios.end()),scenarios.end());
    }

    void SelectScenario(Path file)
    {
        selected=std::move(file);
        preview={};
        brief="Browse for a SimCity 2000 scenario (*.SCN).";
        if (selected.empty()) return;
        auto result=data::CityFile::Load(selected);
        if (!result || !result.scenario.Playable()) {
            brief="This file does not contain a valid scenario.";
            return;
        }
        preview=std::move(result.scenario);
        brief="Time limit: "+std::to_string(preview.Months())+
              (preview.Months()==1?" month":" months")+"\n\n"+
              (preview.summary.empty()?result.city.name:preview.summary);
    }

    bool ScenarioList(const data::PaletteResult& palette,bool& cancel)
    {
        if (RaisedButton("Browse...",62)) browsing=true;
        ImGui::SameLine(78);
        ImGui::BeginDisabled(!preview.Playable());
        bool accept=RaisedButton("Select Scenario",112);
        ImGui::EndDisabled();
        ImGui::SameLine(238);
        cancel=RaisedButton("Cancel",81) || ImGui::IsKeyPressed(ImGuiKey_Escape);
        if (ImGui::BeginListBox("##scenarios",{-1,170})) {
            for (const auto& path:scenarios) {
                ImGui::PushID(path.c_str());
                bool current=path==selected;
                if (current) {
                    ImGui::PushStyleColor(ImGuiCol_Header,navy);
                    ImGui::PushStyleColor(ImGuiCol_HeaderHovered,navy);
                    ImGui::PushStyleColor(ImGuiCol_Text,white);
                }
                if (ImGui::Selectable(path.filename().c_str(),current,ImGuiSelectableFlags_AllowDoubleClick)) {
                    SelectScenario(path);
                    accept=ImGui::IsMouseDoubleClicked(0);
                }
                if (current) ImGui::PopStyleColor(3);
                ImGui::PopID();
            }
            ImGui::EndListBox();
        }
        constexpr int size=160;
        if (preview.width && preview.height && preview.picture.size()==std::size_t(preview.width)*preview.height) {
            auto p=ImGui::GetCursorScreenPos();
            auto* d=ImGui::GetWindowDrawList();
            for (int y=0;y<size;++y) for (int x=0;x<size;++x) {
                auto index=preview.picture[(y*preview.height/size)*preview.width+x*preview.width/size];
                auto c=palette.colors[(index+16)%256];
                auto color=index==0?ink:index==254?IM_COL32(127,127,127,255):IM_COL32(c.r,c.g,c.b,255);
                d->AddRectFilled({p.x+x,p.y+y},{p.x+x+1,p.y+y+1},color);
            }
            ImGui::Dummy({size,size});
            ImGui::SameLine();
        }
        ImGui::BeginChild("Briefing",{-1,size});
        ImGui::TextWrapped("%s",brief.c_str());
        ImGui::EndChild();
        return !browsing && preview.Playable() && (accept || ImGui::IsKeyPressed(ImGuiKey_Enter));
    }

    bool Draw(bool& replace,std::string& error)
    {
        bool accept=false;
        auto change=[&](Path dir){ replace=false; Browse(dir,error); };
        ImGui::TextUnformatted(save?"Save in":"Look in");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(-190);
        if (ImGui::BeginCombo("##folder",folder.c_str())) {
            for (Path p=folder;!p.empty();p=p.parent_path()) {
                if (ImGui::Selectable(p.c_str(),p==folder)) change(p);
                if (p==p.root_path()) break;
            }
            ImGui::EndCombo();
        }
        ImGui::SameLine();
        if (ImGui::Button("Up")) change(folder.parent_path());
        ImGui::SameLine();
        if (ImGui::Button("Home")) { if (auto* home=std::getenv("HOME")) change(home); }
        ImGui::SameLine();
        if (ImGui::Button("Game files")) change(assets);
        Path enter;
        if (ImGui::BeginListBox("##files",{-1,216.f})) {
            for (auto& entry:entries) {
                auto label=(entry.folder?"[+]  ":"       ")+entry.name.string();
                ImGui::PushID(entry.name.c_str());
                if (ImGui::Selectable(label.c_str(),entry.name==name,ImGuiSelectableFlags_AllowDoubleClick)) {
                    replace=false;
                    error.clear();
                    if (entry.folder) enter=folder/entry.name;
                    else {
                        std::snprintf(name,sizeof name,"%s",entry.name.c_str());
                        accept=ImGui::IsMouseDoubleClicked(0);
                    }
                }
                ImGui::PopID();
            }
            ImGui::EndListBox();
        }
        if (!enter.empty()) change(enter);
        ImGui::TextUnformatted("File name"); ImGui::SameLine(96);
        ImGui::SetNextItemWidth(-1);
        if (ImGui::InputText("##name",name,sizeof name,ImGuiInputTextFlags_EnterReturnsTrue)) accept=true;
        if (ImGui::IsItemEdited()) { replace=false; error.clear(); }
        ImGui::TextUnformatted("Files of type"); ImGui::SameLine(96);
        ImGui::SetNextItemWidth(-145);
        const char* types[]={scenario?"SimCity 2000 Scenarios (*.scn)":"SimCity 2000 Cities (*.sc2)","All files (*)"};
        if (ImGui::Combo("##type",&filter,types,2)) change(folder);
        ImGui::SameLine();
        if (ImGui::Checkbox("Show hidden",&hidden)) change(folder);
        if (replace) ImGui::TextWrapped("Replace %s?",Target().c_str());
        return accept;
    }
};
}
