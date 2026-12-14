#include "data/CityFile.h"
#include "data/CitySave.h"
#include "sim/SimulationSession.h"
#ifdef WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <unistd.h>
#endif
#include <cstdio>
#include <cwchar>
#include <fstream>
#include <iterator>

namespace fs = std::filesystem;
using namespace sc2k::data;
using namespace sc2k::sim;

#define CHECK(test) do { if (!(test)) { std::fprintf(stderr,"CitySave %d: %s (%s)\n", \
    __LINE__,#test,error.c_str()); return 1; } } while (0)

namespace {
struct TestDirectory {
    fs::path path;
    ~TestDirectory()
    {
        std::error_code ec;
        for (fs::directory_iterator it(path,ec), end; !ec && it!=end; it.increment(ec)) {
            std::error_code ignored;
            fs::remove(it->path(),ignored);
        }
        fs::remove(path,ec);
    }
};

std::vector<std::uint8_t> Read(const fs::path& path)
{
    std::ifstream input(path,std::ios::binary);
    return {std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>()};
}
}

int main()
{
    std::string error;
#ifdef WIN32
    const auto pid = GetCurrentProcessId();
#else
    const auto pid = getpid();
#endif
    const auto root = fs::current_path() / ("city-save-" + std::to_string(pid));
    CHECK(fs::create_directory(root));
    TestDirectory owned{root};
    const auto path = root / fs::u8path(u8"Test \u00e9.SC2");
    const CitySaveTarget create{path}, replace{path,CitySaveMode::Replace};
    const auto source = CityFile::Load(fs::path(SC2K_DEMO_DIR) / "DEMOCITY.SC2");
    CHECK(source);
    SimulationSession session;
    SimulationInputs inputs({1,1,1},StatisticsScratch::Storage{});
    CHECK(session.Load(source.city,inputs,error));

#ifdef WIN32
    // Occupy the first candidate to force a CREATE_NEW collision.
    wchar_t name[13]{};
    std::swprintf(name,13,L"C%07X.TMP",unsigned(GetCurrentProcessId() & 0x0fffffffu));
    const auto stale = root / name;
#else
    const auto stale = root / ".sc2k-stale";
#endif
    std::ofstream(stale,std::ios::binary) << "keep";
    CHECK(SaveCity(session,create,error)==CitySaveResult::Saved && error.empty());
    const auto first = Read(path);
    CHECK(!first.empty());
    CHECK(session.CommitLabel(30,47,0,"Revised"));
    const auto* identity = &session.City();
    const auto expected = session.CaptureCity(error);
    CHECK(expected && CityFile::EncodeCity(*expected)!=first);

    CHECK(SaveCity(session,std::nullopt,error)==CitySaveResult::Cancelled && error.empty());
    CHECK(Read(path)==first);
    CHECK(SaveCity(session,create,error)==CitySaveResult::Failed && !error.empty());
    CHECK(Read(path)==first);
    CHECK(SaveCity(session,CitySaveTarget{root/"missing"/"city.sc2"},error)==CitySaveResult::Failed);
    CHECK(!fs::exists(root/"missing"));
    CHECK(SaveCity(session,CitySaveTarget{root/"city.scn"},error)==CitySaveResult::Failed);
#ifdef WIN32
    CHECK(SaveCity(session,CitySaveTarget{root/"nul.SC2"},error)==CitySaveResult::Failed);
    CHECK(SaveCity(session,CitySaveTarget{root/"file:stream.sc2"},error)==CitySaveResult::Failed);
#endif
    const auto directory = root/"folder.sc2";
    CHECK(fs::create_directory(directory));
    CHECK(SaveCity(session,CitySaveTarget{directory,CitySaveMode::Replace},error)==CitySaveResult::Failed);
    CHECK(fs::is_directory(directory) && fs::remove(directory));
#ifdef WIN32
    CHECK(SetFileAttributesW(path.c_str(),FILE_ATTRIBUTE_READONLY));
    const auto readOnly = SaveCity(session,replace,error);
    CHECK(SetFileAttributesW(path.c_str(),FILE_ATTRIBUTE_NORMAL));
    CHECK(readOnly==CitySaveResult::Failed && Read(path)==first);

    const auto lock = CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,
                                  OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    CHECK(lock!=INVALID_HANDLE_VALUE);
    const auto locked = SaveCity(session,replace,error);
    CHECK(CloseHandle(lock));
    CHECK(locked==CitySaveResult::Failed && !error.empty() && Read(path)==first);
#else
    fs::permissions(path,fs::perms::owner_read);
    CHECK(SaveCity(session,replace,error)==CitySaveResult::Failed && Read(path)==first);
    fs::permissions(path,fs::perms::owner_write,fs::perm_options::add);
    const auto link = root / "link.sc2";
    fs::create_symlink(path,link);
    CHECK(SaveCity(session,CitySaveTarget{link,CitySaveMode::Replace},error)==CitySaveResult::Failed);
    CHECK(fs::is_symlink(link) && fs::remove(link) && Read(path)==first);
#endif
    CHECK(&session.City()==identity && session.City().name==source.city.name);
    CHECK(std::distance(fs::directory_iterator(root),fs::directory_iterator())==2);

    CHECK(SaveCity(session,replace,error)==CitySaveResult::Saved && error.empty());
    CHECK(&session.City()==identity && Read(path)==CityFile::EncodeCity(*expected));
    const auto reloaded = CityFile::Load(path);
    CHECK(reloaded);
    SimulationSession restored;
    CHECK(restored.Load(reloaded.city,inputs,error));
    const auto tag = (*restored.City().xtxt)[30*128+47];
    CHECK(tag && restored.State().labels[tag]==session.State().labels[tag]);
    session.Reset();
    const auto finalBytes = Read(path);
    CHECK(SaveCity(session,replace,error)==CitySaveResult::Failed && !error.empty());
    CHECK(Read(path)==finalBytes);
    CHECK(Read(stale)==std::vector<std::uint8_t>({'k','e','e','p'}));
    CHECK(std::distance(fs::directory_iterator(root),fs::directory_iterator())==2);
    return 0;
}
