#include "sim/BridgeRemovalSpan.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "bridge_removal_span_expected.h"
#include <memory>
#include <cstdio>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL bridge removal span:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
static_assert(std::size(bridgeRemovalSpanExpected)==770,"Complete native span corpus required");
struct Hash
{
    unsigned value=2166136261u;
    void Byte(unsigned n){value=(value^(n&255))*16777619u;}
    void Word(unsigned n){Byte(n);Byte(n>>8);}
    void Dword(unsigned n){Word(n);Word(n>>16);}
};
struct Fixture
{
    std::unique_ptr<CityModel> city=std::make_unique<CityModel>();
    std::unique_ptr<SimulationState> state=std::make_unique<SimulationState>();
    BridgeRemovalSpanInput input;TileDirtyEnvironment environment;TileDirtyTables tiles;EntityDirtyTables entities;
    std::vector<MarkerSpriteMetrics> metrics;DirtyRedrawRuntime runtime;Random random;BridgeRemovalSpanEffects effects;
    explicit Fixture(unsigned profile):metrics(1500),random({7,11,9}){
        unsigned q=profile<144?profile:(profile-144)%144,v=q/18;
        input.size=profile<144?1:2;input.classification=static_cast<std::int16_t>(profile<144?-32768:13+(profile-144)/144);
        const int coords[][2]={{17,29},{0,0},{126,126},{127,127},{1,126},{126,1},{64,65},{63,62}};
        input.x=static_cast<std::int16_t>(coords[v][0]);input.y=static_cast<std::int16_t>(coords[v][1]);
        input.animated=q/9%2!=0;input.receiverZoom=q%3;environment.view.zoom=q/3%3;
        if(profile>=720){q=profile-720;v=q%8;input.size=static_cast<std::uint8_t>(1+q/16);input.classification=static_cast<std::int16_t>(13+2*(q%2));input.animated=false;input.receiverZoom=65535;
            const int edges[][2]={{-1,10},{10,-1},{-1,-1},{128,10},{10,128},{-32768,10},{32767,10},{127,127}};
            input.x=static_cast<std::int16_t>(edges[v][0]);input.y=static_cast<std::int16_t>(edges[v][1]);
        }
        if(profile==752){v=1;input.x=127;input.y=127;input.size=2;input.classification=15;input.animated=true;input.receiverZoom=2;environment.view.zoom=0;}
        if(profile==753){v=2;input.x=17;input.y=29;input.size=2;input.classification=14;input.animated=true;input.receiverZoom=1;environment.view.zoom=2;}
        if(profile>=754){v=1;input.x=17;input.y=29;input.size=2;input.classification=14;input.animated=profile%2!=0;input.receiverZoom=(profile-754)/3%3;environment.view.zoom=(profile-754)%3;}
        const int origins[][2]={{0,0},{32760,-32760},{-32768,32767},{32000,32000}};
        environment.view.originX=static_cast<std::int16_t>(origins[v%4][0]);environment.view.originY=static_cast<std::int16_t>(origins[v%4][1]);
        environment.view.clip=v%3==0?MarkerRectangle{-1,-1,1,1}:MarkerRectangle{-100000,-100000,100000,100000};
        if(profile==752)environment.view.clip={-1,-1,1,1};
        const unsigned automatic[]={0,1,0x80000000u,0xffffffffu};
        environment.view.automaticInvalidate=automatic[v%4];environment.labelsEnabled=v%2;random=Random({7,profile==752?11:profile*0x9e3779b9u+0x1234567u,9});
        const MarkerRectangle rectangles[]={{11,22,33,44},{0,-1000,0,0},{100,100,10,10},{(-2147483647-1),(-2147483647-1),2147483647,2147483647}};
        runtime.dirty=rectangles[v%4];runtime.diagonalBounds={1000,1000,0,0};
        city->altm.fill(3|(9<<5));city->xtxt.emplace();city->xthg.emplace();
        const unsigned roots[]={0x49,0x61,0x6a,0x6b},markers[]={0,1,51,200,201,240,0,1},upper[]={0,0x80,0xf0,0x10};
        const unsigned root=input.size==1?0x51+v%12:roots[(input.classification-13)%4],others[]={0xdd,0xf2,0xff};
        const int dx[]={0,0,1,1},dy[]={0,1,1,0};
        for(unsigned i=0;i<4;++i){const auto xx=static_cast<std::int16_t>(static_cast<std::uint16_t>(input.x+dx[i])),yy=static_cast<std::int16_t>(static_cast<std::uint16_t>(input.y+dy[i]));
            if(xx>=0&&xx<128&&yy>=0&&yy<128){const int index=xx*128+yy;city->xbld[index]=static_cast<std::uint8_t>(i==0?root:others[i-1]);city->xzon[index]=static_cast<std::uint8_t>(upper[v%4]|((v+i)%2?7:2));city->xbit[index]=static_cast<std::uint8_t>(v*17+i*43);(*city->xtxt)[index]=static_cast<std::uint8_t>(markers[v]);}
        }
        if(profile==753)city->altm[17*128+29]=3|(23<<5);
        if(profile>=754){const std::uint8_t record[]={static_cast<std::uint8_t>(profile-753),7,11,17,29,3,31,41,51,61,71,81};for(unsigned i=0;i<12;++i)(*city->xthg)[i]=record[i];
            for(const unsigned index:{17u*128+29,17u*128+30,18u*128+30,18u*128+29})(*city->xtxt)[index]=201;
        }
        for(unsigned i=0;i<17;++i){entities.upper[i]=static_cast<std::uint8_t>(i*13+17);entities.lower[i]=static_cast<std::uint8_t>(i*19+23);entities.halfWidth[i]=static_cast<std::uint8_t>(i*29+31);}
        for(unsigned i=0;i<1500;++i)metrics[i]={static_cast<std::uint16_t>(i*997+v*31),static_cast<std::uint16_t>(i*991+v*17)};
        for(unsigned i=0;i<72;++i)tiles.surface[i]=static_cast<std::int16_t>(i*7%300);tiles.corners={0x10,0x20,0x40,0x80};
        for(unsigned i=0;i<256;++i)state->buildingTileCounts[i]=static_cast<std::int16_t>(static_cast<std::uint16_t>(0x7ff0+i*257));
        state->buildingTileCounts[0]=-32768;state->buildingTileCounts[5]=32767;state->buildingTileCounts[6]=-1;
        for(unsigned i=0;i<16;++i)state->census.sectorCounts[i]=static_cast<std::uint16_t>(65535+i);
    }
    unsigned Packet()const{
        Hash h;for(auto n:city->xbld)h.Byte(n);for(auto n:city->xbit)h.Byte(n);for(auto n:city->xzon)h.Byte(n);
        for(auto n:state->buildingTileCounts)h.Word(static_cast<std::uint16_t>(n));for(auto n:state->census.sectorCounts)h.Word(n);
        for(auto n:{runtime.dirty.left,runtime.dirty.top,runtime.dirty.right,runtime.dirty.bottom})h.Dword(n);
        for(auto n:runtime.diagonalBounds)h.Word(n);h.Dword(random.State().crt);h.Dword(effects.crtDraws);h.Dword(static_cast<unsigned>(effects.requests.size()));
        for(const auto& r:effects.requests){h.Word(r.sprite);h.Word(static_cast<std::uint16_t>(r.x));h.Word(static_cast<std::uint16_t>(r.y));h.Word(r.flip);}
        h.Dword(static_cast<unsigned>(effects.events.size()));for(const auto& e:effects.events){h.Byte(static_cast<unsigned>(e.kind));h.Word(static_cast<std::uint16_t>(e.x));h.Word(static_cast<std::uint16_t>(e.y));h.Dword(e.value);}
        return h.value;
    }
    bool Run(std::string& error){return UpdateBridgeRemovalSpan(*city,*state,random,runtime,input,environment,tiles,&entities,metrics,effects,error);}
};
int main()
{
    std::string error;
    for(unsigned profile=0;profile<std::size(bridgeRemovalSpanExpected);++profile){Fixture f(profile);
        const auto altm=f.city->altm;const auto text=f.city->xtxt;const auto things=f.city->xthg;const auto terrain=f.city->xter;
        CHECK(f.Run(error));if(f.Packet()!=bridgeRemovalSpanExpected[profile]){std::fprintf(stderr,"Native span profile%u expected%08X actual%08X\n",profile,bridgeRemovalSpanExpected[profile],f.Packet());return 1;}
        CHECK(f.city->altm==altm&&f.city->xtxt==text&&f.city->xthg==things&&f.city->xter==terrain);
        CHECK(f.random.State().game==7&&f.random.State().feedback==9);
    }
    // API/rollback controls supplement direct native body inputs.
    for(unsigned profile=0;profile<10;++profile){Fixture f(9);f.environment.view.clip={-100000,-100000,100000,100000};
        if(profile<2)f.input.size=profile==0?0:3;
        else if(profile<6){f.input.size=2;const int values[]={12,17,-32768,32767};f.input.classification=static_cast<std::int16_t>(values[profile-2]);}
        else if(profile<8)f.input.x=profile==6?-1:128;
        else if(profile==8)f.input.receiverZoom=3;
        else{Random r(f.random.State());const auto selected=392+500*f.input.receiverZoom+(r.Crt()&3);f.metrics[selected].present=false;}
        const auto before=f.Packet();CHECK(!f.Run(error));CHECK(!error.empty()&&f.Packet()==before&&f.random.State().game==7&&f.random.State().feedback==9);
    }
    // Classification14 reaches secondary dirty geometry;15 skips it while
    // still clearing all four corners. Failure must roll back the first dirty.
    {Fixture f(144);f.input.classification=14;f.environment.view.clip={-100000,-100000,100000,100000};f.city->xter[18*128+30]=72;
        f.effects.crtDraws=77;f.effects.requests.push_back({88,12,13,true});f.effects.events.push_back({BridgeRemovalSpanEventKind::Sprite,0,0,0});
        f.runtime.shadowMode=0xabcdef;f.runtime.rasterClip={1,2,3,4};
        const auto before=f.Packet();CHECK(!f.Run(error));CHECK(f.Packet()==before&&f.runtime.shadowMode==0xabcdef&&f.runtime.rasterClip.right==3);f.input.classification=15;CHECK(f.Run(error));CHECK(f.city->xbld[18*128+30]==0);}
    {Fixture f(9);f.city->xtxt.reset();f.environment.view.clip={-100000,-100000,100000,100000};const auto before=f.Packet();CHECK(!f.Run(error));CHECK(f.Packet()==before);
        f.input.x=-1;f.input.animated=false;CHECK(f.Run(error));}
    {Fixture f(0);f.city->name=std::string(512,'B');const auto* name=f.city->name.data();const auto* text=f.city->xtxt->data();
        CHECK(f.Run(error));CHECK(f.city->name.data()==name&&f.city->xtxt->data()==text&&f.city->name==std::string(512,'B'));}
    {Fixture f(72);f.environment.view.clip={-100000,-100000,100000,100000};
        CHECK(UpdateBridgeRemovalSpan(*f.city,*f.state,f.random,f.runtime,f.input,f.environment,f.tiles,nullptr,f.metrics,f.effects,error));
        (*f.city->xthg)[0]=1;f.city->xbld[f.input.x*128+f.input.y]=0x51;const auto before=f.Packet();
        CHECK(!UpdateBridgeRemovalSpan(*f.city,*f.state,f.random,f.runtime,f.input,f.environment,f.tiles,nullptr,f.metrics,f.effects,error));CHECK(f.Packet()==before);}
    {Fixture f(144);f.input.classification=15;for(const unsigned index:{17u*128+29,17u*128+30,18u*128+30,18u*128+29})f.city->xbit[index]=255;
        f.city->xbld[19*128+29]=0xcc;f.city->xbit[19*128+29]=0xd3;f.city->xzon[19*128+29]=0xe2;
        CHECK(f.Run(error));for(const unsigned index:{17u*128+29,17u*128+30,18u*128+30,18u*128+29})CHECK(f.city->xbit[index]==253);
        CHECK(f.city->xbld[19*128+29]==0xcc&&f.city->xbit[19*128+29]==0xd3&&f.city->xzon[19*128+29]==0xe2);}
    auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();
    Random random({7,11,9});DirtyRedrawRuntime runtime;
    TileDirtyEnvironment environment;environment.view.clip={-100000,-100000,100000,100000};
    TileDirtyTables tiles;EntityDirtyTables entities;std::vector<MarkerSpriteMetrics> metrics(1500,{8,8});
    city->xtxt.emplace();BridgeRemovalSpanEffects effects;
    CHECK(UpdateBridgeRemovalSpan(*city,*state,random,runtime,{17,29,2,13,0,true},environment,tiles,&entities,metrics,effects,error));
    CHECK(effects.crtDraws==5&&effects.requests.size()==4);
    for(const auto& request:effects.requests)CHECK(request.sprite==effects.requests[0].sprite);
    CHECK(random.State().game==7&&random.State().feedback==9);
}
