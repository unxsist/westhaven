#pragma once
// The three suits (workshop helden): Spinner runs up walls and swings on threads, Nachtuil glides on a cape and has a hook with a rope, IJzerpak stands
// still in the air. On the ground he is himself: everything works as always. Only in the air, against a wall and on the rope the suit moves him; then
// Busy() is true and Game::Hauled() with it. Without a suit nothing in here runs. This is only the face of it, so that a change inside does not compile
// the whole game again: everything itself stands in IslandHeldKern.h. No engine.
#include <memory>

namespace island
{
class Game;
struct Control;
struct Pose;

namespace held
{
struct Kern;
enum class Pak : unsigned char { Geen, Spinner, Nachtuil, IJzerpak };
constexpr int Pakken=3;
// What a suit asks of the camera (IslandView.cpp); how it gets there only the camera decides. Off: the ordinary picture behind him.
struct Lens {
    bool on=false;
    double yaw=0.,volgt=1.4,meest=.6;                      // the way it looks, how eagerly it comes round, and never faster than this (radians a second)
    double pitch=-.17,ver=7.5,hoog=1.3,wijd=80.;           // how far down, from how far, the height it looks at, the angle of the lens
    double ruk=1.6;                                        // and it gathers that speed no quicker (radians a second2)
    double traag=5.;                                       // up and down: how quickly it follows
    double nikt=1.4,nik=.24;                               // the angle down: how eagerly it comes, and never faster than this (radians a second)
    bool vangt=false;                                      // his thread or his cape catches him: he does not fall on down to the ground
    bool recht=false;                                      // straight behind him: at this speed it does not swing aside round what they pass
};
}

struct Heldpak
{
    Heldpak(); ~Heldpak(); Heldpak(const Heldpak& h); Heldpak& operator=(const Heldpak& h); Heldpak(Heldpak&& h) noexcept; Heldpak& operator=(Heldpak&& h) noexcept;
    held::Pak pak=held::Pak::Geen;                         // which suit he wears; it stays on in a ride, and is saved
    bool Busy() const { return draagt; }                   // the suit moves him now
    void Trek(Game& g,held::Pak welk);                     // on (two seconds), or with Geen off again
    void Keys(Game& g,Control& c);                         // once a picture, before everybody else: what the suit does with his buttons
    void Step(Game& g,const Control& c,double dt);
    void Drop(Game& g);                                    // lets go of him: he comes down softly where he is
    void Off();                                            // the same without a word, for whoever puts him somewhere else himself
    held::Lens Kijkt(const Game& g) const;
    held::Kern* operator->() { return kern.get(); }
    const held::Kern* operator->() const { return kern.get(); }
    held::Kern& Kern1();                                   // the same, made when he has none yet: for a net that his brother shot
private:
    bool draagt=false;
    std::unique_ptr<held::Kern> kern;                      // made with the first suit
};
}
