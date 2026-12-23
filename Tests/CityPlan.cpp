// The plans of the towns: may he drive, walk and live there? Without the engine.
#include "IslandCityFloor.h"
#include "IslandRail.h"
#include "IslandSim.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <unordered_map>
#include <vector>

using namespace island;
using namespace island::wijk;

static int bad=0;
static int town=0;                                     // which town
static const char* Town() { return wijk::Of(town).name; }
static void need(bool ok,const char* what,double a=0.,double b=0.) {
    if(ok) return;
    if(++bad<400) std::printf("FAIL city plan: %s  (%.2f, %.2f)\n",what,a,b);
}

// A house on the map, turned the way its front looks.
struct Rect { double x,y,c,s,u,v; };
static Rect Of(const Lot& l,double less=0.) { const Waypoint m=Heart(l); return {m.x,m.y,std::cos(l.yaw),std::sin(l.yaw),l.depth*.5-less,l.front*.5-less}; }
// The gate of a court is an arch between two posts, with nothing behind it.
static Rect Arch(const Lot& l) { return {l.x-std::cos(l.yaw)*.3,l.y-std::sin(l.yaw)*.3,std::cos(l.yaw),std::sin(l.yaw),.35,l.front*.5}; }
static bool Inside_(const Rect& r,double x,double y) { const double dx=x-r.x,dy=y-r.y; return std::abs(dx*r.c+dy*r.s)<r.u && std::abs(dy*r.c-dx*r.s)<r.v; }
// In a bend the backs of a row may go into each other, their fronts may not.
static Rect Face(const Lot& l) { Rect r=Of(l,.35); if(l.kind==Build::Row || l.kind==Build::Gate) { r.x+=r.c*(r.u-1.2); r.y+=r.s*(r.u-1.2); r.u=1.2; } return r; }
static bool Over(const Rect& a,const Rect& b) {
    const double dx=b.x-a.x,dy=b.y-a.y,p=std::abs(a.c*b.c+a.s*b.s),q=std::abs(a.c*b.s-a.s*b.c);
    return std::abs(dx*a.c+dy*a.s)<a.u+b.u*p+b.v*q && std::abs(dy*a.c-dx*a.s)<a.v+b.u*q+b.v*p &&
           std::abs(dx*b.c+dy*b.s)<b.u+a.u*p+a.v*q && std::abs(dy*b.c-dx*b.s)<b.v+a.u*q+a.v*p;
}

static void land() {
    // The land outside does not notice: where there is no town the ground comes back untouched, and it goes over into the town without a wall.
    const Plan& p=wijk::Of(town);
    double most=0.,high=-1e9,low=1e9,steep=0.,sx=0.,sy=0.,wall=0.,wx=0.,wy=0.,ox=0.,oy=0.; long open=0;
    for(double x=p.x0-60.;x<=p.x1+60.;x+=5.) for(double y=p.y0-60.;y<=p.y1+60.;y+=5.) {
        const double land=WildLand(x,y);
        bool far=!Planned(x,y); for(int k=0;k<8 && far;k++) far=!Planned(x+26.*std::cos(k*.785),y+26.*std::sin(k*.785));
        if(!Planned(x,y)) { if(!far) continue; ++open; if(const double d=std::abs(CityGround(x,y,land)-land);d>most) { most=d; ox=x; oy=y; } continue; }
        const double h=Level(x,y); high=std::max(high,h); low=std::min(low,h);
        const double g=std::hypot(Level(x+1.5,y)-Level(x-1.5,y),Level(x,y+1.5)-Level(x,y-1.5))/3.,own=std::hypot(WildLand(x+1.5,y)-WildLand(x-1.5,y),WildLand(x,y+1.5)-WildLand(x,y-1.5))/3.;
        if(Canalside(p,x,y,12.)<8.) continue;                 // a quay is a wall
        if(g>steep) { steep=g; sx=x; sy=y; }
        if(g-own>wall) { wall=g-own; wx=x; wy=y; }
    }
    need(open>1000,"there is open country round a town",double(open));
    if(most>=.1) std::printf("  the open country is %.2f m higher or lower at %.0f, %.0f\n",most,ox,oy);
    need(most<.1,"the open country stays as it was",most);
    std::printf("PASS  city plan, %s: from %.1f to %.1f m high, steepest bank %.0f%% at %.0f, %.0f (%.0f%% steeper than the land itself at %.0f, %.0f)\n",Town(),low,high,steep*100.,sx,sy,wall*100.,wx,wy);
}

static void streets() {
    const Plan& p=wijk::Of(town);
    double steep=0.,main=0.,cross=0.,uneven=0.,kink=0.,ax=0.,ay=0.,kx=0.,ky=0.;
    const char *where="",*broad="";
    for(const wijk::Street& s:p.streets) {
        for(double r=2.;r<s.Length()-2.;r+=2.) {
            const Waypoint a=s.At(r-2.),b=s.At(r+2.),q=s.At(r);
            const double grade=std::abs(b.z-a.z)/std::hypot(b.x-a.x,b.y-a.y),yaw=s.Yaw(r);
            if(s.way!=Way::Walk && grade>steep) { steep=grade; where=s.name; }
            if((s.way==Way::Avenue || s.way==Way::Boulevard) && grade>main) { main=grade; broad=s.name; }
            if(s.way==Way::Walk) continue;
            bool air=false;
            for(const Flyover& f:p.overs) air|=&p.streets[size_t(f.street)]==&s && r>f.from && r<f.to;
            if(!air) for(double e:{-1.,1.}) if(const double c=std::abs(Level(q.x-e*s.half*std::sin(yaw),q.y+e*s.half*std::cos(yaw))-Level(q.x,q.y));c>cross) { cross=c; ax=q.x; ay=q.y; }
            if(const double c=std::abs(std::remainder(s.Yaw(r+2.)-s.Yaw(r-2.),6.283185307));c>kink) { kink=c; kx=q.x; ky=q.y; }
        }
    }
    need(main<.135,"no main street is steeper than thirteen in a hundred",main*100.);
    need(steep<.21,"no street with cars is steeper than twenty in a hundred",steep*100.);
    std::printf("  across a street at most %.2f m at %.0f, %.0f; sharpest %.2f at %.0f, %.0f\n",cross,ax,ay,kink,kx,ky);
    for(const Node& n:p.nodes) for(double a=0.;a<6.2;a+=.4) if(const double d=std::abs(Level(n.x+6.*std::cos(a),n.y+6.*std::sin(a))-Level(n.x,n.y));d>.3) { std::printf("  a crossing slants %.2f m at %.0f, %.0f\n",d,n.x,n.y); break; }
    need(cross<.45,"a street is level across",cross);
    need(kink<.5,"no street has a sharp corner",kink);
    double wx=0.,wy=0.;
    for(const Node& n:p.nodes) for(double a=0.;a<6.2;a+=.4) if(const double d=std::abs(Level(n.x+6.*std::cos(a),n.y+6.*std::sin(a))-Level(n.x,n.y));d>uneven) { uneven=d; wx=n.x; wy=n.y; }
    need(uneven<.5,"crossings lie level",wx,wy);
    // From any gate he can get everywhere.
    std::vector<int> group(p.nodes.size());
    for(size_t i=0;i<group.size();i++) group[i]=int(i);
    for(bool more=true;more;) {
        more=false;
        for(const Arm& a:p.arms) for(const Arm& b:p.arms) if(a.street==b.street && a.node>=0 && b.node>=0 && group[size_t(a.node)]!=group[size_t(b.node)]) { group[size_t(a.node)]=group[size_t(b.node)]=std::min(group[size_t(a.node)],group[size_t(b.node)]); more=true; }
    }
    for(size_t i=0;i<group.size();i++) need(group[i]==group[0],"every crossing can be reached",p.nodes[i].x,p.nodes[i].y);
    std::printf("PASS  city plan, %s: %zu streets, %zu crossings, steepest %.1f%% (%s), a main street %.1f%% (%s), %.2f m uneven at most on a crossing\n",Town(),p.streets.size(),p.nodes.size(),steep*100.,where,main*100.,broad,uneven);
}

static void water() {
    const Plan& p=wijk::Of(town);
    if(p.canals.empty()) return;
    if(town==OldTown || town==NewTown) need(p.bridges.size()>=1u,"a canal with bridges",double(p.bridges.size()));
    int wet=0;
    for(const Canal& c:p.canals) for(size_t i=0;i+1<c.line.size();i++) {
        const Waypoint &a=c.line[i],&b=c.line[i+1]; const double l=std::hypot(b.x-a.x,b.y-a.y); if(l<.1) continue;
        // Where it runs out into the sea there is no quay.
        if(!Planned(a.x,a.y) || WildLand(a.x,a.y)<2.) continue;
        need(Terrain(a.x,a.y)<-1.5,"the canal is deep enough for a boat",a.x,a.y); ++wet;
        for(double e:{-1.,1.}) { const double x=a.x-e*(c.half+2.)*(b.y-a.y)/l,y=a.y+e*(c.half+2.)*(b.x-a.x)/l; if(WildLand(x+(x-a.x)*.5,y+(y-a.y)*.5)>1.7 && Canalside(p,x,y,6.)>1.5) need(Surface(x,y)>1.5,"and its quay is dry",x,y); }
    }
    for(const wijk::Bridge& b:p.bridges) {
        const wijk::Street& s=p.streets[size_t(b.street)];
        for(double r=-b.reach-3.;r<=b.reach+3.;r+=.5) for(double e:{-.8,0.,.8}) {
            const Waypoint q=s.At(b.s+r); const double yaw=s.Yaw(b.s+r),x=q.x-e*b.half*std::sin(yaw),y=q.y+e*b.half*std::cos(yaw);
            need(std::abs(Surface(x,y)-Ground-Level(x,y))<.05,"no hole in a bridge",x,y);
        }
        need(Ground+s.At(b.s).z>2.75,"and room under it for a boat",b.x,Ground+s.At(b.s).z);
    }
    std::printf("PASS  city plan, %s: %d points of canal, %zu bridges without a gap\n",Town(),wet,p.bridges.size());
}

static void houses() {
    const Plan& p=wijk::Of(town);
    const auto& lots=Lots(town);
    std::unordered_map<long,std::vector<int>> grid;
    int pairs=0; double deepest=0.,above=0.;
    for(size_t i=0;i<lots.size();i++) {
        const Lot& l=lots[i]; const Rect r=Of(l,.12);
        const long cx=std::lround(r.x/40.),cy=std::lround(r.y/40.);
        for(long a=cx-2;a<=cx+2;a++) for(long b=cy-2;b<=cy+2;b++) if(const auto f=grid.find(a*10000+b);f!=grid.end()) for(int j:f->second) if(Over(Face(l),Face(lots[size_t(j)]))) { ++pairs; if(pairs<6) std::printf("  two houses in each other: %.1f, %.1f and %.1f, %.1f\n",l.x,l.y,lots[size_t(j)].x,lots[size_t(j)].y); }
        grid[cx*10000+cy].push_back(int(i));
        for(double u:{-1.,-.5,0.,.5,1.}) for(double v:{-1.,-.5,0.,.5,1.}) {
            const double x=r.x+u*r.u*r.c-v*r.v*r.s,y=r.y+u*r.u*r.s+v*r.v*r.c;
            need(Clear(p,x,y,4.,l.kind!=Build::Mark)>-.35,"a house stands in the street",x,y);
            need(Canalside(p,x,y,6.)>1.,"a house stands in the water",x,y);
            const double under=l.z-Level(x,y);
            if(l.kind!=Build::Gate && l.kind!=Build::Mark) need(under<=l.low+.15,"a gap under a house",x,y);
            deepest=std::max(deepest,under);
        }
        // The step before the door.
        const double door=l.z-Level(l.x+std::cos(l.yaw)*.6,l.y+std::sin(l.yaw)*.6);
        if(l.kind==Build::Row) { above=std::max(above,std::abs(door)); need(door<.75 && door>-.6,"a door in the air or in the ground",l.x,l.y); }
    }
    need(pairs==0,"two houses in one place",pairs);
    std::printf("PASS  city plan, %s: %zu buildings, none in a street, in the water or in each other; highest foot %.1f m, a door %.2f m off the pavement at most\n",Town(),lots.size(),deepest,above);
}

// The trains go over the streets on their viaduct: a bus passes under it, and no house stands in the way.
static void trains() {
    const Plan& p=wijk::Of(town); double least=1e9,lx=0.,ly=0.,house=1e9; int over=0;
    for(double s=0.;s<RailLength();s+=2.) {
        const RailPoint q=RailAt(s); if(!Planned(q.x,q.y) || TownAt(q.x,q.y)!=town) continue;
        const wijk::Near n=Nearest(p,q.x,q.y,20.,false,true);
        if(n.street>=0 && n.away<p.streets[size_t(n.street)].half+3.) {
            const double free=q.z-1.5-Ground-p.streets[size_t(n.street)].At(n.s).z; ++over;
            if(free<least) { least=free; lx=q.x; ly=q.y; }
        }
    }
    for(const Lot& l:Lots(town)) { const Rect r=Of(l); double s,side,z; for(double u:{-1.,0.,1.}) for(double v:{-1.,0.,1.}) if(RailNear(r.x+u*r.u*r.c-v*r.v*r.s,r.y+u*r.u*r.s+v*r.v*r.c,30.,s,side,z)) house=std::min(house,std::abs(side)); }
    if(over) need(least>4.6,"a bus passes under the railway",lx,ly);
    need(house>9.5,"no house stands in the way of the trains",house);
    std::printf("PASS  city plan, %s: the railway passes over streets with at least %.1f m free (%.0f, %.0f), the nearest house at %.1f m\n",Town(),over?least:0.,lx,ly,house);
}

// Where two streets with cars cross, there is a crossing in the plan too: the traffic, the lamps and the map go by those.
static void crossings() {
    const Plan& p=wijk::Of(town); int loose=0; double close=1e9;
    for(size_t a=0;a<p.streets.size();a++) for(size_t b=a+1;b<p.streets.size();b++) {
        const Street &S=p.streets[a],&T=p.streets[b];
        if(S.steps || T.steps || S.way==Way::Walk || T.way==Way::Walk || S.x0>T.x1 || T.x0>S.x1 || S.y0>T.y1 || T.y0>S.y1) continue;
        for(size_t i=0;i+1<S.line.size();i++) for(size_t k=0;k+1<T.line.size();k++) {
            const Waypoint &u=S.line[i],&v=S.line[i+1],&w=T.line[k],&x=T.line[k+1];
            const double ax=v.x-u.x,ay=v.y-u.y,bx=x.x-w.x,by=x.y-w.y,det=ax*by-ay*bx; if(std::abs(det)<1e-9) continue;
            const double f=((w.x-u.x)*by-(w.y-u.y)*bx)/det,g=((w.x-u.x)*ay-(w.y-u.y)*ax)/det; if(f<0. || f>1. || g<0. || g>1.) continue;
            const double x0=u.x+ax*f,y0=u.y+ay*f; double near=1e9; bool over=false;
            for(const wijk::Node& q:p.nodes) near=std::min(near,std::hypot(q.x-x0,q.y-y0));
            for(const wijk::Flyover& o:p.overs) over|=std::hypot(o.x-x0,o.y-y0)<12.;
            if(near>8. && !over) { ++loose; std::printf("  %s crosses %s at %.0f %.0f, %.0f m from the nearest crossing\n",S.name,T.name,x0,y0,near); }
        }
    }
    for(size_t a=0;a<p.nodes.size();a++) for(size_t b=a+1;b<p.nodes.size();b++) close=std::min(close,std::hypot(p.nodes[a].x-p.nodes[b].x,p.nodes[a].y-p.nodes[b].y));
    double narrow=9.,nx=0.,ny=0.;      // the angle between two streets where they leave the same crossing
    for(size_t a=0;a<p.arms.size();a++) for(size_t b=a+1;b<p.arms.size();b++) {
        const wijk::Arm &u=p.arms[a],&v=p.arms[b]; if(u.node!=v.node || p.streets[size_t(u.street)].steps || p.streets[size_t(v.street)].steps || p.streets[size_t(u.street)].way==Way::Walk || p.streets[size_t(v.street)].way==Way::Walk) continue;
        const wijk::Node& n=p.nodes[size_t(u.node)]; const Waypoint q=p.streets[size_t(u.street)].At(u.s+u.dir*18.),r=p.streets[size_t(v.street)].At(v.s+v.dir*18.);
        const double an=std::abs(std::remainder(std::atan2(q.y-n.y,q.x-n.x)-std::atan2(r.y-n.y,r.x-n.x),6.283185307)); if(an<narrow) { narrow=an; nx=n.x; ny=n.y; }
    }
    if(narrow<.68) std::printf("  two streets leave the crossing at %.0f %.0f at %.0f degrees\n",nx,ny,narrow*57.3);
    need(narrow>=.68,"two streets lie on top of each other where they begin",nx,ny);
    need(loose==0,"two streets cross without a crossing",loose); need(close>35.,"two crossings too close for the traffic",close);
    std::printf("PASS  city plan, %s: no two streets cross without a crossing, no two crossings lie closer than %.0f m, no two streets leave one at less than %.0f degrees\n",Town(),close,narrow*57.3);
}

static void floors() {
    long faces=0,off=0,under=0; double worst=0.,wx=0.,wy=0.;
    for(const Sheet& s:Floor(town)) {
        for(size_t f=0;f+2<s.faces.size();f+=3) {
            const Corner &a=s.corners[size_t(s.faces[f])],&b=s.corners[size_t(s.faces[f+1])],&c=s.corners[size_t(s.faces[f+2])];
            ++faces;
            if(s.skin==Skin::Stone || s.skin==Skin::Grass || (a.nz+b.nz+c.nz)<2.7 || f%21) continue;
            const double x=(a.x+b.x+c.x)/3.,y=(a.y+b.y+c.y)/3.,z=(a.z+b.z+c.z)/3.;
            if(double lift=0.;wijk::Over(x,y,lift) && z>Ground+Level(x,y)+1.) { need(std::abs(z-Ground-lift)<.2,"the deck over the boulevard is level",x,y); continue; }
            // The end of a walk slips under the street that it comes out on.
            if(s.skin==Skin::Path && std::abs(Crust(x,y)-PathTop)>.03) continue;
            if(z<Ground+Level(x,y)-.02) { ++under; if(under<9) std::printf("  %.2f under the ground at %.1f, %.1f (skin %d)\n",Ground+Level(x,y)-z,x,y,int(s.skin)); }
            const double d=std::abs(z-Ground-Level(x,y)-Crust(x,y));
            off+=d>.06; if(std::getenv("WAAR") && d>.06) std::printf("  off %.2f skin %d at %.0f, %.0f\n",d,int(s.skin),x,y);
            if(d>worst) { worst=d; wx=x; wy=y; }
        }
    }
    need(under*400<faces/7,"the floor lies under the ground",double(under));
    need(off*100<faces/7,"what he stands on is what he sees",double(off),double(faces/7));
    std::printf("PASS  city plan, %s: %ld pieces of floor, %ld of %ld off by more than 6 cm (%.2f m at %.1f, %.1f)\n",Town(),faces,off,faces/7,worst,wx,wy);
}

// A street over another one: room for a double-decker under it, and no step where it leaves the ground.
static void flyovers() {
    const Plan& p=wijk::Of(town);
    for(const Flyover& f:p.overs) {
        const wijk::Street &s=p.streets[size_t(f.street)],&u=p.streets[size_t(f.under)];
        double least=1e9;
        for(const Waypoint& q:u.line) if(double lift=0.;wijk::Over(q.x,q.y,lift)) for(double e:{-1.,0.,1.}) { const double yaw=u.Yaw(u.run[size_t(&q-u.line.data())]); least=std::min(least,lift-Level(q.x-e*u.half*std::sin(yaw),q.y+e*u.half*std::cos(yaw))); }
        need(least>6.3 && least<9.,"room under the flyover",least);
        for(double at:{f.from,f.to}) for(double e:{-1.,-.5,0.,.5,1.}) for(double in:{-3.,0.}) {
            const double r=at+(at<f.s?in:-in),yaw=s.Yaw(r); const Waypoint q=s.At(r); const double wide=s.half+s.walk;
            need(std::abs(Level(q.x-e*wide*std::sin(yaw),q.y+e*wide*std::cos(yaw))-f.z)<.25,"a step where the flyover begins",q.x,q.y);
        }
        for(double r=f.from+20.;r<f.to-20.;r+=2.) { const Waypoint q=s.At(r); need(Level(q.x,q.y)<f.z-.25,"land through the deck of the flyover",q.x,q.y); }
        for(const Lot& l:Lots(town)) { const Waypoint m=Heart(l); double lift=0.; need(!wijk::Over(m.x,m.y,lift),"a house under the flyover",m.x,m.y); }
        std::printf("PASS  city plan, %s: %s goes over %s, %.1f m of room under it\n",Town(),s.name,u.name,least);
    }
}

// The two jumps of the map, at full throttle and with the houses as walls: he comes down in the landing street and has turned over once.
static void jumps()
{
    for(int trip:{4,8}) for(int fps:{30,60,75}) {
        Game g; const Pose from=Trip(trip).start;
        for(int t=0;t<Towns();t++) for(const Lot& l:Lots(t)) if(std::hypot(l.x-from.x,l.y-from.y)<330.) {
            const Waypoint m=Heart(l); Block b{};
            b.x=m.x; b.y=m.y; b.halfX=l.front*.5; b.halfY=l.depth*.5; b.turn=l.yaw+1.5707963; b.top=Ground+l.z+4.+3.3*l.storeys; b.low=-1.e9;
            g.walls.push_back(b);
        }
        g.Travel(trip); Control use; use.use=true; g.Step(use,1./fps);
        double before=0.; bool knock=false;
        for(int f=0;f<fps*9 && !(g.show>0. && g.result==Jump);f++) {
            Control c; c.go=1.; c.boost=true; c.jump=g.airTime>.24 && g.flips==0 && !g.flip;
            g.Step(c,1./fps); knock|=std::abs(g.Player().speed)<before-4.; before=std::abs(g.Player().speed);
        }
        need(!knock,"he flies into something at the jump",g.Player().x,g.Player().y);
        need(g.result==Jump && g.score>60. && g.flips>0 && g.active==Trip(trip).ride,"the jump of the map does not come down in its street",double(trip),g.score);
        if(fps==60) std::printf("PASS  city plan: the jump of trip %d goes %.0f m, with all the houses there\n",trip,g.score);
    }
}

// What hangs on the side walls: nothing in the air, nothing in a neighbour, and no long blind wall where he walks past.
static void sides() {
    const auto start=std::chrono::steady_clock::now(); const auto& all=Walls(town); const auto& lots=Lots(town);
    const double took=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    int count[5]={0,0,0,0,0},in=0,air=0; std::vector<char> has(lots.size(),0);
    for(const Dressing& d:all) {
        ++count[int(d.what)]; const Lot& l=lots[size_t(d.lot)]; has[size_t(d.lot)]=1;
        const double c=std::cos(l.yaw),s=std::sin(l.yaw),dx=d.x-l.x,dy=d.y-l.y,u=-dx*s+dy*c,v=-(dx*c+dy*s);
        if(std::abs(std::abs(u)-l.front*.5)>.02 || v<.2 || v>l.depth-.2) { ++air; if(air<5) std::printf("  hangs beside its wall at %.1f, %.1f\n",d.x,d.y); }
        // Half a metre before the wall nobody else may stand.
        const double ox=std::cos(d.yaw)*.7,oy=std::sin(d.yaw)*.7;
        for(const Lot& o:lots) if(&o!=&l && std::hypot(o.x-d.x,o.y-d.y)<40. && Inside_(o.kind==Build::Gate?Arch(o):Of(o),d.x+ox,d.y+oy)) {
            const double top=o.kind==Build::Gate?o.z+4.2:o.kind==Build::Row && !o.name[0]?o.z+4.7+o.storeys*3.3:1e3; if(top>d.z+.4) { ++in; if(in<5) std::printf("  hangs in the house beside it at %.1f, %.1f, %.1f\n",d.x,d.y,d.z); break; }
        }
    }
    int dressed=0; for(char h:has) dressed+=h;
    need(!in,"something hangs in a neighbour",in); need(!air,"something hangs in the air",air); need(all.size()>300,"the side walls are blind",double(all.size()));
    std::printf("PASS  city plan, %s: %d houses with a side wall to look at: %d windows and balconies, %d things at the foot, %d ivy, %d old advertisements, %d paintings (%.2f s)\n",Town(),dressed,count[0],count[1],count[2],count[3],count[4],took);
}

// The alleys of the old town: houses close on both sides, and the car that goes in comes out at the other end.
static void alleys() {
    const Plan& p=wijk::Of(town);
    int many=0,all=0,housed=0; double metres=0.;
    for(size_t k=0;k<p.streets.size();k++) {
        const wijk::Street& s=p.streets[k]; if(!s.lane) continue;
        ++many; metres+=s.Length(); int ends=0,here=0,there=0;
        for(const Arm& a:p.arms) ends+=a.street==int(k) && a.node>=0;
        need(ends>=2,"an alley that leads nowhere",s.line.front().x,s.line.front().y);
        for(double r=8.;r<s.Length()-8.;r+=2.) for(double e:{-1.,1.}) {
            const Waypoint q=s.At(r); const double yaw=s.Yaw(r),off=e*(s.half+s.walk+1.4);
            ++here; there+=Housed(q.x-off*std::sin(yaw),q.y+off*std::cos(yaw));
        }
        all+=here; housed+=there;
        std::printf("  %s: %.0f m, %d of %d housed\n",s.name,s.Length(),there,here);
    }
    if(!many) return;
    need(housed>all*.5,"an alley has houses on both sides",double(housed)/all);
    std::printf("PASS  city plan, %s: %d alleys of %.0f m together, %.0f%% of their sides built up\n",Town(),many,metres,100.*housed/all);
}

// The courts behind the houses: level, nobody's house in them, and two ways out that nothing stands in.
// Exactly: does a house stand on this spot? (Housed() goes by a net of three metres.)
static bool within(double x,double y) {
    for(const wijk::Lot& l:wijk::Lots(town)) { const double dx=x-l.x,dy=y-l.y,c=std::cos(l.yaw),s=std::sin(l.yaw),u=dx*c+dy*s,v=dy*c-dx*s; if(std::abs(dx)+std::abs(dy)<90. && u<0. && u>-l.depth && std::abs(v)<l.front*.5) return true; }
    return false;
}

static void courts() {
    const Plan& p=wijk::Of(town);
    int many=0; double least=1.e9,uneven=0.;
    for(const Patch& f:p.patches) if(f.kind==Field::Garden) {
        ++many; int ways=0; double first=0.;
        for(const Waypoint& e:f.edge) {
            least=std::min(least,std::hypot(e.x-f.x,e.y-f.y));
            for(double in:{.98,.6}) { const double x=f.x+(e.x-f.x)*in,y=f.y+(e.y-f.y)*in; uneven=std::max(uneven,std::abs(Level(x,y)-f.z)); need(!within(x,y),"a house in a court",x,y); need(std::abs(Surface(x,y)-Ground-Level(x,y))<.06,"the ground of a court is the ground of the town",x,y); }
        }
        for(const wijk::Street& s:p.streets) if(s.steps) for(int end:{0,1}) {
            const Waypoint& in=end?s.line.back():s.line.front(); const Waypoint& out=end?s.line.front():s.line.back();
            if(!wijk::Inside(f.edge,in.x,in.y)) continue;
            const double way=std::atan2(out.y-f.y,out.x-f.x); if(ways++) need(std::abs(std::remainder(way-first,6.283185307))>1.3,"the two ways out of a court lie apart",f.x,f.y); else first=way;
            for(double r=0.;r<s.Length();r+=1.) { const Waypoint q=s.At(r); const double yaw=s.Yaw(r); for(double e:{-1.,0.,1.}) need(!within(q.x-e*(s.half-.3)*std::sin(yaw),q.y+e*(s.half-.3)*std::cos(yaw)),"a house in the way to a court",q.x,q.y); }
            need(Nearest(p,out.x,out.y,6.,false).street>=0,"the way out of a court ends in a street",out.x,out.y);
        }
        need(ways==2,"a court has two ways out",f.x,f.y);
    }
    if(!many) return;
    need(uneven<.12,"a court is level",uneven);
    std::printf("PASS  city plan, %s: %d courts with two ways out, at least %.1f m to the edge, %.2f m off level at most\n",Town(),many,least,uneven);
}

int main() {
    const auto start=std::chrono::steady_clock::now();
    for(int t=0;t<Towns();t++) { (void)wijk::Of(t); Lots(t); Openings(t); }
    std::printf("PASS  city plan: made in %.2f s\n",std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count());
    for(int t=0;t<Towns();t++) { town=t; land(); streets(); crossings(); water(); houses(); trains(); sides(); floors(); flyovers(); alleys(); courts(); }
    jumps();
    if(bad) std::printf("%d things wrong\n",bad);
    return bad>0;
}
