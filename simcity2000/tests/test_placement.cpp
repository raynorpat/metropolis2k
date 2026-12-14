#include "sim/BuildingCatalog.h"
#include "data/CityFile.h"
#include "data/SpriteBank.h"
#include "sim/SpriteMetrics.h"
#include "tools/HeadlessNumericProfile.h"
#include <cstdio>
#include <filesystem>
#include <climits>

using namespace sc2k::sim;
using namespace sc2k::tools;
#define CHECK(c) do { if (!(c)) { std::fprintf(stderr,"Placement %d: %s [%s]\n",__LINE__,#c,error.c_str()); return 1; } } while(0)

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
    fixture->xzon.fill(0); fixture->xbld.fill(0); fixture->xter.fill(0); fixture->xbit.fill(0);
    CHECK(fixture->xund);
    CHECK(fixture->xtxt && fixture->xmic);
    fixture->xtxt->fill(0);
    fixture->xmic->fill(0);
    auto word=[&](int k,unsigned v) {
        for (int j=3;j>=0;--j) { fixture->misc[k*4+j]=std::uint8_t(v); v>>=8; }
    };
    for(int k=462;k<478;++k) word(k,0);
    word(1035,49999);
    fixture->altm.fill(3); fixture->xund->fill(0);
    auto load=[&](unsigned funds) {
        for(int i=23;i>=20;--i) { fixture->misc[i]=std::uint8_t(funds); funds>>=8; }
        return s.Load(*fixture,profile.Inputs(),error);
    };
    using K=FacilityKind;
    const auto at=[](int x,int y){return x*128+y;};
    CHECK(FacilityChoice(6,4)==K::Bus && FacilityChoice(7,2)==K::RailDepot);
    CHECK(FacilityChoice(7,3)==K::SubwayStation && !FacilityChoice(7,4));
    CHECK(!FacilityChoice(8,0) && !FacilityChoice(8,1));
    CHECK(FacilityChoice(12,0)==K::School && FacilityChoice(13,0)==K::Police);
    CHECK(FacilityChoice(14,4)==K::Marina && FacilityChoice(5,3)==K::Dome);
    CHECK(load(5000));
    CHECK(s.CommitLabel(32,32,0,"Market"));
    const auto tag=(*s.City().xtxt)[at(32,32)];
    CHECK(tag>0 && tag<=50 && s.State().labels[tag][0]=='M');
    CHECK(!s.CommitLabel(32,32,0,"Stale") && !s.CommitLabel(32,32,tag,std::string(25,'x')));
    CHECK(s.CommitLabel(32,32,tag,"Store") && s.State().labels[tag][0]=='S');
    CHECK(s.CommitLabel(32,32,tag,"") && !(*s.City().xtxt)[at(32,32)] && !s.State().labels[tag][0]);
    word(1034,0);
    word(8,6);
    word(30,31);
    struct Case { K kind; int id,n,price,account; };
    const Case cases[]={
        {K::Mayor,243,2,0},{K::CityHall,208,3,0},{K::Statue,219,1,0},{K::Dome,255,4,0},
        {K::Plymouth,251,4,100000},{K::Forest,252,4,120000},{K::Darco,253,4,150000},{K::Launch,254,4,200000},
        {K::Bus,236,2,250},{K::RailDepot,237,2,500},{K::SubwayStation,233,1,250},
        {K::School,214,3,250,8},{K::College,217,4,1000,9},{K::Library,245,2,500},{K::Museum,212,3,1000},
        {K::Police,210,3,500,5},{K::Fire,211,3,500,6},{K::Hospital,209,3,500,7},{K::Prison,216,4,3000},
        {K::SmallPark,13,1,20},{K::BigPark,213,3,150},{K::Zoo,218,4,3000},{K::Stadium,215,4,5000}
    };
    for (int rotation=0;rotation<4;++rotation) {
        word(2,rotation);
        for (const auto& v : cases) {
            const FacilitySite site{v.kind,64,64};
            if (v.price) {
                CHECK(load(v.price-1));
                const auto* prior=&s.City();
                CHECK(s.CommitFacility(site).status==EditStatus::InsufficientFunds && prior==&s.City());
            }
            CHECK(load(v.price));
            const auto amount=s.State().accounts[v.account].amount;
            const auto result=s.CommitFacility(site);
            CHECK(result.status==EditStatus::Committed && result.charge==v.price && s.State().treasury==0);
            CHECK(s.State().buildingTileCounts[v.id]==v.n*v.n);
            if (v.kind==K::Stadium) {
                const auto marker=(*s.City().xtxt)[at(64,64)];
                CHECK(marker>=51 && marker<=200);
                CHECK(s.CommitLabel(64,64,marker,"Visitors",2));
                const int offset=(marker-51)*8;
                CHECK((*s.City().xmic)[offset+5]==2 && (*s.City().xmic)[offset+7]==253);
                CHECK(s.State().labels[253][0]=='V' && (s.State().feedback.sectorMask&4));
                CHECK(!s.CommitLabel(64,64,marker,"Duplicate",2));
                CHECK(s.CommitLabel(64,64,marker,"Field"));
                CHECK(s.State().labels[marker][0]=='F' && s.State().labels[253][0]=='V');
            }
            if (v.account) CHECK(s.State().accounts[v.account].amount==amount+1);
            const int left=64-(v.n>2);
            for (int x=left;x<left+v.n;++x) for (int y=left;y<left+v.n;++y) {
                CHECK(s.City().xbld[at(x,y)]==v.id);
                const auto origin=BuildingCatalog().OwnedFootprint(s.City(),x,y,rotation);
                CHECK(origin && origin->x==left && origin->y==left+v.n-1 && origin->size==v.n);
            }
            if (v.kind==K::Stadium) {
                CHECK(load(v.price+1));
                CHECK(s.CommitFacility(site).status==EditStatus::Committed);
                const auto marker=(*s.City().xtxt)[at(64,64)];
                CHECK(s.CommitLabel(64,64,marker,"Visitors",2));
                const auto removal=s.CommitEdit({EditTool::Clear,64,64});
                CHECK(removal.status==EditStatus::Committed && removal.removalSound==504);
                CHECK(s.State().feedback.sectorMask==0);
            }
            if (v.kind==K::SubwayStation) CHECK((*s.City().xund)[at(64,64)]==35 && !(s.City().xbit[at(64,64)]&32));
            if (v.kind==K::SmallPark || v.kind==K::BigPark) CHECK(!(s.City().xbit[at(64,64)]&128));
            if (!v.price) CHECK(s.CommitFacility({v.kind,80,80}).status==EditStatus::Blocked);
        }
    }
    CHECK(load(3000));
    CHECK(s.CommitFacility({K::Police,0,0}).status==EditStatus::Blocked);
    CHECK(s.CommitFacility({K::School,127,127}).status==EditStatus::Blocked);
    CHECK(s.CommitFacility({K::Fire,INT_MIN,127}).status==EditStatus::InvalidTile);
    CHECK(s.CommitFacility({K::Marina,40,40}).status==EditStatus::Blocked);
    CHECK(s.CommitFacility({K::Police,40,40}).charge==500);
    const auto* prior=&s.City();
    CHECK(s.CommitFacility({K::Hospital,42,42}).status==EditStatus::Blocked && &s.City()==prior);
    CHECK(s.State().treasury==2500 && (*s.City().xmic)[80]==210 && (*s.City().xtxt)[at(39,39)]==61);
    fixture->xbit[at(40,40)]=4;
    fixture->xter[at(40,40)]=16;
    CHECK(load(1000) && s.CommitFacility({K::Marina,40,40}).charge==1000);
    CHECK(s.State().buildingTileCounts[248]==9 && (s.City().xbit[at(40,40)]&4));
    for (int x=39;x<=41;++x) for (int y=39;y<=41;++y) fixture->xbit[at(x,y)]=4;
    CHECK(load(1000) && s.CommitFacility({K::Marina,40,40}).status==EditStatus::Blocked);
    word(30,16);
    for (int j=13;j<=15;++j) word(462+j,1);
    CHECK(load(200000) && FacilityOption(s.State(),K::Plymouth) && !FacilityOption(s.State(),K::Forest));
    CHECK(s.CommitFacility({K::Forest,64,64}).status==EditStatus::Blocked);
    CHECK(s.CommitFacility({K::Plymouth,64,64}).charge==100000);
    CHECK(s.CommitFacility({K::Plymouth,80,80}).charge==100000);
    word(30,0);
    word(8,0);
    CHECK(load(200000) && !FacilityOption(s.State(),K::Mayor) && !FacilityOption(s.State(),K::Plymouth));
    CHECK(s.CommitZone({8,20,20,23,23}).charge==4000);
    CHECK(s.CommitZone({9,30,30,33,33}).charge==2400);
    CHECK((s.City().xzon[at(20,20)]&15)==8 && (s.City().xzon[at(30,30)]&15)==9);
    return 0;
}
