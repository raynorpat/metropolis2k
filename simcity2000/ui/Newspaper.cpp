#include "ui/Newspaper.h"
#include <algorithm>
#include <cctype>

namespace sc2k::ui {
namespace {
unsigned Read(std::string_view bytes, unsigned index, unsigned width)
{
    unsigned value=0;
    for (unsigned i=0;i<width;++i)
        value=value*256+static_cast<unsigned char>(bytes[index*width+i]);
    return value;
}

// 004D20B8 maps compressed bytes to the first 91 DATA_USA strings.
constexpr auto Dictionary()
{
    std::array<unsigned,256> result{};
    for (unsigned i=1;i<32;++i) result[i]=i;
    unsigned next=32;
    for (int code : {127,158,159,169,170,171,172,174,175,176,177,178,179,180,184,185,
         186,187,188,189,190,191,192,193,194,195,196,197,200,201,202,203,204,205,206,
         207,217,218,219,220,221,223,238,239,240,241,242,243,244,245,246,247,248,249,
         250,251,252,253,254,255}) result[code]=next++;
    return result;
}

void Capitalize(std::string& text,bool headline)
{
    int gap=headline ? 2 : 0;
    for (char& c:text) {
        if (gap>=2 && c>='a' && c<='z') c-=32;
        if (headline) gap=std::isalnum(static_cast<unsigned char>(c)) || c=='\'' ? 0 : 2;
        else if (c==' ' || c=='.' || c=='!' || c=='?' || c=='"') ++gap;
        else gap=c==',' ? -1 : 0;
    }
}
}

bool NewspaperBank::Load(const data::TextBankResult& bank)
{
    text_.clear();
    const auto first=bank.GetText(1000).text, count=bank.GetText(1001).text;
    const auto offsets=bank.GetText(1002).text, pool=bank.GetText(1003).text;
    if (!bank || first.size()!=500 || count.size()!=500 || offsets.size()!=10000) return false;
    unsigned used=92;
    for (unsigned i=0;i<250;++i) {
        first_[i]=Read(first,i,2);
        count_[i]=Read(count,i,2);
        used=std::max(used,first_[i]+count_[i]);
    }
    if (used>2500) return false;
    std::vector<std::string> strings;
    for (unsigned i=0;i<used;++i) {
        const unsigned pos=Read(offsets,i,4);
        const auto end=pool.find('\0',pos);
        if ((i && !pos) || end==pool.npos || end-pos>8192) return false;
        strings.emplace_back(pool.substr(pos,end-pos));
    }
    text_=std::move(strings);
    return true;
}

// One expansion owns the notice substitutions shared by the title and body.
// Both passes reseed and consume the template draw (00469EC6, 0046A462).
struct NewspaperBank::Expansion {
    const NewspaperBank& bank;
    const sim::SimulationState& state;
    const std::string& city;
    sim::NoticeRecord record;
    std::array<unsigned,250> choices{};
    sim::Random random;
    unsigned draws=0, remaining=8192;

    unsigned Draw(unsigned bound) { ++draws; return random.Crt()%bound; }

    bool Expand(std::string_view code,std::string& out,unsigned depth=0)
    {
        static constexpr auto dictionary=Dictionary();
        if (depth>=32) return false;
        auto& cache=record.bytes;
        for (std::size_t i=0;i<code.size();++i) {
            if (!remaining || out.size()>2047) return false;
            --remaining;
            const unsigned char c=code[i];
            if (dictionary[c]) { out+=bank.text_[dictionary[c]]; continue; }
            switch (c) {
            case 210: case 211: out+='"'; break;
            case 212: case 213: out+='\''; break;
            case '-': out+="\r\n     "; break;
            case '\\':
                if (++i==code.size()) return false;
                out+=code[i]; break;
            case '=': out+=city; break;
            case '~': case '>': {
                const unsigned index=c=='~' ? 0 : 251+cache[0];
                if (index>=state.labels.size()) break;
                for (auto b:state.labels[index]) { if (!b) break; out+=char(b); }
                break;
            }
            case '$': out+=std::to_string(cache[0]); break;
            case '%': case '<': {
                if (++i==code.size()) return false;
                const unsigned limit=static_cast<unsigned char>(code[i]);
                unsigned value=limit>1 ? Draw(limit-1)+2 : 0;
                if (c=='<') {
                    if (cache[3]==255) cache[3]=std::uint8_t(value);
                    value=cache[3];
                }
                out+=std::to_string(value);
                break;
            }
            case '&': case '*': case '^': case '@': case '[': {
                if (++i==code.size()) return false;
                const unsigned group=static_cast<unsigned char>(code[i]);
                if (group>=250 || !bank.count_[group]) return false;
                const auto count=bank.count_[group];
                unsigned pick=c=='&' ? 0 : Draw(count);
                if (c=='[') {
                    if (choices[group]>=count) choices[group]=pick;
                    pick=choices[group];
                } else if (c!='*') {
                    auto& saved=cache[c=='&' ? 0 : c=='^' ? 1 : 2];
                    if (saved>=count) saved=std::uint8_t(pick);
                    pick=saved;
                }
                if (!Expand(bank.text_[bank.first_[group]+pick],out,depth+1)) return false;
                break;
            }
            default: out+=char(c);
            }
        }
        return out.size()<=2047;
    }

    Story Generate(unsigned seed)
    {
        Story story;
        story.notice=record.words[0];
        if (story.notice>=250 || !bank.count_[story.notice]) return story;
        choices.fill(255);
        for (bool body:{false,true}) {
            random=sim::Random({1,seed,1});
            story.entry=bank.first_[story.notice]+Draw(bank.count_[story.notice]);
            const std::string_view code=bank.text_[story.entry];
            const auto split=code.find('+');
            if (body && split==code.npos) break;
            auto& out=body ? story.body : story.headline;
            if (!Expand(body ? code.substr(split+1) : code.substr(0,split),out)) return {};
            Capitalize(out,!body);
        }
        story.draws=draws;
        return story;
    }
};

Newspaper NewspaperBank::Issue(const sim::SimulationState& state,const std::string& city,
    unsigned steps,unsigned publication,std::optional<sim::AnnualMicroNotice> extra,unsigned salt) const
{
    Newspaper issue;
    if (text_.empty() || publication>=state.messages.articles.size()) return issue;
    const auto& layout=state.messages.articles[publication];
    if (layout[0]>=6 || layout[3]>=6 || layout[4]>=6) return issue;
    issue={city,layout[0],publication,steps,layout[4],layout[3],extra.has_value(),{}};
    constexpr unsigned notices[]={0,8,7,1,2,3,4};
    constexpr std::uint16_t editorials[]={42,43,43,44,44,45};
    for (unsigned slot:{4,7,8,9,10,6,5}) {
        if (layout[1]==2 && (slot==5 || slot==6)) continue;
        auto record=state.messages.notices[notices[slot-4]];
        if (slot==4 && extra) {
            record.words[0]=extra->id;
            record.bytes={extra->parameter,255,255,255};
        } else if (slot==6) {
            record.words[0]=0;
            record.bytes[0]=state.weather.condition;
        } else if (slot==5) record.words[0]=editorials[layout[3]];
        Expansion expansion{*this,state,city,record,{},sim::Random{}};
        issue.stories.push_back(expansion.Generate(salt+steps/25+publication*500+slot*7));
    }
    // 0046875E indexes 004D22B8 with the lead notice. Zero draws from
    // all twelve illustrations using a private presentation seed.
    constexpr unsigned pictures[]={
        0,0,404,404,405,402,406,0,0,0,0,404,406,408,0,0,
        410,401,411,0,0,0,408,0,408,409,400,406,408,408,408,411,
        411,409,403,411,410,404,402,403,407,0,0,0,0,411,403,410,
        408,403,403,403,411,411,403,403,403,403,411,410,401,411,404,407,407
    };
    const unsigned notice=issue.stories.front().notice;
    if (notice<std::size(pictures)) issue.illustration=pictures[notice];
    if (!issue.illustration) {
        sim::Random rng({1,salt+steps/25+publication*500+21,1});
        issue.illustration=400+rng.Crt()%12;
    }
    return issue;
}
}
