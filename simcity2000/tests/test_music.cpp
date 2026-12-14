#include "audio/Midi.h"
#include "audio/Music.h"
#include "audio/OutputRoute.h"
#ifdef SC2K_HAVE_DBOPL
#include "audio/OplSynth.h"
#endif
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iterator>

using namespace sc2k::audio;
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"Music line %d: %s\n",__LINE__,#x); return 1; } } while (false)

int main(int argc,char** argv)
{
    MusicSequence sequence;
    CHECK(sequence.Select(MusicEvent::Resume,false)==10001);
    CHECK(!sequence.Select(MusicEvent::Resume,true));
    CHECK(sequence.Select(MusicEvent::Disaster,true)==10004);
    CHECK(sequence.Select(MusicEvent::About,true)==10001);
    CHECK(sequence.Select(MusicEvent::Recreation,true)==10010);
    for (int id:{10016,10005,10002,10010})
        CHECK(sequence.Select(MusicEvent::Budget,true,id)==id);
    for (int selector=0;selector<19;++selector)
        CHECK(!sequence.Select(MusicEvent::Budget,false,selector));
    CHECK(sequence.Select(MusicEvent::Enable,false)==10004);
    for (int id:{10008,10012,10018,10001})
        CHECK(sequence.Select(MusicEvent::Resume,false)==id);
    struct Device {
        bool available=true,healthy=true;
        int opened=0,played=0,closed=0;
        bool Open() { ++opened; return available; }
        bool Play(int,int) { ++played; return healthy; }
        void Close() { ++closed; }
    };
    Device native,wave;
    OutputRoute route(Output::Automatic);
    CHECK(route.Play(native,wave,1,0) && native.played==1 && !wave.opened);
    native.healthy=false;
    CHECK(route.Play(native,wave,2,0) && native.closed==1 && wave.played==1);
    CHECK(route.Play(native,wave,3,0) && native.opened==1 && wave.opened==1 && wave.played==2);
    Device missing{false},fallback;
    CHECK(OutputRoute(Output::Automatic).Play(missing,fallback,1,0) && fallback.played==1);
    CHECK(!OutputRoute(Output::WinMM).Play(missing,fallback,1,0) && fallback.played==1);
    CHECK(OutputRoute(Output::Opl3).Play(missing,fallback,1,0) && missing.opened==2);
    CHECK(!OutputRoute(Output::Automatic).Play(missing,missing,1,0));
    const std::vector<std::uint8_t> midi={
        'M','T','h','d',0,0,0,6,0,1,0,2,0,96,
        'M','T','r','k',0,0,0,11,
        96,255,81,3,0x03,0xd0,0x90, 96,255,47,0,
        'M','T','r','k',0,0,0,14,
        0,0x90,60,100, 96,60,0, 96,64,75, 0,255,47,0
    };
    const auto fixture=ParseMidi(midi);
    CHECK(fixture.events.size()==3 && fixture.frames==33075);
    CHECK(fixture.events[0].frame==0 && fixture.events[1].frame==22050);
    CHECK(fixture.events[2].frame==33075 && fixture.events[1].message==0x3c90);
    for (std::size_t i=0;i<midi.size();++i)
        CHECK(ParseMidi({midi.begin(),midi.begin()+i}).events.empty());
    for (int index:{12,13,42}) {
        auto bad=midi;
        bad[index]=index==12?128:0;
        CHECK(ParseMidi(bad).events.empty());
    }
#ifdef SC2K_HAVE_DBOPL
    OplSynth chip;
    std::int16_t buffer[2048];
    chip.Send(0x000ab0); // pan hard left
    chip.Send(0x644590);
    chip.Render(buffer,1024);
    long energy[2]{};
    for (int i=0;i<2048;++i) energy[i%2]+=std::abs(int(buffer[i]));
    CHECK(energy[0]>1000 && !energy[1]);
    chip.Send(0x004580);
    for (int i=0;i<150;++i) chip.Render(buffer,1024);
    CHECK(std::all_of(buffer,buffer+2048,[](auto n){return std::abs(int(n))<3;}));
#endif
    if (argc>1) for (int id:{10001,10004,10008,10012,10018}) {
        auto file=std::filesystem::path(argv[1])/(std::to_string(id)+".MID");
        std::ifstream stream(file,std::ios::binary);
        CHECK(stream);
        const std::vector<std::uint8_t> bytes(std::istreambuf_iterator<char>(stream),{});
        const auto score=ParseMidi(bytes);
        std::printf("%d %zu events %.2f seconds\n",id,score.events.size(),double(score.frames)/Rate);
        CHECK(score.events.size()>100 && score.frames>Rate);
#ifdef SC2K_HAVE_DBOPL
        OplSynth synth;
        std::uint64_t cursor=0;
        unsigned peak=0;
        for (auto event:score.events) {
            CHECK(event.frame>=cursor && event.frame<=score.frames);
            while (cursor<event.frame) {
                const unsigned n=unsigned(std::min<std::uint64_t>(1024,event.frame-cursor));
                synth.Render(buffer,n);
                for (unsigned i=0;i<n*2;++i) peak=std::max(peak,unsigned(std::abs(int(buffer[i]))));
                cursor+=n;
            }
            synth.Send(event.message);
        }
        std::printf("OPL3 peak %u\n",peak);
        CHECK(peak>100);
#endif
    }
#ifdef WIN32
    Music music;
    music.Play({},18);
    CHECK(!music.Playing());
    music.Play("missing",10001);
    music.Play("missing",10004);
    music.Stop();
    CHECK(!music.Playing());
#endif
    return 0;
}
