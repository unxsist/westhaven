#include "IslandSim.h"
#include "IslandCrash.h"
#include "IslandKleinIn.h"
#include "IslandKleinKaart.h"
#include "IslandThuisRules.h"
#include <algorithm>
#include <cmath>
#include <memory>

// Tiny and gigantic: his size, how he moves on it, and how it changes. See IslandKlein.h.
namespace island
{
namespace klein
{
namespace
{
#include "IslandKleinKaart.inl"
constexpr double Pi2=3.14159265358979323846;
double Zacht(double k) { k=std::clamp(k,0.,1.); return k*k*(3.-2.*k); }

// The tiles that somebody came near. One is some twenty kilobytes; the whole house is far more than is ever needed at once.
struct Lade {
    std::vector<std::unique_ptr<Tile>> tiles; std::vector<uint32_t> last; uint32_t clock=0; int full=0;
    const Tile* Get(int tx,int ty) {
        const size_t k=size_t(ty*MapW+tx); if(MapAt[k]==0xffffffffu) return nullptr;
        if(tiles.empty()) { tiles.resize(size_t(MapW*MapH)); last.resize(tiles.size()); }
        last[k]=++clock;
        if(!tiles[k]) {
            if(full>=360) { size_t old=0; uint32_t least=~0u; for(size_t i=0;i<tiles.size();i++) if(tiles[i] && last[i]<least) { least=last[i]; old=i; } tiles[old].reset(); --full; }
            tiles[k]=std::make_unique<Tile>(); Unpack(reinterpret_cast<const uint8_t*>(MapBytes)+MapAt[k],*tiles[k]); ++full;
        }
        return tiles[k].get();
    }
};
Lade& Laden() { static Lade l; return l; }
struct Kolom { const Gap* gap=nullptr; int n=0; bool kaal=false; };
Kolom Column1(int i,int j)
{
    Kolom k; if(i<0 || j<0 || i>=MapW*Side || j>=MapH*Side) return k;
    const Tile* t=Laden().Get(i/Side,j/Side); static constexpr Gap Bare{0,Sky};
    if(!t) { k.gap=&Bare; k.n=1; k.kaal=true; return k; }
    const size_t at=size_t((j%Side)*Side+i%Side); k.gap=t->gaps.data()+t->first[at]; k.n=int(t->first[at+1])-int(t->first[at]); return k;
}
int Index(double local,double from) { return int(std::floor((local-from)*Side)); }
// A height out of the map, in the world. The ground is the ground of the game, and nothing under the open sky lies below it (but a pool does).
double Hoogte(const Gap& g,double x,double y,bool top)
{
    if(top) return g.roof==Sky?1.e9:HomeZ+Deep+Unit*g.roof;
    if(g.floor==0) return Terrain(x,y);
    return HomeZ+Deep+Unit*g.floor;
}
}

P3 Plek::Echt() const { return thuis?P3{HomeX+x,HomeY+y,HomeZ+z}:P3{x,y,z}; }
RuweKaart1 RuweKaart() { return {MapX,MapY,MapW,MapH,MapAt,reinterpret_cast<const uint8_t*>(MapBytes)}; }
bool OpKaart(double x,double y) { const int i=Index(x-HomeX,MapX),j=Index(y-HomeY,MapY); return i>=0 && j>=0 && i<MapW*Side && j<MapH*Side; }

Ruimte1 Kijk(double x,double y,double z,double stap,double hoog)
{
    Ruimte1 r; const Kolom k=Column1(Index(x-HomeX,MapX),Index(y-HomeY,MapY));
    for(int n=0;n<k.n;n++) {
        const double low=Hoogte(k.gap[n],x,y,false),top=Hoogte(k.gap[n],x,y,true);
        if(low>z+stap) { if(top-low>=hoog) { r.rand=std::min(r.rand,low); break; } continue; }
        if(top-std::max(low,z)>=hoog && top-low>=hoog) { r.floor=low; r.roof=top; r.open=true; }
    }
    return r;
}

bool Lucht(double x,double y,double z)
{
    const Kolom k=Column1(Index(x-HomeX,MapX),Index(y-HomeY,MapY));
    for(int n=0;n<k.n;n++) if(Hoogte(k.gap[n],x,y,false)<=z && Hoogte(k.gap[n],x,y,true)>=z) return true;
    return false;
}

// Where the bottles stand. The first three on the table in the middle of his kitchen; the others are for whoever looks well.
const std::vector<Drank>& Dranken()
{
    static const std::vector<Drank> all={
        {{"keuken-blauw",3.05,-14.85,.935,true},Fles::Klein,1.},{{"keuken-groen",3.4,-14.85,.935,true},Fles::Gewoon,1.},{{"keuken-rood",3.75,-14.85,.935,true},Fles::Groot,1.},
        {{"gazon-blauw",-20.3,16.5,.02,true},Fles::Klein,1.},{{"gazon-groen",-20.65,16.4,.02,true},Fles::Gewoon,1.},{{"gazon-rood",-21.0,16.5,.02,true},Fles::Groot,1.},
        // His own room, beside the race; and one in the nook behind the stairs.
        {{"kamer-blauw",8.75,13.6,5.02,true},Fles::Klein,1.},{{"kamer-groen",8.35,13.7,5.02,true},Fles::Gewoon,1.},
        {{"hal-blauw",-11.55,6.75,.02,true},Fles::Klein,1.},{{"hal-groen",-11.55,6.4,.02,true},Fles::Gewoon,1.},
        // Where a giant has something to do: the ship at the quay, the ball of the stadium, the top of the mountain, the beach, the lighthouse.
        {{"kade",QuayEdge+14.,LinerY-20.,.0,false},Fles::Groot,1.},{{"stadion",Stadion::CageX+9.,Stadion::CageY+5.,.0,false},Fles::Groot,1.},{{"bergtop",SummitX+6.,SummitY+7.,.0,false},Fles::Groot,1.},
        {{"strand",BeachX+6.,BeachY+8.,.0,false},Fles::Groot,1.},{{"vuurtoren",LightX+22.,LightY+9.,.0,false},Fles::Groot,1.},
    };
    static const std::vector<Drank> staand=[] { std::vector<Drank> a=all; for(Drank& d:a) if(Plek& w=d.waar;!w.thuis) {
        // On dry and level ground: the land may be drawn anew, and then the bottle looks for the nearest place.
        const auto goed=[](double x,double y) { const double z=Terrain(x,y); return z>1. && std::abs(Terrain(x+1.5,y)-z)<.5 && std::abs(Terrain(x,y+1.5)-z)<.5 && std::abs(Surface(x,y)-z)<.6; };
        const double x0=w.x,y0=w.y; for(double r=0.;r<40. && !goed(w.x,w.y);r+=.25) { w.x=x0+r*std::cos(r*4.); w.y=y0+r*std::sin(r*4.); }
        w.z=Surface(w.x,w.y);
    } return a; }();
    return staand;
}
int Flessen(const Game& g) { return int(Dranken().size())+(g.klein.on && g.klein.in && g.klein.in->heeft); }
const Drank& Fles1(const Game& g,int i) { const auto& all=Dranken(); return i<int(all.size())?all[size_t(i)]:g.klein.in->mee; }

double Tempo(double maat) { return std::clamp(std::pow(std::max(.01,maat),-.19),.6,1.25); }

// How high the water stands: the sea, a river, a pool. For a mouse the bath of his house is a lake (that one comes with its boat).
double Water(const Game& g,double x,double y)
{
    for(const Basin& b:g.basins) if(std::abs(x-b.x)<b.halfX && std::abs(y-b.y)<b.halfY) return b.level;
    if(g.klein.size<.5) if(const double bad=Bad(x,y);bad>-1.e8) return bad;
    return Terrain(x,y)<0.?0.:-1.e9;
}

Voel Feel(const Game& g,double x,double y,double z,double maat) { return FeelAls(g,x,y,z,{Breed*maat,Stap*maat,Hoog*maat,maat}); }
Voel FeelAls(const Game& g,double x,double y,double z,const Vorm1& vorm)
{
    Voel v; const double r=vorm.r,stap=vorm.stap,hoog=vorm.hoog,maat=vorm.maat;
    const auto weg=[&](double px,double py,double extra) {           // out of what is nearest at (px, py)
        double nx=x-px,ny=y-py; const double d=std::hypot(nx,ny); if(d>=r && extra<=0.) return;
        ++v.dicht; const double deep=r-d+extra; if(deep<=v.deep) return;
        if(d>1.e-9) { nx/=d; ny/=d; } else { nx=1.; ny=0.; } v.deep=deep; v.nx=nx; v.ny=ny;
    };
    if(maat<.5 && OpKaart(x,y)) {
        const double lx=x-HomeX,ly=y-HomeY,cell=1./Side;
        const int i0=Index(lx-r,MapX),i1=Index(lx+r,MapX),j0=Index(ly-r,MapY),j1=Index(ly+r,MapY);
        for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) {
            const double ax=HomeX+MapX+i*cell,ay=HomeY+MapY+j*cell,px=std::clamp(x,ax,ax+cell),py=std::clamp(y,ay,ay+cell),d=std::hypot(x-px,y-py);
            if(d>=r) continue;
            const Ruimte1 k=Kijk(ax+cell*.5,ay+cell*.5,z,stap,hoog);
            if(!k.open) {
                v.rand=std::min(v.rand,k.rand);
                if(d>1.e-9) weg(px,py,0.);
                else { ++v.dicht; const double cx=x-ax-cell*.5,cy=y-ay-cell*.5,far=std::max(1.e-9,std::hypot(cx,cy)); if(r+cell*.5>v.deep) { v.deep=r+cell*.5; v.nx=cx/far; v.ny=cy/far; } }
                continue;
            }
            if(d<r*.62) { v.floor=std::max(v.floor,k.floor); v.roof=std::min(v.roof,k.roof); }
        }
        if(v.floor<-1.e8) { const Ruimte1 k=Kijk(x,y,z,stap,hoog); if(k.open) { v.floor=k.floor; v.roof=k.roof; } }
    } else {
        // Out of his house, and on every larger size: the ground, and the walls of the island. A giant steps over a fence and does not feel a lamp post.
        const double ground=Terrain(x,y),deck=Surface(x,y);
        v.floor=ground; if(deck>ground+.05) { if(deck<=z+stap) v.floor=deck; else if(maat<4. || deck-ground<1.5) { if(deck>z+hoog*.9) v.roof=std::min(v.roof,deck-.8); else if(maat<4.) v.floor=deck; } }
        const double thin=maat>2.?.075*maat:0.;
        g.crash.Walls(g.walls).Near(x,y,r,[&](int n) {
            const Block& b=g.walls[size_t(n)];
            if(b.top<=z+1.e-6-stap*40. || b.low>=z+hoog) { if(b.low>=z+hoog && b.Touches(x,y,r*.6)) v.roof=std::min(v.roof,b.low); return; }
            if(maat>2. && (b.firm || std::min(b.halfX,b.halfY)<thin || Voyage::Round(b.x,b.y,0.))) return;      // the ship at her berth gives way: see Reus::Romp
            if(!b.Touches(x,y,r)) return;
            if(b.top<=z+stap) { if(b.Touches(x,y,r*.45)) v.floor=std::max(v.floor,b.top); return; }
            v.rand=std::min(v.rand,b.top);
            double px,py; b.Nearest(x,y,px,py);
            if(std::hypot(x-px,y-py)>1.e-9) { weg(px,py,0.); return; }
            // His middle is in it: out over the nearest side.
            double u,w; b.Own(x,y,u,w); const double au=b.halfX-std::abs(u),aw=b.halfY-std::abs(w),deep=std::min(au,aw)+r; ++v.dicht; if(deep<=v.deep) return;
            const double ox=au<aw?(u<0.?-1.:1.):0.,oy=au<aw?0.:(w<0.?-1.:1.); v.deep=deep; v.nx=ox*b.turn.c-oy*b.turn.s; v.ny=ox*b.turn.s+oy*b.turn.c;
        });
        // Who sits on a terrace stays there: he puts his feet beside it.
        if(maat>2. && g.klein.in) for(const P3& s:g.klein.in->reus.stil) if(std::abs(s.z-z)<5. && std::hypot(x-s.x,y-s.y)<r+1.) weg(s.x,s.y,1.);
        if(maat<2.) g.crash.Posts(x,y,r,[&](int,const Frail& f) { Block b{}; if(!Crash::Upright(f,b) || b.top<=z+stap || b.low>=z+hoog || !b.Touches(x,y,r)) return; double px,py; b.Nearest(x,y,px,py); weg(px,py,0.); });
    }
    return v;
}

bool Staat(const Game& g,double x,double y,double z,double maat,double& floor)
{
    const Voel v=Feel(g,x,y,z,maat); floor=v.floor;
    if(v.deep>.02*maat || v.floor<-1.e8 || v.roof-v.floor<Hoog*maat) return false;
    if(maat>.5 && maat<2.) { floor=g.Floor(x,y,z); return std::abs(floor-z)<1.3 && !g.Obstructed(x,y,floor+.05,.34) && g.Roof(x,y,floor)-floor>1.7; }
    return std::abs(v.floor-z)<(maat>2.?9.:.4);
}

P3 Zoek(const Game& g,const P3& om,double maat,bool buiten)
{
    // Outwards from where he is, ring by ring. For a giant: open air, a gentle slope, and water no deeper than his knees.
    const double ring=maat>2.?4.:.12; double floor=0.;
    for(int n=0;n<(maat>2.?60:40);n++) {
        const int many=n?std::min(48,6+n*4):1; const double far=n*ring;
        for(int k=0;k<many;k++) {
            const double a=2.*Pi2*(k+.5*(n&1))/many,x=om.x+far*std::cos(a),y=om.y+far*std::sin(a);
            const double z=maat>2.?std::max(Surface(x,y),-3.):om.z+(maat>.5?.3:0.);
            if(maat>2. && (Terrain(x,y)<-4. || Terrain(x,y)>om.z+30.)) continue;
            if(!Staat(g,x,y,z,maat,floor)) continue;
            if(buiten) { bool vrij=true; for(int q=0;q<8 && vrij;q++) { const double b=q*Pi2/4.,u=x+1.7*Breed*maat*std::cos(b),w=y+1.7*Breed*maat*std::sin(b); vrij=Feel(g,u,w,floor,maat).deep<=.01; } if(!vrij) continue; }
            return {x,y,floor};
        }
    }
    return om;
}

// ---- The change ---------------------------------------------------------------------------------------------------------------------
// Whoever becomes himself again in the sea lies on the water and swims, he does not stand on its floor.
static P3 Opduiken(P3 q) { if(Terrain(q.x,q.y)<-1.6 && q.z<-1.2) q.z=-1.; return q; }
static bool Diep(const Pose& p) { return Terrain(p.x,p.y)<-1.6 && p.z>-1.3 && p.z<-.7; }

void Wereld::Begin(Game& g,double naar)
{
    Klein& k=g.klein; Pose& p=g.fleet[Foot]; const bool was=k.on;
    wissel=Wissel{}; wissel.bezig=true; wissel.van=k.size; wissel.naar=naar; wissel.uit={p.x,p.y,p.z}; wissel.in=wissel.uit; wissel.yaw=p.yaw;
    if(naar>2.) {
        wissel.in=Zoek(g,{p.x,p.y,std::max(0.,p.z)},naar,true);
        // From inside a house: three hiccups, and with the fourth he stands outside.
        const double far=std::hypot(wissel.in.x-p.x,wissel.in.y-p.y); wissel.knip=far>6. || g.Roof(p.x,p.y,p.z)<1.e8; wissel.duur=wissel.knip?4.2:3.4;
    } else if(naar>.5) { wissel.in=Opduiken(Zoek(g,wissel.uit,1.,false)); wissel.boog=std::min(.5,.25*std::hypot(wissel.in.x-p.x,wissel.in.y-p.y)); wissel.duur=2.2; }
    else { double f; if(Staat(g,p.x,p.y,p.z,naar,f)) wissel.in.z=f; else wissel.in=Zoek(g,wissel.uit,naar,false); wissel.duur=2.8; }
    k.on=true; k.doel=naar; ++k.wissels; samen.bij=-1; heeft=false; staat=0.; if(!was) { klok=0.; rit.vers=beesten.vers=huis.vers=true; } zit=Zit1{}; if(rit.in>=0) rit.Uitstap(g); rit.lijn=-1;
    lijf=Lijf{}; p.speed=p.vz=p.pitch=p.bank=0.; g.airborne=false; g.sound=Cue::Star;
}

void Wereld::Verander(Game& g,double dt)
{
    double& size=g.klein.size; Wissel& w=wissel; Pose& p=g.fleet[Foot]; w.t+=dt; const double u=std::clamp(w.t/w.duur,0.,1.);
    // Every gulp gives a part of it, shoots past and wobbles back.
    static constexpr double Deel[]={.2,.3,.5},Van[]={.1,.32,.56}; double e=0.; int slok=0;
    for(int k=0;k<3;k++) { const double q=(u-Van[k])*w.duur; if(q>0.) { e+=Deel[k]*(1.-std::exp(-4.6*q)*std::cos(10.5*q)); slok=k+1; } }
    w.slok=slok;
    if(w.knip) {           // indoors: hiccups first, then outside
        const double hik=.62; if(u<hik) { double h=0.; for(double a:{.1,.27,.44}) if(u>a) h+=.05+.16*std::exp(-(u-a)*w.duur*6.)*std::cos((u-a)*w.duur*17.); size=w.van*(1.+h); }
        else { const double q=(u-hik)*w.duur; e=1.-std::exp(-3.2*q)*std::cos(5.2*q); size=std::exp(std::log(w.van)+(std::log(w.naar)-std::log(w.van))*std::clamp(e,.0,1.12)); p.x=w.in.x; p.y=w.in.y; p.z=w.in.z; }
        w.slok=u<.1?0:u<.27?1:u<.44?2:u<hik?3:4;
    } else {
        size=std::exp(std::log(w.van)+(std::log(w.naar)-std::log(w.van))*e); const double m=Zacht((u-.1)/.7);
        p.x=w.uit.x+(w.in.x-w.uit.x)*m; p.y=w.uit.y+(w.in.y-w.uit.y)*m; p.z=w.uit.z+(w.in.z-w.uit.z)*m+w.boog*4.*m*(1.-m);
    }
    p.speed=p.vz=0.;
    if(u<1.) return;
    size=w.naar; p.x=w.in.x; p.y=w.in.y; p.z=w.in.z; w.bezig=false; ++g.klein.wissels;
    if(g.klein.doel==1.) { g.klein.on=false; g.airborne=false; g.swim=Diep(p); if(g.swim) g.tide=0.; g.jumpAsked=0.; }
}

int Bij(const Game& g)
{
    const Klein& me=g.klein; if((me.on && me.in && (me.in->wissel.bezig || me.in->samen.bij>=0)) || g.active!=Foot) return -1;
    const Pose& p=g.fleet[Foot]; const int all=Flessen(g);
    for(int i=0;i<all;i++) {
        const Drank& d=Fles1(g,i); if(me.on && me.size>2. && d.maat<2.) continue;      // for a giant the little ones are too small to hold
        if(d.soort==Fles::Gewoon?!me.on:me.on && ((me.doel<1.)==(d.soort==Fles::Klein))) continue;
        const P3 at=d.waar.Echt(); const double reach=me.size<.5?.16:me.size>2.?(d.maat>2.?5.5:9.):1.5;
        if(std::hypot(p.x-at.x,p.y-at.y)<reach && at.z>p.z-.4*std::max(1.,me.size) && at.z<p.z+1.9*std::max(.12,me.size)) return i;
    }
    return -1;
}

// The way back is never far: wherever he became small or big a green bottle stands beside him, as big as fits him, and when he has gone a long way and stands still it is there again.
void Wereld::Mee(Game& g,double dt)
{
    const Pose& p=g.fleet[Foot]; const double maat=g.klein.size; const bool reus1=maat>2.; staat=p.speed<.05*maat && lijf.grond?staat+dt:0.;
    if(staat<(heeft?1.6:.25)) return;
    staat=0.; const double ver=reus1?110.:7.; const int all=Flessen(g);
    for(int i=0;i<all;i++) { const Drank& d=Fles1(g,i); if(d.soort!=Fles::Gewoon || (reus1 && d.maat<2.)) continue; const P3 at=d.waar.Echt(); if(std::hypot(at.x-p.x,at.y-p.y)<ver && std::abs(at.z-p.z)<(reus1?40.:.8)) return; }
    for(int ring=0;ring<4;ring++) for(int k=0;k<14;k++) {      // ahead of him and a little to the right first, where he sees it
        const double a=p.yaw+(k&1?-1.:1.)*(.55+.42*(k/2)),far=(reus1?11.:.42)*(1.+.3*ring),x=p.x+far*std::cos(a),y=p.y+far*std::sin(a); double z=0.;
        if(reus1) { z=Surface(x,y); if(Terrain(x,y)<.4 || std::abs(z-Terrain(x,y))>.6 || Feel(g,x,y,z,4.5).deep>.01) continue; }
        else if(!Staat(g,x,y,p.z,maat,z) || std::abs(z-p.z)>.05) continue;
        mee.waar.x=x; mee.waar.y=y; mee.waar.z=z; mee.maat=reus1?12.:.32; heeft=true; return;
    }
    // A giant in the middle of the sea: then it floats beside him.
    if(reus1) for(int k=0;k<14;k++) { const double a=p.yaw+(k&1?-1.:1.)*(.55+.42*(k/2)),x=p.x+12.*std::cos(a),y=p.y+12.*std::sin(a); if(Terrain(x,y)>-1. || Feel(g,x,y,p.z,4.5).deep>.01) continue; mee.waar.x=x; mee.waar.y=y; mee.waar.z=-.5; mee.maat=12.; heeft=true; return; }
}

bool Wereld::Use(Game& g)
{
    if(samen.bij>=0) { samen.Los(g); return true; }
    if(g.klein.Reus() && samen.Use(g)) return true;
    if(!g.klein.Muisje()) return g.klein.Reus() && reus.Use(g);
    // Out of the car, into a car, or a hand on the thread that hangs there.
    Pose& p=g.fleet[Foot];
    if(rit.in>=0) { rit.Uitstap(g); lijf=Lijf{}; return true; }
    if(rit.lijn>=0) { rit.lijn=-1; lijf=Lijf{}; lijf.grond=false; return true; }
    if(zit.op!=Zit1::Niets) {
        // Off its nose it lies down first; off a ladybird in the air he goes with a dandelion over his head.
        const Zit1 was=zit; Af(g,was.at.x,was.at.y,was.at.z); return true;
    }
    if(hond.Dicht(g,{p.x,p.y,p.z})) { zit=Zit1{}; zit.op=Zit1::Hond; lijf=Lijf{}; g.sound=Cue::Switch; return true; }
    if(const int b=beesten.vers?-1:beesten.Bij({p.x,p.y,p.z});b>=0) { zit=Zit1{}; zit.op=Zit1::Beest; zit.nr=b; lijf=Lijf{}; g.sound=Cue::Switch; return true; }
    if(tuin.Use(g,lijf,zit)) return true;
    if(huis.BijTrein({p.x,p.y,p.z})) { zit=Zit1{}; zit.op=Zit1::Trein; lijf=Lijf{}; g.sound=Cue::Horn; return true; }
    if(const int b=huis.BijBoot({p.x,p.y,p.z});b>=0) { zit=Zit1{}; zit.op=Zit1::Boot; zit.nr=b; lijf=Lijf{}; g.sound=Cue::Splash; return true; }
    if(rit.vers) rit.Zet(g);
    if(const int a=rit.Bij({p.x,p.y,p.z});a>=0) { rit.Instap(g,a); lijf=Lijf{}; lijf.doet=Doet::Rijdt; return true; }
    if(const int l=rit.BijLijn({p.x,p.y,p.z});l>=0) { rit.lijn=l; rit.ls=rit.lv=0.; lijf=Lijf{}; lijf.doet=Doet::Glijdt; g.sound=Cue::Switch; }
    return true;
}

// ---- Moving him ---------------------------------------------------------------------------------------------------------------------
void Wereld::Step(Game& g,const Control& c,double dt)
{
    const double o=dt*Tempo(g.klein.size); klok+=o;
    if(wissel.bezig) { Verander(g,dt); return; }
    if(g.klein.doel!=1. && zit.op==Zit1::Niets && !rit.Bezig() && samen.bij<0) Mee(g,dt);
    g.airborne=false; g.swim=false;
    if(samen.bij>=0) { samen.Draag(g,zit,dt); return; }    // in the hand of a giant
    if(g.klein.doel==1.) {                                 // on his own size he was only carried: he floats down, and that was it
        Loop(g,Control{},o); zee=0.; if(lijf.grond || lijf.doet==Doet::Drijft || klok>90.) { const Pose p=g.fleet[Foot]; g.klein.Off(); g.fleet[Foot]=p; } return;
    }
    if(g.klein.size<.5 && OpKaart(g.fleet[Foot].x,g.fleet[Foot].y)) {
        const bool droeg=rit.Bezig(); rit.Step(g,c,dt);
        if(rit.Bezig()) { huis.Step(g,c,rit,zit,dt); lijf.doet=rit.in>=0?Doet::Rijdt:Doet::Glijdt; lijf.v=std::abs(g.fleet[Foot].speed)/g.klein.size; lijf.grond=true; return; }
        beesten.Step(g,zit.op==Zit1::Beest?zit.nr:-1,c,dt); huis.Step(g,c,rit,zit,dt); if(zit.op!=Zit1::Niets) tuin.Step(g,c,lijf,zit,dt); if(Zitten(g,c,dt)) return;
        if(droeg) { const double v=std::min(5.,lijf.v); lijf=Lijf{}; lijf.v=v; lijf.grond=false; }      // the end of a thread: he hops off
    }
    if(zit.op!=Zit1::Niets) { const Zit1 was=zit; Af(g,was.at.x,was.at.y,was.at.z); }
    if(g.klein.size>2.) {
        reus.Step(g,c,dt); if(reus.zakt>0. && lijf.grond) { Pose& p=g.fleet[Foot]; p.speed=lijf.v=0.; g.motion.gait=0.; return; }
        const Pose was=g.fleet[Foot]; Loop(g,c,o); Pose& p=g.fleet[Foot];
        // Against the side of the ship: he leans on her, and she goes.
        if(g.voyage.stage==Voyage::Moored && !g.aboard && p.z<14.) {
            double nx,ny; const double diep=reus.Romp(p,Breed*g.klein.size,nx,ny);
            if(diep>0.) { const double v=std::max(0.,-((p.x-was.x)*nx+(p.y-was.y)*ny)/std::max(1.e-6,dt)); p.x+=nx*diep; p.y+=ny*diep; if(v>.5) reus.Duw(p.x,p.y,nx,ny,std::min(30.,v),dt); lijf.v=std::min(lijf.v,1.6); }
        }
        return;
    }
    Loop(g,c,o);
    // The open sea is no place for a mouse: there he is himself again, and swims.
    { const Pose& p=g.fleet[Foot]; zee=lijf.doet==Doet::Drijft && Terrain(p.x,p.y)<-.3 && !OpKaart(p.x,p.y) && Water(g,p.x,p.y)==0.?zee+dt:0.; if(zee>2.) { zee=0.; Begin(g,1.); return; } }
    if(g.klein.size<.5) { tuin.Step(g,c,lijf,zit,dt); if(!rit.vers) rit.Opzij(g.fleet[Foot]); }
}

// On the nose of his dog, on the back of a beetle: his place is the place of that.
// Two on one bench: he who came to the game first sits on the left, the other on the right. 0: alone.
static double Naast(const Game& g,int wat) { if(!g.words.on) return 0.; const Samen1& s=g.klein.in->samen; const Vriend* v=s.Op(wat); return !v?0.:int(v-s.al.data())<g.words.me?1.:-1.; }

void Wereld::Toe(Game& g,double dt)
{
    if(rit.vers) rit.Zet(g);
    rit.Mee(g); beesten.Step(g,-1,Control{},dt); huis.Toe(g,dt); tuin.Step(g,Control{},lijf,zit,dt); lijf=Lijf{};
}

bool Wereld::Zitten(Game& g,const Control& c,double)
{
    if(zit.op==Zit1::Niets) return false;
    Pose& p=g.fleet[Foot]; double w=p.yaw;
    if(zit.op==Zit1::Hond) {
        if(!hond.mijn) { const P3 q=zit.at; Af(g,q.x,q.y,q.z); return false; }
        hond.toets=c; const P3 n=hond.Neus(g.pet); w=g.pet.yaw; zit.at={n.x-.035*std::cos(w),n.y-.035*std::sin(w),n.z+.055}; zit.v=g.pet.speed; zit.lang=.50; zit.hoog=.30;
    } else if(zit.op==Zit1::Beest) {
        if(g.words.on) if(const Vriend* v=samen.Op(OpIets+Zit1::Beest,zit.nr);v && int(v-samen.al.data())<g.words.me) { const P3 q=zit.at; Af(g,q.x,q.y,q.z); return false; }      // both at the same moment on the same one
        const Beest1& b=beesten.all[size_t(zit.nr)]; w=b.yaw; zit.at=beesten.Rug(zit.nr); zit.v=b.v; zit.lang=b.vliegt?.62:.50; zit.hoog=b.vliegt?.20:.17;
    } else if(zit.op==Zit1::Slak) { zit.at=tuin.Bank(w); zit.v=tuin.vaart; zit.lang=.58; zit.hoog=.20; if(const double naast=Naast(g,OpIets+Zit1::Slak);naast!=0.) { zit.at.x-=naast*.017*std::sin(w); zit.at.y+=naast*.017*std::cos(w); }
    } else if(zit.op==Zit1::Trein) {
        // On the roof of the cab, over the head of the driver nobody ever saw.
        if(huis.trein<0.) { const P3 q=zit.at; Af(g,q.x,q.y,q.z); return false; }
        double x,y; Thuis::Rail(huis.trein-.175,x,y,w); zit.at=huis.Dak(); zit.v=huis.pas; zit.lang=.56; zit.hoog=.33; if(const double naast=Naast(g,OpIets+Zit1::Trein);naast!=0.) { zit.at.x-=naast*.022*std::sin(w); zit.at.y+=naast*.022*std::cos(w); }
    } else if(zit.op==Zit1::Boot) {
        const Boot1& b=huis.boten[size_t(zit.nr)]; w=b.yaw; zit.at=huis.Bank(zit.nr); zit.v=b.v; zit.lang=.66; zit.hoog=.24;
        const double ch=std::cos(b.neus),sh=std::sin(b.neus),cr=std::cos(b.helt),sr=std::sin(b.helt),cw=std::cos(w),sw=std::sin(w);      // it rocks, and he with it
        zit.ahead={cw*ch,sw*ch,sh}; zit.up={-cw*sh*cr+sw*sr,-sw*sh*cr-cw*sr,ch*cr}; p.x=zit.at.x; p.y=zit.at.y; p.z=zit.at.z; p.yaw=w; p.speed=zit.v; p.vz=0.; lijf.doet=Doet::Zit; lijf.v=std::abs(zit.v)/g.klein.size; lijf.grond=true; g.motion.gait=0.; return true;
    }
    zit.ahead={std::cos(w),std::sin(w),0.}; p.x=zit.at.x; p.y=zit.at.y; p.z=zit.at.z; p.yaw=w; p.speed=zit.v; p.vz=0.; lijf.doet=Doet::Zit; lijf.v=std::abs(zit.v)/g.klein.size; lijf.grond=true; g.motion.gait=0.; return true;
}

void Wereld::Af(Game& g,double x,double y,double z)
{
    // Beside it, before it, or where he is: the first place where he stands free. High up he floats down.
    Pose& p=g.fleet[Foot]; const double w=std::atan2(zit.ahead.y,zit.ahead.x); const bool hondje=zit.op==Zit1::Hond,boot=zit.op==Zit1::Boot; zit=Zit1{}; lijf=Lijf{}; p.speed=p.vz=0.;
    // Out of the boat he steps ashore when there is a shore; else he jumps in.
    if(boot) for(const double far:{.14,.20,.28,.36,.44}) for(int k=0;k<16;k++) {
        const double a=w+k*Pi2/8.,qx=x+far*std::cos(a),qy=y+far*std::sin(a); const Voel v=FeelAls(g,qx,qy,z,{Breed*Muis,.30,Hoog*Muis,Muis}); if(v.deep>1e-4 || v.floor<std::max(Water(g,qx,qy),z-.12)+.005 || v.roof<v.floor+Hoog*Muis) continue;
        p.x=qx; p.y=qy; p.z=v.floor; p.yaw=a; return;
    }
    for(const double far:{hondje?.16:.10,.14,.20,.28}) for(const double off:{1.57,-1.57,.8,-.8,0.,3.14}) {
        const double a=w+off,qx=x+far*std::cos(a),qy=y+far*std::sin(a); const Voel v=Feel(g,qx,qy,z,g.klein.size); if(v.deep>1e-4 || v.floor<-1e8 || v.roof<z+Hoog*g.klein.size) continue;
        p.x=qx; p.y=qy; p.z=z; p.yaw=a; if(z-v.floor<.02) p.z=v.floor; else { lijf.grond=false; lijf.vz=1.; lijf.doet=z-v.floor>.35?Doet::Zweeft:Doet::Loopt; } return;
    }
    p.x=x; p.y=y; p.z=z; lijf.grond=false; lijf.doet=Doet::Zweeft;
}

void Wereld::Loop(Game& g,const Control& c,double o)
{
    Pose& p=g.fleet[Foot]; Lijf& l=lijf; const double s=g.klein.size,tempo=Tempo(s); const bool muis=s<.5;
    const double ahead=std::clamp(c.go,0.,1.)-std::clamp(c.brake,0.,1.),side=std::clamp(c.steer,-1.,1.),move=std::min(1.,std::hypot(ahead,side));
    const double want=c.viewYaw+std::atan2(side,ahead),wx=move>.04?std::cos(want)*move:0.,wy=move>.04?std::sin(want)*move:0.;
    const bool pers=c.up>.5 || c.jump;
    l.stil=l.v<.1 && move<.04?l.stil+o:0.; l.dreun=std::max(0.,l.dreun-o*2.4); l.last=std::max(0.,l.last-o); l.vlak=std::max(0.,l.vlak-o);
    // ---- Against a wall: up it goes, as a mouse does. Forwards is up, back is down, and sideways is sideways.
    if(l.doet==Doet::Klimt) {
        const double in=-(wx*l.nx+wy*l.ny),tx=-l.ny,ty=l.nx,langs=wx*tx+wy*ty; l.klim+=o;
        if(c.jump) { l.doet=Doet::Loopt; l.vz=5.2; l.v=3.4; p.yaw=std::atan2(l.ny,l.nx); l.vlak=.35; l.grond=false; return; }
        const double fast=c.boost?3.4:2.2,up=in*fast; const Voel here=Feel(g,p.x,p.y,p.z,s);
        double z=p.z+up*s*o; if(z+Hoog*s>here.roof) z=std::max(p.z,here.roof-Hoog*s); if(z<here.floor) z=here.floor;
        double x=p.x-l.nx*.25*Breed*s+tx*langs*1.6*s*o,y=p.y-l.ny*.25*Breed*s+ty*langs*1.6*s*o; Voel v; double nx=0.,ny=0.;
        for(int k=0;k<6;k++) { v=Feel(g,x,y,z,s); if(v.deep<=1.e-7) break; x+=v.nx*v.deep; y+=v.ny*v.deep; nx+=v.nx*v.deep; ny+=v.ny*v.deep; }
        const double n=std::hypot(nx,ny); l.v=std::abs(up);
        if(v.deep>.3*Breed*s) { x=p.x; y=p.y; z=p.z; }
        else if(n<1.e-7) {               // nothing in front of him any more: he is over the edge, or past the side
            if(in>.1 && v.floor>z-.05*s) { p.x=x; p.y=y; p.z=std::max(z,v.floor); l.doet=Doet::Loopt; l.grond=true; l.v=1.5; l.vz=0.; l.last=.25; return; }
            if(in>.1) { p.z=z; p.x-=l.nx*1.2*s*o; p.y-=l.ny*1.2*s*o; if((l.lucht+=o)>.5) { l.doet=Doet::Loopt; l.lucht=0.; } return; }
            if(v.floor>=z-.02*s) { l.doet=Doet::Loopt; l.grond=true; } else if((l.lucht+=o)>.25) { l.doet=Doet::Loopt; l.lucht=0.; }
            return;
        } else { l.lucht=0.; const double k=1.-std::exp(-o*14.); double ax=l.nx+(nx/n-l.nx)*k,ay=l.ny+(ny/n-l.ny)*k; const double m=std::max(1.e-6,std::hypot(ax,ay)); l.nx=ax/m; l.ny=ay/m; }
        p.x=x; p.y=y; p.z=z; p.yaw=Wrap(p.yaw+std::clamp(Wrap(std::atan2(-l.ny,-l.nx)-p.yaw),-o*9.,o*9.)); p.speed=0.; p.vz=up*s*tempo;
        if(up<0. && z<Water(g,x,y)-.9*Hoog*s) { l.doet=Doet::Drijft; l.vlak=.6; l.grond=true; l.vz=0.; return; }
        if(up<0. && z<=here.floor+1.e-6) { l.doet=Doet::Loopt; l.grond=true; l.v=0.; l.vlak=.3; }
        l.stap+=std::abs(up)*o; if(l.stap>1.1) { l.stap=0.; ++l.stappen; }
        return;
    }
    // ---- Water: deep to his chest he lies on it.
    const double water=Water(g,p.x,p.y); const Voel at=Feel(g,p.x,p.y,p.z,s); const double drijf=water-.72*Hoog*s; const bool zwemt=water>-1.e8 && at.floor<drijf && p.z<=drijf+.02*s && l.vz<=.5;
    const double nat=water>-1.e8?std::clamp((water-p.z)/(Hoog*s),0.,1.):0.;
    // ---- Turning and walking, as on his own size; a giant takes his time.
    const double turn=move>.04?Wrap(want-p.yaw):0.,rate=l.doet==Doet::Zweeft?3.2:muis?13.:5.5; p.yaw=Wrap(p.yaw+std::clamp(turn,-o*rate,o*rate));
    const double pace=(move<.5?move*3.6:1.8+(move-.5)*(c.boost?11.2:6.4))*(muis?1.15:.78)*(1.-.55*nat)*(zwemt?.8:1.);
    const double target=l.doet==Doet::Zweeft?1.6+3.2*move:pace*std::max(0.,std::cos(turn)),accel=!l.grond?7.:target>l.v?muis?22.:9.:muis?30.:14.;
    l.v=Approach(l.v,target,accel*o);
    // ---- Up and down.
    if(l.grond || zwemt) {
        l.lucht=0.; if(l.doet==Doet::Zweeft) l.doet=Doet::Loopt;
        if(c.jump) { l.vz=muis?7.4:5.2; l.grond=false; l.hield=0.; p.z+=.01*s; }
    } else {
        l.lucht+=o;
        if(muis && c.jump && l.lucht>.12) { l.doet=l.doet==Doet::Zweeft?Doet::Loopt:Doet::Zweeft; if(l.doet==Doet::Zweeft) l.vz=std::max(l.vz,-1.); }
    }
    if(!l.grond) {
        if(l.vz>0. && pers && muis) l.hield+=o;
        const double pull=l.doet==Doet::Zweeft?5.:l.vz>0. && pers && muis && l.hield<.55?7.:16.; l.vz-=pull*o;
        if(l.stijg>0.) { l.stijg-=o; if(l.doet==Doet::Zweeft) l.vz=Approach(l.vz,6.5,o*24.); }
        // A mouse on his dandelion floats down slowly over a table; out of the hand of a giant that would take minutes, so high up it goes faster.
        const double hoog=muis && at.floor>-1.e8?std::clamp((p.z-at.floor)/s-20.,0.,150.):0.;
        l.vz=std::max(l.vz,l.doet==Doet::Zweeft?muis?-1.05-.5*hoog:-2.6:muis?-11.:-30.);
        if(p.z+Hoog*s+l.vz*s*o>at.roof && l.vz>0.) l.vz=0.;
        p.z+=l.vz*s*o;
    }
    // ---- Along, and out of what is in the way: it slides past everything.
    const double x0=p.x,y0=p.y; double x=x0+std::cos(p.yaw)*l.v*s*o,y=y0+std::sin(p.yaw)*l.v*s*o,nx=0.,ny=0.; Voel v;
    for(int k=0;k<6;k++) { v=Feel(g,x,y,p.z,s); if(v.deep<=1.e-7) break; x+=v.nx*(v.deep+1.e-9); y+=v.ny*(v.deep+1.e-9); nx+=v.nx*v.deep; ny+=v.ny*v.deep; }
    // A giant does not go where the sea is deeper than he is tall, nor up a slope like a wall.
    if(v.deep>.3*Breed*s) { x=x0; y=y0; v=at; l.v=std::min(l.v,.5); }
    if(!muis && v.floor>p.z+.9*std::hypot(x-x0,y-y0)+.02*s && v.floor>Stap*s+p.z) { x=x0; y=y0; v=at; }
    const double n=std::hypot(nx,ny),went=std::hypot(x-x0,y-y0);
    p.x=x; p.y=y;
    if(n>1.e-9 && move>.3) {
        nx/=n; ny/=n; const double in=-(wx*nx+wy*ny);
        if(in>.55*move) { l.muur+=o; l.v=std::min(l.v,std::max(1.2,went/std::max(1.e-9,s*o))); if(muis && l.vlak<=0. && l.muur>(zwemt?.28:l.grond?.10:.02)) { l.doet=Doet::Klimt; l.nx=nx; l.ny=ny; l.klim=l.muur=l.lucht=0.; l.vz=0.; l.grond=false; return; } }
        else l.muur=0.;
    } else l.muur=0.;
    // ---- The ground under him.
    const double floor=zwemt?std::max(v.floor,drijf+.03*s*std::sin(klok*2.1)):v.floor;
    if(zwemt) { p.z+=(floor-p.z)*(1.-std::exp(-o*6.)); if(l.vz<=0.) { l.vz=0.; l.grond=true; } }
    else if(l.grond) {
        if(p.z>floor+Stap*s*.9) { l.grond=false; l.vz=0.; l.lucht=0.; }
        else p.z=floor>p.z?std::min(floor,p.z+std::max(3.,l.v*1.4)*s*o):std::max(floor,p.z-std::max(4.,l.v*1.6)*s*o);
    } else if(l.vz<=0. && p.z<=floor) {
        const double hard=-l.vz; p.z=floor; l.vz=0.; l.grond=true; l.last=std::min(.4,hard*.03); if(l.doet==Doet::Zweeft) l.doet=Doet::Loopt; if(hard>3.) { ++l.klappen; l.dreun=std::min(1.,hard*.09); }
    }
    if(l.grond && !zwemt) { l.stap+=went/s; const double lang=.62+.2*l.v*.5; if(l.stap>lang) { l.stap=0.; ++l.stappen; if(!muis) l.dreun=std::max(l.dreun,.35); } }
    if(l.doet!=Doet::Zweeft) l.doet=zwemt?Doet::Drijft:Doet::Loopt;
    p.speed=l.v*s*tempo; p.vz=l.grond?0.:l.vz*s*tempo; p.pitch=p.bank=0.; g.motion.gait=p.speed;
}

// ---- The lens ---------------------------------------------------------------------------------------------------------------------------
void Kijker1::Step(const Game& g,double dx,double dy,double dt,bool fresh,double heading)
{
    const Pose& p=g.fleet[Foot]; const double s=g.klein.size; if(!g.klein.in) return; const Lijf& l=g.klein.in->lijf; const bool muis=s<1.;
    { const Rit& r=g.klein.in->rit; const int nu=r.in>=0?(r.autos[0].los?1:2):r.lijn>=0?3:g.klein.in->zit.op!=Zit1::Niets?4:0; const bool eerst=fresh || (nu==0)!=(soort==0); const bool terug=nu==0 && soort!=0; nieuw1=nu==soort?nieuw1+dt:0.; soort=nu; if(nu) { Achter(g,dx,dy,dt,eerst); return; } if(terug) { yaw=p.yaw; pitch=s>2.?-.40:-.18; arm=0.; open=1.; kijkz=p.z; stil=9.; } }
    if(fresh) { yaw=heading; pitch=s>2. || g.klein.doel>2.?-.40:-.18; arm=0.; open=1.; kijkz=p.z; stil=9.; }
    if(dx!=0. || dy!=0.) stil=0.; else stil+=dt;
    yaw=Wrap(yaw+dx); pitch=std::clamp(pitch+dy,-1.25,.75);
    // On the move, and with his hand off the mouse for a while, it comes round behind him by itself.
    if(stil>1.6 && l.v>1. && l.doet!=Doet::Klimt) { const double d=Wrap(p.yaw-yaw); if(std::abs(d)<2.4) yaw=Wrap(yaw+d*(1.-std::exp(-dt*.9*Zacht((stil-1.6)/1.5)))); }
    const double lang=muis?3.1:s>2.?3.5:3.4,tall=(muis?1.02:1.12)*s;
    kijkz+=(p.z-kijkz)*(1.-std::exp(-dt*(l.grond?9.:14.))); kijkz=std::clamp(kijkz,p.z-.9*s,p.z+.9*s);
    const double mx=p.x,my=p.y,mz=kijkz+tall,cp=std::cos(pitch),bx=-std::cos(yaw)*cp,by=-std::sin(yaw)*cp,bz=-std::sin(pitch);
    // How far back it can: in the open air all the way, with a little room to spare.
    const double most=lang*s; double far=most;
    if(s<.6) { const double step=std::max(.006,s*.09); for(double d=step;d<=most+.02;d+=step) { const double x1=mx+bx*d,y1=my+by*d,z1=mz+bz*d; if(OpKaart(x1,y1)?!Lucht(x1,y1,z1):z1<Terrain(x1,y1)+.01) { far=std::max(0.,d-step-.16*s); break; } } }
    else for(double d=.3*s;d<=most;d+=.12*s) { const double x1=mx+bx*d,y1=my+by*d,z1=mz+bz*d; bool dicht=z1<std::max(Terrain(x1,y1),0.)+.35*s;
        if(!dicht) g.crash.Walls(g.walls).Near(x1,y1,.1*s,[&](int n) { const Block& b=g.walls[size_t(n)]; dicht|=b.At(z1,.1) && !b.firm && std::min(b.halfX,b.halfY)>.05*s && b.Touches(x1,y1,.1*s); });
        if(dicht) { far=std::max(.4*s,d-.25*s); break; } }
    const double goal=far/most; open=goal<open?open+(goal-open)*(1.-std::exp(-dt*26.)):open+(goal-open)*(1.-std::exp(-dt*2.6)); if(open>goal+.12) open=goal+.12; open=std::min(open,std::max(goal,.02)+.12);
    arm=std::min(open*most,far);
    x=mx+bx*arm; y=my+by*arm; z=mz+bz*arm+(1.-arm/most)*.12*s;
    fov=muis?80.:s>2.?72.:75.; clip=std::clamp(.12*s,.006,.6); kijk={-bx,-by,-bz}; boven={0.,0.,1.};
    InHand(g,dt);
}

// Somebody sits in his hand and he stands still: he looks at him from near by.
void Kijker1::InHand(const Game& g,double dt)
{
    const Pose& p=g.fleet[Foot]; const Samen1& w=g.klein.in->samen; rust=std::abs(p.speed)<.05*g.klein.size && !g.airborne?rust+dt:0.;
    const bool wil=w.houdt>=0 && rust>.7 && w.al[size_t(w.houdt)].til>.7; palm+=((wil?1.:0.)-palm)*(1.-std::exp(-dt*(wil?1.6:3.))); if(!wil && palm<.004) palm=0.; if(w.houdt>=0) klein1=w.al[size_t(w.houdt)].maat;
    if(palm>0.) {
        const P3 h=g.klein.in->reus.Hand(g); const double c=std::cos(p.yaw),d=std::sin(p.yaw),u=Zacht(palm),s=g.klein.size*g.klein.in->groei; const P3 oog{p.x+.02*s*c,p.y+.02*s*d,p.z+1.16*s},naar1{oog.x-h.x,oog.y-h.y,oog.z-h.z}; const double ver=std::sqrt(naar1.x*naar1.x+naar1.y*naar1.y+naar1.z*naar1.z),af=std::min(ver*.92,.35+5.6*klein1);
        // From his face to his hand, a little to the side, so that something of the world can be seen behind it.
        const P3 e{h.x+naar1.x/ver*af-d*.22*af,h.y+naar1.y/ver*af+c*.22*af,h.z+naar1.z/ver*af-.12*af},z1{h.x,h.y,h.z+.55*Hoog*klein1}; P3 k1{z1.x-e.x,z1.y-e.y,z1.z-e.z}; const double lk=std::sqrt(k1.x*k1.x+k1.y*k1.y+k1.z*k1.z);
        x+=(e.x-x)*u; y+=(e.y-y)*u; z+=(e.z-z)*u; k1={kijk.x+(k1.x/lk-kijk.x)*u,kijk.y+(k1.y/lk-kijk.y)*u,kijk.z+(k1.z/lk-kijk.z)*u}; const double l1=std::sqrt(k1.x*k1.x+k1.y*k1.y+k1.z*k1.z); if(l1>.05) kijk={k1.x/l1,k1.y/l1,k1.z/l1}; fov+=(58.-fov)*u; clip=std::max(.02,clip*(1.-u)+.02*u);
    }
}

// Behind his racing car, or behind him on a thread. On the course the road itself leads it: that is as even as the road, also upside down.
void Kijker1::Achter(const Game& g,double dx,double dy,double dt,bool fresh)
{
    const Rit& r=g.klein.in->rit; const Auto1& a=r.autos[0]; const Pose& p=g.fleet[Foot]; const auto som=[](const P3& u,const P3& v,double k) { return P3{u.x+v.x*k,u.y+v.y*k,u.z+v.z*k}; }; const auto kort=[](const P3& u) { const double l=std::sqrt(std::max(1.e-18,u.x*u.x+u.y*u.y+u.z*u.z)); return P3{u.x/l,u.y/l,u.z/l}; };
    const auto kruis=[](const P3& u,const P3& v) { return P3{u.y*v.z-u.z*v.y,u.z*v.x-u.x*v.z,u.x*v.y-u.y*v.x}; };
    if(dx!=0. || dy!=0.) stil=0.; else stil+=dt;
    opzij=std::clamp(opzij+dx,-2.9,2.9); omhoog=std::clamp(omhoog+dy,-.6,.5); if(fresh) opzij=omhoog=0.; if(stil>1.1) { const double k=std::exp(-dt*2.2); opzij*=k; omhoog*=k; }
    P3 waar{p.x,p.y,p.z+.05},heen{},zicht{},recht{0.,0.,1.}; double lang=.60,hoog=.235,kl=1.;
    // Under his bed or a cupboard the lens goes low as well, before it gets there.
    const auto laag=[&](const P3& om,const P3& d) { double dak=1.e9; for(double f:{.45,.2,0.,-.3,-.6}) { const double x1=om.x+d.x*f,y1=om.y+d.y*f; if(!OpKaart(x1,y1)) continue; const Ruimte1 k1=Kijk(x1,y1,om.z+.04,.03,.02); if(k1.open) dak=std::min(dak,k1.roof); } return std::clamp(dak-om.z-.045,.07,1.); };
    if(soort==2) {
        const Baan1& b=Huisbaan(); const Baanpunt q=b.On(a.s-lang),v=b.On(a.s+.62),m=b.On(a.s-.10); waar=a.at;
        if(m.up.z>.8) hoog=std::min(hoog,laag(m.at,m.ahead));
        const P3 rq=kruis(q.up,q.ahead),rv=kruis(v.up,v.ahead); recht=kort(som(m.up,{0.,0.,1.},(m.soort|q.soort|v.soort)&Lus?0.:1.6));
        const double kant=std::min(9.,Zijruimte(a.s-lang,a.w)+.02); if(a.hop>0. && m.up.z>.8) hoog=std::min(hoog+a.hop*.35,laag(m.at,m.ahead)); heen=som(som(q.at,rq,std::clamp(a.w*.75,-kant,kant)),q.up,hoog); zicht=som(som(v.at,rv,a.w*.55),v.up,.075);
    } else {
        const double w=soort==1?a.yaw:p.yaw; const P3 d{std::cos(w),std::sin(w),0.}; const Zit1& z4=g.klein.in->zit;
        if(soort==1) { waar=a.at; hoog=std::min(hoog,laag(a.at,d)); }
        else if(soort==4) { waar=z4.at; lang=z4.lang; hoog=z4.hoog; if(z4.op==Zit1::Hand) kl=g.klein.size/Muis; }
        else { lang=.42; hoog=.02; waar.z=p.z+.06; }
        heen=som({waar.x,waar.y,waar.z+hoog},d,-lang); zicht=som({waar.x,waar.y,waar.z+.065*kl},d,.55*kl); if(soort==4 && z4.naar>0.) zicht=som(zicht,{z4.doel.x-zicht.x,z4.doel.y-zicht.y,z4.doel.z-zicht.z},z4.naar); if(soort==1) zicht.z+=.4*std::sin(a.pitch)*.5;
    }
    // His hand turns the lens about the car.
    if(opzij!=0. || omhoog!=0.) { const auto om=[&](const P3& q) { const P3 e{q.x-waar.x,q.y-waar.y,q.z-waar.z}; const double c=std::cos(opzij),s=std::sin(opzij),h=e.x*recht.x+e.y*recht.y+e.z*recht.z; const P3 plat=som(e,recht,-h),dwars=kruis(recht,plat); P3 o=som(som(som({0.,0.,0.},plat,c),dwars,s),recht,h); return som(waar,o,1.); }; heen=som(om(heen),recht,-omhoog*.55); zicht=om(zicht); }
    // Seen from the car all of it moves softly.
    const P3 u{heen.x-waar.x,heen.y-waar.y,heen.z-waar.z},n{zicht.x-waar.x,zicht.y-waar.y,zicht.z-waar.z}; const double k=fresh?1.:1.-std::exp(-dt*(soort==2?5.+11.*std::clamp(nieuw1/1.2,0.,1.):5.5)),kr=fresh?1.:1.-std::exp(-dt*9.);
    van=som(van,{u.x-van.x,u.y-van.y,u.z-van.z},k); naar=som(naar,{n.x-naar.x,n.y-naar.y,n.z-naar.z},k); op=kort(som(op,{recht.x-op.x,recht.y-op.y,recht.z-op.z},kr));
    // Never in something: from the car back to where it wants to be, as far as the air goes.
    const P3 top=som(waar,op,.085*kl); const P3 arm1{waar.x+van.x-top.x,waar.y+van.y-top.y,waar.z+van.z-top.z}; double vrij=1.;
    for(double f=.12;f<=1.06;f+=.05) if(const P3 q=som(top,arm1,f);OpKaart(q.x,q.y) && !Lucht(q.x,q.y,q.z)) { vrij=std::max(.08,f-.10); break; }
    if(fresh) open=vrij; else open=vrij<open?open+(vrij-open)*(1.-std::exp(-dt*(soort==2?14.:26.))):open+(vrij-open)*(1.-std::exp(-dt*2.2));
    if(soort!=2) open=std::min(open,vrij+.06);
    // On the road a corner of the piano may stand between them for a moment: then it does not leap to him, but it never goes through that corner either.
    else for(int k=0;k<24 && open>.08;k++) { const P3 q=som(top,arm1,open); bool goed=true; for(const P3& d:{P3{0.,0.,0.},P3{.014,0.,0.},P3{-.014,0.,0.},P3{0.,.014,0.},P3{0.,-.014,0.},P3{0.,0.,.014},P3{0.,0.,-.014}}) goed&=!OpKaart(q.x+d.x,q.y+d.y) || Lucht(q.x+d.x,q.y+d.y,q.z+d.z); if(goed) break; open-=.04; }
    const P3 e=som(top,arm1,open),z1=som(waar,naar,1.); x=e.x; y=e.y; z=e.z; kijk=kort({z1.x-x,z1.y-y,z1.z-z}); boven=op; yaw=std::atan2(kijk.y,kijk.x); pitch=std::asin(std::clamp(kijk.z,-1.,1.));
    const double breed=soort==3?82.:80.+std::clamp((std::abs(a.v)-1.4)*7.,0.,9.); fov=fresh?breed:fov+(breed-fov)*(1.-std::exp(-dt*3.)); clip=.008*std::min(8.,kl); arm=.6*kl;
}}

using namespace klein;

void Klein::Step(Game& g,const Control& c,double dt)
{
    // What a giant left behind: a car in his hand goes back to the road, and the ship to her berth.
    if(in && (!on || doel<2.) && in->reus.wagen>=0) in->reus.Laat(g);
    if(in) in->reus.Terug(on?dt:dt*3.);
    if(g.words.on) { if(!in) in=std::make_shared<Wereld>(); in->samen.Step(g,dt); }
    if(!on) { if(g.words.on && g.active==Foot && in->samen.Muizen(g)) in->Toe(g,dt); return; }
    if(g.active!=Foot || !in) { if(in) in->samen.bij=-1; Off(); return; }
    in->Step(g,c,dt);
}

bool Klein::Use(Game& g)
{
    if(on && in && in->wissel.bezig) return true;
    if(const int i=Bij(g);i>=0) { Drink(g,Fles1(g,i).soort); return true; }
    if(!on) return in && g.words.on && in->samen.Use(g);   // his father, on his own size, and a mouse that fits in his hand
    return in && in->Use(g);
}

void Klein::Drink(Game& g,Fles soort)
{
    const double naar=soort==Fles::Klein?Muis:soort==Fles::Groot?Reuzig:1.;
    if((on && in && in->wissel.bezig) || (naar==1.?!on:on && std::abs(doel-naar)<.01)) return;
    if(!in) in=std::make_shared<Wereld>();
    in->Begin(g,naar);
}

void Klein::Drop(Game& g)
{
    if(!on) return;
    Pose& p=g.fleet[Foot]; const bool terug=in && in->wissel.bezig && in->wissel.naar==1.; const P3 to=terug?in->wissel.in:Opduiken(Zoek(g,{p.x,p.y,p.z},1.,false));
    if(in) { in->wissel=Wissel{}; in->reus.Laat(g); in->samen.bij=-1; in->zit=Zit1{}; }
    Off(); p.x=to.x; p.y=to.y; p.z=to.z; p.speed=p.vz=p.pitch=p.bank=0.; g.airborne=false; g.swim=Diep(p); if(g.swim) g.tide=0.; else g.safe=p;
}
}
