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
    render::Viewport viewport_{render::Zoom::Medium};
    int width_ = 0, height_ = 0;
    bool initialized_ = false;
};

} // namespace sc2k::ui
