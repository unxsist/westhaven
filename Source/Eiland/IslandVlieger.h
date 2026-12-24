#pragma once
// Where a kite is in the wind: a place on its line for every moment, so its tail can ask where it was a little while ago. No engine in it
// (Tests/Artiest.cpp). Metres from the hands that hold the line; x and y as in the world, z up. Drawn by IslandBuitenShow.inl.
#include <algorithm>
#include <cmath>
namespace island::vlieger
{
struct Place { double x=0.,y=0.,z=0.; };
inline constexpr double Long=23., Loops=3.0;          // metres of line; seconds for one loop
inline double Soft(double u) { u=u<0.?0.:u>1.?1.:u; return u*u*(3.-2.*u); }
// `wind`: which way it blows (radians), `luck`: 0 to 1, which kite this is, `out`: how much of the line is out (0: in his hands).
inline Place At(double t,double wind,double luck,double out)
{
    const double p=luck*6.283, line=1.1+(Long-1.1+4.*std::fmod(luck*7.3,1.))*Soft(out);
    double aside=.17*std::sin(.61*t+p)+.08*std::sin(1.37*t+2.*p), up=.82+.07*std::sin(.93*t+1.7*p)+.03*std::sin(2.1*t+p);
    // Now and then a loop: over the top and round again.
    const double every=17.+9.*std::fmod(luck*3.7,1.), u=(t/every+luck-std::floor(t/every+luck))*every;
    if(u<Loops) { const double a=6.2831853*Soft(u/Loops), side=std::fmod(std::floor(t/every+luck),2.)<.5?1.:-1.; aside+=side*.13*std::sin(a); up-=.10*(1.-std::cos(a)); }
    const double flat=line*std::cos(up); return {std::cos(wind+aside)*flat,std::sin(wind+aside)*flat,line*std::sin(up)};
}
}
