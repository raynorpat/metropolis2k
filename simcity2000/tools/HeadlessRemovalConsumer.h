#pragma once
#include "sim/RemovalCalls.h"
#include "sim/GrowthScan.h"
#include <array>
#include <utility>
namespace sc2k::tools {
using RemovalBindingKey=std::array<std::uint64_t,3>; // operation, invocation (0 for annual), leaf
// One exclusive host owns this consumer. Logical bitmap stack, no OS resources.
// Failure may retain already-consumed diagnostics; ReleaseOperation cleans up.
class HeadlessRemovalConsumer {
public:
    explicit HeadlessRemovalConsumer(std::size_t traceLimit):traceLimit_(traceLimit){}
    HeadlessRemovalConsumer(const HeadlessRemovalConsumer&)=delete;
    HeadlessRemovalConsumer& operator=(const HeadlessRemovalConsumer&)=delete;
    using SoundSink=void (*)(int);
    void SetSoundSink(SoundSink sink) { sound_=sink; }
    void RecordIntent(std::string event){Emit(std::move(event));}
    bool Tile(const sim::GrowthScanTileEffects&,std::string&);
    bool Begin(RemovalBindingKey,const sim::RemovalEntryEffects&,std::string&);
    bool Consume(RemovalBindingKey,const sim::RemovalStepEffects&,std::string&);
    bool Finish(RemovalBindingKey,const sim::RemovalStepEffects&,std::string&);
    void ReleaseOperation(std::uint64_t) noexcept;
    std::uint64_t RetiredBindings()const{return retired_;}
    std::optional<RemovalBindingKey> LastRetiredBinding()const{return lastRetired_;}
    std::size_t OutstandingBindings()const{return bindings_.size();}
    const std::vector<std::string>& Trace()const{return trace_;}
    std::uint64_t TraceTotal()const{return traceTotal_;}
private:
    SoundSink sound_=nullptr;
    void Sound(int id);
    void Emit(std::string);
    void Retire()noexcept;
    bool Active(RemovalBindingKey,std::string&)const;
    bool Effects(const sim::RemovalStepEffects&,bool allowEmpty,std::string&);
    bool Redraw(const sim::RemovalRedrawEffects&,std::string&);
    const std::size_t traceLimit_;
    std::uint64_t traceTotal_=0,retired_=0;
    std::optional<RemovalBindingKey> lastRetired_;
    std::vector<std::string> trace_;
    std::vector<RemovalBindingKey> bindings_;
};
}
