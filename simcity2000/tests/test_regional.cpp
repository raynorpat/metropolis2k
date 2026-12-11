#include "sim/Regional.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <cfenv>
#include <cstdio>
#include <memory>
#include <string>

#define CHECK(c) do {if(!(c)){std::fprintf(stderr,"FAIL regional:%d: %s\n",__LINE__,#c);return 1;}}while(0)
namespace {
using namespace sc2k::sim;
unsigned Fixture(SimulationState& s,unsigned v)
{
    const unsigned c=((v>=53&&v<=55)||v==113||v==114)?27:v;
    auto& r=s.regionalDemand;r.quantityA=10000;r.quantityB=10000;r.controlA=1;r.controlB=0;
    const unsigned a[]={10000,20000,0,5000001},b[]={3000,5000,98765,3500001};
    for(unsigned i=0;i<4;++i){r.neighbours[i].quantityA=a[i];r.neighbours[i].quantityB=b[i];r.neighbours[i].quantityC=0xdeadbeef;r.neighbours[i].kind=123;}
    r.previousSectorTotal=987654;s.treasury=-99;
    for(unsigned i=0;i<9;++i){auto& n=s.messages.notices[i];n.words={static_cast<std::uint16_t>(100+i),static_cast<std::uint16_t>((8-i)*3)};n.bytes={static_cast<std::uint8_t>(50+i),0,1,2};}
    unsigned seed=1;
    if(c==1){r.quantityA=r.quantityB=0;for(auto& n:r.neighbours)n.quantityA=n.quantityB=0;}
    else if(c>=2&&c<=7){const unsigned x[]={4999999,5000000,5000001,4999999,5000000,5000001},y[]={3499999,3500000,3500001,3500001,3500000,3499999};r.quantityA=x[c-2];r.quantityB=y[c-2];r.controlB=1;}
    else if(c>=8&&c<=39){seed=c-8;r.controlB=(c-8)%4;r.controlA=2;r.quantityA=10000+(c-8)*7;r.quantityB=(c-8)*100000;const unsigned x[]={1,999,5000000,5000001},y[]={1,3499999,3500000,3500001};for(unsigned i=0;i<4;++i){r.neighbours[i].quantityA=x[i];r.neighbours[i].quantityB=y[i];}}
    else if(c>=40&&c<=47){seed=9;
        if(c==42){r.quantityA=r.quantityB=0xffffffff;r.controlB=3;}
        if(c==43)r.controlA=0;
        if(c==44)r.controlA=65535;
        if(c==45)r.controlA=32767;
        if(c==46)for(auto& n:r.neighbours)n.quantityA=n.quantityB=0xffffffff;
        if(c==47)for(auto& n:r.neighbours){n.quantityA=1;n.quantityB=0;}
    }
    else if(c>=48&&c<=52){seed=19;
        if(c==48){r.controlA=2;r.quantityB=0;}
        if(c==49){r.controlA=1;r.quantityB=0;}
        if(c==50)r.controlA=0;
        if(c==51)r.controlA=65535;
        if(c==52)r.controlA=32767;
    }
    else if(c==112)seed=43;
    else if(c>=56&&c<112){seed=c-24;r.controlB=c%4;r.controlA=2;}
    return seed;
}
RegionalNoticeInputs Inputs(unsigned v)
{
    NoticePriorities p{};
    for(unsigned i=0;i<64;++i)p[i]=static_cast<std::int16_t>(int((i*3)%17)-8);
    if(v==53)p[7]=p[9]=p[10]=32767;
    if(v==113)p[9]=9;
    if(v==114)p[9]=-32768;
    return RegionalNoticeInputs{p,(v==40||v==54)?1u:0u,(v==41||v==55)?1u:0u};
}
unsigned Fingerprint(const SimulationState& s,const Random& random)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){while(n--){h=(h^(v&255u))*16777619u;v>>=8;}};
    const auto& r=s.regionalDemand;add(r.quantityA,4);add(r.quantityB,4);add(r.controlA,2);add(r.controlB,2);
    for(const auto& n:r.neighbours)add(n.quantityA,4);for(const auto& n:r.neighbours)add(n.quantityB,4);
    add(random.State().crt,4);
    for(const auto& n:s.messages.notices){for(auto w:n.words)add(w,2);for(auto b:n.bytes)add(b,1);}
    return h;
}
int NativeCases()
{
#ifdef SC2K_DEMO_DIR
    const unsigned expected[]={
        0x1293ea99u,0x9876fe4fu,0x67b7f42bu,0xaee96ef2u,0x5eae7e64u,0xb13c9881u,0xaee96ef2u,0xad4f4566u,0x669f013fu,0x290d2d13u,
        0x2820da37u,0x322c085cu,0x4c5107d3u,0x36ed5242u,0xf6c64597u,0x2407edd8u,0x9a10065fu,0xb7321c38u,0x520fff72u,0x00911d34u,
        0x0fd1d6d7u,0xa137f62bu,0xfe3dcd85u,0x9e410114u,0x84cbc918u,0x99eb51c7u,0x29ba829eu,0x66c058deu,0xe6260df9u,0xe6322336u,
        0xcfc38454u,0x2741a94au,0xf81d9526u,0xa63fa36bu,0xdc604bcau,0x13805beau,0x3cba126du,0xd71aa65au,0x2ddf651au,0x4dc6f883u,
        0xc7c7e627u,0xc7c7e627u,0xeabb7ee6u,0xcb56ab99u,0x87b8c2b0u,0xc5087b84u,0x88dc4fc2u,0xc777d113u,0x4978742fu,0xbc53e3e9u,
        0u,0u,0xdca1f8beu,0x44a853deu,0x926580dau,0x926580dau,0x801d48cbu,0x07768c6cu,0xd5519e5au,0xbb3459bcu,
        0xc6a24cb5u,0x984f51cfu,0x725db225u,0x7d1e0736u,0x3411c6c7u,0xb2f1c648u,0x11c40d6cu,0x39d578e0u,0xa5196a16u,0x159adddfu,
        0xa0164b45u,0x4469c695u,0x0e4fd3a2u,0xb230588du,0x7a4e2396u,0x2267f2c3u,0xceb9b58cu,0xcbaa2c44u,0xdeaadb89u,0x5879d0d7u,
        0x97e0d8fcu,0xad7896afu,0x2b1bc94du,0x6fd5068du,0xf5a8ac51u,0x32d6bb07u,0x24e7387bu,0x10519fe3u,0x516e9f69u,0xcce84f97u,
        0x473356bdu,0x77c1b722u,0x24a16eefu,0x48bacdfeu,0x62e7b199u,0xc8003926u,0x03aea75au,0xfb3beafau,0xe2e0b90au,0x14049cfeu,
        0x9ff548feu,0xecc0d1a6u,0xa5611bacu,0x7e4dd878u,0x77789c07u,0x037f61a4u,0xf2ea86f5u,0x93d2a1bdu,0x614c47b3u,0xfc8f1af6u,
        0x0e895664u,0x44ed8f44u,0x0ee31005u,0x0727befdu,0x428652b4u};
    for(unsigned v=0;v<115;++v){
        auto s=std::make_unique<SimulationState>();Random r({0x12345678,Fixture(*s,v),0x4567});
        const auto before=Fingerprint(*s,r);std::string error;
        const bool ok=UpdateRegionalState(*s,r,Inputs(v),error);
        if(v==50||v==51){CHECK(!ok);CHECK(!error.empty());CHECK(Fingerprint(*s,r)==before);}
        else {CHECK(ok);CHECK(error.empty());if(Fingerprint(*s,r)!=expected[v]){std::fprintf(stderr,"native case%u: %08X != %08X\n",v,Fingerprint(*s,r),expected[v]);return 1;}}
        CHECK(s->treasury==-99);CHECK(s->regionalDemand.previousSectorTotal==987654);
        for(const auto& n:s->regionalDemand.neighbours){CHECK(n.quantityC==0xdeadbeef);CHECK(n.kind==123);}
        CHECK(r.State().game==0x12345678);CHECK(r.State().feedback==0x4567);
    }
#else
    auto s=std::make_unique<SimulationState>();Random r({1,Fixture(*s,0),1});const auto before=Fingerprint(*s,r);std::string error;
    CHECK(!UpdateRegionalState(*s,r,Inputs(0),error));CHECK(!error.empty());CHECK(Fingerprint(*s,r)==before);
#endif
    return 0;
}
int DependencyCases()
{
#ifdef SC2K_DEMO_DIR
    auto s=std::make_unique<SimulationState>();Random r({1,Fixture(*s,27),1});const auto before=Fingerprint(*s,r);std::string error;
    CHECK(!UpdateRegionalState(*s,r,RegionalNoticeInputs{std::nullopt,0,0},error));CHECK(Fingerprint(*s,r)==before);
    CHECK(UpdateRegionalState(*s,r,RegionalNoticeInputs{std::nullopt,1,0},error));CHECK(Fingerprint(*s,r)==0x926580dau);
    if(const auto original=OriginalNoticePriorities()){
        auto actual=std::make_unique<SimulationState>();Random actualRandom({1,Fixture(*actual,27),1});
        CHECK(UpdateRegionalState(*actual,actualRandom,RegionalNoticeInputs{original,0,0},error));
        CHECK(Fingerprint(*actual,actualRandom)==0x97dc0734u); // Actual resource1004 native profile.
    }
    auto t=std::make_unique<SimulationState>();Random q({1,Fixture(*t,0),1});
    CHECK(UpdateRegionalState(*t,q,RegionalNoticeInputs{std::nullopt,0,0},error));CHECK(Fingerprint(*t,q)==0x1293ea99u);
    for(auto control:{4u,65535u}){t->regionalDemand.controlB=static_cast<std::uint16_t>(control);const auto checkpoint=Fingerprint(*t,q);CHECK(!UpdateRegionalState(*t,q,Inputs(0),error));CHECK(Fingerprint(*t,q)==checkpoint);}
    t->regionalDemand.controlB=0;const auto checkpoint=Fingerprint(*t,q);const auto rounding=std::fegetround();CHECK(std::fesetround(FE_DOWNWARD)==0);
    const auto accepted=UpdateRegionalState(*t,q,Inputs(0),error);CHECK(std::fesetround(rounding)==0);CHECK(!accepted);CHECK(Fingerprint(*t,q)==checkpoint);
#endif
    return 0;
}
}
int main(){if(NativeCases()||DependencyCases())return 1;std::printf("regional tests passed\n");return 0;}
