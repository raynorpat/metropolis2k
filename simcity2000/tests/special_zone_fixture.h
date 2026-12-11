#pragma once
#include "sim/SpecialZonePlacement.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/DirtyRedraw.h"
#include <memory>
using namespace sc2k::sim;
struct Fixture
{
    std::unique_ptr<CityModel> city=std::make_unique<CityModel>();std::unique_ptr<SimulationState> state=std::make_unique<SimulationState>();
    SpecialZoneInput input{17,29,0xe9,7};DirtyRedrawRuntime runtime;TileDirtyEnvironment environment;
    TileDirtyTables tiles;EntityDirtyTables entities;std::vector<MarkerSpriteMetrics> metrics=std::vector<MarkerSpriteMetrics>(1500);
    inline static constexpr int dxs[]={0,1,0,-1},dys[]={1,0,-1,0},singles[]={0xe1,0xe2,0xe3,0xe4,0xe5,0xe6,0xe7,0xe8,0xea},blocks[]={0xee,0xef,0xf0,0xf1,0xf2,0xf6},zones[]={7,8,9,0x107};
    void Tile(int x,int y,int b=0,int z=-1,int bits=-1){if(x>=0&&x<128&&y>=0&&y<128){const auto i=x*128+y;city->xbld[i]=static_cast<std::uint8_t>(b);city->xzon[i]=static_cast<std::uint8_t>(z<0?input.zone&15:z);if(bits>=0)city->xbit[i]=static_cast<std::uint8_t>(bits);}}
    void Region(){for(int x=12;x<37;++x)for(int y=24;y<47;++y)Tile(x,y);}
    void Water(int d,unsigned profile){for(int k=1;k<6;++k)Tile(input.x+dxs[d]*k,input.y+dys[d]*k,0,-1,4|(profile&2));city->altm[(input.x+dxs[d]*5)*128+input.y+dys[d]*5]=0x8000|5|(7<<5);}
    explicit Fixture(unsigned profile){state->controls.rotation=static_cast<std::uint16_t>(profile%4);state->buildingTileCounts[0xdd]=static_cast<std::int16_t>(profile%2);
        city->xund.emplace();city->xtxt.emplace();for(unsigned i=0;i<16384;++i){city->xbit[i]=static_cast<std::uint8_t>((i*19+profile*41)&0xbb);(*city->xund)[i]=static_cast<std::uint8_t>((i*13+profile)%36);(*city->xtxt)[i]=static_cast<std::uint8_t>((i*7+profile)%51);city->altm[i]=static_cast<std::uint16_t>(0x8000|((i+profile)&31)|(((i*3+profile)&31)<<5));}
        if(profile<256){input={static_cast<std::int16_t>(16+(profile&1)),static_cast<std::int16_t>(28+((profile>>1)&1)),0xdd,static_cast<std::uint16_t>(zones[profile/32%4])};state->controls.rotation=static_cast<std::uint16_t>((profile>>3)%4);Region();
            if(profile>=128){Tile(input.x+1,input.y,0xdd,-1,(profile>>4)&2);Tile(input.x,input.y+1,0xdd,-1,(profile>>4)&2);Tile(input.x+2,input.y,0xde,-1,(profile>>4)&2);Tile(input.x,input.y+2,0xde,-1,(profile>>4)&2);}
        }else if(profile<512){const unsigned j=profile-256;input={static_cast<std::int16_t>(16+(j/4&1)),static_cast<std::int16_t>(28+(j/8&1)),0xe0,static_cast<std::uint16_t>(zones[j/64])};state->controls.rotation=static_cast<std::uint16_t>(j/16%4);Region();Water(j%4,profile);
        }else if(profile<800){const unsigned j=profile-512;input.building=static_cast<std::int16_t>(singles[j/32]);input.zone=static_cast<std::uint16_t>(zones[j/8%4]);Region();const int old[]={0,4,5,12,13,0x1c,0xc6,0xe1};Tile(input.x,input.y,old[j%8],-1,j%8==1?4:-1);if(j%8==3)city->xter[input.x*128+input.y]=1;
        }else if(profile<992){const unsigned j=profile-800,v=j%32;input.building=static_cast<std::int16_t>(blocks[j/32]);input.zone=static_cast<std::uint16_t>(zones[v/8]);Region();const int x=input.x&~1,y=input.y&~1;
            switch(v%8){case 1:Tile(x,y,5);break;case 2:Tile(x,y,0x1d);break;case 3:Tile(x,y,0xc6);break;case 4:Tile(x+1,y,0xeb);break;case 5:Tile(x,y,0xeb);break;case 6:Tile(x+1,y+1,0xdd);break;case 7:Tile(x,y,0,(input.zone+1)&15);break;default:break;}
        }else if(profile<1120){const unsigned j=profile-992;input={18,30,0xf9,static_cast<std::uint16_t>(zones[j/32])};Region();if(j%4<2)Tile(17,30,0,0);else if(j%4==2)Tile(16,30,0,0);const int x=j%4<2||input.zone>15?18:j%4==2?17:16;if(j/4%4<2)Tile(x,29,0,0);else if(j/4%4==2)Tile(x,28,0,0);
        }else if(profile<1184){const unsigned j=profile-1120;Region();
            if(j<16){input={20,21,0xdd,8};state->controls.rotation=static_cast<std::uint16_t>(j%4);Region();for(int x=20;x<28;++x)Tile(x,21);if(j<8){Tile(20,21,0xc6);Tile(21,21,0xdd);}else Tile(21,21,0xc6);}
            else if(j<40){const unsigned v=j-16,d=v%4;input={16,28,0xe0,8};Region();Water(d,0);const auto last=(16+dxs[d]*5)*128+28+dys[d]*5;city->altm[last]=5|(7<<5);
                switch(v/4){case 0:city->altm[last]=5|(6<<5);break;case 1:Tile(16+dxs[d]*3,28+dys[d]*3,0x1d,-1,4);break;case 2:Tile(16+dxs[d]*4,28+dys[d]*4,0,-1,0);break;case 3:city->xter[16*128+28]=1;break;case 4:Tile(16,28,0xc6);break;default:Tile(16,29,0x1d,-1,4);break;}
            }else{const unsigned v=j-40;const int edges[]={0,1,126,127};input={static_cast<std::int16_t>(edges[v%4]),static_cast<std::int16_t>(edges[v/4%4]),static_cast<std::int16_t>(blocks[v/4%6]),7};const int x=input.x&~1,y=input.y&~1;for(int dx=0;dx<2;++dx)for(int dy=0;dy<2;++dy)Tile(x+dx,y+dy,dx==0&&dy==0?0xc6:0);}
        }else if(profile<1440){input.building=static_cast<std::int16_t>(profile-1184);city->xzon.fill(7);}
        else{const int ids[]={-32768,-1,256,32767},zone[]={7,8,0x107,0};input.building=static_cast<std::int16_t>(ids[(profile-1440)%4]);input.zone=static_cast<std::uint16_t>(zone[(profile-1440)/4%4]);}
        if(profile==1460){input={127,127,0xf9,7};for(const auto& p:std::array<std::array<int,2>,4>{{{126,127},{125,127},{125,126},{125,125}}})Tile(p[0],p[1]);Tile(125,125,0xef,0xa7);Tile(127,127,0xe1,0xb8);}
        if(profile==1461){input={1,29,0xf9,7};Tile(1,29);}
        if(input.zone!=7&&profile!=1088&&profile<1456)city->xbit[(input.x-1)*128+input.y]|=0x40;
        if(profile==536)city->xzon[input.x*128+input.y]=0xa6;
        if(profile==808){Tile(16,28,0xe1,0xa8,0xfb);Tile(17,28,13,0xb8);}
        if(profile==321||profile==520){(*city->xtxt)[input.x*128+input.y]=201;city->xthg.emplace();}
        if(profile==321){(*city->xthg)[0]=1;(*city->xthg)[3]=static_cast<std::uint8_t>(input.x);(*city->xthg)[4]=static_cast<std::uint8_t>(input.y);entities.upper[1]=40;entities.lower[1]=37;entities.halfWidth[1]=25;}
        for(unsigned i=0;i<256;++i){const unsigned raw=i==0?0x8000u:i==5?0x7fffu:i==6?0xffffu:(0x7ff0u+i*257)&65535u;state->buildingTileCounts[i]=static_cast<std::int16_t>(raw<32768?int(raw):int(raw)-65536);}
        state->buildingTileCounts[0xdd]=static_cast<std::int16_t>(profile<256?(profile>>2)&1:profile%2);for(unsigned i=0;i<16;++i)state->census.sectorCounts[i]=static_cast<std::uint16_t>(0xffffu+i);state->support.native004B301C=0xfffe;
        runtime.dirty=profile%2?MarkerRectangle{11,22,33,44}:MarkerRectangle{0,-1000,0,0};runtime.diagonalBounds={1000,1000,0,0};
        environment.view.zoom=static_cast<std::int16_t>(profile/4%3);environment.view.originX=static_cast<std::int16_t>(int(profile%3)*11-7);environment.view.originY=static_cast<std::int16_t>(int(profile%5)*13-9);environment.view.automaticInvalidate=profile%2;environment.view.clip={-100000,-100000,100000,100000};environment.labelsEnabled=profile%3;
        for(unsigned i=0;i<72;++i){tiles.surface[i]=static_cast<std::int16_t>((i*3+profile)%100);tiles.underground[i]=static_cast<std::int16_t>((i*5+profile)%100);}tiles.corners={0x80,0x10,0x20,0x40};
        for(unsigned i=0;i<1500;++i){metrics[i].height=static_cast<std::uint16_t>((i*13+profile)%127+1);metrics[i].width=static_cast<std::uint16_t>((i*7+profile)%97+1);}
    }
};
inline unsigned Snapshot(const Fixture& f,unsigned terminal,const TileDirtyEffects& effects){unsigned hash=2166136261u;const auto add=[&](unsigned v,unsigned n){for(unsigned i=0;i<n;++i)hash=(hash^((v>>(8*i))&255))*16777619u;};
    for(const auto* p:{&f.city->xbld,&f.city->xbit,&f.city->xzon,&*f.city->xund})for(auto v:*p)add(v,1);for(auto v:f.state->buildingTileCounts)add(static_cast<std::uint16_t>(v),2);for(auto v:f.state->census.sectorCounts)add(v,2);add(f.state->support.native004B301C,2);
    for(auto v:{f.runtime.dirty.left,f.runtime.dirty.top,f.runtime.dirty.right,f.runtime.dirty.bottom})add(v,4);for(auto v:f.runtime.diagonalBounds)add(v,2);add(effects.activeInvalidations,4);add(terminal,4);return hash;
}
