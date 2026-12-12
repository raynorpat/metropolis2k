#include "tools/GameplayEncoding.h"

namespace sc2k::tools {
namespace {
template<class... T> void Put(CanonicalEncoder& out, const T&... values) { (out.Value(values), ...); }
void City(CanonicalEncoder& out, const sim::CityModel& c)
{
    Put(out,c.altm,c.xter,c.xbld,c.xzon,c.xbit,c.xund,c.xtxt,c.xmic,c.xthg,
        c.xtrf,c.xplt,c.xval,c.xcrm,c.xplc,c.xfir,c.xpop,c.xrog);
}
void State(CanonicalEncoder& out, const sim::SimulationState& s)
{
    const auto& o=s.settings;
    Put(out,o.policies,o.automaticBudget,o.autoGoto,o.sound,o.music,o.eventSuppression,
        o.newspaperSubscription,o.newspaperExtra,o.newspaperSelection);
    Put(out,s.controls.mode,s.controls.rotation,s.controls.difficulty,s.controls.milestoneIndex,
        s.viewport.centreX,s.viewport.centreY);
    Put(out,s.events.pending,s.events.last,s.events.active,s.events.native004B341C);
    const auto& f=s.feedback;
    Put(out,f.native004B20C4,f.native004B39DC,f.sectorMask,f.industryPeakModifier,
        f.pollutionIndustryModifier,f.native004B3030,f.waterCapacityPredicate);
    const auto& u=s.support;
    Put(out,u.native004B30D0,u.native004B3928,u.native004B3C18,u.native004B20C0,
        u.native004B3FF8,u.native004B31F8,u.native004B301C);
    const auto& c=s.census;
    Put(out,c.population,c.populationAccumulator,c.scanTotals,c.period.has_value());
    if(c.period)Put(out,c.period->sectorUnits,c.period->decrease,c.period->increase);
    Put(out,c.demand,c.demandAdjacent,c.sectorCounts);
    out.Value(static_cast<std::uint32_t>(s.demographics.cohorts.size()));
    for(const auto& cohort:s.demographics.cohorts)Put(out,cohort.population,cohort.supportTotalA,cohort.supportTotalB);
    Put(out,s.demographics.selectedPopulationPercent,s.demographics.selectedSupportAverageB,
        s.demographics.selectedSupportAverageA,s.messages.articles);
    out.Value(static_cast<std::uint32_t>(s.messages.notices.size()));
    for(const auto& notice:s.messages.notices)Put(out,notice.words,notice.bytes);
    const auto& r=s.regionalDemand;
    Put(out,r.quantityA,r.quantityB,r.controlA,r.controlB,r.previousSectorTotal);
    out.Value(static_cast<std::uint32_t>(r.neighbours.size()));
    for(const auto& neighbour:r.neighbours)Put(out,neighbour.kind,neighbour.quantityA,neighbour.quantityB,neighbour.quantityC);
    Put(out,s.native004B2FF0,s.weather.supportA,s.weather.supportB,s.weather.supportC,s.weather.condition,s.utilities.has_value());
    if(s.utilities){
        const auto& v=*s.utilities;
        Put(out,v.powerCapacity,v.powerMetric,v.waterSupply,v.waterMetric,v.markedTransportTiles,v.activeTiles,
            v.native004B11A0,v.native004B11A4,v.native004B1200,v.native004D0540,v.native004B1FA8);
    }
    Put(out,s.waterLevel,s.statistics.landValue,s.statistics.crime,s.statistics.traffic,s.statistics.pollution);
    const auto& a=s.availability;
    Put(out,a.years,a.specialAreaState,a.masks,a.additionalMask,a.unlockedGroupCount,a.initialized,
        s.graphHistory,s.labels,s.graphMaxima,s.buildingTileCounts);
    out.Value(static_cast<std::uint32_t>(s.industries.size()));
    for(const auto& industry:s.industries)Put(out,industry.smoothedDemand,industry.taxRatePercent,industry.quantity);
    Put(out,s.treasury,s.settlementLatch,s.bondCount,s.bondInterestRates,s.bondInterestRateSum);
    out.Value(static_cast<std::uint32_t>(s.accounts.size()));
    for(const auto& account:s.accounts)Put(out,account.amount,account.rate,account.accrual,account.amountHistory,account.rateHistory);
    out.Value(s.policeStrengthModifier);
}
void Rectangle(CanonicalEncoder& out,const sim::MarkerRectangle& r) { Put(out,r.left,r.top,r.right,r.bottom); }
void Redraw(CanonicalEncoder& out,const sim::DirtyRedrawRuntime& r)
{
    Rectangle(out,r.dirty);Rectangle(out,r.traversalClip);Rectangle(out,r.rasterClip);
    Put(out,r.shadowMode,r.redrawWord,r.diagonalBounds);
    // bufferBound is opaque bitmap presence only; numeric code never reads it.
}
void Runtimes(CanonicalEncoder& out,const GameplayStateView& v)
{
    out.Value(v.phase0.has_value());
    if(v.phase0){Put(out,v.phase0->annual.native004D1794,v.phase0->annual.locale);Redraw(out,v.phase0->redraw);}
    out.Value(v.growth.has_value());
    if(v.growth){
        const auto& e=v.growth->vehicles;
        Put(out,e.airplanes,e.helicopters,e.ships,e.native004D1864,e.helicopterTimer,e.shipX,e.shipY,e.ferries,e.trains);
        Redraw(out,v.growth->redraw);
    }
    out.Value(v.phase22.has_value());
    if(v.phase22){
        const auto& s=v.phase22->scenario;const auto& g=s.goals;const auto& t=v.phase22->terminal;
        Put(out,s.countdown,g.minimumPopulation,g.minimumAccountAmounts,g.minimumBalance,g.minimumLandValue,
            g.minimumSupportB,g.minimumSupportA,g.maximumStatistics,g.buildingIds,g.minimumBuildingCounts,
            t.scenarioActive,t.cityActive,t.requestedAppState,t.pendingAppChange,t.modal);
    }
    out.Value(v.phase23.has_value());
    if(v.phase23){Put(out,v.phase23->shadowMode);Rectangle(out,v.phase23->dirty);}
    out.Value(v.phase24.has_value());
    if(v.phase24)Put(out,v.phase24->x,v.phase24->y);
}
} // namespace
CanonicalBytes EncodeGameplayState(const GameplayStateView& view)
{
    CanonicalEncoder out;
    out.Value(std::string("sc2k-gameplay-v1"));
    Put(out,view.calendar.steps,static_cast<std::uint32_t>(view.calendar.year),
        static_cast<std::uint32_t>(view.calendar.month),static_cast<std::uint32_t>(view.calendar.phase),
        static_cast<std::uint32_t>(view.calendar.season),view.random.game,view.random.crt,view.random.feedback);
    City(out,view.city);State(out,view.state);out.Value(view.names);
    out.Value(std::uint32_t{128*128});
    for(int x=0;x<128;++x)for(int y=0;y<128;++y)out.Value(*view.scratch.Read(sim::ScratchView::Full128,x,y));
    Runtimes(out,view);
    return out.Bytes();
}
std::optional<CanonicalBytes> EncodeSessionGameplay(const sim::SimulationSession& session,std::string& error)
{
    if(!session.Ready()){error="cannot encode an unloaded simulation session";return std::nullopt;}
    GameplayStateView view{session.City(),session.State(),session.Scratch(),session.NeighbourNames(),
        session.Calendar(),session.RandomStreams(),session.Phase0State(),session.GrowthState(),
        session.Phase22State(),session.Phase23State(),session.Phase24State()};
    auto bytes=EncodeGameplayState(view);error.clear();return bytes;
}
std::optional<std::string> CompiledTableManifestSha256()
{
#ifdef SC2K_TABLE_MANIFEST_SHA256
    return SC2K_TABLE_MANIFEST_SHA256;
#else
    return std::nullopt;
#endif
}
} // namespace sc2k::tools
