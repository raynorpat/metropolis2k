#include "sim/OriginalTables.h"

#ifdef SC2K_HAS_ORIGINAL_TABLES
#include "SimulationTables.generated.h"
#endif

namespace sc2k::sim {
std::optional<EntityTransportTables> OriginalEntityTransportTables()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    EntityTransportTables tables;unsigned at=0;
    for(auto* field:{&tables.ferryDx,&tables.ferryDy,&tables.trainDx,&tables.trainDy,&tables.trainStepDx,&tables.trainStepDy})for(auto& v:*field)v=generated::kEntityCreationNeighbours[at++];
    const auto& bytes=generated::kEntityRouteRules;
    const auto word=[&](unsigned i){const unsigned v=bytes[i]|(unsigned(bytes[i+1])<<8);return static_cast<std::int16_t>(v<32768?int(v):int(v)-65536);};
    for(unsigned i=0;i<4;++i){tables.routeOrderA[i]=bytes[i];tables.routeOrderB[i]=bytes[4+i];tables.routeDx[i]=word(8+i*2);tables.routeDy[i]=word(16+i*2);}
    return tables;
#else
    return std::nullopt;
#endif
}
std::optional<SpecialZoneTables> OriginalSpecialZoneTables()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    SpecialZoneTables tables;tables.metadataKinds=generated::kBuildingMetadataKinds;
    for(unsigned i=0;i<4;++i){tables.pierDx[i]=generated::kSpecialPierDirections[i];tables.pierDy[i]=generated::kSpecialPierDirections[i+4];}
    return tables;
#else
    return std::nullopt;
#endif
}
std::optional<GrowthBuildingTables> OriginalGrowthBuildingTables()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    const auto& bytes=generated::kGrowthBuildingRules;GrowthBuildingTables tables;
    const auto word=[&](unsigned i){const unsigned v=bytes[i]|(unsigned(bytes[i+1])<<8);return static_cast<std::int16_t>(v<32768?int(v):int(v)-65536);};
    for(unsigned i=0;i<21;++i){tables.bases[i]=word(i*2);tables.variants[i]=word(40+i*2);}
    return tables;
#else
    return std::nullopt;
#endif
}
std::optional<GrowthTransportTables> OriginalGrowthTransportTables()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    const auto& bytes=generated::kGrowthTransportRules;std::size_t offset=0;
    const auto word=[&](){const auto v=static_cast<std::uint16_t>(bytes[offset]|(unsigned(bytes[offset+1])<<8));offset+=2;return v;};
    GrowthTransportTables tables;
    for(auto* field:{&tables.dx,&tables.dy})for(auto& v:*field){const auto bits=word();v=static_cast<std::int16_t>(bits<32768?int(bits):int(bits)-65536);}
    for(auto& v:tables.zoneMasks)v=word();
    for(auto& v:tables.continuationMasks)v=bytes[offset++];
    return tables;
#else
    return std::nullopt;
#endif
}
std::optional<SettlementFactors> OriginalSettlementFactors()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return generated::kSettlementFactors;
#else
    return std::nullopt;
#endif
}
std::optional<TerrainReconstructionTables> OriginalTerrainReconstructionTables()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    static_assert(generated::kTerrainReconstructionRules.size()==296);
    TerrainReconstructionTables tables;std::size_t offset=0;
    for(auto* field:{&tables.dx,&tables.dy})for(auto& value:*field){
        const auto raw=static_cast<unsigned>(generated::kTerrainReconstructionRules[offset])|
            (static_cast<unsigned>(generated::kTerrainReconstructionRules[offset+1])<<8);offset+=2;
        value=static_cast<std::int16_t>(raw<32768?int(raw):int(raw)-65536);
    }
    for(auto& value:tables.bits)value=generated::kTerrainReconstructionRules[offset++];
    for(auto& value:tables.shapes)value=generated::kTerrainReconstructionRules[offset++];
    return tables;
#else
    return std::nullopt;
#endif
}
std::optional<TileDirtyTables> OriginalTileDirtyTables()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    static_assert(generated::kTileDirtyRules.size()==296);
    TileDirtyTables tables;std::size_t offset=0;
    const auto word=[&](){
        const auto raw=static_cast<std::uint16_t>(generated::kTileDirtyRules[offset]|
            (static_cast<unsigned>(generated::kTileDirtyRules[offset+1])<<8));offset+=2;return raw;
    };
    for(auto* field:{&tables.surface,&tables.underground})for(auto& value:*field){
        const auto raw=word();value=static_cast<std::int16_t>(raw<32768?int(raw):int(raw)-65536);
    }
    for(auto& value:tables.corners)value=word();
    return tables;
#else
    return std::nullopt;
#endif
}
std::optional<EntityDirtyTables> OriginalEntityDirtyTables()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    static_assert(generated::kEntityDirtyRules.size()==85);
    EntityDirtyTables tables;std::size_t offset=0;
    for(auto& value:tables.minimumZoom){
        const auto raw=static_cast<unsigned>(generated::kEntityDirtyRules[offset])|
            (static_cast<unsigned>(generated::kEntityDirtyRules[offset+1])<<8);offset+=2;
        value=static_cast<std::int16_t>(raw<32768?int(raw):int(raw)-65536);
    }
    for(auto* field:{&tables.upper,&tables.lower,&tables.halfWidth})
        for(auto& value:*field)value=generated::kEntityDirtyRules[offset++];
    return tables;
#else
    return std::nullopt;
#endif
}
std::optional<PlantRenewalCosts> OriginalPlantRenewalCosts()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    PlantRenewalCosts costs;
    for(std::size_t i=0;i<costs.size();++i){
        const auto index=generated::kPlantRenewalIndices[i];
        if(index<0||static_cast<std::size_t>(index)>=generated::kPlantPricePrefix.size())return std::nullopt;
        costs[i]=generated::kPlantPricePrefix[index];
    }
    return costs;
#else
    return std::nullopt;
#endif
}
std::optional<EventDivisors> OriginalEventDivisors()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return generated::kEventDivisors;
#else
    return std::nullopt;
#endif
}
std::optional<CityAdviceTables> OriginalCityAdviceTables()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return CityAdviceTables{generated::kCityAdvisoryResources,generated::kSevereWeatherResources};
#else
    return std::nullopt;
#endif
}
std::optional<NeighbourNameResources> OriginalNeighbourNameResources()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    const auto& bytes=generated::kNeighbourNameResources;
    static_assert(generated::kNeighbourNameResources.size()==28843);
    NeighbourNameResources resources;std::size_t offset=0;
    const auto read=[&](unsigned count){
        std::uint32_t value=0;
        for(unsigned i=0;i<count;++i)value|=static_cast<std::uint32_t>(bytes[offset++])<<(i*8);
        return value;
    };
    while(offset<bytes.size()){
        if(bytes.size()-offset<6)return std::nullopt;
        const auto requested=read(4),length=read(2);
        if(length>bytes.size()-offset)return std::nullopt;
        if(!resources.emplace(requested,std::string(reinterpret_cast<const char*>(bytes.data()+offset),length)).second)
            return std::nullopt;
        offset+=length;
    }
    return resources;
#else
    return std::nullopt;
#endif
}
std::optional<EntitySpriteTables> OriginalEntitySpriteTables()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    static_assert(generated::kEntitySpriteRules.size()==319);
    EntitySpriteTables tables;std::size_t offset=0;
    const auto read=[&](unsigned bytes){
        std::uint32_t value=0;
        for(unsigned i=0;i<bytes;++i)value|=static_cast<std::uint32_t>(generated::kEntitySpriteRules[offset++])<<(i*8);
        return value;
    };
    const auto word=[&](){const auto raw=read(2);return static_cast<std::int16_t>(raw<32768?static_cast<int>(raw):static_cast<int>(raw)-65536);};
    for(auto& v:tables.baseSprites)v=word();
    for(auto& v:tables.minimumZoom)v=word();
    for(auto& v:tables.directionFrames)v=static_cast<std::uint8_t>(read(1));
    for(auto& v:tables.directionFlips)v=read(4);
    for(auto& v:tables.defaultFrames)v=static_cast<std::uint8_t>(read(1));
    for(auto& v:tables.defaultFlips)v=read(4);
    for(auto& v:tables.horizontalDivisor)v=static_cast<std::uint8_t>(read(1));
    for(auto& v:tables.verticalDivisor)v=static_cast<std::uint8_t>(read(1));
    for(auto& v:tables.trainRoutes)v=static_cast<std::uint8_t>(read(1));
    for(auto& v:tables.trainAlternatives)v=static_cast<std::uint8_t>(read(1));
    for(auto& v:tables.trainFrames)v=static_cast<std::uint8_t>(read(1));
    for(auto& v:tables.trainFlips)v=static_cast<std::uint8_t>(read(1));
    for(auto& v:tables.trainX)v=static_cast<std::uint8_t>(read(1));
    for(auto& v:tables.trainY)v=word();
    for(auto& row:tables.partOffsets)for(auto& v:row)v=word();
    return tables;
#else
    return std::nullopt;
#endif
}
std::optional<MilestoneThresholds> OriginalMilestoneThresholds()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return generated::kMilestoneThresholds;
#else
    return std::nullopt;
#endif
}
std::optional<NoticeDecayRates> OriginalNoticeDecayRates()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return generated::kNoticeDecayRates;
#else
    return std::nullopt;
#endif
}
std::optional<WeatherTables> OriginalWeatherTables()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return WeatherTables{generated::kWeatherTransitions,generated::kWeatherSupportA,generated::kWeatherSupportB,generated::kWeatherSupportC};
#else
    return std::nullopt;
#endif
}
std::optional<IndustryTables> OriginalIndustryTables()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return IndustryTables{generated::kIndustryTargets,generated::kIndustryCoefficients};
#else
    return std::nullopt;
#endif
}
std::optional<RegionalTables> OriginalRegionalTables()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return RegionalTables{generated::kRegionalFactors,generated::kRegionalCoefficients};
#else
    return std::nullopt;
#endif
}
std::optional<NoticePriorities> OriginalNoticePriorities()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return generated::kNoticePriorities;
#else
    return std::nullopt;
#endif
}
std::optional<DemandTables> OriginalDemandTables()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return DemandTables{generated::kDemandTaxResponse,generated::kDemandIndustryFactors,generated::kDemandCoefficients};
#else
    return std::nullopt;
#endif
}
std::optional<StatisticsTables> OriginalStatisticsTables()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return StatisticsTables{generated::kBuildingPollution,generated::kBuildingDensity,generated::kLandValueStates};
#else
    return std::nullopt;
#endif
}
std::optional<GraphSeriesValues> OriginalGraphMinima()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return generated::kGraphMinima;
#else
    return std::nullopt;
#endif
}
std::optional<AvailabilityMasks> OriginalAvailabilityMasks()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return generated::kAvailabilityMasks;
#else
    return std::nullopt;
#endif
}
std::optional<BuildingSizes> OriginalBuildingSizes()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return generated::kBuildingSizes;
#else
    return std::nullopt;
#endif
}
std::optional<CornerMarkers> OriginalCornerMarkers()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return generated::kCornerMarkers;
#else
    return std::nullopt;
#endif
}
std::optional<ZoneBuildingTables> OriginalZoneBuildingTables()
{
#ifdef SC2K_HAS_ORIGINAL_TABLES
    return ZoneBuildingTables{generated::kZoneBuildingClasses, generated::kZoneBuildingStates, generated::kCensusScanWeights};
#else
    return std::nullopt;
#endif
}
} // namespace sc2k::sim
