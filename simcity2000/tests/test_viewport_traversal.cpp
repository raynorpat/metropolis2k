#include "sim/ViewportTraversal.h"
#include <array>
#include <cstdio>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL viewport:%d: %s\n",__LINE__,#c);return 1;}}while(0)
using namespace sc2k::sim;
unsigned Fingerprint(const SurfaceTraversal& walk)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){for(unsigned i=0;i<n;++i)h=(h^((v>>(i*8))&255))*16777619u;};
    for(auto v:{walk.clip.left,walk.clip.top,walk.clip.right,walk.clip.bottom})add(static_cast<unsigned>(v),4);
    add(static_cast<unsigned>(walk.visits.size()),4);add(walk.diagonalYieldCalls,4);
    for(const auto& v:walk.visits){add(static_cast<unsigned>(v.screenX),2);add(static_cast<unsigned>(v.screenY),2);add(v.x,1);add(v.y,1);}return h;
}
int main()
{
    const std::array<MarkerSpriteEnvironment,9> origins={{{0,0,0},{0,320,-100},{0,-32768,32767},{0,32767,-32768},{0,0,0},{0,0,0},{0,32767,32767},{0,-32768,-32768},{0,0,0}}};
    const std::array<MarkerRectangle,9> clips={{{-10000,-10000,10000,10000},{0,0,640,480},{-100,10,100,20},{32767,0,32767,0},{0,0,0,0},{100,0,-100,0},{-100000,-100000,100000,100000},{-100000,-100000,100000,100000},{(-2147483647-1),(-2147483647-1),2147483647,2147483647}}};
    const unsigned expected[3][9]={{0x1C36B0C1u,0x5AFBC46Au,0x20C0D038u,0x79727235u,0x7E9AF1C5u,0x5AB92D25u,0xF3A333A7u,0xC9B205C9u,0x904EA64Eu},
        {0x1022BD7Eu,0x962A1ACCu,0x0BEE9E1Cu,0xC4DED0D6u,0xA3A1FF8Au,0x6445E7CAu,0x171564C2u,0xBACE6D56u,0x7B3FAEF1u},
        {0x6C0E2C4Du,0x19C7193Eu,0xBE3455B7u,0x8905067Bu,0x834253CCu,0x2B0EFC32u,0x3B87F9D1u,0xCFA2EFF9u,0xAB7423BAu}};
    SurfaceTraversal walk;std::string error;
    for(unsigned z=0;z<3;++z)for(unsigned p=0;p<9;++p){auto view=origins[p];view.zoom=z;
        CHECK(BuildSurfaceTraversal(view,clips[p],walk,error));CHECK(error.empty());CHECK(Fingerprint(walk)==expected[z][p]);}
    auto bad=origins[0];bad.zoom=3;const auto before=Fingerprint(walk);
    CHECK(!BuildSurfaceTraversal(bad,clips[0],walk,error));CHECK(!error.empty()&&Fingerprint(walk)==before);
    return 0;
}
