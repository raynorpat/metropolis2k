#include "sim/SimulationSession.h"
#include "sim/OriginalTables.h"
#include <cstdio>
using namespace sc2k::sim;
#define CHECK(c) do { if (!(c)) { std::fprintf(stderr,"Clearance %d: %s [%s]\n",__LINE__,#c,error.c_str()); return 1; } } while(0)

int main()
{
    if (!OriginalGraphMinima()) return 77;
    SimulationSession s;
    auto city=std::make_unique<CityModel>();
    std::string error;
    const auto word=[&](int index,unsigned value) {
        for (int b=3;b>=0;--b) { city->misc[4*index+b]=std::uint8_t(value); value >>= 8; }
    };
    word(0,0x122); word(3,1950); word(4,9600); word(1019,4);
    city->xtrf.emplace(); city->xplt.emplace(); city->xval.emplace(); city->xcrm.emplace();
    city->xplc.emplace(); city->xfir.emplace(); city->xpop.emplace(); city->xrog.emplace();
    city->xmic.emplace(); city->xthg.emplace(); city->xtxt.emplace(); city->xund.emplace();
    SimulationInputs inputs({7,11,9},StatisticsScratch::Storage{});
    inputs.phase23.emplace();
    inputs.phase23->metrics.resize(1500,{8,8});
    auto load=[&](int funds){word(5,funds);return s.Load(*city,inputs,error);};
    using T=EditTool;
    auto edit=[&](T tool,int x,int y,int level=0){
        EditRequest r{tool,x,y};
        r.level=level;
        return s.CommitEdit(r);
    };
    city->altm.fill(4);
    city->xbld[0]=3; city->xbld[1]=5; city->xbld[2]=1; city->xbld[3]=2;
    city->xzon[2]=7; (*city->xtxt)[3]=255;
    CHECK(load(1));
    for (int y : {1,2,3,4}) CHECK(edit(T::Clear,0,y).status==EditStatus::Blocked);
    CHECK(edit(T::Clear,0,0).charge==1 && s.City().xbld[0]==0 && !s.State().treasury);
    CHECK(edit(T::Raise,127,127).status==EditStatus::InsufficientFunds);
    CHECK(load(175));
    CHECK(edit(T::Raise,127,127).charge==25 && (s.City().altm.back()&31)==5);
    CHECK(edit(T::Level,127,127,4).charge==25 && (s.City().altm.back()&31)==4);
    CHECK(edit(T::Level,127,127,4).status==EditStatus::Unchanged);
    CHECK(edit(T::Lower,127,127).charge==25 && (s.City().altm.back()&31)==3);
    CHECK(edit(T::Raise,1,2).status==EditStatus::Blocked);
    CHECK(edit(T::Water,50,50).charge==100 && !s.State().treasury);
    const int i=50*128+50;
    CHECK(s.City().xter[i]==61 && (s.City().xbit[i]&4) && (s.City().altm[i]>>5&31)==4);
    CHECK(load(201));
    CHECK(edit(T::Water,50,50).charge==100 && edit(T::Water,51,50).charge==100);
    CHECK(s.City().xter[i]==66 && s.City().xter[i+128]==68);
    CHECK(edit(T::Clear,51,50).charge==1 && s.City().xter[i]==61 && !(s.City().xbit[i+128]&4));
    city->xbld[i]=0x41; city->xbld[i+256]=0x3f;
    city->altm[i+128]|=0x400;
    CHECK(load(1));
    CHECK(edit(T::Clear,50,50).charge==1 && !s.City().xbld[i] && !s.City().xbld[i+256]);
    CHECK((s.City().altm[i+128]&0x7c00)==0);
    city->xbld[i]=city->xbld[i+128]=city->xbld[i+256]=0x51;
    city->xbit[i]=city->xbit[i+128]=city->xbit[i+256]=2;
    CHECK(load(1));
    CHECK(edit(T::Clear,51,50).charge==1);
    for (int j : {i,i+128,i+256}) CHECK(s.City().xbld[j]<5);
    city->xbld.back()=0x70;
    CHECK(load(1));
    CHECK(edit(T::Clear,127,127).charge==1 && s.City().xbld.back()<5);
    city->xbld.fill(0);
    city->xbit.fill(0);
    city->altm.fill(1);
    city->altm[i+128]=4;
    CHECK(load(25));
    CHECK(edit(T::Raise,50,50).charge==25);
    CHECK((s.City().altm[i]&31)==2 && (s.City().altm[i+128]&31)==3);
    city->altm.fill(4);
    city->xbld[i]=3; city->xter[i]=61;
    CHECK(load(100));
    CHECK(edit(T::Water,50,50).charge==100 && s.City().xbld[i]==3 && !(s.City().xbit[i]&4));
    city->xter[i]=0;
    city->xbld[i+128]=43;
    (*city->xund)[i]=1;
    (*city->xund)[i+128]=15;
    CHECK(load(2));
    CHECK(edit(T::Clear,50,50).charge==1 && s.City().xbld[i+128]==29);
    EditRequest pipe{T::Clear,50,50};
    pipe.underground=true;
    CHECK(s.CommitEdit(pipe).charge==1 && !(*s.City().xund)[i] && (*s.City().xund)[i+128]==1);
    city->xbld.fill(0);
    city->altm[i]=5;
    CHECK(load(25));
    CHECK(edit(T::Raise,50,50).charge==25 && (s.City().altm[i-128]&31)==5);
    CHECK((s.City().altm[i]&31)==5 && !s.State().treasury);
    city->altm[i]=4;
    CHECK(load(25));
    CHECK(edit(T::Lower,50,50).charge==25 && !s.State().treasury);
    CHECK((s.City().altm[i-1]&31)==3 && (s.City().altm[i+128]&31)==3);
    city->xbld[i]=0x41; // No matching exit before the map edge.
    CHECK(load(1));
    const auto* original=&s.City();
    const auto seed=s.RandomStreams().crt;
    CHECK(edit(T::Clear,50,50).status==EditStatus::Blocked && &s.City()==original);
    CHECK(s.State().treasury==1 && s.RandomStreams().crt==seed && s.City().xbld[i]==0x41);
    city->xbld[i]=0;
    city->xbld[3]=1;
    CHECK(load(1));
    EditRequest marked{T::Clear,0,3};
    marked.overrideProtection=true;
    CHECK(s.CommitEdit(marked).charge==1 && !s.City().xbld[3]);
    (*city->xund)[i]=16;
    (*city->xund)[i+128]=17;
    CHECK(load(1));
    CHECK(s.CommitEdit(pipe).charge==1 && (*s.City().xund)[i+128]==30);
    city->xbld[i]=6;
    city->xbld[i+128]=43;
    inputs.random.crt=19; // First CRT draw is 100.
    CHECK(load(1));
    CHECK(edit(T::Clear,50,50).charge==1 && s.City().xbld[i]==6);
    CHECK(s.City().xbld[i+128]==43 && (*s.City().xund)[i+128]==17 && s.State().treasury==0);
    city->xbld.fill(0);
    city->altm.fill(5);
    city->altm[i-128]=0;
    CHECK(load(50));
    CHECK(edit(T::Raise,50,50).charge==50 && (s.City().altm[i]&31)==6);
    CHECK(load(3));
    pipe.tool=T::Trees;
    CHECK(s.CommitEdit(pipe).status==EditStatus::Blocked);
    city->xbld[i]=1; city->xbld[i+128]=43;
    city->xter[i+128]=9;
    CHECK(load(1) && edit(T::Clear,50,50).charge==1 && s.City().xbld[i+128]==30);
    city->xter[i+128]=10;
    CHECK(load(1) && edit(T::Clear,50,50).status==EditStatus::Blocked);
    CHECK(s.City().xbld[i]==1 && s.State().treasury==1);
    return 0;
}
