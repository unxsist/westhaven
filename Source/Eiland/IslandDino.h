#pragma once

// The dinosaurs of Dino-eiland, and what he can do with them: ride on the triceratops, be lifted up by the long-neck and slide
// down its back and its tail, throw a melon to the T-rex, let an egg hatch and have the little one walk behind him, race with
// the small ones and fly along with the pterosaurs. They see him, they never touch him, his dog or his car: whoever comes near
// is gone round or waited for. At night they sleep. Nobody can be kept here: E always lets him off.
// No engine types. How they move is in IslandDinoBody.h, the land in IslandDinoLand.h, the pictures in IslandDinoShow.cpp.
#include "IslandDinoBody.h"
#include "IslandDinoLand.h"
#include <array>
#include <string>
#include <vector>

namespace island
{
namespace dino { struct Leaves { double x,y,high; }; const std::array<Leaves,5>& Trees(); }     // where the long-necks eat, and how high the crown is
class Game;
struct Control;
struct Pose;

struct Dinos
{
    enum class Do : uint8_t { Stand, Walk, Eat, Sleep, Look, Roar, Hic, Sit, Catch, Chew, Cheer, Carry, Bow, Lift, Top, Slide, Race, Fly, Perch, Egg, Crack, Follow, Home };
    enum class Say : uint8_t { Roar, Glad, Hic, Burp, Snort, Bellow, Song, Chirp, Screech, Snap, Chew, Peep, Crack, Shake, Step, Leaves, Throw, Gate, Whee, Thud, Mount, Splash, Count };
    struct Event { Say what=Say::Step; double x=0.,y=0.,z=0.,size=1.; int who=-1; };
    struct Beast {
        dino::Breed breed=dino::Breed::Rex; double scale=1.;
        double hx=0.,hy=0.,range=0.;                     // where it lives
        double x=0.,y=0.,z=0.,yaw=0.,speed=0.,spin=0.,vz=0.,pitch=0.,bank=0.;
        Do what=Do::Stand;
        double clock=0.,wait=0.,luck=0.,call=0.,met=0.,stuck=0.,tired=0.;
        double gx=0.,gy=0.,pace=0.,near=0.; bool going=false;
        double notice=0.;                                // how much it has eyes for him, 0 to 1
        double stroke=0.;                                // seconds that he still strokes it
        double lag=0.;
        int8_t led=-1; bool taken=false;                 // playing together: the game of that friend thinks for it (IslandSamenBeest.h); and he sits on it
        dino::Body body; dino::Feel feel; dino::Place at;
    };
    static constexpr int Count=22, Rex=0, Tric=1, Stego=3, Lang=5, Klein=7, Ptero=14, Baby=19, Kleins=7, Pteros=5, Babies=3;
    std::array<Beast,Count> all;

    enum Ride : uint8_t { None, Horns, Neck };           // what carries him
    Ride on=None; int mount=-1;
    double since=0.;                                     // he got on
    double slide=0.,slideV=0.;                           // how far along the back, and how fast
    double turned=0.;                                    // how far he has turned the head of the long-neck
    double cheer=0.;                                     // his arms go up
    bool Busy() const { return on!=None; }
    bool Sliding() const { return on==Neck && all[size_t(Lang)].what==Do::Slide; }
    // Where he sits: under his hips, which way he looks and which way is up.
    struct Seat { double x,y,z,fx,fy,fz,ux,uy,uz; };
    Seat Sits() const { return Sits(mount,slide); }
    Seat Sits(int which,double far) const;               // on that one, and so far down its back
    double Pace() const;
    enum class Offer : uint8_t { Nothing, Mount, Climb, Melon, Stroke, Off, Down };
    Offer Near(const Game& g) const;                     // what E would do, standing where he stands
    bool Use(Game& g);                                   // the E key: true when it was for a dinosaur
    void Step(Game& g,const Control& c,double dt);
    void Show(Game& g,double dt);                        // once for every picture: the bones follow where they are
    void Drop(Game& g);                                  // off at once
    void Off() { on=None; mount=-1; }                    // he is somewhere else already
    void Horn(const Game& g);                            // he blows his horn or whistles: they answer
    // Against something big that stands there. `from`: where he comes from; out of it is always free.
    bool Solid(double x,double y,double z,double radius,double tall,const Pose* from=nullptr) const;

    bool awake=false;                                    // he is near enough for them to live
    // ---- The melon.
    struct Melon { bool flies=false; double x=0.,y=0.,z=0.,vx=0.,vy=0.,vz=0.,spin=0.,t=0.,took=1.; bool his=true; } melon;      // his: he threw it, not a friend
    double juice=0.; dino::V3 juiceAt;                   // seconds of it, and where
    int fed=0;
    double petting=0.; int pats=-1;                      // seconds that he strokes one, and which
    // ---- The eggs. Three; how warm each is, 0 to 1, and which are out.
    double warm=0.; int hatched=0; int hatching=-1; double crack=0.;
    double shake=0.; int due=0; double hopX=0.,hopY=0.;  // which one is next
    int Bits() const { int b=0; for(int i=0;i<Babies;i++) b|=(hatched>>i&1)<<i; return b; }
    std::string Pack() const { return std::to_string(Bits())+","+std::to_string(fed); }
    void Unpack(const std::string& s);
    // ---- The gate.
    double gate=0.; int opened=0;                        // 0 shut, 1 wide open
    double greet=0.;                                     // seconds that the pterosaurs still circle over the gate for him: once a visit
    static constexpr double GateHalf=5.2;
    // ---- What there is to hear and to see: a ring; `events` counts on.
    std::array<Event,32> ring; int events=0;
    void Tell(Say what,double x,double y,double z,double size=1.,int who=-1) { ring[size_t(events&31)]={what,x,y,z,size,who}; ++events; }
    // ---- For the tests.
    int rides=0,slides=0,mounts=0,races=0; double closest=99.;
    void Settle(double hour01);
    dino::At Nest(int i) const;
    void Wake() { awake=false; }
    double HeBeside(double x,double y) const { return Gap(all[size_t(pats)],x,y); }      // from the side of the one he strokes to a place

private:
    friend struct Beesten;
    struct Him { double x=0.,y=0.,z=0.,speed=0.,yaw=0.; bool foot=false,flies=false,car=false,swims=false; double size=.3; } him;
    struct Blob { double x,y,r,low,high; };
    std::vector<Blob> blobs;
    std::vector<dino::V3> trail; int trailAt=0; double trailLong=0.;      // where he walked: the little ones walk there too
    double clock=0.,raceOver=0.,nightly=0.,first=0.; bool metRex=false; double visit=0.,bowRest=0.; int beatAt=0;
    unsigned dice=20261222u;
    double Rand() { dice=dice*1664525u+1013904223u; return double(dice>>8)*(1./16777216.); }
    double Gap(const Beast& b,double x,double y) const;                    // from its side to a place
    bool Free(const Game& g,const Beast& b,double x,double y,double yaw) const;
    bool Walk(const Game& g,Beast& b,double x,double y,double pace,double near,double dt);
    void Stop(Beast& b,double dt);
    void Roam(const Game& g,Beast& b,double dt);
    void Tread(Game& g,Beast& b,int i,double dt);
    void Fly(const Game& g,Beast& b,int i,double dt);
    void Race(const Game& g,Beast& b,int i,double dt);
    void Tag(const Game& g,Beast& b,int i,double dt);
    void Trot(Game& g,const Control& c,Beast& b,double dt);
    void Tall(Game& g,const Control& c,Beast& b,double dt);
    void King(Game& g,Beast& b,double dt);
    void Eggs(Game& g,double dt);
    void Carry(Game& g);
    void Look(Beast& b,double share);
    void Framed(Game& g) const;                                           // what they do with him stays in the picture
    double Land(double x,double y) const;
};

// The picture while one of them carries him.
struct DinoView
{
    double x=0.,y=0.,z=0.,yaw=0.,pitch=0.,fov=78.;
    void Step(const Game& g,const Dinos& d,double dx,double dy,double dt,bool fresh);
private:
    double lookX=0.,lookY=0.,still=9.,way=0.,fx=0.,fy=0.,fz=0.,back=7.,rise=3.; int mode=-1; double blend=1.;
    double ax=0.,ay=0.,vx=0.,vy=0.;      // leaning out round a tree
    double swing=0.,tilt=-.2,firm=5.,beam=0.;
};
}
