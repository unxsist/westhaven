// Where the secrets lie, what stays of them, the wisp that leads to the next, the feast of a chain and the little book. See IslandGeheim.h.
#include "IslandGeheim.h"
#include "IslandWeet.h"
#include "IslandSim.h"
#include "IslandShape.h"
#include "IslandSites.h"
#include "IslandRegieSpul.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace island
{
using namespace regie;
namespace
{
using K=Geheim::Kind;
// Six that belong together, round one place. The coordinates of what belongs to a site move with it.
struct Row { const char* name; double x,y,near,far; K kinds[Geheim::Chain]; };
const Row Rows[]={
    {"thuis",HomeX-42.,HomeY,48.,250.,{K::Door,K::Owl,K::Mouse,K::Stones,K::Phone,K::Hat}},
    {"oude stad",-2050.,1000.,40.,360.,{K::Phone,K::Statue,K::Mouse,K::Well,K::Lever,K::Lamp}},
    {"nieuwe stad",2250.,350.,40.,420.,{K::Phone,K::Statue,K::Lever,K::Digs,K::Owl,K::Mouse}},
    {"boerderij",FarmX,FarmY,45.,300.,{K::Well,K::Hat,K::Tracks,K::Door,K::Lever,K::Stones}},
    {"winterdorp",WinterX,WinterY,45.,300.,{K::Door,K::Tracks,K::Lamp,K::Owl,K::Phone,K::Statue}},
    {"goudstad",WestX,WestY,45.,330.,{K::Lamp,K::Digs,K::Lever,K::Mouse,K::Well,K::Hat}},
    {"kasteel",-1450.,3380.,45.,320.,{K::Statue,K::Well,K::Door,K::Owl,K::Stones,K::Lamp}},
    {"schateiland",-80.,3380.,25.,260.,{K::Digs,K::Tracks,K::Lamp,K::Statue,K::Phone,K::Stones}},
    {"dorp",2350.,2250.,45.,330.,{K::Phone,K::Hat,K::Well,K::Mouse,K::Owl,K::Digs}},
    {"dino-eiland",-3650.,2650.,40.,380.,{K::Tracks,K::Digs,K::Stones,K::Door,K::Lever,K::Phone}},
    {"raketbasis",4120.,2550.,45.,380.,{K::Lever,K::Door,K::Tracks,K::Statue,K::Digs,K::Hat}},
};
constexpr int Chains1=int(std::size(Rows));
struct Roll { uint32_t s; explicit Roll(uint32_t seed):s(seed*2654435761u^0x9E3779B9u) { for(int i=0;i<3;i++) R(); } double R() { s^=s<<13; s^=s>>17; s^=s<<5; return double(s>>8)/16777216.; } double R(double a,double b) { return a+(b-a)*R(); } };
V Ahead(double x,double y,double yaw,double d) { return {x+d*std::cos(yaw),y+d*std::sin(yaw),0.}; }
bool Night(double h) { return h>19.2 || h<5.2; }
}

int Geheim::Chains() { return Chains1; }
const char* Geheim::ChainName(int c) { return c>=0 && c<Chains1?Rows[c].name:""; }
const char* Geheim::KindName(Kind k) { static const char* const N[]={"deur","lamp","stenen","telefoon","leeuw","sporen","muis","hendel","put","uil","schelpen","muts"}; static_assert(std::size(N)==size_t(Kind::Count)); return size_t(k)<std::size(N)?N[size_t(k)]:""; }

Geheim::Geheim()
{
    std::array<int,size_t(Kinds)> nth{};
    for(int c=0;c<Chains1;c++) for(int n=0;n<Chain;n++) { Spot q; q.kind=Rows[c].kinds[n]; q.chain=c; q.nth=n; q.like=nth[size_t(q.kind)]++; spots.push_back(q); }
    // After them the places of the feasts, one for each chain.
    for(int c=0;c<Chains1;c++) { Spot q; q.kind=Kind::Count; q.chain=c; q.nth=Chain; spots.push_back(q); }
}
int Geheim::Finds() const { return std::popcount(found[0])+std::popcount(found[1]); }
bool Geheim::Whole(int c) const { if(c<0 || c>=Chains1) return false; for(int n=0;n<Chain;n++) if(!Found(c*Chain+n) && !(spots[size_t(c*Chain+n)].tried && !spots[size_t(c*Chain+n)].here)) return false; return true; }

// "found.found.feasts", as bits; a field in what the director saves (Regie::Save). Whatever is damaged counts as nothing.
std::string Geheim::Save() const { char b[80]; std::snprintf(b,sizeof b,"%llx.%llx.%x",static_cast<unsigned long long>(found[0]),static_cast<unsigned long long>(found[1]),unsigned(feasts)); return b; }
void Geheim::Load(const std::string& w)
{
    const char* p=w.c_str(); unsigned long long v[3]={}; for(int k=0;k<3;k++) { char* e=nullptr; v[k]=std::strtoull(p,&e,16); if(e==p || *e!=(k<2?'.':'\0')) return; p=e+1; }
    const int all=Chains1*Chain; found[0]=v[0]; found[1]=all<128?v[1]&((uint64_t(1)<<(all-64))-1u):v[1]; feasts=uint32_t(v[2])&((1u<<Chains1)-1u);
}

// ---------------------------------------------------------------- where it lies
bool Geheim::Place(const Game& g,int k)
{
    Spot& q=spots[size_t(k)]; if(q.tried) return q.here;
    q.tried=true; const Row& row=Rows[q.chain]; Roll d(uint32_t(k+1)*977u+13u); const bool feast=q.kind==Kind::Count;
    double cx=row.x,cy=row.y; if(feast) { int n=0; cx=cy=0.; for(int i=0;i<Chain;i++) if(const Spot& o=spots[size_t(q.chain*Chain+i)];o.here) { cx+=o.x; cy+=o.y; n++; } if(!n) return false; cx/=n; cy/=n; }
    const auto lone=[&](double x,double y,double room) { for(size_t i=0;i<spots.size();i++) if(const Spot& o=spots[i];int(i)!=k && o.here) { if(std::hypot(o.x-x,o.y-y)<room) return false; for(const V& w:o.way) if(std::hypot(w.x-x,w.y-y)<room*.5) return false; } return true; };
    // Somebody has to be able to come there on foot: from at least three sides, for a good way.
    const auto open=[&](double x,double y,double from) { int n=0; for(int i=0;i<8;i++) { const double a=i*Pi*.25; const V b=Ahead(x,y,a,from),e=Ahead(x,y,a,from+13.); n+=Walks(g,e.x,e.y,b.x,b.y); } return n>=3; };
    const auto road=[&](double x,double y) { double away=0.,z=0.,along=0.; int which=0; double best=1.e9; if(RoadNear(x,y,30.,away,z,which,along)) best=away-CountryRoads()[size_t(which)].half; if(g.paved && best>6.) for(int i=0;i<16;i++) { const V p=Ahead(x,y,i*Pi/8.,6.+4.*(i%3)); if(g.paved(p.x,p.y,Surface(p.x,p.y))) best=std::min(best,6.+4.*(i%3)); } return best; };
    static constexpr double Room[Kinds+1]={3.4,1.9,5.2,1.7,3.,1.4,2.3,1.3,2.5,1.9,2.6,1.2,7.};
    const int kind=int(q.kind); const double room=Room[kind];
    for(int n=0;n<420;n++) {
        // First as it should be (the box along a road, the cross on the sand), later wherever there is room; the circle grows a little too.
        const bool strict=n<200; const double wide=row.far*(n<300?1.:1.45),r=feast?d.R(0.,wide):std::sqrt(d.R(row.near*row.near,wide*wide)),a=d.R(0.,2.*Pi),x=cx+r*std::cos(a),y=cy+r*std::sin(a); double z=0.;
        const double h=Terrain(x,y); if(h<.7) continue;
        if(q.kind==Kind::Digs && strict && h>5.5) continue;
        if(q.kind!=Kind::Digs && strict && h<1.8) continue;
        if(!Flat(g,x,y,room,q.kind==Kind::Door || feast?.75:.5,z) || OnWay(g,x,y,room+1.5) || !lone(x,y,feast?22.:strict?46.:30.)) continue;
        if(strict && q.kind==Kind::Phone && road(x,y)>15.) continue;
        if(!open(x,y,room+.4)) continue;
        // It looks towards where he comes from: the side with the most room, and rather the middle of the place.
        double yaw=0.,best=-1.e9; for(int i=0;i<16;i++) { const double b=i*Pi/8.; const V p=Ahead(x,y,b,room+.3),e=Ahead(x,y,b,room+9.); double w=std::cos(b-std::atan2(cy-y,cx-x)); if(!Walks(g,e.x,e.y,p.x,p.y)) w-=3.; if(w>best) { best=w; yaw=b; } } if(best<-1.5) continue;
        std::vector<V> way; bool ok=true;
        if(q.kind==Kind::Stones) for(int i=0;i<5;i++) { const V p=Ahead(x,y,yaw+Pi+(i-2)*.62,3.5); way.push_back({p.x,p.y,Surface(p.x,p.y)}); }
        else if(q.kind==Kind::Statue || q.kind==Kind::Lever || q.kind==Kind::Hat) {
            ok=false; const double from=q.kind==Kind::Statue?7.5:q.kind==Kind::Lever?13.:15.,to=q.kind==Kind::Statue?10.:q.kind==Kind::Lever?19.:27.,big=q.kind==Kind::Statue?1.8:q.kind==Kind::Lever?2.4:1.5;
            for(int i=0;i<24 && !ok;i++) { const double b=yaw+(i%2?-1.:1.)*(.35+.11*i),e=d.R(from,to); const V p=Ahead(x,y,b,e); double pz=0.; if(!Flat(g,p.x,p.y,big,.5,pz) || OnWay(g,p.x,p.y,big+1.) || std::abs(pz-z)>(q.kind==Kind::Statue?.9:4.)) continue; const V s0=Ahead(x,y,b,1.6),s1=Ahead(x,y,b,e-1.6); if(!Walks(g,s0.x,s0.y,s1.x,s1.y)) continue; way.push_back({p.x,p.y,pz}); ok=true; }
        } else if(q.kind==Kind::Tracks) {
            // Step by step over ground that he can walk on, with a bend here and there, to a place where a bush can stand.
            ok=false; for(int turn=0;turn<6 && !ok;turn++) {
                way.assign(1,{x,y,z}); double b=yaw+turn*1.05,bend=d.R(-.10,.10); V at{x,y,z};
                for(int i=0;i<30;i++) { if(i%7==6) bend=d.R(-.16,.16); bool step=false; for(int e=0;e<7 && !step;e++) { const double c=b+bend+(e%2?-1.:1.)*.22*((e+1)/2); const V p=Ahead(at.x,at.y,c,1.6); if(Walks(g,at.x,at.y,p.x,p.y) && !OnWay(g,p.x,p.y,1.) && Dry(p.x,p.y)) { b=c; at={p.x,p.y,Surface(p.x,p.y)}; way.push_back(at); step=true; } } if(!step) break; }
                double ez=0.; while(way.size()>18 && !ok) { const V& e=way.back(); if(Flat(g,e.x,e.y,1.9,.7,ez) && std::hypot(e.x-x,e.y-y)>17.) ok=true; else way.pop_back(); }
            }
        }
        if(!ok) continue;
        q.x=x; q.y=y; q.z=z; q.yaw=yaw; q.way=std::move(way); q.here=true; return true;
    }
    return false;
}
int Geheim::Near(double x,double y,double within) const
{
    int best=-1; double least=within; for(size_t k=0;k<spots.size();k++) if(const Spot& q=spots[k];q.here && q.kind!=Kind::Count) { const double d=std::hypot(q.x-x,q.y-y); if(d<least) { least=d; best=int(k); } } return best;
}

// ---------------------------------------------------------------- what he found
void Geheim::Find(Game& g,Regie& r,int k)
{
    if(k<0 || k>=Chains1*Chain) return;
    const bool fresh=!Found(k); if(!fresh) return;
    found[size_t(k/64)]|=uint64_t(1)<<(k%64); changed=true; const Spot& q=spots[size_t(k)]; const Pose p=g.Real();
    // It is drawn in the little book, and a wisp comes up that knows where the next one is.
    page=q.chain; drawing=k; opened=r.clock+3.4; browsing=false; shut=0.; r.Say(Hear::Chime,p.x,p.y,p.z+1.6,.8,2);
    int next=-1; for(int n=1;n<Chain && next<0;n++) { const int j=q.chain*Chain+(q.nth+n)%Chain; if(!Found(j) && spots[size_t(j)].here) next=j; }
    if(next<0 && Whole(q.chain) && spots[size_t(Chains1*Chain+q.chain)].here) next=Chains1*Chain+q.chain;           // all of them: the wisp goes to where the feast will be
    if(next>=0) wisp={next,q.x,q.y,q.z+1.2,q.yaw,r.clock,0.};
}
void Geheim::Browse(int from) { browsing=true; drawing=-1; shut=.4; opened=-1.e9; if(from>=0) page=from; else { page=Chains1-1; Turn(1); if(Finds()==0) page=0; } }
void Geheim::Turn(int by)
{
    // Only leaves with something on them; with none he keeps looking at the first.
    drawing=-1; if(page<0) return;
    for(int n=1;n<=Chains1;n++) { const int c=((page+by*n)%Chains1+Chains1)%Chains1; for(int k=0;k<Chain;k++) if(Found(c*Chain+k)) { page=c; return; } }
}
void Geheim::Shut() { page=-1; drawing=-1; browsing=false; }

// ---------------------------------------------------------------- the step
void Geheim::Step(Game& g,Regie& r,double dt)
{
    // One after the other in the first seconds: where they lie follows from the land, so nobody has to be told.
    if(placed<spots.size()) { Place(g,int(placed)); placed++; }
    const Pose me=g.Real(); const bool quiet=g.space.Busy() || g.toybox.open || g.Splashing();
    if(page>=0 && !browsing && r.clock>opened+7.5) Shut();
    if(crowned>0. && r.clock>crowned) crowned=-1.;
    const int all=Chains1*Chain;

    // ---- From one phone box to another. Whoever stands in the stars is taken along; he steps out in front of the other one.
    if(goes>=0) { const Spot& q=spots[size_t(goes)]; const int n=trips+1; goes=-1; const double x=q.x+1.7*std::cos(q.yaw),y=q.y+1.7*std::sin(q.yaw); g.Teleport(x,y,q.yaw); trips=n; r.Say(Hear::Pop,q.x,q.y,q.z+1.4,1.); r.Say(Hear::Twinkle,q.x,q.y,q.z+2.,1.); return; }
    if(g.active==Foot && !r.Busy()) for(int i=Most;i<2*Most;i++) if(const Act* a=r.ActOf(i);a && a->what==regie::Story::Secret && a->phase==secret::Trip) {
        const int k=int(a->seed)-1; if(k<0 || k>=all || spots[size_t(k)].kind!=Kind::Phone) continue;
        const double t=r.T(*a); if(t>1.7 && t<2.3 && std::hypot(me.x-a->x,me.y-a->y)<2.9) goes=secret::Dials(r,k);
    }
    // ---- What everybody sees happen: whoever stands by when it comes to light has found it.
    for(int i=0;i<2*Most;i++) if(const Act* a=i>=Most?r.ActOf(i):nullptr;a && a->what==regie::Story::Secret && a->phase==secret::Shown) {
        const int k=int(a->seed)-1; if(k<0 || k>=all) continue;
        const double x=a->x,y=a->y; if(std::hypot(me.x-x,me.y-y)>60. || r.T(*a)<(spots[size_t(k)].kind==Kind::Mouse?3.:1.6)) continue;
        if(spots[size_t(k)].kind==Kind::Digs && r.T(*a)>2.1 && int(std::floor(a->v[2]+.5))==r.self && crowned<r.clock+60. && r.T(*a)<3.) crowned=r.clock+420.;
        Find(g,r,k);
    }
    // ---- Asleep or awake.
    nap-=dt;
    if(Act& a=r.nook;a.On() && a.what==regie::Story::Secret) {
        const double d=r.Nearest(g,a.x,a.y); alone=d>75.?alone+dt:0.;
        // Two woke the same one at the same moment: the first in the row goes on with it.
        bool twice=false; for(int i=0;i<r.self;i++) twice|=r.nooks[size_t(i)].On() && r.nooks[size_t(i)].seed==a.seed;
        if(twice || alone>3.) { r.Ends(a); nap=.5; }
        else if(const int n=r.weet && d>5. && (a.phase==0 || a.phase==secret::After)?r.weet->Near(r,me.x,me.y,12.):-1;n>=0 && std::hypot(r.weet->things[size_t(n)].x-me.x,r.weet->things[size_t(n)].y-me.y)+1.5<d) { r.Ends(a); nap=1.5; r.weet->nap=0.; }      // one of the other things of his is nearer: a wall, a statue, a toy
        else if(int(a.seed)<=secret::Feast) if(const int k=Near(me.x,me.y,14.);k>=0 && k!=int(a.seed)-1 && (a.phase==0 || a.phase==secret::After) && d>16.) r.Ends(a);
    } else if(!r.nook.On() && nap<=0. && !quiet && r.leads) {
        nap=.25; const double v=std::min(r.pace,30.); int k=Near(me.x,me.y,34.+.6*v);
        // Where a whole chain was found there is a feast, on every evening that he comes by.
        const double hour=g.weather.hour; int party=-1; if(Night(hour)) for(int c=0;c<Chains1;c++) if(const Spot& q=spots[size_t(all+c)];q.here && Whole(c) && std::hypot(q.x-me.x,q.y-me.y)<38.) party=c;
        const uint32_t seed=party>=0?uint32_t(secret::Feast+party+1):uint32_t(k+1); if(party>=0) k=all+party;
        if(k>=0 && std::abs(me.z-spots[size_t(k)].z)<30.) {
            bool taken=false; for(int i=0;i<Most;i++) if(i!=r.self) { taken|=r.nooks[size_t(i)].On() && r.nooks[size_t(i)].seed==seed; if(i<r.self) if(const Body b=Who(g,i);b.here && std::hypot(b.x-spots[size_t(k)].x,b.y-spots[size_t(k)].y)<34.) taken=true; }
            if(!taken) {
                const Spot& q=spots[size_t(k)]; Act w; w.what=regie::Story::Secret; r.ids=r.ids%250+1; w.id=r.ids; w.owner=r.self+Most; w.seed=seed; w.x=q.x; w.y=q.y; w.z=q.z; w.yaw=q.yaw; w.began=w.since=r.clock;
                w.phase=party>=0?(feasts>>party&1u) && fed==party?secret::After:0:Found(k)?secret::After:0; if(party>=0) { fed=party; if(!(feasts>>party&1u)) { feasts|=1u<<party; changed=true; } }
                if(q.kind==Kind::Tracks && Found(k) && !q.way.empty()) { w.since=r.clock-200.; w.v[1]=q.way.back().x-q.x; w.v[2]=q.way.back().y-q.y; }
                r.nook=w; r.told=0.; for(int i=0;i<Most;i++) r.tapped2[size_t(i)]=r.parts[size_t(i)].taps; alone=0.;
            }
        }
    }
    // ---- The wisp: before him, as fast as he comes along; it waits, and when he does something else it goes home.
    if(wisp.On()) {
        const Spot& q=spots[size_t(wisp.to)]; const double age=r.clock-wisp.since,dx=q.x-wisp.x,dy=q.y-wisp.y,far=std::hypot(dx,dy),away=std::hypot(me.x-wisp.x,me.y-wisp.y);
        if(age>2.4) {
            // The nearer he is, the faster it goes on; it never leaves him behind.
            const double go=std::clamp((17.+.8*std::min(r.pace,30.)-away)*1.1,0.,6.+1.25*r.pace); if(far>2.) { const double v=std::min(go*dt,far); wisp.x+=dx/far*v; wisp.y+=dy/far*v; wisp.yaw=std::atan2(dy,dx); }
            const double under=std::max({Surface(wisp.x,wisp.y),0.,g.Floor(wisp.x,wisp.y,wisp.z+6.)}),want=(under>wisp.z+4.?under+1.5:under+2.1)+.35*std::sin(r.clock*2.1); wisp.z+=(want-wisp.z)*(1.-std::exp(-dt*3.));
            wisp.still=away>42.+1.5*r.pace?wisp.still+dt:std::max(0.,wisp.still-dt);
        } else wisp.z+=dt*.6;
        if(far<3. && away<16.) { wisp.still+=dt*4.; } if(wisp.still>40. || Found(wisp.to) || g.space.Busy() || std::abs(me.z-wisp.z)>220.) wisp={};
    }
}
void Geheim::Draw(const Game& g,Regie& r,Scene& s)
{
    const Pose me=g.Real(); const int all=Chains1*Chain; if(g.space.Busy()) return;
    for(int k=0;k<all+Chains1;k++) {
        const Spot& q=spots[size_t(k)]; if(!q.here || std::abs(q.x-me.x)>240. || std::abs(q.y-me.y)>240.) continue;
        Act* a=nullptr; const uint32_t seed=k<all?uint32_t(k+1):uint32_t(secret::Feast+k-all+1); for(int i=Most;i<2*Most && !a;i++) if(Act* b=r.ActOf(i);b && b->what==regie::Story::Secret && b->seed==seed) a=b;
        if(k<all) secret::Show(g,r,k,a,Found(k),s); else if(a || (Whole(k-all) && Night(g.weather.hour))) secret::Party(g,r,k-all,a,s);
    }
    if(wisp.On()) {
        const double t=r.clock-wisp.since,in=Spring(t/.9)*(1.-Soft((wisp.still-38.)/2.)); regie::Prop& p=s.Put(regie::Model::Wisp,wisp.x+.25*std::sin(r.clock*3.1),wisp.y+.25*std::cos(r.clock*2.7),wisp.z,wisp.yaw,.9*in); p.glow=1.; p.tint=0xa8ffd8u; p.squash=1.+.12*std::sin(r.clock*7.); s.Light(wisp.x,wisp.y,wisp.z,0xa8ffd8u,.9*in,9.);
        for(int n=0;n<6;n++) { const double u=std::fmod(r.clock*.8+n*.167,1.); s.Put(regie::Model::Spark,wisp.x-1.6*u*std::cos(wisp.yaw)+.2*std::sin(n*2.4),wisp.y-1.6*u*std::sin(wisp.yaw)+.2*std::cos(n*2.4),wisp.z-.5*u,r.clock+n,.35*(1.-u)*in).tint=0xd8fff0u; }
        const int chirp=int(r.clock/2.6); if(chirp!=fedChirp) { fedChirp=chirp; r.Say(Hear::Twinkle,wisp.x,wisp.y,wisp.z,.7,chirp%8); }
    }
    // Whoever caught the crab wears its crown.
    for(int i=0;i<Most;i++) if(i==r.self?crowned>r.clock:r.parts[size_t(i)].crown) if(const Body b=Who(g,i);b.here && !b.rides) { regie::Prop& p=s.Put(regie::Model::Crown,b.x,b.y,b.z+b.high+.02,b.yaw,1.3); p.glow=.35; }
}
}
