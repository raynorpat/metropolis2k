#include "sim/PlantRemoval.h"
#include "sim/BuildingCatalog.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "plant_removal_expected.h"
#include <cstdio>
#include <memory>
#include <stdexcept>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL plant removal:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
using namespace sc2k::sim;
struct Hash
{
    unsigned value=2166136261u;
    void Add(unsigned v,unsigned size){for(unsigned i=0;i<size;++i)value=(value^((v>>(8*i))&255))*16777619u;}
};
int main()
{
    std::string error;auto city=std::make_unique<CityModel>();auto state=std::make_unique<SimulationState>();
    city->xtxt.emplace();city->xthg.emplace();Random random({7,11,9});DirtyRedrawRuntime runtime;
    runtime.dirty={0,-1000,0,0};runtime.diagonalBounds={1000,1000,0,0};runtime.rasterClip={1,2,3,4};runtime.shadowMode=0xa5;runtime.bufferBound=true;
    BuildingSizes sizes{};sizes.fill(4);CornerMarkers corners;corners.fill(0xf0);
    BuildingCatalog catalog(sizes,corners,std::nullopt);
    for(int dx=0;dx<4;++dx)for(int dy=0;dy<4;++dy)city->xbld[(17+dx)*128+29-dy]=0xc9;
    state->buildingTileCounts[0xc9]=16;state->events.native004B341C=0;
    // No matching corner marker: native origin query retains17,29.
    PlantRemovalEnvironment env;env.tile.view.clip={-10000,-10000,10000,10000};
    TileDirtyTables tiles;EntityDirtyTables entities;NeighbourNameRecords names{};EntitySpriteTables sprites;
    std::vector<MarkerSpriteMetrics> metrics(1500,{8,8});PlantRemovalResources resources{tiles,entities,names,sprites,metrics};
    auto operation=PlantRemovalOperation::Begin(*city,*state,random,runtime,{17,29,0,true,true},env,catalog,entities,error);
    CHECK(operation&&operation->EntryEffects().acquireBitmapBuffer);
    CHECK(operation->Stage()==PlantRemovalStage::Ready);
    PlantRemovalStepEffects effects;Random expected(random.State());
    for(unsigned frame=0;frame<4;++frame){
        const auto prepare=operation->Runtime().dirty;
        CHECK(operation->Advance(env,resources,effects,error));
        CHECK(operation->Stage()==PlantRemovalStage::Waiting&&effects.frame&&effects.frame->crtDraws==32);
        CHECK(effects.frame->events.front().rectangle.has_value());
        const auto actual=*effects.frame->events.front().rectangle;CHECK(actual.left==prepare.left&&actual.top==prepare.top&&actual.right==prepare.right&&actual.bottom==prepare.bottom);
        CHECK(operation->Runtime().rasterClip.left==0&&operation->Runtime().rasterClip.top==0&&operation->Runtime().rasterClip.right==0&&operation->Runtime().rasterClip.bottom==0);
        CHECK(operation->Runtime().shadowMode==0xa5&&operation->Runtime().bufferBound);
        CHECK(effects.frame->events.back().kind==RemovalExplosionEventKind::Wait&&effects.frame->events.back().value==100);
        CHECK(effects.frame->requests.size()==16);
        for(unsigned n=0;n<32;++n)expected.Crt();
        CHECK(operation->Streams().State().crt==expected.State().crt);
        CHECK(city->xbld[17*128+29]==0xc9&&random.State().crt==11&&state->buildingTileCounts[0xc9]==16);
        CHECK(!operation->Advance(env,resources,effects,error));
        CHECK(!operation->Commit(*city,*state,random,runtime,error));
        // The owner dispatches callbacks on working owners. Changed streams and
        // state must survive the next frame and final publication.
        operation->Streams().Crt();expected.Crt();operation->State().settings.newspaperExtra=123;
        CHECK(operation->ResumeAfterWait(error));
    }
    CHECK(operation->Advance(env,resources,effects,error));
    CHECK(operation->Stage()==PlantRemovalStage::Complete&&effects.footprint&&effects.footprint->tiles==16&&effects.redraw);
    for(unsigned n=0;n<16;++n)expected.Crt();
    CHECK(operation->Commit(*city,*state,random,runtime,error));
    CHECK(operation->Stage()==PlantRemovalStage::Committed&&random.State().crt==expected.State().crt);
    CHECK(state->settings.newspaperExtra==123&&state->buildingTileCounts[0xc9]==0);
    CHECK(city->xbld[17*128+29]>=1&&city->xbld[17*128+29]<=4);
    CHECK(!operation->Commit(*city,*state,random,runtime,error));
    CHECK(!operation->ResumeAfterWait(error));
    bool sealed=false;try{operation->City();}catch(const std::logic_error&){sealed=true;}CHECK(sealed);
    // Unanimated removal does not reach receiver zoom or explosion metrics.
    city->xbld[17*128+29]=0xca;state->buildingTileCounts[0xca]=1;
    std::vector<MarkerSpriteMetrics> terrainMetrics(5,{8,8});
    PlantRemovalResources unanimatedResources{tiles,entities,names,sprites,terrainMetrics};
    operation=PlantRemovalOperation::Begin(*city,*state,random,runtime,{17,29,65535,false,false},env,catalog,entities,error);
    CHECK(operation&&operation->Advance(env,unanimatedResources,effects,error));
    CHECK(operation->Stage()==PlantRemovalStage::Complete&&!effects.frame&&effects.footprint&&effects.redraw);
    CHECK(operation->Commit(*city,*state,random,runtime,error));
    // A tail failure after footprint mutation cannot publish any candidate work.
    city->xbld[17*128+29]=0xcb;state->buildingTileCounts[0xcb]=1;
    const auto savedBuildings=city->xbld;const auto savedCounts=state->buildingTileCounts;const auto seed=random.State();
    std::vector<MarkerSpriteMetrics> missingMetrics;
    PlantRemovalResources missingResources{tiles,entities,names,sprites,missingMetrics};
    operation=PlantRemovalOperation::Begin(*city,*state,random,runtime,{17,29,0,false,false},env,catalog,entities,error);
    CHECK(operation&&!operation->Advance(env,missingResources,effects,error));
    CHECK(operation->Stage()==PlantRemovalStage::Failed&&!operation->Commit(*city,*state,random,runtime,error));
    CHECK(city->xbld==savedBuildings&&state->buildingTileCounts==savedCounts);
    CHECK(random.State().crt==seed.crt&&random.State().game==seed.game&&random.State().feedback==seed.feedback);
    // The prefix uses the retained entity index, not an invented slot zero.
    state->events.native004B341C=40;
    CHECK(!PlantRemovalOperation::Begin(*city,*state,random,runtime,{17,29,0,false,false},env,catalog,entities,error));
    state->events.native004B341C=7;(*city->xthg)[7*12]=3;
    (*city->xthg)[7*12+3]=17;(*city->xthg)[7*12+4]=29;
    entities.upper[3]=255;entities.lower[3]=entities.halfWidth[3]=2;env.tile.view.automaticInvalidate=1;
    runtime={};runtime.dirty={0,-1000,0,0};runtime.diagonalBounds={1000,1000,0,0};
    operation=PlantRemovalOperation::Begin(*city,*state,random,runtime,{17,29,0,false,false},env,catalog,entities,error);
    CHECK(operation&&operation->EntryEffects().entity.invalidateActive);
    CHECK(operation->Runtime().dirty.top==-928);
    CHECK(operation->Advance(env,resources,effects,error)&&operation->Commit(*city,*state,random,runtime,error));
    CHECK(runtime.dirty.top==-928);
    (*city->xthg)[7*12]=0;entities={};
    state->events.native004B341C=0;city->xbld[17*128+29]=0xd0;
    CHECK(!PlantRemovalOperation::Begin(*city,*state,random,runtime,{17,29,0,false,false},env,catalog,entities,error));
    // Input flags choose water height at a different resolved origin. The
    // marker moves the origin three cells in Y without changing input flags.
    *city=CityModel{};city->xtxt.emplace();city->xthg.emplace();
    corners.fill(0xf0);corners[0]=0x10;BuildingCatalog shiftedCatalog(sizes,corners,std::nullopt);
    city->xbld[17*128+29]=0xc9;city->xzon[17*128+29]=0x10;
    city->xbit[17*128+29]=4;city->altm[17*128+32]=3|(9<<5);
    env.tile.view.originX=100;env.tile.view.originY=200;
    operation=PlantRemovalOperation::Begin(*city,*state,random,runtime,{17,29,0,true,false},env,shiftedCatalog,entities,error);
    CHECK(operation&&operation->Advance(env,resources,effects,error));
    CHECK(effects.frame->requests.front().x==40&&effects.frame->requests.front().y==263);
    // Callback dirty expansion survives. New helper zoom affects dirty width;
    // changed origins and input elevations do not move the cached screen base.
    operation->Runtime().dirty={-500,-800,900,1000};operation->City().altm.fill(31);
    env.tile.view.zoom=2;env.tile.view.originX=1000;env.tile.view.originY=2000;
    CHECK(operation->ResumeAfterWait(error)&&operation->Advance(env,resources,effects,error));
    CHECK(effects.frame->requests.front().x==40&&effects.frame->requests.front().y==261);
    CHECK(operation->Runtime().dirty.left==-500&&operation->Runtime().dirty.top==-800&&operation->Runtime().dirty.right==900);
    CHECK(operation->ResumeAfterWait(error));const auto frameEvents=effects.frame->events.size();
    CHECK(!operation->Advance(env,missingResources,effects,error));
    CHECK(operation->Stage()==PlantRemovalStage::Failed&&effects.frame->events.size()==frameEvents);
    CHECK(!operation->Commit(*city,*state,random,runtime,error));
    // Differential wrapper reference: all seven plants and FE, three receiver zooms,
    // animated/unanimated and ground/water height choice. The original executes
    // origin resolution, CRT, dirty expansion, mutation and tile writers.
    for(unsigned profile=0;profile<96;++profile){
        const unsigned zoom=profile%3,animated=(profile/3)%2,water=(profile/6)%2,building=profile<84?0xc9+profile/12:0xfe;
        *city=CityModel{};*state=SimulationState{};city->xtxt.emplace();city->xthg.emplace();
        for(int dx=0;dx<4;++dx)for(int dy=0;dy<4;++dy)city->xbld[(17+dx)*128+29-dy]=static_cast<std::uint8_t>(building);
        city->altm.fill(3|(9<<5));city->xbit[17*128+29]=water?4:0;
        state->buildingTileCounts[building]=16;random=Random({7,11,9});
        runtime={};runtime.dirty={0,-1000,0,0};runtime.diagonalBounds={1000,1000,0,0};
        env={};env.tile.view.clip={-10000,-10000,10000,10000};env.tile.view.automaticInvalidate=1;
        env.tile.view.originX=100;env.tile.view.originY=200;
        operation=PlantRemovalOperation::Begin(*city,*state,random,runtime,
            {17,29,static_cast<std::uint16_t>(zoom),animated!=0,false},env,catalog,entities,error);
        CHECK(operation);const auto& reference=plantExpected[profile];unsigned draws=0,sounds=0;
        for(unsigned frame=0;animated&&frame<4;++frame){
            CHECK(operation->Advance(env,resources,effects,error));Hash requests;
            for(const auto& request:effects.frame->requests){requests.Add(request.sprite,2);requests.Add(request.x,2);requests.Add(request.y,2);requests.Add(request.flip,2);}
            const auto& expectedFrame=reference.frames[frame];const auto& dirty=operation->Runtime().dirty;
            CHECK(requests.value==expectedFrame.requests&&operation->Streams().State().crt==expectedFrame.crt);
            CHECK(dirty.left==expectedFrame.dirty[0]&&dirty.top==expectedFrame.dirty[1]&&dirty.right==expectedFrame.dirty[2]&&dirty.bottom==expectedFrame.dirty[3]);
            draws+=effects.frame->crtDraws;
            for(const auto& event:effects.frame->events)if(event.kind==RemovalExplosionEventKind::Sound)++sounds;
            const unsigned index=frame+1;auto streams=operation->Streams().State();streams.crt^=0x12345678u+index;
            operation->Streams()=Random(streams);operation->Runtime().dirty.top=-700-static_cast<int>(index);
            env.tile.view.zoom=static_cast<std::int16_t>(index%3);env.tile.view.automaticInvalidate=index%2;
            env.tile.view.originX=static_cast<std::int16_t>(1000+index);env.tile.view.originY=static_cast<std::int16_t>(2000+index);
            CHECK(operation->ResumeAfterWait(error));
        }
        CHECK(operation->Advance(env,resources,effects,error));draws+=effects.footprint->crtDraws;
        CHECK(operation->Commit(*city,*state,random,runtime,error));Hash buildings;
        for(auto b:city->xbld)buildings.Add(b,1);
        CHECK(random.State().crt==reference.crt&&buildings.value==reference.build&&draws==reference.draws&&sounds==reference.sounds);
    }
    return 0;
}
