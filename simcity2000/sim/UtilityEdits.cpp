#include "sim/UtilityEdits.h"
#include "sim/BuildingEdits.h"
#include "sim/OriginalTables.h"
#include "sim/TerrainEdits.h"
#include "sim/UndergroundEdits.h"
#include <algorithm>

namespace sc2k::sim {
namespace {
using Kind=UtilityKind;
// 0043391C group 3 options 2..10, then group 4 options 1..4.
// Size and price tables at 004C3AA0 and 004C3B78.
constexpr UtilitySpec options[]={
    {"Coal",0xcf,4,4000}, {"Hydroelectric",0xc6,1,400}, {"Oil",0xca,4,6600},
    {"Gas",0xc9,4,2000}, {"Nuclear",0xcb,4,15000}, {"Wind",0xc8,1,100},
    {"Solar",0xcc,4,1300}, {"Microwave",0xcd,4,28000}, {"Fusion",0xce,4,40000},
    {"Water Pump",0xdc,1,100}, {"Water Tower",0xeb,2,250},
    {"Water Treatment",0xf4,2,500}, {"Desalination",0xfa,3,1000}
};
constexpr int dx[]={0,1,0,-1},dy[]={-1,0,1,0};

int HydroId(const CityModel& c,int x,int y,unsigned rotation)
{
    // 00434A10 chooses one of two waterfall orientations.
    constexpr int orientation[]={1,1,0,1,1,0,1,0,0,1,1,1,1,0,1,1};
    int mask=0;
    for (int d=0;d<4;++d) {
        if ((d==1 && !x) || (d==3 && x==127)) continue;
        const auto j=TileIndex(x+dx[d],y+dy[d]);
        if (j && (c.altm[*j]&31)>(c.altm[x*128+y]&31)) mask|=1<<d;
    }
    return 0xc6+(orientation[mask]^(rotation&1));
}

// 0043F82F / 00440501. Hydro and wind share records by plant type.
// Ordinary plants use the first empty record. XMIC retains file byte order.
int Register(CityModel& c,int id)
{
    if (!c.xmic || !c.xtxt || id==0xdc || id==0xeb) return 0;
    auto* data=c.xmic->data();
    const bool shared=id<=0xc8;
    int slot=shared ? (id==0xc8 ? 4 : 5) : 10;
    if (!shared) {
        while (slot<150 && data[slot*8]) ++slot;
        if (slot==150) return 0;
    }
    auto* row=data+slot*8;
    row[0]=std::uint8_t(id);
    auto add=[&](int pos,int value) {
        value+=row[pos]*256+row[pos+1];
        row[pos]=std::uint8_t(value>>8);
        row[pos+1]=std::uint8_t(value);
    };
    if (shared) {
        add(2,1);
        add(4,id==0xc8 ? 4 : 20);
    } else {
        std::fill(row+1,row+8,0);
        constexpr int capacity[]={50,220,500,50,1600,2500,200};
        if (id>=0xc9 && id<=0xcf) add(2,capacity[id-0xc9]);
    }
    return slot+51;
}
}

const UtilitySpec* UtilityOption(const SimulationState& state,Kind kind)
{
    const int index=int(kind);
    if (index<0 || index>=int(std::size(options))) return nullptr;
    const auto& a=state.availability;
    if (kind<Kind::Pump) {
        if (!(a.masks[3]&2) || !(a.additionalMask&(1<<index))) return nullptr;
    } else if (!(a.masks[4]&(2<<(index-int(Kind::Pump))))) return nullptr;
    return &options[index];
}

std::optional<std::vector<int>> UtilityFootprint(const CityModel& c,const SimulationState& state,UtilitySite site)
{
    const auto* spec=UtilityOption(state,site.kind);
    const auto picked=TileIndex(site.x,site.y);
    if (!spec || !picked) return {};
    if (site.kind==Kind::Hydro) {
        if ((c.xter[*picked]!=46 && c.xter[*picked]!=62) || c.xbld[*picked]) return {};
        return std::vector<int>{int(*picked)};
    }
    // 004342F7 offsets large footprints and keeps multi-tile sites off the border.
    const int n=spec->size,left=site.x-(n>2),top=site.y-(n>2);
    if (n>1 && (left<1 || top<1 || left+n>127 || top+n>127)) return {};
    std::vector<int> tiles;
    for (int x=left;x<left+n;++x) for (int y=top;y<top+n;++y) {
        const int i=x*128+y,b=c.xbld[i];
        if (b>28 || b==5 || b==13 || (c.xzon[i]&15)==7 || c.xter[i] || (c.xbit[i]&4)) return {};
        tiles.push_back(i);
    }
    return tiles;
}

UtilityPlacement PlaceUtility(CityModel& c,SimulationState& state,Random& random,UtilitySite site)
{
    const auto* spec=UtilityOption(state,site.kind);
    const auto corners=OriginalCornerMarkers();
    const unsigned rotation=state.controls.rotation;
    const auto footprint=UtilityFootprint(c,state,site);
    if (!spec || !corners || rotation>=4 || !footprint) return UtilityPlacement::Blocked;
    const auto& tiles=*footprint;
    const int n=spec->size;
    const bool hydro=site.kind==Kind::Hydro;
    const int id=hydro ? HydroId(c,site.x,site.y,rotation) : spec->id;
    if (id==0xcf || id==0xca || id==0xcb || id==0xc9 || id==0xf4) {
        int homes=0;
        for (int x=site.x-8;x<site.x+8+n;++x) for (int y=site.y-8;y<site.y+8+n;++y) {
            const auto i=TileIndex(x,y);
            if (i && ((c.xzon[*i]&15)==1 || (c.xzon[*i]&15)==2)) ++homes;
        }
        if (random.Feedback(200)<homes) return UtilityPlacement::Opposed;
    }
    const auto marker=Register(c,id);
    if (marker && (marker>=61 || !state.labels[marker][0])) {
        auto& label=state.labels[marker];
        label.fill(0);
        const std::string name=std::string(spec->name)+(site.kind<Kind::Pump ? " Power" : "");
        std::copy_n(name.begin(),std::min(name.size(),label.size()-1),label.begin());
    }
    std::string error;
    for (int i : tiles) {
        if (!ReplaceBuildingTile(c,state,short(i/128),short(i%128),short(id),error)) return UtilityPlacement::Blocked;
        c.xbit[i]|=hydro ? 0x80 : 0xe0;
        c.xzon[i]=n==1 ? 0xf0 : 0;
        if (marker) (*c.xtxt)[i]=std::uint8_t(marker);
    }
    if (n>1) {
        const int offsets[]={0,n*(n-1),n*n-1,n-1};
        for (int j=0;j<4;++j) c.xzon[tiles[offsets[j]]]=std::uint8_t((*corners)[rotation*4+j]);
    }
    if (site.kind==Kind::Pump) {
        if (!c.xund) return UtilityPlacement::Blocked;
        const int u=(*c.xund)[tiles.front()];
        if (u<=2 && !ReplaceUndergroundTile(c,state,short(site.x),short(site.y),
                short(u==0 ? 16 : 30+u),error)) return UtilityPlacement::Blocked;
        for (int d=-1;d<4;++d) {
            const int x=site.x+(d<0?0:dx[d]),y=site.y+(d<0?0:dy[d]);
            const auto i=TileIndex(x,y);
            if (i && (*c.xund)[*i]>=16 && (*c.xund)[*i]<=30 &&
                !RepairNetwork(c,state,x,y,true,error)) return UtilityPlacement::Blocked;
        }
    }
    return UtilityPlacement::Placed;
}
}
