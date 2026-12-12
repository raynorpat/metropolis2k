#include "tools/CanonicalEncoding.h"
#include "tools/ReportHash.h"
#include <cstdio>
#include <chrono>
#include <type_traits>
#include <utility>
#include <fstream>
#include <optional>
#include <string>
#define CHECK(c) do { if (!(c)) { std::fprintf(stderr,"FAIL encoding:%d: %s\n",__LINE__,#c); return 1; } } while(0)
using namespace sc2k::tools;
template<class T,class=void> struct CanEncode:std::false_type {};
template<class T> struct CanEncode<T,std::void_t<decltype(std::declval<CanonicalEncoder&>().Value(std::declval<T>()))>>:std::true_type {};
static_assert(!CanEncode<const char*>::value,"pointers must never become Boolean payloads");
static_assert(!CanEncode<void*>::value,"opaque addresses are forbidden");
struct TemporaryDirectory {
    std::filesystem::path path;
    bool Create() {
        const auto stamp=std::chrono::steady_clock::now().time_since_epoch().count();
        for(unsigned i=0;i<1024;++i) {
            auto candidate=std::filesystem::path(REPORT_TEST_DIR)/("report-hash-"+std::to_string(stamp)+"-"+std::to_string(i));
            std::error_code ec;
            if(std::filesystem::create_directory(candidate,ec)){path=std::move(candidate);return true;}
            if(ec)return false;
        }
        return false;
    }
    ~TemporaryDirectory(){if(!path.empty()){std::error_code ec;std::filesystem::remove(path/L"report hash \u57ce\u5e02.bin",ec);std::filesystem::remove(path,ec);}}
};
int main()
{
    CanonicalEncoder writer;
    writer.Value(std::uint8_t{0xab}); writer.Value(std::uint16_t{0x1234});
    writer.Value(std::uint32_t{0x89abcdef}); writer.Value(std::int16_t{-2});
    writer.Value(std::int32_t{-2147483647-1}); writer.Value(std::uint64_t{0x0123456789abcdef});
    writer.Value(false); writer.Value(true); writer.Value(std::string("A\0B",3));
    const CanonicalBytes expected = {0xab,0x34,0x12,0xef,0xcd,0xab,0x89,0xfe,0xff,0,0,0,0x80,
        0xef,0xcd,0xab,0x89,0x67,0x45,0x23,0x01,0,1,3,0,0,0,0x41,0,0x42};
    CHECK(writer.Bytes()==expected);
    CanonicalDecoder reader(expected);
    std::uint8_t a;std::uint16_t b;std::uint32_t c;std::int16_t d;std::int32_t e;std::uint64_t f;bool g,h;std::string text;
    reader.Value(a);reader.Value(b);reader.Value(c);reader.Value(d);reader.Value(e);reader.Value(f);reader.Value(g);reader.Value(h);reader.Value(text);
    CHECK(reader.Finished() && a==0xab && b==0x1234 && c==0x89abcdef && d==-2 && e==(-2147483647-1));
    CHECK(f==0x0123456789abcdef && !g && h && text==std::string("A\0B",3));
    for(auto invalid:{CanonicalBytes{},CanonicalBytes{2}}) {
        bool rejected=false;try{CanonicalDecoder input(invalid);bool value;input.Value(value);}catch(const CanonicalDecodeError&){rejected=true;}CHECK(rejected);
    }
    for(auto invalid:{CanonicalBytes{0xff,0xff,0xff,0xff},CanonicalBytes{3,0,0,0,'a'}}) {
        bool rejected=false;try{CanonicalDecoder input(invalid);std::string value;input.Value(value);}catch(const CanonicalDecodeError&){rejected=true;}CHECK(rejected);
    }
    {bool rejected=false;try{const CanonicalBytes bytes{1,0,0,0,0,0};CanonicalDecoder input(bytes);std::array<std::uint16_t,2> value;input.Value(value);}catch(const CanonicalDecodeError&){rejected=true;}CHECK(rejected);}
    CanonicalEncoder absent, zero;
    absent.Value(std::optional<std::uint16_t>{});zero.Value(std::optional<std::uint16_t>{0});
    CHECK(absent.Bytes()==CanonicalBytes{0});
    CHECK(zero.Bytes()==(CanonicalBytes{1,0,0}));
    CanonicalEncoder array;array.Value(std::array<std::int16_t,2>{-1,256});
    CHECK(array.Bytes()==(CanonicalBytes{2,0,0,0,255,255,0,1}));
    CanonicalEncoder splitA,splitB;
    splitA.Value(std::string("a"));splitA.Value(std::string("bc"));
    splitB.Value(std::string("ab"));splitB.Value(std::string("c"));
    CHECK(splitA.Bytes()!=splitB.Bytes());
    std::string error="stale";
    auto hash=Sha256({},error);
    CHECK(hash && *hash=="e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855" && error.empty());
    hash=Sha256({'a','b','c'},error);
    CHECK(hash && *hash=="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    CanonicalBytes million(1000000,'a');hash=Sha256(million,error);
    CHECK(hash && *hash=="cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
    TemporaryDirectory temporary;CHECK(temporary.Create());
    const auto path=temporary.path/L"report hash \u57ce\u5e02.bin";
    {std::ofstream file(path,std::ios::binary|std::ios::trunc);CHECK(file);file.write(reinterpret_cast<const char*>(million.data()),million.size());CHECK(file);}
    auto fileHash=Sha256File(path,error);CHECK(fileHash && fileHash==hash);
    CHECK(std::filesystem::remove(path));
    CHECK(!Sha256File(path,error) && !error.empty());
    CHECK(!Sha256File(temporary.path,error) && !error.empty());
    return 0;
}
