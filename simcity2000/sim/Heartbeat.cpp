#include "sim/Heartbeat.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <memory>
#include <utility>
namespace sc2k::sim {
bool HeartbeatInvocation::Advance(HeartbeatRuntime& runtime,const CityModel& city,SimulationState& state,
    Random& random,EventSelectionRuntime& location,HeartbeatEffects& effects,std::string& error)
{
    if(stage_!=HeartbeatStage::Ready||token_==0){error="Heartbeat requires a ready invocation and nonzero lifetime token";return false;}
    auto next=runtime;auto nextState=std::make_unique<SimulationState>(state);
    Random streams(random.State());auto point=location;auto pc=program_;auto mode=cachedMode_;
    HeartbeatEffects output;
    const auto publish=[&](HeartbeatStage stage){
        runtime=next;state.settings.newspaperExtra=nextState->settings.newspaperExtra;
        state.settings.eventSuppression=nextState->settings.eventSuppression;state.events.pending=nextState->events.pending;
        random=streams;location=point;effects=std::move(output);program_=pc;cachedMode_=mode;stage_=stage;error.clear();return true;
    };
    const auto request=[&](HeartbeatCallbackKind kind,unsigned value=0,unsigned owner=0){
        output.callback=HeartbeatCallback{kind,value,owner,token_};return publish(HeartbeatStage::Waiting);
    };
    for(;;){
        switch(pc){
        case Program::Start:
            mode=next.appMode;++next.ticks;
            if((mode==1||mode==2)&&next.modalLatch==0)--next.countdown;
            if(next.countdown<=9000){
                if(next.countdown==0){pc=Program::AfterPrepareExpiry;return request(HeartbeatCallbackKind::PrepareNotice,0x52);}
                if(next.countdown<=1500&&next.countdown%100==0){
                    if(next.countdown==1500&&next.modalLatch==0){pc=Program::AfterPrepareWarning;return request(HeartbeatCallbackKind::PrepareNotice,0x51);}
                    pc=Program::Generate;continue;
                }
                if(next.countdown%5==4){pc=Program::AfterStatus;return request(HeartbeatCallbackKind::RefreshStatus,0,next.mainFrameToken);}
            }
            pc=Program::Pacing;continue;
        case Program::AfterPrepareWarning:
            next.modalLatch=1;next.statusDirty=1;next.status=16;
            pc=Program::AfterWarningDialog;return request(HeartbeatCallbackKind::ShowNotice,0x51);
        case Program::AfterWarningDialog:
            next.modalLatch=0;next.status=0xffffffff;next.statusDirty=1;nextState->settings.newspaperExtra=0;
            pc=Program::Generate;return request(HeartbeatCallbackKind::ReleaseNotice,0x51);
        case Program::AfterPrepareExpiry:
            pc=Program::AfterExpiryDialog;return request(HeartbeatCallbackKind::ShowNotice,0x52);
        case Program::AfterExpiryDialog:
            pc=Program::AfterReset;return request(HeartbeatCallbackKind::ResetApplication);
        case Program::AfterReset:
            next.sessionFlag=0;next.countdown=0xffffffff;next.status=7;next.statusDirty=1;
            pc=Program::Finish;return request(HeartbeatCallbackKind::ReleaseNotice,0x52);
        case Program::Generate:{
            EventSelectionEffects event;
            if(!GenerateDemoEvent(city,*nextState,streams,point,event,error))return false;
            output.event=event;mode=next.appMode;pc=Program::Pacing;continue;
        }
        case Program::AfterStatus:
            mode=next.appMode;pc=Program::Pacing;continue;
        case Program::Pacing:
            if(next.ticks!=0){
                if((next.ticks&7)==0){next.ticks=0;next.cyclePaletteDirty=1;}
                next.fastPaletteDirty=1;
            }
            if(next.paletteEnabled!=0){
                if(next.fastPaletteDirty==1){pc=Program::AfterPalette0;return request(HeartbeatCallbackKind::Palette,0);}
                pc=Program::CheckPalette1;
            }else pc=Program::Audio;
            continue;
        case Program::AfterPalette0:
            mode=next.appMode;next.fastPaletteDirty=0;pc=Program::CheckPalette1;continue;
        case Program::CheckPalette1:
            if(next.cyclePaletteDirty==1){pc=Program::AfterPalette1;return request(HeartbeatCallbackKind::Palette,1);}
            pc=Program::Audio;continue;
        case Program::AfterPalette1:
            mode=next.appMode;next.cyclePaletteDirty=0;pc=Program::Audio;continue;
        case Program::Audio:
            if(next.audioCountdown!=0&&--next.audioCountdown==0){pc=Program::AfterAudio;return request(HeartbeatCallbackKind::AudioTransition);}
            pc=Program::FinishPacing;continue;
        case Program::AfterAudio:
            mode=next.appMode;pc=Program::FinishPacing;continue;
        case Program::FinishPacing:
            if((next.speed==1&&next.ticks==0)||(next.speed==2&&(next.ticks&3)==0)||
                (next.speed==3&&(next.ticks&1)==0)||next.speed==4||next.speed==5)next.pending=1;
            if(next.pending!=0&&mode==2&&next.speed!=5){
                const auto parity=next.trialParity;++next.trialParity;
                if((parity&1)!=0)next.pending=0;
            }
            pc=Program::Finish;continue;
        case Program::Finish:return publish(HeartbeatStage::Complete);
        }
    }
}
bool HeartbeatInvocation::ResumeAfterCallback(std::string& error)
{
    if(stage_!=HeartbeatStage::Waiting){error="Heartbeat has no pending callback";return false;}
    stage_=HeartbeatStage::Ready;error.clear();return true;
}
}
