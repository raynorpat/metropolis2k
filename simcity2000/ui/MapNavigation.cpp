#include "ui/MapNavigation.h"
#include <algorithm>
#include <climits>
#include <cstdint>

namespace sc2k::ui {
namespace {
int Clamp(std::int64_t n) { return static_cast<int>(std::clamp(n, std::int64_t(INT_MIN), std::int64_t(INT_MAX))); }
int Scale(render::Zoom zoom) { return zoom == render::Zoom::Large ? 4 : zoom == render::Zoom::Medium ? 2 : 1; }
}
void MapNavigation::Resize(int width, int height)
{
    // Preserve the last usable dimensions for restoration after minimize.
    hasClient_ = width > 0 && height > 0;
    if (!hasClient_) return;
    const bool first = width_ == 0;
    if (!first) Pan((width - width_) / 2, (height - height_) / 2);
    width_ = width;
    height_ = height;
    if (first) Reset();
}
std::optional<render::MapTile> MapNavigation::Pick(const sim::CityModel& city, int x, int y) const
{
    if (!hasClient_ || x < 0 || x >= width_ || y < 0 || y >= height_) return std::nullopt;
    return render::MapRenderer::Pick(city, viewport_, x, y);
}
void MapNavigation::SetTurns(const sim::CityModel& city, int turns)
{
    turns &= 3;
    if (turns == viewport_.turns) return;
    // Keep the same world pivot across successive turns. Repicking on each
    // turn could select a different foreground tile on steep terrain.
    if (!pivotChecked_ && width_ != 0) {
        pivot_ = render::MapRenderer::Pick(city, viewport_, width_ / 2, height_ / 2);
        pivotChecked_ = true; // A miss also stays fixed until navigation changes.
    }
    const auto previous = viewport_;
    viewport_.turns = turns;
    if (!pivot_) return;
    const auto [x,y] = *pivot_;
    // Elevation is identical in both projections and cancels in the delta.
    const auto from = render::MapRenderer::Project(x,y,0,0,previous);
    const auto to = render::MapRenderer::Project(x,y,0,0,viewport_);
    viewport_.originX = Clamp(viewport_.originX + from.x - to.x);
    viewport_.originY = Clamp(viewport_.originY + from.y - to.y);
}
void MapNavigation::Reset()
{
    pivotChecked_ = false;
    const int scale = Scale(viewport_.zoom);
    viewport_.originX = width_ / 2 - 4 * scale;
    viewport_.originY = height_ / 2 - 244 * scale;
}
void MapNavigation::Pan(int dx, int dy)
{
    if (dx || dy) pivotChecked_ = false;
    viewport_.originX = Clamp(std::int64_t(viewport_.originX) + dx);
    viewport_.originY = Clamp(std::int64_t(viewport_.originY) + dy);
}
void MapNavigation::Zoom(int direction, int anchorX, int anchorY)
{
    const int oldLevel = static_cast<int>(viewport_.zoom);
    const int level = std::clamp(oldLevel + (direction > 0 ? 1 : direction < 0 ? -1 : 0), 0, 2);
    if (level == oldLevel) return;
    pivotChecked_ = false;
    const int oldScale = Scale(viewport_.zoom);
    viewport_.zoom = static_cast<render::Zoom>(level);
    const int scale = Scale(viewport_.zoom);
    viewport_.originX = Clamp(anchorX + (std::int64_t(viewport_.originX) - anchorX) * scale / oldScale);
    viewport_.originY = Clamp(anchorY + (std::int64_t(viewport_.originY) - anchorY) * scale / oldScale);
}
} // namespace sc2k::ui
