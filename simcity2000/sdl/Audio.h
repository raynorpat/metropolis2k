#pragma once
#include "audio/Music.h"
#include "audio/Midi.h"
#include "audio/SoundEffects.h"
#include <SDL3/SDL.h>
#include <atomic>
#ifdef SC2K_HAVE_DBOPL
#include "audio/OplSynth.h"
#endif

namespace sc2k::sdl {
// One desktop audio owner. Both simulation sinks are plain function pointers
// called on the main thread. SDL mixes the two streams on the playback device.
class Audio {
public:
    explicit Audio(const std::filesystem::path& assets);
    ~Audio();
    bool Available() const { return music_ != nullptr; }
    bool Playing() const {
#ifdef SC2K_HAVE_DBOPL
        return synth_ || (music_ && SDL_GetAudioStreamQueued(music_)>0);
#else
        return false;
#endif
    }
    void Pump();
    void Cue(audio::MusicEvent event,int id=0);
    void SetEffects(bool enabled);
    void SetMusic(bool enabled);
    static void Effect(int id);
    void EndTerrain() { effects_.EndTerrain(); }
    void MonitorMix();
    bool Mixed() const { return mixed_.load(); }
    bool QueuedEffect() const { return queuedEffect_; }
    bool QueuedMusic() const { return queuedMusic_; }
private:
    std::atomic<bool> mixed_{false};
    static bool Output(const char* sample, bool loop);
    static Audio* owner_;
    std::filesystem::path root_;
    SDL_AudioDeviceID device_=0;
    SDL_AudioStream *music_=nullptr, *wav_=nullptr;
    audio::SoundEffects effects_;
    const char* loop_=nullptr;
    int loopSize_=0;
    bool effectsOn_=true, musicOn_=true, queuedEffect_=false, queuedMusic_=false;
#ifdef SC2K_HAVE_DBOPL
    audio::MusicSequence sequence_;
    audio::Score score_;
    std::unique_ptr<audio::OplSynth> synth_;
    std::size_t event_=0;
    std::uint64_t frame_=0, retryAt_=0;
#endif
};
} // namespace sc2k::sdl
