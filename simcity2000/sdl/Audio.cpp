#include "Audio.h"
#include <algorithm>
#include <array>
#include <cstring>
#include <fstream>
#include <iterator>

namespace sc2k::sdl {
Audio* Audio::owner_=nullptr;

Audio::Audio(const std::filesystem::path& assets) : root_(assets)
{
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) return;
    const SDL_AudioSpec pcm{SDL_AUDIO_S16,2,audio::Rate};
    const SDL_AudioSpec effect{SDL_AUDIO_U8,1,11025};
    device_=SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&pcm);
    if (!device_) return;
    music_=SDL_CreateAudioStream(&pcm,nullptr);
    wav_=SDL_CreateAudioStream(&effect,nullptr);
    SDL_AudioStream* streams[]={music_,wav_};
    if (!music_ || !wav_ || !SDL_BindAudioStreams(device_,streams,2) ||
        !SDL_ResumeAudioDevice(device_)) {
        SDL_Log("Cannot bind playback streams: %s",SDL_GetError());
        if (wav_) SDL_DestroyAudioStream(wav_);
        if (music_) SDL_DestroyAudioStream(music_);
        music_=wav_=nullptr;
        return;
    }
    effects_.Load(root_,Output);
    owner_=this;
}

Audio::~Audio()
{
    effects_.Stop();
    owner_=nullptr;
    if (wav_) SDL_DestroyAudioStream(wav_);
    if (music_) SDL_DestroyAudioStream(music_);
    if (device_) {
        SDL_SetAudioPostmixCallback(device_,nullptr,nullptr);
        SDL_CloseAudioDevice(device_);
    }
}

// Only enabled for --smoke. Check actual device output after conversion and mixing.
void Audio::MonitorMix()
{
    if (!Available()) return;
    mixed_=false;
    SDL_SetAudioPostmixCallback(device_,[](void* userdata,const SDL_AudioSpec*,float* pcm,int bytes) {
        auto& mixed=static_cast<Audio*>(userdata)->mixed_;
        if (mixed.load()) return;
        for (int i=0;i<bytes/int(sizeof(float));++i) {
            if (pcm[i]>.001f || pcm[i]<-.001f) { mixed=true; break; }
        }
    },this);
}

bool Audio::Output(const char* sample,bool loop)
{
    auto& out=*owner_;
    out.loop_=nullptr;
    SDL_ClearAudioStream(out.wav_);
    if (!sample) return true;
    // SoundEffects has already checked the canonical mono RIFF header and size.
    std::uint32_t size;
    std::memcpy(&size,sample+40,sizeof size);
    if (!SDL_PutAudioStreamData(out.wav_,sample+44,int(size))) return false;
    if (loop) {
        out.loop_=sample+44;
        out.loopSize_=int(size);
    } else SDL_FlushAudioStream(out.wav_);
    out.queuedEffect_=true;
    return true;
}

void Audio::Effect(int id)
{
    if (owner_ && owner_->effectsOn_) owner_->effects_.Play(id,SDL_GetTicks());
}

void Audio::SetEffects(bool enabled)
{
    effectsOn_=enabled;
    if (!enabled) effects_.Stop();
    else Effect(505);
}

void Audio::SetMusic(bool enabled)
{
    musicOn_=enabled;
#ifdef SC2K_HAVE_DBOPL
    if (!Available()) return;
    if (enabled) Cue(audio::MusicEvent::Enable);
    else {
        synth_.reset();
        SDL_ClearAudioStream(music_);
    }
#endif
}

void Audio::Cue(audio::MusicEvent event,int budgetId)
{
#ifdef SC2K_HAVE_DBOPL
    if (!Available() || !musicOn_) return;
    const int id=sequence_.Select(event,bool(synth_),budgetId);
    if (!id) return;
    std::ifstream file(root_/(std::to_string(id)+".MID"),std::ios::binary);
    if (!file) return;
    auto score=audio::ParseMidi({std::istreambuf_iterator<char>(file),{}});
    if (score.events.empty() || !score.frames) return;
    SDL_ClearAudioStream(music_);
    score_=std::move(score);
    event_=frame_=0;
    synth_=std::make_unique<audio::OplSynth>();
#endif
}

void Audio::Pump()
{
    if (!Available()) return;
    effects_.Pump(SDL_GetTicks());
    if (loop_ && SDL_GetAudioStreamQueued(wav_)<1103)
        SDL_PutAudioStreamData(wav_,loop_,loopSize_);
#ifdef SC2K_HAVE_DBOPL
    if (!musicOn_) return;
    if (!synth_ && SDL_GetAudioStreamQueued(music_)==0 && SDL_GetTicks()>=retryAt_) {
        Cue(audio::MusicEvent::Resume);
        if (!synth_) retryAt_=SDL_GetTicks()+1000;
    }
    // Queue about 140 ms and split at exact MIDI event frames.
    std::array<std::int16_t,2048> samples;
    for (int block=0; synth_ && block<6 && SDL_GetAudioStreamQueued(music_)<24576; ++block) {
        unsigned filled=0;
        while (filled<1024 && frame_<score_.frames) {
            while (event_<score_.events.size() && score_.events[event_].frame<=frame_)
                synth_->Send(score_.events[event_++].message);
            auto next=event_<score_.events.size()?score_.events[event_].frame:score_.frames;
            const unsigned count=std::min<std::uint64_t>(1024-filled,next-frame_);
            synth_->Render(samples.data()+2*filled,count);
            filled+=count;
            frame_+=count;
        }
        if (!SDL_PutAudioStreamData(music_,samples.data(),int(filled*4))) break;
        if (!queuedMusic_)
            queuedMusic_=std::any_of(samples.begin(),samples.begin()+2*filled,[](auto v){return v!=0;});
        if (frame_==score_.frames) {
            SDL_FlushAudioStream(music_);
            synth_.reset();
        }
    }
#endif
}
} // namespace sc2k::sdl
