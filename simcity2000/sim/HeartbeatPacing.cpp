#include "sim/HeartbeatRuntime.h"
namespace sc2k::sim {
void UpdateHeartbeatTickFlags(HeartbeatRuntime& runtime) noexcept
{
    if(runtime.ticks!=0){
        if((runtime.ticks&7)==0){runtime.ticks=0;runtime.cyclePaletteDirty=1;}
        runtime.fastPaletteDirty=1;
    }
}
void UpdateHeartbeatPacing(HeartbeatRuntime& runtime,std::uint16_t cachedMode) noexcept
{
    if((runtime.speed==1&&runtime.ticks==0)||(runtime.speed==2&&(runtime.ticks&3)==0)||
        (runtime.speed==3&&(runtime.ticks&1)==0)||runtime.speed==4||runtime.speed==5)runtime.pending=1;
    if(runtime.pending!=0&&cachedMode==2&&runtime.speed!=5){
        const auto parity=runtime.trialParity;++runtime.trialParity;
        if((parity&1)!=0)runtime.pending=0;
    }
}
}
