#include "sim/BridgeRemoval.h"
#include "bridge_chain_fixture.h"
#include "bridge_chain_expected.h"
#include "sim/BuildingCatalog.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <memory>
#include <cstdio>
#include <stdexcept>
using namespace sc2k::sim;
#define CHECK(c) do{if(!(c)){std::fprintf(stderr,"FAIL bridge chain:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
int main()
{
    static_assert(std::size(bridgeChainExpected)==188,"Complete native bridge-chain corpus required");
    for(unsigned profile=0;profile<std::size(bridgeChainExpected);++profile){ChainFixture f(profile);std::string error;const auto catalog=f.Catalog();
        if(profile==182){CHECK(!catalog.QueryOrigin(*f.city,f.f.x,f.f.y,0));const auto raw=catalog.QueryRemovalOrigin(*f.city,f.f.x,f.f.y,0);CHECK(raw&&raw->x==17&&raw->y==128&&raw->size==2);}
        const auto original=f.city->xbld;f.trace.Root(*f.city,f.f.x,f.f.y,f.f.animated,f.f.receiver);
        auto operation=BridgeRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,{static_cast<std::int16_t>(f.f.x),static_cast<std::int16_t>(f.f.y),static_cast<std::uint16_t>(f.f.receiver),f.f.animated,false},f.Environment(),catalog,f.entities,error);CHECK(operation);f.trace.Entry(operation->EntryEffects().acquireBitmapBuffer,operation->EntryEffects().entity);
        if(profile==0){const auto& read=static_cast<const BridgeRemovalOperation&>(*operation);CHECK(read.City().xbld==original);
            for(unsigned owner=0;owner<4;++owner){bool rejected=false;try{if(owner==0)operation->City();else if(owner==1)operation->State();else if(owner==2)operation->Streams();else operation->Runtime();}catch(const std::logic_error&){rejected=true;}CHECK(rejected);}
        }
        unsigned advances=0;
        while(operation->Stage()!=BridgeRemovalStage::Complete){CHECK(++advances<30);BridgeRemovalStepEffects step;CHECK(operation->Advance(f.Environment(),f.Resources(),step,error));f.trace.Bridge(step);
            if(operation->Stage()==BridgeRemovalStage::Waiting){BridgeRemovalStepEffects untouched;untouched.events.push_back({BridgeRemovalEventKind::Sound,0,0,77,{}});CHECK(!operation->Advance(f.Environment(),f.Resources(),untouched,error));CHECK(untouched.events.size()==1&&untouched.events[0].value==77);CHECK(!operation->Commit(*f.city,*f.state,f.random,f.runtime,error));f.Wait(operation->Streams(),operation->Runtime());CHECK(operation->ResumeAfterWait(error));}
            else if(operation->Stage()==BridgeRemovalStage::NestedRemoval){const auto& request=operation->PendingRemoval();const int x=request.X(),y=request.Y();const auto env=f.Environment(true);
                CHECK(request.ViewToken()==0x2003000);f.trace.Root(operation->City(),x,y,true,env.tile.view.zoom);
                auto child=PlantRemovalOperation::Begin(operation->City(),operation->State(),operation->Streams(),operation->Runtime(),{static_cast<std::int16_t>(x),static_cast<std::int16_t>(y),static_cast<std::uint16_t>(env.tile.view.zoom),true,false},{env.tile,env.redraw},catalog,f.entities,error);CHECK(child);f.trace.Entry(child->EntryEffects().acquireBitmapBuffer,child->EntryEffects().entity);
                while(child->Stage()!=PlantRemovalStage::Complete){const auto current=f.Environment(true);PlantRemovalStepEffects frame;CHECK(child->Advance({current.tile,current.redraw},{f.tiles,f.entities,f.names,f.sprites,f.metrics},frame,error));f.trace.Plant(frame);
                    if(child->Stage()==PlantRemovalStage::Waiting){f.Wait(child->Streams(),child->Runtime());CHECK(child->ResumeAfterWait(error));}
                }
                CHECK(child->Commit(operation->City(),operation->State(),operation->Streams(),operation->Runtime(),error));
                if(profile==168||profile==187){const auto under=operation->City().xund;const auto buildings=operation->City().xbld;const auto crt=operation->Streams().State().crt;operation->City().xund.reset();
                    CHECK(!operation->ResumeAfterNestedRemoval(f.Environment(),f.terrain,error));CHECK(operation->Stage()==BridgeRemovalStage::ChildReturnPending);
                    bool rejected=false;try{operation->PendingRemoval();}catch(const std::logic_error&){rejected=true;}CHECK(rejected);
                    CHECK(operation->City().xbld==buildings&&operation->Streams().State().crt==crt);operation->City().xund=under;
                }
                CHECK(operation->ResumeAfterNestedRemoval(f.Environment(),f.terrain,error));
            }
        }
        CHECK(f.city->xbld==original);CHECK(operation->Commit(*f.city,*f.state,f.random,f.runtime,error));
        if(f.Packet()!=bridgeChainExpected[profile]){std::fprintf(stderr,"Native chain profile%u expected%08X actual%08X roots%zu waits%u\n",profile,bridgeChainExpected[profile],f.Packet(),f.trace.roots.size(),f.trace.waits);return 1;}
        CHECK(f.random.State().game==7&&f.random.State().feedback==9);CHECK(!operation->Commit(*f.city,*f.state,f.random,f.runtime,error));
    }
    // Unsafe size1 reads fail the operation without publishing its private
    // prefix. The right edge fails after a real span has already been removed.
    for(const int x:{0,127}){ChainFixture f(0);std::string error;f.city->xbld.fill(0);f.city->xbld[x*128+28]=0x51;f.city->xbit[x*128+28]=2;
        const auto before=f.Packet();auto operation=BridgeRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,{static_cast<std::int16_t>(x),28,0,false,false},f.Environment(),f.Catalog(),f.entities,error);CHECK(operation);
        BridgeRemovalStepEffects untouched;untouched.events.push_back({BridgeRemovalEventKind::Sound,0,0,77,{}});
        CHECK(!operation->Advance(f.Environment(),f.Resources(),untouched,error));CHECK(operation->Stage()==BridgeRemovalStage::Failed&&untouched.events.size()==1&&untouched.events[0].value==77);
        CHECK(f.Packet()==before&&!operation->Commit(*f.city,*f.state,f.random,f.runtime,error));
        bool rejected=false;try{operation->City();}catch(const std::logic_error&){rejected=true;}CHECK(rejected);rejected=false;
        try{static_cast<const BridgeRemovalOperation&>(*operation).City();}catch(const std::logic_error&){rejected=true;}CHECK(rejected);
    }
    for(unsigned control=0;control<7;++control){ChainFixture f(0);std::string error;BridgeRemovalInput input{18,28,0,false,false};auto catalog=f.Catalog();
        if(control==0)input.x=-1;else if(control==1)input.y=128;else if(control==2)f.city->xbld[18*128+28]=0x3f;
        else if(control==3)f.city->xbld[18*128+28]=0x49;
        else if(control==4){f.city->xbld[18*128+28]=0x70;catalog=BuildingCatalog(std::nullopt,std::nullopt,std::nullopt);}
        else if(control==5){f.city->xbld[18*128+28]=0x70;f.sizes[0]=2;catalog=f.Catalog();}
        else{input.animated=true;input.receiverZoom=3;}
        const auto before=f.Packet();CHECK(!BridgeRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,input,f.Environment(),catalog,f.entities,error));CHECK(!error.empty()&&f.Packet()==before);
    }
    // Whole-window invalidation belongs to the cached receiver identity. Real
    // dispatch may advance every stream before the common redraw resumes.
    {ChainFixture f(3);std::string error;f.runtime.rasterClip={1,2,3,4};f.runtime.shadowMode=0xa5;f.runtime.bufferBound=true;auto operation=BridgeRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,{static_cast<std::int16_t>(f.f.x),static_cast<std::int16_t>(f.f.y),0,true,true},f.Environment(),f.Catalog(),f.entities,error);CHECK(operation);
        BridgeRemovalStepEffects step;CHECK(operation->Advance(f.Environment(),f.Resources(),step,error));CHECK(operation->Stage()==BridgeRemovalStage::Waiting);
        bool prepared=false;for(const auto& e:step.events)if(e.kind==BridgeRemovalEventKind::PrepareRaster){CHECK(e.rectangle&&e.rectangle->left==0&&e.rectangle->top==-1000&&e.rectangle->right==0&&e.rectangle->bottom==0);prepared=true;}CHECK(prepared);
        CHECK(operation->Runtime().rasterClip.left==0&&operation->Runtime().rasterClip.top==0&&operation->Runtime().rasterClip.right==0&&operation->Runtime().rasterClip.bottom==0);
        CHECK(operation->Runtime().shadowMode==0xa5&&operation->Runtime().bufferBound);
        bool whole=false;for(const auto& e:step.events)if(e.kind==BridgeRemovalEventKind::InvalidateReceiver)whole=!e.rectangle;CHECK(whole);
        operation->Streams().Game(19);operation->Streams().Feedback(7);const auto after=operation->Streams().State();f.Wait(operation->Streams(),operation->Runtime());
        CHECK(operation->ResumeAfterWait(error));CHECK(operation->Advance(f.Environment(),f.Resources(),step,error));CHECK(operation->Commit(*f.city,*f.state,f.random,f.runtime,error));CHECK(f.random.State().game==after.game&&f.random.State().feedback==after.feedback);
    }
    {ChainFixture f(0);std::string error;auto operation=BridgeRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,{18,28,65535,false,false},f.Environment(),f.Catalog(),f.entities,error);CHECK(operation);
        BridgeRemovalStepEffects step;CHECK(operation->Advance(f.Environment(),f.Resources(),step,error));CHECK(operation->Stage()==BridgeRemovalStage::Complete);
    }
    {ChainFixture f(0);std::string error;f.state->events.native004B341C=5;
        (*f.city->xthg)[5*12]=1;(*f.city->xthg)[5*12+3]=18;(*f.city->xthg)[5*12+4]=28;
        f.entities.upper[1]=10;f.entities.lower[1]=20;f.entities.halfWidth[1]=8;auto environment=f.Environment();environment.tile.view.automaticInvalidate=1;
        auto operation=BridgeRemovalOperation::Begin(*f.city,*f.state,f.random,f.runtime,{18,28,0,false,false},environment,f.Catalog(),f.entities,error);CHECK(operation&&operation->EntryEffects().entity.invalidateActive);
        CHECK(static_cast<const BridgeRemovalOperation&>(*operation).Runtime().dirty.top!=-1000);CHECK(f.runtime.dirty.top==-1000);
    }
}
