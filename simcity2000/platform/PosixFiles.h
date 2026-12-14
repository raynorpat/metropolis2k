#pragma once
#ifndef WIN32
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace sc2k::posix {
using Bytes = std::vector<std::uint8_t>;
namespace fs = std::filesystem;

bool CitySuffix(const fs::path& path);

class File {
public:
    explicit File(int fd);
    ~File();
    File(File&& other) noexcept;
    File(const File&) = delete;
    File& operator=(const File&) = delete;
    Bytes Read(std::size_t limit) const;
    int Get() const { return fd_; }
private:
    int fd_;
};

// Hold a shared advisory lock and retain the exact bytes used by the runner.
class Input {
public:
    explicit Input(const fs::path& path);
    void Validate(const fs::path& destination) const;
    const Bytes& Data() const { return data_; }
private:
    fs::path path_;
    File file_;
    Bytes data_;
};

class PendingFile {
public:
    explicit PendingFile(const fs::path& destination);
    ~PendingFile();
    void Write(const void* data, std::size_t size);
    Bytes Read(std::size_t limit) const { return file_.Read(limit); }
    void Publish(bool replace, const std::vector<Input>& inputs = {});
private:
    fs::path destination_;
    std::string temporary_;
    File file_;
};
} // namespace sc2k::posix
#endif
