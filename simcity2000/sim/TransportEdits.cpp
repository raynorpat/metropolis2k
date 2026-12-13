#include "sim/TransportEdits.h"
#include "sim/BuildingEdits.h"
#include "sim/MapLayers.h"
#include "sim/TerrainEdits.h"
#include "sim/UndergroundEdits.h"
#include <cstdlib>

namespace sc2k::sim {
namespace {
using Tool=TransportTool;
constexpr int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
int Direction(int x,int y)
{
    return std::abs(x)>std::abs(y) ? (x>0?1:3) : (y<0?0:2);
}

bool Rail(int id)
{
    return (id>=44 && id<=62) || (id>=69 && id<=72) || (id>=108 && id<=111);
}
bool Subway(int id)
{
    return (id>0 && id<16) || id==31 || id==32 || id==34 || id==35;
}

// 00435130 searches for surface track first, then an opposite subway approach.
bool Link(const CityModel& c,int i,TransportRoute& route)
{
    const int depth=(c.altm[i]>>10)&31;
    if (!c.xund || c.xter[i] || c.xbld[i]>=13 || c.xbld[i]==5 ||
        depth==1 || depth==2 || (*c.xund)[i]>15) return false;
    for (bool below : {false,true}) for (int k=0;k<4;++k) {
        const int d=(k+1)%4;
        const auto j=TileIndex(i/128+dx[d],i%128+dy[d]);
        if (j && (below ? Subway((*c.xund)[*j]) : Rail(c.xbld[*j]))) {
            route.direction=(k+(below?2:0))%4;
            route.tiles.push_back(i);
            return true;
        }
    }
    return false;
}

// 0043E878. Tunnel depth is one plus the change in ground height.
bool Tunnel(const CityModel& c,int i,TransportRoute& route)
{
    const int slope=c.xter[i],base=c.altm[i]&31;
    if (!c.xund || slope<1 || slope>4 || (*c.xund)[i]) return false;
    const int d=(slope+2)%4;
    route.direction=d;
    for (;;) {
        const int h=(c.altm[i]&31)-base;
        if ((c.altm[i]&0x7c00) || h>30 || (h==1 && (*c.xund)[i])) return false;
        route.tiles.push_back(i);
        if (route.tiles.size()>1 && h<=0) {
            if (h || c.xter[i]!=1+(slope+1)%4 || (*c.xund)[i]) return false;
            route.charge=150*int(route.tiles.size());
            return true;
        }
        const auto next=TileIndex(i/128+dx[d],i%128+dy[d]);
        if (!next) return false;
        i=int(*next);
        if ((c.altm[i]&31)<=base && (c.xbld[i]>=14 || c.xbld[i]==5 || (c.xzon[i]&15)==7)) return false;
    }
}

// 0044CAB8. Use the standard road deck or the rail span. Both shores
// belong to the quoted span, which ends before the first dry tile.
bool Bridge(const CityModel& c,int i,int d,Tool tool,int choice,TransportRoute& route)
{
    constexpr int shore[]={0,2,4,8,1,6,12,9,3};
    const int shape=c.xter[i]&15;
    if (c.xter[i]<32 || c.xter[i]>=64 || shape>8 || !(shore[shape]&(1<<d))) return false;
    while (c.xter[i]>=16 && c.xter[i]<64) {
        if (c.xbld[i] || (c.xzon[i]&15)==7) return false;
        route.tiles.push_back(i);
        const auto next=TileIndex(i/128+dx[d],i%128+dy[d]);
        if (!next) return false;
        i=int(*next);
    }
    if (route.tiles.size()<2) return false;
    for (int end : {route.tiles.front(),route.tiles.back()})
        if (c.xter[end]<48 && (c.altm[end]&31)==31) return false;
    route.bridge=true;
    route.direction=d;
    const int length=int(route.tiles.size());
    const int standard=tool==Tool::PowerLine?0:tool==Tool::Rail?1:2;
    if (choice==-1) choice=standard;
    if (choice!=standard && !(standard==2 &&
        ((choice==3 && length>=5 && length<=11) || (choice==4 && length>=7)))) return false;
    constexpr int prices[]={10,75,25,50,75};
    route.bridgeType=choice;
    route.charge=length*prices[choice];
    return true;
}

// 0043D8D3, 0043DD26 and 0043E522. Existing links of the same family
// are valid starting picks. Crossings retain both networks in a single ID.
int Replacement(Tool tool,int id)
{
    if (tool==Tool::Pipe) {
        if (id>=16 && id<=32) return id;
        return id==0 ? 16 : id==1 ? 31 : id==2 ? 32 : -1;
    }
    if (tool==Tool::Subway) {
        if (Subway(id)) return id;
        return id==0 ? 1 : id==16 ? 32 : id==17 ? 31 : -1;
    }
    if (id==5 || id==13) return -1;
    // 0043D549 retains the crossed surface network and zoning.
    if (tool==Tool::PowerLine) {
        if (id<13) return 14;
        if ((id>=14 && id<=28) || id==67 || id==68 || id==71 || id==72 || id==79 || id==80) return id;
        if (id==29 || id==30) return id+38;
        if (id==44 || id==45) return id+27;
        if (id==73 || id==74) return id+6;
        return -1;
    }
    const bool road=tool==Tool::Road;
    if (id<13) return road?29:44;
    if (id==14 || id==15) return (road?68:72)-(id-14);
    if (id==73 || id==74) return id+(road?2:4);
    if (road) {
        if (id==44 || id==45) return 70-(id-44);
        if ((id>=29 && id<=43) || (id>=63 && id<=70) || id==75 || id==76) return id;
    } else {
        if (id==29 || id==30) return 69+(id-29);
        if (Rail(id) || id==77 || id==78) return id;
    }
    return -1;
}

bool Straight(int id,int d,bool below)
{
    const int v=id+(d&1);
    return below ? v==2 || v==17 : v==15 || v==30 || v==45 || v==74;
}

bool Graded(int t) { return t<48 && (t&15)>=5 && (t&15)<=12; }
// The traversal compares the effective height of a filled corner (004CFA38).
bool Raised(int t) { return ((t&15)>=5 && (t&15)<=8) || (t&15)==13; }
bool Axial(int t) { return t<64 && (t&15)>=1 && (t&15)<=4; }
}

std::optional<TransportRoute> PlanTransport(const CityModel& c,const SimulationState& state,TransportDrag a)
{
    const auto start=TileIndex(a.x,a.y);
    if (!start || !TileIndex(a.endX,a.endY) || (c.xzon[*start]&15)==7) return {};
    int group=7,option=0,unit=0;
    switch (a.tool) {
    case Tool::PowerLine: group=3; unit=2; break;
    case Tool::Pipe: group=4; unit=3; break;
    case Tool::Highway: group=6; option=1; unit=100; break;
    case Tool::Road: group=6; unit=10; break;
    case Tool::Rail: unit=25; break;
    case Tool::Subway: option=1; unit=100; break;
    case Tool::Tunnel: group=6; option=2; break;
    case Tool::Link: option=4; break;
    default: return {};
    }
    if (!(state.availability.masks[group]&(1<<option))) return {};
    TransportRoute route;
    if (a.tool==Tool::Highway) {
        // QueryOrigin and QueryBridgeSegment address highways on an even grid.
        // Keep the preview and charge in whole two-by-two sections.
        int x=a.x&~1,y=a.y&~1;
        const int rx=(a.endX&~1)-x,ry=(a.endY&~1)-y;
        const int d=Direction(rx,ry);
        route.direction=d;
        const int elevation=c.altm[*start]&31;
        const int distance=std::abs(d&1 ? rx : ry);
        for (int step=0;step<=distance;step+=2,x+=2*dx[d],y+=2*dy[d]) {
            const int root=x*128+y;
            bool clear=true;
            for (int j:{root,root+1,root+128,root+129}) {
                if (c.xter[j] || (c.xbit[j]&4) || (c.altm[j]&31)!=elevation ||
                    (c.xzon[j]&15)==7 || c.xbld[j]==5 || c.xbld[j]>=13) clear=false;
            }
            if (!clear) break;
            route.tiles.insert(route.tiles.end(),{root,root+1,root+128,root+129});
            route.charge+=unit;
        }
        if (route.tiles.empty()) return {};
        return route;
    }
    int i=int(*start);
    if (a.tool==Tool::Link) {
        if (!Link(c,i,route)) return {};
        return route;
    }
    if (a.tool==Tool::Tunnel) {
        if (c.xbld[i]>=14 || c.xbld[i]==5 || !Tunnel(c,i,route)) return {};
        return route;
    }
    const bool below=a.tool==Tool::Subway || a.tool==Tool::Pipe;
    if (below && !c.xund) return {};
    int d=Direction(a.endX-a.x,a.endY-a.y);
    if (!below && (c.xbit[i]&4) && c.xter[i]<64) {
        if (a.x==a.endX && a.y==a.endY) {
            for (int turn : {0,2,1,3}) {
                TransportRoute span;
                if (Bridge(c,i,(state.controls.rotation+turn)%4,a.tool,a.bridgeType,span)) return span;
            }
            return {};
        }
        if (!Bridge(c,i,d,a.tool,a.bridgeType,route)) return {};
        return route;
    }
    // 0043BEB4 follows the longer remaining axis, with Y winning ties.
    // A crossing or axial slope forces straight continuation.
    for (;;) {
        const int x=i/128,y=i%128;
        const int id=below ? (*c.xund)[i] : c.xbld[i];
        const int depth=(c.altm[i]>>10)&31;
        if ((c.xzon[i]&15)==7 || Replacement(a.tool,id)<0 ||
            (below ? depth==1 || depth==2 : (c.xbit[i]&4) && c.xter[i]<64)) break;
        if (!route.tiles.empty() && id>=(below?1:14) && !Straight(id,d,below)) break;
        route.tiles.push_back(i);
        route.charge+=unit+(Graded(c.xter[i]) ? 25 : 0);
        if (x==a.endX && y==a.endY) break;
        const int rx=a.endX-x,ry=a.endY-y;
        const bool forced=Straight(id,d,below) || Axial(c.xter[i]);
        const int preferred=forced ? d : Direction(rx,ry);
        int next=-1;
        for (int dir : {preferred,(preferred&1)?(ry<0?0:2):(rx<0?3:1)}) {
            if (forced && dir!=preferred) break;
            if (dx[dir]*rx+dy[dir]*ry<=0) continue;
            const int j=i+128*dx[dir]+dy[dir];
            if (Axial(c.xter[i]) && ((c.xter[i]^dir)&1)) continue;
            if (Axial(c.xter[j]) && ((c.xter[j]^dir)&1)) continue;
            if (!forced) {
                const int delta=(c.altm[j]&31)-(c.altm[i]&31)-int(Raised(c.xter[i]));
                if ((Raised(c.xter[j]) && (delta==0 || delta==-2)) ||
                    (!c.xter[j] && delta==-1)) continue;
            }
            if (a.tool==Tool::Rail && c.xter[j] && (dir!=d || (forced && ((c.altm[i]^c.altm[j])&31)))) continue;
            next=j;
            d=dir;
            break;
        }
        if (next<0) break;
        i=next;
    }
    if (route.tiles.empty()) return {};
    return route;
}

bool WriteTransport(CityModel& c,SimulationState& state,Tool tool,const TransportRoute& route)
{
    std::string error;
    const bool below=tool==Tool::Subway || tool==Tool::Pipe;
    if ((below || tool==Tool::Link) && !c.xund) return false;
    for (int i : route.tiles) if (i<0 || i>=128*128) return false;
    const int length=int(route.tiles.size());
    for (int k=0;k<length;++k) {
        const int i=route.tiles[k];
        const auto x=short(i/128),y=short(i%128);
        const bool end=k==0 || k==length-1;
        int id=0;
        if (tool==Tool::Highway) {
            id=73+(route.direction&1);
            c.xzon[i]=0xf0;
        } else if (tool==Tool::Tunnel) {
            const int h=(c.altm[i]&31)-(c.altm[route.tiles.front()]&31);
            c.altm[i]=std::uint16_t((c.altm[i]&1023)|((h+1)<<10));
            if (!end) continue;
            id=63+(c.xter[i]-1);
        } else if (tool==Tool::Link) {
            if (!ReplaceUndergroundTile(c,state,x,y,35,error)) return false;
            c.xbit[i]&=0xdf;
            c.xzon[i]|=0xf0;
            id=108+route.direction;
        } else if (route.bridge && !end) {
            c.xbit[i]=std::uint8_t((c.xbit[i]&0xfd)|((route.direction&1)<<1));
            const int offset=std::abs(k-length/2);
            if (tool==Tool::PowerLine) {
                id=92;
                c.xbit[i]|=0x80;
            } else if (route.bridgeType==3) {
                const int pier=(length+1)/4;
                const int edge=std::min(k,length-1-k);
                id=edge<pier?87:edge==pier?86:88;
            } else if (route.bridgeType==4) {
                const int spare=(length-2)%5+2;
                const int first=spare/2;
                const int step=(k-first)%5;
                id=k<first || k>=length-(spare+1)/2 ? 87 :
                    (route.direction==0 || route.direction==3 ? 81+step : 85-step);
            } else id=tool==Tool::Road ? 87 : offset==1 || offset==2 ? 91 : 90;
        } else {
            if (route.bridge) {
                if (c.xter[i]<48) ++c.altm[i];
                c.xter[i]=std::uint8_t(1+(route.direction+(k==0?1:3))%4);
                c.xbit[i]&=0xfb;
            } else if (Graded(c.xter[i])) {
                // 0043BD9C, table 004CFA68.
                const int t=c.xter[i]&15;
                if (t<=8) {
                    c.xter[i]=13;
                    c.xbit[i]&=0xfb;
                } else {
                    constexpr int slope[][2]={{2,1},{2,3},{4,3},{4,1}};
                    const int step=k+1<length ? route.tiles[k+1]-i : k ? i-route.tiles[k-1] : 1;
                    c.xter[i]=std::uint8_t(slope[t-9][std::abs(step)==128]+(c.xter[i]>=16?16:0));
                }
            }
            const int old=below ? (*c.xund)[i] : c.xbld[i];
            id=Replacement(tool,old);
            if (id<0) return false;
            if (id==old) continue;
            if (tool==Tool::PowerLine) c.xbit[i]|=0x80;
            else if (tool==Tool::Pipe) c.xbit[i]|=0x20;
            else if (!below) c.xzon[i]&=0xf0;
        }
        if (below) {
            if (!ReplaceUndergroundTile(c,state,x,y,short(id),error)) return false;
        } else if (!ReplaceBuildingTile(c,state,x,y,short(id),error)) return false;
    }
    // Resolve shapes against the complete accepted path. Leave unrelated
    // networks alone when refreshing adjacent tiles.
    const auto repair=[&](int x,int y,bool sub) {
        const auto i=TileIndex(x,y);
        if (!i) return true;
        const int b=sub ? (*c.xund)[*i] : c.xbld[*i];
        if (tool==Tool::PowerLine) {
            if (b<14 || b>28) return true;
        } else if (tool==Tool::Pipe) {
            if (b<16 || b>30) return true;
        } else if (sub ? b<1 || b>15 : b<29 || b>58) return true;
        return RepairNetwork(c,state,x,y,sub,error);
    };
    for (int i : route.tiles) {
        if (tool==Tool::Tunnel && i!=route.tiles.front() && i!=route.tiles.back()) continue;
        const int x=i/128,y=i%128;
        if (!repair(x,y,below)) return false;
        for (int d=0;d<4;++d) {
            if (!repair(x+dx[d],y+dy[d],below)) return false;
            if (tool==Tool::Link && !repair(x+dx[d],y+dy[d],true)) return false;
        }
    }
    return true;
}
}
