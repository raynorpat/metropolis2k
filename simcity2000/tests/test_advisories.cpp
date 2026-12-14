#include "sim/Advisories.h"
#include "sim/SimulationState.h"
#include "sim/CityModel.h"
#include "sim/Random.h"
#include <climits>
#include <cstdio>
#include <memory>
#include <string>

#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL advisories:%d: %s\n",__LINE__,#c);return 1;}}while(0)
namespace {
using namespace sc2k::sim;
unsigned Fixture(SimulationState& s,unsigned c)
{
    s.buildingTileCounts[0xd7]=1;s.feedback.sectorMask=31;s.regionalDemand.controlB=3;
    s.graphHistory[4][0]=s.graphHistory[5][0]=s.graphHistory[7][0]=50;
    s.support.native004B31F8=25;s.demographics.selectedSupportAverageA=80;s.demographics.selectedSupportAverageB=60;s.treasury=-99;
    const unsigned values[]={6,5,4,3,2,1,0,0x8000,0x7fff};
    for(unsigned i=0;i<9;++i)s.messages.notices[i]={{static_cast<std::uint16_t>(i),static_cast<std::uint16_t>(values[i])},{static_cast<std::uint8_t>(50+i),0,1,2}};
    s.messages.articles[5]={1,2,3,4,5};
    if(c==64)s.graphHistory[4][0]=s.graphHistory[5][0]=s.graphHistory[7][0]=INT_MIN;
    else if(c==65)s.graphHistory[4][0]=s.graphHistory[5][0]=s.graphHistory[7][0]=INT_MAX;
    else if(c==66){s.graphHistory[4][0]=-1;s.graphHistory[5][0]=0;s.graphHistory[7][0]=1;s.support.native004B31F8=0xffffffff;}
    else if(c==67){s.graphHistory[4][0]=s.graphHistory[5][0]=s.graphHistory[7][0]=15;s.support.native004B31F8=128;}
    else if(c>=68&&c<=75){const unsigned b[]={0,1,79,80,81,159,160,0xffffffff},a[]={0,1,59,60,61,119,120,0xffffffff};s.demographics.selectedSupportAverageA=b[c-68];s.demographics.selectedSupportAverageB=a[c-68];}
    else if(c==76)s.buildingTileCounts[0xd7]=0;
    else if(c==77)s.buildingTileCounts[0xd7]=-1;
    else if(c==78){s.buildingTileCounts[0xd7]=32767;s.feedback.sectorMask=0;}
    else if(c==79)s.feedback.sectorMask=0x8000;
    else if(c==80)s.feedback.sectorMask=0xffff;
    else if(c==82)for(auto& n:s.messages.notices)n.words[0]=65535;
    else if(c==85){const unsigned p[]={0xffff,0x8000,0x7fff,0,1,2,3,0xffff,0x8000};for(unsigned i=0;i<9;++i)s.messages.notices[i].words[1]=static_cast<std::uint16_t>(p[i]);}
    else if(c==86)for(auto& n:s.messages.notices)n.words[1]=10;
    else if(c==87){s.graphHistory[4][0]=s.graphHistory[5][0]=s.graphHistory[7][0]=INT_MAX;s.support.native004B31F8=0x80000000;s.demographics.selectedSupportAverageA=s.demographics.selectedSupportAverageB=0xffffffff;}
    return c<64?c:1;
}
AdvisoryInputs Inputs(unsigned c)
{
    NoticePriorities priorities{};NoticeDecayRates rates{};
    for(unsigned i=0;i<80;++i){priorities[i]=static_cast<std::int16_t>(int((i*3)%17)-8);rates[i]=c==86?0:static_cast<std::uint16_t>(i%7);}
    return AdvisoryInputs{NoticeInsertionInputs{priorities,c==81?1u:c==82?0xffffffffu:0u,c==83?1u:c==84?0xffffffffu:0u},rates};
}
unsigned Fingerprint(const MessageHistory& messages,const Random& r)
{
    unsigned h=2166136261u;for(const auto& n:messages.notices){for(auto w:n.words){h=(h^(w&255))*16777619u;h=(h^(w>>8))*16777619u;}for(auto b:n.bytes)h=(h^b)*16777619u;}
    auto v=r.State().crt;for(unsigned i=0;i<4;++i){h=(h^(v&255))*16777619u;v>>=8;}return h;
}
int NativeCases()
{
    const unsigned expected[]={0x42F40B48u,0x386FD8E3u,0x5D7643CBu,0x262456D1u,0xE05EB991u,0x0867EAE9u,0xFA7E995Fu,0x03014F07u,0xEDF0CDA6u,0x956B2CE7u,
        0x5C33CFC6u,0xE44262D5u,0x1AE444BCu,0x79544FEAu,0xECB38A04u,0x6F5438DCu,0x90E63409u,0x7CA2E852u,0x3D34DD5Fu,0x365FDD4Cu,
        0xB91BE6D6u,0xCFC15B84u,0xBD5517E6u,0x7317EF91u,0xA6FEAA1Cu,0x47DB4795u,0x7206A9F7u,0xEFC50890u,0x2CBC99E1u,0x36A602C9u,
        0x3E097FE7u,0xB47A8AB8u,0x22B01030u,0xD815952Bu,0x127B7E6Au,0xE481B7BCu,0x8487D0F0u,0x7D250B7Bu,0x24AFAA06u,0x985B0A6Du,
        0x3DB1EF77u,0x1C5CEF17u,0x4960E4A9u,0xD8C62F10u,0x688848B8u,0x985512BBu,0x8509D590u,0xA8840F61u,0x4EF10604u,0x8D44D8E4u,
        0x9E7C7308u,0xB44E8058u,0xB484E274u,0x7ADC3179u,0x81851112u,0x014FDB0Bu,0x10970418u,0xE9ED0C5Bu,0xF9730E14u,0xC9502EBDu,
        0x3AF5B054u,0x8F453280u,0x31708B42u,0x712197ACu,0xEA893835u,0x6890F877u,0xD4383365u,0x386FD8E3u,0xCC18BA40u,0xCC18BA40u,
        0x386FD8E3u,0x386FD8E3u,0x386FD8E3u,0x48C7DC0Cu,0x48C7DC0Cu,0x48C7DC0Cu,0x9EE7B25Fu,0x9EE7B25Fu,0x386FD8E3u,0x386FD8E3u,
        0x386FD8E3u,0x404D0281u,0x02578B47u,0xE99CBB02u,0xE99CBB02u,0xED506FB7u,0x1CFCBDD7u,0x11067F7Cu,0xD200CA30u};
    for(unsigned c=0;c<88;++c){auto s=std::make_unique<SimulationState>();Random r({0x12345678,Fixture(*s,c),0x4567});std::string error;const auto articles=s->messages.articles;const auto graphs=s->graphHistory;
        CHECK(UpdateAdvisories(*s,r,Inputs(c),error));CHECK(error.empty());if(Fingerprint(s->messages,r)!=expected[c]){std::fprintf(stderr,"case%u: %08X != %08X\n",c,Fingerprint(s->messages,r),expected[c]);return 1;}
        CHECK(s->messages.articles==articles);CHECK(s->graphHistory==graphs);CHECK(s->treasury==-99);CHECK(r.State().game==0x12345678);CHECK(r.State().feedback==0x4567);
    }
    const auto priorities=OriginalNoticePriorities();const auto rates=OriginalNoticeDecayRates();CHECK(priorities.has_value()==rates.has_value());
    if(priorities){auto s=std::make_unique<SimulationState>();Random r({1,Fixture(*s,88),2});std::string error;
        CHECK(UpdateAdvisories(*s,r,AdvisoryInputs{NoticeInsertionInputs{priorities,0,0},rates},error));CHECK(Fingerprint(s->messages,r)==expected[88]);}
    return 0;
}
int MissingAndInvalidInputs()
{
    auto s=std::make_unique<SimulationState>();Random r({1,Fixture(*s,0),2});const auto before=Fingerprint(s->messages,r);std::string error;
    CHECK(!UpdateAdvisories(*s,r,AdvisoryInputs{NoticeInsertionInputs{std::nullopt,0,0},Inputs(0).decayRates},error));CHECK(!error.empty());CHECK(Fingerprint(s->messages,r)==before);
    CHECK(!UpdateAdvisories(*s,r,AdvisoryInputs{NoticeInsertionInputs{Inputs(0).insertion.priorities,0,1},std::nullopt},error));CHECK(!error.empty());CHECK(Fingerprint(s->messages,r)==before);
    for(unsigned id:{80u,65535u,32768u}){s->messages.notices[6].words[0]=static_cast<std::uint16_t>(id);const auto hash=Fingerprint(s->messages,r);
        CHECK(!UpdateAdvisories(*s,r,Inputs(0),error));CHECK(!error.empty());CHECK(Fingerprint(s->messages,r)==hash);}
    const auto queue=s->messages.notices;
    CHECK(UpdateAdvisories(*s,r,AdvisoryInputs{NoticeInsertionInputs{std::nullopt,0xffffffffu,0},std::nullopt},error));CHECK(error.empty());
    for(unsigned i=0;i<9;++i){CHECK(s->messages.notices[i].words==queue[i].words);CHECK(s->messages.notices[i].bytes==queue[i].bytes);}
    const auto hash=Fingerprint(s->messages,r);
    CHECK(!InsertNotice(s->messages,Inputs(0).insertion,80,0,error));CHECK(!error.empty());CHECK(Fingerprint(s->messages,r)==hash);
    return 0;
}
int LoadedSummaryBindings()
{
    auto city=std::make_unique<CityModel>();
    const auto word=[&](unsigned index,unsigned value){for(unsigned i=0;i<4;++i)city->misc[index*4+i]=static_cast<std::uint8_t>(value>>(24-i*8));};
    word(0,0x122);word(3,1950);word(1019,3);
    // Actual loader4282BE: MISC18 ->4010, and4282C7: MISC19 ->50B4.
    // Native advisory profile1 has4010=60 and50B4=80.
    word(18,60);word(19,80);
    auto s=std::make_unique<SimulationState>();std::string error;CHECK(s->Load(*city,error));
    const auto loaded4010=s->demographics.selectedSupportAverageB,loaded50B4=s->demographics.selectedSupportAverageA;
    const auto seed=Fixture(*s,1);s->demographics.selectedSupportAverageB=loaded4010;s->demographics.selectedSupportAverageA=loaded50B4;
    Random r({1,seed,2});CHECK(UpdateAdvisories(*s,r,Inputs(1),error));
    CHECK(Fingerprint(s->messages,r)==0x386fd8e3u);return 0;
}
}
int main(){return NativeCases()||MissingAndInvalidInputs()||LoadedSummaryBindings();}
