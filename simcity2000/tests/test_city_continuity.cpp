#include "data/CityFile.h"
#include "data/CitySave.h"
#include "data/SpriteBank.h"
#include "sim/Budget.h"
#include "sim/NewCity.h"
#include "sim/OriginalTables.h"
#include "sim/SpriteMetrics.h"
#include "tools/HeadlessNumericProfile.h"
#include "tools/HeadlessSimulationHost.h"
#include <cstdio>
#ifdef WIN32
#include <process.h>
#else
#include <unistd.h>
#endif

namespace fs=std::filesystem;
using namespace sc2k::sim;
using namespace sc2k::tools;
using namespace sc2k::data;

namespace {
#define CHECK(c) do { if (!(c)) { std::fprintf(stderr,"CityContinuity line %d: %s (%s)\n", \
    __LINE__,#c,error.c_str()); return false; } } while (0)

struct Workspace {
    fs::path path;
    ~Workspace() {
        std::error_code ec;
        fs::remove(path/"checkpoint.sc2",ec);
        fs::remove(path,ec);
    }
};

// Each reload gets the normal desktop startup inputs and fresh callback owners.
struct Run {
    SimulationSession session;
    HeadlessSimulationHost host;
    Phase0CallbackDriver driver;
    explicit Run(const HeadlessNumericProfile& profile)
        :host(profile.Environment(),0),driver(session,host) {}
};

bool Reload(std::unique_ptr<Run>& run,const HeadlessNumericProfile& profile,
            const fs::path& path,std::string& error)
{
    auto& before=run->session;
    CHECK(SaveCity(before,CitySaveTarget{path,CitySaveMode::Replace},error)==CitySaveResult::Saved);
    auto file=CityFile::Load(path);
    CHECK(file);
    auto next=std::make_unique<Run>(profile);
    auto& after=next->session;
    CHECK(after.Load(file.city,profile.Inputs(),error));
    CHECK(after.Calendar().steps==before.Calendar().steps && after.Calendar().year==before.Calendar().year &&
          after.Calendar().month==before.Calendar().month && after.CurrentSpeed()==before.CurrentSpeed());
    const auto& a=before.State();
    const auto& b=after.State();
    CHECK(a.treasury==b.treasury && a.settlementLatch==b.settlementLatch);
    CHECK(a.bondCount==b.bondCount && a.bondInterestRates==b.bondInterestRates &&
          a.bondInterestRateSum==b.bondInterestRateSum);
    CHECK(a.settings.policies==b.settings.policies && a.settings.eventSuppression==b.settings.eventSuppression);
    CHECK(a.census.population==b.census.population && a.census.demand==b.census.demand);
    CHECK(a.graphHistory==b.graphHistory && a.availability.years==b.availability.years);
    for (unsigned i=0;i<a.accounts.size();++i) {
        const auto& x=a.accounts[i];
        const auto& y=b.accounts[i];
        CHECK(x.amount==y.amount && x.rate==y.rate && x.accrual==y.accrual);
        CHECK(x.amountHistory==y.amountHistory && x.rateHistory==y.rateHistory);
    }
    const auto& x=before.City();
    const auto& y=after.City();
    CHECK(x.name==y.name && x.xbld==y.xbld && x.xzon==y.xzon && x.altm==y.altm &&
          x.xund==y.xund && x.xter==y.xter && x.xmic==y.xmic && x.xtxt==y.xtxt);
    CHECK(x.xtrf==y.xtrf && x.xplt==y.xplt && x.xpop==y.xpop && x.xval==y.xval &&
          x.xcrm==y.xcrm && x.xplc==y.xplc && x.xfir==y.xfir && x.xrog==y.xrog);
    run=std::move(next);
    return true;
}

enum class Case { Established, Hard, Borrow };
using Balances=std::array<int,5>;

bool Simulate(const CityModel& city,const HeadlessNumericProfile& profile,const fs::path& path,
              Case scenario,Balances& balances)
{
    std::string error;
    const auto factors=OriginalSettlementFactors();
    CHECK(factors);
    auto run=std::make_unique<Run>(profile);
    CHECK(run->session.Load(city,profile.Inputs(),error));
    const bool hard=scenario==Case::Hard;
    const bool borrow=scenario==Case::Borrow;
    auto& initial=run->session;
    if (borrow) {
        BudgetDraft draft(initial.State());
        CHECK(draft.NextRate()==4 && draft.Issue() && initial.CommitBudget(draft));
        CHECK(initial.State().treasury==30000);
    }
    if (!initial.State().settings.eventSuppression) CHECK(initial.ToggleDisasters());
    initial.SetSpeed(Speed::Swallow);
    const auto start=initial.Calendar();
    unsigned settlements=0;
    for (unsigned i=1;i<=1500;++i) {
        const unsigned step=start.steps+i;
        if (borrow && i==601) {
            BudgetDraft draft(run->session.State());
            CHECK(draft.Repay() && run->session.CommitBudget(draft));
            CHECK(run->session.State().treasury==19234);
            CHECK(Reload(run,profile,path,error));
        }
        if (!path.empty() && (step%300==0 || i==101)) CHECK(Reload(run,profile,path,error));
        auto& s=run->session;
        const auto& state=s.State();
        const auto cash=state.treasury;
        std::int64_t net=0;
        const bool january=step%300==0;
        if (january) {
            CHECK(state.settlementLatch==1);
            for (unsigned j=0;j<state.accounts.size();++j) {
                const int divisor=12*int((*factors)[j]);
                if (divisor) net+=state.accounts[j].accrual/divisor;
            }
            if (hard) {
                CHECK(state.bondCount==1 && state.bondInterestRateSum==3);
                CHECK(state.accounts[4].amount==1 && state.accounts[4].rate==30000);
                CHECK(state.accounts[4].accrual==360000 && net==-300);
            }
            // 004137B3 sums before dividing by twelve, whereas 00463EEC
            // truncates each account first. Each can contribute < $1 of drift.
            const auto accrued=BudgetDraft(state).Forecast(11).accrued;
            CHECK(accrued-net<16 && net-accrued<16);
            if (borrow) {
                // Issue follows the first January posting. Repayment follows
                // the third January posting. Each year truncates separately.
                constexpr int months[]={11,12,1,0,0};
                const int interest=months[settlements]*40000;
                CHECK(state.accounts[4].accrual==interest && net==-interest/1200);
            }
            std::printf("%s %u opening %d settlement %lld accrued %lld population %u\n",
                city.name.c_str(),unsigned(s.Calendar().year+1),int(cash),static_cast<long long>(net),
                static_cast<long long>(accrued),unsigned(state.census.population));
        }
        auto result=run->driver.Advance();
        for (int n=0;result && !result->completed && n<1024;++n) {
            if (result->status==AdvanceStatus::NotDue) s.Heartbeat();
            else if (result->status==AdvanceStatus::NeedsCallback) {
                CHECK(run->driver.DispatchPending(error)==Phase0DispatchStatus::Handled);
            } else if (result->status==AdvanceStatus::NeedsDecision && result->decision &&
                       result->decision->kind==DecisionKind::SpecialAreaOffer) {
                CHECK(s.ResolveDecision(result->decision->id,7,error)); // IDNO
            } else break;
            result=run->driver.Advance();
        }
        if (result && !result->completed) error=std::to_string(step)+": "+result->error;
        CHECK(result && result->completed && result->status==AdvanceStatus::Advanced);
        CHECK(run->host.ConsumeCommitted(*result,error));
        CHECK(s.Calendar().steps==step && s.Calendar().month==step/25%12);
        CHECK(result->phase0Effects.finance.settled==january);
        const auto& now=s.State();
        CHECK(now.treasury==cash+net);
        if (hard) CHECK(now.accounts[4].amount==1);
        if (january) {
            balances[settlements++]=now.treasury;
            CHECK(!now.settlementLatch && s.Calendar().year==start.year+settlements);
            if (!path.empty()) CHECK(Reload(run,profile,path,error));
        }
        if (step%25==0) {
            const auto& current=run->session.State();
            CHECK(current.utilities && current.utilities->powerMetric<=100 && current.utilities->waterMetric<=100);
            CHECK(current.bondCount==unsigned(hard || (borrow && i<=600)));
            if (scenario==Case::Established) {
                // Broad guardrails around the supplied city's starting scale.
                CHECK(current.census.population>=5000 && current.census.population<=25000);
                CHECK(current.treasury>=900000 && current.treasury<=1100000);
                CHECK(current.utilities->powerCapacity>0 && current.utilities->waterSupply>0);
            } else CHECK(current.census.population==0);
            for (auto demand:current.census.demand) CHECK(demand>=-2000 && demand<=2000);
        }
    }
    CHECK(settlements==5);
    if (borrow) CHECK(run->session.State().treasury==19201);
    return true;
}
}

int main()
{
    const fs::path root(SC2K_DEMO_DIR);
    const auto city=CityFile::Load(root/"DEMOCITY.SC2");
    std::string error;
    std::vector<MarkerSpriteMetrics> metrics;
    if (!city || !BuildSpriteMetrics(SpriteBank::Load(root/"SPECIAL.DAT"),SpriteBank::Load(root/"LARGE.DAT"),
                                     SpriteBank::Load(root/"SMALLMED.DAT"),metrics,error)) return 1;
    HeadlessNumericProfile profile({1,1,1},std::move(metrics),std::uint8_t{0});
    auto map=GenerateMap({},42);
    if (!map) return 1;
    ConfigureCity(*map,"First Bond",1900,3,42);
#ifdef WIN32
    const auto pid = _getpid();
#else
    const auto pid = getpid();
#endif
    const auto dir=fs::current_path()/("continuity-"+std::to_string(pid));
    if (!fs::create_directory(dir)) return 1;
    Workspace workspace{dir};
    const auto path=dir/"checkpoint.sc2";
    Balances demo{},replay{},uninterrupted{},reloaded{},borrowed{};
    if (!Simulate(city.city,profile,path,Case::Established,demo) ||
        !Simulate(city.city,profile,path,Case::Established,replay) || demo!=replay ||
        !Simulate(*map,profile,{},Case::Hard,uninterrupted) ||
        !Simulate(*map,profile,path,Case::Hard,reloaded)) return 1;
    if (reloaded!=uninterrupted || reloaded.back()!=8500) return 1;
    auto easy=GenerateMap({},42);
    if (!easy) return 1;
    ConfigureCity(*easy,"Repayment",1900,1,42);
    return Simulate(*easy,profile,path,Case::Borrow,borrowed) ? 0:1;
}
