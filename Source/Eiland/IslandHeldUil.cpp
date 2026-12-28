// Nachtuil: on his cape through the air, longer and calmer than the wings, with a dive for speed; and a hook on a rope that pulls him up to the edge of a roof.
// The cape keeps what he has: speed becomes height and height becomes speed. Whoever keeps the button down hooks on by himself where it gets low, and never comes to an end.
#include "IslandHeldKern.h"

namespace island::held
{
namespace { constexpr double Reis=21.,Glij=.066,Snelst=46.,Bocht1=.62; }                           // his ordinary speed, how steeply he then goes down, and how fast he may turn

void Kern::Zweven(Game& g,double dt)
{
    const double grond=Land(g,at.x,at.y,at.z),hoog=at.z-grond,vloer=Bodem(g,at.x,at.y,at.z),over=at.z-vloer; klapt+=dt;
    if(laat && over>3.) { v=Richting(koers)*std::min(snel,9.); v.z=-3.; lucht=-1.5; Zet(Doet::Vliegt); Tell(Zeg::Dicht,at); return; }          // the cape shut: down
    // A tap: one beat of the cape, a little up. Kept down where it gets low or where something stands before him: the hook.
    if(drukt && klapt>1.) { klapt=0.; snel=std::max(snel,15.); helling=std::max(helling,.42); v.z=std::max(v.z,6.5); Tell(Zeg::Klap,at); }
    if(knop && houdt>.12 && haakrust<=0. && (hoog<15. || wijkt>.6) && Haak(g,false)) return;
    // Kept down where there is nothing to hook on (over the sea, over a field): then he beats his cape himself, for ever if he likes.
    if(knop && houdt>.3 && hoog<9. && klapt>1.5 && helling<.05) { klapt=0.; snel=std::max(snel,16.); helling=std::max(helling,.34); Tell(Zeg::Klap,at); }
    if(werpt && haakrust<=.5 && Haak(g,true)) return;

    // Where to. Aside is a bend, forward a little faster, back a flare; with C or circle he dives.
    const double scheef=wil>0.?Rond(wilHoek-koers):Rond(kijk-koers),duik=std::max(neer,haast?.8:0.),rem=wil>0. && std::cos(Rond(wilHoek-kijk))<-.5?wil:0.;
    double draai=rem>0.?std::clamp(zij,-1.,1.)*.5:std::clamp(scheef*1.3,-1.,1.); if(wil<=0. && std::abs(scheef)<.06) draai=0.;
    // What stands before him he goes round, long before he is there.
    if((wijkoud-=dt)<=0.) {
        wijkoud=.1; const double ver=std::max(16.,snel*1.7); const auto vrij=[&](double af,double op1) { return Ruim(g,at+V{0.,0.,std::max(-.3,.4-over)},Richting(koers+af,std::max(helling*.5,-.6*over/ver)+op1),ver,.8,1.9)/ver; };
        const double recht=vrij(0.,0.); if(recht>=.99) { wijkt=0.; wijkOp=0.; }
        else {
            double beste=recht,naar=0.,op1=0.; for(double af:{.3,.65,1.1}) for(double kant:{draai<0.?-1.:1.,draai<0.?1.:-1.}) { const double r=vrij(af*kant,0.)-af*.10; if(r>beste+.03) { beste=r; naar=af*kant; } }
            if(snel>17.) if(const double r=vrij(0.,.35)-.02;r>beste+.03) { beste=r; naar=0.; op1=.5; }
            wijkt=1.-recht; bocht_=naar; wijkOp=op1; }
    }
    if(wijkt>0. && bocht_!=0.) draai=draai*(1.-Zacht(wijkt*2.))+std::clamp(bocht_*2.2,-1.,1.)*Zacht(wijkt*2.);
    bank+=(draai*.75-bank)*Traag(dt,3.2); koers=Rond(koers+bank/.75*Bocht1*std::min(1.,21./std::max(12.,snel))*dt);

    // The way up and down. On its own it settles at the ordinary speed; too fast means up, too slow means down a little.
    double wens1=-Glij+std::clamp((snel-Reis)*(snel>Reis?.030:.022),-.16,.62); if(duik>0.) wens1=wens1*(1.-duik)-.80*duik; if(rem>0.) wens1=std::max(wens1,.10*rem); if(wijkOp>0.) wens1=std::max(wens1,wijkOp);
    // Hills ahead: he rises over them; low over the ground the dive ends by itself.
    const bool landt=duik<=0. && !knop && klapt>.6 && (over<1.4 || (over<4.5 && wijkt<.3));
    double nodig=-1.; for(double t:{.4,.9,1.5,2.2}) { const V q=at+Richting(koers)*(snel*t); const double f=std::max(Land(g,q.x,q.y,at.z+30.),0.)+(landt?.1:t<.5?1.2:2.6),d=(f-at.z)/std::max(4.,snel*t); if(f>at.z-snel*t*.8) nodig=std::max(nodig,d); }
    if(nodig>wens1) wens1=std::min(.9,nodig);
    helling+=std::clamp((wens1-helling)*2.6,-1.1,1.25)*dt; if(klapt<.5) helling=std::max(helling,.30);
    // Air holds back with the square of the speed; a bend costs a little; and a wind along the slope helps whoever would not make it.
    const double rekt=Val*std::sin(Glij)*(snel*snel)/(Reis*Reis)*(1.+.5*std::abs(bank))+(rem>0.?5.*rem:0.); snel+=(-Val*std::sin(helling)-rekt)*dt; if(snel<Reis*.75 && helling>0.) snel+=(Reis*.75-snel)*Traag(dt,2.); snel=std::clamp(snel,over<4.?5.:9.,Snelst);
    v=Richting(koers,helling)*snel;
    if(landt) { // softly: he rounds out, and his feet find the ground at a run
        const double rust1=Zacht((4.5-over)/3.5); snel+=(6.-snel)*Traag(dt,1.5*rust1); v=Richting(koers,helling)*snel; v.z+=(std::max(-1.7,-.8-over*.5)-v.z)*rust1; helling+=(0.-helling)*Traag(dt,2.*rust1); }
    const V wil1=v; const Stoot s=Ga(g,at,v*dt,v);
    if(Neer(g,s)) { v.z=std::max(-1.8,wil1.z); Tell(Zeg::Dicht,at); return; }
    if(s.wand) {
        // Against it after all: along it, and slower. Straight at it he turns to the side where it is open.
        const V n=s.n,t{-n.y,n.x,0.}; double k=Punt(Richting(koers),t); if(std::abs(k)<.25) k=bocht_!=0.?(Punt(Richting(koers+bocht_),t)<0.?-1.:1.):k<0.?-1.:1.; const V langs1=Een(t*(k<0.?-1.:1.)+n*.12);
        const double hard=std::max(0.,-Punt(wil1,n)); snel=std::max(9.,snel-hard*2.*dt*6.); koers=Rond(koers+std::clamp(Rond(std::atan2(langs1.y,langs1.x)-koers)*8.,-2.2,2.2)*dt); helling=std::max(helling,-.05);
        duwt+=dt; if(duwt>1.2) { duwt=0.; if(Haak(g,true)) return; v=n*4.; v.z=2.; lucht=.2; Zet(Doet::Vliegt); return; }
    } else duwt=std::max(0.,duwt-dt);
    if(s.dak) helling=std::min(helling,-.05);
}

// The hook: to the edge of a roof, a mast or a tree that he looks at, higher than he is. An arc up over the edge; with the button down he shoots on over it, into his cape.
bool Kern::Haak(Game& g,bool ver)
{
    const double naar=ver?kijk:Plat(v)>4.?koers:wil>0.?wilHoek:kijk; const V hand=at+V{0.,0.,1.4};
    struct Kans { double kost; V rand,in; double top; bool paal1; }; std::array<Kans,8> beste; int n=0;
    const auto leg=[&](const V& r,const V& in,bool post) {
        const V d=r-at; const double plat1=Plat(d); if(d.z<3. || d.z>42. || plat1<2.5 || Lengte(d)>46.) return; const double af=std::abs(Rond(std::atan2(d.y,d.x)-naar)); if(af>(ver?.9:.65)) return;
        Kans k{af*30.+std::abs(Lengte(d)-24.)*.5+std::abs(d.z-13.)*.4+(post?6.:0.),r,in,r.z,post}; for(int i=0;i<n;i++) if(k.kost<beste[size_t(i)].kost) std::swap(k,beste[size_t(i)]); if(n<int(beste.size())) beste[size_t(n++)]=k; };
    const V mid=at+Richting(naar)*24.;
    g.crash.Walls(g.walls).Near(mid.x,mid.y,26.,[&](int i) { const Block& b=g.walls[size_t(i)]; if(b.goes || b.top<at.z+3. || b.top>at.z+42. || (b.halfX<.6 && b.halfY<.6)) return;
        // The place on its edge that lies closest to his way.
        V q; double px,py; const V doel=at+Richting(naar)*std::clamp(std::hypot(b.x-at.x,b.y-at.y),3.,40.); b.Nearest(doel.x*.35+at.x*.65,doel.y*.35+at.y*.65,px,py); q={px,py,b.top}; V in=Een({b.x-px,b.y-py,0.}); const V a=at-q; if(Plat(a)<1.) return; if(Punt(in,a)>0.) in=Een({-a.x,-a.y,0.}); leg(q,in,false); });
    g.crash.Posts(mid.x,mid.y,24.,[&](int,const Frail& f) { Block b{}; if(!Crash::Upright(f,b) || f.high<4.) return; leg({b.x,b.y,b.top},Een({b.x-at.x,b.y-at.y,0.}),true); });
    for(int i=0;i<n;i++) {
        const Kans& k=beste[size_t(i)]; if(!Zicht(g,hand,k.rand+V{0.,0.,.1}-k.in*.3)) continue;
        const V doel=k.paal1?k.rand:k.rand+k.in*.75+V{0.,0.,.03}; if(Dicht(g,doel,Dik,Lang)) continue; if(!k.paal1 && Bodem(g,doel.x,doel.y,doel.z+.2)<doel.z-1.5) continue;
        const double lang1=Lengte(doel-at),duur=std::clamp(lang1/23.+.26,.42,2.2); const V r=Een({doel.x-at.x,doel.y-at.y,0.});
        const bool door=knop; const V weg=door?r*13.+V{0.,0.,13.5}:k.in*3.5+V{0.,0.,-1.}; const V eind=door?k.rand-k.in*.1+V{0.,0.,1.1}:doel; if(door && (Dicht(g,eind,Dik,Lang) || Dicht(g,eind+r*2.5+V{0.,0.,1.5},Dik,Lang) || Dicht(g,eind+r*5.5+V{0.,0.,3.},Dik,Lang))) continue;      // no ledge with a wall right behind it
        const Doet dan=door?Doet::Vliegt:k.paal1?Doet::Zit:Doet::Loopt; if(!Boogje(g,eind,door?-99.:.8,duur,dan,weg,door?V{}:k.in*-1.2) && !Boogje(g,eind,door?-3.:2.,duur,dan,weg,door?V{}:k.in*-1.2)) continue;
        haak=k.rand; haakrust=duur+1.6; boog.touw=true; lucht=0.; Tell(Zeg::Haak,haak); return true;
    }
    haakrust=std::max(haakrust,.18); return false;
}

double Kern::Licht(const Game& g) const
{
    if(pak!=Pak::Nachtuil) return 0.;
    const Pose& p=g.fleet[Foot]; const double nacht=1.-g.weather.Daylight(),diep=InTunnel(p.x,p.y,p.z) || Terrain(p.x,p.y)>p.z+2.5?1.:0.; return std::max(Zacht((nacht-.25)/.6),diep)*Zacht(aan/1.2);
}
}
