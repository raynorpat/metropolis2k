#include "sim/Availability.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <cstdio>
#include <memory>
#include <string>

#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL unlocks:%d: %s\n",__LINE__,#c);return 1;}}while(0)
namespace {
using namespace sc2k::sim;
struct Context {std::int16_t base=1950,elapsed=34;unsigned seed=3,disabled=0,suppressed=0;};
Context Fixture(SimulationState& s,unsigned c)
{
    Context context;auto& a=s.availability;a.years.fill(2100);a.years[0]=1984;a.masks.fill(0xa5a5a5a5);a.masks[5]=0x12345678;a.additionalMask=0x5a5a;a.unlockedGroupCount=0x6b6b;s.treasury=-99;
    const unsigned priorities[]={6,5,4,3,2,1,0,0x8000,0x7fff};
    for(unsigned i=0;i<9;++i)s.messages.notices[i]={{static_cast<std::uint16_t>(i),static_cast<std::uint16_t>(priorities[i])},{static_cast<std::uint8_t>(50+i),0,1,2}};
    if(c<8){const unsigned seeds[]={3,1,6,4,9,2,0,10};context.seed=seeds[c];}
    else if(c<25){a.years.fill(2100);a.years[c-8]=1984;}
    else if(c==25)a.years.fill(0);
    else if(c==26)a.years.fill(2100);
    else if(c==27)a.years[0]=-1;
    else if(c==28){context.base=context.elapsed=-32768;a.years.fill(-32768);}
    else if(c==29){context.base=context.elapsed=32767;a.years.fill(32767);}
    else if(c==30){context.base=1900;context.elapsed=-1;a.years.fill(1900);a.years[16]=-1;}
    else if(c>=31&&c<=38){const unsigned milestones[]={5,6,65535,32768,32767,6,6,6},masks[]={0,0,0,0,0,1,16,0xffffffff};s.controls.milestoneIndex=static_cast<std::uint16_t>(milestones[c-31]);a.masks[5]=masks[c-31];a.years.fill(2100);a.years[12]=0;a.years[13]=1984;}
    else if(c==39){s.controls.milestoneIndex=6;a.masks[5]=0;}
    else if(c==40)context.disabled=1;
    else if(c==41)context.suppressed=1;
    else if(c==43){s.settings.policies=0x20000;a.years[1]=0;}
    else if(c>=44&&c<=47){const unsigned specials[]={2,3,4,255};a.specialAreaState=static_cast<std::uint8_t>(specials[c-44]);}
    else if(c==48){s.controls.milestoneIndex=6;a.masks[5]=0x80000000;a.years[12]=0;}
    else if(c==49){const unsigned p[]={0xffff,0x8000,0x7fff,0,1,2,3,0xffff,0x8000};for(unsigned i=0;i<9;++i)s.messages.notices[i].words[1]=static_cast<std::uint16_t>(p[i]);}
    else if(c==50||c==51){s.controls.milestoneIndex=c==50?32768:6;a.masks[5]=0;a.years.fill(2100);for(unsigned i=12;i<16;++i)a.years[i]=0;a.years[16]=1984;}
    else if(c==52){context.base=context.elapsed=0;a.years.fill(-1);}
    else if(c==53){context.seed=0;a.years.fill(-32768);}
    return context;
}
NoticeInsertionInputs Inputs(unsigned c,const Context& context)
{
    NoticePriorities priorities{};for(unsigned i=0;i<80;++i)priorities[i]=static_cast<std::int16_t>(int((i*3)%17)-8);
    return NoticeInsertionInputs{c==42?OriginalNoticePriorities():std::optional<NoticePriorities>{priorities},context.disabled,context.suppressed};
}
unsigned Fingerprint(const SimulationState& s,const Random& r,const UnlockEffects& effects)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){while(n--){h=(h^(v&255))*16777619u;v>>=8;}};
    for(auto year:s.availability.years)add(year,2);for(auto mask:s.availability.masks)add(mask,4);
    add(s.availability.additionalMask,2);add(s.availability.unlockedGroupCount,2);
    for(const auto& n:s.messages.notices){for(auto w:n.words)add(w,2);for(auto b:n.bytes)add(b,1);}add(r.State().crt,4);
    add(effects.presentation.menuRefreshCount,4);add(effects.presentation.markToolbarItem5,1);add(effects.index?*effects.index:65535u,2);return h;
}
int NativeCases()
{
    const unsigned expected[]={0x345DCCF1u,0x68D1BB49u,0x43760C47u,0xC294015Au,0xBB806C82u,0x206D64F6u,0xFA1461BDu,0xFD55A8BCu,0x345DCCF1u,
        0x4D51D19Bu,0xA0E9252Du,0x0CD3E53Bu,0xC805E861u,0x757A391Eu,0xA84D84F3u,0x3C245D16u,0xE2643E50u,0x1AE88F7Eu,
        0xC8E4EC58u,0x514CF520u,0x037BC707u,0xD7A87ADBu,0xD7F605DBu,0xAC9EB78Fu,0x85D2A0B0u,0xE0B17557u,0x804534DBu,
        0x345DCCF1u,0xB0EE1FD7u,0xE0F3E391u,0xF77F8AF0u,0xEC9DE35Au,0x2A1C4B00u,0xEC9DE35Au,0xEC9DE35Au,0x2A1C4B00u,
        0x24FA80E4u,0x674E5FCFu,0x3927C6FBu,0xFD1F97D1u,0x3ED5B19Fu,0x3ED5B19Fu,0xC91FE936u,0xAA1BC0F5u,0x960D4C7Du,
        0x960D4C7Du,0x960D4C7Du,0x345DCCF1u,0xC363944Bu,0x6931FC21u,0xFCAC1C6Cu,0x50AB1342u,0xFC169B91u,0x167E0D72u};
    const int indices[]={0,-1,-1,-1,-1,-1,-1,-1,0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,-1,-1,0,-1,0,16,13,13,13,13,13,13,13,13,0,0,0,0,0,0,0,0,0,0,0,16,16,0,-1};
    for(unsigned c=0;c<54;++c){auto s=std::make_unique<SimulationState>();const auto context=Fixture(*s,c);Random r({0x12345678,context.seed,0x4567});
        UnlockEffects effects{777,AvailabilityRefreshEffects{9,true}};const auto before=Fingerprint(*s,r,effects);std::string error;
        const bool supported=indices[c]<0||(OriginalAvailabilityMasks().has_value()&&(c!=42||OriginalNoticePriorities().has_value()));
        const bool ok=UpdateScheduledUnlocks(*s,r,context.base,context.elapsed,Inputs(c,context),effects,error);
        if(!supported){CHECK(!ok);CHECK(!error.empty());CHECK(Fingerprint(*s,r,effects)==before);CHECK(!s->availability.initialized);}
        else {CHECK(ok);CHECK(error.empty());if(Fingerprint(*s,r,effects)!=expected[c]){std::fprintf(stderr,"case%u: %08X != %08X\n",c,Fingerprint(*s,r,effects),expected[c]);return 1;}
            CHECK(s->availability.initialized==(indices[c]>=0));CHECK(effects.index.has_value()==(indices[c]>=0));}
        CHECK(s->treasury==-99);CHECK(r.State().game==0x12345678);CHECK(r.State().feedback==0x4567);
    }return 0;
}
int MissingInputs()
{
    auto s=std::make_unique<SimulationState>();const auto c=Fixture(*s,0);Random r({1,c.seed,2});UnlockEffects effects{777,AvailabilityRefreshEffects{9,true}};
    const auto before=Fingerprint(*s,r,effects);std::string error;
    CHECK(!UpdateScheduledUnlocks(*s,r,c.base,c.elapsed,NoticeInsertionInputs{std::nullopt,0,0},effects,error));CHECK(!error.empty());CHECK(Fingerprint(*s,r,effects)==before);
    AvailabilityRefreshEffects presentation{9,true};
    CHECK(!RefreshAvailability(*s,std::nullopt,presentation,error));CHECK(!error.empty());CHECK(Fingerprint(*s,r,effects)==before);CHECK(presentation.menuRefreshCount==9&&presentation.markToolbarItem5);return 0;
}
}
int main(){return NativeCases()||MissingInputs();}
