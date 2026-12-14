#include "sim/Notices.h"
#include "sim/SimulationState.h"
#include <cstdio>
#include <string>

#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL notices:%d: %s\n",__LINE__,#c);return 1;}}while(0)
namespace {
using namespace sc2k::sim;
NoticeDecayRates Fixture(MessageHistory& messages,unsigned c)
{
    NoticeDecayRates rates{};for(unsigned i=0;i<80;++i)rates[i]=static_cast<std::uint16_t>(i%7);
    const unsigned priority[]={6,5,4,3,2,1,0,0x8000,0x7fff};
    for(unsigned i=0;i<9;++i)messages.notices[i]={{static_cast<std::uint16_t>(i),static_cast<std::uint16_t>(priority[i])},{static_cast<std::uint8_t>(50+i),0,1,2}};
    messages.articles[5]={1,2,3,4,5};
    if(c==1){const unsigned values[]={0xffff,0x8000,0x7fff,0,1,2,3,0x8000,0x7fff};for(unsigned i=0;i<9;++i)messages.notices[i].words[1]=static_cast<std::uint16_t>(values[i]);}
    else if(c>=2&&c<=5){const unsigned values[]={0,65535,32768,32767};rates.fill(static_cast<std::uint16_t>(values[c-2]));}
    else if(c==6){const unsigned values[]={10,10,20,0,0,0,0,0x8000,0x7fff};for(unsigned i=0;i<9;++i)messages.notices[i].words[1]=static_cast<std::uint16_t>(values[i]);rates.fill(0);}
    else if(c==7){for(auto& n:messages.notices)n.words[1]=10;rates.fill(0);}
    else if(c==9)for(auto& n:messages.notices)n.words[0]=65535;
    else if(c==10){const unsigned ids[]={79,78,77,76,75,74,73,0xffff,0x8000};for(unsigned i=0;i<9;++i)messages.notices[i].words[0]=static_cast<std::uint16_t>(ids[i]);}
    else if(c==11){const unsigned values[]={1,0,1,0,1,0,1,0xffff,0x8000};for(unsigned i=0;i<9;++i){messages.notices[i].words[0]=0;messages.notices[i].words[1]=static_cast<std::uint16_t>(values[i]);}rates.fill(1);}
    else if(c>=12&&c<32){for(unsigned i=0;i<9;++i){messages.notices[i].words[0]=static_cast<std::uint16_t>((c*7+i*13)%80);messages.notices[i].words[1]=static_cast<std::uint16_t>((c*1307+i*7201)&65535);}for(unsigned i=0;i<80;++i)rates[i]=static_cast<std::uint16_t>((c*67+i*311)&65535);}
    return rates;
}
unsigned Fingerprint(const MessageHistory& messages)
{
    unsigned h=2166136261u;for(const auto& n:messages.notices){for(auto w:n.words){h=(h^(w&255))*16777619u;h=(h^(w>>8))*16777619u;}for(auto b:n.bytes)h=(h^b)*16777619u;}return h;
}
int NativeCases()
{
    const unsigned expected[]={0xB56FDD96u,0x503E34B2u,0xFE110DB5u,0xAA92ACE6u,0xAA92ACE6u,0xAA92ACE6u,0xD27FFF6Au,0xF376C27Au,0xFE110DB5u,0x4E4DDBDBu,0x8A576824u,0x8E735DBAu,0x51D14C6Au,0x5408DD21u,0xB044027Eu,0x6B9EEA32u,0x93771C61u,0xB476787Fu,0xD469CC2Bu,0xE8FB6F6Bu,0xBEB1938Au,0x437CD035u,0xBA13EE8Fu,0x9C618CFFu,0x25C67A42u,0x52C72270u,0x05EC1343u,0x38B43CDFu,0x7853A462u,0x580DE007u,0xADC41CDDu,0x2AA2D17Cu,0xAAADD3E9u};
    for(unsigned c=0;c<32;++c){MessageHistory messages;const auto rates=Fixture(messages,c);const auto articles=messages.articles;std::string error;
        CHECK(AgeNotices(messages,rates,c==8?1u:c==9?0xffffffffu:0u,error));CHECK(error.empty());CHECK(Fingerprint(messages)==expected[c]);CHECK(messages.articles==articles);
    }
    const auto original=OriginalNoticeDecayRates();
    if(original){MessageHistory messages;Fixture(messages,0);std::string error;CHECK(AgeNotices(messages,original,0,error));CHECK(Fingerprint(messages)==expected[32]);}
    return 0;
}
int RejectedAndBypassedInputs()
{
    for(unsigned id:{80u,65535u,32768u}){MessageHistory messages;const auto rates=Fixture(messages,0);messages.notices[6].words[0]=static_cast<std::uint16_t>(id);const auto before=Fingerprint(messages);std::string error;
        CHECK(!AgeNotices(messages,rates,0,error));CHECK(!error.empty());CHECK(Fingerprint(messages)==before);
        CHECK(AgeNotices(messages,std::nullopt,0xffffffffu,error));CHECK(error.empty());CHECK(Fingerprint(messages)==before);
    }
    MessageHistory messages;Fixture(messages,0);const auto before=Fingerprint(messages);std::string error;
    CHECK(!AgeNotices(messages,std::nullopt,0,error));CHECK(!error.empty());CHECK(Fingerprint(messages)==before);return 0;
}
}
int main(){return NativeCases()||RejectedAndBypassedInputs();}
