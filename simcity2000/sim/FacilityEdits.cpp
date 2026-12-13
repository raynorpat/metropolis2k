#include "sim/FacilityEdits.h"
#include "sim/BuildingEdits.h"
#include "sim/AnnualMicro.h"
#include "sim/OriginalTables.h"
#include "sim/TerrainEdits.h"
#include "sim/UndergroundEdits.h"
#include <algorithm>

namespace sc2k::sim {
namespace {
using Kind=FacilityKind;
// 0043391C maps group and choice to XBLD. Sizes and prices at 004C3AA0 / 004C3B78.
constexpr FacilitySpec options[]={
    {"Coal",0xcf,4,4000,3,2}, {"Hydroelectric",0xc6,1,400,3,3}, {"Oil",0xca,4,6600,3,4},
    {"Gas",0xc9,4,2000,3,5}, {"Nuclear",0xcb,4,15000,3,6}, {"Wind",0xc8,1,100,3,7},
    {"Solar",0xcc,4,1300,3,8}, {"Microwave",0xcd,4,28000,3,9}, {"Fusion",0xce,4,40000,3,10},
    {"Water Pump",0xdc,1,100,4,1}, {"Water Tower",0xeb,2,250,4,2},
    {"Water Treatment",0xf4,2,500,4,3}, {"Desalination",0xfa,3,1000,4,4},
    {"Mayor's House",0xf3,2,0,5,0}, {"City Hall",0xd0,3,0,5,1},
    {"Statue",0xdb,1,0,5,2}, {"Braun Llama Dome",0xff,4,0,5,3},
    {"Plymouth",0xfb,4,100000,5,5}, {"Forest",0xfc,4,120000,5,6},
    {"Darco",0xfd,4,150000,5,7}, {"Launch",0xfe,4,200000,5,8},
    {"Bus Depot",0xec,2,250,6,4}, {"Rail Depot",0xed,2,500,7,2},
    {"Sub Station",0xe9,1,250,7,3},
    {"School",0xd6,3,250,12,0}, {"College",0xd9,4,1000,12,1},
    {"Library",0xf5,2,500,12,2}, {"Museum",0xd4,3,1000,12,3},
    {"Police",0xd2,3,500,13,0}, {"Fire Station",0xd3,3,500,13,1},
    {"Hospital",0xd1,3,500,13,2}, {"Prison",0xd8,4,3000,13,3},
    {"Small Park",0x0d,1,20,14,0}, {"Big Park",0xd5,3,150,14,1},
    {"Zoo",0xda,4,3000,14,2}, {"Stadium",0xd7,4,5000,14,3}, {"Marina",0xf8,3,1000,14,4}
};
static_assert(std::size(options)==int(Kind::Marina)+1);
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

// 0043F82F / 00440501. One shared record per aggregate type.
// Other facilities take the first free slot. XMIC retains file byte order.
int Register(CityModel& c,const SimulationState& state,Random& random,int id,unsigned year,bool australian)
{
    if (!c.xmic || !c.xtxt || id<0xc6 || id==0xdc || id==0xeb) return 0;
    auto* data=c.xmic->data();
    int slot=10;
    switch (id) {
    case 0xec: slot=1; break;
    case 0xed: slot=2; break;
    case 0xe9: slot=3; break;
    case 0xc8: slot=4; break;
    case 0xc6: case 0xc7: slot=5; break;
    case 0xd5: slot=6; break;
    case 0xd4: slot=7; break;
    case 0xf5: slot=8; break;
    case 0xf8: slot=9; break;
    default:
        while (slot<150 && data[slot*8]) ++slot;
        if (slot==150) {
            if (id<0xfb) return 0;
            for (slot=10;slot<150 && data[slot*8]>=0xfb;++slot) {}
            if (slot==150) return 0;
            for (auto& marker : *c.xtxt) if (marker==slot+51) marker=0;
        }
    }
    auto* row=data+slot*8;
    row[0]=std::uint8_t(id);
    auto add=[&](int pos,unsigned value) {
        value+=row[pos]*256+row[pos+1];
        row[pos]=std::uint8_t(value>>8);
        row[pos+1]=std::uint8_t(value);
    };
    if (slot<10) {
        if (slot<=5) add(2,1);
        if (slot==4) add(4,4);
        if (slot==5) add(4,20);
        if (slot==6) add(4,9);
        return slot+51;
    }
    std::fill(row+1,row+8,0);
    constexpr int capacity[]={50,220,500,50,1600,2500,200};
    if (id>=0xc9 && id<=0xcf) add(2,capacity[id-0xc9]);
    switch (id) {
    case 0xd0: add(2,FacilityPopulationCap(state,200,900)); add(4,year); break;
    case 0xd1: case 0xd6: case 0xd9: row[1]=6; break;
    case 0xd2: add(2,FacilityPopulationCap(state,int(std::uint16_t(state.accounts[5].rate))*2,90)); break;
    case 0xd3: add(2,FacilityPopulationCap(state,state.accounts[6].rate>>1,70)); add(4,4); break;
    case 0xdb: add(2,year); break;
    case 0xf3: add(2,year); add(4,random.Crt()%30+10); add(6,random.Crt()%60); break;
    case 0xfb: case 0xfc: case 0xfd: case 0xfe: {
        constexpr int values[]={55,30,45,65};
        row[1]=5;
        add(2,values[id-0xfb]);
        add(6,year);
        break;
    }
    case 0xff: add(6,australian ? year : random.Crt()&63); break;
    }
    return slot+51;
}
}

std::optional<Kind> FacilityChoice(int group,int choice)
{
    for (int i=int(Kind::Pump);i<=int(Kind::Marina);++i)
        if (options[i].group==group && options[i].choice==choice) return Kind(i);
    return {};
}

const FacilitySpec* FacilityOption(const SimulationState& state,Kind kind)
{
    const int index=int(kind);
    if (index<0 || index>=int(std::size(options))) return nullptr;
    const auto& a=state.availability;
    const auto& spec=options[index];
    if (spec.group==3) {
        if (!(a.masks[3]&2) || !(a.additionalMask&(1<<index))) return nullptr;
    } else if (spec.group==5 && spec.choice>=5) {
        if (!(a.masks[5]&16) || spec.choice-5>=a.unlockedGroupCount) return nullptr;
    } else if (!(a.masks[spec.group]&(1u<<spec.choice))) return nullptr;
    return &options[index];
}

std::optional<std::vector<int>> FacilityFootprint(const CityModel& c,const SimulationState& state,FacilitySite site)
{
    const auto* spec=FacilityOption(state,site.kind);
    const auto picked=TileIndex(site.x,site.y);
    if (!spec || !picked) return {};
    if (site.kind==Kind::Hydro) {
        if ((c.xter[*picked]!=46 && c.xter[*picked]!=62) || c.xbld[*picked]) return {};
        return std::vector<int>{int(*picked)};
    }
    // 004342F7 offsets large footprints and keeps multi-tile sites off the border.
    const int n=spec->size,left=site.x-(n>2),top=site.y-(n>2);
    if (n>1 && (left<1 || top<1 || left+n>127 || top+n>127)) return {};
    int wet=0;
    std::vector<int> tiles;
    for (int x=left;x<left+n;++x) for (int y=top;y<top+n;++y) {
        const int i=x*128+y,b=c.xbld[i];
        if (b>28 || b==5 || b==13 || (c.xzon[i]&15)==7) return {};
        if (site.kind==Kind::SmallPark && b>12) return {};
        if (c.xbit[i]&4) {
            if (site.kind!=Kind::Marina) return {};
            ++wet;
        } else if (c.xter[i]) return {};
        tiles.push_back(i);
    }
    if (site.kind==Kind::Marina && (!wet || wet==9)) return {};
    return tiles;
}

FacilityPlacement PlaceFacility(CityModel& c,SimulationState& state,Random& random,FacilitySite site,unsigned year,bool australian)
{
    const auto* spec=FacilityOption(state,site.kind);
    const auto corners=OriginalCornerMarkers();
    const unsigned rotation=state.controls.rotation;
    const auto footprint=FacilityFootprint(c,state,site);
    if (!spec || !corners || rotation>=4 || !footprint) return FacilityPlacement::Blocked;
    const auto& tiles=*footprint;
    const int n=spec->size;
    const bool hydro=site.kind==Kind::Hydro;
    const int id=hydro ? HydroId(c,site.x,site.y,rotation) : spec->id;
    if (id==0xcf || id==0xca || id==0xcb || id==0xc9 || id==0xf4 || id==0xd8) {
        int homes=0;
        for (int x=site.x-8;x<site.x+8+n;++x) for (int y=site.y-8;y<site.y+8+n;++y) {
            const auto i=TileIndex(x,y);
            if (i && ((c.xzon[*i]&15)==1 || (c.xzon[*i]&15)==2)) ++homes;
        }
        if (random.Feedback(200)<homes) return FacilityPlacement::Opposed;
    }
    const auto marker=Register(c,state,random,id,year,australian);
    if (marker && (marker>=61 || !state.labels[marker][0])) {
        auto& label=state.labels[marker];
        label.fill(0);
        const std::string name=std::string(spec->name)+(site.kind<Kind::Pump ? " Power" : "");
        std::copy_n(name.begin(),std::min(name.size(),label.size()-1),label.begin());
    }
    std::string error;
    for (int i : tiles) {
        if (!ReplaceBuildingTile(c,state,short(i/128),short(i%128),short(id),error)) return FacilityPlacement::Blocked;
        if (hydro) c.xbit[i]|=0x80;
        else if (id==13 || id==0xd5) c.xbit[i]=(c.xbit[i]&31)|0x20;
        else c.xbit[i]|=0xe0;
        c.xzon[i]=n==1 ? 0xf0 : 0;
        if (marker) (*c.xtxt)[i]=std::uint8_t(marker);
    }
    if (n>1) {
        const int offsets[]={0,n*(n-1),n*n-1,n-1};
        for (int j=0;j<4;++j) c.xzon[tiles[offsets[j]]]=std::uint8_t((*corners)[rotation*4+j]);
    }
    int account=0;
    switch (site.kind) {
    case Kind::Police: account=5; break;
    case Kind::Fire: account=6; break;
    case Kind::Hospital: account=7; break;
    case Kind::School: account=8; break;
    case Kind::College: account=9; break;
    case Kind::Statue: c.xbit[tiles.front()]&=0x7f; break;
    case Kind::SubwayStation:
        if (!ReplaceUndergroundTile(c,state,short(site.x),short(site.y),35,error)) return FacilityPlacement::Blocked;
        c.xbit[tiles.front()]&=0xdf;
        for (int d=0;d<4;++d) {
            const int x=site.x+dx[d],y=site.y+dy[d];
            const auto i=TileIndex(x,y);
            if (i && (*c.xund)[*i]>0 && (*c.xund)[*i]<16 &&
                !RepairNetwork(c,state,x,y,true,error)) return FacilityPlacement::Blocked;
        }
        break;
    default: break;
    }
    if (account) {
        auto& amount=state.accounts[account].amount;
        amount=static_cast<std::int32_t>(std::uint32_t(amount)+1u);
    }
    if (site.kind==Kind::Pump) {
        if (!c.xund) return FacilityPlacement::Blocked;
        const int u=(*c.xund)[tiles.front()];
        if (u<=2 && !ReplaceUndergroundTile(c,state,short(site.x),short(site.y),
                short(u==0 ? 16 : 30+u),error)) return FacilityPlacement::Blocked;
        for (int d=-1;d<4;++d) {
            const int x=site.x+(d<0?0:dx[d]),y=site.y+(d<0?0:dy[d]);
            const auto i=TileIndex(x,y);
            if (i && (*c.xund)[*i]>=16 && (*c.xund)[*i]<=30 &&
                !RepairNetwork(c,state,x,y,true,error)) return FacilityPlacement::Blocked;
        }
    }
    return FacilityPlacement::Placed;
}
}
