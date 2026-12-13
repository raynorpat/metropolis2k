#pragma once
#include "sim/MonthlyFinance.h"
namespace sc2k::sim {
std::uint32_t BudgetMusic(Random& random);
struct Phase0Calendar
{
    std::int32_t steps=0;
    std::int16_t month=0,season=0,elapsedYears=0;
};
enum class Phase0Stage : std::uint8_t {
    Ready,NeedsTitle,NeedsBudgetPrepare,NeedsBudgetStop,NeedsBudgetMusic,
    NeedsBudgetDialog,NeedsBudgetFinish,NeedsFinance,Finance,
    NeedsNewspaperConstruct,NeedsNewspaperShow,NeedsNewspaperDestroy,
    Complete,Failed,Committed
};
struct Phase0Effects
{
    std::uint8_t budgetFeedbackDraws=0;
    std::optional<std::uint32_t> music;
    std::optional<std::int32_t> newspaperSelection;
    std::vector<Phase0Stage> callbacks;
    MonthlyFinanceEffects finance;
};
// Selected case0 of0040EB0F, after common time/calendar/autosave processing.
// Does not increment steps. Roots publish only at Commit. External callbacks
// must execute against current candidate owners before ResumeAfterCallback.
// BudgetPrepare/Finish are cursor/status24/0; Stop/Music are distinct audio ports.
// Newspaper construct/show/destroy share one actual host object; signed selection
// is assigned after construction. UI effects cannot be rolled back. Only explicit
// callback/wait stages allow message dispatch. Consume child returns uninterrupted
// until the next explicit boundary. Reacquire references after all transitions;
// the Finance execution capability expires at FinishFinance or destruction.
class Phase0Operation
{
public:
    static std::unique_ptr<Phase0Operation> Begin(const CityModel& city,const SimulationState& state,
        const Random& random,const AnnualMicroRuntime& annual,const DirtyRedrawRuntime& redraw,
        Phase0Calendar calendar,std::string& error);
    ~Phase0Operation();
    Phase0Operation(const Phase0Operation&)=delete;
    Phase0Operation& operator=(const Phase0Operation&)=delete;
    Phase0Stage Stage()const;
    CityModel& City(); const CityModel& City()const;
    SimulationState& State(); const SimulationState& State()const;
    Random& Streams(); const Random& Streams()const;
    AnnualMicroRuntime& AnnualRuntime(); const AnnualMicroRuntime& AnnualRuntime()const;
    DirtyRedrawRuntime& Redraw(); const DirtyRedrawRuntime& Redraw()const;
    std::int32_t& Steps(); const std::int32_t& Steps()const;
    std::int16_t& Month(); const std::int16_t& Month()const;
    std::int16_t& Season(); const std::int16_t& Season()const;
    std::int16_t& ElapsedYears(); const std::int16_t& ElapsedYears()const;
    const Phase0Effects& Effects()const;
    std::optional<std::uint32_t> PendingMusic()const;
    std::optional<std::int32_t> PendingNewspaperSelection()const;
    bool Advance(std::optional<bool> minimized,std::string& error);
    bool ResumeAfterCallback(std::string& error);
    bool StartFinance(std::string& error);
    MonthlyFinanceExecution Finance();
    const MonthlyFinanceOperation* PendingFinance()const;
    bool FinishFinance(std::string& error);
    bool Commit(CityModel& city,SimulationState& state,Random& random,AnnualMicroRuntime& annual,
        DirtyRedrawRuntime& redraw,Phase0Calendar& calendar,Phase0Effects& effects,std::string& error);
private:
    Phase0Operation();struct Impl;std::unique_ptr<Impl> impl_;
};
}
