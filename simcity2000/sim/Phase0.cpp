#include "sim/Phase0.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <stdexcept>
#include <utility>
namespace sc2k::sim {
std::uint32_t BudgetMusic(Random& random) {
    constexpr std::uint32_t ids[]={10016,10005,10002,10010};
    return ids[random.Feedback(4)];
}
namespace {
std::int16_t Word(int value){const auto raw=static_cast<std::uint16_t>(value);return static_cast<std::int16_t>(raw<32768?int(raw):int(raw)-65536);}
}
struct Phase0Operation::Impl
{
    CityModel city;SimulationState state;Random random;AnnualMicroRuntime annual{0,""};DirtyRedrawRuntime redraw;
    Phase0Calendar calendar;Phase0Effects effects;Phase0Stage stage=Phase0Stage::Ready;
    enum class Cursor{Title,Budget,AfterFinance,Tail};Cursor cursor=Cursor::Title;
    std::unique_ptr<MonthlyFinanceOperation> finance;
    Phase0Stage Current()const{return finance&&finance->Stage()==MonthlyFinanceStage::Failed?Phase0Stage::Failed:stage;}
    void Readable()const{if(Current()==Phase0Stage::Failed||stage==Phase0Stage::Committed)throw std::logic_error("Phase0 owners unavailable");}
    void Writable()const{Readable();if(stage==Phase0Stage::Complete)throw std::logic_error("Phase0 owners sealed");}
    void Yield(Phase0Stage next){stage=next;effects.callbacks.push_back(next);}
};
Phase0Operation::Phase0Operation():impl_(std::make_unique<Impl>()){}
Phase0Operation::~Phase0Operation()=default;
std::unique_ptr<Phase0Operation> Phase0Operation::Begin(const CityModel& city,const SimulationState& state,
    const Random& random,const AnnualMicroRuntime& annual,const DirtyRedrawRuntime& redraw,Phase0Calendar calendar,std::string& error)
{
    if(calendar.steps<0||calendar.steps%25!=0){error="Phase0 requires a selected nonnegative phase0 step";return {};}
    auto work=std::unique_ptr<Phase0Operation>(new Phase0Operation);auto& next=*work->impl_;
    next.city=city;next.state=state;next.random=random;next.annual=annual;next.redraw=redraw;next.calendar=calendar;
    error.clear();return work;
}
Phase0Stage Phase0Operation::Stage()const{return impl_->Current();}
CityModel& Phase0Operation::City(){impl_->Writable();return impl_->finance?impl_->finance->City():impl_->city;}
SimulationState& Phase0Operation::State(){impl_->Writable();return impl_->finance?impl_->finance->State():impl_->state;}
Random& Phase0Operation::Streams(){impl_->Writable();return impl_->finance?impl_->finance->Streams():impl_->random;}
AnnualMicroRuntime& Phase0Operation::AnnualRuntime(){impl_->Writable();return impl_->finance?impl_->finance->Runtime():impl_->annual;}
DirtyRedrawRuntime& Phase0Operation::Redraw(){impl_->Writable();return impl_->finance?impl_->finance->Redraw():impl_->redraw;}
const CityModel& Phase0Operation::City()const{impl_->Readable();return impl_->finance?std::as_const(*impl_->finance).City():impl_->city;}
const SimulationState& Phase0Operation::State()const{impl_->Readable();return impl_->finance?std::as_const(*impl_->finance).State():impl_->state;}
const Random& Phase0Operation::Streams()const{impl_->Readable();return impl_->finance?std::as_const(*impl_->finance).Streams():impl_->random;}
const AnnualMicroRuntime& Phase0Operation::AnnualRuntime()const{impl_->Readable();return impl_->finance?std::as_const(*impl_->finance).Runtime():impl_->annual;}
const DirtyRedrawRuntime& Phase0Operation::Redraw()const{impl_->Readable();return impl_->finance?std::as_const(*impl_->finance).Redraw():impl_->redraw;}
std::int32_t& Phase0Operation::Steps(){impl_->Writable();return impl_->calendar.steps;}
const std::int32_t& Phase0Operation::Steps()const{impl_->Readable();return impl_->calendar.steps;}
std::int16_t& Phase0Operation::Month(){impl_->Writable();return impl_->finance?impl_->finance->Month():impl_->calendar.month;}
const std::int16_t& Phase0Operation::Month()const{impl_->Readable();return impl_->finance?std::as_const(*impl_->finance).Month():impl_->calendar.month;}
std::int16_t& Phase0Operation::Season(){impl_->Writable();return impl_->calendar.season;}
const std::int16_t& Phase0Operation::Season()const{impl_->Readable();return impl_->calendar.season;}
std::int16_t& Phase0Operation::ElapsedYears(){impl_->Writable();return impl_->calendar.elapsedYears;}
const std::int16_t& Phase0Operation::ElapsedYears()const{impl_->Readable();return impl_->calendar.elapsedYears;}
const Phase0Effects& Phase0Operation::Effects()const{return impl_->effects;}
std::optional<std::uint32_t> Phase0Operation::PendingMusic()const{return impl_->stage==Phase0Stage::NeedsBudgetMusic?impl_->effects.music:std::nullopt;}
std::optional<std::int32_t> Phase0Operation::PendingNewspaperSelection()const{return impl_->stage==Phase0Stage::NeedsNewspaperShow?impl_->effects.newspaperSelection:std::nullopt;}
bool Phase0Operation::Advance(std::optional<bool> minimized,std::string& error)
{
    auto& next=*impl_;
    if(next.Current()!=Phase0Stage::Ready){error="Phase0 is not ready";return false;}
    if(next.cursor==Impl::Cursor::Title){next.Yield(Phase0Stage::NeedsTitle);error.clear();return true;}
    if(next.cursor==Impl::Cursor::Budget){
        if(next.state.settlementLatch!=0&&next.state.settings.automaticBudget==0){
            if(!minimized){error="Budget wrapper requires current IsIconic result";return false;}
            if(!*minimized){next.Yield(Phase0Stage::NeedsBudgetPrepare);error.clear();return true;}
        }
        next.stage=Phase0Stage::NeedsFinance;error.clear();return true;
    }
    if(next.cursor==Impl::Cursor::AfterFinance){
        next.cursor=Impl::Cursor::Tail;
        if(next.state.settings.newspaperSubscription!=0&&(next.calendar.month==3||next.calendar.month==7)){
            next.Yield(Phase0Stage::NeedsNewspaperConstruct);error.clear();return true;
        }
    }
    next.calendar.month=Word((next.calendar.steps/25)%12);
    next.calendar.season=Word(((next.calendar.month+1)%12)/3);
    next.calendar.elapsedYears=Word(next.calendar.steps/300);
    next.state.census.scanTotals.fill(0);next.stage=Phase0Stage::Complete;error.clear();return true;
}
bool Phase0Operation::ResumeAfterCallback(std::string& error)
{
    auto& next=*impl_;
    switch(next.Current()){
    case Phase0Stage::NeedsTitle:next.cursor=Impl::Cursor::Budget;next.stage=Phase0Stage::Ready;break;
    case Phase0Stage::NeedsBudgetPrepare:next.Yield(Phase0Stage::NeedsBudgetStop);break;
    case Phase0Stage::NeedsBudgetStop:{
        next.effects.music=BudgetMusic(next.random);++next.effects.budgetFeedbackDraws;
        next.Yield(Phase0Stage::NeedsBudgetMusic);break;
    }
    case Phase0Stage::NeedsBudgetMusic:next.Yield(Phase0Stage::NeedsBudgetDialog);break;
    case Phase0Stage::NeedsBudgetDialog:next.Yield(Phase0Stage::NeedsBudgetFinish);break;
    case Phase0Stage::NeedsBudgetFinish:next.stage=Phase0Stage::NeedsFinance;break;
    case Phase0Stage::NeedsNewspaperConstruct:
        next.effects.newspaperSelection=Word(next.state.settings.newspaperSelection);next.Yield(Phase0Stage::NeedsNewspaperShow);break;
    case Phase0Stage::NeedsNewspaperShow:next.Yield(Phase0Stage::NeedsNewspaperDestroy);break;
    case Phase0Stage::NeedsNewspaperDestroy:next.stage=Phase0Stage::Ready;break;
    default:error="Phase0 has no pending external callback";return false;
    }
    error.clear();return true;
}
bool Phase0Operation::StartFinance(std::string& error)
{
    auto& next=*impl_;
    if(next.stage!=Phase0Stage::NeedsFinance){error="Phase0 has no pending finance call";return false;}
    next.finance=MonthlyFinanceOperation::Begin(next.city,next.state,next.random,next.annual,next.redraw,next.calendar.month);
    next.stage=Phase0Stage::Finance;error.clear();return true;
}
MonthlyFinanceExecution Phase0Operation::Finance()
{
    if(impl_->Current()!=Phase0Stage::Finance||!impl_->finance)throw std::logic_error("Phase0 has no active finance child");
    return MonthlyFinanceExecution(*impl_->finance);
}
const MonthlyFinanceOperation* Phase0Operation::PendingFinance()const{return impl_->finance.get();}
bool Phase0Operation::FinishFinance(std::string& error)
{
    auto& next=*impl_;
    if(next.Current()!=Phase0Stage::Finance||!next.finance||next.finance->Stage()!=MonthlyFinanceStage::Complete){error="Phase0 finance child is not complete";return false;}
    if(!next.finance->Commit(next.city,next.state,next.random,next.annual,next.redraw,next.calendar.month,next.effects.finance,error))return false;
    next.finance.reset();next.cursor=Impl::Cursor::AfterFinance;next.stage=Phase0Stage::Ready;error.clear();return true;
}
bool Phase0Operation::Commit(CityModel& city,SimulationState& state,Random& random,AnnualMicroRuntime& annual,
    DirtyRedrawRuntime& redraw,Phase0Calendar& calendar,Phase0Effects& effects,std::string& error)
{
    auto& next=*impl_;
    if(next.Current()!=Phase0Stage::Complete){error="Phase0 is not complete";return false;}
    city=std::move(next.city);state=std::move(next.state);random=next.random;annual=std::move(next.annual);
    redraw=next.redraw;calendar=next.calendar;effects=std::move(next.effects);next.stage=Phase0Stage::Committed;error.clear();return true;
}
}
