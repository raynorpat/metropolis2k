#pragma once
#include "sim/SimulationSession.h"
namespace sc2k::sim {
class Phase0CallbackHost
{
public:
    virtual ~Phase0CallbackHost()=default;
    // Read-only, non-pumping snapshot; called after cleanup and before numeric work.
    virtual SimulationEnvironment Environment(const SimulationSession& session)=0;
    // Own the request payload. End candidate borrows before pumping messages,
    // then reacquire by id; reset/reload can invalidate them during the pump.
    // Use candidate access only: the driver owns claim/resolve/failure handling.
    // Graphics entry/tail consume existing intents without message dispatch.
    virtual bool Handle(SimulationSession& session,const PendingPhase0Call& request,std::string& error)=0;
    // Release operation-scoped host resources, including cancelled newspaper UI.
    // May poll this driver; dispatch remains guarded. Must not throw.
    virtual void ReleaseOperation(std::uint64_t operationId)noexcept=0;
};
enum class Phase0DispatchStatus {Idle,Busy,Handled,Cancelled,Failed};
// One noncopyable single-thread driver per Session. Session and host outlive it;
// it outlives its host calls. Destruction aborts its matching unfinished tick.
// Binding to an existing phase0 continuation is rejected (no implicit handoff).
class Phase0CallbackDriver
{
public:
    Phase0CallbackDriver(SimulationSession& session,Phase0CallbackHost& host);
    ~Phase0CallbackDriver();
    Phase0CallbackDriver(const Phase0CallbackDriver&)=delete;
    Phase0CallbackDriver& operator=(const Phase0CallbackDriver&)=delete;
    // No value for reentrant calls or a replacement during environment/cleanup.
    // No callback is automatically acknowledged. DispatchPending invokes the host.
    std::optional<AdvanceResult> Advance();
    Phase0DispatchStatus DispatchPending(std::string& error);
    void Synchronize();
private:
    SimulationSession& session_;Phase0CallbackHost& host_;
    std::optional<std::uint64_t> operation_;
    bool busy_=false;
};
}
