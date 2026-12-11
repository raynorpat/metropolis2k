#include "sim/MonthlyLedger.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "monthly_ledger_expected.h"
#include <cstdio>
#include <memory>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL ledger:%d: %s\n",__LINE__,#c);return 1;}}while(0)
using namespace sc2k::sim;
struct Hash
{
    unsigned value=2166136261u;
    void Add(unsigned bits,unsigned size=4){for(unsigned i=0;i<size;++i)value=(value^((bits>>(i*8))&255))*16777619u;}
    void Queue(const MessageHistory& m){for(const auto& r:m.notices){for(auto v:r.words)Add(v,2);for(auto v:r.bytes)Add(v,1);}}
    void Accounts(const SimulationState& s){for(const auto& a:s.accounts){for(auto v:a.amountHistory)Add(v);for(auto v:a.rateHistory)Add(v);Add(a.amount);Add(a.rate);Add(a.accrual);}}
};
int main()
{
    const int values[]={0,1,-1,2147483647,(-2147483647-1),65535,-65535};
    for(unsigned profile=0;profile<324;++profile){
        auto s=std::make_unique<SimulationState>();
        unsigned slot=0;
        for(auto& a:s->accounts){
            for(auto& v:a.amountHistory)v=values[(slot++ + profile)%7];
            for(auto& v:a.rateHistory)v=values[(slot++ + profile)%7];
            a.amount=values[(slot++ + profile)%7];a.rate=values[(slot++ + profile)%7];a.accrual=values[(slot++ + profile)%7];
        }
        for(unsigned i=0;i<256;++i)s->buildingTileCounts[i]=static_cast<std::int16_t>(int((i*733+profile*1999)&65535)-32768);
        if(profile>=32&&profile<288){s->buildingTileCounts.fill(0);s->buildingTileCounts[profile-32]=profile&1?-32768:32767;}
        s->settlementLatch=profile&1?0x80000000u:0;s->bondInterestRateSum=values[profile%7];
        s->support.native004B301C=static_cast<std::uint16_t>(profile*7919);
        s->feedback.native004B20C4=profile*0x1234567u;s->census.population=profile*0x3456789u;
        s->settings.policies=profile<20?(1u<<(profile%20)):(profile&1?0xffffffffu:0);
        s->settings.eventSuppression=profile==296?0x80000000u:0;s->treasury=profile%4==0?2147483647:50000;
        for(unsigned i=0;i<9;++i)s->messages.notices[i]={{static_cast<std::uint16_t>(100+i),static_cast<std::uint16_t>((8-i)*3)},{static_cast<std::uint8_t>(50+i),0,1,2}};
        NoticePriorities priorities;for(unsigned i=0;i<80;++i)priorities[i]=static_cast<std::int16_t>(int((i*7)%31)-15);
        const unsigned seeds[]={3,1,0,4},policySeeds[]={84,204,96,79,155,182,47,30,57,133,25,8,35,231,3,123,106,226,302,101};
        unsigned seed=seeds[profile%4];const unsigned disabled=profile==292?0x80000000u:0,suppressed=profile==288?1:0,month=profile%12;
        if(profile>=300&&profile<304){const int amounts[]={57195,57196,57197,-1};seed=3;s->treasury=amounts[profile-300];}
        if(profile>=304){seed=policySeeds[profile-304];s->treasury=2147483647;s->settings.policies=profile&1?0xffffffffu:0;
            const int p[]={30,24,15};priorities[41]=static_cast<std::int16_t>(p[profile%3]);}
        Hash input;
        for(auto v:{month,s->settlementLatch,static_cast<unsigned>(s->bondInterestRateSum),unsigned(s->support.native004B301C),s->feedback.native004B20C4,
            s->census.population,s->settings.policies,seed,static_cast<unsigned>(s->treasury),s->settings.eventSuppression,disabled,suppressed})input.Add(v);
        input.Accounts(*s);for(auto v:s->buildingTileCounts)input.Add(v,2);for(auto v:priorities)input.Add(v,2);input.Queue(s->messages);
        CHECK(input.value==ledgerExpected[profile][0]);
        Random random({7,seed,9});MonthlyLedgerEffects effects;std::string error;
        CHECK(UpdateMonthlyLedger(*s,random,month,NoticeInsertionInputs{priorities,disabled,suppressed},effects,error));
        Hash output;output.Accounts(*s);output.Add(s->settlementLatch);output.Add(s->settings.policies);output.Add(random.State().crt);
        output.Add(effects.crtDraws);output.Add(effects.selectedPolicy.has_value());output.Add(effects.selectedPolicy.value_or(0));output.Queue(s->messages);
        CHECK(output.value==ledgerExpected[profile][1]);CHECK(random.State().game==7&&random.State().feedback==9);
    }
    auto s=std::make_unique<SimulationState>();s->accounts[0].accrual=123;s->settings.policies=0x80000000;
    Random random({7,3,9});MonthlyLedgerEffects effects{99,17};std::string error;
    CHECK(!UpdateMonthlyLedger(*s,random,12,NoticeInsertionInputs{std::nullopt,0,0},effects,error));
    CHECK(s->accounts[0].accrual==123&&random.State().crt==3&&effects.crtDraws==99&&effects.selectedPolicy==17);
    s->treasury=2147483647;
    CHECK(!UpdateMonthlyLedger(*s,random,11,NoticeInsertionInputs{std::nullopt,0,0},effects,error));
    CHECK(s->accounts[0].accrual==123&&s->settlementLatch==0&&s->settings.policies==0x80000000&&random.State().crt==3&&effects.crtDraws==99);
    return 0;
}
