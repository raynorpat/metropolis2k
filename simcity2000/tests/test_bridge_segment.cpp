#include "sim/BridgeSegment.h"
#include "sim/CityModel.h"
#include "bridge_segment_expected.h"
#include <cstdio>
#include <memory>
using namespace sc2k::sim;
static_assert(std::size(bridgeSegmentExpected)==3520,"Complete native bridge segment corpus required");
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL bridge segment:%d profile%u: %s\n",__LINE__,profile,#c);return 1;}}while(0)
struct Fixture
{
    std::unique_ptr<CityModel> city=std::make_unique<CityModel>();
    std::int16_t x=17,y=29;
    explicit Fixture(unsigned profile){
        unsigned b[]={0x61,0x61,0x61,0x61},f[]={0,0,0,0},z=0xf0;
        if(profile<2048){b[0]=profile/8;const auto mode=profile%8;
            if(mode==0)z=0;else if(mode==1){z=0xef;for(auto& bits:f)bits=255;}
            else if(mode==2)z=0xf1;else if(mode==3){z=0xff;f[0]=4;}
            else if(mode==4)b[1]=0x4b;else if(mode==5)f[1]=4;else if(mode==6)f[2]=4;else b[3]=0x49;
        }else if(profile<2304){b[3]=0x49;f[3]=profile-2048;}
        else if(profile<2560){z=profile-2304;b[0]=0x6a;f[3]=profile%2?2:0;}
        else if(profile<3328)b[1+(profile-2560)/256]=(profile-2560)%256;
        else if(profile<3392){const unsigned q=(profile-3328)/8,mode=profile%8;
            const int coords[][2]={{0,0},{126,126},{126,127},{127,126},{127,127},{-1,29},{17,128},{32767,-32768}};
            x=static_cast<std::int16_t>(coords[q][0]);y=static_cast<std::int16_t>(coords[q][1]);
            if(mode<3){const unsigned kinds[]={0x4b,0x49,0x61};b[0]=kinds[mode];f[0]=4;}
            else if(mode<7){const unsigned kinds[]={0x6b,0x69,0x49,0x50};z=0;b[0]=kinds[mode-3];f[3]=2;}
            else if(x<127){b[0]=0x6a;b[1]=0x4c;}else b[0]=0x4d;
        }else{const unsigned q=profile-3392,corner=q/32;for(auto& kind:b)kind=0x49+q%2;
            const unsigned kinds[]={0x4b,0x4c,0x49,0x4a,0,0xff,0x61,0x6b};b[corner]=kinds[q%8];f[corner]=q&8?4:0;
            if(corner<3&&(q&16)){b[corner+1]=0x4b;f[corner+1]=4;}
        }
        const int dx[]={0,1,1,0},dy[]={0,0,1,1};
        for(unsigned i=0;i<4;++i){const int xx=x+dx[i],yy=y+dy[i];if(xx>=0&&xx<128&&yy>=0&&yy<128){city->xbld[xx*128+yy]=static_cast<std::uint8_t>(b[i]);city->xbit[xx*128+yy]=static_cast<std::uint8_t>(f[i]);}}
        if(x>=0&&x<128&&y>=0&&y<128)city->xzon[x*128+y]=static_cast<std::uint8_t>(z);
    }
};
int main()
{
    for(unsigned profile=0;profile<std::size(bridgeSegmentExpected);++profile){Fixture f(profile);const auto b=f.city->xbld,bits=f.city->xbit,z=f.city->xzon;
        const auto result=QueryBridgeSegment(*f.city,f.x,f.y);CHECK(result&&*result==bridgeSegmentExpected[profile]);
        CHECK(f.city->xbld==b&&f.city->xbit==bits&&f.city->xzon==z);
    }
    unsigned profile=4000;
    // Native reads each corner before checking that corner's water flag bounds.
    // A successful earlier match must remain available even at the map edge.
    for(const int y:{29,127}){Fixture f(0);f.city->xbld.fill(0x61);f.city->xzon.fill(0xf0);f.x=127;f.y=static_cast<std::int16_t>(y);
        CHECK(!QueryBridgeSegment(*f.city,f.x,f.y));f.city->xbld[127*128+y]=0x4b;
        CHECK(QueryBridgeSegment(*f.city,f.x,f.y)==1);f.city->xbld[127*128+y]=0x61;f.city->xbit[127*128+y]=4;
        CHECK(QueryBridgeSegment(*f.city,f.x,f.y)==14);++profile;
    }
    {Fixture f(0);f.city->xbld.fill(0x61);f.city->xzon.fill(0xf0);f.x=126;f.y=127;
        CHECK(!QueryBridgeSegment(*f.city,f.x,f.y));f.city->xbld[127*128+127]=0x4c;
        CHECK(QueryBridgeSegment(*f.city,f.x,f.y)==0);++profile;
    }
    // A contiguous backing array must not make y=128 alias the next column.
    {Fixture f(0);f.city->xbld.fill(0x61);f.city->xzon.fill(0xf0);f.x=17;f.y=127;f.city->xbld[19*128]=0x4b;
        CHECK(!QueryBridgeSegment(*f.city,f.x,f.y));++profile;
    }
    for(const auto kind:{0x6a,0x6b}){Fixture f(0);f.city->xbld[17*128+127]=static_cast<std::uint8_t>(kind);
        f.city->xzon[17*128+127]=0;f.city->xbit[18*128]=2;
        CHECK(QueryBridgeSegment(*f.city,17,127)==15);++profile;
    }
    for(const auto x:{-32768,-1,128,32767}){Fixture f(0);CHECK(QueryBridgeSegment(*f.city,static_cast<std::int16_t>(x),29)==0);++profile;}
    for(const auto y:{-32768,-1,128,32767}){Fixture f(0);CHECK(QueryBridgeSegment(*f.city,17,static_cast<std::int16_t>(y))==0);++profile;}
    std::puts("Bridge segment query: native signed classification and owned read bounds pass");
}
