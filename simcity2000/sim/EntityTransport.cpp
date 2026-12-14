#include "sim/EntityTransport.h"
#include "sim/Random.h"
#include "sim/MapLayers.h"
#include <memory>
namespace sc2k::sim {
namespace {
int Word(int value){const auto raw=static_cast<std::uint16_t>(value);return raw<32768?int(raw):int(raw)-65536;}
bool Fail(std::string& error,const char* message){error=message;return false;}
}
bool CanEntityUseTransport(const CityModel& city,std::int16_t x,std::int16_t y,
    std::int16_t kind,bool& usable,std::string& error)
{
    error.clear();const auto index=TileIndex(x,y);if(!index){usable=false;return true;}
    if(!city.xtxt)return Fail(error,"Entity transport requires retained XTXT");
    if((*city.xtxt)[*index]>=201){usable=false;return true;}
    const auto b=city.xbld[*index];
    if(kind==10){usable=(b>=0x2c&&b<=0x3e)||(b>=0x45&&b<=0x48)||(b>=0x6c&&b<=0x6f)||b==0x4d||b==0x4e||b==0x5a||b==0x5b;return true;}
    if(!city.xund)return Fail(error,"Entity transport requires retained XUND");
    const auto u=(*city.xund)[*index];usable=(u>=1&&u<=15)||u==0x23||u==0x1f||u==0x20||u==0x22||(b>=0x6c&&b<=0x70);return true;
}
bool FindEntityTransportDirection(const CityModel& city,Random& random,
    std::int16_t x,std::int16_t y,std::int16_t direction,std::int16_t kind,
    const EntityTransportTables* tables,std::int16_t& result,std::string& error)
{
    error.clear();Random next(random.State());const auto order=next.Game(2);
    if(!tables)return Fail(error,"Entity route search requires direction rules");
    const auto& choices=order==0?tables->routeOrderB:tables->routeOrderA;std::int16_t selected=-1;
    for(unsigned i=0;i<4;++i){const unsigned d=(int(direction)+choices[i])&3;const int a=Word(int(x)+tables->routeDx[d]),b=Word(int(y)+tables->routeDy[d]);
        if(a<0||a>=128||b<0||b>=128)continue;bool usable;
        if(!CanEntityUseTransport(city,static_cast<std::int16_t>(a),static_cast<std::int16_t>(b),kind,usable,error))return false;
        if(usable){selected=static_cast<std::int16_t>(d);break;}}
    random=next;result=selected;return true;
}
namespace {
struct Operation
{
    std::unique_ptr<CityModel> city;EntityCreationRuntime vehicles;Random random;
    const EntityTransportTables* tables;std::string& error;
    Operation(const CityModel& c,const EntityCreationRuntime& v,const Random& r,const EntityTransportTables* t,std::string& e):city(std::make_unique<CityModel>(c)),vehicles(v),random(r.State()),tables(t),error(e){error.clear();}
    void Commit(CityModel& c,EntityCreationRuntime& v,Random& r){c.xthg=std::move(city->xthg);c.xtxt=std::move(city->xtxt);v.ferries=vehicles.ferries;v.trains=vehicles.trains;r=random;}
    bool Ferry(std::int16_t x,std::int16_t y){
        if(!city->xthg)return Fail(error,"Ferry creation requires retained XTHG");
        const auto slot=FindFreeEntitySlot(*city->xthg);if(slot==0)return true;
        const auto index=TileIndex(x,y);if(!index)return Fail(error,"Ferry creation reached unowned coordinates");
        if(city->xbld[*index]!=0)return true;if(!city->xtxt)return Fail(error,"Ferry creation requires retained XTXT");
        if((*city->xtxt)[*index]!=0)return true;auto* r=city->xthg->data()+slot*12;r[0]=9;r[1]=static_cast<std::uint8_t>(random.Feedback(3));
        r[3]=static_cast<std::uint8_t>(x);r[4]=static_cast<std::uint8_t>(y);r[6]=r[7]=4;r[5]=r[10]=r[2]=0;
        (*city->xtxt)[*index]=static_cast<std::uint8_t>(int(slot)-0x37);++vehicles.ferries;return true;
    }
    bool FerriesNear(std::int16_t x,std::int16_t y){
        if(Word(vehicles.ferries)>=4)return true;if(!tables)return Fail(error,"Ferry neighbors require direction rules");
        for(unsigned d=0;d<4;++d){const int a=Word(int(x)+tables->ferryDx[d]),b=Word(int(y)+tables->ferryDy[d]);const auto index=TileIndex(a,b);
            if(!index||(city->xbit[*index]&4)==0)continue;if(!city->xtxt)return Fail(error,"Ferry neighbors require retained XTXT");
            if((*city->xtxt)[*index]==0&&!Ferry(static_cast<std::int16_t>(a),static_cast<std::int16_t>(b)))return false;}
        return true;
    }
    bool Train(std::int16_t x,std::int16_t y,bool& created){
        created=false;if(Word(vehicles.trains)>=5||x<2||x>=125||y<2||y>=125)return true;
        const auto index=x*128+y;const auto b=city->xbld[index];if(b<0x2c||b>0x35)return true;
        if(!city->xtxt)return Fail(error,"Train creation requires retained XTXT");if((*city->xtxt)[index]!=0)return true;
        const auto initial=random.Feedback(4);std::int16_t direction;
        if(!FindEntityTransportDirection(*city,random,x,y,static_cast<std::int16_t>(initial),10,tables,direction,error))return false;
        if(direction<0)return true;if(!city->xthg)return Fail(error,"Train creation requires retained XTHG");
        const auto first=FindFreeEntitySlot(*city->xthg);(*city->xthg)[first*12]=10;
        const auto second=FindFreeEntitySlot(*city->xthg);(*city->xthg)[second*12]=11;
        const auto third=FindFreeEntitySlot(*city->xthg);(*city->xthg)[third*12]=11;
        auto* a=city->xthg->data()+first*12;auto* c=city->xthg->data()+second*12;auto* d=city->xthg->data()+third*12;
        a[1]=c[1]=d[1]=static_cast<std::uint8_t>(direction);a[3]=c[3]=d[3]=static_cast<std::uint8_t>(x);a[4]=c[4]=d[4]=static_cast<std::uint8_t>(y);
        a[6]=static_cast<std::uint8_t>(int(x)+tables->trainStepDx[direction]);c[6]=d[6]=static_cast<std::uint8_t>(x);
        a[7]=static_cast<std::uint8_t>(int(y)+tables->trainStepDy[direction]);c[7]=d[7]=static_cast<std::uint8_t>(y);
        a[5]=c[5]=d[5]=0;a[10]=(*city->xtxt)[index];c[10]=d[10]=0;a[2]=static_cast<std::uint8_t>(second);c[2]=static_cast<std::uint8_t>(third);
        (*city->xtxt)[index]=static_cast<std::uint8_t>(int(first)-0x37);++vehicles.trains;created=true;return true;
    }
    bool TrainNear(std::int16_t x,std::int16_t y){
        if(!tables)return Fail(error,"Train neighbors require direction rules");
        for(unsigned d=0;d<4;++d){const int a=Word(int(x)+tables->trainDx[d]),b=Word(int(y)+tables->trainDy[d]);if(!TileIndex(a,b))continue;bool created;
            if(!Train(static_cast<std::int16_t>(a),static_cast<std::int16_t>(b),created))return false;if(created)break;}
        return true;
    }
};
}
bool CreateFerry(CityModel& city,EntityCreationRuntime& vehicles,Random& random,std::int16_t x,std::int16_t y,std::string& error)
{Operation op(city,vehicles,random,nullptr,error);if(!op.Ferry(x,y))return false;op.Commit(city,vehicles,random);return true;}
bool CreateFerriesNear(CityModel& city,EntityCreationRuntime& vehicles,Random& random,std::int16_t x,std::int16_t y,const EntityTransportTables* tables,std::string& error)
{Operation op(city,vehicles,random,tables,error);if(!op.FerriesNear(x,y))return false;op.Commit(city,vehicles,random);return true;}
bool CreateTrain(CityModel& city,EntityCreationRuntime& vehicles,Random& random,std::int16_t x,std::int16_t y,const EntityTransportTables* tables,bool& created,std::string& error)
{Operation op(city,vehicles,random,tables,error);bool result;if(!op.Train(x,y,result))return false;op.Commit(city,vehicles,random);created=result;return true;}
bool CreateTrainNear(CityModel& city,EntityCreationRuntime& vehicles,Random& random,std::int16_t x,std::int16_t y,const EntityTransportTables* tables,std::string& error)
{Operation op(city,vehicles,random,tables,error);if(!op.TrainNear(x,y))return false;op.Commit(city,vehicles,random);return true;}
}
