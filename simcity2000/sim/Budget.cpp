#include "sim/Budget.h"
#include "sim/MonthlyLedger.h"
#include "sim/Availability.h"
#include <algorithm>
#include <climits>
#include <string>

namespace sc2k::sim {
namespace {
// 0045A77C prices the live inventory for credit, independently of MISC9.
// The demo indexes different prices here than it does at construction.
std::uint32_t CreditBase(const SimulationState& s)
{
    const auto& counts=s.buildingTileCounts;
    std::uint32_t value=0u-std::int16_t(s.support.native004B301C);
    for (int id=14;id<112;++id) {
        const int price=id<29 ? 2 : id<44 ? 10 : id<63 ? 25 : id<81 ? 15 : id<108 ? 100 : 250;
        value+=counts[id]*price;
    }
    struct Asset { int id,tiles,price; };
    constexpr Asset assets[]={
        {198,1,4000},{199,1,400},{200,1,6600},{201,16,6600},{202,16,2000},
        {203,16,15000},{204,16,100},{205,16,1300},{206,16,28000},{207,16,40000},
        {209,9,500},{210,9,500},{211,9,500},{212,9,1000},{213,9,150},{214,9,250},
        {215,16,3000},{216,16,3000},{217,16,1000},{218,16,5000},{220,1,100},
        {233,1,250},{235,4,250},{236,4,250},{237,4,500},{244,9,500},{245,4,500},
        {248,9,1000},{250,9,1000},{251,16,100000},{252,16,120000},{253,16,150000},{254,16,200000}
    };
    for (const auto& a:assets) value+=(counts[a.id]/a.tiles)*a.price;
    for (int id:{221,222,225,228,229,230,234,238,246}) value+=counts[id]*250;
    for (int id:{223,224,227,240,242}) value+=counts[id]*150;
    return value;
}
}

BudgetDraft::BudgetDraft(const SimulationState& state)
    :draft_(std::make_unique<SimulationState>(state)),creditBase_(CreditBase(state)) {}

bool BudgetDraft::SetRate(unsigned account,int percent)
{
    auto& s=*draft_;
    if (account>=16 || account==3 || account==4 || percent<0 || percent>(account<3 ? 20 : 100)) return false;
    auto& rate=s.accounts[account].rate;
    if (rate==percent) return true;
    if (account==2) {
        // 00464701 shifts each industry and recomputes the displayed aggregate.
        const auto delta=std::int64_t(percent)-rate;
        int sum=0;
        for (auto& i:s.industries) {
            i.taxRatePercent=short(std::clamp<std::int64_t>(i.taxRatePercent+delta,0,20));
            sum+=i.taxRatePercent;
        }
        rate=(sum+6)/11;
    } else rate=percent;
    return true;
}

// 00461ECE and 004239DD apply the click to all sectors while Alt is held.
bool BudgetDraft::SetIndustryTax(int index,int rate,bool all)
{
    auto& s=*draft_;
    if (index<0 || index>=int(s.industries.size()) || rate<0 || rate>20) return false;
    int sum=0;
    for (int i=0;i<int(s.industries.size());++i) {
        auto& tax=s.industries[i].taxRatePercent;
        if (all || i==index) tax=short(rate);
        sum+=tax;
    }
    s.accounts[2].rate=(sum+6)/11;
    return true;
}

bool BudgetDraft::SetPolicies(std::uint32_t mask)
{
    auto& s=*draft_;
    if (mask>>20) return false;
    s.settings.policies=(s.settings.policies&~0xfffffu)|mask;
    std::uint32_t amount=0;
    for (unsigned i=0;i<20;++i)
        if (mask&(1u<<i)) amount+=std::uint32_t(OrdinanceAmount(s,i));
    s.accounts[3].amount=std::int32_t(amount);
    return true;
}

int BudgetDraft::NextRate() const { return std::int16_t(draft_->regionalDemand.controlA+1); }

// 00415976 checks the credit ratio before 0046440D offers the bond.
bool BudgetDraft::CanIssue() const
{
    const auto& s=*draft_;
    const auto base=creditBase_+1u;
    return base && s.bondCount<s.bondInterestRates.size() &&
        std::int16_t(s.bondCount*2500u/base)<6 && s.treasury<=INT_MAX-10000;
}

bool BudgetDraft::Issue()
{
    if (!CanIssue()) return false;
    auto& s=*draft_;
    issued_=true;
    s.bondInterestRates[s.bondCount++]=short(NextRate());
    s.treasury+=10000;
    UpdateDebt();
    return true;
}

bool BudgetDraft::Repay()
{
    auto& s=*draft_;
    if (!s.bondCount || s.bondCount>s.bondInterestRates.size() || s.treasury<10000) return false;
    for (unsigned i=1;i<s.bondCount;++i) s.bondInterestRates[i-1]=s.bondInterestRates[i];
    --s.bondCount;
    s.treasury-=10000;
    UpdateDebt();
    return true;
}

void BudgetDraft::UpdateDebt()
{
    auto& s=*draft_;
    s.bondInterestRateSum=0;
    for (unsigned i=0;i<s.bondCount;++i) s.bondInterestRateSum+=s.bondInterestRates[i];
    s.accounts[4].amount=int(s.bondCount);
    s.accounts[4].rate=s.bondCount ? std::int32_t(std::uint32_t(s.bondInterestRateSum)*10000u)/int(s.bondCount) : 0;
}

bool BudgetDraft::Apply(SimulationState& target) const
{
    const auto& s=*draft_;
    if (s.settings.policies!=target.settings.policies) {
        auto next=std::make_unique<SimulationState>(target);
        next->settings.policies=s.settings.policies;
        AvailabilityRefreshEffects effects;
        std::string error;
        if (!RefreshAvailability(*next,OriginalAvailabilityMasks(),effects,error)) return false;
        target.availability=next->availability;
        target.settings.policies=s.settings.policies;
    }
    if (issued_) target.support.native004B30D0=creditBase_;
    target.accounts=s.accounts;
    target.industries=s.industries;
    target.treasury=s.treasury;
    target.bondCount=s.bondCount;
    target.bondInterestRates=s.bondInterestRates;
    target.bondInterestRateSum=s.bondInterestRateSum;
    return true;
}

BudgetDraft::Estimate BudgetDraft::Forecast(unsigned month) const
{
    Estimate result;
    const auto factors=OriginalSettlementFactors();
    if (!factors || month>=12) return result;
    for (unsigned i=0;i<16;++i) {
        const auto& a=draft_->accounts[i];
        const int factor=(*factors)[i];
        if (!factor) continue;
        const std::uint32_t product=std::uint32_t(a.amount)*std::uint32_t(a.rate);
        const auto projected=draft_->settlementLatch ? product*12 : product*(11-month)+a.accrual;
        result.accrued+=std::int64_t(a.accrual)/factor;
        result.projected+=std::int64_t(std::int32_t(projected))/factor;
    }
    result.accrued/=12;
    result.projected/=12;
    return result;
}
}
