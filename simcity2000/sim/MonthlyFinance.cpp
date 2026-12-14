#include "sim/MonthlyFinance.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <stdexcept>
#include <utility>
namespace sc2k::sim {
namespace {
std::int32_t Signed(std::uint32_t bits){return bits<=0x7fffffffu?static_cast<std::int32_t>(bits):-1-static_cast<std::int32_t>(0xffffffffu-bits);}
}
struct MonthlyFinanceOperation::Impl
{
    CityModel city;SimulationState state;Random random;AnnualMicroRuntime runtime{0,""};DirtyRedrawRuntime redraw;
    std::int16_t month=0;MonthlyFinanceEffects effects;MonthlyFinanceStage stage=MonthlyFinanceStage::Ready;
    enum class Cursor{Start,AfterAnnual,Ledger};Cursor cursor=Cursor::Start;
    std::unique_ptr<AnnualMicroOperation> annual;
    void Readable()const{if(stage==MonthlyFinanceStage::Failed||stage==MonthlyFinanceStage::Committed)throw std::logic_error("Monthly finance owners unavailable");}
    void Writable()const{
        Readable();if(stage==MonthlyFinanceStage::Complete)throw std::logic_error("Monthly finance owners sealed");
        if(annual&&annual->PendingPlant()){const auto s=annual->PendingPlant()->Stage();if(s==RemovalStage::Ready||s==RemovalStage::Complete||s==RemovalStage::Failed||s==RemovalStage::Committed)throw std::logic_error("Monthly removal mutable owners require a callback boundary");}
    }
    bool HasAnnual(std::string& error)const{
        if(stage!=MonthlyFinanceStage::Annual||!annual){error="Monthly finance has no active annual child";return false;}
        return true;
    }
    bool AnnualResult(bool result){if(annual->Stage()==AnnualMicroStage::Failed)stage=MonthlyFinanceStage::Failed;return result;}
};
MonthlyFinanceOperation::MonthlyFinanceOperation():impl_(std::make_unique<Impl>()){}
MonthlyFinanceOperation::~MonthlyFinanceOperation()=default;
std::unique_ptr<MonthlyFinanceOperation> MonthlyFinanceOperation::Begin(const CityModel& city,
    const SimulationState& state,const Random& random,const AnnualMicroRuntime& runtime,
    const DirtyRedrawRuntime& redraw,std::int16_t month)
{
    auto work=std::unique_ptr<MonthlyFinanceOperation>(new MonthlyFinanceOperation);auto& next=*work->impl_;
    next.city=city;next.state=state;next.random=random;next.runtime=runtime;next.redraw=redraw;next.month=month;return work;
}
MonthlyFinanceStage MonthlyFinanceOperation::Stage()const{return impl_->stage;}
std::int16_t& MonthlyFinanceOperation::Month(){impl_->Writable();return impl_->month;}
const std::int16_t& MonthlyFinanceOperation::Month()const{impl_->Readable();return impl_->month;}
CityModel& MonthlyFinanceOperation::City(){impl_->Writable();return impl_->annual?impl_->annual->City():impl_->city;}
SimulationState& MonthlyFinanceOperation::State(){impl_->Writable();return impl_->annual?impl_->annual->State():impl_->state;}
Random& MonthlyFinanceOperation::Streams(){impl_->Writable();return impl_->annual?impl_->annual->Streams():impl_->random;}
AnnualMicroRuntime& MonthlyFinanceOperation::Runtime(){impl_->Writable();return impl_->annual?impl_->annual->Runtime():impl_->runtime;}
DirtyRedrawRuntime& MonthlyFinanceOperation::Redraw(){impl_->Writable();return impl_->annual?impl_->annual->Redraw():impl_->redraw;}
const CityModel& MonthlyFinanceOperation::City()const{impl_->Readable();return impl_->annual?std::as_const(*impl_->annual).City():impl_->city;}
const SimulationState& MonthlyFinanceOperation::State()const{impl_->Readable();return impl_->annual?std::as_const(*impl_->annual).State():impl_->state;}
const Random& MonthlyFinanceOperation::Streams()const{impl_->Readable();return impl_->annual?std::as_const(*impl_->annual).Streams():impl_->random;}
const AnnualMicroRuntime& MonthlyFinanceOperation::Runtime()const{impl_->Readable();return impl_->annual?std::as_const(*impl_->annual).Runtime():impl_->runtime;}
const DirtyRedrawRuntime& MonthlyFinanceOperation::Redraw()const{impl_->Readable();return impl_->annual?std::as_const(*impl_->annual).Redraw():impl_->redraw;}
const MonthlyFinanceEffects& MonthlyFinanceOperation::Effects()const{return impl_->effects;}
bool MonthlyFinanceOperation::Advance(const std::optional<SettlementFactors>& factors,const NoticeInsertionInputs& notices,std::string& error)
{
    auto& next=*impl_;
    if(next.stage!=MonthlyFinanceStage::Ready){error="Monthly finance is not ready";return false;}
    if(next.cursor==Impl::Cursor::Start){
        if(next.state.settlementLatch!=0&&next.month==0){
            if(!factors){next.stage=MonthlyFinanceStage::Failed;error="Monthly finance settlement factors unavailable";return false;}
            for(unsigned i=0;i<16;++i){
                const int divisor=int((*factors)[i])*12;
                if(divisor!=0)next.state.treasury=Signed(static_cast<std::uint32_t>(next.state.treasury)+
                    static_cast<std::uint32_t>(next.state.accounts[i].accrual/divisor));
                next.state.accounts[i].accrual=0;
            }
            next.state.settlementLatch=0;next.effects.settled=true;
            next.stage=MonthlyFinanceStage::NeedsTitle;error.clear();return true;
        }
        next.cursor=Impl::Cursor::Ledger;
    }
    if(next.cursor==Impl::Cursor::AfterAnnual){
        next.cursor=Impl::Cursor::Ledger;
        if(next.state.treasury<0&&next.state.settings.automaticBudget!=0){
            next.stage=MonthlyFinanceStage::NeedsDisableAutoBudget;error.clear();return true;
        }
    }
    if(!UpdateMonthlyLedger(next.state,next.random,static_cast<unsigned>(next.month),notices,next.effects.ledger,error)){
        next.stage=MonthlyFinanceStage::Failed;return false;
    }
    next.stage=MonthlyFinanceStage::Complete;error.clear();return true;
}
bool MonthlyFinanceOperation::ResumeAfterCallback(std::string& error)
{
    auto& next=*impl_;
    switch(next.stage){
    case MonthlyFinanceStage::NeedsTitle:next.stage=MonthlyFinanceStage::NeedsAnnual;break;
    case MonthlyFinanceStage::NeedsDisableAutoBudget:next.state.settings.automaticBudget=0;next.stage=MonthlyFinanceStage::NeedsRefreshViews;break;
    case MonthlyFinanceStage::NeedsRefreshViews:next.stage=MonthlyFinanceStage::NeedsLowFundsMessage;break;
    case MonthlyFinanceStage::NeedsLowFundsMessage:next.stage=MonthlyFinanceStage::Ready;break;
    default:error="Monthly finance has no pending external callback";return false;
    }
    error.clear();return true;
}
bool MonthlyFinanceOperation::StartAnnual(AnnualMicroView view,std::string& error)
{
    auto& next=*impl_;
    if(next.stage!=MonthlyFinanceStage::NeedsAnnual){error="Monthly finance has no pending annual call";return false;}
    auto child=AnnualMicroOperation::Begin(next.city,next.state,next.random,next.runtime,next.redraw,view,error);
    if(!child)return false;
    next.annual=std::move(child);next.stage=MonthlyFinanceStage::Annual;error.clear();return true;
}
const AnnualMicroOperation* MonthlyFinanceOperation::Annual()const{return impl_->annual.get();}
bool MonthlyFinanceOperation::AdvanceAnnual(const std::optional<PlantRenewalCosts>& costs,const NoticeInsertionInputs& notices,std::string& error)
{
    if(!impl_->HasAnnual(error))return false;
    return impl_->AnnualResult(impl_->annual->Advance(costs,notices,error));
}
bool MonthlyFinanceOperation::ResumeAnnualAfterCallback(std::string& error)
{
    if(!impl_->HasAnnual(error))return false;
    return impl_->annual->ResumeAfterCallback(error);
}
bool MonthlyFinanceOperation::StartPlantRemoval(std::uint32_t receiverToken,std::uint16_t receiverZoom,
    const RemovalEnvironment& environment,const BuildingCatalog& catalog,const EntityDirtyTables& entities,std::string& error)
{
    if(!impl_->HasAnnual(error))return false;
    return impl_->annual->StartPlantRemoval(receiverToken,receiverZoom,environment,catalog,entities,error);
}
bool MonthlyFinanceOperation::AdvancePlantRemoval(const RemovalEnvironment& environment,const RemovalResources& resources,
    RemovalStepEffects& effects,std::string& error)
{
    if(!impl_->HasAnnual(error))return false;
    try{return impl_->AnnualResult(impl_->annual->AdvancePlantRemoval(environment,resources,effects,error));}
    catch(...){impl_->AnnualResult(false);throw;}
}
bool MonthlyFinanceOperation::ResumePlantAfterPresent(std::string& error)
{
    if(!impl_->HasAnnual(error))return false;
    return impl_->annual->ResumePlantAfterPresent(error);
}
bool MonthlyFinanceOperation::ResumePlantAfterFrontend(std::string& error)
{
    if(!impl_->HasAnnual(error))return false;
    return impl_->annual->ResumePlantAfterFrontend(error);
}
bool MonthlyFinanceOperation::StartNestedRemoval(AnnualMicroView v,std::uint16_t z,const RemovalEnvironment& env,const BuildingCatalog& c,const EntityDirtyTables& t,std::string& error)
{
    if(!impl_->HasAnnual(error))return false;
    return impl_->annual->StartNestedRemoval(v,z,env,c,t,error);
}
bool MonthlyFinanceOperation::FinishNestedRemoval(AnnualMicroView v,const RemovalEnvironment& env,const TerrainReconstructionTables& t,std::string& error)
{
    if(!impl_->HasAnnual(error))return false;
    return impl_->AnnualResult(impl_->annual->FinishNestedRemoval(v,env,t,error));
}
bool MonthlyFinanceOperation::ResumePlantAfterWait(std::string& error)
{
    if(!impl_->HasAnnual(error))return false;
    return impl_->annual->ResumePlantAfterWait(error);
}
bool MonthlyFinanceOperation::FinishPlantRemoval(std::string& error)
{
    if(!impl_->HasAnnual(error))return false;
    return impl_->AnnualResult(impl_->annual->FinishPlantRemoval(error));
}
bool MonthlyFinanceOperation::FinishAnnual(std::string& error)
{
    auto& next=*impl_;
    if(next.stage!=MonthlyFinanceStage::Annual||!next.annual||next.annual->Stage()!=AnnualMicroStage::Complete){error="Monthly finance annual child is not complete";return false;}
    if(!next.annual->Commit(next.city,next.state,next.random,next.runtime,next.redraw,next.effects.annual,error))return false;
    next.annual.reset();next.cursor=Impl::Cursor::AfterAnnual;next.stage=MonthlyFinanceStage::Ready;error.clear();return true;
}
bool MonthlyFinanceOperation::Commit(CityModel& city,SimulationState& state,Random& random,AnnualMicroRuntime& runtime,
    DirtyRedrawRuntime& redraw,std::int16_t& month,MonthlyFinanceEffects& effects,std::string& error)
{
    auto& next=*impl_;
    if(next.stage!=MonthlyFinanceStage::Complete){error="Monthly finance is not complete";return false;}
    city=std::move(next.city);state=std::move(next.state);random=next.random;runtime=std::move(next.runtime);
    redraw=next.redraw;month=next.month;effects=std::move(next.effects);next.stage=MonthlyFinanceStage::Committed;error.clear();return true;
}
}
