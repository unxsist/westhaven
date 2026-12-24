#include "IslandSim.h"
#include "IslandSolid.h"
#include "IslandCityPlan.h"
#include "IslandCityFloor.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <iterator>

// The stations up in the air: those whose platform lies on a bridge. Beside the platform comes a deck with the building on it, on legs that stand
// clear of the streets; stairs go down to the street (or the beach) and a lift goes the same way. Everything is said in the axes of the building:
// u along the platform, v away from the rails, both from the middle of the rails; the drawing (IslandRailway.inl) and the floors he walks on
// (RailDecks) come out of the same numbers, and Tests/Rail.cpp climbs every one of them.
namespace island
{
namespace
{
using std::abs; using std::max; using std::min;

// What is a choice of the place. A panel of deck is 5.5 by 4.9 m, the first row begins 7.4 m from the rails, under the back of the platform.
struct Layout
{
    const char* id; int manner;                 // 0 green iron, 1 white timber, 2 white steel (Tools/rail/lucht.py)
    int cols,rows;                              // panels: cols/2 on both sides of the middle
    int gap0,gap1;                              // of the outer row these columns stay away, as room for the stairs (none: 0,0)
    double su,sv,du,dv;                         // the head of the stairs, and the way they go down
    double lu,lv,fu,fv;                         // the lift, and the side where one gets out below
    double low;                                 // nothing ends below this height: the foot stands on a landing stage when the land is lower
    double p0,p1,pv,ph;                         // a landing stage at that height, from u p0 to p1, its middle at v pv, half as wide as ph (none: 0,0)
    bool hall;                                  // the great hall also stands on the far side of the rails
};
constexpr Layout Layouts[]={
    {"oosterstad",0,8,4,0,0, 22.,23.7,1.,0., -1.5,28.6,0.,1., -1.e9, 0.,0.,0.,0., true},          // between the houses as they stand now (23 December, counted with the walls of the game: tmp/rots/trap.cpp)
    {"zuidmeer",  1,8,4,0,0,-13.5,27.0,0.,1., -1.5,28.6,0.,1., -1.e9, 0.,0.,0.,0., false},
    {"westerstad",2,8,4,0,0, -22.,22.1,-1.,0., -14.,28.6,0.,1., 1.2, -44.,8.,31.85,1.65, false}};
constexpr double Cell=5.5,Row=4.9,First=7.4;

const Layout* LayoutOf(int station)
{
    if(station<0 || station>=StationCount) return nullptr;
    static const auto of=[] {
        std::array<const Layout*,StationCount> out{};
        for(int k=0;k<StationCount;k++) for(const Layout& l:Layouts) if(!std::strcmp(l.id,Stations()[size_t(k)].id)) {
            const RailSpan* r=RailSpanAt(Stations()[size_t(k)].at);
            if(r && r->on==Footing::Bridge) out[size_t(k)]=&l;             // on another course it may stand on the ground
        }
        return out;
    }();
    return of[size_t(station)];
}

// Seen from above, in the axes of the building.
struct Axes
{
    double x,y,ux,uy;                           // u points along (ux,uy), v to its left... (-uy,ux)
    explicit Axes(const Station& st) { const RailPoint c=RailAt(st.at); x=c.x; y=c.y; ux=std::cos(c.yaw)*st.side; uy=std::sin(c.yaw)*st.side; }
    Waypoint At(double u,double v,double z=0.) const { return {x+ux*u-uy*v,y+uy*u+ux*v,z}; }
    void Own(double px,double py,double& u,double& v) const { const double dx=px-x,dy=py-y; u=dx*ux+dy*uy; v=dy*ux-dx*uy; }
};

// May a leg stand here? Not on the asphalt or right beside it, not in a house, and not in the way of the stairs and the lift.
int Rough(const Layout& l,double u,double v,const Waypoint& p)
{
    if(abs(u-l.lu)<2.6 && abs(v-l.lv)<2.6) return 9;
    const double a=(u-l.su)*l.du+(v-l.sv)*l.dv,b=abs((u-l.su)*l.dv-(v-l.sv)*l.du);
    if(a>-.5 && a<24. && b<3.1) return 9;
    if(!wijk::Planned(p.x,p.y)) return 0;
    const double free=wijk::Clear(wijk::Of(wijk::TownAt(p.x,p.y)),p.x,p.y,8.);
    return free>.9?0:wijk::Driven(p.x,p.y)?9:free>-2.6?1:9;          // 1: on the pavement, close to the houses
}
}

int RailDeckReach(int station,double& half)
{
    const Layout* l=LayoutOf(station);
    if(!l) return -1;
    half=l->cols*.5*Cell;
    return l->manner;
}

const RailDeck* RailDeckAt(int station)
{
    if(!LayoutOf(station)) return nullptr;
    static const auto all=[] {
        std::array<RailDeck,StationCount> out;
        for(int k=0;k<StationCount;k++) if(const Layout* l=LayoutOf(k)) {
            const Station& st=Stations()[size_t(k)];
            const Axes ax(st);
            RailDeck& d=out[size_t(k)];
            d.station=k; d.manner=l->manner; d.hall=l->hall; d.x=ax.x; d.y=ax.y; d.yaw=std::atan2(ax.uy,ax.ux);
            const double rails=RailAt(st.at).z; d.top=rails+Rail::Floor-.45;
            d.half=l->cols*.5*Cell; d.out=First+l->rows*Row;
            // ---- The panels.
            for(int j=0;j<l->rows;j++) for(int i=0;i<l->cols;i++) if(!(l->gap1>l->gap0 && j==l->rows-1 && i>=l->gap0 && i<l->gap1)) d.panels.push_back({-d.half+i*Cell,First+j*Row});
            // ---- Its edge, from the platform round to the platform, open where the stairs begin and where the lift stops.
            std::vector<Waypoint> round{{-d.half,First,0.},{-d.half,d.out,0.}};
            if(l->gap1>l->gap0) {
                const double a=-d.half+l->gap0*Cell,b=-d.half+l->gap1*Cell;
                round.push_back({a,d.out,0.}); round.push_back({a,d.out-Row,0.}); if(b<d.half-.1) { round.push_back({b,d.out-Row,0.}); round.push_back({b,d.out,0.}); }
            }
            if(!(l->gap1==l->cols && l->gap1>l->gap0)) round.push_back({d.half,d.out,0.}); else round.push_back({d.half,d.out-Row,0.});
            round.push_back({d.half,First,0.});
            const double open[2][3]={{l->su,l->sv,RailDeck::Half},{l->lu,l->lv,1.62}};
            for(size_t i=0;i+1<round.size();i++) {
                const Waypoint a=round[i],b=round[i+1]; const double len=std::hypot(b.x-a.x,b.y-a.y),ex=(b.x-a.x)/len,ey=(b.y-a.y)/len;
                double from=0.; std::vector<std::pair<double,double>> holes;
                for(const auto& o:open) { const double t=(o[0]-a.x)*ex+(o[1]-a.y)*ey,off=abs((o[0]-a.x)*ey-(o[1]-a.y)*ex); if(off<2.2 && t>0. && t<len) holes.push_back({t-o[2],t+o[2]}); }
                std::sort(holes.begin(),holes.end());
                holes.push_back({len,len});
                for(const auto& h:holes) { if(h.first-from>.3) d.edges.push_back({a.x+ex*from,a.y+ey*from,a.x+ex*h.first,a.y+ey*h.first}); from=h.second; }
            }
            // ---- The stairs: flights of 5.1 m with a landing between them, as many as it takes to come down gently enough.
            const auto soil=[&](double u,double v) { const Waypoint p=ax.At(u,v); return max(l->low,Surface(p.x,p.y)); };
            for(int n=1;n<9;n++) {
                const double run=n*RailDeck::Run+(n-1)*RailDeck::Rest;
                double low=-1.e9; for(double b:{-1.8,0.,1.8}) for(double a:{.2,1.4}) low=max(low,soil(l->su+l->du*(run+a)-l->dv*b,l->sv+l->dv*(run+a)+l->du*b));
                const double foot=low+.02,fall=(d.top-foot)/n;
                if(fall>3.4) continue;
                double u=l->su,v=l->sv,z=d.top;
                for(int i=0;i<n;i++) { d.flights.push_back({u,v,z,fall}); u+=l->du*(RailDeck::Run+RailDeck::Rest); v+=l->dv*(RailDeck::Run+RailDeck::Rest); z-=fall; }
                d.du=l->du; d.dv=l->dv; d.foot={l->su+l->du*run,l->sv+l->dv*run,foot};
                break;
            }
            // ---- The lift.
            { double low=-1.e9; for(double a:{-1.2,0.,1.2,2.4}) low=max(low,soil(l->lu+l->fu*a,l->lv+l->fv*a)); d.lift={l->lu,l->lv,low+.03}; d.fu=l->fu; d.fv=l->fv; }
            if(l->p1>l->p0) d.stage={l->p0,l->p1,l->pv,l->ph,l->low};
            // ---- The legs: under the deck where two panels meet, and under the rest of the platform. Each looks for the nearest good place itself.
            const auto stand=[&](double u,double v,double head,double su,double sv) {
                double best=1.e9,bu=0.,bv=0.;
                for(double a=-su;a<=su+.01;a+=.5) for(double b=-sv;b<=sv+.01;b+=.7) {
                    const Waypoint p=ax.At(u+a,v+b); const int rough=Rough(*l,u+a,v+b,p);
                    if(rough>8) continue;
                    if(const double cost=std::hypot(a,b)+rough*3.;cost<best) { best=cost; bu=u+a; bv=v+b; }
                }
                if(best>1.e8) return;
                for(const RailDeck::Leg& o:d.legs) if(std::hypot(o.u-bu,o.v-bv)<3.5) return;
                const Waypoint p=ax.At(bu,bv); const double low=max(-28.,Terrain(p.x,p.y));
                if(head-low>4.6) d.legs.push_back({bu,bv,low,head});
            };
            constexpr double Under[3]={.66,.80,.58};                          // the crown of a leg reaches this far above the rails under a platform
            for(double v:{First+Row,First+3.*Row}) for(double u=-d.half+Cell;u<d.half;u+=2.*Cell) stand(u,v,d.top,2.5,2.1);
            for(double u:{28.,39.,50.}) for(double e:{-1.,1.}) stand(e*u,Rail::Edge+Rail::Width*.5+.05,rails+Under[d.manner],4.,.7);
            if(l->hall) for(double u:{-36.,-24.,-12.,0.,12.,24.,36.}) stand(u,-6.95,d.top-.32,4.,0.);
        }
        return out;
    }();
    return &all[size_t(station)];
}

// The landing stage of Westerstad has a rope at knee height along both sides. Measured (IslandCuts.inl) it is a wall, and the one on the side of the land shuts the
// lift. The railing on the side of the water stands in RailDecks below; the bollards stay solid as they are measured.
void OwnRails(const std::string& mesh,std::vector<Cut>& cuts)
{
    if(!mesh.compare(0,18,"SM_RailLuchtSteige")) cuts.erase(std::remove_if(cuts.begin(),cuts.end(),[](const Cut& c) { return max(c.halfX,c.halfY)>1.f; }),cuts.end());
}

Waypoint RailDeck::At(double u,double v,double z) const { const double c=std::cos(yaw),s=std::sin(yaw); return {x+c*u-s*v,y+s*u+c*v,z}; }

// Nothing may be built here: the line itself, and the decks with their stairs, lifts and what lies below them.
bool RailRoom(double x,double y)
{
    double s=0.,side=0.,z=0.;
    if(RailNear(x,y,11.,s,side,z)) return true;
    for(int k=0;k<StationCount;k++) if(const Layout* l=LayoutOf(k)) {
        const Axes ax(Stations()[size_t(k)]); double u,v; ax.Own(x,y,u,v);
        if(abs(u)>90. || abs(v)>90.) continue;
        const double half=l->cols*.5*Cell+2.5,out=First+l->rows*Row+2.5;
        if(abs(u)<half && v>0. && v<out) return true;
        if(abs(u)<Rail::Halfway+3. && v>0. && v<Rail::Edge+Rail::Width+4.) return true;
        const double a=(u-l->su)*l->du+(v-l->sv)*l->dv,b=abs((u-l->su)*l->dv-(v-l->sv)*l->du);
        if(a>-1. && a<27. && b<4.6) return true;
        const double c=(u-l->lu)*l->fu+(v-l->lv)*l->fv,e=abs((u-l->lu)*l->fv-(v-l->lv)*l->fu);
        if(c>-3. && c<8. && e<4.) return true;
    }
    return false;
}

// How high something may stand here (`room` metres round its middle) under the decks of the high stations, their stairs and lifts; 1e9: nothing hangs over it.
double RailCeiling(double x,double y,double room)
{
    double top=1.e9;
    for(int k=0;k<StationCount;k++) if(LayoutOf(k)) {
        const Axes ax(Stations()[size_t(k)]); double u,v; ax.Own(x,y,u,v);
        if(abs(u)>90. || abs(v)>90.) continue;
        const RailDeck& d=*RailDeckAt(k);
        if(abs(u)<d.half+room && v>0. && v<d.out+room) top=min(top,d.top-1.);
        if(abs(u)<Rail::Halfway+room && v>0. && v<Rail::Edge+Rail::Width+room) top=min(top,d.top-1.);
        for(const auto& f:d.flights) {
            const double a=(u-f.u)*d.du+(v-f.v)*d.dv,b=abs((u-f.u)*d.dv-(v-f.v)*d.du);
            if(a>-room && a<RailDeck::Run+RailDeck::Rest+room && b<RailDeck::Half+room) top=min(top,f.z-f.fall*std::clamp((a+room)/RailDeck::Run,0.,1.)-.6);
        }
        for(const Waypoint& q:{Waypoint{d.foot.x+d.du*1.5,d.foot.y+d.dv*1.5,d.foot.z},Waypoint{d.lift.x+d.fu,d.lift.y+d.fv,d.lift.z}}) if(std::hypot(u-q.x,v-q.y)<3.2+room) top=min(top,q.z);
    }
    return top;
}

// The floors he walks on, the railings that keep him there, the stairs, the lift and the legs.
void RailDecks(Game& g)
{
    static const char* const Names[]={"luchtlift0","luchtlift1","luchtlift2","luchtlift3","luchtlift4","luchtlift5","luchtlift6","luchtlift7","luchtlift8","luchtlift9","luchtlift10","luchtlift11","luchtlift12","luchtlift13","luchtlift14","luchtlift15"};
    for(int k=0;k<StationCount;k++) if(const RailDeck* d=RailDeckAt(k)) {
        const auto floor=[&](double u0,double v0,double u1,double v1,double top,double thick) {
            const Waypoint m=d->At((u0+u1)*.5,(v0+v1)*.5); Block b{m.x,m.y,abs(u1-u0)*.5,abs(v1-v0)*.5,top,top-thick}; b.deck=true; b.turn=d->yaw; g.walls.push_back(b);
        };
        // The deck, row by row.
        double v=-1.; double a=0.,b=0.;
        const auto row=[&] { if(v>0.) floor(a,v,b,v+Row,d->top,.8); };
        for(const auto& p:d->panels) { if(p.v!=v || p.u>b+.1) { row(); v=p.v; a=p.u; } b=p.u+Cell; }
        row();
        const auto fence=[&](double u0,double v0,double z0,double u1,double v1,double z1,double deep) { WallAlong(g.walls,{d->At(u0,v0,z0),d->At(u1,v1,z1)},.07,1.15,deep); };
        for(const auto& e:d->edges) fence(e.u0,e.v0,d->top,e.u1,e.v1,d->top,.8);
        // The stairs. He keeps to the middle: the railings stand on both sides, over the landings as well.
        const double half=RailDeck::Half;
        for(size_t i=0;i<d->flights.size();i++) {
            const auto& f=d->flights[i]; const bool last=i+1==d->flights.size();
            const double u1=f.u+d->du*RailDeck::Run,v1=f.v+d->dv*RailDeck::Run,z1=f.z-f.fall,ru=d->du*RailDeck::Rest,rv=d->dv*RailDeck::Rest;
            const Waypoint head=d->At(f.u,f.v),foot=d->At(u1,v1);
            g.stairs.push_back({foot.x,foot.y,z1,head.x,head.y,f.z,half-.05,.35});
            if(!last) floor(min(u1,u1+ru)-abs(d->dv)*half,min(v1,v1+rv)-abs(d->du)*half,max(u1,u1+ru)+abs(d->dv)*half,max(v1,v1+rv)+abs(d->du)*half,z1,.5);
            for(double e:{-1.,1.}) {
                const double ou=-d->dv*e*half,ov=d->du*e*half;
                fence(f.u+ou,f.v+ov,f.z,u1+ou,v1+ov,z1,.45);
                if(!last) fence(u1+ou,v1+ov,z1,u1+ru+ou,v1+rv+ov,z1,.5);
            }
        }
        {   // The stone at its foot, and the gate that stands on it.
            const double u=d->foot.x,w=d->foot.y; floor(min(u-.5*d->du,u+1.5*d->du)-abs(d->dv)*2.55,min(w-.5*d->dv,w+1.5*d->dv)-abs(d->du)*2.55,max(u-.5*d->du,u+1.5*d->du)+abs(d->dv)*2.55,max(w-.5*d->dv,w+1.5*d->dv)+abs(d->du)*2.55,d->foot.z,1.6);
            for(double e:{-1.,1.}) { const Waypoint p=d->At(u+d->du*.4-d->dv*e*2.32,w+d->dv*.4+d->du*e*2.32); g.walls.push_back({p.x,p.y,.2,.2,d->foot.z+3.6,d->foot.z-1.5}); }
        }
        // The lift: a floor above and below, a wall on both sides, and above a railing on the far side.
        {
            const double u=d->lift.x,w=d->lift.y,low=d->lift.z;
            floor(u-1.62,w-1.62,u+1.62,w+1.62,d->top,.2); floor(u-1.9,w-1.9,u+1.9,w+1.9,low,1.2);
            const double cu=-d->fv,cv=d->fu;
            for(double e:{-1.,1.}) { const Waypoint p=d->At(u+cu*e*1.55,w+cv*e*1.55); Block s{p.x,p.y,1.62,.12,d->top+3.,low-1.}; s.turn=d->yaw+std::atan2(d->fv,d->fu); g.walls.push_back(s); }
            fence(u+d->fu*1.55-cu*1.6,w+d->fv*1.55-cv*1.6,d->top,u+d->fu*1.55+cu*1.6,w+d->fv*1.55+cv*1.6,d->top,.2);
            const Waypoint p=d->At(u,w); const double rise=d->top+.02-(low+.04);
            Chute c{Names[size_t(k)%std::size(Names)],{{p.x,p.y,low+.04},{p.x,p.y,d->top+.02}},{0.,rise},3.6,true,false}; g.chutes.push_back(std::move(c));
        }
        if(d->stage.u1>d->stage.u0) {
            floor(d->stage.u0,d->stage.v-d->stage.half,d->stage.u1,d->stage.v+d->stage.half,d->stage.z,.5);
            const double w=d->stage.v+d->stage.half-.1; fence(d->stage.u0+RailDeck::Berth,w,d->stage.z,d->stage.u1,w,d->stage.z,.5);       // a railing on the side of the water, except where boats lie
        }
        constexpr double Thick[3]={.30,.38,.28};
        for(const auto& l:d->legs) { const Waypoint p=d->At(l.u,l.v); const double t=Thick[d->manner]; Block b1{p.x,p.y,t,t,l.head-.7,l.foot-1.}; b1.turn=d->yaw; g.walls.push_back(b1); }
    }
}
}
