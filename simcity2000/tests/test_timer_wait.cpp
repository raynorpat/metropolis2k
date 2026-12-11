#include "sim/TimerWait.h"
#include "timer_wait_expected.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <stdexcept>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL timer wait:%d: %s\n",__LINE__,#c);return 1;}}while(0)
struct Api
{
    struct Message{unsigned id;};
    std::uint32_t& busy;unsigned ticks=0,peeks=0,filters=0,translations=0,dispatches=0;
    bool consume=false,nested=false,entered=false,observed=true,throws=false;
    unsigned TickCount(){++ticks;return 100;}
    bool PeekTimer(Message& message){++peeks;observed&=busy==1;message.id=peeks;return true;}
    bool PreTranslate(Message&){++filters;observed&=busy==1;if(throws)throw std::runtime_error("callback");return consume;}
    void Translate(Message&){++translations;observed&=busy==1;}
    void Dispatch(Message&){++dispatches;observed&=busy==1;if(nested&&!entered){entered=true;sc2k::sim::WaitForTimerMessages(busy,0,*this);observed&=busy==1;}}
};
struct ScriptApi
{
    using Message=std::array<unsigned,7>;
    const TimerWaitExpected& fixture;std::uint32_t& busy;
    unsigned hash=2166136261u,ticks=0,peeks=0,depth=1;bool entered=false;
    void Add(unsigned v,unsigned size){for(unsigned i=0;i<size;++i)hash=(hash^((v>>(8*i))&255))*16777619u;}
    void Record(unsigned kind,unsigned value=0,const Message* message=nullptr)
    {
        Add(kind,1);Add(depth,4);Add(busy,4);Add(value,4);
        for(unsigned i=0;i<7;++i)Add(message?(*message)[i]:0,4);
    }
    unsigned TickCount(){if(ticks>=8)throw std::runtime_error("unexpected extra tick call");const auto value=fixture.ticks[ticks<5?ticks:4];++ticks;Record(0,value);return value;}
    unsigned PeekTimer(Message& message)
    {
        ++peeks;const unsigned result=fixture.peek==0||(fixture.peek==2&&peeks%2==0)?0:fixture.peek==3?0x80000000u:1;
        Message next{0x1234,fixture.peek==3?0x12u:0x113u,peeks,0x4567,0x89abcdef,0x80000000,0x7fffffff};
        Record(1,result,result?&next:nullptr);if(result)message=next;
        if(fixture.mutations&1)busy=0x1111+depth;return result;
    }
    unsigned PreTranslate(Message& message)
    {
        Record(2,fixture.filtered,&message);
        if(fixture.mutations&2){busy=0x2222+depth;message[0]^=65535;message[1]=0x404;message[2]+=10;message[3]^=0xffffffff;message[4]+=1;}
        return fixture.filtered;
    }
    void Translate(Message& message){Record(3,0,&message);if(fixture.mutations&4){busy=0x3333+depth;++message[6];}}
    void Dispatch(Message& message)
    {
        Record(4,0,&message);if(fixture.mutations&4)busy=0x4444+depth;
        if(fixture.nested&&!entered&&depth==1){
            entered=true;depth=2;sc2k::sim::WaitForTimerMessages(busy,3,*this);Record(5);
            depth=1;Record(6,0,&message);
        }
    }
};
int main()
{
    std::uint32_t busy=0xa5a5a5a5;Api api{busy};
    sc2k::sim::WaitForTimerMessages(busy,0,api);
    CHECK(busy==0xa5a5a5a5&&api.ticks==2&&api.peeks==1&&api.filters==1&&api.translations==1&&api.dispatches==1&&api.observed);
    Api filtered{busy};filtered.consume=true;sc2k::sim::WaitForTimerMessages(busy,0,filtered);
    CHECK(busy==0xa5a5a5a5&&filtered.filters==1&&filtered.translations==0&&filtered.dispatches==0);
    Api nested{busy};nested.nested=true;sc2k::sim::WaitForTimerMessages(busy,0,nested);
    CHECK(busy==0xa5a5a5a5&&nested.dispatches==2&&nested.observed);
    Api exceptional{busy};exceptional.throws=true;bool caught=false;
    try{sc2k::sim::WaitForTimerMessages(busy,0,exceptional);}catch(const std::runtime_error&){caught=true;}
    CHECK(caught&&busy==1); // Native only restores on normal return.
    for(const auto& fixture:timerWaitExpected){
        busy=fixture.busy;ScriptApi script{fixture,busy};
        sc2k::sim::WaitForTimerMessages(busy,fixture.duration,script);script.Record(5);
        CHECK(script.hash==fixture.output&&busy==fixture.busy);
    }
    return 0;
}
