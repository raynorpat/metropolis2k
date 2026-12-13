#pragma once
#include "sim/Budget.h"
#include "tools/HeadlessSimulationHost.h"
#include <functional>

namespace sc2k::ui {
// Keep all other presentation callbacks on the existing numeric host.
class BudgetHost final : public tools::HeadlessSimulationHost {
public:
    using HeadlessSimulationHost::HeadlessSimulationHost;
    std::function<bool()> minimized;
    std::function<bool(sim::BudgetDraft&,unsigned)> show;
    sim::SimulationEnvironment Environment(const sim::SimulationSession& session) override
    {
        auto env=HeadlessSimulationHost::Environment(session);
        if (env.phase0 && minimized) env.phase0->minimized=minimized();
        return env;
    }
    bool Handle(sim::SimulationSession& session,const sim::PendingPhase0Call& request,std::string& error) override
    {
        if (!HeadlessSimulationHost::Handle(session,request,error)) return false;
        const auto pending=session.PendingPhase0Callback();
        if (!pending || pending->kind!=sim::Phase0CallbackKind::Outer ||
            pending->outer!=sim::Phase0Stage::NeedsBudgetDialog) return true;
        sim::BudgetDraft draft(session.CallbackState(request.id));
        const unsigned month=session.CallbackMonth(request.id);
        if (!show(draft,month)) return true;
        // The driver detects cancellation or reload during DoModal.
        const auto current=session.PendingPhase0Callback();
        if (!current || current->id!=request.id || !current->claimed) return true;
        if (draft.Apply(session.CallbackState(request.id))) return true;
        error="Annual budget availability refresh failed";
        return false;
    }
};
}
