// The three suits: putting one on, his buttons, the ground, and free through the air. See IslandHeld.h and IslandHeldKern.h.
#include "IslandHeldKern.h"

namespace island
{
using namespace held;

Heldpak::Heldpak()=default; Heldpak::~Heldpak()=default;
Heldpak::Heldpak(Heldpak&& h) noexcept=default; Heldpak& Heldpak::operator=(Heldpak&& h) noexcept=default;
Heldpak::Heldpak(const Heldpak& h):pak(h.pak),draagt(h.draagt),kern(h.kern?std::make_unique<Kern>(*h.kern):nullptr) {}
Heldpak& Heldpak::operator=(const Heldpak& h) { if(this!=&h) { pak=h.pak; draagt=h.draagt; kern=h.kern?std::make_unique<Kern>(*h.kern):nullptr; } return *this; }

// Somebody else has him: then the suit waits.
static bool Anders(const Game& g)
{
    return g.rail.aboard>=0 || g.fair.Busy() || g.dinos.Busy() || g.dieren.Busy() || g.werf.Busy() || g.dorp.Busy() || g.tocht.Busy() || g.company.Busy() || g.pencil.Busy() || g.spel.busy || g.regie.Busy() || g.klein.Busy() || g.klein.on || g.space.Busy() || g.blokken.loopt;      // among the blocks he digs: there the suit waits
}
bool Kern::Kan(const Game& g) const { return g.active==Foot && !g.swim && g.hoist<=0. && g.riding<0 && g.throne<=0. && !g.Playing() && !g.Splashing() && !g.toybox.open && !Anders(g); }

void Heldpak::Trek(Game& g,Pak welk)
{
    if(!kern) { if(welk==Pak::Geen) return; kern=std::make_unique<Kern>(); }
    if(welk==pak) return;
    if(draagt) Drop(g);
    kern->Tell(welk==Pak::Geen?Zeg::Uit:Zeg::Aan,{g.fleet[Foot].x,g.fleet[Foot].y,g.fleet[Foot].z},1.,int(welk==Pak::Geen?pak:welk));
    pak=kern->pak=welk; kern->aan=0.; kern->Zet(Doet::Loopt); kern->rust=.2;
}
held::Kern& Heldpak::Kern1() { if(!kern) kern=std::make_unique<Kern>(); return *kern; }
void Heldpak::Off() { draagt=false; if(kern) { kern->Zet(Doet::Loopt); kern->rust=.3; kern->drukt=kern->laat=kern->werpt=false; } }
void Heldpak::Drop(Game& g)
{
    if(!draagt || !kern) return;
    Kern& k=*kern; if(k.Kan(g)) { V p=k.at; if(Dicht(g,p)) Vrijplek(g,p); k.at=p; k.v={0.,0.,std::min(0.,k.v.z)}; k.Geef(g,true); }
    Off();
}

void Kern::Hoor(const Control& c,double)
{
    knop=c.up>.5 || c.jump; drukt|=c.jump; werpt|=c.horn; laat|=c.use; haast=c.boost; neer=std::clamp(-c.up,0.,1.);
    const double voor=std::clamp(c.go,0.,1.)-std::clamp(c.brake,0.,1.),opzij=std::clamp(c.steer,-1.,1.);
    zij=opzij; kijk=c.viewYaw; kijkOp=c.viewPitch; wil=std::min(1.,std::hypot(voor,opzij)); if(wil<.08) wil=0.; wilHoek=wil>0.?Rond(kijk+std::atan2(opzij,voor)):kijk;
}
void Heldpak::Keys(Game& g,Control& c)
{
    if(!kern || pak==Pak::Geen) return;
    // In the water he swims as always. Whoever keeps the button down at the surface leaps out of it by himself, and from there the suit has him again.
    if(!draagt && !kern->Kan(g)) { if(kern->dobbert>.6) { kern->dobbert=0.; c.jump=true; kern->Hoor(c,0.); } return; }
    Kern& k=*kern; k.Hoor(c,0.);
    // In the suit jumping is its own; what he does with E stays as it is while his feet are on the ground.
    c.jump=false; if(draagt) c.use=false; else k.laat=false;
}
void Heldpak::Step(Game& g,const Control& c,double dt)
{
    if(!kern) return;
    Kern& k=*kern; k.klok+=dt; k.aan+=dt; if(pak==Pak::Geen) { if(k.net.vliegt || !k.zeilen.empty()) k.Springt(g,dt); return; }
    if(g.active==Foot && g.swim) { k.zwom=k.klok; k.dobbert=c.up>.5 && g.Under()<.5 && g.hoist<=0.?k.dobbert+dt:0.;
        // Came up with the button down, he does not stop at the surface first: out in one go, like a dolphin.
        k.stijgt=c.up>.5?k.stijgt+(g.Under()>.5?dt:0.):0.; if(k.dobbert>0. && k.stijgt>.35) { k.dobbert=1.; k.stijgt=0.; } } else k.dobbert=k.stijgt=0.;
    if(!k.Kan(g)) { if(draagt) Off(); k.drukt=k.laat=k.werpt=false; k.at={g.fleet[Foot].x,g.fleet[Foot].y,g.fleet[Foot].z}; return; }      // while the suit waits it does keep up with where he is
    // Somebody put him down elsewhere in the meantime.
    const Pose& p=g.fleet[Foot]; if(draagt && std::hypot(std::hypot(p.x-k.at.x,p.y-k.at.y),p.z-k.at.z)>5.) Off();
    k.Stap(g,c,dt); draagt=k.doet!=Doet::Loopt;
}
held::Lens Heldpak::Kijkt(const Game& g) const { return kern && pak!=Pak::Geen && (draagt || (kern->na>0. && kern->Kan(g)))?kern->Kijkt(g):held::Lens{}; }

namespace held
{
void Kern::Neem(const Game& g)
{
    const Pose& p=g.fleet[Foot]; at={p.x,p.y,p.z}; koers=p.yaw; v=Richting(p.yaw)*p.speed; v.z=g.airborne?p.vz:0.; worp=groei=0.;
}
void Kern::Geef(Game& g,bool terug) const
{
    Pose& p=g.fleet[Foot]; p.x=at.x; p.y=at.y; p.z=at.z; p.speed=Plat(v); p.vz=v.z; p.yaw=Rond(koers); p.pitch=p.bank=0.; g.airborne=true; g.chute=g.skydive=false;
    if(terug) { if(p.speed>.5 && std::cos(std::atan2(v.y,v.x)-koers)>-.2) p.yaw=std::atan2(v.y,v.x); else if(p.speed>.5) p.speed=0.; p.speed=std::min(p.speed,8.5); g.airTime=0.; }
}

void Kern::Stap(Game& g,const Control&,double dt)
{
    sinds+=dt; rust=std::max(0.,rust-dt); kijkt=std::max(0.,kijkt-dt); haakrust=std::max(0.,haakrust-dt); rukrust=std::max(0.,rukrust-dt); muurrust=std::max(0.,muurrust-dt); wiluit=std::max(0.,wiluit-dt); zoekrust=std::max(0.,zoekrust-dt); if(doet!=Doet::Boog) route.clear(); na=std::max(0.,na-dt); raakte+=dt; hulpt=std::max(0.,hulpt-dt); if(hulpt>0. || net.mikt) { V q; if(Vraagt(g,hulp,7.,4.,q)) hulp=q; }
    if(werpt && Helpt(g)) werpt=false;
    houdt=knop?houdt+dt:0.; los=knop?0.:los+dt;
    const bool liep=doet==Doet::Loopt; const V was=at;
    if(liep) { Neem(g); at=was; Grond(g,dt); }
    else {
        lucht+=dt;
        switch(doet) {
            case Doet::Vliegt: Vlucht(g,dt); break;
            case Doet::Muur: Muren(g,dt); break;
            case Doet::Plafond: Plafonds(g,dt); break;
            case Doet::Zit: Zitten(g,dt); break;
            case Doet::Zwaai: Zwaaien(g,dt); break;
            case Doet::Zweeft: Zweven(g,dt); break;
            case Doet::Boog: Bogen(g,dt); break;
            case Doet::Hangt: Hangen(g,dt); break;
            case Doet::Knielt: Knielen(g,dt); break;
            case Doet::Zeilt: Zeilen(g,dt); break;
            case Doet::Loopt: break;
        }
        // The end of the world turns him round, softly; and nobody goes higher than the clouds.
        if(const double ver=Outward(at.x,at.y)-4600.;ver>0.) { const V in=Een({110.-at.x,-at.y,0.}); v=v+in*(std::min(60.,ver*.35)*dt); if(ver>240.) { const double uit=-Punt(v,in); if(uit>0.) v=v+in*uit; V w; Ga(g,at,in*(20.*dt),w); } }
        if(at.z>880. && v.z>0.) v.z*=1.-Traag(dt,.02*(at.z-880.));
        if(!std::isfinite(at.x+at.y+at.z+v.x+v.y+v.z)) { at=was; v={}; Zet(Doet::Vliegt); }
        // Whatever happens, he never stays inside something.
        if(doet!=Doet::Boog && klok-zwom>.6 && Dicht(g,at,Dik-.06,Lang-.06)) { if((vast+=dt)>.06 && Wring(g)) vast=0.; else if(vast>.2) { V p=at; if(Vrijplek(g,p)) { ++gered; vast=0.; Schuif(p,.12,{}); } } } else vast=0.;
        // In the air or on a wall, wanting on, and for a second no hand's breadth further: off that wall, or out of there.
        if(!(wil>.3 || knop) || doet==Doet::Zit || doet==Doet::Boog || doet==Doet::Hangt || Lengte(at-plek)>.35) { plek=at; plekt=0.; }
        else if((plekt+=dt)>1. && doet!=Doet::Plafond) { plekt=0.; if(doet==Doet::Muur) { v=wand*2.5+Richting(wilHoek)*(wil*2.); v.z=1.; kwijt=1.; kijkt=.3; worp=groei=0.; Zet(Doet::Vliegt); Tell(Zeg::Los,at); } else if(!Wring(g,true)) Zoekweg(g); }
        const bool weg=doet==Doet::Loopt; Geef(g,weg); na=1.1; if(!weg) { g.airTime+=dt; g.airborne=doet!=Doet::Zit; }
    }
    if(net.vliegt || !zeilen.empty() || werpt) Netten(g,dt);
    drukt=laat=werpt=false;
}

// The nearest thing that asks for a hero, seen from `van` and best where he looks.
bool Kern::Vraagt(const Game& g,const V& van,double ver,double breed,V& uit) const
{
    double least=1.e9; for(const regie::V& c:g.regie.scene.calls) { const V p{c.x,c.y,c.z},d=p-van; const double far=Lengte(d); if(far>ver) continue; const double af=breed>3.2 || Plat(d)<3.?0.:std::abs(Rond(std::atan2(d.y,d.x)-kijk)); if(af>breed || far+af*14.>=least) continue; least=far+af*14.; uit=p; }
    return least<1.e8;
}
// The button of his net or his hook, with somebody near who needs it: it goes there by itself, and always arrives.
bool Kern::Helpt(const Game& g)
{
    const V hand=at+V{0.,0.,1.4}; V q; if(net.vliegt || hulpt>.3 || !Vraagt(g,hand,52.,1.2,q)) return false;
    if(!Zicht(g,hand,q,.86)) return false;
    hulp=q; if(pak==Pak::Spinner) { net.vliegt=net.mikt=true; net.t=0.; net.at=hand; net.v=Een(q-hand)*36.; Tell(Zeg::Net,hand); }
    else { hulpt=.9; raakt=q; raakte=0.; Tell(Zeg::Haak,q); }
    return true;
}

// On his own feet. The suit only looks whether there is a reason to take over: he jumps, he falls, or he runs into something high.
void Kern::Grond(Game& g,double dt)
{
    const Pose& p=g.fleet[Foot]; const V hier{p.x,p.y,p.z}; const double ging=std::min(10.,std::hypot(hier.x-at.x,hier.y-at.y)/std::max(1.e-6,dt)); at=hier;
    if(!g.airborne) {
        lucht=0.;
        // Under a roof without an edge that he can reach (a porch with a beam in front): out along the ground, and up from there.
        if(wiluit>0. && (wil>.3 || knop) && rust<=0.) { wiluit=0.; if(Eruit(g,7.)) return; }
        bool laagdak=(drukt || houdt>.10 || !zeilen.empty()) && Dicht(g,at+V{0.,0.,.65},Dik-.06,1.3); if(laagdak && rust<=0. && (drukt || houdt>.10)) { if(Eruit(g)) return; laagdak=false; }
        if(!laagdak) for(Zeil& z:zeilen) if(z.rond && std::hypot(at.x-z.a.x,at.y-z.a.y)<z.half*.8 && std::abs(at.z-z.a.z)<.7) { Neem(g); v.z=10.5; at.z+=.01; groei=worp=0.; z.veer=0.; Zet(Doet::Vliegt); Tell(Zeg::Veer,z.a,1.); return; }      // a net on the ground throws up whoever steps on it
        if(werpt && pak==Pak::Nachtuil && haakrust<=0.) { at.z+=.01; if(Haak(g,true)) return; }     // his hook, up to the edge he looks at
        if(rust<=0. && !laagdak && (drukt || (houdt>.10 && sinds>.12))) { Spring(g); return; }                 // whoever keeps it down goes on by himself
        if(pak!=Pak::Spinner || wil<.3 || rust>0.) { duwt=0.; return; }
        Raak c; const V w=Richting(wilHoek); V q=at+w*.12; q.z+=.02; const bool raak=Diepst(g,{at.x,at.y,q.z},q,Dik,Lang,c) && std::abs(c.n.z)<.5;
        const bool binnen=g.Roof(at.x,at.y,at.z)<at.z+7.; const double hoog=c.top-at.z,recht=-Punt(w,c.n);
        if(!raak || c.paal || (binnen && muurrust>0.) || recht<(binnen || hoog<=1.2?.7:.45) || (ging>1.6 && (binnen || hoog<=1.2)) || hoog<.5) { duwt=0.; return; }
        duwt+=dt; if(Dicht(g,at+V{0.,0.,.12},.16,1.2)) { duwt=0.; return; }                                     // the game has him half under a rock: first out of there
        if(hoog<=1.2) { if(duwt>.22) { v=w*3.2; v.z=std::sqrt(2.*Val*(hoog+.22)); at.z+=.01; groei=worp=0.; lucht=0.; Zet(Doet::Vliegt); Tell(Zeg::Sprong,at,.5); } return; }
        if(duwt>(binnen?.35:recht>.8?.04:.12)) { op=2.; langs=ging*std::sqrt(std::max(0.,1.-recht*recht))*(Punt(w,V{-c.n.y,c.n.x,0.})<0.?-1.:1.); at.z+=.02; lucht=0.; Vast(c.n,false,c.top); }
        return;
    }
    // In the air without the suit: off an edge, or thrown up by something. After a moment, or as soon as he asks for it, it is the suit's. Whoever turns a somersault may finish it.
    lucht+=dt; if(at.z<.35 && Terrain(at.x,at.y)<-1.2 && g.fleet[Foot].vz<=0.) return;                                      // into the water, as always
    if(rust>0. || (g.salto>0. && !drukt) || (lucht<.7 && Dicht(g,at,Dik-.06,Lang-.06))) return;
    if(drukt || lucht>.22 || (knop && houdt>.12)) { Neem(g); g.chute=g.skydive=false; const bool zee=knop && klok-zwom<1. && v.z>-2.; if(zee) { v.z=std::max(v.z,8.6); groei=.22; Tell(Zeg::Sprong,at); } Zet(Doet::Vliegt);
        // Out of the water on his threads: one long bow the way he looks, and never back into it after a little hop.
        if(zee && pak==Pak::Spinner && g.Roof(at.x,at.y,at.z)>at.z+9.) { trekV=Richting(wil>.3?wilHoek:kijk)*11.; trekt=.5; v.z=6.5; groei=0.; worp=13.; kijkt=.3; } if(drukt && pak==Pak::Nachtuil) houdt=std::max(houdt,.01); }
}
// Straight there, close along the ground, in the time that takes.
void Kern::Schuif(const V& naar,double minst,const V& weg)
{
    const V d=naar-at; Bocht b; b.a=at; b.d=naar; b.duur=std::clamp(Lengte(d)/10.,minst,1.6); b.b=at+d*.33; b.c=at+d*.67; b.na=Doet::Vliegt; b.weg=weg; b.kruipt=true; boog=b; Zet(Doet::Boog);
}
// Under something so low that he has no room to jump (a rock that hangs over): first out from under it, along the ground, to the nearest place with open air above it.
bool Kern::Eruit(Game& g,double tot)
{
    // Is there no open air that near, then a place where he can stand is good too: from there he walks on.
    // Was he here just now as well (forward goes in under it again), then this time to where the sky is open, and in one leap over the thing itself.
    const bool weer=klok-knelt<5. && Lengte(at-knel)<9.; const double lucht1=tot<16.?7.5:4.;
    double kost=1.e9; V uit; bool ruim=true,over=false;
    for(int keer=weer?-1:0;keer<2 && kost>1.e8;keer++) for(int k=0;k<20;k++) { ruim=keer<=0; over=keer<0; if(!ruim && (tot<16. || (!k && Zoekweg(g)))) { if(tot<16.) break; return true; } const V r=Richting(koers+k*Pi_/10.); V q=at; for(double e=.35;e<(ruim?tot:4.);e+=.35) {
        { const double f=Bodem(g,at.x+r.x*e,at.y+r.y*e,q.z+.35); if(f<q.z-1.) break; q=at+r*e; q.z=f; } if(Dicht(g,q+V{0.,0.,.2},Dik-.1,e<4.?.5:.9)) break;
        const double k1=e*(1.25-.25*std::cos(k*Pi_/10.)); if(k1>=kost) break;
        if(!Dicht(g,q+V{0.,0.,.05},ruim?Dik+.1:Dik+.02,!ruim?Lang+.04:over?14.:lucht1)) { kost=k1; uit=q+V{0.,0.,.05}; break; } } }
    if(kost>1.e8) return false;
    knel=uit; knelt=klok;
    const V d=uit-at,r=Een({d.x,d.y,0.}); Schuif(uit,ruim?.15:.12,ruim?r*1.5+V{0.,0.,over?17.:9.5}:r*2.5+V{0.,0.,1.}); Tell(Zeg::Sprong,at,.6); return true;
}
// No straight way out: then round the corners, feeling his way over the ground, up to seven metres far, to the first place where he can stand up and jump.
bool Kern::Zoekweg(Game& g)
{
    if(zoekrust>0.) return false;
    zoekrust=1.; constexpr int N=24,B=2*N+1; constexpr double Vak=.3; struct Plek { float z; short van; }; std::vector<Plek> p(size_t(B*B),Plek{0.f,-2}); std::vector<int> rij; const int begin=N*B+N; p[size_t(begin)]={float(at.z),-1}; rij.push_back(begin);
    static constexpr int Dx[]={1,-1,0,0,1,1,-1,-1},Dy[]={0,0,1,-1,1,-1,1,-1};
    for(size_t k=0;k<rij.size();k++) {
        const int nu=rij[k],i=nu%B,j=nu/B; const double z=double(p[size_t(nu)].z); const V hier{at.x+(i-N)*Vak,at.y+(j-N)*Vak,z};
        if(k && !Dicht(g,hier+V{0.,0.,.05},Dik+.05,3.)) {
            route.clear(); for(int n=nu;n!=begin;n=p[size_t(n)].van) route.push_back({at.x+(n%B-N)*Vak,at.y+(n/B-N)*Vak,double(p[size_t(n)].z)+.03}); const V eerst=route.back(); route.pop_back(); Schuif(eerst,.05,{}); boog.weg=V{0.,0.,1.}; return true; }
        for(int r=0;r<8;r++) { const int a=i+Dx[r],b=j+Dy[r]; if(a<0 || b<0 || a>=B || b>=B) continue; Plek& q=p[size_t(b*B+a)]; if(q.van!=-2) continue; const double x=at.x+(a-N)*Vak,y=at.y+(b-N)*Vak,f=Bodem(g,x,y,z+.45); if(f>z+.45 || f<z-2.5 || Dicht(g,{x,y,f+.15},.2,.97)) continue; q={float(f),short(nu)}; rij.push_back(b*B+a); }
    }
    return false;
}
// `open`: to where there is room above him too (from under the eaves, out of a gap between two houses).
// Between two walls that stand closer together than he is wide (the game lets him fall in there): he wriggles out along the open side of it, or up.
bool Kern::Wring(Game& g,bool open)
{
    double kost=1.e9; V uit; const V hier=at+V{0.,0.,.1};
    for(int k=0;k<26;k++) {
        const V r=k==24?V{0.,0.,1.}:k==25?V{0.,0.,-1.}:Richting(k%16*Pi_/8.,k<16?0.:.8);
        for(double e=.12;e<9.;e+=.12) { const V q=hier+r*e; if(Dicht(g,q+V{0.,0.,.2},.09,.9)) break; const double k1=e*(k==25?2.:1.); if(k1>=kost) break; if(!Dicht(g,q,Dik+.03,open?Lang+3.5:Lang+.05)) { kost=k1; uit=q; break; } }
    }
    if(kost>1.e8) return false;
    const V d=uit-at; Bocht b; b.a=at; b.d=uit; b.duur=std::clamp(Lengte(d)/7.,.12,.9); b.b=at+d*.33; b.c=at+d*.67; b.na=Doet::Vliegt; b.weg=Een(d)*2.5+V{0.,0.,open?5.:0.}; b.kruipt=true; boog=b; kwijt=1.; Zet(Doet::Boog); return true;
}
void Kern::Spring(Game& g)
{
    if(wil>.3) { const double hoe=std::max(Plat(v),5.5); v=Richting(wilHoek)*hoe; koers=wilHoek; }
    v.z=pak==Pak::IJzerpak?7.6:8.6; groei=.22;
    // Up a hill he jumps as steeply as the hill is: one long leap, no hopping.
    if(const double vh=Plat(v);vh>2.) { const V r=v*(1./vh); double helt=0.; for(double e:{2.5,5.,8.}) { const V q=at+V{r.x,r.y,0.}*e; helt=std::max(helt,(Land(g,q.x,q.y,at.z+e*1.7)-at.z)/e); } if(helt>.35) { helt=std::min(helt,1.7)-.35; v.z+=7.*helt; const double k=std::max(.6,1.-.35*helt); v.x*=k; v.y*=k; } }
     worp=0.; lucht=0.; at.z+=.01; Zet(Doet::Vliegt); Tell(Zeg::Sprong,at);
}

bool Kern::Neer(Game& g,const Stoot& s)
{
    // Water: just above it he is given back, and then he dives in as always.
    const Basin* bad=g.Pool(at.x,at.y,at.z); const double peil=bad?bad->level:0.,bodem=bad?g.PoolBed(*bad,at.x,at.y,at.z):Terrain(at.x,at.y);
    const bool nat=at.z<peil+.35 && (v.z<1. || klok-zwom>1.) && bodem<peil-1.2 && !(s.vloer && at.z>peil+.05);
    if(!nat && !s.vloer) return false;
    if(nat) { at.z=std::min(at.z,peil+.3); v.z=std::min(v.z,-2.); }
    else at.z+=.004;
    Zet(Doet::Loopt); rust=.04; if(!nat) Tell(Zeg::Plof,at,std::clamp(std::abs(v.z)/12.,.2,1.5)); return true;
}

// Free through the air: after a jump, a throw or the edge of a roof.
void Kern::Vlucht(Game& g,double dt)
{
    const double val=v.z; double vh=Plat(v);
    if(wil>.05) {
        // He steers it: slow, straight to where he wants; fast, in a bend.
        const V w=Richting(wilHoek)*wil; const double ga=vh>.5?std::atan2(v.y,v.x):wilHoek,scheef=Rond(wilHoek-ga);
        if(vh<8.) { const V wens1=w*7.; const V d{wens1.x-v.x,wens1.y-v.y,0.}; const double l=Plat(d),k=std::min(l,15.*dt); if(l>1.e-6) v=v+d*(k/l); }
        else { v=Draai(v,std::clamp(scheef*2.,-1.,1.)*dt); if(std::cos(scheef)<-.2) { const double k=std::max(0.,1.-9.*dt/vh); v.x*=k; v.y*=k; } }
        if(vh<8.) koers=Rond(koers+Rond(wilHoek-koers)*Traag(dt,9.));
    } else if(!knop && vh<8.) { const double k=1.-Traag(dt,.8); v.x*=k; v.y*=k; }
    vh=Plat(v); if(vh>=3.) koers=Rond(koers+Rond(std::atan2(v.y,v.x)-koers)*Traag(dt,8.));
    if(trekt>0.) { trekt-=dt; const V d{trekV.x-v.x,trekV.y-v.y,0.}; const double l=Plat(d),k=std::min(l,42.*dt); if(l>1.e-6) v=v+d*(k/l); }
    if(groei>0.) { if(knop) v.z+=9.*dt; groei=knop?groei-dt:0.; }
    V p=at,w1=v; Vrij1(p,w1,worp,0.,0.,dt); const V weg=p-at; v=w1;
    // From very high he falls faster, so that the way down never gets dull; near the ground no faster than ever.
    const double onder=at.z-Land(g,at.x,at.y,at.z),most=26.+std::clamp((onder-120.)*.1,0.,24.); if(v.z<-most) v.z=Naar(v.z,-most,30.*dt);
    // The last metres the air under him gives: he comes down hard enough for a hero, and never like a brick.
    if(v.z<-9.5) if(const double rek=(v.z*v.z-81.)/58.;at.z-Bodem(g,at.x,at.y,at.z)<rek+.4) v.z=Naar(v.z,-9.,45.*dt);
    const V van=at; Stoot s=Ga(g,at,weg,v);
    if(s.vloer && val>4. && at.z-van.z<val*dt+.1 && at.z>Terrain(at.x,at.y)+.5) { s.vloer=false; v.z=val; }      // on his way up he brushes an edge: that is no landing (a slope he flies into is)
    if(v.z<0. && Veert(g,van,at,v)) { worp=groei=0.; lucht=0.; sinds=0.; return; }
    if(s.dak && val>0.) { v.z=std::min(v.z,0.); worp=groei=0.; }
    if(val<-1. && Reus(g,s)) return;
    if(Neer(g,s)) { v.z=std::min(val,-.01); return; }
    if(s.wand && pak==Pak::Spinner) { Pak1(g,s,w1); if(doet!=Doet::Vliegt) return; }
    if(s.dak && pak==Pak::Spinner && knop && houdt>.25 && muurrust<=0. && at.z-Bodem(g,at.x,at.y,at.z)>.8) { plafond=at.z+Lang; v={}; uitweg=false; paalt=0.; Zet(Doet::Plafond); Tell(Zeg::Hang,at); return; }
    const double grond=at.z-Bodem(g,at.x,at.y,at.z);
    // The top of a post draws him a little: he sits down on it, like a bird.
    if(!knop && pak!=Pak::IJzerpak && v.z<-1. && sinds>.3 && grond>1.6) if(V top;Paaltop(g,at+v*.12,1.3,top) && at.z>top.z-.2 && at.z<top.z+2.6 && Boogje(g,top,.25,std::clamp(Lengte(top-at)/std::max(6.,Lengte(v)),.12,.35),Doet::Zit,{},{})) { Tell(Zeg::Zit,top); return; }
    switch(pak) {
        case Pak::Spinner: if(knop && houdt>.12 && v.z<1. && worp<=0. && (v.z<-.36*Plat(v) || Plat(v)<13.) && kijkt<=0.) { if(!Draad(g)) { kijkt=.09; if(v.z<-.5 && grond>1.8 && houdt>.25 && !(houvast && grond>9.+v.z*v.z*.022)) { bank=0.; duwt=0.; Zet(Doet::Zeilt); kijkt=.35; Tell(Zeg::Cape,at); } } } break;
        case Pak::Nachtuil:
            if(((knop && houdt>.12 && v.z<5. && grond<16.) || werpt) && haakrust<=0. && Haak(g,werpt)) return;
            if(((knop && houdt>.12 && v.z<1.) || lucht>1.1) && grond>2.2) { snel=std::max(9.,Lengte(v)); helling=std::atan2(v.z,std::max(2.,Plat(v))); if(Plat(v)>2.) koers=std::atan2(v.y,v.x); bank=0.; wijkt=0.; Zet(Doet::Zweeft); Tell(Zeg::Cape,at); }
            break;
        case Pak::IJzerpak: if((knop && houdt>.12) || (drukt && sinds>.1) || (lucht>.45 && grond>3.)) { snelt=0.; daalt=false; Zet(Doet::Hangt); Tell(Zeg::Op,at); } break;
        case Pak::Geen: break;
    }
}

// Along an arc that is already known.
bool Kern::Boogje(const Game& g,const V& naar,double hoog,double duur,Doet dan,const V& weg,const V& buiten)
{
    Bocht b; b.a=at; b.d=naar; b.duur=std::max(.06,duur); b.na=dan; b.weg=weg; const double rek=b.duur/3.,vaart=Lengte(v);
    b.b=at+v*(rek*std::min(1.,40./std::max(1.,vaart))); if(hoog>-90. && b.b.z<std::max(at.z,naar.z)+hoog) b.b.z+=(std::max(at.z,naar.z)+hoog-b.b.z)*.6;
    b.b.z=std::max(b.b.z,std::min(at.z,Land(g,b.b.x,b.b.y,at.z+.6)+.3));                                             // out of a dive the bow bends before the ground
    b.c=naar-weg*rek+buiten; if(hoog>-90.) b.c.z=std::max(b.c.z,naar.z+hoog);
    const double lang1=Lengte(naar-at); const int n=std::clamp(int(lang1/.33)+3,5,140);
    for(int i=1;i<n;i++) { const double t=double(i)/n,u=1.-t; const V q=b.a*(u*u*u)+b.b*(3.*u*u*t)+b.c*(3.*u*t*t)+b.d*(t*t*t); if(Dicht(g,q,Dik-.08,Lang-.1)) return false; }
    boog=b; Zet(Doet::Boog); return true;
}
void Kern::Bogen(Game& g,double dt)
{
    boog.t=std::min(1.,boog.t+dt/boog.duur); const double t=boog.t,u=1.-t; const V was=at;
    at=boog.a*(u*u*u)+boog.b*(3.*u*u*t)+boog.c*(3.*u*t*t)+boog.d*(t*t*t);
    at.z=std::max(at.z,boog.kruipt?std::min(std::max(at.z,was.z)+.3,Land(g,at.x,at.y,was.z+.6)):Land(g,at.x,at.y,was.z+.6)); if(dt>0.) v=(at-was)*(1./dt);      // along the ground, over what it does on the way, and never through it
    if(Plat(v)>2. && boog.na!=Doet::Muur) koers=Rond(koers+Rond(std::atan2(v.y,v.x)-koers)*Traag(dt,9.));
    if(t<1.) return;
    if(!route.empty()) { const V naar=route.back(); route.pop_back(); const V weg=boog.weg; Schuif(naar,.05,weg); return; }
    v=boog.weg; const Doet dan=boog.na; groei=worp=0.;
    if(dan==Doet::Zit) v={}; 
    if(dan==Doet::Loopt) { const Stoot s=Ga(g,at,{0.,0.,-.05},v); if(!s.vloer) { Zet(Doet::Vliegt); return; } Neer(g,s); return; }
    Zet(dan);
}

// On top of a lamp post, a mast or a tree.
bool Kern::Paaltop(const Game& g,const V& p,double ver,V& top) const
{
    double best=ver; bool ja=false;
    g.crash.Posts(p.x,p.y,ver+.5,[&](int,const Frail& f) { Block b{}; if(!Crash::Upright(f,b) || f.high<2.2 || b.halfX>.7 || b.halfY>.7) return; const double d=std::hypot(b.x-p.x,b.y-p.y); if(d<best && std::abs(b.top-p.z)<3.) { best=d; top={b.x,b.y,b.top}; ja=true; } });
    g.crash.Walls(g.walls).Near(p.x,p.y,ver+.5,[&](int i) { const Block& b=g.walls[size_t(i)]; if(b.halfX>.5 || b.halfY>.5 || b.goes) return; const double d=std::hypot(b.x-p.x,b.y-p.y); if(d<best && std::abs(b.top-p.z)<3. && b.top-Land(g,b.x,b.y,p.z)>2.2) { best=d; top={b.x,b.y,b.top}; ja=true; } });
    return ja && !Dicht(g,top+V{0.,0.,.05},Dik,Lang);
}
void Kern::Zitten(Game& g,double)
{
    v={}; if(wil>.1) koers=Rond(koers+Rond(wilHoek-koers)*.2);
    Raak c; const bool staat=Diepst(g,at+V{0.,0.,.1},at-V{0.,0.,.1},Dik,Lang,c) || Bodem(g,at.x,at.y,at.z)>at.z-.15;      // it was knocked over: he falls
    if(drukt || (knop && houdt>.3)) { v=Richting(wilHoek)*6.; v.z=11.; koers=wilHoek; groei=0.; Zet(Doet::Vliegt); Tell(Zeg::Sprong,at); }
    else if(wil>.3 && sinds>.25) { v=Richting(wilHoek)*5.; v.z=4.2; koers=wilHoek; groei=0.; Zet(Doet::Vliegt); Tell(Zeg::Sprong,at,.5); }
    else if(laat || !staat) { v={}; Zet(Doet::Vliegt); }
}

// How his suit is seen best. The camera itself decides how it gets there. Never faster round than the wings of the long adventure do it.
Lens Kern::Kijkt(const Game&) const
{
    Lens l; l.on=true; l.yaw=koers; l.vangt=doet!=Doet::Vliegt && doet!=Doet::Loopt; const double hard=Lengte(v); l.recht=hard>7. || klok-zwom<1.5;
    switch(doet) {
        case Doet::Loopt: l.volgt=1.6*Zacht(1.-na); l.meest=.5; l.pitch=-.165; l.ver=5.1; l.hoog=1.18; l.wijd=79.; l.traag=4.2+1.8*Zacht(1.1-na); l.recht=false; break;       // just down again: over into the ordinary picture
        case Doet::Muur: l.yaw=std::atan2(-wand.y,-wand.x); l.volgt=.7; l.meest=.45+.3*Zacht((std::abs(Rond(l.yaw-kijk))-1.3)/.8); l.pitch=.06-(op>1. && sinds>.25?.2*Zacht(1.-(klom-at.z-1.5)/7.):0.);      // near the top the lens rises already, so that it looks over the edge when he gets there; and on the other side of the house it does not dawdle
            l.ver=5.; l.hoog=1.1; l.traag=5.; l.recht=true; break;
        case Doet::Plafond: l.volgt=.3; l.meest=.3; l.pitch=.02; l.ver=4.8; l.hoog=.7; l.recht=true; break;
        case Doet::Zit: case Doet::Knielt: l.volgt=0.; l.ver=4.8; l.pitch=-.18; break;
        case Doet::Zweeft: l.volgt=1.2; l.meest=.5; l.pitch=std::clamp(-.2+.35*helling,-.45,-.08); l.ver=4.9+std::clamp((hard-20.)*.02,0.,.5); l.wijd=79.+std::clamp((hard-20.)*.25,0.,5.); l.traag=5.; break;
        case Doet::Zeilt: l.volgt=1.2; l.meest=.5; l.pitch=-.18; l.ver=6.2; l.wijd=80.; l.traag=4.; break;
        case Doet::Hangt: l.volgt=hard>3.?1.1:0.; l.meest=.55; l.pitch=-.16; l.ver=4.7; l.wijd=79.+std::clamp((hard-14.)*.2,0.,6.); l.traag=5.; break;
        default: l.volgt=hard>4.?1.2:0.; l.meest=.5; l.pitch=-.16; l.ver=5.1+std::clamp((hard-8.)*.02,0.,.5); l.wijd=79.+std::clamp((hard-10.)*.25,0.,5.); l.traag=doet==Doet::Vliegt?3.6+Zacht(sinds/.5):4.6; break;
    }
    return l;
}
double Kern::Sluit(double aan,int i) { return Zacht(std::clamp((aan-.1*i)/.6,0.,1.)); }
Houding Kern::Staat(const Game& g) const
{
    Houding h; h.doet=int(doet); h.pak=int(pak); h.beurt=zwaaien+rukken; h.sinds=sinds; h.koers=koers; h.op=op; h.langs=langs; h.bank=bank; h.helling=helling; h.snel=snel; h.klapt=klapt; h.boog=boog.t; h.lucht=lucht; h.trekt=trekt; h.v=v; h.wand=wand; h.knop=knop;
    h.ruimte=at.z-Bodem(g,at.x,at.y,at.z); h.strak=doet==Doet::Zwaai && slinger.strak; h.hoek=slinger.hoek; h.draad=(doet==Doet::Zwaai && slinger.gooit) || (doet==Doet::Vliegt && trekt>.1 && rukrust>0.); h.touw=doet==Doet::Boog && boog.touw;
    h.haak=(doet==Doet::Zwaai?slinger.haak:haak)-at; if(hulpt>0. && !h.draad && !h.touw) { h.helpt=h.touw=true; h.haak=hulp-at; }
    return h;
}
}
}
