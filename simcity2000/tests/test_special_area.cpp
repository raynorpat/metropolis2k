#include "sim/SpecialArea.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "data/CityFile.h"
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>

#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL special-area:%d: %s\n",__LINE__,#c);return 1;}}while(0)
namespace {
using namespace sc2k::sim;
std::int16_t Word(unsigned v){v&=65535;return static_cast<std::int16_t>(v<32768?int(v):int(v)-65536);}
bool Fixture(CityModel& city,SimulationState& s,unsigned c)
{
    const unsigned p=c/8;city.xund.emplace();city.xbld.fill(6);city.altm.fill(10);
    for(unsigned i=0;i<16384;++i){const unsigned x=i/128,y=i%128;
        if(p==1)city.altm[i]=(x+y)%4==0?11:10;else if(p==2)city.altm[i]=static_cast<std::uint16_t>(10+(x+y)%2);
        if(p==3||p==9||p==10||p==18||p==19||p==20)city.xter[i]=x%6<4&&y%6<4?0:1;
        if(p==18)city.altm[i]=city.xter[i]==0?10:11;
        if(p==20)(*city.xund)[i]=(x+y)%7==0?1:0;
        if(p==4)city.xbld[i]=13;else if(p==5)city.xbit[i]=4;else if(p==6)city.xzon[i]=1;
        else if(p==7)(*city.xund)[i]=1;else if(p==8)(*city.xund)[i]=(x+y)%7==0?1:0;
        else if(p==9)city.xzon[i]=0xa8;else if(p==10)city.xzon[i]=7;
        else if(p==11){city.xbit[i]=128;city.xzon[i]=0xf0;city.altm[i]=0xffea;}
        else if(p==12)city.xbld[i]=static_cast<std::uint8_t>((x*3+y*7)%13);else if(p==13)city.xbld[i]=12;else if(p==14)city.xbld[i]=5;
    }
    if(p==17){
#ifdef SC2K_DEMO_DIR
        auto loaded=std::make_unique<sc2k::data::CityFileResult>(sc2k::data::CityFile::Load(std::filesystem::path(SC2K_DEMO_DIR)/"DEMOCITY.SC2"));if(!loaded->ok)return false;city=std::move(loaded->city);
#else
        return false;
#endif
    }
    for(unsigned i=0;i<256;++i)s.buildingTileCounts[i]=Word(0x7ff0+i*257);s.buildingTileCounts[0]=Word(0x8000);s.buildingTileCounts[5]=0x7fff;s.buildingTileCounts[6]=-1;
    for(unsigned i=0;i<16;++i)s.census.sectorCounts[i]=static_cast<std::uint16_t>(0xffff+i);
    s.availability.specialAreaState=0xa5;s.treasury=-99;return true;
}
unsigned Fingerprint(const CityModel& city,const SimulationState& s,const Random& r,const SpecialAreaEffects& effects)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){while(n--){h=(h^(v&255))*16777619u;v>>=8;}};
    for(auto v:city.xzon)add(v,1);for(auto v:s.buildingTileCounts)add(v,2);for(auto v:s.census.sectorCounts)add(v,2);
    add(s.availability.specialAreaState,1);add(r.State().game,4);add(effects.count,1);
    for(const auto& e:effects.items){add(static_cast<unsigned>(e.kind),1);add(e.first,2);add(e.second,2);}return h;
}
int NativeCases()
{
    const unsigned expected[]={
        0xC5AB083Fu,0xD6FFAD64u,0x57BB19BEu,0x8B7E8372u,0x4DD6D1CFu,0x659C07AAu,0x9558DDDFu,0x50B9FCB0u,
        0x297B3D58u,0xD2067F84u,0x10CF5CFEu,0xFB51662Au,0x754F23BFu,0x75634D12u,0x97D19FC7u,0xB04AC613u,
        0x297B3D58u,0xB26B30E6u,0xD572265Au,0x751F9B0Fu,0x6F9B3A15u,0x8F8C72FAu,0xC027EB6Du,0xB04AC613u,
        0xCBF282F2u,0x2E5BE1AFu,0x6B8D97ABu,0xA9C484E6u,0x9451E351u,0x9DAAE6C7u,0x94B68776u,0x585AF5A8u,
        0xCBF282F2u,0x2E5BE1AFu,0x6B8D97ABu,0xD6CCE39Fu,0x0B1C0B7Bu,0x9DAAE6C7u,0x36E8DABBu,0x585AF5A8u,
        0xCBF282F2u,0x2E5BE1AFu,0x6B8D97ABu,0xD6CCE39Fu,0x0B1C0B7Bu,0x9DAAE6C7u,0x36E8DABBu,0x585AF5A8u,
        0x83CD5726u,0x5E415CB5u,0xBF36C26Fu,0x9F4C596Bu,0x398C3DE2u,0x82517BD3u,0xAE518662u,0xBEA7D765u,
        0x30391726u,0x0AAD1CB5u,0x6BA2826Fu,0x4BB8196Bu,0xE5F7FDE2u,0x2EBD3BD3u,0x5ABD4662u,0x6B139765u,
        0xC5AB083Fu,0x0AAD1CB5u,0x57BB19BEu,0x8B7E8372u,0x4DD6D1CFu,0x659C07AAu,0x9558DDDFu,0x50B9FCB0u,
        0xD26282F2u,0x34CBE1AFu,0x71FD97ABu,0xEEEFED86u,0x0107D631u,0xA41AE6C7u,0xCAD2B7B6u,0x5ECAF5A8u,
        0x11E8C2F2u,0x745221AFu,0xB183D7ABu,0x1CC3239Fu,0x51124B7Bu,0xE3A126C7u,0x7CDF1ABBu,0x9E5135A8u,
        0x155362BFu,0x757A7EE4u,0x45B9443Eu,0x87526CF2u,0x4D6E97CFu,0x0246042Au,0x10DE69DFu,0x28250330u,
        0x3F7117A2u,0x1268340Bu,0x5FB10B43u,0xF29B79F5u,0x268D0E86u,0xA8778DABu,0xCE8D1FBAu,0xAEAD664Fu,
        0x95BD1DBFu,0x2AB5FBE4u,0x86BFDB3Eu,0xF8E3A9F2u,0x03964F4Fu,0x2CB06F2Au,0x8527C45Fu,0x7FBEBE30u,
        0x35C020BFu,0xCAB8FEE4u,0x26C2DE3Eu,0x98E6ACF2u,0xB2E4DC4Fu,0xCCB3722Au,0x3476515Fu,0x1FC1C130u,
        0xD989C368u,0xB026E4C3u,0x86C4061Eu,0x5D612779u,0x33FE48D4u,0x0A9B6A2Fu,0xE1388B8Au,0xB7D5ACE5u,
        0xC5AB083Fu,0xD6FFAD64u,0x57BB19BEu,0x8B7E8372u,0x4DD6D1CFu,0x659C07AAu,0x9558DDDFu,0x50B9FCB0u,
        0x0F5862C0u,0xDC87F669u,0x265CA8D8u,0xB825B3CDu,0xBC4765D7u,0x7104D905u,0x8F7D35D4u,0xE68B452Bu,
        0xCBF282F2u,0x2E5BE1AFu,0x6B8D97ABu,0xA9C484E6u,0x0B1C0B7Bu,0x9DAAE6C7u,0x94B68776u,0x585AF5A8u,
        0xFF5662F5u,0xAC527123u,0x444C4FDFu,0xD84D8525u,0xA6F62C83u,0x5BE7B085u,0x639D36FFu,0x14BC6B4Eu,
        0xCBF282F2u,0x2E5BE1AFu,0x6B8D97ABu,0x92CBC7A1u,0x0B1C0B7Bu,0x9DAAE6C7u,0x94B68776u,0x585AF5A8u};
    for(unsigned c=0;c<168;++c){
#ifndef SC2K_DEMO_DIR
        if(c>=136&&c<144)continue;
#endif
        auto city=std::make_unique<CityModel>();auto s=std::make_unique<SimulationState>();CHECK(Fixture(*city,*s,c));const auto original=std::make_unique<CityModel>(*city);
        const unsigned p=c/8;Random r({p==19?16+c%8:c%8,0x12345678,0x4567});SpecialAreaEffects effects;std::string error;
        CHECK(ResolveSpecialAreaOffer(*city,*s,r,p==15?7:p==16?0:6,effects,error));CHECK(error.empty());
        const auto actual=Fingerprint(*city,*s,r,effects);if(actual!=expected[c]){std::fprintf(stderr,"case%u: %08X != %08X\n",c,actual,expected[c]);return 1;}
        CHECK(city->xbld==original->xbld&&city->xbit==original->xbit&&city->altm==original->altm&&city->xter==original->xter&&city->xund==original->xund);
        CHECK(s->treasury==-99&&r.State().crt==0x12345678&&r.State().feedback==0x4567);
        if(c==152){ // Native seed16 collected two sites with six overlapping tiles.
            unsigned changed=0;for(unsigned i=0;i<16384;++i)if(city->xzon[i]!=original->xzon[i])++changed;
            CHECK(changed==48&&s->buildingTileCounts[6]==-55&&s->census.sectorCounts[0]==53);
            CHECK(s->availability.specialAreaState==5&&effects.count==2);
        }
    }
    return 0;
}
int MissingInput()
{
    auto city=std::make_unique<CityModel>();auto s=std::make_unique<SimulationState>();CHECK(Fixture(*city,*s,0));city->xund.reset();
    Random r({7,11,9});SpecialAreaEffects effects;effects.count=1;effects.items[0]={SpecialAreaEffectKind::Message,123,0};const auto before=Fingerprint(*city,*s,r,effects);std::string error;
    CHECK(!ResolveSpecialAreaOffer(*city,*s,r,6,effects,error));CHECK(!error.empty()&&Fingerprint(*city,*s,r,effects)==before);
    CHECK(ResolveSpecialAreaOffer(*city,*s,r,7,effects,error));CHECK(error.empty()&&s->availability.specialAreaState==1&&effects.count==0);CHECK(r.State().game==7&&!city->xund);
    return 0;
}
}
int main(){return NativeCases()||MissingInput();}
