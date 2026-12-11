#include "sim/SpecialArea.h"
#include "sim/Milestones.h"
#include "sim/Phase22.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "data/CityFile.h"
#include <cstdio>
#include <filesystem>
#include <memory>
#include <string>
#include <type_traits>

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
bool MilestoneFixture(CityModel& city,SimulationState& s,unsigned c)
{
    if(!Fixture(city,s,c>=64?c-64:0))return false;
    const auto thresholds=OriginalMilestoneThresholds();if(!thresholds)return false;
    const unsigned index=c>=64?3:c<33?c/3:(c-33)%10;const auto threshold=(*thresholds)[index];
    s.controls.milestoneIndex=static_cast<std::uint16_t>(index);s.census.population=threshold+1;
    s.availability.years.fill(0);s.availability.masks.fill(0xa5a5a5a5);s.availability.masks[5]=0;s.availability.additionalMask=0x5a5a;s.availability.unlockedGroupCount=0x6b6b;
    for(unsigned i=0;i<9;++i)s.messages.notices[i]={{static_cast<std::uint16_t>(i),static_cast<std::uint16_t>(-10)},{static_cast<std::uint8_t>(50+i),0,1,2}};
    if(c<33)s.census.population=c%3==0?(threshold==0?0:threshold-1):c%3==1?threshold:threshold+1;
    if(c>=33&&c<64){const unsigned masks[]={0,1,16,0x80000000,0xffffffff};s.census.population=0xffffffff;s.availability.masks[5]=masks[c%5];s.settings.policies=c%2?0x20000:0;
        if(c%3==0)for(unsigned i=12;i<16;++i)s.availability.years[i]=2100;}
    return true;
}
NoticeInsertionInputs MilestoneNotices(unsigned c)
{
    NoticePriorities priorities{};for(unsigned i=0;i<80;++i)priorities[i]=static_cast<std::int16_t>(int((i*3)%17)-8);
    return {priorities,c>=33&&c<64&&c%4>=2?1u:0u,c>=33&&c<64&&(c%4==1||c%4==3)?1u:0u};
}
unsigned MilestoneFingerprint(const CityModel& city,const SimulationState& s,const Random& r,const MilestoneEffects& e)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){while(n--){h=(h^(v&255))*16777619u;v>>=8;}};
    for(auto v:city.xzon)add(v,1);for(auto v:s.buildingTileCounts)add(v,2);for(auto v:s.census.sectorCounts)add(v,2);add(s.availability.specialAreaState,1);add(r.State().game,4);add(s.controls.milestoneIndex,2);
    for(const auto& n:s.messages.notices){for(auto v:n.words)add(v,2);for(auto v:n.bytes)add(v,1);}for(auto v:s.availability.masks)add(v,4);add(s.availability.additionalMask,2);add(s.availability.unlockedGroupCount,2);
    add(e.count,1);for(const auto& event:e.events){add(static_cast<unsigned>(event.kind),1);add(event.first,2);add(event.second,2);add(event.mask5,4);add(event.milestone,2);}add(e.oldIndex?*e.oldIndex:65535u,2);return h;
}
unsigned MilestoneInputFingerprint(const SimulationState& s,const NoticeInsertionInputs& notices)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){while(n--){h=(h^(v&255))*16777619u;v>>=8;}};
    for(const auto& n:s.messages.notices){for(auto v:n.words)add(v,2);for(auto v:n.bytes)add(v,1);}for(auto v:*notices.priorities)add(v,2);
    for(auto v:s.availability.masks)add(v,4);for(auto v:s.availability.years)add(v,2);add(s.availability.additionalMask,2);add(s.availability.unlockedGroupCount,2);
    add(s.census.population,4);add(s.controls.milestoneIndex,2);add(s.settings.policies,4);add(notices.resourcesUnavailable,4);add(notices.suppressed,4);return h;
}
unsigned Phase22InputFingerprint(const SimulationState& s,const ScenarioProgression& scenario,const TerminalRuntime& runtime)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){while(n--){h=(h^(v&255))*16777619u;v>>=8;}};
    const auto& g=scenario.goals;add(scenario.countdown,2);add(g.minimumPopulation,4);for(auto v:g.minimumAccountAmounts)add(v,4);add(g.minimumBalance,4);add(g.minimumLandValue,4);add(g.minimumSupportB,2);add(g.minimumSupportA,2);
    for(auto v:g.maximumStatistics)add(v,4);for(auto v:g.buildingIds)add(v,1);for(auto v:g.minimumBuildingCounts)add(v,2);
    for(auto v:{runtime.scenarioActive,runtime.cityActive,runtime.requestedAppState,runtime.pendingAppChange,runtime.modal})add(v,4);
    for(auto v:{static_cast<unsigned>(s.treasury),s.bondCount,s.statistics.landValue,s.demographics.selectedSupportAverageB,s.demographics.selectedSupportAverageA,s.statistics.pollution,s.statistics.crime,s.statistics.traffic})add(v,4);
    for(unsigned i=0;i<3;++i)add(s.accounts[i].amount,4);return h;
}
unsigned Phase22TerminalFingerprint(const TerminalRuntime& runtime,const ScenarioProgression& scenario,const Phase22TailEffects& effects)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){while(n--){h=(h^(v&255))*16777619u;v>>=8;}};
    const auto raw=[&](const TerminalRuntime& r){for(auto v:{r.scenarioActive,r.cityActive,r.requestedAppState,r.pendingAppChange,r.modal})add(v,4);};
    raw(runtime);add(scenario.countdown,2);add(effects.count,1);for(const auto& call:effects.invocations){add(call.code,2);add(call.effects.count,1);for(const auto& e:call.effects.events){add(static_cast<unsigned>(e.kind),1);add(e.resource,2);add(e.messageResource,2);raw(e.visible);}add(call.effects.stopsCity,1);}return h;
}
int Phase22Cases()
{
    const unsigned cases[]={2,5,8,11,14,17,20,23,26,29,32,184,192,216,224,64};
    const unsigned milestoneInputs[]={
        0x5ED51CB7u,0x5ED51CB7u,0x5ED51CB7u,0x5ED51CB7u,0x20C99EBEu,0x20C99EBEu,0x20C99EBEu,0x20C99EBEu,
        0xD8CD6BFFu,0xD8CD6BFFu,0xD8CD6BFFu,0xD8CD6BFFu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,
        0xF4F31A2Au,0xF4F31A2Au,0xF4F31A2Au,0xF4F31A2Au,0xB70B5636u,0xB70B5636u,0xB70B5636u,0xB70B5636u,
        0x1EBFA410u,0x1EBFA410u,0x1EBFA410u,0x1EBFA410u,0x14B1F4F8u,0x14B1F4F8u,0x14B1F4F8u,0x14B1F4F8u,
        0x99D72F37u,0x99D72F37u,0x99D72F37u,0x99D72F37u,0x40C80C6Du,0x40C80C6Du,0x40C80C6Du,0x40C80C6Du,
        0xDDA60B14u,0xDDA60B14u,0xDDA60B14u,0xDDA60B14u,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,
        0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,
        0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu
    };
    const unsigned tailInputs[]={
        0xC85DDC38u,0x46F92375u,0xA261C713u,0xC3EB6F00u,0xC85DDC38u,0x46F92375u,0xA261C713u,0xC3EB6F00u,
        0xC85DDC38u,0x46F92375u,0xA261C713u,0xC3EB6F00u,0xC85DDC38u,0x46F92375u,0xA261C713u,0xC3EB6F00u,
        0xC85DDC38u,0x46F92375u,0xA261C713u,0xC3EB6F00u,0xC85DDC38u,0x46F92375u,0xA261C713u,0xC3EB6F00u,
        0xC85DDC38u,0x46F92375u,0xA261C713u,0xC3EB6F00u,0xC85DDC38u,0x46F92375u,0xA261C713u,0xC3EB6F00u,
        0xC85DDC38u,0x46F92375u,0xA261C713u,0xC3EB6F00u,0xC85DDC38u,0x46F92375u,0xA261C713u,0xC3EB6F00u,
        0xC85DDC38u,0x46F92375u,0xA261C713u,0xC3EB6F00u,0xC85DDC38u,0x46F92375u,0xA261C713u,0xC3EB6F00u,
        0xC85DDC38u,0x46F92375u,0xA261C713u,0xC3EB6F00u,0xC85DDC38u,0x46F92375u,0xA261C713u,0xC3EB6F00u,
        0xC85DDC38u,0x46F92375u,0xA261C713u,0xC3EB6F00u,0xC85DDC38u,0x46F92375u,0xA261C713u,0xC3EB6F00u
    };
    const unsigned milestoneOutputs[]={
        0x63D261CDu,0x63D261CDu,0x63D261CDu,0x63D261CDu,0xFFFF8E07u,0xFFFF8E07u,0xFFFF8E07u,0xFFFF8E07u,
        0x81DC67A0u,0x81DC67A0u,0x81DC67A0u,0x81DC67A0u,0xBEDF62F8u,0xBEDF62F8u,0xBEDF62F8u,0xBEDF62F8u,
        0x1456F196u,0x1456F196u,0x1456F196u,0x1456F196u,0x102C27C9u,0x102C27C9u,0x102C27C9u,0x102C27C9u,
        0x432A9238u,0x432A9238u,0x432A9238u,0x432A9238u,0x7C1BAF6Bu,0x7C1BAF6Bu,0x7C1BAF6Bu,0x7C1BAF6Bu,
        0x9FEE7412u,0x9FEE7412u,0x9FEE7412u,0x9FEE7412u,0x78E0B735u,0x78E0B735u,0x78E0B735u,0x78E0B735u,
        0xD4478C00u,0xD4478C00u,0xD4478C00u,0xD4478C00u,0xCE353FE7u,0xCE353FE7u,0xCE353FE7u,0xCE353FE7u,
        0xDBD9EA14u,0xDBD9EA14u,0xDBD9EA14u,0xDBD9EA14u,0x1B101916u,0x1B101916u,0x1B101916u,0x1B101916u,
        0x4B0CA0C0u,0x4B0CA0C0u,0x4B0CA0C0u,0x4B0CA0C0u,0xDBD9EA14u,0xDBD9EA14u,0xDBD9EA14u,0xDBD9EA14u
    };
    const unsigned tailOutputs[]={
        0x3B92C478u,0x74F29CC8u,0x9060619Bu,0xD760639Au,0x3B92C478u,0x74F29CC8u,0x9060619Bu,0xD760639Au,
        0x3B92C478u,0x74F29CC8u,0x9060619Bu,0xD760639Au,0x3B92C478u,0x1379A107u,0x256FCABBu,0xFFA4092Fu,
        0x3B92C478u,0x74F29CC8u,0x9060619Bu,0xD760639Au,0x3B92C478u,0x74F29CC8u,0x9060619Bu,0xD760639Au,
        0x3B92C478u,0x74F29CC8u,0x9060619Bu,0xD760639Au,0x3B92C478u,0x74F29CC8u,0x9060619Bu,0xD760639Au,
        0x3B92C478u,0x74F29CC8u,0x9060619Bu,0xD760639Au,0x3B92C478u,0x74F29CC8u,0x9060619Bu,0xD760639Au,
        0x3B92C478u,0x74F29CC8u,0x9060619Bu,0xD760639Au,0x3B92C478u,0x74F29CC8u,0x9060619Bu,0xD760639Au,
        0x3B92C478u,0x1379A107u,0x256FCABBu,0xFFA4092Fu,0x3B92C478u,0x1379A107u,0x256FCABBu,0xFFA4092Fu,
        0x3B92C478u,0x74F29CC8u,0x9060619Bu,0xD760639Au,0x3B92C478u,0x1379A107u,0x256FCABBu,0xFFA4092Fu
    };
    #ifdef SC2K_DEMO_DIR
    CHECK(OriginalMilestoneThresholds());
    for(unsigned c=0;c<64;++c){const auto m=cases[c/4],v=c%4;auto city=std::make_unique<CityModel>();auto s=std::make_unique<SimulationState>();
        CHECK(MilestoneFixture(*city,*s,m));const auto notices=MilestoneNotices(m);
        ScenarioProgression scenario;scenario.countdown=v==1||v==3?1:2;scenario.goals.minimumBalance=(-2147483647-1);scenario.goals.buildingIds[0]=6;scenario.goals.minimumBuildingCounts[0]=-1;
        TerminalRuntime runtime{v==0?0u:v==1?2u:0x80000000u,0x12345678,0x87654321,0xabcdef02,0xa5a5a5a5};
        s->treasury=v<2?0:-100001;s->bondCount=0;s->statistics.landValue=0;s->demographics.selectedSupportAverageB=0;s->demographics.selectedSupportAverageA=0;
        s->statistics.pollution=s->statistics.crime=s->statistics.traffic=0;for(unsigned i=0;i<3;++i)s->accounts[i].amount=0;
        CHECK(MilestoneInputFingerprint(*s,notices)==milestoneInputs[c]);CHECK(Phase22InputFingerprint(*s,scenario,runtime)==tailInputs[c]);
        const unsigned area=m>=64?m-64:0,profile=area/8,seed=m<64?m:profile==19?16+area%8:area%8,answer=profile==15?7:profile==16?0:6;
        Random r({seed,0x12345678,0x4567});Phase22Effects effects;std::string error;CHECK(UpdatePhase22(*city,*s,r,answer,notices,scenario,runtime,effects,error));CHECK(error.empty());
        CHECK(MilestoneFingerprint(*city,*s,r,effects.milestone)==milestoneOutputs[c]);CHECK(Phase22TerminalFingerprint(runtime,scenario,effects.terminal)==tailOutputs[c]);
        CHECK(r.State().crt==0x12345678&&r.State().feedback==0x4567);
    }
    #endif
    auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();CHECK(Fixture(*city,*state,0));
    state->controls.milestoneIndex=3;state->census.population=0xffffffff;state->treasury=-100001;city->xund.reset();
    Random random({7,11,9});ScenarioProgression scenario;scenario.countdown=2;scenario.goals.minimumPopulation=123;scenario.goals.minimumBalance=-456;scenario.goals.buildingIds[0]=6;scenario.goals.minimumBuildingCounts[0]=-7;TerminalRuntime runtime{2,1,3,4,5};
    Phase22Effects effects;effects.milestone.oldIndex=777;effects.terminal.count=1;effects.terminal.invocations[0].code=99;
    const auto before=MilestoneFingerprint(*city,*state,random,effects.milestone);const auto beforeTail=Phase22TerminalFingerprint(runtime,scenario,effects.terminal);
    const auto beforeInputs=Phase22InputFingerprint(*state,scenario,runtime);
    std::string error;CHECK(!UpdatePhase22(*city,*state,random,6,MilestoneNotices(11),scenario,runtime,effects,error));CHECK(!error.empty());
    CHECK(MilestoneFingerprint(*city,*state,random,effects.milestone)==before);CHECK(Phase22TerminalFingerprint(runtime,scenario,effects.terminal)==beforeTail);
    CHECK(Phase22InputFingerprint(*state,scenario,runtime)==beforeInputs);CHECK(!city->xund&&random.State().crt==11&&random.State().feedback==9);
    return 0;
}

int MilestoneCases(bool continuation=false)
{
    static_assert(!std::is_copy_constructible_v<MilestoneContinuation> && !std::is_move_constructible_v<MilestoneContinuation>);
#ifdef SC2K_DEMO_DIR
    const unsigned prefixExpected[]={
        0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,
        0x00000000u,0x00000000u,0x00000000u,0xE129E856u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,
        0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,
        0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,
        0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x9311953Eu,0x00000000u,0x00000000u,0x00000000u,
        0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x3A34A9E0u,0x00000000u,
        0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,
        0x6C541F52u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,0x00000000u,
        0x0246CEAFu,0x3FD602A0u,0xC774B83Du,0xFB4F3E8Eu,0x783DA2B3u,0x7DA5BBE4u,0x299BEF91u,0x20C01DB2u,
        0x0246CEAFu,0x3FD602A0u,0xC774B83Du,0xFB4F3E8Eu,0x783DA2B3u,0x7DA5BBE4u,0x299BEF91u,0x20C01DB2u,
        0x0246CEAFu,0x3FD602A0u,0xC774B83Du,0xFB4F3E8Eu,0x783DA2B3u,0x7DA5BBE4u,0x299BEF91u,0x20C01DB2u,
        0x0246CEAFu,0x3FD602A0u,0xC774B83Du,0xFB4F3E8Eu,0x783DA2B3u,0x7DA5BBE4u,0x299BEF91u,0x20C01DB2u,
        0x0246CEAFu,0x3FD602A0u,0xC774B83Du,0xFB4F3E8Eu,0x783DA2B3u,0x7DA5BBE4u,0x299BEF91u,0x20C01DB2u,
        0x0246CEAFu,0x3FD602A0u,0xC774B83Du,0xFB4F3E8Eu,0x783DA2B3u,0x7DA5BBE4u,0x299BEF91u,0x20C01DB2u,
        0xD2170EAFu,0x0FA642A0u,0x9744F83Du,0xCB1F7E8Eu,0x480DE2B3u,0x4D75FBE4u,0xF96C2F91u,0xF0905DB2u,
        0x0246CEAFu,0x3FD602A0u,0xC774B83Du,0xFB4F3E8Eu,0x783DA2B3u,0x7DA5BBE4u,0x299BEF91u,0x20C01DB2u,
        0x0246CEAFu,0x3FD602A0u,0xC774B83Du,0xFB4F3E8Eu,0x783DA2B3u,0x7DA5BBE4u,0x299BEF91u,0x20C01DB2u,
        0x41B6CEAFu,0x7F4602A0u,0x06E4B83Du,0x3ABF3E8Eu,0xB7ADA2B3u,0xBD15BBE4u,0x690BEF91u,0x60301DB2u,
        0xCA590EAFu,0x07E842A0u,0x8F86F83Du,0xC3617E8Eu,0x404FE2B3u,0x45B7FBE4u,0xF1AE2F91u,0xE8D25DB2u,
        0xC446CEAFu,0x01D602A0u,0x8974B83Du,0xBD4F3E8Eu,0x3A3DA2B3u,0x3FA5BBE4u,0xEB9BEF91u,0xE2C01DB2u,
        0x0246CEAFu,0x3FD602A0u,0xC774B83Du,0xFB4F3E8Eu,0x783DA2B3u,0x7DA5BBE4u,0x299BEF91u,0x20C01DB2u,
        0x0246CEAFu,0x3FD602A0u,0xC774B83Du,0xFB4F3E8Eu,0x783DA2B3u,0x7DA5BBE4u,0x299BEF91u,0x20C01DB2u,
        0x0246CEAFu,0x3FD602A0u,0xC774B83Du,0xFB4F3E8Eu,0x783DA2B3u,0x7DA5BBE4u,0x299BEF91u,0x20C01DB2u,
        0x0246CEAFu,0x3FD602A0u,0xC774B83Du,0xFB4F3E8Eu,0x783DA2B3u,0x7DA5BBE4u,0x299BEF91u,0x20C01DB2u,
        0x0246CEAFu,0x3FD602A0u,0xC774B83Du,0xFB4F3E8Eu,0x783DA2B3u,0x7DA5BBE4u,0x299BEF91u,0x20C01DB2u,
        0x15D2A909u,0xF899874Au,0x25A27AABu,0xB36B39BCu,0xAC3A2135u,0x43268506u,0x64CA6967u,0x6565E6B8u,
        0x0246CEAFu,0x3FD602A0u,0xC774B83Du,0xFB4F3E8Eu,0x783DA2B3u,0x7DA5BBE4u,0x299BEF91u,0x20C01DB2u,
        0x64BB131Fu,0x1A411C90u,0xD09A442Du,0x03F5AEBEu,0x144BC963u,0x8F38FFD4u,0x1D85F401u,0x1853E862u,
        0x0246CEAFu,0x3FD602A0u,0xC774B83Du,0xFB4F3E8Eu,0x783DA2B3u,0x7DA5BBE4u,0x299BEF91u,0x20C01DB2u
    };

    const unsigned inputExpected[]={
        0x93481B55u,0x109E396Eu,0x5ED51CB7u,0x11B9889Cu,0x837977A7u,0x20C99EBEu,0x11F621CDu,0x349CCD0Au,
        0xD8CD6BFFu,0x1DBFEBC5u,0x017F119Eu,0x7386F79Bu,0x58855398u,0x6DB1B103u,0xF4F31A2Au,0x1CC66760u,
        0x7FAFC5D7u,0xB70B5636u,0x19F3E382u,0xBCA76D95u,0x1EBFA410u,0x47551006u,0x6AEFF9DDu,0x14B1F4F8u,
        0xA6849D45u,0xA5D4A376u,0x99D72F37u,0x5C71D7ABu,0x20403288u,0x40C80C6Du,0x9DC371BDu,0x9DC371BDu,
        0xDDA60B14u,0xFFA04910u,0x538E5E07u,0x40C974C3u,0x58313E25u,0xE73CA804u,0xC87D3CDFu,0x4F434BABu,
        0x2649320Cu,0x49A1C855u,0x660A5843u,0x237D2651u,0xF62CFEE6u,0x572F4D82u,0x384B39E4u,0x2A33C705u,
        0x8A361F7Eu,0x1CCF666Au,0x83AA912Du,0xC92F4E74u,0xEA9C9CE2u,0xE0860750u,0x430B2447u,0x40C974C3u,
        0x95AC9905u,0x05490444u,0xC87D3CDFu,0x5FC6856Bu,0x7FA629CCu,0x49A1C855u,0x47FDFC03u,0x42976811u,
        0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,
        0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,
        0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,
        0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,
        0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,
        0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,
        0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,
        0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,
        0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,
        0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,
        0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,
        0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,
        0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,
        0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,
        0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,
        0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,
        0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,
        0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,
        0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,
        0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,
        0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu,0x7386F79Bu };
    const unsigned expected[]={
        0x04359C32u,0x805B7125u,0x63D261CDu,0x0E617728u,0x8DE38679u,0xFFFF8E07u,0x58FFF016u,0x5D0953E9u,
        0x81DC67A0u,0x846FF330u,0xA56DEE9Du,0xBEDF62F8u,0xE6B6921Au,0xE2D2FE8Du,0x1456F196u,0xC6454590u,
        0x0FF25809u,0x102C27C9u,0x74458EE6u,0x76CEBBF9u,0x432A9238u,0x67C34898u,0x813EB385u,0x7C1BAF6Bu,
        0xD095E482u,0xAEE508F5u,0x9FEE7412u,0x79E8B778u,0xBE2926C9u,0x78E0B735u,0xD0E172A6u,0x0EDF9BB9u,
        0xD4478C00u,0xEC013BF8u,0x34637792u,0x39311492u,0xE300FAB1u,0xE88C573Fu,0x51895CCAu,0x151E8985u,
        0x3F32F21Au,0xF3F24D36u,0xF30F57C3u,0xE1E1DB32u,0x205B7B3Eu,0x071B5DDCu,0x98F4B915u,0xFC89767Du,
        0x073C1B8Bu,0x1596AF8Bu,0x4108A960u,0x870C3E1Fu,0x80572282u,0x34458D78u,0xB8ED99D2u,0xA23ED15Eu,
        0xAA412EB7u,0x316A945Fu,0x96B49DFEu,0xFC7ED881u,0xD4F18B2Bu,0x4DED4A4Au,0x0A774A22u,0x321A8272u,
        0xDBD9EA14u,0xE5068E2Bu,0xAB807505u,0xD73A602Du,0x28A37348u,0x011DDA29u,0x788C1DD8u,0xB040B5D3u,
        0xB775E52Au,0x8B18969Bu,0x854298B5u,0xC8B747E5u,0x4C134A78u,0x0AF71A51u,0xA0F79150u,0x1F8BF6A9u,
        0xB775E52Au,0x75571454u,0xD4BB2358u,0xE21C3EC5u,0xF7D81A7Fu,0xA7D5B2F8u,0x32AAB707u,0x1F8BF6A9u,
        0x4B0CA0C0u,0x94C7A6E5u,0xECB73B71u,0x4A49FBEDu,0xF10DF8A2u,0x30B2F42Du,0x6153E3D1u,0x2F623F3Au,
        0x4B0CA0C0u,0x94C7A6E5u,0xECB73B71u,0x23BB9955u,0xF06D8C41u,0x30B2F42Du,0x907BE681u,0x2F623F3Au,
        0x4B0CA0C0u,0x94C7A6E5u,0xECB73B71u,0x23BB9955u,0xF06D8C41u,0x30B2F42Du,0x907BE681u,0x2F623F3Au,
        0x261CB2EDu,0x7F13EBAAu,0x8D1C44CCu,0x7113832Cu,0x8C8B3AFDu,0xFC8782F8u,0x82174635u,0x0590985Eu,
        0x564C72EDu,0xAF43ABAAu,0xBD4C04CCu,0xA143432Cu,0xBCBAFAFDu,0x2CB742F8u,0xB2470635u,0x35C0585Eu,
        0xDBD9EA14u,0xAF43ABAAu,0xAB807505u,0xD73A602Du,0x28A37348u,0x011DDA29u,0x788C1DD8u,0xB040B5D3u,
        0x8A7CA0C0u,0xD437A6E5u,0x2C273B71u,0xAEE9C38Du,0xD73D5A82u,0x7022F42Du,0x6B9E5411u,0x6ED23F3Au,
        0x131EE0C0u,0x5CD9E6E5u,0xB4C97B71u,0xEBCDD955u,0xB87FCC41u,0xF8C5342Du,0x588E2681u,0xF7747F3Au,
        0x2D9EE094u,0xC4FB13ABu,0x042D5D85u,0xE16FB5ADu,0xE502D948u,0xB6C9D0A9u,0x4C40E9D8u,0xE96B6853u,
        0x0A029691u,0x484CA51Cu,0x7E40BE68u,0x35C380D2u,0x96291DC9u,0x5FF0A6C0u,0x7A991B7Du,0xD885DBA4u,
        0x681EEB94u,0x419CC0ABu,0xFCE48485u,0x7B8B22ADu,0xFF9A58C8u,0x145F8BA9u,0x61358458u,0xA81B7353u,
        0x7BD3BE94u,0x555193ABu,0x10995785u,0x8F3FF5ADu,0x767E15C8u,0x28145EA9u,0xD8194158u,0xBBD04653u,
        0xCE353FE7u,0x745FC8B8u,0xDAD9FC05u,0xFDE88C26u,0xDC318FC3u,0x9A5AF924u,0x87C5C1E1u,0x39AB8462u,
        0xDBD9EA14u,0xE5068E2Bu,0xAB807505u,0xD73A602Du,0x28A37348u,0x011DDA29u,0x788C1DD8u,0xB040B5D3u,
        0x4CCC1B23u,0xCCD496FAu,0xC6509363u,0xC2E2F83Au,0xAC8C91BDu,0x67052522u,0x790EE627u,0x971384F1u,
        0x4B0CA0C0u,0x94C7A6E5u,0xECB73B71u,0x4A49FBEDu,0xF06D8C41u,0x30B2F42Du,0x6153E3D1u,0x2F623F3Au,
        0x1B101916u,0x593EC1ECu,0x6E27D595u,0xE7EC4CCFu,0x98CC7459u,0x17EE47AFu,0x4710FDB5u,0xC520A555u,
        0x4B0CA0C0u,0x94C7A6E5u,0xECB73B71u,0xD80BFD52u,0xF06D8C41u,0x30B2F42Du,0x6153E3D1u,0x2F623F3Au };
    for(unsigned c=0;c<232;++c){auto city=std::make_unique<CityModel>();auto s=std::make_unique<SimulationState>();CHECK(MilestoneFixture(*city,*s,c));
        const unsigned area=c>=64?c-64:0,profile=area/8,seed=c<64?c:profile==19?16+area%8:area%8,answer=profile==15?7:profile==16?0:6;
        const auto notices=MilestoneNotices(c);CHECK(MilestoneInputFingerprint(*s,notices)==inputExpected[c]);
        if(c==0)city->name.assign(200,'x');const auto* nameStorage=city->name.data();
        Random r({seed,0x12345678,0x4567});MilestoneEffects effects;effects.oldIndex=777;effects.count=1;std::string error;if(continuation){
            MilestoneContinuation work;CHECK(BeginMilestoneProgression(*s,notices,work,error));
            if(work.Stage()==MilestoneProgressionStage::NeedsDecision){
                CHECK(s->controls.milestoneIndex==4&&work.Effects().count==2&&r.State().game==seed);
                CHECK(MilestoneFingerprint(*city,*s,r,work.Effects())==prefixExpected[c]);
                const auto pending=MilestoneFingerprint(*city,*s,r,work.Effects());
                CHECK(!BeginMilestoneProgression(*s,notices,work,error));CHECK(MilestoneFingerprint(*city,*s,r,work.Effects())==pending);
                if(c==11){auto other=std::make_unique<SimulationState>(*s);CHECK(!ResumeMilestoneProgression(*city,*other,r,answer,work,error));CHECK(work.Stage()==MilestoneProgressionStage::NeedsDecision);}
                CHECK(ResumeMilestoneProgression(*city,*s,r,answer,work,error));
                const auto done=MilestoneFingerprint(*city,*s,r,work.Effects());
                CHECK(!ResumeMilestoneProgression(*city,*s,r,answer,work,error));CHECK(MilestoneFingerprint(*city,*s,r,work.Effects())==done);
            }
            else CHECK(prefixExpected[c]==0);
            CHECK(work.Stage()==MilestoneProgressionStage::Complete);effects=work.Effects();error.clear();
        }else CHECK(UpdateMilestoneProgression(*city,*s,r,answer,notices,effects,error));CHECK(error.empty());
        if(c==0)CHECK(city->name.data()==nameStorage);
        const auto actual=MilestoneFingerprint(*city,*s,r,effects);if(actual!=expected[c]){std::fprintf(stderr,"milestone%u: %08X != %08X\n",c,actual,expected[c]);return 1;}CHECK(s->treasury==-99&&r.State().crt==0x12345678&&r.State().feedback==0x4567);
    }
#endif
    auto city=std::make_unique<CityModel>();auto s=std::make_unique<SimulationState>();CHECK(Fixture(*city,*s,0));Random r({7,11,9});MilestoneEffects effects;effects.oldIndex=777;effects.count=1;effects.events[0]={MilestoneEffectKind::Message,123,0,456,7};std::string error;
    if(!OriginalMilestoneThresholds()){
        if(continuation){MilestoneContinuation work;CHECK(!ResumeMilestoneProgression(*city,*s,r,7,work,error));CHECK(!BeginMilestoneProgression(*s,MilestoneNotices(0),work,error));CHECK(work.Stage()==MilestoneProgressionStage::Failed);CHECK(!ResumeMilestoneProgression(*city,*s,r,7,work,error));}
        const auto before=MilestoneFingerprint(*city,*s,r,effects);CHECK(!UpdateMilestoneProgression(*city,*s,r,6,MilestoneNotices(0),effects,error));CHECK(!error.empty()&&MilestoneFingerprint(*city,*s,r,effects)==before);return 0;}
    CHECK(MilestoneFixture(*city,*s,11));city->xund.reset();const auto before=MilestoneFingerprint(*city,*s,r,effects);
    CHECK(!UpdateMilestoneProgression(*city,*s,r,6,MilestoneNotices(11),effects,error));CHECK(!error.empty()&&MilestoneFingerprint(*city,*s,r,effects)==before);
    CHECK(!UpdateMilestoneProgression(*city,*s,r,7,NoticeInsertionInputs{std::nullopt,0,0},effects,error));CHECK(!error.empty()&&MilestoneFingerprint(*city,*s,r,effects)==before);
    if(continuation){MilestoneContinuation work;CHECK(BeginMilestoneProgression(*s,MilestoneNotices(11),work,error));CHECK(work.Stage()==MilestoneProgressionStage::NeedsDecision);
        CHECK(!ResumeMilestoneProgression(*city,*s,r,6,work,error));CHECK(work.Stage()==MilestoneProgressionStage::Failed);
        const auto consumed=MilestoneFingerprint(*city,*s,r,work.Effects());CHECK(!ResumeMilestoneProgression(*city,*s,r,7,work,error));CHECK(MilestoneFingerprint(*city,*s,r,work.Effects())==consumed);}
    for(unsigned index:{11u,65535u,32768u}){s->controls.milestoneIndex=static_cast<std::uint16_t>(index);const auto snapshot=MilestoneFingerprint(*city,*s,r,effects);CHECK(!UpdateMilestoneProgression(*city,*s,r,7,MilestoneNotices(11),effects,error));CHECK(!error.empty()&&MilestoneFingerprint(*city,*s,r,effects)==snapshot);}
    return 0;
}
}
int main(int argc,char** argv){if(argc==2&&std::string(argv[1])=="phase22")return Phase22Cases();if(argc==2&&std::string(argv[1])=="milestone-continuation")return MilestoneCases(true);if(argc==2&&std::string(argv[1])=="milestones")return MilestoneCases();return NativeCases()||MissingInput();}
