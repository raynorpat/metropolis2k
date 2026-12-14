#include "data/CitySave.h"
#include "data/CityFile.h"
#include "sim/SimulationSession.h"

#ifdef WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <atomic>
#include <cstddef>
#include <cstring>
#include <cwchar>
#else
#include "platform/PosixFiles.h"
#endif
#include <stdexcept>

namespace sc2k::data {
namespace {
namespace fs = std::filesystem;
using Bytes = std::vector<std::uint8_t>;

void VerifyCity(const Bytes& actual, const Bytes& expected)
{
    const auto loaded = CityFile::LoadBytes(actual);
    if (!loaded) throw std::runtime_error("Cannot reload city file: " + loaded.error.Format());
    if (CityFile::EncodeCity(loaded.city) != expected)
        throw std::runtime_error("City data changed during reload");
}

#ifdef WIN32
[[noreturn]] void Fail(const char* operation, DWORD code = GetLastError())
{
    throw std::runtime_error(std::string(operation) + " (Windows error " + std::to_string(code) + ")");
}

fs::path Destination(const fs::path& path)
{
    const auto leaf = path.filename().native();
    if (path.native().find(L'\0') != std::wstring::npos ||
        leaf.find(L':') != std::wstring::npos ||
        CompareStringOrdinal(path.extension().c_str(), -1, L".sc2", -1, TRUE) != CSTR_EQUAL)
        throw std::runtime_error("Choose a city filename ending in .SC2");
    // Win32 treats device names as special even with an extension.
    auto stem = leaf.substr(0, leaf.find(L'.'));
    while (!stem.empty() && stem.back() == L' ') stem.pop_back();
    for (auto& c : stem)
        if (c >= L'a' && c <= L'z') c -= L'a' - L'A';
    if (stem == L"CON" || stem == L"PRN" || stem == L"AUX" || stem == L"NUL" ||
        (stem.size() == 4 && (stem.substr(0,3) == L"COM" || stem.substr(0,3) == L"LPT") &&
         stem[3] >= L'1' && stem[3] <= L'9'))
        throw std::runtime_error("Choose a city filename other than a device name");
    const auto absolute = fs::absolute(path);
    return fs::canonical(absolute.parent_path()) / leaf;
}

void CheckDestination(const fs::path& path)
{
    const auto attributes = GetFileAttributesW(path.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        const auto code = GetLastError();
        if (code != ERROR_FILE_NOT_FOUND) Fail("Cannot inspect city destination", code);
    } else if (attributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT |
                             FILE_ATTRIBUTE_READONLY)) {
        throw std::runtime_error("Choose a writable city file, not a directory, link or read-only file");
    }
}

// Keep the same file object exclusively open through verification and rename.
// A failed transaction deletes only the file it created, even on name collisions.
class PendingCity {
public:
    explicit PendingCity(const fs::path& directory)
    {
        static std::atomic<unsigned> sequence{0};
        for (unsigned attempt = 0; attempt < 256; ++attempt) {
            wchar_t name[13]{};
            std::swprintf(name, 13, L"C%07X.TMP",
                          (static_cast<unsigned>(GetCurrentProcessId()) + sequence.fetch_add(1)) & 0x0fffffffu);
            file_ = CreateFileW((directory / name).c_str(), GENERIC_READ | GENERIC_WRITE | DELETE,
                                0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (file_ != INVALID_HANDLE_VALUE) return;
            const auto code = GetLastError();
            if (code != ERROR_FILE_EXISTS && code != ERROR_ALREADY_EXISTS)
                Fail("Cannot create temporary city file", code);
        }
        throw std::runtime_error("No free temporary city filename");
    }

    PendingCity(const PendingCity&) = delete;
    PendingCity& operator=(const PendingCity&) = delete;
    ~PendingCity()
    {
        if (!published_) {
            FILE_DISPOSITION_INFO remove{TRUE};
            SetFileInformationByHandle(file_, FileDispositionInfo, &remove, sizeof(remove));
        }
        CloseHandle(file_);
    }

    void Write(const Bytes& bytes)
    {
        std::size_t offset = 0;
        while (offset < bytes.size()) {
            DWORD written = 0;
            const auto size = static_cast<DWORD>(bytes.size() - offset);
            if (!WriteFile(file_, bytes.data() + offset, size, &written, nullptr))
                Fail("Cannot write city data");
            if (!written) throw std::runtime_error("City write stopped before reaching the end");
            offset += written;
        }
        if (!FlushFileBuffers(file_)) Fail("Cannot flush city file");

        // Drop write access before reloading. Retaining a read/delete handle
        // prevents a path substitution between close, verification and rename.
        HANDLE reader = INVALID_HANDLE_VALUE;
        if (!DuplicateHandle(GetCurrentProcess(), file_, GetCurrentProcess(), &reader,
                             GENERIC_READ | DELETE, FALSE, 0))
            Fail("Cannot retain city file for verification");
        const auto writer = file_;
        file_ = reader;
        if (!CloseHandle(writer)) Fail("Cannot close city writer");
    }

    void Verify(const Bytes& expected) const
    {
        LARGE_INTEGER size{}, start{};
        if (!GetFileSizeEx(file_, &size)) Fail("Cannot check city file length");
        if (size.QuadPart != static_cast<LONGLONG>(expected.size()))
            throw std::runtime_error("Incomplete city file");
        if (!SetFilePointerEx(file_, start, nullptr, FILE_BEGIN)) Fail("Cannot rewind city file");
        Bytes actual(expected.size());
        DWORD count = 0;
        if (!ReadFile(file_, actual.data(), static_cast<DWORD>(actual.size()), &count, nullptr))
            Fail("Cannot read back city file");
        if (count != actual.size() || actual != expected)
            throw std::runtime_error("City data changed during writing");
        VerifyCity(actual, expected);
    }

    void Publish(const fs::path& path, CitySaveMode mode)
    {
        CheckDestination(path);
        const auto& name = path.native();
        if (name.size() > 32767) throw std::runtime_error("City path is too long");
        const auto length = name.size() * sizeof(wchar_t);
        const auto size = sizeof(FILE_RENAME_INFO) + length;
        std::vector<std::uint64_t> buffer((size + 7) / 8);
        auto* rename = reinterpret_cast<FILE_RENAME_INFO*>(buffer.data());
        rename->ReplaceIfExists = mode == CitySaveMode::Replace;
        rename->FileNameLength = static_cast<DWORD>(length);
        std::memcpy(rename->FileName, name.c_str(), length + sizeof(wchar_t));
        if (!SetFileInformationByHandle(file_, FileRenameInfo, rename, static_cast<DWORD>(size)))
            Fail("Cannot publish city file");
        published_ = true;
    }

private:
    HANDLE file_ = INVALID_HANDLE_VALUE;
    bool published_ = false;
};
#endif
} // namespace

CitySaveResult SaveCity(const sim::SimulationSession& session,
                        const std::optional<CitySaveTarget>& target, std::string& error)
{
    error.clear();
    if (!target) return CitySaveResult::Cancelled;
    try {
#ifdef WIN32
        const auto destination = Destination(target->path);
        CheckDestination(destination);
#else
        const auto& destination = target->path;
        if (!posix::CitySuffix(destination) || destination.stem().empty() || !destination.has_extension())
            throw std::runtime_error("Choose a city filename ending in .SC2");
#endif
        const auto snapshot = session.CaptureCity(error);
        if (!snapshot) return CitySaveResult::Failed;
        const auto bytes = CityFile::EncodeCity(*snapshot);
#ifdef WIN32
        PendingCity pending(destination.parent_path());
        pending.Write(bytes);
        pending.Verify(bytes);
        pending.Publish(destination, target->mode);
#else
        posix::PendingFile pending(destination);
        pending.Write(bytes.data(), bytes.size());
        const auto actual = pending.Read(bytes.size());
        if (actual != bytes) throw std::runtime_error("City data changed during writing");
        VerifyCity(actual, bytes);
        pending.Publish(target->mode == CitySaveMode::Replace);
#endif
        return CitySaveResult::Saved;
    } catch (const std::exception& failure) {
        error = failure.what();
        return CitySaveResult::Failed;
    }
}
} // namespace sc2k::data
