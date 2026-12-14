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
#define CHECK(c) do { if (!(c)) { std::fprintf(stderr,"UtilityDrag %d: %s [%s]\n",__LINE__,#c,error.c_str()); return 1; } } while(0)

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
    using T=TransportTool;
    auto at=[](int x,int y){return x*128+y;};
    CHECK(load(5000));
    CHECK(s.State().census.population==49999);
    CHECK(s.CommitFacility({K::Coal,10,10}).charge==4000);
    CHECK(s.State().buildingTileCounts[207]==16 && s.State().utilities->powerCapacity==704);
    CHECK(s.City().xbld[at(9,9)]==207 && s.City().xbld[at(12,12)]==207);
    CHECK((*s.City().xtxt)[at(11,12)]==61 && (*s.City().xmic)[80]==207 && (*s.City().xmic)[83]==200);
    const auto origin=BuildingCatalog().QueryOrigin(s.City(),11,10,s.State().controls.rotation);
    CHECK(s.State().labels[61][0]=='C');
    CHECK(origin && origin->x==9 && origin->y==12 && origin->size==4);
    CHECK(s.CommitFacility({K::Pump,17,10}).charge==100);
    CHECK(s.City().xbld[at(17,10)]==220 && (*s.City().xund)[at(17,10)]==30);
    CHECK(!(s.City().xbit[at(17,10)]&0x40));
    CHECK(s.CommitTransport({T::PowerLine,16,10,13,10}).charge==8);
    CHECK((s.City().xbit[at(17,10)]&0x50)==0x40);
    CHECK(s.City().xbld[at(14,10)]==15);
    CHECK(s.CommitTransport({T::Pipe,13,10,16,10}).charge==12);
    CHECK((s.City().xbit[at(17,10)]&0x50)==0x50 && s.State().utilities->waterSupply>0);
    CHECK((*s.City().xund)[at(14,10)]==17 && s.City().xbld[at(14,10)]==15);
    CHECK(s.State().treasury==880);
    const auto* before=&s.City();
    CHECK(s.CommitFacility({K::Tower,10,10}).status==EditStatus::Blocked);
    CHECK(s.CommitFacility({K::Coal,50,50}).status==EditStatus::InsufficientFunds);
    CHECK(s.CommitFacility({K::Pump,INT_MAX,10}).status==EditStatus::InvalidTile);
    CHECK(before==&s.City() && s.State().treasury==880);

    word(4,9600);
    word(1035,50000);
    CHECK(load(5000));
    CHECK(s.CommitFacility({K::Coal,10,10}).charge==4000);
    CHECK(s.CommitFacility({K::Pump,17,10}).charge==100);
    CHECK(s.CommitTransport({T::PowerLine,13,10,16,10}).charge==8);
    CHECK(s.CommitTransport({T::Pipe,13,10,16,10}).charge==12);
    CHECK(!s.State().utilities->powerCapacity && !s.State().utilities->waterSupply);
    s.SetSpeed(Speed::Swallow);
    for (unsigned phase=1;phase<=20;++phase) {
        s.Heartbeat();
        const auto next=s.TryAdvance(profile.Environment());
        error=next.error;
        CHECK(next.completed && next.phase==phase);
        CHECK(s.State().utilities->powerCapacity==704 && (s.City().xbit[at(14,10)]&0x40));
        if (phase<20) CHECK(!s.State().utilities->waterSupply && !(s.City().xbit[at(17,10)]&0x10));
    }
    CHECK(s.State().utilities->waterSupply>0 && (s.City().xbit[at(17,10)]&0x50)==0x50);

    // Exercise all sites and verify that the catalog can resolve each footprint.
    word(1035,49999);
    word(26,20);
    word(1000,0);
    constexpr int costs[]={4000,400,6600,2000,15000,100,1300,28000,40000,100,250,500,1000};
    constexpr int ids[]={207,198,202,201,203,200,204,205,206,220,235,244,250};
    for (int k=0;k<=int(K::Desalination);++k) {
        const auto kind=K(k);
        if (kind==K::Hydro) continue;
        CHECK(load(costs[k]));
        CHECK(FacilityOption(s.State(),kind));
        CHECK(s.CommitFacility({kind,50,50}).charge==costs[k] && !s.State().treasury);
        CHECK(s.City().xbld[at(50,50)]==ids[k]);
        const auto n=BuildingCatalog().FootprintSize(ids[k]);
        CHECK(n && s.State().buildingTileCounts[ids[k]]==*n * *n);
    }
    CHECK(load(10000));
    CHECK(s.CommitFacility({K::Coal,126,126}).status==EditStatus::Blocked);
    CHECK(s.CommitFacility({K::Coal,0,0}).status==EditStatus::Blocked);
    CHECK(s.CommitFacility({K(99),50,50}).status==EditStatus::Blocked);
    CHECK(s.State().treasury==10000);
    word(26,95);
    CHECK(load(1300));
    before=&s.City();
    const auto streams=s.RandomStreams();
    CHECK(s.CommitFacility({K::Solar,50,50}).status==EditStatus::Blocked);
    CHECK(&s.City()==before && s.State().treasury==1300 && s.RandomStreams().crt==streams.crt);
    word(26,20);

    fixture->xbld[at(2,3)]=29;
    (*fixture->xund)[at(2,3)]=1;
    fixture->xzon[at(1,3)]=0x81;
    CHECK(load(15));
    CHECK(s.CommitTransport({T::PowerLine,1,3,3,3}).charge==6);
    CHECK(s.CommitTransport({T::Pipe,1,3,3,3}).charge==9);
    CHECK(s.City().xbld[at(2,3)]==67 && (*s.City().xund)[at(2,3)]==31);
    CHECK((s.City().xbit[at(2,3)]&0xa0)==0xa0 && s.City().xzon[at(1,3)]==0x81);
    CHECK(s.State().treasury==0);
    CHECK(s.CommitTransport({T::Pipe,5,5,6,5}).status==EditStatus::InsufficientFunds);
    CHECK(!(*s.City().xund)[at(5,5)]);
    for (int x=10;x<=14;++x) {
        fixture->xter[at(x,9)]=x==10?33:x==14?35:16;
        fixture->xbit[at(x,9)]=4;
    }
    CHECK(load(50) && s.CommitTransport({T::PowerLine,10,9,14,9}).charge==50);
    CHECK(s.City().xbld[at(12,9)]==92 && (s.City().xbit[at(12,9)]&0x80));
    for (int x=43;x<=45;++x) fixture->xzon[at(x,50)]=1;
    CHECK(load(4000));
    const auto feedback=s.RandomStreams().feedback;
    CHECK(FacilityFootprint(s.City(),s.State(),{K::Coal,50,50}) && s.RandomStreams().feedback==feedback);
    CHECK(s.CommitFacility({K::Coal,50,50}).status==EditStatus::Blocked);
    CHECK(s.RandomStreams().feedback!=feedback && s.State().treasury==4000 && !s.City().xbld[at(50,50)]);
    CHECK(s.CommitFacility({K::Coal,50,50}).charge==4000);
    word(1000,0x20000);
    CHECK(load(15000) && !FacilityOption(s.State(),K::Nuclear));
    word(467,1);
    CHECK(load(50000));
    CHECK(!FacilityOption(s.State(),K::Fusion));
    CHECK(s.CommitFacility({K::Fusion,12,10}).status==EditStatus::Blocked);
    CHECK(s.CommitFacility({K::Hydro,40,40}).status==EditStatus::Blocked);
    fixture->xter[at(40,40)]=46;
    CHECK(load(400) && s.CommitFacility({K::Hydro,40,40}).charge==400);
    CHECK(s.City().xbld[at(40,40)]==198 || s.City().xbld[at(40,40)]==199);
    return 0;
}
