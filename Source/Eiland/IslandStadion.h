#pragma once

// The stadium by the airfield: what goes on there. By day two teams of children play football and he can run in (IslandVoetbal.h); with
// the big lever in the players' tunnel he chooses something else: penalties, monster trucks, football with cars, a concert, dinosaurs,
// the ice rink of the Christmas weeks, tractor pulling. Nothing is locked, nothing stops by itself while he is busy with it.
//
// No engine types. Metres, seconds, radians. Nothing happens while he is far away.
#include "IslandAvond.h"
#include "IslandTrom.h"
#include "IslandVoetbal.h"
#include <cmath>
#include <string>

namespace island
{
class Game;
struct Control;
struct Pose;

struct Pet;
struct Stadion
{
    enum class Show : unsigned char { Match, Penalties, Monster, CarBall, Concert, Dinos, Ice, Pull, Count };
    bool open=false;                       // it is there: the builder says so. The tests of the rest of the island play without it
    Show show=Show::Match, wish=Show::Match;
    double change=0.;                      // 1 to 0 while one evening makes way for another (lights out, and on again)
    voetbal::Match match;
    int team=0; bool keeper=false;         // which shirt he put on last, and whether he has the gloves
    int number=10;                         // on his back
    int cups=0, goals=0, matches=0;        // won and scored here, for the cup cabinet: they are kept
    bool here=false;                       // he is in or near the stadium
    bool plays=false;                      // he runs on the pitch in his shirt
    bool wears=false;                      // the shirt: from the first time he plays or takes it from the bust, until he goes home
    double since=0.;                       // seconds that he plays, or that he does not
    // The others on foot (samen), filled in by whoever knows them; empty: alone.
    struct Friend { bool here=false,known=false,wears=false; int number=10; double x=0.,y=0.,z=0.,yaw=0.,speed=0.; int team=0; bool keeper=false; int presses=0; bool foot=true; double half=.3,nose=.3; int blows=0; };
    // Everybody has a number that is the same on all PCs: `me` is his, friends[me] stays empty. Whoever presses for a kick counts up.
    int me=0; int presses=0;
    std::array<Friend,voetbal::Humans> friends{};
    std::array<int,8> rowOf{-1,-1,-1,-1,-1,-1,-1,-1};      // which of `friends` somebody of the line (Words) is
    const Friend* Of(int who) const { const int r=who>=0 && who<8?rowOf[size_t(who)]:-1; return linked && r>=0 && r<voetbal::Humans && friends[size_t(r)].known?&friends[size_t(r)]:nullptr; }
    // The big drum before the south stand: the stand claps back what he drums (IslandTrom.h). `blows` counts his own, `struck` the seconds since the last of them.
    static constexpr double TromX=761., TromY=39.95, TromR=.80;
    Trom trom; int blows=0; double struck=99.;
    void Drum() { trom.Hit(); ++blows; struck=0.; }
    unsigned evenings=3;                   // which are there, a bit for each: Match and Penalties always, the others as soon as they are built
    bool leads=true;                       // this PC plays the match; the others are told

    void Listen(Game& g,Control& c);       // before anything else of a step: with the ball his button is a kick
    void Step(Game& g,const Control& c,double dt);
    void Choose(Show what);                // the lever
    bool Can(Show what) const;             // is that evening there
    void Pull();                           // the lever once down: the next evening that is there
    void Take(int which);                  // from the busts by the pitch: 0 his own shirt, 1 the gloves, 2 the shirt of the others
    void Number();                         // another one on his back
    void Restart();
    std::string Tell() const;              // for the save: cups, goals, matches, number, team
    void Read(const char* text);           // and back; nonsense changes nothing
    const voetbal::Human& Him() const { return match.humans[size_t(me)]; }
    bool Has() const { return plays && match.ball.holder==voetbal::Men+me; }
    // The evenings without a match (IslandAvond.h, IslandStadionAvond.cpp).
    avond::Arena arena;
    bool drums=false; int stick=-1;        // he sits at the drums, and what he hit last
    static avond::Kind Of(Show what);
    double Raised(double x,double y) const { return arena.kind==avond::Kind::None?0.:Heap(x,y); }      // how much higher the ground is
    bool Solid(double x,double y,double z,double radius,const Pose* from=nullptr) const;
    bool Icy(double x,double y,double z) const;
    static double Mouth(double x,double y);      // how far the players' tunnel is open to the noise of the pitch: 0 at the hall, 1 on the grass
    // Street football in the little cage on the square: its middle, whether it stands there, his goals in it, and how long ago the last one was.
    static constexpr double CageX=667., CageY=25., CageLong=4.5, CageWide=3.;
    bool caged=false; int cage=-1, cageGoals=0, cageSide=1; double cageWait=0.;
    void Cage(Game& g,double dt);
    // His dog plays along: true while it runs after the ball of the match.
    bool Hound(Game& g,Pet& dog,double dt);
    void Kick(const Pose& from,const Pose& to,double dx,double dy,bool& on,bool& lip,double& slope) const;      // on the big jump, up to the edge of it
    // The pitch belongs to the match now: the old goalkeeper and the loose balls stay out of it.
    bool Busy() const { return open && Of(show)==avond::Kind::None; }
    static bool OnPitch(double x,double y,double more=0.);      // on the island
    static double OwnLight(double x,double y) { return OnPitch(x,y)?.12:x>656.7 && x<681.6 && std::fabs(y)<78.?.35:1.; }      // how much light of his own he needs here in the evening: beside the lamps it burned the people before him white
    static bool Bowl(double x,double y) { return std::abs(x-761.)<84. && std::abs(y)<62.; }      // within the stands, where one hears the stadium and nothing else
private:
    bool runs=false; double ran=0.,keen=6.;                             // his dog: after the ball, how long already, and when it feels like it again
    int big=-1,small=-1; bool centre=false; int nets[2]={0,0};        // the loose balls, and where the big one waits
    bool pressed=false; std::array<int,voetbal::Humans> heard{},drummed{};
    // Together with the others (IslandStadionSamen.cpp).
    bool linked=false,spare=false; Show told=Show::Match; double quiet=0.,beat=0.,seenAt=-1.;      // spare: the fifth, he looks on
    void Together(Game& g,double dt);
    int cheered=-1; void Embrace(Game& g,const Control& c);                    // after a goal: a high five with whoever is beside him, and after the cup a hug
    double sat=0.,held[5]={}; bool down[5]={}; int roll[5]={},blow=0,won=0,said=0,told2=0; avond::Kind nooks=avond::Kind::Count;
    double Heap(double x,double y) const;
    void Sticks(Game& g,Control& c);
    void Evening(Game& g,const Control& c,double dt);
    void Football(Game& g,const Control& c,double dt);
    void Balls(Game& g);
};
}
