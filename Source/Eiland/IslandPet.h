#pragma once

// His dog. It belongs to him: it waits at the house, and from the first hello on it goes wherever he goes. What it thinks and
// where it goes is worked out here, without the engine; how its legs move is in IslandPaws.h and the pictures are made in
// IslandPetShow.cpp. Metres, seconds and radians, as everywhere.
//
// Nothing bad can happen to it: it jumps aside for whatever drives, it follows the very path he walked, and when it cannot
// come it turns up again behind the camera. It never stands in his way and never blocks anything: he can walk through it, but
// it steps aside before he does.
//
// Nobody else has to know about it. Game::Step calls Step() once for every part of a step. `on` is false until the story of
// the island starts (the tests of everything else run without a dog).
#include <array>
#include <cstdint>
#include <string>
#include "IslandPaws.h"

namespace island
{
class Game;
struct Control;
struct Pose;

struct Pet
{
    // ---- What he chose and what is saved.
    static constexpr int Breeds=6, Collars=8;
    int breed=0, collar=0;
    bool met=false;                  // they know each other
    bool on=false;
    std::string Pack() const;                // the line in his save: breed,collar,met
    void Unpack(const std::string& line);    // whatever it says, the dog is one that exists

    // ---- Where it is. `ride` is the place in the fleet whose own space x, y and z are in (ahead, to the right, up), -1 for the world.
    enum class Where : uint8_t { Home, Walking, Water, Leaping, Riding, Beside, Falling, Away } where=Where::Home;
    enum class Doing : uint8_t { Nothing, Greet, Come, Sniff, Dig, Bow, Shake, Fetch, Bring, Show, Stroke, Watch, Chase } doing=Doing::Nothing;
    double x=0.,y=0.,z=0.,yaw=0.,pitch=0.,bank=0.,speed=0.,vz=0.;
    int ride=-1;
    paws::Mood mood;                 // what it would like to look like
    bool looks=false; double lookX=0.,lookY=0.,lookZ=0.;
    bool chute=false;                // its own little parachute is open
    double opened=0.;                // and how far, 0 to 1
    int carry=-1;                    // the ball in its mouth: a place in Game::props
    uint8_t aloft=0;                 // with him to the stars (IslandRuimteHond.cpp): 1 in the rocket, 2 weightless, 3 on the moon, 4 on the sledge, 5 in the little plane ZOEF, 6 in the wind hall
    bool tricked=false;              // that plane is doing its trick
    bool thrills=false;              // it sits beside him in De Draak: where that is, is known to the fair
    bool unseen=false;               // nobody can see it: no need to move its legs

    // ---- Counters: a new value is a new sound or a new picture.
    int barks=0, splashes=0, coins=0, hearts=0, shakes=0, scrapes=0, jumps=0, brought=0, finds=0, unearthed=0;
    double barkAt=1.;                // how high and how loud the last bark was: 1 its own voice, higher is happier
    double stroking=0.;              // seconds of stroking left
    int strokedBy=-1; double byX=0.,byY=0.,byZ=0.;      // playing together: this friend strokes it, from there; else -1
    void Loved(int who,double fx,double fy,double fz);
    bool strokable=false;            // E would stroke it now
    double clock=0.;

    // ---- What others may call.
    void Step(Game& g,const Control& c,double dt);
    void Whistle(Game& g);
    bool Stroke(Game& g);            // the E key: true when it was for the dog
    void Place(Game& g,double atX,double atY,double atZ,double atYaw);       // puts it there, at rest
    void Join(Game& g);              // in with him at once, for the tests
    void Settle(Game& g);            // where it waits for him: by its kennel
    Pose World(const Game& g) const; // where it is, whatever it sits in
    paws::Stance Shown() const;      // for IslandPaws, in the space of its ride if it has one
    bool Visible() const { return on && where!=Where::Away; }
    // Where the mouth is, from its own middle: ahead, to the right, up. The pictures know it better than the sums here: they may write it down every frame.
    double mouthX=0.,mouthY=0.,mouthZ=0.,mouthAge=9.;
    double wet=0.;                   // its coat, 0 to 1
    double Sole(const Game& g,double px,double py,double pz) const;   // the ground for a paw that comes down from pz

    // A place for it in every ride. Window: x, y and z are where its head comes out. Seat: what it sits on.
    enum class Perch : uint8_t { None, Window, Seat, Stand };
    struct Place3 { const char* id; Perch how; double x,y,z,yaw; };
    static const Place3* PlaceIn(const char* model);
    static constexpr double KennelX=-15.6, KennelY=-6.4, KennelYaw=1.5707963;      // in the space of the house
    static constexpr double BasketX=2.9, BasketY=11.85, BasketZ=5., BasketYaw=0.;

    // ---- Numbers for the test.
    struct Tally {
        double away=0.,longest=0.,apart=0.;        // seconds that it was more than 25 m away, the longest time in one go, and the farthest
        double inWay=0.,inWall=0.,under=0.,deep=0.,through=0.;   // seconds in front of his feet, in a wall, below the land, walking under water, in him
        int back=0,seen=0;                         // put back, and how often he could have seen it
        int dodges=0,leaps=0,falls=0;
    } tally;

private:
    friend struct Pan;               // it eats the pancakes that fall (IslandPan.cpp: Hound)
    friend struct Stadion;           // in a match it runs after the ball (IslandStadion.cpp: Hound)
    // Leaping: from one place to another in a curve.
    struct Arc { double x0=0.,y0=0.,z0=0.,yaw0=0.,x1=0.,y1=0.,z1=0.,yaw1=0.,high=.4,took=.4,t=0.; Where then=Where::Walking; } arc;
    struct Crumb { double x=0.,y=0.,z=0.; bool hop=false,wet=false; };
    static constexpr int Trail=256;
    std::array<Crumb,Trail> crumbs;
    long laid=0, at=-1, passed=-2;              // how many were laid, and the one it is at (counted from the start)
    bool flew=false;
    double held=0.,stuck=0.,lost=0.,still=0.,idle=4.,since=0.,wait=0.,again=0.,side=1.,sideClock=0.,heading=0.,hurry=0.,bark=0.,nextDig=40.,nextShow=45.,nextBark=3.,happy=0.,look=0.,glance=0.,walked=0.,dodge=0.,heed=0.,away=0.,tick=0.,edgeX=0.,edgeY=0.,edge=0.,legClock=0.,best=0.,bored=0.;
    double goX=0.,goY=0.,goZ=0.,aimX=0.,aimY=0.,aimZ=0.;
    double walled=0.;                           // how long it stands in something solid
    bool posed=false; double blocked=0.;        // he stands still, and it has a place where he can see it; how long it has been trying
    bool direct=false, sitsBy=false, inside=false, swims=false, offered=false;
    double nextChase=20.,seeX=0.,seeY=0.,seeZ=0.;
    int prey=-1; bool birds=false;       // birds: it is one of the gulls
    int star=-1, ball=-1, rideWas=0, barkLeft=0;
    double alone=0.,hisX=0.,hisY=0.,hisZ=0.,offX=0.,offY=0.,offZ=0.,lined=0.;
    unsigned seed=4211u;
    double Rand();
    void Lay(const Game& g);
    long Closest(const Game& g) const;
    void Leap(double toX,double toY,double toZ,double toYaw,double took,double high,Where then);
    void Arrive(Game& g);
    bool Jump(Game& g);
    bool Walk(Game& g,double toX,double toY,double want,double dt,bool halts=true);
    bool Free(const Game& g,double x0,double y0,double z0,double x1,double y1,double* end=nullptr) const;
    bool Shut(const Game& g,double fromX,double fromY,double toX,double toY,double atZ) const;
    double Level(const Game& g,double px,double py,double pz) const;
    bool Deep(const Game& g,double px,double py,double pz,double* top=nullptr) const;
    bool Spot(const Game& g,double cx,double cy,double cz,double from,double to,double first,double& outX,double& outY,double& outZ,bool dry) const;
    bool Hidden(const Game& g,double px,double py,double pz) const;
    bool Return(Game& g,bool now);
    void Board(Game& g,int into);
    void Leave(Game& g);
    bool AtFair(Game& g,double dt);
    bool AtSpace(Game& g,double dt);            // IslandRuimteHond.cpp
    double driftX=0.,driftY=0.,roam=0.,tumble=0.;
    void Follow(Game& g,const Control& c,double dt);
    void Paddle(Game& g,double dt);
    void Idle(Game& g,double dt);
    void Dodge(Game& g);
    void Play(Game& g,double dt);
    bool Unearth(Game& g);
    bool Crossed(const Game& g,double toX,double toY,double took) const;
    void Show(Game& g,double dt);
    void Notice(Game& g,double dt);
    void Chase(Game& g,double dt);
    bool Something(const Game& g,double fromX,double fromY,double within,double& px,double& py,double& pz) const;
    void Nudge(Game& g);
    void Edge(const Game& g,double dt);
    double beeX=1.e9,beeY=0.,beeNear=0.,beeIdle=0.,beeAge=0.;      // running straight at him
    double viewYaw=0.;               // where his camera looks
    void Speak(int times,double high);
    void Look(double px,double py,double pz) { looks=true; lookX=px; lookY=py; lookZ=pz; }
    void Quiet();
    bool Follows() const { return where==Where::Walking || where==Where::Water; }
};
}
