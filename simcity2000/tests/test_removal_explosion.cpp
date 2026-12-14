#include "sim/RemovalExplosion.h"
#include "sim/Random.h"
#include "removal_explosion_expected.h"
#include <cstdio>
#include <initializer_list>
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL removal explosion:%d profile%u: %s\n",__LINE__,profile,#c);return 1;}}while(0)
using namespace sc2k::sim;
struct Hash
{
    unsigned value=2166136261u;
    void Add(unsigned v,unsigned n=4){for(unsigned i=0;i<n;++i)value=(value^((v>>(8*i))&255))*16777619u;}
    void Rect(const MarkerRectangle& r){for(auto v:{r.left,r.top,r.right,r.bottom})Add(v);}
};
unsigned OutputHash(const RemovalExplosionRuntime& runtime,const Random& random,const RemovalExplosionEffects& effects)
{
    Hash h;h.Rect(runtime.dirty);h.Add(random.State().crt);h.Add(runtime.soundStarted);h.Add(effects.crtDraws);h.Add(static_cast<unsigned>(effects.requests.size()));
    for(const auto& r:effects.requests){h.Add(r.sprite,2);h.Add(r.x,2);h.Add(r.y,2);h.Add(r.flip,2);}
    h.Add(static_cast<unsigned>(effects.events.size()));
    for(const auto& e:effects.events){h.Add(static_cast<unsigned>(e.kind),1);h.Add(e.value);h.Add(e.rectangle.has_value(),1);h.Rect(e.rectangle.value_or(MarkerRectangle{}));}
    return h.value;
}
int main()
{
    for(unsigned profile=0;profile<192;++profile){
        const unsigned zoom=profile/64,size=(profile%64)/16+1,v=profile%16;
        const int active[]={0,1,2,-1,12,13,29,-32768},xs[]={10,32767,-32768,-7},ys[]={20,-32768,32767,11};
        const unsigned seeds[]={0,1,11,0xffffffffu},raw[]={0,1,0x80000000u,0xffffffffu};
        const MarkerRectangle rectangles[]={{11,22,33,44},{0,-1000,0,0},{100,100,10,10},{(-2147483647-1),(-2147483647-1),2147483647,2147483647}};
        RemovalExplosionInput in;in.receiverZoom=static_cast<std::uint16_t>(zoom);in.size=static_cast<std::uint8_t>(size);in.frame=static_cast<std::uint16_t>(v%size);
        in.activeZoom=static_cast<std::int16_t>(active[v%8]);in.baseX=static_cast<std::int16_t>(xs[v/4]);in.baseY=static_cast<std::int16_t>(ys[v/4]);
        in.activeAutomaticInvalidate=raw[v%4];in.mainReceiver=(v&1)!=0;
        const auto seed=seeds[v%4]^profile;RemovalExplosionRuntime runtime{rectangles[v/4],raw[v/4]};
        std::vector<MarkerSpriteMetrics> metrics(1500);for(unsigned i=0;i<1500;++i)metrics[i].height=static_cast<std::uint16_t>(i*997+profile*31);
        Hash input;input.Add(zoom,1);input.Add(size,1);input.Add(in.frame,2);input.Add(in.activeZoom,2);input.Add(in.baseX,2);input.Add(in.baseY,2);
        input.Add(seed);input.Add(runtime.soundStarted);input.Add(in.activeAutomaticInvalidate);input.Add(in.mainReceiver,1);input.Add((v&2)!=0,1);input.Rect(runtime.dirty);
        for(const auto& m:metrics)input.Add(m.height,2);CHECK(input.value==removalExplosionExpected[profile][0]);
        Random random({7,seed,9});RemovalExplosionEffects effects;std::string error;
        CHECK(UpdateRemovalExplosionFrame(random,runtime,in,metrics,effects,error));
        CHECK(OutputHash(runtime,random,effects)==removalExplosionExpected[profile][1]);
        CHECK(effects.crtDraws==2*size*size&&effects.requests.size()==size*size&&random.State().game==7&&random.State().feedback==9);
        CHECK(effects.events.back().kind==RemovalExplosionEventKind::Wait&&effects.events.back().value==100);
    }
    // Missing a later sprite metric rolls back prior draws, dirty changes,
    // sound state and the entire previous request/event packet.
    unsigned profile=192;RemovalExplosionInput in;in.size=4;in.receiverZoom=2;in.activeZoom=-1;in.baseX=32767;in.baseY=-32768;
    RemovalExplosionRuntime runtime{{11,22,33,44},0};Random random({7,11,9});std::vector<MarkerSpriteMetrics> metrics(1500,{8,8});
    RemovalExplosionEffects effects;std::string error;CHECK(UpdateRemovalExplosionFrame(random,runtime,in,metrics,effects,error));
    random=Random({7,11,9});const auto saved=random.State();const auto dirty=runtime.dirty;const auto sound=runtime.soundStarted;
    const auto hash=OutputHash(runtime,random,effects);Random preview(saved);const auto first=1392+(preview.Crt()&3);preview.Crt();
    unsigned late=first;for(unsigned i=1;i<16&&late==first;++i){late=1392+(preview.Crt()&3);preview.Crt();}
    CHECK(late!=first);metrics[late].present=false;
    CHECK(!UpdateRemovalExplosionFrame(random,runtime,in,metrics,effects,error));
    CHECK(!error.empty()&&random.State().crt==saved.crt&&random.State().game==saved.game&&random.State().feedback==saved.feedback);
    CHECK(runtime.dirty.left==dirty.left&&runtime.dirty.top==dirty.top&&runtime.dirty.right==dirty.right&&runtime.dirty.bottom==dirty.bottom&&runtime.soundStarted==sound);
    CHECK(OutputHash(runtime,random,effects)==hash);
    // A caller can consume timer effects between frames, then resume with the
    // resulting streams. The frame function must not retain a stale RNG copy.
    metrics[late].present=true;in.size=2;in.frame=0;random=Random({7,11,9});runtime.soundStarted=0;
    CHECK(UpdateRemovalExplosionFrame(random,runtime,in,metrics,effects,error));
    random.Crt();random.Game(19);random.Feedback(17);Random resumed(random.State());for(unsigned i=0;i<8;++i)resumed.Crt();
    in.frame=1;CHECK(UpdateRemovalExplosionFrame(random,runtime,in,metrics,effects,error));
    CHECK(random.State().crt==resumed.State().crt&&random.State().game==resumed.State().game&&random.State().feedback==resumed.State().feedback);
    unsigned sounds=0;for(const auto& e:effects.events)if(e.kind==RemovalExplosionEventKind::Sound)++sounds;CHECK(sounds==0);
    // Reject unverified footprint/receiver domains before any publication.
    const auto validHash=OutputHash(runtime,random,effects);in.size=0;
    CHECK(!UpdateRemovalExplosionFrame(random,runtime,in,metrics,effects,error));CHECK(OutputHash(runtime,random,effects)==validHash);
    in.size=5;CHECK(!UpdateRemovalExplosionFrame(random,runtime,in,metrics,effects,error));CHECK(OutputHash(runtime,random,effects)==validHash);
    in.size=2;in.frame=2;CHECK(!UpdateRemovalExplosionFrame(random,runtime,in,metrics,effects,error));CHECK(OutputHash(runtime,random,effects)==validHash);
    in.frame=1;in.receiverZoom=3;CHECK(!UpdateRemovalExplosionFrame(random,runtime,in,metrics,effects,error));CHECK(OutputHash(runtime,random,effects)==validHash);
    return 0;
}
