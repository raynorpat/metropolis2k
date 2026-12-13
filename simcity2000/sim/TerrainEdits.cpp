#include "sim/TerrainEdits.h"
#include "sim/BuildingCatalog.h"
#include "sim/BuildingEdits.h"
#include "sim/UndergroundEdits.h"
#include "sim/RemovalCalls.h"
#include <type_traits>
#include "sim/OriginalTables.h"
#include <algorithm>
#include <bitset>
#include <deque>

namespace sc2k::sim {
namespace {
// 004CF6E0, 004CF6F8 and 004CF720, clockwise from north.
constexpr int dx[]={0,1,1,1,0,-1,-1,-1};
constexpr int dy[]={-1,-1,0,1,1,1,0,-1};
constexpr int corners[]={3,2,6,4,12,8,9,1};
constexpr int gradeCost=25;

struct TerrainEdit {
    CityModel& city;
    SimulationState& state;
    Random& random;
    DirtyRedrawRuntime& redraw;
    const NeighbourNameRecords& names;
    const std::vector<MarkerSpriteMetrics>& metrics;
    const TerrainReconstructionTables& terrain;
    std::string error;
    int removalSound=0;

    int Ground(int i) const { return city.altm[i]&31; }
    void SetGround(int i,int h) { city.altm[i]=std::uint16_t((city.altm[i]&0xffe0)|h); }
    bool Wet(int x,int y) const {
        const auto i=TileIndex(x,y);
        return i && (city.xbit[*i]&4);
    }
    bool Remove(short x,short y);
    bool Rebuild(short x,short y);
    bool Around(int x,int y);
    bool WaterShape(int x,int y);

    bool Smooth(int root);
    void Shores(int x,int y);
    bool Water(short x,short y);
    bool Clear(short x,short y,bool underground);
    bool Raise(int x,int y);
    bool Lower(int x,int y);
};

// Use the same logical receiver as the numeric simulation. Consume the
// animation stages synchronously, without pumping or displaying a candidate.
bool TerrainEdit::Remove(short x,short y)
{
    const auto tiles=OriginalTileDirtyTables();
    const auto entities=OriginalEntityDirtyTables();
    const auto sprites=OriginalEntitySpriteTables();
    if (!tiles || !entities || !sprites) return false;
    RemovalResources resources{*tiles,*entities,names,*sprites,metrics,terrain};
    RemovalEnvironment env{};
    env.activeViewToken=1;
    env.tile.view.editorFullRedraw=true;
    RemovalReceiver receiver{1,false};
    BuildingCatalog catalog;
    RemovalCalls calls;
    if (!calls.StartRoot(city,state,random,redraw,{x,y,0,true,false},receiver,env,catalog,*entities,error))
        return false;
    while (calls.Active()) {
        switch (calls.Active()->Stage()) {
        case RemovalStage::Ready: {
            RemovalStepEffects effects;
            if (!calls.Advance(env,resources,effects,error)) return false;
            // Only publish the sound if the complete edit commits.
            std::visit([this](const auto& step) {
                if constexpr (!std::is_same_v<std::decay_t<decltype(step)>,std::monostate>) {
                    for (const auto& event:step.events)
                        if (event.kind==decltype(event.kind)::Sound) removalSound=event.value;
                }
            },effects);
            break;
        }
        case RemovalStage::Presenting:
            if (!calls.ResumeAfterPresent(error)) return false;
            break;
        case RemovalStage::Waiting:
            if (!calls.ResumeAfterWait(error)) return false;
            break;
        case RemovalStage::Frontend:
            if (!calls.ResumeAfterFrontend(error)) return false;
            break;
        case RemovalStage::NestedRemoval:
            if (!calls.StartNested(receiver,0,env,catalog,*entities,error)) return false;
            break;
        case RemovalStage::Complete:
            if (calls.Depth()==1) return calls.FinishRoot(city,state,random,redraw,error);
            if (!calls.FinishNested(receiver,env,terrain,error)) return false;
            break;
        default: return false;
        }
    }
    return false;
}

bool TerrainEdit::Rebuild(short x,short y)
{
    TerrainReconstructionEnvironment env{state.controls.mode,state.waterLevel,1};
    auto result=BeginTerrainReconstruction(city,state,x,y,env,terrain,error);
    if (result.status==TerrainReconstructionStatus::Complete) return true;
    return result.removal && Remove(x,y) &&
        ContinueTerrainReconstruction(city,state,*result.removal,env,terrain,error);
}

bool TerrainEdit::Around(int x,int y)
{
    for (int d=0;d<8;++d)
        if (!Rebuild(short(x+dx[d]),short(y+dy[d]))) return false;
    return Rebuild(short(x),short(y));
}

// 00439811 uses cardinal water connections, then missing diagonals
// for an otherwise surrounded cell.
bool TerrainEdit::WaterShape(int x,int y)
{
    auto& t=city.xter[x*128+y];
    if (t==46 || t==62) return false;
    constexpr int shapes[]={13,21,18,8,19,16,5,1,20,7,17,4,6,3,2};
    int shape=14;
    if (t==0 || t>15) {
        int mask=0;
        for (int d=0;d<4;++d)
            if (Wet(x+dx[d*2],y+dy[d*2])) mask|=1<<d;
        if (mask<15) shape=shapes[mask];
        else {
            int missing=0;
            shape=0;
            for (int d=0;d<4;++d) {
                const int dir=(7+2*d)%8;
                if (!Wet(x+dx[dir],y+dy[dir])) { ++missing; shape=9+d; }
            }
            if (missing!=1) shape=0;
        }
    }
    if ((t>=32 && t<48 && (shape&15)==(t&15)) || t==48+shape) return false;
    if (t<16 || t>=48) t=std::uint8_t(48+shape);
    else if (t>=32) t-=16;
    return true;
}

void TerrainEdit::Shores(int x,int y)
{
    for (int d=0;d<8;++d)
        if (Wet(x+dx[d],y+dy[d])) WaterShape(x+dx[d],y+dy[d]);
}

bool TerrainEdit::Water(short x,short y)
{
    const int i=x*128+y;
    if (Wet(x,y) || city.xbld[i]>=14 || city.xbld[i]==5 ||
        (city.xtxt && (*city.xtxt)[i]>=250)) return false;
    if (WaterShape(x,y)) {
        if (!ReplaceBuildingTile(city,state,x,y,0,error)) return false;
        city.altm[i]=std::uint16_t((city.altm[i]&0xfc1f)|(Ground(i)<<5));
        city.xbit[i]|=4;
        Shores(x,y);
    }
    city.xzon[i]&=0xf0;
    return true;
}

bool TerrainEdit::Clear(short x,short y,bool underground)
{
    const int i=x*128+y;
    const int b=city.xbld[i];
    const auto repairNeighbors=[&]() {
        for (bool below : {false,true})
            for (int d : {6,2,0,4})
                if (TileIndex(x+dx[d],y+dy[d]) && !RepairNetwork(city,state,x+dx[d],y+dy[d],below,error)) return false;
        return true;
    };
    if (underground) {
        if (!city.xund) return false;
        const int u=(*city.xund)[i],depth=(city.altm[i]>>10)&31;
        if (!u && depth!=1 && !(city.xbit[i]&32)) return false;
        if (b<112) city.xbit[i]&=0xdf;
        if ((depth==1 || u==35) && !Remove(x,y)) return false;
        return ReplaceUndergroundTile(city,state,x,y,0,error) && repairNeighbors();
    }
    if (b==5 || (!b && city.xter[i]<48)) return false;
    if ((b==233 || (b>=108 && b<=112)) && !ReplaceUndergroundTile(city,state,x,y,0,error))
        return false;
    if (b<13) {
        // 00436682 charges before the one-in-twenty tree interruption.
        if (b>5 && random.Crt()%20==0) return true;
        if (!ReplaceBuildingTile(city,state,x,y,0,error)) return false;
    } else if (!Remove(x,y)) return false;
    if (city.xter[i]>=48) {
        const bool restore=b>=13 && Wet(x,y);
        if (city.xter[i]==62) {
            if (!Rebuild(x,y)) return false;
        } else city.xter[i]=0;
        if (restore) WaterShape(x,y);
        else city.xbit[i]&=0xfb;
        Shores(x,y);
    }
    return repairNeighbors();
}

// 0043F136 and 0043F323 repair the four adjacent links after demolition.
// Mask bits run N,E,S,W. 004CFAD0 maps the mask to a family-relative ID.
} // namespace
bool RepairNetwork(CityModel& city,SimulationState& state,int x,int y,bool below,std::string& error)
{
    if (!TileIndex(x,y)) return false;
    const int i=x*128+y;
    if (below && !city.xund) return true;
    const int id=below ? (*city.xund)[i] : city.xbld[i];
    if (below ? (id<1 || id>30) : (id<14 || id>58)) return true;
    const int base=below ? (id<16 ? 1 : 16) : (id<29 ? 14 : id<44 ? 29 : 44);
    const int slope=city.xter[i]>=48 ? 0 : city.xter[i]&15;
    const auto connects=[&](int j) {
        const int b=below ? (*city.xund)[j] : city.xbld[j];
        switch (base) {
        case 1: return (b>=1 && b<=15) || b==31 || b==32 || b==34 || b==35;
        case 16: return b>=16 && b<=32;
        case 14: return (city.xbit[j]&128)!=0;
        case 29: return (b>=29 && b<=43) || (b>=63 && b<=70) || b==75 || b==76 || (b>=93 && b<=96);
        default: return (b>=44 && b<=62) || (b>=69 && b<=72) || b==77 || b==78 || (b>=108 && b<=111);
        }
    };
    int replacement=0;
    // 004CF9F8 also selects 9..12. Only 9 resolves to an owned
    // offset. The other three read 257 beyond the normal shape table.
    if (slope>=10 && slope<=12) return false;
    if (slope==9) replacement=base+1;
    else if (slope>=1 && slope<=4) replacement=base+1+slope;
    else {
        int mask=0;
        for (int d : {6,2,0,4}) {
            const auto j=TileIndex(x+dx[d],y+dy[d]);
            if (!j) {
                if (base>=29 && city.xtxt && (*city.xtxt)[i]==250) mask|=1<<(d/2);
                continue;
            }
            const int facing=(d/2+1)%4;
            if (base==44 && city.xbld[*j]==46+facing) {
                replacement=59+facing;
                break;
            }
            const int t=city.xter[*j],s=t&15;
            if (t>=68) continue;
            if (t<48 && (s==15 || ((d==0 || d==4) ? (s==1 || s==3) : (s==2 || s==4)))) continue;
            if (connects(int(*j))) mask|=1<<(d/2);
        }
        constexpr int shapes[]={0,0,1,6,0,0,7,11,1,9,1,10,8,13,12,14};
        if (base==16 && !mask) mask=15;
        if (!replacement) replacement=base+shapes[mask];
    }
    if (replacement==id) return true;
    return below ? ReplaceUndergroundTile(city,state,short(x),short(y),short(replacement),error)
                 : ReplaceBuildingTile(city,state,short(x),short(y),short(replacement),error);
}

namespace {
// 00438D8B corrects steep adjacent ground without another debit. An explicit
// stack preserves the native child-before-rebuild order on imported terrain.
bool TerrainEdit::Smooth(int root)
{
    struct Visit { int index,dir; };
    std::vector<Visit> work{{root,0}};
    while (!work.empty()) {
        auto& frame=work.back();
        const int i=frame.index;
        if (frame.dir==8) {
            work.pop_back();
            if (!work.empty() && !Around(i/128,i%128)) return false;
            continue;
        }
        const int d=frame.dir;
        frame.dir+=2;
        const auto next=TileIndex(i/128+dx[d],i%128+dy[d]);
        if (!next || city.xbld[*next]>=13) continue;
        const int j=int(*next),delta=Ground(i)-Ground(j);
        if (delta>=-1 && delta<=1) continue;
        SetGround(j,Ground(i)+(delta>0 ? -1 : 1));
        work.push_back({j,0});
    }
    return true;
}

// 0043707A preflights the downhill chain. 0043751E buys it in postorder.
// Strictly decreasing ground bounds recursion to 31 levels.
bool TerrainEdit::Raise(int x,int y)
{
    std::bitset<kTileCount> seen;
    const auto visit=[&](auto& self,int a,int b)->bool {
        const int i=a*128+b;
        if (seen.test(i)) return true;
        seen.set(i);
        if (Ground(i)>=30 || (city.xzon[i]&15)==7) return false;
        for (int d=0;d<8;++d) {
            const auto j=TileIndex(a+dx[d],b+dy[d]);
            if (j && (city.xzon[*j]&15)==7) return false;
        }
        for (int d : {6,0,2,4}) {
            const auto j=TileIndex(a+dx[d],b+dy[d]);
            if (j && Ground(int(*j))<Ground(i) && !self(self,a+dx[d],b+dy[d])) return false;
        }
        return true;
    };
    if (!visit(visit,x,y)) return false;
    // Cache each parent's height before a child can smooth its neighbors.
    const auto buy=[&](auto& self,int a,int b)->bool {
        const int i=a*128+b;
        if (!seen.test(i)) return true;
        seen.reset(i);
        const int h=Ground(i);
        if (h>=30) return true;
        for (int d : {6,0,2,4}) {
            const auto j=TileIndex(a+dx[d],b+dy[d]);
            if (j && Ground(int(*j))<h && !self(self,a+dx[d],b+dy[d])) return false;
        }
        if (state.treasury<gradeCost) return true;
        state.treasury-=gradeCost;
        SetGround(i,h+1);
        city.xzon[i]&=0xf0;
        return Smooth(i) && Around(a,b);
    };
    return buy(buy,x,y);
}

// 00437794 admits the first debit, then propagates with a 511-entry FIFO.
// Additional debits can exhaust the balance without truncating the work.
bool TerrainEdit::Lower(int x,int y)
{
    const int root=x*128+y;
    if (!Ground(root)) return false;
    std::deque<int> queue;
    const auto lower=[&](int i) {
        state.treasury=std::max(0,state.treasury-gradeCost);
        SetGround(i,Ground(i)-1);
        if (queue.size()==511) queue.pop_front();
        queue.push_back(i);
    };
    lower(root);
    int left=x,right=x+1,top=y,bottom=y+1;
    while (!queue.empty()) {
        const int i=queue.front(),a=i/128,b=i%128;
        queue.pop_front();
        city.xzon[i]&=0xf0;
        if (a!=x && b!=y) {
            left=std::min(left,a); right=std::max(right,a);
            top=std::min(top,b); bottom=std::max(bottom,b);
        }
        int mask=0;
        for (int d=0;d<8;++d) {
            auto j=TileIndex(a+dx[d],b+dy[d]);
            if (j && Ground(int(*j))>Ground(i)) mask|=corners[d];
        }
        for (int d=0;d<8;++d) {
            auto j=TileIndex(a+dx[d],b+dy[d]);
            if (j && Ground(int(*j))>Ground(i)+(mask==15 ? 0 : 1)) lower(int(*j));
        }
    }
    for (int a=left-1;a<=right+1;++a)
        for (int b=top-1;b<=bottom+1;++b)
            if (!Around(a,b)) return false;
    return true;
}
} // namespace

EditResult ApplyTerrainEdit(CityModel& city,SimulationState& state,Random& random,DirtyRedrawRuntime& redraw,
    const NeighbourNameRecords& names,const std::vector<MarkerSpriteMetrics>& metrics,EditRequest request)
{
    const auto index=TileIndex(request.x,request.y);
    if (!index) return {EditStatus::InvalidTile};
    const auto tables=OriginalTerrainReconstructionTables();
    if (!tables) return {EditStatus::Blocked};
    TerrainEdit edit{city,state,random,redraw,names,metrics,*tables,{}};
    auto tool=request.tool;
    const int funds=state.treasury;
    const auto x=short(request.x),y=short(request.y);
    if (tool==EditTool::Level) {
        const int h=edit.Ground(int(*index));
        if (h==request.level) return {EditStatus::Unchanged};
        if (request.level<0 || request.level>31) return {EditStatus::Blocked};
        tool=h<request.level ? EditTool::Raise : EditTool::Lower;
    }
    if (tool==EditTool::Clear && ((city.xzon[*index]&15)==7 ||
        (city.xtxt && (*city.xtxt)[*index]==255 && !request.overrideProtection))) return {EditStatus::Blocked};
    const int price=tool==EditTool::Clear ? 1 : tool==EditTool::Water ? 100 : gradeCost;
    if (funds<price) return {EditStatus::InsufficientFunds};
    bool ok=false;
    switch (tool) {
    case EditTool::Water:
        ok=edit.Water(x,y);
        if (ok) state.treasury-=price;
        break;
    case EditTool::Clear:
        state.treasury-=price;
        ok=edit.Clear(x,y,request.underground);
        break;
    case EditTool::Raise: ok=edit.Raise(x,y); break;
    case EditTool::Lower: ok=edit.Lower(x,y); break;
    default: break;
    }
    if (!ok) return {EditStatus::Blocked};
    return {EditStatus::Committed,funds-state.treasury,edit.removalSound};
}
}
