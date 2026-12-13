#include "OplSynth.h"
#include "dbopl.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <mutex>

namespace sc2k::audio {
namespace {
// Two-operator patches by GM family. Drum notes use percussive envelopes.
struct Patch { unsigned ratio,level,attack,release,wave,feedback; };
constexpr Patch patches[]={
    {1,25,0xf3,0x56,0,2},{4,28,0xf6,0x76,0,1},{2,23,0xc1,0x16,0,3},
    {3,26,0xf4,0x68,1,2},{1,17,0xf2,0x47,0,4},{2,30,0x81,0x26,0,3},
    {1,28,0x71,0x25,1,2},{1,14,0xd1,0x25,0,4},{2,19,0xb1,0x26,0,3},
    {1,37,0xa1,0x26,0,1},{2,18,0xf2,0x38,2,5},{1,32,0x61,0x23,0,2},
    {5,23,0x94,0x56,1,5},{3,18,0xc4,0x57,2,3},{7,21,0xf8,0x98,0,5},
    {9,10,0xf5,0x65,3,6}
};
constexpr unsigned operators[]={0,1,2,8,9,10,16,17,18};
struct Channel {
    unsigned program=0,volume=100,expression=127,pan=64;
    int bend=0;
    bool sustain=false;
};
struct Voice {
    unsigned channel=0,note=0,velocity=0,serial=0;
    bool held=false;
};
}

struct OplSynth::Impl {
    DBOPL::Handler chip{};
    Channel channels[16];
    Voice voices[18];
    unsigned serial=0;
    Impl() {
        static std::mutex init;
        std::lock_guard<std::mutex> lock(init);
        chip.Init(Rate);
        chip.WriteReg(0x105,1);
        chip.WriteReg(1,32);
    }
    unsigned bank(int i) const { return i>=9?256:0; }
    unsigned op(int i) const { return bank(i)+operators[i%9]; }
    unsigned reg(int i) const { return bank(i)+i%9; }
    void release(int i) {
        chip.WriteReg(0xb0+reg(i),0);
        voices[i]={};
    }
    void update(int i) {
        const auto& v=voices[i];
        const auto& c=channels[v.channel];
        const bool drum=v.channel==9;
        const auto& patch=patches[drum?14:c.program/8];
        const double gain=v.velocity*c.volume*c.expression/(127.0*127*127);
        const int attenuation=gain?std::min(63,int(5-20*std::log10(gain)/0.75)):63;
        chip.WriteReg(0x43+op(i),attenuation);
        chip.WriteReg(0xc0+reg(i),(c.pan<32?16:c.pan>95?32:48)|(patch.feedback<<1));
        const double key=drum?(v.note<37?33:v.note+20):v.note+c.bend/4096.0;
        double f=440.0*std::exp2((key-69)/12.0)*1048576/49716;
        unsigned block=0;
        while (f>1023 && block<7) { f*=0.5; ++block; }
        const auto n=std::min(1023u,unsigned(f+0.5));
        chip.WriteReg(0xa0+reg(i),n&255);
        chip.WriteReg(0xb0+reg(i),32|(block<<2)|(n>>8));
    }
    void start(unsigned ch,unsigned key,unsigned velocity) {
        const bool drum=ch==9;
        int i=0;
        for (int j=1;j<18;++j) if (voices[j].serial<voices[i].serial) i=j;
        release(i);
        voices[i]={ch,key,velocity,++serial,false};
        const auto& patch=patches[drum?14:channels[ch].program/8];
        const unsigned o=op(i);
        const unsigned sustain=drum?0:32;
        chip.WriteReg(0x20+o,sustain|(drum && key<37?1:patch.ratio));
        chip.WriteReg(0x23+o,sustain|1);
        chip.WriteReg(0x40+o,drum && key>=37?6:patch.level);
        for (auto offset:{o,o+3}) {
            chip.WriteReg(0x60+offset,patch.attack);
            chip.WriteReg(0x80+offset,drum?0xf9:patch.release);
        }
        chip.WriteReg(0xe0+o,patch.wave);
        chip.WriteReg(0xe3+o,0);
        update(i);
    }
    void send(unsigned msg) {
        const unsigned ch=msg&15,kind=msg&240,a=(msg>>8)&127,b=(msg>>16)&127;
        auto& c=channels[ch];
        if (kind==0xc0) { c.program=a; return; }
        if (kind==0x90 && b) { start(ch,a,b); return; }
        if (kind==0xe0) c.bend=int(a+128*b)-8192;
        else if (kind==0xb0) {
            switch (a) {
            case 7: c.volume=b; break;
            case 10: c.pan=b; break;
            case 11: c.expression=b; break;
            case 64: c.sustain=b>=64; break;
            case 121: c=Channel{c.program,c.volume}; break;
            case 120: case 123: break;
            default: return;
            }
        } else if (kind!=0x80 && kind!=0x90) return;
        for (int i=0;i<18;++i) {
            auto& v=voices[i];
            if (!v.serial || v.channel!=ch) continue;
            if (kind==0x80 || kind==0x90) {
                if (v.note!=a) continue;
                if (c.sustain) v.held=true; else release(i);
            } else if ((kind==0xb0 && (a==120 || a==123)) || (v.held && !c.sustain)) release(i);
            else update(i);
        }
    }
};

OplSynth::OplSynth():impl_(std::make_unique<Impl>()) {}
OplSynth::~OplSynth()=default;
void OplSynth::Send(unsigned msg) { impl_->send(msg); }
void OplSynth::Render(std::int16_t* dst,unsigned frames)
{
    std::array<Bit32s,1024> tmp;
    while (frames) {
        const auto count=std::min(512u,frames);
        impl_->chip.Generate(tmp.data(),count);
        for (unsigned i=0;i<count*2;++i)
            *dst++=std::int16_t(std::clamp(int(tmp[i]),-32768,32767));
        frames-=count;
    }
}
}
