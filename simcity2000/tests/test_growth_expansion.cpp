#include "sim/Growth.h"
#include "sim/BuildingMutation.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include "growth_expansion_expected.h"
#include <cstdio>
#include <memory>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL growth expansion:%d profile%u: %s\n",__LINE__,profile,#c);return 1;}}while(0)
static_assert(sizeof(growthCandidateExpected)/sizeof(growthCandidateExpected[0])==1104);
struct CandidateFixture
{
    int x=17,y=29,id,alt=0xa5ad,actualZone=0xa3,height=13,zone=3,ceiling;
    explicit CandidateFixture(unsigned profile):id(profile%256),ceiling(profile/256%3==0?0x8c:profile/256%3==1?0xae:256)
    {
        if(profile>=768&&profile<1024){const auto j=profile-768;id=j*37&255;alt=j*913&65535;actualZone=j*11&255;ceiling=256;
            height=alt&31;zone=actualZone&15;
            switch(j%8){case 1:height+=32;break;case 2:height-=32;break;case 3:zone+=16;break;case 4:zone+=256;break;case 5:zone|=0x8000;break;case 6:++height;break;case 7:zone=(zone+1)&15;break;default:break;}
        }else if(profile>=1024){const int edges[]={-32768,-1,0,1,126,127,128,32767};const auto j=profile-1024;
            id=0x70;alt=0xf01f;actualZone=0x87;height=31;zone=7;ceiling=0x8c;
            if(profile<1088){x=edges[j%8];y=edges[j/8];}
            else{const int ceilings[]={-32768,-1,0,1,112,113,255,256,32767,140,174,100,50,2,3,4};ceiling=ceilings[profile-1088];}
        }
    }
};
struct ExpansionFixture
{
    std::unique_ptr<CityModel> city=std::make_unique<CityModel>();
    std::unique_ptr<SimulationState> state=std::make_unique<SimulationState>();
    int kind=0,x=17,y=29,cls=1;unsigned seed,zone=3,height=5;
    void Tile(int px,int py,int b=0,int z=3,int a=-1)
    {
        if(a==-1)a=0x8000|height;
        if(px>=0&&px<128&&py>=0&&py<128){const auto i=px*128+py;city->xbld[i]=static_cast<std::uint8_t>(b);city->xzon[i]=static_cast<std::uint8_t>(z);city->altm[i]=static_cast<std::uint16_t>(a);}
    }
    void OldBlock(int px,int py,int b,const CornerMarkers& corners)
    {
        for(int dx=0;dx<2;++dx)for(int dy=0;dy<2;++dy)Tile(px+dx,py-dy,b);
        const int offsets[][2]={{0,-1},{1,-1},{1,0},{0,0}};
        for(unsigned i=0;i<4;++i){const auto xx=px+offsets[i][0],yy=py+offsets[i][1];if(xx>=0&&xx<128&&yy>=0&&yy<128)city->xzon[xx*128+yy]=static_cast<std::uint8_t>(3|(corners[state->controls.rotation*4+i]&255));}
    }
    ExpansionFixture(unsigned profile,const CornerMarkers& corners)
    {
        const unsigned seeds[]={0,2,3,4,6,7};seed=seeds[profile%6];height=(profile*7+5)&31;state->controls.rotation=static_cast<std::uint16_t>(profile/64%4);
        city->xbld.fill(255);city->xzon.fill(0xa0);city->altm.fill(0xe01f);
        for(unsigned i=0;i<16384;++i)city->xbit[i]=static_cast<std::uint8_t>(i*19+profile*41);
        for(unsigned i=0;i<256;++i){const auto raw=i==0?0x8000u:i==5?0x7fffu:i==6?0xffffu:(0x7ff0u+i*257u)&65535u;state->buildingTileCounts[i]=static_cast<std::int16_t>(raw<32768u?int(raw):int(raw)-65536);}
        for(unsigned i=0;i<16;++i)state->census.sectorCounts[i]=static_cast<std::uint16_t>(0xffffu+i);
        if(profile<256){Tile(17,29,255,0xf7);const int offsets[][2]={{1,0},{1,1},{0,1},{1,-1},{0,-1},{-1,1},{-1,0},{-1,-1}};
            for(unsigned bit=0;bit<8;++bit)if(profile&(1u<<bit))Tile(17+offsets[bit][0],29+offsets[bit][1]);
        }else if(profile<384){const auto j=profile-256;const int edges[]={-1,0,1,2,124,125,126,127};x=edges[j%8];y=edges[j/8%8];cls=j<64?0:2;
        }else if(profile<512){const auto j=profile-384;kind=1;
            if(profile<448){const unsigned rotations[]={0,1,2,3,4,0x8000,0xffff,0x1234};state->controls.rotation=static_cast<std::uint16_t>(rotations[j/4%8]);}
            else{const int edges[]={0,1,2,17,29,125,126,127};x=edges[j%8];y=edges[j/8%8];}
            Tile(x,y,0x90,3|(0x10<<(j%4)));
        }else if(profile<832){cls=3;int choice,corner,road;
            if(profile<704){const auto j=profile-512;choice=j/48;corner=j/12%4;const int roads[]={0x22,0x23,0x24,0x25,0x26,0x27,0x28,0x29,0x2a,0x2b,0x2c,0xff};road=roads[j%12];}
            else if(profile<768){choice=(profile-704)%4;corner=0;road=0x23;}
            else{const auto j=profile-768;const int edges[]={0,1,2,17,124,125,126,127};x=edges[j%8];y=edges[j/8];choice=0;corner=0;road=0x23;}
            const int xx=x-(choice&1),yy=y+choice/2;Tile(x,y,255,7);
            const int ring[][2]={{0,0},{0,-1},{0,-2},{1,-2},{2,-2},{2,-1},{2,0},{1,0}};
            for(const auto& offset:ring)Tile(xx+offset[0],yy+offset[1]);
            if(profile>=704){OldBlock(xx,yy,0x90,corners);if(profile<768&&profile%2)OldBlock(xx+1,yy-1,0x94,corners);}
            if(profile>=768){if(xx>0&&yy<=126){corner=0;road=0x23;}else if(xx<125&&yy<127){corner=3;road=0x26;}else if(xx>0&&yy>2){corner=1;road=0x24;}else{corner=2;road=0x25;}}
            const int offsets[][2]={{-1,1},{-1,-3},{3,-3},{3,1}};Tile(xx+offsets[corner][0],yy+offsets[corner][1],road,0,0);
        }else if(profile<848){const int classes[]={-1,4,5,32767};x=-1;y=128;cls=classes[(profile-832)/4];}
        else{
            const int ring[][2]={{0,0},{0,-1},{0,-2},{1,-2},{2,-2},{2,-1},{2,0},{1,0}};
            if(profile<864){cls=3;const auto mask=profile-848;
                for(int px=x-1;px<x+3;++px)for(int py=y-2;py<y+2;++py)Tile(px,py);
                const int roads[][3]={{3,-3,0x25},{-2,-3,0x24},{3,2,0x26},{-2,2,0x23}};
                for(unsigned bit=0;bit<4;++bit)if(mask&(1u<<bit))Tile(x+roads[bit][0],y+roads[bit][1],roads[bit][2],0,0);
            }else{const auto j=profile-864;
                if(profile<880&&j<8){Tile(x,y,255,0xf7);for(const auto& o:std::array<std::array<int,2>,3>{{{1,0},{0,1},{1,1}}})Tile(x+o[0],y+o[1]);
                    const auto px=x+1,py=y;
                    switch(j){case 0:Tile(px,py,0x8b);break;case 1:Tile(px,py,0x8c);break;case 2:Tile(px,py,0,3,0x8000|((height+1)&31));break;case 3:Tile(px,py,0,4);break;case 4:Tile(px,py,0,0xf3);break;case 5:Tile(px,py,0,3,0xfc00|height);break;case 6:zone=0x103;break;case 7:zone=1;for(const auto& o:std::array<std::array<int,2>,3>{{{1,0},{0,1},{1,1}}})Tile(x+o[0],y+o[1],0,1);break;}
                }else{cls=3;Tile(x,y,255,7);for(const auto& o:ring)Tile(x+o[0],y+o[1]);Tile(x-1,y+1,0x23,0,0);
                    if(profile<880){const auto sub=j-8;OldBlock(x,y,0xad,corners);const auto px=x,py=y-1,index=px*128+py;
                        switch(sub){case 1:city->xbld[index]=0xae;break;case 2:city->altm[index]=static_cast<std::uint16_t>(0x8000|((height+1)&31));break;case 3:city->xzon[index]=(city->xzon[index]&0xf0)|4;break;case 4:city->xzon[index]=0xe3;break;case 5:city->altm[index]=static_cast<std::uint16_t>(0xfc00|height);break;case 6:zone=0x103;break;case 7:zone=1;for(int xx=x;xx<x+3;++xx)for(int yy=y-2;yy<=y;++yy)city->xzon[xx*128+yy]=(city->xzon[xx*128+yy]&0xf0)|1;break;default:break;}
                    }else if(profile<1072){const auto k=profile-880,slot=k/24,marker=k/6%4;state->controls.rotation=static_cast<std::uint16_t>(slot%4);seed=seeds[k%6];Tile(x+ring[slot][0],y+ring[slot][1],0x90,3|(0x10<<marker));}
                    else{const auto k=profile-1072;state->controls.rotation=static_cast<std::uint16_t>(k/6);seed=seeds[k%6];Tile(x,y,0x90,3|(0x10<<state->controls.rotation));Tile(x+2,y-2,0x94,3|(0x10<<((state->controls.rotation+2)&3)));}
                }
            }
        }
    }
};
unsigned Snapshot(const ExpansionFixture& f,const Random& random)
{
    unsigned hash=2166136261u;const auto add=[&](unsigned v,unsigned n){for(unsigned i=0;i<n;++i)hash=(hash^((v>>(8*i))&255))*16777619u;};
    for(const auto* field:{&f.city->xbld,&f.city->xbit,&f.city->xzon})for(auto v:*field)add(v,1);
    for(auto v:f.state->buildingTileCounts)add(static_cast<std::uint16_t>(v),2);for(auto v:f.state->census.sectorCounts)add(v,2);add(random.State().crt,4);return hash;
}
int main()
{
    auto city=std::make_unique<CityModel>();city->xbld.fill(255);city->xzon.fill(15);city->altm.fill(31);
    for(unsigned profile=0;profile<1104;++profile){
        CandidateFixture f(profile);const bool valid=f.x>=0&&f.x<128&&f.y>=0&&f.y<128;const auto index=valid?f.x*128+f.y:0;
        if(valid){city->xbld[index]=static_cast<std::uint8_t>(f.id);city->xzon[index]=static_cast<std::uint8_t>(f.actualZone);city->altm[index]=static_cast<std::uint16_t>(f.alt);}
        CHECK(IsGrowthExpansionCandidate(*city,static_cast<std::int16_t>(f.x),static_cast<std::int16_t>(f.y),static_cast<std::int16_t>(f.height),static_cast<std::uint16_t>(f.zone),static_cast<std::int16_t>(f.ceiling))==growthCandidateExpected[profile]);
        if(valid){city->xbld[index]=255;city->xzon[index]=15;city->altm[index]=31;}
    }
    for(unsigned profile=848;profile<863;++profile){
        const auto test=profile-848;CornerMarkers empty{};ExpansionFixture f(test==11?7:test>=12?512:0,empty);
        Random random({7,f.seed,9}),expected(random.State());std::string error;GrowthExpansionInput input{17,29,1,3};
        std::optional<GrowthBuildingTables> tables;std::optional<CornerMarkers> corners;bool success=test<3||test==8||test==9;unsigned draws=test==8||test==9?1:0;
        if(test==1)input.buildingClass=3;
        else if(test==2)input={-1,128,4,3};
        else if(test==3)input.x=-1;
        else if(test==4)input={128,29,3,3};
        else if(test==7)f.city->xzon[17*128+29]=3;
        if(test>=8){tables=GrowthBuildingTables{};tables->bases.fill(5);tables->variants.fill(1);}
        if(test==8){input={-1,128,0,3};f.state->controls.rotation=0xffff;}
        else if(test==9){input={1,1,2,3};f.state->controls.rotation=0xffff;}
        else if(test==10){input.buildingClass=0;tables.reset();}
        else if(test>=12){input.buildingClass=3;f.Tile(16,30,0x23,0,0);
            if(test==12)f.Tile(17,29,0x90,0xf3);
            else if(test==13){f.Tile(17,29,0x90,0x83);f.Tile(17,28,0x90,0x13);f.Tile(18,28,0x90,0x23);f.Tile(18,29,0x90,0x43);f.Tile(17,27,0x90,0xf3);}
        }
        for(unsigned i=0;i<draws;++i)expected.Crt();const auto saved=Snapshot(f,expected);const auto alt=f.city->altm;
        bool ok;
        if(test>=5&&test<=7)ok=SplitGrowthFootprint(*f.city,*f.state,random,test==5?-1:17,29,tables,error);
        else ok=ExpandGrowthBuilding(*f.city,*f.state,random,input,tables,corners,error);
        CHECK(ok==success);CHECK(ok?error.empty():!error.empty());CHECK(Snapshot(f,random)==saved);CHECK(f.city->altm==alt);
        CHECK(random.State().game==7&&random.State().feedback==9);
    }
    for(unsigned profile=863;profile<865;++profile){
        CornerMarkers empty{};ExpansionFixture f(profile==863?784:0,empty);GrowthBuildingTables rules;rules.bases.fill(5);rules.variants.fill(1);
        Random random({7,f.seed,9}),expected(random.State());std::string error;
        if(profile==863){f.Tile(0,2,0x90,0x83);f.Tile(0,1,0x90,0x13);f.Tile(1,1,0x90,0x23);f.Tile(1,2,0x90,0x43);
            CHECK(ExpandGrowthBuilding(*f.city,*f.state,random,{0,2,3,3},rules,std::nullopt,error));
            for(unsigned i=0;i<5;++i)expected.Crt();CHECK(f.city->xbld[2]==5&&f.city->xbld[2*128]==0);
        }else{f.Tile(17,29,0x90,0x83);f.state->controls.rotation=0xffff;
            CHECK(SplitGrowthFootprint(*f.city,*f.state,random,17,29,rules,error));for(unsigned i=0;i<4;++i)expected.Crt();
            CHECK(f.city->xbld[17*128+30]==5&&f.city->xbld[18*128+29]==5);
        }
        CHECK(error.empty()&&random.State().crt==expected.State().crt);CHECK(random.State().game==7&&random.State().feedback==9);
    }
    {unsigned profile=1104;CHECK(bool(OriginalGrowthBuildingTables())==bool(SC2K_EXPECT_BUILDING_TABLES));CHECK(bool(OriginalCornerMarkers())==bool(SC2K_EXPECT_BUILDING_TABLES));}
    if(!SC2K_EXPECT_BUILDING_TABLES)return 0;
    static_assert(sizeof(growthExpansionExpected)/sizeof(growthExpansionExpected[0])==1096);
    for(unsigned profile=0;profile<1096;++profile){
        const auto corners=OriginalCornerMarkers();ExpansionFixture f(profile,*corners);Random random({7,f.seed,9});std::string error;const auto alt=f.city->altm;
        const bool ok=f.kind==1?SplitGrowthFootprint(*f.city,*f.state,random,static_cast<std::int16_t>(f.x),static_cast<std::int16_t>(f.y),OriginalGrowthBuildingTables(),error):
            ExpandGrowthBuilding(*f.city,*f.state,random,{static_cast<std::int16_t>(f.x),static_cast<std::int16_t>(f.y),static_cast<std::int16_t>(f.cls),static_cast<std::uint16_t>(f.zone)},OriginalGrowthBuildingTables(),corners,error);
        CHECK(ok&&error.empty());CHECK(Snapshot(f,random)==growthExpansionExpected[profile].hash);CHECK(f.city->altm==alt);
        Random expected({7,f.seed,9});for(unsigned i=0;i<growthExpansionExpected[profile].draws;++i)expected.Crt();CHECK(random.State().crt==expected.State().crt);
        CHECK(random.State().game==7&&random.State().feedback==9);
    }
    return 0;
}
