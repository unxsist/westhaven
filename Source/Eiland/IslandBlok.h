#pragma once

// The island of blocks: a small island in the sea in the east, made of a hundred thousand blocks of one metre, that he can dig in and build on. Everything he
// changes stays. On foot this module moves him there (Walk): a block high he steps up by himself, he is never stuck, and the ground may be gone in
// the next picture. A ride stands on it through Game::Floor and Game::Obstructed like on everything else.
// Plain arithmetic, no engine. The blocks themselves are in IslandBlokIn.h, what he does with them in IslandBlokWereld.h, the pictures in IslandBlokShow.cpp.
#include <cstdint>
#include <memory>
#include <string>
#include "IslandBlokRit.h"

namespace island
{
class Game;
struct Control;
struct Pose;
enum class Kind : uint8_t;

namespace blok
{
constexpr double HoekX=1054.,HoekY=1016.,Zijde=192.,Dak=61.;     // its north-west corner, how wide it is, and how high its highest block can lie

// What his hands do, for one picture. The one who reads the keys fills it in (IslandBlokShow.cpp), or a robot does.
struct Handen
{
    bool weg=false,zet=false;                   // held down: take blocks away, put blocks down
    int rol=0;                                  // so many places further in the row of nine
    int vak=-1;                                 // straight to that place, 0 to 8
    int kies=-1;                                // this kind into the place that is in his hand (from the wall with all of them)
    bool muur=false;                            // the wall with all of them, open or shut
    bool terug=false;                           // the last thing he did, undone; held down: and the one before that
    bool richt=false; double oog[3]={},lijn[3]={};      // where he looks from, and which way: world metres
    bool boek=false,af=false,bouwhier=false; int bouw=-1;      // the picture book of Bouwbot: open or shut, away with it, here, and this one
    double op=0.; bool doe=false;               // in the block car and the block robot: up or down, -1 to 1; and its fists
};

struct Wereld;

struct Eiland
{
    bool loopt=false;                           // he is on foot among the blocks: this module moves him
    int door=0; double draaide=0.;              // how often he went through a gate, and how far that turned him: the picture listens to it
    std::shared_ptr<Wereld> in;                 // his island. Made when somebody comes near, or when there is something of his to put back
    Rit rit;                                    // the car that lays its own road, and the robot that it folds into

    static bool Boven(double x,double y,double rand=0.) { return x>HoekX-rand && x<HoekX+Zijde+rand && y>HoekY-rand && y<HoekY+Zijde+rand; }
    Wereld& Echt();                             // his island, made if it was not there yet
    void Before(Game& g,Control& c,double dt);  // once a picture: his hands
    bool Walk(Game& g,const Control& c,double dt);          // once a step: his feet. True: he was moved
    void Step(Game& g,double dt);               // once a step: the gates, for his feet and for his ride
    bool Use(Game& g);                          // E: a chest
    bool Help(Game& g);                         // R: a good place near by; again: at the gate
    void Off() { loopt=false; rit=Rit{}; }
    bool Blokmens(bool was,double x,double y,double z) const;        // is somebody at that place made of blocks? As soon as he stands on them; and until he has left the island
    bool Zacht(const Game& g) const;            // whatever he rides in cannot break here: it bounces back softly, and never throws him out
    bool Droog(double x,double y,double z) const;                // below the level of the sea and dry all the same: a cave, or a hole that he dug
    bool InKar() const;                         // in the mine cart
    void Uitkar(Game& g);
    bool Glijdt() const;                        // down the slide of ice, fast: the lens comes round behind him
    double Floor(double x,double y,double z,double f) const;
    bool Solid(double x,double y,double z,double radius,double tall,const Pose* from=nullptr) const;
    double Vrij(double x,double y,double z,double dx,double dy,double dz,double dik) const;       // which part of the way (dx,dy,dz) a ball of that thickness gets, past posts and trunks: for the lens behind a ride
    bool Land(const Pose& p,Pose& uit,bool wielen) const;   // a good place to stand near there
    bool Kom(const Pose& p,Pose& uit,Kind kind,double lang) const;   // over the map: himself and his car by the gate, a boat before the jetty, a plane on the strip
    // What is kept of it: a small file of its own beside his save. An unreadable one changes nothing.
    std::string Bewaar() const;
    bool Lees(const std::string& bytes);
    unsigned Stempel() const;                   // another number when there is something new to keep
private:
    int bij=-1; double langs=0.;                // the gate he is at, and on which side of it
    bool liep=false; int stil=0;                // did his feet go since the last step, and how many steps they did not
    double hulpAt[2]{};                         // where that button put him last
    double rust=0.;                             // how long his ride stands still, at most .7 s; driving off it runs back
    double droog[2][4]{}; int droge=0;          // the last two dry places his ride stood on: x, y, z, yaw
};
}
}
