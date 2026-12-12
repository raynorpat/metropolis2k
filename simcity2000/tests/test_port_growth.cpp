#include "sim/PortGrowth.h"
#include "sim/Random.h"
#include "special_zone_fixture.h"
#include "port_growth_expected.h"
#include <cstdio>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL port growth:%d profile%u: %s\n",__LINE__,profile,#c);return 1;}}while(0)
std::array<std::int16_t,256> NormalCounts(unsigned k)
{
    std::array<std::int16_t,256> c{};
    if(k>=1&&k<=9){c[0xdd]=c[0xde]=25;c[0xe1]=k>=2?5:0;c[0xea]=k>=3?5:0;c[0xe6]=k>=4?10:0;c[0xe4]=k>=5?20:0;c[0xe5]=k>=6?20:0;c[0xf6]=k>=7?40:0;if(k>=8)c[0xee]=k==8?40:44;}
    else if(k>=10&&k<=16){c[0xdd]=c[0xde]=-25;c[0xee]=-44;c[0xe1]=k==10?-6:-5;c[0xea]=k==11?-6:-5;c[0xe6]=k==12?-11:-10;c[0xe4]=k==13?-23:-21;c[0xe5]=k==14?-23:-21;c[0xf6]=k==15?-47:-43;}
    else if(k==17){c[0xdd]=c[0xde]=c[0xe1]=32767;c[0xea]=-32768;}
    else if(k==18)c[0xdd]=c[0xde]=c[0xee]=-32768;
    else if(k==19){c[0xdd]=-32768;c[0xde]=32767;c[0xee]=-4;c[0xe1]=-32768;}
    if(k>=20&&k<=23){c[0xe0]=10;c[0xf2]=k==20?40:36;c[0xf0]=k==21?36:40;c[0xe3]=k==22?27:30;}
    else if(k>=24&&k<=27){c[0xe0]=-10;c[0xf2]=k==24?-43:-47;c[0xf0]=k==25?-47:-43;c[0xe3]=k==26?-35:-32;}
    else if(k==28){c[0xe0]=32767;c[0xf2]=-32768;c[0xf0]=32767;}
    else if(k==29){c[0xe0]=-32768;c[0xf2]=32767;}
    else if(k==30){c[0xe0]=-1;c[0xf2]=-5;c[0xf0]=-7;c[0xe3]=-5;}
    else if(k==31){c[0xdd]=-11;c[0xde]=7;c[0xee]=-4;c[0xe0]=-10;c[0xf2]=-47;c[0xf0]=-43;c[0xe3]=-35;}
    return c;
}
struct PortFixture:Fixture
{
    EntityCreationRuntime vehicles;
    unsigned seed,shape,zone;
    static unsigned Base(unsigned profile){return profile<768?profile:profile<776?68+profile%4:profile<780?212+(profile-776)/2*8:profile<784?profile%4:256;}
    explicit PortFixture(unsigned requested):Fixture(1184+Base(requested)%32)
    {
        const unsigned profile=Base(requested);
        const bool entity=profile>=256;unsigned k;
        if(!entity){zone=8+profile/128;k=profile/4%32;shape=profile%4;seed=3;}
        else{const unsigned j=(profile-256)%256;zone=8+(profile-256)/256;k=0;shape=j/16;
            const unsigned air[]={0,149,159,190,371,543,735,3,1,2,4,11,21,31,32767,65535},sea[]={0,2,11,21,31,3,1,4,7,10,100,32767,65535,159,149,735};seed=zone==8?air[j%16]:sea[j%16];}
        input.x=!entity&&shape==2?16:17;input.y=!entity&&shape==2?28:29;input.zone=static_cast<std::uint16_t>(zone);city->xzon.fill(static_cast<std::uint8_t>(zone));state->buildingTileCounts=NormalCounts(k);
        const int x=input.x,y=input.y,index=x*128+y;for(auto& bits:city->xbit)bits&=~0x40;
        if(!entity){
            if(shape!=3)city->xbit[(x-1)*128+y]|=0x40;
            if(shape==1)city->xbld[16*128+28]=5;
            if(shape==2){for(int i=1;i<6;++i)city->xbit[(x+i)*128+y]=4;city->altm[(x+5)*128+y]=5|(7<<5);}
        }else{
            city->xbld[index]=static_cast<std::uint8_t>(shape==5?0xe1:zone==8?0xdd:0xe0);
            city->xbit[index]=static_cast<std::uint8_t>((shape==4||shape==12?0:0x40)|(shape%4*2));
            if(shape!=12)city->xbit[(x-1)*128+y]|=0x40;
            if(shape==7)(*city->xtxt)[index]=201;if(shape==15)city->xzon[index]|=0xa0;
            if(shape!=10)for(unsigned side=0;side<4;++side){
                const auto tile=[&](unsigned v){return side==0?2*128+v:side==1?126*128+v:side==2?v*128+2:v*128+126;};
                city->xter[tile(17)]=city->xter[tile(93)]=0x10;if(shape==7)(*city->xtxt)[tile(93)]=201;
            }
        }
        city->xthg.emplace();for(unsigned i=0;i<480;++i)(*city->xthg)[i]=static_cast<std::uint8_t>(i*37+profile*11);
        for(unsigned i=0;i<40;++i)(*city->xthg)[i*12]=1;(*city->xthg)[0]=0;
        if(shape!=6||!entity){(*city->xthg)[(1+profile%39)*12]=0;(*city->xthg)[39*12]=0;}
        if(entity&&shape==8){vehicles.airplanes=2;vehicles.helicopters=vehicles.ships=1;}
        if(entity&&shape==9)vehicles.native004D1864=1;
        if(entity&&shape==11)vehicles.airplanes=vehicles.helicopters=vehicles.ships=65535;
        vehicles.helicopterTimer=0xabcdef01;vehicles.shipX=-123;vehicles.shipY=456;
        entities.upper[1]=20;entities.upper[2]=12;entities.lower[1]=8;entities.lower[2]=9;entities.halfWidth[1]=9;entities.halfWidth[2]=7;
        if(requested>=768&&requested<776){auto& c=state->buildingTileCounts;c[0xe1]=32767;c[0xea]=requested<772?32767:-32768;
            if(requested>=772){c[0xdd]=c[0xde]=-25;c[0xee]=-44;c[0xe6]=-11;}}
        if(requested>=776&&requested<780){if(requested%2==0)city->xzon[16*128+28]=8;else city->xbld[16*128+28]=0xdd;}
        if(requested>=780&&requested<784){state->buildingTileCounts.fill(0);state->buildingTileCounts[0xee]=state->buildingTileCounts[0xe1]=-1;}
        if(requested>=784)seed=requested==784?533:2483;
    }
    unsigned Output(const Random& random,const EntityCreationEffects& effects)const
    {
        unsigned h=Snapshot(*this,random.State().crt,TileDirtyEffects{effects.activeInvalidations});
        const auto add=[&](unsigned v,unsigned n){for(unsigned i=0;i<n;++i)h=(h^((v>>(8*i))&255))*16777619u;};
        for(auto v:*city->xthg)add(v,1);for(auto v:*city->xtxt)add(v,1);
        for(auto v:{vehicles.airplanes,vehicles.helicopters,vehicles.ships,vehicles.native004D1864})add(v,2);
        add(vehicles.helicopterTimer,4);add(static_cast<std::uint16_t>(vehicles.shipX),2);add(static_cast<std::uint16_t>(vehicles.shipY),2);add(effects.shipSound?1:0,4);return h;
    }
};
int main()
{
    static_assert(sizeof(portGrowthExpected)/sizeof(portGrowthExpected[0])==786);
    SpecialZoneTables injected{};injected.pierDx={0,1,0,-1};injected.pierDy={1,0,-1,0};CornerMarkers corners{};
    for(unsigned r=0;r<4;++r)for(unsigned j=0;j<4;++j)corners[r*4+j]=static_cast<std::uint16_t>(0x10u<<((r+j)%4));
    for(unsigned profile=0;profile<786;++profile){PortFixture f(profile);const auto& native=portGrowthExpected[profile];
        const auto rules=OriginalSpecialZoneTables();const auto markers=OriginalCornerMarkers();
        SpecialZoneResources resources{rules?rules:injected,markers?markers:corners,&f.tiles,&f.entities,&f.metrics};
        const auto selection=SelectPortGrowth(*f.state,static_cast<std::uint16_t>(f.zone));CHECK(selection);
        CHECK(f.zone==8?!selection->fallback:selection->fallback&&*selection->fallback==0xe3);
        if(native.primary)CHECK(selection->primary==native.primary);if(native.fallback)CHECK(selection->fallback&&*selection->fallback==native.fallback);
        Random random({7,f.seed,9}),next(random.State());EntityCreationEffects effects;std::string error="stale";const auto alt=f.city->altm;const auto terrain=f.city->xter;
        CHECK(UpdatePortGrowthTile(*f.city,*f.state,f.vehicles,random,f.runtime,f.input.x,f.input.y,f.environment,resources,effects,error));CHECK(error.empty());
        CHECK(f.Output(random,effects)==native.hash);for(unsigned i=0;i<native.draws;++i)next.Crt();CHECK(random.State().crt==next.State().crt&&random.State().game==7&&random.State().feedback==9);
        CHECK(effects.activeInvalidations==native.invalidations&&unsigned(effects.shipSound)==native.sounds);CHECK(f.city->altm==alt&&f.city->xter==terrain);
    }
    // Roll back the parent draws as well as child prefix work on reached-owner
    // failures, including successful fallback construction before dirty failure.
    const unsigned failedProfiles[]={4,4,128,257,258,513,513,257};
    for(unsigned profile=0;profile<8;++profile){PortFixture f(failedProfiles[profile]);
        const auto rules=OriginalSpecialZoneTables();const auto markers=OriginalCornerMarkers();SpecialZoneResources resources{rules?rules:injected,markers?markers:corners,&f.tiles,&f.entities,&f.metrics};
        Random random({7,f.seed,9});EntityCreationEffects effects{123,true};std::string error;const auto before=f.Output(random,effects);
        const auto things=f.city->xthg;const auto text=f.city->xtxt;
        if(profile==0)resources.rules.reset();if(profile==1||profile==2)resources.tiles=nullptr;
        if(profile==3||profile==4)resources.entities=nullptr;if(profile==5)f.city->xthg.reset();if(profile==6||profile==7)f.city->xtxt.reset();
        CHECK(!UpdatePortGrowthTile(*f.city,*f.state,f.vehicles,random,f.runtime,f.input.x,f.input.y,f.environment,resources,effects,error));CHECK(!error.empty());
        if(profile==5){CHECK(!f.city->xthg);f.city->xthg=things;}if(profile==6||profile==7){CHECK(!f.city->xtxt);f.city->xtxt=text;}
        CHECK(f.Output(random,effects)==before);
    }
    const unsigned skippedProfiles[]={336,321,401,673,641,7};const unsigned skippedDraws[]={1,2,3,3,2,1};
    for(unsigned profile=0;profile<6;++profile){PortFixture f(skippedProfiles[profile]);
        f.city->xthg.reset();if(profile!=2)f.city->xtxt.reset();
        Random random({7,f.seed,9}),next(random.State());for(unsigned i=0;i<skippedDraws[profile];++i)next.Crt();
        EntityCreationEffects effects{123,true};std::string error="stale";
        CHECK(UpdatePortGrowthTile(*f.city,*f.state,f.vehicles,random,f.runtime,f.input.x,f.input.y,f.environment,{},effects,error));CHECK(error.empty());
        CHECK(random.State().crt==next.State().crt&&random.State().game==7&&random.State().feedback==9);CHECK(!effects.shipSound&&effects.activeInvalidations==0);
    }
    for(unsigned profile=0;profile<4;++profile){PortFixture f(0);Random random({7,3,9});EntityCreationEffects effects{123,true};std::string error;
        f.city->xzon[17*128+29]=static_cast<std::uint8_t>(profile==0?0:profile==1?7:8);const auto before=f.Output(random,effects);
        if(profile>=2)f.input.x=profile==2?-1:128;
        const bool ok=UpdatePortGrowthTile(*f.city,*f.state,f.vehicles,random,f.runtime,f.input.x,f.input.y,f.environment,{},effects,error);
        CHECK(ok==(profile<2));CHECK(random.State().crt==3);if(ok)CHECK(!effects.shipSound&&effects.activeInvalidations==0);else CHECK(f.Output(random,effects)==before&&!error.empty());
        CHECK(!SelectPortGrowth(*f.state,profile==0?0:profile==1?7:profile==2?0xa8:0xffff));
    }
    std::puts("Port growth: composed native parent cases pass");
}
