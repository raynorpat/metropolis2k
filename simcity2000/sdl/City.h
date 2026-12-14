#pragma once
#include "Audio.h"
#include "data/CityFile.h"
#include "data/CitySave.h"
#include "render/MapRenderer.h"
#include "sim/NewCity.h"
#include "sim/SpriteMetrics.h"
#include "tools/HeadlessNumericProfile.h"
#include "ui/BudgetHost.h"
#include "ui/MapNavigation.h"
#include <stdexcept>

namespace sc2k::sdl {
struct Assets {
    data::PaletteResult palette;
    data::SpriteBankResult large, medium, special;
    std::vector<sim::MarkerSpriteMetrics> metrics;

    explicit Assets(const std::filesystem::path& path)
        : palette(data::Palette::Load(path/"PAL_MSTR.BMP")),
          large(data::SpriteBank::Load(path/"LARGE.DAT")),
          medium(data::SpriteBank::Load(path/"SMALLMED.DAT")),
          special(data::SpriteBank::Load(path/"SPECIAL.DAT"))
    {
        if (!palette || !large || !medium || !special)
            throw std::runtime_error("Missing or invalid palette or sprite banks in "+path.string());
        std::string error;
        if (!sim::BuildSpriteMetrics(special,large,medium,metrics,error))
            throw std::runtime_error(error);
    }
};

// As on the Windows desktop, each document owns its callback bindings. Load
// into a fresh document so a failed open leaves the current city untouched.
struct City {
    sim::SimulationSession session;
    ui::BudgetHost host;
    sim::Phase0CallbackDriver driver;
    ui::MapNavigation view;
    bool changed=false;
    unsigned resultImage=0, resultMessage=0;
    std::optional<std::uint64_t> quakeStart;
    std::string briefing;
    std::filesystem::path scenarioSource;
    std::optional<sim::PendingDecision> decision;

    City(const sim::CityModel& model,const tools::HeadlessNumericProfile& profile,
         const sim::ScenarioProgression* scenario=nullptr)
        : host(profile.Environment(),0),driver(session,host)
    {
        std::string error;
        auto inputs=profile.Inputs();
        if (scenario) {
            inputs.phase22->terminal.scenarioActive=1;
            inputs.phase22->scenario=*scenario;
        }
        if (!session.Load(model,inputs,error)) throw std::runtime_error(error);
        host.SetSoundSink(Audio::Effect);
    }

    static std::unique_ptr<City> Load(const std::filesystem::path& path,
                                      const tools::HeadlessNumericProfile& profile)
    {
        auto file=data::CityFile::Load(path);
        if (!file) throw std::runtime_error(file.error.Format());
        if (!file.scenario.present) return std::make_unique<City>(file.city,profile);
        if (!file.scenario.Playable()) throw std::runtime_error("Invalid scenario conditions");
        auto& loaded=file;
        const auto& data=loaded.scenario;
        const auto& bytes=data.conditions;
        auto word=[&](int n) { return std::uint16_t(bytes[n]*256+bytes[n+1]); };
        auto number=[&](int n) { return std::uint32_t(word(n))*65536u+word(n+2); };
        sc2k::sim::ScenarioProgression scenario;
        scenario.countdown=static_cast<std::uint16_t>(data.Months());
        auto& goals=scenario.goals;
        goals.minimumPopulation=number(10);
        goals.minimumBalance=std::int32_t(number(26));
        goals.minimumLandValue=number(30);
        for (int i=0;i<3;++i) {
            goals.minimumAccountAmounts[i]=std::int32_t(number(14+4*i));
            goals.maximumStatistics[i]=std::int32_t(number(34+4*i));
        }
        for (int i=0;i<2;++i) {
            goals.buildingIds[i]=bytes[46+i];
            goals.minimumBuildingCounts[i]=std::int16_t(word(48+2*i));
        }
        // Remove only scenario records from the simulation's accounting. Unknown
        // city records still prevent lossy saves, even after a scenario victory.
        loaded.city.chunkCount-=data.metadataChunks;
        auto next=std::make_unique<City>(loaded.city,profile,&scenario);
        next->scenarioSource=path;
        next->briefing=data.description;
        if (word(4)) {
            auto kind=sim::Disaster(word(4));
            switch (kind) {
            case sim::Disaster::Fire: case sim::Disaster::Flood: case sim::Disaster::Riot:
            case sim::Disaster::Earthquake: case sim::Disaster::Tornado: case sim::Disaster::Monster:
            case sim::Disaster::Hurricane: case sim::Disaster::AirCrash:
                next->session.RequestDisaster(kind,{bytes[6],bytes[7]});
                break;
            default:
                if (!next->briefing.empty()) next->briefing+="\n\n";
                next->briefing+="The starting disaster is unavailable for this scenario.";
                break;
            }
        }
        return next;
    }

    bool Emergency(Audio& audio,bool afterTick)
    {
        using Step=sim::SimulationSession::EmergencyStep;
        std::string error;
        const auto now=SDL_GetTicks();
        const auto pending=session.State().events.pending;
        auto result=session.AdvanceEmergency(std::uint32_t(now),afterTick,error);
        if (result==Step::Failed) throw std::runtime_error(error);
        if (result==Step::Idle) return false;
        // A short quake or meltdown can finish on its first scan.
        const auto& events=session.State().events;
        if ((pending==6 || pending==9) && !events.pending && events.last==pending) quakeStart=now;
        if (afterTick) audio.Cue(audio::MusicEvent::Disaster);
        for (int id:session.Disasters().sounds) Audio::Effect(id);
        if (result==Step::Finished) audio.Cue(audio::MusicEvent::Resume);
        changed=true;
        return true;
    }

    bool Advance(Audio& audio)
    {
        using sim::AdvanceStatus;
        if (decision || session.CurrentSpeed()==sim::Speed::Pause) return false;
        if (session.State().controls.mode==2) return Emergency(audio,false);
        std::string error;
        for (;;) {
            const auto result=driver.Advance();
            if (!result) throw std::runtime_error("Simulation dispatcher unavailable");
            if (result->completed) {
                changed=true;
                const auto& tail=result->phase22Effects.terminal;
                for (unsigned i=0;i<tail.count;++i) {
                    const auto& effects=tail.invocations[i].effects;
                    for (unsigned j=0;j<effects.count;++j) {
                        const auto& event=effects.events[j];
                        if (event.kind==sim::TerminalEffectKind::Dialog) {
                            resultImage=event.resource;
                            resultMessage=event.messageResource;
                        }
                    }
                }
                Emergency(audio,true);
                if (!host.ConsumeCommitted(*result,error)) throw std::runtime_error(error);
                return true;
            }
            switch (result->status) {
            case AdvanceStatus::NotDue:
            case AdvanceStatus::Paused: return false;
            case AdvanceStatus::NeedsCallback:
                if (driver.DispatchPending(error)!=sim::Phase0DispatchStatus::Handled)
                    throw std::runtime_error(error);
                break;
            case AdvanceStatus::NeedsDecision:
                decision=result->decision;
                return false;
            default:
                throw std::runtime_error(result->error.empty()?"Simulation stopped":result->error);
            }
        }
    }
};
} // namespace sc2k::sdl
