#include "sim/SurfaceSprites.h"
#include "sim/CityModel.h"
#include "sim/Random.h"
#include "sim/ViewportTraversal.h"
#include <cstdio>
#include <memory>
#include <cstring>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL surface sprites:%d: %s\n",__LINE__,#c);return 1;}}while(0)
using namespace sc2k::sim;
EntitySpriteTables Tables()
{
    EntitySpriteTables t;for(unsigned i=0;i<17;++i)t.baseSprites[i]=static_cast<std::int16_t>(200+i*7);
    const unsigned flips[]={0,1,0xffff,0x12340002};for(unsigned i=0;i<8;++i){t.directionFrames[i]=static_cast<std::uint8_t>((i*3)%11);t.directionFlips[i]=flips[i%4];}
    t.defaultFrames={0,2,4,6};t.defaultFlips={0,1,0x8000,0xabcdef02};t.horizontalDivisor={4,2,1};t.verticalDivisor={8,4,2};
    for(unsigned i=0;i<25;++i)t.trainRoutes[i]=static_cast<std::uint8_t>(i%4==0?50:i%24);for(unsigned i=0;i<8;++i)t.trainAlternatives[i]=static_cast<std::uint8_t>((i*3)%24);
    for(unsigned i=0;i<24;++i){t.trainFrames[i]=static_cast<std::uint8_t>((i*5)%17);t.trainFlips[i]=static_cast<std::uint8_t>((i*3)%4);t.trainX[i]=static_cast<std::uint8_t>((i*7)%31);t.trainY[i]=static_cast<std::int16_t>(int(i)*7-80);}
    t.partOffsets={{{-17,23},{31,-41},{-13,19},{7,-11},{-29,37},{43,-47},{-5,17},{-23,31}}};return t;
}
void Fixture(unsigned c,CityModel& city,SurfaceSpriteEnvironment& env,RandomState& streams,std::vector<MarkerSpriteMetrics>& metrics)
{
    const unsigned z=c/4,v=c%4;env.entity.view={z,static_cast<std::int16_t>(v==3?32760:0),static_cast<std::int16_t>(v==3?-32760:0)};
    env.entity.trainDrawEnabled=1;env.entity.animationPhase=1;
    env.clip=v==3?MarkerRectangle{32000,-40000,33000,40000}:v==1||v==2?MarkerRectangle{-1,1000,1,1200}:MarkerRectangle{-1,-1000,1,1000};
    const unsigned crts[]={11,0xffffffff,0x80000000,1},feedback[]={1,0,0x8000,0xffff};streams={7,crts[v],static_cast<std::uint16_t>(feedback[v])};
    city.xtxt.emplace();city.xthg.emplace();const unsigned markers[]={0xfb,0xfd,0xc9,0xca,0xcb,0xf0,0xfc,0xfe,0xff,0xfa,0xc8,0xf1,0x32,0x33};
    for(unsigned i=1;i<=14;++i){const auto index=i*128+i;(*city.xtxt)[index]=static_cast<std::uint8_t>(markers[i-1]);city.altm[index]=static_cast<std::uint16_t>((i%4)*33);city.xter[index]=i%2?16:15;
        if(v==2&&(i==3||i==4))city.xbld[index]=112;if(v==3&&(i==2||i==8||i==9))city.xbit[index]=4;}
    const unsigned extra[][3]={{2,6,0xfd},{3,5,0xff},{2,8,0xcb}};
    for(const auto& r:extra){const auto index=r[0]*128+r[1];(*city.xtxt)[index]=static_cast<std::uint8_t>(r[2]);city.altm[index]=0xe3;city.xter[index]=16;}
    const unsigned records[][4]={{0,6,3,3},{1,5,4,4},{2,0,0,0},{39,15,6,6}};
    for(const auto& r:records){auto* p=city.xthg->data()+r[0]*12;p[0]=static_cast<std::uint8_t>(r[1]);p[1]=1;p[3]=static_cast<std::uint8_t>(r[2]);p[4]=static_cast<std::uint8_t>(r[3]);}
    metrics.resize(1500);for(unsigned i=0;i<1500;++i)metrics[i]={static_cast<std::uint16_t>(1+i%83),static_cast<std::uint16_t>(1+i%97)};
}
unsigned Output(const CityModel& city,RandomState streams,unsigned shadow,const MarkerRectangle& dirty,const SurfaceSpriteEffects& effects)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){for(unsigned i=0;i<n;++i)h=(h^((v>>(i*8))&255))*16777619u;};
    for(auto v:{streams.crt,static_cast<unsigned>(streams.feedback),shadow,effects.crtDraws,effects.feedbackDraws})add(v,4);
    for(auto v:{dirty.left,dirty.top,dirty.right,dirty.bottom})add(static_cast<unsigned>(v),4);
    for(auto v:*city.xtxt)add(v,1);add(static_cast<unsigned>(effects.requests.size()),4);
    for(const auto& r:effects.requests){add(r.kind==EntitySpriteKind::Shadow?1:0,1);add(r.sprite,2);add(static_cast<unsigned>(r.x),2);add(static_cast<unsigned>(r.y),2);add(r.flip,2);}return h;
}
unsigned Input(const CityModel& city,const SurfaceSpriteEnvironment& env,RandomState streams,const EntitySpriteTables& t,const std::vector<MarkerSpriteMetrics>& metrics)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){for(unsigned i=0;i<n;++i)h=(h^((v>>(i*8))&255))*16777619u;};
    add(env.entity.view.zoom,2);add(static_cast<unsigned>(env.entity.view.originX),2);add(static_cast<unsigned>(env.entity.view.originY),2);
    for(auto v:{env.clip.left,env.clip.top,env.clip.right,env.clip.bottom})add(static_cast<unsigned>(v),4);
    for(auto v:{streams.crt,static_cast<unsigned>(streams.feedback),0xa5a5a5a5u,env.entity.underground,env.entity.trainDrawEnabled,env.entity.animationPhase,env.labelsEnabled})add(v,4);
    for(auto v:city.altm)add(v,2);for(const auto* plane:{&city.xter,&city.xbld,&city.xbit,&*city.xtxt})for(auto v:*plane)add(v,1);for(auto v:*city.xthg)add(v,1);
    if(env.entity.underground!=0)for(auto v:*city.xund)add(v,1);
    for(auto v:t.baseSprites)add(v,2);for(auto v:t.minimumZoom)add(v,2);for(auto v:t.directionFrames)add(v,1);for(auto v:t.directionFlips)add(v,4);for(auto v:t.defaultFrames)add(v,1);for(auto v:t.defaultFlips)add(v,4);
    for(auto v:t.horizontalDivisor)add(v,1);for(auto v:t.verticalDivisor)add(v,1);for(auto v:t.trainRoutes)add(v,1);for(auto v:t.trainAlternatives)add(v,1);for(auto v:t.trainFrames)add(v,1);for(auto v:t.trainFlips)add(v,1);for(auto v:t.trainX)add(v,1);for(auto v:t.trainY)add(v,2);for(const auto& row:t.partOffsets)for(auto v:row)add(v,2);
    for(const auto& m:metrics){add(m.height,2);add(m.width,2);}return h;
}
unsigned TraversalOutput(const SurfaceTraversal& walk)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){for(unsigned i=0;i<n;++i)h=(h^((v>>(i*8))&255))*16777619u;};
    for(auto v:{walk.clip.left,walk.clip.top,walk.clip.right,walk.clip.bottom})add(static_cast<unsigned>(v),4);
    add(walk.diagonalYieldCalls,4);add(static_cast<unsigned>(walk.visits.size()),4);for(const auto& visit:walk.visits){add(visit.x,1);add(visit.y,1);}return h;
}
void UndergroundFixture(unsigned c,CityModel& city,SurfaceSpriteEnvironment& env,RandomState& streams,std::vector<MarkerSpriteMetrics>& metrics)
{
    unsigned z=0,v=0;
    if(c<12){Fixture(c,city,env,streams,metrics);z=c/4;v=c%4;if(v!=3)env.clip.left=-(8<<z)-1;}
    else if(c>=36){z=c-36;Fixture(z*4,city,env,streams,metrics);env.entity.view.originY=static_cast<std::int16_t>(32766-(1<<z));env.clip={-(8<<z)-1,32767,1,32767-(8<<z)};}
    else {z=(c-12)/8;const unsigned boundary=(c-12)%8;Fixture(z*4,city,env,streams,metrics);const int left=-(8<<z)-1;
        if(boundary<3)env.clip={left,(5<<z)+static_cast<int>(boundary)-1,1,1000};
        else if(boundary<6)env.clip={left,-1000,1,-(7<<z)+static_cast<int>(boundary)-4};
        else if(boundary==6)env.clip={(-2147483647-1),-1000,2147483647,1000};
        else env.clip={left,-1000,1,2147483647};
    }
    env.entity.underground=v==3?0x80000000u:2;city.xund.emplace();for(unsigned i=1;i<=14;++i)(*city.xund)[i*128+i]=static_cast<std::uint8_t>((i*3)%33);
    (*city.xtxt)[8*128+6]=0xfb;city.altm[8*128+6]=0x21;city.xter[8*128+6]=16;
}
int SurfaceTests()
{
    const unsigned expected[]={0x551044CDu,0x329DD7EFu,0xA522194Eu,0x90C57739u,0xF9303AA8u,0x329DD7EFu,0x402EF862u,0x60F9C49Au,0x303CFEC6u,0x329DD7EFu,0xA898919Eu,0x6453E43Au};
    const unsigned inputs[]={0xD3A1D882u,0x7C52046Eu,0x6B2123A2u,0x46467AF0u,0xAED14B41u,0x470A30E5u,0x17578569u,0x79B59D23u,0xDB273A20u,0x94347F30u,0xCA69A104u,0xEA5ABF1Eu};
    for(unsigned c=0;c<12;++c){auto candidate=std::make_unique<CityModel>();SurfaceSpriteEnvironment env;RandomState streams;std::vector<MarkerSpriteMetrics> metrics;Fixture(c,*candidate,env,streams,metrics);
        CHECK(Input(*candidate,env,streams,Tables(),metrics)==inputs[c]);
        Random random(streams);unsigned shadow=0xa5a5a5a5;MarkerRectangle dirty;SurfaceSpriteEffects effects;std::string error;
        CHECK(UpdateSurfaceSprites(*candidate,random,env,Tables(),metrics,shadow,dirty,effects,error));CHECK(error.empty());CHECK(random.State().game==7);
        CHECK(Output(*candidate,random.State(),shadow,dirty,effects)==expected[c]);}
    auto city=std::make_unique<CityModel>();SurfaceSpriteEnvironment env;RandomState streams;std::vector<MarkerSpriteMetrics> metrics;Fixture(0,*city,env,streams,metrics);
    Random random(streams);unsigned shadow=0xa5a5a5a5;MarkerRectangle dirty{1,2,3,4};SurfaceSpriteEffects effects;effects.crtDraws=99;effects.feedbackDraws=88;effects.requests.push_back({EntitySpriteKind::Sprite,777,12,13,14});std::string error;
    (*city->xthg)[39*12]=255;const auto before=Output(*city,random.State(),shadow,dirty,effects);
    CHECK(!UpdateSurfaceSprites(*city,random,env,Tables(),metrics,shadow,dirty,effects,error));CHECK(!error.empty());CHECK(Output(*city,random.State(),shadow,dirty,effects)==before);CHECK(random.State().game==7);
    (*city->xthg)[39*12]=15;metrics[269].present=false;const auto beforeEdge=Output(*city,random.State(),shadow,dirty,effects);
    CHECK(!UpdateSurfaceSprites(*city,random,env,Tables(),metrics,shadow,dirty,effects,error));CHECK(!error.empty());CHECK(Output(*city,random.State(),shadow,dirty,effects)==beforeEdge);
    metrics[269].present=true;env.labelsEnabled=1;
    CHECK(!UpdateSurfaceSprites(*city,random,env,Tables(),metrics,shadow,dirty,effects,error));CHECK(Output(*city,random.State(),shadow,dirty,effects)==beforeEdge);
    env.labelsEnabled=0;env.entity.underground=1;
    CHECK(!UpdateSurfaceSprites(*city,random,env,Tables(),metrics,shadow,dirty,effects,error));CHECK(Output(*city,random.State(),shadow,dirty,effects)==beforeEdge);
    env.entity.underground=0;
    CHECK(UpdateSurfaceSprites(*city,random,env,Tables(),metrics,shadow,dirty,effects,error));CHECK(error.empty());CHECK(Output(*city,random.State(),shadow,dirty,effects)==expected[0]);
    return 0;
}
int UndergroundTests()
{
    const unsigned expected[]={0x2C417F65u,0x3FE3FD34u,0x7D1587F8u,0xC9BA3726u,0xC0FBF8C5u,0x3FE3FD34u,0x7D1587F8u,0xC65B1CC9u,0x5FC85733u,0x3FE3FD34u,0x7D1587F8u,0x2F24400Bu,0x2C417F65u,0x2C417F65u,0x5095575Au,0x71275D96u,0xAC7644BDu,0x4A5D2F63u,0x71275D96u,0x71275D96u,0xC0FBF8C5u,0xC0FBF8C5u,0xF901F7EBu,0x71275D96u,0x1B3DAB00u,0x1B3DAB00u,0x71275D96u,0x71275D96u,0x5FC85733u,0x5FC85733u,0xB15D4F28u,0x71275D96u,0x08C33E49u,0x08C33E49u,0x71275D96u,0x71275D96u,0xDF39C75Cu,0x05EDB539u,0x8D87328Eu};
    const unsigned inputs[]={0x2DB97EF7u,0x0FAAFBE3u,0x1A8919A7u,0xB12622CFu,0xDAD815F4u,0x37593F98u,0x8550945Cu,0x8DB73F70u,0x202C5405u,0x37D9CDF5u,0xA7B4A379u,0xA8BB1A29u,0x631B9F0Du,0x70ECA262u,0x8EE4FC3Bu,0x34684431u,0xAADF0D36u,0x94F6FB1Bu,0xF1A2B054u,0x4348096Cu,0x672A9761u,0x6C765B8Cu,0x8D6BEE3Fu,0x28ABC699u,0xB86A6E28u,0x8B4B6143u,0x8EFE2BBFu,0x612184B7u,0xCAB32F76u,0xB684E583u,0x59858B10u,0xE95C5582u,0x7F8FE34Bu,0xA3759F30u,0xBCF19DE2u,0x324ED70Eu,0x7BE88942u,0xFAAFF552u,0x83314821u};
    const unsigned traversals[]={0x5EB3DAD0u,0x6137455Au,0x6137455Au,0x72A33D65u,0x0F9CD6B8u,0x71A0F552u,0x71A0F552u,0xCFFE33BCu,0x475385F1u,0x5BE698A2u,0x5BE698A2u,0xF9FDFB29u,0xB0E890A2u,0x142AAFBBu,0xF03D93D4u,0x61E2B575u,0x8F241F3Cu,0x277E9D87u,0x6E067C42u,0x668A3BD2u,0x23000EA7u,0x63ADDAD0u,0xF4129831u,0xA51D304Cu,0x85638897u,0xCE245CDEu,0xCA665B92u,0x077E1DDAu,0x804D9BC0u,0xB0C3BBF7u,0xDD1A903Eu,0x1757D43Eu,0xEF93B169u,0xE8F6FE30u,0x9AF4153Fu,0x38C1102Au,0x0CD3D633u,0xFCA2BB43u,0xA86EEFE3u};
    for(unsigned c=0;c<39;++c){auto city=std::make_unique<CityModel>();SurfaceSpriteEnvironment env;RandomState streams;std::vector<MarkerSpriteMetrics> metrics;UndergroundFixture(c,*city,env,streams,metrics);
        CHECK(Input(*city,env,streams,Tables(),metrics)==inputs[c]);SurfaceTraversal walk;std::string error;
        CHECK(BuildUndergroundTraversal(env.entity.view,env.clip,walk,error));CHECK(TraversalOutput(walk)==traversals[c]);
        Random random(streams);unsigned shadow=0xa5a5a5a5;MarkerRectangle dirty;SurfaceSpriteEffects effects;
        CHECK(UpdateUndergroundSprites(*city,random,env,Tables(),metrics,shadow,dirty,effects,error));CHECK(error.empty());CHECK(random.State().game==7);
        CHECK(Output(*city,random.State(),shadow,dirty,effects)==expected[c]);
    }
    auto city=std::make_unique<CityModel>();SurfaceSpriteEnvironment env;RandomState streams;std::vector<MarkerSpriteMetrics> metrics;UndergroundFixture(0,*city,env,streams,metrics);
    Random random(streams);unsigned shadow=0xa5a5a5a5;MarkerRectangle dirty{1,2,3,4};SurfaceSpriteEffects effects;effects.crtDraws=99;effects.feedbackDraws=88;effects.requests.push_back({EntitySpriteKind::Sprite,777,12,13,14});std::string error;
    (*city->xthg)[39*12]=255;const auto pending=Output(*city,random.State(),shadow,dirty,effects);
    CHECK(!UpdateUndergroundSprites(*city,random,env,Tables(),metrics,shadow,dirty,effects,error));CHECK(!error.empty());CHECK(Output(*city,random.State(),shadow,dirty,effects)==pending);CHECK(random.State().game==7);
    (*city->xthg)[39*12]=15;metrics[492].present=false;
    CHECK(!UpdateUndergroundSprites(*city,random,env,Tables(),metrics,shadow,dirty,effects,error));CHECK(!error.empty());CHECK(Output(*city,random.State(),shadow,dirty,effects)==pending);
    metrics[492].present=true;env.labelsEnabled=1;
    CHECK(!UpdateUndergroundSprites(*city,random,env,Tables(),metrics,shadow,dirty,effects,error));CHECK(Output(*city,random.State(),shadow,dirty,effects)==pending);
    env.labelsEnabled=0;env.entity.underground=0;
    CHECK(!UpdateUndergroundSprites(*city,random,env,Tables(),metrics,shadow,dirty,effects,error));CHECK(Output(*city,random.State(),shadow,dirty,effects)==pending);
    env.entity.underground=2;metrics[269].present=false;city->xund.reset();
    CHECK(UpdateUndergroundSprites(*city,random,env,Tables(),metrics,shadow,dirty,effects,error));CHECK(error.empty());CHECK(random.State().game==7);CHECK((*city->xtxt)[5*128+5]==0&&(*city->xtxt)[2*128+8]==0xcb);CHECK(Output(*city,random.State(),shadow,dirty,effects)==expected[0]);
    return 0;
}
int main(int argc,char** argv){return argc>1&&std::strcmp(argv[1],"underground")==0?UndergroundTests():SurfaceTests();}
