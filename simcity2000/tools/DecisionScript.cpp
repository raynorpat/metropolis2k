#include "tools/DecisionScript.h"
#include <charconv>
#include <limits>
#include <string_view>

namespace sc2k::tools {
namespace {
bool Decimal(std::string_view text,std::uint32_t limit,std::uint32_t& value)
{
    if(text.empty())return false;
    const auto parsed=std::from_chars(text.data(),text.data()+text.size(),value,10);
    return parsed.ec==std::errc{}&&parsed.ptr==text.data()+text.size()&&value<=limit;
}
}

std::optional<DecisionScript> ParseDecisionScript(const std::vector<std::uint8_t>& bytes,std::string& error)
{
    const std::string_view text(bytes.empty()?"":reinterpret_cast<const char*>(bytes.data()),bytes.size());
    std::size_t cursor=0,lineNumber=0;
    const auto line=[&](){
        ++lineNumber;
        const auto end=text.find('\n',cursor);
        const auto count=(end==std::string_view::npos?text.size():end)-cursor;
        auto result=text.substr(cursor,count);
        cursor=end==std::string_view::npos?text.size():end+1;
        if(end!=std::string_view::npos&&!result.empty()&&result.back()=='\r')result.remove_suffix(1);
        return result;
    };
    if(line()!="sc2k-decisions-v1"){
        error="Decision script requires exact sc2k-decisions-v1 header";
        return std::nullopt;
    }
    DecisionScript script;
    while(cursor<text.size()){
        const auto record=line();
        const auto tab=record.find('\t');
        DecisionRecord decoded;
        if(tab==std::string_view::npos||record.find('\t',tab+1)!=std::string_view::npos||
           !Decimal(record.substr(0,tab),static_cast<std::uint32_t>(std::numeric_limits<int>::max()),decoded.step)||
           !Decimal(record.substr(tab+1),std::numeric_limits<std::uint32_t>::max(),decoded.answer)){
            error="Decision script line "+std::to_string(lineNumber)+
                ": expected decimal step<TAB>answer within clock/uint32 limits";
            return std::nullopt;
        }
        if(!script.records.empty()&&decoded.step<=script.records.back().step){
            error="Decision script line "+std::to_string(lineNumber)+": steps must increase strictly";
            return std::nullopt;
        }
        script.records.push_back(decoded);
    }
    error.clear();
    return script;
}
}
