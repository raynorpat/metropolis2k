#include "audio/SoundEffects.h"
#include <cstdio>
#include <cstring>

namespace {
int starts=0, stops=0;
bool looping=false, available=true;
bool Record(const char* sample,bool loop)
{
    if (!sample) { ++stops; return true; }
    ++starts;
    looping=loop;
    return available && std::memcmp(sample,"RIFF",4)==0;
}
}

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"Sound line %d: %s\n",__LINE__,#x); return 1; } } while(false)

int main(int argc,char** argv)
{
    sc2k::audio::SoundEffects fx(Record);
    CHECK(!fx.Play(500,0) && !fx.Play(499,0) && !fx.Play(530,0) && starts==0);
    if (argc<2) return 0;
    fx.Load(argv[1]);
    CHECK(fx.Play(500,0) && !fx.Play(500,10) && starts==1 && !looping);
    CHECK(fx.Play(501,12) && fx.Play(505,13) && fx.Play(514,14));
    CHECK(fx.Play(508,15) && looping && !fx.Play(508,2000));
    CHECK(fx.Play(504,2001) && !looping);
    fx.Pump(3000);
    CHECK(fx.Active()==504);
    fx.Pump(3200);
    CHECK(fx.Active()==508 && looping);
    fx.EndTerrain();
    CHECK(!fx.Active() && stops==1);
    CHECK(fx.Play(508,4000) && fx.Play(504,4001));
    fx.EndTerrain();
    CHECK(fx.Active()==504);
    fx.Pump(6000);
    CHECK(!fx.Active());
    available=false;
    CHECK(!fx.Play(501,6001) && !fx.Active());
    available=true;
    CHECK(fx.Play(508,6010));
    fx.Load(std::filesystem::path(argv[1])/"missing");
    CHECK(stops==2 && !fx.Play(508,6020));
    return 0;
}
