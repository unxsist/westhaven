#pragma once
// The rooms in which the toy track is tested: the real house out of the map that the game walks on (metres of the house, nothing else of the game linked), and floors with loose boxes.
#include "IslandRacebaan.h"
#include "IslandKleinKaart.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>
namespace racetest
{
namespace kaart
{
using namespace island::klein;
#include "IslandKleinKaart.inl"
}
using island::racebaan::V3;
struct Huis : island::racebaan::Kamer
{
    using Tile=island::klein::Tile; using Gap=island::klein::Gap;
    mutable std::vector<std::unique_ptr<Tile>> tegels{size_t(kaart::MapW*kaart::MapH)};
    const Gap* Kolom(double x,double y,int& n) const
    {
        constexpr int S=island::klein::Side; n=0; const int i=int(std::floor((x-kaart::MapX)*S)),j=int(std::floor((y-kaart::MapY)*S)); if(i<0 || j<0 || i>=kaart::MapW*S || j>=kaart::MapH*S) return nullptr;
        const size_t k=size_t(j/S*kaart::MapW+i/S); if(kaart::MapAt[k]==0xffffffffu) return nullptr;
        if(!tegels[k]) { tegels[k]=std::make_unique<Tile>(); island::klein::Unpack(reinterpret_cast<const uint8_t*>(kaart::MapBytes)+kaart::MapAt[k],*tegels[k]); }
        const Tile& t=*tegels[k]; const size_t at=size_t(j%S*S+i%S); n=int(t.first[at+1])-int(t.first[at]); return t.gaps.data()+t.first[at];
    }
    static double Laag(const Gap& g) { return g.floor==0?0.:island::klein::Deep+island::klein::Unit*g.floor; }
    static double Hoog(const Gap& g) { return g.roof==island::klein::Sky?1.e9:island::klein::Deep+island::klein::Unit*g.roof; }
    // In the garden there is a pool: a track goes over the water, not into it.
    bool Vrij(const V3& p) const override { if(p.z<-.02) return false; int n; const Gap* g=Kolom(p.x,p.y,n); if(!g) return p.z>0.; for(int i=0;i<n;i++) if(Laag(g[i])<=p.z && Hoog(g[i])>=p.z) return true; return false; }
    bool Zuil(const V3& p,double hoog) const override { if(p.z<-.02) return false; int n; const Gap* g=Kolom(p.x,p.y,n); if(!g) return p.z>0.; for(int i=0;i<n;i++) if(Laag(g[i])<=p.z && Hoog(g[i])>=p.z+hoog) return true; return false; }
    double Vloer(const V3& p) const override { int n; const Gap* g=Kolom(p.x,p.y,n); if(!g) return 0.; double z=-1.e9; for(int i=0;i<n;i++) if(Laag(g[i])<=p.z) z=std::max(z,Laag(g[i])); return std::max(-.02,z); }
    bool Binnen(const V3& p) const override { return p.x>-33. && p.x<45. && p.y>-33. && p.y<45. && p.z>-1. && p.z<20.; }
};
// A floor with a wall round it, and boxes: tables on legs, chests, shelves. Each a block that is solid.
struct Vloer1 : island::racebaan::Kamer
{
    struct Blok { double x0,x1,y0,y1,z0,z1; }; std::vector<Blok> blokken; double half=6.,hoog=4.;
    bool Vrij(const V3& p) const override { if(p.z<=0. || p.z>hoog || std::abs(p.x)>half || std::abs(p.y)>half) return false; for(const Blok& b:blokken) if(p.x>b.x0 && p.x<b.x1 && p.y>b.y0 && p.y<b.y1 && p.z>b.z0 && p.z<b.z1) return false; return true; }
    bool Zuil(const V3& p,double h) const override { if(p.z<=0. || p.z+h>hoog || std::abs(p.x)>half || std::abs(p.y)>half) return false; for(const Blok& b:blokken) if(p.x>b.x0 && p.x<b.x1 && p.y>b.y0 && p.y<b.y1 && p.z+h>b.z0 && p.z<b.z1) return false; return true; }
    double Vloer(const V3& p) const override { double z=p.z>=0.?0.:-1.e9; for(const Blok& b:blokken) if(p.x>b.x0 && p.x<b.x1 && p.y>b.y0 && p.y<b.y1 && b.z1<=p.z) z=std::max(z,b.z1); return z; }
    bool Binnen(const V3& p) const override { return std::abs(p.x)<half && std::abs(p.y)<half && p.z>-.1 && p.z<hoog; }
};
}
