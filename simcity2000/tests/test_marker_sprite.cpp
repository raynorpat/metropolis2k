#include "sim/MarkerSprite.h"
#include "sim/CityModel.h"
#include "sim/Random.h"
#include <cstdio>
#include <memory>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL marker:%d: %s\n",__LINE__,#c);return 1;}}while(0)
using namespace sc2k::sim;
unsigned Output(const Random& random,const MarkerRectangle& r,const MarkerSpriteEffects& e)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){while(n--){h=(h^(v&255))*16777619u;v>>=8;}};
    add(random.State().crt,4);add(e.crtDraws,1);add(e.draw.has_value(),1);
    if(e.draw){add(e.draw->sprite,2);add(e.draw->x,2);add(e.draw->y,2);add(e.draw->flip,2);add(0,2);}else for(unsigned i=0;i<5;++i)add(0,2);
    for(auto v:{r.left,r.top,r.right,r.bottom})add(v,4);return h;
}
unsigned Input(const CityModel& city,unsigned x,unsigned y,unsigned marker,const MarkerSpriteEnvironment& env,const std::vector<MarkerSpriteMetrics>& metrics,unsigned seed,const MarkerRectangle& r)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){while(n--){h=(h^(v&255))*16777619u;v>>=8;}};
    for(auto v:{x,y,marker,env.zoom,static_cast<unsigned>(env.originX),static_cast<unsigned>(env.originY)})add(v,2);
    add(city.xbit[x*128+y],1);add(city.altm[x*128+y],2);add(seed,4);for(auto v:{r.left,r.top,r.right,r.bottom})add(v,4);
    for(const auto& m:metrics){add(m.height,2);add(m.width,2);}return h;
}
int main()
{
    const unsigned inputExpected[]={
        0x2FF090F3u,0x0AD7B1A6u,0x391E8644u,0xC4571CECu,0xCC507667u,0x7F7E2C8Au,0x4546B080u,0xF7E2FD10u,
        0xBF44DA50u,0x88F111CDu,0xF73FACD7u,0xA04B1427u,0x9D5A67C4u,0x22886731u,0x1B486CA3u,0xBAACA56Bu,
        0x96E40981u,0x91A1B288u,0x3B57C13Eu,0x011B68C2u,0x66C6C875u,0x134CC224u,0x711422C2u,0x0CA274C6u,
        0x0A1D870Au,0x07B2679Bu,0x3D2C9C15u,0xEA0C96A1u,0xAC1206A6u,0x07886A4Fu,0xA7AE3A61u,0x41FFAE5Du,
        0x3CB770EDu,0x58E1F77Cu,0x33B48162u,0xE1A6860Eu,0x50B34FF9u,0xE772DC20u,0x63C3285Eu,0x10131BCAu,
        0x6AB2CE7Cu,0x436D5291u,0xE513925Bu,0xFB14C673u,0x51022C88u,0x87A7C12Du,0xCBC973AFu,0x7BE3D9AFu,
        0xD811E7E5u,0x27257134u,0xDA37FD7Au,0xA4B05E56u,0xBAD06DF1u,0xEFF40658u,0xB85BCFB6u,0xE825EE92u,
        0xC67BF0C2u,0x7A084113u,0xC12992CDu,0xA992DE29u,0xB9975BDEu,0x60E6D387u,0x3F1243B9u,0xE938CF25u,
        0x28322557u,0x0DED34E2u,0x0BB88B10u,0xBE5B8660u,0x77613BE3u,0x94DA235Eu,0x12656654u,0x085817FCu,
        0x3B63EE8Cu,0xF9C2CB01u,0x38395A8Bu,0xC2414163u,0xB7FC6C98u,0x4A06D09Du,0xC2871B5Fu,0x3AAC779Fu,
        0xA485A86Fu,0x93EA601Au,0x563BABC8u,0xDDF09BC8u,0xC09265FBu,0x72BE0836u,0xF57EE8CCu,0x6ACD0A24u,
        0x52AC6A9Au,0xE83E2C4Bu,0x87166805u,0xD48F57D1u,0x081DB936u,0x52E74C3Fu,0xDAE73951u,0x08543D4Du,
        0xF9125DE7u,0x6DD6E552u,0xF50C4F00u,0x6C4BAE90u,0x5CB27873u,0xFEC17B4Eu,0x04512EC4u,0x34C1366Cu,
        0xCA1C4F44u,0xC245EAD9u,0xB98E4E23u,0x2193A6EBu,0xEC06C1D0u,0x80B496F5u,0xCD7A3A57u,0x977ED1A7u,
        0x9388AFF5u,0x83009C24u,0x7986242Au,0xD8F23246u,0xC3A5F101u,0x01558C88u,0x2BDDF626u,0x8BB00C42u,
        0x7C92E824u,0xAE26CA39u,0x14DF00DBu,0xE6CFF5ABu,0x1DA5537Du,0x3A606F34u,0xB734086Au,0x3DD568A6u,
        0x495C5FB5u,0xA699AC6Cu,0xF02276E2u,0xE6B374EEu,0xBE647358u,0x5304FE35u,0xC2CE9067u,0x6AE71C0Fu,
        0x277D80E2u,0x3F9200FBu,0xECB2D985u,0x6D8F6541u,0x3EE9B429u,0x22C80AAAu,0x54BF9B3Cu,0x8C867E26u,
        0x6270844Cu,0x4FE6C576u,0xF06DBF52u,0x02CB4377u,0x9C89DBD1u,0xDD06547Au,0xB8874954u,0x669FE798u,
        0x5117BC8Cu,0xDF3850C5u,0x797B59ECu,0x206CE79Cu,0x1705D89Fu,0x9EAC3102u,0x392AC7F3u,0x376C7192u,
        0x0D6E1454u,0xB882849Au,0x7A857652u,0x7AE16604u,0xF54FF2E6u,0x9D21E7AAu,0xEE1F419Du,0xF2D30697u,
        0x6F27D21Cu,0x448B82B8u,0xA261D4F3u,0x467D8DCCu,0x8DE74EC4u,0xDD98E63Bu,0xD17CC96Bu,0xBE9A7817u,
        0x96F7DDA1u,0xB4530CCCu,0xB53B782Au,0x602C5E8Eu
    };
    const unsigned expected[]={
        0xE164E4C9u,0xA4FAF302u,0xF4E24B8Au,0x4A20B4DBu,0xE164E4C9u,0x17A2B10Au,0x21435E9Au,0x41FFFA67u,
        0x77574306u,0x4B054A19u,0xCB967E1Eu,0x894D7583u,0x77574306u,0x55888421u,0xDC94FD1Eu,0x52467C4Fu,
        0xA1594106u,0x6249F86Cu,0xB6B2E821u,0xE5C3EEC1u,0xA1594106u,0x6A2491CCu,0x5E0CCE61u,0x84F3BF51u,
        0x7BE6BE8Du,0x52C00C1Eu,0x1F5174DEu,0x8DCCDEF3u,0x7BE6BE8Du,0x05975426u,0xE0AC7A26u,0xD4AFA57Fu,
        0xB56DD2ECu,0xDC7CF1CDu,0xEC0F6713u,0x2AB8037Fu,0xB56DD2ECu,0xEA7D8655u,0x7F489DC3u,0x1D2C0FE3u,
        0xE0E59890u,0x9214CEDCu,0xDD264C20u,0xE59EE7F9u,0xE0E59890u,0x988792BCu,0xBA61F4C0u,0x8D4DC6C1u,
        0x09FC3AADu,0x019E3E2Cu,0x25323428u,0x9FF3CFB2u,0x0B2AE445u,0xEED6B6E0u,0xAD54E429u,0xC17751B1u,
        0x8BF6C3E1u,0xA64DC331u,0x7B7A9677u,0x118BCA1Au,0x0B2AE445u,0xEED6B6E0u,0xAD54E429u,0xC17751B1u,
        0xFF05DF5Au,0x71F79B9Au,0x05F4CA2Bu,0xB1B095C0u,0x0B2AE445u,0xEED6B6E0u,0xAD54E429u,0xC17751B1u,
        0x09FC3AADu,0x019E3E2Cu,0x25323428u,0x9FF3CFB2u,0x0B2AE445u,0xEED6B6E0u,0xAD54E429u,0xC17751B1u,
        0x8BF6C3E1u,0xA64DC331u,0x7B7A9677u,0x118BCA1Au,0x0B2AE445u,0xEED6B6E0u,0xAD54E429u,0xC17751B1u,
        0xFF05DF5Au,0x71F79B9Au,0x05F4CA2Bu,0xB1B095C0u,0x0B2AE445u,0xEED6B6E0u,0xAD54E429u,0xC17751B1u,
        0x391D2137u,0xAA6DE1D7u,0x6A4B00CBu,0x9B7D7D1Du,0x0B2AE445u,0xEED6B6E0u,0xAD54E429u,0xC17751B1u,
        0x91E113CFu,0x05939A7Eu,0x6C9228CEu,0x16805D41u,0x0B2AE445u,0xEED6B6E0u,0xAD54E429u,0xC17751B1u,
        0xED687128u,0x5CBA6871u,0xE60E0C7Du,0x13E2702Fu,0x0B2AE445u,0xEED6B6E0u,0xAD54E429u,0xC17751B1u,
        0xE4BAA5A9u,0x08FBCD86u,0x4A420D47u,0xBD478216u,0xE12C5A45u,0x0FAA176Au,0x1572695Bu,0xC777C50Au,
        0x274C4BB7u,0xAEA35F3Eu,0xFCFA876Bu,0xBE2EF3BCu,0x274C4BB7u,0xAEA35F3Eu,0xFCFA876Bu,0xBE2EF3BCu,
        0xCDA5B2AFu,0xF822D3E5u,0xCF26291Cu,0xB3582724u,0xA1594106u,0x2A35ADCBu,0xAD263804u,0x3B912BF7u,
        0xE4BAA5A9u,0x3FB4F783u,0x13353A24u,0x08BD62F9u,0x7CF62232u,0x291F6364u,0xC0CB4151u,0xFC08B5D6u,
        0x5C4B8285u,0x46A1688Fu,0x7127E545u,0x5FE163F9u,0x55E325A6u,0x91F9F56Bu,0x0501FAD6u,0x3C5352FAu,
        0x26F46FBEu,0x9668DD53u,0x38CF843Eu,0x40F5F21Bu,0x86712718u,0x6D1443EDu,0xE94F8CCBu,0x19615CAFu,
        0xF3619A9Cu,0xE8CBE001u,0x5ABA04D7u,0x350D0AE6u,0x7CF62232u,0x57D577A8u,0x03A7F507u,0x3802162Eu,
        0x5C4B8285u,0x6CDCD4B1u,0xD73E9A0Cu,0xB9C959ADu
    };
    for(unsigned c=0;c<180;++c){const unsigned p=c%4,xs[]={0,127,3,119},ys[]={0,127,119,3},seeds[]={0,1,0xffffffff,0x80000000};
        const std::int16_t origins[][2]={{0,0},{32760,-32760},{-32768,32767},{32000,32000}};
        const MarkerRectangle rectangles[]={{0,0,0,0},{-10000,-10000,10000,10000},{-32768,-32768,-32760,-32760},{32760,32760,32767,32767}};
        const unsigned mixedMarkers[]={0xfd,0xfd,0xfb,0xfb,0xfe,0xfe,0xff,0xff},mixedFlags[]={0xfb,0xff,0xfb,0xff,0x80,0x84,0x80,0x84},additionalSeeds[]={3,9,2,1,11,0,21,4};
        const unsigned marker=c>=172?mixedMarkers[c-172]:c>=148?0xfd+(c-148)/8:c>=140?0xfb:0xfb+(c<120?c/24:(c-120)/4),seed=c>=148?additionalSeeds[(c-148)%8]:seeds[p],x=xs[p],y=ys[p];MarkerSpriteEnvironment env{c>=140?c%3:(c/8)%3,origins[p][0],origins[p][1]};
        auto city=std::make_unique<CityModel>();city->xbit[x*128+y]=c>=172?static_cast<std::uint8_t>(mixedFlags[c-172]):c<120?static_cast<std::uint8_t>(4*((c/4)%2)):0;city->altm[x*128+y]=static_cast<std::uint16_t>(p*0x1234+0x3ff);
        std::vector<MarkerSpriteMetrics> metrics(1500);const unsigned special[][2]={{0,0},{0,65535},{65535,0},{65535,65535}};
        const bool regular=c<120||(c>=140&&c<144)||c>=148;const unsigned specialIndex=c>=144?0:p;
        for(unsigned i=0;i<metrics.size();++i)metrics[i]={static_cast<std::uint16_t>(regular?1+i%83:special[specialIndex][0]),static_cast<std::uint16_t>(regular?1+i%97:special[specialIndex][1])};
        const MarkerRectangle extraRectangles[]={{10,10,-10,-10},{(-2147483647-1),(-2147483647-1),2147483647,2147483647},{1,1,1,2},{10,-10,-10,10}};
        auto dirty=c>=140&&c<148?extraRectangles[p]:rectangles[p];const auto before=dirty;Random random({0x12345678,seed,0xabcd});MarkerSpriteEffects effects;std::string error;
        CHECK(Input(*city,x,y,marker,env,metrics,seed,dirty)==inputExpected[c]);
        CHECK(UpdateMarkerSprite(*city,random,x,y,static_cast<std::uint8_t>(marker),env,metrics,dirty,effects,error));CHECK(error.empty());
        CHECK(Output(random,dirty,effects)==expected[c]);CHECK(random.State().game==0x12345678&&random.State().feedback==0xabcd);
        CHECK(Input(*city,x,y,marker,env,metrics,seed,before)==inputExpected[c]);
    }
    auto city=std::make_unique<CityModel>();Random random({7,11,9});MarkerRectangle dirty{1,2,3,4};MarkerSpriteEffects effects;effects.crtDraws=99;effects.draw=MarkerSpriteRequest{123,4,5,true};std::string error;
    const auto before=Output(random,dirty,effects);const std::vector<MarkerSpriteMetrics> missing;
    const std::vector<MarkerSpriteMetrics> available(2500,MarkerSpriteMetrics{12,24});
    for(unsigned invalid=0;invalid<4;++invalid){const int x=invalid==0?-1:0,y=invalid==1?128:0;const unsigned zoom=invalid==2?3:2;const auto marker=static_cast<std::uint8_t>(invalid==3?0xfa:0xff);
        CHECK(!UpdateMarkerSprite(*city,random,x,y,marker,MarkerSpriteEnvironment{zoom,0,0},available,dirty,effects,error));CHECK(error.find("requires valid coordinates")!=std::string::npos&&Output(random,dirty,effects)==before&&random.State().game==7&&random.State().feedback==9);}
    CHECK(!UpdateMarkerSprite(*city,random,0,0,0xff,MarkerSpriteEnvironment{2,0,0},missing,dirty,effects,error));CHECK(error.find("dimensions are unavailable")!=std::string::npos&&Output(random,dirty,effects)==before&&random.State().game==7&&random.State().feedback==9);
    // The guarded underwater return does not require any sprite dimensions.
    city->xbit[0]=4;CHECK(UpdateMarkerSprite(*city,random,0,0,0xfd,MarkerSpriteEnvironment{2,0,0},missing,dirty,effects,error));
    CHECK(!effects.draw&&effects.crtDraws==0&&random.State().crt==11&&dirty.left==1&&dirty.top==2&&dirty.right==3&&dirty.bottom==4);
    return 0;
}
