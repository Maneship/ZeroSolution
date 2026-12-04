#pragma once
#include <algorithm>
#include <cmath>

namespace tracer_geometry
{
    struct clip_point { float x,y,w; };
    // Clip in homogeneous coordinates before division, including segments crossing
    // the camera plane. The matrix convention matches utilities::screen_transform.
    inline bool clip(clip_point& a, clip_point& b)
    {
        const float values[]={a.x,a.y,a.w,b.x,b.y,b.w};
        for(float value:values) if(!std::isfinite(value)) return false;
        float enter=0.f,leave=1.f;
        const float start[]={a.w-.01f,a.w+a.x,a.w-a.x,a.w+a.y,a.w-a.y};
        const float end[]={b.w-.01f,b.w+b.x,b.w-b.x,b.w+b.y,b.w-b.y};
        for(int i=0;i<5;++i)
        {
            if(start[i]<0.f && end[i]<0.f) return false;
            if((start[i]<0.f)!=(end[i]<0.f))
            {
                const float t=start[i]/(start[i]-end[i]);
                if(start[i]<0.f) enter=(std::max)(enter,t); else leave=(std::min)(leave,t);
            }
        }
        if(enter>leave) return false;
        const clip_point origin=a,delta{b.x-a.x,b.y-a.y,b.w-a.w};
        a={origin.x+delta.x*enter,origin.y+delta.y*enter,origin.w+delta.w*enter};
        b={origin.x+delta.x*leave,origin.y+delta.y*leave,origin.w+delta.w*leave};
        return a.w>0.f && b.w>0.f;
    }
}
