#include "sim/EntitySprite.h"
#include "sim/CityModel.h"
#include "sim/Random.h"
namespace sc2k::sim {
namespace {
std::int16_t Word(int value)
{
    const auto raw=static_cast<std::uint16_t>(value);
    return static_cast<std::int16_t>(raw<32768?int(raw):int(raw)-65536);
}
}
bool UpdateEntitySprite(CityModel& city,Random& random,int x,int y,unsigned record,
    const EntitySpriteEnvironment& environment,const EntitySpriteTables& t,
    const std::vector<MarkerSpriteMetrics>& metrics,std::uint32_t& shadowMode,
    EntitySpriteEffects& effects,std::string& error)
{
    if(x<0||x>=128||y<0||y>=128||record>=40||environment.view.zoom>2){error="Entity sprite requires valid coordinates, record0..39 and zoom0..2";return false;}
    if(!city.xthg){error="Entity sprite requires retained XTHG";return false;}
    const auto* r=city.xthg->data()+record*12;const unsigned kind=r[0],phase=r[1];
    if(kind>=t.baseSprites.size()){error="Entity sprite type is outside the verified table interval";return false;}
    const int zoom=static_cast<int>(environment.view.zoom);const auto index=static_cast<unsigned>(x*128+y);
    if(zoom<t.minimumZoom[kind]){effects={};error.clear();return true;}
    if((r[3]!=x||r[4]!=y)&&kind!=10&&kind!=11){
        if(!city.xtxt){error="Stale entity marker requires retained XTXT";return false;}
        (*city.xtxt)[index]=0;effects={};error.clear();return true;
    }
    EntitySpriteEffects output;Random next(random.State());auto shadow=shadowMode;
    const auto done=[&](){random=next;shadowMode=shadow;effects=output;error.clear();return true;};
    const auto crt=[&](){++output.crtDraws;return next.Crt();};
    const auto emit=[&](EntitySpriteKind type,int sprite,int px,int py,unsigned flip){
        const auto frame=Word(sprite);
        if(frame<0||output.count>=output.requests.size()){error="Entity sprite request is outside the verified interval";return false;}
        output.requests[output.count++]={type,static_cast<std::uint16_t>(frame),Word(px),Word(py),static_cast<std::uint16_t>(flip)};return true;
    };
    const auto metric=[&](int frame)->const MarkerSpriteMetrics*{
        if(frame<0||static_cast<unsigned>(frame)>=metrics.size()||!metrics[static_cast<unsigned>(frame)].present){error="Entity sprite dimensions are unavailable";return nullptr;}
        return &metrics[static_cast<unsigned>(frame)];
    };
    const int ox=environment.view.originX,oy=environment.view.originY,stepX=4<<zoom,stepY=2<<zoom;
    const int height=(city.xbit[index]&4)?(city.altm[index]&0x3e0)>>5:city.altm[index]&31;
    if(kind==12||kind==13)return done();
    if(kind==5){
        if(environment.underground!=0)return done();
        shadow=city.xbld[index]<0x71?1u:0u;
        const auto part=[&](int frame,int px,int py,unsigned flip){
            const int divisor=4>>zoom;
            const int pixelX=Word(Word(px)/divisor+ox),pixelY=Word(Word(py)/divisor+oy),sprite=Word(Word(frame)+zoom*500);
            if(shadow!=0&&!emit(EntitySpriteKind::Shadow,sprite,pixelX,pixelY+(static_cast<int>(r[5])*2<<zoom),flip))return false;
            return emit(EntitySpriteKind::Sprite,sprite,pixelX,pixelY,flip);
        };
        const auto& g=t.partOffsets;const int bodyY=Word((x+y)*8-(height+r[5])*12),leftX=Word((x-y-3)*16),armX=Word(leftX-20),armY=Word(bodyY-75);
        const unsigned a=r[8]&1,b=(r[8]>>1)&1,c=(r[8]>>3)&1,d=(r[8]>>4)&1;
        if(!part(((r[8]>>2)&1)+0x1e2,armX+g[0][a]+g[1][b],armY+g[2][a]+g[3][b],0)||
            !part(b+0x1e0,armX+g[0][a],armY+g[2][a],0)||!part(a+0x1de,armX,armY,0))return false;
        const int rightArmX=Word(leftX+82-g[0][c]);
        if(!part(((r[8]>>5)&1)+0x1e2,rightArmX-g[1][d],armY+g[2][c]+g[3][d],1)||
            !part(d+0x1e0,rightArmX,armY+g[2][c],1)||!part(c+0x1de,leftX+82,armY,1))return false;
        if((r[8]&0x80)!=0&&!part(0x181,leftX+46,bodyY-18,0))return false;
        int body=t.baseSprites[kind];if((r[9]&0x80)!=0)body=Word(body+(crt()&1));
        if(!part(body,leftX,bodyY-110,0)||!part(body,leftX+60,bodyY-110,1))return false;
        const unsigned e=r[9]&1,f=(r[9]>>1)&1,g3=(r[9]>>3)&1,h=(r[9]>>4)&1;const int legY=Word(bodyY-50),rightLegX=Word(leftX+80-g[4][g3]);
        if(!part(e+0x1e4,armX,legY,0)||!part(f+0x1e6,armX+g[4][e],legY+g[6][e],0)||
            !part(((r[9]>>2)&1)+0x1e8,armX+g[4][e]+g[5][f],legY+g[6][e]+g[7][f],0)||
            !part(g3+0x1e4,leftX+80,legY,1)||!part(h+0x1e6,rightLegX,legY+g[6][g3],1)||
            !part(((r[9]>>5)&1)+0x1e8,rightLegX-g[5][h],legY+g[6][g3]+g[7][h],1))return false;
        return done();
    }
    if(kind==7||kind==8||kind==14){
        const int frame=Word(t.baseSprites[kind]+zoom*500);const auto* m=metric(frame);if(!m)return false;
        if(!emit(EntitySpriteKind::Sprite,frame,(x-y+1)*stepX-(m->width>>1)+ox,(x+y)*stepY-(city.altm[index]&31)*(3<<zoom)-Word(m->height)+oy,0))return false;
        return done();
    }
    if(kind==10||kind==11){
        if(environment.trainDrawEnabled==0)return done();
        const int building=city.xbld[index];unsigned orientation;int elevation;
        if(building==0x5a||building==0x5b){elevation=(((city.altm[index]&0x3e0)>>5)+1)*12;orientation=(city.xbit[index]&2)!=0?1u:0u;}
        else{
            int route=building-0x2c;if(route<0||route>0x22)return done();if(route>0x12)route=building-0x32;if(route>0x16)route-=4;
            orientation=t.trainRoutes[static_cast<unsigned>(route)];
            if(orientation==50){if(r[8]>=t.trainAlternatives.size()){error="Train alternate direction is outside the verified interval";return false;}orientation=t.trainAlternatives[r[8]];}
            elevation=(city.altm[index]&31)*12+(city.xter[index]==13?12:0);
        }
        if(orientation>=t.trainFrames.size()){error="Train direction is outside the verified interval";return false;}
        const int frame=Word(t.baseSprites[kind]+t.trainFrames[orientation]+1000);const auto* m=metric(frame);if(!m)return false;
        if(!emit(EntitySpriteKind::Sprite,frame,(x-y+1)*16-(m->width>>1)+t.trainX[orientation]+ox,(x+y)*8+t.trainY[orientation]-Word(m->height)-elevation+oy,t.trainFlips[orientation]))return false;
        return done();
    }
    if(kind==15){
        if(environment.underground!=0)return done();
        const int frame=Word(t.baseSprites[kind]+zoom*500+crt()%3);const auto* m=metric(frame);if(!m)return false;
        const int px=(x-y+1)*stepX-Word(m->width)+ox,py=(x+y)*stepY-Word(m->height)-height*(3<<zoom)+oy;
        if(!emit(EntitySpriteKind::Sprite,frame,px,py,crt()&1))return false;
        return done();
    }
    int frame=t.baseSprites[kind];unsigned flip;
    if(kind>=1&&kind<=3){
        if(environment.underground!=0)return done();
        if(phase>=t.directionFrames.size()){error="Entity direction is outside the verified interval";return false;}
        frame=Word(frame+t.directionFrames[phase]);flip=t.directionFlips[phase]&65535;
    }else if(kind==6){
        frame=Word(frame+static_cast<int>(phase));++output.feedbackDraws;flip=next.Feedback(2);
    }else if(kind==16)flip=phase>3?1u:0u;
    else{
        if(environment.underground!=0)return done();
        if(kind==9&&r[2]!=0){frame=0x17b;flip=environment.animationPhase&1;}
        else{
            if(phase>=t.defaultFrames.size()){error="Entity default direction is outside the verified interval";return false;}
            frame=Word(frame+t.defaultFrames[phase]);flip=t.defaultFlips[phase]&65535;
        }
    }
    frame=Word(frame+zoom*500);const auto* m=metric(frame);if(!m)return false;
    const auto dx=t.horizontalDivisor[static_cast<unsigned>(zoom)],dy=t.verticalDivisor[static_cast<unsigned>(zoom)];
    if(dx==0||dy==0){error="Entity motion divisor is zero";return false;}
    const int px=Word((x-y+1)*stepX+(static_cast<int>(r[6])-r[7])/dx-(m->width>>1)+ox);
    const int py=Word((r[6]+r[7])/dy+(x+y)*stepY-Word(m->height)-(r[5]*stepY+height*(3<<zoom))+oy);
    if((kind==1||kind==2||kind==16)&&city.xbld[index]<0x70&&!emit(EntitySpriteKind::Shadow,frame,px,(static_cast<int>(r[5])-2)*stepY+py,flip))return false;
    if(!emit(EntitySpriteKind::Sprite,frame,px,py,flip))return false;
    return done();
}
}
