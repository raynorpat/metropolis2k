#include "sim/NewCity.h"
#include "sim/SimulationState.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
using namespace sc2k::sim;
#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr,"NewCity %d: %s\n",__LINE__,#expr); return 1; } } while (0)

int main()
{
    CHECK(!GenerateMap({48},1));
    for (unsigned seed=1;seed<=12;++seed) {
        const Landscape p{seed%2?47:18,seed%2?47:24,22,true,true};
        auto a=GenerateMap(p,seed),b=GenerateMap(p,seed);
        CHECK(a && b && a->altm==b->altm && a->xbld==b->xbld && a->xter==b->xter);
        int salt=0,wet=0,trees=0;
        for (int i=0;i<16384;++i) {
            int h=a->altm[i]&31;
            CHECK(a->xter[i]<=69);
            CHECK(bool(a->xbit[i]&4)==(a->xter[i]>=16));
            if (i>=128) CHECK(std::abs(h-(a->altm[i-128]&31))<=1);
            if (i%128) CHECK(std::abs(h-(a->altm[i-1]&31))<=1);
            if (a->xbit[i]&4) { ++wet; CHECK(!a->xbld[i]); }
            if (a->xbit[i]&1) ++salt;
            if (a->xbld[i]) ++trees;
        }
        CHECK(salt && wet>salt && trees);
    }
    auto initial=GenerateMap({},42);
    CHECK(initial && initial->misc[912*4+3]==4 && initial->misc[913*4+3]==0 && initial->misc[914*4+3]==1);
    CHECK(std::any_of(initial->xbit.begin(),initial->xbit.end(),[](int v){return v&4;}));
    auto a=GenerateMap({0,0,0,false,false},7);
    CHECK(a && std::all_of(a->xbit.begin(),a->xbit.end(),[](int v){return !v;}));
    CHECK(std::all_of(a->xbld.begin(),a->xbld.end(),[](int v){return !v;}));
    auto paint=[&](MapBrush brush,int x,int y,int h=0){return PaintMap(*a,brush,x,y,h,13);};
    CHECK(!paint(MapBrush::Raise,-1,0));
    CHECK(!paint(MapBrush::SeaDown,0,0));
    CHECK(paint(MapBrush::SeaUp,0,0) && paint(MapBrush::SeaDown,0,0));
    int old=a->altm[0];
    CHECK(paint(MapBrush::Raise,0,0) && a->altm[0]==old+1);
    CHECK(paint(MapBrush::Lower,0,0) && a->altm[0]==old);
    CHECK(paint(MapBrush::Stretch,0,0,18) && a->altm[0]==18);
    CHECK(paint(MapBrush::Level,0,1,18) && a->altm[1]==18);
    CHECK(paint(MapBrush::Tree,127,127) && a->xbld.back()==6);
    CHECK(paint(MapBrush::Forest,127,127) && a->xbld.back()==7);
    CHECK(paint(MapBrush::Water,127,127) && !a->xbld.back() && (a->xbit.back()&4));
    CHECK(paint(MapBrush::Stream,0,0) && (a->xbit[0]&4));
    const auto terrain=a->altm;
    for (int year:{1900,1950,2000,2050}) for (int difficulty:{1,2,3}) {
        ConfigureCity(*a,"Hillside",year,difficulty,3);
        SimulationState state;
        std::string error;
        CHECK(state.Load(*a,error));
        CHECK(state.treasury==(difficulty==1?20000:10000));
        CHECK(state.bondCount==(difficulty==3) && state.bondInterestRateSum==(difficulty==3?3:0));
        if (difficulty==3) CHECK(state.accounts[4].amount==1 && state.accounts[4].rate==30000);
        CHECK(state.controls.difficulty==difficulty && state.controls.mode==1);
        CHECK(state.regionalDemand.controlB==difficulty-1);
        CHECK(state.accounts[3].rate==1 && state.accounts[4].rate==(difficulty==3?30000:0));
        for (auto& n:state.regionalDemand.neighbours) CHECK(n.kind && n.quantityA>=100);
        CHECK(a->name=="Hillside" && a->altm==terrain);
        CHECK(!paint(MapBrush::Raise,1,1));
    }
}
