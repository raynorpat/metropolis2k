#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
namespace sc2k::sim {
struct CityModel;
class SimulationState;
struct TerrainReconstructionTables
{
    std::array<std::int16_t,8> dx{},dy{}; // Original004CF8F8/004CF910.
    std::array<std::uint8_t,8> bits{}; // 004CF950.
    std::array<std::uint8_t,256> shapes{}; // 004CF7E8, consumed as signed bytes.
};
struct TerrainReconstructionEnvironment
{
    std::uint16_t appMode=0; // Raw004B302C word.
    std::int16_t waterLevel=0; // Signed004B3418 word.
    std::uint32_t activeViewToken=0; // Opaque identity captured for the child call, never dereferenced here.
};
class TerrainReconstructionContinuation
{
public:
    TerrainReconstructionContinuation(const TerrainReconstructionContinuation&)=delete;
    TerrainReconstructionContinuation& operator=(const TerrainReconstructionContinuation&)=delete;
    TerrainReconstructionContinuation(TerrainReconstructionContinuation&& other) noexcept
        :x_(other.x_),y_(other.y_),original_(other.original_),view_(other.view_),pending_(std::exchange(other.pending_,false)){}
    TerrainReconstructionContinuation& operator=(TerrainReconstructionContinuation&& other) noexcept
    {
        if(this!=&other){x_=other.x_;y_=other.y_;original_=other.original_;view_=other.view_;pending_=std::exchange(other.pending_,false);}
        return *this;
    }
    bool Pending() const{return pending_;}
    std::int16_t X() const{return x_;}
    std::int16_t Y() const{return y_;}
    std::uint8_t OriginalBuilding() const{return original_;}
    std::uint32_t ViewToken() const{return view_;}
private:
    friend struct TerrainReconstructionAccess;
    TerrainReconstructionContinuation(std::int16_t x,std::int16_t y,std::uint8_t original,std::uint32_t view)
        :x_(x),y_(y),original_(original),view_(view),pending_(true){}
    std::int16_t x_,y_;
    std::uint8_t original_;
    std::uint32_t view_;
    bool pending_;
};
enum class TerrainReconstructionStatus{Complete,NeedsRemoval,Failed};
struct TerrainReconstructionResult
{
    TerrainReconstructionStatus status=TerrainReconstructionStatus::Failed;
    std::optional<TerrainReconstructionContinuation> removal;
};
// Numeric0043A199 with an explicit call/return boundary at recursive0044A2B1.
// NeedsRemoval changes no model state. Its owner must run real nested removal
// at the captured view/x/y, with animation=1, before continuing. The original
// cached XBLD survives that child. The token borrows no owner or table storage.
// The outer operation owns rollback across the child; these entry points only
// guarantee atomic publication of their own tail relative to current owners.
TerrainReconstructionResult BeginTerrainReconstruction(CityModel& city,SimulationState& state,
    std::int16_t x,std::int16_t y,const TerrainReconstructionEnvironment& environment,
    const TerrainReconstructionTables& tables,std::string& error);
// Consume once after the actual child returns. Uses current city/state and fresh
// appMode/waterLevel/rules. Failure preserves post-child owners and pending token
// for retry. Moving into another token invalidates the source. No RNG or drawing occurs in
// the local tail. Do not publish the parent's working owners before it completes.
bool ContinueTerrainReconstruction(CityModel& city,SimulationState& state,
    TerrainReconstructionContinuation& continuation,const TerrainReconstructionEnvironment& environment,
    const TerrainReconstructionTables& tables,std::string& error);
}
