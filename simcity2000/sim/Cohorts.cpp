#include "sim/Cohorts.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <algorithm>
#include <cfenv>
#include <cmath>
#include <limits>
#include <memory>
#include <utility>

namespace sc2k::sim {
namespace {
std::int32_t Signed(std::uint32_t v)
{
    return v<=0x7fffffffu?static_cast<std::int32_t>(v):-1-static_cast<std::int32_t>(0xffffffffu-v);
}
std::uint32_t Truncate(double value)
{
    // Original signed64 FISTP indefinite has zero low32 on masked invalid.
    if(!std::isfinite(value)||value < -9223372036854775808.0||value >= 9223372036854775808.0)return 0;
    return static_cast<std::uint32_t>(static_cast<std::int64_t>(value));
}
std::uint32_t Budget(int count,int divisor,std::int32_t rate,unsigned scale)
{
    const std::uint32_t product=static_cast<std::uint32_t>(count/divisor)*static_cast<std::uint32_t>(rate)*scale;
    return static_cast<std::uint32_t>(Signed(product)/100);
}
std::uint32_t Loss(std::uint32_t quota,Random& random)
{
    const int value=Signed(quota);
    return static_cast<std::uint32_t>(value/100)+static_cast<unsigned>(static_cast<int>(random.Crt()%100)<value%100);
}
bool Reconcile(SimulationState& state,Random& random,std::string& error)
{
    auto& period=*state.census.period;auto& cohorts=state.demographics.cohorts;
    if(period.decrease<period.increase){
        period.increase-=period.decrease;
        const auto chunk=(period.increase>>4)+1u;
        const auto insert=[&](unsigned i,unsigned supportA){
            const auto n=std::min(chunk,period.increase);
            cohorts[i].supportTotalB+=(65u-i)*n;
            cohorts[i].supportTotalA+=supportA*n;
            cohorts[i].population+=n;period.increase-=n;
        };
        while(period.increase!=0){
            for(unsigned i=4;i<8;++i)insert(i,90u-i);
            for(unsigned i=0;i<12&&period.increase!=0;++i)insert(i,i<3?17u+35u*i:90u-i);
        }
    }
    else if(period.decrease>period.increase){
        period.decrease-=period.increase;
        while(period.decrease!=0){
            // With no populations the native loop repeats forever and draws
            // no randomness. A sweep with populations but zero removals may
            // still make progress later through stochastic rounding.
            if(std::none_of(cohorts.begin(),cohorts.end(),[](const auto& c){return c.population!=0;})){
                error="Cohort removal exhausted all populations with a remaining decrease";return false;
            }
            const int sweepRemaining=Signed(period.decrease);
            for(auto& cohort:cohorts){
                if(period.decrease==0)break;
                const auto oldPopulation=cohort.population;if(oldPopulation==0)continue;
                const std::uint32_t denominator=period.decrease+state.census.population;
                double ratio=denominator==0?std::numeric_limits<double>::quiet_NaN():
                    static_cast<double>(sweepRemaining)/static_cast<double>(denominator);
                ratio*=static_cast<double>(oldPopulation);
                auto removed=Truncate(ratio);
                if(removed==0&&(random.Crt()&3)==0)removed=1;
                removed=std::min(removed,std::min(oldPopulation,period.decrease));
                if(removed==0)continue;
                const auto supportLoss=[&](std::uint32_t support){
                    double value=static_cast<double>(support)/static_cast<double>(oldPopulation);
                    value*=static_cast<double>(removed);return Truncate(value);
                };
                cohort.supportTotalB-=supportLoss(cohort.supportTotalB);
                cohort.supportTotalA-=supportLoss(cohort.supportTotalA);
                cohort.population-=removed;period.decrease-=removed;
            }
        }
    }
    return true;
}
}
bool UpdateCohortPopulation(SimulationState& state,Random& random,std::string& error)
{
    static_assert(std::numeric_limits<double>::is_iec559&&std::numeric_limits<double>::digits==53);
    // Native bypasses every other input, summary reset and draw on this path.
    if(state.census.population==0){state.demographics.cohorts={};error.clear();return true;}
    if(!state.census.period){error="Cohort updates require the current census period";return false;}
    if(std::fegetround()!=FE_TONEAREST){error="Cohort updates require round-to-nearest floating point";return false;}
    auto candidate=std::make_unique<SimulationState>(state);Random next(random.State());
    auto& s=*candidate;auto& d=s.demographics;auto& cohorts=d.cohorts;auto& period=*s.census.period;
    const auto childBudget=Budget(s.buildingTileCounts[0xd6],9,s.accounts[8].rate,15);
    const auto youngBudget=Budget(s.buildingTileCounts[0xd9],16,s.accounts[9].rate,50);
    auto birthBudget=Budget(s.buildingTileCounts[0xd1],9,s.accounts[7].rate,25);
    const auto policy=s.settings.policies;
    unsigned coefficient=(policy&0x200u)?90u:85u;
    if(policy&0x400u)coefficient+=5;
    if(policy&0x20u)coefficient+=5;
    if(policy&0x40u)birthBudget+=static_cast<std::uint32_t>(s.accounts[0].amount/400);
    for(unsigned i=1;i<20;++i){
        auto& cohort=cohorts[i];const auto n=cohort.population;if(n==0)continue;
        const int percent=Signed((cohort.supportTotalB/n)*100u)/static_cast<int>(5*i);
        if(percent>=100)continue;
        const std::uint32_t numerator=static_cast<std::uint32_t>(100-percent)*n;
        const auto loss=std::min(n,Loss(numerator/24u,next));
        if(loss==0)continue;
        const std::uint32_t productA=cohort.supportTotalA*loss,productB=cohort.supportTotalB*loss;
        cohort.supportTotalA-=std::min(cohort.supportTotalA,productA/n);
        cohort.supportTotalB-=productB/n;
        cohort.population-=loss;period.increase+=loss;
    }
    const std::uint32_t denominator=s.census.scanTotals[7]*10u+s.census.population+1u;
    if(denominator==0){error="Cohort native divisor is zero at 00459DA6";return false;}
    auto pollution=s.statistics.pollution/denominator;
    if(Signed(pollution)>3)pollution=3;
    for(unsigned i=19;i>0;--i){
        auto& source=cohorts[i-1];auto& dest=cohorts[i];const auto n=source.population;if(n==0)continue;
        const auto moved=std::min(n,n/60u+static_cast<unsigned>(next.Crt()%60u<n%60u));
        if(moved==0)continue;
        const std::uint32_t productA=source.supportTotalA*moved;
        auto supportA=productA/n;source.supportTotalA-=supportA;
        if(i<3)supportA+=std::min(childBudget,moved)*35u;
        else if(i==3){const std::uint32_t extra=std::min(youngBudget,moved)*supportA;supportA+=(extra/moved)>>1;}
        if((policy&0x100u)==0)supportA-=moved;
        dest.supportTotalA+=supportA;
        const std::uint32_t productB=source.supportTotalB*moved;
        const auto supportB=productB/n;source.supportTotalB-=supportB;dest.supportTotalB+=supportB-pollution;
        source.population-=moved;dest.population+=moved;
    }
    std::uint32_t birthPopulation=0;for(unsigned i=4;i<=8;++i)birthPopulation+=cohorts[i].population;
    auto births=static_cast<std::uint32_t>(Signed(birthPopulation)/300);
    // Original compares against the reused pollution local, not births*300.
    const std::uint32_t threshold=birthPopulation-pollution*300u;
    if(static_cast<int>(next.Crt()%300)<Signed(threshold))++births;
    if(births!=0){
        cohorts[0].supportTotalB+=births*35u+(coefficient-35u)*std::min(birthBudget,births);
        const std::uint32_t product=births*d.selectedSupportAverageB;
        cohorts[0].supportTotalA+=product/5u;
        cohorts[0].population+=births;period.decrease+=births;
    }
    if(!Reconcile(s,next,error))return false;
    d.selectedPopulationPercent=d.selectedSupportAverageB=d.selectedSupportAverageA=0;
    for(unsigned i=4;i<=10;++i){
        d.selectedPopulationPercent+=cohorts[i].population;
        d.selectedSupportAverageB+=cohorts[i].supportTotalA;
        d.selectedSupportAverageA+=cohorts[i].supportTotalB;
    }
    if(d.selectedPopulationPercent!=0){
        d.selectedSupportAverageA/=d.selectedPopulationPercent;
        d.selectedSupportAverageB/=d.selectedPopulationPercent;
        const auto divisor=s.census.population+1u;
        if(divisor==0){error="Cohort native divisor is zero at 0045A249";return false;}
        d.selectedPopulationPercent=(d.selectedPopulationPercent*100u)/divisor;
    }
    state=std::move(s);random=next;error.clear();return true;
}
}
