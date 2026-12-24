#pragma once
#include <array>

// "Tot morgen": when he stops for today. He stands in his garden in the evening with his dog. A little gnome hops from lamp to lamp and blows them out, one by one,
// on the notes of the lullaby; every light that goes out flies up and becomes a star, and together the stars are a heart above his house. The dog turns round three
// times and lies down, the gnome beside it. Then his own bed, his eyes close, and it is dark. A quarter of a minute; any key ends it at once. Nothing is asked of
// him and nothing is lost: what he did was saved before it began. Next time he wakes up in that bed (thuis: Slaap::Wake). No engine types: Tests/Morgen.cpp.
namespace island
{
class Game;
namespace regie { struct Scene; }
struct Morgen
{
    static constexpr int Lamps=13;
    static constexpr double Garden=9.6,Nods=15.2,Shuts=17.;      // seconds: till then in the garden, in bed, and in the dark with the words
    struct Lens { double x,y,z,yaw,pitch,fov; };
    double at=-1.; bool lies=false,skip=false; int side=0,cuts=0;           // cuts: another place, so the picture has to be made anew
    double x=0.,y=0.,z=0.,yaw=0.; bool found=false;                          // where the path of lamps begins, and towards the house
    bool On() const { return at>=0.; } bool Done() const { return On() && (skip || at>=Shuts); }
    bool Outside() const { return On() && at<Garden; }
    static double Out(int lamp);                                             // when that lamp goes out: the first line of Brahms, a lamp for each note
    static int Tone(int lamp);
    double Dark() const; double Words() const;                               // how dark the picture is, and how far "tot morgen" has come
    void Begin(Game& g,int side);                                            // side: 1 = his father's half: another bed, and a step aside
    void After(Game& g,double dt);                                           // behind every step of the game
    Lens View(const Game& g) const;
private:
    bool Search(const Game& g);
    void Draw(Game& g);
};
}
