#pragma once
#include "sim/MilitaryGrowth.h"
#include "sim/Random.h"
#include "special_zone_fixture.h"
inline std::array<std::uint16_t,16> SectorFixture(unsigned k)
{
    std::array<int,16> c{};
    if(k>=1&&k<=9){c[1]=c[2]=25;c[10]=10;c[11]=k>=2?5:0;c[5]=k>=3?5:0;c[12]=k>=4?10:0;c[7]=k>=5?20:0;c[8]=k>=6?20:0;c[14]=k>=7?40:0;if(k>=8)c[3]=k==8?40:44;}
    else if(k>=10&&k<=16){c[1]=c[2]=-25;c[3]=-44;c[11]=k==10?-6:-5;c[5]=k==11?-6:-5;c[12]=k==12?-11:-10;c[7]=k==13?-23:-21;c[8]=k==14?-23:-21;c[14]=k==15?-47:-43;}
    else if(k==17){c[1]=c[2]=32767;c[11]=32767;}
    else if(k==18)c[1]=c[2]=c[3]=-32768;
    else if(k==19){c[1]=-32768;c[2]=32767;c[3]=-1;}
    else if(k==20||k==21){c[3]=48;c[13]=k==20?143:144;}
    else if(k==22||k==23){c[3]=-41;c[13]=k==22?-131:-144;}
    else if(k>=24&&k<=27){c[10]=10;c[4]=k==24?40:36;c[9]=k==25?36:40;c[6]=k==26?27:30;}
    else if(k>=28&&k<=31){c[10]=-10;c[4]=k==28?-43:-47;c[9]=k==29?-47:-43;c[6]=k==30?-35:-32;}
    std::array<std::uint16_t,16> raw{};for(unsigned i=0;i<16;++i)raw[i]=static_cast<std::uint16_t>(c[i]);return raw;
}
struct MilitaryFixture:Fixture
{
    unsigned seed,shape;
    explicit MilitaryFixture(unsigned profile):Fixture(1184+profile%32){unsigned mode,k;
        if(profile<768){mode=2+profile/256;k=profile/8%32;shape=profile/2%4;seed=profile%2?0:3;}
        else if(profile<772){mode=5;k=0;shape=profile-768;seed=7;}
        else if(profile<788){const unsigned modes[]={0,1,6,255};mode=modes[(profile-772)/4];k=0;shape=(profile-772)%4;seed=15;}
        else{const unsigned j=profile-788,seeds[]={20057,2,4};mode=2+j/12;k=25;shape=j/3%4;seed=seeds[j%3];}
        input.x=shape==2?16:17;input.y=shape==2?28:29;state->availability.specialAreaState=static_cast<std::uint8_t>(mode);state->census.sectorCounts=SectorFixture(k);
        if(shape==1)city->xbld[16*128+28]=0xff;
        else if(shape==2){for(int x=17;x<=21;++x)city->xbit[x*128+28]=4;city->altm[21*128+28]=5|(7<<5);}
        else if(shape==3)city->xbld[17*128+29]=0xf9;
        if(profile==256){state->census.sectorCounts[1]=static_cast<std::uint16_t>(-11);state->census.sectorCounts[2]=7;state->census.sectorCounts[3]=static_cast<std::uint16_t>(-4);city->xzon[17*128+29]=0xa7;}
    }
};
