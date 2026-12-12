#include "sim/EntityTransport.h"
#include "sim/Random.h"
#include "entity_transport_expected.h"
#include <memory>
#include <cstdio>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL entity transport:%d profile%u: %s\n",__LINE__,profile,#c);return 1;}}while(0)
EntityTransportTables SyntheticRules()
{
    return {{-2,3,0,0},{0,0,-2,3},{0,3,0,-2},{-2,0,3,0},{-65,301,-511,32767},{300,-1000,513,-32768},{1,2,3,0},{3,2,0,1},{2,-2,0,0},{0,0,2,-2}};
}
struct Fixture
{
    std::unique_ptr<CityModel> city=std::make_unique<CityModel>();EntityCreationRuntime vehicles;
    EntityTransportTables tables;unsigned entry=0,free=3;std::uint32_t game;std::uint16_t feedback;std::int16_t x=32,y=48,direction=0,kind=10;bool synthetic;
    void Tile(int a,int b,int building=0,int marker=0,int pipe=0,int bits=0){if(a>=0&&a<128&&b>=0&&b<128){const auto i=a*128+b;city->xbld[i]=static_cast<std::uint8_t>(building);(*city->xtxt)[i]=static_cast<std::uint8_t>(marker);(*city->xund)[i]=static_cast<std::uint8_t>(pipe);city->xbit[i]=static_cast<std::uint8_t>(bits);}}
    void Route(int a,int b,unsigned mask,int type=10){for(unsigned d=0;d<4;++d)if(mask&(1u<<d))Tile(a+tables.routeDx[d],b+tables.routeDy[d],type==10?0x2c:0,0,type==10?0:1);}
    explicit Fixture(unsigned profile,const EntityTransportTables* original=nullptr):tables(profile>=1824?SyntheticRules():original?*original:EntityTransportTables{}),synthetic(profile>=1824)
    {
        city->xtxt.emplace();city->xund.emplace();city->xthg.emplace();const unsigned extra[]={1376,1569,1188,1376};const unsigned core=!synthetic?profile:profile>=1904?extra[profile-1904]:profile<1840?1376+profile-1824:profile<1856?1184+profile-1840:profile<1872?1568+profile-1856:profile<1888?800+profile-1872:profile<1896?1568+profile-1888:1184+profile-1896;
        if(profile>=1872&&profile<1896){tables.routeDx={-32768,-2,0,0};tables.routeDy={-32768,0,2,-2};}
        if(profile>=1888&&profile<1896){tables.trainDx={-32766,3,0,-2};tables.trainDy={-32766,0,3,0};}
        if(profile>=1896&&profile<1904){tables.ferryDx={-32768,3,0,0};tables.ferryDy={-32768,0,-2,3};}
        const unsigned games[]={0,1,2,0xffffffffu};const std::uint16_t feedbacks[]={0,1,2,0x8000,0xffff};game=games[core%4];feedback=feedbacks[core%5];
        if(core<768){entry=0;if(core<256)Tile(32,48,core);else if(core<512){kind=0;Tile(32,48,0,0,core-256);}else{kind=0;Tile(32,48,core-512);}}
        else if(core<800){const unsigned j=core-768;const std::int16_t kinds[]={10,0,266,-1},xs[]={-32768,-1,0,127,128,32767,32,32};kind=kinds[j%4];x=xs[j/4];Tile(x,48,0x70,j%4<2?200:201,1);}
        else if(core<1056){const unsigned j=core-800;entry=1;const std::int16_t kinds[]={10,0,266,-1},dirs[]={0,1,2,3,-1,-32768,32767,266};kind=kinds[j/64];direction=dirs[j%8];Route(32,48,j%16,kind);
            if(j%32>=16)for(unsigned d=0;d<4;++d)(*city->xtxt)[(32+tables.routeDx[d])*128+48+tables.routeDy[d]]=d%2==0?200:201;}
        else if(core<1184){const unsigned j=core-1056,shape=j/16;entry=2;
            if(shape==0){free=0;x=-32768;}else if(shape==1)Tile(32,48,1);else if(shape==2)Tile(32,48,0,1);else if(shape==3)Tile(32,48,0,201);else if(shape==4)vehicles.ferries=3;else if(shape==5)vehicles.ferries=65535;else if(shape==6)free=1;else vehicles.ferries=0x7fff;}
        else if(core<1312){const unsigned j=core-1184,shape=j/8;entry=3;const unsigned counts[]={0,3,4,0x7fff,65535,0x8000},holes[]={0,1,2,3,39};vehicles.ferries=static_cast<std::uint16_t>(counts[shape%6]);free=holes[j%5];
            for(unsigned d=0;d<4;++d)Tile(32+tables.ferryDx[d],48+tables.ferryDy[d],shape%4!=1?0:d%2,shape%4==2&&d%2?201:0,0,shape%4!=3||d%2?4:0);if(shape==15){x=-1;y=0;}}
        else if(core<1568){const unsigned j=core-1312,shape=j/16;entry=4;Tile(32,48,0x2c+j%10);const unsigned masks[]={15,1,2,4,8,0};Route(32,48,masks[j%6]);
            if(shape<4)free=shape;else if(shape==4)free=39;else if(shape==5)vehicles.trains=4;else if(shape==6)vehicles.trains=5;else if(shape==7)vehicles.trains=65535;else if(shape==8)vehicles.trains=0x8000;
            else if(shape==9)Tile(32,48,0x2c,201);else if(shape==10)Tile(32,48,0x36);else if(shape==11)Tile(32,48,0x5a);else if(shape==12)x=1;else if(shape==13)x=125;else if(shape==14){x=2;y=124;Tile(2,124,0x2c);Route(2,124,15);}}
        else{const unsigned j=core-1568,shape=j/16;entry=5;const unsigned holes[]={0,1,2,3,39};free=holes[j%5];for(unsigned d=0;d<4;++d)if(j%16&(1u<<d)){const int a=32+tables.trainDx[d],b=48+tables.trainDy[d];Route(a,b,15);Tile(a,b,0x2c);}
            if(shape==1)vehicles.trains=4;else if(shape==2)vehicles.trains=5;else if(shape==3)vehicles.trains=65535;else if(shape==4)x=y=0;else if(shape==5)x=y=127;else if(shape==6){x=-32768;y=32767;}
            else if(shape==15){city->xbld.fill(0);city->xtxt->fill(0);Tile(32,47,0x2c);Tile(34,48,0x2c);Tile(35,48,0x2c);}}
        if(profile>=1872&&profile<1904){x=y=-32768;if(profile<1888)Tile(0,0,0x2c);else if(profile<1896){free=3;Tile(2,2,0x2c);Route(2,2,15);}else{free=3;Tile(0,0,0,0,0,4);}}
        if(profile==1904||profile==1905)vehicles.trains=6;if(profile==1906)vehicles.ferries=3;if(profile==1907)(*city->xtxt)[32*128+48]=200;
        for(unsigned i=0;i<480;++i)(*city->xthg)[i]=static_cast<std::uint8_t>(i*37+profile*11);for(unsigned i=0;i<40;++i)(*city->xthg)[i*12]=1;for(unsigned i=1;i<=free;++i)(*city->xthg)[i*12]=0;
    }
    bool Run(Random& random,const EntityTransportTables* supplied,std::uint16_t& result,std::string& error)
    {
        bool ok=false,flag=false;std::int16_t selected=-1;
        if(entry==0){ok=CanEntityUseTransport(*city,x,y,kind,flag,error);if(ok)result=flag?1:0;}
        else if(entry==1){ok=FindEntityTransportDirection(*city,random,x,y,direction,kind,supplied,selected,error);if(ok)result=static_cast<std::uint16_t>(selected);}
        else if(entry==2){ok=CreateFerry(*city,vehicles,random,x,y,error);if(ok)result=0;}
        else if(entry==3){ok=CreateFerriesNear(*city,vehicles,random,x,y,supplied,error);if(ok)result=0;}
        else if(entry==4){ok=CreateTrain(*city,vehicles,random,x,y,supplied,flag,error);if(ok)result=flag?1:0;}
        else{ok=CreateTrainNear(*city,vehicles,random,x,y,supplied,error);if(ok)result=0;}
        return ok;
    }
    unsigned Snapshot(const Random& random,std::uint16_t result)const
    {
        unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){for(unsigned i=0;i<n;++i)h=(h^((v>>(i*8))&255))*16777619u;};
        for(auto v:*city->xthg)add(v,1);for(auto v:*city->xtxt)add(v,1);add(random.State().game,4);add(random.State().feedback,2);add(vehicles.ferries,2);add(vehicles.trains,2);add(result,2);return h;
    }
};
int main()
{
    static_assert(sizeof(entityTransportExpected)/sizeof(entityTransportExpected[0])==1908);
    {const unsigned profile=1904;CHECK(bool(OriginalEntityTransportTables())==bool(SC2K_EXPECT_ENTITY_TRANSPORT_TABLES));}
    unsigned cases=0;
    for(unsigned profile=0;profile<1908;++profile){const auto original=OriginalEntityTransportTables();
        if(!original&&profile>=800&&profile<1824&&!(profile>=1056&&profile<1184))continue;
        Fixture f(profile,original?&*original:nullptr);const auto* tables=f.synthetic?&f.tables:original?&*original:nullptr;++cases;
        Random random({f.game,9,f.feedback}),next(random.State());std::uint16_t result=0x1234;std::string error="stale";const auto& native=entityTransportExpected[profile];
        const auto buildings=f.city->xbld,flags=f.city->xbit;const auto pipes=f.city->xund;
        CHECK(f.Run(random,tables,result,error));CHECK(error.empty());CHECK(result==native.result&&f.Snapshot(random,result)==native.hash);
        for(unsigned i=0;i<native.gameDraws;++i)next.Game(2);for(unsigned i=0;i<native.feedbackDraws;++i)next.Feedback(4);
        CHECK(random.State().game==next.State().game&&random.State().feedback==next.State().feedback&&random.State().crt==9);CHECK(f.city->xbld==buildings&&f.city->xbit==flags&&f.city->xund==pipes);
    }
    // These exercise the public output parameters directly: errors must leave
    // nondefault sentinels intact, including after tentatively consumed draws.
    {const unsigned profile=1909;CHECK(cases==(SC2K_EXPECT_ENTITY_TRANSPORT_TABLES?1908u:1012u));}
    for(unsigned profile=0;profile<6;++profile){Fixture f(profile<=1?1824:profile==2?1857:profile==3?1120:profile==4?0:1056);
        Random random({f.game,9,f.feedback});const std::uint16_t marker=1234;const auto before=f.Snapshot(random,marker);const auto text=f.city->xtxt,pipes=f.city->xund;const auto things=f.city->xthg;
        std::string error;bool ok,flag=true;std::int16_t direction=1234;
        if(profile==0){f.kind=0;f.city->xund.reset();const unsigned d=f.tables.routeOrderB[0];f.city->xbld[(32+f.tables.routeDx[d])*128+48+f.tables.routeDy[d]]=0x70;ok=FindEntityTransportDirection(*f.city,random,32,48,0,0,&f.tables,direction,error);CHECK(direction==1234);}
        else if(profile==1||profile==2){f.city->xthg.reset();if(profile==1)ok=CreateTrain(*f.city,f.vehicles,random,32,48,&f.tables,flag,error);else{f.city->xbld.fill(0);const int a=32+f.tables.trainDx[1],b=48+f.tables.trainDy[1];f.Tile(32+f.tables.trainDx[0],48+f.tables.trainDy[0],0x2c);f.Route(a,b,1);f.Tile(a,b,0x2c);ok=CreateTrainNear(*f.city,f.vehicles,random,32,48,&f.tables,error);}CHECK(flag);}
        else if(profile==3){f.city->xtxt.reset();ok=CreateFerry(*f.city,f.vehicles,random,32,48,error);}
        else if(profile==4){f.city->xtxt.reset();ok=CanEntityUseTransport(*f.city,32,48,10,flag,error);CHECK(flag);}
        else{ok=FindEntityTransportDirection(*f.city,random,32,48,0,10,nullptr,direction,error);CHECK(direction==1234);}
        CHECK(!ok&&!error.empty());
        if(profile==0)CHECK(!f.city->xund);else CHECK(f.city->xund==pipes);
        if(profile==1||profile==2)CHECK(!f.city->xthg);else CHECK(f.city->xthg==things);
        if(profile==3||profile==4)CHECK(!f.city->xtxt);else CHECK(f.city->xtxt==text);
        f.city->xtxt=text;f.city->xthg=things;f.city->xund=pipes;
        CHECK(f.Snapshot(random,marker)==before&&random.State().crt==9);
    }
    for(unsigned profile=0;profile<7;++profile){Fixture f(profile==0?1056:profile==1?1072:profile==2?1840:profile==3?1824:profile==4?768:profile==5?0:512+0x70);
        Random random({f.game,9,f.feedback});std::string error;bool ok,flag=true;
        if(profile==0||profile==1){f.city->xtxt.reset();ok=CreateFerry(*f.city,f.vehicles,random,f.x,f.y,error);}
        else if(profile==2){f.vehicles.ferries=4;f.city->xtxt.reset();f.city->xthg.reset();ok=CreateFerriesNear(*f.city,f.vehicles,random,f.x,f.y,nullptr,error);}
        else if(profile==3){f.vehicles.trains=5;f.city->xtxt.reset();f.city->xthg.reset();ok=CreateTrain(*f.city,f.vehicles,random,32,48,nullptr,flag,error);CHECK(!flag);}
        else if(profile==4){f.city->xtxt.reset();ok=CanEntityUseTransport(*f.city,-32768,48,10,flag,error);CHECK(!flag);}
        else if(profile==5){f.Tile(32,48,0x2c,201);f.city->xund.reset();ok=CanEntityUseTransport(*f.city,32,48,0,flag,error);CHECK(!flag);}
        else{f.city->xund.reset();ok=CanEntityUseTransport(*f.city,32,48,0,flag,error);CHECK(!ok&&flag&&!error.empty());continue;}
        CHECK(ok&&error.empty());CHECK(random.State().game==f.game&&random.State().feedback==f.feedback&&random.State().crt==9);
    }
    for(unsigned profile=0;profile<2;++profile){Fixture f(profile==0?1056:1824);f.city->name=std::string(512,'N');const auto* name=f.city->name.data();
        Random random({f.game,9,f.feedback});std::uint16_t result=0;std::string error;CHECK(f.Run(random,&f.tables,result,error));CHECK(f.city->name.data()==name&&f.city->name==std::string(512,'N'));}
    std::puts("Entity transport: original predicate, route and train/ferry creation pass");
}
