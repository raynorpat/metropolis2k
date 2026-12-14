#pragma once
#include "Toolbox.h"
#include "Help.h"
#include "QueryReport.h"
#include "FilePicker.h"
#include "Information.h"
#include "Demo.h"
#include "Finance.h"
#include "Newspaper.h"
#include "ui/QueryTile.h"
#include "render/PaletteCycle.h"
#include <cstdio>

namespace sc2k::sdl {
class Desktop {
    Assets assets_;
    tools::HeadlessNumericProfile profile_;
    std::unique_ptr<City> city_;
    Audio audio_;
    Map map_;
    Toolbox tools_;
    Information info_;
    Finance finance_;
    Newspaper paper_;
    DemoClock timer_;
    bool welcome_=true,editing_=false;
    int brush_=0,notice_=0,team_=-1,sports_=0;
    bool annualBudget_=false,accepted_=false;
    std::function<void()> modalFrame_;
    Surface about_{nullptr,SDL_DestroySurface};
    std::string savedPath_;
    Surface resultArt_{nullptr,SDL_DestroySurface};
    char label_[25]{};
    Help help_;
    QueryReport report_;
    FilePicker files_;
    std::filesystem::path path_;
    ImVec2 toolboxPos_{14,34};
    std::uint64_t replayAt_=0;
    std::unique_ptr<SDL_Texture,decltype(&SDL_DestroyTexture)> title_{nullptr,SDL_DestroyTexture};
    std::filesystem::path demo_;
    std::uint64_t nextBeat_=0;
    bool music_=true, effects_=true, running_=true;
    enum class Dialog { None, Open, Save, New, Quit, Offer, Notice, Budget, Ordinances, Paper, Help, About,
                        Plant, Arcology, Query, Sign, Bridge, Team, Scenario, Editor };
    Dialog dialog_=Dialog::None;
    char name_[32]="New City";
    int yearIndex_=0, difficulty_=0, seed_=42;
    sim::Landscape land_;
    bool overwrite_=false;
    std::string error_,noticeText_;

    bool CanSave() const
    {
#ifdef SIMCITY2K_DEMO
        return true; // Keep the demo restriction message accessible.
#else
        const auto& session=city_->session;
        const auto& state=session.State();
        const auto& phase=session.Phase22State();
        return state.controls.mode!=2 && !state.events.active && !state.events.pending &&
               !(phase && phase->terminal.scenarioActive);
#endif
    }

    bool ProtectedSource(const std::filesystem::path& path) const
    {
        std::error_code ec;
        return std::filesystem::equivalent(path,demo_,ec) ||
            (!city_->scenarioSource.empty() && std::filesystem::equivalent(path,city_->scenarioSource,ec));
    }


    struct BridgeChoice { int type, length, cost; };
    std::array<BridgeChoice,7> bridges_{};
    int bridgeCount_=0;

    void QuoteBridges(const sim::CityModel& city,const sim::SimulationState& state,sim::TransportDrag drag)
    {
        bridgeCount_=0;
        using T=sim::TransportTool;
        int first=drag.tool==T::PowerLine?0:drag.tool==T::Rail?1:drag.tool==T::Highway?5:2;
        int last=first==2?4:first==5?6:first;
        for (int i=first;i<=last;++i) {
            drag.bridgeType=i;
            auto route=sim::PlanTransport(city,state,drag);
            if (!route || !route->bridge || route->bridgeType!=i) continue;
            // The bridge price excludes the dry highway approach.
            int length=int(route->tiles.size());
            if (i>=5) length=length/4-int(route->grades.size());
            if (length>0) bridges_[bridgeCount_++]={i,length,i>=5?length*(i==5?200:300):route->charge};
        }
    }

    void Ask(Dialog dialog)
    {
        if (dialog==Dialog::Budget || dialog==Dialog::Ordinances) {
            finance_.Open(*city_,dialog==Dialog::Ordinances);
            if (dialog==Dialog::Budget)
                audio_.Cue(audio::MusicEvent::Budget,city_->session.SelectBudgetMusic());
        }
        if (dialog==Dialog::Bridge && map_.pending) {
            bridgeCount_=0;
            auto route=sim::PlanTransport(city_->session.City(),city_->session.State(),*map_.pending);
            if (route && route->bridge) QuoteBridges(city_->session.City(),city_->session.State(),*map_.pending);
        }
        if (dialog==Dialog::New) {
            yearIndex_=difficulty_=0;
            std::snprintf(name_,sizeof name_,"%s",String(895));
        }
        dialog_=dialog;
        overwrite_=false;
        error_.clear();
        if (dialog==Dialog::Help) help_.Open();
        if (dialog==Dialog::Open || dialog==Dialog::Save || dialog==Dialog::Scenario) {
            std::filesystem::path initial;
            if (dialog==Dialog::Open) initial=demo_;
            if (dialog==Dialog::Save) initial=savedPath_.empty()?"City.SC2":savedPath_;
            files_.Open(demo_.parent_path(),initial,dialog==Dialog::Save,dialog==Dialog::Scenario,error_);
        }
        Audio::Effect(505);
    }

    // Phase 0 owns a candidate until the callback returns. Pump presentation
    // and audio only while a modal is open, never a second simulation step.
    void BindHost()
    {
        auto& host=city_->host;
        host.playing=[this]{ return audio_.Playing(); };
        host.budgetMusic=[this](unsigned id){ audio_.Cue(audio::MusicEvent::Budget,id); };
        host.bank=&paper_.bank;
        host.newspaper=[this](const ui::Newspaper& issue) {
            if (!modalFrame_) return;
            paper_.Show(issue,demo_.parent_path());
            dialog_=Dialog::Paper;
            error_.clear();
            while (dialog_==Dialog::Paper) modalFrame_();
            nextBeat_=SDL_GetTicks()+200;
        };
        host.show=[this](sim::BudgetDraft& draft,unsigned month) {
            if (!modalFrame_) return false;
            finance_.Open(*city_,false);
            finance_.draft=std::make_unique<sim::BudgetDraft>(draft.Fork());
            finance_.callbackMonth=int(month);
            dialog_=Dialog::Budget;
            error_.clear();
            accepted_=false;
            annualBudget_=true;
            while (dialog_==Dialog::Budget) modalFrame_();
            annualBudget_=false;
            nextBeat_=SDL_GetTicks()+200;
            if (accepted_) draft=std::move(*finance_.draft);
            return accepted_;
        };
    }

    void Change(std::unique_ptr<City> next)
    {
        city_=std::move(next);
        savedPath_.clear();
        BindHost();
        map_.Reset();
        if (welcome_ && effects_) audio_.SetEffects(true);
        editing_=welcome_=false;
        tools_.routing=ui::PaletteRouting{};
        info_=Information{};
        timer_=DemoClock{};
        audio_.EndTerrain();
        nextBeat_=SDL_GetTicks()+200;
    }

    void Confirm()
    {
        if (dialog_==Dialog::Open || dialog_==Dialog::Save || dialog_==Dialog::Scenario) {
            path_=files_.Target();
            if (path_.empty()) { error_="Enter a file name."; return; }
            if (std::filesystem::is_directory(path_)) {
                files_.Browse(path_,error_);
                files_.name[0]=0;
                overwrite_=false;
                return;
            }
        }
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
        case Dialog::Scenario: {
            if (files_.browsing) {
                files_.scenarios.push_back(path_);
                files_.SortScenarios();
                files_.SelectScenario(path_);
                files_.browsing=false;
                error_.clear();
                return;
            }
            auto data=data::CityFile::Load(path_);
            if (!data || !data.scenario.Playable()) throw std::runtime_error("Choose a valid scenario file.");
            Change(City::Load(path_,profile_));
            break;
        }
#endif
        case Dialog::Editor: {
            auto model=sim::GenerateMap(land_,unsigned(seed_));
            if (!model) throw std::runtime_error("Unable to generate terrain");
            Change(std::make_unique<City>(*model,profile_));
            editing_=true;
            map_.action=0;
            break;
        }
#ifndef SIMCITY2K_DEMO
        case Dialog::Save: {
            if (!CanSave()) { error_="This city cannot be saved right now."; return; }
            if (ProtectedSource(path_)) {
                error_="Choose a different .SC2 file. The bundled city and scenarios are protected.";
                return;
            }
            if (!overwrite_ && std::filesystem::exists(path_)) {
                overwrite_=true;
                return;
            }
            const data::CitySaveTarget target{path_,overwrite_?data::CitySaveMode::Replace:data::CitySaveMode::CreateNew};
            if (data::SaveCity(city_->session,target,error_)!=data::CitySaveResult::Saved) return;
            city_->changed=false;
            savedPath_=path_;
            map_.message="City saved";
            break;
        }
#endif
        case Dialog::New: {
            std::string name=name_;
            name.erase(0,name.find_first_not_of(" \t"));
            name.erase(name.find_last_not_of(" \t")+1);
            if (name.empty()) name=String(895);
            auto model=editing_ ? std::make_unique<sim::CityModel>(city_->session.City()) :
                        sim::GenerateMap(land_,unsigned(seed_));
            if (!model) throw std::runtime_error("Unable to generate terrain");
            sim::ConfigureCity(*model,name,1900+50*yearIndex_,difficulty_+1,unsigned(seed_));
            Change(std::make_unique<City>(*model,profile_));
            city_->changed=true;
            break;
        }
        default: return;
        }
        dialog_=Dialog::None;
    }

    static int Question(const char* text)
    {
        auto p=ImGui::GetCursorScreenPos();
        auto* d=ImGui::GetWindowDrawList();
        d->AddCircleFilled({p.x+21,p.y+23},16,IM_COL32(35,100,178,255));
        d->AddText(ImGui::GetFont(),24,{p.x+15,p.y+10},white,"?");
        ImGui::Dummy({42,43});
        ImGui::SameLine();
        ImGui::TextWrapped("%s",text);
        ImGui::Spacing();
        ImGui::SetCursorPosX(ImGui::GetWindowWidth()-171);
        bool yes=RaisedButton("Yes",75);
        ImGui::SameLine();
        bool no=RaisedButton("No",75);
        return yes?6:no?7:0;
    }

    static bool ChoiceInfo(const char* title,const std::string& details)
    {
        ImGui::SetCursorPosX(ImGui::GetCursorPosX()+(ImGui::GetContentRegionAvail().x-43)/2);
        if (RaisedButton("INFO",43,19)) ImGui::OpenPopup(title);
        ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(),ImGuiCond_Always,{.5f,.5f});
        float width=std::max(134.f,ImGui::CalcTextSize(details.c_str()).x+28);
        ImGui::SetNextWindowSize({width,134});
        bool open=true;
        if (!ImGui::BeginPopupModal(title,&open,ImGuiWindowFlags_NoResize)) return false;
        ImGui::SetCursorPos({14,48});
        ImGui::TextUnformatted(details.c_str());
        ImGui::SetCursorPos({width-91,99});
        if (RaisedButton("OK",75) || ImGui::IsKeyPressed(ImGuiKey_Escape) ||
            ImGui::IsKeyPressed(ImGuiKey_Enter)) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
        return true;
    }

    bool ChoiceButton(int tile,int cost,const char* name=nullptr)
    {
        auto p=ImGui::GetCursorScreenPos();
        const float width=ImGui::GetContentRegionAvail().x;
        const float height=name?174.f:86.f;
        bool chosen=RaisedButton("##purchase",width,height);
        auto* d=ImGui::GetWindowDrawList();
        auto caption=[&](const char* text,float y) {
            d->AddText({p.x+(width-ImGui::CalcTextSize(text).x)/2,p.y+y},ink,text);
        };
        if (name) caption(name,3);
        caption(("$"+std::to_string(cost)).c_str(),height-15);
        auto sprite=assets_.large.Find(1000+tile);
        if (sprite && sprite->width && sprite->height) {
            float scale=std::min({1.f,(width-8)/sprite->width,(height-(name?35:18))/sprite->height});
            int w=int(scale*sprite->width),h=int(scale*sprite->height);
            float left=p.x+int((width-w)/2),top=p.y+height-17-h;
            for (int y=0;y<h;++y) for (int x=0;x<w;++x) {
                int sx=x*sprite->width/w,sy=y*sprite->height/h;
                if (!sprite->Opaque(sx,sy)) continue;
                auto c=assets_.palette.colors[sprite->Pixel(sx,sy)];
                d->AddRectFilled({left+x,top+y},{left+x+1,top+y+1},IM_COL32(c.r,c.g,c.b,255));
            }
        }
        return chosen;
    }

    void Detail()
    {
        auto& session=city_->session;
        if (dialog_==Dialog::Budget || dialog_==Dialog::Ordinances) {
            bool summary=!finance_.standalone;
            auto origin=ImGui::GetCursorScreenPos();
            bool advising=finance_.adviser>=0 || (summary && finance_.book>=0);
            finance_.Draw(*city_);
            if (advising || finance_.adviser>=0 || (summary && finance_.book>=0)) return;
            if (summary) ImGui::SetCursorScreenPos({origin.x+306,origin.y});
            auto buttonPos=ImGui::GetCursorScreenPos();
            bool done=ImGui::Button(summary?"Done":"OK",{67,23});
            Edge(buttonPos,67,23,ImGui::IsItemActive());
            if (done) {
                if (annualBudget_) {
                    accepted_=true;
                    dialog_=Dialog::None;
                } else if (session.CommitBudget(*finance_.draft)) {
                    city_->changed=true;
                    dialog_=Dialog::None;
                } else error_="Budget changes could not be applied.";
            }
            if (summary) {
                if (ImGui::IsKeyPressed(ImGuiKey_Escape)) CloseDialog();
                return;
            }
            ImGui::SameLine();
        } else if (dialog_==Dialog::Plant || dialog_==Dialog::Arcology) {
            const bool plant=dialog_==Dialog::Plant;
            using K=sim::FacilityKind;
            if (plant) {
                ImGui::SetCursorPosX(251);
                if (RaisedButton("Cancel",55)) { CloseDialog(); return; }
            }
            bool info=false;
            ImGui::PushStyleVar(ImGuiStyleVar_CellPadding,{3,1});
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{4,2});
            if (ImGui::BeginTable("choices",plant?3:4,ImGuiTableFlags_SizingStretchSame |
                                  (plant?ImGuiTableFlags_Borders:0))) {
                for (int i=0;i<(plant?9:4);++i) {
                    ImGui::TableNextColumn();
                    auto kind=K(i+(plant?0:int(K::Plymouth)));
                    auto spec=sim::FacilityOption(session.State(),kind);
                    if (!spec) { ImGui::Dummy({1,plant?122.f:195.f}); continue; }
                    ImGui::PushID(i);
                    if (plant) ImGui::TextUnformatted(spec->name);
                    auto size=std::to_string(spec->size);
                    info|=ChoiceInfo(spec->name,size+" x "+size+" tiles, $"+std::to_string(spec->cost));
                    if (ChoiceButton(spec->id,spec->cost,plant?nullptr:spec->name)) {
                        (plant?tools_.plant:tools_.arco)=kind;
                        tools_.Select(plant?3:5,plant?32839:32849,*city_,map_);
                        dialog_=Dialog::None;
                    }
                    ImGui::PopID();
                }
                ImGui::EndTable();
            }
            ImGui::PopStyleVar(2);
            if (!plant) {
                ImGui::SetCursorPosX((ImGui::GetWindowWidth()-75)/2);
                if (RaisedButton("Cancel",75)) CloseDialog();
            }
            if (!info && ImGui::IsKeyPressed(ImGuiKey_Escape)) CloseDialog();
            return;
        } else if (dialog_==Dialog::Bridge && map_.pending) {
            auto drag=*map_.pending;
            auto commit=[&]{
                map_.Finish(*city_,session.CommitTransport(drag));
                CloseDialog();
            };
            bool info=false;
            if (bridgeCount_) {
                if (RaisedButton("Cancel",55)) { CloseDialog(); return; }
                constexpr int tiles[]={92,90,87,86,83,74,107};
                if (ImGui::BeginTable("bridges",bridgeCount_,ImGuiTableFlags_Borders|ImGuiTableFlags_SizingStretchSame)) {
                    for (int i=0;i<bridgeCount_;++i) {
                        const auto [type,length,cost]=bridges_[i];
                        ImGui::TableNextColumn();
                        ImGui::PushID(type);
                        auto title=String(247+type);
                        auto pos=ImGui::GetCursorScreenPos();
                        ImGui::GetWindowDrawList()->AddText(pos,ink,title);
                        ImGui::Dummy({1,ImGui::GetFontSize()});
                        auto price=std::to_string(length)+(type>=5?" sections at $":" tiles at $")+
                            std::to_string(cost/length)+(type>=5?" per section":" per tile")+"\nTotal $"+std::to_string(cost);
                        info|=ChoiceInfo(title,price);
                        if (ChoiceButton(tiles[type],cost)) { drag.bridgeType=type; commit(); }
                        ImGui::PopID();
                    }
                    ImGui::EndTable();
                }
            } else {
                int answer=Question(String(drag.tool==sim::TransportTool::Road?109:
                    drag.tool==sim::TransportTool::Rail?110:246));
                if (answer) { drag.connect=answer==6; commit(); }
            }
            if (bridgeCount_ && !info && ImGui::IsKeyPressed(ImGuiKey_Escape)) CloseDialog();
            return;
        } else if (dialog_==Dialog::Query || dialog_==Dialog::Sign || dialog_==Dialog::Team) {
            auto [x,y]=*map_.selection;
            unsigned tag=session.City().xtxt?(*session.City().xtxt)[x*128+y]:0;
            if (dialog_==Dialog::Query) {
                auto q=ui::QueryTile(session.City(),session.State(),sim::BuildingCatalog{},x,y);
                if (q) {
                    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{5,7});
                    auto number=[](std::optional<int> n) { return n?std::to_string(*n):"N/A"; };
                    auto rating=[](std::optional<int> n) {
                        return n?std::string(String(ui::RatingId(*n)))+" ("+std::to_string(*n)+")":"N/A";
                    };
                    constexpr int zones[]={777,769,769,770,770,771,771,772,773,774,774,773};
                    std::string zone=unsigned(q->zone)<12?String(zones[q->zone]):"Unknown";
                    if (q->zone>=1 && q->zone<=6) zone+=" ("+std::string(String(q->zone%2?775:776))+")";
                    ImGui::TextUnformatted(*label_?label_:String(q->nameId));
                    ImGui::SameLine(168); ImGui::Text("%d, %d",x,y);
                    ImGui::Separator();
                    ImGui::TextUnformatted(zone.c_str());
                    ImGui::Text("%d feet",q->altitude);
                    ImGui::SameLine(150);
                    if (q->landValue) ImGui::Text("$%d/acre",*q->landValue);
                    else ImGui::TextUnformatted("N/A");
                    ImGui::Text("Power      %s",String(q->powered?819:820));
                    ImGui::SameLine(150); ImGui::Text("Water      %s",String(q->watered?819:820));
                    ImGui::Text("Crime       %s",rating(q->crime).c_str());
                    ImGui::Text("Pollution   %s",rating(q->pollution).c_str());
                    if (q->carsPerMinute) ImGui::Text("%d cars/min",*q->carsPerMinute);
                    else ImGui::TextUnformatted("N/A");
                    ImGui::SameLine(150); ImGui::Text("Density %s",number(q->population).c_str());
                    ImGui::Text("Police %s",number(q->police).c_str());
                    ImGui::SameLine(150); ImGui::Text("Fire %s",number(q->fire).c_str());
                    if (q->owner) ImGui::Text("%d x %d at %d, %d",q->owner->size,q->owner->size,q->owner->x,q->owner->y);
                    if (q->monthlyGallons) ImGui::Text("Monthly supply    %d gallons",*q->monthlyGallons);
                    if (q->storedGallons) ImGui::Text("Storage    %d gallons",*q->storedGallons);
                    ImGui::Spacing();
                    ImGui::PopStyleVar();
                }
                auto& city=session.City();
                unsigned type=tag>=51 && tag<=200 && city.xmic?(*city.xmic)[(tag-51)*8]:0;
                if (report_.Draw(type,session.State())) return;
                if (tag && tag<=200) {
                    if (ImGui::Button("Rename")) { dialog_=Dialog::Sign; ImGui::CloseCurrentPopup(); }
                    ImGui::SameLine(114);
                } else ImGui::SetCursorPosX(114);
                auto pos=ImGui::GetCursorScreenPos();
                if (ImGui::Button("OK",{75,23}) || ImGui::IsKeyPressed(ImGuiKey_Escape)) CloseDialog();
                Edge(pos,75,23,ImGui::IsItemActive());
                return;
            } else {
                const bool team=dialog_==Dialog::Team;
                if (team) {
                    ImGui::TextUnformatted("Team Name");
                    ImGui::SameLine(80);
                } else ImGui::Dummy({1,23});
                ImGui::SetNextItemWidth(-1);
                if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
                bool save=ImGui::InputText("##name",label_,sizeof label_,ImGuiInputTextFlags_EnterReturnsTrue);
                bool remove=false;
                if (team) {
                    ImGui::TextUnformatted("Team Sport");
                    ImGui::SameLine(80);
                    ImGui::SetNextItemWidth(-1);
                    if (ImGui::BeginCombo("##sport",team_<0?"":String(786+team_))) {
                        for (int i=0;i<5;++i) {
                            if ((sports_&(1<<i)) && ImGui::Selectable(String(786+i),i==team_)) {
                                team_=i;
                                error_.clear();
                                std::snprintf(label_,sizeof label_,"%.24s",
                                    reinterpret_cast<const char*>(session.State().labels[251+i].data()));
                            }
                        }
                        ImGui::EndCombo();
                    }
                    ImGui::Dummy({1,24});
                    ImGui::SetCursorPosX(94);
                    save=RaisedButton("Done",50) || save;
                } else {
                    ImGui::Dummy({1,10});
                    ImGui::SetCursorPosX(42);
                    save=RaisedButton("OK",49,21) || save;
                    ImGui::SameLine(114);
                    if (RaisedButton("Cancel",50,21)) { CloseDialog(); return; }
                    ImGui::SameLine(187);
                    ImGui::BeginDisabled(!tag || tag>200);
                    remove=RaisedButton("Delete",49,21);
                    ImGui::EndDisabled();
                }
                if (ImGui::IsKeyPressed(ImGuiKey_Escape)) { CloseDialog(); return; }
                if (save || remove) {
                    if (team && team_<0) { Audio::Effect(501); error_=String(400); }
                    else if (session.CommitLabel(x,y,tag,remove?"":label_,team?team_:-1)) {
                        city_->changed=true; map_.Invalidate(); dialog_=Dialog::None;
                    } else error_=String(263);
                }
                return;
            }
        } else if (dialog_==Dialog::Paper) {
            if (paper_.Draw(*city_)) dialog_=Dialog::None;
            return;
        } else if (dialog_==Dialog::Notice) {
            if (CityResult()) {
                if (resultArt_) {
                    Blit(resultArt_.get(),ImGui::GetCursorScreenPos(),0,resultArt_->w,resultArt_->h,false,0,
                         147.f/resultArt_->w,124.f/resultArt_->h);
                }
                ImGui::Dummy({147,124});
                ImGui::SameLine(166);
                auto message=std::string(String(notice_));
                for (std::size_t i=0;(i=message.find("\r\n",i))!=std::string::npos;)
                    message.replace(i,2," ");
                ImGui::BeginChild("##result",{152,124});
                ImGui::TextWrapped("%s",message.c_str());
                ImGui::EndChild();
                ImGui::SetCursorPosX(65);
            } else {
                ImGui::TextWrapped("%s",notice_?String(notice_):noticeText_.c_str());
                ImGui::SetCursorPosX(ImGui::GetWindowWidth()-90);
            }
            if (RaisedButton("OK",CityResult()?36:75) || ImGui::IsKeyPressed(ImGuiKey_Enter) ||
                ImGui::IsKeyPressed(ImGuiKey_Escape)) CloseDialog();
            return;
        } else if (dialog_==Dialog::Help) {
            help_.Draw();
        } else if (dialog_==Dialog::About) {
            if (about_) {
                ImGui::SetCursorPos({1,ImGui::GetFrameHeight()});
                Blit(about_.get(),ImGui::GetCursorScreenPos(),0,about_->w,about_->h);
                ImGui::Dummy({float(about_->w),float(about_->h)});
            } else ImGui::SeparatorText("SimCity 2000");
            ImGui::SetCursorPosX(175);
            auto pos=ImGui::GetCursorScreenPos();
            if (ImGui::Button("OK",{75,23}) || ImGui::IsKeyPressed(ImGuiKey_Escape)) CloseDialog();
            Edge(pos,75,23,ImGui::IsItemActive());
            if (audio_.Playing()) replayAt_=SDL_GetTicks()+5050;
            else if (SDL_GetTicks()>=replayAt_) {
                audio_.Cue(audio::MusicEvent::About);
                replayAt_=SDL_GetTicks()+5050;
            }
            return;
        }
        bool cancel=dialog_==Dialog::Ordinances;
        if (ImGui::Button(cancel?"Cancel":"Close") || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            CloseDialog();
        }
    }

    bool CityResult() const { return dialog_==Dialog::Notice && notice_>=285 && notice_<=287; }

    void Modal()
    {
        if (dialog_==Dialog::None) return;
        constexpr const char* titles[]={"","Load City","Save City As","Start New City","Quit","Military Base",
            "SimCity 2000","Budget","Ordinances","Newspaper","Contents","About SimCity 2000",
            "Select Power Plant","Select Arcology","Query Tile","Enter Sign Text","Select Bridge","Pick a Team and Name It","Select Scenario","Edit New Map"};
        bool picking=dialog_==Dialog::Open || dialog_==Dialog::Save || dialog_==Dialog::Scenario;
        auto title=dialog_==Dialog::Help?(help_.version?"Version Information":"SimCity 2000 Help"):titles[int(dialog_)];
        const bool question=dialog_==Dialog::Offer || (dialog_==Dialog::Bridge && !bridgeCount_);
        if (question) title="SimCity 2000";
        if (!ImGui::IsPopupOpen(title)) ImGui::OpenPopup(title);
        ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(),ImGuiCond_Always,{.5f,.5f});
        const bool scenarioList=dialog_==Dialog::Scenario && !files_.browsing;
        float width=450;
        if (dialog_==Dialog::New) width=302;
        else if (CityResult()) width=330;
        else if (dialog_==Dialog::Notice) {
            auto text=notice_?String(notice_):noticeText_.c_str();
            width=std::clamp(ImGui::CalcTextSize(text).x+48,234.f,450.f);
        }
        else if (scenarioList) width=390;
        else if (picking) width=570;
        else if (dialog_==Dialog::Help) width=help_.version?390:720;
        else if (dialog_==Dialog::About) width=284;
        else if (dialog_==Dialog::Ordinances) width=486;
        else if (dialog_==Dialog::Budget) width=390;
        else if (dialog_==Dialog::Query) width=306;
        else if (dialog_==Dialog::Sign) width=280;
        else if (dialog_==Dialog::Arcology) width=460;
        else if (dialog_==Dialog::Plant) width=320;
        else if (dialog_==Dialog::Bridge) width=bridgeCount_?bridgeCount_*120.f+16:340;
        else if (dialog_==Dialog::Team) width=238;
        else if (dialog_==Dialog::Paper) width=539;
        ImGui::SetNextWindowSize({width,dialog_==Dialog::Paper?421.f:0.f});
        ImGui::SetNextWindowSizeConstraints({0,0},{width,ImGui::GetIO().DisplaySize.y-20});
        bool open=true;
        // A pending military decision requires an explicit Yes or No.
        auto flags=ImGuiWindowFlags_AlwaysAutoResize | (dialog_==Dialog::New || dialog_==Dialog::Query?ImGuiWindowFlags_NoTitleBar:0);
        if (scenarioList || CityResult()) flags|=ImGuiWindowFlags_NoTitleBar;
        if (dialog_==Dialog::Paper) flags=ImGuiWindowFlags_NoDecoration;
        if (!ImGui::BeginPopupModal(title,question?nullptr:&open,flags)) {
            if (!open) CloseDialog();
            return;
        }
        if (dialog_==Dialog::Offer) {
            int answer=Question(String(240));
            if (answer && city_->session.ResolveDecision(city_->decision->id,answer,error_)) {
                city_->decision.reset();
                dialog_=Dialog::None;
            }
        } else if (dialog_>=Dialog::Notice && dialog_<=Dialog::Team) Detail();
        else {
            if (!welcome_ && !editing_ && dialog_!=Dialog::Save && city_->changed)
                ImGui::TextUnformatted("Continuing will discard unsaved city changes.");
            if (dialog_==Dialog::Quit) ImGui::TextUnformatted("Close the city and exit?");
            if (scenarioList) {
                bool cancel=false;
                if (files_.ScenarioList(assets_.palette,cancel)) {
                    try { Confirm(); } catch (const std::exception& e) { error_=e.what(); }
                }
                if (cancel) CloseDialog();
            } else DrawSetup(picking,title);
        }
        if (!error_.empty()) ImGui::TextWrapped("%s",error_.c_str());
        if (dialog_==Dialog::None) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }

    void DrawSetup(bool picking,const char* title)
    {
        bool submit=false;
        if (picking) {
            submit=files_.Draw(overwrite_,error_);
        } else if (dialog_==Dialog::New || dialog_==Dialog::Editor) {
            if (dialog_==Dialog::New) {
                ImGui::Dummy({1,4});
                ImGui::SetCursorPosX(33);
                ImGui::SetNextItemWidth(234);
                if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
                submit=ImGui::InputText("##name",name_,sizeof name_,ImGuiInputTextFlags_AutoSelectAll|ImGuiInputTextFlags_EnterReturnsTrue);
                ImGui::Spacing();
                const char* difficulty[]={"Easy","Medium","Hard"};
                const char* funding[]={"$20,000","$10,000","$10K Bond"};
                ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,{2,1});
                for (int i=0;i<4;++i) {
                    if (i<3) {
                        ImGui::SetCursorPosX(23);
                        ImGui::RadioButton(difficulty[i],&difficulty_,i);
                        ImGui::SameLine(110);
                        ImGui::TextUnformatted(funding[i]);
                        ImGui::SameLine(206);
                    } else ImGui::SetCursorPosX(206);
                    ImGui::RadioButton(std::to_string(1900+i*50).c_str(),&yearIndex_,i);
                }
                ImGui::PopStyleVar();
                ImGui::SetCursorPosX(128);
            } else if (editing_) {
                ImGui::TextWrapped("Replace the current terrain with a new map?");
                ImGui::InputInt("Terrain seed",&seed_);
            } else if (!editing_) {
                ImGui::InputInt("Terrain seed",&seed_);
                ImGui::SliderInt("Hills",&land_.hills,0,47);
                ImGui::SliderInt("Water",&land_.water,0,47);
                ImGui::SliderInt("Trees",&land_.trees,0,47);
                ImGui::Checkbox("River",&land_.river); ImGui::SameLine();
                ImGui::Checkbox("Coast",&land_.coast);
            }
        }
        if (picking) ImGui::SetCursorPosX(ImGui::GetWindowWidth()-182);
        const bool setup=dialog_==Dialog::New;
        const char* action=setup?"Done":overwrite_?"Replace":picking?(dialog_==Dialog::Save?"Save":"Open"):title;
        auto button=ImGui::GetCursorScreenPos();
        bool hit=ImGui::Button(action,{picking?85.f:setup?46.f:0.f,setup?27.f:0.f});
        if (setup) Edge(button,46,27,ImGui::IsItemActive());
        if (hit || submit) {
            try { Confirm(); } catch (const std::exception& e) { error_=e.what(); }
        }
        if (!setup) ImGui::SameLine();
        if ((!setup && ImGui::Button("Cancel",{picking?75.f:0.f,0})) || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
            CloseDialog();
        }
    }

    void FileAction(Dialog action)
    {
#ifdef SIMCITY2K_DEMO
        if (action==Dialog::Open && welcome_) {
            Change(City::Load(demo_,profile_));
            return;
        }
        if (action==Dialog::Open || action==Dialog::Save || action==Dialog::Scenario) {
            notice_=83;
            Ask(Dialog::Notice);
            return;
        }
#endif
        Ask(action);
    }

    void Menus()
    {
        if (!ImGui::BeginMenuBar()) return;
        auto& session=city_->session;
        const auto& settings=session.State().settings;
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("Load City","Ctrl+L")) FileAction(Dialog::Open);
            if (ImGui::MenuItem("New City","Ctrl+N")) FileAction(Dialog::New);
            if (ImGui::MenuItem("Edit New Map","Ctrl+E")) FileAction(Dialog::Editor);
            if (ImGui::MenuItem("Load Scenario","Ctrl+Z")) FileAction(Dialog::Scenario);
            ImGui::Separator();
            if (ImGui::MenuItem("Save City","Ctrl+S",false,CanSave())) FileAction(Dialog::Save);
            if (ImGui::MenuItem("Save City As...",nullptr,false,CanSave())) FileAction(Dialog::Save);
            ImGui::Separator();
            if (ImGui::MenuItem("Exit","Ctrl+X")) Quit();
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Speed",!editing_)) {
            constexpr const char* speeds[]={"Pause","Turtle","Llama","Cheetah","African Swallow"};
            for (int i=0;i<5;++i)
                if (ImGui::MenuItem(speeds[i],nullptr,int(session.CurrentSpeed())==i+1))
                    session.SetSpeed(sim::Speed(i+1));
            ImGui::EndMenu();
        }
        auto toggle=[&](const char* label,sim::CityOption option,bool on) {
            if (ImGui::MenuItem(label,nullptr,on) && session.ToggleOption(option)) city_->changed=true;
        };
        if (ImGui::BeginMenu("Options")) {
            toggle("Auto-Budget",sim::CityOption::AutoBudget,settings.automaticBudget);
            toggle("Auto-Goto",sim::CityOption::AutoGoto,settings.autoGoto);
            if (ImGui::MenuItem("Sound Effects",nullptr,&effects_,audio_.Available())) audio_.SetEffects(effects_);
#ifdef SC2K_HAVE_DBOPL
            if (ImGui::MenuItem("Music",nullptr,&music_,audio_.Available())) audio_.SetMusic(music_);
#endif
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Disasters",!editing_)) {
            using D=sim::Disaster;
            auto request=[&](const char* label,D kind) {
                if (!ImGui::MenuItem(label)) return;
                auto tile=city_->view.Pick(session.City(),map_.Width()/2,map_.Height()/2);
                const auto& saved=session.State().viewport;
                auto centre=tile.value_or(Tile{int(saved.centreX),int(saved.centreY)});
                map_.message=session.RequestDisaster(kind,{centre.x,centre.y})?"":"Disaster unavailable";
            };
            request("Fire",D::Fire); request("Flood",D::Flood); request("Air Crash",D::AirCrash);
            request("Tornado",D::Tornado); request("Earthquake",D::Earthquake);
            request("Monster",D::Monster); request("Hurricane",D::Hurricane); request("Rioters",D::Riot);
            ImGui::Separator();
            if (ImGui::MenuItem("No Disasters",nullptr,bool(settings.eventSuppression)) && session.ToggleDisasters())
                city_->changed=true;
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Windows",!editing_)) {
            if (ImGui::MenuItem("Reset Toolbox Position")) toolboxPos_={14,34};
            ImGui::Separator();
            if (ImGui::MenuItem("Budget","Ctrl+B")) Ask(Dialog::Budget);
            if (ImGui::MenuItem("Ordinances","Ctrl+O")) Ask(Dialog::Ordinances);
            constexpr const char* names[]={"Map","Population","Neighbors","Graphs","Industry"};
            for (int i:{1,4,3,2,0}) ImGui::MenuItem(names[i],nullptr,&info_.open[i]);
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Newspaper",!editing_)) {
            toggle("Subscription",sim::CityOption::Subscription,settings.newspaperSubscription);
            toggle("Extra!!!",sim::CityOption::Extra,settings.newspaperExtra);
            ImGui::Separator();
            for (unsigned i=0;i<sim::PublicationCount(session.State());++i)
                if (ImGui::MenuItem(String(360+i),nullptr,settings.newspaperSelection==i) && session.SelectPublication(i)) {
                    city_->changed=true;
                    paper_.Publish(*city_,i,demo_.parent_path());
                    Ask(Dialog::Paper);
                }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Help")) {
            if (ImGui::MenuItem("Contents","F1")) Ask(Dialog::Help);
            if (ImGui::MenuItem("Version Information...",nullptr,false,!help_.release.empty())) {
                Ask(Dialog::Help);
                help_.Open(true);
            }
            ImGui::Separator();
            if (ImGui::MenuItem("About SimCity 2000...")) { Ask(Dialog::About); replayAt_=SDL_GetTicks()+5050; audio_.Cue(audio::MusicEvent::About); }
            ImGui::EndMenu();
        }
        ImGui::EndMenuBar();
        if (dialog_==Dialog::None && ImGui::IsKeyPressed(ImGuiKey_F1,false)) Ask(Dialog::Help);
        if (dialog_!=Dialog::None || ImGui::GetIO().WantTextInput || !ImGui::GetIO().KeyCtrl) return;
        auto key=[](ImGuiKey k){return ImGui::IsKeyPressed(k,false);};
        if (key(ImGuiKey_X)) Quit();
        if (key(ImGuiKey_S) && CanSave()) FileAction(Dialog::Save);
        if (key(ImGuiKey_L)) FileAction(Dialog::Open);
        if (key(ImGuiKey_N)) FileAction(Dialog::New);
        if (key(ImGuiKey_E)) FileAction(Dialog::Editor);
        if (key(ImGuiKey_Z)) FileAction(Dialog::Scenario);
        if (editing_) return;
        if (key(ImGuiKey_B)) Ask(Dialog::Budget);
        if (key(ImGuiKey_O)) Ask(Dialog::Ordinances);
        constexpr ImGuiKey keys[]={ImGuiKey_M,ImGuiKey_C,ImGuiKey_H,ImGuiKey_G,ImGuiKey_I};
        for (int i=0;i<5;++i) if (key(keys[i])) info_.open[i]=!info_.open[i];
        if (key(ImGuiKey_P)) session.SetSpeed(sim::Speed::Pause);
        for (int i=1;i<=4;++i) if (key(ImGuiKey(ImGuiKey_0+i))) session.SetSpeed(sim::Speed(i+1));
    }

    void Welcome(SDL_Renderer* renderer)
    {
        if (!title_) {
            auto image=Bitmap(demo_.parent_path()/"TITLESCR.BMP");
            if (image) title_.reset(SDL_CreateTextureFromSurface(renderer,image.get()));
            if (title_) SDL_SetTextureScaleMode(title_.get(),SDL_SCALEMODE_NEAREST);
        }
        SDL_SetRenderDrawColor(renderer,0,0,0,255);
        SDL_RenderClear(renderer);
        if (title_) {
            auto size=ImGui::GetIO().DisplaySize;
            float w=0,h=0;
            SDL_GetTextureSize(title_.get(),&w,&h);
            float scale=std::min(size.x/w,size.y/h);
            SDL_FRect rect{(size.x-w*scale)/2,(size.y-h*scale)/2,w*scale,h*scale};
            SDL_RenderTexture(renderer,title_.get(),nullptr,&rect);
        }
        auto size=ImGui::GetIO().DisplaySize;
        float scale=std::min(size.x/640,size.y/480);
        ImGui::SetNextWindowPos({size.x/2+208*scale,size.y/2-30*scale},ImGuiCond_Always,{.5f,.5f});
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{14,15});
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,{4,10});
        ImGui::Begin("Welcome",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoMove);
        auto button=[](const char* text) {
            auto pos=ImGui::GetCursorScreenPos();
            bool hit=ImGui::Button(text,{122,28});
            Edge(pos,122,28,ImGui::IsItemActive());
            return hit;
        };
#ifdef SIMCITY2K_DEMO
        constexpr bool demo=true;
#else
        constexpr bool demo=false;
#endif
        if (button(demo?"Load Demo City":"Load City")) FileAction(Dialog::Open);
        if (button("Start New City")) FileAction(Dialog::New);
        if (button("Edit New Map")) FileAction(Dialog::Editor);
        ImGui::BeginDisabled(demo);
        if (button("Load Scenario")) FileAction(Dialog::Scenario);
        ImGui::EndDisabled();
        if (button("Quit")) running_=false;
        ImGui::PopStyleVar(2);
        Modal();
        ImGui::End();
    }

    void ToolboxAction(int slot)
    {
        auto& nav=city_->view;
        if (slot<0) return;
        if (slot==17 || slot==18) nav.SetTurns(city_->session.City(),nav.Viewport().turns+(slot==17?1:3));
        if (slot==19 || slot==20) nav.Zoom(slot==19?-1:1,map_.Width()/2,map_.Height()/2);
        if (slot>=22 && slot<=26) info_.open[slot-22]=!info_.open[slot-22];
        if (slot==27) Ask(Dialog::Budget);
        if (slot>=28 && slot<=31) map_.visible[slot-28]=!map_.visible[slot-28];
        if (slot==32) { nav.SetDataLayer(render::DataLayer::Off); nav.SetUnderground(!nav.Viewport().underground); }
        if (slot==33) Ask(Dialog::Help);
        if (slot==32839) Ask(Dialog::Plant);
        if (slot==32849) Ask(Dialog::Arcology);
        map_.Invalidate();
    }

    void Paint(Tile tile)
    {
        auto model=std::make_unique<sim::CityModel>(city_->session.City());
        int height=map_.targetHeight;
        if (sim::MapBrush(brush_)==sim::MapBrush::Stretch)
            height=std::clamp(height+map_.stretch,0,31);
        if (sim::PaintMap(*model,sim::MapBrush(brush_),tile.x,tile.y,height,unsigned(seed_)+city_->session.HeartbeatTicks())) {
            auto next=std::make_unique<City>(*model,profile_);
            next->view=city_->view;
            city_=std::move(next);
            BindHost();
            city_->changed=true;
            map_.Invalidate();
        }
    }

public:
    Desktop(const std::filesystem::path& root,const std::filesystem::path& path)
        : assets_(root),profile_({1,1,1},std::move(assets_.metrics),std::uint8_t{0}),
          city_(City::Load(path.empty()?root/"DEMOCITY.SC2":path,profile_)),audio_(root),demo_(root/"DEMOCITY.SC2")
    {
        welcome_=path.empty();
        std::ifstream version(root/"VERSION.INF");
        for (std::string line;help_.release.size()<4096 && std::getline(version,line);)
            help_.release+=line+"\n";
        if (auto image=Bitmap(root/"ABOUT.BMP")) {
            about_.reset(SDL_CreateSurface(282,180,SDL_PIXELFORMAT_RGBA32));
            if (about_ && !SDL_BlitSurfaceScaled(image.get(),nullptr,about_.get(),nullptr,SDL_SCALEMODE_NEAREST))
                about_.reset();
        }
        report_.text=data::TextBank::Load(root/"TEXT_USA.IDX",root/"TEXT_USA.DAT");
        paper_.Load(root);
        BindHost();
        nextBeat_=SDL_GetTicks()+200;
        audio_.Cue(audio::MusicEvent::Enable);
        Audio::Effect(505);
    }
    void SetModalFrame(std::function<void()> frame) { modalFrame_=std::move(frame); }
    void PumpAudio() { audio_.Pump(); }
    void Quit() { if (dialog_==Dialog::None) Ask(Dialog::Quit); }
    bool Running() const { return running_; }

    void CloseDialog()
    {
        if (dialog_==Dialog::Scenario && files_.browsing) {
            files_.browsing=false;
            error_.clear();
            return;
        }
        if (dialog_==Dialog::Bridge) map_.pending.reset();
        if (dialog_==Dialog::Notice) noticeText_.clear();
        if (dialog_==Dialog::Notice && (notice_==82 || notice_==286 || notice_==287)) {
            welcome_=true;
            audio_.SetEffects(false);
            info_=Information{};
        }
        dialog_=Dialog::None;
    }

    bool DemoPulse()
    {
        auto event=timer_.Beat();
        if (event==DemoClock::None) return false;
        if (event==DemoClock::End) { notice_=82; Ask(Dialog::Notice); return true; }
        if (event==DemoClock::Warning) {
            notice_=81;
            Ask(Dialog::Notice);
            if (city_->session.State().settings.newspaperExtra)
                city_->session.ToggleOption(sim::CityOption::Extra);
        }
        if (!city_->session.QueueDemoEvent(error_)) map_.message=error_;
        return event==DemoClock::Warning;
    }

    void Pump(std::uint64_t now)
    {
        audio_.Pump();
        auto& session=city_->session;
        if (welcome_ || dialog_!=Dialog::None) { nextBeat_=now+200; return; }
        if (!city_->briefing.empty()) {
            notice_=0;
            noticeText_.swap(city_->briefing);
            Ask(Dialog::Notice);
            return;
        }
        if (now>=nextBeat_) {
            nextBeat_+=200;
#ifdef SIMCITY2K_DEMO
            if (!editing_ && DemoPulse()) return;
#endif
            session.Heartbeat();
            render::CyclePalette(assets_.palette,session.HeartbeatTicks()==0);
            map_.Invalidate();
        }
        try {
            if (editing_) return;
            if (city_->Advance(audio_)) map_.Invalidate();
            if (city_->decision) Ask(Dialog::Offer);
            if (city_->resultMessage) {
                notice_=city_->resultMessage;
                resultArt_=Bitmap(demo_.parent_path()/(std::to_string(city_->resultImage)+".BMP"));
                city_->resultMessage=0;
                Ask(Dialog::Notice);
            }
        } catch (const std::exception& e) {
            session.SetSpeed(sim::Speed::Pause);
            notice_=0;
            noticeText_=e.what();
            Ask(Dialog::Notice);
        }
    }

    void Draw(SDL_Renderer* renderer)
    {
        if (welcome_) { Welcome(renderer); return; }
        auto& io=ImGui::GetIO();
        ImGui::SetNextWindowPos({0,0});
        ImGui::SetNextWindowSize(io.DisplaySize);
        ImGui::Begin("City",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|
                     ImGuiWindowFlags_MenuBar|ImGuiWindowFlags_NoBringToFrontOnFocus|ImGuiWindowFlags_NoBackground);
        Menus();
        const float height=ImGui::GetContentRegionAvail().y-ImGui::GetFrameHeightWithSpacing();
        if (editing_) {
            ImGui::SetNextWindowPos({14,34},ImGuiCond_FirstUseEver);
            ImGui::SetNextWindowSize({212,0});
            ImGui::Begin("Terrain tools",nullptr,ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoCollapse);
            const char* names[]={"Raise","Lower","Stretch","Level","Sea +","Sea -","Water","Stream","Tree","Forest"};
            for (int i=0;i<10;++i) {
                if (i%2) ImGui::SameLine();
                if (brush_==i) ImGui::PushStyleColor(ImGuiCol_Button,white);
                bool pressed=ImGui::Button(names[i],{94,22});
                if (brush_==i) ImGui::PopStyleColor();
                if (!pressed) continue;
                if (i==4 || i==5) {
                    int previous=brush_;
                    brush_=i;
                    Paint({0,0});
                    brush_=previous;
                } else brush_=i;
            }
            ImGui::SeparatorText("Generate map");
            ImGui::SliderInt("Hills",&land_.hills,0,47);
            ImGui::SliderInt("Water",&land_.water,0,47);
            ImGui::SliderInt("Trees",&land_.trees,0,47);
            ImGui::Checkbox("Coast",&land_.coast); ImGui::SameLine();
            ImGui::Checkbox("River",&land_.river);
            if (ImGui::Button("MAKE",{-1,23})) Ask(Dialog::Editor);
            if (ImGui::Button("DONE",{-1,23})) Ask(Dialog::New);
            ImGui::End();
        } else {
            // The palette floats above the full map. Only its ridged grip moves it.
            toolboxPos_.x=std::clamp(toolboxPos_.x,0.f,std::max(0.f,io.DisplaySize.x-96));
            toolboxPos_.y=std::clamp(toolboxPos_.y,24.f,std::max(24.f,io.DisplaySize.y-420));
            ImGui::SetNextWindowPos(toolboxPos_);
            ImGui::SetNextWindowSize({96,393});
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,{0,0});
            ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize,0);
            ImGui::Begin("Toolbox",nullptr,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoMove|
                         ImGuiWindowFlags_NoSavedSettings|ImGuiWindowFlags_NoNav);
            ImGui::PopStyleVar(2);
            auto origin=ImGui::GetCursorScreenPos();
            ImGui::InvisibleButton("grip",{96,13});
            if (ImGui::IsItemHovered() || ImGui::IsItemActive()) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
            if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0)) {
                toolboxPos_.x+=io.MouseDelta.x;
                toolboxPos_.y+=io.MouseDelta.y;
            }
            ImGui::SetCursorScreenPos(origin);
            ToolboxAction(tools_.Draw(*city_,map_,info_.open));
            ImGui::End();
        }
        ImGui::BeginChild("viewport",{0,height},ImGuiChildFlags_None,ImGuiWindowFlags_NoScrollbar);
        map_.Draw(audio_,renderer,assets_,*city_,toolboxPos_);
        ImGui::EndChild();
        if (map_.dispatchNotice) {
            notice_=int(map_.dispatchNotice);
            map_.dispatchNotice=0;
            Ask(Dialog::Notice);
        }
        if (map_.clicked) {
            int action=*map_.clicked;
            map_.clicked.reset();
            auto tile=*map_.selection;
            if (editing_) Paint(tile);
            else {
                auto& s=city_->session;
                unsigned tag=s.City().xtxt?(*s.City().xtxt)[tile.x*128+tile.y]:0;
                label_[0]=0;
                if (action!=190 && tag && tag<=200)
                    std::snprintf(label_,sizeof label_,"%.*s",24,reinterpret_cast<const char*>(s.State().labels[tag].data()));
                team_=-1;
                if (action==190) {
                    if (s.City().xmic && tag>=51 && tag<=200) {
                        sports_=31 & ~s.State().feedback.sectorMask;
                        const auto& records=*s.City().xmic;
                        for (unsigned i=0;i<150;++i) {
                            unsigned sport=records[i*8+7];
                            if (i+51!=tag && records[i*8]==0xd7 && sport>=251)
                                sports_&=~(1<<(sport-251));
                        }
                        if (sports_) Ask(Dialog::Team);
                    }
                } else if (action==15 && tag>50) {
                    notice_=264;
                    Ask(Dialog::Notice);
                } else Ask(action==15?Dialog::Sign:action==153?Dialog::Bridge:Dialog::Query);
            }
        }
        auto& session=city_->session;
        auto status=ui::StatusSnapshot::Read(&session);
        ImGui::Text("%s    %s",session.City().name.c_str(),status.Text().c_str());
#ifdef SIMCITY2K_DEMO
        ImGui::SameLine();
        ImGui::Text("[%02u:%02u]",timer_.remaining/300,timer_.remaining/5%60);
#else
        const auto& phase=session.Phase22State();
        if (phase && phase->terminal.scenarioActive) {
            unsigned months=phase->scenario.countdown;
            ImGui::SameLine();
            ImGui::Text("[Scenario - %u month%s left]",months,months==1?"":"s");
        }
#endif
        ImGui::SameLine();
        ImGui::TextUnformatted(map_.message.c_str());
        Modal();
        ImGui::End();
        if (info_.open[2] && !info_.terrain) info_.terrain=Bitmap(demo_.parent_path()/"NEIGHBOR.BMP");
        if (!welcome_) info_.Draw(*city_,map_);
    }

    bool CheckFrame(SDL_Renderer* renderer) const { return map_.CheckFrame(renderer); }
    bool CheckDialogs(const std::function<void()>& draw,const std::function<void(const char*)>& capture)
    {
        welcome_=false;
        auto root=demo_.parent_path();
        if (!info_.sectors || !*String(989) || !*String(999)) return false;
        if (report_.text)
            for (int id=3000;id<=3003;++id) if (!report_.text.GetText(id)) return false;
        for (auto& set:finance_.buttons)
            for (auto& image:set) if (!image) return false;
        Ask(Dialog::Help);
        draw(); draw();
        if (std::filesystem::exists(root/"SC2USA.HLP")) {
            if (std::size(manual)<2 || std::string(manual[0].title)!="Help Contents") return false;
            for (int i=0;i<int(std::size(illustrations))-1;++i)
                if (!help_.Picture(i)) return false;
            for (auto& topic:manual) {
                if (std::string_view(topic.title)=="The City Toolbar") {
                    help_.Visit(int(&topic-manual));
                    draw();
                }
            }
            help_.Open();
            help_.Visit(1);
            if (!*manual[help_.current].body || help_.back.size()!=1) return false;
            draw();
        }
        auto escape=[&]{
            ImGui::GetIO().AddKeyEvent(ImGuiKey_Escape,true);
            draw();
            ImGui::GetIO().AddKeyEvent(ImGuiKey_Escape,false);
            draw();
        };
        escape();
        if (dialog_!=Dialog::None) return false;
        Ask(Dialog::Budget);
        draw(); draw();
        for (int i=0;i<8;++i) {
            finance_.Advise(i);
            if (!finance_.portrait || !*finance_.Advice(finance_.adviser)) return false;
            draw(); draw();
            escape();
            if (finance_.adviser!=-1 || dialog_!=Dialog::Budget) return false;
            finance_.OpenBook(i);
            auto original=finance_.draft->State().accounts[0].rate;
            finance_.draft->SetRate(0,original==5?6:5);
            draw(); draw();
            escape();
            if (finance_.book!=-1 || dialog_!=Dialog::Budget ||
                finance_.draft->State().accounts[0].rate!=original) return false;
        }
        escape();
        if (dialog_!=Dialog::None) return false;
        for (auto& open:info_.open) open=true;
        draw(); draw();
        for (auto& open:info_.open) open=false;
        for (auto dialog:{Dialog::Plant,Dialog::About,Dialog::New}) {
            Ask(dialog);
            draw(); draw();
            escape();
            if (dialog_!=Dialog::None) return false;
        }
        auto terrain=std::make_unique<sim::CityModel>(city_->session.City());
        for (int x=10;x<=17;++x) {
            int i=x*128+10;
            terrain->xter[i]=x==10?33:x==17?0:16;
            terrain->xbit[i]=4;
            terrain->xbld[i]=terrain->xzon[i]=0;
            terrain->altm[i]=2;
        }
        auto treasury=city_->session.State().treasury;
        map_.pending=sim::TransportDrag{sim::TransportTool::Road,10,10,17,10};
        Ask(Dialog::Bridge);
        QuoteBridges(*terrain,city_->session.State(),*map_.pending);
        if (bridgeCount_!=3 || bridges_[0].cost!=175 || bridges_[1].cost!=350 || bridges_[2].cost!=525)
            return false;
        draw(); draw();
        capture("bridge");
        escape();
        if (dialog_!=Dialog::None || map_.pending || city_->session.State().treasury!=treasury) return false;
        map_.selection=Tile{10,10};
        sports_=31;
        Ask(Dialog::Team);
        draw(); draw();
        capture("team");
        escape();
        if (dialog_!=Dialog::None) return false;
        Ask(Dialog::Arcology);
        draw(); draw();
        escape();
        if (dialog_!=Dialog::None) return false;
        notice_=285;
        resultArt_=Bitmap(root/"128.BMP");
        Ask(Dialog::Notice);
        draw(); draw();
        capture("victory");
        escape();
        if (dialog_!=Dialog::None || welcome_) return false;
        paper_.Publish(*city_,0,root);
        if (paper_.issue.stories.empty()) return false;
        Ask(Dialog::Paper);
        draw(); draw();
        paper_.article=0;
        draw(); draw();
        escape();
        if (paper_.article!=-1 || dialog_!=Dialog::Paper) return false;
        escape();
        if (dialog_!=Dialog::None) return false;
#ifndef SIMCITY2K_DEMO
        Ask(Dialog::Open);
        draw(); draw();
        if (!std::filesystem::equivalent(files_.Target(),demo_) ||
            !files_.Matches("city.Sc2") || files_.Matches("city.scn")) return false;
        escape();
        Ask(Dialog::Save);
        std::snprintf(files_.name,sizeof files_.name,"Harbor");
        if (files_.Target().filename()!="Harbor.sc2" || !ProtectedSource(demo_)) return false;
        auto steps=Steps();
        escape();
        city_->briefing="Build a stadium.";
        Pump(nextBeat_);
        if (dialog_!=Dialog::Notice || notice_ || noticeText_!="Build a stadium." || Steps()!=steps) return false;
        draw(); draw();
        escape();
        Ask(Dialog::Scenario);
        if (!files_.Matches("test.SCN") || files_.Matches("test.sc2")) return false;
        draw(); draw();
        capture("scenario");
        files_.browsing=true;
        draw(); draw();
        escape();
        if (dialog_!=Dialog::Scenario || files_.browsing) return false;
        files_.SelectScenario(demo_);
        if (files_.preview.Playable() || files_.brief!="This file does not contain a valid scenario.") return false;
        draw(); draw();
        escape();
#endif
        if (dialog_!=Dialog::None) return false;

        city_->view.SetDataLayer(render::DataLayer::GrowthTrend);
        map_.Invalidate();
        draw();
        capture("growth-legend");
        city_->view.SetDataLayer(render::DataLayer::Off);
        map_.Invalidate();

        // Exercise the same emergency and map-click paths as the running desktop.
        auto& session=city_->session;
        session.SetSpeed(sim::Speed::Cheetah);
        if (!session.RequestDisaster(sim::Disaster::Monster,{64,64}) ||
            !city_->Emergency(audio_,true) || !session.Disasters().Mask()) return false;
#ifndef SIMCITY2K_DEMO
        if (CanSave()) return false;
#endif
        unsigned service=0;
        while (!session.Disasters().capacity[service]) ++service;
        map_.action=32850+service;
        Tile target{};
        const auto& model=session.City();
        if (!model.xtxt) return false;
        bool found=false;
        for (int i=0;i<128*128;++i) {
            if ((model.xbit[i]&4) || (*model.xtxt)[i]) continue;
            Tile tile{i/128,i%128};
            auto p=render::MapRenderer::Project(tile.x,tile.y,model.altm[i],model.xter[i],city_->view.Viewport());
            if (p.x>map_.Width()/3 && p.x<map_.Width()*2/3 && p.y>map_.Height()/3 && p.y<map_.Height()*2/3) {
                target=tile;
                found=true;
                break;
            }
        }
        if (!found) return false;
        city_->changed=false;
        map_.Apply(*city_,target,target);
        if (!city_->changed || map_.dispatchNotice) return false;
        draw(); draw();
        capture("emergency");
        map_.Apply(*city_,target,target);
        draw(); draw();
        if (dialog_!=Dialog::Notice || notice_!=int(121+2*service) || !*String(notice_)) return false;
        capture("dispatch");
        escape();
        map_.Apply(*city_,target,target);
        if (map_.dispatchNotice || dialog_!=Dialog::None) return false;
        if (!session.RequestDisaster(sim::Disaster::Earthquake,{64,64}) ||
            !city_->Emergency(audio_,true) || !city_->quakeStart) return false;
        draw();
        return Map::Shake(0).x==-9 && Map::Shake(400).x==4 && Map::Shake(1199).x==-1 &&
               Map::Shake(1200).x==0 && Map::Shake(1200).y==0;
    }

    bool CheckLifecycle()
    {
        welcome_=false;
        auto& s=city_->session;
        s.SetSpeed(sim::Speed::Pause);
        auto initial=Steps();
        for (unsigned left=9000;left>0;) {
            --left;
            auto before=s.RandomStreams().crt;
            Pump(nextBeat_);
#ifdef SIMCITY2K_DEMO
            if (timer_.remaining!=left) return false;
            if (left>0 && left<=1500 && left%100==0) {
                if (!s.State().events.pending || before==s.RandomStreams().crt ||
                    s.State().settings.newspaperExtra) return false;
            } else if (before!=s.RandomStreams().crt) return false;
            if (left==1500 || left==0) {
                if (dialog_!=Dialog::Notice || notice_!=(left?81:82)) return false;
                CloseDialog();
            } else if (dialog_!=Dialog::None) return false;
#else
            if (timer_.remaining!=9000 || before!=s.RandomStreams().crt || dialog_!=Dialog::None) return false;
#endif
        }
        if (Steps()!=initial) return false;
#ifdef SIMCITY2K_DEMO
        if (!welcome_) return false;
        FileAction(Dialog::Open);
        if (welcome_ || timer_.remaining!=9000) return false;
        FileAction(Dialog::Save);
        if (dialog_!=Dialog::Notice || notice_!=83) return false;
        CloseDialog();
#endif
        Ask(Dialog::Editor);
        Confirm();
        Pump(nextBeat_);
        if (!editing_ || timer_.remaining!=9000) return false;
        Ask(Dialog::New);
        Confirm();
        return !editing_ && city_->session.Calendar().year==1900 && timer_.remaining==9000;
    }

    void StartTest()
    {
        // Read the same icon pixels as Blit, including the 4-bit map strip.
        for (auto* strip:{tools_.icons.get(),info_.tabs.get()}) {
            bool colored=false;
            if (strip) for (int y=0;y<strip->h && !colored;++y) {
                for (int x=0;x<strip->w;++x) {
                    Uint8 r,g,b,a;
                    if (SDL_ReadSurfacePixel(strip,x,y,&r,&g,&b,&a) && a && (r!=g || g!=b)) {
                        colored=true;
                        break;
                    }
                }
            }
            if (!colored) throw std::runtime_error("Missing or unreadable toolbox or map icons");
        }
        welcome_=false;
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
