#include "sim/Regional.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <cfenv>
#include <cmath>
#include <limits>
#include <memory>
#include <utility>

namespace sc2k::sim {
namespace {
int SignedShort(std::uint16_t v){return v<32768?int(v):int(v)-65536;}
std::int32_t Signed(std::uint32_t v){return v<=0x7fffffffu?static_cast<std::int32_t>(v):-1-static_cast<std::int32_t>(0xffffffffu-v);}
std::uint32_t Truncate(double v)
{
    // Native truncating signed64 FISTP returns indefinite on masked invalid;
    // only EAX is consumed, so its low32 bits are zero.
    if(!std::isfinite(v)||v < -9223372036854775808.0||v >= 9223372036854775808.0)return 0;
    return static_cast<std::uint32_t>(static_cast<std::int64_t>(v));
}
std::uint32_t Change(std::uint32_t quantity,int factor,double coefficient)
{
    double value=static_cast<double>(quantity)*static_cast<double>(factor);
    value*=coefficient;return Truncate(value);
}
std::uint32_t Adjust(std::uint32_t quantity,std::uint32_t delta,std::uint32_t threshold)
{
    return quantity<=threshold?quantity+delta:quantity-delta;
}
int Ratio(std::uint32_t numerator,std::uint32_t denominator,double scale)
{
    if(denominator==0)return 0; // NaN/infinity -> native FISTP indefinite -> EAX0.
    double value=static_cast<double>(numerator)/static_cast<double>(denominator);
    value*=scale;return Signed(Truncate(value));
}
unsigned Classify(int ratio){return ratio<45?0u:ratio<60?1u:ratio<75?2u:3u;}
bool Notice(SimulationState& state,const RegionalNoticeInputs& inputs,unsigned id,std::uint8_t parameter,std::string& error)
{
    if(inputs.resourcesUnavailable!=0||inputs.suppressed!=0)return true;
    if(!inputs.priorities){error="Regional notice priorities are unavailable";return false;}
    const auto priority=(*inputs.priorities)[id];
    auto& notices=state.messages.notices;
    int position=6; // Native shifts slots5..0 into6..1; saved slots7/8 survive.
    while(position>0&&SignedShort(notices[position-1].words[1])<=priority){
        notices[position]=notices[position-1];--position;
    }
    notices[position]=NoticeRecord{{static_cast<std::uint16_t>(id),static_cast<std::uint16_t>(priority)},
                                  {parameter,0xff,0xff,0xff}};
    return true;
}
bool Remainder(Random& random,std::uint16_t control,int& remainder,const char* site,std::string& error)
{
    const int draw=random.Crt();const int divisor=SignedShort(control)*25;
    if(divisor==0){error=std::string("Regional native divisor is zero at ")+site;return false;}
    remainder=draw%divisor;return true;
}
}
bool UpdateRegionalState(SimulationState& state,Random& random,const RegionalNoticeInputs& inputs,std::string& error)
{
    static_assert(std::numeric_limits<double>::is_iec559&&std::numeric_limits<double>::digits==53);
    const auto tables=OriginalRegionalTables();
    if(!tables){error="Original regional tables are unavailable";return false;}
    if(state.regionalDemand.controlB>=tables->controlFactors.size()){
        error="Regional factor index is outside the verified original interval";return false;
    }
    if(std::fegetround()!=FE_TONEAREST){error="Regional updates require round-to-nearest floating point";return false;}
    auto candidate=std::make_unique<SimulationState>(state);Random next(random.State());
    auto& r=candidate->regionalDemand;const auto& k=tables->coefficients;
    r.quantityA=Adjust(r.quantityA,Change(r.quantityA,SignedShort(r.controlB),k[0]),5000000u);
    r.quantityB=Adjust(r.quantityB,Change(r.quantityB,tables->controlFactors[r.controlB],k[0]),3500000u);
    if(next.Crt()%10==0){
        const int ratio=Ratio(r.quantityB,r.quantityA+1u,k[1]);
        if(next.Crt()%5<2){
            int remainder;
            if(!Remainder(next,r.controlA,remainder,"00459552",error))return false;
            if(remainder<ratio){
                ++r.controlA;
                if(!Notice(*candidate,inputs,9,static_cast<std::uint8_t>(r.controlA),error))return false;
            }
            if(!Remainder(next,r.controlA,remainder,"00459583",error))return false;
            if(remainder>ratio){
                --r.controlA;
                if(r.controlA==0)r.controlA=1;
                else if(!Notice(*candidate,inputs,10,static_cast<std::uint8_t>(r.controlA),error))return false;
            }
        }
        if(next.Crt()%3==0){
            const auto control=Classify(ratio);
            if(r.controlB!=control){
                r.controlB=static_cast<std::uint16_t>(control);
                if(!Notice(*candidate,inputs,7,static_cast<std::uint8_t>(control),error))return false;
            }
        }
    }
    for(auto& n:r.neighbours){
        if(n.quantityA==0)continue;
        const int factor=SignedShort(r.controlB)+next.Crt()%3;
        const auto delta=Change(n.quantityA,factor,k[0]);
        n.quantityA=Adjust(n.quantityA,delta,5000000u);
        if(delta==0)n.quantityA+=next.Crt()&1;
        const int category=static_cast<int>(Classify(Ratio(n.quantityB,n.quantityA,k[1])));
        const int bFactor=tables->controlFactors[r.controlB]+next.Crt()%5-SignedShort(r.controlA)-category;
        n.quantityB=Adjust(n.quantityB,Change(n.quantityB,bFactor,k[0]),3500000u);
    }
    if((next.Crt()&63)==0){
        auto& n=r.neighbours[next.Crt()&3];
        n.quantityA=Truncate(static_cast<double>(n.quantityA)*k[2]);
        n.quantityB=Truncate(static_cast<double>(n.quantityB)*k[3]);
    }
    state=std::move(*candidate);random=next;error.clear();return true;
}
}
