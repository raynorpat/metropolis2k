#include "sim/EntityCreation.h"
#include "sim/DirtyRedraw.h"
#include "sim/DirtyRegion.h"
#include "sim/Random.h"
#include "airport_seaport_creation_expected.h"
#include <cstdio>
#include <memory>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL airport/seaport:%d profile%u: %s\n",__LINE__,profile,#c);return 1;}}while(0)
struct Fixture
{
    CityModel city;
    EntityCreationRuntime vehicles;
    DirtyRedrawRuntime dirty;
    EntityDirtyEnvironment environment;
    EntityDirtyTables tables;
    unsigned kind,shape,seed;
    std::int16_t x=17,y=29,orientation;
    explicit Fixture(unsigned requested):kind((requested>=800?requested-800:requested%768)/256),shape((requested>=800?requested-800:requested%768)%256/16),seed(requested%16)
    {
        const unsigned profile=requested>=800?requested-800:requested%768;
        const unsigned j=profile%256;city.xtxt.emplace();
        const std::int16_t orientations[]={0,2,1,-1,256,32767,-32768,16};orientation=orientations[j%8];
        vehicles.helicopterTimer=0xabcdef01;vehicles.shipX=-123;vehicles.shipY=456;
        environment.zoom=static_cast<std::int16_t>(j%4);environment.originX=static_cast<std::int16_t>(int(profile%5)*11-7);environment.originY=static_cast<std::int16_t>(int(profile%7)*13-9);
        const unsigned automatic[]={0,1,0x80000000u,0xffffffffu};environment.automaticInvalidate=automatic[j%4];environment.clip={-100000,-100000,100000,100000};
        dirty.dirty=j%2?MarkerRectangle{11,22,33,44}:MarkerRectangle{0,-1000,0,0};dirty.diagonalBounds={1000,1000,0,0};
        for(unsigned i=0;i<17;++i){tables.upper[i]=static_cast<std::uint8_t>(i*13+profile*17);tables.lower[i]=static_cast<std::uint8_t>(i*19+profile*23);tables.halfWidth[i]=static_cast<std::uint8_t>(i*29+profile*31);}
        for(unsigned i=0;i<kTileCount;++i){(*city.xtxt)[i]=static_cast<std::uint8_t>((i*7+profile)%201);city.xbit[i]=static_cast<std::uint8_t>(i*19+profile*41);city.altm[i]=static_cast<std::uint16_t>(i*313+profile*113);}
        city.xthg.emplace();for(unsigned i=0;i<kXthgSize;++i)(*city.xthg)[i]=static_cast<std::uint8_t>(i*37+profile*11);
        const std::uint8_t kinds[]={1,0x7f,0x80,0xfe,0xff};for(unsigned i=0;i<40;++i)(*city.xthg)[i*12]=kinds[(i+profile)%5];(*city.xthg)[0]=0;
        if(shape!=6){(*city.xthg)[(1+j%39)*12]=0;(*city.xthg)[39*12]=0;}
        auto& count=kind==0?vehicles.airplanes:kind==1?vehicles.helicopters:vehicles.ships;
        if(kind<2){
            if(shape==3)count=kind==0?2:1;if(shape==4)count=0x7fff;
            if(shape>=7&&shape<=9)(*city.xtxt)[17*128+29]=static_cast<std::uint8_t>(shape==7?200:shape==8?201:255);
            if(shape==10||shape==11)vehicles.native004D1864=shape==10?1:0x8000;
            if(shape==12||shape==13)count=shape==12?0xffff:0x8000;
            if(shape==14)environment.clip={0,0,1,1};if(shape==15)tables.minimumZoom[kind+1]=5;
        }else{
            if(shape==3)count=1;if(shape==4)count=0xffff;if(shape==8)count=0x7fff;if(shape==10)count=0x8000;
            if(shape==12){x=-32768;y=32767;}if(shape==13)x=y=-32766;if(shape==15)vehicles.native004D1864=0x8000;
            const auto tile=[](unsigned side,unsigned value){switch(side){case 0:return 2*128+value;case 1:return 126*128+value;case 2:return value*128+2;default:return value*128+126;}};
            if(shape!=1)for(unsigned side=0;side<4;++side){
                if(shape==2)for(unsigned v=0;v<128;++v)city.xter[tile(side,v)]=0x10;
                else for(unsigned v:{0u,17u,93u})city.xter[tile(side,v)]=0x10;
                const auto last=tile(side,shape==2?127:93);
                if(shape==5||shape==9)(*city.xtxt)[last]=static_cast<std::uint8_t>(shape==5?201:255);
                if(shape==7)(*city.xtxt)[last]=200;if(shape==14)(*city.xtxt)[tile(side,17)]=255;
                if(shape==11)city.xter[tile(side,111)]=0x11;
            }
            else for(unsigned side=0;side<4;++side)for(unsigned v=0;v<128;++v)city.xter[tile(side,v)]=0x0f;
        }
        if(requested>=768&&requested<800){
            const unsigned j=requested-768,side=j%4,mode=j/4;const unsigned seeds[]={11,4,7,1};seed=seeds[side];kind=shape=0;
            const int edgeX[]={0,69,127,44},edgeY[]={46,0,25,127};const auto edge=edgeX[side]*128+edgeY[side];
            (*city.xtxt)[edge]=mode%2==0?201:255;
            if(mode>=2&&mode<=4){x=static_cast<std::int16_t>(edgeX[side]);y=static_cast<std::int16_t>(edgeY[side]);(*city.xtxt)[edge]=mode==2?200:mode==3?201:0;}
            if(mode==5)orientation=256;if(mode==6)orientation=-32768;if(mode==7){x=y=127;orientation=0;}
        }
        if(requested>=800)vehicles.airplanes=1;
    }
    bool Run(Random& random,EntityCreationEffects& effects,std::string& error,const EntityDirtyTables* rules)
    {
        if(kind==0)return CreateAirplane(city,vehicles,random,dirty,x,y,orientation,environment,rules,effects,error);
        if(kind==1)return CreateHelicopter(city,vehicles,random,dirty,x,y,environment,rules,effects,error);
        return CreateShip(city,vehicles,random,x,y,effects,error);
    }
    unsigned Snapshot(const Random& random,const EntityCreationEffects& effects)const
    {
        unsigned h=2166136261u;
        const auto byte=[&](unsigned v){h=(h^(v&255))*16777619u;};
        const auto word=[&](unsigned v,unsigned n){for(unsigned i=0;i<n;++i)byte(v>>(i*8));};
        for(auto v:*city.xthg)byte(v);for(auto v:*city.xtxt)byte(v);
        for(auto v:{vehicles.airplanes,vehicles.helicopters,vehicles.ships,vehicles.native004D1864})word(v,2);
        word(vehicles.helicopterTimer,4);word(static_cast<std::uint16_t>(vehicles.shipX),2);word(static_cast<std::uint16_t>(vehicles.shipY),2);word(random.State().crt,4);
        for(auto v:{dirty.dirty.left,dirty.dirty.top,dirty.dirty.right,dirty.dirty.bottom})word(static_cast<unsigned>(v),4);
        for(auto v:dirty.diagonalBounds)word(v,2);word(effects.activeInvalidations,4);word(effects.shipSound?1:0,4);return h;
    }
};
int main()
{
    static_assert(sizeof(airportSeaportExpected)/sizeof(airportSeaportExpected[0])==816);
    for(unsigned profile=0;profile<816;++profile){
        auto f=std::make_unique<Fixture>(profile);const auto& expected=airportSeaportExpected[profile];
        const auto alt=f->city.altm;const auto flags=f->city.xbit;const auto terrain=f->city.xter;const auto buildings=f->city.xbld;const auto zones=f->city.xzon;
        Random random({7,f->seed,9}),next(random.State());EntityCreationEffects effects;std::string error="stale";
        CHECK(f->Run(random,effects,error,&f->tables));CHECK(error.empty());
        CHECK(f->Snapshot(random,effects)==expected.hash);
        for(unsigned i=0;i<expected.draws;++i)next.Crt();CHECK(random.State().crt==next.State().crt&&random.State().game==7&&random.State().feedback==9);
        CHECK(effects.activeInvalidations==expected.invalidations&&unsigned(effects.shipSound)==expected.sounds);
        CHECK(f->city.altm==alt&&f->city.xbit==flags&&f->city.xter==terrain);
        CHECK(f->city.xbld==buildings&&f->city.xzon==zones);
    }
    // Reached-owner failures roll back draws and all outputs, including dirty
    // geometry errors after a candidate record and marker were already created.
    for(unsigned profile=0;profile<6;++profile){
        auto f=std::make_unique<Fixture>(profile%3*256);Random random({7,0,9});EntityCreationEffects effects{123,true};std::string error;
        const auto before=f->Snapshot(random,effects);
        if(profile<3)f->city.xthg.reset();else f->environment.zoom=4;
        const bool ok=f->Run(random,effects,error,profile>=3?nullptr:&f->tables);
        CHECK(ok==(profile==5));
        if(!ok){CHECK(!error.empty());if(profile<3)f->city.xthg=Fixture(profile%3*256).city.xthg;CHECK(f->Snapshot(random,effects)==before);}
    }
    {const unsigned profile=768;auto f=std::make_unique<Fixture>(0);f->city.xthg.reset();(*f->city.xtxt)[17*128+29]=201;
        Random random({7,0,9});EntityCreationEffects effects{123,true};std::string error;CHECK(f->Run(random,effects,error,nullptr));CHECK(random.State().crt==0&&effects.activeInvalidations==0&&!effects.shipSound);}
    {const unsigned profile=769;auto f=std::make_unique<Fixture>(512+3*16);f->city.xthg.reset();f->x=-32768;f->y=32767;
        Random random({7,0,9});EntityCreationEffects effects{123,true};std::string error;CHECK(f->Run(random,effects,error,nullptr));CHECK(random.State().crt==0&&!effects.shipSound);}
    for(unsigned profile=770;profile<774;++profile){auto f=std::make_unique<Fixture>((profile%2)*256);f->x=profile<772?-1:128;
        Random random({7,0,9});EntityCreationEffects effects{123,true};std::string error;CHECK(!f->Run(random,effects,error,&f->tables));CHECK(random.State().crt==0&&effects.activeInvalidations==123&&effects.shipSound);}
    for(unsigned profile=800;profile<803;++profile){auto f=std::make_unique<Fixture>((profile-800)*256);
        Random random({7,0,9});EntityCreationEffects effects{123,true};std::string error;const auto before=f->Snapshot(random,effects);const auto text=f->city.xtxt;f->city.xtxt.reset();
        CHECK(!f->Run(random,effects,error,&f->tables));CHECK(!error.empty());CHECK(!f->city.xtxt);f->city.xtxt=text;CHECK(f->Snapshot(random,effects)==before);}
    for(unsigned profile=803;profile<805;++profile){auto f=std::make_unique<Fixture>(512+(profile==803?16:48));f->city.xtxt.reset();f->city.xthg.reset();
        Random random({7,0,9}),expected(random.State());if(profile==803)expected.Crt();EntityCreationEffects effects{123,true};std::string error;
        CHECK(f->Run(random,effects,error,nullptr));CHECK(error.empty());CHECK(random.State().crt==expected.State().crt&&!effects.shipSound&&effects.activeInvalidations==0);}
    for(unsigned profile=805;profile<807;++profile){auto f=std::make_unique<Fixture>((profile-805)*256);f->environment.zoom=4;
        Random random({7,0,9});EntityCreationEffects effects{123,true};std::string error;const auto before=f->Snapshot(random,effects);
        CHECK(!f->Run(random,effects,error,&f->tables));CHECK(!error.empty()&&f->Snapshot(random,effects)==before);}
    for(unsigned profile=807;profile<809;++profile){auto f=std::make_unique<Fixture>((profile-807)*256+48);f->city.xtxt.reset();
        Random random({7,0,9});EntityCreationEffects effects{123,true};std::string error;
        CHECK(!f->Run(random,effects,error,&f->tables));CHECK(!error.empty()&&random.State().crt==0&&effects.shipSound&&effects.activeInvalidations==123);}
    for(unsigned profile=809;profile<813;++profile){auto f=std::make_unique<Fixture>((profile%2)*256+(profile<811?48:160));f->city.xthg.reset();
        Random random({7,0,9});EntityCreationEffects effects{123,true};std::string error;
        CHECK(f->Run(random,effects,error,nullptr));CHECK(error.empty()&&random.State().crt==0&&!effects.shipSound&&effects.activeInvalidations==0);}
    std::puts("Airport/seaport creation: native packets and ownership controls pass");
}
