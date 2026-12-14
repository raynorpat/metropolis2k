#pragma once
#include "Music.h"

namespace sc2k::audio {
// Open on the first playable track. After a device failure stay on the
// fallback until the user restarts music, even across track boundaries.
class OutputRoute {
    Output selected_;
    bool opened_=false;
public:
    explicit OutputRoute(Output requested):selected_(requested) {}
    bool UsingOpl3() const { return selected_==Output::Opl3; }
    template<class Midi,class Pcm,class Track,class Stop>
    bool Play(Midi& midi,Pcm& pcm,const Track& track,Stop stop) {
        if (selected_!=Output::Opl3) {
            if (opened_ || midi.Open()) {
                opened_=true;
                if (midi.Play(track,stop)) return true;
                midi.Close();
                opened_=false;
            }
            if (selected_==Output::WinMM) return false;
            selected_=Output::Opl3;
        }
        if (!opened_) opened_=pcm.Open();
        return opened_ && pcm.Play(track,stop);
    }
};
}
