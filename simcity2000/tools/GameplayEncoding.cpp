#include "tools/GameplayEncoding.h"

namespace sc2k::tools {
namespace {
template<class Codec,class... T> void Put(Codec& out, T&... values) { (out.Value(values), ...); }
template<class Codec,class Owner> void City(Codec& out, Owner& c)
{
    Put(out,c.altm,c.xter,c.xbld,c.xzon,c.xbit,c.xund,c.xtxt,c.xmic,c.xthg,
        c.xtrf,c.xplt,c.xval,c.xcrm,c.xplc,c.xfir,c.xpop,c.xrog);
}
template<class Codec,class Owner> void State(Codec& out, Owner& s)
{
    auto& o=s.settings;
    Put(out,o.policies,o.automaticBudget,o.autoGoto,o.sound,o.music,o.eventSuppression,
        o.newspaperSubscription,o.newspaperExtra,o.newspaperSelection);
    Put(out,s.controls.mode,s.controls.rotation,s.controls.difficulty,s.controls.milestoneIndex,
        s.viewport.centreX,s.viewport.centreY);
    Put(out,s.events.pending,s.events.last,s.events.active,s.events.native004B341C);
    auto& f=s.feedback;
    Put(out,f.native004B20C4,f.native004B39DC,f.sectorMask,f.industryPeakModifier,
        f.pollutionIndustryModifier,f.native004B3030,f.waterCapacityPredicate);
    auto& u=s.support;
    Put(out,u.native004B30D0,u.native004B3928,u.native004B3C18,u.native004B20C0,
        u.native004B3FF8,u.native004B31F8,u.native004B301C);
    auto& c=s.census;
    Put(out,c.population,c.populationAccumulator,c.scanTotals);
    if(out.Present(c.period))Put(out,c.period->sectorUnits,c.period->decrease,c.period->increase);
    Put(out,c.demand,c.demandAdjacent,c.sectorCounts);
    out.Count(static_cast<std::uint32_t>(s.demographics.cohorts.size()));
    for(auto& cohort:s.demographics.cohorts)Put(out,cohort.population,cohort.supportTotalA,cohort.supportTotalB);
    Put(out,s.demographics.selectedPopulationPercent,s.demographics.selectedSupportAverageB,
        s.demographics.selectedSupportAverageA,s.messages.articles);
    out.Count(static_cast<std::uint32_t>(s.messages.notices.size()));
    for(auto& notice:s.messages.notices)Put(out,notice.words,notice.bytes);
    auto& r=s.regionalDemand;
    Put(out,r.quantityA,r.quantityB,r.controlA,r.controlB,r.previousSectorTotal);
    out.Count(static_cast<std::uint32_t>(r.neighbours.size()));
    for(auto& neighbour:r.neighbours)Put(out,neighbour.kind,neighbour.quantityA,neighbour.quantityB,neighbour.quantityC);
    Put(out,s.native004B2FF0,s.weather.supportA,s.weather.supportB,s.weather.supportC,s.weather.condition);
    if(out.Present(s.utilities)){
        auto& v=*s.utilities;
        Put(out,v.powerCapacity,v.powerMetric,v.waterSupply,v.waterMetric,v.markedTransportTiles,v.activeTiles,
            v.native004B11A0,v.native004B11A4,v.native004B1200,v.native004D0540,v.native004B1FA8);
    }
    Put(out,s.waterLevel,s.statistics.landValue,s.statistics.crime,s.statistics.traffic,s.statistics.pollution);
    auto& a=s.availability;
    Put(out,a.years,a.specialAreaState,a.masks,a.additionalMask,a.unlockedGroupCount,a.initialized,
        s.graphHistory,s.labels,s.graphMaxima,s.buildingTileCounts);
    out.Count(static_cast<std::uint32_t>(s.industries.size()));
    for(auto& industry:s.industries)Put(out,industry.smoothedDemand,industry.taxRatePercent,industry.quantity);
    Put(out,s.treasury,s.settlementLatch,s.bondCount,s.bondInterestRates,s.bondInterestRateSum);
    out.Count(static_cast<std::uint32_t>(s.accounts.size()));
    for(auto& account:s.accounts)Put(out,account.amount,account.rate,account.accrual,account.amountHistory,account.rateHistory);
    out.Value(s.policeStrengthModifier);
}
template<class Codec,class Owner> void Rectangle(Codec& out,Owner& r) { Put(out,r.left,r.top,r.right,r.bottom); }
template<class Codec,class Owner> void Redraw(Codec& out,Owner& r)
{
    Rectangle(out,r.dirty);Rectangle(out,r.traversalClip);Rectangle(out,r.rasterClip);
    Put(out,r.shadowMode,r.redrawWord,r.diagonalBounds);
    // bufferBound is opaque bitmap presence only; numeric code never reads it.
}
template<class Codec,class Owner> void Runtimes(Codec& out,Owner& v)
{
    if(out.Present(v.phase0)){Put(out,v.phase0->annual.native004D1794,v.phase0->annual.locale);Redraw(out,v.phase0->redraw);}
    if(out.Present(v.growth)){
        auto& e=v.growth->vehicles;
        Put(out,e.airplanes,e.helicopters,e.ships,e.native004D1864,e.helicopterTimer,e.shipX,e.shipY,e.ferries,e.trains);
        Redraw(out,v.growth->redraw);
    }
    if(out.Present(v.phase22)){
        auto& s=v.phase22->scenario;auto& g=s.goals;auto& t=v.phase22->terminal;
        Put(out,s.countdown,g.minimumPopulation,g.minimumAccountAmounts,g.minimumBalance,g.minimumLandValue,
            g.minimumSupportB,g.minimumSupportA,g.maximumStatistics,g.buildingIds,g.minimumBuildingCounts,
            t.scenarioActive,t.cityActive,t.requestedAppState,t.pendingAppChange,t.modal);
    }
    if(out.Present(v.phase23)){Put(out,v.phase23->shadowMode);Rectangle(out,v.phase23->dirty);}
    if(out.Present(v.phase24))Put(out,v.phase24->x,v.phase24->y);
}
template<class Codec,class Owner> void Gameplay(Codec& out,Owner& view)
{
    static_assert(std::is_same_v<unsigned,std::uint32_t>,"calendar schema requires uint32 unsigned");
    out.Tag("sc2k-gameplay-v1");
    Put(out,view.calendar.steps,view.calendar.year,view.calendar.month,view.calendar.phase,
        view.calendar.season,view.random.game,view.random.crt,view.random.feedback);
    City(out,view.city);State(out,view.state);out.Value(view.names);
    out.Count(128*128);
    for(int x=0;x<128;++x)for(int y=0;y<128;++y) {
        auto value=*view.scratch.Read(sim::ScratchView::Full128,x,y);out.Value(value);
        if constexpr(std::is_same_v<Codec,CanonicalDecoder>)view.scratch.Write(sim::ScratchView::Full128,x,y,value);
    }
    Runtimes(out,view);
}
} // namespace
CanonicalBytes EncodeGameplayState(const GameplayStateView& view)
{
    CanonicalEncoder out;Gameplay(out,view);return out.Bytes();
}
GameplayStateView DecodedGameplayState::View() const
{
    return {city,state,scratch,names,calendar,random,phase0,growth,phase22,phase23,phase24};
}
std::unique_ptr<DecodedGameplayState> DecodeGameplayState(const CanonicalBytes& bytes,std::string& error)
{
    try {
        auto decoded=std::make_unique<DecodedGameplayState>();
        CanonicalDecoder input(bytes);Gameplay(input,*decoded);
        if(!input.Finished())throw CanonicalDecodeError("trailing canonical gameplay bytes");
        error.clear();return decoded;
    } catch(const CanonicalDecodeError& failure) {error=failure.what();return nullptr;}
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
