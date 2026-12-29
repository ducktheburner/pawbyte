#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
namespace paw {
struct Ledge { double left, right, y; };
struct Bounds { double left, top, right, bottom; };
struct Body {
    double x=0, y=0, vx=42, vy=0;
    bool grounded=false;
};
inline void step(Body &b, Bounds a, double size, const std::vector<Ledge>& ledges, double dt) {
    dt=std::clamp(dt,0.0,0.06);
    const double maxX=std::max(a.left,a.right-size), maxY=std::max(a.top,a.bottom-size);
    b.x += b.vx*dt;
    if (b.x<a.left) { b.x=a.left; b.vx=std::abs(b.vx); }
    if (b.x>maxX) { b.x=maxX; b.vx=-std::abs(b.vx); }
    double oldBottom=b.y+size;
    b.vy=std::min(650.0,b.vy+760*dt);
    b.y+=b.vy*dt;
    b.grounded=false;
    if (b.vy>=0) {
        double floor=a.bottom;
        const double foot=b.x+size*0.5;
        for (const auto &l:ledges)
            if (foot>=l.left && foot<=l.right && l.y>=a.top+size &&
                oldBottom<=l.y+1.0 && b.y+size>=l.y)
                floor=std::min(floor,l.y);
        if (b.y+size>=floor) { b.y=std::max(a.top,floor-size); b.vy=0; b.grounded=true; }
    }
    if (b.y<a.top) { b.y=a.top; b.vy=std::max(0.0,b.vy); }
    if (b.y>maxY) { b.y=maxY; b.vy=0; b.grounded=true; }
}
}
