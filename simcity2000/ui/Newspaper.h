#pragma once
#include "data/TextBank.h"
#include "sim/SimulationSession.h"

namespace sc2k::ui {
struct Story {
    std::string headline, body;
    unsigned notice=0, entry=0, draws=0;
};
struct Newspaper {
    std::string city;
    unsigned title=0, publication=0, steps=0, weather=0, editorial=0;
    bool extra=false;
    std::vector<Story> stories;
    unsigned illustration=0;
};
class NewspaperBank {
public:
    bool Load(const data::TextBankResult&);
    Newspaper Issue(const sim::SimulationState&, const std::string& city, unsigned steps,
                    unsigned publication, std::optional<sim::AnnualMicroNotice> extra={},
                    unsigned salt=1) const;
private:
    struct Expansion;
    std::array<unsigned,250> first_{}, count_{};
    std::vector<std::string> text_;
};
}
