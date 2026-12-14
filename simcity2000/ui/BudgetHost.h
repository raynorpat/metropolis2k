#pragma once
#include "sim/Budget.h"
#include "ui/Newspaper.h"
#include "tools/HeadlessSimulationHost.h"
#include <functional>
#include <utility>

namespace sc2k::ui {
// Share operation ownership and cancellation with the numeric host.
class BudgetHost final : public tools::HeadlessSimulationHost {
public:
    using HeadlessSimulationHost::HeadlessSimulationHost;
    const NewspaperBank* bank=nullptr;
    std::function<void(const sc2k::ui::Newspaper&)> newspaper;
    std::function<bool()> minimized,playing;
    std::function<void(unsigned)> budgetMusic;
    std::function<bool(sim::BudgetDraft&,unsigned)> show;
    sim::SimulationEnvironment Environment(const sim::SimulationSession& session) override
    {
        auto env=HeadlessSimulationHost::Environment(session);
        if (playing) env.playbackState=playing();
        if (env.phase0 && minimized) env.phase0->minimized=minimized();
        return env;
    }
    bool Handle(sim::SimulationSession& session,const sim::PendingPhase0Call& request,std::string& error) override
    {
        if (!HeadlessSimulationHost::Handle(session,request,error)) return false;
        const auto pending=session.PendingPhase0Callback();
        if (pending && pending->kind==sim::Phase0CallbackKind::Outer &&
            pending->outer==sim::Phase0Stage::NeedsBudgetMusic && pending->music && budgetMusic)
            budgetMusic(*pending->music);
        if (pending && bank && newspaper) {
            const bool regular=pending->kind==sim::Phase0CallbackKind::Outer &&
                pending->outer==sim::Phase0Stage::NeedsNewspaperShow;
            const bool extra=pending->kind==sim::Phase0CallbackKind::Annual &&
                pending->annual==sim::AnnualMicroStage::NeedsNewspaper;
            if (regular || extra) {
                // Materialize every string before the modal loop can replace the city.
                const auto& state=std::as_const(session).CallbackState(request.id);
                const auto issue=bank->Issue(state,std::as_const(session).CallbackCity(request.id).name,
                    request.step,regular ? unsigned(*pending->newspaperSelection) : state.settings.newspaperSelection,
                    extra ? pending->notice : std::nullopt);
                newspaper(issue);
                return true;
            }
        }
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
