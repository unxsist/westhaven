#include "IslandKade.h"
#include "IslandCityFloor.h"
#include "IslandCityPlan.h"
#include "IslandHamletSpel.h"
#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island::kade
{
namespace
{
constexpr double Half=2.88,Pi_=3.141592653589793;           // half of what a barge takes from the water, its fenders too
struct Kind { const char* model; double length; };
// In this order along the water, so that no two alike lie side by side; the quiet houseboats in between.
constexpr Kind Kinds[]={{"gevel/Schuit1",16.6},{"gevel/Schuit4",15.},{"gevel/Schuit2",15.6},{"gevel/Woonboot3",15.2},{"gevel/Schuit5",16.4},{"gevel/Schuit6",17.2},{"gevel/Schuit3",17.},{"gevel/Woonboot4",15.2}};
struct Post { double x=0.,y=0.,ox=0.,oy=0.; bool fits=true; };          // of the railing: where it stands, and which way the street is

Waypoint On(const wijk::Canal& c,double at)
{
    at=std::clamp(at,0.,c.run.back()); size_t k=1; while(k+1<c.run.size() && c.run[k]<at) k++;
    const Waypoint &a=c.line[k-1],&b=c.line[k]; const double t=(at-c.run[k-1])/std::max(1.e-6,c.run[k]-c.run[k-1]);
    return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,0.};
}
// The posts of the railing as they are drawn: FIslandBuilder::Harbour in the new city, TownWater in the old one.
std::vector<std::vector<Post>> Rails(const wijk::Canal& c,int town)
{
    std::vector<std::vector<Post>> all; const double off=c.half+.28,end=c.run.back();
    if(town==wijk::NewTown) {
        const double whole=wijk::Circuit(c,off); const int pieces=int(whole/2.6); auto& row=all.emplace_back();
        for(int k=0;k<=pieces;k++) {
            Waypoint o; const double s=whole*k/pieces; const Waypoint q=wijk::Round(c,off,s,&o);
            const bool lamp=k%7==3,bench=k%19==8,cap=(s>end && s<end+Pi_*off) || s>2.*end+Pi_*off; bool pier=false;
            if(c.half>10.) for(double p=72.;p<whole-20.;p+=118.) pier|=std::abs(s-p)<21.;                                    // the jetties, and the boats beside them
            row.push_back({q.x,q.y,o.x,o.y,!lamp && !bench && !cap && !pier});
        }
    } else for(double side:{-1.,1.}) {
        const int pieces=int(end/2.9); auto& row=all.emplace_back();
        for(int k=0;k<=pieces;k++) {
            const double run=end*k/pieces; const Waypoint q=On(c,run),a=On(c,run-1.),b=On(c,run+1.); const double l=std::max(1.e-6,std::hypot(b.x-a.x,b.y-a.y)),tx=(b.x-a.x)/l,ty=(b.y-a.y)/l;
            row.push_back({q.x-ty*side*off,q.y+tx*side*off,-ty*side,tx*side,k%7!=3});
        }
    }
    return all;
}
bool Fits(const wijk::Plan& plan,const wijk::Canal& c,const std::vector<Post>& row,int at,const Kind& kind)
{
    const Post& p=row[size_t(at)]; if(!p.fits) return false;
    // Side: to the right of who stands on the street and looks at the boat... from the water it is the left; the model has its stern there.
    const double sx=p.oy,sy=-p.ox,from=-kind.length*.5-1.2,to=kind.length*.5+3.4;
    const double high=wijk::Level(p.x+p.ox*.5,p.y+p.oy*.5); if(high<-.95 || high>.75) return false;
    bool left=false,right=false;
    for(int e:{-1,1}) for(int n=1;n<9;n++) {
        const int k=at+e*n; if(k<0 || k>=int(row.size())) break; const Post& q=row[size_t(k)];
        const double u=(q.x-p.x)*sx+(q.y-p.y)*sy,v=(q.x-p.x)*p.ox+(q.y-p.y)*p.oy;
        if(n==1 && std::abs(wijk::Level(q.x+q.ox*.5,q.y+q.oy*.5)-high)>.14) return false;
        if(n<3 && wijk::Clear(plan,q.x,q.y,3.,false)<.15) return false;                    // a street goes over the water here
        const bool beyond=u<from || u>to; if(!beyond && (v<-.30 || v>1.1)) return false;    // the quay bends away under it, or leaves a gap that nobody steps over
        if(!beyond && Ground+wijk::Level(q.x+q.ox*1.5,q.y+q.oy*1.5)<.8) return false;       // no quay: a beach
        (u<0.?left:right)|=beyond; if(beyond) break;
    }
    if(!left || !right) return false;
    // In a bend its far side sticks out: the sightseeing boats keep their lane.
    if(c.half>10.) for(double u=from+1.;u<=to-1.;u+=1.5) if(wijk::Canalside(plan,p.x+sx*u-p.ox*(.28+2.*Half),p.y+sy*u-p.oy*(.28+2.*Half))<-2.*Half-.35) return false;
    for(double u=from+.6;u<=to-.6;u+=2.) for(double v:{-1.6,-3.4,-5.4,-6.6}) if(Terrain(p.x+sx*u+p.ox*v,p.y+sy*u+p.oy*v)>-1.7) return false;
    for(const wijk::Bridge& b:plan.bridges) {
        const double u=(b.x-p.x)*sx+(b.y-p.y)*sy,v=(b.x-p.x)*p.ox+(b.y-p.y)*p.oy; if(std::abs(v)>c.half*2.+12.) continue;
        if(u>from-b.half-5. && u<to+b.half+5.) return false;
    }
    for(const Waypoint& e:{c.line.front(),c.line.back()}) if(std::hypot(e.x-p.x,e.y-p.y)<c.half+kind.length*.5+5.) return false;    // the steps at its ends, the mouth to the sea
    return true;
}
std::vector<Berth> Find()
{
    std::vector<Berth> all; int nth=0;
    for(int town:{int(wijk::NewTown),int(wijk::OldTown)}) {
        const wijk::Plan& plan=wijk::Of(town);
        for(const wijk::Canal& c:plan.canals) {
            if(town==wijk::OldTown && !c.sea) continue;                                     // the narrow one belongs to the sightseeing boats
            for(const std::vector<Post>& row:Rails(c,town)) {
                int side=0;
                for(int k=3;k+3<int(row.size());k++) {
                    const Kind& kind=Kinds[size_t(nth)%std::size(Kinds)]; if(!Fits(plan,c,row,k,kind)) continue;
                    const Post& p=row[size_t(k)]; const double gap=side%3==2?44.:24.; bool free=true;
                    for(const Berth& b:all) { const double d=std::hypot(b.x-p.x,b.y-p.y),same=std::cos(b.yaw)*p.ox+std::sin(b.yaw)*p.oy; if(d<(same>0.?gap:c.half>10.?0.:27.)) free=false; }
                    if(!free) continue;
                    // The gate is where a post of the railing would stand; the edge of the quay lies .28 further.
                    all.push_back({kind.model,p.x-p.ox*.28,p.y-p.oy*.28,Ground+wijk::Level(p.x,p.y)+wijk::PathTop,std::atan2(p.oy,p.ox),kind.length,town});
                    nth++; side++;
                }
            }
        }
    }
    return all;
}
}
std::span<const Berth> Berths() { static const std::vector<Berth> all=Find(); return all; }
bool Gate(double x,double y) { for(const Berth& b:Berths()) if(std::abs(b.x-x)<1.2 && std::abs(b.y-y)<1.2 && std::hypot(b.x-x,b.y-y)<1.2) return true; return false; }
bool Moored(double x,double y,double more)
{
    for(const Berth& b:Berths()) {
        const double dx=x-b.x,dy=y-b.y; if(std::abs(dx)>40. || std::abs(dy)>40.) continue; const double c=std::cos(b.yaw),n=std::sin(b.yaw),u=dx*n-dy*c,v=dx*c+dy*n;
        if(u>-b.length*.5-more && u<b.length*.5+2.9+more && v<more && v>-2.*Half-more) return true;
    }
    return false;
}
void Toys(std::vector<hamlet::Play>& out,int group)
{
    using hamlet::Toy;
    struct Thing { const char* model; Toy kind; double x,y,turn,size; int note; };         // in the metres of the model: x along the boat, y towards the street
    static constexpr double Q=Pi_*.5; static constexpr Thing Things[]={
        {"gevel/Schuit1",Toy::Tulip,5.2,-2.85,0.,1.,0},{"gevel/Schuit1",Toy::Tulip,5.9,-3.65,0.,1.,4},{"gevel/Schuit1",Toy::Tulip,6.6,-2.75,0.,1.,7},
        {"gevel/Schuit3",Toy::Key,-1.96,-2.62,Q,1.,0},{"gevel/Schuit3",Toy::Key,-1.40,-2.62,Q,1.,2},{"gevel/Schuit3",Toy::Key,-.84,-2.62,Q,1.,4},{"gevel/Schuit3",Toy::Key,-.28,-2.62,Q,1.,5},
        {"gevel/Schuit3",Toy::Key,.28,-2.62,Q,1.,7},{"gevel/Schuit3",Toy::Key,.84,-2.62,Q,1.,9},{"gevel/Schuit3",Toy::Key,1.40,-2.62,Q,1.,11},{"gevel/Schuit3",Toy::Key,1.96,-2.62,Q,1.,12},
        {"gevel/Schuit3",Toy::Drum,3.55,-2.45,0.,.85,0},{"gevel/Schuit3",Toy::Drum,-3.55,-2.45,0.,.70,5},
        {"gevel/Schuit4",Toy::Honk,3.0,-1.55,0.,1.,0},{"gevel/Schuit4",Toy::Honk,-5.9,-3.15,2.2,1.,-5},
        {"gevel/Schuit5",Toy::Jelly,-3.45,-2.95,0.,.85,0},{"gevel/Schuit5",Toy::Jelly,3.45,-3.35,0.,.85,5},
        {"gevel/Schuit6",Toy::Swing,2.0,-2.2,0.,1.,0},
    };
    for(const Berth& b:Berths()) {
        const double c=std::cos(b.yaw),n=std::sin(b.yaw); bool any=false;
        for(const Thing& t:Things) if(!std::strcmp(t.model,b.model)) { out.push_back({t.kind,b.x+n*t.x+c*t.y,b.y-c*t.x+n*t.y,b.z+.06,b.yaw+t.turn,t.size,t.note,group}); any=true; }
        group+=any;
    }
}
}
