#pragma once
#include "Midi.h"
#include <memory>
namespace sc2k::audio {
class OplSynth {
public:
    OplSynth();
    ~OplSynth();
    void Send(unsigned message);
    void Render(std::int16_t* stereo,unsigned frames);
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
