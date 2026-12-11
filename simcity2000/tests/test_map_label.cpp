#include "sim/MapLabel.h"
#include "sim/OriginalTables.h"
#include <cstdio>
#include <initializer_list>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL label:%d: %s\n",__LINE__,#c);return 1;}}while(0)
using namespace sc2k::sim;
void Fixture(unsigned c,MapLabelRecords& labels,MapLabelEnvironment& env,int& x,int& y,unsigned& marker,unsigned& zoom)
{
    const unsigned coords[][2]={{0,0},{1,1},{126,0},{127,1},{127,126},{126,127},{0,127},{1,126},{2,0},{125,1},{127,2},{126,125},{2,127},{125,126},{0,2},{1,125},{63,0},{64,1},{127,63},{126,64},{64,127},{63,126},{0,64},{1,63}};
    const unsigned rotations[]={0,1,2,3,65535,32768},lengths[]={0,1,23,24};unsigned length=24;zoom=c%3;
    if(c<144){x=coords[c/6][0];y=coords[c/6][1];marker=250;env.enabled=1;env.rotation=static_cast<std::uint16_t>(rotations[c%6]);}
    else if(c<180){const unsigned n=c-144,markers[]={0,1,50,51,200,201,240,241,249,250,251,255},flags[]={0,1,0x80000000};marker=markers[n/3];env.enabled=flags[n%3];x=marker==250?0:64;y=marker==250?0:63;env.rotation=static_cast<std::uint16_t>(rotations[n%6]);length=lengths[c%4];}
    else {const unsigned n=c-180;marker=n/8==0?1:50;env.enabled=n%2==0?1:0x80000000;x=64;y=63;env.rotation=3;length=lengths[n/2%4];}
    for(unsigned r=0;r<256;++r){for(unsigned b=0;b<25;++b)labels[r][b]=static_cast<std::uint8_t>((r*37+b*11)%255+1);labels[r][24]=0;}
    for(unsigned r:{1u,50u})labels[r][length]=0;
    for(unsigned b=0;b<25;++b)labels[250][b]=static_cast<std::uint8_t>((b*17+3)%255+1);
    env.names.emplace();const unsigned nameLengths[]={0,1,19,20,21,31};
    for(unsigned side=0;side<4;++side){auto& name=(*env.names)[side];for(unsigned b=0;b<32;++b)name[b]=static_cast<std::uint8_t>((side*53+b*17)%255+1);name[nameLengths[(c/6+side)%6]]=0;}
}
unsigned Input(const MapLabelRecords& labels,const MapLabelEnvironment& env,int x,int y,unsigned marker,unsigned zoom)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v,unsigned n){for(unsigned i=0;i<n;++i)h=(h^((v>>(i*8))&255))*16777619u;};
    add(x,2);add(y,2);add(marker,1);add(env.enabled,4);add(env.rotation,2);add(zoom,2);
    for(const auto& name:*env.names)for(auto b:name)add(b,1);for(const auto& row:labels)for(auto b:row)add(b,1);return h;
}
unsigned Output(const MapLabelRecords& labels,const MapLabelEffects& effects)
{
    unsigned h=2166136261u;const auto add=[&](unsigned v){h=(h^v)*16777619u;};
    for(const auto& row:labels)for(auto b:row)add(b);add(effects.draw.has_value());add(effects.draw?effects.draw->length:0);
    for(unsigned b=0;b<25;++b)add(effects.draw?effects.draw->bytes[b]:0);return h;
}
int main()
{
    const auto originalNames=OriginalNeighbourNameResources();
#ifdef SC2K_DEMO_DIR
    CHECK(originalNames&&originalNames->size()==1048);
    unsigned resourceHash=2166136261u;
    const auto addResource=[&](unsigned value,unsigned bytes){for(unsigned b=0;b<bytes;++b)resourceHash=(resourceHash^((value>>(8*b))&255))*16777619u;};
    for(const auto& entry:*originalNames){
        addResource(entry.first,4);addResource(static_cast<unsigned>(entry.second.size()),2);
        for(unsigned char byte:entry.second)addResource(byte,1);
    }
    CHECK(resourceHash==0x8E127C9Du);
#else
    CHECK(!originalNames);
#endif
    NeighbourNameRecords names;for(auto& row:names)row.fill(0xa5);
    NeighbourNameResources resources{{548,"Neighbor"},{546,"Signed"},{33314,std::string(31,'x')}};
    std::string nameError;
    CHECK(InitializeNeighbourNames({0,1,65535,32767},resources,names,nameError));
    CHECK(names[0][0]=='O'&&names[0][5]==0&&names[0][6]==0xa5);
    CHECK(names[1][0]=='N'&&names[1][8]==0&&names[1][9]==0xa5);
    CHECK(names[2][0]=='S'&&names[2][6]==0);
    CHECK(names[3][30]=='x'&&names[3][31]==0);
    const auto beforeNames=names;resources[548]=std::string(32,'x');
    CHECK(!InitializeNeighbourNames({0,0,0,1},resources,names,nameError));
    CHECK(names==beforeNames&&!nameError.empty());
    CHECK(!InitializeNeighbourNames({1,0,0,0},std::nullopt,names,nameError));
    CHECK(names==beforeNames);
    CHECK(InitializeNeighbourNames({0,0,0,0},std::nullopt,names,nameError));
    CHECK(nameError.empty()&&names[3][0]=='O');
    resources.clear();CHECK(InitializeNeighbourNames({1,1,1,1},resources,names,nameError));
    CHECK(names[0][0]==0&&names[0][1]=='c');
    resources[static_cast<std::uint32_t>(-32768+0x223)]=std::string("\xe9\0",2)+std::string(64,'x');
    CHECK(InitializeNeighbourNames({32768,0,0,0},resources,names,nameError));
    CHECK(names[0][0]==0xe9&&names[0][1]==0&&names[0][2]=='e');
    const unsigned inputs[]={0x917F257Fu,0x68AA3437u,0x4E22172Fu,0xF1425220u,0x78CBA8D4u,0x0C7724C9u,0x841D9B86u,0x42CC1B1Eu,0x9DA65956u,0x5CD91EBDu,0x6EF1D131u,0x7C673984u,0xC3BD6AA5u,0x4C488A1Du,0x6D9162D5u,0xB38F1162u,0x78A3CF22u,0x3672C9EFu,0x659C8A0Fu,0x5726D037u,0x56C9599Fu,0xE66B1E88u,0xADA0FE48u,0x8D7FAB39u,0x869B2820u,0xF8018E48u,0xF73FFFF0u,0xB21D69C7u,0x9A438BB7u,0xDD5770B2u,0x79F09670u,0xB3F7BE98u,0xE4FA9600u,0x9D2C6D93u,0x92E9A703u,0x625F4EF6u,0x54B2941Au,0x48AC1762u,0x2B6FA3CAu,0x99F5C09Du,0xEE6D6A31u,0xB0E10964u,0xC4692413u,0x2D8672FBu,0x5E43BA23u,0x37C6A368u,0x0DA0543Cu,0x6B575E31u,0x77D960D1u,0xD56D91C9u,0xE69B9F01u,0x331730CEu,0x7053E08Eu,0xE4DC80DBu,0x1EABBAB1u,0xF36BCBF9u,0x39FF7CE1u,0x72A52F36u,0x356D02EAu,0x6EFB6787u,0x9BB64B1Cu,0xA04513E4u,0xED71E06Cu,0x55781F03u,0x71CFB9B3u,0xDB0E927Eu,0x7695816Au,0x059F3592u,0x3250CDDAu,0xB19BC249u,0x58220D5Du,0x7BA967D4u,0x9F45D200u,0x5C5E0D48u,0xC0ED2690u,0x5DE6FC5Fu,0x7ECB104Fu,0x1C0E3B16u,0x58E4EC6Fu,0xA318E197u,0xA30671FFu,0xD18C5494u,0x1F93D228u,0x5191A92Du,0x201A84C1u,0xF78E97B9u,0x19326E31u,0xBA7061BEu,0x315AE57Eu,0x8EBCAE8Bu,0x7ECBC6D1u,0x8D316999u,0x11373A01u,0xB47B4C56u,0x99416F0Au,0x0F16BC27u,0xA522610Au,0x93574112u,0x4AF11A3Au,0x7959C43Du,0x34134B79u,0xF2744218u,0xA11A6BB0u,0xDA2412D8u,0xD979CE40u,0x552683D3u,0xEBBB8C43u,0xCDF0D636u,0x4119C657u,0x1038924Fu,0x53552F07u,0xE55E77B8u,0x7CDDF9ECu,0xA0BE0DC1u,0x165A99C8u,0x49F36C60u,0x496CD8F8u,0x9DFE26F3u,0x2E4907B3u,0x1E2783DAu,0xA0DF33CAu,0xB1740B12u,0xF68339DAu,0x1AAF4BCDu,0xF4C82301u,0xDFDBF1E8u,0x8AB23ACEu,0xEC3CE006u,0x42E8A1DEu,0x5E5DF9C9u,0xBC9AB279u,0x7D3E38B8u,0x43718EABu,0x36779303u,0x71D11D9Bu,0x814487E4u,0xDD1E5FC0u,0x031AE549u,0x60A046DDu,0x7F485ED5u,0x30EEDB2Du,0xB87750CEu,0x16DF868Eu,0xF1507DEBu,0x0F28E6F5u,0xC638FCEAu,0x8437B845u,0xAD98CCCDu,0x8E0629A8u,0x5F401586u,0xE6398B56u,0xBDA4BBDBu,0x59CFC0AAu,0x3AF6EFFCu,0x96C9CC5Fu,0x9D50F6F3u,0x80E325CDu,0x412E464Eu,0xDB79443Du,0x8ADBEB65u,0x9E499B8Cu,0x81BE787Au,0x56B14EEFu,0x87899B2Au,0x845806A7u,0x9C602FA5u,0x369A1ACEu,0x304F0B1Eu,0xD3FB416Au,0x1CA2E9DDu,0xDDFFF3D6u,0x9BB2C7A9u,0x6E47A160u,0xA4BA2AB6u,0x3EF69DDCu,0x7AF830A5u,0xD8FAD988u,0x9AAF89D5u,0x954A457Eu,0x9F714E42u,0xD716727Cu,0x062A0F14u,0xBE81E36Cu,0xE9EECEA3u,0x659076B1u,0x0E05640Fu,0x42541809u,0x276D74A1u,0x02B94B3Au,0xC352DD55u,0x62B97967u,0xFB0C5FA1u,0x662AADE1u,0xF2EAD3A9u,0x482B8A2Fu,0x31F098A0u};
    const unsigned expected[]={0x7325B152u,0xF19D152Cu,0x46A6D6BCu,0xF577D50Eu,0xF577D50Eu,0x7325B152u,0xF3511E60u,0x827A1AECu,0x79AACADEu,0xF563033Au,0xF563033Au,0xF3511E60u,0x02FE2B4Au,0x7F604748u,0xA2156C48u,0x6AA72608u,0x6AA72608u,0x02FE2B4Au,0x40A30BB0u,0x4B66FBECu,0xF3511E60u,0xF535C668u,0xF535C668u,0x40A30BB0u,0x7F604748u,0x7541705Cu,0x44AA31C6u,0xF5784A14u,0xF5784A14u,0x7F604748u,0xF535C668u,0x37D70FB6u,0xDA16C89Au,0x40A30BB0u,0x40A30BB0u,0xF535C668u,0x2FB3890Au,0x6AA72608u,0x7541705Cu,0xEC758126u,0xEC758126u,0x2FB3890Au,0xF3511E60u,0x827A1AECu,0x79AACADEu,0xF563033Au,0xF563033Au,0xF3511E60u,0xF19D152Cu,0xDDFE997Eu,0xE71E52A8u,0x7021D30Cu,0x7021D30Cu,0xF19D152Cu,0x7541705Cu,0xF5784A14u,0x7F604748u,0xA2156C48u,0xA2156C48u,0x7541705Cu,0x9760FAACu,0xE71E52A8u,0x46A6D6BCu,0x966B23CEu,0x966B23CEu,0x9760FAACu,0xF5784A14u,0x7541705Cu,0x9397CBB2u,0x9C3069E2u,0x9C3069E2u,0xF5784A14u,0xEC758126u,0x2FB3890Au,0x6AA72608u,0x7541705Cu,0x7541705Cu,0xEC758126u,0x200E2BA6u,0x7021D30Cu,0xF19D152Cu,0x9CFA90E2u,0x9CFA90E2u,0x200E2BA6u,0xA2156C48u,0x6AA72608u,0x02FE2B4Au,0x7F604748u,0x7F604748u,0xA2156C48u,0x7021D30Cu,0x46A6D6BCu,0x9760FAACu,0xE71E52A8u,0xE71E52A8u,0x7021D30Cu,0x628F15EAu,0xFA69AE40u,0x951883A4u,0x28084998u,0x28084998u,0x628F15EAu,0x4B4AAF52u,0x3C3203D4u,0xE8E6581Cu,0xBC9E1DB2u,0xBC9E1DB2u,0x4B4AAF52u,0x28084998u,0x6CEFE982u,0x30B66FAAu,0x1F61A850u,0x1F61A850u,0x28084998u,0xECB6C3BAu,0x17A46C02u,0x2002B620u,0x0AF44468u,0x0AF44468u,0xECB6C3BAu,0x951883A4u,0xE13048F4u,0x1F61A850u,0xCC91074Au,0xCC91074Au,0x951883A4u,0xA534B6D8u,0x2002B620u,0xE8E6581Cu,0x3C3203D4u,0x3C3203D4u,0xA534B6D8u,0x28084998u,0x628F15EAu,0xFA69AE40u,0x951883A4u,0x951883A4u,0x28084998u,0xBC9E1DB2u,0x4B4AAF52u,0x3C3203D4u,0xE8E6581Cu,0xE8E6581Cu,0xBC9E1DB2u,0xF75480CEu,0x18151424u,0x11068AA2u,0x438689AEu,0x08C3B339u,0xE696A4CCu,0x11068AA2u,0x203401D9u,0x08C3B339u,0x18151424u,0x11068AA2u,0x438689AEu,0xF75480CEu,0x18151424u,0x11068AA2u,0x438689AEu,0xF75480CEu,0x18151424u,0x11068AA2u,0x438689AEu,0xF75480CEu,0x18151424u,0x11068AA2u,0x438689AEu,0xF75480CEu,0x18151424u,0x11068AA2u,0x438689AEu,0x06E37248u,0x8EFA6CE2u,0x11068AA2u,0x438689AEu,0xF75480CEu,0x18151424u,0x11068AA2u,0x438689AEu,0x08C3B339u,0x08C3B339u,0xE696A4CCu,0xE696A4CCu,0x7546EB46u,0x7546EB46u,0xFF494791u,0xFF494791u,0x08C3B339u,0x08C3B339u,0x77467920u,0x77467920u,0x18DFD9EAu,0x18DFD9EAu,0x203401D9u,0x203401D9u};
    for(unsigned c=0;c<196;++c){MapLabelRecords records;MapLabelEnvironment view;MapLabelEffects result;int x=0,y=0;unsigned marker=0,zoom=0;std::string error;Fixture(c,records,view,x,y,marker,zoom);
        CHECK(Input(records,view,x,y,marker,zoom)==inputs[c]);CHECK(PrepareMapLabel(records,x,y,static_cast<std::uint8_t>(marker),view,result,error));CHECK(error.empty());CHECK(Output(records,result)==expected[c]);}
    MapLabelRecords labels{};labels[250].fill(0xa5);MapLabelEnvironment env;env.enabled=1;env.names.emplace();
    (*env.names)[2][0]='W';(*env.names)[2][1]=0;MapLabelEffects effects;std::string error;
    CHECK(PrepareMapLabel(labels,0,0,250,env,effects,error));CHECK(error.empty());CHECK(effects.draw&&effects.draw->length==3);
    CHECK(labels[250][0]=='W'&&labels[250][1]==' '&&labels[250][2]=='7'&&labels[250][3]==0&&labels[250][4]==0xa5);
    const auto before=Output(labels,effects);(*env.names)[2].fill(0xff);
    CHECK(!PrepareMapLabel(labels,0,0,250,env,effects,error));CHECK(!error.empty());CHECK(Output(labels,effects)==before);
    env.names.reset();CHECK(!PrepareMapLabel(labels,0,0,250,env,effects,error));CHECK(Output(labels,effects)==before);
    env.names.emplace();(*env.names)[2][0]='W';(*env.names)[2][1]=0;(*env.names)[3].fill(0xff);
    CHECK(!PrepareMapLabel(labels,64,64,250,env,effects,error));CHECK(Output(labels,effects)==before);
    CHECK(PrepareMapLabel(labels,0,0,250,env,effects,error));CHECK(Output(labels,effects)==before);
    labels[1].fill(0xff);const auto malformed=Output(labels,effects);
    CHECK(!PrepareMapLabel(labels,2,2,1,env,effects,error));CHECK(Output(labels,effects)==malformed);
    env.enabled=0;env.names.reset();const auto unchanged=labels;
    CHECK(PrepareMapLabel(labels,64,64,250,env,effects,error));CHECK(!effects.draw&&labels==unchanged);
    env.enabled=1;labels[1].fill(0);
    CHECK(PrepareMapLabel(labels,2,2,1,env,effects,error));CHECK(effects.draw&&effects.draw->length==0);
    const auto empty=Output(labels,effects);CHECK(!PrepareMapLabel(labels,128,2,1,env,effects,error));CHECK(Output(labels,effects)==empty);
    return 0;
}
