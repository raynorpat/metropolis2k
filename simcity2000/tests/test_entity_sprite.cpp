#include "sim/EntitySprite.h"
#include "sim/CityModel.h"
#include "sim/Random.h"
#include <cstdio>
#include <memory>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL entity:%d: %s\n",__LINE__,#c);return 1;}}while(0)
using namespace sc2k::sim;
EntitySpriteTables Tables(unsigned kind,unsigned v,unsigned zoom)
{
    EntitySpriteTables t{};for(unsigned i=0;i<17;++i)t.baseSprites[i]=static_cast<std::int16_t>(200+i*7);if(v==3)t.minimumZoom[kind]=static_cast<std::int16_t>(zoom+1);
    const unsigned flips[]={0,1,0xffff,0x12340002};for(unsigned i=0;i<8;++i){t.directionFrames[i]=static_cast<std::uint8_t>((i*3)%11);t.directionFlips[i]=flips[i%4];}
    const unsigned defaults[]={0,1,0x8000,0xabcdef02};for(unsigned i=0;i<4;++i){t.defaultFrames[i]=static_cast<std::uint8_t>(i*2);t.defaultFlips[i]=defaults[i];}
    t.horizontalDivisor={4,2,1};t.verticalDivisor={8,4,2};for(unsigned i=0;i<25;++i)t.trainRoutes[i]=static_cast<std::uint8_t>(i%4==0?50:i%24);
    for(unsigned i=0;i<8;++i)t.trainAlternatives[i]=static_cast<std::uint8_t>((i*3)%24);
    for(unsigned i=0;i<24;++i){t.trainFrames[i]=static_cast<std::uint8_t>((i*5)%17);t.trainFlips[i]=static_cast<std::uint8_t>((i*3)%4);t.trainX[i]=static_cast<std::uint8_t>((i*7)%31);t.trainY[i]=static_cast<std::int16_t>(int(i)*7-80);}
    t.partOffsets={{{-17,23},{31,-41},{-13,19},{7,-11},{-29,37},{43,-47},{-5,17},{-23,31}}};return t;
}
void Fixture(unsigned c,CityModel& city,EntitySpriteEnvironment& env,EntitySpriteTables& tables,std::vector<MarkerSpriteMetrics>& metrics,unsigned& x,unsigned& y,RandomState& streams,unsigned& shadow)
{
    if(c>=291){const unsigned extra=c-291,original=extra<5||extra>=10?160:176;Fixture(original,city,env,tables,metrics,x,y,streams,shadow);
        std::array<std::uint8_t,12> record{};for(unsigned i=0;i<12;++i)record[i]=(*city.xthg)[(original%40)*12+i];city.xthg->fill(0);
        if(extra<10){const unsigned buildings[]={0x3e,0x3f,0x48,0x49,0x4e};city.xbld[x*128+y]=static_cast<std::uint8_t>(buildings[extra%5]);}
        else if(extra<18)record[8]=static_cast<std::uint8_t>(extra-10);else tables.trainRoutes[0]=static_cast<std::uint8_t>(extra-18);
        for(unsigned i=0;i<12;++i)(*city.xthg)[(c%40)*12+i]=record[i];(*city.xtxt)[x*128+y]=static_cast<std::uint8_t>(0xc9+c%40);return;
    }
    if(c>=272){const unsigned extra=c-272,original[]={263,263,153,153,96,96,99,22,38,54,80,153,240,240,240,240,240,240,97};
        Fixture(original[extra],city,env,tables,metrics,x,y,streams,shadow);std::array<std::uint8_t,12> record{};
        for(unsigned i=0;i<12;++i)record[i]=(*city.xthg)[(original[extra]%40)*12+i];city.xthg->fill(0);
        if(extra<2)record[1]=static_cast<std::uint8_t>(3+extra);else if(extra<4)record[2]=extra==2?2:128;
        else if(extra<7){const std::int16_t minimum[]={-1,-32768,32767};tables.minimumZoom[record[0]]=minimum[extra-4];}
        else if(extra<10)env.underground=0;else if(extra==10)tables.baseSprites[record[0]]=1500;else if(extra==11)env.animationPhase=0x80000000;
        else if(extra<18){const unsigned seeds[]={2,4,7,6,11,0};streams.crt=seeds[extra-12];}else tables.baseSprites[record[0]]=-5;
        for(unsigned i=0;i<12;++i)(*city.xthg)[(c%40)*12+i]=record[i];(*city.xtxt)[x*128+y]=static_cast<std::uint8_t>(0xc9+c%40);return;
    }
    const unsigned kind=c/16,v=c%16,p=v%4,xs[]={0,127,3,119},ys[]={0,127,119,3},crts[]={3,9,0xffffffff,0x80000000},feedbacks[]={0,1,0x8000,0xffff},shadows[]={0xa5a5a5a5,0,0xffffffff,2};
    const std::int16_t origins[][2]={{0,0},{32760,-32760},{-32768,32767},{32000,32000}};x=xs[p];y=ys[p];env.view={v%3,origins[p][0],origins[p][1]};
    env.underground=v==5||v==6?2:v==14?0x80000000:0;env.trainDrawEnabled=v==15?0:v==14?0x80000000:2;const unsigned flashes[]={0,1,0x8000,0xffffffff};env.animationPhase=flashes[p];
    tables=Tables(kind,v,env.view.zoom);unsigned phase=kind>=1&&kind<=3?v%8:v%4;if(v==9&&(kind==6||kind==9||kind==16))phase=255;
    const unsigned buildings[]={0x2c,0x5a,0x5b,0x4e,0x3f,0x40,0x45,0x46,0x2b,0x4f,0x70,0x71,0,0xff,0x5a,0x5b},flags[]={0,4,0xfb,0xff,2,6,0x80,0x84};
    city.xtxt.emplace();city.xthg.emplace();const auto index=x*128+y;city.xbld[index]=static_cast<std::uint8_t>(buildings[v]);city.xbit[index]=static_cast<std::uint8_t>(flags[v%8]);city.xter[index]=v%3==0?13:1;city.altm[index]=static_cast<std::uint16_t>(p*0x1234+0x3ff);(*city.xtxt)[index]=static_cast<std::uint8_t>(0xc9+c%40);
    const unsigned record[]={kind,phase,v&1,v==3||v==4?(x+1)%128:x,v==5?(y+1)%128:y,(v*23)&255,(v*17)&255,(255-v*13)&255,kind==10||kind==11?v%8:(v*37)&255,(v*73)&255,0xa5,0x5a};
    for(unsigned i=0;i<12;++i)(*city.xthg)[(c%40)*12+i]=static_cast<std::uint8_t>(record[i]);
    streams={7,crts[p],static_cast<std::uint16_t>(feedbacks[p])};shadow=shadows[p];metrics.resize(1500);
    for(unsigned i=0;i<1500;++i)metrics[i]={static_cast<std::uint16_t>(v==12?0:v==13?65535:1+i%83),static_cast<std::uint16_t>(v==12?0:v==13?65535:1+i%97)};
}
unsigned Input(const CityModel& city,unsigned x,unsigned y,unsigned record,const EntitySpriteEnvironment& e,const EntitySpriteTables& t,const std::vector<MarkerSpriteMetrics>& metrics,RandomState streams,unsigned shadow)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){while(n--){h=(h^(v&255))*16777619u;v>>=8;}};
    for(auto v:{x,y,record,e.view.zoom,static_cast<unsigned>(e.view.originX),static_cast<unsigned>(e.view.originY)})add(v,2);
    for(auto v:{city.xbld[x*128+y],city.xbit[x*128+y],(*city.xtxt)[x*128+y],city.xter[x*128+y]})add(v,1);add(city.altm[x*128+y],2);
    for(unsigned i=0;i<12;++i)add((*city.xthg)[record*12+i],1);for(auto v:{streams.crt,static_cast<unsigned>(streams.feedback),shadow,e.underground,e.trainDrawEnabled,e.animationPhase})add(v,4);
    for(auto v:t.baseSprites)add(v,2);for(auto v:t.minimumZoom)add(v,2);for(auto v:t.directionFrames)add(v,1);for(auto v:t.directionFlips)add(v,4);for(auto v:t.defaultFrames)add(v,1);for(auto v:t.defaultFlips)add(v,4);
    for(auto v:t.horizontalDivisor)add(v,1);for(auto v:t.verticalDivisor)add(v,1);for(auto v:t.trainRoutes)add(v,1);for(auto v:t.trainAlternatives)add(v,1);for(auto v:t.trainFrames)add(v,1);for(auto v:t.trainFlips)add(v,1);for(auto v:t.trainX)add(v,1);for(auto v:t.trainY)add(v,2);for(const auto& row:t.partOffsets)for(auto v:row)add(v,2);
    for(const auto& m:metrics){add(m.height,2);add(m.width,2);}return h;
}
unsigned Output(RandomState streams,unsigned shadow,unsigned marker,const EntitySpriteEffects& e)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){while(n--){h=(h^(v&255))*16777619u;v>>=8;}};
    add(streams.crt,4);add(streams.feedback,4);add(shadow,4);add(marker,1);add(e.crtDraws,1);add(e.feedbackDraws,1);add(e.count,1);
    for(const auto& r:e.requests){add(static_cast<unsigned>(r.kind),1);add(r.sprite,2);add(r.x,2);add(r.y,2);add(r.flip,2);add(0,2);}return h;
}
int main()
{
    const unsigned inputExpected[]={
        0x1C01C83Eu,0x584C4D1Au,0x6B1B7BA4u,0x17F23956u,0xE5AF1FA3u,0x609FD36Cu,0x66228939u,0x0625DACAu,
        0xCF5471C1u,0x2541E29Au,0x60544588u,0xB4B2FABDu,0x9209019Fu,0x08422730u,0x86AA8A4Au,0xFDB71D90u,
        0x3A1C6FADu,0xFF32CB3Du,0xC2B7DD9Bu,0x97A319D9u,0x4AFC4DE4u,0x3985992Bu,0xEB807E1Eu,0x078B2A31u,
        0x69024D42u,0x65B0DB0Du,0xB2CE5D7Fu,0xD82581BAu,0xAD5AC804u,0x5C1F4917u,0xD27C7355u,0xEAEBAD1Fu,
        0x9148A560u,0x5AEB0D70u,0xB7383C96u,0x0D32B4CCu,0xB789F659u,0x4646FA62u,0x5C964CB3u,0x6D6C6118u,
        0x0A602253u,0x97FDE7C0u,0xA42413FAu,0x27F51707u,0x4131284Du,0x77EF3D52u,0xE332F1BCu,0x17361772u,
        0x2FBA7B6Fu,0x0EA9FC0Bu,0xBBC0994Du,0x2925A7B7u,0xD0B447AEu,0x0479793Du,0x17676C5Cu,0x8D2AA793u,
        0x149A2114u,0x5117997Bu,0xA7D9A931u,0xC8F7921Cu,0x3175F78Eu,0x05C32D35u,0x9060A143u,0xBFA4A115u,
        0x2D2FA862u,0x2B0EB79Eu,0xF07E5E20u,0x5E8A2ECAu,0xCA142AD7u,0x21800770u,0xCB128FBDu,0x1156EB06u,
        0x7E0E5E0Du,0x7631F9CEu,0x6A9042ECu,0x1212D0E9u,0xC2E39F5Bu,0x51B9E934u,0xE214758Eu,0x13941FECu,
        0xF307C621u,0x4892CA51u,0xF8C5F757u,0xB1F75A2Du,0x25617CCCu,0x8F5492E3u,0x3AAD6F8Eu,0xD0E685A1u,
        0x2E2CCD6Eu,0x525F8891u,0x99703603u,0x0F90F666u,0x3A95F914u,0x5DF7002Fu,0x44976B4Du,0x4CE79A0Fu,
        0x39948B44u,0xC84EF8C4u,0x46437D22u,0xBA8F0DD0u,0xCCA78221u,0x3A8D2C1Au,0x0ED1DF5Bu,0xE10B93C0u,
        0x1CEF48DFu,0x16FC62E6u,0xE69E4FDEu,0x630AAE83u,0x8F9A20B5u,0x6FBC4E8Au,0xA07020A4u,0x4E1DFF9Au,
        0x77D440A3u,0x7BD5A0EFu,0x440DE7A9u,0x5BD2F2FBu,0x627FCCFEu,0x01FB297Du,0xCE20FC84u,0xA13E9FFBu,
        0xA6A73770u,0x754D792Fu,0x18E870D5u,0x0EE2E5E8u,0x4FBF6286u,0xD17B1645u,0xE849855Bu,0x08780C6Du,
        0x5B19BFA6u,0x58D8BA02u,0x6395477Cu,0xFA99854Eu,0x043B675Bu,0x0DE4BA64u,0x2333F9A1u,0x891C21C2u,
        0x00CDFCF9u,0xB3FC3A52u,0xA7067B70u,0x32CEAB85u,0x4AD19347u,0x5B7863D8u,0xFCA800A2u,0x33A53AE8u,
        0x3BF6F715u,0x345802C5u,0xE869E813u,0x433A9431u,0x95DF7970u,0x9199A8C7u,0xDC623302u,0xBC8CB90Du,
        0x3771005Au,0xAFCAC93Fu,0x14D29DA7u,0xE6082E22u,0x949873A0u,0x26DFF0E3u,0xF6636581u,0xE346CBABu,
        0xD9299788u,0x8323CBFCu,0xD7966006u,0xA6375C58u,0xDEEB57F5u,0x92F60972u,0xB5F50127u,0xF4B2E058u,
        0xEEBD9013u,0x8CC98644u,0xF27895D2u,0xBF1401D3u,0x9882A349u,0x9B8B753Au,0x4D2814A8u,0xAAEC2BBAu,
        0xA5B75D97u,0xFFA21717u,0xC0E2A13Du,0x5D74B7CBu,0xBA1FD712u,0x45231365u,0x5D0DD2E0u,0xC9AF00DBu,
        0xAD1D57F4u,0xB14BAB0Fu,0x4AE9EF29u,0x2D2017F0u,0x61A8CC3Au,0xF96C3C95u,0x0D0D666Fu,0x52054E25u,
        0x7D7D236Au,0xB3B22B66u,0x15AB4598u,0x192442E2u,0xE3C80EAFu,0x68E99F88u,0x7CEB7845u,0x5A23645Eu,
        0xAFEE2CB5u,0x0AB3DAC6u,0xB1EAA8D4u,0xEABEEF41u,0xB48E22B3u,0x65809FBCu,0x3BADF5B6u,0xCCEB8F94u,
        0xAEF28189u,0x00176979u,0x75F1654Fu,0xBC6BF205u,0x35159724u,0x59AB49FBu,0xB953C636u,0xA1CCE859u,
        0x58E5FBE6u,0x857248E9u,0xC7F0938Bu,0x376C94CEu,0xC2A98ABCu,0xDA400617u,0x953F8305u,0x05033E67u,
        0x0D6BA60Cu,0x5736424Cu,0xB63DA9FAu,0x046C6828u,0xA3E9FE19u,0xB0264F52u,0xD166AA23u,0xDD7C8E78u,
        0x20D4D997u,0x050AC5ECu,0xA19690C6u,0xB9C43EEBu,0x7B333B5Du,0xCA7FA932u,0xE2BD871Cu,0x62CC4D12u,
        0x6B4EA62Bu,0xBA811167u,0xC9AC7881u,0xC29B1A53u,0x7C817296u,0xBF3456C5u,0x7741C54Cu,0x3F5642B3u,
        0xA575B388u,0xB4A59967u,0x5F0F1F3Du,0xD1B29B50u,0x94D0AC4Eu,0x3EE951CDu,0xC04BADB3u,0x7C543D45u,
        0x4F25632Eu,0x5A26D1AAu,0xFFE8E434u,0xCA43AAE6u,0xD4A372F3u,0xB4861DBCu,0x1A1F7429u,0xB22E08BAu,
        0x5A0C4BB1u,0x34AF2430u,0x188544F8u,0xBB89C94Du,0xFAC5A38Fu,0x78E410E0u,0xCC591DBAu,0x015D7920u,
        0x37084AECu,0x287E16B1u,0x0AE83D1Cu,0x3F8F9E90u,0xF3B012DAu,0xBE625812u,0x3803AB07u,0x64B8DBAEu,
        0x6CF9C2C1u,0xFEBAD84Cu,0x369910F1u,0x7257D624u,0x8766D640u,0x4A6CEF98u,0x2A7BB1A7u,0x229D2EE6u,
        0x96516673u,0xB77B3FE4u,0x7B3EDBF6u,0x4A4814D4u,0xF7FAB7C9u,0xB837B38Au,0x40748F57u,0x6F41B48Cu,
        0x06FAD1BDu,0x4CC962FCu,0x2FA62BFBu,0x427DA5C2u,0x3ABCE52Du,0x5BFB1D76u,0xA2BC01A7u,0xC2DE4D80u,
        0x7725A909u,0x45CB08AAu,0x671D9363u,0x301D6664u,0x014FFE95u,0x6A201130u,0xC72CA3FDu,0xE1051A72u,
        0x9CC602A7u,0x46030C04u,0x6C8C8341u,0xF956B2E6u,0xBED9C52Bu,0x886BD3A8u,0x224ABD75u,0x1669498Au,
        0xC4F4F9FFu,0xF46124ECu,0x1A2AD5F9u,0xEF8D758Eu,0x888FE1A3u,0x37EBCB70u,0x0061F18Du,0x316CF422u,
        0x0D255E37u,0x595B50E4u,0x72D1DF11u,0xE5F41766u,0xEF1DAE7Bu
    };
    const unsigned expected[]={
        0x97216443u,0xA1E380AAu,0x94CF9C82u,0xC71CE9EDu,0x98E3BE82u,0x6FA84665u,0x4728F852u,0x15F67FDEu,
        0xD913916Bu,0x942F7DD1u,0x09D6C77Du,0xE837C5E3u,0x00874711u,0x5EB74DF9u,0xF3E842AAu,0x80B86F5Cu,
        0x5098D71Eu,0xFEE7100Cu,0xFA38AAC4u,0x53F2B85Du,0x98E3BE82u,0x6FA84665u,0xBA5329E2u,0xFEBDCBF9u,
        0xFC1E5315u,0x05B28341u,0xA7A636E7u,0x8C604B09u,0x18EC5D12u,0x37D5A5F2u,0x9A69ADFAu,0xABFCEE49u,
        0x631A73BCu,0x45DC2466u,0x76EABBFAu,0xE0C886CDu,0x98E3BE82u,0x6FA84665u,0x60D49532u,0x7005C051u,
        0x09281E1Fu,0xF5BEA985u,0xA0BCB05Fu,0x8DF7B643u,0x13DE7550u,0x73D23D71u,0x4728F852u,0x0D3C9B63u,
        0x45CD5C8Cu,0x3F730141u,0xA310B89Cu,0x8D87D125u,0x98E3BE82u,0x6FA84665u,0xF3E842AAu,0xE76B9612u,
        0x60ADD5CCu,0xD83B6A8Cu,0xD700B706u,0x0BCB8D08u,0xE3A42D53u,0x5D785368u,0xBA5329E2u,0x4FF5CE39u,
        0x8ADF1DA5u,0x65820B14u,0xDE07CD08u,0x1A5D9F95u,0x98E3BE82u,0x6FA84665u,0x9A69ADFAu,0xDAEA775Fu,
        0x9FE5E895u,0x0FF95EA3u,0x7FD42D17u,0x4C836271u,0xD95E87B5u,0x556EC06Du,0x60D49532u,0xCB5E674Bu,
        0xB704806Au,0x3E0820BAu,0x53978493u,0xC71CE9EDu,0x98E3BE82u,0x6FA84665u,0x4728F852u,0xFF5D8A00u,
        0x945C1C16u,0x77A918E8u,0x0958C93Bu,0xF7799A4Cu,0x4C2A4CEFu,0xA6F2A449u,0xF3E842AAu,0x5238BD68u,
        0xDA40852Fu,0xB8F5A27Fu,0xFB085538u,0x53F2B85Du,0x98E3BE82u,0x6FA84665u,0xD330C21Eu,0x4D6EC820u,
        0xEC0F8531u,0x01C4A8CCu,0xBF26C8B3u,0xE397238Cu,0x74998BF2u,0x25BF32ABu,0xEB092C71u,0x602571A1u,
        0x2C65180Du,0xBA4CC5AFu,0x8F9DA254u,0xE0C886CDu,0x98E3BE82u,0x6FA84665u,0xE4EAAEB3u,0xE9D42F6Fu,
        0x4F041AE8u,0xFB41AD57u,0x23CD1AD8u,0xF9DDFA20u,0x575CB661u,0xBFC94320u,0x38B50828u,0x53D450E0u,
        0xD909C87Bu,0x27849C85u,0x7E1872A5u,0x8D87D125u,0x98E3BE82u,0x6FA84665u,0x797E334Bu,0x143B66C9u,
        0x58F4C543u,0xA3308D49u,0x5F0D2B70u,0x07539F73u,0x637F6117u,0xF13873D7u,0x0512CBC9u,0x4E1EAB7Eu,
        0xD0996F6Bu,0xB13B5406u,0xBE75C859u,0x1A5D9F95u,0x98E3BE82u,0x6FA84665u,0x9A69ADFAu,0xA1A15DFAu,
        0x54A8A6A0u,0x16088358u,0x73AB9FB1u,0x59CB8D56u,0xF89D084Du,0x1342BED7u,0x60D49532u,0x9B84EA4Cu,
        0x92BD8633u,0x6EC6163Fu,0x4B0C4FFFu,0xC71CE9EDu,0xF2F7F8CCu,0xC9E0C07Au,0x5FAF9F31u,0x0D52DED2u,
        0x86F1DD4Bu,0xD73210E7u,0x10B2CF0Eu,0x8D87D125u,0xA3BC69AFu,0xBA678483u,0x1AA1050Au,0x37282BF9u,
        0xFA01C5E4u,0xB9AFAD90u,0xCDDE9918u,0x53F2B85Du,0x182EF3B5u,0x6F6FCEA1u,0x108A846Au,0xC10B186Bu,
        0xE07071FBu,0x7DB37C37u,0xB7343A5Eu,0x1A5D9F95u,0xFD3AFE5Fu,0x60E8EFD3u,0xCAC6B4D3u,0xC3FDFA69u,
        0x1A058AC3u,0x441E636Fu,0x7D9F2196u,0xE0C886CDu,0x98E3BE82u,0x6FA84665u,0x60D49532u,0x8A68E1A1u,
        0x33B127A3u,0x2A72C68Fu,0x63F384B6u,0xC71CE9EDu,0x507BB407u,0x0DA83A2Bu,0x4728F852u,0x70BD44C1u,
        0x86F1DD4Bu,0xD73210E7u,0x10B2CF0Eu,0x8D87D125u,0x98E3BE82u,0x6FA84665u,0xF3E842AAu,0x37282BF9u,
        0xC086F613u,0x9D9CF81Fu,0xD71DB646u,0x53F2B85Du,0xDD518277u,0x80D26BBBu,0xBA5329E2u,0xFD931331u,
        0x019C6B53u,0x9637C770u,0xA7DB946Du,0x1A5D9F95u,0x98E3BE82u,0x6FA84665u,0x59491E3Cu,0xA6343878u,
        0xC6702FBBu,0x11BB08D6u,0xEBB320E5u,0x5047BA63u,0xA92D3CE5u,0x1D5208BCu,0x4BD847E9u,0x48935399u,
        0x14092705u,0x83F927B7u,0xB21DD18Cu,0xC71CE9EDu,0x98E3BE82u,0x6FA84665u,0x4728F852u,0xC1E04137u,
        0x31821C01u,0x76938D3Bu,0x0F503B9Fu,0x9E774455u,0xB3689CEAu,0x5E280CA5u,0xF3E842AAu,0xE7F35EC3u,
        0x1D779892u,0x6237103Au,0xD99067FEu,0x53F2B85Du,0x98E3BE82u,0x6FA84665u,0x3F515E08u,0x3D06DB13u,
        0x753FE3FDu,0x3216BC07u,0x96CDB86Cu,0xC61CFBF3u,0x14329B70u,0x5890132Du,0x0A01808Bu,0x17013E9Bu,
        0x75072116u,0xB250966Fu,0x34F2C9A9u,0xB807636Au,0xD898F703u,0x8D5347F4u,0xA7FB29E6u,0xDF0F6E61u,
        0x571395B4u,0x3B99A2FBu,0x3FABEFE8u,0x4EDCDD95u,0xF1B5740Eu,0xA791E129u,0x84A92D6Eu,0xCA07C116u,
        0x472E0A37u,0x68E53919u,0x3F49DA40u,0x07A67198u,0x6F638E80u,0xC8DE607Eu,0x151404E4u,0xF02A7B86u,
        0x76E3940Au,0x6CCFEFAAu,0x7FAF50CDu,0x03B68026u,0x94309B38u,0xE07BB918u,0x189BAE12u,0xFE745DC0u,
        0x2EC9E586u,0xD4B5651Cu,0x421AA690u,0x6391CF48u,0xFB0361EDu,0x7859A480u,0x3BB3DB54u,0xF427E5BAu,
        0xE7F14E24u,0xCB31EA99u,0x4AFFC5D9u,0x3EBA2A2Cu,0xAA3DA9C5u,0x8D83E30Au,0x786B9CD8u,0x7DB7FBDBu,
        0x9F33A792u,0x1D9C80F4u,0x38872846u,0xB1C1F9E2u,0x7606CA7Au,0xAED69F10u,0x19847327u,0xEC5F4E8Cu,
        0x079FD112u,0xA0B8457Au,0x34DA9823u,0xF37ADEC4u,0xB1C08822u
    };
    for(unsigned c=0;c<333;++c){auto city=std::make_unique<CityModel>();EntitySpriteEnvironment env;EntitySpriteTables tables;std::vector<MarkerSpriteMetrics> metrics;unsigned x,y,shadow;RandomState streams;Fixture(c,*city,env,tables,metrics,x,y,streams,shadow);
        CHECK(Input(*city,x,y,c%40,env,tables,metrics,streams,shadow)==inputExpected[c]);Random random(streams);EntitySpriteEffects effects;std::string error;
        CHECK(UpdateEntitySprite(*city,random,x,y,c%40,env,tables,metrics,shadow,effects,error));CHECK(error.empty());
        const auto actual=Output(random.State(),shadow,(*city->xtxt)[x*128+y],effects);if(actual!=expected[c]){std::fprintf(stderr,"entity%u: %08X != %08X\n",c,actual,expected[c]);return 1;}CHECK(random.State().game==7);
    }

    for(unsigned invalid=0;invalid<15;++invalid){auto city=std::make_unique<CityModel>();EntitySpriteEnvironment env;EntitySpriteTables tables;std::vector<MarkerSpriteMetrics> metrics;unsigned x,y,shadow;RandomState streams;Fixture(96,*city,env,tables,metrics,x,y,streams,shadow);
        unsigned record=16;int callX=static_cast<int>(x),callY=static_cast<int>(y);auto* r=city->xthg->data()+record*12;
        if(invalid==0)callX=-1;else if(invalid==1)callY=128;else if(invalid==2)record=40;else if(invalid==3)env.view.zoom=3;
        else if(invalid==4)city->xthg.reset();else if(invalid==5)r[0]=17;else if(invalid==6)tables.horizontalDivisor[0]=0;else if(invalid==7)metrics.clear();
        else if(invalid==8){r[0]=1;r[1]=8;}else if(invalid==9){r[0]=0;r[1]=4;}
        else if(invalid==10){r[0]=10;r[8]=255;}else if(invalid==11){r[0]=10;tables.trainRoutes[0]=24;}
        else if(invalid==12){r[3]=1;city->xtxt.reset();}else if(invalid==13){r[0]=5;r[9]=0x80;tables.baseSprites[5]=-10;}
        else {r[0]=15;metrics.clear();}
        const auto text=city->xtxt;const auto things=city->xthg;Random random(streams);EntitySpriteEffects effects;effects.count=1;effects.crtDraws=99;effects.feedbackDraws=88;effects.requests[0]={EntitySpriteKind::Shadow,123,4,5,65535};
        const unsigned marker=city->xtxt?(*city->xtxt)[x*128+y]:0;const auto before=Output(streams,shadow,marker,effects);std::string error;
        CHECK(!UpdateEntitySprite(*city,random,callX,callY,record,env,tables,metrics,shadow,effects,error));CHECK(!error.empty());
        if(invalid<4)CHECK(error.find("valid coordinates")!=std::string::npos);
        if(invalid==6)CHECK(error.find("divisor")!=std::string::npos);if(invalid==7||invalid==14)CHECK(error.find("dimensions")!=std::string::npos);
        CHECK(Output(random.State(),shadow,marker,effects)==before&&random.State().game==streams.game);CHECK(city->xtxt==text&&city->xthg==things);
    }
    // Suppressed and stale paths must not validate unreached direction/metric inputs.
    auto city=std::make_unique<CityModel>();EntitySpriteEnvironment env;EntitySpriteTables tables;std::vector<MarkerSpriteMetrics> metrics;unsigned x,y,shadow;RandomState streams;Fixture(16,*city,env,tables,metrics,x,y,streams,shadow);
    auto* r=city->xthg->data()+16*12;r[1]=255;metrics.clear();env.underground=2;Random random(streams);EntitySpriteEffects effects;std::string error;
    CHECK(UpdateEntitySprite(*city,random,x,y,16,env,tables,metrics,shadow,effects,error));CHECK(effects.count==0&&random.State().crt==streams.crt&&random.State().feedback==streams.feedback);
    r[3]=1;tables.minimumZoom[1]=1;const auto marker=(*city->xtxt)[x*128+y];
    CHECK(UpdateEntitySprite(*city,random,x,y,16,env,tables,metrics,shadow,effects,error));CHECK((*city->xtxt)[x*128+y]==marker);
    tables.minimumZoom[1]=0;CHECK(UpdateEntitySprite(*city,random,x,y,16,env,tables,metrics,shadow,effects,error));CHECK((*city->xtxt)[x*128+y]==0&&effects.count==0);
    Fixture(92,*city,env,tables,metrics,x,y,streams,shadow);random=Random(streams);metrics.clear();
    CHECK(UpdateEntitySprite(*city,random,x,y,12,env,tables,metrics,shadow,effects,error));CHECK(effects.count==30&&shadow==1); // Multipart helper does not read sprite dimensions.
    return 0;
}
