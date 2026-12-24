#pragma once
// The long adventure: the volcano from inside, the raft down the wildest river, wings from the summit, under water, climbing, the
// snowball; and the chain that ties them together. This is only the face of it, so that a change inside does not compile the whole game again:
// everything itself stands in IslandTochtKern.h. No engine.
#include <memory>

namespace island
{
class Game;
struct Control;
namespace tocht { struct Kern; }

struct Tocht
{
    Tocht(); ~Tocht(); Tocht(const Tocht& t); Tocht& operator=(const Tocht& t); Tocht(Tocht&& t) noexcept; Tocht& operator=(Tocht&& t) noexcept;
    bool Busy() const { return draagt; }                 // something of it carries him
    bool Use(Game& g);                                   // E; true: that was for us
    void Drop(Game& g);                                  // sets him down softly, wherever he is
    void Off();                                          // lets go of him without a word
    void Step(Game& g,const Control& c,double dt);
    double Floor(double x,double y,double z,double f) const;
    bool Solid(double x,double y,double z,double radius,double tall,const Pose* from=nullptr) const;      // from: where he stands now. Already in something (he came down on a rope, a cart stopped against him): only further in is shut
    tocht::Kern* operator->() { return kern.get(); }
    const tocht::Kern* operator->() const { return kern.get(); }
    tocht::Kern& operator*() { return *kern; }
    const tocht::Kern& operator*() const { return *kern; }
private:
    bool draagt=false;
    std::unique_ptr<tocht::Kern> kern;
};
}
