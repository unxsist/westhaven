#pragma once

// What IslandDierenWild.cpp and IslandDierenKudde.cpp share: how quick each family is, how far apart they live, what the country is like.
#include "IslandDierenWild.h"
#include "IslandSim.h"
#if __has_include("IslandSites.h")
#include "IslandSites.h"
#endif
#if __has_include("IslandShape.h")
#include "IslandShape.h"
#define WILD_SHAPE 1
#endif
#include <algorithm>
#include <cmath>

namespace island::wildernis
{
using dino::V3;
using dino::Breed;
using Volk=Dieren::Wild::Volk;
inline constexpr double Pi=3.14159265358979;
#if __has_include("IslandSites.h")
inline void Plek(double& x,double& y) { const Waypoint q=New(x,y); x=q.x; y=q.y; }
#else
inline void Plek(double&,double&) {}
#endif
inline double Rond(double a) { while(a>Pi) a-=2.*Pi; while(a<-Pi) a+=2.*Pi; return a; }
inline double Glad(double a,double b,double rate,double dt) { return a+(b-a)*(1.-std::exp(-rate*dt)); }
inline double Toe(double a,double b,double most) { return a+std::clamp(b-a,-most,most); }
inline double Zacht(double x) { x=std::clamp(x,0.,1.); return x*x*(3.-2.*x); }

// One card for each family. cel: one home in every square that wide, kans: of so many of them; ver: they are at home when he is that near, zicht: and
// never closer than this where he looks. groot: also seen from the air. schuw: they go when he is loud. jongen: from this one on they are little.
// tam: how much trust a big one needs. nat: they may go through water.
struct Kaart { const char* naam; double cel,kans,ver,zicht; bool groot,schuw; int jongen; double tam; bool nat; };
inline constexpr Kaart Kaarten[Dieren::Wild::Volken]={
    {"vossen",300.,.75,110.,78.,false,true,1,.70,false},{"herten",420.,.80,170.,110.,true,true,4,.72,false},{"otters",260.,.80,110.,60.,false,false,9,.2,true},{"pinguins",320.,.80,150.,95.,false,false,8,.1,true},
    {"zebra's",460.,.85,260.,200.,true,false,5,.42,false},{"giraffen",480.,.80,300.,230.,true,false,2,.25,false},{"leeuwen",560.,.80,220.,150.,true,false,2,.50,false},{"stokstaartjes",300.,.85,100.,60.,false,false,5,.25,false},
    {"konijnen",240.,.75,90.,55.,false,true,4,.40,false},{"krokodillen",380.,.80,150.,80.,false,false,1,.2,true},{"apen",300.,.85,120.,70.,false,false,4,.08,false},{"olifanten",640.,.90,300.,230.,true,false,2,.40,true},
    {"eenden",260.,.80,110.,65.,false,false,1,.45,true},{"beren",560.,.75,170.,110.,false,false,1,.50,true},{"rendieren",480.,.85,250.,180.,true,false,4,.45,false},{"flamingo's",460.,.85,220.,150.,true,false,9,.5,true},{"wilde paarden",460.,.80,280.,210.,true,false,5,.42,false},
    {"zeehonden",380.,.85,150.,85.,false,false,4,.35,true}};
// How quick they are, metres a second: at ease, in play, and away; how fast they get going, how quick they turn, half their width.
struct Tred { double loopt,speelt,rent,trekt,draait,breed; };
inline constexpr Tred Oud[Dieren::Wild::Volken]={{.95,2.4,7.8,9.,4.2,.22},{1.15,3.2,12.5,9.,2.6,.40},{.8,2.6,3.6,6.,4.6,.20},{.42,.9,1.5,2.4,3.4,.24},
    {1.25,4.,15.,8.,2.4,.42},{1.3,3.2,10.,4.,1.5,.55},{1.05,3.4,11.,8.,2.6,.42},{.7,1.9,5.2,10.,6.,.12},{.6,2.4,8.,14.,7.,.12},{.5,1.1,3.,3.,1.8,.35},{.9,2.6,6.,10.,5.,.20},{1.15,2.6,6.5,3.,1.3,.95},{.36,.7,1.3,3.,4.,.13},{.95,2.6,8.,6.,2.6,.50},{1.2,3.6,14.,8.,2.4,.42},{.55,1.1,2.4,3.,3.,.18},{1.35,4.2,16.,8.,2.4,.45},{.62,1.1,1.7,3.4,2.0,.30}};
inline constexpr Tred Jong[Dieren::Wild::Volken]={{.75,2.7,5.8,9.,6.,.15},{1.1,4.2,11.5,10.,4.,.24},{.8,2.6,3.6,6.,4.6,.18},{.42,.9,1.5,2.4,3.4,.22},
    {1.2,4.4,14.5,10.,4.,.28},{1.3,4.,9.5,7.,2.8,.34},{.8,2.8,5.5,9.,6.,.18},{.7,2.,5.2,10.,6.,.09},{.6,2.6,7.6,14.,8.,.09},{.5,1.3,3.,4.,2.6,.2},{.9,2.8,6.2,11.,6.,.14},{1.1,3.4,6.8,6.,3.,.42},{.36,.9,1.7,5.,7.,.05},{.8,2.7,5.5,8.,5.,.22},{1.2,4.,13.5,9.,3.6,.30},{.55,1.1,2.4,3.,3.,.15},{1.25,4.4,15.,10.,4.,.28},{.50,.95,1.45,3.4,2.8,.18}};
inline const Tred& Treden(const Dieren::Wild::Wezen& w) { return w.jong?Jong[w.volk]:Oud[w.volk]; }

// What country is it: wood, open green, white, dry; and those of the new land. The new land knows it; on the old one it is worked out from what there is.
struct Streek { double bos=0.,wei=0.,wit=0.,dor=0.,savanne=0.,oerwoud=0.,moeras=0.,palm=0.,naald=0.,toendra=0.,bloesem=0.,steppe=0.; };
inline Streek Welk(const Game& g,double x,double y)
{
    Streek s; const double z=Terrain(x,y); s.wit=Snowfield(x,y,z); s.dor=std::max(Desert(x,y),Strand(x,y)); (void)g;
#ifdef WILD_SHAPE
    using shape::Biome; const auto part=[&](Biome b) { return double(shape::Part(b,x,y)); };
    s.naald=part(Biome::Pine)+part(Biome::Giants); s.toendra=part(Biome::Tundra); s.savanne=part(Biome::Savanna)+part(Biome::Steppe); s.oerwoud=part(Biome::Jungle); s.moeras=part(Biome::Swamp); s.palm=part(Biome::Palms); s.bloesem=part(Biome::Flowers); s.steppe=part(Biome::Steppe)+.8*part(Biome::Heath);
    s.bos=part(Biome::Wood)+s.naald; s.wei=part(Biome::Meadow)+part(Biome::Heath)+s.bloesem+.5*s.toendra; s.wit=std::max(s.wit,std::max(part(Biome::Snow),s.toendra*.6)); s.dor=std::max(s.dor,part(Biome::Desert)+part(Biome::Lava)+s.oerwoud+s.savanne+s.moeras*.5);
#else
    const double green=(1.-s.dor)*(z>1.5?1.:0.); const double n=.5+.5*std::sin(x*.0061+1.3*std::sin(y*.0043))*std::cos(y*.0057); s.bos=green*n; s.wei=green*(1.-.6*n);
    s.savanne=Desert(x,y); s.oerwoud=s.palm=s.moeras=Strand(x,y); s.naald=s.bos>.75?s.bos:0.; s.toendra=s.wit>.15 && s.wit<.7?.6:0.; s.bloesem=0.; s.steppe=s.wei;
#endif
    return s;
}
// Pack ice (noord::Floes) is ground as well, for whoever lives there: how high it lies, and is this it?
inline bool Ijs(const Game& g,double x,double y,double* high=nullptr)
{
#ifdef WILD_SHAPE
    if(Terrain(x,y)>-.3 || shape::SeabedAt(x,y)!=shape::Seabed::Ice) return false;
    const double f=g.Floor(x,y,1.3); if(f<.2 || f>1.25) return false; if(high) *high=f; return true;
#else
    (void)g; (void)x; (void)y; (void)high; return false;
#endif
}
inline double Grond(const Game& g,double x,double y) { double z=0.; return Ijs(g,x,y,&z)?z:Terrain(x,y); }
inline bool Droog(const Game& g,double x,double y,double wide=.45)
{
    if(double ijs=0.;Ijs(g,x,y,&ijs)) return !g.Obstructed(x,y,ijs+.1,wide,1.);
    const double z=Terrain(x,y); if(z<.35 || Reserved(x,y) || (g.herds.used && g.herds.used(x,y)) || std::abs(Surface(x,y)-z)>.35) return false;
    if(std::abs(Terrain(x+1.2,y)-z)>.95 || std::abs(Terrain(x,y+1.2)-z)>.95) return false;
    if(g.Pool(x,y,z+.12)) return false;                          // a stream or a tarn in the hills: that is on the land, not under it
    return !g.Obstructed(x,y,z+.1,wide,1.);
}
inline double Diep(const Game& g,double x,double y) { if(Ijs(g,x,y)) return 0.; const double z=Terrain(x,y); return g.Water(x,y,z+.12)-z; }
// Can it go there? Whoever does not mind getting wet may go through the water as well.
inline bool Kan(const Game& g,const Dieren::Wild::Wezen& w,double x,double y)
{
    if(w.waadt && Terrain(x,y)<=.35 && !Ijs(g,x,y)) return !g.Obstructed(x,y,std::max(Terrain(x,y),-.6)+.1,.3,1.);     // along the beach and through the water, behind the one he rides: they swim too
    if(w.inBeek && Terrain(x,y)>.35) return !g.Obstructed(x,y,Terrain(x,y)+.1,.3,1.);        // it fell into a stream: every way out is good
    if(!Kaarten[w.volk].nat || Ijs(g,x,y)) return Droog(g,x,y,.3);
    const double z=Terrain(x,y); if(z>.35 && Diep(g,x,y)<.05) return Droog(g,x,y,.3);
    return (w.volk!=int(Volk::Flamingo) || Diep(g,x,y)<.75) && !g.Obstructed(x,y,std::max(z,-.6)+.1,.3,1.);
}
// The car he sits in: half its length, and how high its roof is.
struct Wagen { double halfL,high; };
inline Wagen Zijn(const Game& g) { const Model& m=g.Ride(g.active); return {std::max(.7,m.length*.5),m.width>2.3?2.6:1.45}; }
// Which animal is the nth of that family?
struct Lid { Breed breed; double maat; bool jong; int bij; };
Lid Wie(int volk,int rol,double luck);
}
