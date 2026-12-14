#include "sim/Growth.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "growth_wear_expected.h"
#include <cstdio>
#include <memory>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL growth wear:%d profile%u: %s\n",__LINE__,profile,#c);return 1;}}while(0)
struct WearFixture
{
    std::unique_ptr<CityModel> city=std::make_unique<CityModel>();
    std::unique_ptr<SimulationState> state=std::make_unique<SimulationState>();
    unsigned x=16,y=28,id,feedback,seed,flags;int rate;
    explicit WearFixture(unsigned profile){const unsigned v=profile%16,role=profile/16;
        if(profile<1104)id=role<52?0x1d+role:role<65?0x5d+role-52:0x6c+role-65;
        else{const unsigned ids[]={0x49,0x61,0x69};id=ids[(profile-1104)/48];}
        feedback=v==0?2:v==13?0x8000:v==1||v==2||v==5||v==14||v==15?64:0;seed=v==9||v==10?20057:v==12?30091:0;flags=role%16;
        const int rates[]={0,100,0,38,39,0x10064,65535,32767,32768,0,1,-32769,-100,0,0,0};rate=rates[v];
        if(profile<1104){if(v==14)x=17;else if(v==15)y=29;}
        else{const auto j=profile-1104;const unsigned seeds[]={0,20057,30091},xs[]={0,126,16},ys[]={0,126,28};flags=j%16;rate=0;seed=seeds[j/16%3];feedback=0;x=xs[j/16%3];y=ys[j/16%3];}
        for(unsigned i=0;i<16384;++i){city->xbld[i]=static_cast<std::uint8_t>(i*17+profile*3);city->xbit[i]=static_cast<std::uint8_t>(i*19+profile*41);city->xzon[i]=static_cast<std::uint8_t>((i*7+profile)&0xf0);}
        const unsigned offsets[]={0,128,1,129},buildings[]={0x1d,0xdd,0xe3,0x70};
        for(unsigned bit=0;bit<4;++bit){const auto i=x*128+y+offsets[bit];city->xbld[i]=static_cast<std::uint8_t>(buildings[bit]);city->xzon[i]=bit&&profile%3==0?0xa7:0xa0;city->xbit[i]=static_cast<std::uint8_t>((city->xbit[i]&0xfb)|((flags&(1u<<bit))?4:0));}
        city->xbld[x*128+y]=static_cast<std::uint8_t>(id);
        for(unsigned i=0;i<256;++i){const unsigned raw=i==0?0x8000u:i==5?0x7fffu:i==6?0xffffu:(0x7ff0u+i*257)&65535u;state->buildingTileCounts[i]=static_cast<std::int16_t>(raw<32768?int(raw):int(raw)-65536);}
        for(unsigned i=0;i<16;++i)state->census.sectorCounts[i]=static_cast<std::uint16_t>(0xffffu+i);
        for(auto& account:state->accounts)account.rate=100;
        const bool road=(id>=0x1d&&id<=0x2b)||(id>=0x3f&&id<=0x46)||id==0x4b||id==0x4c||(id>=0x5d&&id<=0x60);
        const bool rail=(id>=0x2c&&id<=0x3e)||(id>=0x45&&id<=0x48)||id==0x4d||id==0x4e||(id>=0x6c&&id<=0x6f);
        state->accounts[road?10:rail?13:11].rate=rate;
    }
};
unsigned Snapshot(const WearFixture& f,const Random& random){unsigned hash=2166136261u;const auto add=[&](unsigned v,unsigned n){for(unsigned i=0;i<n;++i)hash=(hash^((v>>(8*i))&255))*16777619u;};
    for(const auto* field:{&f.city->xbld,&f.city->xbit,&f.city->xzon})for(auto v:*field)add(v,1);
    for(auto v:f.state->buildingTileCounts)add(static_cast<std::uint16_t>(v),2);for(auto v:f.state->census.sectorCounts)add(v,2);add(random.State().crt,4);add(random.State().feedback,4);return hash;
}
int main()
{
    for(unsigned profile=0;profile<8;++profile){auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();
        const int x=profile==5?17:16,y=28;const auto index=x*128+y;city->xbld[index]=profile>=4?0x49:0x1d;city->xbit[index]=0xff;
        Random random({7,0,static_cast<std::uint16_t>(profile==1||profile==2||profile==7?2:profile==5||profile==6?64:0)}),expected(random.State());std::string error;
        if(profile==0)city->xzon[index]=2;
        else if(profile==1)city->xbld[index]=0x51;
        else if(profile==7)city->xbld[index]=0xc6;
        else expected.Feedback(128);
        if(profile==6)state->accounts[11].rate=100;
        const auto saved=city->xbld;
        const bool ok=UpdateGrowthRoadRailBridgeWear(*city,*state,random,static_cast<std::int16_t>(x),y,error);
        CHECK(ok==(profile!=1&&profile!=7));CHECK(ok?error.empty():!error.empty());
        if(profile==3){expected.Crt();const auto b=(expected.Crt()&3)+1;CHECK(city->xbld[index]==b&&city->xbit[index]==0x7f);CHECK(state->buildingTileCounts[0x1d]==-1&&state->buildingTileCounts[b]==1);}
        else if(profile==4){expected.Crt();CHECK(city->xbld[index]==0&&city->xbit[index]==0xff);
            for(const auto offset:{128,1,129})CHECK(city->xbld[index+offset]==(expected.Crt()&3)+1);
        }else CHECK(city->xbld==saved&&city->xbit[index]==0xff);
        CHECK(random.State().crt==expected.State().crt&&random.State().feedback==expected.State().feedback&&random.State().game==7);
    }
    for(unsigned profile=8;profile<12;++profile){auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();city->xbld[0]=0x49;
        const int x=profile==8?-1:profile==9?128:0,y=profile==10?-1:profile==11?128:0;Random random({7,0,2});std::string error;
        CHECK(!UpdateGrowthRoadRailBridgeWear(*city,*state,random,static_cast<std::int16_t>(x),static_cast<std::int16_t>(y),error));CHECK(!error.empty()&&city->xbld[0]==0x49&&random.State().crt==0&&random.State().feedback==2);
    }
    for(unsigned profile=12;profile<15;++profile){auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();
        city->xbld[0]=profile==12?0:profile==13?0x1c:0x51;city->xzon[0]=profile==14?2:0;city->xbit[0]=0xff;
        const auto saved=city->xbld;Random random({7,0,2});std::string error;
        CHECK(UpdateGrowthRoadRailBridgeWear(*city,*state,random,0,0,error));CHECK(error.empty()&&city->xbld==saved&&city->xbit[0]==0xff&&state->buildingTileCounts[0]==0&&random.State().crt==0&&random.State().feedback==2);
    }
    static_assert(sizeof(growthWearExpected)/sizeof(growthWearExpected[0])==1248);
    for(unsigned profile=0;profile<1248;++profile){WearFixture f(profile);Random random({7,f.seed,static_cast<std::uint16_t>(f.feedback)}),expected(random.State());std::string error;
        CHECK(UpdateGrowthRoadRailBridgeWear(*f.city,*f.state,random,static_cast<std::int16_t>(f.x),static_cast<std::int16_t>(f.y),error)&&error.empty());CHECK(Snapshot(f,random)==growthWearExpected[profile].hash);
        for(unsigned i=0;i<growthWearExpected[profile].crt;++i)expected.Crt();for(unsigned i=0;i<growthWearExpected[profile].feedback;++i)expected.Feedback(128);
        CHECK(random.State().crt==expected.State().crt&&random.State().feedback==expected.State().feedback&&random.State().game==7);
    }
    return 0;
}
