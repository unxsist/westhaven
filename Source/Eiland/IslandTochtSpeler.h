#pragma once
// A child who does the whole ring by himself, without a map and without a clock: he looks what the game offers, walks to where the next thing begins, presses,
// sits it out and walks on. For the test without the engine (Tests/Reis.cpp, `gang`) and for the film (tochtgang 1 in the act= of a line): never in the game itself.
#include "IslandSim.h"
#include "IslandTochtKern.h"
#include <algorithm>
#include <cmath>
namespace island::tocht
{
struct Ganger
{
    enum Deel : int { DBal, DVlot, DKanon, DVleugels, DMijn, DSteen, DTouw0, DTouw1, DTouw2, DZeekanon, DVis, DGoud, DKwal, DThuis, DKlaar };
    static const char* Naam(int d) { static const char* const n[]={"snowball","raft","cannon","wings","mine train","sneeze","first rope","second rope","third rope","cannon into the sea","lantern fish","treasure","jellyfish and bird","back to the snowball","done"}; return n[std::clamp(d,0,int(DKlaar))]; }
    int deel=DBal,punt=0,gevallen=0; double t=0.,rust=.8,vast=0.,om=0.,zij=1.; bool zat=false,opBrug=false;

    // The ride that belongs to a part, and what the game offers there.
    static bool Hoort(int d,Rit r) { switch(d) { case DBal: return r==Rit::Bal; case DVlot: return r==Rit::Vlot; case DKanon: case DZeekanon: return r==Rit::Kogel; case DVleugels: return r==Rit::Vlieg; case DMijn: return r==Rit::Trein; case DSteen: return r==Rit::Lift || r==Rit::Vlieg; case DTouw0: case DTouw1: case DTouw2: return r==Rit::Touw; case DVis: return r==Rit::Bel; case DKwal: return r==Rit::Kwal || r==Rit::Vogel; default: return false; } }
    static Aanbod Wil(int d) { switch(d) { case DBal: return Aanbod::Bal; case DVlot: return Aanbod::Vlot; case DKanon: case DZeekanon: return Aanbod::Kanon; case DVleugels: return Aanbod::Pak; case DMijn: return Aanbod::Instappen; case DSteen: return Aanbod::Steen; case DTouw0: case DTouw1: case DTouw2: return Aanbod::Touw; case DGoud: return Aanbod::Kist; case DKwal: return Aanbod::Kwal; default: return Aanbod::Niets; } }
    static int Huis(int d) { return d>=DTouw0 && d<=DZeekanon?d-DTouw0:-1; }

    // Where he walks to now, and how close he must come. True: that is the end of the walk.
    bool Heen(const Kern& k,const Pose& p,V& q,double& dicht)
    {
        const V me{p.x,p.y,p.z}; dicht=2.;
        switch(deel) {
        case DBal: case DThuis: q=Bal::Start(); return true;
        case DVlot: q=Vlot::Steiger(); return true;
        case DKanon: q=Kanon::Van(0).at; dicht=2.8; return true;
        case DVleugels: q=Lucht::Start(0); dicht=1.6; return true;
        case DMijn: { const hol::Plat a=hol::Voor(hol::PoortR+6.,0.); const V b=Berg::Op(Berg::Halte(0)).at; q=punt?V{b.x,b.y,p.z}:V{a.x,a.y,p.z}; dicht=punt?2.3:3.; return punt>0; }      // through the mouth, then to the arrow over the carts
        case DSteen: {      // round over the ring to the foot of the bridge, and over the bridge to the stone in the middle
            const double dx=p.x-hol::Cx,dy=p.y-hol::Cy,r=std::hypot(dx,dy),h=std::atan2(dy,dx),weg=Rond(hol::Poort-h); hol::Plat a{hol::Cx,hol::Cy}; { const hol::Plat m=hol::Voor(58.,0.); if(std::hypot(p.x-m.x,p.y-m.y)<2.6) opBrug=true; else if(r>68.) opBrug=false; } const bool brug=opBrug || std::abs(weg)*r<1.6 || r<13.;      // once at the mouth of the bridge he walks at the arrow, as a child does
            if(!brug) a=std::abs(weg)<.06?hol::Voor(58.,0.):hol::Pool(61.,h+std::clamp(weg,-.22,.22)); q={a.x,a.y,p.z}; dicht=brug?1.5:.6; return brug; }
        case DGoud: q=Diep::Troon(); dicht=2.4; return true;
        case DKwal: q=Diep::Kwal(); dicht=2.6; return true;
        case DVis: q=k.diep.vis; dicht=.5; return true;
        default: break; }
        const int nr=Huis(deel); if(nr<0) { q=me; return false; }
        const Boom::Huis& h=Boom::Van(nr);
        if(p.z<h.at.z-3.) { const Boom::Stam& s=Boom::Klimt(nr); q={s.voet.x+std::cos(s.yaw)*2.,s.voet.y+std::sin(s.yaw)*2.,s.voet.z}; dicht=.8; return true; }      // fallen out: back up the trunk
        // On the planks round the trunk, on the side where the hut is not.
        q=nr<Boom::Touwen?Boom::Lijn(nr).van:Kanon::Van(1).at; dicht=nr<Boom::Touwen?1.1:2.6; const double hier=std::atan2(p.y-h.at.y,p.x-h.at.x),daar=std::atan2(q.y-h.at.y,q.x-h.at.x); double weg=Rond(daar-hier);
        if(std::abs(weg)<.7) return true;
        for(const auto& hut:Boom::Hut_) if(hut.huis==nr) { const double b=Rond(hut.hoek-hier); if((weg>0.)==(b>0.) && std::abs(b)<std::abs(weg)) weg-=weg>0.?6.283185307179586:-6.283185307179586; }
        const double w=hier+(weg>0.?.6:-.6),r=h.r-1.5; q={h.at.x+std::cos(w)*r,h.at.y+std::sin(w)*r,h.at.z}; dicht=.3; return false;
    }

    // Plays one step along. go, viewYaw, boost, up and use say what he does; standing still he keeps looking where he looked.
    void Play(const Game& g,Control& c,double dt)
    {
        c=Control(); const Kern& k=*g.tocht; const Pose& p=g.fleet[size_t(Foot)]; c.viewYaw=p.yaw; t+=dt; rust=std::max(0.,rust-dt); if(deel>=DKlaar) return;
        if(k.on!=Rit::Geen) {
            zat=zat || Hoort(deel,k.on); vast=0.; if(k.on==Rit::Klim) c.go=1.;
            if(k.on==Rit::Trein && k.berg.trein.halte==1 && !k.berg.trein.rijdt && k.since>2.5 && rust<=0.) { c.use=true; rust=1.5; }      // before her nose he gets off
            return; }
        if(g.airborne && deel==DSteen && hol::InLava(p.x,p.y) && p.z<hol::Lava0+8. && std::hypot(p.x-hol::Cx,p.y-hol::Cy)<hol::Oever(std::atan2(p.y-hol::Cy,p.x-hol::Cx))) { opBrug=false; c.go=1.; c.viewYaw=std::atan2(hol::Cy-p.y,hol::Cx-p.x); return; }      // bouncing on the lava he keeps his key down, towards the arrow
        if(g.airborne) { opBrug=false; return; }      // under his parachute, or in a hop
        if(deel==DVlot && g.Swimming() && rust<=0. && k.Wat(g)==Aanbod::Vlot) { c.use=true; rust=1.5; return; }      // slipped into the river: the button is on the screen, he presses it
        const auto Verder=[&] { ++deel; t=0.; rust=1.2; punt=0; zat=false; vast=om=0.; };
        if(zat || (deel==DGoud && k.diep.kist>0.)) { Verder(); return; }
        V q; double dicht=2.; const bool eind=Heen(k,p,q,dicht); const double dx=q.x-p.x,dy=q.y-p.y,ver=std::hypot(dx,dy); const int nr=Huis(deel); const bool onder=nr>=0 && p.z<Boom::Van(nr).at.z-3.;
        if(onder && t>1. && !vielMee) { vielMee=true; ++gevallen; } if(!onder) vielMee=false;
        if(rust>0. && k.berg.nies<=0.) return;
        if(k.berg.nies>0.) return;      // she is going to sneeze: he stands still on the stone
        if(ver>dicht) {
            c.go=nr>=0 && !onder?.55:1.; c.boost=ver>12.; c.viewYaw=std::atan2(dy,dx); if(deel==DVis) { c.boost=true; c.up=std::clamp((q.z-p.z)*.8,-1.,1.); if(std::abs(c.up)<.25) c.up=0.; return; }
            // Something stands in his way: he walks round it, as any child would.
            om=std::max(0.,om-dt); vast=om<=0. && std::abs(p.speed)<.3?vast+dt:0.; if(vast>.5) { vast=0.; om=1.1; zij=-zij; } if(om>0.) c.viewYaw+=1.35*zij; return; }
        if(!eind) { ++punt; return; }
        if(deel==DThuis) { Verder(); return; }
        if(k.Wat(g)==(onder?Aanbod::Klimmen:Wil(deel))) { c.use=true; rust=1.5; }
    }
private:
    bool vielMee=false;
};
}
