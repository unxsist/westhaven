#pragma once

// One sip and he is as small as a mouse, another and he is as big as a tower. The island stays as it is; HE changes. One number does it all: `size`,
// 1 as always. While it is anything else (or on its way) this module moves him, on every size with the same rules: it reckons in his own metres
// (the world divided by his size), so a step, a jump and the arm of the camera are always in proportion. With size 1 nothing in here runs, and nobody
// else's numbers change: everybody keeps asking Game::Player(), and Game::Hauled() says that something carries him.
// Plain arithmetic, no engine. The pictures are in IslandKleinShow.cpp, the map on mouse height of his house is baked by Tools/klein.
#include <memory>

namespace island
{
class Game;
struct Control;
struct Pose;
struct Pet;
class RoadNetwork;

namespace klein { struct Wereld; enum class Fles : unsigned char { Klein, Groot, Gewoon }; }       // blue with a mouse, red with a tower, green with himself

// All that the game itself has to know of it. What goes on in there is in IslandKleinIn.h: only who draws it or tests it reads that.
struct Klein
{
    double size=1.;                                        // THE number
    double doel=1.;                                        // where it goes
    bool on=false;                                         // another size than always, or on the way to it or back
    int wissels=0;                                         // how many changes so far, begun and ended: the pictures and the sounds listen to it
    unsigned knopen=0; double rondje=0.;                   // what is kept: the golden buttons he found, and his best race through the house in seconds
    std::shared_ptr<klein::Wereld> in;                     // made at the first sip

    bool Busy() const { return on; }
    bool Muisje() const { return on && doel<.5; }
    bool Reus() const { return on && doel>2.; }
    void Step(Game& g,const Control& c,double dt);
    bool Use(Game& g);                                     // E: true when it was for something in here
    void Drink(Game& g,klein::Fles soort);
    bool Hond(Game& g,Pet& dog,double dt);                 // his dog, while he is a mouse: true when it is ours to move
    // The feet of a giant: whoever or whatever would be drawn under them is drawn beside them. `ver`: from how far it begins to make way (0: only then).
    // True when it was moved. While he is no giant nothing changes and it costs one comparison.
    bool Wijk(const Game& g,double& x,double& y,double z,double half,double ver) const { return size>1.5 && Opzij(g,x,y,z,half,ver); }
    double Voet() const { return size>1.5?(size-1.)/11.:0.; }      // 0 to 1: how much of a giant he is
    bool Draagt(int car) const;                            // this car of the traffic rides along in his hand: whoever sits in it stays in
    void Weg(const Game& g,RoadNetwork& roads) const;      // the traffic sees two big feet
    void Drop(Game& g);                                    // at once himself again, on a good place: whatever needs his own size calls this first
    bool Opzij(const Game& g,double& x,double& y,double z,double half,double ver) const;
    double Van(int friend1) const;                         // how big a friend is there: 1 as always
    void Off() { size=doel=1.; if(on) ++wissels; on=false; }       // the same, but whoever calls it puts him somewhere himself
};
}
