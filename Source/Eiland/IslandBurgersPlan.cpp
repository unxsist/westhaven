// The days of the people who live in the towns: first where one can walk (pavements, squares, quays, stairs, zebra crossings), then who lives
// where, and then a day for each of them. No engine; it runs on a thread of its own with a copy of everything solid.
#include "IslandBurgers.h"
#include "IslandCityFloor.h"
#include <array>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <queue>
#include <unordered_map>

namespace island
{
namespace
{
constexpr double Pi=3.14159265358979323846;
using namespace wijk;
using B=Burgers;
constexpr double Body=.36;                   // so wide is somebody who walks, with his arms

struct Luck { uint32_t s; double operator()() { s^=s<<13; s^=s>>17; s^=s<<5; return (s>>8)*(1./16777216.); } double operator()(double a,double b) { return a+(b-a)*(*this)(); } int Of(int n) { return std::min(n-1,int((*this)()*n)); } };

struct Way { int to; float length; int zebra; };
struct Joint { double x,y,z; int part=-1; bool stairs=false; std::vector<Way> ways; float room[8]={-1.f,-1.f,-1.f,-1.f,-1.f,-1.f,-1.f,-1.f}; };      // room: how far one can go aside there, in eight directions

struct Planner
{
    static double Now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
    const B::World& world; B::Plan& out; int town; const wijk::Plan& map;
    std::unordered_map<int64_t,std::vector<int>> solid,near;      // blocks in squares of 6 m, joints in squares of 6 m
    std::vector<Joint> joints;
    Luck dice;
    static constexpr double Cell=6.;
    static int64_t Key(double x,double y) { return (int64_t(std::floor(x/Cell))<<32)^int64_t(uint32_t(int32_t(std::floor(y/Cell)))); }

    Planner(const B::World& w,B::Plan& p,int t):world(w),out(p),town(t),map(wijk::Of(t)),dice{uint32_t(2654435761u*uint32_t(t+3))}
    {
        for(int i=0;i<int(world.walls.size());i++) {
            const Block& b=world.walls[size_t(i)]; const double u=b.SpanX()+1.2,v=b.SpanY()+1.2;
            if(b.x+u<map.x0-60. || b.x-u>map.x1+60. || b.y+v<map.y0-60. || b.y-v>map.y1+60.) continue;
            for(double x=std::floor((b.x-u)/Cell)*Cell;x<=b.x+u;x+=Cell) for(double y=std::floor((b.y-v)/Cell)*Cell;y<=b.y+v;y+=Cell) solid[Key(x+.1,y+.1)].push_back(i);
        }
    }
    // The floor under his feet: the street as it is drawn, or a step or terrace that lies a little higher.
    double Height(double x,double y) const
    {
        double h=Surface(x,y)+Crust(x,y);
        if(const auto c=solid.find(Key(x,y));c!=solid.end()) for(int i:c->second) if(const Block& b=world.walls[size_t(i)];b.deck && b.top>h && b.top<h+.6 && b.low<b.top-.05 && b.Touches(x,y)) h=b.top;
        return h;
    }
    bool Free(double x,double y,double z,double r) const
    {
        const auto c=solid.find(Key(x,y)); if(c==solid.end()) return true;
        for(int i:c->second) { const Block& b=world.walls[size_t(i)]; if(b.At(z+.32,1.3) && !(b.deck && b.top<=z+.6) && b.Touches(x,y,r)) return false; }
        return true;
    }
    // Can he go straight from one place to the other: nothing in the way, no asphalt, no steps higher than those of a stair?
    bool Open(double x0,double y0,double x1,double y1,double r,bool road=false) const
    {
        const double far=std::hypot(x1-x0,y1-y0); const int n=std::max(1,int(std::ceil(far/.8)));
        double before=Height(x0,y0);
        for(int k=0;k<=n;k++) {
            const double x=x0+(x1-x0)*k/n,y=y0+(y1-y0)*k/n,z=Height(x,y);
            if(std::abs(z-before)>.62 || !Free(x,y,z,r)) return false;
            if(!road && Driven(x,y)) return false;
            if(z<Ground-1.2 || Canalside(map,x,y,4.)<.7) { double lift=0.; if(!Deck(x,y,lift)) return false; }
            before=z;
        }
        return true;
    }
    int Add(double x,double y,bool stairs=false)
    {
        Joint one{}; one.x=x; one.y=y; one.z=Height(x,y); one.stairs=stairs; joints.push_back(std::move(one));
        near[Key(x,y)].push_back(int(joints.size())-1); return int(joints.size())-1;
    }
    bool Tied(int a,int b) const { for(const Way& w:joints[size_t(a)].ways) if(w.to==b) return true; return false; }
    void Tie(int a,int b,int zebra=-1)
    {
        if(a==b || Tied(a,b)) return;
        const Joint &p=joints[size_t(a)],&q=joints[size_t(b)]; const float far=float(std::hypot(p.x-q.x,p.y-q.y));
        joints[size_t(a)].ways.push_back({b,far,zebra}); joints[size_t(b)].ways.push_back({a,far,zebra}); out.links++;
    }
    bool Join(int a,int b,double r=Body) { const Joint &p=joints[size_t(a)],&q=joints[size_t(b)]; if(!Open(p.x,p.y,q.x,q.y,r)) return false; Tie(a,b); return true; }
    template<class F> void Around(double x,double y,double r,F&& f) const
    {
        for(double u=x-r;u<x+r+Cell;u+=Cell) for(double v=y-r;v<y+r+Cell;v+=Cell) if(const auto c=near.find(Key(u,v));c!=near.end())
            for(int i:c->second) if(std::hypot(joints[size_t(i)].x-x,joints[size_t(i)].y-y)<=r) f(i);
    }

    struct End { int joint; int street,side; double x,y,out; };          // where a pavement ends at a crossing; `out`: the direction away from it
    std::vector<End> ends;

    void Pavements()
    {
        for(const Stretch& r:Stretches(town)) {
            const Street& s=map.streets[size_t(r.street)];
            if(s.way==wijk::Way::Walk || r.to-r.from<4.) continue;
            const auto at=[&](double run,double off,double& x,double& y) { const Waypoint q=s.At(run); const double a=s.Yaw(run); x=q.x-std::sin(a)*off; y=q.y+std::cos(a)*off; return Ground+q.z+WalkTop; };
            int zebra[2][2]={{-1,-1},{-1,-1}};
            for(int side:{-1,1}) {
                // Rows of places across the pavement, a metre and a half apart, and through them the easiest line: round every lamp post, bench,
                // tree and terrace, as straight as it can be. Where nobody gets through at all it is cut, and begins again behind it.
                constexpr int Wide=12; const double length=r.to-r.from; const int rows=std::max(2,int((length-1.)/1.5)); const double step=(length-1.)/rows;
                struct Place { double x=0.,y=0.; float h=0.f,cost=1e9f; int8_t back=-1; uint8_t room=0; };
                std::vector<Place> grid(size_t((rows+1)*Wide));
                const auto cell=[&](int k,int j)->Place& { return grid[size_t(k*Wide+j)]; };
                for(int k=0;k<=rows;k++) for(int j=0;j<Wide;j++) {
                    Place& q=cell(k,j); const double z=at(r.from+.5+step*k,side*(s.half+.45+(s.walk-.35)*j/(Wide-2.)),q.x,q.y); q.h=float(Height(q.x,q.y));
                    if(std::abs(q.h-z)>.7 || Driven(q.x,q.y)) continue;
                    q.room=Free(q.x,q.y,q.h,Body+.03)?2:Free(q.x,q.y,q.h,.25)?1:0;
                }
                std::vector<int> line; int last=-1,first=-1; double gone=0.;
                const auto lay=[&](int upto) {          // the line that ends at its best in this row
                    int j=0; for(int i=1;i<Wide;i++) if(cell(upto,i).cost<cell(upto,j).cost) j=i;
                    if(cell(upto,j).cost>1e8f) return;
                    line.clear(); int from=upto; for(int k=upto;j>=0;k--) { line.push_back(k*Wide+j); from=k; const int before=cell(k,j).back; if(before<0) break; j=before; }
                    std::reverse(line.begin(),line.end()); if(line.size()<3) return;
                    int here=-1;
                    for(size_t n=0;n<line.size();) {
                        const Place& q=grid[size_t(line[n])]; const int now=Add(q.x,q.y); if(here>=0) Tie(here,now); here=now;
                        const double run=r.from+.5+step*(from+int(n));
                        if(first<0) { first=now; if(run<r.from+9.) ends.push_back({now,r.street,side,q.x,q.y,s.Yaw(run)}); }
                        last=now; gone=run;
                        if(n+1>=line.size()) break;
                        size_t next=n+1;
                        for(size_t m=n+2;m<line.size() && m<=n+3;m++) { bool fits=true; for(size_t v=n+1;v<m;v++) fits&=grid[size_t(line[v])].room==2; const Place& e=grid[size_t(line[m])]; if(fits && e.room==2 && Open(q.x,q.y,e.x,e.y,Body)) next=m; }
                        n=next;
                    }
                };
                bool alive=false;
                for(int k=0;k<=rows;k++) {
                    bool any=false;
                    for(int j=0;j<Wide;j++) if(Place& q=cell(k,j);q.room) {
                        const double off=j/(Wide-2.)-.5; const float own=float(.5*off*off+(q.room==1?1.6:0.));
                        if(!alive) continue;
                        for(int i=std::max(0,j-3);i<=std::min(Wide-1,j+3);i++) {
                            const Place& p=cell(k-1,i); if(p.cost>1e8f) continue;
                            const float next=p.cost+own+.22f*float((i-j)*(i-j)); if(next>=q.cost || std::abs(q.h-p.h)>.62f) continue;
                            const double mx=(p.x+q.x)*.5,my=(p.y+q.y)*.5; if(!Free(mx,my,q.h,.24)) continue;
                            q.cost=next; q.back=int8_t(i); any=true;
                        }
                    }
                    if(!any) {
                        if(alive) lay(k-1);
                        alive=false; for(int j=0;j<Wide;j++) if(Place& q=cell(k,j);q.room) { const double off=j/(Wide-2.)-.5; q.cost=float(off*off); q.back=-1; alive=true; }
                    }
                }
                if(alive) lay(rows);
                if(last>=0 && gone>r.to-9.) { const Joint& p=joints[size_t(last)]; ends.push_back({last,r.street,side,p.x,p.y,s.Yaw(gone)+Pi}); }
                // The kerb at both zebra crossings.
                for(int e=0;e<2;e++) if((e?r.last:r.first) && length>13.) {
                    const double run=e?r.to-2.9:r.from+2.9; double x,y; at(run,side*(s.half+.55),x,y);
                    if(!Free(x,y,Height(x,y),Body)) continue;
                    const int here=Add(x,y); bool any=false;
                    Around(x,y,6.5,[&](int i) { if(i!=here) any|=Join(here,i); });
                    if(any) zebra[e][side>0?1:0]=here;
                }
            }
            for(int e=0;e<2;e++) if(const int a=zebra[e][0],b=zebra[e][1];a>=0 && b>=0) {
                const Joint &p=joints[size_t(a)],&q=joints[size_t(b)];
                if(!Open(p.x,p.y,q.x,q.y,Body,true)) continue;
                const double run=e?r.to-2.9:r.from+2.9; const Waypoint m=s.At(run);
                out.zebras.push_back({m.x,m.y,Ground+m.z+RoadTop,s.Yaw(run),s.half});
                Tie(a,b,int(out.zebras.size())-1);
            }
        }
    }
    // Round the corners: from the end of one pavement to the next one round the crossing, as far from its middle as the pavement goes there.
    void Corners()
    {
        for(const Node& n:map.nodes) {
            struct Side { double turn; int joint; double r; int street,side; };
            std::vector<Side> all;
            for(const End& e:ends) {
                const double dx=e.x-n.x,dy=e.y-n.y,r=std::hypot(dx,dy);
                if(r<n.ring+34. && std::cos(e.out)*dx+std::sin(e.out)*dy>.25*r) all.push_back({std::atan2(dy,dx),e.joint,r,e.street,e.side});
            }
            std::sort(all.begin(),all.end(),[](const Side& a,const Side& b) { return a.turn<b.turn; });
            for(size_t k=0;k<all.size() && all.size()>1;k++) {
                const Side &a=all[k],&b=all[(k+1)%all.size()];
                if(a.joint==b.joint || (a.street==b.street && a.side!=b.side && std::hypot(joints[size_t(a.joint)].x-joints[size_t(b.joint)].x,joints[size_t(a.joint)].y-joints[size_t(b.joint)].y)<2.4*map.streets[size_t(a.street)].half+2.)) continue;     // straight across is what the zebra is for
                double turn=b.turn-a.turn; if(turn<=0.) turn+=2.*Pi; if(turn>Pi*1.2) continue;
                if(Join(a.joint,b.joint)) continue;
                const int parts=std::max(2,int(std::ceil(turn*std::max(a.r,b.r)/3.)));
                int last=a.joint;
                for(int i=1;i<parts;i++) {
                    const double t=double(i)/parts,ang=a.turn+turn*t,r=a.r+(b.r-a.r)*t;
                    for(double off:{0.,-.8,.8,-1.6,1.6,-2.4,2.4,-3.2,3.2,-4.,4.,-5.,5.,-6.,6.,-7.}) {
                        const double x=n.x+std::cos(ang)*(r+off),y=n.y+std::sin(ang)*(r+off);
                        if(r+off<2. || Driven(x,y) || Crust(x,y)<=.02) continue;
                        const double h=Height(x,y); if(!Free(x,y,h,Body)) continue;
                        const Joint& p=joints[size_t(last)]; if(!Open(p.x,p.y,x,y,Body)) continue;
                        const int now=Add(x,y); Tie(last,now); last=now; break;
                    }
                }
                Join(last,b.joint);
            }
        }
    }
    // Lanes for feet only, stairs, quays, and the squares.
    void Lanes()
    {
        for(const Street& s:map.streets) {
            if(s.way!=wijk::Way::Walk) continue;
            int last=-1; double gone=0.; const double step=s.steps?2.4:4.;
            for(double run=0.;run<=s.Length();run+=step) {
                const Waypoint q=s.At(run); const double a=s.Yaw(run);
                for(double e:{0.,.3,-.3,.6,-.6}) {
                    const double x=q.x-std::sin(a)*s.half*e,y=q.y+std::cos(a)*s.half*e,h=Height(x,y);
                    if(std::abs(h-Ground-q.z)>1.1 || !Free(x,y,h,Body) || Driven(x,y)) continue;
                    if(last>=0 && run-gone<8.) { const Joint& p=joints[size_t(last)]; if(!Open(p.x,p.y,x,y,Body)) continue; }
                    const int now=Add(x,y,s.steps); if(last>=0 && run-gone<8.) Tie(last,now); last=now; gone=run; break;
                }
            }
        }
        for(const Canal& c:map.canals) {
            const double off=c.half+2.3,whole=Circuit(c,off); int last=-1; double gone=0.;
            for(double run=0.;run<whole;run+=4.) {
                Waypoint away{}; const Waypoint q=Round(c,off,run,&away);
                const double h=Height(q.x,q.y);
                if(!Planned(q.x,q.y) || Crust(q.x,q.y)<=.02 || Driven(q.x,q.y) || !Free(q.x,q.y,h,Body)) continue;
                const int now=Add(q.x,q.y); if(last>=0 && run-gone<9.) Join(last,now); last=now; gone=run;
                // Now and then a place to look at the water.
                if(int(run/4.)%4==0) {
                    const double x=q.x-away.x*1.25,y=q.y-away.y*1.25;
                    if(Free(x,y,h,Body) && std::abs(Height(x,y)-h)<.3) out.spots.push_back({B::Sort::View,x,y,Height(x,y),std::atan2(-away.y,-away.x),0,1.,-1});
                }
            }
        }
        for(const Patch& f:map.patches) {
            if(f.kind!=Field::Square) continue;
            double x0=1e9,x1=-1e9,y0=1e9,y1=-1e9; for(const Waypoint& q:f.edge) { x0=std::min(x0,q.x); x1=std::max(x1,q.x); y0=std::min(y0,q.y); y1=std::max(y1,q.y); }
            std::vector<int> mine;
            for(double x=x0+1.;x<x1;x+=4.4) for(double y=y0+1.;y<y1;y+=4.4) {
                const double u=x+dice(-.7,.7),v=y+dice(-.7,.7);
                if(!wijk::Inside(f.edge,u,v) || Driven(u,v)) continue;
                const double h=Height(u,v); if(!Free(u,v,h,.55)) continue;
                const int now=Add(u,v); mine.push_back(now);
                if(Free(u,v,h,1.5) && dice()<.4) out.spots.push_back({B::Sort::Square,u,v,h,dice(-Pi,Pi),0,1.,-1});
            }
            for(int a:mine) Around(joints[size_t(a)].x,joints[size_t(a)].y,6.4,[&](int b) { if(b>a && joints[size_t(a)].ways.size()<9) Join(a,b); });
        }
    }
    // Whatever lies close together and is not tied yet, and then which of it hangs together.
    int Weave()
    {
        for(int a=0;a<int(joints.size());a++) if(joints[size_t(a)].ways.size()<7) Around(joints[size_t(a)].x,joints[size_t(a)].y,5.6,[&](int b) { if(b!=a && joints[size_t(a)].ways.size()<8 && !Tied(a,b)) Join(a,b); });
        int main=Parts(); Bridge(main); main=Parts(); if(Mouths(main)) main=Parts();
        return main;
    }
    std::vector<int> size;
    int Parts()
    {
        std::vector<int> todo; size.clear(); for(Joint& j:joints) j.part=-1;
        for(int i=0;i<int(joints.size());i++) if(joints[size_t(i)].part<0) {
            const int part=int(size.size()); size.push_back(0); todo.assign(1,i); joints[size_t(i)].part=part;
            while(!todo.empty()) { const int j=todo.back(); todo.pop_back(); size[size_t(part)]++; for(const Way& w:joints[size_t(j)].ways) if(joints[size_t(w.to)].part<0) { joints[size_t(w.to)].part=part; todo.push_back(w.to); } }
        }
        return size.empty()?-1:int(std::max_element(size.begin(),size.end())-size.begin());
    }
    // What still lies apart: he looks for a way round whatever is in between (a parked car, the steps of a front door), foot by foot.
    void Bridge(int main)
    {
        struct Gap { float far; int a,b; }; std::vector<Gap> gaps;
        for(int a=0;a<int(joints.size());a++) if(joints[size_t(a)].part!=main) {
            Gap best{1e9f,-1,-1};
            Around(joints[size_t(a)].x,joints[size_t(a)].y,19.,[&](int b) {
                const Joint &p=joints[size_t(a)],&q=joints[size_t(b)]; if(q.part==p.part || std::abs(p.z-q.z)>5.) return;
                const Gap g{float(std::hypot(p.x-q.x,p.y-q.y)),a,b}; if(g.far>=best.far) return;
                for(double t:{.35,.65}) if(Deep(p.x+(q.x-p.x)*t,p.y+(q.y-p.y)*t)>2.) return;           // never across the road
                best=g;
            });
            if(best.a>=0) gaps.push_back(best);
        }
        std::sort(gaps.begin(),gaps.end(),[](const Gap& a,const Gap& b) { return a.far<b.far; });
        std::vector<int> root(size.size()),tried(size.size(),0); for(int i=0;i<int(root.size());i++) root[size_t(i)]=i;
        const auto top=[&](int i) { while(root[size_t(i)]!=i) i=root[size_t(i)]; return i; };
        for(const Gap& g:gaps) {
            const int p=top(joints[size_t(g.a)].part),q=top(joints[size_t(g.b)].part); if(p==q || tried[size_t(joints[size_t(g.a)].part)]>14) continue;
            if(Dig(g.a,g.b)) root[size_t(p)]=q; else tried[size_t(joints[size_t(g.a)].part)]++;
        }
    }
    // Over the mouth of a quiet little street, where nobody has painted a crossing: only where a piece of the town hangs together with the rest in no other
    // way. Without this the hill with its castle square hung on nothing but luck. Never over asphalt with traffic.
    bool Mouths(int main)
    {
        struct Gap { float far; int a,b; }; std::vector<Gap> gaps;
        for(int a=0;a<int(joints.size());a++) if(const Joint& p=joints[size_t(a)];p.part!=main && size[size_t(p.part)]>9) Around(p.x,p.y,16.,[&](int b) {
            const Joint& q=joints[size_t(b)]; if(q.part!=p.part && (q.part==main || b>a) && size[size_t(q.part)]>9 && std::abs(p.z-q.z)<2.5) gaps.push_back({float(std::hypot(p.x-q.x,p.y-q.y)),a,b});
        });
        std::sort(gaps.begin(),gaps.end(),[](const Gap& a,const Gap& b) { return a.far!=b.far?a.far<b.far:a.a!=b.a?a.a<b.a:a.b<b.b; });
        std::vector<int> root(size.size()); for(int i=0;i<int(root.size());i++) root[size_t(i)]=i;
        const auto top=[&](int i) { while(root[size_t(i)]!=i) i=root[size_t(i)]; return i; }; bool any=false;
        for(const Gap& g:gaps) {
            const Joint p=joints[size_t(g.a)],q=joints[size_t(g.b)]; const int u=top(p.part),v=top(q.part); if(u==v) continue;
            bool quiet=true; double run=0.,half=3.; for(double t=.05;t<1. && quiet;t+=.05) { const double x=p.x+(q.x-p.x)*t,y=p.y+(q.y-p.y)*t; if(!Driven(x,y)) continue; const Near n=Nearest(map,x,y,12.,false,false); quiet=n.street>=0 && map.streets[size_t(n.street)].calm; if(quiet) { run=map.streets[size_t(n.street)].Yaw(n.s); half=map.streets[size_t(n.street)].half; } }
            if(!quiet || !Open(p.x,p.y,q.x,q.y,.30,true)) continue;
            const double mx=(p.x+q.x)*.5,my=(p.y+q.y)*.5; out.zebras.push_back({mx,my,Height(mx,my),run,half}); Tie(g.a,g.b,int(out.zebras.size())-1); root[size_t(u)]=v; any=true;
        }
        return any;
    }
    // How far into the road: 0 beside it. Round a parked car one may go along the kerb.
    double Deep(double x,double y) const
    {
        if(!Driven(x,y)) return 0.;
        const Near n=Nearest(map,x,y,12.,false,false); if(n.street<0) return 9.;
        const double d=map.streets[size_t(n.street)].half-n.away; return d>0.?d:9.;
    }
    bool Dig(int a,int b)
    {
        constexpr double Foot=.55,Kerb=1.7; constexpr int Most=64;
        const Joint p=joints[size_t(a)],q=joints[size_t(b)]; const double far=std::hypot(q.x-p.x,q.y-p.y);
        const double ux=(q.x-p.x)/std::max(.01,far),uy=(q.y-p.y)/std::max(.01,far);
        // A field of feet along the line between the two, five metres wide to either side; over a longer way twelve, or else he never gets round a house.
        const int long_=std::min(Most-1,int(std::ceil((far+6.)/Foot))),wide=far>9.?45:21; const auto at=[&](int i,int j,double& x,double& y) { const double u=(i*Foot)-3.,v=(j-wide/2)*Foot; x=p.x+ux*u-uy*v; y=p.y+uy*u+ux*v; };
        struct Tread { float cost=1e9f,z=0.f; int back=-1; int8_t kind=-1; bool done=false; }; std::vector<Tread> cells(size_t((long_+1)*wide));
        const auto look=[&](int i,int j)->Tread& {
            Tread& c=cells[size_t(i*wide+j)]; if(c.kind>=0) return c;
            double x,y; at(i,j,x,y); c.z=float(Height(x,y)); c.kind=0;
            if(!Free(x,y,c.z,.26)) return c;
            if(const double d=Deep(x,y);d>0.) { if(d<Kerb) c.kind=2; return c; }
            if(c.z<Ground-1.2 || Canalside(map,x,y,4.)<.7) { double lift=0.; if(!Deck(x,y,lift)) return c; }
            c.kind=Free(x,y,c.z,Body)?1:3; return c;
        };
        const int start=int(std::lround(3./Foot))*wide+wide/2,goal=int(std::lround((far+3.)/Foot))*wide+wide/2; if(goal>=int(cells.size())) return false;
        using Item=std::pair<float,int>; std::priority_queue<Item,std::vector<Item>,std::greater<Item>> open; cells[size_t(start)].cost=0.f; cells[size_t(start)].z=float(p.z); cells[size_t(start)].kind=1; cells[size_t(goal)].kind=1; cells[size_t(goal)].z=float(q.z); open.push({0.f,start});
        while(!open.empty()) {
            const int n=open.top().second; open.pop(); Tread& c=cells[size_t(n)]; if(c.done) continue; c.done=true; if(n==goal) break;
            const int i=n/wide,j=n%wide;
            for(int di=-1;di<=1;di++) for(int dj=-1;dj<=1;dj++) if((di || dj) && i+di>=0 && i+di<=long_ && j+dj>=0 && j+dj<wide) {
                Tread& e=look(i+di,j+dj); if(!e.kind || e.done || std::abs(e.z-c.z)>.56f) continue;
                if(di && dj && (!look(i+di,j).kind || !look(i,j+dj).kind)) continue;          // not across a corner
                const float next=c.cost+float((di && dj?1.414:1.)*(e.kind==1?1.:e.kind==3?1.8:3.5)+std::abs(e.z-c.z)*1.5);
                if(next<e.cost) { e.cost=next; e.back=n; open.push({next,(i+di)*wide+j+dj}); }
            }
        }
        if(cells[size_t(goal)].cost>90.f) return false;
        std::vector<int> line; for(int n=goal;n>=0;n=cells[size_t(n)].back) line.push_back(n);
        std::reverse(line.begin(),line.end());
        // Only the places that count: as far on as one can go in a straight line.
        const auto straight=[&](size_t m,size_t n) {
            double x0,y0,x1,y1; at(line[m]/wide,line[m]%wide,x0,y0); at(line[n]/wide,line[n]%wide,x1,y1); const double d=std::hypot(x1-x0,y1-y0); if(d>4.) return false;
            bool road=false; for(size_t k=m;k<=n;k++) road|=cells[size_t(line[k])].kind==2;
            const int parts=std::max(1,int(std::ceil(d/.4))); double before=cells[size_t(line[m])].z;
            for(int k=1;k<parts;k++) { const double x=x0+(x1-x0)*k/parts,y=y0+(y1-y0)*k/parts,z=Height(x,y); if(std::abs(z-before)>.56 || !Free(x,y,z,.26)) return false; const double deep=Deep(x,y); if(deep>Kerb || (deep>0. && !road)) return false; before=z; }
            return std::abs(double(cells[size_t(line[n])].z)-before)<=.56;
        };
        int last=a;
        for(size_t m=0;m+1<line.size();) {
            size_t next=m+1; for(size_t n=m+2;n<line.size() && n<m+9;n++) if(straight(m,n)) next=n;
            m=next; if(m+1>=line.size()) break;
            double x,y; at(line[m]/wide,line[m]%wide,x,y); const int now=Add(x,y); Tie(last,now); last=now;
        }
        Tie(last,b); return true;
    }

    // The way from one joint to another.
    std::vector<float> cost; std::vector<int> back; std::vector<int> touched;
    std::vector<int> used;                                   // how many go by there: whoever comes later rather takes the street beside it
    std::unordered_map<int,int> load; double busy=0.;                        // and how many have something to do in the same fifty metres
    std::unordered_map<int,double> stayed;                                   // and for how many seconds a day somebody is there
    static int Quarter(double x,double y) { return int(std::floor(x/50.))*4099+int(std::floor(y/50.)); }
    bool Path(int from,int to,double most,std::vector<int>& way)
    {
        way.clear();
        if(from==to) { way.push_back(from); return true; }
        if(cost.size()!=joints.size()) { cost.assign(joints.size(),1e9f); back.assign(joints.size(),-1); used.assign(joints.size(),0); }
        for(int i:touched) cost[size_t(i)]=1e9f;
        touched.clear();
        const Joint& goal=joints[size_t(to)];
        using Item=std::pair<float,int>; std::priority_queue<Item,std::vector<Item>,std::greater<Item>> open;
        cost[size_t(from)]=0.f; touched.push_back(from); back[size_t(from)]=-1; open.push({0.f,from});
        while(!open.empty()) {
            const auto [far,i]=open.top(); open.pop();
            if(i==to) break;
            const Joint& p=joints[size_t(i)];
            if(far-float(std::hypot(p.x-goal.x,p.y-goal.y))>cost[size_t(i)]+.01f) continue;
            if(far>most) return false;
            for(const Way& w:p.ways) {
                const Joint& q=joints[size_t(w.to)];
                const float next=cost[size_t(i)]+w.length*(w.zebra>=0?1.5f:1.f)*(1.f+std::min(1.f,float(used[size_t(w.to)])*.012f))+(q.stairs?1.5f:0.f);
                if(next>=cost[size_t(w.to)]) continue;
                if(cost[size_t(w.to)]>1e8f) touched.push_back(w.to);
                cost[size_t(w.to)]=next; back[size_t(w.to)]=i;
                open.push({next+float(std::hypot(q.x-goal.x,q.y-goal.y)),w.to});
            }
        }
        if(cost[size_t(to)]>1e8f) return false;
        for(int i=to;i>=0;i=back[size_t(i)]) way.push_back(i);
        std::reverse(way.begin(),way.end());
        return true;
    }

    // Every place with the joint it hangs on.
    struct Stop { int spot,joint; };
    std::vector<Stop> stops[size_t(B::Sort::Count)];
    void Gather(int main,size_t mine)
    {
        const auto hang=[&](int i) {
            const B::Spot& s=out.spots[size_t(i)];
            double x=s.x,y=s.y; Before(s,x,y);
            if(std::abs(s.z-Height(x,y))>1.3) { out.lost++; return; }          // a door up in a wall: nobody steps out of that
            int best=-1; double least=11.;
            Around(x,y,11.,[&](int j) { const Joint& q=joints[size_t(j)]; const double d=std::hypot(q.x-x,q.y-y); if(q.part==main && d<least && std::abs(q.z-Height(x,y))<1.6 && Open(q.x,q.y,x,y,.26)) { least=d; best=j; } });
            if(best>=0) stops[size_t(s.sort)].push_back({i,best}); else out.lost++;
        };
        for(size_t i=mine;i<out.spots.size();i++) hang(int(i));
    }
    // Where he stands before he sits down, or before he goes in.
    void Before(const B::Spot& s,double& x,double& y) const
    {
        const double c=std::cos(s.yaw),n=std::sin(s.yaw);
        switch(s.sort) {
        case B::Sort::Home: case B::Sort::Shop: x=s.x+c*1.25; y=s.y+n*1.25; break;
        // From behind. A whole terrace with its tables can be one solid block: then he steps out from between the chairs as far as it takes. (Half of all tables stood empty for ever.)
        case B::Sort::Chair: for(double e:{.62,.9,1.2,1.5,1.8,2.1}) { x=s.x-c*e; y=s.y-n*e; if(Free(x,y,Height(x,y),.28)) return; } x=s.x-c*.62; y=s.y-n*.62; break;
        case B::Sort::Bench: x=s.x+c*.75; y=s.y+n*.75; break;
        default: x=s.x; y=s.y; break;
        }
    }

    // Who has which place, and when.
    std::unordered_map<int,std::vector<std::pair<double,double>>> taken;
    bool Clear(int key,double from,double to) const
    {
        const auto t=taken.find(key); if(t==taken.end()) return true;
        for(const auto& [a,b]:t->second) for(double day:{-B::Day,0.,B::Day}) if(from+day<b+9. && to+day>a-9.) return false;      // whoever sits there past midnight sits there in the morning as well
        return true;
    }
    static int KeyOf(const B::Spot& s,int i) { return s.table>=0?1000000+s.table:i; }
    // And where everybody stands or sits then: two shop windows, two stalls or a bench beside a window can be so close that whoever stands before the one stands in who stands before the other.
    struct Foot { double x,y,from,to; };
    std::unordered_map<long long,std::vector<Foot>> feet;
    static long long Tile(double x,double y,int dx=0,int dy=0) { return static_cast<long long>(std::floor(x)+dx+20000.)*100000+static_cast<long long>(std::floor(y)+dy+20000.); }
    bool Room(const B::Leg& l,int count,double from,double to) const
    {
        for(int m=0;m<count;m++) for(int dx=-1;dx<2;dx++) for(int dy=-1;dy<2;dy++) if(const auto f=feet.find(Tile(l.seat[m].x,l.seat[m].y,dx,dy));f!=feet.end())
            for(const Foot& q:f->second) if(std::hypot(q.x-l.seat[m].x,q.y-l.seat[m].y)<.55) for(double day:{-B::Day,0.,B::Day}) if(from+day<q.to+3. && to+day>q.from-3.) return false;
        return true;
    }

    // To a place, and what he does there; false when it cannot be done.
    bool Go(const B::Group& one,std::vector<B::Leg>& legs,const Stop& s,double stay,B::Does does,double reach,double shift,double& t,int& here,int& there)
    {
        using D=B::Does; using K=B::Kin; std::vector<int>& way=road_;
        const B::Spot& goal=out.spots[size_t(s.spot)]; const int held=KeyOf(goal,s.spot);
        if(does!=D::In) { const double soon=std::fmod(t+std::hypot(goal.x-joints[size_t(here)].x,goal.y-joints[size_t(here)].y)*1.2/one.pace+shift,B::Day); if(!Clear(held,soon,soon+stay)) return false; }
        if(!Path(here,s.joint,reach,way)) return false;
        B::Leg walk; walk.from=t; walk.spot=s.spot; walk.first=int(out.tracks.size());
        walk.runs=one.kin==K::Jogger || (one.kin==K::Kids && dice()<.45);
        walk.over=int(out.crossings.size());
        Draw(there,way,s.spot,walk);
        walk.last=int(out.tracks.size())-1; walk.overs=int(out.crossings.size())-walk.over;
        walk.length=out.tracks.back().run;
        const double pace=walk.runs?std::max(one.pace,one.kin==K::Kids?2.3:0.):one.pace;
        walk.to=t+walk.length/pace+.9;
        const B::Spot& p=out.spots[size_t(s.spot)];
        const int key=KeyOf(p,s.spot);
        const double from=std::fmod(walk.to+shift,B::Day),till=from+stay;
        B::Leg rest; rest.does=does; rest.spot=s.spot; rest.from=walk.to; rest.to=walk.to+stay; Sit(rest,one,s.spot);
        if(does!=D::In && (!Clear(key,from,till) || !Room(rest,one.count,from,till))) { out.tracks.resize(size_t(walk.first)); out.crossings.resize(size_t(walk.over)); return false; }
        if(does!=D::In) { taken[key].push_back({from,till}); for(int m=0;m<one.count;m++) feet[Tile(rest.seat[m].x,rest.seat[m].y)].push_back({rest.seat[m].x,rest.seat[m].y,from,till}); }
        walk.seat[0]=rest.seat[0]; walk.seat[1]=rest.seat[1]; walk.seat[2]=rest.seat[2];
        legs.push_back(walk); legs.push_back(rest); for(int j:way) used[size_t(j)]++; load[Quarter(p.x,p.y)]++; busy++; if(does!=D::In) stayed[Quarter(p.x,p.y)]+=stay*one.count;
        t=rest.to; here=s.joint; there=s.spot; return true;
    }
    // Nothing came of this day: the places he had taken are free again.
    void Undo(const std::vector<B::Leg>& legs,int count)
    {
        for(const B::Leg& l:legs) if(l.does!=B::Does::In && l.does!=B::Does::Walk) for(int m=0;m<count;m++) if(const auto f=feet.find(Tile(l.seat[m].x,l.seat[m].y));f!=feet.end() && !f->second.empty()) f->second.pop_back();
        for(const B::Leg& l:legs) if(l.does!=B::Does::In && l.does!=B::Does::Walk) if(const auto t=taken.find(KeyOf(out.spots[size_t(l.spot)],l.spot));t!=taken.end() && !t->second.empty()) t->second.pop_back();
    }
    // He is one of the people of the town from now on.
    void Settle(B::Group& one,const std::vector<B::Leg>& legs,double shift)
    {
        using K=B::Kin;
        // Everybody lives by the same clock but begins somewhere else: his day is turned.
        one.shift=shift; one.legs=int(out.legs.size()); one.many=int(legs.size()); one.first=int(out.all.size());
        out.legs.insert(out.legs.end(),legs.begin(),legs.end());
        const int id=int(out.groups.size());
        for(int m=0;m<one.count;m++) {
            B::One who; who.group=id; who.nth=m; who.luck=dice();
            const bool woman=dice()<.5;
            who.who=uint8_t(one.kin==K::Kids || (one.kin==K::Child && m==1)?2:one.kin==K::Couple?(int(one.luck>>4)&1)^m:woman?1:0);
            out.all.push_back(who);
        }
        out.groups.push_back(one);
    }
    std::vector<int> road_;

    void Live(size_t mine)
    {
        using S=B::Sort; using D=B::Does; using K=B::Kin;
        std::vector<Stop> doors=stops[size_t(S::Home)];
        for(const Stop& s:stops[size_t(S::Shop)]) if((uint32_t(s.spot)*2654435761u>>16)%5<2) doors.push_back(s);      // somebody lives above the shop as well
        if(doors.size()<2) return;
        const bool city=map.kind==wijk::Kind::New || map.kind==wijk::Kind::Old;
        int net=0; for(int n:size) net=std::max(net,n);      // as many as there are metres to walk
        const int many=std::max(2,int((city?net*.070:std::min(26.,doors.size()*1.4))*world.share));
        // Where it is busy: in the heart, and wherever there is something to sit on or to buy.
        const auto warm=[&](double x,double y) { return std::exp(-((x-map.x)*(x-map.x)+(y-map.y)*(y-map.y))/(map.reach*map.reach*.30)); };
        std::vector<Stop> lures=stops[size_t(S::Square)]; lures.insert(lures.end(),stops[size_t(S::View)].begin(),stops[size_t(S::View)].end());
        for(int g=0,tries=0;g<many && tries<many*6;tries++) {
            Stop home=doors[size_t(dice.Of(int(doors.size())))];
            // Three in ten go out for a square or a lookout first: the one with the fewest people yet, and they live not far from it.
            Stop lure{-1,-1};
            if(!lures.empty() && dice()<.30) {
                double least=1e18; for(const Stop& l:lures) { const B::Spot& p=out.spots[size_t(l.spot)]; const int q=Quarter(p.x,p.y); const auto was=stayed.find(q); const double now=(was==stayed.end()?0.:was->second)+dice(0.,40.); if(now<least) { least=now; lure=l; } }
                const B::Spot& to=out.spots[size_t(lure.spot)]; double near_=330.;
                for(int c=0;c<40;c++) { const Stop& d=doors[size_t(dice.Of(int(doors.size())))]; const B::Spot& p=out.spots[size_t(d.spot)]; const double far=std::hypot(p.x-to.x,p.y-to.y)*dice(.7,1.3); if(far<near_) { near_=far; home=d; } }
                if(near_>=330.) lure.spot=-1;
            }
            const B::Spot door=out.spots[size_t(home.spot)];
            if(city && lure.spot<0 && dice()>.42+.58*warm(door.x,door.y)) continue;
            B::Group one; one.town=town; one.luck=uint32_t(dice()*4294967295.)|1u;
            const double roll=dice();
            one.kin=roll<.27?K::Alone:roll<.50?K::Couple:roll<.68?K::Child:roll<.78?K::Kids:roll<.85?K::Old:roll<.90?K::Jogger:roll<.95?K::Pram:K::Dog;
            one.count=one.kin==K::Couple || one.kin==K::Child?2:one.kin==K::Kids?2+dice.Of(2):1;
            one.pace=one.kin==K::Old?dice(.78,.92):one.kin==K::Jogger?dice(2.3,2.7):one.kin==K::Child?dice(1.02,1.2):one.kin==K::Kids?dice(1.25,1.45):dice(1.15,1.45);
            one.shelter=dice()<.42 && one.kin!=K::Kids && one.kin!=K::Jogger && one.kin!=K::Pram;
            std::vector<B::Leg> legs; const size_t tracks=out.tracks.size(),crossings=out.crossings.size();
            const double shift=dice(0.,B::Day);                     // when his day begins
            double t=dice(12.,60.);
            { B::Leg in; in.does=D::In; in.spot=home.spot; in.to=t; Sit(in,one,home.spot); legs.push_back(in); }
            int here=home.joint,there=home.spot; bool bad=false;
            const auto go=[&](const Stop& s,double stay,D does,double reach) { return Go(one,legs,s,stay,does,reach,shift,t,here,there); };
            for(int k=0;k<40;k++) {
                const Joint& at=joints[size_t(here)];
                const double home_=std::hypot(at.x-door.x,at.y-door.y)*1.45/one.pace+30.;
                if(t+home_+45.>B::Day) break;
                if(k==0 && lure.spot>=0) { go(lure,dice(20.,60.),out.spots[size_t(lure.spot)].sort==S::Square && one.count>1?D::Talk:D::Look,620.); continue; }
                // What next?
                const double r=dice(); S sort=S::Window; D does=D::Look; double stay=dice(6.,15.);
                if(one.kin==K::Jogger) { sort=r<.5?S::Square:S::View; does=D::Stand; stay=dice(3.,7.); }
                else if(r<.20) { sort=S::Shop; does=D::In; stay=dice(9.,34.); }
                else if(r<.42 && one.kin!=K::Pram && one.kin!=K::Dog && one.kin!=K::Kids) { sort=S::Chair; does=one.count>1?D::Chat:D::Sit; stay=dice(110.,280.); }
                else if(r<.53) { sort=S::Bench; does=one.kin==K::Pram || one.kin==K::Dog || one.count>2?D::Look:one.count>1?D::Chat:D::Sit; stay=dice(28.,70.); }
                else if(r<.64) { sort=S::Stall; does=D::Buy; stay=dice(10.,24.); }
                else if(r<.80) { sort=S::Square; does=one.count>1?D::Talk:dice()<.6?D::Ring:D::Stand; stay=dice(18.,48.); }
                else if(r<.87) { sort=S::View; does=D::Look; stay=dice(9.,26.); }
                auto* list=&stops[size_t(sort)];
                if(list->empty()) { sort=S::Window; does=D::Look; list=&stops[size_t(sort)]; if(list->empty()) { sort=S::Shop; does=D::In; list=&stops[size_t(sort)]; } if(list->empty()) list=&stops[size_t(S::Home)]; }
                const double left=(B::Day-t-home_-stay-10.)*one.pace;
                int best=-1; double most=-1e9;
                const bool trip=sort==S::Square || sort==S::View;        // for a square or a view he walks further, and rather to where hardly anybody has been
                for(int c=0,tried=lure.spot>=0?140:trip?36:14;c<tried;c++) {
                    const int n=dice.Of(int(list->size())); const B::Spot& p=out.spots[size_t((*list)[size_t(n)].spot)];
                    const double d=std::hypot(p.x-at.x,p.y-at.y); if(d<9. || d>std::min(trip?460.:260.,left*.40) || (*list)[size_t(n)].spot==there) continue;
                    const double score=(trip?.5:1.1)*warm(p.x,p.y)-std::abs(d-70.)/(trip?260.:110.)+dice(0.,.7)+(trip?.8:p.sort==S::Stall?.4:0.)-(trip?.7:.4)*std::min(2.6,load[Quarter(p.x,p.y)]*double(load.size())/(20.+busy))
                        -(lure.spot>=0 && std::hypot(p.x-out.spots[size_t(lure.spot)].x,p.y-out.spots[size_t(lure.spot)].y)>45.?2.5:0.);        // he stays about there
                    if(score>most) { most=score; best=n; }
                }
                if(best>=0) go((*list)[size_t(best)],stay,does,std::min(trip?620.:420.,left*.62));
            }
            if(legs.size()<3 || !go(home,6.,D::In,1200.) || t>B::Day-3.) bad=true;
            if(!bad) { legs.back().to=B::Day; }
            if(bad) { Undo(legs,one.count); out.tracks.resize(tracks); out.crossings.resize(crossings); continue; }
            Settle(one,legs,shift); g++;
        }
        (void)mine;
    }
    // The streets further out. Whoever lives there stays about his own street: a talk on the corner, a visit to the neighbours, the children who
    // play before the door. One after the other comes to live where one meets the fewest, until there is somebody to be met everywhere.
    void Neighbours(int main,size_t first)
    {
        using S=B::Sort; using D=B::Does; using K=B::Kin;
        const std::vector<Stop>& doors=stops[size_t(S::Home)]; if(doors.size()<2) return;
        const bool city=map.kind==wijk::Kind::New || map.kind==wijk::Kind::Old;
        struct Part { double x=0.,y=0.; int n=0,failed=0; double met=0.; };              // fifty metres of the town; met: how many seconds a day somebody is there
        std::vector<Part> parts; std::unordered_map<int,int> index;
        for(const Joint& j:joints) if(j.part==main) { const auto [at,made]=index.try_emplace(Quarter(j.x,j.y),int(parts.size())); if(made) parts.emplace_back(); Part& q=parts[size_t(at->second)]; q.x+=j.x; q.y+=j.y; q.n++; }
        int metres=0; for(Part& q:parts) { q.x/=q.n; q.y/=q.n; metres+=q.n; if(q.n<4) q.failed=99; }
        const auto part=[&](double x,double y)->Part* { const auto f=index.find(Quarter(x,y)); return f==index.end()?nullptr:&parts[size_t(f->second)]; };
        const auto count=[&](const B::Group& g) {
            for(int k=0;k<g.many;k++) {
                const B::Leg& l=out.legs[size_t(g.legs+k)]; if(l.does==D::In) continue;
                if(l.does!=D::Walk) { if(Part* q=part(l.seat[0].x,l.seat[0].y)) q->met+=(l.to-l.from)*g.count; continue; }
                for(int i=l.first;i<l.last;i++) { const auto &a=out.tracks[size_t(i)],&b=out.tracks[size_t(i+1)]; if(Part* q=part(a.x,a.y)) q->met+=double(b.run-a.run)/std::max(1.,l.length)*(l.to-l.from)*g.count; }
            }
        };
        for(size_t g=first;g<out.groups.size();g++) count(out.groups[g]);
        // A corner of the pavement where one can stand and talk without being in the way.
        std::vector<Stop> about; for(const auto& list:stops) about.insert(about.end(),list.begin(),list.end());
        { std::unordered_map<int,int> has;
        for(int j=0;j<int(joints.size());j++) {
            const Joint& p=joints[size_t(j)]; int& n=has[Quarter(p.x,p.y)]; if(p.part!=main || p.stairs || n>=3 || dice()>.22 || Driven(p.x,p.y)) continue;
            const double turn=dice(0.,2.*Pi);
            for(int k=0;k<8;k++) {
                const double a=turn+k*Pi*.25,x=p.x+std::cos(a)*1.15,y=p.y+std::sin(a)*1.15; bool good=std::abs(Height(x,y)-p.z)<.18 && Free(x,y,p.z,.95) && Open(p.x,p.y,x,y,.26);
                for(int e=0;e<4 && good;e++) good=!Driven(x+std::cos(e*Pi*.5)*.95,y+std::sin(e*Pi*.5)*.95);
                if(!good) continue;
                out.spots.push_back({S::Square,x,y,Height(x,y),dice(-Pi,Pi),0,1.,-1}); about.push_back({int(out.spots.size())-1,j}); n++; break;
            }
        } }
        const double enough=(city?2.6:1.3)*B::Day*std::min(1.,world.share); const int most=int(metres*(city?.10:.05)*world.share);
        std::vector<Stop> mine;
        for(int g=0,tries=0;g<most && tries<most*3;tries++) {
            Part* thin=nullptr; for(Part& q:parts) if(q.failed<4 && q.met<enough && (!thin || q.met+q.failed*200.<thin->met+thin->failed*200.)) thin=&q;
            if(!thin) break;
            const Stop* home=nullptr; double near_=170.; for(const Stop& d:doors) { const B::Spot& p=out.spots[size_t(d.spot)]; const double far=std::hypot(p.x-thin->x,p.y-thin->y)*dice(.6,1.4); if(far<near_) { near_=far; home=&d; } }
            if(!home) { thin->failed=99; continue; }
            const B::Spot door=out.spots[size_t(home->spot)];
            B::Group one; one.town=town; one.luck=uint32_t(dice()*4294967295.)|1u;
            const double roll=dice();
            one.kin=roll<.18?K::Alone:roll<.36?K::Couple:roll<.52?K::Child:roll<.74?K::Kids:roll<.86?K::Old:roll<.88?K::Jogger:roll<.92?K::Pram:K::Dog;
            one.count=one.kin==K::Couple || one.kin==K::Child?2:one.kin==K::Kids?2+dice.Of(2):1;
            one.pace=one.kin==K::Old?dice(.78,.92):one.kin==K::Jogger?dice(2.3,2.7):one.kin==K::Child?dice(1.02,1.2):one.kin==K::Kids?dice(1.25,1.45):dice(1.05,1.35);
            one.shelter=dice()<.42 && one.kin!=K::Kids && one.kin!=K::Jogger && one.kin!=K::Pram;
            mine.clear(); for(const Stop& a:about) { const B::Spot& p=out.spots[size_t(a.spot)]; if(a.spot!=home->spot && std::hypot(p.x-door.x,p.y-door.y)<190.) mine.push_back(a); }
            const size_t tracks=out.tracks.size(),crossings=out.crossings.size(); std::vector<B::Leg> legs; const double shift=dice(0.,B::Day); double t=dice(6.,26.);
            { B::Leg in; in.does=D::In; in.spot=home->spot; in.to=t; Sit(in,one,home->spot); legs.push_back(in); }
            int here=home->joint,there=home->spot,out_=0;
            for(int k=0;k<30 && !mine.empty();k++) {
                const Joint& at=joints[size_t(here)]; const double home_=std::hypot(at.x-door.x,at.y-door.y)*1.45/one.pace+30.; if(t+home_+45.>B::Day) break;
                int best=-1; double top=-1e9;
                for(int c=0;c<30;c++) {
                    const int n=dice.Of(int(mine.size())); const B::Spot& p=out.spots[size_t(mine[size_t(n)].spot)]; if(mine[size_t(n)].spot==there) continue;
                    const double d=std::hypot(p.x-at.x,p.y-at.y); if(d<9.) continue;
                    const Part* q=part(p.x,p.y); const bool in=p.sort==S::Home || p.sort==S::Shop;
                    const double score=dice(0.,.6)-1.6*std::min(1.6,(q?q->met:enough)/enough)-std::abs(d-55.)/150.-(in?.5:0.)-(k==0?std::hypot(p.x-thin->x,p.y-thin->y)/60.:0.);
                    if(score>top) { top=score; best=n; }
                }
                if(best<0) continue;
                const Stop to=mine[size_t(best)]; const S sort=out.spots[size_t(to.spot)].sort; D does=D::Look; double stay=dice(8.,20.);
                switch(sort) {
                case S::Home: does=D::In; stay=dice(10.,30.); break;
                case S::Shop: does=D::In; stay=dice(9.,34.); break;
                case S::Chair: if(one.kin==K::Pram || one.kin==K::Dog || one.kin==K::Kids || one.kin==K::Jogger) continue; does=one.count>1?D::Chat:D::Sit; stay=dice(110.,280.); break;
                case S::Bench: does=one.kin==K::Pram || one.kin==K::Dog || one.kin==K::Jogger || one.count>2?D::Look:one.count>1?D::Chat:D::Sit; stay=does==D::Look?dice(8.,20.):dice(30.,80.); break;
                case S::Stall: does=D::Buy; stay=dice(10.,24.); break;
                case S::Square: does=one.count>1?D::Talk:one.kin==K::Jogger?D::Stand:dice()<.5?D::Ring:D::Stand; stay=one.kin==K::Kids?dice(40.,95.):one.count>1?dice(25.,60.):dice(8.,24.); break;
                default: break;
                }
                if(Go(one,legs,to,stay,does,360.,shift,t,here,there)) out_++;
            }
            if(!out_ || !Go(one,legs,*home,6.,D::In,900.,shift,t,here,there) || t>B::Day-3.) { Undo(legs,one.count); out.tracks.resize(tracks); out.crossings.resize(crossings); thin->failed++; continue; }
            legs.back().to=B::Day; const double was=thin->met; Settle(one,legs,shift); count(out.groups.back()); g++; if(thin->met<was+60.) thin->failed++;
        }
    }
    // The terraces. Whoever lives nearby has an afternoon off: a long while at one table, a little walk, and a long while at the next. One after the
    // other sits down where it is emptiest, until about half of all tables have somebody at them at any moment.
    void Guests()
    {
        using S=B::Sort; using D=B::Does; using K=B::Kin;
        std::vector<Stop> doors=stops[size_t(S::Home)]; for(const Stop& s:stops[size_t(S::Shop)]) if((uint32_t(s.spot)*2654435761u>>16)%5<2) doors.push_back(s);
        struct Table { Stop chair; double sat=0.; int failed=0; }; std::vector<Table> tables; std::unordered_map<int,int> index;
        for(const Stop& s:stops[size_t(S::Chair)]) { const int key=KeyOf(out.spots[size_t(s.spot)],s.spot); if(index.try_emplace(key,int(tables.size())).second) tables.push_back({s,0.,0}); }
        if(doors.empty() || tables.empty()) return;
        const auto count=[&] { for(const auto& [key,n]:index) { double sum=0.; if(const auto t=taken.find(key);t!=taken.end()) for(const auto& [from,till]:t->second) sum+=till-from; tables[size_t(n)].sat=sum; } };
        const double enough=.52*B::Day*std::min(1.,world.share); count();
        for(int tries=0;tries<int(tables.size())*3;tries++) {
            Table* first=nullptr; for(Table& t:tables) if(t.failed<3 && t.sat<enough && (!first || t.sat+t.failed*90.<first->sat+first->failed*90.)) first=&t;
            if(!first) break;
            const B::Spot goal=out.spots[size_t(first->chair.spot)];
            const Stop* home=nullptr; double near_=260.; for(const Stop& d:doors) { const B::Spot& p=out.spots[size_t(d.spot)]; const double far=std::hypot(p.x-goal.x,p.y-goal.y)*dice(.6,1.4); if(far<near_) { near_=far; home=&d; } }
            if(!home) { first->failed=9; continue; }
            const B::Spot door=out.spots[size_t(home->spot)];
            B::Group one; one.town=town; one.luck=uint32_t(dice()*4294967295.)|1u;
            const double roll=dice(); one.kin=roll<.56?K::Couple:roll<.78?K::Child:roll<.90?K::Alone:K::Old; one.count=one.kin==K::Couple || one.kin==K::Child?2:1;
            one.pace=one.kin==K::Old?dice(.78,.92):one.kin==K::Child?dice(1.02,1.2):dice(1.1,1.35); one.shelter=dice()<.42;
            const size_t tracks=out.tracks.size(),crossings=out.crossings.size(); std::vector<B::Leg> legs; const double shift=dice(0.,B::Day); double t=dice(6.,20.);
            { B::Leg in; in.does=D::In; in.spot=home->spot; in.to=t; Sit(in,one,home->spot); legs.push_back(in); }
            int here=home->joint,there=home->spot,sat=0; std::vector<int> keys;
            for(int k=0;k<9;k++) {
                const Joint& at=joints[size_t(here)]; const Table* next=k?nullptr:first; double least=1e18;
                if(k) for(const Table& e:tables) {
                    const B::Spot& p=out.spots[size_t(e.chair.spot)]; const double d=std::hypot(p.x-at.x,p.y-at.y); if(d>190. || std::hypot(p.x-door.x,p.y-door.y)>300. || std::find(keys.begin(),keys.end(),p.table)!=keys.end()) continue;
                    const double now=e.sat+d*1.2+dice(0.,160.); if(e.sat<enough*1.15 && now<least) { least=now; next=&e; }
                }
                if(!next) break;
                const B::Spot& p=out.spots[size_t(next->chair.spot)]; keys.push_back(p.table);
                const double go=std::hypot(p.x-at.x,p.y-at.y)*1.45/one.pace, after=std::hypot(p.x-door.x,p.y-door.y)*1.45/one.pace+40., room=B::Day-t-go-after; if(room<70.) break;
                if(Go(one,legs,next->chair,std::min(room,dice(150.,270.)),one.count>1?D::Chat:D::Sit,420.,shift,t,here,there)) sat++;
            }
            if(!sat || !Go(one,legs,*home,6.,D::In,900.,shift,t,here,there) || t>B::Day-3.) { Undo(legs,one.count); out.tracks.resize(tracks); out.crossings.resize(crossings); first->failed++; continue; }
            const double was=first->sat; legs.back().to=B::Day; Settle(one,legs,shift); count(); if(first->sat<was+60.) first->failed++;
        }
    }
    // The streets he drives through. A town is as busy as what one sees of it from the road, and most people go through the lanes behind the houses:
    // so whoever lives nearby strolls up and down the pavement of a street with traffic, looks at the windows, meets somebody, and comes back along
    // it. One after the other goes where there is the least to see. Now and then over to the other side; not often, for the cars wait for them.
    void Strollers(int main)
    {
        using S=B::Sort; using D=B::Does; using K=B::Kin;
        if(map.kind!=wijk::Kind::New && map.kind!=wijk::Kind::Old) return;
        std::vector<Stop> doors=stops[size_t(S::Home)]; for(const Stop& s:stops[size_t(S::Shop)]) if((uint32_t(s.spot)*2654435761u>>16)%5<2) doors.push_back(s);
        if(doors.empty()) return;
        struct Bit { int street; double s,enough,met=0.; int failed=0; };         // twenty metres of a street, both pavements; met: seconds a day somebody is there
        constexpr double Long=20.; std::vector<Bit> bits; std::unordered_map<int64_t,int> index; double metres=0.;
        const auto square=[](double x,double y) { return (int64_t(std::floor(x*.5))<<32)^int64_t(uint32_t(int32_t(std::floor(y*.5)))); };
        for(size_t k=0;k<map.streets.size();k++) {
            const Street& r=map.streets[k]; if(r.way==wijk::Way::Walk || r.calm || r.steps || r.Length()<Long) continue;
            const double busy_=(r.way==wijk::Way::Boulevard?.22:r.way==wijk::Way::Avenue?.17:.10)*Long*B::Day*std::min(1.,world.share);
            const int first=int(bits.size()),n=int(r.Length()/Long); metres+=r.Length(); for(int i=0;i<n;i++) bits.push_back({int(k),(i+.5)*Long,busy_});
            for(double q=.5;q<r.Length();q+=.9) { const Waypoint w=r.At(q); const double c=std::cos(r.Yaw(q)),e=std::sin(r.Yaw(q)); for(double off=r.half-.6;off<r.half+r.walk+2.4;off+=.9) for(int side:{-1,1}) index.try_emplace(square(w.x-e*off*side,w.y+c*off*side),first+std::min(n-1,int(q/Long))); }
        }
        if(bits.empty()) return;
        const auto bit=[&](double x,double y) { const auto f=index.find(square(x,y)); return f==index.end()?-1:f->second; };
        // Only so many figures can be about at once (HouseBurgers): where the squares are full already nobody else comes.
        constexpr double Wide=40.,Full=430.; std::unordered_map<int64_t,double> crowd;
        const auto field=[](double x,double y) { return (int64_t(std::floor(x/Wide))<<32)^int64_t(uint32_t(int32_t(std::floor(y/Wide)))); };
        const auto round=[&](double x,double y) { double sum=0.; for(int a=-4;a<=4;a++) for(int b=-4;b<=4;b++) if(const auto f=crowd.find(field(x+a*Wide,y+b*Wide));f!=crowd.end()) sum+=f->second; return sum/B::Day; };
        const auto count=[&](const B::Group& g) {
            for(int k=0;k<g.many;k++) {
                const B::Leg& l=out.legs[size_t(g.legs+k)]; if(l.does==D::In) continue;
                if(l.does!=D::Walk) crowd[field(l.seat[0].x,l.seat[0].y)]+=(l.to-l.from)*g.count;
                else if(l.last>l.first) { const auto &u=out.tracks[size_t(l.first)],&m=out.tracks[size_t((l.first+l.last)/2)],&v=out.tracks[size_t(l.last)]; for(const auto* w:{&u,&m,&v}) crowd[field(w->x,w->y)]+=(l.to-l.from)*g.count/3.; }
                if(l.does!=D::Walk) { if(const int b=bit(l.seat[0].x,l.seat[0].y);b>=0) bits[size_t(b)].met+=(l.to-l.from)*g.count; continue; }
                for(int i=l.first;i<l.last;i++) { const auto &u=out.tracks[size_t(i)],&v=out.tracks[size_t(i+1)]; if(const int b=bit((u.x+v.x)*.5,(u.y+v.y)*.5);b>=0) bits[size_t(b)].met+=double(v.run-u.run)/std::max(1.,l.length)*(l.to-l.from)*g.count; }
            }
        };
        for(const B::Group& g:out.groups) if(g.town==town) count(g);
        // Where he turns round: a shop window, a corner where people talk, and otherwise a place of his own against the houses.
        struct Post { double s; int side; Stop stop; }; std::vector<std::vector<Post>> posts(map.streets.size()); std::unordered_map<int,int> has;
        const auto post=[&](const Stop& stop,double x,double y,int most) {
            const int b=bit(x,y); if(b<0) return false;
            const Bit& q=bits[size_t(b)]; const Street& r=map.streets[size_t(q.street)]; const Waypoint w=r.At(q.s); const double c=std::cos(r.Yaw(q.s)),e=std::sin(r.Yaw(q.s));
            const int side=(y-w.y)*c-(x-w.x)*e>0.?1:-1; int& n=has[b*2+(side>0)]; if(n>=most) return false;
            n++; posts[size_t(q.street)].push_back({std::clamp(q.s+(x-w.x)*c+(y-w.y)*e,0.,r.Length()),side,stop}); return true;
        };
        for(S sort:{S::Window,S::Square}) for(const Stop& s:stops[size_t(sort)]) post(s,out.spots[size_t(s.spot)].x,out.spots[size_t(s.spot)].y,4);
        // Never where somebody stands, sits or sells something already.
        std::unordered_map<int64_t,std::vector<std::array<double,2>>> stands; constexpr double Apart=2.8; const auto spot3=[](double x,double y) { return (int64_t(std::floor(x/Apart))<<32)^int64_t(uint32_t(int32_t(std::floor(y/Apart)))); };
        const auto lonely=[&](double x,double y) { for(int a=-1;a<=1;a++) for(int b=-1;b<=1;b++) if(const auto f=stands.find(spot3(x+a*Apart,y+b*Apart));f!=stands.end()) for(const auto& q:f->second) if(std::hypot(q[0]-x,q[1]-y)<Apart) return false; return true; };
        for(const B::Spot& q:out.spots) if(q.sort!=S::Home && q.sort!=S::Shop) stands[spot3(q.x,q.y)].push_back({q.x,q.y});
        for(int j=0;j<int(joints.size());j++) {
            const Joint& p=joints[size_t(j)]; if(p.part!=main || p.stairs || bit(p.x,p.y)<0 || Driven(p.x,p.y)) continue;
            const double turn=dice(0.,2.*Pi);
            for(int k=0;k<8;k++) {
                const double a=turn+k*Pi*.25,x=p.x+std::cos(a)*.85,y=p.y+std::sin(a)*.85; bool good=std::abs(Height(x,y)-p.z)<.18 && Free(x,y,p.z,.5) && Open(p.x,p.y,x,y,.26);
                for(int e=0;e<4 && good;e++) good=!Driven(x+std::cos(e*Pi*.5)*.6,y+std::sin(e*Pi*.5)*.6);
                if(!good) continue;
                if(lonely(x,y) && post({int(out.spots.size()),j},x,y,4)) { stands[spot3(x,y)].push_back({x,y}); out.spots.push_back({S::Square,x,y,Height(x,y),std::atan2(p.y-y,p.x-x),0,1.,-1}); }
                break;
            }
        }
        const int most=int(metres*.13*world.share);
        for(int g=0,tries=0;g<most && tries<most*2;tries++) {
            Bit* thin=nullptr; double least=1.; for(Bit& q:bits) if(q.failed<4) if(const double now=q.met/q.enough+q.failed*.12;now<least) { least=now; thin=&q; }
            if(!thin) break;
            const Street& r=map.streets[size_t(thin->street)]; const auto& mine=posts[size_t(thin->street)]; const Waypoint heart=r.At(thin->s);
            if(round(heart.x,heart.y)>Full) { thin->failed=99; continue; }
            const Stop* home=nullptr; double near_=300.; for(const Stop& d:doors) { const B::Spot& p=out.spots[size_t(d.spot)]; const double far=std::hypot(p.x-heart.x,p.y-heart.y)*dice(.5,1.5); if(far<near_) { near_=far; home=&d; } }
            if(!home || mine.size()<2) { thin->failed=99; continue; }
            const B::Spot door=out.spots[size_t(home->spot)];
            B::Group one; one.town=town; one.luck=uint32_t(dice()*4294967295.)|1u;
            const double roll=dice(); one.kin=roll<.22?K::Alone:roll<.48?K::Couple:roll<.66?K::Child:roll<.75?K::Kids:roll<.83?K::Old:roll<.86?K::Jogger:roll<.92?K::Pram:K::Dog;
            one.count=one.kin==K::Couple || one.kin==K::Child?2:one.kin==K::Kids?2+dice.Of(2):1;
            one.pace=one.kin==K::Old?dice(.78,.92):one.kin==K::Jogger?dice(2.3,2.7):one.kin==K::Child?dice(1.02,1.2):one.kin==K::Kids?dice(1.25,1.45):dice(1.1,1.4);
            one.shelter=dice()<.42 && one.kin!=K::Kids && one.kin!=K::Jogger && one.kin!=K::Pram;
            const size_t tracks=out.tracks.size(),crossings=out.crossings.size(); std::vector<B::Leg> legs; const double shift=dice(0.,B::Day); double t=dice(5.,20.);
            { B::Leg in; in.does=D::In; in.spot=home->spot; in.to=t; Sit(in,one,home->spot); legs.push_back(in); }
            int here=home->joint,there=home->spot,far_=0,side=dice()<.5?-1:1,way=dice()<.5?-1:1;
            for(int k=0,missed=0;k<40 && missed<8;k++) {
                const Joint& at=joints[size_t(here)]; const double home_=std::hypot(at.x-door.x,at.y-door.y)*1.45/one.pace+30.; if(t+home_+60.>B::Day) break;
                if(dice()<.10) side=-side;
                const double want=std::clamp(thin->s+way*dice(35.,110.),0.,r.Length()); const Post* to=nullptr; double best=60.;
                for(const Post& q:mine) if(q.stop.spot!=there) { const double off=std::abs(q.s-want)+(q.side==side?0.:40.)+dice(0.,16.); if(off<best) { best=off; to=&q; } }
                if(!to) { way=-way; missed++; continue; }
                const bool window=out.spots[size_t(to->stop.spot)].sort==S::Window;
                const D does=one.kin==K::Jogger?D::Stand:window?D::Look:one.count>1?D::Talk:dice()<.5?D::Ring:D::Look; const double stay=one.kin==K::Jogger?dice(1.5,3.):one.count>1 && !window?dice(6.,18.):dice(3.,10.);
                if(Go(one,legs,to->stop,stay,does,520.,shift,t,here,there)) { far_++; side=to->side; way=-way; } else missed++;
            }
            if(far_<2 || !Go(one,legs,*home,6.,D::In,1000.,shift,t,here,there) || t>B::Day-3.) { Undo(legs,one.count); out.tracks.resize(tracks); out.crossings.resize(crossings); thin->failed++; continue; }
            legs.back().to=B::Day; const double was=thin->met; Settle(one,legs,shift); count(out.groups.back()); g++; if(thin->met<was+30.) thin->failed++;
        }
    }
    // His own seat, or where he stands, for each of them.
    void Sit(B::Leg& l,const B::Group& g,int spot)
    {
        using S=B::Sort;
        const B::Spot& s=out.spots[size_t(spot)];
        const double c=std::cos(s.yaw),n=std::sin(s.yaw);
        for(int m=0;m<g.count;m++) {
            double x=s.x,y=s.y,yaw=s.yaw,z=s.z;
            const double aside=g.count<2?0.:(m-(g.count-1)*.5);
            switch(s.sort) {
            case S::Home: case S::Shop: x-=c*1.1; y-=n*1.1; break;
            case S::Window: x-=-n*aside*.85; y-=c*aside*.85; break;
            case S::Stall: case S::View: x+=-n*aside*.8; y+=c*aside*.8; break;
            case S::Bench: if(l.does==B::Does::Look) { x+=c*.9-n*aside*.8; y+=n*.9+c*aside*.8; yaw+=Pi*.86; } else { const double e=g.count<2?((g.luck>>7)&1?.48:-.48):aside*.96; x+=-n*e; y+=c*e; } break;
            case S::Square: if(g.count>1) { const double a=s.yaw+m*2.*Pi/g.count; const double r=g.count>2?.72:.62; x+=std::cos(a)*r; y+=std::sin(a)*r; yaw=a+Pi; } break;
            case S::Chair: {
                // The others take the chairs next to his: to the one across he would have to walk through the table.
                const int want=(s.id&~3)|((s.id+(m==0?0:m==1?1:3))&3);
                for(int k=std::max(0,spot-3);k<std::min(int(out.spots.size()),spot+4);k++) if(out.spots[size_t(k)].table==s.table && out.spots[size_t(k)].id==want) { const B::Spot& o=out.spots[size_t(k)]; x=o.x; y=o.y; z=o.z; yaw=o.yaw; }
                break; }
            default: break;
            }
            B::Seat& q=l.seat[m]; q={float(x),float(y),float(z),float(yaw),float(x),float(y)};
            if(s.sort==S::Chair) { q.ax=float(x-std::cos(yaw)*.62); q.ay=float(y-std::sin(yaw)*.62); }
            if(s.sort==S::Bench && l.does!=B::Does::Look) { q.ax=float(x+c*.7); q.ay=float(y+n*.7); }
        }
    }
    // The line he walks, from the place where he is to the next one.
    void Draw(int from,const std::vector<int>& way,int to,B::Leg& l)
    {
        const auto put=[&](double x,double y,double z,int joint) {
            float run=0.f;
            if(int(out.tracks.size())>l.first) { const auto& p=out.tracks.back(); const float d=float(std::hypot(x-p.x,y-p.y)); if(d<.05f) return; run=p.run+d; }
            out.tracks.push_back({float(x),float(y),float(z),run,float(joint+1),0.f});
        };
        const auto end=[&](int spot,bool begin) {
            const B::Spot& s=out.spots[size_t(spot)]; const double c=std::cos(s.yaw),n=std::sin(s.yaw);
            double x,y; Before(s,x,y);
            const bool door=s.sort==B::Sort::Home || s.sort==B::Sort::Shop;
            const bool chair=s.sort==B::Sort::Chair; const auto behind=[&] { put(s.x-c*.62,s.y-n*.62,s.z,-1); };
            if(begin && chair) behind();
            if(begin && door) { put(s.x-c*1.1,s.y-n*1.1,s.z,-1); put(s.x-c*.2,s.y-n*.2,s.z,-1); put(s.x+c*.35,s.y+n*.35,s.z,-1); }
            put(x,y,Height(x,y),-1);
            if(!begin && chair) behind();
            if(!begin && door) { put(s.x+c*.35,s.y+n*.35,s.z,-1); put(s.x-c*.2,s.y-n*.2,s.z,-1); put(s.x-c*1.1,s.y-n*1.1,s.z,-1); }
        };
        end(from,true);
        // Not back to a joint that lies behind him, and at the end not past the place.
        double ax,ay,bx,by; Before(out.spots[size_t(from)],ax,ay); Before(out.spots[size_t(to)],bx,by);
        const auto turns=[&](double x,double y,int near_,int next) {
            const Joint &p=joints[size_t(near_)],&q=joints[size_t(next)];
            if((p.x-x)*(q.x-p.x)+(p.y-y)*(q.y-p.y)>.2*std::hypot(p.x-x,p.y-y)*std::hypot(q.x-p.x,q.y-p.y)) return false;
            for(const Way& w:p.ways) if(w.to==next && w.zebra>=0) return false;
            return Open(x,y,q.x,q.y,.28);
        };
        size_t begin_=0,end_=way.size();
        if(end_>1 && turns(ax,ay,way[0],way[1])) begin_=1;
        if(end_-begin_>1 && turns(bx,by,way[end_-1],way[end_-2])) end_--;
        for(size_t k=begin_;k<end_;k++) {
            const Joint& q=joints[size_t(way[k])];
            if(k>begin_) for(const Way& w:joints[size_t(way[k-1])].ways) if(w.to==way[k] && w.zebra>=0) {
                const float a=out.tracks.back().run;
                out.crossings.push_back({w.zebra,a,a+w.length});
            }
            put(q.x,q.y,q.z,way[k]);
        }
        end(to,false);
        // How far he can go aside: for whoever comes towards him. Beside his own front door and his chair not at all.
        for(int i=l.first;i<int(out.tracks.size());i++) {
            auto& p=out.tracks[size_t(i)]; const int j=int(p.left)-1; p.left=p.right=0.f; if(j<0) continue;
            const auto& a=out.tracks[size_t(std::max(l.first,i-1))]; const auto& b=out.tracks[size_t(std::min(int(out.tracks.size())-1,i+1))];
            const double turn=std::atan2(b.y-a.y,b.x-a.x); p.right=Room(j,turn+Pi*.5); p.left=Room(j,turn-Pi*.5);
        }
    }
    float Room(int joint,double turn)
    {
        const int k=int(std::floor(turn/(Pi*.25)+.5))&7; float& room=joints[size_t(joint)].room[k]; if(room>=0.f) return room;
        const Joint& p=joints[size_t(joint)]; const double c=std::cos(k*Pi*.25),n=std::sin(k*Pi*.25); const bool road=Driven(p.x,p.y); room=0.f;
        for(double e:{.35,.7,1.05}) { const double x=p.x+c*e,y=p.y+n*e; if(!Free(x,y,p.z,.30) || Driven(x,y)!=road || std::abs(Height(x,y)-p.z)>.3) break; room=float(e); }
        return room;
    }
    void All()
    {
        const size_t mine=out.spots.size();
        for(const B::Spot& s:world.spots) if(s.x>map.x0-30. && s.x<map.x1+30. && s.y>map.y0-30. && s.y<map.y1+30. && TownAt(s.x,s.y)==town) {
            out.spots.push_back(s); if(s.sort==B::Sort::Home || s.sort==B::Sort::Shop) continue;
            out.spots.back().z=std::abs(Height(s.x,s.y)-s.z)<.6?s.z:Height(s.x,s.y);
        }
        const double t0=Now(); Pavements(); Corners(); Lanes(); const double t1=Now();
        const int main=Weave(); const double t2=Now();
        out.nodes+=int(joints.size());
        if(world.draw) for(int a=0;a<int(joints.size());a++) for(const Way& w:joints[size_t(a)].ways) if(w.to>a) { const Joint &p=joints[size_t(a)],&q=joints[size_t(w.to)]; out.web.push_back({float(p.x),float(p.y),float(q.x),float(q.y),p.part==main?-1:p.part,w.zebra>=0}); }
        if(main<0) return;
        Gather(main,mine); const double t3=Now();
        const size_t groups=out.groups.size(); Live(mine); Neighbours(main,groups); Guests(); if(world.stroll) Strollers(main); out.took[0]+=t1-t0; out.took[1]+=t2-t1; out.took[2]+=t3-t2; out.took[3]+=Now()-t3;
    }
};
}

std::shared_ptr<Burgers::Plan> Burgers::Make(const World& world)
{
    const auto begin=std::chrono::steady_clock::now();
    auto plan=std::make_shared<Plan>();
    for(int town=0;town<wijk::Towns();town++) Planner(world,*plan,town).All();
    plan->seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-begin).count();
    return plan;
}
}
