#include "sim/NewCity.h"
#include "sim/OriginalTables.h"
#include "sim/Random.h"
#include <algorithm>
#include <cstdlib>

namespace sc2k::sim {
namespace {
void Word(CityModel& city,int index,unsigned value)
{
    for (int i=3;i>=0;--i,value>>=8) city.misc[index*4+i]=static_cast<std::uint8_t>(value);
}
bool Inside(int x,int y) { return unsigned(x)<128 && unsigned(y)<128; }
int Ground(const CityModel& map,int i) { return map.altm[i]&31; }
int Sea(const CityModel& map) { return map.misc[912*4+3]; }
constexpr int dx[]={0,1,0,-1},dy[]={-1,0,1,0};

void Census(CityModel& map)
{
    int counts[13]{};
    for (auto id:map.xbld) if (id<13) ++counts[id];
    for (int id=0;id<13;++id) Word(map,124+id,counts[id]);
}

// Two distance-transform sweeps bound the grade to one step per cardinal edge.
void Grade(CityModel& map)
{
    auto& h=map.altm;
    for (auto& v:h) v&=31;
    for (int i=0;i<16384;++i) {
        if (i>=128 && h[i]>h[i-128]+1) h[i]=h[i-128]+1;
        if (i%128 && h[i]>h[i-1]+1) h[i]=h[i-1]+1;
    }
    for (int i=16383;i>=0;--i) {
        if (i<16256 && h[i]>h[i+128]+1) h[i]=h[i+128]+1;
        if (i%128<127 && h[i]>h[i+1]+1) h[i]=h[i+1]+1;
    }
}

// Bulk form of 0043A199 for bare terrain. No occupied lots or underground
// structures need the transactional demolition path used during city play.
bool Surface(CityModel& map)
{
    const auto table=OriginalTerrainReconstructionTables();
    if (!table) return false;
    const int sea=Sea(map);
    for (int i=0;i<16384;++i) {
        int h=Ground(map,i),mask=0;
        for (int d=0;d<8;++d) {
            int x=i/128+table->dx[d],y=i%128+table->dy[d];
            if (Inside(x,y) && Ground(map,x*128+y)>h) mask|=table->bits[d];
        }
        int shape=table->shapes[mask];
        if (shape==50) { ++h; shape=0; }
        const bool stream=map.xter[i]>=48 && (map.xbit[i]&4);
        map.altm[i]=static_cast<std::uint16_t>(h);
        if (h<sea || stream) {
            map.xbit[i]|=4;
            map.altm[i]|=static_cast<std::uint16_t>(std::max(h,sea)<<5);
            map.xbld[i]=0;
            shape+=h>=sea ? 48 : h==sea-1 ? 32 : 16;
        } else map.xbit[i]=0;
        map.xter[i]=static_cast<std::uint8_t>(shape);
    }
    // Connected surface-water sprites, N/E/S/W mask in the terrain tool order.
    constexpr int shores[]={13,21,18,8,19,16,5,1,20,7,17,4,6,3,2,0};
    for (int i=0;i<16384;++i) if (map.xter[i]>=48) {
        int mask=0;
        for (int d=0;d<4;++d) {
            int x=i/128+dx[d],y=i%128+dy[d];
            if (Inside(x,y) && (map.xbit[x*128+y]&4)) mask|=1<<d;
        }
        map.xter[i]=static_cast<std::uint8_t>(48+shores[mask]);
    }
    return true;
}

bool Forest(CityModel& map,int x,int y,Random& rng,int radius)
{
    bool changed=false;
    for (int a=-radius;a<=radius;++a) for (int b=-radius;b<=radius;++b) {
        if (!Inside(x+a,y+b) || a*a+b*b>radius*radius || ((a||b) && rng.Game(3)==0)) continue;
        int i=(x+a)*128+y+b;
        if ((map.xbit[i]&4) || map.xbld[i]>=12) continue;
        map.xbld[i]=static_cast<std::uint8_t>(std::max(6,map.xbld[i]+1));
        changed=true;
    }
    return changed;
}

bool Stream(CityModel& map,int x,int y,int length,Random& rng)
{
    bool changed=false;
    for (;length>0;--length) {
        int i=x*128+y;
        if (map.xbit[i]&4) break;
        map.xbit[i]|=4;
        map.xter[i]=48;
        changed=true;
        int next=-1,best=Ground(map,i);
        int start=rng.Game(4);
        for (int j=0;j<4;++j) {
            int d=(start+j)%4,a=x+dx[d],b=y+dy[d],k=a*128+b;
            if (!Inside(a,b) || (map.xbit[k]&4) || Ground(map,k)>best) continue;
            next=k;
            best=Ground(map,k);
        }
        if (next<0) break;
        x=next/128; y=next%128;
    }
    return changed;
}
}

void ConfigureCity(CityModel& map,const std::string& name,int year,int difficulty,unsigned seed)
{
    // 004266A2, including the regional market and invention schedule.
    map.name=name.substr(0,31);
    Word(map,1,1); Word(map,3,year); Word(map,5,difficulty==1?20000:10000);
    Word(map,6,difficulty==3); Word(map,388,difficulty==3?3:0);
    Word(map,7,difficulty);
    int market=year==1900?10000:year==1950?25000:year==2000?60000:150000;
    Word(map,20,market); Word(map,21,market*3/10);
    Word(map,22,3); Word(map,23,difficulty-1);
    for (int i=0;i<11;++i) Word(map,92+i*3,7);
    // 00409F06 uses the rates at 004CE598 for both January and current accounts.
    constexpr int rates[]={7,7,7,1,0,100,100,100,100,100,100,100,100,100,100,100};
    for (int i=0;i<16;++i) {
        Word(map,480+i*27,rates[i]);
        Word(map,483+i*27,rates[i]);
    }
    Word(map,479+4*27,0);
    Word(map,481+4*27,0);
    Word(map,482+4*27,0);
    if (difficulty==3) {
        constexpr int bond=479+4*27;
        Word(map,bond,1); Word(map,bond+1,30000); Word(map,bond+2,30000);
        Word(map,bond+3,1); Word(map,bond+4,30000);
    }
    Random rng({seed,seed,1});
    bool used[37]{};
    for (int i=0;i<4;++i) {
        int kind;
        do { kind=rng.Crt()%36+1; } while (used[kind]);
        used[kind]=true;
        int population=7500;
        for (int j=0;j<3;++j) population=std::min(population,rng.Crt()%7400+100);
        int jobs=population/(rng.Crt()%3+1);
        if (i==0 && map.misc[913*4+3]) kind=population=jobs=0;
        Word(map,438+4*i,kind);
        Word(map,439+4*i,population);
        Word(map,440+4*i,jobs);
    }
    constexpr int dates[]={1940,1950,1980,1970,2020,2050,1920,1920,1910,1900,1925,1980,1990,2040,2090,2140,2190};
    for (int i=0;i<17;++i) {
        int date=dates[i]+rng.Crt()%20;
        Word(map,462+i,date<year?0:date);
    }
    Word(map,1019,3);
    Census(map);
}

std::unique_ptr<CityModel> GenerateMap(const Landscape& p,unsigned seed)
{
    if (unsigned(p.hills)>47 || unsigned(p.water)>47 || unsigned(p.trees)>47) return {};
    auto result=std::make_unique<CityModel>();
    auto& map=*result;
    map.xund.emplace(); map.xtxt.emplace(); map.xlab.emplace();
    map.xmic.emplace(); map.xthg.emplace(); map.xtrf.emplace();
    map.xplt.emplace(); map.xval.emplace(); map.xcrm.emplace();
    map.xplc.emplace(); map.xfir.emplace(); map.xpop.emplace(); map.xrog.emplace();
    Word(map,0,0x122); Word(map,5,20000); Word(map,3,1900); Word(map,7,1);
    Word(map,1019,1); Word(map,1020,1); Word(map,1028,0x4040);
    Word(map,1029,2); Word(map,1030,64); Word(map,1031,64);
    int sea=std::max((p.water+4)/8,p.coast||p.river?4:0);
    Word(map,912,sea); Word(map,913,p.coast); Word(map,914,p.river);
    Random rng({seed,seed,1});
    auto& h=map.altm;
    // 0040C1BE / 0043A835 / 0043A8CD. Subdivide the anchor lattice.
    for (int x=0;x<128;x+=16) for (int y=0;y<128;y+=16)
        h[x*128+y]=static_cast<std::uint16_t>(1+rng.Crt()%(p.hills+11));
    auto sample=[&](int x,int y)->int {
        return Inside(x,y)?h[x*128+y]:x>=128 && p.coast?0:p.hills+10;
    };
    for (int s=8;s;s/=2) for (int x=0;x<128;x+=s) for (int y=0;y<128;y+=s) {
        int a=x&s,b=y&s;
        if (!a && !b) continue;
        int mean=(sample(x-a,y-b)+sample(x-a,y+b)+sample(x+a,y-b)+sample(x+a,y+b))/4;
        h[x*128+y]=static_cast<std::uint16_t>(std::max(1,mean+rng.Crt()%s));
    }
    if (p.coast) {
        int width=10+rng.Game(10);
        for (int y=0;y<128;++y) {
            for (int x=128-width;x<128;++x) {
                h[x*128+y]=static_cast<std::uint16_t>(sea-3+(x==128-width));
                map.xbit[x*128+y]=1;
            }
            int goal=rng.Game(30);
            width+=(goal>width)-(goal<width);
        }
    }
    if (p.river) {
        int y=64,drift=rng.Game(3)-1;
        for (int x=127;x>=0;--x) {
            for (int j=-4;j<=4;++j)
                h[x*128+y+j]=static_cast<std::uint16_t>(sea-3+(std::abs(j)==4));
            if (!rng.Game(8)) drift=rng.Game(3)-1;
            y=std::clamp(y+drift+rng.Game(3)-1,5,122);
        }
    }
    for (int pass=0;pass<3;++pass) {
        auto old=h;
        for (int i=0;i<16384;++i) {
            int sum=0;
            for (int d=0;d<4;++d) {
                int x=i/128+dx[d],y=i%128+dy[d];
                sum+=Inside(x,y)?old[x*128+y]:old[i];
            }
            int level=(old[i]+sum/4)/2;
            if (pass==1) {
                level=(level+3)/2;
                if (level>=4) level=std::max(4,level-4);
            }
            h[i]=static_cast<std::uint16_t>(std::min(31,level));
        }
    }
    Grade(map);
    if (!Surface(map)) return {};
    for (int i=0;i<p.trees*p.trees/2;++i) {
        // 0043A69A scatters clustered trees using triangular offsets.
        int x=rng.Crt()%128,y=rng.Crt()%128;
        for (int n=rng.Crt()%64;n>0;--n) {
            int a=x+rng.Crt()%5;
            a-=rng.Crt()%5;
            int b=y+rng.Crt()%5;
            b-=rng.Crt()%5;
            if (!Inside(a,b) || (map.xbit[a*128+b]&4)) continue;
            auto& tree=map.xbld[a*128+b];
            tree=static_cast<std::uint8_t>(tree<6?6+rng.Crt()%2:tree<11?tree+1:11+rng.Crt()%2);
        }
    }
    // 0043AF56 spreads salinity into adjacent shallow water.
    if (p.coast) for (int pass=0;pass<4;++pass) {
        for (int y=1;y<128;++y) for (int x=1;x<128;++x) {
            int i=x*128+y;
            if ((map.xbit[i]&5)!=5) continue;
            if (map.xbit[i-1]&4) map.xbit[i-1]|=1;
            if (map.xbit[i-128]&4) map.xbit[i-128]|=1;
        }
    }
    for (int i=0;i<p.water/4;++i) {
        int length=rng.Crt()%128+50,y=rng.Crt()%128,x=rng.Crt()%128;
        Stream(map,x,y,length,rng);
    }
    if (!Surface(map)) return {};
    Census(map);
    return result;
}

bool PaintMap(CityModel& map,MapBrush brush,int x,int y,int target,unsigned seed)
{
    if (!Inside(x,y) || map.misc[7]!=0 || Sea(map)>31) return false;
    Random rng({seed,seed,1});
    int i=x*128+y,level=Ground(map,i);
    switch (brush) {
    case MapBrush::Tree: case MapBrush::Forest:
        if (!Forest(map,x,y,rng,brush==MapBrush::Tree?0:3)) return false;
        break;
    case MapBrush::SeaUp: case MapBrush::SeaDown: {
        int sea=Sea(map)+(brush==MapBrush::SeaUp?1:-1);
        if (unsigned(sea)>31) return false;
        Word(map,912,sea);
        break;
    }
    case MapBrush::Water: case MapBrush::Stream:
        if (!Stream(map,x,y,brush==MapBrush::Water?1:50+rng.Crt()%128,rng)) return false;
        break;
    default:
        if (brush==MapBrush::Raise) target=level+1;
        if (brush==MapBrush::Lower) target=level-1;
        if (unsigned(target)>31 || (level==target && !(map.xbit[i]&4))) return false;
        map.xter[i]=map.xbit[i]=map.xbld[i]=0;
        map.altm[i]=static_cast<std::uint16_t>(target);
        if (target>level) {
            for (int k=0;k<16384;++k) {
                int floor=target-std::abs(k/128-x)-std::abs(k%128-y);
                if (Ground(map,k)<floor) map.altm[k]=static_cast<std::uint16_t>(floor);
            }
        } else Grade(map);
        break;
    }
    if (brush!=MapBrush::Tree && brush!=MapBrush::Forest && !Surface(map)) return false;
    Census(map);
    return true;
}
}
