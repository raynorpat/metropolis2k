#pragma once

#include "sim/SimulationClock.h"

#include <array>
#include <cstdint>
#include <string>

namespace sc2k::sim {

struct CitySettings
{
    // Preserve native option words, including noncanonical nonzero values.
    // These are stored bits; domain consumers define their interpretation.
    std::uint32_t policies = 0;
    std::uint32_t automaticBudget = 0;
    std::uint32_t autoGoto = 0;
    std::uint32_t sound = 0;
    std::uint32_t music = 0;
    std::uint32_t eventSuppression = 0;
    std::uint32_t newspaperSubscription = 0;
    std::uint32_t newspaperExtra = 0;
    std::uint16_t newspaperSelection = 0;
};

struct AccountingRecord
{
    // Native integer inputs/products; physical units depend on the account.
    // Effective funding and settlement conversions are separate contracts.
    std::int32_t amount = 0;
    std::int32_t rate = 0;
    std::int32_t accrual = 0;
    std::array<std::int32_t, 12> amountHistory{};
    std::array<std::int32_t, 12> rateHistory{};
};

// M1-07 grows this typed runtime owner incrementally. Load currently initializes
// fiscal metadata and saved settings; it does not claim complete native post-load utilities,
// census/demand, scratch or availability initialization.
class SimulationState
{
public:
    bool Load(const CityModel& city, std::string& error);

    SimulationClock clock;
    CitySettings settings;
    std::int32_t treasury = 0; // city currency, including negative balances
    std::uint32_t bondCount = 0;
    std::array<std::int16_t, 50> bondInterestRates{};
    std::int32_t bondInterestRateSum = 0; // sum of active rates, not debt currency
    std::array<AccountingRecord, 16> accounts{};
};

} // namespace sc2k::sim
