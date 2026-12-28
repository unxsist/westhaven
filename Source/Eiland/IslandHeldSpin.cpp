// Spinner: up walls by simply walking on, along ceilings, and from thread to thread through the air. And the net from his hand.
#include "IslandHeldKern.h"

namespace island::held
{
// ---------------------------------------------------------------- swinging
void Slinger1(Slinger& s,V& p,V& v,double wens,double dt)
{
    s.sinds+=dt;
    if(!s.strak) {
        double w=0.; Vrij1(p,v,w,wens,Slingerdraai*1.4,dt);
        const double vh=Plat(v),a=std::atan2(-v.z,std::max(.5,vh)),dal=1.-std::cos(a),hoog=p.z-s.laag,rond=dal>1.e-4 && a>0.?hoog/dal:hoog<=.05?s.lang:1.e9;
        if(!s.meteen && rond>s.lang) return;
        // Here the round through his way just touches the lowest place: tight, without a jerk.
        if(!s.meteen) { s.op=rond<Slinger0; s.lang=std::max(Slinger0,rond); s.hoek=-a; } else s.hoek=std::clamp(-std::atan2(-v.z,std::max(8.,vh)),-.25,.12);
        s.gang=std::hypot(vh,s.meteen?0.:v.z); s.koers=vh>.5?std::atan2(v.y,v.x):wens; s.strak=true; s.sinds=0.;
        s.om=p-Richting(s.koers)*(s.lang*std::sin(s.hoek)); s.om.z=p.z+s.lang*std::cos(s.hoek);
        return;
    }
    // The way he goes turns with him; the round itself stays the same round.
    s.koers=Rond(s.koers+std::clamp(Rond(wens-s.koers)*1.8,-Slingerdraai,Slingerdraai)*Zacht(s.sinds/.3)*dt);
    // The thread pulls along: every swing gets up to the same good speed, from a standstill too, and never beyond it.
    const double hoogte=s.lang*(1.-std::cos(s.hoek)),mist=.5*(s.vaart*s.vaart-s.gang*s.gang)-Val*hoogte;
    s.gang=std::max(3.,s.gang+(-Val*std::sin(s.hoek)+std::clamp(mist*1.5/std::max(4.,s.gang),-7.,22.)*Zacht(s.sinds/.22))*dt);
    const double was=s.hoek; s.hoek+=s.gang/s.lang*dt; const V r=Richting(s.koers);
    p=p+r*(s.lang*(std::sin(s.hoek)-std::sin(was))); p.z+=s.lang*(std::cos(was)-std::cos(s.hoek));
    v=r*(s.gang*std::cos(s.hoek)); v.z=s.gang*std::sin(s.hoek);
    s.om=p-r*(s.lang*std::sin(s.hoek)); s.om.z=p.z+s.lang*std::cos(s.hoek);
}
double Worp(const Slinger& s,const V& p,const V& v,bool zelf)
{
    const double top=std::clamp(s.vaart*s.vaart*.0261,8.,21.),op=zelf?std::max(p.z+4.,s.laag+top*.68):s.laag+top; return std::clamp(std::sqrt(2.*Val*std::max(1.,op-p.z)),6.5,std::max(7.5,v.z+7.));
}
void Vrij1(V& p,V& v,double& worp,double wens,double draai,double dt)
{
    if(draai>0.) if(const double vh=Plat(v);vh>1.) { const double d=std::clamp(Rond(wens-std::atan2(v.y,v.x))*1.8,-draai,draai)*dt; v=Draai(v,d); }
    if(worp>0. && v.z<worp) v.z=std::min(worp,v.z+(36.+2.6*std::max(0.,-v.z))*dt);                  // out of a fall it catches him like elastic: the faster he falls the harder, and always in a bend
    else { worp=0.; v.z-=(v.z>-4. && v.z<4.?12.5:Val)*dt; }
    p=p+v*dt;
}

// Everything real near his way that a thread can hold on to: walls, masts and trees, and the land where it stands high. Looked up once for a whole plan.
void Haken::Zoek(const Game& g,const V& at,double koers,double minst)
{
    const V m=at+Richting(koers)*24.; muren.clear(); punten.clear(); hoogst=-1.e9;
    g.crash.Walls(g.walls).Near(m.x,m.y,56.,[&](int i) { const Block& b=g.walls[size_t(i)]; if(b.top<minst || b.goes) return; muren.push_back(i); hoogst=std::max(hoogst,double(b.top)); });
    g.crash.Posts(m.x,m.y,50.,[&](int,const Frail& f) { if(f.down || f.high<5.) return; const V q{f.x+f.coreX,f.y+f.coreY,f.z+f.high*.9}; if(q.z<minst) return; punten.push_back(q); hoogst=std::max(hoogst,q.z); });
    for(int k=0;k<16;k++) for(double e:{12.,24.,38.,54.}) { const V r=m+Richting(k*Pi_/8.)*e; const double t=Terrain(r.x,r.y)-.3; if(t<minst+2.) continue; punten.push_back({r.x,r.y,t}); hoogst=std::max(hoogst,t); }
}
// The best of them for a round with its middle in `om`: it may stand well beside his way, but always higher than his hand, from where the thread comes tight (`vast`)
// until he lets go of it (`minst`). What hangs lower does not look as if it holds him.
bool Haken::Beste(const Game& g,const V& vast,const V& om,double laag,double minst,V& haak) const
{
    struct Kans { double kost; V at; }; std::array<Kans,7> beste; int n=0; const V onder{om.x,om.y,laag+1.6}; minst=std::max(minst,vast.z+2.);
    const auto leg=[&](const V& q) {
        const double opzij=std::hypot(q.x-om.x,q.y-om.y); if(q.z<minst || q.z-onder.z<.34*opzij || Lengte(q-vast)>62.) return;
        Kans k{opzij+std::abs(q.z-om.z)*.7,q}; for(int i=0;i<n;i++) if(k.kost<beste[size_t(i)].kost) std::swap(k,beste[size_t(i)]); if(n<int(beste.size())) beste[size_t(n++)]=k; };
    for(int i:muren) { const Block& b=g.walls[size_t(i)]; if(b.top<minst || b.low>om.z+12.) continue; V q; b.Nearest(om.x,om.y,q.x,q.y); const double opzij=std::hypot(q.x-om.x,q.y-om.y); if(opzij>36.) continue; q.z=std::clamp(std::max(om.z,onder.z+.5*opzij),b.low+.2,b.top-.15); leg(q); }
    for(const V& q:punten) leg(q);
    for(int i=0;i<n;i++) if(const V& q=beste[size_t(i)].at;Zicht(g,vast,q,.93) && Zicht(g,onder,q,.9)) { haak=q; return true; }
    return false;
}

// Before he takes hold the whole swing is flown once in thought, for a few ways, heights and lengths of thread: the best that stays free and hangs on something real wins.
// A thread never hangs on nothing: where nothing stands, he pulls himself up at a tree or sails on.
bool Kern::Draad(Game& g)
{
    const double eigen=Plat(v)>3.?std::atan2(v.y,v.x):koers,doel=wil>0.?wilHoek:kijk; ++plannen; gekeken=0;
    // Who wants to go right back first turns halfway: a bow, no hairpin.
    const double basis=Rond(eigen+std::clamp(Rond(doel-eigen),-1.5,1.5)),hier=Land(g,at.x,at.y,at.z);
    static thread_local Haken h; h.Zoek(g,at,eigen,std::max(hier-12.,at.z-30.)+7.); houvast=h.hoogst>hier+10.;
    double beste=1.e9; Slinger goed; double goedwens=0.; V goedhaak,goedom;
    static constexpr double Opzij[]={0.,.14,-.14,.3,-.3,.48,-.48,.72,-.72,1.,-1.},Hoog[]={4.6,8.,13.,20.,30.,44.};
    if(houvast) for(double af:Opzij) {
        const double w=Rond(basis+af),kostaf=std::abs(af)*1.1; if(kostaf>=beste) continue;
        // What lies under that way: the ground, and roofs that are low enough to go over.
        double grond=-1.e9; for(double e=0.;e<=54.;e+=6.) { const V q=at+Richting(Rond(eigen+Rond(w-eigen)*std::min(1.,e/22.)))*e; grond=std::max(grond,Land(g,q.x,q.y,at.z)); }
        bool klaar=false;
        for(double hoog:Hoog) {
            if(klaar || (gekeken>900 && beste<5.)) break;      // something good and long enough thought: a throw may not cost a picture
            const double kosth=kostaf+(hoog-4.6)*.026; if(kosth>=beste) break;
            const double laagst=std::max(grond+hoog,at.z-30.); if((laagst>at.z && hoog>4.7) || laagst+6.>h.hoogst) break;
            for(double lang:{40.,27.,20.,14.5}) {
                if(lang>27. && at.z-laagst<18.) continue;      // out of a deep fall a long thread: a short one would catch him with a jerk
                // Among low houses a shorter thread, and slower: the same swing, only smaller.
                const double kost=kosth+std::max(0.,27.-lang)*.022+(lang<=27. && at.z-laagst>=18.?.12:0.); if(kost>=beste) break;
                Slinger s; s.laag=laagst; s.lang=lang; s.vaart=27.*std::sqrt(std::min(1.15,lang/27.))+(haast?4.:0.); const double hoogte=.303*lang+2.4;
                // Hardly above the ground: tight at once, from where he is.
                if(at.z-laagst<1.5) { if(std::abs(v.z)>std::max(3.,.4*Plat(v)) || at.z<grond+1.) break; s.meteen=true; s.laag=at.z; s.lang=std::min(22.,lang); }
                if(s.laag+hoogte>h.hoogst) continue;
                // Where the middle of the round will hang when the thread comes tight, and what there is to hang it on.
                V om,punt; double tot=0.; { Slinger t=s; V p=at,q=v; for(;tot<3. && !t.strak;tot+=1./30.) Slinger1(t,p,q,w,1./30.); if(!t.strak) continue; om=t.om; if(!h.Beste(g,p+V{0.,0.,1.5},om,t.laag,t.laag+hoogte,punt)) continue; }
                V p=at,q=v; double worp1=0.,vrij=0.,hard=0.; bool uit=false,stuk=false,los1=false; constexpr double dt=1./30.; V gezien=p;
                for(int i=0;i<150;i++) {
                    if(!los1) { Slinger1(s,p,q,w,dt); if(s.strak) hard=std::max(hard,s.gang); if(s.op) { stuk=true; break; } if(s.strak && s.hoek>=Los1) { los1=true; worp1=Worp(s,p,q,false); } }
                    else { Vrij1(p,q,worp1,w,.8,dt); vrij+=dt; if(q.z<-.36*Plat(q) || vrij>1.5) { uit=true; } }
                    if(Lengte(p-gezien)>1.5 || uit) { gezien=p; ++gekeken; if(Dicht(g,{p.x,p.y,p.z-.5},.95,2.8)) { stuk=true; break; } }
                    if(uit) break;
                }
                // Not free to the end: still good when he is through the swing, and has a wall to run up after it.
                // Pulled harder than four times his own weight costs: then rather another way or another length.
                const double trekt1=hard*hard/std::max(1.,s.lang),duur=std::max(0.,trekt1-38.)*.03; const double k1=duur+(!stuk?kost:los1?kost+.9-.5*std::min(1.,vrij):1.e9); if(k1<beste) { beste=k1; goed=s; goed.lang=lang; goed.wacht=std::max(0.,tot-.32); goedwens=w; goedom=om; goedhaak=punt; }
                if(!stuk && duur<=0.) { klaar=true; break; }
            }
        }
    }
    if(beste>5.) return Ruk(g,basis,h);
    Slinger s; s.laag=goed.laag; s.meteen=goed.meteen; s.lang=s.meteen?std::min(22.,goed.lang):goed.lang; s.vaart=goed.vaart; s.wacht=goed.wacht; s.om=goedom; s.haak=goedhaak; slinger=s;
    wens=goedwens; trekt=0.; ++zwaaien; Zet(Doet::Zwaai); return true;
}

// No swing fits here, but something stands ahead that is higher than he is (a tree, the edge of a roof): one pull at it, up and over.
bool Kern::Ruk(Game& g,double weg,const Haken& h)
{
    if(rukrust>0. || v.z>2.) return false;
    const V hand=at+V{0.,0.,1.5}; struct Kans { double kost; V at; }; std::array<Kans,6> beste; int n=0;
    const auto leg=[&](const V& q) {
        const V d=q-hand; const double plat1=Plat(d),af=std::abs(Rond(std::atan2(d.y,d.x)-weg)); if(d.z<2.6 || d.z>17. || plat1<5. || plat1>38. || d.z<.11*plat1 || af>.95) return;
        Kans k{af*20.+std::abs(plat1-17.)*.5-std::min(d.z,9.)*.8,q}; for(int i=0;i<n;i++) if(k.kost<beste[size_t(i)].kost) std::swap(k,beste[size_t(i)]); if(n<int(beste.size())) beste[size_t(n++)]=k; };
    const V voor=at+Richting(weg)*17.;
    for(int i:h.muren) { const Block& b=g.walls[size_t(i)]; if(b.top<hand.z+2.7 || b.low>hand.z+16.) continue; V q; b.Nearest(voor.x,voor.y,q.x,q.y); q.z=std::clamp(hand.z+12.,b.low+.1,b.top-.1); leg(q); }
    for(const V& q:h.punten) leg(q);
    for(int i=0;i<n;i++) {
        const V& q=beste[size_t(i)].at; if(!Zicht(g,hand,q,.93)) continue;
        const double hard=std::clamp(Plat(v)+3.,11.,17.),naar=std::atan2(q.y-at.y,q.x-at.x);
        // Out of his fall in a bend. Is there no room for that, then he comes down first, and bounces up from there (Reus).
        for(double af:{0.,.2,-.2,.42,-.42}) {
            const double val=v.z,zakt=val<0.?val*val/(72.+3.*-val):0.,op1=std::sqrt(2.*Val*std::clamp(q.z+2.5-at.z+zakt,4.,13.));
            const V r=Richting(naar+af); V p=at,w=r*hard; w.z=val; double worp1=op1; bool vrij=true; constexpr double stap=1./12.;
            for(int k=0;k<19 && vrij;k++) { Vrij1(p,w,worp1,0.,0.,stap); ++gekeken; vrij=!Dicht(g,{p.x,p.y,p.z-.1},.6,2.1); if(worp1<=0. && w.z<-7.) break; }
            if(!vrij) continue;
            trekV=r*hard; trekt=.5; v.z=val; worp=op1; haak=q; rukrust=.9; ++rukken; kijkt=.25; Zet(Doet::Vliegt); Tell(Zeg::Draad,q,1.,1); return true;
        }
    }
    return false;
}

// Open land, and nothing to hang from: the threads between his hands become a sail, and on that he glides on, until something comes that he can swing from.
void Kern::Zeilen(Game& g,double dt)
{
    const double over=at.z-Bodem(g,at.x,at.y,at.z);
    if(laat || !knop || neer>.4) { Zet(Doet::Vliegt); kijkt=.15; Tell(Zeg::Dicht,at); return; }
    if(kijkt<=0. && sinds>.35 && over>1.6) { if(Draad(g)) return; kijkt=.2; if(houvast && over>24.) { Zet(Doet::Vliegt); kijkt=.35; Tell(Zeg::Dicht,at); return; } }      // high above houses he dives for them
    const double ga=std::atan2(v.y,v.x),scheef=Rond((wil>0.?wilHoek:kijk)-(Plat(v)>1.?ga:koers)); double vh=Plat(v);
    bank+=(std::clamp(scheef*1.4,-1.,1.)*.75-bank)*Traag(dt,3.5); const double nieuw=(vh>1.?ga:koers)+bank/.75*.85*dt,wens1=haast?21.:17.;
    vh=vh<wens1?std::min(wens1,vh+7.*dt):vh-(vh-wens1)*Traag(dt,.8); v={std::cos(nieuw)*vh,std::sin(nieuw)*vh,Naar(v.z,-2.4,(v.z<-2.4?23.:9.)*Zacht(.25+sinds/.3)*dt)};
    koers=Rond(koers+Rond(nieuw-koers)*Traag(dt,8.)); const V w1=v; const Stoot s=Ga(g,at,v*dt,v);
    if(Reus(g,s) || Neer(g,s)) return;
    if(s.wand) { Pak1(g,s,w1); if(doet!=Doet::Zeilt) return; if((duwt+=dt)>.5) { duwt=0.; Zet(Doet::Vliegt); kijkt=.3; } } else duwt=0.;
}
// His feet touch the ground and the button is still down: he does not land, he takes off again, a house high, as steeply as the hill is.
bool Kern::Reus(Game& g,const Stoot& s)
{
    const bool nat=at.z<.55 && v.z<0. && Terrain(at.x,at.y)<-1.2;                // on open water he skips like a flat stone, and never has to swim as long as he holds on
    if(!(s.vloer || nat) || !knop || houdt<.2 || neer>.4 || pak!=Pak::Spinner || Plat(v)<4. || rukrust>.6 || g.Roof(at.x,at.y,at.z)<at.z+11. || Dicht(g,at+V{0.,0.,.1},Dik,Lang+2.)) return false;
    const double vh=Plat(v); const V r=v*(1./vh); double helt=0.; for(double e:{4.,8.,13.}) { const V q=at+V{r.x,r.y,0.}*e; helt=std::max(helt,(Land(g,q.x,q.y,at.z+e*1.7)-at.z)/e); } helt=std::min(helt,1.7);
    worp=14.5+6.*helt; const double k=std::clamp(vh,9.,17.)*(1.-.35*std::min(1.,helt))/vh; trekV={v.x*k,v.y*k,0.}; trekt=.3; v.z=1.; at.z+=.01; groei=0.; lucht=0.; kijkt=.3; ++reuzen; Zet(Doet::Vliegt); Tell(Zeg::Reus,at,1.,nat); return true;
}

void Kern::Zwaaien(Game& g,double dt)
{
    // He steers it: the wish follows his stick, and otherwise the way that was free.
    if(wil>.05 && std::abs(Rond(wilHoek-kijk))>.25) { const double wijk=Rond(wilHoek-slinger.koers); if(slinger.strak) wens=Rond(slinger.koers+std::clamp(wijk,-1.5,1.5)); }
    if(!slinger.gooit && sinds>=slinger.wacht && slinger.haak.z>at.z+2.) { slinger.gooit=true; Tell(Zeg::Draad,slinger.haak); }
    V p=at,v1=v; Slinger s=slinger; Slinger1(s,p,v1,wens,dt); const V weg=p-at; v=v1; const V wil1=p; const Stoot t=Ga(g,at,weg,v); slinger=s;
    koers=Rond(koers+Rond(std::atan2(v1.y,v1.x)-koers)*Traag(dt,8.));
    if(Neer(g,t)) { Tell(Zeg::Los,at); return; }
    if(t.wand || t.dak) {
        if(t.wand && -Punt(v1,t.n)>.35*Lengte(v1)) { Tell(Zeg::Los,at); v=v1; Pak1(g,t,v1); if(doet==Doet::Zwaai) Zet(Doet::Vliegt); return; }
        // Along it: the round moves aside with him.
        slinger.om=slinger.om+(at-wil1); if(t.dak && v1.z>0.) { v.z=0.; Zet(Doet::Vliegt); Tell(Zeg::Los,at); return; }
    }
    if(s.op) { Zet(Doet::Vliegt); kijkt=.1; return; }
    const bool klaar=s.strak && s.hoek>=Los1,zelf=!knop && (s.strak || sinds>.15);
    if(klaar || zelf || laat) { worp=laat || (zelf && !(s.strak && s.hoek>-.25))?0.:Worp(s,at,v,zelf && !klaar); if(!s.strak && zelf) worp=0.; Zet(Doet::Vliegt); lucht=0.; kijkt=.12; Tell(Zeg::Los,at); if(worp>0.) Tell(Zeg::Veer,at,.6); }
}

// ---------------------------------------------------------------- walls
void Kern::Vast(const V& n,bool post,double) { wand=n; paal=post; kwijt=paalt=0.; Zet(Doet::Muur); Tell(Zeg::Muur,at); }
// He flies into something: with speed left he runs on up it, and along it.
void Kern::Pak1(Game& g,const Stoot& s,const V& met)
{
    // Only along it, and not asking for it: there he slides on.
    const V vlak=Een({met.x,met.y,0.}); if(-Punt(vlak,s.n)<.38 && !(wil>.3 && -Punt(Richting(wilHoek),s.n)>.6)) return;
    if(sinds<.10 && doet==Doet::Vliegt && kwijt>0.) return;                                      // just off it
    if(muurrust>0. && g.Roof(at.x,at.y,at.z)<at.z+7.) return;
    if(s.paal && (knop || Plat(v)<1.)) return;                                                // past a pole he slides
    if(s.top-at.z<1. || s.blok<0) return;
    const V n=s.n,t{-n.y,n.x,0.}; op=std::clamp(.8*met.z+.45*Plat(met),-14.,15.); langs=std::clamp(Punt(v,t),-12.,12.)*.8; Vast(n,s.paal,s.top);
}

void Kern::Muren(Game& g,double dt)
{
    const V t{-wand.y,wand.x,0.}; V w=Richting(wilHoek)*wil; double in=-Punt(w,wand),zij1=Punt(w,t);
    if(wil<=0. && knop) { in=1.; zij1=0.; }                                                      // one button is enough
    // In a narrow gap between two houses there is only one good way: up. Never deeper in.
    if((wil>.3 || knop) && in>-.5 && !paal && Dicht(g,at+wand*.32,Dik-.05,Lang-.1)) { in=std::max(in,.95); zij1=0.; langs*=1.-Traag(dt,14.); }
    kwijt=0.;
    if(laat || (drukt && sinds>.08 && (wil<=0. || in<.35))) {
        // Away from it, in the direction he asks for.
        const V weg=wil>0. && in<.0?w:wand+t*(zij1*.8); v=Een(weg)*(laat?2.5:8.); v.z=laat?1.:9.; koers=std::atan2(v.y,v.x); groei=worp=0.; kwijt=1.; lucht=0.; Zet(Doet::Vliegt); Tell(Zeg::Sprong,at); return;
    }
    const double wens1=in>0.?in*(knop?12.5:haast?13.:9.):in*8.; op+=std::clamp((wens1-op)*(op>wens1+.5 && in>0.?1.6:7.),-48.,48.)*dt; langs+=(zij1*(haast || knop?12.:8.)-langs)*Traag(dt,8.); if(in<.02 && wil<=0.) op=Naar(op,0.,30.*dt);
    if(std::abs(op)+std::abs(langs)>1.) { const double naar=op>std::abs(langs)*.8 || op<-1.?std::atan2(-wand.y,-wand.x):std::atan2(t.y*langs,t.x*langs); koers=Rond(koers+Rond(naar-koers)*Traag(dt,9.)); }
    const V was=at; const V weg=V{0.,0.,op*dt}+t*(langs*dt)-wand*(.4*dt); V v1=weg*(1./std::max(1.e-6,dt)); const Stoot s=Ga(g,at,weg,v1,Dik,Lang);
    v=(at-was)*(1./std::max(1.e-6,dt)); if(Plat(v)>14.) { const double k=14./Plat(v); v.x*=k; v.y*=k; } v.z=std::clamp(v.z,-16.,16.);                              // set on a ledge he moves a bit at once: that is no speed
    if(op<0. && at.z<=Bodem(g,at.x,at.y,at.z+.1)+.06) { Stoot b=s; b.vloer=true; v={}; Neer(g,b); return; }
    if(at.z<.35 && op<0.) { Stoot b; if(Neer(g,b)) return; }
    // Something over his head: round it, or along under it. Between two houses there is no room to hang: out, and on up outside.
    if(s.dak && op>.5) { if(Rondom(g)) return; if(Dicht(g,at+wand*.8,Dik-.05,Lang-.1) && Wring(g,true)) { Tell(Zeg::Rand,at,.5); return; } op=0.; if(at.z-Bodem(g,at.x,at.y,at.z)<.8) { muurrust=2.; v=wand*2.5; kwijt=1.; Zet(Doet::Vliegt); return; }      // under a rock that hangs so low there is nothing to hang from
        paalt+=dt; if(paalt>.12) { plafond=at.z+Lang; uitweg=false; for(double e=1.;e<9. && !uitweg;e+=.5) { const V q=at+wand*e; if(Dicht(g,q,Dik-.05,Lang-.1)) break; uitweg=!Dicht(g,q+V{0.,0.,.4},Dik,Lang); } paalt=0.; Zet(Doet::Plafond); Tell(Zeg::Hang,at); return; } }
    // Another wall across his way: on along that one, if that is where he wants to go.
    if(s.wand && Punt(s.n,wand)<.8) { const double in2=wil<=0.?0.:-Punt(w,s.n); if(in2>in-.1 && in2>.2 && !s.paal) { wand=s.n; paal=false; langs=Punt(v,V{-wand.y,wand.x,0.}); return; } }
    // Is the wall still there? A little lower or higher counts as well: a window is no end.
    Raak c; bool daar=Diepst(g,at,at-wand*.16,Dik,Lang,c) && std::abs(c.n.z)<.5; if(!daar && Massa(g,at-wand*.2,Dik,Lang) && !Massa(g,at,Dik,Lang)) { daar=true; c.n=wand; c.paal=false; c.top=1.e9; }
    if(daar) { if(Punt(c.n,wand)>.2) wand=Een(wand+(c.n-wand)*Traag(dt,25.)); paal=c.paal; klom=c.top; return; }
    if(op>0. && in>-.1) { Over(g); return; }
    if(std::abs(zij1)<=std::max(.25,in) || sinds<.1) { at=was; langs=0.; v={0.,0.,0.}; if(Raak e;!Diepst(g,at,at-wand*.16,Dik,Lang,e) && (paalt+=dt)>.2) { v=V{}-wand*2.; kwijt=1.; Zet(Doet::Vliegt); } return; }
    v=t*langs; v.z=std::max(3.5,op*.5); kwijt=1.; koers=std::atan2(v.y,v.x); lucht=0.; Zet(Doet::Vliegt); Tell(Zeg::Sprong,at,.6);
}

// At the top of the wall: on over the edge without a hiccup.
void Kern::Over(Game& g)
{
    const V kant=V{}-wand; const double rand=at.z;
    if(paal) { V top; if(Paaltop(g,at+kant*.3,1.2,top) && Boogje(g,top,.12,.16,Doet::Zit,{},{})) { Tell(Zeg::Zit,top); return; } }
    // A little further back it goes on up: over the sill to the next piece.
    { const V hier{at.x,at.y,rand+.12}; const double vrij=Ruim(g,hier,kant,2.,Dik); if(vrij<1.7) { V q=hier,v1; const Stoot s=Ga(g,q,kant*2.2,v1); if(s.wand && s.blok>=0 && s.top-q.z>1.1 && Lengte(q-hier)<1.9 && op>1.) { const double houd=op; const V n=s.n; if(Boogje(g,q+V{0.,0.,.25},.05,.07+Lengte(q-hier)*.09,Doet::Muur,{0.,0.,houd},{})) { wand=n; paal=false; return; } } } }
    if(knop) { V r=wil>.2?Een(Richting(wilHoek)+kant*.6):kant; v=r*9.5; v.z=std::max(11.,op*.95); koers=std::atan2(v.y,v.x); groei=worp=0.; lucht=0.; kwijt=1.; Zet(Doet::Vliegt); Tell(Zeg::Over,at); return; }
    for(double e:{.85,1.2,.62}) {
        V q=at+kant*e; const double f=Bodem(g,q.x,q.y,rand+.4); if(f<rand-1.2 || f>rand+.5) continue; q.z=f+.02; if(Dicht(g,q,Dik,Lang)) continue;
        if(Boogje(g,q,.1,std::clamp(e/std::max(5.,op),.10,.2),Doet::Loopt,kant*std::clamp(op*.7,3.,6.5),{})) { Tell(Zeg::Over,at); return; }
    }
    v=kant*4.; v.z=4.5; kwijt=1.; groei=worp=0.; lucht=0.; Zet(Doet::Vliegt); Tell(Zeg::Over,at);
}
// Something sticks out over his head: round the edge of it.
bool Kern::Rondom(Game& g)
{
    for(double e=.35;e<=2.8;e+=.2) {
        const V q=at+wand*e; if(Dicht(g,q,Dik-.04,Lang-.05)) return false;
        const V boven{q.x,q.y,q.z+1.15}; if(Dicht(g,boven,Dik,Lang)) continue;
        const double houd=std::max(op,6.); const V n=wand; if(!Boogje(g,boven+n*.06,.0,.10+e*.075,Doet::Muur,V{0.,0.,houd}-n*.5,n*.2)) return false; op=houd; Tell(Zeg::Rand,q,.5); return true;
    }
    return false;
}

void Kern::Plafonds(Game& g,double dt)
{
    // Hanging from his hands and feet he goes where he wants; with only the button down he goes on to the edge.
    V w=wil>0.?Richting(wilHoek)*wil:knop?Richting(kijk):V{}; if(laat || neer>.5 || (drukt && sinds>.2)) { v={0.,0.,-2.}; Zet(Doet::Vliegt); kijkt=.35; Tell(Zeg::Los,at); return; }
    // Up from a wall and still wanting up: out along the ceiling, if there is an edge that way.
    if(const double tegen=Punt(w,wand);tegen<-.2 && uitweg) w=w-wand*(2.*tegen);
    // Blocked, or the ground comes up to him that way (under a rock against a slope): to the nearest edge, and round it.
    else if(const bool dicht1=Lengte(w)>.3 && vluchtT<=0. && at.z-Bodem(g,at.x+w.x*1.1,at.y+w.y*1.1,at.z)<.9;Lengte(w)>.3 && (dicht1 || Plat(v)<.7)) { if((duwt+=dt)>.25 || dicht1) { duwt=0.; double kost=1.e9; for(int i=0;i<16;i++) { const V r=Richting(wilHoek+i*Pi_/8.); for(double e=.6;e<14.;e+=.6) { const V q=at+r*e; if(Dicht(g,q,Dik-.05,Lang-.1)) break; if(!Dicht(g,q+V{0.,0.,.4},Dik,Lang)) { const double k1=e+2.*std::abs(Rond(i*Pi_/8.)); if(k1<kost) { kost=k1; vluchtweg=r; } break; } } } if(kost<1.e8) vluchtT=4.; } } else duwt=0.;
    if((vluchtT-=dt)>0. && Lengte(w)>.3) w=vluchtweg; else vluchtT=0.;
    // In a corner, and no edge anywhere: then he lets go by himself, and for a while the walls under this roof are only walls.
    if(Lengte(at-anker)>.35) { anker=at; paalt=0.; }                                              // measured by where he gets, not by how much he struggles
    if(Lengte(w)>.3) { if((paalt+=dt)>.9) { paalt=0.; if(Wring(g,true)) { Tell(Zeg::Rand,at,.5); return; } muurrust=5.; wiluit=5.; v={0.,0.,-1.}; Zet(Doet::Vliegt); kijkt=1.; Tell(Zeg::Los,at); return; } } else paalt=0.;
    const double k=Traag(dt,8.); v.x+=(w.x*5.-v.x)*k; v.y+=(w.y*5.-v.y)*k; v.z=0.; if(Plat(v)>.5) koers=Rond(koers+Rond(std::atan2(v.y,v.x)-koers)*Traag(dt,8.));
    const V was=at; Ga(g,at,V{v.x*dt,v.y*dt,0.},v); if(dt>0.) { v.x=(at.x-was.x)/dt; v.y=(at.y-was.y)/dt; }
    // How high is it here? A beam or a step in it he follows.
    double dak=1.e9; for(double d=-.45;d<=.46;d+=.09) { V q=at; q.z+=d; if(Dicht(g,{q.x,q.y,q.z+.1},Dik-.05,Lang) && !Dicht(g,q,Dik-.05,Lang)) { dak=q.z; break; } }
    if(dak<1.e8) { at.z=Naar(at.z,dak,3.*dt); plafond=at.z+Lang; kwijt=0.; return; }
    // The edge: up round it, onto the thing he hung from.
    const V r=Een({v.x,v.y,0.}); at=was; if(Plat(v)<.8) { if((kwijt+=dt)>.3) { v={}; Zet(Doet::Vliegt); } return; }
    for(double e:{.8,1.1,.5}) { V q=was+r*e; q.z+=1.1; if(!Dicht(g,q,Dik,Lang) && Boogje(g,q,.0,.26,Doet::Muur,V{0.,0.,7.},r*.3)) { wand=r; op=8.; langs=0.; paal=false; Tell(Zeg::Rand,at,.5); return; } }
    v=r*4.; Zet(Doet::Vliegt); kijkt=.2;
}

// ---------------------------------------------------------------- the net
void Kern::Werp(Game&) { net.vliegt=true; net.mikt=false; net.t=0.; net.at=at+V{0.,0.,1.3}; net.v=Richting(kijk,std::clamp(kijkOp+.22,-.6,1.))*30.+v*.6; Tell(Zeg::Net,net.at); }
void Kern::Netten(Game& g,double dt)
{
    for(Zeil& z:zeilen) { z.oud+=dt; z.veer+=dt; }
    zeilen.erase(std::remove_if(zeilen.begin(),zeilen.end(),[](const Zeil& z) { return z.oud>240.; }),zeilen.end());
    // Whatever falls into a net jumps up again, and a little aside: after two or three hops it lies beside it. Crates, balls, a car that tumbles.
    if(!zeilen.empty()) for(int i:std::vector<int>(g.bodies.Live())) {
        body::Body& b=g.bodies.bodies[size_t(i)]; if(b.mover || b.v.z>-1.2 || (b.tag!=body::Tag::Toy && b.tag!=body::Tag::Wreck && !(b.tag==body::Tag::Piece && b.reach>.3))) continue;
        const double laag=std::min(b.reach,.8)*.7; for(Zeil& z:zeilen) {
            const V d=z.b-z.a; const double l=Plat(d),t=z.rond || l<.01?0.:std::clamp(((b.x.x-z.a.x)*d.x+(b.x.y-z.a.y)*d.y)/(l*l),0.,1.); const V q=z.a+d*t; V uit{b.x.x-q.x,b.x.y-q.y,0.}; const double onder=b.x.z-laag;
            if(Plat(uit)>z.half+.2 || onder>q.z || onder<q.z+b.v.z*dt-.25) continue;
            if(Plat(uit)<.05) uit=z.rond?Richting(double(i)):V{-d.y,d.x,0.}; uit=uit*(1./std::max(.01,Plat(uit)));
            const double zwaar=std::clamp(-b.v.z*.62,3.4,9.5); b.x.z=q.z+laag; b.v={b.v.x*.6+uit.x*1.25,b.v.y*.6+uit.y*1.25,zwaar}; b.w=b.w*.6; b.calm=0.; g.bodies.Moved(i); z.veer=0.; Tell(Zeg::Vang,q,std::clamp(zwaar/7.,.4,1.3)); break;
        }
    }
    if(werpt && pak==Pak::Spinner && !net.vliegt) Werp(g);
    if(!net.vliegt) return;
    if(net.mikt) {          // to whoever asked for it: straight there, a little faster than what it is after
        net.t+=dt; const V d=hulp-net.at; const double ver=Lengte(d),stap=36.*dt; net.v=Een(d)*36.; net.at=net.at+net.v*std::min(dt,ver/36.);
        if(ver<=stap+.6 || net.t>3.) { raakt=net.at; raakte=0.; net.vliegt=net.mikt=false; Tell(Zeg::Vang,net.at,1.2); }
        return;
    }
    // In short steps: a post is thin, and the net is quick.
    net.t+=dt; net.v.z-=9.*dt; V was=net.at; const V stuk=net.v*dt; const int n=std::max(1,int(std::ceil(Lengte(stuk)/.15))); double f=0.; bool raak=net.t>=1.6;
    for(int i=0;i<n && !raak;i++) { was=net.at; net.at=net.at+stuk*(1./n); f=Land(g,net.at.x,net.at.y,was.z); raak=net.at.z<=f+.1 || Dicht(g,{net.at.x,net.at.y,net.at.z-.1},.1,.2); }
    if(!raak) return;
    net.vliegt=false; V p=was; p.z=std::max(p.z,f+.1);
    // Between two things that stand a few metres apart: a sheet across, at the height of his chest. Otherwise a round one on the ground.
    // Did it hit the one, then the other is looked for from there, best straight across the way it flew.
    Zeil z; z.rond=true; z.half=1.8; const double vloer=Bodem(g,p.x,p.y,p.z+.3); z.a={p.x,p.y,vloer+.35}; z.b=z.a;
    if(p.z-vloer<7.) { double smal=9.; for(int k=0;k<8;k++) { const V r=Richting(k*Pi_/8.); const V m{p.x,p.y,vloer+1.1}; double d[2]; for(int i=0;i<2;i++) { d[i]=.2; while(d[i]<9. && !Dicht(g,m+r*(i?-d[i]:d[i]),.12,.3)) d[i]+=.2; } if(d[0]<8.4 && d[1]<8.4 && d[0]+d[1]>2. && d[0]+d[1]<smal) { smal=d[0]+d[1]; z.rond=false; z.half=1.3; z.a=m+r*d[0]; z.b=m-r*d[1]; } } }
    if(z.rond && p.z-vloer<7. && Dicht(g,{p.x,p.y,vloer+1.1},.3,.3)) {
        const V m{p.x,p.y,vloer+1.1}; const double dwars=std::atan2(net.v.y,net.v.x)+Pi_*.5; double kost=6.;
        for(int k=-10;k<=10;k++) for(double kant:{0.,Pi_}) { const V r=Richting(dwars+kant+k*.08); if(Dicht(g,m+r*.9,.12,.3)) continue; double d=1.1; while(d<8. && !Dicht(g,m+r*d,.12,.3)) d+=.2; const double k1=std::abs(k)*.15+std::abs(d-4.)*.4; if(d<8. && d>1.9 && k1<kost) { kost=k1; z.rond=false; z.half=1.3; z.a=m; z.b=m+r*d; } }
    }
    if(std::count_if(zeilen.begin(),zeilen.end(),[](const Zeil& q) { return q.van<0; })>=6) zeilen.erase(std::find_if(zeilen.begin(),zeilen.end(),[](const Zeil& q) { return q.van<0; }));
    z.veer=9.; zeilen.push_back(z); Tell(Zeg::Zeil,p,1.,z.rond?1:0);
}
// Without a suit a net throws him up just as well, his own or that of his brother: what follows is an ordinary jump.
void Kern::Springt(Game& g,double dt)
{
    Netten(g,dt); const V was=at; Pose& p=g.fleet[Foot]; at={p.x,p.y,p.z}; if(!Kan(g) || std::abs(was.x-p.x)+std::abs(was.y-p.y)>3.) return;
    if(!g.airborne) {
        for(Zeil& z:zeilen) if(z.rond && std::hypot(p.x-z.a.x,p.y-z.a.y)<z.half*.8 && std::abs(p.z-z.a.z)<.7) { p.z+=.01; p.vz=9.5; g.airborne=true; z.veer=0.; Tell(Zeg::Veer,z.a,1.); return; }
        return;
    }
    V q{p.x,p.y,p.z},v1{0.,0.,p.vz}; if(Veert(g,was,q,v1)) { p.z=q.z; p.vz=std::min(13.,v1.z); }
}
bool Kern::Veert(Game&,const V& van,V& p,V& v1)
{
    if(v1.z>-1.) return false;
    for(Zeil& z:zeilen) {
        const V d=z.b-z.a; const double l=Plat(d),t=z.rond || l<.01?0.:std::clamp(((p.x-z.a.x)*d.x+(p.y-z.a.y)*d.y)/(l*l),0.,1.); const V q=z.a+d*t; if(std::hypot(p.x-q.x,p.y-q.y)>z.half || van.z<q.z-.02 || p.z>q.z) continue;
        p.z=q.z; v1.z=std::clamp(-v1.z*.95,9.,17.)+(knop?3.:0.); z.veer=0.; Tell(Zeg::Veer,q,1.); return true; }
    return false;
}
}
