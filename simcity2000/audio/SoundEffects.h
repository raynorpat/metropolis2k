#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <vector>

namespace sc2k::audio {
// UI thread only. The output borrows the sample until replacement or stop.
// Windows defaults to WinMM. Other platforms must supply an output to play.
class SoundEffects {
public:
    using Output = bool (*)(const char* sample, bool loop);
    explicit SoundEffects(Output output=nullptr);
    ~SoundEffects() { Stop(); }
    SoundEffects(const SoundEffects&)=delete;
    SoundEffects& operator=(const SoundEffects&)=delete;
    void Load(const std::filesystem::path& directory, Output output=nullptr);
    bool Play(int id, std::uint64_t now);
    void EndTerrain();
    void Pump(std::uint64_t now);
    void Stop();
    int Active() const { return active_; }
private:
    struct Sample {
        std::vector<char> bytes;
        unsigned milliseconds=0;
    };
    Output output_;
    std::array<Sample,30> samples_;
    int active_=0;
    bool terrain_=false;
    std::uint64_t until_=0;
};
}
