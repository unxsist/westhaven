#pragma once

// The hopscotch on the roof of his house: ten squares in all colours over the pale tiles, from the glass room to the sea. Every square is a note, one after the other they are
// the scale; the last one is a sun that throws him up. There is no wrong square: whoever runs, hops, walks back or stands on two at once always hears something that fits.
// Two together: who comes to the sun while the other is still in the air makes a feast of it. No engine types: Tests/Hinkel.cpp. The squares are Tools/house/hinkel.py.
#include <array>
#include <vector>

namespace island
{
class Game;

struct Hinkel
{
    struct Square { double x,y; int row; };                                              // its middle, in the metres of the house
    static constexpr int Squares=10,Rows=8,Many=6; static constexpr double Half=.45,Sun=.80,Floor=9.8,X=7.7,Y0=9.3,Pitch=.98;
    static const Square At[Squares];
    static int Under(double x,double y,double z);                                        // which one lies there, -1 = none
    struct Walker { int who=-1; double x=0.,y=0.,z=0.; bool down=false; int on=-1,next=0; double seen=0.; };
    std::array<Walker,Many> walkers;                                                     // he himself first (who 0), then friends and his dog
    void Friends(const std::vector<std::array<double,4>>& at);                           // who, x, y, z of everybody else, every picture; metres of the house
    struct Step { int square,half; bool right; int who; };                               // half tones above the lowest note; right: the next one in the row
    std::vector<Step> steps;                                                             // what was stepped on in this step
    std::array<double,Squares> lit{};                                                    // 1 when somebody lands on it, and out in half a second
    double since=99.; int throws=0,rounds=0,feasts=0,by=-1; bool whole=false;            // since the sun threw somebody up; whether he had been over all of them
    double wave=-1.;                                                                     // a light that runs from the first to the last, to show how it goes
    void Around(Game& g,double dt);
private:
    double quiet=0.,clock=0.;
};
}
