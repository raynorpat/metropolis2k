#pragma once
#include "Audio.h"
#include "data/CityFile.h"
#include "data/CitySave.h"
#include "render/MapRenderer.h"
#include "sim/NewCity.h"
#include "sim/SpriteMetrics.h"
#include "tools/HeadlessNumericProfile.h"
#include "tools/HeadlessSimulationHost.h"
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
    tools::HeadlessSimulationHost host;
    sim::Phase0CallbackDriver driver;
    ui::MapNavigation view;
    bool changed=false;
    std::optional<sim::PendingDecision> decision;

    City(const sim::CityModel& model,const tools::HeadlessNumericProfile& profile)
        : host(profile.Environment(),0),driver(session,host)
    {
        std::string error;
        if (!session.Load(model,profile.Inputs(),error)) throw std::runtime_error(error);
        host.SetSoundSink(Audio::Effect);
    }

    static std::unique_ptr<City> Load(const std::filesystem::path& path,
                                      const tools::HeadlessNumericProfile& profile)
    {
        auto file=data::CityFile::Load(path);
        if (!file) throw std::runtime_error(file.error.Format());
        return std::make_unique<City>(file.city,profile);
    }

    bool Emergency(Audio& audio,bool afterTick)
    {
        using Step=sim::SimulationSession::EmergencyStep;
        std::string error;
        auto result=session.AdvanceEmergency(SDL_GetTicks(),afterTick,error);
        if (result==Step::Failed) throw std::runtime_error(error);
        if (result==Step::Idle) return false;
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
