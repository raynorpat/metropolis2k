#include "data/CityFile.h"
#include "sim/BridgeSegment.h"
#include "data/SpriteBank.h"
#include "sim/SpriteMetrics.h"
#include "tools/HeadlessNumericProfile.h"
#include <cstdio>
#include <filesystem>
#include <climits>

using namespace sc2k::sim;
using namespace sc2k::tools;
#define CHECK(c) do { if (!(c)) { std::fprintf(stderr,"TransportDrag %d: %s [%s]\n",__LINE__,#c,error.c_str()); return 1; } } while(0)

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
    CHECK(fixture->xund);
    fixture->xtxt->fill(0);
    fixture->altm.fill(3); fixture->xund->fill(0);
    auto load=[&](unsigned funds) {
        for(int i=23;i>=20;--i) { fixture->misc[i]=std::uint8_t(funds); funds>>=8; }
        return s.Load(*fixture,profile.Inputs(),error);
    };
    using T=TransportTool;
    auto at=[](int x,int y){return x*128+y;};
    CHECK(load(1000));
    CHECK(s.CommitTransport({T::Road,6,4,2,4}).charge==50);
    CHECK(s.City().xbld[at(4,4)]==30);
    CHECK(s.CommitTransport({T::Rail,4,2,4,6}).charge==125);
    CHECK(s.City().xbld[at(4,4)]==70 && s.City().xbld[at(4,3)]==44);
    CHECK(s.CommitTransport({T::Road,3,2,3,6}).charge==50);
    CHECK(s.City().xbld[at(3,4)]==43 && s.State().treasury==775);
    CHECK(s.CommitTransport({T::Subway,8,2,8,6}).charge==500);
    CHECK((*s.City().xund)[at(8,3)]==1);
    CHECK(s.CommitTransport({T::Link,8,7,8,7}).status==EditStatus::Committed);
    CHECK((*s.City().xund)[at(8,7)]==35 && s.City().xbld[at(8,7)]==109);
    fixture->xbld[at(2,2)]=120;
    CHECK(load(19));
    const auto* prior=&s.City();
    CHECK(s.CommitTransport({T::Road,0,2,4,2}).status==EditStatus::InsufficientFunds);
    CHECK(&s.City()==prior && s.State().treasury==19);
    CHECK(load(20) && s.CommitTransport({T::Road,0,2,4,2}).charge==20);
    CHECK(s.City().xbld[at(1,2)]==30 && s.City().xbld[at(2,2)]==120 && !s.City().xbld[at(3,2)]);
    CHECK(s.CommitTransport({T::Road,2,2,2,4}).status==EditStatus::Blocked);
    CHECK(s.CommitTransport({T::Rail,0,0,INT_MAX,1}).status==EditStatus::InvalidTile);
    CHECK(s.State().treasury==0);
    fixture->xter[at(7,5)]=3;
    fixture->xter[at(10,5)]=1;
    fixture->altm[at(8,5)]=4;
    fixture->altm[at(9,5)]=5;
    CHECK(load(600) && s.CommitTransport({T::Tunnel,7,5,7,5}).charge==600);
    CHECK(s.City().xbld[at(7,5)]==65 && s.City().xbld[at(10,5)]==63);
    CHECK((s.City().altm[at(9,5)]>>10)==3);
    CHECK(load(601) && s.CommitTransport({T::Tunnel,7,5,7,5}).charge==600);
    CHECK(s.CommitEdit({EditTool::Clear,7,5}).charge==1);
    CHECK(!s.City().xbld[at(10,5)] && s.City().altm==fixture->altm);
    CHECK(load(599) && s.CommitTransport({T::Tunnel,7,5,7,5}).status==EditStatus::InsufficientFunds);
    CHECK(s.City().altm==fixture->altm && s.City().xbld==fixture->xbld);
    for (int x=10;x<=14;++x) {
        fixture->xter[at(x,9)]=x==10?33:x==14?35:16;
        fixture->xbit[at(x,9)]=4;
    }
    CHECK(load(250) && s.CommitTransport({T::Road,10,9,14,9,3}).charge==250);
    CHECK(s.City().xbld[at(11,9)]==86 && s.City().xbld[at(12,9)]==88 && s.City().xbld[at(13,9)]==86);
    CHECK(load(500) && !PlanTransport(s.City(),s.State(),{T::Road,10,9,14,9,4}));
    CHECK(!PlanTransport(s.City(),s.State(),{T::Rail,10,9,14,9,3}));
    for (int x=10;x<=16;++x) {
        fixture->xter[at(x,15)]=x==10?33:x==16?35:16;
        fixture->xbit[at(x,15)]=4;
    }
    CHECK(load(524) && s.CommitTransport({T::Road,10,15,16,15,4}).status==EditStatus::InsufficientFunds);
    CHECK(load(525) && s.CommitTransport({T::Road,10,15,16,15,4}).charge==525);
    CHECK(s.City().xbld[at(11,15)]==85 && s.City().xbld[at(15,15)]==81);
    for(auto tool : {T::Road,T::Rail}) {
        const int cost=tool==T::Road ? 125 : 375;
        CHECK(load(cost) && s.CommitTransport({tool,10,9,14,9}).charge==cost);
        CHECK(s.City().xbld[at(12,9)]==(tool==T::Road?87:90));
        CHECK((s.City().xbit[at(12,9)]&2) && !(s.City().xbit[at(14,9)]&4));
        CHECK(load(cost+1) && s.CommitTransport({tool,10,9,14,9}).charge==cost);
        CHECK(s.CommitEdit({EditTool::Clear,12,9}).charge==1);
        for(int k=11;k<=13;++k) CHECK(!s.City().xbld[at(k,9)]);
        CHECK(load(cost-1) && s.CommitTransport({tool,10,9,14,9}).status==EditStatus::InsufficientFunds);
        CHECK(s.City().xbld==fixture->xbld && s.City().xter==fixture->xter);
    }
    // A rejected extension must not replace the last accepted junction.
    CHECK(load(30) && s.CommitTransport({T::Road,30,30,32,30}).charge==30);
    prior=&s.City();
    CHECK(s.CommitTransport({T::Road,31,29,31,31}).status==EditStatus::InsufficientFunds);
    CHECK(prior==&s.City() && s.City().xbld[at(31,30)]==30 && s.State().treasury==0);
    (*fixture->xund)[at(15,16)]=16;
    fixture->xbld[at(15,16)]=14;
    fixture->xzon[at(15,16)]=0xf1;
    CHECK(load(330));
    CHECK(s.CommitTransport({T::Road,14,16,16,16}).charge==30);
    CHECK(s.City().xbld[at(15,16)]==68 && s.City().xzon[at(15,16)]==0xf0);
    CHECK(s.CommitTransport({T::Subway,14,16,16,16}).charge==300);
    CHECK((*s.City().xund)[at(15,16)]==32 && s.City().xbld[at(15,16)]==68);
    CHECK(s.State().treasury==0);
    CHECK(load(100) && s.CommitTransport({T::Road,127,127,125,125}).charge==50);
    CHECK(s.City().xbld[at(127,126)]==37 && s.City().xbld[at(125,125)]==30);
    fixture->xter[at(40,40)]=5;
    CHECK(load(35) && s.CommitTransport({T::Road,40,40,40,40}).charge==35);
    CHECK(s.City().xter[at(40,40)]==13 && s.State().treasury==0);
    CHECK(load(100));
    CHECK(s.CommitTransport({T::Highway,127,127,127,127}).charge==100);
    for (int x:{126,127}) for (int y:{126,127})
        CHECK(s.City().xbld[at(x,y)]==73 && s.City().xzon[at(x,y)]==0xf0);
    CHECK(s.CommitTransport({T::Highway,126,126,126,126}).status==EditStatus::Blocked);
    CHECK(load(199));
    CHECK(s.CommitTransport({T::Highway,53,53,50,53}).status==EditStatus::InsufficientFunds);
    CHECK(s.State().treasury==199 && !s.City().xbld[at(52,52)]);
    fixture->xbld[at(49,53)]=120;
    CHECK(load(300));
    CHECK(s.CommitTransport({T::Highway,53,53,46,53}).charge==200);
    CHECK(s.City().xbld[at(50,52)]==74 && !s.City().xbld[at(48,52)]);
    CHECK(s.City().xbld[at(49,53)]==120 && s.State().treasury==100);
    CHECK(load(1000));
    CHECK(s.CommitTransport({T::Highway,60,60,64,62}).charge==400);
    CHECK(s.City().xbld[at(64,60)]==103 && s.City().xbld[at(65,61)]==103);
    CHECK(QueryBridgeSegment(s.City(),64,60)==10);
    for (int k=0;k<4;++k) {
        constexpr int offset[]={0,128,129,1};
        CHECK(s.City().xzon[at(64,60)+offset[k]]==(16<<((s.City().misc[11]+k)&3)));
    }
    CHECK(s.City().xbld[at(64,62)]==73 && s.City().xbld[at(62,60)]==74);
    CHECK(s.CommitTransport({T::Highway,64,60,66,60}).charge==100);
    CHECK(s.City().xbld[at(64,60)]==105);
    CHECK(s.CommitTransport({T::Ramp,62,62,62,62}).status==EditStatus::Blocked);
    CHECK(s.CommitTransport({T::Road,61,62,61,62}).charge==10);
    CHECK(s.CommitTransport({T::Ramp,62,62,62,62}).charge==25);
    CHECK(s.City().xbld[at(62,62)]==94 && !(s.City().xbit[at(62,62)]&2));

    fixture->xbld[at(70,70)]=29;
    fixture->xbld[at(70,71)]=29;
    CHECK(load(300));
    CHECK(s.CommitTransport({T::Highway,68,70,72,70}).charge==300);
    CHECK(s.City().xbld[at(70,70)]==76 && s.City().xbld[at(71,71)]==74);
    CHECK(load(300));
    CHECK(s.CommitTransport({T::Highway,70,70,70,72}).status==EditStatus::Blocked);
    for (int x=81;x<=86;++x) for (int y:{80,81}) {
        fixture->xter[at(x,y)]=(x==81 || x==86)?33:16;
        fixture->xbit[at(x,y)]=4;
    }
    CHECK(load(1200));
    CHECK(s.CommitTransport({T::Highway,81,81,81,81}).charge==800);
    CHECK(s.City().xbld[at(82,81)]==74 && s.City().xter[at(82,81)]==16);
    CHECK(load(1199));
    CHECK(s.CommitTransport({T::Highway,80,80,88,80,6}).status==EditStatus::InsufficientFunds);
    CHECK(!s.City().xbld[at(78,80)] && s.State().treasury==1199);
    CHECK(load(1200));
    CHECK(s.CommitTransport({T::Highway,80,80,88,80,6}).charge==1200);
    CHECK(s.City().xbld[at(80,80)]==107 && s.City().xbld[at(82,80)]==106);
    CHECK(s.City().xbld[at(78,80)]==99 && s.City().xbld[at(88,80)]==97);
    CHECK(s.City().xbit[at(80,81)]&2);
    CHECK(QueryBridgeSegment(s.City(),80,80)==16);
    fixture->xbld[at(78,80)]=120;
    CHECK(load(1200));
    CHECK(s.CommitTransport({T::Highway,80,80,88,80,6}).status==EditStatus::Blocked);
    CHECK(s.State().treasury==1200);
    // Crossing a one-level contour in both directions. The high row
    // becomes fill and the low row gets the directional slope.
    for (int y:{90,91}) {
        fixture->altm[at(90,y)]=fixture->altm[at(91,y)]=4;
        fixture->xter[at(93,y)]=1;
    }
    CHECK(load(300));
    CHECK(s.CommitTransport({T::Highway,90,90,94,90}).charge==300);
    CHECK(s.City().xbld[at(92,90)]==97 && s.City().xter[at(92,90)]==13);
    CHECK(s.City().xter[at(93,91)]==1 && s.City().altm==fixture->altm);
    CHECK(load(300));
    CHECK(s.CommitTransport({T::Highway,94,90,90,90}).charge==300);
    CHECK(s.City().xbld[at(92,90)]==97);
    CHECK(!PlanTransport(*fixture,s.State(),{T::Highway,92,90,92,94}));
    fixture->altm[at(92,90)]=8;
    CHECK(load(300));
    CHECK(!PlanTransport(*fixture,s.State(),{T::Highway,92,90,94,90}));

    // A deck on the next terrace must not create a T junction.
    for (int x:{110,111}) for (int y:{108,109}) fixture->altm[at(x,y)]=4;
    CHECK(load(400));
    CHECK(s.CommitTransport({T::Highway,110,108,110,108}).charge==100);
    CHECK(s.CommitTransport({T::Highway,108,110,112,110}).charge==300);
    CHECK(s.City().xbld[at(110,110)]==74);

    // A fully wet first block can carry both shore and open water.
    for (int y:{100,101}) for (int x=100;x<=105;++x) {
        fixture->xter[at(x,y)]=x==100?33:x==105?35:16;
        fixture->xbit[at(x,y)]=4;
    }
    CHECK(load(600));
    CHECK(s.CommitTransport({T::Highway,100,100,100,100}).charge==600);
    CHECK(s.City().xbld[at(105,101)]==74 && !s.City().xbld[at(106,100)]);
    CHECK(load(1100));
    auto span=PlanTransport(*fixture,s.State(),{T::Highway,96,100,106,100});
    CHECK(span && span->bridge && span->charge==800 && span->grades.size()==2);
    CHECK(s.CommitTransport({T::Highway,96,100,106,100,6}).charge==1100);
    CHECK(s.City().xbld[at(96,100)]==74 && s.City().xbld[at(98,100)]==99);
    CHECK(s.City().xbld[at(100,100)]==107 && s.City().xbld[at(102,100)]==106);
    CHECK(!PlanTransport(*fixture,s.State(),{T::Highway,102,100,106,100}));
    CHECK(!PlanTransport(*fixture,s.State(),{T::Highway,100,100,96,100}));

    for (auto tool:{T::Road,T::Rail,T::Highway}) {
        const int price=tool==T::Road?1000:1500;
        const int local=tool==T::Road?30:tool==T::Rail?75:200;
        TransportDrag edge{tool,2,60,0,60};
        CHECK(load(price+local));
        auto quote=PlanTransport(s.City(),s.State(),edge);
        CHECK(quote && quote->connectionTile==at(0,60) && quote->connectionPrice==price);
        CHECK(s.CommitTransport(edge).charge==local && !(*s.City().xtxt)[at(0,60)]);
        TransportDrag retry{tool,0,60,0,60,-1,true};
        CHECK(s.CommitTransport(retry).charge==price && s.State().treasury==0);
        CHECK(!PlanTransport(s.City(),s.State(),retry));
        edge.connect=true;
        CHECK(load(price+local-1));
        CHECK(s.CommitTransport(edge).status==EditStatus::InsufficientFunds);
        CHECK(!(*s.City().xtxt)[at(0,60)] && !s.City().xbld[at(0,60)]);
        CHECK(load(price+local));
        CHECK(s.CommitTransport(edge).charge==price+local && !s.State().treasury);
        CHECK((*s.City().xtxt)[at(0,60)]==250);
        CHECK(s.State().native004B2FF0==(tool!=T::Road));
        CHECK(s.State().utilities->markedTransportTiles==(tool==T::Road));
        CHECK(!PlanTransport(s.City(),s.State(),edge));
    }
    CHECK(load(2000));
    CHECK(!PlanTransport(*fixture,s.State(),{T::Road,0,60,0,63,-1,true}));
    CHECK(!PlanTransport(*fixture,s.State(),{T::Road,5,60,6,60,-1,true}));
    fixture->misc[471*4+3]=1;
    CHECK(load(1000) && !(s.State().availability.masks[7]&2));
    CHECK(s.CommitTransport({T::Subway,0,0,1,0}).status==EditStatus::Blocked);
    CHECK(s.CommitTransport({T::Link,0,0,0,0}).status==EditStatus::Blocked);
    CHECK(s.State().treasury==1000);
    return 0;
}
