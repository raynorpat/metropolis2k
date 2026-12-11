#include "sim/Industry.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <algorithm>
#include <array>
#include <cfenv>
#include <limits>
#include <memory>
#include <utility>

namespace sc2k::sim {
namespace {
std::int32_t Signed(std::uint32_t v)
{
    return v<=0x7fffffffu?static_cast<std::int32_t>(v):-1-static_cast<std::int32_t>(0xffffffffu-v);
}
std::int16_t Short(std::uint32_t v)
{
    const auto low=v&65535u;
    return static_cast<std::int16_t>(low<32768u?int(low):int(low)-65536);
}
void Scale(std::uint32_t& weight,double coefficient)
{
    // FILD signed32, FMUL binary64 at the observed53-bit precision, __ftol.
    // The verified coefficients keep all signed32 inputs within signed64.
    const double value=static_cast<double>(Signed(weight))*coefficient;
    weight=static_cast<std::uint32_t>(static_cast<std::int64_t>(value));
}
std::uint32_t Allocation(std::uint32_t quota,Random& random)
{
    const int value=Signed(quota),whole=value/100,remainder=value%100;
    const bool extra=static_cast<int>(random.Crt()%100)<remainder;
    return static_cast<std::uint32_t>(whole)+static_cast<unsigned>(extra);
}
}
bool UpdateIndustryState(SimulationState& state,Random& random,
                         std::int16_t baseYear,std::int16_t elapsedYears,std::string& error)
{
    static_assert(std::numeric_limits<double>::is_iec559&&std::numeric_limits<double>::digits==53);
    const auto tables=OriginalIndustryTables();
    if(!tables){error="Original industry tables are unavailable";return false;}
    if(!state.census.period){error="Industry updates require the current census period";return false;}
    // The original performs these signed divisions separately, not on the sum.
    const int bucket=(int(baseYear)-1900)/50+int(elapsedYears)/50;
    if(bucket<0){error="Industry calendar row is outside the verified original interval";return false;}
    if(std::fegetround()!=FE_TONEAREST){error="Industry updates require round-to-nearest floating point";return false;}
    const auto sector=state.census.period->sectorUnits[2];
    if(sector==0xffffffffu){error="Industry native divisor is zero at 00459B28";return false;}
    auto candidate=std::make_unique<SimulationState>(state);Random next(random.State());
    auto& industries=candidate->industries;
    std::array<std::uint32_t,11> targets{},weights{};
    std::uint32_t oldTotal=0,desiredTotal=0;
    const int remainder=int(elapsedYears)%50;
    for(unsigned i=0;i<11;++i){
        if(bucket>=4)targets[i]=tables->targets[44+i];
        else {
            const auto row=static_cast<unsigned>(bucket)*11+i;
            const std::uint32_t sum=tables->targets[row]*static_cast<std::uint32_t>(50-remainder)+
                tables->targets[row+11]*static_cast<std::uint32_t>(remainder);
            targets[i]=sum/50u; // Low32 products followed by unsigned DIV.
        }
        oldTotal+=industries[i].quantity;
    }
    const auto& k=tables->coefficients;
    for(unsigned i=0;i<11;++i){
        unsigned draws=0;for(unsigned n=0;n<4;++n)draws+=next.Feedback(128);
        const auto weighted=Signed(draws*targets[i])/256;
        const auto score=(weighted+3*int(industries[i].smoothedDemand))/4;
        industries[i].smoothedDemand=Short(static_cast<std::uint32_t>(score));
        weights[i]=static_cast<std::uint32_t>(industries[i].smoothedDemand);
        // Native modifies earlier weights again on each iteration. Future-slot
        // reads have no dataflow to outputs: their own score overwrites them
        // before their tax/subtotal step. Explicit zero initialization avoids
        // importing the native parent's uninitialized stack reads.
        if(candidate->settings.policies&0x80000u)
            for(unsigned j:{0u,1u,2u,5u})Scale(weights[j],k[0]);
        if(candidate->census.period->increase!=0)Scale(weights[4],k[1]);
        const auto support=candidate->demographics.selectedSupportAverageA;
        if(support>130){Scale(weights[6],k[2]);Scale(weights[9],k[2]);}
        else if(support>100)for(unsigned j:{2u,5u,7u,8u,6u,9u})Scale(weights[j],k[1]);
        else if(support<60){Scale(weights[6],k[3]);Scale(weights[9],k[3]);}
        weights[i]-=static_cast<std::uint32_t>(industries[i].taxRatePercent);
        if(Signed(weights[i])>0)desiredTotal+=weights[i];else weights[i]=0;
    }
    if(oldTotal>sector){
        const std::uint32_t percent=(oldTotal-sector)*100u;
        for(auto& industry:industries){
            const std::uint32_t numerator=percent*industry.quantity;
            industry.quantity-=Allocation(numerator/oldTotal,next);
        }
    }
    else if(desiredTotal!=0){
        const std::uint32_t percent=(sector-oldTotal)*100u;
        for(unsigned i=0;i<11;++i)if(weights[i]!=0){
            const std::uint32_t numerator=percent*weights[i];
            industries[i].quantity+=Allocation(numerator/desiredTotal,next);
        }
    }
    const auto divisor=sector+1u;
    std::uint32_t dirty=0,maximum=0;
    for(unsigned i:{0u,1u,2u,5u})dirty+=industries[i].quantity;
    const int dirtyShare=Signed((dirty*100u)/divisor);
    candidate->feedback.pollutionIndustryModifier=dirtyShare<20?-1:Short(static_cast<std::uint32_t>((dirtyShare-20)/30));
    for(const auto& industry:industries){
        const std::uint32_t numerator=industry.quantity*100u;
        maximum=std::max(maximum,numerator/divisor);
    }
    const int peak=Signed(maximum);
    candidate->feedback.industryPeakModifier=peak<20?0:Short(static_cast<std::uint32_t>((peak-20)/5));
    state=std::move(*candidate);random=next;error.clear();return true;
}
}
