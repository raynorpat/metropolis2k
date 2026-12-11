#pragma once
#include "sim/EventSelection.h"
namespace sc2k::sim {
struct HeartbeatRuntime
{
    std::uint32_t ticks=0,modalLatch=0,countdown=0xffffffff; // 004CE12C/128,004B6A68.
    std::uint16_t appMode=0,speed=3,trialParity=0; // 004B302C,004B6D74,004CE130.
    std::uint32_t paletteEnabled=0,fastPaletteDirty=0,cyclePaletteDirty=0; // 004B6D88/84/80.
    std::uint32_t pending=0,audioCountdown=0; // 004B6D78,004D2774.
    std::uint32_t status=0xffffffff,statusDirty=0,sessionFlag=0; // 004B6D90,004B6BB8,004B6B70.
    std::uint32_t mainFrameToken=0; // Opaque owner identity from004CE560, never a host pointer.
};
enum class HeartbeatCallbackKind : std::uint8_t
{PrepareNotice,ShowNotice,ResetApplication,ReleaseNotice,RefreshStatus,Palette,AudioTransition};
struct HeartbeatCallback
{
    HeartbeatCallbackKind kind=HeartbeatCallbackKind::RefreshStatus;
    std::uint32_t value=0; // Resource ID51/52 hex for notices;0/1 for palette application.
    std::uint32_t ownerToken=0; // RefreshStatus's current main-frame identity.
    std::uint64_t invocationToken=0; // Adapter-local lifetime context, distinct for nested invocations.
};
struct HeartbeatEffects
{
    std::optional<HeartbeatCallback> callback;
    std::optional<EventSelectionEffects> event;
};
enum class HeartbeatStage : std::uint8_t {Ready,Waiting,Complete};
// Numeric00407ADC with actual demo event generation and explicit external calls.
// Each invocation retains only native control-flow/register lifetimes. Callers
// supply fresh working owners after actual callback completion; nested timer
// invocations may use those same owners while this invocation is Waiting.
// PrepareNotice groups CString construction/load; Palette groups GetPalette/apply.
// Adapters must execute those groups in source order. Do not call Advance while
// Waiting or treat ResumeAfterCallback as a substitute for actual callback work.
// ResumeAfterCallback and the following Advance form one uninterrupted numeric
// continuation at callback return: no owner changes/dispatch may occur between.
// The caller supplies a nonzero token unique among live invocations and owns a
// separate RAII notice context for that token through Prepare/Show/Reset/Release,
// including cleanup on abandonment. Core instances cannot be copied or moved.
// Successful segments publish before callbacks. Failed reached numeric work
// preserves owners, invocation position and prior effects, and may be retried.
// This is not Windows message dispatch or a replacement live clock integration.
class HeartbeatInvocation
{
public:
    explicit HeartbeatInvocation(std::uint64_t invocationToken):token_(invocationToken){}
    HeartbeatInvocation(const HeartbeatInvocation&)=delete;
    HeartbeatInvocation& operator=(const HeartbeatInvocation&)=delete;
    HeartbeatInvocation(HeartbeatInvocation&&)=delete;
    HeartbeatInvocation& operator=(HeartbeatInvocation&&)=delete;
    HeartbeatStage Stage() const{return stage_;}
    bool Advance(HeartbeatRuntime& runtime,const CityModel& city,SimulationState& state,
        Random& random,EventSelectionRuntime& location,HeartbeatEffects& effects,std::string& error);
    bool ResumeAfterCallback(std::string& error);
private:
    enum class Program : std::uint8_t {Start,AfterPrepareWarning,AfterWarningDialog,Generate,
        AfterPrepareExpiry,AfterExpiryDialog,AfterReset,AfterStatus,Pacing,AfterPalette0,
        CheckPalette1,AfterPalette1,Audio,AfterAudio,FinishPacing,Finish};
    Program program_=Program::Start;
    HeartbeatStage stage_=HeartbeatStage::Ready;
    std::uint16_t cachedMode_=0;
    std::uint64_t token_;
};
}
