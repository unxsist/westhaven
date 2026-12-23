#pragma once

// Small sums that more than one part of the simulation uses. Qualified on purpose (inner::Ease): the same short
// names live in the unnamed namespaces of other files, and the engine builds several files as one.
#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace island::inner
{
constexpr double Tau=6.283185307179586;
inline double Ease(double p) { p=std::clamp(p,0.,1.); return p*p*(3.-2.*p); }
inline double Hash(int x,int y)
{
    uint32_t h=uint32_t(x)*1619U+uint32_t(y)*31337U+1500450271U;
    h=(h^(h>>13))*1274126177U;
    return double(h^(h>>16))/4294967295.;
}
// How far along a ramp, and the ramp under a place.
inline double Along(const Ramp& r,double x,double y) { return ((r.north?y:x)-r.start)*r.dir; }
inline const Ramp* OnRamp(double x,double y)
{
    for(const Ramp& r:Ramps) {
        const double a=Along(r,x,y);
        if(a>=0. && a<=r.run && std::abs((r.north?x:y)-r.y)<=r.half) return &r;
    }
    return nullptr;
}
}
