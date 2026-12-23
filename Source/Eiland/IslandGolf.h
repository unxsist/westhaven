#pragma once

// Mini golf for one or two: three holes on the roof of his house, six on the pool deck of his ship. He turns the arrow with left and right, holds
// the space bar while it grows, and lets go. Nobody loses: the hole pulls a little, and a friend's ball rolls along on every screen. Tests/Golf.cpp.
#include <array>

namespace island
{
class Game; struct Control;

struct Golf
{
    struct Green { double cx,cy,a,b; int wave; double hx,hy,tx,ty; };      // its middle and half sizes; wave below zero: a rectangle; the hole and the tee
    struct Ball { bool on=false; int course=0,hole=0; double x=0.,y=0.,vx=0.,vy=0.,t=0.,sunk=-1.; int walls=0; };
    static constexpr double Radius=.055,Cup=.12;
    static int Holes(int course) { return course?6:3; }
    static Green Of(int course,int hole);
    static double Floor(int course);                // the height of the grass in the world (the ship: at her quay)
    static double BaseX(int course);
    static double BaseY(int course);
    static bool Roll(Ball& b,double dt);            // true as long as it moves; sunk counts up from the moment it falls in

    enum State : unsigned char { Off, Aim, Hit, Rolls, Sunk };
    State state=Off;
    int course=0,hole=0,strokes=0,total=0;
    double at=0.,aim=0.,hold=0.,power=0.,swing=0.;  // seconds in this state; the way of the arrow; how long he has held the key; 0 to 1; the club
    bool charging=false,there=false;                // there: he has walked up to the ball
    Ball ball;
    std::array<Ball,8> others;                      // the balls of his friends, by their number
    // Counts, for what he hears and sees.
    int hits=0,walls=0,sinks=0,rounds=0,aces=0; double hard=0.;
    bool told=true; Ball tell;                      // a hit his friends still have to hear of

    void Begin(Game& g);
    void Keys(Game& g,Control& c);
    bool Step(Game& g,const Control& c,double dt);
    void Around(double dt);                         // the balls of the others
    void Heard(int who,const Ball& b);
    double Aimed() const;                           // the way the ball will really go: a small mistake is forgiven
private:
    bool leave=false;
    void Tee();
    void Leave(Game& g);
};
}
