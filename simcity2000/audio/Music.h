#pragma once
#include <filesystem>
#include <memory>
#include <string>

namespace sc2k::audio {
enum class Output { Automatic, WinMM, Opl3 };
class Music {
public:
    Music();
    ~Music();
    void Start(const std::filesystem::path& directory,Output output=Output::Automatic);
    void Stop();
private:
    struct Player;
    std::unique_ptr<Player> player_;
};
}
