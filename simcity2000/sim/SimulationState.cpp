#include "sim/SimulationState.h"
#include "sim/SimulationClock.h"

#include <limits>
#include <utility>

namespace sc2k::sim {
bool SimulationState::InitializeGraphMaxima(const std::optional<GraphSeriesValues>& minima, std::string& error)
{
    if (!minima) {
        error = "Original graph minima are unavailable";
        return false;
    }
    auto maxima = *minima;
    for (std::size_t series = 0; series < graphHistory.size(); ++series) {
        for (auto sample : graphHistory[series]) {
            if (maxima[series] < sample)
                maxima[series] = sample;
        }
    }
    for (std::size_t series = 1; series < 4; ++series)
        maxima[series] = maxima[0];
    graphMaxima = maxima;
    error.clear();
    return true;
}

void SimulationState::RecountBuildingTiles(const CityModel& city)
{
    buildingTileCounts.fill(0);
    for (std::size_t tile = 0; tile < city.xbld.size(); ++tile) {
        if ((city.xzon[tile] & 0x0f) != 7)
            ++buildingTileCounts[city.xbld[tile]];
    }
    // At most16384 tiles contribute, so each native signed16 count fits.
}
namespace {
std::uint32_t BigEndianWord(const std::uint8_t* bytes)
{
    std::uint32_t value = 0;
    for (std::size_t byte = 0; byte < 4; ++byte)
        value = (value << 8) | bytes[byte];
    return value;
}

std::uint32_t Word(const CityModel& city, std::size_t index)
{
    return BigEndianWord(city.misc.data() + index * 4);
}

std::int32_t SignedWord(std::uint32_t value)
{
    // Explicit two's-complement decoding avoids implementation-defined unsigned
    // to signed conversion for values outside the positive signed range.
    if (value <= static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max()))
        return static_cast<std::int32_t>(value);
    return -1 - static_cast<std::int32_t>(std::numeric_limits<std::uint32_t>::max() - value);
}

std::int16_t SignedShort(std::uint32_t value)
{
    const auto low = static_cast<std::uint16_t>(value);
    if (low <= static_cast<std::uint16_t>(std::numeric_limits<std::int16_t>::max()))
        return static_cast<std::int16_t>(low);
    return static_cast<std::int16_t>(-1 - static_cast<std::int32_t>(0xffffu - low));
}
} // namespace

bool SimulationState::InitializeAvailability(const std::optional<AvailabilityMasks>& base, std::string& error)
{
    if (!base) {
        error = "Original availability masks are unavailable";
        return false;
    }
    auto candidate = availability;
    for (std::size_t index = 0; index < candidate.masks.size(); ++index)
        if (index != 5) candidate.masks[index] = (*base)[index];
    candidate.additionalMask = 7;
    candidate.unlockedGroupCount = 0;
    for (std::size_t index = 0; index < candidate.years.size(); ++index) {
        if (candidate.years[index] != 0) continue;
        switch (index) {
        case 0: candidate.additionalMask |= 0x8; break;
        case 1:
            if ((settings.policies & 0x20000) == 0) candidate.additionalMask |= 0x10;
            break;
        case 2: candidate.additionalMask |= 0x40; break;
        case 3: candidate.additionalMask |= 0x20; break;
        case 4: candidate.additionalMask |= 0x80; break;
        case 5: candidate.additionalMask |= 0x100; break;
        case 6: candidate.masks[8] |= 0x2; break;
        case 7: candidate.masks[6] |= 0xa; break;
        case 8: candidate.masks[6] |= 0x10; break;
        case 9: candidate.masks[7] |= 0x1a; break;
        case 10: candidate.masks[4] |= 0x8; break;
        case 11: candidate.masks[4] |= 0x10; break;
        case 12: case 13: case 14: case 15: ++candidate.unlockedGroupCount; break;
        }
    }
    if (candidate.specialAreaState >= 2 && candidate.specialAreaState <= 4)
        candidate.masks[2] |= 0x4;
    candidate.initialized = true;
    availability = candidate;
    error.clear();
    return true;
}

bool SimulationState::Load(const CityModel& city, std::string& error)
{
    SimulationState candidate;
    SimulationClock validatedClock;
    if (!validatedClock.Load(city, error))
        return false;
    const auto count = Word(city, 6);
    if (count > candidate.bondInterestRates.size()) {
        error = "MISC: bond count must be 0..50";
        return false;
    }
    candidate.treasury = SignedWord(Word(city, 5));
    candidate.controls.mode = static_cast<std::uint16_t>(Word(city, 1));
    candidate.controls.rotation = static_cast<std::uint16_t>(Word(city, 2));
    candidate.controls.rememberedSpeed = static_cast<std::uint16_t>(Word(city, 1019));
    candidate.controls.difficulty = static_cast<std::uint16_t>(Word(city, 7));
    candidate.controls.milestoneIndex = static_cast<std::uint16_t>(Word(city, 8));
    candidate.support.native004B30D0 = Word(city, 9);
    candidate.support.native004B3928 = Word(city, 14);
    candidate.support.native004B3C18 = Word(city, 15);
    candidate.events.pending = static_cast<std::uint16_t>(Word(city, 28));
    for (std::size_t index = 0; index < candidate.census.demandAdjacent.size(); ++index)
        candidate.census.demandAdjacent[index] = static_cast<std::uint16_t>(Word(city, 457 + index));
    candidate.settlementLatch = Word(city, 911);
    candidate.support.native004B20C0 = Word(city, 913);
    candidate.support.native004B3FF8 = Word(city, 914);
    candidate.support.native004B31F8 = Word(city, 1001);
    for (std::size_t index = 0; index < candidate.census.sectorCounts.size(); ++index)
        candidate.census.sectorCounts[index] = static_cast<std::uint16_t>(Word(city, 1002 + index));
    candidate.support.native004B301C = static_cast<std::uint16_t>(Word(city, 1018));
    const auto packedView = static_cast<std::uint16_t>(Word(city, 1028));
    candidate.viewport.x = packedView == 0xffff ? 64 : packedView & 0x7f;
    const int highByte = packedView >> 8;
    candidate.viewport.y = static_cast<std::int16_t>(packedView == 0xffff ? 128 :
                                                   highByte < 128 ? highByte : highByte - 256);
    candidate.viewport.zoom = static_cast<std::uint16_t>(Word(city, 1029));
    candidate.viewport.centreX = SignedShort(Word(city, 1030));
    candidate.viewport.centreY = SignedShort(Word(city, 1031));
    candidate.feedback.native004B20C4 = Word(city, 1032);
    candidate.feedback.native004B39DC = static_cast<std::uint16_t>(Word(city, 1033));
    candidate.feedback.sectorMask = static_cast<std::uint16_t>(Word(city, 1034));
    candidate.feedback.industryPeakModifier = SignedShort(Word(city, 1036));
    candidate.feedback.pollutionIndustryModifier = SignedShort(Word(city, 1037));
    candidate.feedback.native004B3030 = static_cast<std::uint16_t>(Word(city, 1038));
    candidate.events.native004B341C = static_cast<std::uint16_t>(Word(city, 1040));
    candidate.events.last = static_cast<std::uint16_t>(Word(city, 1041));
    candidate.events.active = Word(city, 1042);
    candidate.feedback.waterCapacityPredicate = static_cast<std::uint16_t>(Word(city, 1043));
    candidate.statistics.landValue = Word(city, 10);
    candidate.statistics.crime = Word(city, 11);
    candidate.statistics.traffic = Word(city, 12);
    candidate.statistics.pollution = Word(city, 13);
    for (std::size_t index = 0; index < candidate.availability.years.size(); ++index)
        candidate.availability.years[index] = SignedShort(Word(city, 462 + index));
    candidate.availability.masks[5] = static_cast<std::uint32_t>(static_cast<std::int32_t>(SignedShort(Word(city, 30))));
    candidate.availability.specialAreaState = static_cast<std::uint8_t>(Word(city, 915));
    candidate.policeStrengthModifier = SignedShort(Word(city, 1039));
    candidate.waterLevel = SignedShort(Word(city, 912));
    candidate.weather.supportA = static_cast<std::uint8_t>(Word(city, 24));
    candidate.weather.supportB = static_cast<std::uint8_t>(Word(city, 25));
    candidate.weather.supportC = static_cast<std::uint8_t>(Word(city, 26));
    candidate.weather.condition = static_cast<std::uint8_t>(Word(city, 27));
    candidate.settings.policies = Word(city, 1000);
    candidate.settings.automaticBudget = Word(city, 1020);
    candidate.settings.autoGoto = Word(city, 1021);
    candidate.settings.sound = Word(city, 1022);
    candidate.settings.music = Word(city, 1023);
    candidate.settings.eventSuppression = Word(city, 1024);
    candidate.settings.newspaperSubscription = Word(city, 1025);
    candidate.settings.newspaperExtra = Word(city, 1026);
    candidate.settings.newspaperSelection = static_cast<std::uint16_t>(Word(city, 1027));
    for (std::size_t record = 0; record < candidate.messages.articles.size(); ++record)
        for (std::size_t field = 0; field < candidate.messages.articles[record].size(); ++field)
            candidate.messages.articles[record][field] = static_cast<std::uint8_t>(Word(city, 916 + record * 5 + field));
    for (std::size_t record = 0; record < candidate.messages.notices.size(); ++record) {
        auto& notice = candidate.messages.notices[record];
        for (std::size_t field = 0; field < notice.words.size(); ++field)
            notice.words[field] = static_cast<std::uint16_t>(Word(city, 946 + record * 6 + field));
        for (std::size_t field = 0; field < notice.bytes.size(); ++field)
            notice.bytes[field] = static_cast<std::uint8_t>(Word(city, 948 + record * 6 + field));
    }
    candidate.regionalDemand.quantityA = Word(city, 20);
    candidate.regionalDemand.quantityB = Word(city, 21);
    candidate.regionalDemand.controlA = static_cast<std::uint16_t>(Word(city, 22));
    candidate.regionalDemand.controlB = static_cast<std::uint16_t>(Word(city, 23));
    candidate.regionalDemand.previousSectorTotal = Word(city, 29);
    for (std::size_t record = 0; record < candidate.regionalDemand.neighbours.size(); ++record) {
        auto& neighbour = candidate.regionalDemand.neighbours[record];
        neighbour.kind = static_cast<std::uint16_t>(Word(city, 438 + record * 4));
        neighbour.quantityA = Word(city, 439 + record * 4);
        neighbour.quantityB = Word(city, 440 + record * 4);
        neighbour.quantityC = Word(city, 441 + record * 4);
    }
    candidate.census.population = Word(city, 1035);
    candidate.census.populationAccumulator = Word(city, 16);
    candidate.demographics.selectedPopulationPercent = Word(city, 17);
    candidate.demographics.selectedSupportAverageB = Word(city, 18);
    candidate.demographics.selectedSupportAverageA = Word(city, 19);
    for (std::size_t index = 0; index < candidate.demographics.cohorts.size(); ++index) {
        auto& cohort = candidate.demographics.cohorts[index];
        cohort.population = Word(city, 31 + index * 3);
        cohort.supportTotalA = Word(city, 32 + index * 3);
        cohort.supportTotalB = Word(city, 33 + index * 3);
    }
    for (std::size_t i = 0; i < candidate.buildingTileCounts.size(); ++i)
        candidate.buildingTileCounts[i] = SignedShort(Word(city, 124 + i));
    for (std::size_t i = 0; i < candidate.census.scanTotals.size(); ++i)
        candidate.census.scanTotals[i] = Word(city, 380 + i);
    for (std::size_t i = 0; i < candidate.census.demand.size(); ++i)
        candidate.census.demand[i] = SignedShort(Word(city, 454 + i));
    for (std::size_t i = 0; i < candidate.industries.size(); ++i) {
        auto& industry = candidate.industries[i];
        industry.smoothedDemand = SignedShort(Word(city, 91 + i * 3));
        industry.taxRatePercent = SignedShort(Word(city, 92 + i * 3));
        industry.quantity = Word(city, 93 + i * 3);
    }
    // 00425A40 explicitly zeroes absent XGRP; the candidate retains those zeros.
    if (city.xgrp) {
        std::size_t offset = 0;
        for (auto& series : candidate.graphHistory) {
            for (auto& sample : series) {
                sample = SignedWord(BigEndianWord(city.xgrp->data() + offset));
                offset += 4;
            }
        }
    }
    candidate.bondCount = count;
    for (std::size_t i = 0; i < candidate.bondInterestRates.size(); ++i) {
        candidate.bondInterestRates[i] = SignedShort(Word(city, 388 + i));
        if (i < count)
            candidate.bondInterestRateSum += candidate.bondInterestRates[i];
    }
    // 0042812B: 16 interleaved records, 27 source words per record. There is no
    // native struct reinterpretation or settlement/funding evaluation here.
    for (std::size_t i = 0; i < candidate.accounts.size(); ++i) {
        const auto start = 479 + i * 27;
        auto& account = candidate.accounts[i];
        account.amount = SignedWord(Word(city, start));
        account.rate = SignedWord(Word(city, start + 1));
        account.accrual = SignedWord(Word(city, start + 2));
        for (std::size_t month = 0; month < account.amountHistory.size(); ++month) {
            account.amountHistory[month] = SignedWord(Word(city, start + 3 + month * 2));
            account.rateHistory[month] = SignedWord(Word(city, start + 4 + month * 2));
        }
    }
    const auto minima = OriginalGraphMinima();
    if (minima && !candidate.InitializeGraphMaxima(minima, error))
        return false;
    // 00427B8C preserves the tail beyond its terminator; absent00427BFC clears
    // every byte. Copy from the immutable file record to avoid overlapping memcpy.
    if (city.xlab) {
        for (std::size_t record = 0; record < candidate.labels.size(); ++record) {
            const auto start = record * 25;
            auto& label = candidate.labels[record];
            for (std::size_t byte = 0; byte < label.size(); ++byte)
                label[byte] = (*city.xlab)[start + byte];
            const auto length = label[0] > 23 ? 23 : label[0];
            for (int byte = 0; byte < length; ++byte)
                label[byte] = (*city.xlab)[start + byte + 1];
            label[length] = 0;
        }
    }
    const auto baseMasks = OriginalAvailabilityMasks();
    if (baseMasks && !candidate.InitializeAvailability(baseMasks, error))
        return false;
    *this = std::move(candidate);
    error.clear();
    return true;
}
} // namespace sc2k::sim
