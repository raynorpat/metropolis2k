#include "sim/AnnualMicro.h"
#include "sim/CityModel.h"
#include "sim/SimulationState.h"
#include "sim/Random.h"
#include <algorithm>
#include <stdexcept>
#include <utility>
#include <memory>
#include <limits>
#include <type_traits>
namespace sc2k::sim {
namespace {
std::int32_t I(std::uint32_t v){return v<=0x7fffffffu?static_cast<std::int32_t>(v):-1-static_cast<std::int32_t>(0xffffffffu-v);}
std::int16_t W(std::int64_t v){const auto w=static_cast<std::uint16_t>(v);return static_cast<std::int16_t>(w<32768?int(w):int(w)-65536);}
int Add(int a,int b){return I(static_cast<std::uint32_t>(a)+static_cast<std::uint32_t>(b));}
int Sub(int a,int b){return I(static_cast<std::uint32_t>(a)-static_cast<std::uint32_t>(b));}
int Mul(int a,int b){return I(static_cast<std::uint32_t>(a)*static_cast<std::uint32_t>(b));}
int Div(int a,int b)
{
    if(b==0||(a==(-2147483647-1)&&b==-1))throw std::domain_error("Annual XMIC reached a native division fault");
    return a/b;
}
int Sar1(int a){return I((static_cast<std::uint32_t>(a)>>1)|(a<0?0x80000000u:0));}
struct Record
{
    std::uint8_t* p;
    unsigned Get(unsigned offset)const{return unsigned(p[offset])*256+p[offset+1];}
    void Set(unsigned offset,std::int64_t v){const auto w=static_cast<std::uint16_t>(v);p[offset]=static_cast<std::uint8_t>(w>>8);p[offset+1]=static_cast<std::uint8_t>(w);}
    void Age(int v){p[1]=static_cast<std::uint8_t>(v);}
};
}
struct AnnualMicroOperation::Impl
{
    CityModel city;SimulationState state;Random random;AnnualMicroRuntime context{0,""};DirtyRedrawRuntime redraw;
    AnnualMicroView view;AnnualMicroEffects effects;AnnualMicroStage stage=AnnualMicroStage::Ready;
    unsigned slot=1,cachedKind=0;
    int regionalCount=0,policeCount=0,schoolCount=0,collegeCount=0,hospitalCount=0;
    std::int16_t previousModifier=0;std::uint32_t populationPer50=0;
    std::uint16_t crimeSupport=0;std::uint32_t feedback=0;
    bool lowEducation=false,highCrime=false;
    enum class Cursor{Rows,AfterPlantNotice,RegionalScan,RegionalDone};Cursor cursor=Cursor::Rows;
    unsigned regionalSlotCount=0,scan=0;
    std::optional<AnnualMicroNotice> pendingNotice;
    std::optional<std::uint16_t> pendingMessage;
    std::optional<std::array<std::int16_t,2>> pendingLocation;
    struct Frame {std::uint64_t id;AnnualMicroView receiver;std::unique_ptr<RemovalOperation> operation;};
    std::vector<Frame> frames;std::uint64_t nextCall=1;
    RemovalOperation* Child()const{return frames.empty()?nullptr:frames.back().operation.get();}
    void RequireReadable()const{if(stage==AnnualMicroStage::Failed||stage==AnnualMicroStage::Committed)throw std::logic_error("Annual XMIC owners are unavailable");}
    void RequireWorking()const{
        RequireReadable();if(stage==AnnualMicroStage::Complete)throw std::logic_error("Annual XMIC owners are sealed");
        if(Child()){const auto s=Child()->Stage();if(s==RemovalStage::Ready||s==RemovalStage::Complete||s==RemovalStage::Failed||s==RemovalStage::Committed)throw std::logic_error("Annual removal mutable owners require a callback boundary");}
    }
    void Message(std::uint16_t id){pendingMessage=id;effects.dialogs.push_back(id);stage=AnnualMicroStage::NeedsMessage;}
    bool ScanRegional()
    {
        for(;scan<128*128;++scan)if(city.xbld[scan]==0xfe){
            pendingLocation=std::array<std::int16_t,2>{static_cast<std::int16_t>(scan/128),static_cast<std::int16_t>(scan%128)};
            stage=AnnualMicroStage::NeedsPlantRemoval;return true;
        }
        state.treasury=Add(state.treasury,Mul(static_cast<int>(regionalSlotCount),100000));
        cursor=Cursor::RegionalDone;Message(0x212);return true;
    }
    bool PlantDecision(const std::optional<PlantRenewalCosts>& costs,std::string& error)
    {
        auto* record=city.xmic->data()+slot*8;
        if(record[1]<=50)return true;
        if(!city.xtxt){error="Annual XMIC plant lookup requires XTXT";return false;}
        unsigned location=0;bool found=false;
        for(unsigned x=0;x<128&&!found;++x)for(unsigned y=0;y<128;++y){
            const auto text=(*city.xtxt)[x*128+y];
            if(text>50&&text<201&&int(text)-int(slot)==51){location=(y<<8)|x;found=true;break;}
        }
        if(location==0)return true;
        if(state.settings.eventSuppression!=0){
            if(!costs){error="Annual XMIC plant renewal costs are unavailable";return false;}
            const auto cost=(*costs)[cachedKind-0xc9];
            if(state.treasury>=cost){state.treasury=Sub(state.treasury,cost);record[1]=0;return true;}
        }
        pendingLocation=std::array<std::int16_t,2>{static_cast<std::int16_t>(location&255),static_cast<std::int16_t>(location>>8)};
        stage=state.settings.autoGoto!=0?AnnualMicroStage::NeedsCenter:AnnualMicroStage::NeedsPlantRemoval;return true;
    }
    bool Run(const std::optional<PlantRenewalCosts>& costs,const NoticeInsertionInputs& notices,std::string& error);
};
bool AnnualMicroOperation::Impl::Run(const std::optional<PlantRenewalCosts>& costs,const NoticeInsertionInputs& notices,std::string& error)
{
    if(cursor==Cursor::RegionalScan)return ScanRegional();
    if(cursor==Cursor::RegionalDone){stage=AnnualMicroStage::Complete;return true;}
    if(!city.xmic||!state.utilities){error="Annual XMIC requires records and utility runtime";return false;}
    auto& records=*city.xmic;auto& messages=state.messages;auto& next=random;auto& output=effects;
    auto& modifier=state.policeStrengthModifier;
    const auto count=[&](unsigned id){return int(state.buildingTileCounts[id]);};
    const auto rate=[&](unsigned id){return state.accounts[id].rate;};
    const auto cap=[&](int argument,int divisor){
        const int bound=W(argument);int d=W(divisor);if(d==0)d=100;
        const auto liveRegional=(count(0xfe)+count(0xfb)+count(0xfc)+count(0xfd))/16;
        const auto adjustment=static_cast<std::uint32_t>(liveRegional)>140u?
            static_cast<std::uint32_t>(liveRegional)*20000u-2800000u:0u;
        const auto q=(state.feedback.native004B20C4+adjustment+state.census.population)/static_cast<std::uint32_t>(d);
        const auto low=static_cast<std::uint16_t>(q);
        return static_cast<unsigned>(static_cast<std::uint16_t>(bound<=int(low)?bound:int(low)));
    };
    const auto crt=[&](){++output.draws[1];return int(next.Crt());};
    const auto game=[&](){++output.draws[0];return int(next.Game(100));};
    const auto lfsr=[&](unsigned bound){++output.draws[2];return int(next.Feedback(bound));};
    const auto notice=[&](unsigned id,unsigned parameter){
        if(!InsertNotice(messages,notices,static_cast<std::int16_t>(id),static_cast<std::uint8_t>(parameter),error))return false;
        output.notices.push_back({static_cast<std::uint16_t>(id),static_cast<std::uint8_t>(parameter)});return true;
    };
    try{
        if(cursor==Cursor::AfterPlantNotice){
            if(!PlantDecision(costs,error))return false;
            if(stage!=AnnualMicroStage::Ready)return true;
            cursor=Cursor::Rows;++slot;
        }
        for(;slot<150;++slot){
            Record r{records.data()+slot*8};const unsigned kind=r.p[0];int v=0;unsigned a=0,b=0;
            switch(kind){
            case 0xc6:case 0xc7:r.Set(2,count(0xc6)+count(0xc7));r.Set(4,W(r.Get(2))*20);break;
            case 0xc8:r.Set(2,count(0xc8));r.Set(4,count(0xc8)*4);break;
            case 0xc9:case 0xca:case 0xcb:case 0xcc:case 0xcd:case 0xce:case 0xcf:{
                cachedKind=kind;cursor=Cursor::AfterPlantNotice;
                r.Age(r.p[1]+1);r.Set(4,static_cast<std::uint32_t>(state.utilities->powerMetric)+(crt()&7));
                if(r.p[1]>48&&!notice(36,kind-0xc9))return false;
                if(r.p[1]>48&&state.settings.newspaperExtra!=0&&notices.resourcesUnavailable==0&&notices.suppressed==0){
                    pendingNotice=AnnualMicroNotice{36,static_cast<std::uint8_t>(kind-0xc9)};
                    stage=AnnualMicroStage::NeedsNewspaper;return true;
                }
                if(!PlantDecision(costs,error))return false;
                if(stage!=AnnualMicroStage::Ready)return true;
                cursor=Cursor::Rows;break;
            }
            case 0xd0:r.Set(2,cap(200,900));break;
            case 0xd1:
                r.Set(6,rate(7)/2);
                v=I(state.census.population/static_cast<unsigned>(std::max((schoolCount/9)*25,1))+(crt()&15));
                if(v>1000)v=(crt()&127)+1000;
                a=cap(v,30);r.Set(2,a);
                v=std::max(Add(Add(rate(7),crt()&7),int(r.p[1])*2-24),0);
                b=cap(v,120);r.Set(4,b);a=a*10/std::max(b,1u);
                r.Age(a<50?12:a<111?int(110-a)/5:0);break;
            case 0xd2:{
                r.Age(rate(5));r.Set(2,cap(W(rate(5))*2,90));
                const auto q=state.statistics.crime/static_cast<unsigned>(std::max(count(0xd2),1));r.Set(4,q);
                v=Add(crt()&15,Div(I(q),std::max(5-int(previousModifier),1)));r.Set(6,v);
                const int sum=Add(crimeSupport,v);crimeSupport=static_cast<std::uint16_t>(sum<65535?sum:65535);break;
            }
            case 0xd3:
                r.Age(rate(6));r.Set(2,cap(W(Sar1(rate(6))),70));r.Set(4,(r.Get(2)>>4)+1);r.Set(6,crt()%20+2);break;
            case 0xd4:
                r.Set(2,cap(Mul(count(0xd4),W(static_cast<std::uint32_t>(rate(9))*4u)),20));
                r.Set(4,W(rate(9)/10)*count(0xd4));break;
            case 0xd5:
                r.Set(2,std::min({r.Get(4)*412,65000u,std::min(state.census.population/6,65000u)}));
                r.Set(4,count(0x0d)+count(0xd5));r.Set(6,cap(r.Get(4)/9,120));break;
            case 0xd6:{
                r.Set(6,rate(8)/4);if(r.Get(6)<20&&!notice(38,0))return false;
                const auto population=state.demographics.cohorts[1].population+state.demographics.cohorts[2].population;
                v=I(population/static_cast<unsigned>(std::max(collegeCount/9,1))+(crt()&15));
                if(v>1500)v=(crt()&255)+1500;
                a=cap(v,20);r.Set(2,a);
                v=std::max(Add(Add(crt()&7,Div(Mul(rate(8),6),10)),int(r.p[1])-12),0);
                b=cap(v,100);r.Set(4,b);a/=std::max(b,1u);v=a<15?12:a<52?int(51-a)/3:0;r.Age(v);
                if(v<4)lowEducation=true;break;
            }
            case 0xd7:{
                const auto liveRegional=(count(0xfe)+count(0xfb)+count(0xfc)+count(0xfd))/16;
                const auto regional=liveRegional<141?0u:static_cast<unsigned>((liveRegional-140)*20000);
                a=(regional+state.feedback.native004B20C4+state.census.population)/static_cast<unsigned>(std::max(count(0xd7),1));
                if(I(a)>25000)a=25000-(crt()&255);
                a=cap(W(a),5);r.Set(2,a+(crt()&255));r.Age((crt()&31)+9);break;
            }
            case 0xd8:
                v=int(r.Get(2)-(r.Get(2)>>2))+int(state.feedback.native004B3030)/std::max(policeCount,1);
                if(v>10000)v=(crt()&1023)+10000;
                r.Set(2,cap(W(v),20));r.Set(4,cap(W(rate(5))*3,120));v/=100;r.Set(6,v);modifier=W(int(modifier)+v);
                if(v>105)highCrime=true;
                if(v<91)r.Age(0);
                else{const int draw=crt(),divisor=Add(v-90,Div(Sub(100,rate(5)),10));Div(draw,divisor);r.Age(draw%divisor);}
                break;
            case 0xd9:
                r.Set(6,rate(9));v=I(state.demographics.cohorts[3].population/static_cast<unsigned>(std::max(hospitalCount/16,1))+(crt()&31));
                if(v>5000)v=(crt()&511)+5000;
                a=cap(W(v),30);r.Set(2,a);
                v=std::max(Add(Add(crt()&15,Mul(rate(9),2)),int(r.p[1])*4-48),0);
                b=cap(W(v),100);r.Set(4,b);a=a*4/std::max(b,1u);r.Age(a<50?12:a<111?int(110-a)/5:0);break;
            case 0xda:r.Age(game());r.Set(2,game());r.Set(4,game());r.Set(6,game());break;
            case 0xdb:r.Set(4,crt()%42);break;
            case 0xe9:r.Set(2,count(0xe9));r.Set(6,state.utilities->native004B1200);break;
            case 0xec:r.Set(2,count(0xec)/4);r.Set(4,count(0xec));r.Set(6,state.utilities->native004B11A0);break;
            case 0xed:r.Set(2,count(0xed)/4);r.Set(6,state.utilities->native004B11A4);break;
            case 0xf3:r.Set(4,context.native004D1794);if(r.Get(6)!=0){r.Set(6,r.Get(6)-1);r.Age(r.p[1]+1);}break;
            case 0xf4:case 0xfa:
                r.Age((crt()&7)+int(state.utilities->waterMetric&255));r.Set(2,crt()%100);
                r.Set(4,std::min(populationPer50,static_cast<unsigned>((crt()&31)+135)));break;
            case 0xf5:
                r.Set(2,cap(Mul(count(0xf5),W(static_cast<std::uint32_t>(rate(8))*4u)),18));
                v=Add(r.Get(4),Mul(Sub(rate(8),50),count(0xf5)));if(v>0&&v<32000)r.Set(4,v);
                v=Div(Mul(Mul(count(0xf5),rate(8)),300),I(state.census.population)<1?1:I(state.census.population));
                r.Age(std::min(v,12));break;
            case 0xf8:{const int draw=lfsr(20);r.Set(2,cap(draw+count(0xf8)*8,150));break;}
            case 0xfb:case 0xfc:case 0xfd:case 0xfe:
                if(kind==0xfe)++regionalSlotCount;
                a=cap(W(r.Get(2)*100),std::max(regionalCount,1)*20);
                v=Mul(Add(Div(Sub(Sub(Sub(60,rate(1)),rate(0)),rate(2)),6),int(r.p[1])-10),200);
                v=Add(Add(std::min(v,int(a)),r.Get(4)/50),r.Get(4));v=std::min(v,int(r.Get(2)*1000));
                r.Set(4,Add(v,lfsr(64)));feedback+=r.Get(4);break;
            case 0xff:{
                auto length=context.locale.find('\0');if(length==std::string::npos)length=context.locale.size();
                for(std::size_t i=0;i<length;++i){const auto ch=static_cast<unsigned char>(context.locale[i]);
                    if(ch>=128){error="Annual XMIC requires non-ASCII CharLowerA semantics";return false;}
                    if(ch>='A'&&ch<='Z')context.locale[i]=static_cast<char>(ch-'A'+'a');}
                if(context.locale.compare(0,length,"aus")==0){
                    r.Set(2,(state.census.population>>3)+(crt()&1023));r.Age(crt()&127);r.Set(4,(crt()&127)+10);
                }else{
                    r.Age(crt());a=(state.census.population>>3)+(crt()&1023);r.Set(2,a);
                    r.Set(4,(crt()&127)+a/8);r.Set(6,(crt()&63)+a/16);
                }break;
            }
            default:break;
            }
        }
        state.feedback.native004B20C4=feedback;state.feedback.native004B3030=crimeSupport;
        state.policeStrengthModifier=policeCount<1||int(modifier)/policeCount>79?0:1;
        state.utilities->native004B11A0=state.utilities->native004B11A4=state.utilities->native004B1200=0;
        if(lowEducation&&!notice(38,0))return false;
        if(highCrime&&!notice(37,0))return false;
        if(count(0xfe)/16>300&&feedback>6000000){cursor=Cursor::RegionalScan;Message(0x211);return true;}
    }catch(const std::domain_error& fault){error=fault.what();return false;}
    stage=AnnualMicroStage::Complete;error.clear();return true;
}
AnnualMicroOperation::AnnualMicroOperation():impl_(std::make_unique<Impl>()){}
AnnualMicroOperation::~AnnualMicroOperation()=default;
std::unique_ptr<AnnualMicroOperation> AnnualMicroOperation::Begin(const CityModel& city,const SimulationState& state,
    const Random& random,const AnnualMicroRuntime& runtime,const DirtyRedrawRuntime& redraw,AnnualMicroView view,std::string& error)
{
    if(!city.xmic||!state.utilities){error="Annual XMIC requires records and utility runtime";return {};}
    auto work=std::unique_ptr<AnnualMicroOperation>(new AnnualMicroOperation);auto& next=*work->impl_;
    next.city=city;next.state=state;next.random=random;next.context=runtime;next.redraw=redraw;next.view=view;
    const auto count=[&](unsigned id){return int(state.buildingTileCounts[id]);};
    next.regionalCount=(count(0xfe)+count(0xfb)+count(0xfc)+count(0xfd))/16;
    next.policeCount=count(0xd8)/16;next.schoolCount=count(0xd1);next.collegeCount=count(0xd6);next.hospitalCount=count(0xd9);
    next.previousModifier=state.policeStrengthModifier;next.populationPer50=state.census.population/50;
    next.state.policeStrengthModifier=0;error.clear();return work;
}
AnnualMicroStage AnnualMicroOperation::Stage()const{return impl_->stage;}
const AnnualMicroEffects& AnnualMicroOperation::Effects()const{return impl_->effects;}
std::optional<AnnualMicroNotice> AnnualMicroOperation::PendingNotice()const{return impl_->pendingNotice;}
std::optional<std::uint16_t> AnnualMicroOperation::PendingMessage()const{return impl_->pendingMessage;}
std::optional<std::array<std::int16_t,2>> AnnualMicroOperation::PendingLocation()const{return impl_->pendingLocation;}
CityModel& AnnualMicroOperation::City(){impl_->RequireWorking();return impl_->Child()?impl_->Child()->City():impl_->city;}
SimulationState& AnnualMicroOperation::State(){impl_->RequireWorking();return impl_->Child()?impl_->Child()->State():impl_->state;}
Random& AnnualMicroOperation::Streams(){impl_->RequireWorking();return impl_->Child()?impl_->Child()->Streams():impl_->random;}
AnnualMicroRuntime& AnnualMicroOperation::Runtime(){impl_->RequireWorking();return impl_->context;}
DirtyRedrawRuntime& AnnualMicroOperation::Redraw(){impl_->RequireWorking();return impl_->Child()?impl_->Child()->Runtime():impl_->redraw;}
const CityModel& AnnualMicroOperation::City()const{impl_->RequireReadable();return impl_->Child()?std::as_const(*impl_->Child()).City():impl_->city;}
const SimulationState& AnnualMicroOperation::State()const{impl_->RequireReadable();return impl_->Child()?std::as_const(*impl_->Child()).State():impl_->state;}
const Random& AnnualMicroOperation::Streams()const{impl_->RequireReadable();return impl_->Child()?std::as_const(*impl_->Child()).Streams():impl_->random;}
const AnnualMicroRuntime& AnnualMicroOperation::Runtime()const{impl_->RequireReadable();return impl_->context;}
const DirtyRedrawRuntime& AnnualMicroOperation::Redraw()const{impl_->RequireReadable();return impl_->Child()?std::as_const(*impl_->Child()).Runtime():impl_->redraw;}
bool AnnualMicroOperation::Advance(const std::optional<PlantRenewalCosts>& costs,const NoticeInsertionInputs& notices,std::string& error)
{
    if(impl_->stage!=AnnualMicroStage::Ready){error="Annual XMIC is not ready to advance";return false;}
    if(!impl_->Run(costs,notices,error)){impl_->stage=AnnualMicroStage::Failed;return false;}
    error.clear();return true;
}
bool AnnualMicroOperation::ResumeAfterCallback(std::string& error)
{
    if(impl_->stage==AnnualMicroStage::NeedsNewspaper){impl_->pendingNotice.reset();impl_->stage=AnnualMicroStage::Ready;}
    else if(impl_->stage==AnnualMicroStage::NeedsCenter)impl_->stage=AnnualMicroStage::NeedsPlantRemoval;
    else if(impl_->stage==AnnualMicroStage::NeedsMessage){impl_->pendingMessage.reset();impl_->stage=AnnualMicroStage::Ready;}
    else{error="Annual XMIC has no pending callback";return false;}
    error.clear();return true;
}
bool AnnualMicroOperation::StartPlantRemoval(std::uint32_t receiverToken,std::uint16_t receiverZoom,
    const RemovalEnvironment& environment,const BuildingCatalog& catalog,const EntityDirtyTables& entities,std::string& error)
{
    auto& next=*impl_;
    if(next.stage!=AnnualMicroStage::NeedsPlantRemoval||!next.pendingLocation||receiverToken==0||receiverToken!=next.view.receiverToken){
        error="Annual plant removal requires its captured receiver and pending location";return false;
    }
    const auto& point=*next.pendingLocation;
    if(next.nextCall==std::numeric_limits<std::uint64_t>::max()){error="Annual removal call identity exhausted";return false;}
    next.frames.reserve(1);
    auto child=RemovalOperation::Begin(next.city,next.state,next.random,next.redraw,
        {point[0],point[1],receiverZoom,true,next.view.mainReceiver},environment,catalog,entities,error);
    if(!child)return false;
    next.frames.push_back({next.nextCall,next.view,std::move(child)});++next.nextCall;
    next.stage=AnnualMicroStage::Removing;error.clear();return true;
}
const RemovalOperation* AnnualMicroOperation::PendingPlant()const{return impl_->Child();}
std::uint64_t AnnualMicroOperation::RemovalCallId()const{return impl_->frames.empty()?0:impl_->frames.back().id;}
std::size_t AnnualMicroOperation::RemovalDepth()const{return impl_->frames.size();}
std::optional<AnnualMicroView> AnnualMicroOperation::RemovalView()const{return impl_->frames.empty()?std::nullopt:std::optional<AnnualMicroView>(impl_->frames.back().receiver);}
bool AnnualMicroOperation::AdvancePlantRemoval(const RemovalEnvironment& environment,const RemovalResources& resources,
    RemovalStepEffects& effects,std::string& error)
{
    if(impl_->stage!=AnnualMicroStage::Removing||!impl_->Child()){error="Annual XMIC has no active removal child";return false;}
    try {
        if(!impl_->Child()->Advance(environment,resources,effects,error)){
            if(impl_->Child()->Stage()==RemovalStage::Failed)impl_->stage=AnnualMicroStage::Failed;
            return false;
        }
        auto& draws=impl_->effects.removalDraws;
        std::visit([&](const auto& step){using T=std::decay_t<decltype(step)>;
            if constexpr(!std::is_same_v<T,std::monostate>){
                if constexpr(std::is_same_v<T,OrdinaryRemovalStepEffects>){if(step.frame)draws[1]+=step.frame->crtDraws;if(step.footprint)draws[1]+=step.footprint->crtDraws;}
                else if constexpr(std::is_same_v<T,BridgeRemovalStepEffects>){for(const auto& span:step.spans)draws[1]+=span.crtDraws;}
                else draws[1]+=step.crtDraws;
                if(step.redraw){draws[1]+=step.redraw->redraw.overlay.crtDraws;draws[2]+=step.redraw->redraw.overlay.feedbackDraws;}
            }
        },effects);
        error.clear();return true;
    }catch(...){impl_->stage=AnnualMicroStage::Failed;throw;}
}
bool AnnualMicroOperation::ResumePlantAfterPresent(std::string& error)
{
    if(impl_->stage!=AnnualMicroStage::Removing||!impl_->Child()){error="Annual XMIC has no active removal child";return false;}
    return impl_->Child()->ResumeAfterPresent(error);
}
bool AnnualMicroOperation::ResumePlantAfterFrontend(std::string& error)
{
    if(impl_->stage!=AnnualMicroStage::Removing||!impl_->Child()){error="Annual XMIC has no active removal child";return false;}
    return impl_->Child()->ResumeAfterFrontend(error);
}
bool AnnualMicroOperation::ResumePlantAfterWait(std::string& error)
{
    if(impl_->stage!=AnnualMicroStage::Removing||!impl_->Child()){error="Annual XMIC has no active removal child";return false;}
    return impl_->Child()->ResumeAfterWait(error);
}
bool AnnualMicroOperation::StartNestedRemoval(AnnualMicroView receiver,std::uint16_t zoom,const RemovalEnvironment& environment,
    const BuildingCatalog& catalog,const EntityDirtyTables& entities,std::string& error)
{
    auto& n=*impl_;
    if(n.stage!=AnnualMicroStage::Removing||!n.Child()||n.Child()->Stage()!=RemovalStage::NestedRemoval){error="Annual removal has no pending nested call";return false;}
    const auto& request=n.Child()->PendingRemoval();
    if(receiver.receiverToken==0||receiver.receiverToken!=request.ViewToken()){error="Nested removal requires the captured receiver";return false;}
    if(n.nextCall==std::numeric_limits<std::uint64_t>::max()){error="Annual removal call identity exhausted";return false;}
    n.frames.reserve(n.frames.size()+1);
    const auto& parent=std::as_const(*n.Child());
    auto child=RemovalOperation::Begin(parent.City(),parent.State(),parent.Streams(),parent.Runtime(),
        {request.X(),request.Y(),zoom,true,receiver.mainReceiver},environment,catalog,entities,error);
    if(!child)return false;
    n.frames.push_back({n.nextCall,receiver,std::move(child)});++n.nextCall;error.clear();return true;
}
std::optional<AnnualMicroView> AnnualMicroOperation::RemovalReturnView()const{
    if(impl_->Child()&&impl_->Child()->Stage()==RemovalStage::ChildReturnPending)return impl_->frames.back().receiver;
    if(impl_->frames.size()>1)return impl_->frames[impl_->frames.size()-2].receiver;
    return std::nullopt;
}
bool AnnualMicroOperation::FinishNestedRemoval(AnnualMicroView receiver,const RemovalEnvironment& environment,const TerrainReconstructionTables& terrain,std::string& error)
{
    auto& n=*impl_;
    if(n.stage!=AnnualMicroStage::Removing||!n.Child()){error="Annual removal has no active nested return";return false;}
    const auto target=RemovalReturnView();if(!target||receiver.receiverToken!=target->receiverToken||receiver.mainReceiver!=target->mainReceiver){error="Nested return requires the parent receiver";return false;}
    if(n.Child()->Stage()==RemovalStage::ChildReturnPending)return n.Child()->ResumeAfterNestedRemoval(environment,terrain,error);
    if(n.frames.size()<2||n.Child()->Stage()!=RemovalStage::Complete){error="Annual nested removal is not complete";return false;}
    auto& parent=*n.frames[n.frames.size()-2].operation;
    if(!n.Child()->Commit(parent.City(),parent.State(),parent.Streams(),parent.Runtime(),error))return false;
    n.frames.pop_back();
    return n.Child()->ResumeAfterNestedRemoval(environment,terrain,error);
}
bool AnnualMicroOperation::FinishPlantRemoval(std::string& error)
{
    auto& next=*impl_;
    if(next.stage!=AnnualMicroStage::Removing||next.frames.size()!=1||next.Child()->Stage()!=RemovalStage::Complete){error="Annual plant child is not complete";return false;}
    if(!next.Child()->Commit(next.city,next.state,next.random,next.redraw,error))return false;
    next.frames.clear();
    if(next.cursor==Impl::Cursor::RegionalScan){
        ++next.scan;next.pendingLocation.reset();next.stage=AnnualMicroStage::Ready;error.clear();return true;
    }
    if(!next.city.xmic){next.stage=AnnualMicroStage::Failed;error="Annual post-removal clear requires current XMIC";return false;}
    (*next.city.xmic)[next.slot*8]=0;++next.slot;next.cursor=Impl::Cursor::Rows;
    next.pendingLocation.reset();next.stage=AnnualMicroStage::Ready;error.clear();return true;
}
bool AnnualMicroOperation::Commit(CityModel& city,SimulationState& state,Random& random,AnnualMicroRuntime& runtime,
    DirtyRedrawRuntime& redraw,AnnualMicroEffects& effects,std::string& error)
{
    auto& next=*impl_;
    if(next.stage!=AnnualMicroStage::Complete){error="Annual XMIC is not complete";return false;}
    city=std::move(next.city);state=std::move(next.state);random=next.random;runtime=std::move(next.context);
    redraw=next.redraw;effects=std::move(next.effects);next.stage=AnnualMicroStage::Committed;error.clear();return true;
}
bool UpdateAnnualMicro(CityModel& city,SimulationState& state,Random& random,AnnualMicroRuntime& runtime,
    const std::optional<PlantRenewalCosts>& costs,const NoticeInsertionInputs& notices,AnnualMicroEffects& effects,std::string& error)
{
    DirtyRedrawRuntime redraw;auto work=AnnualMicroOperation::Begin(city,state,random,runtime,redraw,{},error);
    if(!work||!work->Advance(costs,notices,error))return false;
    if(work->Stage()!=AnnualMicroStage::Complete){
        error=work->Stage()==AnnualMicroStage::NeedsNewspaper?"Annual XMIC warning requires the extra-newspaper callback":
            work->Stage()==AnnualMicroStage::NeedsMessage?"Annual XMIC requires regional mass removal callbacks":"Annual XMIC requires plant removal";
        return false;
    }
    return work->Commit(city,state,random,runtime,redraw,effects,error);
}
}
