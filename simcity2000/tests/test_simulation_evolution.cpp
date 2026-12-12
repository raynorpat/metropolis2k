#include "data/CityFile.h"
#include "data/SpriteBank.h"
#include "sim/SpriteMetrics.h"
#include "tools/GameplayEncoding.h"
#include "tools/HeadlessNumericProfile.h"
#include "tools/HeadlessSimulationHost.h"
#include <cstdio>
#include <filesystem>

using namespace sc2k::sim;
using namespace sc2k::tools;
#define CHECK(c) do { if (!(c)) { std::fprintf(stderr, "Evolution line %d: %s (%s)\n", __LINE__, #c, error.c_str()); return 1; } } while (0)

int main() {
    std::string error;
    const std::filesystem::path root(SC2K_DEMO_DIR);
    const auto loaded = sc2k::data::CityFile::Load(root / "DEMOCITY.SC2");
    CHECK(loaded);
    std::vector<MarkerSpriteMetrics> metrics;
    using sc2k::data::SpriteBank;
    CHECK(BuildSpriteMetrics(SpriteBank::Load(root / "SPECIAL.DAT"), SpriteBank::Load(root / "LARGE.DAT"),
                             SpriteBank::Load(root / "SMALLMED.DAT"), metrics, error));
    HeadlessNumericProfile profile({1,1,1}, std::move(metrics), std::uint8_t{0});
    std::vector<CanonicalBytes> months;
    for (auto speed : {Speed::Swallow, Speed::Turtle, Speed::Llama, Speed::Cheetah}) {
        SimulationSession session;
        CHECK(session.Load(loaded.city, profile.Inputs(), error));
        HeadlessSimulationHost host(profile.Environment(), 0);
        Phase0CallbackDriver driver(session, host);
        session.SetSpeed(speed);
        for (unsigned i = 0; i < 300; ++i) {
            if (speed != Speed::Swallow && i % 37 == 9) {
                session.SetSpeed(Speed::Pause);
                for (unsigned beat = 0; beat < 8; ++beat) session.Heartbeat();
                auto paused = driver.Advance();
                CHECK(paused && paused->status == AdvanceStatus::Paused && !paused->completed);
                CHECK(session.Calendar().steps == 9610 + i);
                session.SetSpeed(speed);
            }
            auto next = driver.Advance();
            for (int beat = 0; next && next->status == AdvanceStatus::NotDue && beat < 8; ++beat) {
                session.Heartbeat();
                next = driver.Advance();
            }
            while (next && next->status == AdvanceStatus::NeedsCallback) {
                CHECK(driver.DispatchPending(error) == Phase0DispatchStatus::Handled);
                next = driver.Advance();
            }
            CHECK(next && next->completed && next->status == AdvanceStatus::Advanced);
            CHECK(host.ConsumeCommitted(*next, error));
            CHECK(session.Calendar().steps == 9611 + i && next->phase == (9611 + i) % 25);
            const auto& state = session.State();
            if (next->phase == 21) {
                const auto& census = state.census;
                CHECK(census.period);
                std::uint64_t total = 0;
                for (unsigned j = 0; j < 3; ++j) {
                    const auto units = std::uint64_t(census.scanTotals[2*j+1]) + census.scanTotals[2*j+2];
                    CHECK(units == census.period->sectorUnits[j]);
                    total += units;
                    CHECK(census.demand[j] >= -2000 && census.demand[j] <= 2000);
                }
                CHECK(total * 10 == census.population);
            }
            if ((i+1) % 25 == 0) {
                std::array<int,256> inventory{};
                const auto& city = session.City();
                for (std::size_t tile = 0; tile < city.xbld.size(); ++tile)
                    if ((city.xzon[tile] & 15) != 7) ++inventory[city.xbld[tile]];
                for (unsigned id = 0; id < inventory.size(); ++id)
                    CHECK(inventory[id] == state.buildingTileCounts[id]);
                CHECK(state.utilities && state.utilities->powerMetric <= 100 && state.utilities->waterMetric <= 100);
                CHECK(host.RemovalEffects().OutstandingBindings() == 0);
                auto bytes = EncodeSessionGameplay(session, error);
                CHECK(bytes);
                if (speed == Speed::Swallow) months.push_back(std::move(*bytes));
                else CHECK(*bytes == months.at(i/25));
            }
        }
    }
    return 0;
}
