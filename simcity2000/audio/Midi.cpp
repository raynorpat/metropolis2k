#include "Midi.h"
#include <algorithm>
#include <stdexcept>

namespace sc2k::audio {
namespace {
struct Invalid {};
struct Reader {
    const std::uint8_t* p;
    const std::uint8_t* end;
    unsigned get() {
        if (p==end) throw Invalid{};
        return *p++;
    }
    unsigned data() {
        const unsigned b=get();
        if (b>=128) throw Invalid{};
        return b;
    }
    unsigned number(int count) {
        unsigned n=0;
        while (count--) n=(n<<8)|get();
        return n;
    }
    unsigned delta() {
        unsigned value=0;
        for (int i=0;i<4;++i) {
            const auto b=get();
            value=(value<<7)|(b&127);
            if (!(b&128)) return value;
        }
        throw Invalid{};
    }
    Reader take(unsigned size) {
        if (size>std::size_t(end-p)) throw Invalid{};
        const auto first=p;
        p+=size;
        return {first,p};
    }
    Reader chunk(unsigned id) {
        if (number(4)!=id) throw Invalid{};
        return take(number(4));
    }
};

struct Change {
    std::uint64_t tick;
    unsigned message,tempo;
};

void track(Reader in,std::vector<Change>& changes)
{
    unsigned running=0;
    std::uint64_t tick=0;
    while (in.p!=in.end) {
        if (changes.size()>=500000) throw Invalid{};
        tick+=in.delta();
        if (in.p==in.end) throw Invalid{};
        const auto status=(*in.p&128)?in.get():running;
        if (status<128) throw Invalid{};
        if (status<240) {
            running=status;
            unsigned message=status|(in.data()<<8);
            if ((status&0xe0)!=0xc0) message|=in.data()<<16;
            changes.push_back({tick,message,0});
        } else if (status==255) {
            const auto type=in.get();
            auto payload=in.take(in.delta());
            if (type==0x2f) {
                if (payload.p!=payload.end) throw Invalid{};
                changes.push_back({tick,0,0});
                return;
            }
            if (type==0x51) {
                if (payload.end-payload.p!=3) throw Invalid{};
                const auto tempo=payload.number(3);
                if (!tempo) throw Invalid{};
                changes.push_back({tick,0,tempo});
            }
        } else if (status==240 || status==247) {
            running=0;
            in.take(in.delta());
        } else throw Invalid{};
    }
    throw Invalid{};
}
}

Score ParseMidi(const std::vector<std::uint8_t>& bytes)
{
    if (bytes.size()<14 || bytes.size()>8*1024*1024) return {};
    try {
        Reader file{bytes.data(),bytes.data()+bytes.size()};
        auto header=file.chunk(0x4d546864);
        const auto format=header.number(2),tracks=header.number(2),division=header.number(2);
        if (format>1 || !tracks || tracks>256 || (!format && tracks!=1) ||
            !division || division>=0x8000) return {};
        std::vector<Change> changes;
        for (unsigned i=0;i<tracks;++i) track(file.chunk(0x4d54726b),changes);
        std::stable_sort(changes.begin(),changes.end(),[](auto a,auto b){return a.tick<b.tick;});
        Score score;
        std::uint64_t tick=0;
        double frames=0;
        unsigned tempo=500000;
        for (const auto& c:changes) {
            frames+=double(c.tick-tick)*tempo*Rate/(division*1000000.0);
            if (frames>Rate*60*30) return {};
            tick=c.tick;
            score.frames=std::uint64_t(frames+0.5);
            if (c.tempo) tempo=c.tempo;
            if (c.message) score.events.push_back({score.frames,c.message});
        }
        return score;
    } catch (Invalid) { return {}; }
}
}
