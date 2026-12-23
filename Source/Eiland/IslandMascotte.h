#pragma once

// The mascot of the stadium, somebody in a big soft zebra suit. On the square it greets whoever comes, beckons and walks ahead through the
// gate; inside it goes along the line with the ball, claps, dances, runs to whoever scored and is everybody's friend. It steps aside, never
// stands in the way, and is never sad. Where it is and what it does is decided here; IslandStadionMascotte.cpp draws it.
//
// No engine types, nothing of Game. Metres, seconds, radians, on the island.
#include <array>

namespace island
{
namespace mascotte
{
enum class Act : unsigned char { Stand, Go, Wave, Come, Cheer, Dance, Clap, Open, Point, Laugh, Count };
struct One { double x=0.,y=0.,yaw=0.,speed=0.; bool foot=true; double room=1.25; };      // of flesh and blood; room: how far it stays away from him
struct Sees
{
    std::array<One,8> who; int many=0;             // everybody who plays this game, himself among them
    bool football=false; double ballX=0.,ballY=0.; // a match or penalties: where the ball is
    bool feast=false; double feastX=0.,feastY=0.;  // a goal or the cup: where whoever did it stands
    bool drives=false,music=false;                 // an evening with engines: it stays behind the line; a concert: it dances
    double heat=0.;                                // how exciting it is
    double aside=0.,asideY=0.;                     // away from the people of the town who stand near it
};
constexpr double Tall=1.36;                        // how many times as big as the boy

class Zebra
{
public:
    double x=0.,y=0.,yaw=0.,speed=0.;
    Act act=Act::Stand; double age=0.;             // seconds in it
    bool on=false;                                 // it is there
    bool held=false;                               // somebody hugs it or dances with it: it stays where it is
    int passes=0;                                  // counts up when somebody runs right past it: a hop and a cheer
    int mind=-1;                                   // whom it looks at: one of `who`, or -1 the ball
    bool Inside() const { return inside; }

    void Step(const Sees& s,double dt);
    void Restart() { *this=Zebra(); }
    static constexpr double LineY=-36.;            // along the side of the pitch, before the dug-outs
private:
    bool inside=false; int leg=0;                  // of the way in: 0 on the square, Bends-1 by the pitch
    double met=0.,leads=0.,tired=0.,shy=0.,cheer=0.,stands=0.,dodge=0.,glee=0.; int turn=0,place=0; unsigned dice=20261224u;
    double Chance() { dice=dice*1664525u+1013904223u; return double(dice>>8&0xffffffu)/16777216.; }
    void Set(Act what) { if(act!=what) { act=what; age=0.; } }
    void Go(double tx,double ty,double pace,const Sees& s,double dt,double close=.35);
    void Face(double to,double dt);
    void Square(const Sees& s,int near,double far,double dt);
    void Field(const Sees& s,int near,double far,double dt);
};
}
}
