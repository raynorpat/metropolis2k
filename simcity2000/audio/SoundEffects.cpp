#include "audio/SoundEffects.h"
#ifdef WIN32
#include <windows.h>
#include <mmsystem.h>
#endif
#include <cstring>
#include <fstream>
#include <string>

namespace sc2k::audio {
namespace {
#ifdef WIN32
bool WinmmEffect(const char* sample, bool loop)
{
    return sndPlaySoundA(sample, sample ? SND_MEMORY | SND_ASYNC | SND_NODEFAULT |
                         (loop ? SND_LOOP : 0) : 0) != FALSE;
}
#endif

// The demo uses canonical 8-bit mono PCM. Check bounds before passing a
// pointer to sndPlaySound, which has no size argument. Allow RIFF padding.
unsigned Duration(const std::vector<char>& bytes)
{
    const char* p=bytes.data();
    const auto word=[p](int offset) {
        std::uint32_t value;
        std::memcpy(&value,p+offset,sizeof value);
        return value;
    };
    if (bytes.size()<44 || std::memcmp(p,"RIFF",4) || word(4)!=bytes.size()-8 ||
        std::memcmp(p+8,"WAVEfmt ",8) || word(16)!=16 || word(20)!=0x10001 ||
        word(24)!=11025 || word(28)!=11025 || word(32)!=0x80001 ||
        std::memcmp(p+36,"data",4) || word(40)>bytes.size()-44) return 0;
    return (word(40)*1000u+11024)/11025;
}
}

SoundEffects::SoundEffects(Output output):output_(output)
{
#ifdef WIN32
    if (!output_) output_=WinmmEffect;
#endif
}

void SoundEffects::Load(const std::filesystem::path& directory, Output output)
{
    Stop();
    if (output) output_=output;
    for (unsigned i=0;i<samples_.size();++i) {
        auto& sample=samples_[i];
        sample={};
        std::ifstream file(directory/(std::to_string(500+i)+".WAV"),std::ios::binary|std::ios::ate);
        const auto size=file.tellg();
        if (size<44 || size>1024*1024) continue;
        sample.bytes.resize(static_cast<size_t>(size));
        if (file.seekg(0).read(sample.bytes.data(),size)) sample.milliseconds=Duration(sample.bytes);
    }
}

bool SoundEffects::Play(int id, std::uint64_t now)
{
    if (!output_ || id<500 || id>529) return false;
    const auto& sample=samples_[id-500];
    if (!sample.milliseconds) return false;
    const bool loop=id==508;
    if (id==active_ && (loop || now<until_)) return false;
    if (!output_(sample.bytes.data(),loop)) return false;
    active_=id;
    until_=now+sample.milliseconds;
    if (loop) terrain_=true;
    return true;
}

void SoundEffects::Pump(std::uint64_t now)
{
    if (active_ && active_!=508 && now>=until_) {
        active_=0;
        if (terrain_) Play(508,now);
    }
}

void SoundEffects::EndTerrain()
{
    terrain_=false;
    if (active_==508) Stop();
}

void SoundEffects::Stop()
{
    if (active_) output_(nullptr,false);
    active_=0;
    terrain_=false;
}
}
