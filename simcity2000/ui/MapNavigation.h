#pragma once

#include "render/MapRenderer.h"

namespace sc2k::ui {

// View-owned navigation, independent of MFC input messages. Zoom anchors are
// in client coordinates; resize keeps the map point at the viewport center.
class MapNavigation
{
public:
    const render::Viewport& Viewport() const { return viewport_; }
    void Resize(int width, int height);
    void Reset();
    void Pan(int dx, int dy);
    void Zoom(int direction, int anchorX, int anchorY);
private:
    // Original normal-map brush: PALETTERGB(55,23,0), PAL_MSTR index 130.
    render::Viewport viewport_{render::Zoom::Medium, 0, 0, 130};
    int width_ = 0, height_ = 0;
    bool initialized_ = false;
};

} // namespace sc2k::ui
