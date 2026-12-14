#include "sim/MonthlyLedger.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <utility>
namespace sc2k::sim {
namespace {
std::int32_t Signed(std::uint32_t bits)
{
    return bits<=0x7fffffffu?static_cast<std::int32_t>(bits):-1-static_cast<std::int32_t>(0xffffffffu-bits);
}
std::int32_t Add(std::int32_t a,std::int32_t b){return Signed(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));}
std::int32_t Negate(std::int32_t a){return Signed(0u-static_cast<std::uint32_t>(a));}
std::int32_t Policy(unsigned id,const std::array<AccountingRecord,16>& a,std::uint32_t population,std::uint32_t feedback)
{
    const auto r=a[0].amount,c=a[1].amount,i=a[2].amount;
    switch(id){
    case 0:return c;
    case 1:return r;
    case 2:return Add(c,c);
    case 3:return r/2;
    case 4:case 11:return r/-3;
    case 5:return c/-6;
    case 6:case 18:return Negate(r/2);
    case 7:case 14:return Negate(r/4);
    case 8:case 10:return r/-6;
    case 9:return r/-5;
    case 12:return Negate(c);
    case 13:case 19:return Negate(i);
    case 15:return c/-3;
    case 16:return Signed(0u-(population+feedback));
    case 17:return 0;
    default:return 0; // Private caller visits only native indices0..19.
    }
}
}
std::int32_t OrdinanceAmount(const SimulationState& state,unsigned id)
{
    return Policy(id,state.accounts,state.census.population,state.feedback.native004B20C4);
}
bool UpdateMonthlyLedger(SimulationState& state,Random& random,unsigned month,
    const NoticeInsertionInputs& notices,MonthlyLedgerEffects& effects,std::string& error)
{
    if(month>=12){error="Monthly ledger month is outside0..11";return false;}
    auto accounts=state.accounts;auto messages=state.messages;auto policies=state.settings.policies;
    Random next(random.State());MonthlyLedgerEffects output;
    for(auto& a:accounts){
        a.amountHistory[month]=a.amount;a.rateHistory[month]=a.rate;
        a.accrual=Add(a.accrual,Signed(static_cast<std::uint32_t>(a.amount)*static_cast<std::uint32_t>(a.rate)));
    }
    const auto count=[&](unsigned id){return static_cast<int>(state.buildingTileCounts[id]);};
    // 00463EEC copies 004B50E8 (outstanding bonds). The account rate
    // already includes the average interest rate and principal.
    accounts[4].amount=Signed(state.bondCount);
    accounts[5].amount=count(0xd2)/9;accounts[6].amount=count(0xd3)/9;
    accounts[7].amount=count(0xd1)/9;accounts[8].amount=count(0xd6)/9;accounts[9].amount=count(0xd9)/16;
    for(unsigned i=10;i<16;++i)accounts[i].amount=0;
    const auto add=[&](unsigned account,int value){accounts[account].amount=Add(accounts[account].amount,value);};
    for(unsigned id=0x1d;id<0x70;++id){
        if((id>=0x1d&&id<0x2c)||(id>=0x3f&&id<0x47)||id==0x4b||id==0x4c||(id>=0x5d&&id<0x61))add(10,count(id));
        if((id>=0x2c&&id<0x3f)||(id>=0x45&&id<0x49)||(id>=0x6c&&id<0x70)||id==0x4d||id==0x4e)add(13,count(id));
        if((id>=0x51&&id<0x5d)||id==0x6a||id==0x6b)add(12,count(id));
        if((id>=0x61&&id<0x6c)||(id>=0x49&&id<0x51))add(11,count(id));
        if(id>=0x3f&&id<0x43)add(15,count(id));
    }
    const auto support=state.support.native004B301C;
    accounts[14].amount=count(0xe9)+(support<32768?int(support):int(support)-65536);
    add(13,count(0xed));add(10,(count(0xec)/4)*250);
    accounts[3].amount=0;
    for(unsigned id=0;id<20;++id)if((policies&(1u<<id))!=0)add(3,Policy(id,accounts,state.census.population,state.feedback.native004B20C4));
    const auto crt=[&](){++output.crtDraws;return next.Crt();};
    if(state.settings.eventSuppression==0&&(crt()&7)==0&&int(crt()+50000)<state.treasury){
        const auto id=static_cast<std::uint8_t>(crt()%20);output.selectedPolicy=id;policies|=1u<<id;
        if(!InsertNotice(messages,notices,41,id,error))return false;
    }
    state.accounts=accounts;state.messages=std::move(messages);state.settings.policies=policies;
    if(month==11)state.settlementLatch=1;
    random=next;effects=output;error.clear();return true;
}
}
