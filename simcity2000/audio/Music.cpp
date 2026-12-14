#include "Music.h"
#include <iterator>

namespace sc2k::audio {
int MusicSequence::Select(MusicEvent event,bool playing,int budgetId)
{
    // 0041EB12 advances only for rotation requests. Direct cues leave it alone.
    constexpr int rotation[]={10001,10004,10008,10012,10018};
    switch (event) {
    case MusicEvent::Resume:
        if (playing) return 0;
        break;
    case MusicEvent::Enable: break;
    case MusicEvent::Disaster: return 10004;
    case MusicEvent::About: return 10001;
    case MusicEvent::Recreation: return 10010;
    case MusicEvent::Budget: return budgetId>=10000 && budgetId<=10018 ? budgetId : 0;
    }
    const int id=rotation[next_];
    next_=(next_+1)%std::size(rotation);
    return id;
}
}

#ifdef WIN32
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <mmreg.h>
#include "Midi.h"
#include "OutputRoute.h"
#include <chrono>
#include <atomic>
#ifdef SC2K_HAVE_DBOPL
#include "OplSynth.h"
#endif
#include <algorithm>
#include <array>
#include <fstream>
#include <thread>

namespace sc2k::audio {
namespace {
struct Native {
    HMIDIOUT device=nullptr;
    bool Open() {
        // Do not send notes to an external MIDI port or a hardware synthesizer.
        const auto count=midiOutGetNumDevs();
        for (bool preferMicrosoft:{true,false}) for (UINT i=0;i<count;++i) {
            MIDIOUTCAPS caps{};
            if (midiOutGetDevCaps(i,&caps,sizeof caps)!=MMSYSERR_NOERROR ||
                caps.wTechnology!=MOD_SWSYNTH) continue;
            const bool builtin=caps.wMid==MM_MICROSOFT;
            if (preferMicrosoft!=builtin) continue;
            if (midiOutOpen(&device,i,0,0,CALLBACK_NULL)==MMSYSERR_NOERROR) {
                OutputDebugStringA("Music: WinMM software synth\n");
                return true;
            }
        }
        return false;
    }
    void Close() {
        if (device) {
            midiOutReset(device);
            midiOutClose(device);
            device=nullptr;
        }
    }
    ~Native() { Close(); }
    bool Play(const Score& score,HANDLE stop) {
        using Clock=std::chrono::steady_clock;
        const auto start=Clock::now();
        auto wait=[&](std::uint64_t frame) {
            const auto when=start+std::chrono::microseconds(frame*1000000/Rate);
            const auto left=std::chrono::duration_cast<std::chrono::milliseconds>(when-Clock::now());
            return WaitForSingleObject(stop,left.count()>0?DWORD(left.count()):0)==WAIT_TIMEOUT;
        };
        for (const auto& e:score.events) {
            if (!wait(e.frame)) return true;
            if (midiOutShortMsg(device,e.message)!=MMSYSERR_NOERROR) return false;
        }
        wait(score.frames);
        midiOutReset(device);
        return true;
    }
};

#ifdef SC2K_HAVE_DBOPL
struct Wave {
    HWAVEOUT device=nullptr;
    HANDLE done=CreateEvent(nullptr,FALSE,FALSE,nullptr);
    static constexpr unsigned size=1024;
    struct Block { WAVEHDR header{}; std::int16_t samples[size*2]; };
    std::array<Block,4> blocks{};
    bool Open() {
        WAVEFORMATEX fmt{WAVE_FORMAT_PCM,2,Rate,Rate*4,4,16,0};
        if (!done || waveOutOpen(&device,WAVE_MAPPER,&fmt,DWORD_PTR(done),0,CALLBACK_EVENT)) return false;
        for (auto& b:blocks) {
            b.header.lpData=reinterpret_cast<LPSTR>(b.samples);
            b.header.dwBufferLength=sizeof b.samples;
            if (waveOutPrepareHeader(device,&b.header,sizeof(WAVEHDR))) return false;
        }
        OutputDebugStringA("Music: DBOPL OPL3 via WinMM waveOut\n");
        return true;
    }
    ~Wave() {
        if (device) {
            waveOutReset(device);
            for (auto& b:blocks)
                if (b.header.dwFlags&WHDR_PREPARED) waveOutUnprepareHeader(device,&b.header,sizeof(WAVEHDR));
            waveOutClose(device);
        }
        if (done) CloseHandle(done);
    }
    bool Play(const Score& score,HANDLE stop) {
        OplSynth synth;
        std::uint64_t frame=0;
        std::size_t event=0;
        HANDLE signals[]={stop,done};
        auto available=[&](Block& b) {
            while (b.header.dwFlags&WHDR_INQUEUE)
                if (WaitForMultipleObjects(2,signals,FALSE,2000)!=WAIT_OBJECT_0+1) return false;
            return WaitForSingleObject(stop,0)==WAIT_TIMEOUT;
        };
        while (frame<score.frames) {
            for (auto& b:blocks) {
                if (frame>=score.frames) break;
                if (!available(b)) return false;
                const auto end=std::min(frame+size,score.frames);
                auto* out=b.samples;
                while (frame<end) {
                    while (event<score.events.size() && score.events[event].frame<=frame)
                        synth.Send(score.events[event++].message);
                    const auto next=event<score.events.size()?std::min(end,score.events[event].frame):end;
                    synth.Render(out,unsigned(next-frame));
                    out+=(next-frame)*2;
                    frame=next;
                }
                b.header.dwBufferLength=DWORD((out-b.samples)*sizeof(*out));
                if (waveOutWrite(device,&b.header,sizeof(WAVEHDR))) return false;
            }
        }
        for (auto& b:blocks) if (!available(b)) return false;
        return true;
    }
};
#endif

Score Read(const std::filesystem::path& path) {
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    const auto length=file.tellg();
    if (length<=0 || length>8*1024*1024) return {};
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(length));
    file.seekg(0);
    if (!file.read(reinterpret_cast<char*>(bytes.data()),bytes.size())) return {};
    return ParseMidi(bytes);
}

void PlayTrack(const std::filesystem::path& directory,int id,Output output,HANDLE stop,bool& fallback)
{
    Native midi;
    OutputRoute route(output);
#ifdef SC2K_HAVE_DBOPL
    Wave wave;
#else
    struct Disabled {
        bool Open() { return false; }
        bool Play(const Score&,HANDLE) { return false; }
    } wave;
#endif
    const auto score=Read(directory/(std::to_string(id)+".MID"));
    if (score.events.empty() || !score.frames || WaitForSingleObject(stop,0)!=WAIT_TIMEOUT) return;
    route.Play(midi,wave,score,stop);
    fallback=route.UsingOpl3();
}
}

struct Music::Player {
    HANDLE stop=CreateEvent(nullptr,TRUE,FALSE,nullptr);
    std::thread worker;
    std::atomic<bool> playing{true};
    bool fallback=false; // Read only after joining this worker.
    void Cancel() {
        if (worker.joinable()) {
            SetEvent(stop);
            worker.join();
        }
    }
    ~Player() {
        Cancel();
        if (stop) CloseHandle(stop);
    }
};
Music::Music()=default;
Music::~Music()=default;
bool Music::Playing() const { return player_ && player_->playing.load(); }
void Music::Stop() { player_.reset(); }
void Music::Play(const std::filesystem::path& directory,int id,Output output)
{
    if (id<10000 || id>10018) return; // 0046FF3A also rejects raw monthly selectors.
    if (player_) {
        player_->Cancel();
        if (output==Output::Automatic && player_->fallback) output=Output::Opl3;
        player_.reset();
    }
    try {
        auto player=std::make_unique<Player>();
        player->fallback=output==Output::Opl3;
        if (!player->stop) return;
        player->worker=std::thread([directory,id,output,p=player.get()] {
            try { PlayTrack(directory,id,output,p->stop,p->fallback); }
            catch (...) { OutputDebugStringA("Music playback unavailable\n"); }
            // 0046F6ED closes the finished track without advancing the rotation.
            p->playing=false;
        });
        player_=std::move(player);
    } catch (...) { OutputDebugStringA("Music thread unavailable\n"); }
}
}
#endif // WIN32
