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
void MapNavigation::Reset()
{
    const int scale = Scale(viewport_.zoom);
    viewport_.originX = width_ / 2 - 4 * scale;
    viewport_.originY = height_ / 2 - 244 * scale;
}
void MapNavigation::Pan(int dx, int dy)
{
    viewport_.originX = Clamp(std::int64_t(viewport_.originX) + dx);
    viewport_.originY = Clamp(std::int64_t(viewport_.originY) + dy);
}
void MapNavigation::Zoom(int direction, int anchorX, int anchorY)
{
    const int oldLevel = static_cast<int>(viewport_.zoom);
    const int level = std::clamp(oldLevel + (direction > 0 ? 1 : direction < 0 ? -1 : 0), 0, 2);
    if (level == oldLevel) return;
    const int oldScale = Scale(viewport_.zoom);
    viewport_.zoom = static_cast<render::Zoom>(level);
    const int scale = Scale(viewport_.zoom);
    viewport_.originX = Clamp(anchorX + (std::int64_t(viewport_.originX) - anchorX) * scale / oldScale);
    viewport_.originY = Clamp(anchorY + (std::int64_t(viewport_.originY) - anchorY) * scale / oldScale);
}
} // namespace sc2k::ui
