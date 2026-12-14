#include "sim/SimulationState.h"
#include "sim/CitySnapshot.h"
#include <algorithm>
#include <type_traits>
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
// The reader and snapshot writer share the scalar and interleaved MISC
// layout. The field type determines the native narrowing on input.
template<class State, class Field>
void VisitMisc(State& state, Field transfer)
{
    transfer(5, state.treasury);
    transfer(1, state.controls.mode);
    transfer(2, state.controls.rotation);
    transfer(7, state.controls.difficulty);
    transfer(8, state.controls.milestoneIndex);
    transfer(9, state.support.native004B30D0);
    transfer(14, state.support.native004B3928);
    transfer(15, state.support.native004B3C18);
    transfer(28, state.events.pending);
    for (std::size_t index = 0; index < state.census.demandAdjacent.size(); ++index)
        transfer(457 + index, state.census.demandAdjacent[index]);
    transfer(911, state.settlementLatch);
    transfer(913, state.support.native004B20C0);
    transfer(914, state.support.native004B3FF8);
    transfer(1001, state.support.native004B31F8);
    for (std::size_t index = 0; index < state.census.sectorCounts.size(); ++index)
        transfer(1002 + index, state.census.sectorCounts[index]);
    transfer(1018, state.support.native004B301C);
    transfer(1029, state.viewport.zoom);
    transfer(1030, state.viewport.centreX);
    transfer(1031, state.viewport.centreY);
    transfer(1032, state.feedback.native004B20C4);
    transfer(1033, state.feedback.native004B39DC);
    transfer(1034, state.feedback.sectorMask);
    transfer(1036, state.feedback.industryPeakModifier);
    transfer(1037, state.feedback.pollutionIndustryModifier);
    transfer(1038, state.feedback.native004B3030);
    transfer(1040, state.events.native004B341C);
    transfer(1041, state.events.last);
    transfer(1042, state.events.active);
    transfer(1043, state.feedback.waterCapacityPredicate);
    transfer(10, state.statistics.landValue);
    transfer(11, state.statistics.crime);
    transfer(12, state.statistics.traffic);
    transfer(13, state.statistics.pollution);
    for (std::size_t index = 0; index < state.availability.years.size(); ++index)
        transfer(462 + index, state.availability.years[index]);

    transfer(915, state.availability.specialAreaState);
    transfer(1039, state.policeStrengthModifier);
    transfer(912, state.waterLevel);
    transfer(24, state.weather.supportA);
    transfer(25, state.weather.supportB);
    transfer(26, state.weather.supportC);
    transfer(27, state.weather.condition);
    transfer(1000, state.settings.policies);
    transfer(1020, state.settings.automaticBudget);
    transfer(1021, state.settings.autoGoto);
    transfer(1022, state.settings.sound);
    transfer(1023, state.settings.music);
    transfer(1024, state.settings.eventSuppression);
    transfer(1025, state.settings.newspaperSubscription);
    transfer(1026, state.settings.newspaperExtra);
    transfer(1027, state.settings.newspaperSelection);
    for (std::size_t record = 0; record < state.messages.articles.size(); ++record)
        for (std::size_t field = 0; field < state.messages.articles[record].size(); ++field)
            transfer(916 + record * 5 + field, state.messages.articles[record][field]);
    for (std::size_t record = 0; record < state.messages.notices.size(); ++record) {
        auto& notice = state.messages.notices[record];
        for (std::size_t field = 0; field < notice.words.size(); ++field)
            transfer(946 + record * 6 + field, notice.words[field]);
        for (std::size_t field = 0; field < notice.bytes.size(); ++field)
            transfer(948 + record * 6 + field, notice.bytes[field]);
    }
    transfer(20, state.regionalDemand.quantityA);
    transfer(21, state.regionalDemand.quantityB);
    transfer(22, state.regionalDemand.controlA);
    transfer(23, state.regionalDemand.controlB);
    transfer(29, state.regionalDemand.previousSectorTotal);
    for (std::size_t record = 0; record < state.regionalDemand.neighbours.size(); ++record) {
        auto& neighbour = state.regionalDemand.neighbours[record];
        transfer(438 + record * 4, neighbour.kind);
        transfer(439 + record * 4, neighbour.quantityA);
        transfer(440 + record * 4, neighbour.quantityB);
        transfer(441 + record * 4, neighbour.quantityC);
    }
    transfer(1035, state.census.population);
    transfer(16, state.census.populationAccumulator);
    transfer(17, state.demographics.selectedPopulationPercent);
    transfer(18, state.demographics.selectedSupportAverageB);
    transfer(19, state.demographics.selectedSupportAverageA);
    for (std::size_t index = 0; index < state.demographics.cohorts.size(); ++index) {
        auto& cohort = state.demographics.cohorts[index];
        transfer(31 + index * 3, cohort.population);
        transfer(32 + index * 3, cohort.supportTotalA);
        transfer(33 + index * 3, cohort.supportTotalB);
    }
    for (std::size_t i = 0; i < state.buildingTileCounts.size(); ++i)
        transfer(124 + i, state.buildingTileCounts[i]);
    for (std::size_t i = 0; i < state.census.scanTotals.size(); ++i)
        transfer(380 + i, state.census.scanTotals[i]);
    for (std::size_t i = 0; i < state.census.demand.size(); ++i)
        transfer(454 + i, state.census.demand[i]);
    for (std::size_t i = 0; i < state.industries.size(); ++i) {
        auto& industry = state.industries[i];
        transfer(91 + i * 3, industry.smoothedDemand);
        transfer(92 + i * 3, industry.taxRatePercent);
        transfer(93 + i * 3, industry.quantity);
    }
    // 0042812B: 16 interleaved records, 27 source words per record. There is no
    // native struct reinterpretation or settlement/funding evaluation here.
    for (std::size_t i = 0; i < state.accounts.size(); ++i) {
        const auto start = 479 + i * 27;
        auto& account = state.accounts[i];
        transfer(start, account.amount);
        transfer(start + 1, account.rate);
        transfer(start + 2, account.accrual);
        for (std::size_t month = 0; month < account.amountHistory.size(); ++month) {
            transfer(start + 3 + month * 2, account.amountHistory[month]);
            transfer(start + 4 + month * 2, account.rateHistory[month]);
        }
    }
}

template<class T>
T DecodeField(std::uint32_t value)
{
    if constexpr (std::is_same_v<T, std::int32_t>) return SignedWord(value);
    else if constexpr (std::is_same_v<T, std::int16_t>) return SignedShort(value);
    else return static_cast<T>(value);
}

void PutWord(std::uint8_t* bytes, std::uint32_t value)
{
    for (int i = 3; i >= 0; --i, value >>= 8)
        bytes[i] = static_cast<std::uint8_t>(value);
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
    if (!SimulationClock::PrepareLoad(city, error))
        return false;
    const auto count = Word(city, 6);
    if (count > candidate.bondInterestRates.size()) {
        error = "MISC: bond count must be 0..50";
        return false;
    }
    VisitMisc(candidate, [&](std::size_t index, auto& value) {
        using T = std::remove_reference_t<decltype(value)>;
        value = DecodeField<T>(Word(city, index));
    });
    candidate.controls.rememberedSpeed = static_cast<std::uint16_t>(Word(city, 1019));
    candidate.availability.masks[5] = static_cast<std::uint32_t>(static_cast<std::int32_t>(SignedShort(Word(city, 30))));
    const auto packedView = static_cast<std::uint16_t>(Word(city, 1028));
    candidate.viewport.x = packedView == 0xffff ? 64 : packedView & 0x7f;
    const int highByte = packedView >> 8;
    candidate.viewport.y = static_cast<std::int16_t>(packedView == 0xffff ? 128 :
                                                   highByte < 128 ? highByte : highByte - 256);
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

bool StoreCityFields(CityModel& city, const SimulationState& state,
                     std::uint32_t steps, unsigned speed, std::string& error)
{
    if (state.bondCount > state.bondInterestRates.size()) {
        error = "City has too many outstanding bonds";
        return false;
    }
    // Preserve unused bits in unchanged narrow fields and untouched MISC words.
    const auto field = [&](std::size_t index, auto value) {
        if (DecodeField<decltype(value)>(Word(city, index)) != value)
            PutWord(city.misc.data() + index * 4, static_cast<std::uint32_t>(value));
    };
    VisitMisc(state, field);
    field(4, steps);
    field(6, state.bondCount);
    field(1019, speed);
    field(30, SignedShort(state.availability.masks[5]));
    for (std::size_t i = 0; i < state.bondInterestRates.size(); ++i)
        field(388 + i, state.bondInterestRates[i]);

    const auto& view = state.viewport;
    const auto old = static_cast<std::uint16_t>(Word(city, 1028));
    if (view.y == 128 && view.x == 64) field(1028, std::uint16_t{0xffff});
    else if (view.x <= 127 && view.y >= -128 && view.y <= 127) {
        const auto packed = std::uint16_t((std::uint8_t(view.y) << 8) | view.x);
        if (old == 0xffff || (old & 0xff7f) != packed) field(1028, packed);
    } else {
        error = "City viewport cannot be represented in SC2";
        return false;
    }

    // An existing name can use the older layout without a length prefix.
    bool nameChanged = !city.name.empty();
    if (city.cnam) {
        const auto& raw = *city.cnam;
        const auto first = raw.begin() + (raw[0] == 0x1f);
        const auto last = std::find(first, raw.end(), 0);
        nameChanged = city.name != std::string(first, last);
    }
    if (nameChanged) {
        if (city.name.size() >= kCnamSize || city.name.find('\0') != std::string::npos) {
            error = "City name cannot be represented in CNAM";
            return false;
        }
        auto& name = city.cnam.emplace();
        name[0] = 0x1f;
        std::copy(city.name.begin(), city.name.end(), name.begin()+1);
    }

    auto& history = city.xgrp.emplace();
    std::size_t offset = 0;
    for (const auto& series : state.graphHistory) {
        for (auto sample : series) {
            PutWord(history.data() + offset, static_cast<std::uint32_t>(sample));
            offset += 4;
        }
    }

    // Preserve untouched Pascal records, including embedded NULs and padding.
    if (!city.xlab) city.xlab.emplace();
    for (std::size_t i = 0; i < state.labels.size(); ++i) {
        const auto& label = state.labels[i];
        auto* record = city.xlab->data() + i * label.size();
        const auto oldLength = std::min<unsigned>(record[0], 23);
        if (!label[oldLength] && std::equal(label.begin(), label.begin()+oldLength, record+1))
            continue;
        const auto end = std::find(label.begin(), label.end(), 0);
        if (end - label.begin() > 23) {
            error = "Shorten label " + std::to_string(i) + " to 23 bytes before saving";
            return false;
        }
        std::fill_n(record, label.size(), 0);
        record[0] = static_cast<std::uint8_t>(end - label.begin());
        std::copy(label.begin(), end, record+1);
    }
    return true;
}
} // namespace sc2k::sim
