#include "sim/SpriteMetrics.h"
#include "sim/CityModel.h"
#include "sim/Random.h"
#include "sim/EntitySprite.h"
#include "data/SpriteBank.h"
#include <array>
#include <cstdio>
#include <filesystem>
#include <memory>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL metrics:%d: %s\n",__LINE__,#c);return 1;}}while(0)
using namespace sc2k;
using Banks=std::array<data::SpriteBankResult,3>;
unsigned Input(const Banks& banks)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n,bool big){for(unsigned i=0;i<n;++i)h=(h^((v>>((big?n-1-i:i)*8))&255))*16777619u;};
    for(const auto& bank:banks){add(static_cast<unsigned>(bank.sprites.size()),2,false);for(const auto& s:bank.sprites){add(s.id,2,true);add(static_cast<unsigned>(s.compressedOffset),4,true);add(s.height,2,true);add(s.width,2,true);}}return h;
}
unsigned Output(const std::vector<sim::MarkerSpriteMetrics>& metrics)
{
    unsigned h=2166136261u;for(const auto& m:metrics){h=(h^static_cast<unsigned>(m.present))*16777619u;for(auto v:{m.present?m.height:0,m.present?m.width:0})for(unsigned i=0;i<2;++i)h=(h^((v>>(i*8))&255))*16777619u;}return h;
}
Banks Synthetic()
{
    Banks banks;for(auto& b:banks)b.ok=true;
    const auto add=[&](unsigned bank,unsigned id,unsigned offset,unsigned height,unsigned width){data::Sprite s;s.id=static_cast<std::uint16_t>(id);s.compressedOffset=offset;s.height=static_cast<int>(height);s.width=static_cast<int>(width);banks[bank].sprites.push_back(s);};
    add(0,7,0x12345678,0,0);add(0,0,0x89abcdef,65535,65535);add(0,7,0,4,5);add(0,1,0xaabbccdd,0,0);
    add(1,1499,1,1,2);add(1,7,0x80000000,6,7);add(2,500,0xfffffff0,8,9);add(2,7,0xffffffff,10,11);return banks;
}
int main()
{
    const unsigned inputExpected[]={0x2338527Cu,0x17D4633Fu,0x1D0540C6u,0x6CA15D49u,0x0E0D36C4u,0x46EF1DA4u,0x7F77879Du,0xB9BC1EBEu},expected[]={0x465E406Bu,0xE138CB7Au,0x373DB36Fu,0x8759BE8Au,0x5DC8440Bu,0x1850E11Bu,0x3E4A43B5u,0x58B9CF90u};
#ifdef SC2K_DEMO_DIR
    Banks original;const char* names[]={"SPECIAL.DAT","LARGE.DAT","SMALLMED.DAT"};
    for(unsigned i=0;i<3;++i){original[i]=data::SpriteBank::Load(std::filesystem::path(SC2K_DEMO_DIR)/names[i]);CHECK(original[i]);}
#endif
    for(unsigned c=0;c<8;++c){Banks banks;for(auto& b:banks)b.ok=true;
#ifdef SC2K_DEMO_DIR
        if(c<3)banks[c]=original[c];else if(c==3)banks=original;
#else
        if(c<4)continue;
#endif
        if(c==4)banks=Synthetic();if(c==5){banks=Synthetic();std::swap(banks[0],banks[2]);}
        if(c==7){banks[0].sprites.resize(32767);for(unsigned i=0;i<32767;++i){auto& sprite=banks[0].sprites[i];sprite.id=7;sprite.compressedOffset=i;sprite.height=static_cast<int>(i);sprite.width=65535-static_cast<int>(i);}}
        CHECK(Input(banks)==inputExpected[c]);std::vector<sim::MarkerSpriteMetrics> metrics;std::string error;
        CHECK(sim::BuildSpriteMetrics(banks[0],banks[1],banks[2],metrics,error));CHECK(error.empty()&&metrics.size()==1500);
        CHECK(Output(metrics)==expected[c]);CHECK(Input(banks)==inputExpected[c]);
        if(c==3){unsigned known=0;for(const auto& m:metrics)known+=m.present;CHECK(known==1448&&!metrics[0].present&&!metrics[500].present&&!metrics[1000].present);}
        if(c==7)CHECK(metrics[7].present&&metrics[7].height==32766&&metrics[7].width==32769);
        if(c==4){CHECK(metrics[0].present&&metrics[0].height==65535&&metrics[1].present&&metrics[1].height==0&&metrics[7].height==10);banks[2].sprites.back().height=99;CHECK(metrics[7].height==10);}
    }
    for(unsigned failure=0;failure<5;++failure){auto banks=Synthetic();if(failure==0)banks[1].ok=false;else if(failure==1)banks[2].sprites.back().id=1500;else if(failure==2)banks[2].sprites.back().width=-1;else if(failure==3)banks[2].sprites.back().height=65536;else banks[2].sprites.resize(32768);
        std::vector<sim::MarkerSpriteMetrics> metrics{{12,24,true}};const auto before=Output(metrics);std::string error;
        CHECK(!sim::BuildSpriteMetrics(banks[0],banks[1],banks[2],metrics,error));CHECK(!error.empty()&&metrics.size()==1&&Output(metrics)==before);
    }
    // Known zero dimensions and an unknown slot are distinct inputs.
    auto city=std::make_unique<sim::CityModel>();std::vector<sim::MarkerSpriteMetrics> absent(1500,sim::MarkerSpriteMetrics{12,24,false});
    sim::Random random({7,11,0x8000});sim::MarkerRectangle dirty{1,2,3,4};sim::MarkerSpriteEffects marker;marker.crtDraws=99;std::string error;
    CHECK(!sim::UpdateMarkerSprite(*city,random,0,0,0xfd,sim::MarkerSpriteEnvironment{0,0,0},absent,dirty,marker,error));
    CHECK(error.find("dimensions")!=std::string::npos&&random.State().crt==11&&marker.crtDraws==99&&dirty.left==1&&dirty.top==2&&dirty.right==3&&dirty.bottom==4);
    city->xthg.emplace();(*city->xthg)[0]=6;sim::EntitySpriteTables rules;rules.baseSprites[6]=10;rules.horizontalDivisor[0]=rules.verticalDivisor[0]=1;
    sim::EntitySpriteEnvironment env;sim::EntitySpriteEffects entity;entity.count=1;entity.crtDraws=99;unsigned shadow=0xa5a5a5a5;
    CHECK(!sim::UpdateEntitySprite(*city,random,0,0,0,env,rules,absent,shadow,entity,error));CHECK(error.find("dimensions")!=std::string::npos);
    CHECK(random.State().game==7&&random.State().crt==11&&random.State().feedback==0x8000&&shadow==0xa5a5a5a5&&entity.count==1&&entity.crtDraws==99);
    return 0;
}
