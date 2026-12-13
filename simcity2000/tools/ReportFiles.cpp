#include "tools/ReportFiles.h"
#ifdef WIN32
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0602
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstring>
#include <cwchar>
#include <mutex>
#else
#include "platform/PosixFiles.h"
#endif
#include <stdexcept>

namespace sc2k::tools {
namespace {
namespace fs=std::filesystem;
constexpr std::size_t maximumJson=1024u*1024u*1024u;
void Require(bool condition,const char* error){if(!condition)throw std::runtime_error(error);}
#ifdef WIN32
[[noreturn]] void WindowsError(const char* action,DWORD code=GetLastError()) {
    throw std::runtime_error(std::string(action)+" (Windows error "+std::to_string(code)+")");
}
class Handle {
public:
    explicit Handle(HANDLE value=INVALID_HANDLE_VALUE):value_(value){}
    ~Handle(){if(Valid())CloseHandle(value_);}
    Handle(const Handle&)=delete;Handle& operator=(const Handle&)=delete;
    Handle(Handle&& other)noexcept:value_(other.value_){other.value_=INVALID_HANDLE_VALUE;}
    bool Valid()const{return value_!=INVALID_HANDLE_VALUE;}
    HANDLE Get()const{return value_;}
private:HANDLE value_;
};
fs::path AbsoluteFile(const fs::path& input) {
    const auto& text=input.native();
    Require(!text.empty()&&text.find(L'\0')==std::wstring::npos,"file path must be nonempty without NUL");
    Require(text.rfind(L"\\\\.\\",0)!=0&&text.rfind(L"\\??\\",0)!=0,"device paths are not report files");
    const auto size=GetFullPathNameW(text.c_str(),0,nullptr,nullptr);if(!size)WindowsError("cannot resolve file path");
    std::wstring full(size,L'\0');const auto used=GetFullPathNameW(text.c_str(),size,full.data(),nullptr);
    if(!used||used>=size)WindowsError("cannot resolve file path");full.resize(used);
    fs::path result=fs::path(full).lexically_normal();const auto leaf=result.filename().native();
    Require(!leaf.empty()&&leaf!=L"."&&leaf!=L".."&&leaf.back()!=L'.'&&leaf.back()!=L' '&&leaf.find(L':')==std::wstring::npos,
        "report files require an ordinary filename without a stream suffix");
    auto stem=leaf.substr(0,leaf.find(L'.'));for(auto& c:stem)if(c>=L'a'&&c<=L'z')c-=L'a'-L'A';
    Require(stem!=L"CON"&&stem!=L"PRN"&&stem!=L"AUX"&&stem!=L"NUL"&&
        !(stem.size()==4&&(stem.substr(0,3)==L"COM"||stem.substr(0,3)==L"LPT")&&stem[3]>=L'1'&&stem[3]<=L'9'),
        "DOS device names are not report files");
    return result;
}
FILE_ATTRIBUTE_TAG_INFO Attributes(HANDLE file) {
    FILE_ATTRIBUTE_TAG_INFO value{};
    if(!GetFileInformationByHandleEx(file,FileAttributeTagInfo,&value,sizeof(value)))WindowsError("cannot inspect file attributes");
    return value;
}
void Regular(HANDLE file) {
    Require(GetFileType(file)==FILE_TYPE_DISK,"report inputs must be disk files");
    Require((Attributes(file).FileAttributes&FILE_ATTRIBUTE_DIRECTORY)==0,"report inputs cannot be directories");
}
FILE_ID_INFO Identity(HANDLE file) {
    FILE_ID_INFO id{};if(!GetFileInformationByHandleEx(file,FileIdInfo,&id,sizeof(id)))WindowsError("cannot identify protected file");return id;
}
bool Same(const FILE_ID_INFO& a,const FILE_ID_INFO& b) {
    return a.VolumeSerialNumber==b.VolumeSerialNumber&&std::memcmp(a.FileId.Identifier,b.FileId.Identifier,sizeof(a.FileId.Identifier))==0;
}
Handle ReadHandle(const fs::path& path) {
    Handle file(CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,nullptr));
    if(!file.Valid())WindowsError("cannot open input file for stable reading");Regular(file.Get());return file;
}
std::wstring FinalPath(HANDLE directory) {
    auto size=GetFinalPathNameByHandleW(directory,nullptr,0,FILE_NAME_NORMALIZED|VOLUME_NAME_DOS);
    if(!size)WindowsError("cannot resolve report directory");std::wstring path(size,L'\0');
    auto used=GetFinalPathNameByHandleW(directory,path.data(),size,FILE_NAME_NORMALIZED|VOLUME_NAME_DOS);
    if(!used||used>=size)WindowsError("cannot resolve report directory");path.resize(used);return path;
}
void CheckDestination(const fs::path& output,const std::vector<FILE_ID_INFO>& protectedIds) {
    Handle existing(CreateFileW(output.c_str(),FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,
        OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OPEN_REPARSE_POINT,nullptr));
    if(!existing.Valid()){const auto code=GetLastError();if(code==ERROR_FILE_NOT_FOUND)return;WindowsError("cannot inspect report destination",code);}
    const auto attributes=Attributes(existing.Get()).FileAttributes;
    Require((attributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))==0,"report destination must be a regular file, not a link or directory");
    const auto id=Identity(existing.Get());
    for(const auto& input:protectedIds)Require(!Same(id,input),"report destination aliases a protected input");
}
class TemporaryFile {
public:
    explicit TemporaryFile(Handle handle):handle_(std::move(handle)){}
    ~TemporaryFile(){if(!published_){FILE_DISPOSITION_INFO disposition{TRUE};SetFileInformationByHandle(handle_.Get(),FileDispositionInfo,&disposition,sizeof(disposition));}}
    HANDLE Get()const{return handle_.Get();}
    void Published()noexcept{published_=true;}
private:Handle handle_;bool published_=false;
};
Handle CreateTemporary(const fs::path& parent,const fs::path& destination) {
    static std::atomic<std::uint64_t> serial{0};
    for(unsigned attempt=0;attempt<1024;++attempt){
        // Already-8.3 ASCII names have no distinct auto-generated DOS alias.
        // Exclude the requested leaf before CREATE_NEW, including case variants.
        const auto key=static_cast<unsigned>((std::uint64_t{GetCurrentProcessId()}*2654435761u+serial.fetch_add(1))&0x0fffffffu);
        wchar_t name[13]{};std::swprintf(name,13,L"S%07X.TMP",key);
        if(CompareStringOrdinal(name,-1,destination.filename().c_str(),-1,TRUE)==CSTR_EQUAL)continue;
        Handle file(CreateFileW((parent/name).c_str(),GENERIC_WRITE|DELETE,FILE_SHARE_READ,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr));
        if(file.Valid())return file;const auto code=GetLastError();
        if(code!=ERROR_FILE_EXISTS&&code!=ERROR_ALREADY_EXISTS)WindowsError("cannot create report temporary file",code);
    }
    throw std::runtime_error("report temporary filename space exhausted");
}
void Rename(HANDLE file,const fs::path& output) {
    const auto& name=output.native();const auto nameBytes=name.size()*sizeof(wchar_t);
    Require(nameBytes<=32767u*sizeof(wchar_t),"report destination path is too long");
    const auto bytes=offsetof(FILE_RENAME_INFO,FileName)+nameBytes+sizeof(wchar_t);
    std::vector<std::uint64_t> aligned((bytes+sizeof(std::uint64_t)-1)/sizeof(std::uint64_t));
    auto* info=reinterpret_cast<FILE_RENAME_INFO*>(aligned.data());info->ReplaceIfExists=TRUE;info->RootDirectory=nullptr;
    info->FileNameLength=static_cast<DWORD>(nameBytes);std::memcpy(info->FileName,name.c_str(),nameBytes+sizeof(wchar_t));
    if(!SetFileInformationByHandle(file,FileRenameInfo,info,static_cast<DWORD>(bytes)))WindowsError("cannot publish report rename");
}
CanonicalBytes ReadBytes(HANDLE file) {
    LARGE_INTEGER zero{},size{};
    if(!SetFilePointerEx(file,zero,nullptr,FILE_BEGIN))WindowsError("cannot rewind protected input");
    if(!GetFileSizeEx(file,&size))WindowsError("cannot size report file");
    Require(size.QuadPart>=0&&size.QuadPart<=maximumJson,"input exceeds supported byte limit");
    CanonicalBytes text(static_cast<std::size_t>(size.QuadPart));std::size_t offset=0;
    while(offset<text.size()){
        const auto wanted=static_cast<DWORD>((std::min)(text.size()-offset,std::size_t{1024*1024}));DWORD got=0;
        if(!ReadFile(file,text.data()+offset,wanted,&got,nullptr))WindowsError("cannot read report file");
        Require(got!=0,"report file ended before its recorded size");offset+=got;
    }
    return text;
}
} // namespace
struct ProtectedReportInputs::Impl { std::vector<Handle> files;std::vector<FILE_ID_INFO> identities;mutable std::mutex readMutex; };
#else
} // namespace
struct ProtectedReportInputs::Impl { std::vector<posix::Input> files; };
#endif
ProtectedReportInputs::ProtectedReportInputs():impl_(std::make_unique<Impl>()){}
ProtectedReportInputs::~ProtectedReportInputs()=default;
std::unique_ptr<ProtectedReportInputs> ProtectedReportInputs::Open(const std::vector<fs::path>& paths,std::string& error)
{
    try{
        Require(!paths.empty(),"protected city/input file set is required");
        auto result=std::unique_ptr<ProtectedReportInputs>(new ProtectedReportInputs);
#ifdef WIN32
        for(const auto& path:paths){auto file=ReadHandle(AbsoluteFile(path));result->impl_->identities.push_back(Identity(file.Get()));result->impl_->files.push_back(std::move(file));}
#else
        for (const auto& path : paths) result->impl_->files.emplace_back(path);
#endif
        error.clear();return result;
    }catch(const std::exception& failure){error=failure.what();return nullptr;}
}
std::optional<CanonicalBytes> ProtectedReportInputs::Read(std::size_t index,std::string& error)const
{
    try{
        Require(index<impl_->files.size(),"protected input index is out of range");
#ifdef WIN32
        std::lock_guard<std::mutex> lock(impl_->readMutex);
        auto bytes=ReadBytes(impl_->files[index].Get());
#else
        const auto& bytes = impl_->files[index].Data();
#endif
        error.clear();return bytes;
    }catch(const std::exception& failure){error=failure.what();return std::nullopt;}
}
bool WriteSimulationReportFile(const fs::path& output,const ProtectedReportInputs& inputs,const SimulationReport& report,std::string& error)
{
    try{
        auto text=SerializeSimulationReport(report,error);if(!text)return false;
        Require(text->size()<=maximumJson,"report JSON exceeds supported size");
#ifdef WIN32
        const auto requested=AbsoluteFile(output);
        const auto leaf=requested.filename().native();
        Require(leaf.size()<4||CompareStringOrdinal(leaf.data()+leaf.size()-4,4,L".sc2",4,TRUE)!=CSTR_EQUAL,
            "report output cannot overwrite or create an SC2 city file");
        Handle parent(CreateFileW(requested.parent_path().c_str(),FILE_READ_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,
            OPEN_EXISTING,FILE_FLAG_BACKUP_SEMANTICS,nullptr));
        if(!parent.Valid())WindowsError("cannot open report output directory");
        Require((Attributes(parent.Get()).FileAttributes&FILE_ATTRIBUTE_DIRECTORY)!=0,"report parent is not a directory");
        const auto resolved=fs::path(FinalPath(parent.Get()));const auto destination=resolved/requested.filename();
        CheckDestination(destination,inputs.impl_->identities);
        TemporaryFile temporary(CreateTemporary(resolved,destination));std::size_t offset=0;
        while(offset<text->size()){
            const auto wanted=static_cast<DWORD>((std::min)(text->size()-offset,std::size_t{1024*1024}));DWORD written=0;
            if(!WriteFile(temporary.Get(),text->data()+offset,wanted,&written,nullptr))WindowsError("cannot write report temporary file");
            Require(written!=0,"report temporary file made no write progress");offset+=written;
        }
        if(!FlushFileBuffers(temporary.Get()))WindowsError("cannot flush report temporary file");
        CheckDestination(destination,inputs.impl_->identities);
        Rename(temporary.Get(),destination);temporary.Published();
#else
        Require(!posix::CitySuffix(output), "report output cannot overwrite or create an SC2 city file");
        posix::PendingFile temporary(output);
        temporary.Write(text->data(), text->size());
        temporary.Publish(true, inputs.impl_->files);
#endif
        error.clear();return true;
    }catch(const std::exception& failure){error=failure.what();return false;}
}
std::optional<SimulationReport> ReadSimulationReportFile(const fs::path& input,std::string& error)
{
    auto inputs=ProtectedReportInputs::Open({input},error);if(!inputs)return std::nullopt;
    auto bytes=inputs->Read(0,error);if(!bytes)return std::nullopt;
    try{return ParseSimulationReport(std::string(bytes->begin(),bytes->end()),error);}catch(const std::exception& failure){error=failure.what();return std::nullopt;}
}
ReportComparison CompareSimulationReportFiles(const fs::path& left,const fs::path& right,std::string& error)
{
    auto inputs=ProtectedReportInputs::Open({left,right},error);if(!inputs)return ReportComparison::Invalid;
    auto a=inputs->Read(0,error);if(!a)return ReportComparison::Invalid;
    auto b=inputs->Read(1,error);if(!b)return ReportComparison::Invalid;
    try{return CompareSimulationReports(std::string(a->begin(),a->end()),std::string(b->begin(),b->end()),error);}
    catch(const std::exception& failure){error=failure.what();return ReportComparison::Invalid;}
}
} // namespace sc2k::tools
