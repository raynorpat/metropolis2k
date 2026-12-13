#include "sim/Disaster.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <algorithm>

namespace sc2k::sim {
namespace {
using Point=EventSelectionRuntime;
constexpr std::uint8_t units[]={7,8,14};
int Word(int n)
{
    const auto value=static_cast<std::uint16_t>(n);
    return value<32768 ? value : value-65536;
}
bool Inside(Point p) { return unsigned(p.x)<128 && unsigned(p.y)<128; }
int Index(Point p) { return p.x*128+p.y; }

template<class Predicate>
std::optional<Point> Spiral(Point p,int limit,Predicate accepts)
{
    constexpr Point steps[]={{0,-1},{1,0},{0,1},{-1,0}};
    unsigned direction=0;
    for (int length=1;length<limit;++length) {
        for (int leg=0;leg<2;++leg) {
            for (int i=0;i<length;++i) {
                p.x+=steps[direction].x;
                p.y+=steps[direction].y;
                if (Inside(p) && accepts(Index(p))) return p;
            }
            direction=(direction+1)%4;
        }
    }
    return {};
}

std::optional<Point> Fire(const CityModel& city,Point centre,Random& random)
{
    if (!city.xtxt) return {};
    auto eligible=[&](int i) {
        const auto tag=(*city.xtxt)[i];
        return !(city.xbit[i]&4) && city.xbld[i]>5 && (tag<201 || tag==250);
    };
    // 0044F83A rerolls X then Y, independently of the menu's Y then X.
    const Point origin{Word(centre.x)-20+random.Crt()%40,
                       Word(centre.y)-20+random.Crt()%40};
    auto found=Spiral(origin,64,[&](int i){return city.xbld[i]>111 && eligible(i);});
    if (found) return found;
    for (int i=0;i<200;++i) {
        Point p{random.Feedback(128),random.Feedback(128)};
        if (eligible(Index(p))) return p;
    }
    return {};
}

}

std::optional<Point> FindFloodSite(const CityModel& city,Point origin,Random& random)
{
    // 0044EA75 visits increasing squares in X-major order. Each inner
    // square has already failed, so only inspect the new perimeter.
    for (int r=0;r<128;++r) for (int x=-r;x<=r;++x) {
        const int stride=(x==-r || x==r) ? 1 : 2*r;
        for (int y=-r;y<=r;y+=stride) {
            Point p{origin.x+x,origin.y+y};
            if (!Inside(p)) continue;
            const auto terrain=city.xter[Index(p)];
            if (terrain>=32 && terrain<48) return p;
        }
    }
    for (int i=0;i<200;++i) {
        Point p{random.Feedback(128),random.Feedback(128)};
        if (!city.xter[Index(p)]) return p;
    }
    return {};
}

std::optional<Point> FindRiotSite(const CityModel& city,Point origin,const DisasterStart& used)
{
    if (!city.xtxt) return {};
    return Spiral(origin,128,[&](int i) {
        const auto b=city.xbld[i];
        if (!((b>=29 && b<=43)||(b>=63 && b<=70)||b==75||b==76||(b>=93 && b<=96)))
            return false;
        if ((city.xbit[i]&4) || (*city.xtxt)[i]) return false;
        for (unsigned j=0;j<used.count;++j) if (Index(used.targets[j])==i) return false;
        return true;
    });
}

namespace {
bool EntityAvailable(const CityModel& city,unsigned duplicate)
{
    if (!city.xthg || !city.xtxt) return false;
    bool vacant=false;
    for (int slot=1;slot<40;++slot) {
        const unsigned kind=(*city.xthg)[slot*12];
        if (duplicate && kind==duplicate) return false;
        if (!kind) vacant=true;
    }
    return vacant;
}

std::optional<Point> Crash(const CityModel& city,Random& random)
{
    if (!city.xtxt) return {};
    // The original loops until an empty tile. Detect a repeated feedback
    // state so a blocked centre or a zero seed cannot hang the application.
    const auto first=random.State().feedback;
    do {
        Point p{32+random.Feedback(64),32+random.Feedback(64)};
        if ((*city.xtxt)[Index(p)]) continue;
        if (EntityAvailable(city,0)) return p;
        break;
    } while (random.State().feedback!=first);
    return {};
}
}

bool QueueDisaster(SimulationState& state,Random& random,Point& location,Disaster kind,Point centre)
{
    // 0040B169..0040B341. Explicit commands replace the pending word even
    // when automatic selection is suppressed. Locationless commands retain XY.
    int bound=0,offset=0;
    switch (kind) {
    case Disaster::Fire: bound=40;offset=20;break;
    case Disaster::Flood: location=centre;break;
    case Disaster::AirCrash: case Disaster::Hurricane: break;
    case Disaster::Tornado: case Disaster::Earthquake: bound=126;offset=-1;centre={};break;
    case Disaster::Monster: case Disaster::Riot: bound=32;offset=15;break;
    default: return false;
    }
    if (bound) {
        location.y=Word(Word(centre.y)+random.Crt()%bound-offset);
        location.x=Word(Word(centre.x)+random.Crt()%bound-offset);
    }
    state.events.pending=static_cast<std::uint16_t>(kind);
    return true;
}

bool RouteDisaster(CityModel& city,SimulationState& state,Random& random,Point& location,DisasterRuntime& runtime)
{
    const auto type=state.events.pending;
    if (!type || !state.controls.mode) return false;
    state.events.pending=0; // 0044DEC6 clears before calling the handler.
    DisasterStart start;
    std::array<std::uint8_t,3> variants{};
    start.type=type;
    Point origin{Word(location.x),Word(location.y)};
    std::optional<Point> target=origin;
    switch (static_cast<Disaster>(type)) {
    case Disaster::Fire:
        target=Fire(city,runtime.fireCentre.value_or(Point{state.viewport.centreX,state.viewport.centreY}),random);
        runtime.fireCentre.reset();
        break;
    case Disaster::Flood: target=FindFloodSite(city,origin,random);break;
    case Disaster::AirCrash: target=Crash(city,random);break;
    case Disaster::Riot:
        if (!city.xtxt) return false;
        for (int attempt=0;attempt<3;++attempt) {
            const auto road=FindRiotSite(city,origin,start);
            if (!road) break;
            origin=*road;
            start.targets[start.count++]=origin;
            variants[start.count-1]=std::uint8_t(253+(random.Crt()&1));
        }
        if (!start.count) return false;
        target=origin;
        break;
    case Disaster::Monster: case Disaster::Tornado:
        if (!EntityAvailable(city,type==7 ? 15 : 5)) return false;
        target=Point{std::clamp(origin.x,0,127),std::clamp(origin.y,0,127)};
        break;
    case Disaster::Hurricane: break;
    case Disaster::Earthquake: break;
    default:
        // The selector also generates non-menu variants for the effect pass.
        if (type>18) return false;
        break;
    }
    if (!target) return false;
    if (!start.count && type!=16) start.targets[start.count++]=*target;
    if (type==1 || type==2 || type==3 || type==18) location=*target;
    state.events.last=type;
    state.events.active=1;
    if (state.controls.mode==1) {
        InitializeDispatch(city,state,runtime);
        state.controls.mode=2;
    }
    runtime.riotMarkers=variants;
    runtime.start=start;
    return true;
}

static void ConfigureDispatch(const SimulationState& state,DisasterRuntime& runtime)
{
    runtime={};
    constexpr unsigned military[]={0,0,5,2,3,0};
    const auto area=state.availability.specialAreaState;
    for (int i=0;i<2;++i)
        runtime.capacity[i]=std::clamp(int(state.buildingTileCounts[210+i])/8,0,39);
    runtime.capacity[2]=area<6 ? military[area] : 0;
    if (!runtime.Mask()) runtime.capacity[2]=1;
    for (auto& entries:runtime.deployed) entries.fill(-1);
}

// A loaded emergency may already have responders. Rebuild their rotation
// from valid links without changing any saved entity or tile.
void RestoreDispatch(const CityModel& city,const SimulationState& state,DisasterRuntime& runtime)
{
    ConfigureDispatch(state,runtime);
    runtime.start.type=state.events.last;
    if (!city.xtxt || !city.xthg) return;
    for (int slot=1;slot<40;++slot) {
        const auto* unit=city.xthg->data()+slot*12;
        const Point p{unit[3],unit[4]};
        if (!Inside(p) || (*city.xtxt)[Index(p)]!=201+slot) continue;
        for (unsigned i=0;i<3;++i) {
            if (unit[0]!=units[i] || !runtime.capacity[i]) continue;
            auto& cursor=runtime.cursor[i];
            runtime.deployed[i][cursor]=Index(p);
            cursor=(cursor+1)%runtime.capacity[i];
        }
    }
}

void InitializeDispatch(CityModel& city,const SimulationState& state,DisasterRuntime& runtime)
{
    ConfigureDispatch(state,runtime);
    ClearDispatch(city);
}

void ClearDispatch(CityModel& city)
{
    if (!city.xtxt || !city.xthg) return;
    for (auto& tag:*city.xtxt) {
        if (tag<201 || tag>240) continue;
        auto& kind=(*city.xthg)[12*(tag-201)];
        if (kind==7 || kind==8 || kind==14) kind=tag=0;
    }
}

DispatchStatus DispatchUnit(CityModel& city,DisasterRuntime& runtime,unsigned service,int x,int y)
{
    if (service>=3 || !runtime.capacity[service] || !city.xtxt || !city.xthg)
        return DispatchStatus::Unavailable;
    auto& tags=*city.xtxt;
    auto& entities=*city.xthg;
    if (!Inside({x,y}) || (city.xbit[x*128+y]&4) || tags[x*128+y]) {
        if (runtime.warned[service]) return DispatchStatus::RepeatedWarning;
        runtime.warned[service]=true;
        return DispatchStatus::InvalidTarget;
    }
    auto& cursor=runtime.cursor[service];
    auto& previous=runtime.deployed[service][cursor];
    cursor=(cursor+1)%runtime.capacity[service];
    if (previous>=0 && tags[previous]>=201 && tags[previous]<=240) {
        auto& old=entities[12*(tags[previous]-201)];
        if (old==units[service]) old=tags[previous]=0;
    }
    unsigned slot=1;
    while (slot<39 && entities[slot*12]) ++slot;
    auto* record=entities.data()+slot*12;
    if (record[0] && Inside({record[3],record[4]})) tags[record[3]*128+record[4]]=0;
    record[0]=units[service];
    record[1]=record[5]=record[6]=record[7]=record[10]=0;
    record[3]=std::uint8_t(x);
    record[4]=std::uint8_t(y);
    previous=x*128+y;
    tags[previous]=std::uint8_t(slot+201);
    return DispatchStatus::Placed;
}
}
