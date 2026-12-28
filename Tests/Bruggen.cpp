// The crossings of the country roads (IslandBruggen.cpp): the road is free from head to head, nobody goes through a side, the baskets carry him down
// and up, he can climb what looks like a stair, and everything that moves stays where it belongs. BRUG=<part of a name>: only that one. KORT=1: without the drives.
#include "IslandBruggen.h"
#include "IslandSolid.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <set>
#include <sstream>
using namespace island; using namespace island::brug;
static int bad=0;
// How far a place lies outside the arch of a tunnel (Tools/bruggen/tunnels.py, boog: 7.2 high, on straight feet); inside it is negative.
static double Buis(double H,double zij,double z)
{
    const double x=std::abs(zij); if(z<=3.6) return x-H; double best=1.e9; for(int i=0;i<=60;i++) { const double a=i*1.5708/60.; best=std::min(best,std::hypot(x-H*std::cos(a),z-3.6-3.6*std::sin(a))); } const double u=x/H,v=(z-3.6)/3.6; return u*u+v*v<1.?-best:best;
}
#define NEED(ok,...) do { if(!(ok) && ++bad<=40) { std::printf("FAIL  "); std::printf(__VA_ARGS__); std::puts(""); } } while(0)

// What a wheel stands on there: the land and its decks, or a floor of the plan.
static const Game* Baas=nullptr;
static double Vloer(const Plan& p,const Waypoint& q) { double h=Baas?Baas->Floor(q.x,q.y,q.z+.3):Surface(q.x,q.y); for(const Block& b:p.muur) if(b.deck && std::abs(b.x-q.x)<30. && std::abs(b.y-q.y)<30. && b.Away(q.x,q.y)<=0. && b.top<q.z+.8) h=std::max(h,b.top); return h; }

// The boxes of every model as measured, so with what OwnBridge takes away again.
struct Ruw { const char* mesh; int count; };
static const Cut RuwRij[]={
#include "IslandCuts.inl"
};
#define CUT_NAMES
static const Ruw RuwNaam[]={
#include "IslandCuts.inl"
};
#undef CUT_NAMES
static Firm::Drawn Getekend(const Stuk& s,const std::vector<Cut>* cuts)
{
    Firm::Drawn d; d.cuts=cuts; d.x=s.x; d.y=s.y; d.z=s.z; const double c=std::cos(s.yaw/57.29578),t=std::sin(s.yaw/57.29578); d.ax[0][0]=c; d.ax[0][1]=t; d.ax[1][0]=-t; d.ax[1][1]=c; d.size[0]=s.sx; d.size[1]=s.sy; d.size[2]=s.sz; return d;
}
// The measured walls of my own parts, laid here by the game's own code (Firm in IslandSolid.cpp): as they are in the game, without a dump of it.
static int Eigen(Game& g,const Plan& p)
{
    Firm firm(g); for(const Stuk& s:p.stuk) if(const auto* cuts=CutsOf(std::string("SM_Bruggen")+s.mesh)) firm.Add(Getekend(s,cuts),int(&s-p.stuk.data()));
    const int n=firm.Settle(); std::vector<Waypoint> deur; for(int i=0;i<2;i++) deur.push_back({p.manden.x[i],p.manden.y[i],p.manden.boven[i]}); for(const Stair& t:p.trap) if(t.half<3.) { deur.push_back({t.x0,t.y0,t.z0}); const double L=std::hypot(t.x1-t.x0,t.y1-t.y0); deur.push_back({t.x0-(t.x1-t.x0)/L,t.y0-(t.y1-t.y0)/L,t.z0}); }
    for(const Firm::Piece& q:firm.pieces) if(q.why==Firm::Added) for(const Waypoint& w:deur) if(q.b.Away(w.x,w.y)<.3 && q.b.top>w.z+.35 && q.b.low<w.z+1.5) std::printf("in the way at (%.1f,%.1f,%.1f): %s, %.2f to %.2f\n",w.x,w.y,w.z,p.stuk[size_t(q.tag)].mesh,q.b.low,q.b.top);
    return n;
}
// The walls the game measures from everything that is drawn stand on and beside the crossings too. Tests/World.txt has those of the last dump; mine in there are as old as that dump (on 24 December
// a repaired stair stayed shut in this test for a night), so whatever lies wholly inside a part of mine is left out and laid anew. Bruggen <file>: that plan as it is. Bruggen kaal: none. Bruggen eigen: only mine.
static int Gemeten(Game& g,const Plan& p,const char* e)
{
    if(e && !std::strcmp(e,"kaal")) return 0;
    if(e && !std::strcmp(e,"eigen")) return Eigen(g,p);
    std::vector<Firm::Piece> mijn; int weg=0;
    if(!e) {
        std::map<std::string,std::vector<Cut>> ruw; const Cut* row=RuwRij; for(const Ruw& r:RuwNaam) { if(!std::strncmp(r.mesh,"SM_Bruggen",10)) { auto& its=ruw[r.mesh]; its.insert(its.end(),row,row+r.count); } row+=r.count; }
        auto kopie=std::make_unique<Game>(g); Firm firm(*kopie); for(const Stuk& s:p.stuk) if(const auto at=ruw.find(std::string("SM_Bruggen")+s.mesh); at!=ruw.end()) firm.Add(Getekend(s,&at->second),0);
        firm.Settle(); mijn=std::move(firm.pieces);
    }
    const auto VanMij=[&](const Block& b) { const double bc=std::cos(b.turn),bs=std::sin(b.turn); for(const Firm::Piece& q:mijn) { const double dx=b.x-q.b.x,dy=b.y-q.b.y; if(dx*dx+dy*dy>1600. || b.low<q.b.low-.8 || b.top>q.b.top+.8) continue; const double c=std::cos(q.b.turn),t=std::sin(q.b.turn); bool in=true;
        for(double i:{-1.,1.}) for(double j:{-1.,1.}) { const double x=dx+bc*b.halfX*i-bs*b.halfY*j,y=dy+bs*b.halfX*i+bc*b.halfY*j; if(std::abs(x*c+y*t)>q.b.halfX+.2 || std::abs(-x*t+y*c)>q.b.halfY+.2) in=false; } if(in) return true; } return false; };
    std::ifstream in(e?e:"Tests/World.txt"); std::vector<Waypoint> bij; std::string line; int n=0;
    for(const Lijn& l:p.lijn) for(double s=-20.;s<=l.L+20.;s+=20.) bij.push_back(l.Op(s)); for(const auto& v:p.rivier) for(size_t i=0;i<v.pad.size();i+=20) bij.push_back({v.pad[i].x,v.pad[i].y,0.}); for(const Stair& t:p.trap) bij.push_back({t.x0,t.y0,0.});
    double x0=1.e9,x1=-1.e9,y0=1.e9,y1=-1.e9; for(const Waypoint& w:bij) { x0=std::min(x0,w.x-60.); x1=std::max(x1,w.x+60.); y0=std::min(y0,w.y-60.); y1=std::max(y1,w.y+60.); }
    while(std::getline(in,line)) if(!line.empty() && line[0]=='W') {
        Block b{}; int deck=0,firm=0; double turn=0.; if(std::sscanf(line.c_str()+1,"%lf %lf %lf %lf %lf %lf %d %lf %d",&b.x,&b.y,&b.halfX,&b.halfY,&b.top,&b.low,&deck,&turn,&firm)<9 || !firm || b.x<x0 || b.x>x1 || b.y<y0 || b.y>y1) continue;
        const double ver=50.+std::max(b.halfX,b.halfY); bool dicht=false; for(const Waypoint& w:bij) if(std::abs(w.x-b.x)<ver && std::abs(w.y-b.y)<ver) { dicht=true; break; } if(!dicht) continue;
        b.turn=turn; b.deck=deck!=0; b.firm=true; b.stays=firm==2; b.goes=firm==3; if(b.low<-98.) b.low=-1.e9; if(firm==2 && VanMij(b)) { ++weg; continue; } g.walls.push_back(b); ++n; }
    if(e) return n;
    const int zelf=Eigen(g,p); std::printf("%d walls of others, %d of mine left out of the dump, %d of mine laid by the game's own code\n",n,weg,zelf); return n+zelf;
}
// One stair, up or down, with the stick forward from its foot (its head): does he come to the other end?
static bool Loopt(const Game& van,const Stair& t,bool op)
{
    auto g=std::make_unique<Game>(van); const double ax=op?t.x0:t.x1,ay=op?t.y0:t.y1,az=op?t.z0:t.z1,bx=op?t.x1:t.x0,by=op?t.y1:t.y0,bz=op?t.z1:t.z0,L=std::hypot(bx-ax,by-ay),yaw=std::atan2(by-ay,bx-ax);
    Pose q; q.x=ax+std::cos(yaw)*.2; q.y=ay+std::sin(yaw)*.2; q.z=az+(bz-az)*.2/std::max(L,.4)+.05; q.yaw=yaw; g->active=Foot; g->fleet[Foot]=q; Control go; go.go=1.; go.viewYaw=yaw;
    for(int k=0;k<60*(4+int(L));k++) { g->Step(go,1./60.); const Pose& h=g->Player(); if((h.x-ax)*std::cos(yaw)+(h.y-ay)*std::sin(yaw)>L-.45) return std::abs(h.z-bz)<.9; } return false;
}

int main(int argc,char** argv)
{
    const Plan& p=Overgangen(); const char* only=std::getenv("BRUG"); const bool kort=std::getenv("KORT")!=nullptr; const auto fresh=std::make_unique<Game>(); Zet(*fresh); Baas=fresh.get();
    const auto kaal=std::make_unique<Game>(*fresh); { const int n=Gemeten(*fresh,p,argc>1?argv[1]:nullptr); std::printf("%d measured walls stand round the crossings\n",n); }
    // ---- Every stair on foot, up and down: what works with my own walls has to work with the measured ones.
    if(!only) { int al=0,dicht=0,zelf=0; for(const Stair& t:p.trap) if(t.half<3.) for(bool op:{true,false}) { ++al; if(Loopt(*fresh,t,op)) continue; if(!Loopt(*kaal,t,op)) { ++zelf; std::printf("not with the stick straight on, measured walls or none: (%.1f,%.1f) %.1f to %.1f, %s\n",t.x0,t.y0,t.z0,t.z1,op?"up":"down"); continue; } ++dicht; NEED(false,"stair shut by a measured wall: (%.1f,%.1f) %.1f to %.1f, %s",t.x0,t.y0,t.z0,t.z1,op?"up":"down"); }
      std::printf("stairs: %d walks, %d shut by a measured wall, %d that this straight walk does not manage without them either\n",al,dicht,zelf); }
    // ---- Every part that is asked for has been made.
    if(std::filesystem::exists("Art/Bruggen/maat")) { std::set<std::string> seen; const auto ask=[&](const char* m) { if(std::strcmp(m,"Tij") && seen.insert(m).second) NEED(std::filesystem::exists("Art/Bruggen/maat/"+std::string(m)+".json"),"model %s is not in Art/Bruggen",m); }; for(const Stuk& s:p.stuk) ask(s.mesh); for(const Los& l:p.los) ask(l.mesh); std::printf("%zu kinds of parts, %zu parts, %zu that move, %zu walls\n",seen.size(),p.stuk.size(),p.los.size(),p.muur.size()); }
    int mine=0;
    // For who makes the land: where the road does not run on from the land onto a crossing, also of the ones that are not made here yet.
    for(const Lijn& l:p.lijn) if(!only) for(double e:{0.,l.L}) { double was=0.,erg=0.,waar=0.; for(double d=-9.;d<=9.;d+=.25) { const Waypoint q=l.Op(e+d); const double h=l.span->look==2?shape::Below(q.x,q.y,q.z+1.,Surface(q.x,q.y)):Surface(q.x,q.y); if(d>-9. && std::abs(h-was)>std::abs(erg)) { erg=h-was; waar=d; } was=h; } if(std::abs(erg)>.16) std::printf("land: %s, %s: a step of %.2f m at %.1f\n",l.span->name,e>0.?"far end":"near end",erg,waar); }
    for(size_t n=0;n<p.lijn.size();n++) if(p.klaar[n]) {
        const Lijn& l=p.lijn[n]; const char* naam=l.span->name; if(only && !std::strstr(naam,only)) continue; mine++;
        const bool open=l.span->look!=2; const double half=l.weg->half;
        // ---- Nothing stands in the way of a truck, from 30 metres before to 30 metres after it.
        for(double s=-30.;s<=l.L+30.;s+=.5) for(double z=-half+.2;z<=half-.2;z+=.8) { const Waypoint q=l.Op(s,z); for(const Block& b:p.muur) if(std::abs(b.x-q.x)<30. && std::abs(b.y-q.y)<30. && !b.deck && b.At(q.z+.6,4.6) && b.Away(q.x,q.y)<.1) { NEED(false,"%s: a wall in the road at %.1f, %.1f to the side (top %.1f, low %.1f above the deck)",naam,s,z,b.top-q.z,b.low-q.z); s+=3.; break; } }
        // ---- The deck joins the land without a step.
        if(open) for(double e:{0.,l.L}) for(double z:{-half+1.,0.,half-1.}) { double was=0.,erg=0.,waar=0.; for(double d=-9.;d<=9.;d+=.25) { if(const double at=l.span->from+e+d;at<0. || at>l.weg->run.back()) continue; const Waypoint q=l.Op(e+d,z); const double h=Vloer(p,q); if(shape::Below(q.x,q.y,q.z+1.,h)>-1.e8 && std::abs(shape::Below(q.x,q.y,q.z+1.,h)-q.z)<std::abs(h-q.z)) { was=q.z; continue; } if(was!=0. && std::abs(h-was)>std::abs(erg)) { erg=h-was; waar=e+d; } was=h; } NEED(std::abs(erg)<(l.weg->rank==3?.3:.16),"%s: a step of %.2f m at %.1f, %.1f to the side",naam,erg,waar,z); }
        // ---- And from head to head there is a floor under every wheel, just as high as the road says. (Not on the leaves of the drawbridge: those are their own.)
        if(open) { double erg=0.,waar=0.,opzij=0.; for(double s=-l.voor;s<=l.L+l.na;s+=.5) for(double z:{-half+.4,-half*.5,0.,half*.5,half-.4}) { const Waypoint q=l.Op(s,z); const double d=Vloer(p,q)-q.z; if(std::abs(d)>std::abs(erg)) { erg=d; waar=s; opzij=z; } } NEED(std::abs(erg)<.22,"%s: the floor is %.2f m off at %.1f, %.1f to the side",naam,erg,waar,opzij); }
        // ---- With the throttle down: straight along, and into the sides at every angle.
        int runs=0,off=0;
        if(open && !kort) for(int v:{int(Foot),1,2,3}) for(double hoek:{0.,.12,.5,1.1,-.12,-.5,-1.1}) for(double at:{.06,.31,.52,.77}) for(double snel:{12.,38.}) {
            if(v==Foot && snel>20.) continue;
            if(v!=Foot && fresh->KindOf(Vehicle(v))!=Kind::Car) continue;
            auto g=std::make_unique<Game>(*fresh); const double yaw=l.Koers(l.L*at)/57.29578; Pose q; const Waypoint w=l.Op(l.L*at); q.x=w.x; q.y=w.y; q.z=w.z; q.yaw=yaw+hoek; q.speed=v==Foot?4.:snel; g->active=Vehicle(v); g->fleet[size_t(v)]=q; g->airborne=false; Control go; go.go=1.; if(v==Foot) go.viewYaw=q.yaw; runs++;
            for(int i=0;i<60*4;i++) {
                g->Step(go,1./60.); const Pose& t=g->Player(); double s=0.,z=0.; if(g->active!=Vehicle(v) || !l.Waar(t.x,t.y,s,z) || s<2. || s>l.L-2.) break;
                if(g->hoist>0.) break;                                         // he stood across it and is being lifted out: that is not going off
                if(v==Foot || t.z>l.Boven(s)+1.4) continue;                 // on foot he may climb over it or walk onto a balcony; in the air he may fly
                if(std::abs(z)>l.rand+.4 || t.z<l.Boven(s)-1.) { bool deck=false; for(const Block& b:p.muur) deck|=b.deck && b.Away(t.x,t.y)<1.2; if(!deck) { off++; NEED(false,"%s: ride %d at %.0f m/s, angle %.2f, went off at %.0f, %.1f to the side, %.1f above the deck",naam,v,snel,hoek,s,z,t.z-l.Boven(s)); } break; }
            }
        }
        std::printf("%-22s %6.0f m, %3d runs, %d off\n",naam,l.L,runs,off);
    }
    // ---- Nothing of a crossing stands on the asphalt of another road, and whoever drives under a deck there has the height of a big truck.
    if(!only) for(const CountryRoad& w:CountryRoads()) if(w.rank<3) { double tot=-1.; for(double s=0.;s<=w.run.back();s+=1.) { if(s<tot) continue; const Waypoint a=RoadAt(w,std::max(0.,s-1.)),b=RoadAt(w,std::min(w.run.back(),s+1.)),m=RoadAt(w,s); const double k=std::atan2(b.y-a.y,b.x-a.x);
        for(double z=-w.half+.3;z<=w.half-.3 && s>=tot;z+=.7) { const double x=m.x-std::sin(k)*z,y=m.y+std::cos(k)*z,h=m.z+Hoger(x,y); for(const Block& q:p.muur) if(!q.deck && std::abs(q.x-x)<30. && std::abs(q.y-y)<30. && q.At(h+.5,3.9) && q.Away(x,y)<.1) { NEED(false,"on the asphalt of %s at %.0f, %.1f to the side (%.1f %.1f): a wall from %.1f to %.1f above it",w.id,s,z,x,y,q.low-h,q.top-h); tot=s+12.; break; } } } }
    // ---- The baskets: he walks in, goes down to the raft, steps out and comes up again.
    if(p.manden.los[0]>=0 && (!only || std::strstr("De Fjordbrug",only))) for(int i=0;i<2;i++) {
        const Manden& m=p.manden; auto g=std::make_unique<Game>(*fresh); Leven a; a.Begin(); const Lijn& l=*p.Van("De Fjordbrug"); double s=0.,z=0.; l.Waar(m.x[i],m.y[i],s,z);
        Pose q; const Waypoint w=l.Op(s,z-4.2); q.x=w.x; q.y=w.y; q.z=w.z; q.yaw=(l.Koers(s)+90.)/57.29578; g->active=Foot; g->fleet[Foot]=q; Control go,stil; go.go=1.; go.viewYaw=q.yaw; stil.viewYaw=q.yaw; double laag=1.e9,gat=0.; bool reed=false;
        for(int k=0;k<60*5;k++) { a.Stap(*g,1./60.); g->Step(stil,1./60.); }
        for(int k=0;k<60*40;k++) { const bool rijdt=g->riding>=0; g->Step(rijdt || reed?stil:go,1./60.); a.Stap(*g,1./60.); if(g->riding>=0) { reed=true; gat=std::max(gat,std::abs(a.los[size_t(m.los[i])].z+.08-g->Player().z)); } laag=std::min(laag,g->Player().z); if(reed && g->riding<0) break; }
        NEED(reed,"basket %d did not take him along (he stands at %.1f %.1f %.1f)",i,g->Player().x,g->Player().y,g->Player().z); NEED(laag<1.2,"basket %d stops at %.1f",i,laag); NEED(gat<.3,"basket %d hangs %.2f m from his feet",i,gat);
        std::printf("basket %d: down to %.2f, feet %.3f from its floor\n",i,laag,gat);
    }
    // ---- The refuge huts: up the stair with the stick forward.
    if(p.wad.aan && (!only || std::strstr("De Wadweg",only))) {
        const Lijn& l=*p.Van("De Wadweg"); for(const Stair& t:p.trap) { double s=0.,z=0.; if(!l.Waar(t.x0,t.y0,s,z) || std::abs(z)>12. || std::abs(z)<l.rand-1. || s<0. || s>l.L) continue; auto g=std::make_unique<Game>(*fresh); const double yaw=std::atan2(t.y1-t.y0,t.x1-t.x0); Pose q; q.x=t.x0-std::cos(yaw)*2.5; q.y=t.y0-std::sin(yaw)*2.5; q.z=l.Boven(s); q.yaw=yaw; g->active=Foot; g->fleet[Foot]=q; Control go; go.go=1.; go.viewYaw=yaw; double top=0.; for(int k=0;k<60*7;k++) { g->Step(go,1./60.); top=std::max(top,g->Player().z); } NEED(top>l.Boven(s)+2.8,"hut at %.0f: he comes no higher than %.2f above the road",s,top-l.Boven(s)); std::printf("hut at %.0f: up to %.2f above the road\n",s,top-l.Boven(s)); }
        // The tide of a whole round: how high, how long the road is wet, and that he can wade back onto it.
        auto g=std::make_unique<Game>(*fresh); Leven a; a.Begin(); Pose q; const Waypoint w=l.Op(l.L*.2); q.x=w.x; q.y=w.y; q.z=w.z; g->active=Foot; g->fleet[Foot]=q; double hoog=-9.,laag=9.,nat=0.; for(double t=0.;t<300.;t+=.05) { g->time=t; a.Stap(*g,.05); hoog=std::max(hoog,a.Tij()); laag=std::min(laag,a.Tij()); nat+=a.Tij()>1.25?.05:0.; }
        NEED(hoog>1.3 && hoog<1.45 && laag<-.1 && nat>60.,"tide from %.2f to %.2f, road wet for %.0f s",laag,hoog,nat); std::printf("tide from %.2f to %.2f, road wet for %.0f of 300 s\n",laag,hoog,nat);
    }
    // ---- The trains get through: nothing of a crossing stands in the room a train needs, and it does not ride through the deck or the cables.
    { int raak=0; for(double r=0.;r<RailLength();r+=2.) { const RailPoint q=RailAt(r);
        for(const Block& w:p.muur) if(std::abs(w.x-q.x)<60. && std::abs(w.y-q.y)<60. && w.Away(q.x,q.y)<2.1 && w.low<q.z+4.9 && w.top>q.z-.1) { double s=0.,zij=0.; const Lijn* van=nullptr; for(const Lijn& l:p.lijn) if((!only || std::strstr(l.span->name,only)) && l.Waar(q.x,q.y,s,zij) && std::abs(zij)<40. && s>-40. && s<l.L+40.) { van=&l; break; } if(van && raak++<4) NEED(false,"%s: a train at %.0f, %.1f to the side hits a wall (%.1f to %.1f, rails %.1f)",van->span->name,s,zij,w.low,w.top,q.z); }
        for(size_t n=0;n<p.lijn.size();n++) if(p.klaar[n] && p.lijn[n].span->look!=2) { const Lijn& l=p.lijn[n]; if(only && !std::strstr(l.span->name,only)) continue; double s=0.,zij=0.; if(!l.Waar(q.x,q.y,s,zij) || std::abs(zij)>l.rand+2. || s<2. || s>l.L-2.) continue; const double op=q.z-l.Boven(s); double nodig=9.;
            if(!std::strcmp(l.span->name,"De Fjordbrug") && std::abs(s-l.L*.5)<l.L*.5-90.) { const double u=(s-l.L*.5)/(l.L*.5-96.); nodig=2.7+32.7*std::min(1.,u*u)+5.; } else if(!std::strcmp(l.span->name,"De Fjordbrug")) nodig=47.; else if(!std::strcmp(l.span->name,"De Deltaboog")) nodig=90.;
            double dik=1.; for(const Stuk& t:p.stuk) if(std::hypot(t.x-q.x,t.y-q.y)<l.rand+2.5) { if(std::strstr(t.mesh,"Dun")) dik=std::min(dik,.35); if(!std::strcmp(t.mesh,"DekStaal")) dik=std::min(dik,.48); }
            const double onder=(std::abs(zij)<l.rand+.9?5.10:4.92)+dik+.10;      // the lantern of the brake van is 5.10 high in the middle of it; the chimney of the steam engine 4.92
            NEED(op<-onder || op>nodig,"%s: the rails lie %.2f m above the deck at %.0f (at least %.0f, or %.2f under it: the brake van is 5.10 high, the deck %.2f thick)",l.span->name,op,s,nodig,onder,dik); } } }
    // ---- Two who play on two PCs: the basket and the ball go along with a friend, and a lever pulled there opens the bridge here.
    if(p.manden.los[0]>=0 && (!only || std::strstr("De Fjordbrug",only))) for(int i=0;i<2;i++) {
        const Manden& m=p.manden; auto g=std::make_unique<Game>(*fresh); Leven a; a.Begin(); g->active=Foot; Pose& hij=g->fleet[Foot]; hij.x=m.x[i]+60.; hij.y=m.y[i]; hij.z=m.boven[i]; double z=m.onder,erg=0.; a.anderen.push_back({1,m.x[i],m.y[i],z});
        a.stand.mand=i?1.:0.; for(int n=0;n<1200;n++) { if(n>30) z=std::min(m.boven[i],z+2.2/60.); a.anderen[0].z=z; g->time+=1./60.; a.Stap(*g,1./60.); if(z>m.onder+.6 && z<m.boven[i]-.6) erg=std::max(erg,std::abs(a.los[size_t(m.los[i])].z+.08-z)); }
        NEED(erg<.05,"basket %d hangs %.2f m from the feet of the friend who rides in it",i,erg);
    }
    if(p.boog.aan && (!only || std::strstr("De Deltaboog",only))) for(int i=0;i<2;i++) {
        const Chute& w=p.lift[size_t(p.boog.lijn[i])]; auto g=std::make_unique<Game>(*fresh); Leven a; a.Begin(); g->active=Foot; Pose& hij=g->fleet[Foot]; hij.x=p.boog.m.x; hij.y=p.boog.m.y; hij.z=p.boog.m.z; double f=0.,erg=0.; a.anderen.push_back({1,0.,0.,0.});
        for(int n=0;n<3600 && f<w.far.back();n++) { f+=10./60.; size_t k=1; while(k+1<w.far.size() && w.far[k]<f) k++; const double u=std::clamp((f-w.far[k-1])/(w.far[k]-w.far[k-1]),0.,1.); const Waypoint &A=w.line[k-1],&B=w.line[k]; a.anderen[0]={1,A.x+(B.x-A.x)*u,A.y+(B.y-A.y)*u,A.z+(B.z-A.z)*u}; a.Stap(*g,1./60.); if(f>3. && f<w.far.back()-3.) erg=std::max(erg,std::abs(a.stand.bol[i]-f)); }
        NEED(erg<.3,"ball %d is %.2f m from the friend who rides in it",i,erg);
    }
    // ---- The animals in the river: the way through is free, who does nothing at all floats in at the mouth and out under the tail, and the swimmers get there.
    if(!only || std::strstr("De Rivierbrug",only)) {
        int bruggen=0; if(std::filesystem::exists("Source/Eiland/IslandRivers.inl")) for(const RoadSpan& n:RoadSpans()) bruggen+=!std::strcmp(n.name,"De Rivierbrug"); NEED(int(p.rivier.size())==bruggen,"%zu of %d bridges over the river have their animal",p.rivier.size(),bruggen); std::set<int> dieren;
        for(size_t r=0;r<p.rivier.size();r++) {
            const Rivier& v=p.rivier[r]; NEED(dieren.insert(v.soort).second,"the same animal twice in the river: %d",v.soort); int dicht=0,waar=0; double krap=99.,zij=0.;
            for(size_t i=0;i<v.pad.size();i++) { const auto& q=v.pad[i]; const double k=q.yaw/57.29578; for(double z=-q.half+.4;z<=q.half-.4;z+=.4) { const double x=q.x-std::sin(k)*z,y=q.y+std::cos(k)*z; for(const Block& b:fresh->walls) if(std::abs(b.x-x)<30. && std::abs(b.y-y)<30. && b.Away(x,y)<.15) { if(b.At(q.z+.1,1.)) { if(!dicht++) std::printf("  shut at %zu, %.1f to the side: %.1f to %.1f above the water\n",i,z,b.low-q.z,b.top-q.z); } else if(b.low>q.z && b.low-q.z<krap) { krap=b.low-q.z; waar=int(i); zij=z; } } } }
            NEED(!dicht,"animal %d: %d places in the river are shut",v.soort,dicht); NEED(krap>1.1,"animal %d: only %.1f m of air above the water",v.soort,krap); if(krap<2.6) std::printf("wish: animal %d has %.1f m of air above the water, 2.6 is good for the camera (at %d of %zu, %.1f to the side; mouth %.0f, tail %.0f)\n",v.soort,krap,waar,v.pad.size(),zij,v.kop,v.staart);
            auto g=std::make_unique<Game>(*fresh); Leven a; a.Begin(); Pose q; q.x=v.pad[0].x; q.y=v.pad[0].y; q.z=v.pad[0].z-1.; q.yaw=v.pad[0].yaw/57.29578; g->active=Foot; g->fleet[Foot]=q; Control stil; int hap=0,boer=0; double t=0.; for(;t<150. && !boer;t+=1./60.) { g->time+=1./60.; g->Step(stil,1./60.); a.Stap(*g,1./60.); for(const Geval& e:a.geval) { hap+=e.wat==Gebeurt::Hap; boer+=e.wat==Gebeurt::Boer; } }
            NEED(hap==1 && boer==1,"animal %d: floated for %.0f s, swallowed %d times, out again %d times, he is at %.1f %.1f %.1f, %.0f m down the course",v.soort,t,hap,boer,g->Player().x,g->Player().y,g->Player().z,a.stand.vloot[r].hij);
            // Five races; whoever stands on the bridge pulls again and again.
            std::set<int> wie; double langst=0.; const Spot3* hendel=nullptr; char naam[48]; std::snprintf(naam,sizeof naam,"rivierhendel_%zu",r); int hier=-1; for(size_t i=0;i<g->spots.size();i++) if(!std::strcmp(g->spots[i].id,naam)) { hendel=&g->spots[i]; hier=int(i); } NEED(hendel,"no lever %s",naam); if(!hendel) continue;
            q.x=hendel->x; q.y=hendel->y; q.z=hendel->z; for(int keer=0;keer<5;keer++) { double duur=0.; int eerst=-1; a.stand.vloot[r].trek=9.; for(int n=0;n<60*90;n++) { g->fleet[Foot]=q; g->used=n<1?hier:-1; g->time+=1./60.; a.Stap(*g,1./60.); if(a.stand.vloot[r].eerst>=0) eerst=a.stand.vloot[r].eerst; if(n>2 && a.stand.vloot[r].klok<0.) break; duur+=1./60.; } NEED(eerst>=0 && duur<89.,"animal %d: the race does not end",v.soort); wie.insert(eerst); langst=std::max(langst,duur); }
            NEED(wie.size()>1,"animal %d: always the same winner",v.soort); std::printf("animal %d: %zu m of river, %.1f m of air, floats through it in %.0f s, race of %.0f s at most, %zu winners in 5 races\n",v.soort,v.pad.size(),krap,t,langst,wie.size());
        }
    }
    if(p.klapbrug.aan && (!only || std::strstr("De Dolfijnenbrug",only))) {
        auto g=std::make_unique<Game>(*fresh),h=std::make_unique<Game>(*fresh); Leven a,b; a.Begin(); b.Begin(); g->active=h->active=Foot; for(size_t i=0;i<g->spots.size();i++) if(!std::strcmp(g->spots[i].id,"klaphendel_b")) { g->used=int(i); g->fleet[Foot].x=g->spots[i].x; g->fleet[Foot].y=g->spots[i].y; g->fleet[Foot].z=g->spots[i].z; }
        a.Stap(*g,1./60.); g->used=-1; NEED(a.verteld.size()==1 && a.verteld[0]==Leven::KlapB,"the lever he pulls is told %zu times",a.verteld.size()); b.Stap(*h,1./60.); NEED(!b.Dicht(),"the bridge opens by itself"); for(int n:a.verteld) b.Raak(n); b.Raak(200); b.Raak(-1); a.Stap(*g,1./60.); NEED(a.verteld.size()==1,"one pull is told again"); b.Stap(*h,1./60.); NEED(b.Dicht() && b.verteld.empty(),"a lever pulled by a friend does nothing here, or goes back to him");
    }
    // ---- The drawbridge: pull, wait, the ship goes through, it shuts. Nobody drives or walks into the gap, and nobody is lifted by a leaf.
    if(p.klapbrug.aan && (!only || std::strstr(p.lijn[size_t(p.klapbrug.lijn)].span->name,only))) {
        const Klapbrug& k=p.klapbrug; const Lijn& l=p.lijn[size_t(k.lijn)]; double ondiep=-99.; for(const Waypoint& w:k.geul) ondiep=std::max(ondiep,Terrain(w.x,w.y));
        std::printf("drawbridge at %.1f of %.1f, the ship goes %.0f m, shallowest %.2f\n",k.s,l.L,k.langs,ondiep); NEED(k.schip>=0 && ondiep<-.75,"the ship runs aground: %.2f",ondiep);
        for(int hoe=0;hoe<7;hoe++) {      // 0: one lever, 1: both, 2: he then walks at the gap, 3: a car at the barrier with the throttle down, 4: he stays standing on a leaf, 5: he comes down out of the air into the gap, 6: the same just when the ship is on its way through
            auto g=std::make_unique<Game>(*fresh); Leven a; a.Begin(); const Spot3* aan[2]{}; for(const Spot3& q:g->spots) for(int i=0;i<2;i++) if(!std::strcmp(q.id,i?"klaphendel_b":"klaphendel_a")) aan[i]=&q;
            NEED(aan[0] && aan[1],"no levers"); if(!aan[0] || !aan[1]) break;
            const auto Zetten=[&](double x,double y,double z,double yaw,int v) { Pose q; q.x=x; q.y=y; q.z=z; q.yaw=yaw; g->active=Vehicle(v); g->fleet[size_t(v)]=q; g->airborne=false; };
            const auto Op=[&](int i) { Zetten(aan[i]->x,aan[i]->y,aan[i]->z,aan[i]->yaw,Foot); for(int n=0;n<20;n++) g->Step(Control{},1./60.); Control c; c.use=true; g->Step(c,1./60.); const bool raak=g->used>=0; a.Stap(*g,1./60.); return raak; };
            NEED(Op(0),"lever does not answer"); if(hoe==1) NEED(Op(1),"other lever does not answer");
            if(hoe==4) { const Waypoint w=l.Op(k.s-3.); Zetten(w.x,w.y,w.z,0.,Foot); }
            double t=0.,open=-1.,dicht=-1.,ver=0.,laag=99.,val=0.,op=-1.; bool door=false; Control c; bool gezet=false;
            for(;t<150.;t+=1./60.) {
                if(a.stand.boom>=1. && !gezet && hoe==2) { gezet=true; const Waypoint w=l.Op(k.s-k.open-3.); Zetten(w.x,w.y,w.z,l.Koers(k.s)/57.29578,Foot); c.go=1.; c.viewYaw=l.Koers(k.s)/57.29578; }
                if(a.stand.hef[0]>.3 && !gezet && hoe==3) { gezet=true; const Waypoint w=l.Op(k.s-45.); Zetten(w.x,w.y,w.z,l.Koers(k.s)/57.29578,1); g->fleet[1].speed=30.; c.go=1.; }
                if(hoe>=5 && !gezet && a.stand.hef[0]>=1. && a.stand.hef[1]>=1. && (hoe==5 || std::abs(a.stand.opGeul-k.langs*.5)<22.)) { gezet=true; val=t; const Waypoint w=l.Op(k.s+2.,1.); Zetten(w.x,w.y,l.Boven(k.s)+6.,0.,Foot); g->airborne=true; }
                g->Step(c,1./60.); a.Stap(*g,1./60.); const Los& ship=a.los[size_t(k.schip)]; const Waypoint m=l.Op(k.s); if(std::hypot(ship.x-m.x,ship.y-m.y)<2.) { door=true; NEED(a.stand.hef[0]>=1. && a.stand.hef[1]>=1.,"the ship goes through while the bridge is at %.2f %.2f",a.stand.hef[0],a.stand.hef[1]); }
                if(open<0. && a.stand.hef[0]>=1. && a.stand.hef[1]>=1.) { open=t; for(double z:{-1.,1.}) { const Waypoint q=l.Op(k.s,z*(l.rand-.26)); bool vast=false; for(const Block& r:g->walls) vast|=std::abs(r.x-q.x)<20. && std::abs(r.y-q.y)<20. && r.Away(q.x,q.y)<.3 && r.At(q.z-.5,2.); NEED(!vast,"the railing of the open drawbridge still stands in the air"); } }
                if((hoe==2 || (hoe==3 && g->active==1)) && gezet && a.stand.hef[0]>.05) {      // (whoever keeps ramming loses his car and floats down by parachute: that may be anywhere)
                     double s=0.,z=0.; l.Waar(g->Player().x,g->Player().y,s,z); if(std::abs(z)<l.rand) ver=std::max(ver,s-(k.s-k.open)); laag=std::min(laag,g->Player().z-l.Boven(k.s-k.open)); }
                if(gezet && hoe>=5 && op<0. && a.stand.hef[0]<=.02 && a.stand.hef[1]<=.02) { op=t-val; double s=0.,z=0.; l.Waar(g->Player().x,g->Player().y,s,z); NEED(std::abs(s-k.s)<k.open && std::abs(g->Player().z-l.Op(s).z)<.6,"way %d: he does not stand on the leaves that came down for him: %.1f along, %.1f above",hoe,s-k.s,g->Player().z-l.Op(s).z); }
                if(hoe==4) NEED(a.stand.hef[0]<=0. && a.stand.hef[1]<=0.,"the leaf goes up under his feet");
                if(a.stand.fase==0) { dicht=t; break; }
            }
            if(hoe>=5) { std::printf("  way %d: under his feet after %.1f s\n",hoe,op); NEED(op>0. && op<(hoe==5?3.5:14.),"way %d: nothing under his feet for %.1f s",hoe,op); }
            NEED(dicht>0.,"way %d: it never shuts again (phase %d)",hoe,a.stand.fase); if(hoe<4) NEED(open>0. && door,"way %d: open at %.0f, ship through: %d",hoe,open,int(door)); if(hoe==2 || hoe==3) NEED(ver<1.,"way %d: he comes %.1f m into the gap",hoe,ver);
            for(double z:{-1.,1.}) { const Waypoint q=l.Op(k.s,z*(l.rand-.26)); bool vast=false; for(const Block& r:g->walls) vast|=std::abs(r.x-q.x)<20. && std::abs(r.y-q.y)<20. && r.Away(q.x,q.y)<.3 && r.At(q.z,1.); NEED(vast,"the shut drawbridge has no railing"); }
            // And once more from the other side: the ship has to turn round and be ready again.
            if(hoe==0) { double rust=0.; const int was=a.stand.kant; for(;rust<150. && (a.stand.keer!=0 || a.stand.kant==was);rust+=1./60.) a.Stap(*g,1./60.); NEED(a.stand.keer==0 && a.stand.kant!=was,"the ship does not come back"); std::printf("ship ready again after %.0f s\n",rust); }
            std::printf("drawbridge, way %d: open after %.0f s, shut after %.0f s, into the gap %.1f m\n",hoe,open,dicht,ver);
        }
    }
    // ---- Ten minutes of everything that moves, with him driving past it all: no number that is none, nothing that wanders off.
    { auto g=std::make_unique<Game>(*fresh); Leven a; a.Begin(); size_t wat=0; double ver=0.; const char* wie=""; g->active=Vehicle(1);
      for(const Lijn& l:p.lijn) { if(only && !std::strstr(l.span->name,only)) continue; for(double s=-40.;s<l.L+40.;s+=.8) { const Waypoint w=l.Op(s); Pose& q=g->fleet[1]; q.x=w.x; q.y=w.y; q.z=w.z; q.yaw=l.Koers(s)/57.29578; q.speed=24.; g->time+=1./30.; g->sound=std::fmod(s,60.)<.8?Cue::Horn:Cue::None; a.Stap(*g,1./30.); wat+=a.geval.size();
          for(const Los& q2:a.los) { NEED(std::isfinite(q2.x+q2.y+q2.z+q2.yaw+q2.pitch+q2.roll+q2.maat+q2.lx+q2.lz),"%s has lost itself",q2.mesh); bool loopt=false; for(const Loper& r:p.loper) loopt|=&q2==&a.los[size_t(r.los)]; if(loopt) { double t=0.,zij=0.; for(const Loper& r:p.loper) if(&q2==&a.los[size_t(r.los)]) { const Lijn& m=p.lijn[size_t(r.lijn)]; NEED(q2.weg || (m.Waar(q2.x,q2.y,t,zij) && std::abs(zij-r.zij)<.4 && t>-1. && t<m.L+1.),"%s has left its railing: at %.0f, %.1f to the side",q2.mesh,t,zij); } continue; }
            // What belongs along a whole tunnel has no home to stay near: the birds keep to its wall, what swims stays in its sea and out of the glass tube.
            const Lijn* tun=nullptr; double top=0.,romp=0.; if(!std::strncmp(q2.mesh,"Vlieg",5)) tun=p.Van("De Havikstunnel"); else if(!std::strncmp(q2.mesh,"Walvis",6) || !std::strncmp(q2.mesh,"School",6) || !std::strcmp(q2.mesh,"Rog")) { tun=p.Van("De Walvistunnel"); romp=q2.maat*(q2.mesh[0]=='W'?2.5:q2.mesh[0]=='S'?1.9:2.4); top=q2.maat*(q2.mesh[0]=='W'?8.:4.); }
            if(tun && !q2.weg) { const double H=tun->weg->half+1.7; double t=0.,zij=0.; for(double u=-top;u<=top+.01;u+=std::max(1.,top*.5)) { const double k=q2.yaw/57.29578,c=std::cos(q2.pitch/57.29578); const Waypoint pt{q2.x+std::cos(k)*c*u,q2.y+std::sin(k)*c*u,q2.z+std::sin(q2.pitch/57.29578)*u}; NEED(tun->Waar(pt.x,pt.y,t,zij),"%s is nowhere",q2.mesh); const double z=pt.z-tun->Boven(t);
                if(!romp) NEED(std::abs(zij)<H+.05 && std::abs(zij)>H-.9 && t>0. && t<tun->L,"%s is off its wall: at %.1f, %.1f to the side",q2.mesh,t,zij); else NEED(std::abs(t-tun->L*.5)<72. && std::abs(zij)<43. && z>-4. && Buis(H,zij,z)>romp*.85+.1,"%s swims through the glass or out of its sea: at %.1f from the middle, %.1f to the side, %.1f up",q2.mesh,t-tun->L*.5,zij,z); } continue; }
            if(!std::strcmp(q2.mesh,"Dolfijn")) { const Lijn* d=p.Van("De Dolfijnenbrug"); double t=0.,zij=0.; NEED(q2.weg || (d && d->Waar(q2.x,q2.y,t,zij) && std::abs(zij)<d->rand+12. && std::abs(zij)>d->rand+1.5 && t>-20. && t<d->L+20.),"a dolphin jumps beside its bridge: at %.0f, %.1f to the side",t,zij); continue; }      // they jump along with him
            if(q2.px!=0. && !q2.weg && std::strcmp(q2.mesh,"Zeilschip")) { const double d=std::hypot(q2.x-q2.px,q2.y-q2.py); if(d>ver) { ver=d; wie=q2.mesh; } } } } }
      NEED(ver<40.,"%s wandered %.0f m",wie,ver); std::printf("%zu things happened along the way; the furthest from home was %s, %.1f m\n",wat,wie,ver); }
    if(bad) { std::printf("%d failures\n",bad); return 1; }
    std::printf("PASS  crossings: %d of them, free from head to head, nobody falls off\n",mine);
}
