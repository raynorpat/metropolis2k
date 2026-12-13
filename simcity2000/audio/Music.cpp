#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <mmreg.h>
#include "Music.h"
#include "Midi.h"
#include "OutputRoute.h"
#include <chrono>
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

void Playlist(const std::filesystem::path& directory,Output output,HANDLE stop)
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
    // 0041EB12 cycles through exactly these five IDs. No simulation RNG.
    for (;;) {
        bool played=false;
        for (int id:{10001,10004,10008,10012,10018}) {
            if (WaitForSingleObject(stop,0)!=WAIT_TIMEOUT) return;
            const auto score=Read(directory/(std::to_string(id)+".MID"));
            if (score.events.empty() || !score.frames) continue;
            played=true;
            if (!route.Play(midi,wave,score,stop)) return;
        }
        if (!played) return;
    }
}
}

struct Music::Player {
    HANDLE stop=CreateEvent(nullptr,TRUE,FALSE,nullptr);
    std::thread worker;
    ~Player() {
        if (stop) SetEvent(stop);
        if (worker.joinable()) worker.join();
        if (stop) CloseHandle(stop);
    }
};
Music::Music()=default;
Music::~Music()=default;
void Music::Stop() { player_.reset(); }
void Music::Start(const std::filesystem::path& directory,Output output)
{
    Stop();
    try {
        auto player=std::make_unique<Player>();
        if (!player->stop) return;
        player->worker=std::thread([directory,output,stop=player->stop] {
            try { Playlist(directory,output,stop); }
            catch (...) { OutputDebugStringA("Music playback unavailable\n"); }
        });
        player_=std::move(player);
    } catch (...) { OutputDebugStringA("Music thread unavailable\n"); }
}
}
