#pragma once
#include "sim/SimulationState.h"
#include <memory>

namespace sc2k::sim {
// A modal edit owns its snapshot. No session or callback borrows survive a message pump.
class BudgetDraft {
public:
    explicit BudgetDraft(const SimulationState& state);
    const SimulationState& State() const { return *draft_; }
    bool SetRate(unsigned account,int percent);
    bool SetIndustryTax(int index,int rate,bool all);
    bool SetPolicies(std::uint32_t mask);
    std::uint32_t CreditBaseValue() const { return creditBase_; }
    BudgetDraft Fork() const {
        BudgetDraft copy(*draft_);
        copy.creditBase_=creditBase_;
        copy.issued_=issued_;
        return copy;
    }
    int NextRate() const;
    bool CanIssue() const;
    bool Issue();
    bool Repay();
    bool Apply(SimulationState& target) const;
    struct Estimate { std::int64_t accrued=0, projected=0; };
    Estimate Forecast(unsigned month) const;
private:
    std::unique_ptr<SimulationState> draft_;
    void UpdateDebt();
    std::uint32_t creditBase_;
    bool issued_=false;
};
}
