#include "tools/ReportFiles.h"
#include "tools/GameplayEncoding.h"
#ifdef WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <winioctl.h>
#endif
#include <cstring>
#include <cwchar>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <memory>
#include <thread>
#include <optional>
#define CHECK(c) do { if (!(c)) { std::fprintf(stderr,"FAIL report files:%d: %s (%s)\n",__LINE__,#c,error.c_str()); return 1; } } while(0)
using namespace sc2k::tools;
namespace fs=std::filesystem;
struct Directory {
    fs::path path;
    bool Create(){const auto stamp=std::chrono::steady_clock::now().time_since_epoch().count();for(unsigned i=0;i<1024;++i){auto candidate=fs::path(REPORT_FILES_TEST_DIR)/("report-files-"+std::to_string(stamp)+"-"+std::to_string(i));std::error_code ec;if(fs::create_directory(candidate,ec)){path=std::move(candidate);return true;}if(ec)return false;}return false;}
    ~Directory(){if(path.empty())return;std::error_code ec;for(fs::directory_iterator it(path,ec),end;!ec&&it!=end;it.increment(ec)){std::error_code ignored;fs::remove(it->path(),ignored);}fs::remove(path,ec);}
};
bool Put(const fs::path& path,const std::string& bytes){std::ofstream out(path,std::ios::binary|std::ios::trunc);out.write(bytes.data(),bytes.size());out.close();return bool(out);}
std::string Get(const fs::path& path){std::ifstream in(path,std::ios::binary);return {std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>()};}
std::size_t Entries(const fs::path& path){return static_cast<std::size_t>(std::distance(fs::directory_iterator(path),fs::directory_iterator()));}
#ifdef WIN32
bool Junction(const fs::path& path,const fs::path& target){
    if(!fs::create_directory(path))return false;
    HANDLE file=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_BACKUP_SEMANTICS,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    auto normalized=target;normalized.make_preferred();
    const auto substitute=std::wstring(L"\\??\\")+normalized.native();const auto print=normalized.native();
    struct Header{DWORD tag;WORD length,reserved,subOffset,subLength,printOffset,printLength;};
    static_assert(sizeof(Header)==16);
    const auto subBytes=substitute.size()*2,printBytes=print.size()*2,bytes=sizeof(Header)+subBytes+2+printBytes+2;
    std::vector<std::uint64_t> buffer((bytes+7)/8);auto* h=reinterpret_cast<Header*>(buffer.data());
    h->tag=IO_REPARSE_TAG_MOUNT_POINT;h->length=static_cast<WORD>(bytes-8);h->subLength=static_cast<WORD>(subBytes);h->printOffset=static_cast<WORD>(subBytes+2);h->printLength=static_cast<WORD>(printBytes);
    auto* names=reinterpret_cast<char*>(buffer.data())+sizeof(Header);std::memcpy(names,substitute.c_str(),subBytes+2);std::memcpy(names+subBytes+2,print.c_str(),printBytes+2);
    DWORD returned=0;const bool ok=DeviceIoControl(file,FSCTL_SET_REPARSE_POINT,buffer.data(),static_cast<DWORD>(bytes),nullptr,0,&returned,nullptr)!=0;CloseHandle(file);return ok;
}
struct WatchDirectory {
    HANDLE directory=INVALID_HANDLE_VALUE,event=nullptr;
    OVERLAPPED operation{};std::vector<std::uint64_t> storage=std::vector<std::uint64_t>(2048);bool pending=false;
    explicit WatchDirectory(const fs::path& path){directory=CreateFileW(path.c_str(),FILE_LIST_DIRECTORY,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OVERLAPPED,nullptr);event=CreateEventW(nullptr,TRUE,FALSE,nullptr);operation.hEvent=event;}
    ~WatchDirectory(){if(pending){CancelIoEx(directory,&operation);DWORD ignored;GetOverlappedResult(directory,&operation,&ignored,TRUE);}if(directory!=INVALID_HANDLE_VALUE)CloseHandle(directory);if(event)CloseHandle(event);}
    bool Arm(){if(directory==INVALID_HANDLE_VALUE||!event)return false;ResetEvent(event);pending=ReadDirectoryChangesW(directory,storage.data(),static_cast<DWORD>(storage.size()*8),FALSE,FILE_NOTIFY_CHANGE_FILE_NAME,nullptr,&operation,nullptr)!=0;return pending;}
    std::optional<DWORD> Find(const std::wstring& name){
        for(unsigned batch=0;batch<8;++batch){
            if(!pending||WaitForSingleObject(event,2000)!=WAIT_OBJECT_0)return std::nullopt;
            DWORD size=0;if(!GetOverlappedResult(directory,&operation,&size,FALSE))return std::nullopt;pending=false;
            for(std::size_t offset=0;offset<size;){
                const auto* item=reinterpret_cast<const FILE_NOTIFY_INFORMATION*>(reinterpret_cast<const char*>(storage.data())+offset);
                if(offset+offsetof(FILE_NOTIFY_INFORMATION,FileName)+item->FileNameLength>size)return std::nullopt;
                if(CompareStringOrdinal(item->FileName,static_cast<int>(item->FileNameLength/2),name.c_str(),static_cast<int>(name.size()),TRUE)==CSTR_EQUAL)return item->Action;
                if(!item->NextEntryOffset)break;offset+=item->NextEntryOffset;
            }
            if(!Arm())return std::nullopt;
        }
        return std::nullopt;
    }
};
#endif
int main(int argc,char** argv)
{
    std::string error;Directory directory;CHECK(directory.Create());const auto& root=directory.path;
    const auto city=root/L"city input.sc2",asset=root/L"sprite asset.dat",reportPath=root/fs::u8path(u8"report \u57ce\u5e02.json");
    CHECK(Put(city,"original city bytes")&&Put(asset,"original sprite bytes"));
    CHECK(!ProtectedReportInputs::Open({},error)&&!error.empty());
    CHECK(!ProtectedReportInputs::Open({root/L"missing"},error)&&!error.empty());
    CHECK(!ProtectedReportInputs::Open({root},error)&&!error.empty());
    auto protectedFiles=ProtectedReportInputs::Open({city,asset},error);CHECK(protectedFiles&&error.empty());
    auto model=std::make_unique<DecodedGameplayState>();model->state.census.population=321;
    SimulationReport report;report.engineContract="file-test-contract";report.buildIdentity="synthetic";report.policy="synthetic";
    report.artifacts={{"city",std::string(64,'a')},{"table-manifest",std::string(64,'b')}};
    report.gameplay=EncodeGameplayState(model->View());
    if(argc==2&&std::string(argv[1])=="--staging"){
#ifdef WIN32
        wchar_t chosen[13]{};std::swprintf(chosen,13,L"s%07x.tmp",static_cast<unsigned>((std::uint64_t{GetCurrentProcessId()}*2654435761u)&0x0fffffffu));
        const std::wstring leaf(chosen);
        WatchDirectory watch(root);CHECK(watch.Arm());
        CHECK(WriteSimulationReportFile(root/leaf,*protectedFiles,report,error));
        const auto action=watch.Find(leaf);CHECK(action&&*action==FILE_ACTION_RENAMED_NEW_NAME);
#else
        CHECK(Put(reportPath,"prior report"));
        const auto prior = root/"prior.json";
        fs::create_hard_link(reportPath,prior);
        CHECK(WriteSimulationReportFile(reportPath,*protectedFiles,report,error));
        CHECK(Get(prior)=="prior report" && Get(reportPath)!=Get(prior));
        CHECK(Entries(root)==4);
#endif
        return 0;
    }
    CHECK(WriteSimulationReportFile(reportPath,*protectedFiles,report,error)&&error.empty());
    const auto first=Get(reportPath);CHECK(first.find("\"population\": 321")!=std::string::npos&&first.find("\r")==std::string::npos);
    auto loaded=ReadSimulationReportFile(reportPath,error);CHECK(loaded&&loaded->gameplay==report.gameplay&&error.empty());
    model->state.census.population=654;report.gameplay=EncodeGameplayState(model->View());
    CHECK(WriteSimulationReportFile(reportPath,*protectedFiles,report,error));
    const auto committed=Get(reportPath);CHECK(committed!=first&&committed.find("\"population\": 654")!=std::string::npos);
    CHECK(Get(city)=="original city bytes"&&Get(asset)=="original sprite bytes");
    const auto originalEntries=Entries(root);
    CHECK(!WriteSimulationReportFile(city,*protectedFiles,report,error)&&!error.empty());
    CHECK(!WriteSimulationReportFile(root/L"."/L"city input.sc2",*protectedFiles,report,error));
    CHECK(!WriteSimulationReportFile(asset,*protectedFiles,report,error));
    CHECK(Get(city)=="original city bytes"&&Get(asset)=="original sprite bytes"&&Entries(root)==originalEntries);
    const auto hard=root/L"hardlink.json";fs::create_hard_link(city,hard);
    CHECK(!WriteSimulationReportFile(hard,*protectedFiles,report,error)&&Get(hard)=="original city bytes");
    CHECK(fs::remove(hard));
    const auto symbolic=root/L"symbolic.json";
#ifdef WIN32
    const bool haveSymlink=CreateSymbolicLinkW(symbolic.c_str(),city.c_str(),SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE)!=0;
    if(haveSymlink){CHECK(!WriteSimulationReportFile(symbolic,*protectedFiles,report,error)&&Get(city)=="original city bytes");CHECK(fs::remove(symbolic));}
    else {CHECK(GetLastError()==ERROR_PRIVILEGE_NOT_HELD||GetLastError()==ERROR_INVALID_PARAMETER);std::printf("SKIP symlink creation: unavailable Windows privilege\n");}
#else
    fs::create_symlink(asset,symbolic);
    CHECK(!WriteSimulationReportFile(symbolic,*protectedFiles,report,error));
    CHECK(fs::is_symlink(symbolic) && fs::remove(symbolic));
#endif
    const auto unrelated=root/L"unrelated.Sc2";CHECK(Put(unrelated,"another city must survive"));
    CHECK(!WriteSimulationReportFile(unrelated,*protectedFiles,report,error)&&Get(unrelated)=="another city must survive");
    CHECK(!WriteSimulationReportFile(root/L"new.SC2",*protectedFiles,report,error)&&!fs::exists(root/L"new.SC2"));
    CHECK(fs::remove(unrelated));
    const auto dotCity=root/L".sC2";CHECK(Put(dotCity,"hidden city must survive"));
    CHECK(!WriteSimulationReportFile(dotCity,*protectedFiles,report,error)&&Get(dotCity)=="hidden city must survive");
    CHECK(fs::remove(dotCity));
    model->state.census.population=987;report.gameplay=EncodeGameplayState(model->View());
    // Read-only destination and an OS sharing lock exercise failure after the
    // complete temporary report has been written; the old bytes must survive.
#ifdef WIN32
    CHECK(SetFileAttributesW(reportPath.c_str(),FILE_ATTRIBUTE_READONLY));
    CHECK(!WriteSimulationReportFile(reportPath,*protectedFiles,report,error)&&Get(reportPath)==committed&&Entries(root)==originalEntries);
    CHECK(SetFileAttributesW(reportPath.c_str(),FILE_ATTRIBUTE_NORMAL));
    HANDLE locked=CreateFileW(reportPath.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);CHECK(locked!=INVALID_HANDLE_VALUE);
    const bool lockedResult=WriteSimulationReportFile(reportPath,*protectedFiles,report,error);CloseHandle(locked);
    CHECK(!lockedResult&&!error.empty()&&Get(reportPath)==committed&&Entries(root)==originalEntries);
#else
    fs::permissions(reportPath,fs::perms::owner_read);
    CHECK(!WriteSimulationReportFile(reportPath,*protectedFiles,report,error) && Get(reportPath)==committed);
    fs::permissions(reportPath,fs::perms::owner_write,fs::perm_options::add);
#endif
    auto invalid=report;invalid.completed=1;
    CHECK(!WriteSimulationReportFile(reportPath,*protectedFiles,invalid,error)&&Get(reportPath)==committed&&Entries(root)==originalEntries);
    CHECK(!WriteSimulationReportFile(root/L"absent"/L"out.json",*protectedFiles,report,error));
    CHECK(!WriteSimulationReportFile(root,*protectedFiles,report,error));
    CHECK(!WriteSimulationReportFile(fs::path{},*protectedFiles,report,error));
    CHECK(!WriteSimulationReportFile(fs::path(std::wstring(L"bad\0name",8)),*protectedFiles,report,error));
#ifdef WIN32
    CHECK(!WriteSimulationReportFile(root/L"alternate:stream",*protectedFiles,report,error));
    CHECK(!WriteSimulationReportFile(root/L"NUL",*protectedFiles,report,error));
    CHECK(Get(reportPath)==committed&&Entries(root)==originalEntries);
    HANDLE writer=CreateFileW(city.c_str(),GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,0,nullptr);
    if(writer!=INVALID_HANDLE_VALUE)CloseHandle(writer);CHECK(writer==INVALID_HANDLE_VALUE);
    CHECK(!MoveFileExW(city.c_str(),(root/L"renamed.sc2").c_str(),0)&&Get(city)=="original city bytes");
    const auto link=root/L"directory-link";CHECK(Junction(link,root));
    CHECK(!WriteSimulationReportFile(link/L"sprite asset.dat",*protectedFiles,report,error));
    CHECK(!WriteSimulationReportFile(link,*protectedFiles,report,error));
    auto linkedInputs=ProtectedReportInputs::Open({link/L"city input.sc2"},error);CHECK(linkedInputs);
    Directory alternative;CHECK(alternative.Create());CHECK(Put(alternative.path/L"city input.sc2","different target"));
    CHECK(fs::remove(link)&&Junction(link,alternative.path));
    CHECK(Get(link/L"city input.sc2")=="different target");
    auto pinned=linkedInputs->Read(0,error);CHECK(pinned&&std::string(pinned->begin(),pinned->end())=="original city bytes");
    CHECK(!linkedInputs->Read(1,error)&&!error.empty());
    CHECK(fs::remove(link));linkedInputs.reset();
#else
    CHECK(Put(asset,"modified"));
    auto pinned=protectedFiles->Read(1,error);
    CHECK(pinned&&std::string(pinned->begin(),pinned->end())=="original sprite bytes");
    CHECK(!WriteSimulationReportFile(reportPath,*protectedFiles,report,error));
    fs::rename(asset,root/"moved");
    CHECK(Put(asset,"original sprite bytes"));
    CHECK(!WriteSimulationReportFile(reportPath,*protectedFiles,report,error));
    CHECK(Get(reportPath)==committed);
    fs::remove(root/"moved");
    protectedFiles=ProtectedReportInputs::Open({city,asset},error);
    CHECK(protectedFiles && Entries(root)==originalEntries);
#endif
    model->state.census.population=654;report.gameplay=EncodeGameplayState(model->View());
    const auto left=root/L"left.json",right=root/L"right.json";
    bool leftOk=false,rightOk=false;std::string leftError,rightError;
    std::thread a([&]{leftOk=WriteSimulationReportFile(left,*protectedFiles,report,leftError);});
    std::thread b([&]{rightOk=WriteSimulationReportFile(right,*protectedFiles,report,rightError);});a.join();b.join();
    CHECK(leftOk&&rightOk);
    CHECK(CompareSimulationReportFiles(left,right,error)==ReportComparison::Equal&&error.empty());
    const auto leftBefore=Get(left),rightBefore=Get(right);
    CHECK(CompareSimulationReportFiles(left,reportPath,error)==ReportComparison::Equal);
    CHECK(Get(left)==leftBefore&&Get(right)==rightBefore);
    model->state.census.population=999;report.gameplay=EncodeGameplayState(model->View());
    CHECK(WriteSimulationReportFile(right,*protectedFiles,report,error));
    CHECK(CompareSimulationReportFiles(left,right,error)==ReportComparison::Different&&!error.empty());
    const auto corrupt=root/L"corrupt.json";CHECK(Put(corrupt,"not a report"));
    CHECK(!ReadSimulationReportFile(corrupt,error)&&!error.empty());
    CHECK(CompareSimulationReportFiles(corrupt,left,error)==ReportComparison::Invalid);
    CHECK(Get(corrupt)=="not a report");
    CHECK(!ReadSimulationReportFile(root/L"missing.json",error));
    CHECK(!ReadSimulationReportFile(root,error));
    CHECK(Get(city)=="original city bytes"&&Get(asset)=="original sprite bytes");
    protectedFiles.reset();CHECK(Put(city,"lease released"));
    return 0;
}
