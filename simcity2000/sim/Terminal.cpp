#include "sim/Terminal.h"

namespace sc2k::sim {
TerminalEffects ApplyTerminalCallback(TerminalRuntime& runtime,std::int16_t code) noexcept
{
    TerminalEffects effects;runtime.modal=1;
    const auto event=[&](TerminalEffectKind kind,std::uint16_t resource,std::uint16_t text=0){
        effects.events[effects.count++]={kind,resource,text,runtime};
    };
    if(code==0||code==1||code==2){
        const std::uint16_t sound=code==1?0x201:0x200;
        const std::uint16_t text=code==0?0x11e:code==1?0x11d:0x11f;
        const std::uint16_t dialog=code==0?0x193:code==1?0x80:0x196;
        event(TerminalEffectKind::Sound,sound);event(TerminalEffectKind::Text,text);
        event(TerminalEffectKind::Dialog,dialog,text);
        runtime.scenarioActive=0;
        if(code!=1){runtime.cityActive=0;runtime.requestedAppState=7;runtime.pendingAppChange=1;effects.stopsCity=true;}
    }
    runtime.modal=0;return effects;
}
}
