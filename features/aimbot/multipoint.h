#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace multipoint
{
    struct point { float x, y, z; };
    using point_set = std::array<point, 7>;

    // Studio hitboxes are bone-local AABBs. Generate interior points there, then
    // transform each one with that bone's matrix (the same convention as vector_transform).
    inline unsigned build(const float mins[3], const float maxs[3], const float matrix[3][4],
                          bool enabled, float scale_percent, point_set& out)
    {
        for (int axis=0;axis<3;++axis)
        {
            if (!std::isfinite(mins[axis]) || !std::isfinite(maxs[axis]) || mins[axis]>maxs[axis]) return 0;
            for (int column=0;column<4;++column)
                if (!std::isfinite(matrix[axis][column])) return 0;
        }
        if (!std::isfinite(scale_percent)) return 0;
        const float scale=enabled?std::clamp(scale_percent,0.f,95.f)*.01f:0.f;
        float center[3],extent[3];
        for (int axis=0;axis<3;++axis)
        {
            center[axis]=mins[axis]*.5f+maxs[axis]*.5f;
            extent[axis]=(maxs[axis]-mins[axis])*.5f*scale;
        }
        unsigned count=0;
        const auto append=[&](const float local[3]) {
            point p{};
            p.x=matrix[0][0]*local[0]+matrix[0][1]*local[1]+matrix[0][2]*local[2]+matrix[0][3];
            p.y=matrix[1][0]*local[0]+matrix[1][1]*local[1]+matrix[1][2]*local[2]+matrix[1][3];
            p.z=matrix[2][0]*local[0]+matrix[2][1]*local[1]+matrix[2][2]*local[2]+matrix[2][3];
            if (!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z)) return;
            for (unsigned i=0;i<count;++i)
                if (std::fabs(out[i].x-p.x)<.0001f && std::fabs(out[i].y-p.y)<.0001f && std::fabs(out[i].z-p.z)<.0001f) return;
            out[count++]=p;
        };
        append(center);
        for (int axis=0;axis<3 && scale>0.f;++axis)
            for (float sign : {-1.f,1.f})
            {
                float local[3]={center[0],center[1],center[2]};
                local[axis]+=sign*extent[axis];
                append(local);
            }
        return count;
    }
}
