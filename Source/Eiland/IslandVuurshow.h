#pragma once
#include <cstdint>
#include <string>
#include <vector>

// Fireworks without Unreal: what each kind is made of, and which one goes up when. IslandVuurwerk.cpp draws them, Tests/Vuurwerk.cpp checks
// them, and Tools/vuur/vonk.hlsl flies the sparks on the graphics card with the numbers that `Dress` writes down here.
namespace island::vuur
{
// Append only: the numbers are used in lists of test pictures.
enum class Soort : uint8_t {
    Peony, Chrysanthemum, Willow, Palm, Rings, Saturn, Crossette, Strobe, Crackle, Leaves, Horsetail, Double,      // big ones, up in the air
    Figure, Letter,                                                                                              // pictures, and letters of his name
    Comet, Mine, Candle, Fountain, Wheel, Curtain,                                                               // the way up, and what burns on the ground
    Glitter, Silver,                                                                                              // small sparkle for stars and presents; a silver one for by day
    Count
};
enum Picture : int { Heart, Star, Smile, Dino, Car, Moon, Crown, Rocket, Cat, Pictures, Letters=16 };             // rows of Tools/vuur/figuren.py
enum Dye : int { Gold, Red, Green, Blue, Pink, Cyan, White, Orange, Purple, Lime, Silver2, Amber, Dyes };
extern const float Colours[Dyes][3];
int LetterOf(char C);                                    // its number in the sheet, or -1 when there is none

struct Shell
{
    Soort kind=Soort::Peony;
    double born=0.;                                      // the moment of the bang (or when it is lit), in game seconds
    double x=0.,y=0.,z=0.;                               // where that is, metres
    double size=1.;                                      // 1 is a big one: 60 metres from the middle to the edge
    int one=Gold,two=White,picture=0;
    uint32_t seed=1;
    double ax=0.,ay=0.,az=1.;                            // the way it points; for a comet and a curtain from where to where
    double life=0.;                                      // of what burns on the ground: how long. 0: its own time
    double flash=1.;                                     // how bright the bang is
};
// Nine rows of four numbers for the material, and how many sparks it needs.
struct Row { float d[36]; int quads; double lasts, reach; };
Row Dress(const Shell& S,double windX,double windY,double floor,double share=1.,double bright=1.);
// The smoke that it leaves (Tools/vuur/rook.hlsl reads these rows). By day a shell can be made of coloured smoke: long soft arms.
enum class Haze : uint8_t { Cloud, Arms, Trail, Bank };      // what stays of a burst, coloured arms, the way a rocket went up, and a low bank over what burns on the ground
Row Smoke(const Shell& S,Haze how,double windX,double windY,double thick,uint32_t seed);

// ---- Shows
// `at`: when it leaves the ground, seconds into the show, from `from`; the shell bursts `climb` later. What burns on the ground has climb 0.
struct Cue { double at=0.; Shell shell; double fromX=0.,fromY=0.,fromZ=0., climb=0.; bool giant=false; };
enum class Stage : uint8_t { Town, Stadium, Harbour, Castle, Ship, Bell, Launch, Finish, Light, Beach, Eve, Bridge, Party, Together, Count };
struct Place { Stage stage=Stage::Town; double x=0.,y=0.,z=0.; double toX=0.,toY=0.; bool brief=false; double spread=1.; };      // where it is fired from, and where the public stands
struct Show { std::vector<Cue> cues; double length=0.; };                                                 // in the order in which they leave the ground
// The same place and seed give the same show. `name`: letters that light up at the end. `beat`: seconds of one beat of the music; every bang then falls on half a beat.
Show Plan(const Place& P,uint32_t seed,const std::string& name="",double beat=0.);
constexpr double Quick=.34;                             // seconds between two bright flashes: never more than three a second
constexpr double Out=250.;                              // so far out over the sea is what he fires from his beach
constexpr int Pool=60;                                  // as many can burn at once
// The tempo of a piece of music (Tools/vuur/maat.py): seconds of one beat, and where the first one lies. False: no such piece.
bool Tempo(const char* track,double& beat,double& first);
}
