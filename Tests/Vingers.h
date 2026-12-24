// A child who steers with the keys: the key that points there on the screen (eight ways), another one only when that goes wrong, and the picture follows behind.
// Whoever walks dead straight to a point proves little about a narrow flight of steps.
#pragma once
#include "IslandSim.h"
#include <algorithm>
#include <cmath>
namespace island
{
struct Vingers
{
    double view=0.,way=0.,pressed=-1.,t=0.; bool first=true;
    static double Rond(double a) { return std::remainder(a,2.*3.14159265358979); }
    void Press(const Game& g,Control& c,double dt)
    {
        constexpr double Eighth=3.14159265358979*.25; const Pose& me=g.Player(); if(first) { view=me.yaw; first=false; } t+=dt;
        if(c.go>0.) {
            const double aim=c.viewYaw,pace=c.go; if(pressed<0. || (std::abs(Rond(aim-me.yaw))>.3 && t-pressed>.35)) { pressed=t; way=std::round(Rond(aim-view)/Eighth)*Eighth; }
            c.go=pace*std::max(0.,std::cos(way)); c.brake=pace*std::max(0.,-std::cos(way)); c.steer=pace*std::sin(way); c.viewYaw=view;
        }
        view+=Rond(me.yaw-view)*(1.-std::exp(-1.6*dt));
    }
};
}
