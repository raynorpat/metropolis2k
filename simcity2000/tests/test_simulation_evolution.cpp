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

int main(int argc,char** argv) {
    const bool edited=argc==2 && std::string(argv[1])=="--edited";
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
    const Speed speeds[]={Speed::Swallow,Speed::Turtle,Speed::Llama,Speed::Cheetah};
    std::vector<int> charges,tiles;
    for (unsigned run=0;run<(edited?2u:4u);++run) {
        const auto speed=speeds[run];
        SimulationSession session;
        CHECK(session.Load(loaded.city, profile.Inputs(), error));
        HeadlessSimulationHost host(profile.Environment(), 0);
        Phase0CallbackDriver driver(session, host);
        if (edited) {
            // Fixed clear land in DEMOCITY. Apply each stroke exactly once.
            session.SetSpeed(Speed::Pause);
            const auto funds=session.State().treasury;
            const auto before=std::make_unique<CityModel>(session.City());
            std::vector<int> paid,changed;
            for (auto result : {
                session.CommitTransport({TransportTool::Road,30,47,35,47}),
                session.CommitTransport({TransportTool::PowerLine,30,50,35,50}),
                session.CommitTransport({TransportTool::Pipe,30,47,35,47}),
                session.CommitZone({1,30,48,35,49}),
                session.CommitEdit({EditTool::Trees,30,51})}) {
                CHECK(result.status==EditStatus::Committed && result.charge>0);
                paid.push_back(result.charge);
            }
            int total=0;
            for (auto cost:paid) total+=cost;
            CHECK(session.State().treasury==funds-total && session.Calendar().steps==9610);
            const auto& map=session.City();
            CHECK(map.xund && before->xund);
            unsigned footprint=0;
            for (int i=0;i<16384;++i) {
                const bool built=map.xbld[i]!=before->xbld[i] || map.xzon[i]!=before->xzon[i] ||
                    (*map.xund)[i]!=(*before->xund)[i];
                if (built) ++footprint;
                if (built || map.xbit[i]!=before->xbit[i] ||
                    map.xter[i]!=before->xter[i] || map.altm[i]!=before->altm[i])
                    changed.push_back(i);
            }
            CHECK((paid==std::vector<int>{60,12,18,60,3}));
            for (int x=30;x<=35;++x) {
                CHECK(map.xbld[x*128+47] && (*map.xund)[x*128+47] && map.xbld[x*128+50]);
                for (int y=48;y<=49;++y) CHECK((map.xzon[x*128+y]&15)==1);
            }
            CHECK(map.xbld[30*128+51]>=6 && map.xbld[30*128+51]<=7);
            CHECK(footprint==25 && changed.size()==370);
            if (!run) { charges=paid; tiles=changed; }
            else CHECK(charges==paid && tiles==changed);
            std::printf("Edit charges");
            for (auto cost:paid) std::printf(" %d",cost);
            std::printf(", changed tiles %zu\n",changed.size());
        }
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
                if (i==299) {
                    const auto& services=*state.utilities;
                    CHECK(state.census.population==(edited?10090u:10300u));
                    CHECK(state.treasury==(edited?967121:967281));
                    CHECK(services.powerCapacity==704 && services.waterSupply==(edited?1235:1478));
                    std::printf("Year population %u treasury %d power %d water %d\n",
                        unsigned(state.census.population),int(state.treasury),
                        int(services.powerCapacity),int(services.waterSupply));
                }
                auto bytes = EncodeSessionGameplay(session, error);
                CHECK(bytes);
                if (speed == Speed::Swallow) months.push_back(std::move(*bytes));
                else CHECK(*bytes == months.at(i/25));
            }
        }
    }
    return 0;
}
