#pragma once
#include <filesystem>
#include <memory>
#include <string>

namespace sc2k::audio {
enum class Output { Automatic, WinMM, Opl3 };
enum class MusicEvent { Resume, Enable, Disaster, About, Recreation, Budget };
class MusicSequence {
public:
    // Zero means no device request.
    int Select(MusicEvent event,bool playing,int budgetId=0);
private:
    unsigned next_=0;
};

#ifdef WIN32
class Music {
public:
    Music();
    ~Music();
    void Play(const std::filesystem::path& directory,int id,Output output=Output::Automatic);
    bool Playing() const;
    void Stop();
private:
    struct Player;
    std::unique_ptr<Player> player_;
};
#endif
}
