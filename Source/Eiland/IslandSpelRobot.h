#pragma once
// A child of tin that plays along: on a ride of the fair, or on a toy of the meadow. The tests let two of them play for hours, and the
// films let one of them sit beside him, with a whole game of his own (IslandSpelFilm.cpp).
#include <cstdint>

namespace island
{
class Game; class Contest; struct Control;

struct SpelRobot
{
    int wants=0;                      // 1 and up: a toy of the meadow (Weide::Toy); 11 and up: a ride of the fair (10 + Park::Ride)
    int side=0; double from=0.;       // on which side he gets on, and at what moment
    double skill=1.;                  // 0 to 1: how well he plays
    uint32_t luck=7u;
    void Step(Game& g,Control& c,double now,double dt);       // fills the keys of this picture
    void Drives(Game& g,const Contest& race,Control& c,double now);      // in the race that is on: along the line, by way of the balloons, and he throws what he finds
    static bool Brings(Game& g,int what,int side);            // sets him down where he can get on
private:
    double hold=0.,aim=0.,next=0.,tries=0.,off=0.,lean=0.; int hop=-1,turn=-1;
    double Part() { luck=luck*1664525u+1013904223u; return double(luck>>8)/16777216.; }
};
}
