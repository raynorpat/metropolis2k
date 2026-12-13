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
        brief.clear();
    }

    void Open(Path root,Path initial,bool saving,bool scenarios,std::string& error)
    {
        assets=root;
        save=saving;
        scenario=scenarios;
        filter=0;
        auto dir=initial.parent_path();
        if (scenario) {
            dir=root;
            for (auto path:{root/"SCENARIOS",root/"SCEN",root.parent_path()/"SCENARIOS"}) {
                std::error_code ec;
                if (std::filesystem::is_directory(path,ec)) { dir=path; break; }
            }
        }
        Browse(dir.empty()?Path("."):dir,error);
        std::snprintf(name,sizeof name,"%s",initial.filename().c_str());
    }

    Path Target() const
    {
        if (!*name) return {};
        auto path=folder/name;
        std::error_code ec;
        if (save && !path.has_extension() && !std::filesystem::is_directory(path,ec)) path+=".sc2";
        return path;
    }

    bool Draw(bool& replace,std::string& error,const data::PaletteResult& palette)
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
        if (ImGui::BeginListBox("##files",{-1,scenario?150.f:216.f})) {
            for (auto& entry:entries) {
                auto label=(entry.folder?"[+]  ":"       ")+entry.name.string();
                ImGui::PushID(entry.name.c_str());
                if (ImGui::Selectable(label.c_str(),entry.name==name,ImGuiSelectableFlags_AllowDoubleClick)) {
                    replace=false;
                    error.clear();
                    brief.clear();
                    if (entry.folder) enter=folder/entry.name;
                    else {
                        std::snprintf(name,sizeof name,"%s",entry.name.c_str());
                        accept=ImGui::IsMouseDoubleClicked(0);
                        if (scenario) {
                            try {
                                auto file=data::CityFile::Load(Target());
                                preview=std::move(file.scenario);
                                brief=preview.summary+"\n"+preview.description;
                            } catch (const std::exception& e) { error=e.what(); }
                        }
                    }
                }
                ImGui::PopID();
            }
            ImGui::EndListBox();
        }
        if (!enter.empty()) change(enter);
        if (scenario) {
            ImGui::BeginChild("Briefing",{-1,85},ImGuiChildFlags_Borders);
            if (!brief.empty() && preview.width && preview.height &&
                preview.picture.size()==std::size_t(preview.width)*preview.height) {
                auto p=ImGui::GetCursorScreenPos();
                auto* d=ImGui::GetWindowDrawList();
                for (int y=0;y<66;++y) for (int x=0;x<96;++x) {
                    auto index=preview.picture[(y*preview.height/66)*preview.width+x*preview.width/96];
                    auto c=palette.colors[(index+16)%256];
                    auto color=index==0?ink:index==254?IM_COL32(127,127,127,255):IM_COL32(c.r,c.g,c.b,255);
                    d->AddRectFilled({p.x+x,p.y+y},{p.x+x+1,p.y+y+1},color);
                }
                ImGui::Dummy({96,66});
                ImGui::SameLine();
            }
            ImGui::TextWrapped("%s",brief.c_str());
            ImGui::EndChild();
        }
        ImGui::TextUnformatted("File name"); ImGui::SameLine(96);
        ImGui::SetNextItemWidth(-1);
        if (ImGui::InputText("##name",name,sizeof name,ImGuiInputTextFlags_EnterReturnsTrue)) accept=true;
        if (ImGui::IsItemEdited()) { replace=false; brief.clear(); error.clear(); }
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
