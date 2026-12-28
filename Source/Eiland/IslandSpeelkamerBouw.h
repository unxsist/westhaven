#pragma once

// What the track is made of: every piece as points, corners and colours, for the real game and for a picture on a Linux PC (Tools/speelkamer/kijk.cpp). Smooth plastic with two cream
// edges that are as round as a finger, a key in the shape of a butterfly in every joint, slats in a loop so that one looks through it, posts that stand on whatever floor is under it.
// Our own shapes and colours. No engine: metres of the house, colours as they look on a screen.
#include "IslandRacebaan.h"
#include <array>
#include <cstdint>
#include <vector>

namespace island::speelkamer
{
enum Stof : uint8_t { Glans, Mat, Licht0, Licht1, Licht2, Lamp, Metaal, Stoffen };      // Licht0 to 2 light up one after the other: arrows that run along
struct Net { std::vector<float> p,n,u; std::vector<uint32_t> k; std::vector<uint32_t> h; int Punten() const { return int(k.size()); } };      // p, n three to a point, u two (metres), k 0xrrggbb, h the corners: front is where the point goes round to the right, as the engine wants it
struct Deel
{
    int stuk=-1; double op=0.;                              // out of which piece; when it comes out of the box, 0 to 1
    racebaan::V3 laag{1.e9,1.e9,1.e9},hoog{-1.e9,-1.e9,-1.e9}; double vloer=0.;      // its box, and the floor it stands on
    std::array<Net,size_t(Stoffen)> net;
    bool Leeg() const { for(const Net& n:net) if(!n.k.empty()) return false; return true; }
};
constexpr uint32_t Tinten[4]={0x12a5a0,0xffc21f,0x7b52d6,0xee4035};      // teal, yellow, violet, red: the colours of a piece by its number

std::vector<Deel> Bouw(const racebaan::Racebaan& b,const racebaan::Kamer& k);       // the road, piece by piece, with its posts
// Loose things that move, round their own middle: x ahead, y to the right, z up.
Deel Duwblok(); Deel Veer();                               // the block of the launcher that pushes him, its face at x 0; the spring behind it, one metre long from x 0 back to -1
Deel Schotel();                                            // the tray of a lift
Deel Huisje();                                             // the doll's house with its own little track, on its foot
std::vector<racebaan::Punt> HuisjeWeg();                   // where the little car drives round it
Deel Wagentje();                                           // that little car
}
