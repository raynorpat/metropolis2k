#include "sim/OrdinaryRemovalPrefix.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "ordinary_removal_prefix_expected.h"
#include <cstdio>
#include <memory>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL ordinary-prefix:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
struct Hash{unsigned value=2166136261u;void Add(unsigned n,unsigned size){for(unsigned i=0;i<size;++i)value=(value^((n>>(8*i))&255))*16777619u;}};
struct Fixture{
    unsigned building,text,kind,shift,mask,sector;int x,y;
    explicit Fixture(unsigned c){
        if(c<256){building=c;text=c*37&255;kind=0xd7;shift=c;}
        else if(c<1280){const unsigned q=c-256,v=q%4;building=0xd7;text=q/4;const unsigned kinds[]={0xd7,0,0xd6,0xd7},shifts[]={0,15,16,255};kind=kinds[v];shift=shifts[v];}
        else if(c<2304){const unsigned q=c-1280,texts[]={51,60,61,200};building=0xd7;text=texts[q/256];kind=0xd7;shift=q%256;}
        else{const unsigned q=c-2304,types[]={0xf3,0xd0,0xdb,0xff};building=types[q/8];text=255;kind=shift=0;}
        const unsigned masks[]={0,0xffffffffu,1,2,4,8,0x12345678,0x80000000},sectors[]={0,1,0xffff,0x8000,0x1234,0x7fff,0xfffe,0x5555};mask=masks[c%8];sector=sectors[c%8];
        x=building==0xd7?17:c%2?-32768:32767;y=building==0xd7?29:c%2?128:-1;
    }
};
int main(){
    static_assert(std::size(ordinaryRemovalPrefixExpected)==146,"Complete2336-case native prefix corpus required");
    auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();city->xtxt.emplace();city->xmic.emplace();
    Hash hash;
    for(unsigned c=0;c<2336;++c){Fixture f(c);std::string error;
        city->xbld[17*128+29]=0xfe;(*city->xtxt)[17*128+29]=static_cast<std::uint8_t>(f.text);(*city->xtxt)[29*128+17]=200;
        city->xmic->fill(0xa5);if(f.text>=51&&f.text<=200){const auto r=(f.text-51)*8;(*city->xmic)[r]=static_cast<std::uint8_t>(f.kind);(*city->xmic)[r+3]=31;(*city->xmic)[r+4]=static_cast<std::uint8_t>(f.shift);(*city->xmic)[r+5]=0;}
        state->availability.masks[5]=f.mask;state->feedback.sectorMask=static_cast<std::uint16_t>(f.sector);state->controls.milestoneIndex=65535;state->availability.unlockedGroupCount=0;state->settings.newspaperExtra=123;
        const auto* records=&*city->xmic;OrdinaryRemovalPrefixEffects effects;effects.sectorAdjusted=true;effects.availability.emplace();effects.availability->count=4;
        CHECK(ApplyOrdinaryRemovalPrefix(*city,*state,{static_cast<std::int16_t>(f.x),static_cast<std::int16_t>(f.y),static_cast<std::uint8_t>(f.building)},effects,error));
        CHECK(error.empty()&&state->settings.newspaperExtra==123&&records==&*city->xmic&&city->xbld[17*128+29]==0xfe&&(*city->xtxt)[17*128+29]==f.text);
        hash.Add(state->availability.masks[5],4);hash.Add(state->feedback.sectorMask,2);hash.Add(effects.availability.has_value(),1);hash.Add(effects.availability?effects.availability->count:0,1);
        for(unsigned i=0;i<4;++i){const bool present=effects.availability&&i<effects.availability->count;hash.Add(present?static_cast<unsigned>(effects.availability->events[i].kind):0,1);hash.Add(present?effects.availability->events[i].mask5:0,4);}hash.Add(effects.sectorAdjusted,1);
        if(c%16==15){if(hash.value!=ordinaryRemovalPrefixExpected[c/16]){std::fprintf(stderr,"Native prefix group%u expected%08X actual%08X\n",c/16,ordinaryRemovalPrefixExpected[c/16],hash.value);return 1;}hash=Hash{};}
    }
    // Owners are required only when reached. No-op clears stale effects;
    // failed required reads preserve both prior effects and numeric owners.
    for(unsigned control=0;control<8;++control){std::string error;city->xtxt.reset();city->xmic.reset();state->availability.masks[5]=0x12345678;state->feedback.sectorMask=0x4321;OrdinaryRemovalPrefixEffects effects;effects.sectorAdjusted=true;
        OrdinaryRemovalPrefixInput input{17,29,0xd7};
        if(control==0){input={-32768,32767,0x70};}
        if(control>=2){city->xtxt.emplace();(*city->xtxt)[17*128+29]=control==2?50:control==3?201:control==4?51:200;}
        if(control==6)input.x=128;if(control==7)input.y=-1;
        const bool success=ApplyOrdinaryRemovalPrefix(*city,*state,input,effects,error);
        if(control==0||control==2||control==3){CHECK(success&&!effects.sectorAdjusted&&!effects.availability);}
        else{CHECK(!success&&effects.sectorAdjusted&&!effects.availability&&!error.empty());}
        CHECK(state->availability.masks[5]==0x12345678&&state->feedback.sectorMask==0x4321);
    }
    {std::string error;city->xtxt.emplace();city->xmic.emplace();city->xmic->fill(0);
        (*city->xtxt)[17*128+29]=61;(*city->xmic)[10*8]=0; // Conflicting first origin.
        (*city->xtxt)[93*128+7]=51;(*city->xmic)[0]=0xd7;(*city->xmic)[4]=35;
        state->feedback.sectorMask=2;OrdinaryRemovalPrefixEffects effects;
        CHECK(ApplyOrdinaryRemovalPrefix(*city,*state,{93,7,0xd7},effects,error));CHECK(effects.sectorAdjusted&&state->feedback.sectorMask==65530&&!effects.availability);
        effects.availability.emplace();effects.availability->count=1;effects.availability->events[0]={AvailabilitySetterEffectKind::Menu,0xaabbccdd};
        city->xmic.reset();CHECK(!ApplyOrdinaryRemovalPrefix(*city,*state,{93,7,0xd7},effects,error));
        CHECK(effects.sectorAdjusted&&effects.availability&&effects.availability->count==1&&effects.availability->events[0].kind==AvailabilitySetterEffectKind::Menu&&effects.availability->events[0].mask5==0xaabbccdd&&state->feedback.sectorMask==65530);
    }

}
