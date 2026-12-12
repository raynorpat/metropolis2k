#include "tools/HeadlessSpriteAssets.h"
#include "tools/ReportFiles.h"
#include <chrono>
#include <cstdio>
#include <fstream>
#define CHECK(c) do {if(!(c)){std::fprintf(stderr,"FAIL leased sprites:%d: %s (%s)\n",__LINE__,#c,error.c_str());return 1;}}while(0)
using namespace sc2k::tools;
namespace fs=std::filesystem;
struct Directory {
    fs::path path;
    bool Create(){const auto stamp=std::chrono::steady_clock::now().time_since_epoch().count();for(unsigned i=0;i<1024;++i){auto candidate=fs::path(SPRITE_ASSET_TEST_DIR)/("leased-sprites-"+std::to_string(stamp)+"-"+std::to_string(i));std::error_code ec;if(fs::create_directory(candidate,ec)){path=std::move(candidate);return true;}if(ec)return false;}return false;}
    ~Directory(){if(path.empty())return;std::error_code ec;for(fs::directory_iterator it(path,ec),end;!ec&&it!=end;it.increment(ec)){std::error_code ignored;fs::remove(it->path(),ignored);}fs::remove(path,ec);}
};
CanonicalBytes Bank(unsigned width,unsigned id=7,bool extra=false) {
    CanonicalBytes sprite={0,1,static_cast<std::uint8_t>(width),4};
    for(unsigned i=0;i<width;++i)sprite.push_back(static_cast<std::uint8_t>(17+i));
    if(width%2)sprite.push_back(0);sprite.insert(sprite.end(),{0,2});
    CanonicalBytes bytes;const auto word=[&](unsigned value,unsigned count){for(unsigned i=0;i<count;++i)bytes.push_back(static_cast<std::uint8_t>(value>>((count-1-i)*8)));};
    const unsigned count=extra?2:1;word(count,2);
    for(unsigned i=0;i<count;++i){word(id+i,2);word(static_cast<unsigned>(2+count*10+i*sprite.size()),4);word(1,2);word(width,2);}
    for(unsigned i=0;i<count;++i)bytes.insert(bytes.end(),sprite.begin(),sprite.end());return bytes;
}
bool Put(const fs::path& path,const CanonicalBytes& bytes){std::ofstream out(path,std::ios::binary|std::ios::trunc);out.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());out.close();return bool(out);}
unsigned MetricsHash(const std::vector<sc2k::sim::MarkerSpriteMetrics>& metrics) {
    unsigned h=2166136261u;for(const auto& m:metrics){h=(h^static_cast<unsigned>(m.present))*16777619u;for(auto v:{m.present?m.height:0,m.present?m.width:0})for(unsigned i=0;i<2;++i)h=(h^((v>>(i*8))&255))*16777619u;}return h;
}
int main()
{
    std::string error;Directory directory;CHECK(directory.Create());const auto special=directory.path/L"special.dat",large=directory.path/L"large.dat",small=directory.path/L"small.dat";
    CHECK(Put(special,Bank(1,7,true))&&Put(large,Bank(2,7,true))&&Put(small,Bank(3)));
    // Deliberately permute the leased file slots; role indices are explicit.
    auto inputs=ProtectedReportInputs::Open({small,special,large},error);CHECK(inputs);
    auto assets=LoadHeadlessSpriteAssets(*inputs,{1,2,0},error);CHECK(assets&&error.empty());
    CHECK(assets->metrics.size()==1500&&assets->metrics[7].present&&assets->metrics[7].height==1&&assets->metrics[7].width==3);
    CHECK(assets->metrics[8].present&&assets->metrics[8].width==2); // LARGE beats SPECIAL without SMALLMED masking it.
    CHECK(!assets->metrics[0].present&&!assets->metrics[1499].present);
    const auto hashes=assets->artifactHashes;
    CHECK(hashes.size()==3);
    // Independent Python struct/hashlib fixtures, not hashes from this loader.
    CHECK(hashes.at("sprites-special")=="c738909f6c95ffdc018e4f6bb4ddffc35d8d80234392486da48feffc7e116f22");
    CHECK(hashes.at("sprites-large")=="f08c903b07823b3e2db5cec47f5fec281aea28bd15626114c1d95858e1c1cb57");
    CHECK(hashes.at("sprites-smallmed")=="843bd15ac1ffb69d9d64ace64c9662f6547912fba27999a06917ef24600bf648");
    CHECK(!LoadHeadlessSpriteAssets(*inputs,{1,99,0},error)&&error.find("sprites-large")!=std::string::npos);
    inputs.reset();CHECK(Put(small,{0}));inputs=ProtectedReportInputs::Open({small,special,large},error);CHECK(inputs);
    CHECK(!LoadHeadlessSpriteAssets(*inputs,{1,2,0},error)&&error.find("sprites-smallmed")!=std::string::npos);
    CHECK(assets->artifactHashes==hashes&&assets->metrics[7].width==3);
    inputs.reset();CHECK(Put(small,Bank(3,1500)));inputs=ProtectedReportInputs::Open({small,special,large},error);CHECK(inputs);
    CHECK(!LoadHeadlessSpriteAssets(*inputs,{1,2,0},error)&&!error.empty());
#ifdef SC2K_DEMO_DIR
    inputs=ProtectedReportInputs::Open({fs::path(SC2K_DEMO_DIR)/"SPECIAL.DAT",fs::path(SC2K_DEMO_DIR)/"LARGE.DAT",fs::path(SC2K_DEMO_DIR)/"SMALLMED.DAT"},error);CHECK(inputs);
    assets=LoadHeadlessSpriteAssets(*inputs,{0,1,2},error);CHECK(assets);
    CHECK(assets->artifactHashes.at("sprites-special")=="c1d4e4d8a2d18ab96a46c9d1ee24c0ca02e1ec7a2f03588e6db61ba3bd101a25");
    CHECK(assets->artifactHashes.at("sprites-large")=="82855409f35f0ead2118b6de5961a5576086601eededb391a2d504b8b050404a");
    CHECK(assets->artifactHashes.at("sprites-smallmed")=="d9a24ba5168b2eb10100acc63848122bf6cb508d1611c04d67b86067b54bf686");
    // Existing native-import metrics oracle; transport through leased buffers is new.
    CHECK(MetricsHash(assets->metrics)==0x8759be8au);
    unsigned known=0;for(const auto& m:assets->metrics)known+=m.present;CHECK(known==1448);
#else
    std::printf("asset-free: synthetic leased sprite integration executed\n");
#endif
    return 0;
}
