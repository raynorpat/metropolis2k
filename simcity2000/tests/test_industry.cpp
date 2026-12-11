#include "sim/Industry.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <cfenv>
#include <cstdio>
#include <memory>
#include <string>

#define CHECK(c) do {if(!(c)){std::fprintf(stderr,"FAIL industry:%d: %s\n",__LINE__,#c);return 1;}}while(0)
namespace {
using namespace sc2k::sim;
struct Calendar { std::int16_t base=1950,elapsed=34; };
Calendar Fixture(SimulationState& s,Random& random,unsigned c)
{
    Calendar calendar;s.census.period.emplace();s.census.period->sectorUnits[2]=500;
    s.demographics.selectedSupportAverageB=80;
    for(unsigned i=0;i<11;++i)s.industries[i]={static_cast<std::int16_t>(25+i*3),7,11+i*3};
    s.feedback.pollutionIndustryModifier=0x7ace;s.feedback.industryPeakModifier=0x1357;
    s.treasury=-99;RandomState rng{0x12345678,1,1};
    if(c==1)s.census.period->sectorUnits[2]=286;
    else if(c==2)s.census.period->sectorUnits[2]=143;
    else if(c==3)s.census.period->sectorUnits[2]=0;
    else if(c==4){for(auto& i:s.industries)i.quantity=0;s.census.period->sectorUnits[2]=0;}
    else if(c==5)for(auto& i:s.industries){i.smoothedDemand=0;i.taxRatePercent=32767;}
    else if(c==6)for(auto& i:s.industries)i.smoothedDemand=i.taxRatePercent=-32768;
    else if(c==7){for(auto& i:s.industries)i.smoothedDemand=i.taxRatePercent=0;rng.feedback=0;}
    else if(c==8)rng.feedback=65535;
    else if(c==9)rng.feedback=0x8000;
    else if(c>=10&&c<=25){const Calendar dates[]={{1900,0},{1900,49},{1900,50},{1950,0},{1950,49},{1950,50},{2000,49},{2050,49},{2050,50},{2100,0},{2150,0},{1899,0},{1900,-1},{1900,-49},{1950,-49},{1950,-1}};calendar=dates[c-10];}
    else if(c==26)s.settings.policies=0x80000;
    else if(c==27)s.census.period->increase=1;
    else if(c>=28&&c<=35){const unsigned support[]={0,59,60,100,101,130,131,0xffffffffu};s.demographics.selectedSupportAverageB=support[c-28];}
    else if(c==36||c==37){s.settings.policies=0x80000;s.census.period->increase=1;s.demographics.selectedSupportAverageB=c==36?131:101;}
    else if(c==38){for(auto& i:s.industries)i.quantity=0;s.industries[0].quantity=0xffffffffu;s.industries[1].quantity=1;}
    else if(c==39){for(auto& i:s.industries)i.quantity=0xffffffffu;s.census.period->sectorUnits[2]=0;}
    else if(c==40){for(auto& i:s.industries)i.quantity=0;s.census.period->sectorUnits[2]=0xfffffffeu;}
    else if(c==41)s.census.period->sectorUnits[2]=0xffffffffu;
    else if(c==42){for(auto& i:s.industries){i.smoothedDemand=32767;i.taxRatePercent=-32768;}s.demographics.selectedSupportAverageB=131;}
    else if(c==43)for(auto& i:s.industries){i.smoothedDemand=-32768;i.taxRatePercent=32767;}
    else if(c==44)for(auto& i:s.industries)i.quantity=0;
    else if(c==45)calendar={32767,32767};
    else if(c==46)calendar={1900,199};
    else if(c==47)calendar={1900,200};
    else if(c==48){rng.crt=0xf01bf641;rng.feedback=0x1234;}
    else if(c==49){s.census.period->increase=0xffffffffu;s.settings.policies=0x80000;s.demographics.selectedSupportAverageB=130;rng.feedback=0x1234;}
    random=Random(rng);return calendar;
}
unsigned Fingerprint(const SimulationState& s,const Random& random)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){while(n--){h=(h^(v&255))*16777619u;v>>=8;}};
    for(const auto& i:s.industries)add(i.smoothedDemand,2);
    for(const auto& i:s.industries)add(i.taxRatePercent,2);
    for(const auto& i:s.industries)add(i.quantity,4);
    add(s.feedback.pollutionIndustryModifier,2);add(s.feedback.industryPeakModifier,2);
    add(random.State().crt,4);add(random.State().feedback,4);return h;
}
int NativeCases()
{
#ifdef SC2K_DEMO_DIR
    // Literal fingerprints of the independently executed native100-byte outputs.
    const unsigned expected[]={0x50A15483u,0xF5B5085Eu,0x394B0925u,0x6212EDE8u,0x6212EDE8u,0x4D52EE8Du,0xF6F8EC93u,0x2E5C5F4Eu,0x5CD258E0u,0x93C7864Au,
        0x1BA5180Au,0x27537983u,0x27537983u,0x27537983u,0x92ECCC99u,0x2FBF95E1u,0x09ABBB3Cu,0xF62F76B9u,0xFE944D6Bu,0xFE944D6Bu,
        0xFE944D6Bu,0x1BA5180Au,0x1F168D3Du,0xBDFC1BC7u,0xC4F7B84Fu,0x09AFEA1Eu,0xE52033D2u,0xC785AA23u,0xB6A88DACu,0xB6A88DACu,
        0x50A15483u,0x50A15483u,0x7A283343u,0x7A283343u,0x11360CCAu,0x11360CCAu,0x0108BA9Au,0xE37C89BDu,0x9E6B0A25u,0xBA4F7014u,
        0x45CFB8C7u,0u,0xA1472D7Fu,0xCBE4AA65u,0x78E16C89u,0xFE944D6Bu,0xF62F76B9u,0xFE944D6Bu,0x3CBAD910u,0x2318E1D1u};
    for(unsigned c=0;c<50;++c){
        auto s=std::make_unique<SimulationState>();Random r;const auto date=Fixture(*s,r,c);
        const auto before=Fingerprint(*s,r);std::string error;
        const bool ok=UpdateIndustryState(*s,r,date.base,date.elapsed,error);
        if(c==41){CHECK(!ok);CHECK(!error.empty());CHECK(Fingerprint(*s,r)==before);}
        else {CHECK(ok);CHECK(error.empty());if(Fingerprint(*s,r)!=expected[c]){std::fprintf(stderr,"case%u: %08X != %08X\n",c,Fingerprint(*s,r),expected[c]);return 1;}}
        CHECK(s->treasury==-99);CHECK(r.State().game==0x12345678);
        CHECK(s->census.period->sectorUnits[2]==(c==41?0xffffffffu:c==40?0xfffffffeu:c==1?286:c==2?143:c==3||c==4||c==39?0:500));
    }
#else
    auto s=std::make_unique<SimulationState>();Random r;const auto date=Fixture(*s,r,0);const auto before=Fingerprint(*s,r);std::string error;
    CHECK(!UpdateIndustryState(*s,r,date.base,date.elapsed,error));CHECK(!error.empty());CHECK(Fingerprint(*s,r)==before);
#endif
    return 0;
}
int RejectedInputs()
{
    auto s=std::make_unique<SimulationState>();Random r;Fixture(*s,r,36);const auto before=Fingerprint(*s,r);std::string error;
    CHECK(!UpdateIndustryState(*s,r,0,0,error));CHECK(!error.empty());CHECK(Fingerprint(*s,r)==before);
    s->census.period.reset();CHECK(!UpdateIndustryState(*s,r,1950,34,error));CHECK(!error.empty());CHECK(Fingerprint(*s,r)==before);
    Fixture(*s,r,36);const auto old=std::fegetround();CHECK(std::fesetround(FE_UPWARD)==0);
    const bool ok=UpdateIndustryState(*s,r,1950,34,error);CHECK(std::fesetround(old)==0);
    CHECK(!ok);CHECK(!error.empty());CHECK(Fingerprint(*s,r)==before);return 0;
}
}
int main(){return NativeCases()||RejectedInputs();}
