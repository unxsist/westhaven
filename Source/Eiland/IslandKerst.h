#pragma once

// Winter and Christmas: when it is (the clock of the computer, and a bell in the winter village that rings Christmas in or out on
// any day), the presents that he drops from the sleigh, the houses that light up, the snowballs and the snowmen, and the big things
// that now and then happen by themselves near him. Nobody is ever hit, nothing is ever in his way.
//
// No engine types. Metres, seconds, radians. IslandKerst*.cpp draw it and give it its sound.
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace island
{
class Game;
struct Control;
struct Pose;

struct Yule
{
    // ---- When it is. A clock that is plainly wrong (an old year, a month that does not exist) says: no Christmas, and nothing breaks.
    static bool Sane(int year,int month,int day);
    static bool Season(int year,int month,int day);        // 10 December to 6 January
    static bool Eve(int year,int month,int day);           // 31 December, and the first hours of the new year count too (see Calendar)
    enum class Lever : uint8_t { Auto, On, Off };          // the bell: what the calendar says, always, or not now
    Lever lever=Lever::Auto;
    bool season=false, eve=false;
    void Calendar(Game& g,int year,int month,int day,int hour);
    bool Dressed() const { return lever==Lever::Auto?season:lever==Lever::On; }
    void Pull(Game& g);                                    // he rings the bell, or uses the button in the pause: Christmas and its snow come, or go
    bool Snowless() const { return season && lever==Lever::Off; }      // somebody does not want any now: no flake falls anywhere
    int rung=0;

    // ---- The save: one word behind kerst=
    std::string Save() const;
    void Load(const std::string& words);                   // takes anything, also nonsense

    // ---- Presents from the sleigh, each under its own little parachute.
    struct Gift {
        double x=0.,y=0.,z=0.,vx=0.,vy=0.,vz=0.,yaw=0.,age=0.,open=0.,swing=0.;
        int look=0, house=-1;
        bool landed=false, roof=false, wet=false;
        double rest=0.;
        bool his=false; double tx=0.,ty=0.;                // from the Kerstman to him: it comes down there, and opens when he gets to it
        double flight=0.,fx=0.,fy=0.,fz=0.,tz=0.;          // thrown to a roof ahead of him: so many seconds on its way, from there to there
        int van=-1;                                        // from this player, his brother (IslandSpelersCadeau.cpp); -1: from the Kerstman
    };
    std::vector<Gift> gifts;
    static constexpr int MostGifts=36;
    int dropped=0, landings=0, roofs=0, total=0;           // counters; total goes into the save
    double pause=0.;
    double lastX=0.,lastY=0.,lastZ=0.;                     // where the last one came down
    void Drop(Game& g);
    bool Cadeau(Game& g,int van);                          // from his brother: under a parachute, down in front of him. False: there is no room for it here
    int gaf=-1;                                            // he opened that one just now: who gave it
    void Aim(const Game& g,Gift& gift) const;              // which roof ahead of him it goes to, if there is one

    // The houses that got one: their roof edges are hung with lights. Which roof, and since when.
    struct House { double x,y,halfX,halfY,top,low; double age; Askew turn{}; };
    std::vector<House> houses;
    static constexpr int MostHouses=48;
    int HouseAt(double x,double y) const;

    // ---- Snowballs, for whoever stands in the snow.
    struct Snowball { double x,y,z,vx,vy,vz,age; int from; };        // from: 0 him, 1 somebody else, 2 a friend on another PC
    int hit=0;                                                       // how many of a friend reached him
    std::vector<Snowball> balls;
    int struck=0,struckWho=-1;                             // his own balls that reached a friend, and whom the last one
    void Lob(Game& g,double yaw,int many,double helps);    // throws, wherever he is, and helps him aim at a friend within so many radians
    static bool Wet(const Game& g,double x,double y,double z);        // no snow there: then it is a balloon full of water
    struct Splat { double x,y,z,age; bool mild; };
    std::vector<Splat> splats;
    int thrown=0, burst=0, hats=0, laughs=0;
    double arm=0.;                                         // seconds since he threw, from 1 down to 0
    bool Snowy(const Game& g) const;                       // is there snow at his feet
    void Throw(Game& g,double yaw);
    std::function<int(double,double,double,double)> someone;         // who stands there: a number, or -1. The renderer knows
    int amused=-1; double amusedX=0.,amusedY=0.,amusedZ=0.;          // the last one who laughed

    struct Snowman { double x,y,z,yaw; double wobble=0.,hat=-1.,push=0.; int hits=0; bool dressed=false; };      // hat: seconds that it flies, or -1
    std::vector<Snowman> men;
    int AddSnowman(double x,double y,double z,double yaw,bool dressed);
    bool Stands(const Snowman& m) const { return !m.dressed || Dressed(); }
    static constexpr double HatTime=2.6;

    // ---- Now and then something big, near him, one at a time.
    enum class Wonder : uint8_t { None, Whale, Dolphins, Planes, Balloons, Engine, Circus, Rainbow, Santa, Count };
    struct Happening {
        Wonder what=Wonder::None;
        double x=0.,y=0.,z=0.,yaw=0.,age=0.,span=0.;
        int seed=0;
        double tx=0.,ty=0.; bool gave=false; double side=1.,wide=1.;     // the Kerstman: where his present comes down, from which side he comes, and in how wide a bend
    };
    Happening now;
    // The round of the Kerstman, once he is there by himself: across before him, a wide bend, and then right over his head.
    static constexpr double SantaDrop=19.3;
    struct Flight { double x,y,z,yaw,pitch; };
    static Flight SantaAt(const Happening& n,double age);
    static Flight Sail(const Gift& gift,double share);
    double patience=0.;                                    // how long he has been waited for on those days: until he is outside and stands still
    bool holy=false;                                       // 24 and 25 December: then he comes before anything else
    int unwrapped=0; double openX=0.,openY=0.,openZ=0.;    // the presents he opened, and where the last one was
    double tooted=9.;                                      // seconds since he used the horn: balloons and the elephant answer
    double calm=70.;                                       // seconds until the next one
    int happened=0;
    int idle=0;                                            // how often nothing new fitted where he is
    unsigned done=0, latest=0;                             // which ones there have been in this round, and the last of them
    bool Free(const Game& g) const;                        // he is not in the middle of something
    bool Fits(const Game& g,Wonder what,Happening& out);
    double look=1.e9;                                      // where his camera looks; without one: where he looks himself
    bool Clear(const Game& g,double x,double y,double z) const;                  // nothing big between him and that point
    void Begin(Game& g,Wonder what);                       // for the tests and the pictures
    void Start(Game& g,const Happening& h);
    bool quiet=false;                                      // tests that count: nothing by itself

    void Step(Game& g,const Control& c,double dt);
    void Restart();
private:
    unsigned luck=88172645u;
    double Chance();
    void Fall(Game& g,Gift& gift,double dt);
    void Fly(Game& g,Snowball& ball,double dt);
    void Burst(const Snowball& ball,bool mild);
};
}
