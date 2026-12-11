#include "sim/MapLabel.h"
#include <algorithm>
namespace sc2k::sim {
bool InitializeNeighbourNames(const std::array<std::uint16_t,4>& kinds,
    const std::optional<NeighbourNameResources>& resources,
    NeighbourNameRecords& names,std::string& error)
{
    auto candidate=names;
    for(std::size_t side=0;side<kinds.size();++side){
        std::string text="Ocean";
        if(kinds[side]!=0){
            if(!resources){error="Neighbor name resources are unavailable";return false;}
            const auto kind=kinds[side]<0x8000?static_cast<std::int32_t>(kinds[side]):
                static_cast<std::int32_t>(kinds[side])-0x10000;
            const auto id=static_cast<std::uint32_t>(kind+0x223);
            const auto found=resources->find(id);
            text=found==resources->end()?std::string{}:found->second;
        }
        const auto nul=text.find('\0');
        const auto length=nul==std::string::npos?text.size():nul;
        if(length>=candidate[side].size()){
            error="Neighbor resource name exceeds its32-byte runtime slot";return false;
        }
        std::copy_n(text.begin(),length,candidate[side].begin());
        candidate[side][length]=0;
    }
    names=candidate;error.clear();return true;
}
bool PrepareMapLabel(MapLabelRecords& labels,int x,int y,std::uint8_t marker,
    const MapLabelEnvironment& environment,MapLabelEffects& effects,std::string& error)
{
    if(x<0||x>=128||y<0||y>=128){error="Label preparation requires valid map coordinates";return false;}
    MapLabelEffects output;
    if(environment.enabled==0||marker==0||(marker>=51&&marker!=250)){
        effects=output;error.clear();return true;
    }
    auto record=labels[marker];
    if(marker==250){
        int side=0,segment=0;bool border=false;
        if(y<2){side=3;segment=x;border=true;}
        if(x>125){side=0;segment=y;border=true;}
        if(y>125){side=1;segment=127-x;border=true;}
        if(x<2){side=2;segment=127-y;border=true;}
        if(!border){error="Interior neighbor marker has no initialized native segment";return false;}
        if(!environment.names){error="Neighbor label names are unavailable";return false;}
        const auto& name=(*environment.names)[(environment.rotation+side)&3];
        const auto end=std::find(name.begin(),name.end(),0);
        if(end==name.end()){error="Neighbor label name is not terminated within32 bytes";return false;}
        const auto length=std::min<std::size_t>(20,static_cast<std::size_t>(end-name.begin()));
        std::copy_n(name.begin(),length,record.begin());
        record[length]=' ';record[length+1]=static_cast<std::uint8_t>('5'+segment%5);record[length+2]=0;
    }
    const auto end=std::find(record.begin(),record.end(),0);
    if(end==record.end()){error="Map label is not terminated within its25-byte record";return false;}
    MapLabelText text;text.length=static_cast<std::uint8_t>(end-record.begin());
    std::copy(record.begin(),end+1,text.bytes.begin());output.draw=text;
    if(marker==250)labels[marker]=record;
    effects=output;error.clear();return true;
}
}
