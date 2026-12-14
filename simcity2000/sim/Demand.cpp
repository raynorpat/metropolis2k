#include "sim/Demand.h"
#include "sim/Population.h"
#include "sim/SimulationState.h"
#include <algorithm>
#include <cfenv>
#include <cmath>
#include <limits>
#include <memory>
#include <utility>

namespace sc2k::sim {
namespace {
std::int32_t Signed(std::uint32_t value)
{
    return value<=0x7fffffffu ? static_cast<std::int32_t>(value) :
        -1-static_cast<std::int32_t>(0xffffffffu-value);
}
int SignedShort(std::uint16_t value){return value<32768 ? int(value) : int(value)-65536;}

std::uint16_t TruncateLowWord(double value)
{
    // Native __ftol uses truncating FISTP signed64. Its masked invalid result
    // is 8000000000000000; only AX is consumed here, so its low word is zero.
    if(!std::isfinite(value) || value < -9223372036854775808.0 || value >= 9223372036854775808.0)
        return 0;
    return static_cast<std::uint16_t>(static_cast<std::int64_t>(value));
}
}

bool FinalizeCensusAndDemand(SimulationState& state,std::string& error)
{
    static_assert(std::numeric_limits<double>::is_iec559 && std::numeric_limits<double>::digits==53);
    const auto tables=OriginalDemandTables();
    if(!tables || !state.utilities){error="Demand requires original tables and utility state";return false;}
    if(state.controls.difficulty>=tables->industryFactors.size()){
        error="Demand difficulty index is outside the verified original interval";return false;
    }
    if(std::fegetround()!=FE_TONEAREST){error="Demand requires round-to-nearest floating point";return false;}
    const auto policy=state.settings.policies;
    std::array<std::uint32_t,3> indices{};
    for(unsigned i=0;i<3;++i)indices[i]=static_cast<std::uint32_t>(state.accounts[i].rate);
    if(policy&0x2)++indices[0];
    if(policy&0x4000)--indices[0];
    if(policy&0x1)++indices[1];
    for(unsigned bit:{0x1000u,0x8000u,0x40000u})if(policy&bit)--indices[1];
    if(policy&0x2000)--indices[2];
    if(policy&0x80000)++indices[2];
    for(auto& index:indices){
        if(Signed(index)<0)index=0;
        if(index>=tables->taxResponse.size()){
            error="Demand tax index is outside the verified original interval";return false;
        }
    }
    auto candidate=std::make_unique<SimulationState>(state);
    FinalizeCensus(*candidate);
    const auto& sector=candidate->census.period->sectorUnits;
    const auto& counts=state.buildingTileCounts;
    const auto& coefficient=tables->coefficients;
    std::uint64_t jobs=0;
    for(unsigned i=3;i<=6;++i)jobs+=state.census.scanTotals[i];
    const double jobTotal=static_cast<double>(jobs);
    const double divisor=jobTotal+coefficient[0];
    const double ratio=static_cast<double>(Signed(state.regionalDemand.previousSectorTotal))/divisor;
    candidate->regionalDemand.previousSectorTotal=sector[0];
    std::array<double,3> target{};
    target[0]=jobTotal+static_cast<double>(Signed(sector[0])/50);
    target[1]=static_cast<double>(candidate->census.population+50000u)*coefficient[1];
    target[1]*=ratio;
    target[1]*=static_cast<double>(sector[2]);
    target[2]=static_cast<double>(state.feedback.industryPeakModifier)*coefficient[2];
    target[2]+=tables->industryFactors[state.controls.difficulty];
    target[2]*=ratio;
    target[2]*=static_cast<double>(sector[2]);
    if(target[2]<coefficient[3])target[2]=15.0;
    const int residential=(counts[0xd5]/3+counts[0xd7]+counts[0xda]+10+counts[0xf8])*150;
    target[0]=std::min(target[0],static_cast<double>(residential));
    target[0]=std::min(target[0],static_cast<double>(sector[1]*4u+500u));
    const int commercial=((counts[0xdd]+counts[0xde]+state.utilities->markedTransportTiles)/5+1)*1500;
    target[1]=std::min(target[1],static_cast<double>(commercial));
    const int industrial=(counts[0xe0]+1+state.native004B2FF0)*1500;
    target[2]=std::min(target[2],static_cast<double>(industrial));
    for(unsigned i=0;i<3;++i){
        const auto supplement=Signed(state.feedback.native004B20C4)/(i==0 ? 6 : 12);
        const auto amount=sector[i]*10u+static_cast<std::uint32_t>(supplement);
        candidate->accounts[i].amount=Signed(amount);
        const auto denominator=sector[i]+1u;
        std::uint16_t delta=0;
        // Zero denominator yields NaN/infinity and masked FISTP indefinite in
        // the original. Avoid host FP exception dependence while retaining AX.
        if(denominator!=0){
            double change=target[i]/static_cast<double>(denominator);
            change-=coefficient[0];
            change*=coefficient[4];
            change+=tables->taxResponse[indices[i]];
            delta=TruncateLowWord(change);
        }
        const auto wrapped=static_cast<std::uint16_t>(delta+static_cast<std::uint16_t>(state.census.demand[i]));
        candidate->census.demand[i]=static_cast<std::int16_t>(std::clamp(SignedShort(wrapped),-2000,2000));
    }
    state=std::move(*candidate);error.clear();return true;
}
}
