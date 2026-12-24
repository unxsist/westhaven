// How a controller feels: what the sticks mean, and which presses are a tap and which must be held. Without the engine, so that
// Tests/Handig.cpp can look at it.
#pragma once
#include <algorithm>
#include <cmath>

namespace island::hand
{
struct Two { double x=0.,y=0.; double Long() const { return std::hypot(x,y); } };

// A round dead zone: a thumb that rests does nothing, the direction stays what it is, and the rim is reached a little before the rim.
inline Two Round(double x,double y,double dead,double full,double power)
{
    const double r=std::hypot(x,y); if(!(r>dead)) return {};
    const double much=std::pow(std::clamp((r-dead)/(full-dead),0.,1.),power); return {x/r*much,y/r*much};
}
constexpr double LeftDead=.13,LeftFull=.93,RightDead=.10,RightFull=.95;
inline Two Move(double x,double y) { return Round(x,y,LeftDead,LeftFull,1.15); }
// Steering looks at one direction only: a thumb that pushes a little up as well still steers straight.
inline double Steer(double x) { const double a=std::abs(x); return a<=LeftDead?0.:std::copysign(std::pow(std::clamp((a-LeftDead)/(LeftFull-LeftDead),0.,1.),1.45),x); }
inline double Pull(double t) { return std::clamp((t-.06)/.90,0.,1.); }      // a trigger

// Looking round: fine in the middle, quick at the rim, and never a jolt: it begins and ends within a few pictures.
struct Look
{
    double yaw=0.,pitch=0.,rim=0.;
    static constexpr double Fast=2.45,Most=3.3,Steep=1.55,Soft=.045;       // radians a second, and seconds
    // pace: 0 calm, 1 ordinary, 2 quick. Returned: how far the view turns in this picture; y above zero is up.
    Two Step(double x,double y,int pace,double dt)
    {
        const Two s=Round(x,y,RightDead,RightFull,1.9); const double k=pace<=0?.62:pace==1?1.:1.5;
        rim=std::hypot(x,y)>.93 && std::abs(s.x)>.8?std::min(1.,rim+dt/.55):std::max(0.,rim-dt/.12);
        const double ease=rim*rim*(3.-2.*rim),f=dt>0.?1.-std::exp(-dt/Soft):0.;
        yaw+=(s.x*(Fast+(Most-Fast)*ease)*k-yaw)*f; pitch+=(s.y*Steep*k-pitch)*f;
        if(!s.x && !s.y && std::hypot(yaw,pitch)<.002) yaw=pitch=0.;
        return {yaw*dt,pitch*dt};
    }
    void Rest() { yaw=pitch=rim=0.; }
};

// Pressing the left stick: he runs, until he lets the stick go. Pressing again walks on.
struct Run
{
    bool on=false; double still=0.;
    bool Step(bool press,double push,double dt) { if(press) { on=!on; still=0.; } still=push<.25?still+dt:0.; if(still>.22) on=false; return on; }
};

// What takes him away or puts something back has to be held. True once, when it has been long enough; part says how far it is.
struct Held
{
    double part=0.; bool gone=false;
    bool Step(bool down,double seconds,double dt)
    {
        if(!down) { part=0.; gone=false; return false; }
        if(gone) return false;
        part=std::min(1.,part+dt/seconds); if(part<1.) return false;
        part=0.; return gone=true;
    }
};
}
