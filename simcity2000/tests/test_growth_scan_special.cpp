#include "sim/GrowthScan.h"
#include "sim/BuildingCatalog.h"
#include "port_growth_fixture.h"
#include "military_growth_fixture.h"
#include "growth_scan_special_expected.h"
#include "growth_scan_context_expected.h"
#include "growth_scan_f7_expected.h"
#include <cstdio>
#include <utility>
#include <stdexcept>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL special scan:%d case%u: %s (%s)\n",__LINE__,caseId,#c,error.c_str());return 1;}}while(0)
int RunSpecialScan(Fixture& f,EntityCreationRuntime& vehicles,unsigned seed,bool port,unsigned caseId,const SpecialZoneTables& rules,const CornerMarkers& corners){
    std::string error;const int x=f.input.x,y=f.input.y;const auto old=f.city->xbld[x*128+y],bits=f.city->xbit[x*128+y];
    for(int px=x;px<128;px+=4)for(int py=y;py<128;py+=4){f.city->xbld[px*128+py]=0;f.city->xzon[px*128+py]=0;}
    for(int py:{y,y+4}){f.city->xbld[x*128+py]=old;f.city->xzon[x*128+py]=static_cast<std::uint8_t>(f.input.zone);f.city->xbit[x*128+py]=bits;if(port)f.city->xbit[(x-1)*128+py]|=0x40;}
    vehicles.ferries=0x1357;vehicles.trains=0x2468;if(!port){vehicles.airplanes=0x1111;vehicles.helicopters=0x2222;vehicles.ships=0x3333;vehicles.native004D1864=0x4444;vehicles.helicopterTimer=0x55667788;vehicles.shipX=-1234;vehicles.shipY=2345;}const auto initialVehicles=vehicles;
    const auto sameVehicles=[](const EntityCreationRuntime& a,const EntityCreationRuntime& b){return a.airplanes==b.airplanes&&a.helicopters==b.helicopters&&a.ships==b.ships&&a.native004D1864==b.native004D1864&&a.helicopterTimer==b.helicopterTimer&&a.shipX==b.shipX&&a.shipY==b.shipY&&a.ferries==b.ferries&&a.trains==b.trains;};
    Random random({7,seed,9});const auto initial=f.city->xbld;const auto alt=f.city->altm;const auto terrain=f.city->xter;const auto text=f.city->xtxt;const auto things=f.city->xthg;
    auto op=GrowthScanOperation::Begin(*f.city,*f.state,random,vehicles,f.runtime,{f.input.x,f.input.y},{0x2002000,false},f.tiles.corners,error);CHECK(op);
    GrowthScanResources resources;resources.special={rules,corners,&f.tiles,&f.entities,&f.metrics};GrowthScanEnvironment environment;environment.tile=f.environment;
    std::vector<std::array<unsigned,4>> visits;std::vector<std::array<unsigned,3>> hostEvents;unsigned invalidations=0,sounds=0;
    while(op->Stage()!=GrowthScanStage::Complete){CHECK(op->Stage()==GrowthScanStage::Ready&&visits.size()<1024);const auto p=*op->Current();const auto& c=std::as_const(*op).City();const auto i=p[0]*128+p[1];visits.push_back({static_cast<unsigned>(p[0]),static_cast<unsigned>(p[1]),c.xbld[i],c.xzon[i]});
        GrowthScanTileEffects effects;CHECK(op->Advance(environment,resources,effects,error));CHECK(f.city->xbld==initial&&random.State().crt==seed&&sameVehicles(vehicles,initialVehicles)&&f.city->xtxt==text&&f.city->xthg==things);
        CHECK(!effects.military);if(effects.port){CHECK(port&&(effects.port->activeInvalidations||effects.port->shipSound));for(unsigned n=0;n<effects.port->activeInvalidations;++n)hostEvents.push_back({static_cast<unsigned>(p[0]),static_cast<unsigned>(p[1]),0});invalidations+=effects.port->activeInvalidations;if(effects.port->shipSound){hostEvents.push_back({static_cast<unsigned>(p[0]),static_cast<unsigned>(p[1]),1});++sounds;CHECK(std::as_const(*op).Vehicles().ships==initialVehicles.ships+1&&std::as_const(*op).City().xthg!=things&&std::as_const(*op).City().xtxt!=text);}}
        if(caseId==3&&p[0]==x&&p[1]==y)CHECK(std::as_const(*op).Vehicles().helicopters==1&&std::as_const(*op).Vehicles().helicopterTimer==0&&std::as_const(*op).City().xthg!=things);if(caseId==4&&p[0]==x&&p[1]==y)CHECK(std::as_const(*op).Vehicles().airplanes==1&&std::as_const(*op).City().xthg!=things);
        if(effects.port||effects.military){CHECK(op->Stage()==GrowthScanStage::TileEffects&&op->Current()==p&&op->Summary().tiles==visits.size()-1);for(unsigned owner=0;owner<5;++owner){bool sealed=false;try{if(owner==0)op->City();else if(owner==1)op->State();else if(owner==2)op->Streams();else if(owner==3)op->Runtime();else op->Vehicles();}catch(const std::logic_error&){sealed=true;}CHECK(sealed);}const auto before=std::as_const(*op).Streams().State().crt;CHECK(op->ResumeAfterTileEffects(error)&&std::as_const(*op).Streams().State().crt==before);}else CHECK(op->Stage()==GrowthScanStage::Ready||op->Stage()==GrowthScanStage::Complete);
    }
    CHECK(op->Summary().tiles==visits.size()&&op->Commit(*f.city,*f.state,random,vehicles,f.runtime,error));CHECK(random.State().game==7&&random.State().feedback==9&&f.city->altm==alt&&f.city->xter==terrain);if(!port)CHECK(f.city->xtxt==text&&sameVehicles(vehicles,initialVehicles));CHECK(vehicles.ferries==initialVehicles.ferries&&vehicles.trains==initialVehicles.trains);
    unsigned h=Snapshot(f,random.State().crt,TileDirtyEffects{invalidations});const auto add=[&](unsigned value,unsigned bytes){for(unsigned j=0;j<bytes;++j)h=(h^((value>>(8*j))&255))*16777619u;};
    if(port){for(auto value:*f.city->xthg)add(value,1);for(auto value:*f.city->xtxt)add(value,1);for(auto value:{vehicles.airplanes,vehicles.helicopters,vehicles.ships,vehicles.native004D1864})add(value,2);add(vehicles.helicopterTimer,4);add(static_cast<std::uint16_t>(vehicles.shipX),2);add(static_cast<std::uint16_t>(vehicles.shipY),2);add(sounds,4);}
    else{for(auto value:{vehicles.airplanes,vehicles.helicopters,vehicles.ships,vehicles.native004D1864})add(value,2);add(vehicles.helicopterTimer,4);add(static_cast<std::uint16_t>(vehicles.shipX),2);add(static_cast<std::uint16_t>(vehicles.shipY),2);}add(vehicles.ferries,2);add(vehicles.trains,2);
    add(static_cast<unsigned>(visits.size()),4);for(const auto& v:visits){add(v[0],2);add(v[1],2);add(v[2],1);add(v[3],1);}add(static_cast<unsigned>(hostEvents.size()),4);for(const auto& e:hostEvents){add(e[0],2);add(e[1],2);add(e[2],1);}
    if(h!=growthScanSpecialExpected[caseId]){std::fprintf(stderr,"native special scan%u expected%08X actual%08X\n",caseId,growthScanSpecialExpected[caseId],h);return 1;}return 0;
}
int GrowthScanSpecialNative(){
    const auto rules=OriginalSpecialZoneTables();const auto corners=OriginalCornerMarkers();if(!rules||!corners){std::puts("Original-table special scan profiles skipped; synthetic scan coverage runs separately");return 0;}
    const unsigned ports[]={5,9,129,257,258,513},military[]={0,256,768};unsigned i=0;for(auto p:ports){PortFixture f(p);if(RunSpecialScan(f,f.vehicles,f.seed,true,i++,*rules,*corners))return 1;}for(auto p:military){MilitaryFixture f(p);EntityCreationRuntime vehicles;if(RunSpecialScan(f,vehicles,f.seed,false,i++,*rules,*corners))return 1;}return 0;
}

// Asset-free composition: Center changes live rotation and installs later tiles.
// RCI retains the pass mask; aircraft must observe the changed rotation.
int RunGrowthScanChangedContext(bool f7){
    const unsigned caseId=f7?10:9;std::string error;PortFixture f(258);const auto alt=f.city->altm;const auto terrainPlane=f.city->xter;
    for(int x=17;x<128;x+=4)for(int y=25;y<128;y+=4){f.city->xbld[x*128+y]=0;f.city->xzon[x*128+y]=0;}
    f.state->controls.rotation=0;f.state->buildingTileCounts[0xf7]=0;f.state->census.population=1;
    f.city->xbld[17*128+25]=0x51;f.city->xbit[17*128+25]=0;
    Random random({7,0,0});EntityCreationRuntime vehicles=f.vehicles;vehicles.ferries=0x1357;vehicles.trains=0x2468;DirtyRedrawRuntime dirty=f.runtime;dirty.dirty={11,22,33,44};
    auto op=GrowthScanOperation::Begin(*f.city,*f.state,random,vehicles,dirty,{17,25},{0x2002000,false},std::array<std::uint16_t,4>{0x80,0x20,0x40,0x10},error);CHECK(op);
    const auto first=*op->Current();const auto& initialCity=std::as_const(*op).City();const auto firstIndex=first[0]*128+first[1];
    std::vector<std::array<unsigned,4>> visits{{static_cast<unsigned>(first[0]),static_cast<unsigned>(first[1]),initialCity.xbld[firstIndex],initialCity.xzon[firstIndex]}};unsigned centers=0,roots=0,returns=0,acquires=0;std::vector<std::array<unsigned,3>> hostEvents;unsigned invalidations=0,sounds=0;std::vector<std::array<unsigned,3>> rciTotals;
    GrowthScanTileEffects effects;CHECK(op->Advance({}, {},effects,error)&&op->Maintenance()&&op->Maintenance()->Stage()==GrowthMaintenanceStage::NeedsCenter);
    CHECK((op->Maintenance()->PendingCenter()==std::optional<std::array<std::int16_t,2>>({17,25})));++centers;
    op->City().xbld[17*128+25]=0;op->State().controls.rotation=1;op->State().buildingTileCounts[0xf7]=100;op->State().census.population=0;op->Streams()=Random({7,f7?958u:159u,9});
    op->City().xbld[17*128+29]=0xdd;op->City().xzon[17*128+29]=8;op->City().xbit[17*128+29]=0x40;
    for(int y:{33,37}){op->City().xbld[17*128+y]=0x70;op->City().xzon[17*128+y]=static_cast<std::uint8_t>(y==33?0x82:0x22);for(auto p:std::array<std::array<int,2>,5>{{{17,y},{16,y},{18,y},{17,y-1},{17,y+1}}})op->City().xbit[p[0]*128+p[1]]=0;}
    if(f7){for(int x:{17,18})for(int y:{40,41}){op->City().xbld[x*128+y]=0x71;op->City().xzon[x*128+y]=static_cast<std::uint8_t>(x==17&&y==41?0x82:2);op->City().xbit[x*128+y]=0;}op->City().xbit[16*128+41]=op->City().xbit[17*128+42]=0;}
    CHECK(op->Context().cornerMask==0x80&&op->Context().f7Gate&&op->ResumeAfterCenter(error));
    BuildingCatalog catalog(std::nullopt,std::nullopt,std::nullopt);RemovalEnvironment environment;
    const auto request=*op->Maintenance()->PendingRemoval();CHECK(request.x==17&&request.y==25&&request.animated&&request.receiver.receiverToken==0x2002000&&!request.receiver.mainReceiver);
    CHECK(op->StartRemoval(request.receiver,0,environment,catalog,f.entities,error));++roots;CHECK(op->Maintenance()->Removal()->Route()==RemovalRoute::Noop&&op->Maintenance()->Removal()->EntryEffects().acquireBitmapBuffer);acquires+=op->Maintenance()->Removal()->EntryEffects().acquireBitmapBuffer;RemovalStepEffects step;NeighbourNameRecords names{};EntitySpriteTables sprites;TerrainReconstructionTables terrain;
    CHECK(op->AdvanceRemoval(environment,{f.tiles,f.entities,names,sprites,f.metrics,terrain},step,error)&&op->FinishRemoval(error));++returns;
    GrowthScanResources resources;resources.special.entities=&f.entities;resources.rci.zones=ZoneBuildingTables{};resources.rci.zones->growthClasses.fill(4);resources.rci.zones->states.fill(2);resources.rci.zones->scanWeights.fill(44);
    if(f7){resources.rci.zones->growthClasses[1]=2;resources.rci.zones->states[1]=1;resources.rci.corners=CornerMarkers{0x10,0x20,0x40,0x80,0x20,0x40,0x80,0x10,0x40,0x80,0x10,0x20,0x80,0x10,0x20,0x40};}
    std::vector<std::array<unsigned,3>> converted;
    GrowthScanEnvironment input{{},{},{std::nullopt,1,0}};input.tile=f.environment;unsigned planes=0;
    while(op->Stage()!=GrowthScanStage::Complete){const auto current=op->Current();if(op->Stage()==GrowthScanStage::Ready){const auto p=*current;const auto& c=std::as_const(*op).City();visits.push_back({static_cast<unsigned>(p[0]),static_cast<unsigned>(p[1]),c.xbld[p[0]*128+p[1]],c.xzon[p[0]*128+p[1]]});}CHECK(op->Advance(input,resources,effects,error));CHECK(!effects.military);if(effects.port){invalidations+=effects.port->activeInvalidations;for(unsigned n=0;n<effects.port->activeInvalidations;++n)hostEvents.push_back({static_cast<unsigned>((*current)[0]),static_cast<unsigned>((*current)[1]),0});if(effects.port->shipSound){++sounds;hostEvents.push_back({static_cast<unsigned>((*current)[0]),static_cast<unsigned>((*current)[1]),1});}}if(current&&(*current)[0]==17&&((*current)[1]==33||(*current)[1]==37)){const auto total=std::as_const(*op).State().census.scanTotals[7];CHECK(total==44);rciTotals.push_back({17,static_cast<unsigned>((*current)[1]),total});}if(f7&&current&&(*current)[0]==17&&(*current)[1]==41){const auto& c=std::as_const(*op).City();for(int x:{17,18})for(int y:{40,41})converted.push_back({c.xbld[x*128+y],c.xbit[x*128+y],c.xzon[x*128+y]});CHECK((converted==std::vector<std::array<unsigned,3>>({{0xf7,0xe0,0x20},{0xf7,0xe0,0x10},{0xf7,0xe0,0x40},{0xf7,0xe0,0x80}})));CHECK(std::as_const(*op).State().buildingTileCounts[0xf7]==104&&std::as_const(*op).State().buildingTileCounts[0x71]==-4&&f.state->buildingTileCounts[0xf7]==0);}
        if(op->Stage()==GrowthScanStage::TileEffects)CHECK(op->ResumeAfterTileEffects(error));}
    const auto& city=std::as_const(*op).City();for(unsigned slot=1;slot<40;++slot){const auto* r=city.xthg->data()+slot*12;if((*f.city->xthg)[slot*12]==0&&r[0]==1){++planes;CHECK(r[5]==0?r[1]==2:r[2]==35);}}
    CHECK(random.State().game==7&&std::as_const(*op).Streams().State().game==7&&city.altm==alt&&city.xter==terrainPlane);
    CHECK(planes==1&&std::as_const(*op).Vehicles().airplanes==1&&std::as_const(*op).State().census.scanTotals[7]==44);
    CHECK(op->Context().cornerMask==0x80&&op->Context().f7Gate&&f.state->controls.rotation==0&&vehicles.airplanes==0&&dirty.dirty.top==22);
    CHECK(op->Summary().maintenanceInvocations==1&&op->Summary().maintenanceNotices==1&&op->Summary().tiles==visits.size());
    const auto expectedThings=city.xthg;const auto expectedRandom=std::as_const(*op).Streams().State();
    CHECK(f.state->census.scanTotals[7]==0&&random.State().crt==0&&random.State().feedback==0&&f.city->xbld[17*128+25]==0x51&&f.city->xthg!=expectedThings);
    CHECK(op->Commit(*f.city,*f.state,random,vehicles,dirty,error)&&f.state->controls.rotation==1&&vehicles.airplanes==1&&dirty.dirty.top==-1000);
    CHECK(random.State().game==7&&f.city->altm==alt&&f.city->xter==terrainPlane&&f.state->census.scanTotals[7]==44&&f.city->xbld[17*128+25]==0&&f.city->xthg==expectedThings&&random.State().crt==expectedRandom.crt&&random.State().game==expectedRandom.game&&random.State().feedback==expectedRandom.feedback);
    CHECK(!op->Commit(*f.city,*f.state,random,vehicles,dirty,error));f.runtime=dirty;
    unsigned h=Snapshot(f,random.State().crt,TileDirtyEffects{invalidations});const auto add=[&](unsigned value,unsigned bytes){for(unsigned j=0;j<bytes;++j)h=(h^((value>>(8*j))&255))*16777619u;};
    for(auto v:*f.city->xthg)add(v,1);for(auto v:*f.city->xtxt)add(v,1);for(auto v:{vehicles.airplanes,vehicles.helicopters,vehicles.ships,vehicles.native004D1864})add(v,2);add(vehicles.helicopterTimer,4);add(static_cast<std::uint16_t>(vehicles.shipX),2);add(static_cast<std::uint16_t>(vehicles.shipY),2);add(sounds,4);add(vehicles.ferries,2);add(vehicles.trains,2);
    add(static_cast<unsigned>(visits.size()),4);for(const auto& v:visits){add(v[0],2);add(v[1],2);add(v[2],1);add(v[3],1);}add(static_cast<unsigned>(hostEvents.size()),4);for(const auto& v:hostEvents){add(v[0],2);add(v[1],2);add(v[2],1);}
    for(auto v:f.state->census.scanTotals)add(v,4);add(random.State().feedback,4);add(f.state->controls.rotation,2);add(f.state->census.population,4);add(centers,4);add(roots,4);add(returns,4);add(op->Summary().maintenanceNotices,4);add(acquires,4);add(1,4);add(op->Context().cornerMask,4);add(op->Context().f7Gate,4);add(static_cast<unsigned>(op->Context().receiver.receiverToken),4);add(static_cast<unsigned>(rciTotals.size()),4);for(const auto& v:rciTotals)for(auto n:v)add(n,4);
    if(f7){CHECK(converted.size()==4&&f.state->buildingTileCounts[0xf7]==104);for(const auto& v:converted)for(auto n:v)add(n,1);}
    const auto expected=f7?growthScanF7Expected:growthScanContextExpected;if(h!=expected){std::fprintf(stderr,"native context case%u expected%08X actual%08X\n",caseId,expected,h);return 1;}return 0;
}

int GrowthScanChangedContext(){if(RunGrowthScanChangedContext(false))return 1;return RunGrowthScanChangedContext(true);}
