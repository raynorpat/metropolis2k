#include "tools/SimulationReport.h"
#include "tools/GameplayEncoding.h"
#include "tools/ReportHash.h"
#include <algorithm>
#include <climits>
#include <stdexcept>

namespace sc2k::tools {
namespace {
constexpr std::size_t maximumRecord=128u*1024u*1024u;
constexpr std::uint32_t maximumEntries=1000000;
using StringMap=std::map<std::string,std::string>;
void Require(bool condition,const char* message) { if(!condition)throw CanonicalDecodeError(message); }
std::string Hash(const CanonicalBytes& bytes) {
    std::string error;auto value=Sha256(bytes,error);if(!value)throw std::runtime_error(error);return *value;
}
bool Utf8(const std::string& text) {
    for(std::size_t i=0;i<text.size();) {
        const auto first=static_cast<unsigned char>(text[i++]);if(first<128)continue;
        unsigned length=0;std::uint32_t code=0,minimum=0;
        if(first>=0xc2&&first<=0xdf){length=1;code=first&31;minimum=0x80;}
        else if(first>=0xe0&&first<=0xef){length=2;code=first&15;minimum=0x800;}
        else if(first>=0xf0&&first<=0xf4){length=3;code=first&7;minimum=0x10000;}
        else return false;
        if(length>text.size()-i)return false;
        while(length--){const auto c=static_cast<unsigned char>(text[i++]);if((c&0xc0)!=0x80)return false;code=(code<<6)|(c&63);}
        if(code<minimum||code>0x10ffff||(code>=0xd800&&code<=0xdfff))return false;
    }
    return true;
}
std::string Quote(const std::string& text) {
    Require(Utf8(text),"report text is not valid UTF-8");
    static constexpr char hex[]="0123456789abcdef";
    std::string out="\"";
    for(unsigned char c:text) {
        if(c=='"'||c=='\\'){out+='\\';out+=static_cast<char>(c);}
        else if(c<32){out+="\\u00";out+=hex[c>>4];out+=hex[c&15];}
        else out+=static_cast<char>(c);
    }
    return out+'"';
}
std::string Hex(const CanonicalBytes& bytes) {
    static constexpr char hex[]="0123456789abcdef";std::string text; text.reserve(bytes.size()*2);
    for(auto value:bytes){text+=hex[value>>4];text+=hex[value&15];}return text;
}
int Nibble(char c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;}
bool Digest(const std::string& text) {
    return text.size()==64&&std::all_of(text.begin(),text.end(),[](char c){return Nibble(c)>=0;});
}
template<class Codec,class Map> void MapFields(Codec& codec,Map& fields) {
    auto count=static_cast<std::uint32_t>(fields.size());codec.Value(count);
    Require(count<=maximumEntries,"too many report fields");
    if constexpr(std::is_same_v<Codec,CanonicalDecoder>) {
        fields.clear();std::string previous;
        for(std::uint32_t i=0;i<count;++i){
            std::string key,value;codec.Value(key);codec.Value(value);
            Require(i==0||previous<key,"duplicate or unordered report field");previous=key;
            fields.emplace(std::move(key),std::move(value));
        }
    } else for(const auto& field:fields){codec.Value(field.first);codec.Value(field.second);}
}
template<class Codec,class Calendar> void CalendarFields(Codec& c,Calendar& v){c.Value(v.steps);c.Value(v.year);c.Value(v.month);c.Value(v.phase);c.Value(v.season);}
template<class Codec,class Random> void RandomFields(Codec& c,Random& v){c.Value(v.game);c.Value(v.crt);c.Value(v.feedback);}
template<class Codec,class Record> void Identity(Codec& c,Record& r) {
    c.Value(r.engineContract);c.Value(r.buildIdentity);c.Value(r.policy);MapFields(c,r.artifacts);MapFields(c,r.configuration);
    CalendarFields(c,r.start);RandomFields(c,r.initialRandom);c.Value(r.requested);c.Value(r.completed);
    auto outcome=static_cast<std::uint8_t>(r.outcome);c.Value(outcome);
    if constexpr(std::is_same_v<Codec,CanonicalDecoder>)r.outcome=static_cast<ReportOutcome>(outcome);
    c.Value(r.stopReason);
    if(c.Present(r.attempt)) {
        auto& a=*r.attempt;c.Value(a.step);c.Value(a.phase);c.Value(a.completed);c.Value(a.hostBoundary);c.Value(a.call);c.Value(a.detail);c.Value(a.pendingKind);
        c.Value(a.decisionId);c.Value(a.operationId);c.Value(a.callbackId);c.Value(a.stopCode);
    }
    c.Value(r.gameplay);
}
template<class Codec,class Record> void RecordFields(Codec& c,Record& r) {
    c.Tag("sc2k-report-record-v1");Identity(c,r);MapFields(c,r.metadata);c.Value(r.traceLimit);c.Value(r.traceTotal);
    auto count=static_cast<std::uint32_t>(r.trace.size());c.Value(count);Require(count<=maximumEntries,"too many trace records");
    if constexpr(std::is_same_v<Codec,CanonicalDecoder>)r.trace.resize(count);
    for(auto& entry:r.trace)c.Value(entry);
}
void CheckMap(const StringMap& map,bool digests) {
    Require(map.size()<=maximumEntries,"too many report fields");
    for(const auto& item:map){Require(!item.first.empty()&&Utf8(item.first)&&Utf8(item.second),"invalid report field text");if(digests)Require(Digest(item.second),"invalid artifact SHA-256");}
}
unsigned BaseYear(const sim::CalendarSnapshot& c) {
    Require(c.steps<=INT_MAX&&c.year>=c.steps/300&&c.year-c.steps/300<=SHRT_MAX,"invalid report calendar year or step");
    Require(c.phase==c.steps%25&&c.month==c.steps/25%12&&c.season==((c.month+1)%12)/3,"inconsistent report calendar");
    return c.year-c.steps/300;
}
std::unique_ptr<DecodedGameplayState> Validate(const SimulationReport& r) {
    Require(!r.engineContract.empty()&&!r.buildIdentity.empty()&&!r.policy.empty(),"report contract, build and policy are required");
    Require(Utf8(r.engineContract)&&Utf8(r.buildIdentity)&&Utf8(r.policy)&&Utf8(r.stopReason),"invalid report identity text");
    CheckMap(r.artifacts,true);CheckMap(r.configuration,false);CheckMap(r.metadata,false);
    Require(r.artifacts.count("city")!=0&&r.artifacts.count("table-manifest")!=0,"report city and compiled table identities are required");
    if(r.policy=="canonical-headless-v1")for(const auto* role:{"sprites-special","sprites-large","sprites-smallmed"})
        Require(r.artifacts.count(role)!=0,"canonical headless sprite artifact identity is missing");
    Require(r.requested<=INT_MAX&&r.completed<=r.requested,"invalid report tick counts");
    Require(static_cast<unsigned>(r.outcome)<=static_cast<unsigned>(ReportOutcome::ClockLimit),"unknown report outcome");
    if(r.outcome==ReportOutcome::RequestedComplete)Require(r.completed==r.requested&&!r.attempt,"requested completion has incomplete count or pending attempt");
    else Require(r.attempt.has_value()&&!r.stopReason.empty(),"incomplete outcome requires attempt and stop reason");
    if(r.attempt){const auto& a=*r.attempt;Require(a.phase<25&&Utf8(a.call)&&Utf8(a.detail)&&Utf8(a.pendingKind),"invalid attempted tick record");}
    Require(r.traceLimit<=maximumEntries&&r.trace.size()==(std::min)(r.traceTotal,std::uint64_t{r.traceLimit}),"inconsistent bounded trace");
    for(const auto& entry:r.trace)Require(Utf8(entry),"invalid trace UTF-8");
    Require(r.gameplay.size()<=maximumRecord,"gameplay payload is too large");
    std::string error;auto state=DecodeGameplayState(r.gameplay,error);if(!state)throw CanonicalDecodeError(error.c_str());
    const auto base=BaseYear(r.start);Require(BaseYear(state->calendar)==base,"report calendar base changed");
    Require(std::uint64_t{r.start.steps}+r.completed==state->calendar.steps,"completed count disagrees with gameplay calendar");
    if(r.attempt){
        const auto& a=*r.attempt;const auto& end=state->calendar;
        Require(a.step<=INT_MAX&&a.phase==a.step%25,"attempt step and phase disagree");
        if(a.hostBoundary){
            Require((r.outcome==ReportOutcome::Failed||r.outcome==ReportOutcome::MissingInput)&&!a.completed&&
                a.step==end.steps&&a.phase==end.phase&&!a.stopCode&&!a.decisionId&&!a.operationId&&!a.callbackId&&a.pendingKind.empty(),
                "invalid committed-boundary host failure");
        }else if(r.outcome==ReportOutcome::Terminal){
            Require(a.completed&&r.completed>0&&a.step==end.steps&&a.phase==22&&a.stopCode&&(*a.stopCode==0||*a.stopCode==2)&&
                !a.decisionId&&!a.operationId&&!a.callbackId&&a.pendingKind.empty()&&state->phase22,
                "terminal outcome does not describe a committed stopping tick");
            const auto& terminal=state->phase22->terminal;
            Require(terminal.scenarioActive==0&&terminal.cityActive==0&&terminal.requestedAppState==7&&terminal.pendingAppChange==1&&terminal.modal==0,
                "terminal outcome disagrees with committed terminal runtime");
        }else if(r.outcome==ReportOutcome::ClockLimit){
            Require(!a.completed&&end.steps==INT_MAX&&a.step==end.steps&&r.completed<r.requested&&
                !a.stopCode&&!a.decisionId&&!a.operationId&&!a.callbackId&&a.pendingKind.empty(),"clock-limit outcome is not saturated");
        }else{
            Require(!a.completed&&end.steps<INT_MAX&&a.step==end.steps+1&&r.completed<r.requested&&!a.stopCode,
                "incomplete outcome does not describe the next attempted tick");
            if(r.outcome==ReportOutcome::NeedsDecision)Require(a.phase==22&&a.decisionId&&*a.decisionId!=0&&a.pendingKind=="special-area-offer"&&!a.operationId&&!a.callbackId&&state->phase22,
                "decision outcome has no matching pending special-area choice");
        }
    }
    return state;
}
std::string CalendarJson(const sim::CalendarSnapshot& c) {
    return "{\"steps\": "+std::to_string(c.steps)+", \"year\": "+std::to_string(c.year)+", \"month\": "+std::to_string(c.month)+", \"phase\": "+std::to_string(c.phase)+", \"season\": "+std::to_string(c.season)+"}";
}
std::string RandomJson(const sim::RandomState& r){return "{\"game\": "+std::to_string(r.game)+", \"crt\": "+std::to_string(r.crt)+", \"feedback\": "+std::to_string(r.feedback)+"}";}
std::string MapJson(const StringMap& fields) {
    std::string text="{";bool first=true;for(const auto& field:fields){if(!first)text+=", ";first=false;text+=Quote(field.first)+": "+Quote(field.second);}return text+'}';
}
const char* OutcomeName(ReportOutcome o) {
    switch(o){case ReportOutcome::RequestedComplete:return "requested-complete";case ReportOutcome::MissingInput:return "missing-input";
    case ReportOutcome::NeedsDecision:return "needs-decision";case ReportOutcome::Failed:return "failed";case ReportOutcome::Terminal:return "terminal";case ReportOutcome::ClockLimit:return "clock-limit";}
    throw CanonicalDecodeError("unknown report outcome");
}
template<class Array> std::string Layer(const char* name,const Array& array) {
    std::uint64_t sum=0;for(auto value:array)sum+=value;CanonicalEncoder encoded;encoded.Value(array);
    return Quote(name)+": {\"size\": "+std::to_string(array.size())+", \"sum\": "+std::to_string(sum)+", \"sha256\": "+Quote(Hash(encoded.Bytes()))+"}";
}
template<class Array> std::string Layer(const char* name,const std::optional<Array>& array) {return array?Layer(name,*array):Quote(name)+": null";}
std::string Summary(const DecodedGameplayState& d) {
    const auto& c=d.city;const auto& s=d.state;
    std::string text="{\"calendar\": "+CalendarJson(d.calendar)+", \"random\": "+RandomJson(d.random)+
        ", \"population\": "+std::to_string(s.census.population)+", \"treasury\": "+std::to_string(s.treasury)+", \"utilities\": ";
    if(s.utilities)text+="{\"powerCapacity\": "+std::to_string(s.utilities->powerCapacity)+", \"powerMetric\": "+std::to_string(s.utilities->powerMetric)+
        ", \"waterSupply\": "+std::to_string(s.utilities->waterSupply)+", \"waterMetric\": "+std::to_string(s.utilities->waterMetric)+"}";
    else text+="null";
    text+=", \"statistics\": {\"landValue\": "+std::to_string(s.statistics.landValue)+", \"crime\": "+std::to_string(s.statistics.crime)+
        ", \"traffic\": "+std::to_string(s.statistics.traffic)+", \"pollution\": "+std::to_string(s.statistics.pollution)+"}, \"layers\": {";
    const std::string layers[]={Layer("ALTM",c.altm),Layer("XTER",c.xter),Layer("XBLD",c.xbld),Layer("XZON",c.xzon),Layer("XBIT",c.xbit),
        Layer("XUND",c.xund),Layer("XTXT",c.xtxt),Layer("XMIC",c.xmic),Layer("XTHG",c.xthg),Layer("XTRF",c.xtrf),Layer("XPLT",c.xplt),
        Layer("XVAL",c.xval),Layer("XCRM",c.xcrm),Layer("XPLC",c.xplc),Layer("XFIR",c.xfir),Layer("XPOP",c.xpop),Layer("XROG",c.xrog)};
    bool first=true;for(const auto& layer:layers){if(!first)text+=", ";first=false;text+=layer;}return text+"}}";
}
std::string Render(const SimulationReport& r,const DecodedGameplayState& state,const CanonicalBytes& record) {
    CanonicalEncoder configuration;configuration.Tag("sc2k-report-configuration-v1");configuration.Value(r.policy);MapFields(configuration,r.configuration);RandomFields(configuration,r.initialRandom);
    std::string text="{\n  \"schema\": \"sc2k-report-v1\",\n  \"record_sha256\": "+Quote(Hash(record))+",\n  \"record_hex\": "+Quote(Hex(record))+
        ",\n  \"engine_contract\": "+Quote(r.engineContract)+",\n  \"build_identity\": "+Quote(r.buildIdentity)+",\n  \"policy\": "+Quote(r.policy)+
        ",\n  \"artifacts\": "+MapJson(r.artifacts)+",\n  \"configuration\": "+MapJson(r.configuration)+",\n  \"configuration_sha256\": "+Quote(Hash(configuration.Bytes()))+
        ",\n  \"metadata\": "+MapJson(r.metadata)+",\n  \"initial_random\": "+RandomJson(r.initialRandom)+",\n  \"start\": "+CalendarJson(r.start)+
        ",\n  \"requested\": "+std::to_string(r.requested)+",\n  \"completed\": "+std::to_string(r.completed)+",\n  \"outcome\": "+Quote(OutcomeName(r.outcome))+
        ",\n  \"stop_reason\": "+Quote(r.stopReason)+",\n  \"attempt\": ";
    if(r.attempt){const auto& a=*r.attempt;
        text+="{\"host_boundary\": "+std::string(a.hostBoundary?"true":"false")+", \"step\": "+std::to_string(a.step)+", \"phase\": "+std::to_string(a.phase)+", \"completed\": "+(a.completed?"true":"false")+
            ", \"call\": "+Quote(a.call)+", \"detail\": "+Quote(a.detail)+", \"pending_kind\": "+Quote(a.pendingKind);
        const auto number=[](const auto& value){return value?std::to_string(*value):std::string("null");};
        text+=", \"decision_id\": "+number(a.decisionId)+", \"operation_id\": "+number(a.operationId)+", \"callback_id\": "+number(a.callbackId)+", \"stop_code\": "+number(a.stopCode)+"}";
    }else text+="null";
    text+=",\n  \"gameplay_sha256\": "+Quote(Hash(r.gameplay))+",\n  \"summary\": "+Summary(state)+
        ",\n  \"trace\": {\"limit\": "+std::to_string(r.traceLimit)+", \"total\": "+std::to_string(r.traceTotal)+
        ", \"truncated\": "+(r.traceTotal>r.trace.size()?"true":"false")+", \"entries\": [";
    bool first=true;for(const auto& entry:r.trace){if(!first)text+=", ";first=false;text+=Quote(entry);}return text+"]}\n}\n";
}
CanonicalBytes Equality(const SimulationReport& r){CanonicalEncoder out;out.Tag("sc2k-report-equality-v1");Identity(out,r);return out.Bytes();}
} // namespace
std::optional<std::string> SerializeSimulationReport(const SimulationReport& report,std::string& error)
{
    try {
        auto state=Validate(report);CanonicalEncoder encoded;RecordFields(encoded,report);
        Require(encoded.Bytes().size()<=maximumRecord,"report record is too large");
        auto text=Render(report,*state,encoded.Bytes());error.clear();return text;
    }catch(const std::exception& failure){error=failure.what();return std::nullopt;}
}
std::optional<SimulationReport> ParseSimulationReport(const std::string& json,std::string& error)
{
    try {
        const std::string prefix="{\n  \"schema\": \"sc2k-report-v1\",\n  \"record_sha256\": \"";
        Require(json.compare(0,prefix.size(),prefix)==0,"unsupported or noncanonical report schema");
        auto position=prefix.size();const auto digest=json.substr(position,64);Require(Digest(digest),"invalid report record digest");position+=64;
        const std::string marker="\",\n  \"record_hex\": \"";
        Require(json.compare(position,marker.size(),marker)==0,"missing canonical report record");position+=marker.size();
        const auto end=json.find('"',position);Require(end!=std::string::npos,"unterminated report record");const auto length=end-position;
        Require(length%2==0&&length/2<=maximumRecord,"invalid or oversized report record");
        CanonicalBytes record;record.reserve(length/2);
        for(auto i=position;i<end;i+=2){const int hi=Nibble(json[i]),lo=Nibble(json[i+1]);Require(hi>=0&&lo>=0,"invalid canonical record hex");record.push_back(static_cast<std::uint8_t>((hi<<4)|lo));}
        Require(Hash(record)==digest,"report record digest mismatch");
        SimulationReport report;CanonicalDecoder input(record);RecordFields(input,report);Require(input.Finished(),"trailing report record bytes");
        auto state=Validate(report);Require(Render(report,*state,record)==json,"noncanonical report or inconsistent readable summary");
        error.clear();return report;
    }catch(const std::exception& failure){error=failure.what();return std::nullopt;}
}
ReportComparison CompareSimulationReports(const std::string& left,const std::string& right,std::string& error)
{
    auto a=ParseSimulationReport(left,error);if(!a){error="left report: "+error;return ReportComparison::Invalid;}
    auto b=ParseSimulationReport(right,error);if(!b){error="right report: "+error;return ReportComparison::Invalid;}
    try {
        if(Equality(*a)!=Equality(*b)){error="reports differ in gameplay, inputs, configuration or outcome";return ReportComparison::Different;}
        error.clear();return ReportComparison::Equal;
    }catch(const std::exception& failure){error=failure.what();return ReportComparison::Invalid;}
}
} // namespace sc2k::tools
