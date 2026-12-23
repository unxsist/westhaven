#pragma once
// What the land itself tells his ears: is he on a top or in a gorge, how far is the water, are there rocks or sand at its edge, how far does it
// reach, which rock face calls back. Nobody names a place here: it feels round him, a few spots of ground a frame, and works on any land.
// No engine types. Tests/Gehoor.cpp lays made-up islands under it.
#include <array>

namespace gehoor
{
struct Lie
{
    double top=0.;                       // 0..1: the ground falls away on all sides
    double gorge=0.;                     // 0..1: walls on both sides
    double face=0.;                      // 0..1: a steep mountain face somewhere round him
    double wall=300.;                    // metres to what answers: the walls of the gorge, or that face
    double water=1.e9;                   // metres to the nearest water's edge, from either side of it
    double sideX=0., sideY=0.;           // where that is
    double edge=0.;                      // how high the land stands there, five metres from the water: a beach, a quay, a cliff
    double wide=0.;                      // metres of open water beyond it: a pond, a fjord, the sea
    bool afloat=false;                   // there is water under him
    std::array<float,24> country{};      // how much of every kind of country lies about him, near counts most; together 1. Empty when nobody knows
};
// Two kinds of country that meet in a place, and how much there is of the second.
struct Kinds { int first=0, second=0; double share=0.; };

class Rondom
{
public:
    double (*ground)(double,double)=nullptr;                 // the height of the land; below zero is water
    Kinds (*kinds)(double,double)=nullptr;                   // which country it is, if anybody knows
    Lie now;                                                  // glides
    void Feel(double x,double y,double z,double dt);
    int asked=0;                                              // how often it asked for the land, for the tests
private:
    static constexpr int Rays=16;
    static constexpr std::array<double,6> Far={8.,22.,48.,95.,170.,300.};
    struct Ray { double rise=-1., at=300., steep=0., steepAt=300., fall=0., shore=1.e9, reach=0.; std::array<Kinds,3> land{}; };
    std::array<Ray,Rays> rays{};
    Lie aim;
    int turn=0; bool full=false; double lastX=1.e12, lastY=1.e12;
    double Ask(double x,double y) { ++asked; return ground(x,y); }
    void Look(int k,double x,double y,double z,double here);
    void Judge(double x,double y,double here);
};
}
