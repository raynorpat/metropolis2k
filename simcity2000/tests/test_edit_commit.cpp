#include "sim/SimulationSession.h"
#include "sim/OriginalTables.h"
#include <cstdio>
#include <climits>

using namespace sc2k::sim;
#define CHECK(c) do { if (!(c)) { std::fprintf(stderr,"EditCommit %d: %s\n",__LINE__,#c); return 1; } } while(0)

int main()
{
    SimulationSession session;
    const auto plant = [&](int x,int y) { return session.CommitEdit({EditTool::Trees,x,y}); };
    CHECK(plant(0,0).status == EditStatus::NotLoaded);
    if (!OriginalGraphMinima()) return 77;
    auto city = std::make_unique<CityModel>();
    city->xtrf.emplace(); city->xplt.emplace(); city->xval.emplace(); city->xcrm.emplace();
    city->xplc.emplace(); city->xfir.emplace(); city->xpop.emplace(); city->xrog.emplace();
    city->xmic.emplace(); city->xthg.emplace();
    const auto word = [&](int index,unsigned value) {
        for (int b=3;b>=0;--b) { city->misc[4*index+b]=std::uint8_t(value); value >>= 8; }
    };
    word(0,0x122); word(3,1950); word(4,9600); word(5,6); word(1019,4);
    city->xbld[1]=5;
    city->xbld[2]=14;
    city->xbit[3]=4;
    city->xter[4]=0x2e;
    city->xter[5]=0x3e;
    city->xbld.back()=8;
    SimulationInputs inputs({7,11,9},StatisticsScratch::Storage{});
    std::string error;
    CHECK(session.Load(*city,inputs,error));
    session.SetSpeed(Speed::Pause);
    const auto* original=&session.City();
    CHECK(session.CommitEdit({EditTool::Trees,0,0,true}).status==EditStatus::Cancelled);
    for (auto x : {-1,128,INT_MAX,INT_MIN}) CHECK(plant(x,0).status==EditStatus::InvalidTile);
    CHECK(plant(0,128).status==EditStatus::InvalidTile);
    for (int y=1;y<=5;++y) CHECK(plant(0,y).status==EditStatus::Blocked);
    CHECK(&session.City()==original && session.State().treasury==6 && session.RandomStreams().crt==11);
    Random rng(inputs.random);
    const int tree=6+(rng.Crt()&1);
    const auto count=session.State().buildingTileCounts[tree];
    const auto a=plant(0,0);
    CHECK(a.status==EditStatus::Committed && a.charge==3 && session.State().treasury==3);
    CHECK(session.City().xbld[0]==tree && session.State().buildingTileCounts[tree]==count+1);
    CHECK(plant(0,2).status==EditStatus::Blocked);
    CHECK(plant(127,127).charge==3 && session.City().xbld.back()==9);
    CHECK(plant(0,6).status==EditStatus::InsufficientFunds && session.State().treasury==0);
    CHECK(session.City().xbld[0]==tree && session.City().xbld[6]==0 && session.RandomStreams().crt==rng.State().crt);
    CHECK(session.Calendar().steps==9600 && session.CurrentSpeed()==Speed::Pause && city->xbld[0]==0);
    session.SetSpeed(Speed::Cheetah);
    session.Heartbeat();
    CHECK(session.TryAdvance().completed && session.City().xbld[0]==tree && session.State().treasury==0);
    word(5,unsigned(-1));
    CHECK(session.Load(*city,inputs,error) && plant(0,0).status==EditStatus::InsufficientFunds);
    return 0;
}
