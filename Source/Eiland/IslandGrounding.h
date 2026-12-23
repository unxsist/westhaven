#pragma once

// How a car stands on the ground: where its four wheels meet the layer it drives on, and the tilt
// that follows. Pose::z stays what it was, the height of that layer under the middle of the car.
// No engine types: the simulation, the renderer and the tests all ask the same question here.
#include "IslandSim.h"
#include <cmath>

namespace island
{
struct WheelStance
{
    double pitch=0., bank=0.;          // as in Pose: nose up, and the right side down
    double lift=0.;                    // from Pose::z to the plane through the wheels, under the middle of the car
    // Front left, front right, rear left, rear right. Right is yaw plus a quarter turn.
    std::array<double,4> ground{};     // how high the ground is there
    std::array<bool,4> held{};         // false for a wheel that hangs over an edge
};

namespace grounding
{
constexpr double Stride=.9;            // no further than this between two looks at the ground
constexpr double Drop=.38, Climb=.55;  // a lower or a higher step is an edge. Game::Move uses the same two
constexpr double Steep=1., Aslant=1.;  // the steepest it leans, lengthwise and sideways: forty-five degrees

// The same layer a little further on. It follows the ground in small paces, so a wheel finds the
// floor, the slope or the stair the car itself is on, never the roof above it or the road below.
inline bool Next(const Game& g,bool mine,double x,double y,double dx,double dy,double& z)
{
    const auto look=[&](double part) {
        Pose at; at.x=x+dx*part; at.y=y+dy*part; at.z=z;
        const double floor=g.Floor(at.x,at.y,z);
        return mine?g.crash.Hump(g,at,floor,true):floor;
    };
    const double far=look(1.),rise=far-z;
    if(std::abs(rise)>Drop) {
        // A steep hill rises evenly. A step, the edge of a deck or the side of a ramp does it all at once.
        const double half=look(.5)-z,jump=std::abs(rise-2.*half);
        if(jump>(rise<0.?Drop:Climb)) return false;
    }
    z=far;
    return true;
}
inline bool Walk(const Game& g,bool mine,double x,double y,double dx,double dy,double& z)
{
    const int paces=std::max(1,int(std::ceil(std::hypot(dx,dy)/Stride)));
    for(int i=0;i<paces;i++)
        if(!Next(g,mine,x+dx*i/paces,y+dy*i/paces,dx/paces,dy/paces,z)) return false;
    return true;
}
// The part of the way from `low` to `high` that comes in one go, between two places close together.
inline double Kerb(const Game& g,const Pose& from,const Pose& to,double low,double high)
{
    const double rise=high-low,z=std::max(from.z,to.z);
    double a=0.,b=1.;
    for(int i=0;i<3;i++) {
        Pose at; at.x=from.x+(to.x-from.x)*(a+b)*.5; at.y=from.y+(to.y-from.y)*(a+b)*.5;
        const double half=g.crash.Hump(g,at,g.Floor(at.x,at.y,z)),first=half-low,second=high-half;
        if(i==0 && std::abs(first-second)<.02) return 0.;
        if(std::abs(first)>std::abs(second)) { b=(a+b)*.5; high=half; }
        else { a=(a+b)*.5; low=half; }
    }
    // An eighth of the way is left. What the rest of the way did there too is slope.
    return high-low-(rise-(high-low))/7.;
}
}

// `under` is the ground beneath the middle of the car.
inline WheelStance StandOnWheels(const Game& g,const Pose& at,const Model& ride,double under)
{
    WheelStance s;
    s.ground.fill(under);
    if(ride.kind!=Kind::Car || ride.wheelbase<.1 || ride.track<.1) return s;
    const bool mine=&at==&g.Player();
    const double c=std::cos(at.yaw),n=std::sin(at.yaw),reach=ride.wheelbase*.5,side=ride.track*.5;
    std::array<double,2> axle{under,under};
    std::array<bool,2> firm{};
    double across=0.;
    int pairs=0;
    for(int k=0;k<2;k++) {
        const double way=k?-reach:reach,x=at.x+way*c,y=at.y+way*n;
        double middle=under;
        firm[k]=grounding::Walk(g,mine,at.x,at.y,way*c,way*n,middle);
        if(!firm[k]) continue;
        double left=middle,right=middle;
        const bool l=grounding::Walk(g,mine,x,y,side*n,-side*c,left);
        const bool r=grounding::Walk(g,mine,x,y,-side*n,side*c,right);
        s.held[k*2]=l; s.held[k*2+1]=r;
        s.ground[k*2]=left; s.ground[k*2+1]=right;
        axle[k]=l && r?(left+right)*.5:middle;
        if(!l && !r) continue;
        across+=l && r?(right-left)/ride.track:r?(right-middle)/side:(middle-left)/side;
        ++pairs;
    }
    // An axle past the lip of a ramp or the edge of a quay carries nothing: the rest keeps the car straight.
    double along=0.,plane=under;
    if(firm[0] && firm[1]) { along=(axle[0]-axle[1])/ride.wheelbase; plane=(axle[0]+axle[1])*.5; }
    else if(firm[0]) along=(axle[0]-under)/reach;
    else if(firm[1]) along=(under-axle[1])/reach;
    s.pitch=std::atan(std::clamp(along,-grounding::Steep,grounding::Steep));
    if(pairs) s.bank=-std::atan(std::clamp(across/pairs,-grounding::Aslant,grounding::Aslant)*std::cos(s.pitch));
    s.lift=plane-at.z;
    return s;
}
// For whoever only knows the pose, like the renderer. Not for a car in the air.
inline WheelStance StandOnWheels(const Game& g,const Pose& at,const Model& ride)
{
    double under=g.Floor(at.x,at.y,at.z);
    if(&at==&g.Player()) under=g.crash.Hump(g,at,under);
    return StandOnWheels(g,at,ride,under);
}
}
