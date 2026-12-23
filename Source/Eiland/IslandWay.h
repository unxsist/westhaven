#pragma once
// The ribbon of arrows that leads him there, and where the big arrow over his head points.
// IslandAtlas decides which way to go. This only lays that way down where he can really follow it: on the
// floor he stands on, round the corners instead of across them, as wide as there is room for, past a tree
// or a lamp, and not one step into a wall, off a quay or over a roof. Where it cannot be followed, it stops.
// The arrows lie still on the ground: every row belongs to a place along the way, not to a distance from him.
// Plain arithmetic in metres and radians without the engine, so that it can be tried on a Linux PC.
#include "IslandAtlas.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace island
{
class WayRibbon
{
public:
    static constexpr int Rows=112;                 // the mesh always has this many, used or not
    enum class Medium : uint8_t { Land, Sea, Sky };
    // One line across the ribbon, from left to right. `along` goes into the material, `alpha` fades it.
    struct Row { double x=0.,y=0.,z=0.,left=0.,right=0.,sideX=0.,sideY=0.,half=0.,along=0.,alpha=0.; };
    std::vector<Row> rows;                         // what there is to see now
    double turn=0.;                                // the way the big arrow points
    double left=0.;                                // metres still to go
    bool lost=false;                               // too far from the way to say anything about it

    void Forget() { *this=WayRibbon(); }

    // `shown` is how far ahead it reaches, `clear` how much stays free around him. `dt` is 0 after a jump.
    void Step(const Game& g,const Guide& scout,double shown,double clear,double dt)
    {
        const Pose& me=g.Player();
        rows.clear();
        Hear(g,scout,me,dt);
        if(!now.Valid()) { lost=true; return; }
        // What broke or stood up again changes where there is room. Not more often than twice a second.
        since+=dt;
        if(broken<0) { broken=g.crash.broken; walls=g.walls.size(); made=g.toybox.changed; }
        if((g.crash.broken!=broken || g.walls.size()!=walls || g.toybox.changed!=made) && since>.5) {
            broken=g.crash.broken; walls=g.walls.size(); made=g.toybox.changed; since=0.;
            for(Cell& c:now.cells) { const double was=c.show; c=Cell(); c.show=was; }
        }
        Follow(g,scout,me,dt);
        left=std::max(0.,now.Long()-place);
        tries=dt==0.?6:1;
        const Measure& m=now.m;
        const Spot2 here=now.At(place);
        double offX=me.x-here.x, offY=me.y-here.y;
        const double off=std::hypot(offX,offY);
        lost=off>m.stray;
        if(lost) { joined=false; settle=0.; return; }
        if(now.medium==Medium::Sky) Fly(g,scout,me,offX,offY,off,shown,clear,dt);
        else Lay(g,me,offX,offY,off,shown,clear,dt);
        Point(scout,me,off,dt);
    }

private:
    // How a way is measured out for whoever follows it.
    struct Measure {
        double step,sub;           // between two rows, and between two looks at the floor
        double half,least;         // half the width, and the narrowest that still reads as an arrow
        double lift;               // over the floor: above the road, its lines and the seams of the ground
        double body,tall;          // what has to fit through
        double bend,round;         // how far a corner may be cut, and how softly it turns
        double swerve,hold;        // how far aside for something in the way, and for how long
        double stray,fade;         // he has lost it, and the length over which an end fades
    };
    struct Spot2 { double x=0.,y=0.; };
    // What is known about one row of a way: everything here stays true while he drives on.
    struct Cell {
        double shift=0.;           // aside, past something that stands on the line
        double z=0.,hump=0.;       // the floor, and how far it rises above the straight line from the row before
        double rim=0.;             // how far the ground as it is drawn, or the water, lies above that floor
        double left=0.,right=0.,half=0.;
        double show=0.;            // how much of it is seen: never from all to nothing at once
        uint8_t state=0;           // 0 not looked at yet, 1 open, 2 shut
        bool wide=false;           // the sides are known
    };
    struct Track {
        Medium medium=Medium::Land;
        bool foot=true,floats=false,roads=false;
        Measure m{};
        std::vector<Waypoint> line;       // evenly spaced, the corners rounded
        std::vector<Waypoint> sharp;      // the same before that: through a narrow door the corners stay
        std::vector<Waypoint> heard;      // as it was told
        std::vector<double> mark;         // how far along every point that was told lies
        std::vector<Cell> cells;
        std::vector<uint8_t> leap;        // a lift goes up or down from this row: the next one is on another floor
        double gap=1.,phase=0.;
        bool Valid() const { return line.size()>1; }
        double Long() const { return (double(line.size())-1.)*gap; }
        int Last() const { return int(line.size())-1; }
        // The last row he can walk to from row `k` without a lift.
        int Brim(int k) const { while(k<Last() && !leap[size_t(k)]) k++; return k; }
        // Which way the line runs at a row.
        Spot2 Way(int k) const {
            const Waypoint &a=line[size_t(std::max(0,k-1))],&b=line[size_t(std::min(Last(),k+1))];
            const double dx=b.x-a.x,dy=b.y-a.y,d=std::max(1e-9,std::hypot(dx,dy));
            return {dx/d,dy/d};
        }
        Spot2 On(int k,double shift) const {
            const Spot2 w=Way(k);
            return {line[size_t(k)].x-w.y*shift,line[size_t(k)].y+w.x*shift};
        }
        Spot2 On(int k) const { return On(k,cells[size_t(k)].shift); }
        Spot2 At(double s) const {
            const double v=std::clamp(s/gap,0.,double(Last()));
            const int k=std::min(int(v),Last()-1);
            const double t=v-k;
            const Spot2 a=On(k),b=On(k+1);
            return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t};
        }
    };
    static constexpr double Never=-1.e9;

    Track now,next;
    bool waiting=false;                    // the next way stands ready while the last one fades
    double place=0.;                       // how far along the way he is
    double veil=0.,lead=0.,settle=0.,since=0.;
    bool joined=false;                     // the ribbon starts at his feet instead of on the way itself
    double reach=1.;                       // how gently it joins the way
    double spin=0.; bool aimed=false;
    int broken=-1,tries=1,made=0; size_t walls=0;   // `made`: what he built, as it was when the rows were looked at
    double retry=0.,bow=1.,strip=0.;                // seconds until it looks for a way onto the way again, and how long that stretch is
    std::vector<double> humps;
    std::vector<Cell> start;               // the rows between him and the way, looked at every frame

    static double Soft(double a,double b,double v) { const double t=std::clamp((v-a)/std::max(1e-9,b-a),0.,1.); return t*t*(3.-2.*t); }

    // ------------------------------------------------------------ the world under it
    // The ground as it is drawn: squares of 4 and, far out, 12 metres, cut from corner to corner
    // (FIslandBuilder::GroundMesh). On a slope those lie above the height the simulation knows.
    static double Drawn(double x,double y)
    {
        struct Known { int i=1<<30,j=0; double h=0.; };
        static std::vector<Known> seen(2048);
        const auto at=[](int i) { const double a=std::abs(i); return (i<0?-1.:1.)*(std::min(a,224.)*4.+std::max(0.,a-224.)*12.); };
        const auto index=[](double v) { const double a=std::abs(v),k=a<896.?a/4.:224.+(a-896.)/12.; return int(std::floor(v<0.?-k:k)); };
        const auto height=[&](int i,int j) {
            Known& k=seen[size_t(unsigned(i*73+j*1021)&2047u)];
            if(k.i!=i || k.j!=j) {
                k.i=i; k.j=j; k.h=Terrain(at(i),at(j));
                if(k.h>Ground+.12 && at(i)<at::racebaan.X(-2780.) && at(i)>at::racebaan.X(-3540.)) k.h-=.5*(1.-Soft(18.,27.,TrackDistance(at(i),at(j))));
            }
            return k.h;
        };
        const int i=index(x),j=index(y);
        const double u=(x-at(i))/(at(i+1)-at(i)),v=(y-at(j))/(at(j+1)-at(j));
        const double a=height(i,j),d=height(i+1,j+1);
        if(u>v) { const double b=height(i+1,j); return a+(b-a)*u+(d-b)*v; }
        const double c=height(i,j+1);
        return a+(c-a)*v+(d-c)*u;
    }
    static double Seen(double x,double y,double floor)
    {
        const double h=Drawn(x,y);
        return h>floor && h<floor+1.2?h:floor;
    }
    // On the slope of a stair. The blocks that fill it stick out a little above that slope (Game::Hits).
    static bool OnStair(const Game& g,double x,double y,double z)
    {
        for(const Stair& s:g.stairs) {
            const double runX=s.x1-s.x0,runY=s.y1-s.y0,flat=std::hypot(runX,runY);
            if(flat<.1 || std::abs(x-s.x0)>flat+s.half || std::abs(y-s.y0)>flat+s.half) continue;
            const double t=((x-s.x0)*runX+(y-s.y0)*runY)/(flat*flat),aside=std::abs((x-s.x0)*runY-(y-s.y0)*runX)/flat;
            if(t>-.1 && t<1.1 && aside<=s.half+.01 && std::abs(s.z0+(s.z1-s.z0)*std::clamp(t,0.,1.)-z)<.35) return true;
        }
        return false;
    }
    // Walls, and everything that belongs to the railway except the trains: those drive on.
    static bool Solid(const Game& g,double x,double y,double z,double radius,double tall)
    {
        if(RailSolid(x,y,z,radius) || g.toybox.Solid(x,y,z,radius,tall)) return true;
        bool found=false;
        int stair=radius<.5?-1:0;                   // on foot, and not looked up yet
        g.crash.Walls(g.walls).Near(x,y,radius,[&](int i) {
            const Block& b=g.walls[size_t(i)];
            if(found || !b.At(z,tall) || !b.Touches(x,y,radius)) return;
            if(b.top<=z+.55 && (b.deck || (radius<.5 && b.halfX>2.2 && b.halfY>2.2))) return;
            if(b.top<=z+.3 && stair) { if(stair<0) stair=OnStair(g,x,y,z); if(stair) return; }
            found=true;
        });
        return found;
    }
    // The level of the water over this spot, or Never.
    static double Water(const Game& g,double x,double y,double floor)
    {
        for(const Basin& b:g.basins)
            if(std::abs(x-b.x)<b.halfX && std::abs(y-b.y)<b.halfY && floor<b.level-.05 && floor>b.level-b.depth-.3) return b.level;
        return floor<0.?0.:Never;
    }
    // Out of the water he pulls himself up: from the sea onto a quay, from a pool over the edge. How far, or 0.
    static double Hanging(const Game& g,double x,double y,double z)
    {
        if(z<-.6) return 4.8;
        for(const Basin& b:g.basins)
            if(std::abs(x-b.x)<b.halfX+1. && std::abs(y-b.y)<b.halfY+1. && std::abs(z+.9-b.level)<.05) return 2.2;
        return 0.;
    }
    // From a floor at height `z` on to (x,y), `d` metres further. False when he cannot go there, and then
    // `z` is not touched. The same rules as Game::Move: a step of .55 up, whatever slope, no wall.
    static bool Onto(const Game& g,const Track& t,double x,double y,double d,double& z)
    {
        const double land=Surface(x,y),hang=t.foot?Hanging(g,x,y,z):0.,up=std::max(hang,.55+1.1*d);
        const double f=g.Floor(x,y,std::max(land<=z+up?std::max(z,land):z,z+hang));
        if(f>z+up) return false;
        double stand=f;
        if(const double water=Water(g,x,y,f);water>Never) {
            if(!t.foot && !t.floats && f<.2) return false;               // wheels stop where it gets wet
            stand=std::max(f,water-.9);                                  // and he swims
        } else if(!t.foot && !t.floats && f<.2) return false;
        if(stand<z-(t.foot?1.3:.75)-1.1*d) return false;                 // a quay, a roof, the edge of a deck
        if(Solid(g,x,y,stand,t.m.body,t.m.tall)) return false;
        if(!t.foot && f>z+.06) {
            // Up here by the top of a wall or a low roof: that is something to bump into, not a step.
            bool top=false;
            g.crash.Walls(g.walls).Near(x,y,0.,[&](int i) {
                const Block& b=g.walls[size_t(i)];
                top|=!b.deck && std::abs(b.top-f)<1e-6 && b.Touches(x,y);
            });
            if(top) return false;
        }
        z=stand;
        return true;
    }
    static bool Navigable(const Game& g,const Track& t,double x,double y)
    {
        if(Terrain(x,y)>-.6) return false;
        for(const Ramp& r:Ramps) if(r.base<1.) {
            const double along=((r.north?y:x)-r.start)*r.dir,aside=std::abs((r.north?x:y)-r.y);
            if(along>-t.m.body && along<r.run+t.m.body && aside<r.half+t.m.body) return false;
        }
        return !Solid(g,x,y,.13,t.m.body,t.m.tall);
    }
    // All the way from one row to the next. `hump` is how far the ground between them rises above the line.
    static bool March(const Game& g,const Track& t,Spot2 a,Spot2 b,double& z,double& hump)
    {
        const double d=std::hypot(b.x-a.x,b.y-a.y);
        const int n=std::max(1,int(std::ceil(d/t.m.sub)));
        double h=z;
        double between[16]{};
        for(int i=1;i<=n;i++) {
            const double k=double(i)/n,x=a.x+(b.x-a.x)*k,y=a.y+(b.y-a.y)*k;
            if(t.medium==Medium::Sea) { if(!Navigable(g,t,x,y)) return false; h=0.; }
            else if(!Onto(g,t,x,y,d/n,h)) return false;
            if(i<16) between[i]=h;
        }
        hump=0.;
        // Out of the water he climbs. There the ribbon lies on the surface already.
        if(!t.foot || (Hanging(g,a.x,a.y,z)<=0. && Hanging(g,b.x,b.y,h)<=0.))
            for(int i=1;i<n && i<16;i++) hump=std::max(hump,between[i]-(z+(h-z)*i/n));
        z=h;
        return true;
    }
    // Standing on one spot, when nothing is known about the row before it.
    static bool Stand(const Game& g,const Track& t,Spot2 at,double from,double& z)
    {
        if(t.medium==Medium::Sea) { z=0.; return Navigable(g,t,at.x,at.y); }
        z=from;
        const double f=g.Floor(at.x,at.y,from);
        double stand=f;
        if(const double water=Water(g,at.x,at.y,f);water>Never) stand=std::max(f,water-.9);
        if(!t.foot && !t.floats && f<.2) return false;
        z=stand;
        return !Solid(g,at.x,at.y,stand,t.m.body,t.m.tall);
    }

    // ------------------------------------------------------------ the way as it was told
    static Measure Size(const Game& g,Medium medium,bool foot)
    {
        if(medium==Medium::Sky) return {11.,11.,7.,7.,0.,8.,3.,0.,0.,0.,0.,330.,40.};
        if(medium==Medium::Sea) {
            const double body=std::max(1.8,g.Radius(g.active)+.4);
            return {2.8,2.8,2.6,1.9,.4,body,1.6,4.,6.,12.,70.,150.,11.};
        }
        if(foot) return {1.,.34,.85,.4,.2,g.Radius(Foot)+.01,1.6,.35,.7,4.8,12.,70.,2.6};
        return {2.2,1.1,2.3,1.,.3,g.Radius(g.active)+.12,1.6,2.6,4.4,8.8,46.,85.,7.};
    }
    static double Added(const std::vector<Waypoint>& p,size_t from,size_t to)
    {
        double d=0.;
        for(size_t i=from;i<to;i++) d+=std::hypot(p[i+1].x-p[i].x,p[i+1].y-p[i].y);
        return d;
    }
    static Track Draw(const Game& g,const Route& route,Medium medium,bool foot,const Pose& me)
    {
        Track t;
        t.medium=medium; t.foot=foot; t.floats=g.Floater(); t.roads=route.roads;
        t.m=Size(g,medium,foot);
        t.heard=route.line;
        std::vector<Waypoint> p=route.line;
        std::vector<size_t> from(p.size());
        for(size_t i=0;i<from.size();i++) from[i]=i;
        // Falling or flying he does not follow a road: straight there.
        if(medium==Medium::Sky && p.size()>1 && (route.roads || route.kind==Kind::Walk || route.kind==Kind::Car))
            { p={{me.x,me.y,me.z},{route.goalX,route.goalY,route.goalZ}}; from={0,route.line.size()-1}; }
        // The way begins at the nearest bit of road, which may lie a few metres behind him, and it ends
        // past the goal in the same way. A hook like that at either end is not a turn.
        if(medium!=Medium::Sky) for(int end=0;end<2;end++) for(int guard=0;guard<6 && p.size()>2;guard++) {
            size_t hook=0;
            double d=0.;
            for(size_t k=1;k+1<p.size() && !hook;k++) {
                const size_t i=end?p.size()-1-k:k;
                d+=end?std::hypot(p[i+1].x-p[i].x,p[i+1].y-p[i].y):std::hypot(p[i].x-p[i-1].x,p[i].y-p[i-1].y);
                if(d>18.) break;
                const double ax=p[i].x-p[i-1].x,ay=p[i].y-p[i-1].y,bx=p[i+1].x-p[i].x,by=p[i+1].y-p[i].y;
                if(ax*bx+ay*by< -.6*std::hypot(ax,ay)*std::hypot(bx,by)) hook=i;
            }
            if(!hook) break;
            p.erase(p.begin()+std::ptrdiff_t(hook)); from.erase(from.begin()+std::ptrdiff_t(hook));
        }
        const double whole=p.size()>1?Added(p,0,p.size()-1):0.;
        if(whole<.5 || !std::isfinite(whole)) return Track();
        // Evenly spaced.
        const int n=std::max(1,int(std::lround(whole/t.m.step)));
        t.gap=whole/n;
        std::vector<double> far_(p.size(),0.);
        for(size_t i=1;i<p.size();i++) far_[i]=far_[i-1]+std::hypot(p[i].x-p[i-1].x,p[i].y-p[i-1].y);
        t.line.reserve(size_t(n)+1);
        size_t leg=0;
        for(int k=0;k<=n;k++) {
            const double s=k*t.gap;
            while(leg+2<p.size() && far_[leg+1]<s) leg++;
            const double span=far_[leg+1]-far_[leg],v=span>1e-9?std::clamp((s-far_[leg])/span,0.,1.):1.;
            const Waypoint &a=p[leg],&b=p[leg+1];
            t.line.push_back({a.x+(b.x-a.x)*v,a.y+(b.y-a.y)*v,a.z+(b.z-a.z)*v});
        }
        t.leap.assign(t.line.size(),0);
        // A row right on every corner, or the line from row to row would cut it: in a door there is no room for that.
        if(medium==Medium::Land) for(size_t i=1;i+1<p.size();i++) {
            const double bend=std::abs(Wrap(std::atan2(p[i+1].y-p[i].y,p[i+1].x-p[i].x)-std::atan2(p[i].y-p[i-1].y,p[i].x-p[i-1].x)));
            const size_t k=size_t(std::lround(far_[i]/t.gap));
            if(bend>.3 && k>0 && k+1<t.line.size()) t.line[k]=p[i];
        }
        if(medium==Medium::Land) for(size_t i=0;i+1<p.size();i++) {
            const size_t k=size_t(std::lround(far_[i]/t.gap));
            if(std::abs(p[i+1].z-p[i].z)<1.4+1.3*(far_[i+1]-far_[i]) || k+1>=t.line.size()) continue;
            t.line[k]=p[i]; t.line[k+1].z=p[i+1].z; t.leap[k]=1;
        }
        // Round the corners, but never cut one by more than a little.
        t.sharp=t.line;
        const int passes=std::min(12,int(std::ceil(2.*t.m.round*t.m.round/(t.gap*t.gap))));
        for(int pass=0;pass<passes;pass++) {
            Waypoint last=t.line.front();
            for(size_t k=1;k+1<t.line.size();k++) {
                const Waypoint mine=t.line[k];
                if(t.leap[k] || t.leap[k-1]) { last=mine; continue; }
                t.line[k].x=(last.x+2.*mine.x+t.line[k+1].x)*.25;
                t.line[k].y=(last.y+2.*mine.y+t.line[k+1].y)*.25;
                last=mine;
            }
        }
        for(size_t k=0;k<t.line.size();k++) {
            const double dx=t.line[k].x-t.sharp[k].x,dy=t.line[k].y-t.sharp[k].y,d=std::hypot(dx,dy);
            if(d>t.m.bend) { t.line[k].x=t.sharp[k].x+dx*t.m.bend/d; t.line[k].y=t.sharp[k].y+dy*t.m.bend/d; }
        }
        t.cells.assign(t.line.size(),Cell());
        t.mark.assign(route.line.size(),-1.);
        for(size_t i=0;i<from.size();i++) t.mark[from[i]]=far_[i];
        for(size_t i=1;i<t.mark.size();i++) if(t.mark[i]<0.) t.mark[i]=t.mark[i-1];
        if(!t.mark.empty() && t.mark[0]<0.) t.mark[0]=0.;
        return t;
    }
    // How far from the line a point lies, and where along it, between two rows.
    static double Nearest(const Track& t,double x,double y,double z,double from,double to,double& s)
    {
        const int a=std::clamp(int(from/t.gap),0,t.Last()-1),b=std::clamp(int(to/t.gap)+1,a+1,t.Last());
        double best=1.e18;
        for(int k=a;k<b;k++) {
            const Waypoint &p=t.line[size_t(k)],&q=t.line[size_t(k+1)];
            const double dx=q.x-p.x,dy=q.y-p.y;
            const double v=std::clamp(((x-p.x)*dx+(y-p.y)*dy)/std::max(1e-9,dx*dx+dy*dy),0.,1.);
            double d=std::hypot(p.x+dx*v-x,p.y+dy*v-y);
            // Two roads over each other: the one at his own height.
            if(t.medium==Medium::Land) d+=2.*std::max(0.,std::abs(p.z+(q.z-p.z)*v-z)-3.);
            if(d<best) { best=d; s=(k+v)*t.gap; }
        }
        return best;
    }
    static bool Same(const std::vector<Waypoint>& a,const std::vector<Waypoint>& b)
    {
        if(a.size()!=b.size()) return false;
        for(size_t i=0;i<a.size();i++) if(a[i].x!=b[i].x || a[i].y!=b[i].y || a[i].z!=b[i].z) return false;
        return true;
    }
    // A new way may differ from the last one only behind him. Then the arrows stay where they are.
    bool Continues(double x,double y,double z)
    {
        if(!now.Valid() || !next.Valid() || now.medium!=next.medium || now.foot!=next.foot) return false;
        double s=0.;
        const double away=Nearest(next,x,y,z,0.,60.,s);
        double mine=0.;
        const double was=Nearest(now,x,y,z,place-12.,place+30.,mine);
        if(away>was+4.) return false;
        const double ahead=std::min({now.Long()-mine,next.Long()-s,now.foot?30.:70.});
        double shift=0.;
        for(double d=ahead;d>std::min(ahead*.5,now.foot?5.:14.);d-=now.foot?3.:7.) {
            const int k=std::clamp(int(std::lround((mine+d)/now.gap)),0,now.Last());
            double at=0.;
            const Waypoint& q=now.line[size_t(k)];
            if(Nearest(next,q.x,q.y,q.z,s+d-25.,s+d+25.,at)>(now.foot?.6:1.2)) return false;
            shift=(k*now.gap+now.phase)-at;
        }
        next.phase=shift;
        for(int k=0;k<=next.Last();k++) {
            const double old=k*next.gap+next.phase-now.phase;
            if(old<0. || old>now.Long()) continue;
            next.cells[size_t(k)].show=now.cells[size_t(std::clamp(int(std::lround(old/now.gap)),0,now.Last()))].show;
        }
        place=s;
        return true;
    }
    void Hear(const Game& g,const Guide& scout,const Pose& me,double dt)
    {
        const bool foot=g.active==Foot;
        const Medium medium=g.Aloft() || g.skydive || g.chute?Medium::Sky:g.KindOf(g.active)==Kind::Boat?Medium::Sea:Medium::Land;
        const Track& known=waiting?next:now;
        if(scout.route.Valid() && (!known.Valid() || known.medium!=medium || known.foot!=foot || !Same(known.heard,scout.route.line))) {
            next=Draw(g,scout.route,medium,foot,me);
            waiting=true;
            if(Continues(me.x,me.y,me.z)) { now=std::move(next); next=Track(); waiting=false; }
        }
        if(waiting) {
            // The old arrows go before the new ones come.
            veil=dt==0. || !now.Valid()?0.:Approach(veil,0.,dt*7.);
            if(veil<=0.) {
                now=std::move(next); next=Track(); waiting=false;
                joined=false; lead=0.; settle=1.; reach=1.; place=-1.;
            }
        } else veil=Approach(veil,1.,dt*4.5);
    }
    // Where he is along the way. Not simply the nearest point: in a hairpin the road on the other side of the
    // bend may be nearer, and he has not been there yet.
    void Follow(const Game& g,const Guide& scout,const Pose& me,double dt)
    {
        const double z=now.medium==Medium::Land && !g.airborne?me.z:me.z-1.;
        const size_t told=scout.Index();
        const double hint=Same(now.heard,scout.route.line) && told<now.mark.size()?now.mark[told]:place;
        double a=0.,b=0.;
        const double ahead=now.medium==Medium::Sky?60.:now.foot?9.:24.;
        const double mine=place>=0.?Nearest(now,me.x,me.y,z,place-ahead*.5,place+ahead+2.*std::abs(me.speed)*dt,a):1.e18;
        const double other=Nearest(now,me.x,me.y,z,hint-14.,hint+14.,b);
        if(place<0. || mine>other+(now.foot?2.5:6.)) place=b; else place=a;
    }

    // ------------------------------------------------------------ what can be followed
    // A corner that was rounded may now touch the post of a door. Then it goes exactly as it was told.
    bool Exact(const Game& g,int k,int first)
    {
        Track& t=now;
        const int a=std::max(first,k-3),b=std::min(t.Brim(k),k+2);
        bool differs=false;
        for(int j=a+1;j<=b;j++) differs|=std::hypot(t.line[size_t(j)].x-t.sharp[size_t(j)].x,t.line[size_t(j)].y-t.sharp[size_t(j)].y)>.01;
        if(!differs || t.cells[size_t(k-1)].shift!=0.) return false;
        const std::vector<Waypoint> was(t.line.begin()+a+1,t.line.begin()+b+1);
        for(int j=a+1;j<=b;j++) t.line[size_t(j)]=t.sharp[size_t(j)];
        std::vector<Cell> found;
        double z=t.cells[size_t(a)].z;
        for(int j=a+1;j<=k;j++) {
            Cell c;
            if(!March(g,t,t.On(j-1),t.On(j,0.),z,c.hump)) break;
            c.state=1; c.z=z;
            found.push_back(c);
        }
        if(int(found.size())<k-a) { std::copy(was.begin(),was.end(),t.line.begin()+a+1); return false; }
        for(int j=a+1;j<=k;j++) { Cell& into=t.cells[size_t(j)]; const double show=into.show; into=found[size_t(j-a-1)]; into.show=show; }
        return true;
    }
    // Shift the way aside, past something that stands on it from row `k` on.
    bool Dodge(const Game& g,int k,int first)
    {
        Track& t=now;
        const double gap=t.gap;
        const int brim=t.Brim(k);
        // Right in front of him the arrows do not show yet, so there it may step aside as sharply as it likes.
        const double steep=(k-first)*gap<(t.foot?3.:8.)?2.5:.9;
        for(int n=1;n<=8;n++) for(double hand:{1.,-1.}) {
            const double d=hand*n*t.m.swerve/8.;
            const int ramp=std::max(2,int(std::ceil(2.2*std::abs(d)/gap)));
            const int s=std::max(first,k-ramp);
            if(s>=k || std::abs(d)>(k-s)*gap*steep) continue;
            const int most=std::min(brim,k+int(t.m.hold/gap)+ramp);
            std::vector<std::pair<double,Cell>> found;
            Cell c=t.cells[size_t(s)];
            double z=c.z;
            Spot2 at=t.On(s);
            int back=-1;                         // the row where it starts to return
            bool good=false;
            for(int j=s+1;j<=most;j++) {
                const double base=j<k?t.cells[size_t(j)].shift:0.;
                double shift=base+d;
                if(j<k) shift=base+d*Soft(0.,1.,double(j-s)/(k-s));
                else if(back<0) {
                    // Back to the line as soon as two rows of it are free again.
                    double a=0.,b=0.;
                    const int e=std::min(brim,j+1);
                    if(j>k && Stand(g,t,t.On(j,0.),z+.4,a) && Stand(g,t,t.On(e,0.),z+.4,b)) back=j;
                }
                if(back>=0) shift=d*(1.-Soft(0.,1.,double(j-back)/std::max(1,std::min(ramp,brim-back))));
                const Spot2 to=t.On(j,shift),way=t.Way(j);
                double hump=0.;
                // Aside, but always on. In a tight bend it would fold back over itself.
                if((to.x-at.x)*way.x+(to.y-at.y)*way.y<.25*gap || !March(g,t,at,to,z,hump)) break;
                at=to;
                c=Cell(); c.state=1; c.shift=shift; c.z=z; c.hump=hump;
                found.push_back({shift,c});
                if(back>=0 && (j-back>=ramp || j==brim)) { good=true; break; }
            }
            if(!good) continue;
            for(size_t i=0;i<found.size();i++) {
                Cell& into=t.cells[size_t(s)+1+i];
                const double show=into.show;
                into=found[i].second; into.show=show;
            }
            return true;
        }
        return false;
    }
    // Row `k` of the way itself: looked at once, when it comes into view.
    bool Open(const Game& g,int k,int first,double floor)
    {
        Track& t=now;
        Cell& c=t.cells[size_t(k)];
        if(c.state) return c.state==1;
        if(k>first && t.leap[size_t(k-1)]) return false;
        const bool after=k>first && t.cells[size_t(k-1)].state==1;
        if(after) {
            double z=t.cells[size_t(k-1)].z,hump=0.;
            if(March(g,t,t.On(k-1),t.On(k),z,hump)) { c.state=1; c.z=z; c.hump=hump; return true; }
            if(Exact(g,k,first)) return true;
            // Looking for a way past it takes a moment. One a frame: the rest of the ribbon waits far away.
            if(tries<=0) return false;
            tries--;
            if(Dodge(g,k,first)) return true;
            c.state=2; c.z=t.cells[size_t(k-1)].z;
            return false;
        }
        double z=0.;
        const bool stands=Stand(g,t,t.On(k),floor>Never?floor+.3:t.line[size_t(k)].z+.3,z);
        c.state=stands?1:2; c.z=z;
        return stands;
    }
    // How wide it can be here, and how high the floor lies left and right.
    static void Flank(const Game& g,const Track& t,Spot2 at,Spot2 way,Cell& c)
    {
        c.wide=true;
        const bool sea=t.medium==Medium::Sea;
        const double most=t.m.half,least=t.m.least;
        for(double part:{1.,.75,.5,0.}) {
            const double w=least+(most-least)*part;
            bool fits=true;
            double h[2]={c.z,c.z};
            for(int i=0;i<2 && fits;i++) {
                const double x=at.x-way.y*w*(i?1.:-1.),y=at.y+way.x*w*(i?1.:-1.);
                if(sea) { fits=Terrain(x,y)<-.35 && !Solid(g,x,y,.13,.2,1.2); continue; }
                const double f=g.Floor(x,y,c.z+.05+.5*w);
                const double water=Water(g,x,y,f),stand=water>Never?std::max(f,water-.9):f;
                fits=std::abs(stand-c.z)<=.2+.6*w && !Solid(g,x,y,std::max(stand,c.z),.05,1.);
                if(fits) h[i]=stand;
            }
            if(!fits && part>0.) continue;
            c.half=w;
            // Even at its narrowest an edge may hang over a kerb. It lies level then.
            c.left=fits?h[0]:c.z; c.right=fits?h[1]:c.z;
            break;
        }
        if(sea) return;
        // On the water he swims in it floats, on the ground it lies on what is drawn.
        const auto top=[&](double x,double y,double f) {
            const double water=Water(g,x,y,f-.02);
            return water>Never?water+.15:Seen(x,y,f);
        };
        c.left=top(at.x+way.y*c.half,at.y-way.x*c.half,c.left);
        c.right=top(at.x-way.y*c.half,at.y+way.x*c.half,c.right);
        c.rim=std::max(0.,top(at.x,at.y,c.z)-c.z);
    }
    void Lay(const Game& g,const Pose& me,double offX,double offY,double off,double shown,double clear,double dt)
    {
        Track& t=now;
        const Measure& m=t.m;
        const double gap=t.gap;
        const int k0=std::clamp(int(std::ceil(place/gap)),0,t.Last());
        const int last=std::min({t.Last(),k0+int((shown+clear)/gap),k0+Rows-1});
        const bool sea=t.medium==Medium::Sea;
        // What he stands on himself. In the air over a jump it is the floor below.
        const double floor=sea?0.:std::max(g.Floor(me.x,me.y,me.z+.3),g.Swimming()?me.z:Never);
        const bool close=off<(t.foot?2.5:5.);
        // On the stairs or on another deck than the way was laid on: start again from his own floor.
        if(!sea && close && !g.airborne && since>.4 && t.cells[size_t(k0)].state && std::abs(t.cells[size_t(k0)].z-floor)>1.6+.5*off) {
            since=0.;
            for(Cell& c:t.cells) { const double was=c.show; c=Cell(); c.show=was; }
        }
        // Along the way: from the first open row to the first shut one.
        int begin=k0;
        while(begin<last && (begin-k0)*gap<5. && !Open(g,begin,k0,close?floor:Never)) begin++;
        const bool any=Open(g,begin,k0,close?floor:Never);
        int end=any?begin:begin-1;
        const int look=std::min(t.Last(),last+int(std::ceil((m.swerve*2.2+3.)/gap)));
        while(any && end<look && Open(g,end+1,k0,Never)) end++;
        // Up in a lift, or down a slide: the arrows lead right up to it.
        bool hop=any && t.leap[size_t(end)];
        if(any && t.foot && !hop && end<t.Last()) for(const Chute& c:g.chutes) if(!c.called && !c.line.empty()) {
            const Waypoint& top=c.line.front();
            const Spot2 p=t.On(end);
            hop|=std::abs(top.x-p.x)<1.6 && std::abs(top.y-p.y)<1.6 && std::abs(top.z-t.cells[size_t(end)].z)<1.6;
        }
        const bool arrives=end==t.Last() || hop;
        const int cut=end;                                       // the last row he can get to
        end=std::min(end,last);

        // From his feet to the way: aside at first, then gently onto it.
        const double join=(t.foot?std::clamp(1.8*off,2.5,18.):sea?std::clamp(2.4*off,10.,110.):std::clamp(2.2*off,7.,60.));
        const auto weight=[&](int k,double len) { return 1.-Soft(0.,len,k*gap-place); };
        const auto lay=[&](double len,int& to) {
            start.clear();
            to=std::min(last,int(std::ceil((place+len)/gap)));
            double z=floor,hump=0.;
            Spot2 at{me.x,me.y};
            for(int k=k0;k<=to;k++) {
                const double w=weight(k,len);
                Spot2 p=t.On(k);
                p.x+=offX*w; p.y+=offY*w;
                Cell c;
                c.state=March(g,t,at,p,z,hump)?1:2;
                c.z=z; c.hump=hump;
                start.push_back(c);
                if(c.state==2) return false;
                at=p;
            }
            // It has to end on the way, not on a floor above or below it.
            return to<=cut && t.cells[size_t(to)].state==1 && std::abs(t.cells[size_t(to)].z-z)<.9;
        };
        int to=k0-1;
        bool can=false;
        retry-=dt;
        start.clear();
        if(off>.05 && (joined || retry<=0. || dt==0.)) {
            can=lay(join*reach,to);
            for(double len:{1.,1.8,.55}) if(!can && len!=reach && (can=lay(join*len,to))) reach=len;
            if(!can) { retry=.2; if(joined) lay(join*reach,to); }
        }
        const bool want=off<=.05 || can;
        settle=want==joined?0.:settle+dt;
        // Nothing jumps: the first stretch fades, changes places and comes back.
        if(want!=joined) {
            lead=dt==0.?0.:Approach(lead,0.,dt*8.);
            if(lead<=0. && (!want || settle>.3 || dt==0.)) { joined=want; settle=0.; }
        } else lead=dt==0.?1.:Approach(lead,1.,dt*5.);
        const bool lying=joined && off>.05;
        const double len=bow=join*reach;
        const int from=lying?k0:begin;
        strip=lead<1.?std::max(strip,len):len;

        const int stop=lying?std::max(end,std::min(to,k0+int(start.size())-1)):end;
        const double open=(cut-from)*gap,dive=sea?0.:Soft(.3,1.3,g.Under());
        humps.clear();
        int drawn=from-1;
        for(int k=from;k<=stop && int(rows.size())<Rows;k++) {
            const int i=k-k0;
            const bool led=lying && i>=0 && i<int(start.size());
            Cell& mine=t.cells[size_t(k)];
            if(led && start[size_t(i)].state!=1) break;
            if(!led && (k>end || mine.state!=1)) break;
            Spot2 p=t.On(k);
            if(led) { const double w=weight(k,len); p.x+=offX*w; p.y+=offY*w; }
            // Fading: near him, far away, towards an end, and by itself in time.
            double goal=1.;
            if(arrives) goal*=Soft(-.2,t.foot?1.6:4.,(cut-k)*gap+.01);
            else {
                goal*=Soft(0.,m.fade,(cut-k)*gap);
                if(open<m.fade*1.4) goal=0.;                      // a stub of a ribbon says nothing
            }
            const double away=std::hypot(p.x-me.x,p.y-me.y),d=k*gap-place;
            goal*=veil*Soft(clear*.6,clear+(t.foot?1.:3.)*gap,away)*(1.-Soft(shown*.55,shown,d));
            // The stretch that changes places, and a soft start when it does not start at his feet.
            if(lead<1.) goal*=std::max(lead,Soft(strip,strip+m.fade,d));
            if(!joined) goal*=Soft(-.1,m.fade*.6,d);
            const double alpha=mine.show=dt==0.?goal:Approach(mine.show,goal,dt*8.);
            Cell lies=led?start[size_t(i)]:mine;
            if(!lies.wide) {
                Spot2 way=t.Way(k);
                if(led && k<t.Last()) {
                    const double w=weight(k,len),v=weight(k+1,len);
                    const Spot2 a=t.On(k),b=t.On(k+1);
                    const double dx=b.x+offX*v-a.x-offX*w,dy=b.y+offY*v-a.y-offY*w,q=std::max(1e-9,std::hypot(dx,dy));
                    way={dx/q,dy/q};
                }
                // Rows nobody can see yet need no sides.
                if(alpha>.004 || !led) Flank(g,t,p,way,lies);
                else { lies.half=m.half; lies.left=lies.right=lies.z; }
                if(!led) { lies.show=mine.show; mine=lies; }
            }
            Row r;
            r.x=p.x; r.y=p.y; r.half=lies.half; r.alpha=alpha;
            r.along=k*gap+t.phase;
            if(sea) r.z=r.left=r.right=m.lift;
            else { r.z=lies.z+lies.rim+m.lift; r.left=lies.left+m.lift; r.right=lies.right+m.lift; }
            // When he dives they go down with him: on the water over his head they would point the wrong way.
            if(dive>0. && lies.rim>.3) {
                const double low=std::max(me.z-.35,g.Floor(p.x,p.y,me.z+.6)+.25);
                for(double* v:{&r.z,&r.left,&r.right}) if(*v>low) *v+=(low-*v)*dive;
            }
            rows.push_back(r);
            humps.push_back(lies.hump);
            drawn=k;
        }
        // What is not shown now comes back gently, too.
        for(int k=std::max(k0,drawn+1);k<=last;k++) { double& show=t.cells[size_t(k)].show; show=Approach(show,0.,dt*8.); }
        // Over a bump between two rows, not through it.
        if(!sea) for(size_t i=0;i<rows.size();i++) {
            const double up=std::max(humps[i],i+1<rows.size()?humps[i+1]:0.);
            rows[i].z+=up; rows[i].left+=up; rows[i].right+=up;
        }
        Shape(gap,sea?0.:t.foot?1.1:.55);
    }

    // ------------------------------------------------------------ through the air
    void Fly(const Game& g,const Guide& scout,const Pose& me,double offX,double offY,double off,double shown,double clear,double dt)
    {
        Track& t=now;
        const double gap=t.gap,join=std::clamp(3.*off,40.,280.);
        const int k0=std::clamp(int(std::ceil(place/gap)),0,t.Last());
        const int last=std::min({t.Last(),k0+int((shown+clear)/gap),k0+Rows-1});
        const double whole=std::max(1.,left);
        joined=true; lead=1.; bow=join;
        std::vector<double> tops;
        for(int k=k0;k<=last;k++) {
            const double d=k*gap-place,w=1.-Soft(0.,join,d);
            Cell& c=t.cells[size_t(k)];
            Spot2 p=t.On(k);
            p.x+=offX*w; p.y+=offY*w;
            // Over the hills and over the roofs. What lies under the line itself is looked up once.
            double top=c.z;
            if(w*off>1. || !c.state) {
                top=std::max(0.,Surface(p.x,p.y))+6.;
                g.crash.Walls(g.walls).Near(p.x,p.y,t.m.body,[&](int i) {
                    const Block& b=g.walls[size_t(i)];
                    if(b.Touches(p.x,p.y,t.m.body)) top=std::max(top,b.top+6.);
                });
                if(w*off<=1.) { c.z=top; c.state=1; }
            }
            Row r;
            r.x=p.x; r.y=p.y; r.half=t.m.half;
            r.z=std::max(me.z-5.+(scout.route.goalZ+8.-me.z+5.)*std::clamp(d/whole,0.,1.),top);
            r.along=k*gap+t.phase;
            rows.push_back(r);
            tops.push_back(top);
        }
        // Climb in time for what is high, at an angle he can fly. What he cannot get over hides the rest.
        const int n=int(rows.size());
        for(int i=n-2;i>=0;i--) rows[size_t(i)].z=std::max(rows[size_t(i)].z,rows[size_t(i+1)].z-.7*gap);
        for(int i=1;i<n;i++) rows[size_t(i)].z=std::max(rows[size_t(i)].z,rows[size_t(i-1)].z-.7*gap);
        int cut=n-1;
        for(int i=0;i<n;i++) {
            Row& r=rows[size_t(i)];
            const double d=(k0+i)*gap-place;
            r.z=std::min(r.z,std::max(me.z,0.)-4.+d);
            r.left=r.right=r.z;
            if(d>clear && r.z<tops[size_t(i)]-5.5) { cut=i-1; break; }
        }
        for(int i=0;i<n;i++) {
            Row& r=rows[size_t(i)];
            Cell& c=t.cells[size_t(k0+i)];
            const double d=(k0+i)*gap-place;
            double goal=Soft(0.,20.,t.Long()-d-place);
            if(cut<n-1) goal*=i>cut?0.:Soft(0.,t.m.fade,(cut-i)*gap);
            if(i>cut) r.left=r.right=r.z;
            goal*=veil*Soft(clear*.6,clear+3.*gap,std::hypot(r.x-me.x,r.y-me.y))*(1.-Soft(shown*.55,shown,d));
            r.alpha=c.show=dt==0.?goal:Approach(c.show,goal,dt*8.);
        }
        Shape(gap,0.);
    }

    // ------------------------------------------------------------ the last touch
    // Which way every row faces, no folds in a tight bend, no steps in the width or the height.
    void Shape(double gap,double rise)
    {
        const int n=int(rows.size());
        if(n<2) { rows.clear(); return; }
        for(int i=0;i<n;i++) {
            const Row &a=rows[size_t(std::max(0,i-1))],&b=rows[size_t(std::min(n-1,i+1))];
            const double dx=b.x-a.x,dy=b.y-a.y,d=std::max(1e-9,std::hypot(dx,dy));
            rows[size_t(i)].sideX=-dy/d; rows[size_t(i)].sideY=dx/d;
        }
        for(int i=1;i+1<n;i++) {
            const Row &a=rows[size_t(i-1)],&b=rows[size_t(i+1)];
            Row& r=rows[size_t(i)];
            const double bend=std::abs(Wrap(std::atan2(b.y-r.y,b.x-r.x)-std::atan2(r.y-a.y,r.x-a.x)));
            if(bend>.03) r.half=std::min(r.half,std::max(.3,.8*std::hypot(b.x-a.x,b.y-a.y)*.5/bend));
        }
        for(int i=1;i<n;i++) rows[size_t(i)].half=std::min(rows[size_t(i)].half,rows[size_t(i-1)].half+.35*gap);
        for(int i=n-2;i>=0;i--) rows[size_t(i)].half=std::min(rows[size_t(i)].half,rows[size_t(i+1)].half+.35*gap);
        if(rise<=0.) return;
        // A kerb or the first step of a deck: the ribbon rises before it, or the step cuts it in two.
        double Row::* const edges[]={&Row::z,&Row::left,&Row::right};
        for(double Row::* e:edges) {
            for(int i=n-2;i>=0;i--) { Row& r=rows[size_t(i)]; r.*e=std::max(r.*e,std::min(r.*e+.6,rows[size_t(i+1)].*e-rise*gap)); }
            for(int i=1;i<n;i++) { Row& r=rows[size_t(i)]; r.*e=std::max(r.*e,std::min(r.*e+.6,rows[size_t(i-1)].*e-rise*gap)); }
        }
    }
    // The big arrow looks along the way, a little ahead of him, and turns like something heavy: no
    // trembling when a point comes close, and no changing its mind when the way lies straight behind him.
    void Point(const Guide& scout,const Pose& me,double off,double dt)
    {
        const Measure& m=now.m;
        double ahead=now.medium==Medium::Sky?40.+std::abs(me.speed):now.foot?4.5:std::clamp(12.+.55*std::abs(me.speed),12.,42.);
        // Indoors not through the wall behind the next corner: the pathfinder knows how far he can see along the way.
        if(now.foot) ahead=std::min(ahead,std::max(1.4,std::hypot(scout.ahead.x-me.x,scout.ahead.y-me.y)));
        if(!joined) ahead=std::max(ahead,1.6*off);
        // Who cuts a corner by car is past it before the line is: not back to the line, but on round the corner.
        else if(now.medium==Medium::Land && !now.foot) ahead+=1.6*off;
        const double s=std::min(place+ahead,now.Long());
        Spot2 to=now.At(s);
        if(joined && off>.05) {
            const Spot2 here=now.At(place);
            const double w=1.-Soft(0.,std::max(bow,1.),s-place);
            to.x+=(me.x-here.x)*w; to.y+=(me.y-here.y)*w;
        }
        const double dx=to.x-me.x,dy=to.y-me.y;
        if(aimed && std::hypot(dx,dy)<(now.foot?.9:std::max(1.6,m.body))) { spin*=std::exp(-dt*9.); return; }
        const double aim=std::atan2(dy,dx);
        if(!aimed || dt==0.) { turn=aim; spin=0.; aimed=true; return; }
        double error=Wrap(turn-aim);
        if(std::abs(error)>2.5 && spin*error>0.) error-=(error>0.?1.:-1.)*6.283185307179586;
        const double pace=8.5,c=spin+pace*error,fall=std::exp(-pace*dt);
        turn=Wrap(aim+(error+c*dt)*fall);
        spin=std::clamp((spin-pace*c*dt)*fall,-9.,9.);
    }
};

// How much room there is over his head, up to `most` metres over the floor he stands on.
inline double Headroom(const Game& g,const Pose& p,double radius,double most)
{
    double room=most;
    g.crash.Walls(g.walls).Near(p.x,p.y,radius,[&](int i) {
        const Block& b=g.walls[size_t(i)];
        if(b.low>p.z+.9 && b.Touches(p.x,p.y,radius)) room=std::min(room,b.low-p.z);
    });
    return room;
}
}
