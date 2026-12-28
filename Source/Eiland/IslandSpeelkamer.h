#pragma once

// His playroom. A track for toy cars lies on the floor of his room, and a doll's house stands beside it: whoever presses the button there sits in his own ride, as long as his hand,
// and the great track clicks itself together through his whole house. The road and the cars are in IslandRacebaan.h; here is what the game has to know of it: when he gets in, what
// carries him, where he gets out. While Busy() is true Game::Hauled() is true with it. Away from his house nothing in here runs.
// This is only the face of it, so that a change inside does not compile the whole game again: the inside is in IslandSpeelkamerIn.h, the pictures in IslandSpeelkamerShow.cpp.
#include <memory>

namespace island
{
class Game;
struct Control;
struct Pose;
namespace speelkamer { struct Kern; }

struct Speelkamer
{
    Speelkamer(); ~Speelkamer(); Speelkamer(const Speelkamer& s); Speelkamer& operator=(const Speelkamer& s); Speelkamer(Speelkamer&& s) noexcept; Speelkamer& operator=(Speelkamer&& s) noexcept;
    bool rijdt=false;                                      // he sits in a toy car
    int eigen=-1;                                          // the ride that he sat in last: that is his toy car
    std::unique_ptr<speelkamer::Kern> kern;                // made when he first comes near his house

    bool Busy() const { return rijdt; }
    bool Groot() const;                                    // the great track lies through his house now, or is on its way
    void Step(Game& g,const Control& c,double dt);         // a press counts once: whoever calls it more than once a picture lets go of `jump`
    bool Use(Game& g);                                     // E: true when it was for something in here
    void Drop(Game& g);                                    // at once beside the track again, on his feet
    void Off();                                            // the same, but whoever calls it puts him somewhere himself
    bool Solid(double x,double y,double z,double radius,double tall,const Pose* from=nullptr) const;      // the doll's house
};
}
