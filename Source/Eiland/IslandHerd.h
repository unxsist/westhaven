#pragma once

// The beasts in the fields: cows, sheep, horses, hens and ducks. They notice him: cows look up and step aside for a car, sheep
// run together in front of him and his dog, hens scatter and come back, horses trot along with whoever drives past, and whoever
// stands still for a while gets a visitor who sniffs at him. Nobody is ever hit: they see a car coming two seconds before it is
// there. They keep to their own meadow: never through a wall, on a road or in the water.
//
// No engine types. Only what is near him thinks; the rest stands where it stood. IslandFolk.cpp puts the beasts in here that the
// builder has set out, and draws them where they are. Metres, seconds, radians.
#include <cstdint>
#include <functional>
#include <vector>

namespace island
{
class Game;

struct Herds
{
    enum class Kind : uint8_t { Cow, Sheep, Horse, Hen, Duck, Count };
    enum class Clip : uint8_t { Stand, Walk, Run, Graze };
    struct Beast {
        Kind kind=Kind::Cow;
        double homeX=0.,homeY=0.,lift=0.;      // its own spot, and how high it stands above the land there
        double x=0.,y=0.,z=0.,yaw=0.,speed=0.;
        bool lies=false, up=false;             // one that lies down, and whether it is on its feet now
        Clip clip=Clip::Graze; double pace=0.; // what it does, and metres a second over the ground
        double luck=0.;
        int flock=-1;
        // Its own thoughts.
        double goX=0.,goY=0.,rest=0.,fright=0.,dirX=1.,dirY=0.,run=0.,look=0.,met=0.,rise=0.;
        bool going=false, guest=false;
    };
    struct Flock {
        Kind kind=Kind::Cow;
        int first=0,count=0;
        double x=0.,y=0.,halfX=0.,halfY=0.;    // their meadow
        bool awake=false, alarm=false;
        int8_t led=-1;                         // playing together: the game of that friend thinks for them (IslandSamenBeest.h)
        double curious=0.;
        int visitor=-1;
        int wide=0,high=0; std::vector<uint8_t> shut;       // squares of two metres where they do not go
    };
    // Where the herds of the farms graze: a few near the first town, and then one after the other in the green meadows along the country roads,
    // never two within sight of each other. The builder sets them out by this list (IslandCrowd.inl), and so do the tests (Tests/Meadows.h).
    struct Field { double x,y; Kind kind; int count; };
    static const std::vector<Field>& Fields();
    std::vector<Beast> all;
    std::vector<Flock> flocks;
    std::function<bool(double,double)> used;                // a road, a house, a tree: the builder knows; without it only the walls and the land count

    // First everybody is put in, then Gather makes flocks and meadows of them. `all` is put in order there: `who` keeps track.
    int Add(Kind kind,double x,double y,double z,double yaw,bool lies,double luck);
    void Gather(const Game& g);
    void Step(Game& g,double dt);
    // A beast of this sort near a place, for the dog: an index, or -1.
    int Close(double x,double y,double within,unsigned kinds) const;
    static double HalfLong(Kind kind);
    static double HalfWide(Kind kind);

    // The last one that said something: a new number is a new voice.
    int cries=0; Kind cried=Kind::Cow; double criedX=0.,criedY=0.;
    int dodged=0, pushed=0;                                 // for the test: stepped aside, and had to be pushed aside
private:
    bool Shut(const Flock& f,double x,double y) const;
    void Cry(const Beast& b);
    double quiet=0.,still=0.,hisX=0.,hisY=0.,wake=0.;
};
}
