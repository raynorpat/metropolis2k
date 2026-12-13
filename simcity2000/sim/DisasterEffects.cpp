#include "sim/DisasterEffects.h"
#include "sim/BuildingCatalog.h"
#include "sim/EntityCreation.h"
#include "sim/BuildingRemoval.h"
#include "sim/CityModel.h"
#include "sim/Random.h"
#include "sim/SimulationState.h"
#include <algorithm>

namespace sc2k::sim {
namespace {
using Point=EventSelectionRuntime;
using Byte=std::uint8_t;
constexpr Point compass[]={{0,-1},{1,-1},{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1}};
constexpr Point adjacent[]={{-1,0},{0,-1},{1,0},{0,1}};
bool Inside(Point p) { return unsigned(p.x)<128 && unsigned(p.y)<128; }
int Index(Point p) { return p.x*128+p.y; }
Point operator+(Point p,Point q) { return {p.x+q.x,p.y+q.y}; }
bool Road(Byte b)
{
    return (b>=1 && b<=4) || (b>=29 && b<=43) || (b>=63 && b<=70) ||
        b==75 || b==76 || (b>=93 && b<=96);
}

struct Frame {
    CityModel& city;
    SimulationState& state;
    Random& rng;
    Point& location;
    DisasterRuntime& runtime;
    std::string& error;
    BuildingCatalog buildings;
    bool ok=true;
    std::vector<int> sounds;
    void Sound(int id) {
        if (sounds.empty() || sounds.back()!=id) sounds.push_back(id);
    }

    Byte& Tag(Point p) { return (*city.xtxt)[Index(p)]; }
    int Height(Point p) const { return city.altm[Index(p)]&31; }
    bool Wet(Point p) const { return (city.xbit[Index(p)]&4)!=0; }
    void StopTraffic(Point p) {
        if (city.xtrf) (*city.xtrf)[(p.x/2)*64+p.y/2]=0;
    }

    // 0045208F resolves the footprint before removal and can ignite the
    // remaining dry tiles. Use the same count and metadata writer as edits.
    void Damage(Point p,bool ignite=false) {
        if (!ok || !Inside(p)) return;
        const Byte tile=city.xbld[Index(p)];
        if (tile<=5 || (tile>=63 && tile<=66)) return;
        const auto area=buildings.OwnedFootprint(city,p.x,p.y,state.controls.rotation)
            .value_or(FootprintOrigin{p.x,p.y,1});
        FootprintRemovalEffects effects;
        ok=RemoveFootprintTiles(city,state,rng,{std::int16_t(area.x),std::int16_t(area.y),
            Byte(area.size),tile},effects,error);
        if (!ok) return;
        runtime.damage+=effects.tiles;
        for (int x=0;x<area.size;++x) for (int y=0;y<area.size;++y) {
            Point q{area.x+x,area.y-y};
            if (!Inside(q)) continue;
            StopTraffic(q);
            if (ignite && !Wet(q) && Tag(q)<201) Tag(q)=255;
        }
    }

    bool Ignite(Point p,bool force=false) {
        if (!Inside(p) || Wet(p) || (!force && city.xbld[Index(p)]<=5)) return false;
        auto& tag=Tag(p);
        if (tag>=201 && tag!=250) return false;
        if (tag>0 && tag<51) state.labels[tag][0]=0;
        if (tag>=51 && tag<201) Damage(p,true);
        tag=255;
        StopTraffic(p);
        return true;
    }
    void Flood(Point p,int level) {
        if (!Inside(p) || Height(p)>level || Tag(p)>=201) return;
        const auto terrain=city.xter[Index(p)];
        if (terrain>=16 && terrain<32) return;
        if (Tag(p)>=51) Damage(p);
        else if (Tag(p)) state.labels[Tag(p)][0]=0;
        Tag(p)=252;
        StopTraffic(p);
    }
    void Suppress(Point p,bool fire) {
        if (!Inside(p)) return;
        auto& tag=Tag(p);
        if (fire && tag==255) {
            tag=0;
            const auto building=city.xbld[Index(p)];
            if (building<97 || (city.xzon[Index(p)]&0xf0)==0xf0) Damage(p);
        }
        if (!fire && (tag==253 || tag==254)) tag=0;
    }
    void SpreadFire(Point p) {
        if (rng.Crt()&3) return;
        if (Wet(p)) { Tag(p)=0;return; }
        const auto action=rng.Crt()&7;
        if (action<4) Ignite(p+adjacent[action]);
        else if (action==5) {
            const auto tile=city.xbld[Index(p)];
            if (tile<=111) return;
            Damage(p,true);
            Tag(p)=0;
            rng.Feedback(16);
            if (tile==133 || tile==159 || tile==188) Tag(p)=251;
        } else {
            const int coverage=city.xfir ? (*city.xfir)[p.x/4*32+p.y/4] : 0;
            if ((rng.Crt()&255)<coverage+8) {
                Damage(p,true);
                Tag(p)=0;
            }
        }
    }
    void SpreadFlood(Point p) {
        const auto ticks=runtime.floodTicks;
        if (!ticks && rng.Feedback(2)) { Tag(p)=0;return; }
        if (ticks<52 && (rng.Crt()&3)) return;
        if (ticks<30 && !(rng.Crt()&3)) {
            if (city.xbld[Index(p)]>111) Damage(p);
            Tag(p)=0;
        }
        if (ticks) Flood(p+adjacent[rng.Crt()&3],Height(p));
    }
    void Riot(Point p) {
        if (rng.Crt()&3) return;
        if (!(rng.Crt()&255) || Wet(p)) { Tag(p)=0;return; }
        StopTraffic(p);
        const int spark=rng.Crt()&127;
        if (spark<4) Ignite(p+adjacent[spark]);
        const auto tag=Tag(p);
        const int first=tag==254 ? 0 : 2;
        const auto a=p+adjacent[first],b=p+adjacent[first+1];
        const bool left=Inside(a)&&Road(city.xbld[Index(a)]);
        const bool right=Inside(b)&&Road(city.xbld[Index(b)]);
        const Byte reverse=tag==254 ? 253 : 254;
        if (!left && !right) {Tag(p)=reverse;return;}
        Tag(p)=(rng.Crt()&7) ? 0 : reverse;
        const auto next=left && (!right || !(rng.Crt()&1)) ? a : b;
        if (Tag(next)<51) Tag(next)=tag;
    }
    void Contamination(Point p) {
        if (rng.Crt()&1) return;
        if (!rng.Feedback(64) || (Wet(p) && !(rng.Crt()&15))) {Tag(p)=0;return;}
        Point next=p;
        for (int i=0;i<8;i+=2) {
            const auto q=p+compass[i];
            if (Inside(q) && Height(q)<Height(next)) next=q;
        }
        if (Index(next)==Index(p)) next=p+compass[2*(rng.Crt()&3)];
        Tag(p)=0;
        if (Inside(next) && Tag(next)<51) Tag(next)=251;
    }

    bool Scan() {
        ++runtime.scans;
        if (runtime.floodTicks) --runtime.floodTicks;
        bool seen[5]{};
        // 004505AB visits the mutable XTXT plane in X-major order. Preserve
        // the flags observed before mutation, including the last dying tile.
        for (int x=0;x<128 && ok;++x) for (int y=0;y<128;++y) {
            Point p{x,y};
            const auto tag=Tag(p);
            if (tag>=251) seen[tag-251]=true;
            switch (tag) {
            case 251: Contamination(p);break;
            case 252: SpreadFlood(p);break;
            case 253: case 254: Riot(p);break;
            case 255: SpreadFire(p);break;
            default:
                if (tag>=201 && tag<=240) {
                    const auto kind=(*city.xthg)[12*(tag-201)];
                    if (kind==8 || kind==14 || (kind==7 && !rng.Feedback(16)))
                        Suppress(p+adjacent[rng.Crt()&3],true);
                    if (kind==7 || kind==14) Suppress(p+adjacent[rng.Crt()&3],false);
                }
            }
        }
        // 004505AB uses the same draws even if effects are muted.
        if ((seen[2] || seen[3]) && !(rng.Crt()&7)) Sound(512);
        if (seen[1] && !(rng.Crt()&7)) Sound(511);
        if (runtime.floodTicks && runtime.hurricaneTicks) {
            if (!(rng.Crt()&7)) Sound(502);
            if (!rng.Feedback(2)) {
                Point p{rng.Feedback(128),rng.Feedback(128)};
                if (city.xbld[Index(p)]>112) Damage(p);
            }
            --runtime.hurricaneTicks;
        }
        return seen[0] || seen[1] || seen[2] || seen[3] || seen[4];
    }

    Byte* Unit(int slot) { return city.xthg->data()+slot*12; }
    void Retire(int slot) {
        auto* e=Unit(slot);
        Point p{e[3],e[4]};
        if (Inside(p) && Tag(p)==201+slot) Tag(p)=e[10];
        e[0]=0;
    }
    void Spawn(Point p,int type) {
        const int slot=FindFreeEntitySlot(*city.xthg);
        if (!slot) return;
        if (Tag(p)>=201 && Tag(p)<=240) Retire(Tag(p)-201);
        auto* e=Unit(slot);
        e[0]=Byte(type==7 ? 15 : type==8 ? 5 : 1);
        e[1]=Byte(type==7 ? rng.Crt()&7 : type==8 ? 2 : 0);
        e[2]=Byte(type==18 ? 7 : 0);
        e[3]=Byte(p.x); e[4]=Byte(p.y);
        e[5]=Byte(type==7 ? Height(p) : type==8 ? 15 : 16);
        e[6]=e[7]=8;
        e[10]=Tag(p); e[11]=0;
        if (type!=18) {
            e[8]=Byte(rng.Crt()&127);e[9]=Byte(rng.Crt()&127);
            state.events.native004B341C=std::uint16_t(slot);
        }
        Tag(p)=Byte(201+slot);
    }

    // 0044398D uses offsets 0..16 inclusive. A coordinate of exactly
    // sixteen is still on the old tile. Occupied cells are skipped.
    void Move(int slot,int direction) {
        auto* e=Unit(slot);
        const auto d=compass[direction&7];
        const int speed=e[0]==1 ? 16 : 8;
        auto advance=[&](Byte& offset,int delta) {
            int v=offset+speed*delta;
            const int step=(v>16)-(v<0);
            offset=Byte(v-16*step);
            return step;
        };
        const Point step{advance(e[6],d.x),advance(e[7],d.y)};
        if (!step.x && !step.y) return;
        Point p{e[3],e[4]};
        if (Tag(p)==201+slot) Tag(p)=e[10];
        do { p=p+step; } while (Inside(p) && Tag(p)>=201);
        if (!Inside(p)) { e[0]=0;return; }
        e[3]=Byte(p.x);e[4]=Byte(p.y);
        e[10]=Tag(p);Tag(p)=Byte(201+slot);
    }
    void Tornado(int slot,Point p) {
        const auto tile=city.xbld[Index(p)];
        const int heading=Unit(slot)[1];
        if (tile>5) Damage(p);
        for (int pass=0;pass<(tile<13 ? 2 : 1) && Unit(slot)[0];++pass) {
            const int bound=pass ? 2 : 3;
            const int turn=rng.Crt()%bound;
            Move(slot,heading+turn-rng.Crt()%bound);
            if (!(rng.Crt()&255)) Retire(slot);
        }
    }
    void Monster(int slot,Point p) {
        auto* e=Unit(slot);
        int heading=e[1]&7;
        switch (e[2]) {
        case 0: {
            if (e[5]<9) e[2]=1; else --e[5];
            e[8]=e[9]=0;
            heading=EntityHeading(e[3],e[4],state.viewport.centreX,state.viewport.centreY);
            break;
        }
        case 1:
            if (!(rng.Crt()%25)) e[2]=2;
            e[8]=Byte(rng.Crt()&127); e[9]=Byte(rng.Crt()&127);
            if (!(rng.Crt()%5)) heading=(heading+rng.Crt()%3-1)&7;
            if (Ignite(p+Point{1,1})) e[8]|=128;
            break;
        case 2:
            if (e[5]<15) ++e[5]; else e[2]=Byte(rng.Crt()%3 ? 0 : 3);
            e[8]=e[9]=Byte((rng.Crt()&7)*9);
            if (!(rng.Crt()%5)) heading=(heading+rng.Crt()%3-1)&7;
            break;
        default:
            e[8]=e[9]=Byte((rng.Crt()&1)*36);
            if (!rng.Feedback(100)) {Retire(slot);return;}
        }
        const Point next=p+compass[heading];
        if (Inside(next) && Tag(next)>=201 && Tag(next)<=240 && Unit(Tag(next)-201)[0]==14 && e[2]!=3) {
            e[2]=3;
            return;
        }
        e[1]=Byte(heading);
        Move(slot,heading);
        if (e[8]&128) Sound(514); // 004465CA, monster attack
    }
    void Motion() {
        for (int slot=1;slot<40 && ok;++slot) {
            auto* e=Unit(slot);
            Point p{e[3],e[4]};
            if (!Inside(p)) continue;
            if (e[0]==15) Tornado(slot,p);
            else if (e[0]==5) Monster(slot,p);
            else if (e[0]==1 && e[2]==7) {
                if (e[5]) {
                    --e[5];
                    const int heading=e[1];
                    e[1]=Byte((heading+1)&7);
                    Move(slot,heading);
                } else {
                    e[0]=6;e[1]=0;e[2]=5;e[11]=1;
                }
            } else if (e[0]==6) {
                if (!e[1]) Sound(504); // 00446433, first explosion frame
                if (e[1]++<2) continue;
                Retire(slot);
                if (e[11] && !state.settings.eventSuppression) {
                    for (int i=0;i<4;++i) {
                        const Point q{p.x-2+rng.Feedback(5),p.y-2+rng.Feedback(5)};
                        Ignite(q,true);
                    }
                }
            }
        }
    }
    void Quake(Point p,bool nuclear) {
        // 0044FA2C and 0045011B draw for all 4225 offsets, even at an edge.
        for (int x=-32;x<=32;++x) for (int y=-32;y<=32;++y) {
            const auto q=p+Point{x,y};
            if ((rng.Crt()&(nuclear ? 31 : 63)) || !Inside(q)) continue;
            if (!nuclear && city.xbld[Index(q)]<=13) continue;
            if (!(rng.Crt()&3)) Ignite(q,nuclear);
            else {
                Damage(q);
                if (nuclear && (rng.Crt()&1) && !Wet(q) && Tag(q)<201) Tag(q)=251;
            }
        }
    }
    void Hurricane() {
        runtime.floodTicks=60;
        runtime.hurricaneTicks=50;
        const int side=(state.controls.rotation+1)&3;
        for (int i=0;i<70;++i) {
            const int along=rng.Feedback(128);
            int depth=0;
            while (depth<127) {
                const int across=side<2 ? 127-depth : depth;
                const Point q=(side&1) ? Point{across,along} : Point{along,across};
                if (city.xbld[Index(q)]>(i<20 ? 12 : 5)) {
                    if (i<20) Damage(q);
                    else if (Tag(q)<201) Tag(q)=252;
                    break;
                }
                // A zero feedback register is absorbing.
                depth+=i<20 ? std::max(1,int(rng.Feedback(20))) : 1;
            }
        }
    }

    void SeedFlood(Point p) {
        if (city.xter[Index(p)]>=32 && city.xter[Index(p)]<48) {
            // 0044EA75 seeds dry neighbours of the selected shoreline.
            for (const auto delta:adjacent) {
                const auto q=p+delta;
                if (Inside(q) && !Wet(q) && Tag(q)<201) Tag(q)=252;
            }
        } else if (Tag(p)<201) Tag(p)=252;
        runtime.floodTicks=60;
        location=p;
    }

    void Launch(const RaiseTerrain& raise) {
        const auto& start=runtime.start;
        const auto type=start.type;
        Point p=start.count ? start.targets[0] : location;
        if (type==16) { Hurricane();return; }
        if (type==9 || type==10) {
            const Byte tile=type==9 ? 203 : 205;
            auto it=std::find(city.xbld.begin(),city.xbld.end(),tile);
            if (it==city.xbld.end()) return;
            const int i=int(it-city.xbld.begin());
            p={i/128,i%128};
        }
        if (!Inside(p)) return;
        switch (type) {
        case 1: Ignite(p);break;
        case 2: SeedFlood(p);break;
        case 3:
            for (unsigned i=0;i<start.count;++i) {
                const auto variant=runtime.riotMarkers[i];
                Tag(start.targets[i])=variant ? variant : Byte(253+(rng.Crt()&1));
            }
            break;
        case 4: Tag(p)=251;break;
        case 6: Sound(504);Quake(p,false);break;
        case 7: case 8: case 18: Spawn(p,type);break;
        case 9: Damage(p,true);Quake(p,true);break;
        case 10: {
            int heading=rng.Crt()&7;
            for (int i=0;i<39 && Inside(p);++i) {
                if (city.xbld[Index(p)]!=205) {
                    Sound(514);
                    if (Wet(p) && Tag(p)<201) Tag(p)=251;
                    else Ignite(p,true);
                }
                p=p+compass[heading];
                heading=rng.Crt()&7;
            }
            break;
        }
        case 11: {
            // 0044F1C7 funds terrain operations from a temporary account.
            const auto balance=state.treasury;
            state.treasury=25000;
            while (state.treasury>0) {
                Point vent;
                do {
                    vent={p.x-2+rng.Crt()%5,p.y-2+rng.Crt()%5};
                } while (!Inside(vent));
                const Byte marker=(rng.Crt()&1) ? 255 : 251;
                if (Tag(vent)<201) Tag(vent)=marker;
                const auto before=state.treasury;
                if (!raise || !raise(vent.x,vent.y) || state.treasury>=before)
                    state.treasury-=1000;
                const Point q{p.x+int(rng.Crt()&31)-16,p.y+int(rng.Crt()&31)-16};
                if (Inside(q) && Tag(q)<201) Tag(q)=Wet(q) ? 251 : 255;
                if (rng.Crt()&7) Sound(504);
            }
            state.treasury=balance;
            break;
        }
        case 12: {
            int remaining=65,direction=0;
            for (int length=1;length<128 && remaining;++length)
                for (int leg=0;leg<2 && remaining;++leg) {
                    for (int i=0;i<length && remaining;++i) {
                        p=p+compass[direction];
                        if (Ignite(p,true)) {--remaining;location=p;}
                    }
                    direction=(direction+2)&7;
                }
            break;
        }
        case 13: case 14: case 15: {
            const auto attempts=std::uint16_t(state.census.population/10000+5);
            for (unsigned n=0;attempts<32768 && n<attempts;++n) {
                const int radius=type==15 ? 4 : 16;
                const Point q{p.x+rng.Crt()%(2*radius)-radius,p.y+rng.Crt()%(2*radius)-radius};
                if (!Inside(q)) continue;
                if (type==13) {
                    if (const auto road=FindRiotSite(city,q,{})) {
                        location=*road;
                        Tag(*road)=Byte(253+(rng.Crt()&1));
                    }
                } else if (type==14) {
                    if (const auto site=FindFloodSite(city,q,rng)) SeedFlood(*site);
                } else if (Tag(q)<201) {
                    location=q;
                    Tag(q)=251;
                }
            }
            break;
        }
        }
    }
};
}

bool HasDisasterMotion(const CityModel& city)
{
    if (!city.xthg) return false;
    for (int slot=1;slot<40;++slot) {
        const auto* e=city.xthg->data()+slot*12;
        if (!Inside({e[3],e[4]})) continue;
        if (e[0]==15 || e[0]==5 || e[0]==6 || (e[0]==1 && e[2]==7)) return true;
    }
    return false;
}

bool DisasterMotionDue(DisasterRuntime& runtime,std::uint32_t now)
{
    // 0047787C uses a strict comparison and schedules from the current time.
    if (runtime.nextMotion) {
        const auto elapsed=now-*runtime.nextMotion;
        if (!elapsed || elapsed>=0x80000000u) return false;
    }
    runtime.nextMotion=now+30;
    return true;
}

bool UpdateDisasterEffects(CityModel& city,SimulationState& state,Random& rng,
    EventSelectionRuntime& location,DisasterRuntime& runtime,bool launch,bool motion,bool scan,std::string& error,const RaiseTerrain& raise)
{
    if (!city.xtxt || !city.xthg) {
        error="Disaster processing requires XTXT and XTHG";
        return false;
    }
    Frame frame{city,state,rng,location,runtime,error,{}};
    if (motion) frame.Motion();
    if (launch) frame.Launch(raise);
    if (scan) {
        const bool active=frame.Scan();
        if (!active && !HasDisasterMotion(city) && frame.ok) {
            state.events.active=0;
            state.events.native004B341C=0xffff;
            state.controls.mode=1;
            ClearDispatch(city);
            runtime={};
        }
    }
    runtime.sounds=std::move(frame.sounds);
    return frame.ok;
}
}
