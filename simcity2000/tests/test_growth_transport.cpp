#include "sim/Growth.h"
#include "sim/OriginalTables.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "growth_transport_expected.h"
#include <cstdio>
#include <memory>
#include <vector>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL transport:%d profile%u: %s\n",__LINE__,profile,#c);return 1;}}while(0)
struct Fixture
{
    std::unique_ptr<CityModel> city=std::make_unique<CityModel>();
    std::unique_ptr<SimulationState> state=std::make_unique<SimulationState>();
    int x=32,y=32,zone=1,load=0,limit=100;unsigned seed=0,root=0;
    explicit Fixture(unsigned profile)
    {
        const auto shape=profile<160?profile%20:profile>=400?18:1,variant=profile<160?profile/20:2;
        const int loads[]={0,1,2,4};const unsigned seeds[]={0,1,11,0xffffffffu};
        load=loads[variant%4];seed=seeds[variant%4];root=variant/4?0xa5:0;
        city->xtxt.emplace();city->xund.emplace();city->xtrf.emplace();state->utilities.emplace();
        state->utilities->native004B11A0=0xfffffffe;state->utilities->native004B11A4=0x12345;state->utilities->native004B1200=0xffffffffu;
        for(unsigned i=0;i<4096;++i)(*city->xtrf)[i]=static_cast<std::uint8_t>(shape%3==0?250:(i*13+shape)%256);
        const auto tile=[&](int px,int py,int b=0x1d,int z=0,int t=0,int u=0,int a=0){
            const auto i=px*128+py;city->xbld[i]=static_cast<std::uint8_t>(b);city->xzon[i]=static_cast<std::uint8_t>(z);
            (*city->xtxt)[i]=static_cast<std::uint8_t>(t);(*city->xund)[i]=static_cast<std::uint8_t>(u);city->altm[i]=static_cast<std::uint16_t>(a);
        };
        if(shape==0){}
        else if(shape<4){for(int py=33;py<44;++py)tile(32,py);if(shape!=2)tile(32,44,0x70,3);if(shape==3)limit=4;}
        else if(shape==4){for(int px=26;px<39;++px)for(int py=33;py<41;++py)tile(px,py,(px+py)%4?0x1d:0x5d);tile(38,41,0x70,3);}
        else if(shape==5){x=-1;y=2;for(int py=2;py<8;++py)tile(0,py);tile(0,6,0x1d,0,0xfa);}
        else if(shape>=6&&shape<=9){const int kinds[]={0xec,0xed,0xe9,0xec};const auto kind=kinds[shape-6];
            for(int py=33;py<41;++py)tile(32,py,kind,0,0,kind==0xe9?1:0);
            if(shape==8){tile(32,41,0xe9,0,0,1);tile(32,42,0xec);tile(32,43,0x70,3);}else tile(32,41,0x70,3);
            if(shape==9)tile(32,36,0x1d);
            if(shape==7||shape==8){for(int py=33;py<44;++py)tile(32,py,0);
                if(shape==7){tile(32,33,0xed);tile(32,34,0x2c);tile(32,35,0xed);tile(32,36,0x70,3);}
                else{tile(32,33,0xe9);tile(32,34,0,0,0,1);tile(32,35,0xe9,0,0,1);tile(32,36,0x70,3);}}
        }
        else if(shape>=10&&shape<=12){const int kinds[]={0x3f,0x51,0x5d,0x61,0x5d,0x1d,0xec,0x1d,0xed,0x2c,0xed,0xec};
            for(int i=0;i<12;++i)tile(32,33+i,kinds[i]);tile(32,45,0x70,3);
            if(shape==11)for(int py=33;py<44;++py)tile(31,py,0x3f,0,0,0,0x7c00);
            if(shape==12)for(int py=33;py<44;++py)tile(31,py,0x2c);
        }
        else if(shape==13){for(int py=33;py<45;++py)tile(32,py,py==33||py==37||py==41?0xed:0x2c);tile(32,45,0xff);}
        else if(shape==14){for(int py=33;py<45;++py)tile(32,py,py==33||py==37||py==41?0xe9:0,0,0,1);tile(32,42,0xec);tile(32,43,0x1d);tile(32,44,0x70,3);}
        else if(shape==15){const int kinds[]={0xec,0x1d,0x3f,0x3f,0x1d,0x51,0x51,0x1d,0x5d,0x61,0x5d,0xec,0x1d};
            for(int i=0;i<13;++i)tile(32,33+i,kinds[i],0,0,0,i==3?0x7c00:0);tile(32,46,0x70,3);}
        else if(shape==16||shape==17){for(int px=29;px<36;++px)for(int py=33;py<40;++py)tile(px,py);tile(32,40,0x70,3);limit=shape==16?0:1;}
        else{std::vector<std::pair<int,int>> path;
            for(int px=0;px<12;px+=2){if(px%4==0)for(int py=2;py<127;++py)path.emplace_back(px,py);else for(int py=126;py>=2;--py)path.emplace_back(px,py);path.emplace_back(px+1,path.back().second);}
            const unsigned length=shape==18?512:513;for(unsigned i=0;i<length;++i)tile(path[i].first,path[i].second);
            tile(path[length].first,path[length].second,0x70,3);x=-1;y=2;limit=2000;
        }
        if(profile>=160&&profile<384){zone=int(profile-160)/16;city->xzon.fill(static_cast<std::uint8_t>((profile-160)%16));}
        else if(profile>=384&&profile<400){const int loads2[]={-32768,-1,0,1,2,255,32767,1};const int limits[]={100,100,100,100,100,100,100,-1,0,1,2,3,4,75,100,32767};load=loads2[(profile-384)%8];limit=limits[profile-384];}
        else if(profile>=400){tile(8,10,0);tile(0,1,0x70,3);load=2;seed=profile%2;root=profile<402?0:0xa5;city->xtrf->fill(250);}
    }
};
unsigned Snapshot(bool connected,const Fixture& f,const Random& random)
{
    unsigned hash=2166136261u;
    const auto add=[&](unsigned v,unsigned n=4){for(unsigned i=0;i<n;++i)hash=(hash^((v>>(8*i))&255))*16777619u;};
    const auto& u=*f.state->utilities;
    for(auto v:{unsigned(connected),random.State().crt,u.native004B11A0,u.native004B11A4,u.native004B1200})add(v);
    for(auto v:*f.city->xtrf)add(v,1);return hash;
}
int main()
{
    for(unsigned profile=404;profile<411;++profile){
        Fixture f(1);Random random({7,11,9});bool connected=true;std::string error;
        GrowthTransportInput input{32,32,1,2,100,0};
        std::optional<GrowthTransportTables> rules=GrowthTransportTables{};
        switch(profile-404){case 0:rules.reset();break;case 1:f.city->xtrf.reset();break;case 2:f.city->xtxt.reset();break;case 3:f.city->xund.reset();break;case 4:f.state->utilities.reset();break;case 5:input.zone=-1;break;case 6:input.zone=14;break;}
        const auto traffic=f.city->xtrf;const auto text=f.city->xtxt;const auto under=f.city->xund;const auto utilities=f.state->utilities;
        CHECK(!FindGrowthTransport(*f.city,*f.state,random,input,rules,connected,error));CHECK(!error.empty());
        CHECK(f.city->xtrf==traffic&&f.city->xtxt==text&&f.city->xund==under);
        CHECK(f.state->utilities.has_value()==utilities.has_value());
        if(utilities){const auto& u=*f.state->utilities;CHECK(u.native004B11A0==utilities->native004B11A0&&u.native004B11A4==utilities->native004B11A4&&u.native004B1200==utilities->native004B1200);}
        CHECK(connected&&random.State().crt==11&&random.State().game==7&&random.State().feedback==9);
    }
    if(!OriginalGrowthTransportTables())return 0;
    for(unsigned profile=0;profile<404;++profile){
        Fixture f(profile);Random random({7,f.seed,9});const auto saved=Snapshot(true,f,random);std::string error;bool connected=true;
        const GrowthTransportInput input{static_cast<std::int16_t>(f.x),static_cast<std::int16_t>(f.y),static_cast<std::int16_t>(f.zone),static_cast<std::int16_t>(f.load),static_cast<std::int16_t>(f.limit),static_cast<std::uint8_t>(f.root)};
        const bool ok=FindGrowthTransport(*f.city,*f.state,random,input,OriginalGrowthTransportTables(),connected,error);
        CHECK(random.State().game==7&&random.State().feedback==9);
        const auto expected=growthTransportExpected[profile];
        if(expected.capacity){CHECK(!ok&&!error.empty());CHECK(Snapshot(connected,f,random)==saved);continue;}
        CHECK(ok&&error.empty());CHECK(Snapshot(connected,f,random)==expected.hash);
        Random oracle({7,f.seed,9});for(unsigned i=0;i<expected.draws;++i)oracle.Crt();CHECK(random.State().crt==oracle.State().crt);
    }
    return 0;
}
