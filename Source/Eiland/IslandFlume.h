#pragma once
#include "IslandSites.h"
// The log ride: hollow logs on a stream, up a belt, round the tops of the trees and down into the pool. Plain arithmetic along
// one line (IslandFlumeLine.inl, made by Tools/park/flume.py). A log waits at the landing for as long as he stands there.
namespace island
{
struct FlumeSpot { double x,y,z,fx,fy,fz,ux,uy,uz; };
struct FlumeLog
{
    double s=0.,v=0.,a=0.,clock=0.;
    bool open=false;                     // it lies still at the landing
};
struct Flume
{
    static constexpr int Logs=3,Seats=4;
    static constexpr double Stop=3.6;    // where the middle of a log lies at the landing
    static constexpr double GateX=at::KX(-546.6),GateY=at::KY(101.1),Landing=.30;       // the boards beside it, this high above the square
    FlumeLog logs[Logs];
    int splashes=0,splashed=0,stops=0,leaves=0;
    Flume();
    // `his` is the log he sits in, or -1; `waits`: he stands at the landing.
    // `mates`: a bit for each log in which a friend sits. `keeps`: a bit for each log that stays where it is for them.
    void Step(double dt,int his,bool waits,unsigned mates=0u,unsigned keeps=0u);
    int Standing() const;                // the log at the landing that he can step into, or -1
    bool Falls(int log) const;           // it shoots down the hill
};
double FlumeLength();
FlumeSpot FlumeAt(double s);             // the water, and the way it flows
FlumeSpot FlumeLogAt(double s);          // a log there: it is four metres long, and rocks a little
double FlumeMark(int which);             // 0 the belt, 1 the high stream, 2 the drop, 3 the pool
}
