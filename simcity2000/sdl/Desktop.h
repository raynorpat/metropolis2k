#pragma once
#include "Map.h"
#include "render/PaletteCycle.h"
#include <cstdio>

namespace sc2k::sdl {
class Desktop {
    Assets assets_;
    tools::HeadlessNumericProfile profile_;
    std::unique_ptr<City> city_;
    Audio audio_;
    Map map_;
    std::filesystem::path demo_;
    std::uint64_t nextBeat_=0;
    bool music_=true, effects_=true, running_=true;
    enum class Dialog { None, Open, Save, New, Quit, Offer };
    Dialog dialog_=Dialog::None;
    char path_[1024]="City.SC2", name_[32]="New City";
    int yearIndex_=1, difficulty_=0, seed_=42;
    sim::Landscape land_;
    bool overwrite_=false;
    std::string error_;

    void Ask(Dialog dialog)
    {
        dialog_=dialog;
        overwrite_=false;
        error_.clear();
        Audio::Effect(505);
    }

    void Change(std::unique_ptr<City> next)
    {
        city_=std::move(next);
        map_.Reset();
        audio_.EndTerrain();
        nextBeat_=SDL_GetTicks()+200;
    }

    void Confirm()
    {
        switch (dialog_) {
        case Dialog::Quit: running_=false; break;
        case Dialog::Open:
#ifdef SIMCITY2K_DEMO
            Change(City::Load(demo_,profile_));
#else
            Change(City::Load(path_,profile_));
#endif
            break;
#ifndef SIMCITY2K_DEMO
        case Dialog::Save: {
            if (!overwrite_ && std::filesystem::exists(path_)) {
                overwrite_=true;
                return;
            }
            const data::CitySaveTarget target{path_,overwrite_?data::CitySaveMode::Replace:data::CitySaveMode::CreateNew};
            if (data::SaveCity(city_->session,target,error_)!=data::CitySaveResult::Saved) return;
            city_->changed=false;
            map_.message="City saved";
            break;
        }
        case Dialog::New: {
            if (!*name_) { error_="Enter a city name"; return; }
            auto model=sim::GenerateMap(land_,unsigned(seed_));
            if (!model) throw std::runtime_error("Unable to generate terrain");
            sim::ConfigureCity(*model,name_,1900+50*yearIndex_,difficulty_+1,unsigned(seed_));
            Change(std::make_unique<City>(*model,profile_));
            city_->changed=true;
            break;
        }
#endif
        default: return;
        }
        dialog_=Dialog::None;
    }

    void Modal()
    {
        if (dialog_==Dialog::None) return;
        const char* title=dialog_==Dialog::Save?"Save city":dialog_==Dialog::New?"New city":
            dialog_==Dialog::Open?"Load city":dialog_==Dialog::Offer?"Military base offer":"Quit";
        ImGui::OpenPopup(title);
        ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(),ImGuiCond_Always,{.5f,.5f});
        ImGui::SetNextWindowSize({440,0});
        if (!ImGui::BeginPopupModal(title,nullptr,ImGuiWindowFlags_AlwaysAutoResize)) return;
        if (dialog_==Dialog::Offer) {
            ImGui::TextUnformatted("Accept the offer to build a military base?");
            for (int answer:{6,7}) {
                if (ImGui::Button(answer==6?"Accept":"Decline") &&
                    city_->session.ResolveDecision(city_->decision->id,answer,error_)) {
                    city_->decision.reset();
                    dialog_=Dialog::None;
                }
                if (answer==6) ImGui::SameLine();
            }
        } else {
            if (dialog_!=Dialog::Save && city_->changed)
                ImGui::TextColored({1,.75f,.33f,1},"Continuing will discard unsaved city changes.");
            if (dialog_==Dialog::Quit) ImGui::TextUnformatted("Close the city and exit?");
#ifdef SIMCITY2K_DEMO
            if (dialog_==Dialog::Open) ImGui::TextUnformatted("Reload DEMOCITY.SC2?");
#else
            if (dialog_==Dialog::Open || dialog_==Dialog::Save) {
                ImGui::TextUnformatted("City file (.SC2)");
                ImGui::SetNextItemWidth(-1);
                if (ImGui::InputText("##path",path_,sizeof path_)) overwrite_=false;
                if (overwrite_) ImGui::TextUnformatted("Replace the existing file?");
            } else if (dialog_==Dialog::New) {
                ImGui::InputText("Name",name_,sizeof name_);
                ImGui::Combo("Year",&yearIndex_,"1900\0""1950\0""2000\0""2050\0");
                ImGui::Combo("Difficulty",&difficulty_,"Easy\0Medium\0Hard\0");
                ImGui::InputInt("Terrain seed",&seed_);
                ImGui::Checkbox("River",&land_.river); ImGui::SameLine();
                ImGui::Checkbox("Coast",&land_.coast);
            }
#endif
            if (ImGui::Button(overwrite_?"Replace":title)) {
                try { Confirm(); } catch (const std::exception& e) { error_=e.what(); }
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape)) dialog_=Dialog::None;
        }
        if (!error_.empty()) ImGui::TextWrapped("%s",error_.c_str());
        if (dialog_==Dialog::None) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }

    void Menus()
    {
        if (!ImGui::BeginMenuBar()) return;
        if (ImGui::BeginMenu("File")) {
#ifdef SIMCITY2K_DEMO
            if (ImGui::MenuItem("Reload demo city")) Ask(Dialog::Open);
#else
            if (ImGui::MenuItem("New city...")) Ask(Dialog::New);
            if (ImGui::MenuItem("Load city...")) Ask(Dialog::Open);
            if (ImGui::MenuItem("Save city as...")) Ask(Dialog::Save);
#endif
            ImGui::Separator();
            if (ImGui::MenuItem("Quit")) Ask(Dialog::Quit);
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Audio")) {
            if (!audio_.Available()) ImGui::TextDisabled("No playback device");
            ImGui::BeginDisabled(!audio_.Available());
#ifdef SC2K_HAVE_DBOPL
            if (ImGui::MenuItem("Music",nullptr,&music_)) audio_.SetMusic(music_);
#endif
            if (ImGui::MenuItem("Sound effects",nullptr,&effects_)) audio_.SetEffects(effects_);
            ImGui::EndDisabled();
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Disasters")) {
            using D=sim::Disaster;
            auto request=[&](const char* label,D d) {
                if (!ImGui::MenuItem(label)) return;
                auto target=map_.selection.value_or(Tile{64,64});
                if (!city_->session.RequestDisaster(d,{target.x,target.y})) map_.message="Disaster unavailable";
                else map_.message="Disaster queued";
            };
            request("Fire",D::Fire); request("Flood",D::Flood); request("Earthquake",D::Earthquake);
            request("Tornado",D::Tornado); request("Monster",D::Monster);
            ImGui::EndMenu();
        }
        const auto& s=city_->session;
        const auto date=s.Calendar();
        constexpr const char* months[]={"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
        ImGui::TextColored({.54f,.91f,.81f,1},"   %s    %s %u     $%d     Pop. %u",s.City().name.c_str(),
                           months[date.month%12],date.year,int(s.State().treasury),unsigned(s.State().census.population));
        ImGui::EndMenuBar();
    }

    void Choose(const char* label,Tool tool)
    {
        if (ImGui::Selectable(label,tool==map_.tool)) {
            map_.tool=tool;
            map_.message.clear();
            Audio::Effect(505);
        }
    }

    void Sidebar()
    {
        using namespace sim;
        auto& session=city_->session;
        auto& nav=city_->view;
        auto& view=nav.Viewport();
        ImGui::SeparatorText("Simulation");
        int speed=int(session.CurrentSpeed())-1;
        ImGui::SetNextItemWidth(-1);
        if (ImGui::Combo("##speed",&speed,"Paused\0Turtle\0Llama\0Cheetah\0Swallow\0"))
            session.SetSpeed(Speed(speed+1));
        ImGui::SeparatorText("Map");
        if (ImGui::Button("-")) { nav.Zoom(-1,map_.Width()/2,map_.Height()/2); map_.Invalidate(); }
        ImGui::SameLine();
        if (ImGui::Button("+")) { nav.Zoom(1,map_.Width()/2,map_.Height()/2); map_.Invalidate(); }
        ImGui::SameLine();
        if (ImGui::Button("Center")) { nav.Reset(); map_.Invalidate(); }
        ImGui::SameLine();
        if (ImGui::Button("Rotate")) { nav.SetTurns(session.City(),view.turns+1); map_.Invalidate(); }
        bool below=view.underground;
        if (ImGui::Checkbox("Underground",&below)) {
            nav.SetUnderground(below);
            nav.SetDataLayer(render::DataLayer::Off);
            map_.Invalidate();
        }
        int layer=int(view.dataLayer);
        ImGui::SetNextItemWidth(-1);
        if (ImGui::Combo("##layer",&layer,"City view\0Traffic\0Population\0Growth\0Crime\0Police\0Pollution\0Land value\0Fire\0Power\0Water\0Growth trend\0")) {
            nav.SetDataLayer(render::DataLayer(layer));
            map_.Invalidate();
        }
        ImGui::SeparatorText("Tools");
        Choose("Inspect",{});
        Choose("Bulldoze",EditTool::Clear);
        Choose("Road",TransportTool::Road);
        Choose("Power line",TransportTool::PowerLine);
        Choose("Water pipe",TransportTool::Pipe);
        if (ImGui::CollapsingHeader("Zoning",ImGuiTreeNodeFlags_DefaultOpen)) {
            constexpr const char* names[]={"Dezone","Light residential","Dense residential","Light commercial",
                "Dense commercial","Light industrial","Dense industrial",nullptr,"Airport","Seaport"};
            for (int i=0;i<10;++i) if (names[i]) Choose(names[i],i);
        }
        if (ImGui::CollapsingHeader("Transport")) {
            Choose("Rail",TransportTool::Rail); Choose("Subway",TransportTool::Subway);
            Choose("Highway",TransportTool::Highway); Choose("Ramp",TransportTool::Ramp);
        }
        if (ImGui::CollapsingHeader("Buildings")) {
            for (int i=0;i<=int(FacilityKind::Marina);++i) {
                const auto kind=FacilityKind(i);
                if (auto spec=FacilityOption(session.State(),kind)) {
                    auto label=std::string(spec->name)+"   $"+std::to_string(spec->cost);
                    Choose(label.c_str(),kind);
                }
            }
        }
        if (ImGui::CollapsingHeader("Terrain")) {
            Choose("Trees",EditTool::Trees); Choose("Water",EditTool::Water);
            Choose("Raise",EditTool::Raise); Choose("Lower",EditTool::Lower);
        }
    }

public:
    Desktop(const std::filesystem::path& root,const std::filesystem::path& path)
        : assets_(root),profile_({1,1,1},std::move(assets_.metrics),std::uint8_t{0}),
          city_(City::Load(path,profile_)),audio_(root),demo_(root/"DEMOCITY.SC2")
    {
        nextBeat_=SDL_GetTicks()+200;
        audio_.Cue(audio::MusicEvent::Enable);
        Audio::Effect(505);
    }
    void Quit() { if (dialog_==Dialog::None) Ask(Dialog::Quit); }
    bool Running() const { return running_; }

    void Pump()
    {
        audio_.Pump();
        auto now=SDL_GetTicks();
        auto& session=city_->session;
        if (dialog_!=Dialog::None) { nextBeat_=now+200; return; }
        if (now>=nextBeat_) {
            nextBeat_=std::max(nextBeat_+200,now+1);
            session.Heartbeat();
            render::CyclePalette(assets_.palette,session.HeartbeatTicks()==0);
            map_.Invalidate();
        }
        try {
            if (city_->Advance(audio_)) map_.Invalidate();
            if (city_->decision) Ask(Dialog::Offer);
        } catch (const std::exception& e) {
            session.SetSpeed(sim::Speed::Pause);
            map_.message=e.what();
        }
    }

    void Draw(SDL_Renderer* renderer)
    {
        auto& io=ImGui::GetIO();
        ImGui::SetNextWindowPos({0,0});
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("City",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|
                     ImGuiWindowFlags_MenuBar|ImGuiWindowFlags_NoBringToFrontOnFocus|ImGuiWindowFlags_NoBackground);
        Menus();
        const float height=ImGui::GetContentRegionAvail().y-ImGui::GetFrameHeightWithSpacing();
        ImGui::BeginChild("tools",{240,height});
        Sidebar();
        ImGui::EndChild();
        ImGui::SameLine();
        ImGui::BeginChild("viewport",{0,height},ImGuiChildFlags_None,ImGuiWindowFlags_NoScrollbar);
        map_.Draw(audio_,renderer,assets_,*city_);
        ImGui::EndChild();
        if (map_.selection) {
            auto [x,y]=*map_.selection;
            int i=x*128+y;
            auto& c=city_->session.City();
            ImGui::Text("Tile %d, %d   Elevation %d   Building %d   Zone %d",x,y,c.altm[i]&31,c.xbld[i],c.xzon[i]&15);
        } else ImGui::TextDisabled("Right-drag to pan    Wheel to zoom    Left-click to inspect or build");
        ImGui::SameLine();
        ImGui::TextColored({1,.8f,.44f,1},"  %s",map_.message.c_str());
        Modal();
        ImGui::End();
    }

    bool CheckFrame(SDL_Renderer* renderer) const { return map_.CheckFrame(renderer); }
    void StartTest()
    {
        city_->session.SetSpeed(sim::Speed::Cheetah);
        audio_.SetMusic(false);
        audio_.SetEffects(false);
        audio_.MonitorMix();
        audio_.SetEffects(true);
    }
    void TestMusic()
    {
        if (!audio_.QueuedEffect() || !audio_.Mixed()) throw std::runtime_error("No WAV output");
        audio_.SetEffects(false);
#ifdef SC2K_HAVE_DBOPL
        audio_.MonitorMix();
        audio_.SetMusic(true);
#endif
    }
    unsigned Steps() const { return city_->session.Calendar().steps; }
    bool TestPassed() const {
        SDL_Log("Map %d, playback device %d, WAV %d, MIDI %d",map_.drawn,audio_.Available(),
                audio_.QueuedEffect(),audio_.QueuedMusic());
        return map_.drawn && audio_.QueuedEffect() && audio_.Mixed()
#ifdef SC2K_HAVE_DBOPL
            && audio_.QueuedMusic()
#endif
            ;
    }
};
} // namespace sc2k::sdl
