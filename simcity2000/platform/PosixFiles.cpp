#ifndef WIN32
#include "platform/PosixFiles.h"
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <system_error>
#include <unistd.h>

namespace sc2k::posix {
namespace {
[[noreturn]] void Fail(const char* operation)
{
    throw std::system_error(errno, std::generic_category(), operation);
}

fs::path Absolute(const fs::path& path)
{
    if (path.filename().empty() || path.native().find('\0') != std::string::npos)
        throw std::runtime_error("Expected a filename without NUL");
    return fs::absolute(path);
}

struct stat Info(int fd)
{
    struct stat info{};
    if (fstat(fd, &info)) Fail("Cannot inspect file");
    if (!S_ISREG(info.st_mode)) throw std::runtime_error("Expected a regular file");
    return info;
}

bool Same(const struct stat& a, const struct stat& b)
{
    return a.st_dev == b.st_dev && a.st_ino == b.st_ino;
}

void CheckOutput(const fs::path& path)
{
    struct stat existing{};
    if (lstat(path.c_str(), &existing)) {
        if (errno != ENOENT) Fail("Cannot inspect output");
        return;
    }
    if (!S_ISREG(existing.st_mode) || !(existing.st_mode & 0222) || access(path.c_str(), W_OK))
        throw std::runtime_error("Output must be a writable regular file");
}

fs::path Destination(const fs::path& path)
{
    auto absolute = Absolute(path);
    auto resolved = fs::canonical(absolute.parent_path()) / absolute.filename();
    CheckOutput(resolved);
    return resolved;
}
} // namespace

bool CitySuffix(const fs::path& path)
{
    auto name = path.filename().native();
    if (name.size() < 4) return false;
    auto suffix = name.substr(name.size() - 4);
    return suffix == ".sc2" || suffix == ".SC2" || suffix == ".Sc2" || suffix == ".sC2";
}

File::File(int fd) : fd_(fd) { if (fd < 0) Fail("Cannot open file"); }
File::File(File&& other) noexcept : fd_(other.fd_) { other.fd_ = -1; }
File::~File() { if (fd_ >= 0) close(fd_); }

Bytes File::Read(std::size_t limit) const
{
    const auto size = Info(fd_).st_size;
    if (size < 0 || static_cast<std::uintmax_t>(size) > limit)
        throw std::runtime_error("File exceeds supported byte limit");
    Bytes bytes(static_cast<std::size_t>(size));
    for (std::size_t offset = 0; offset < bytes.size();) {
        auto count = pread(fd_, bytes.data() + offset, bytes.size() - offset, offset);
        if (count < 0 && errno == EINTR) continue;
        if (count < 0) Fail("Cannot read file");
        if (!count) throw std::runtime_error("Unexpected end of file");
        offset += count;
    }
    if (Info(fd_).st_size != size) throw std::runtime_error("File size changed during read");
    return bytes;
}

Input::Input(const fs::path& path)
    : path_(Absolute(path)), file_(open(path_.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC))
{
    if (flock(file_.Get(), LOCK_SH | LOCK_NB)) Fail("Cannot lock input");
    data_ = file_.Read(1024u * 1024u * 1024u);
}

void Input::Validate(const fs::path& destination) const
{
    const auto original = Info(file_.Get());
    struct stat current{};
    if (stat(path_.c_str(), &current) || !Same(original, current) || file_.Read(data_.size()) != data_)
        throw std::runtime_error("Protected input changed during simulation");
    if (!lstat(destination.c_str(), &current) && Same(original, current))
        throw std::runtime_error("Report destination aliases a protected input");
}

PendingFile::PendingFile(const fs::path& destination)
    : destination_(Destination(destination)),
      temporary_((destination_.parent_path() / ".sc2k-XXXXXX").native()),
      file_(mkstemp(temporary_.data()))
{
}

PendingFile::~PendingFile()
{
    struct stat staged{}, named{};
    if (!temporary_.empty() && !fstat(file_.Get(), &staged) &&
        !lstat(temporary_.c_str(), &named) && Same(staged, named))
        unlink(temporary_.c_str());
}

void PendingFile::Write(const void* data, std::size_t size)
{
    auto bytes = static_cast<const char*>(data);
    while (size) {
        auto count = write(file_.Get(), bytes, std::min(size, std::size_t{1024 * 1024}));
        if (count < 0 && errno == EINTR) continue;
        if (count < 0) Fail("Cannot write staged file");
        if (!count) throw std::runtime_error("Incomplete write");
        bytes += count;
        size -= count;
    }
    if (fsync(file_.Get())) Fail("Cannot flush staged file");
}

void PendingFile::Publish(bool replace, const std::vector<Input>& inputs)
{
    for (const auto& input : inputs) input.Validate(destination_);
    CheckOutput(destination_);
    struct stat named{};
    if (lstat(temporary_.c_str(), &named) || !Same(Info(file_.Get()), named))
        throw std::runtime_error("Staged file was replaced");
    if (replace) {
        if (rename(temporary_.c_str(), destination_.c_str())) Fail("Cannot replace output");
        temporary_.clear();
    } else {
        // link fails atomically if the target already exists. The destructor
        // removes the private name after the public name is in place.
        if (link(temporary_.c_str(), destination_.c_str())) Fail("Cannot create output");
    }
}
} // namespace sc2k::posix
#endif
