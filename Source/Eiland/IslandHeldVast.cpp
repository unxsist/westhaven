// What is solid for a suit, and how he slides along it. Walls are upright blocks (Game::walls), posts and trunks the breakables that stand; both have an
// outline, so the way out of them is known exactly. Land, decks, vaults, trains and toys only say yes or no: there the way out is felt for.
#include "IslandHeldKern.h"
#include "IslandCrash.h"
#include "IslandRail.h"
#include "IslandShape.h"

namespace island::held
{
double Land(const Game&,double x,double y,double z)
{
    const double s=Surface(x,y); double f=RailFloor(x,y,z,s);
    // Under a bridge the ground is the ground, not the deck over his head.
    if(f>z+.6 && f<=s+.01) if(const double t=Terrain(x,y);s-t>2. && z<s-1.) f=shape::Below(x,y,z,t);
    return f>-1.2?f:0.;                                                                          // in shallow water he stands on the bottom, on the deep he comes down on the water
}
double Bodem(const Game& g,double x,double y,double z)
{
    double f=g.Stand(x,y,z);
    if(f>z+.6) { const double s=Surface(x,y); if(f<=s+.01) if(const double t=Terrain(x,y);s-t>2. && z<s-1.) f=shape::Below(x,y,z,t); }
    return f;
}

static bool Touch1(const Block& b,const V& van,const V& at,double r,double tall,bool post,int nr,Raak& uit)
{
    if(at.z>=b.top-1.e-6 || at.z+tall<=b.low+1.e-6) return false;
    const double a=b.Away(at.x,at.y); if(a>=r) return false;
    const double hor=r-a,up=b.top-at.z,down=at.z+tall-b.low;
    // Out is back to the side he came from: nobody goes through a thin wall because the other side is nearer.
    const bool boven=van.z>=b.top-1.e-3,onder=van.z+tall<=b.low+1.e-3,naast=b.Away(van.x,van.y)>=r-2.e-3;
    double best=1.e9; int hoe=0;
    const auto kies=[&](bool mag,double d,int h) { if(mag && d<best) { best=d; hoe=h; } };
    if(boven || onder || naast) { kies(boven,up,1); kies(onder,down,2); kies(naast,hor,3); if(up<.32) kies(true,up,1); }      // over a ledge of a hand high he simply slides
    else { kies(true,hor,3); kies(true,up,1); if(b.low>-1.e8) kies(true,down,2); }
    if(best<=uit.diep) return false;
    uit.diep=best; uit.top=b.top; uit.low=b.low; uit.paal=post; uit.blok=nr;
    if(hoe==1) { uit.n={0.,0.,1.}; return true; }
    if(hoe==2) { uit.n={0.,0.,-1.}; return true; }
    // Along the ground: away from the nearest place on it; from inside over the nearest side, his own side first.
    double px,py; b.Nearest(at.x,at.y,px,py); double nx=at.x-px,ny=at.y-py; double l=std::hypot(nx,ny);
    if(l<1.e-7) { double u,w,u0,w0; b.Own(at.x,at.y,u,w); b.Own(van.x,van.y,u0,w0); const bool langsU=std::abs(u0)-b.halfX>std::abs(w0)-b.halfY; const double su=langsU?(u0<0.?-1.:1.):0.,sw=langsU?0.:(w0<0.?-1.:1.); nx=su*b.turn.c-sw*b.turn.s; ny=su*b.turn.s+sw*b.turn.c; uit.diep=r+(langsU?b.halfX-u*su:b.halfY-w*sw); l=1.; }
    else if(b.turn.angle==0.) { double u,w; b.Own(at.x,at.y,u,w); const double au=std::abs(u)-b.halfX,aw=std::abs(w)-b.halfY; if(au>=aw) { nx=u<0.?-1.:1.; ny=0.; } else { nx=0.; ny=w<0.?-1.:1.; } l=1.; }      // along the axes a corner is square, as the game has it
    uit.n={nx/l,ny/l,0.}; return true;
}
bool Diepst(const Game& g,const V& van,const V& at,double r,double tall,Raak& uit)
{
    bool ja=false; uit.diep=1.e-6;
    g.crash.Walls(g.walls).Near(at.x,at.y,r,[&](int i) { ja|=Touch1(g.walls[size_t(i)],van,at,r,tall,false,i,uit); });
    g.crash.Posts(at.x,at.y,r+.6,[&](int,const Frail& f) { Block b{}; if(Crash::Upright(f,b)) ja|=Touch1(b,van,at,r,tall,true,-1,uit); });
    return ja;
}

bool Massa(const Game& g,const V& at,double r,double tall,bool fijn)
{
    if(Land(g,at.x,at.y,at.z)>at.z+.6) return true;
    if(fijn) for(int k=0;k<4;k++) { const double dx=k<2?(k?r:-r):0.,dy=k<2?0.:(k==2?r:-r); if(Land(g,at.x+dx,at.y+dy,at.z)>at.z+1.15) return true; }
    if(InTunnel(at.x,at.y,at.z) && at.z+tall>TunnelTop(at.x,at.y)) return true;
    if(const double s=Surface(at.x,at.y);at.z<s-.55 && at.z+tall>s-.8 && s-Terrain(at.x,at.y)>2.2) return true;      // the deck of a bridge
    if(double s=0.,side=0.,zr=0.;RailNear(at.x,at.y,Rail::Deck+r,s,side,zr)) if(const RailSpan* q=RailSpanAt(s);q && q->on==Footing::Bridge && at.z<zr-Rail::Ballast-.55 && at.z+tall>zr-1.3) return true;
    // A train says for one height whether it is there: ask it at his chest as well.
    return g.Besides(at.x,at.y,at.z,r,tall) || (tall>1. && g.rail.Solid(at.x,at.y,at.z+.8,r));
}

bool Dicht(const Game& g,const V& at,double r,double tall,bool fijn)
{
    bool ja=false;
    g.crash.Walls(g.walls).Near(at.x,at.y,r,[&](int i) { if(ja) return; const Block& b=g.walls[size_t(i)]; ja=at.z<b.top-.02 && at.z+tall>b.low && b.Touches(at.x,at.y,r); });
    if(!ja) g.crash.Posts(at.x,at.y,r+.6,[&](int,const Frail& f) { if(ja) return; Block b{}; ja=Crash::Upright(f,b) && at.z<b.top-.02 && at.z+tall>b.low && b.Touches(at.x,at.y,r); });
    return ja || Massa(g,at,r,tall,fijn) || at.z<Land(g,at.x,at.y,at.z)-.02;
}
double Ruim(const Game& g,const V& at,const V& weg,double ver,double r,double tall)
{
    const V d=Een(weg); for(double s=std::min(.6,ver);;s=std::min(ver,s+.9)) { if(Dicht(g,at+d*s,r,tall)) return std::max(0.,s-.9); if(s>=ver) return ver; }
}

bool Zicht(const Game& g,const V& a,const V& b,double tot)
{
    const V d=b-a; double vrij=1.;
    g.crash.Walls(g.walls).Near((a.x+b.x)*.5,(a.y+b.y)*.5,std::max(std::abs(d.x),std::abs(d.y))*.5+.1,[&](int i) {
        const Block& w=g.walls[size_t(i)]; if(vrij<tot || (w.halfX<.4 && w.halfY<.4)) return;
        double au,av; w.Own(a.x,a.y,au,av); const double q[3]={d.x*w.turn.c+d.y*w.turn.s,d.y*w.turn.c-d.x*w.turn.s,d.z},o[3]={au,av,a.z},low[3]={-w.halfX,-w.halfY,w.low},high[3]={w.halfX,w.halfY,w.top};
        double in=0.,uit=1.; for(int k=0;k<3;k++) { if(std::abs(q[k])<1.e-9) { if(o[k]<=low[k] || o[k]>=high[k]) return; continue; } const double u=(low[k]-o[k])/q[k],e=(high[k]-o[k])/q[k]; in=std::max(in,std::min(u,e)); uit=std::min(uit,std::max(u,e)); if(in>=uit) return; }
        vrij=std::min(vrij,in);
    });
    if(vrij<tot) return false;
    for(int k=1;k<8;k++) { const V q=a+d*(k/8.*tot); if(Land(g,q.x,q.y,q.z)>q.z+.3) return false; }
    return true;
}

static V Glijd(const V& d,const V& n) { const double k=Punt(d,n); return k<0.?d-n*k:d; }
// Which way is out of something that only says yes or no.
static bool Uitweg(const Game& g,const V& van,const V& at,double r,double tall,V& n)
{
    if(Massa(g,{van.x,van.y,at.z},r,tall)) { n={0.,0.,van.z>at.z?1.:-1.}; if(!Massa(g,{at.x,at.y,van.z},r,tall)) return true; }
    V som; for(double ver:{.2,.45,.8}) { for(int k=0;k<12;k++) { const V e=Richting(k*Pi_/6.); if(!Massa(g,at+e*ver,r,tall)) som=som+e; } if(Plat(som)>.3) { n=Een({som.x,som.y,0.}); return true; } som={}; }
    const V d=van-at; if(Plat(d)<1.e-6) return false; 
    n=Een({d.x,d.y,0.}); return true;
}

Stoot Ga(const Game& g,V& p,const V& weg,V& v,double r,double tall)
{
    Stoot s; const int stukken=std::max(1,int(std::ceil(Lengte(weg)/.2))); V d=weg*(1./stukken); V som;
    const auto merk=[&](const Raak& c) { s.raak=true; if(c.n.z>.5) s.vloer=true; else if(c.n.z<-.5) s.dak=true; else { s.wand=true; s.paal|=c.paal; som=som+c.n*std::max(1.e-4,c.diep); } if(c.n.z<=.5) { s.top=std::max(s.top,c.top); s.low=std::min(s.low,c.low); s.blok=c.blok; } };
    const V begin=p;
    const double hoogst=p.z+.5+1.2*Plat(weg)+std::max(0.,weg.z);                                 // one step up at a time
    for(int i=0;i<stukken;i++) {
        V q=p+d; Raak c;
        for(int k=0;k<7 && Diepst(g,p,q,r,tall,c);k++) { q=q+c.n*(c.diep+1.e-5); merk(c); d=Glijd(d,c.n); v=Glijd(v,c.n); c=Raak{}; }
        if(c=Raak{};Diepst(g,p,q,r,tall,c) && c.diep>.03) {      // between two things: where he was is good
            if(Raak o;!Diepst(g,p,p,r,tall,o) || o.diep<c.diep) {
                // Unless he is in a wedge already: then he makes himself thin and slides on through it.
                bool door=false; if(o.diep>.02) for(double r1:{r-o.diep-.012,r-o.diep-.05,.12}) { if(r1<.1) continue; V q1=p+d; Raak e; for(int k=0;k<9 && Diepst(g,p,q1,r1,tall,e);k++) { q1=q1+e.n*(e.diep+1.e-5); e=Raak{}; } if(e=Raak{};!Diepst(g,p,q1,r1,tall,e) || e.diep<.004) { if(Lengte(q1-p)<.45) { q=q1; door=true; } break; } }
                if(!door) { q=p; s.vast=true; } } }
        // He may have come within a hand's breadth of it already: then the smaller measure stops him.
        if(Massa(g,q,r,tall)) for(double r1:{r,r-.10,r-.18}) { if(!Massa(g,q,r1,tall)) break; if(Massa(g,p,r1,tall)) continue;
            V n{}; if(Uitweg(g,p,q,r1,tall,n)) { Raak h; h.n=n; h.diep=.01; merk(h); d=Glijd(d,n); v=Glijd(v,n); q=p+d+n*.004; }
            const auto fout=[&](const V& e) { Raak o; return Massa(g,e,r1,tall) || (Diepst(g,p,e,r,tall,o) && o.diep>.03); };
            // Its edge runs askew to the way that was felt: a little further off it, or only up and down.
            if(fout(q)) { const V hoog1{0.,0.,d.z}; bool ja=false; for(const V& e:{p+d+n*.03,p+hoog1+n*.03,p+hoog1}) if(!fout(e)) { q=e; ja=true; break; } if(!ja) { q=p; s.vast=true; d=d*.0; } }
            break; }
        const double hoog=std::max(p.z,q.z)+.02,f=Bodem(g,q.x,q.y,hoog);
        if(q.z<f && f<=hoog+.6 && f<=hoogst) {
            // The ground carries him up, but never into what hangs over it: under the foot of an overhanging rock he stays before it.
            const double was=q.z; q.z=f; Raak o,n;
            if(Diepst(g,p,q,r,tall,o) && o.diep>.03 && (!Diepst(g,p,p,r,tall,n) || n.diep<o.diep)) { if(std::abs(o.n.z)<.5) merk(o); q=p; q.z=std::max(p.z,was); if(Raak e;Diepst(g,p,q,r,tall,e) && e.diep>.03) q=p; s.vast=true; }
            s.vloer=s.raak=true; if(v.z<0.) v.z=0.; if(d.z<0.) d.z=0.; }
        p=q; if(s.vast) break;
    }
    // Was he in something already (the game let him sink into it), then he slides out of it over a few pictures and does not hop.
    if(const double ver=Lengte(p-begin),mag=Lengte(weg)+.65;ver>mag) p=begin+(p-begin)*(mag/ver);
    if(s.wand) { if(Plat(som)>1.e-7) s.n=Een({som.x,som.y,0.}); else s.wand=false; }
    return s;
}

bool Vrijplek(const Game& g,V& p,double ver)
{
    for(double e=.0;e<=ver;e+=.35) for(int h=0;h<3;h++) for(int k=0;k<(e>0.?16:1);k++) {
        const double w=k*Pi_/8.; V q{p.x+e*std::cos(w),p.y+e*std::sin(w),p.z+(h==0?0.:h==1?e*.7:-e*.7)}; if(h && e<=0.) continue;
        if(q.z<Land(g,q.x,q.y,q.z)) q.z=Land(g,q.x,q.y,q.z);
        if(!Dicht(g,q,Dik,Lang,true)) { p=q; return true; }
    }
    return false;
}
}
