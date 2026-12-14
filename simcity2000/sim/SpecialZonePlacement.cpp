#include "sim/SpecialZonePlacement.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/DirtyRedraw.h"
#include "sim/BuildingEdits.h"
#include "sim/UndergroundEdits.h"
#include "sim/Growth.h"
#include "sim/MapLayers.h"
#include <memory>
namespace sc2k::sim {
namespace {
int Word(int value){const unsigned raw=static_cast<unsigned>(value)&65535u;return raw<32768?int(raw):int(raw)-65536;}
struct Placement
{
    CityModel& city;SimulationState& state;DirtyRedrawRuntime& runtime;
    const TileDirtyEnvironment& environment;const SpecialZoneResources& resources;
    SpecialZoneInput input;TileDirtyEffects effects{};std::string& error;bool accepted=false;
    bool Fail(const char* message){error=message;return false;}
    bool Index(int x,int y,std::size_t& index){const auto i=TileIndex(x,y);if(!i)return Fail("Special-zone placement reached an unowned map coordinate");index=*i;return true;}
    bool Write(int x,int y,int building){return ReplaceBuildingTile(city,state,static_cast<std::int16_t>(x),static_cast<std::int16_t>(y),static_cast<std::int16_t>(building),error);}
    bool Preclear(int x,int y){std::size_t i;if(!Index(x,y,i))return false;const auto id=city.xbld[i];if(id<=0xc5)return true;
        if(id>=0xdb&&id<=0xea){if(!Write(x,y,0))return false;city.xbit[i]&=0x3f;city.xzon[i]&=15;return true;}
        x&=~1;y&=~1;
        for(int dx=0;dx<2;++dx)for(int dy=0;dy<2;++dy){if(!Write(x+dx,y+dy,0))return false;const auto j=(x+dx)*128+y+dy;city.xbit[j]&=0x3f;city.xzon[j]&=15;}
        return true;
    }
    bool Corners(int x,int y,int half){
        if(!resources.corners||state.controls.rotation>=4)return Fail("Special-zone corners require markers and rotation0..3");
        const int offsets[][2]={{0,0},{half,0},{half,half},{0,half}};
        for(unsigned j=0;j<4;++j){const auto i=(x+offsets[j][0])*128+y+offsets[j][1];city.xzon[i]=static_cast<std::uint8_t>((city.xzon[i]&15)|((*resources.corners)[state.controls.rotation*4+j]&255));}
        return true;
    }
    void Restore(int x,int y){const auto i=x*128+y;city.xzon[i]=static_cast<std::uint8_t>((city.xzon[i]&0xf0)|(input.zone&15));if(input.zone==7)city.xbit[i]&=15;}
    bool Child(int x,int y,int size){
        // Only the E0/E1..E8/EA/EE..F2/F6 subset reached by0042C393.
        for(int dx=0;dx<size;++dx)for(int dy=0;dy<size;++dy){const int px=x+dx,py=y+dy;
            if(px<(size==1?0:1)||py<(size==1?0:1)||px>(size==1?127:126)||py>(size==1?127:126))return true;
            const auto i=px*128+py;const auto b=city.xbld[i];
            if(b>0x1c||b==5||b==13||(city.xzon[i]&15)==7||city.xter[i]!=0||(city.xbit[i]&4))return true;
        }
        if(!resources.rules)return Fail("Special-zone placement requires metadata-kind rules");
        if(resources.rules->metadataKinds[input.building-0xc6]!=0)return Fail("Special-zone metadata allocation is outside the reached zero-kind subset");
        for(int dx=0;dx<size;++dx)for(int dy=0;dy<size;++dy){const auto i=(x+dx)*128+y+dy;city.xbit[i]=static_cast<std::uint8_t>((city.xbit[i]&31)|0xe0);if(!Write(x+dx,y+dy,input.building))return false;city.xzon[i]=0;}
        if(size==1)city.xzon[x*128+y]|=0xf0;else if(!Corners(x,y,size-1))return false;
        if(!resources.tiles||!resources.metrics)return Fail("Special-zone placement requires dirty geometry resources");
        auto env=environment;env.rotation=state.controls.rotation;TileDirtyEffects dirty;
        if(!UpdateTileDirtyRegion(city,static_cast<std::int16_t>(x),static_cast<std::int16_t>(y+size-1),runtime,env,*resources.tiles,resources.entities,*resources.metrics,dirty,error))return false;
        effects.activeInvalidations+=dirty.activeInvalidations;return true;
    }
    bool Runway(){int x=input.x,y=input.y,dx=0,dy=0;
        if((static_cast<std::uint16_t>(state.buildingTileCounts[0xdd])&1)==0){if((x&1)==0){if((y&1)==0)return true;dx=1;}else dy=1;}
        else{if((y&1)==0){if((x&1)==0)return true;dy=1;}else dx=1;}
        int px=x,py=y,count=0;
        while(count<5){const auto i=TileIndex(px,py);if(!i||(city.xzon[*i]&15)!=input.zone)return true;const auto b=city.xbld[*i];if(b!=0xdd&&b!=0xde)++count;px=Word(px+dx);py=Word(py+dy);}
        const bool orientation=(dx!=0)!=bool(state.controls.rotation&1);count=0;
        while(count<5){std::size_t i;if(!Index(x,y,i))return false;const auto b=city.xbld[i];
            if(b==0xdd||b==0xde){if(b==0xdd&&orientation!=bool(city.xbit[i]&2)){
                    if(!Write(x,y,0xde))return false;city.xzon[i]|=0xf0;if(input.zone!=7)city.xbit[i]|=0xc0;city.xbit[i]&=0xfd;}
            }else{if(b>12&&!Preclear(x,y))return false;if(!Write(x,y,0xdd))return false;city.xzon[i]|=0xf0;if(input.zone!=7)city.xbit[i]|=0xc0;if(orientation)city.xbit[i]|=2;++count;}
            x=Word(x+dx);y=Word(y+dy);
        }
        accepted=true;return true;
    }
    bool Pier(){if(!resources.rules)return Fail("Pier placement requires direction rules");int direction=-1;
        for(unsigned j=0;j<4;++j){const auto i=TileIndex(Word(input.x+resources.rules->pierDx[j]),Word(input.y+resources.rules->pierDy[j]));if(i&&(city.xbit[*i]&4)){direction=j;break;}}
        if(direction<0)return true;const int dx=resources.rules->pierDx[direction],dy=resources.rules->pierDy[direction];
        if((dy!=0&&(input.x&1))||(dx!=0&&(input.y&1)))return true;
        int x=input.x,y=input.y;std::size_t i=0;
        for(unsigned j=0;j<5;++j){x=Word(x+dx);y=Word(y+dy);const auto p=TileIndex(x,y);if(!p||(city.xbit[*p]&4)==0||city.xbld[*p]!=0)return true;i=*p;}
        const unsigned altitude=city.altm[i];if(((altitude&0x3e0)>>5)<(altitude&31)+2)return true;
        if(!Index(input.x,input.y,i))return false;if(city.xbld[i]>12&&!Preclear(input.x,input.y))return false;
        if(!Child(input.x,input.y,1))return false;Restore(input.x,input.y);
        const bool orientation=(dx!=0)!=bool(state.controls.rotation&1);x=input.x;y=input.y;
        for(unsigned j=0;j<4;++j){x=Word(x+dx);y=Word(y+dy);if(!Write(x,y,0xdf))return false;const auto index=x*128+y;city.xzon[index]|=0xf0;if(orientation)city.xbit[index]|=2;}
        accepted=true;return true;
    }
    bool Block(){const int x=input.x&~1,y=input.y&~1;std::size_t i;if(!Index(x,y,i))return false;const auto old=city.xbld[i];if(old>0xea)return true;
        constexpr int offsets[][2]={{0,0},{1,0},{0,1},{1,1}};
        for(const auto& o:offsets){std::size_t j;if(!Index(x+o[0],y+o[1],j))return false;const auto b=city.xbld[j];if(b==0xdd||b==0xde||b==0xe0)return true;}
        for(const auto& o:offsets){const auto j=(x+o[0])*128+y+o[1];if((city.xzon[j]&15)!=input.zone)return true;}
        if(old>12&&!Preclear(x,y))return false;
        for(unsigned j=1;j<4;++j){const auto px=x+offsets[j][0],py=y+offsets[j][1];if(city.xbld[px*128+py]>12&&!Preclear(px,py))return false;}
        if(!Child(x,y,2))return false;for(const auto& o:offsets)Restore(x+o[0],y+o[1]);accepted=true;return true;
    }
    bool Base(){int x=input.x,y=input.y;std::size_t i;
        for(unsigned j=0;j<2;++j){if(!Index(Word(x-1),input.y,i))return false;if((city.xzon[i]&15)==input.zone)x=Word(x-1);}
        for(unsigned j=0;j<2;++j){if(!Index(x,Word(y-1),i))return false;if((city.xzon[i]&15)==input.zone)y=Word(y-1);}
        for(int dx=0;dx<3;++dx)for(int dy=0;dy<3;++dy){const int px=Word(x+dx),py=Word(y+dy);if(!Write(px,py,0xf9))return false;if(!ReplaceUndergroundTile(city,state,static_cast<std::int16_t>(px),static_cast<std::int16_t>(py),0x22,error))return false;}
        if(!Corners(x,y,2))return false;accepted=true;return true;
    }
    bool Run(){if(input.zone!=7&&!HasGrowthPowerAccess(city,input.x,input.y))return true;
        switch(input.building){case 0xdd:return Runway();case 0xe0:return Pier();
        case 0xe1:case 0xe2:case 0xe3:case 0xe4:case 0xe5:case 0xe6:case 0xe7:case 0xe8:case 0xea:{std::size_t i;if(!Index(input.x,input.y,i))return false;if(city.xbld[i]<13){if(!Child(input.x,input.y,1))return false;Restore(input.x,input.y);}accepted=true;return true;}
        case 0xee:case 0xef:case 0xf0:case 0xf1:case 0xf2:case 0xf6:return Block();case 0xf9:return Base();default:accepted=true;return true;}
    }
};
}
bool PlaceSpecialZoneBuilding(CityModel& city,SimulationState& state,DirtyRedrawRuntime& runtime,
    SpecialZoneInput input,const TileDirtyEnvironment& environment,const SpecialZoneResources& resources,
    bool& accepted,TileDirtyEffects& effects,std::string& error)
{
    error.clear();auto nextCity=std::make_unique<CityModel>(city);auto nextState=std::make_unique<SimulationState>(state);auto nextRuntime=runtime;
    Placement next{*nextCity,*nextState,nextRuntime,environment,resources,input,{},error};if(!next.Run())return false;
    city=std::move(*nextCity);state=std::move(*nextState);runtime=nextRuntime;accepted=next.accepted;effects=next.effects;return true;
}
}
