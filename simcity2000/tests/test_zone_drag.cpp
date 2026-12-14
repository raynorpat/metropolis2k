#include "data/CityFile.h"
#include "data/SpriteBank.h"
#include "sim/SpriteMetrics.h"
#include "sim/BuildingCatalog.h"
#include "tools/HeadlessNumericProfile.h"
#include "tools/HeadlessSimulationHost.h"
#include <cstdio>
#include <filesystem>
#include <climits>

using namespace sc2k::sim;
using namespace sc2k::tools;
#define CHECK(c) do { if (!(c)) { std::fprintf(stderr,"ZoneDrag %d: %s [%s]\n",__LINE__,#c,error.c_str()); return 1; } } while(0)

int main()
{
    std::string error;
    const std::filesystem::path root(SC2K_DEMO_DIR);
    auto demo=sc2k::data::CityFile::Load(root/"DEMOCITY.SC2");
    CHECK(demo);
    std::vector<MarkerSpriteMetrics> metrics;
    using sc2k::data::SpriteBank;
    CHECK(BuildSpriteMetrics(SpriteBank::Load(root/"SPECIAL.DAT"),SpriteBank::Load(root/"LARGE.DAT"),
                             SpriteBank::Load(root/"SMALLMED.DAT"),metrics,error));
    HeadlessNumericProfile profile({1,1,1},std::move(metrics),std::uint8_t{0});
    SimulationSession s;
    auto fixture=std::make_unique<CityModel>(demo.city);
    fixture->xzon.fill(0x80); fixture->xbld.fill(0); fixture->xter.fill(0); fixture->xbit.fill(0);
    auto load=[&](unsigned funds) {
        for(int i=23;i>=20;--i) { fixture->misc[i]=std::uint8_t(funds); funds>>=8; }
        return s.Load(*fixture,profile.Inputs(),error);
    };
    CHECK(s.CommitZone({1,0,0,1,1}).status==EditStatus::NotLoaded);
    for (int z : {1,2,3,4,5,6,8,9}) {
        const int cost=z==8 ? 250 : z==9 ? 150 : z%2 ? 5 : 10;
        const ZoneDrag reverse{z,127,127,126,125};
        CHECK(load(6*cost-1));
        const auto* old=&s.City();
        CHECK(s.CommitZone(reverse).status==EditStatus::InsufficientFunds && &s.City()==old);
        CHECK(load(6*cost+6));
        s.SetSpeed(Speed::Pause);
        CHECK(ZonePrice(s.City(),reverse)==6*cost && s.CommitZone(reverse).charge==6*cost);
        CHECK(s.State().treasury==6 && s.City().xzon.back()==(0x80|z));
        CHECK(s.CommitZone({z,126,125,127,127}).status==EditStatus::Unchanged);
        CHECK(s.CommitZone({0,126,125,127,127}).charge==6 && s.State().treasury==0);
        CHECK(s.City().xzon==fixture->xzon);
    }
    fixture->xzon[0]=0xf1; fixture->xzon[1]=7; fixture->xbld[2]=5; fixture->xbld[3]=13;
    fixture->xbld[4]=29; fixture->xter[5]=6; fixture->xbld[6]=2; fixture->xbld[7]=14;
    fixture->xbit[8]=4; fixture->xter[8]=16;
    CHECK(load(100));
    CHECK(s.CommitZone({1,0,0,0,7}).charge==10);
    CHECK(s.City().xzon[1]==7 && s.City().xzon[2]==0x80 && s.City().xzon[3]==0x80 &&
          s.City().xzon[4]==0x80 && s.City().xzon[5]==0x80 && s.City().xzon[6]==0x81);
    CHECK(s.CommitZone({0,0,7,0,0}).charge==3 && s.City().xzon[0]==0xf0);
    CHECK(s.City().xbld[6]==0 && s.City().xbld[7]==14 && s.State().buildingTileCounts[2]==0);
    CHECK(s.CommitZone({1,0,8,0,9}).status==EditStatus::Blocked);
    CHECK(s.CommitZone({1,0,1,0,9}).status==EditStatus::Blocked);
    CHECK(s.CommitZone({1,0,2,0,9}).status==EditStatus::Blocked);
    CHECK(s.CommitZone({1,0,5,0,5}).charge==30 && s.City().xzon[5]==0x80);
    CHECK(s.CommitZone({0,0,0,0,0}).charge==1);
    CHECK(s.CommitZone({0,0,0,0,0,true}).status==EditStatus::Unchanged);
    const auto* saved=&s.City();
    for(int bad : {-1,128,INT_MIN,INT_MAX}) {
        CHECK(s.CommitZone({1,bad,0,0,0}).status==EditStatus::InvalidTile);
        CHECK(s.CommitZone({1,0,0,0,bad}).status==EditStatus::InvalidTile);
    }
    for(int bad : {-1,7,10,256}) CHECK(s.CommitZone({bad,0,0,1,1}).status==EditStatus::Blocked);
    CHECK(saved==&s.City() && s.State().treasury==56);
    // A paid rectangle visits unzoned rubble too. Water can count toward
    // the drag price on flat terrain, but cannot receive the edit.
    fixture->xzon[9]=0x82;
    fixture->xbld[10]=3;
    fixture->xbit[11]=4;
    fixture->xzon[11]=0x81;
    CHECK(load(2) && s.CommitZone({0,0,9,0,11}).charge==2);
    CHECK(s.City().xzon[9]==0x80 && !s.City().xbld[10] && s.City().xzon[11]==0x81);
    fixture->misc[468*4+3]=1; // Pending airport unlock.
    CHECK(load(1000) && !(s.State().availability.masks[8]&2));
    CHECK(s.CommitZone({8,0,0,0,0}).status==EditStatus::Blocked && s.State().treasury==1000);

    // Cross a full scan period after zoning vacant demo land.
    CHECK(s.Load(demo.city,profile.Inputs(),error));
    const auto population=s.State().census.population;
    int sector=1;
    std::array<int,6> edited{};
    for(int i=0;i<16384 && sector<=6;++i) {
        if (s.City().xbld[i] || s.City().xter[i] || (s.City().xzon[i]&15) || (s.City().xbit[i]&4)) continue;
        CHECK(s.CommitZone({sector,i/128,i%128,i/128,i%128}).status==EditStatus::Committed);
        edited[sector-1]=i;
        ++sector;
    }
    CHECK(sector==7 && s.State().census.population==population);
    HeadlessSimulationHost host(profile.Environment(),0);
    Phase0CallbackDriver driver(s,host);
    s.SetSpeed(Speed::Swallow);
    BuildingCatalog catalog;
    const auto corners=OriginalTileDirtyTables();
    CHECK(corners);
    std::array<unsigned,7> expected{};
    for(int tick=0;tick<36;++tick) {
        // Read each partition before growth can replace or abandon its buildings.
        const int phase=(s.Calendar().phase+1)%25;
        if (tick>=15 && phase>=3 && phase<=18) {
            const auto mask=corners->corners[s.State().controls.rotation];
            for(int x=(phase-3)/4;x<128;x+=4) for(int y=(phase-3)%4;y<128;y+=4) {
                const int i=x*128+y,z=s.City().xzon[i]&15;
                if (z<1 || z>6 || !(s.City().xzon[i]&mask&0xf0)) continue;
                const auto b=catalog.ZoneBuilding(s.City().xbld[i]);
                if (b && b->state==ZoneBuildingState::Developed) expected[z]+=b->baseScanWeight;
            }
        }
        auto next=driver.Advance();
        if (next && next->status==AdvanceStatus::NotDue) {
            s.Heartbeat();
            next=driver.Advance();
        }
        while(next && next->status==AdvanceStatus::NeedsCallback) {
            CHECK(s.CommitZone({1,0,0,0,0}).status==EditStatus::Busy);
            CHECK(driver.DispatchPending(error)==Phase0DispatchStatus::Handled);
            next=driver.Advance();
        }
        if (next && !next->completed) error=next->call+" "+next->error;
        CHECK(next && next->completed && host.ConsumeCommitted(*next,error));
        if (tick>=15 && phase>=3 && phase<=18)
            for(int z=1;z<=6;++z) CHECK(s.State().census.scanTotals[z]==expected[z]);
    }
    const auto& census=s.State().census;
    CHECK(s.Calendar().phase==21 && census.period);
    for(int z=1;z<=6;++z) CHECK(census.scanTotals[z]==expected[z]);
    unsigned total=0;
    for(int j=0;j<3;++j) {
        const auto units=expected[2*j+1]+expected[2*j+2];
        CHECK(units==census.period->sectorUnits[j]);
        total+=units;
    }
    CHECK(total*10==census.population);
    for(int z=1;z<=6;++z) CHECK((s.City().xzon[edited[z-1]]&15)==z);
    std::array<int,256> inventory{};
    for(int i=0;i<16384;++i) if ((s.City().xzon[i]&15)!=7) ++inventory[s.City().xbld[i]];
    for(int id=0;id<256;++id) CHECK(inventory[id]==s.State().buildingTileCounts[id]);
    return 0;
}
