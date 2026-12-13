#pragma once

#if defined(WIN32) && defined(SIMCITY2K_WIN32_MFC)

#include <algorithm>
#include "SimcityApp.h"

// Fit the supplied large tile to a dialog button, preserving its opacity mask.
inline void DrawChoiceTile(CDC& dc,CRect rect,int tile)
{
    const auto* s=theApp.large.Find(static_cast<unsigned short>(1000+tile));
    if (!s || !s->width || !s->height || rect.IsRectEmpty()) return;
    int w=(std::min)(rect.Width(),s->width),h=(std::min)(rect.Height(),s->height);
    w=(std::min)(w,h*s->width/s->height);
    h=w*s->height/s->width;
    auto origin=rect.CenterPoint()-CSize(w/2,h/2);
    for (int y=0;y<h;++y) for (int x=0;x<w;++x) {
        int sx=x*s->width/w,sy=y*s->height/h;
        if (!s->Opaque(sx,sy)) continue;
        const auto& rgb=theApp.palette.colors[s->Pixel(sx,sy)];
        dc.SetPixelV(origin.x+x,origin.y+y,RGB(rgb.r,rgb.g,rgb.b));
    }
}

#endif // WIN32 && SIMCITY2K_WIN32_MFC
