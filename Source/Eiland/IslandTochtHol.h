#pragma once
// The volcano from inside: what is hollow there. Two tunnels, a cave behind the door, and the great hall under the crater with its lake of lava,
// the island in the middle, the ring round it and whoever sleeps there. Only numbers, no Terrain(): the land itself asks this (IslandShape.cpp),
// so do the rules (IslandTochtBerg.cpp), the models (Tools/tocht reads them through Tests/TochtMaat.cpp) and whoever draws it.
// Metres, +x east, +y south. Angles round the middle in radians, growing the way the map turns clockwise.
#include "IslandSites.h"
#include <array>
#include <cmath>
#include <vector>

namespace island { struct Waypoint; struct Block; }
// What others must leave free for the long adventure (IslandTochtBal.cpp).
namespace island::tocht
{
bool NaarBal(double x,double y);                                               // on the way he walks on the summit to the snowball: the fence of poles and ropes (IslandDorpPlek.inl) is open there
struct Vrijbaan { double x,y,z,koers,half,laag,hoog; };                        // the room that the snowball and the raft need, with the lens behind them: `half` to both sides, from laag to hoog above z
const std::vector<Vrijbaan>& Vrij();
void Boven(std::vector<Block>& walls);                                         // walls on the mountain end above the hall and the tunnels (IslandTochtBerg.cpp); how many it was: Tests/Reis.cpp counts
}
// Which doors stand open (the robots of Tests open them all before they begin). A door that no robot has finished behind stays shut: everything is there and can be seen, but nobody can get in and be stuck.
namespace island::tocht::open
{
inline bool Trein=true;              // the mine train through the hall
inline bool Zeekanon=true;           // the cannon in the last tree, that shoots into the strait
inline bool Schat=true;              // the gate of pearl, the treasure hall, the big jellyfish and the great bird
inline bool Rotstouw=true;           // the rope from the second to the third tree (five metres clear of the slope since the trees moved)
}
namespace island::tocht::hol
{
constexpr double Rad=.017453292519943295;
constexpr double Cx=at::vulkaan.X(3150.),Cy=at::vulkaan.Y(2500.);              // the middle of the crater, and of the hall
constexpr double Poort=224.*Rad;                                               // which way the door lies: towards the beach
constexpr double Vloer0=14.,Lava0=11.,Hoog0=110.;                              // the ring round the lake, the lava, and how high the vault is above the ring
constexpr double PoortR=508.,VoorR=474.,VoorHalf=16.,VoorZ=5.;                 // the door, the cave behind it
constexpr double SchijfR=4.2,SchijfZ=14.9;                                     // the round stone in the middle: the lift
constexpr double PijpR=7.,KraterZ=242.;                                        // the chimney, and how high the lava in the crater stands
// The treasure hall under the sunken city: dry, shut on all sides. SchatN is the end nearest to the city, SchatZ_ its middle.
constexpr double SchatX=1829.,SchatN=2262.,SchatZ_=2232.,SchatVloer=-46.;
inline bool Droog(double x,double y,double z) { return y<SchatN && y>2195. && x>SchatX-32. && x<SchatX+32. && z<SchatVloer+17.5 && z>SchatVloer-3.; }      // in the hall of the treasure there is air, deep under the sea floor
// From the gate of pearl on the sea floor a shaft goes down to it, wide enough for the bubble: y, floor, half the width, how high (GROT in Tools/tocht/stad.py is the same list).
struct Trede { double y,z,half,high; };
constexpr std::array<Trede,9> Schacht{{{SchatN+16.,-25.6,2.9,5.6},{SchatN+7.,-25.7,2.9,5.6},{SchatN+1.,-31.,2.9,7.},{SchatN-5.,-40.5,3.2,8.2},{SchatN-10.,SchatVloer,5.5,9.},{SchatN-15.,SchatVloer,12.5,12.},{SchatZ_,SchatVloer,14.5,13.5},{SchatZ_-15.,SchatVloer,12.5,12.},{SchatZ_-25.,SchatVloer,3.6,6.}}};
constexpr double KegelR=22.,KegelTop=251.6;                                    // the little cone in the crater lake with the mouth of the chimney in it

struct Plat { double x,y; };
inline double Zacht(double t) { t=t<0.?0.:t>1.?1.:t; return t*t*(3.-2.*t); }
inline double Rond(double a) { return a-6.283185307179586*std::floor(a/6.283185307179586+.5); }
// Before the door one counts in r (metres from the middle) and w (to the right of whoever walks in).
inline Plat Voor(double r,double w) { const double c=std::cos(Poort),s=std::sin(Poort); return {Cx+c*r+s*w,Cy+s*r-c*w}; }
inline Plat Pool(double r,double hoek) { return {Cx+std::cos(hoek)*r,Cy+std::sin(hoek)*r}; }

inline double Wand(double h) { return 81.+1.6*std::sin(3.*h+.7)+1.1*std::sin(7.*h+2.1); }                  // the wall of the hall
inline double Oever(double h) { const double q=Rond(h-100.*Rad)/(15.*Rad); return 50.+1.2*std::sin(4.*h)+.6*std::sin(9.*h+1.)+17.*std::exp(-q*q); }      // the outer shore of the lake; at 100 degrees a bay where the curtain of lava falls
inline double Eiland(double h) { return 14.+.7*std::sin(5.*h)+.4*std::sin(8.*h+2.); }
constexpr double BrugBreed=2.3;                                                // half the stone bridge from the ring to the island
inline bool OpBrug(double r,double w,double& z) { if(std::abs(w)>BrugBreed || r<12.5 || r>52.5) return false; const double t=(r-12.5)/40.; z=Vloer0+.35+3.1*4.*t*(1.-t)*(1.-.0*w); return true; }
// The floor of the hall: the ring, the lava (it carries), the island, the bridge.
inline double Vloer(double x,double y)
{
    const double dx=x-Cx,dy=y-Cy,r=std::hypot(dx,dy),h=std::atan2(dy,dx),o=Oever(h),e=Eiland(h);
    const double w=dx*std::sin(Poort)-dy*std::cos(Poort),u=dx*std::cos(Poort)+dy*std::sin(Poort);
    double z=Lava0;
    if(r<=e+1.5) z=std::max(z,Vloer0+.45-4.2*Zacht((r-e+1.6)/3.1)); else if(r>=o-1.5) z=std::max(z,Vloer0-3.8*Zacht((o+1.7-r)/3.2)+.045*std::max(0.,r-o-4.)*(u>0.?Zacht((std::abs(w)-6.)/8.):1.));      // level before the mouth of the tunnel
    if(double b;OpBrug(u,w,b)) z=std::max(z,b);
    return z;
}
inline bool InLava(double x,double y) { return Vloer(x,y)<Lava0+.02; }
// High in the crater: the lava lake there (it carries, and springs like the one below) and the cone in the middle, that one can walk up. In the mouth itself there is no floor.
// In the north a pass leads through the rim, with ground six metres below the lake: there the lava runs out in a tongue, and whoever comes walking in hops up along it. (Everywhere else the rock is higher.)
constexpr double MeerR=62.,TongR=84.;
inline bool InKrater(double x,double y) { const double r=std::hypot(x-Cx,y-Cy); return r>KegelR-1.6 && r<TongR; }
inline double KraterVloer(double r) { return r<6.9?-1.e9:r<8.2?KegelTop-.25*(8.2-r):r<KegelR?KraterZ+.35+(KegelTop-KraterZ-.35)*(.72*(KegelR-r)/(KegelR-8.2)+.28*Zacht((KegelR-r)/(KegelR-8.2))):r<MeerR?KraterZ+.35:r<TongR?KraterZ+.35-.42*(r-MeerR):-1.e9; }
inline double Gewelf(double part) { const double p=part<0.?0.:part>1.?1.:part; return Vloer0+Hoog0*(.36+.64*std::sqrt(1.-p*p)); }       // how high the vault is, as a part of the way to the wall
struct Gat { double room,floor,top,side; };                                    // as in IslandShape.cpp: room is how far the wall still is, above zero inside
inline bool Hal(double x,double y,Gat& g)
{
    const double dx=x-Cx,dy=y-Cy,r=std::hypot(dx,dy); if(r>100.) return false;
    const double R=Wand(std::atan2(dy,dx)); g.room=R-r; g.side=r; g.floor=Vloer(x,y); g.top=Gewelf(r/R); return true;
}

// ---- The two tunnels and the cave behind the door: middle line, half the width, how high.
struct Knik { double r,w,z,half,high; };
constexpr std::array<Knik,14> Gang{{                                           // from the door through the cave straight to the hall: one walks beside the rails
    {510.,0.,4.6,4.8,9.5},{502.,0.,4.8,5.0,9.5},{493.,0.,5.,7.5,11.},{486.,0.,5.,13.,14.},{474.,0.,5.,16.,15.5},{464.,-1.,5.,12.5,13.},{456.,-5.6,5.1,5.4,8.},{446.,-6.2,5.3,4.3,6.6},
    {400.,-5.4,6.2,4.3,6.6},{320.,-4.,8.2,4.3,6.6},{240.,-2.4,10.2,4.3,6.6},{160.,-.6,12.2,4.4,6.8},{100.,1.,13.7,4.8,7.4},{78.,1.5,14.,5.6,8.4}}};
constexpr std::array<Knik,8> Klim{{                                            // up to where the train comes into the hall
    {470.,11.2,5.,3.4,5.6},{456.,12.,5.5,3.2,5.4},{420.,14.,9.6,3.2,5.4},{340.,18.2,23.,3.2,5.4},{250.,23.,38.6,3.2,5.4},{160.,27.8,52.,3.2,5.4},{110.,30.5,57.,3.4,5.8},{72.,32.6,58.,4.6,7.4}}};

// ---- The rails: one round trip. Built once, a point every metre: x, y, z, lean.
constexpr int MaxSpoor=2000;
struct Rondbaan { float p[MaxSpoor][4]; int n=0; double hal=0.,klim0=0.,klim1=0.,zaal0=0.,gordijn=0.,kop=0.,uit=0.; };       // metres along it: the halt in the hall, the chain, where the hall begins, the curtain of lava, her head, where the tunnel out begins
const Rondbaan& Rails();

// ---- Grandmother Dragon: she lies along the ring, her nose towards the halt. `u` metres from her nose.
constexpr double DraakLang=160.,DraakR=61.5,DraakH0=257.*Rad;
inline double DraakHoek(double u) { return DraakH0+u/DraakR; }
struct Dik { double u,half,hoog; };
constexpr std::array<Dik,17> Lijf{{{0.,1.5,2.2},{4.,2.6,3.5},{8.,3.5,5.2},{12.,4.3,6.6},{16.,3.6,5.6},{22.,3.0,4.8},{32.,3.4,5.2},{42.,5.2,7.6},{52.,6.4,9.4},{64.,6.8,10.},{76.,6.5,9.2},{86.,6.2,8.2},{98.,4.6,6.},{115.,3.2,4.2},{135.,1.9,2.6},{152.,.9,1.2},{160.,.3,.4}}};
void Omvang(double u,double& half,double& hoog);
bool OpDraak(double x,double y,double ruim,double& z,double& u,double& opzij);     // on or beside her: how high her skin is there above the sea
}
