#include "sim/TransportEdits.h"
#include "sim/BuildingEdits.h"
#include "sim/MapLayers.h"
#include "sim/TerrainEdits.h"
#include "sim/UndergroundEdits.h"
#include <cstdlib>
#include <algorithm>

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

// 00434D9F. A ramp needs a road end perpendicular to the adjacent deck.
int Ramp(const CityModel& c,int i,int& direction)
{
    if (c.xter[i] || (c.xbit[i]&4) || c.xbld[i]==5 || c.xbld[i]>=14) return 0;
    int roads=0,decks=0;
    for (int d=0;d<4;++d) {
        auto n=TileIndex(i/128+dx[d],i%128+dy[d]);
        if (!n) continue;
        int b=c.xbld[*n];
        if (b>=73 && b<=80) decks|=1<<d;
        if (b>=29 && b<=43) roads|=1<<d;
    }
    constexpr int allowed[]={0,10,5,12,10,0,9,0,5,6,0,0,3,0,0,0};
    roads&=allowed[decks];
    if (!roads) return 0;
    direction=0;
    while (!(roads&(1<<direction))) ++direction;
    constexpr int ids[][2]={{94,95},{96,93},{93,96},{95,94}};
    return ids[direction][(decks&(direction&1?1:2))!=0];
}

constexpr int corners[]={0,128,129,1};
int NextSection(int root,int d)
{
    auto n=TileIndex(root/128+2*dx[d],root%128+2*dy[d]);
    return n ? int(*n) : -1;
}

bool Deck(int id) { return (id>=73 && id<=80) || (id>=97 && id<=107); }

// 004549AB and 00454A87. Bits follow the four corners clockwise.
// The high half of an axial grade is filled, the opposite half slopes.
struct Grade {
    int top=0,down=-1;
    int Edge(int direction) const { return top-int(direction==down); }
};
std::optional<Grade> HighwayGrade(const CityModel& c,int root,int direction,bool single)
{
    int low=31,top=0,slope=0,corner=0,fill=0,high=0;
    for (int k=0;k<4;++k) {
        const int i=root+corners[k],t=c.xter[i],h=c.altm[i]&31;
        if (t>13 || (c.xbit[i]&4)) return {};
        low=std::min(low,h);
        top=std::max(top,h+int(t!=0));
        if (t>=1 && t<=4) slope|=1<<k;
        if (t>=5 && t<=12) corner|=1<<k;
        if (t==13) fill|=1<<k;
    }
    if (top>31 || top-low>1) return {};
    if (top==low) return Grade{top};
    for (int k=0;k<4;++k) if ((c.altm[root+corners[k]]&31)>low) high|=1<<k;
    if ((high|fill)==15) return Grade{top};
    if (!(corner|slope)) return {};
    constexpr int edge[]={3,6,12,9};
    for (int d:{2,0,1,3}) {
        if (!single && ((d^direction)&1)) continue;
        const int bottom=edge[d],upper=edge[d^2];
        if ((high|fill)&bottom) continue;
        if (high && ((slope|corner)&bottom)!=bottom) continue;
        if ((slope|corner)&upper) continue;
        return Grade{top,d};
    }
    // Contoured sites with three sloped cells have two possible cuts.
    const int mask=slope|corner|fill;
    if (mask==7 || mask==11 || mask==13 || mask==14) {
        for (int d:{2,0,1,3}) {
            if (!single && ((d^direction)&1)) continue;
            if ((corner&edge[d]) && (mask&edge[d])==edge[d] && !(high&edge[d]))
                return Grade{top,d};
        }
    }
    return {};
}

void ShapeGrade(CityModel& c,int root,int down)
{
    constexpr int edge[]={3,6,12,9};
    for (int k=0;k<4;++k) {
        int i=root+corners[k];
        c.xter[i]=std::uint8_t(edge[down]&(1<<k) ? (down?down:4) : 13);
    }
}

int WaterMask(const CityModel& c,int root)
{
    int mask=0;
    for (int k=0;k<4;++k) {
        int t=c.xter[root+corners[k]];
        if (t>=64 || (t && t<16)) return -1;
        if (t) mask|=1<<k;
    }
    return mask;
}

bool ClearSection(const CityModel& c,int root)
{
    for (int offset:corners) {
        int i=root+offset;
        if ((c.xzon[i]&15)==7 || c.xbld[i]==5 || c.xbld[i]>=13 ||
            (c.xtxt && (*c.xtxt)[i]>=250)) return false;
    }
    return true;
}

void AppendSection(TransportRoute& r,int root)
{
    r.tiles.insert(r.tiles.end(),{root,root+1,root+128,root+129});
}

// 0044D293. Scan in whole sections and quote only the wet span.
bool HighwayBridge(const CityModel& c,int root,int d,int choice,TransportRoute& r)
{
    int end=root;
    while (end>=0 && WaterMask(c,end)>0) {
        if (!ClearSection(c,end)) return false;
        AppendSection(r,end);
        end=NextSection(end,d);
    }
    if (end<0 || !HighwayGrade(c,end,d,false) || !ClearSection(c,end)) return false;
    const int length=int(r.tiles.size()/4);
    const int start=NextSection(root,d^2);
    const auto approach=[&](int i) {
        if (i<0 || !ClearSection(c,i)) return false;
        auto grade=HighwayGrade(c,i,d,false);
        if (!grade) return false;
        const int delta=grade->top-(c.altm[root]&31);
        return (delta==0 && (grade->down<0 || grade->down==(i==start?d^2:d))) ||
               (delta==1 && grade->down<0);
    };
    r.reinforced=length>2 && approach(start) && approach(end);
    r.bridgeType=choice==-1?5:choice;
    if (r.bridgeType!=5 && !(r.bridgeType==6 && r.reinforced)) return false;
    r.direction=d;
    r.bridge=true;
    r.charge=length*(r.bridgeType==5?200:300);
    return true;
}

int Crossing(int b)
{
    switch (b) {
    case 14:return 80;
    case 15:return 79;
    case 29:return 76;
    case 30:return 75;
    case 44:return 78;
    case 45:return 77;
    default:return 0;
    }
}

bool Highway(const CityModel& c,int rotation,TransportDrag a,TransportRoute& r)
{
    int x=a.x&~1,y=a.y&~1;
    const int ex=a.endX&~1,ey=a.endY&~1;
    int root=x*128+y;
    const int water=WaterMask(c,root);
    const bool single=x==ex && y==ey;
    int d=Direction(ex-x,ey-y);
    if (water>0) {
        // 004D0488 distinguishes dry, shore and open water. A section
        // containing only shore and deep water still has a bank direction.
        int bank=15^water;
        if (!bank) for (int k=0;k<4;++k) {
            int t=c.xter[root+corners[k]];
            if (t>=32 && t!=48) bank|=1<<k;
        }
        constexpr int directions[]={0,6,12,4,9,0,8,12,3,2,0,6,1,3,9,0};
        int allowed=directions[bank];
        if (!allowed && bank==15) {
            for (int dir=0;dir<4;++dir) {
                int before=NextSection(root,dir^2),after=NextSection(root,dir);
                if (before>=0 && after>=0 && !WaterMask(c,before) && WaterMask(c,after)>0)
                    allowed|=1<<dir;
            }
        }
        for (int turn:{0,2,1,3}) {
            int dir=single?(rotation+turn)&3:d;
            if (allowed&(1<<dir)) {
                TransportRoute candidate;
                if (HighwayBridge(c,root,dir,a.bridgeType,candidate)) {
                    r=std::move(candidate);
                    return true;
                }
            }
            if (!single) break;
        }
        return false;
    }
    r.direction=d;
    int level=-1;
    for (;;) {
        root=x*128+y;
        // 00452E46 continues a land drag through the next wet section.
        if (WaterMask(c,root)>0) {
            TransportRoute span;
            if (HighwayBridge(c,root,d,a.bridgeType,span)) {
                r.tiles.insert(r.tiles.end(),span.tiles.begin(),span.tiles.end());
                r.charge+=span.charge;
                r.bridge=true;
                r.direction=d;
                r.bridgeType=span.bridgeType;
                r.reinforced=span.reinforced;
                return true;
            }
            break;
        }
        const bool existing=Deck(c.xbld[root]);
        const bool turn=(dx[d]?ex==x:ey==y) && (x!=ex || y!=ey);
        const auto grade=HighwayGrade(c,root,d,single);
        if (!grade || (level>=0 && grade->Edge(d^2)!=level) || (turn && grade->down>=0)) break;
        level=grade->Edge(d);
        bool valid=true;
        for (int off:corners) {
            int i=root+off,b=c.xbld[i];
            if ((c.xzon[i]&15)==7 ||
                (existing ? !Deck(b) : b==5 || (b>=13 && !(Crossing(b) && grade->down<0 &&
                    !turn && Straight(b,d,false))))) valid=false;
        }
        if (!valid) break;
        if (!existing) {
            AppendSection(r,root);
            r.grades.push_back(grade->down);
            r.charge+=100;
        }
        if (x==ex && y==ey) break;
        if (turn) d=Direction(ex-x,ey-y);
        x+=dx[d]*2;
        y+=dy[d]*2;
    }
    return !r.tiles.empty() && a.bridgeType==-1;
}

// 00453516 and 00453A3C. Resolve junctions only after the path exists.
bool WriteHighway(CityModel& c,SimulationState& state,const TransportRoute& r,std::string& error)
{
    if (r.tiles.empty() || r.tiles.size()%4) return false;
    const int axis=r.direction&1;
    const auto section=[&](int root,int id) {
        if (root<0 || (root&129)) return false;
        for (int k=0;k<4;++k) {
            const int i=root+corners[k],old=c.xbld[i];
            const int tile=id>=97 ? id : old>=75 && old<=80 ? old : Crossing(old)?Crossing(old):id;
            c.xzon[i]=std::uint8_t(id>=97 ? 0x10<<((state.controls.rotation+k)&3) : 0xf0);
            if (id>=97) c.xbit[i]=std::uint8_t((c.xbit[i]&~2)|(id>=106?axis<<1:0));
            if (tile!=old && !ReplaceBuildingTile(c,state,short(i/128),short(i%128),short(tile),error)) return false;
        }
        return true;
    };
    const auto firstWet=r.grades.size()*4;
    if (r.bridge ? firstWet>=r.tiles.size() : firstWet!=r.tiles.size()) return false;
    for (size_t k=0;k<r.tiles.size();k+=4) {
        const int root=r.tiles[k];
        if (root&129) return false;
        if (k<firstWet && Deck(c.xbld[root])) continue;
        int id=73+axis;
        if (k>=firstWet && r.bridgeType==6) id=107-int(((k-firstWet)/4)%2);
        else if (k<firstWet && r.grades[k/4]>=0) {
            int down=r.grades[k/4];
            ShapeGrade(c,root,down);
            id=97+((down+3)&3);
        }
        if (!section(root,id)) return false;
    }
    if (r.bridgeType==6) {
        for (int d:{r.direction^2,r.direction}) {
            int root=NextSection(d==r.direction?r.tiles[r.tiles.size()-4]:r.tiles[firstWet],d);
            if (root<0) return false;
            const auto approach=HighwayGrade(c,root,d,false);
            if (!approach) return false;
            bool raised=approach->top>(c.altm[r.tiles[firstWet]]&31);
            if (!raised) ShapeGrade(c,root,d);
            if (!section(root,raised?73+axis:97+((d+3)&3))) return false;
        }
    }
    const auto refresh=[&](int root) {
        if (root<0 || !Deck(c.xbld[root])) return true;
        for (int off:corners) {
            int i=root+off,b=c.xbld[i];
            if ((c.xter[i] && c.xter[i]!=13) || !(b==73 || b==74 || (b>=101 && b<=105))) return true;
        }
        int mask=0;
        for (int d=0;d<4;++d) {
            int n=NextSection(root,d);
            if (n<0 || !Deck(c.xbld[n])) continue;
            // Neighboring decks can touch on the map without sharing an edge
            // at the same elevation. Wet decks have their own bridge profile.
            if (WaterMask(c,n)<=0 && c.xbld[n]<106) {
                const auto neighbor=HighwayGrade(c,n,d,false);
                const auto here=HighwayGrade(c,root,d,false);
                if (!here || !neighbor || here->Edge(d)!=neighbor->Edge(d^2)) continue;
            }
            mask|=1<<d;
        }
        if (c.xtxt && (*c.xtxt)[root]==250) {
            if (root/128==0) mask|=8;
            if (root/128==126) mask|=2;
            if (root%128==0) mask|=1;
            if (root%128==126) mask|=4;
        }
        constexpr int shape[]={2,2,3,8,2,2,9,12,3,11,3,12,10,12,12,12};
        if (!mask) return true;
        return section(root,shape[mask]<4?71+shape[mask]:93+shape[mask]);
    };
    for (size_t k=0;k<r.tiles.size();k+=4) {
        if (!refresh(r.tiles[k])) return false;
        for (int d=0;d<4;++d) if (!refresh(NextSection(r.tiles[k],d))) return false;
    }
    return true;
}

bool Graded(int t) { return t<48 && (t&15)>=5 && (t&15)<=12; }
// The traversal compares the effective height of a filled corner (004CFA38).
bool Raised(int t) { return ((t&15)>=5 && (t&15)<=8) || (t&15)==13; }
bool Axial(int t) { return t<64 && (t&15)>=1 && (t&15)<=4; }
}

static std::optional<TransportRoute> LocalRoute(const CityModel& c,const SimulationState& state,TransportDrag a)
{
    const auto start=TileIndex(a.x,a.y);
    if (!start || !TileIndex(a.endX,a.endY) || (c.xzon[*start]&15)==7) return {};
    int group=7,option=0,unit=0;
    switch (a.tool) {
    case Tool::PowerLine: group=3; unit=2; break;
    case Tool::Pipe: group=4; unit=3; break;
    case Tool::Ramp: group=6; option=3; unit=25; break;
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
        if (!Highway(c,state.controls.rotation,a,route)) return {};
        return route;
    }
    if (a.tool==Tool::Ramp) {
        if (!Ramp(c,int(*start),route.direction)) return {};
        route.tiles.push_back(int(*start));
        route.charge=unit;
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

// 0043C920, 0043CC91 and 00452E46. A declined offer leaves the
// local route intact. Recompute eligibility on the release-time snapshot.
std::optional<TransportRoute> PlanTransport(const CityModel& c,const SimulationState& state,TransportDrag a)
{
    auto route=LocalRoute(c,state,a);
    // A player can return to an unconnected edge section after declining.
    // Do not buy or replace its four existing tiles a second time.
    if (!route && c.xtxt && a.tool==Tool::Highway && a.bridgeType==-1 &&
        (state.availability.masks[6]&2) && TileIndex(a.x,a.y) &&
        (a.x&~1)==(a.endX&~1) && (a.y&~1)==(a.endY&~1)) {
        int x=a.x&~1,y=a.y&~1,root=x*128+y;
        if ((x==0 || x==126 || y==0 || y==126) && !(*c.xtxt)[root]) {
            for (int offset:corners) {
                int i=root+offset;
                if (!Deck(c.xbld[i]) || (c.xbit[i]&4) || (c.xzon[i]&15)==7) return {};
            }
            route.emplace();
            AppendSection(*route,root);
            route->grades.push_back(-1);
        }
    }
    if (!route || route->bridge || !c.xtxt ||
        (a.tool!=Tool::Road && a.tool!=Tool::Rail && a.tool!=Tool::Highway))
        return a.connect ? std::nullopt : route;
    const bool highway=a.tool==Tool::Highway;
    const int stride=highway?4:1,limit=highway?126:127;
    const int last=int(route->tiles.size())-stride;
    const int i=route->tiles[last],x=i/128,y=i%128;
    const int step=last ? i-route->tiles[last-stride] : 0;
    const bool outward=(x==0 && step<=-128) || (x==limit && step>=128) ||
        (y==0 && (step==0 || step==(highway?-2:-1))) ||
        (y==limit && (step==0 || step==(highway?2:1))) ||
        (!step && (x==0 || x==limit));
    if (!outward || (*c.xtxt)[i] || (a.tool==Tool::Road && !state.utilities))
        return a.connect ? std::nullopt : route;
    if (!highway && !last && Replacement(a.tool,c.xbld[i])==c.xbld[i]) route->charge=0;
    route->connectionTile=i;
    route->connectionPrice=a.tool==Tool::Road?1000:1500;
    route->connect=a.connect;
    if (a.connect) route->charge+=route->connectionPrice;
    return route;
}

bool WriteTransport(CityModel& c,SimulationState& state,Tool tool,const TransportRoute& route)
{
    std::string error;
    const bool below=tool==Tool::Subway || tool==Tool::Pipe;
    if ((below || tool==Tool::Link) && !c.xund) return false;
    for (int i : route.tiles) if (i<0 || i>=128*128) return false;
    if (route.connectionPrice && !route.charge) return false;
    if (route.connect) {
        int i=route.connectionTile;
        if (!c.xtxt || i<0 || i>=128*128 || (*c.xtxt)[i]) return false;
        if (tool==Tool::Road) {
            if (!state.utilities) return false;
            ++state.utilities->markedTransportTiles;
        } else ++state.native004B2FF0;
        (*c.xtxt)[i]=250;
    }
    if (tool==Tool::Highway) return WriteHighway(c,state,route,error);
    const int length=int(route.tiles.size());
    for (int k=0;k<length;++k) {
        const int i=route.tiles[k];
        const auto x=short(i/128),y=short(i%128);
        const bool end=k==0 || k==length-1;
        int id=0;
        if (tool==Tool::Ramp) {
            int direction=0;
            id=Ramp(c,i,direction);
            if (!id) return false;
            c.xbit[i]=std::uint8_t((c.xbit[i]&~2)|((direction&1)?0:2));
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
