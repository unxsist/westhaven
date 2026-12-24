#include "IslandTraffic.h"
#include "IslandBruggen.h"
#include "IslandCityPlan.h"
#include "IslandShape.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

namespace island
{
namespace
{
constexpr double TwoPi=6.283185307179586;
constexpr double Boulevard=-90.;
// The road under a car: on a street that goes over another one it is the deck, when the car is up there.
double Under(double x,double y,double z)
{
    double lift=0.;
    return wijk::Over(x,y,lift) && z>Ground+lift-1.5?Ground+lift:shape::Below(x,y,z,Surface(x,y));       // and under a bridge or in a tunnel it is the road there
}
double Cycle(double x,double period) { return x-period*std::floor(x/period); }
double SquareOf(double x) { return x*x; }
double Smooth(double t)
{
    t=std::clamp(t,0.,1.);
    return t*t*(3.-2.*t);
}
constexpr double BackTime=2.8;   // seconds to steer back into the lane after a crash
constexpr double JoinReach=34.;  // roads that come this close to each other share a junction
constexpr double Berth(Body type) { return type==Body::Bus?11.8:type==Body::Van?8.2:7.1; }   // what a car needs in a queue
constexpr double Elbow=2.4;      // straight lanes closer than this cannot be used side by side
constexpr double Aside=9.;      // this far before a blocked crossing he stops, to change lanes there

// The middle of a road as evenly spaced points.
struct Centreline {
    std::vector<Waypoint> p;
    double length=0.,step=1.;
    double x0=1e9,x1=-1e9,y0=1e9,y1=-1e9;
    bool straight=false;
    Waypoint On(double s) const {
        const double u=std::clamp(s/step,0.,double(p.size()-1));
        const size_t k=std::min(size_t(u),p.size()-2);
        const double t=u-double(k);
        const Waypoint &a=p[k],&b=p[k+1];
        return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t};
    }
    double Heading(double s) const {
        const Waypoint a=On(std::max(0.,s-1.2)),b=On(std::min(length,s+1.2));
        return std::atan2(b.y-a.y,b.x-a.x);
    }
};
double Span(const Waypoint& a,const Waypoint& b) { return std::hypot(b.x-a.x,b.y-a.y); }
double ChainLength(const std::vector<Waypoint>& line)
{
    double sum=0.;
    for(size_t k=1;k<line.size();k++) sum+=Span(line[k-1],line[k]);
    return sum;
}
// The same line with `pieces` equal steps.
std::vector<Waypoint> Evenly(const std::vector<Waypoint>& line,int pieces)
{
    const double length=ChainLength(line);
    std::vector<Waypoint> out;
    out.reserve(size_t(pieces)+1);
    size_t k=0;
    double gone=0.,part=Span(line[0],line[1]);
    for(int i=0;i<pieces;i++) {
        const double s=length*i/pieces;
        while(k+2<line.size() && gone+part<s) { gone+=part; ++k; part=Span(line[k],line[k+1]); }
        const double t=std::clamp((s-gone)/std::max(1e-9,part),0.,1.);
        const Waypoint &a=line[k],&b=line[k+1];
        out.push_back({a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t});
    }
    out.push_back(line.back());
    return out;
}
Centreline Drawn(const RoadPlan& plan)
{
    Centreline t;
    const double length=ChainLength(plan.line);
    if(plan.line.size()==2 && plan.rise==RoadPlan::Flat) {
        t.p=plan.line;
        t.straight=true;
    } else {
        // Points first close together, then averaged with their neighbours: a sharp corner
        // becomes a bend that begins and ends gently, and a smooth road stays where it is.
        constexpr double Fine=2.5;
        auto line=Evenly(plan.line,std::max(4,int(std::ceil(length/Fine))));
        for(int pass=int(std::lround(2.*SquareOf(plan.soft/Fine)));pass>0;--pass) {
            Waypoint last=line[0];
            for(size_t k=1;k+1<line.size();k++) {
                const Waypoint here=line[k],&next=line[k+1];
                line[k]={(last.x+2.*here.x+next.x)*.25,(last.y+2.*here.y+next.y)*.25,(last.z+2.*here.z+next.z)*.25};
                last=here;
            }
        }
        t.p=Evenly(line,std::max(4,int(std::ceil(ChainLength(line)/Fine))));
    }
    t.length=ChainLength(t.p);
    t.step=t.length/double(t.p.size()-1);
    for(const Waypoint& q:t.p) {
        t.x0=std::min(t.x0,q.x); t.x1=std::max(t.x1,q.x);
        t.y0=std::min(t.y0,q.y); t.y1=std::max(t.y1,q.y);
    }
    return t;
}
// How far the asphalt lies above the ground it was laid on, in IslandWorld.cpp. The wheels of the
// models stand five centimetres up, enough for the streets: this is what the thicker roads add.
double Crust(const RoadPlan& plan)
{
    return plan.crust>=0.?plan.crust:plan.rise==RoadPlan::Laid?.075:plan.rise!=RoadPlan::Land?0.:plan.half<6.?.075:plan.rank==2?.115:0.;
}
// Calls `meet(s,r)` for every place where two roads cross or touch.
template<class Meet> void Crossings(const Centreline& a,const Centreline& b,Meet&& meet)
{
    constexpr double Slack=1.;
    if(a.x0>b.x1+Slack || b.x0>a.x1+Slack || a.y0>b.y1+Slack || b.y0>a.y1+Slack) return;
    for(size_t i=0;i+1<a.p.size();i++) {
        const Waypoint &p=a.p[i],&q=a.p[i+1];
        const double px=std::min(p.x,q.x)-Slack,qx=std::max(p.x,q.x)+Slack,py=std::min(p.y,q.y)-Slack,qy=std::max(p.y,q.y)+Slack;
        if(px>b.x1 || qx<b.x0 || py>b.y1 || qy<b.y0) continue;
        for(size_t j=0;j+1<b.p.size();j++) {
            const Waypoint &u=b.p[j],&w=b.p[j+1];
            if(std::max(u.x,w.x)<px || std::min(u.x,w.x)>qx || std::max(u.y,w.y)<py || std::min(u.y,w.y)>qy) continue;
            const double ax=q.x-p.x,ay=q.y-p.y,bx=w.x-u.x,by=w.y-u.y,det=ax*by-ay*bx;
            if(std::abs(det)<1e-6) continue;
            const double s=((u.x-p.x)*by-(u.y-p.y)*bx)/det,r=((u.x-p.x)*ay-(u.y-p.y)*ax)/det;
            const double es=i==0 || i+2==a.p.size()?Slack/a.step:1e-9,er=j==0 || j+2==b.p.size()?Slack/b.step:1e-9;
            if(s<-es || s>1.+es || r<-er || r>1.+er) continue;
            meet(std::clamp((double(i)+s)*a.step,0.,a.length),std::clamp((double(j)+r)*b.step,0.,b.length));
        }
    }
}
// Seconds to cover a distance, pulling up gently to a speed.
double TimeFor(double distance,double v,double top)
{
    if(distance<=0.) return 0.;
    constexpr double Pull=1.7;
    top=std::max(top,1.5);
    if(v>=top) return distance/std::max(1.,.5*(v+top));
    const double reach=(top*top-v*v)/(2.*Pull);
    if(distance<=reach) return (std::sqrt(v*v+2.*Pull*distance)-v)/Pull;
    return (top-v)/Pull+(distance-reach)/top;
}
}

double RoadNetwork::HalfLength(Body type)
{
    return type==Body::Bus?4.7:type==Body::Van?2.9:2.33;
}
double RoadNetwork::HalfWidth(Body type)
{
    return type==Body::Bus?1.25:type==Body::Van?1.02:.94;
}

Signal TrafficLight(double x,double y,bool eastWest,double clock)
{
    // At boulevard speed a wave of greens advances by one block in six seconds.
    // Along the boulevards of the towns the plan says how late each of them runs (wijk::Beat).
    const double beat=wijk::Beat(x,y),t=Cycle(beat<0.?clock-.06522*x+.023*y:clock-beat,24.);
    const double split=beat<0.?12.:14.;
    const double start=eastWest?0.:split, end=eastWest?split:24.;
    if (t<start || t>=end-1.6) return Signal::Stop;
    return t<end-3.1?Signal::Go:Signal::Amber;
}

// Half the width that a car takes up, also when it drives a little askew.
double RoadNetwork::Breadth(int car) const
{
    return HalfWidth(cars[car].type)+HalfLength(cars[car].type)*std::min(.5,std::abs(states[car].slope));
}

double RoadNetwork::Random()
{
    seed=1664525u*seed+1013904223u;
    return (seed>>8)*(1./16777216.);
}

// ---- The roads

// The streets of a city that has a plan: they bend and climb, and some of them meet at a roundabout.
void RoadNetwork::Town(int town)
{
    const wijk::Plan& city=wijk::Of(town);
    for(const wijk::Node& n:city.nodes) if(n.ring>0.) rounds.push_back({n.x,n.y,n.ring});
    for(const wijk::Street& s:city.streets) {
        if(s.way==wijk::Way::Walk || s.calm || s.steps) continue;       // for feet, or a narrow road he has for himself
        RoadPlan r;
        r.line=s.line; r.rise=RoadPlan::Land; r.soft=0.; r.crust=0.; r.half=s.half;
        for(Waypoint& q:r.line) q.z+=Ground;
        if(s.way==wijk::Way::Boulevard) { r.offset=3.18; r.outer=7.53; r.rank=3; r.coach=true; r.speed=15.; r.gap=43.; }
        else if(s.way==wijk::Way::Avenue) { r.offset=3.12; r.rank=2; r.coach=true; r.speed=14.5; r.gap=62.; }
        else { r.offset=2.7; r.rank=1; r.coach=false; r.speed=12.; r.gap=70.; }
        // A stunt ramp stands on this street: between the two crossings beside it there is no traffic, only his run-up.
        double cut0=1e9,cut1=-1e9;
        for(const Ramp& ramp:Ramps) {
            if(ramp.north || ramp.base<Ground-1.) continue;
            const wijk::Near at=wijk::Nearest(city,ramp.start+ramp.dir*ramp.run*.5,ramp.y,s.half,false);
            if(at.street<0 || &city.streets[size_t(at.street)]!=&s) continue;
            cut0=0.; cut1=s.Length();
            for(const wijk::Arm& a:city.arms) if(a.street==at.street) { if(a.s<at.s) cut0=std::max(cut0,a.s); else cut1=std::min(cut1,a.s); }
        }
        if(cut0<cut1) {
            RoadPlan after=r;
            r.line.clear(); after.line.clear();
            for(size_t k=0;k<s.line.size();k++) { Waypoint q=s.line[k]; q.z+=Ground; if(s.run[k]<cut0-.5) r.line.push_back(q); if(s.run[k]>cut1+.5) after.line.push_back(q); }
            Waypoint q=s.At(cut0); q.z+=Ground; r.line.push_back(q);
            q=s.At(cut1); q.z+=Ground; after.line.insert(after.line.begin(),q);
            if(after.line.size()>1) plans.push_back(std::move(after));
            if(r.line.size()<2) continue;
        }
        plans.push_back(std::move(r));
    }
}

// Everything outside the streets of the two cities. This is the place to add a road: give the
// line through its middle and it joins whatever it meets.
void RoadNetwork::Country()
{
    // From the stunt park over the great bridge to the gate of the new city.
    const double west=-1426.,east=wijk::Place("nieuw/poort-west").x;
    // The boulevard: two lanes each way from the west coast to the east coast. In the cities it
    // keeps pace with the green wave, in between and on the bridge it is faster.
    RoadPlan avenue;
    avenue.offset=3.18; avenue.outer=7.53; avenue.half=11.7; avenue.rank=3; avenue.coach=true;
    avenue.rise=RoadPlan::Flat; avenue.speed=16.; avenue.gap=43.;
    avenue.speed=18.; avenue.gap=51.; avenue.rise=RoadPlan::Own; avenue.line.clear();
    for(int k=0;k<=272;k++) {
        const double x=west+(east-west)*k/272.;
        avenue.line.push_back({x,shape::Avenue(x),Crossing(x)});
    }
    plans.push_back(avenue);

    const auto road=[&](std::vector<Waypoint> line,double speed,double gap,double offset,double half) -> RoadPlan& {
        RoadPlan r;
        r.line=std::move(line); r.speed=speed; r.gap=gap; r.offset=offset; r.half=half;
        plans.push_back(std::move(r));
        return plans.back();
    };
    // Everything outside the cities: over the pass, round the lakes, to the gold town, the beach, the head and the tail (IslandShapeRoads.inl).
    // The ways to the winter village and the beach stop a little before their last point, where something usually stands.
    for(const CountryRoad& w:CountryRoads()) if(w.rank<3) {
        std::vector<Waypoint> line=w.line;
        if(!std::strcmp(w.id,"winter")) while(line.size()>2 && line.back().y<WinterY-9.) line.pop_back();
        // At its end in the volcano's valley the steps of the mountain railway come down on it, and a geyser stands in the turning place: the last hundred metres are his alone.
        if(!std::strcmp(w.id,"vuur")) while(line.size()>2 && line.back().y<VolcanoY-190.) line.pop_back();
        RoadPlan& r=road(std::move(line),w.speed,w.gap,w.offset,w.half); r.rank=w.rank; r.rise=RoadPlan::Laid; r.way=int(&w-CountryRoads().data());      // the road itself says how high: under a hill or over a gorge the land does not
    }
    // Round the harbour over the red bridge. The stalls of the fair stand close to the road.
    road({{-718.,Boulevard,Ground},{-718.,0.,Ground},{-680.,0.,Ground},{-680.,242.,Ground},{-141.,242.,Ground},{-141.,83.,Ground}},
         17.,115.,2.75,7.6).soft=6.;
    // Behind the airfield. It bends round the end of the viewing decks at the first runway and
    // round the corner of a shop that stands half on the road.
    road({{-500.,Boulevard,Ground},{-500.,-40.,Ground},{-502.4,-24.,Ground},{-502.4,24.,Ground},{-500.,40.,Ground},{-500.,83.,Ground},
          {-60.,83.,Ground},{-26.,84.5,Ground},{14.,84.5,Ground},{48.,83.,Ground},{871.,83.,Ground},{871.,Boulevard,Ground}},15.,120.,3.,6.5).soft=6.;
    road({{-329.,Boulevard,Ground},{-329.,83.,Ground}},14.,75.,3.1,6.5).rise=RoadPlan::Flat;
}

// ---- From roads to lanes

// Lays a chain of points out as a path: evenly spaced, with height, direction, curvature and the
// speed it can be driven at. It slows down in time for its own bends.
int RoadNetwork::Lay(const std::vector<Waypoint>& rough,bool given,double step,double limit,double grip,const double* ends)
{
    // Where one lane begins exactly where the other stops, the way between them has no length at all: two centimetres then, or everybody on it divides by nothing.
    std::vector<Waypoint> tiny;
    if(ChainLength(rough)<.02) {
        const Waypoint& at=rough.front(); const double way=ends?ends[0]:0.;
        tiny={at,{at.x+.02*std::cos(way),at.y+.02*std::sin(way),at.z}};
    }
    const std::vector<Waypoint>& raw=tiny.empty()?rough:tiny;
    const int id=int(paths.size());
    Path& path=paths.emplace_back();
    path.length=ChainLength(raw);
    const int n=std::max(1,int(std::ceil(path.length/step-1e-6)));
    path.step=std::max(1.e-3,path.length/n);      // where two lanes meet in one point in a sharp corner there is no way between them
    path.first=int(points.size());
    path.count=n+1;
    const auto line=raw.size()==2 && n==1?raw:Evenly(raw,n);
    std::vector<double> yaw(size_t(n)+1),z(size_t(n)+1),pitch(size_t(n)+1);
    for(int k=0;k<=n;k++) {
        const Waypoint& p=line[k];
        z[k]=given?p.z:Under(p.x,p.y,p.z);
        path.x0=k?std::min(path.x0,p.x):p.x; path.x1=k?std::max(path.x1,p.x):p.x;
        path.y0=k?std::min(path.y0,p.y):p.y; path.y1=k?std::max(path.y1,p.y):p.y;
    }
    const auto unwrapped=[&](int k,double a) { return k?yaw[k-1]+Wrap(a-yaw[k-1]):a; };
    for(int k=0;k<=n;k++) {
        const int a=std::max(0,k-1),b=std::min(n,k+1);
        yaw[k]=unwrapped(k,std::atan2(line[b].y-line[a].y,line[b].x-line[a].x));
        pitch[k]=std::atan2(z[b]-z[a],(b-a)*path.step);
    }
    if(n>3) {
        yaw[0]=2.*yaw[1]-yaw[2]; yaw[n]=2.*yaw[n-1]-yaw[n-2];
        pitch[0]=2.*pitch[1]-pitch[2]; pitch[n]=2.*pitch[n-1]-pitch[n-2];
    }
    if(ends) {
        yaw[0]=ends[0];
        for(int k=1;k<n;k++) yaw[k]=yaw[k-1]+Wrap(yaw[k]-yaw[k-1]);
        yaw[n]=yaw[n-1]+Wrap(ends[1]-yaw[n-1]);
        pitch[0]=ends[2]; pitch[n]=ends[3];
    }
    const size_t base=points.size();
    for(int k=0;k<=n;k++) {
        const int a=std::max(0,k-1),b=std::min(n,k+1);
        const double bend=n>1 && !(ends && n>5 && (k==0 || k==n))?(yaw[b]-yaw[a])/((b-a)*path.step):0.;
        const double speed=std::abs(bend)>1e-5?std::min(limit,std::sqrt(grip/std::abs(bend))):limit;
        points.push_back({float(line[k].x),float(line[k].y),float(z[k]),float(yaw[k]),float(pitch[k]),float(speed),float(bend)});
    }
    for(int k=n-1;k>=0;k--) {
        const double next=points[base+k+1].speed;
        points[base+k].speed=std::min(points[base+k].speed,float(std::sqrt(next*next+3.8*path.step)));
    }
    return id;
}

// Finds the junctions, cuts the roads into lanes between them and connects the lanes.
void RoadNetwork::Weave()
{
    paths.clear(); points.clear(); nodes.clear();
    struct Cut { double s; int node; };
    struct Arm { int road; double s; int dir; double angle,reach; std::vector<int> in,out; };
    const int count=int(plans.size());
    std::vector<Centreline> lines;
    lines.reserve(size_t(count));
    for(const RoadPlan& plan:plans) lines.push_back(Drawn(plan));
    std::vector<std::vector<Cut>> cuts(static_cast<size_t>(count));
    const auto near=[&](double x,double y) {
        int best=-1;
        double least=JoinReach;
        for(int k=0;k<int(nodes.size());k++) {
            const double d=std::hypot(nodes[k].x-x,nodes[k].y-y);
            if(d<least) { least=d; best=k; }
        }
        return best;
    };
    const auto make=[&](double x,double y) { auto& node=nodes.emplace_back(); node.x=x; node.y=y; return int(nodes.size())-1; };
    // A road passes a junction once, at the nearest point. A ring comes back to it at its other end.
    const auto cut=[&](int road,double s,int node) {
        const auto away=[&](double at) { const Waypoint q=lines[road].On(at); return std::hypot(q.x-nodes[node].x,q.y-nodes[node].y); };
        for(Cut& c:cuts[road]) if(c.node==node && std::abs(c.s-s)<2.5*JoinReach) { if(away(s)<away(c.s)) c.s=s; return; }
        cuts[road].push_back({s,node});
    };
    const auto height=[&](int road,double s) {
        const Waypoint q=lines[road].On(s);
        return plans[road].rise==RoadPlan::Land?Under(q.x,q.y,q.z):q.z;
    };
    for(int a=0;a<count;a++) for(int b=a+1;b<count;b++) Crossings(lines[a],lines[b],[&](double s,double r) {
        if(std::abs(height(a,s)-height(b,r))>3.) return;    // one passes over the other
        const Waypoint q=lines[a].On(s);
        int node=near(q.x,q.y);
        if(node<0) node=make(q.x,q.y);
        cut(a,s,node); cut(b,r,node);
    });
    // Nobody waits in a queue across the run-up of a ramp: that place counts as a crossing too.
    for(const Ramp& ramp:Ramps) {
        if(ramp.base<1. || std::abs(ramp.base-Ground)>1.) continue;
        Centreline run;
        for(double along:{-160.,0.}) {
            const double a=ramp.start+along*ramp.dir;
            run.p.push_back(ramp.north?Waypoint{ramp.y,a,Ground}:Waypoint{a,ramp.y,Ground});
        }
        run.length=run.step=160.;
        for(const Waypoint& q:run.p) {
            run.x0=std::min(run.x0,q.x); run.x1=std::max(run.x1,q.x);
            run.y0=std::min(run.y0,q.y); run.y1=std::max(run.y1,q.y);
        }
        for(int road=0;road<count;road++) Crossings(lines[road],run,[&](double s,double) {
            const Waypoint q=lines[road].On(s);
            bool space=std::abs(height(road,s)-Ground)<2.;
            for(const Node& node:nodes) space&=std::hypot(node.x-q.x,node.y-q.y)>65.;
            if(space) cut(road,s,make(q.x,q.y));
        });
    }
    for(int road=0;road<count;road++) for(double s:{0.,lines[road].length}) {
        bool done=false;
        for(const Cut& c:cuts[road]) done|=std::abs(c.s-s)<40.;   // it only runs on a little past a junction
        if(done) continue;
        const Waypoint q=lines[road].On(s);
        int node=near(q.x,q.y);
        if(node<0) {
            // It ends beside another road: a T junction there, or else a dead end.
            double least=JoinReach,at=0.;
            int other=-1;
            for(int k=0;k<count;k++) {
                const Centreline& t=lines[k];
                if(k==road || q.x<t.x0-least || q.x>t.x1+least || q.y<t.y0-least || q.y>t.y1+least) continue;
                for(size_t i=0;i+1<t.p.size();i++) {
                    const Waypoint &u=t.p[i],&w=t.p[i+1];
                    const double dx=w.x-u.x,dy=w.y-u.y;
                    const double f=std::clamp(((q.x-u.x)*dx+(q.y-u.y)*dy)/std::max(1e-9,dx*dx+dy*dy),0.,1.);
                    const double d=std::hypot(u.x+dx*f-q.x,u.y+dy*f-q.y);
                    if(d<least) { least=d; other=k; at=(double(i)+f)*t.step; }
                }
            }
            if(other>=0) {
                const Waypoint m=lines[other].On(at);
                node=make(m.x,m.y);
                cut(other,at,node);
            } else node=make(q.x,q.y);
        }
        cut(road,s,node);
    }
    for(Node& node:nodes) node.lamps|=wijk::Lamps(node.x,node.y);
    const auto island=[&](const Node& node) {
        for(const Round& q:rounds) if(std::hypot(q.x-node.x,q.y-node.y)<4.) return q.island;
        return 0.;
    };
    struct Edge { int road; int node[2]; int arm[2]; };
    std::vector<Edge> edges;
    std::vector<std::vector<Arm>> arms(nodes.size());
    for(int road=0;road<count;road++) {
        auto& list=cuts[road];
        std::sort(list.begin(),list.end(),[](const Cut& a,const Cut& b) { return a.s<b.s; });
        for(size_t k=0;k+1<list.size();k++) {
            Edge e{road,{list[k].node,list[k+1].node},{0,0}};
            for(int end=0;end<2;end++) {
                const double s=list[k+size_t(end)].s,ahead=std::min(20.,(list[k+1].s-list[k].s)*.45);
                const Waypoint q=lines[road].On(end?s-ahead:s+ahead);
                const Node& node=nodes[e.node[end]];
                e.arm[end]=int(arms[e.node[end]].size());
                arms[e.node[end]].push_back({road,s,end?-1:1,std::atan2(q.y-node.y,q.x-node.x),9.,{},{}});
            }
            edges.push_back(e);
        }
    }
    // Stop lines: before the near edge of whatever crosses, with room for the bend.
    for(size_t n=0;n<nodes.size();n++) {
        auto& list=arms[n];
        for(size_t k=0;k<list.size();k++) {
            Arm& me=list[k];
            const double mine=plans[me.road].half;
            for(size_t j=0;j<list.size();j++) {
                if(j==k) continue;
                const double angle=std::abs(Wrap(list[j].angle-me.angle)),other=plans[list[j].road].half;
                if(angle>2.8) continue;
                const double reach=(other+mine*std::cos(angle))/std::max(.2,std::sin(angle))+(list.size()==2?7.:4.4);
                me.reach=std::max(me.reach,reach);
            }
            if(list.size()==1) me.reach=15.;
            // In front of the zebra crossings, not on them.
            if(nodes[n].lamps && plans[me.road].rank==3) me.reach=std::max(me.reach,18.6);
            me.reach=std::min(me.reach,46.);
            if(const double middle=island(nodes[n]);middle>0.) me.reach=middle+14.;
        }
    }
    for(const Edge& e:edges) {
        const RoadPlan& plan=plans[e.road];
        const Centreline& line=lines[e.road];
        double end[2];
        Arm* side[2];
        for(int k=0;k<2;k++) side[k]=&arms[e.node[k]][e.arm[k]];
        const double whole=side[1]->s-side[0]->s;
        // Two junctions close together share what there is between them.
        const double squeeze=std::min(1.,whole*.38/std::max(side[0]->reach,side[1]->reach));
        for(int k=0;k<2;k++) {
            const double reach=side[k]->reach*squeeze;
            double s=side[k]->s;
            const Node& node=nodes[e.node[k]];
            for(int guard=0;guard<400;guard++) {
                const Waypoint q=line.On(s);
                const double d=std::hypot(q.x-node.x,q.y-node.y);
                if(d>=reach-.01) break;
                s+=side[k]->dir*std::max(.02,reach-d);
            }
            end[k]=std::clamp(s,side[0]->s,side[1]->s);
        }
        const int many=plan.outer>0.?2:1;
        int made[2][2]={{-1,-1},{-1,-1}};
        for(int way=0;way<2;way++) for(int k=0;k<many;k++) {
            const double from=end[way],to=end[1-way],offset=k?plan.outer:plan.offset;
            const double length=std::abs(to-from),sign=way?-1.:1.;
            const bool flat=line.straight;
            const int pieces=flat?1:std::max(3,int(std::ceil(length/2.5)));
            std::vector<Waypoint> raw;
            raw.reserve(size_t(pieces)+1);
            for(int i=0;i<=pieces;i++) {
                const double s=from+(to-from)*i/pieces;
                const Waypoint q=line.On(s);
                const double a=line.Heading(s);
                raw.push_back({q.x-sign*offset*std::sin(a),q.y+sign*offset*std::cos(a),q.z});
            }
            const int id=Lay(raw,plan.rise!=RoadPlan::Land,flat?1e9:2.5,plan.speed,plan.rank>1?4.2:3.6,nullptr);
            Path& path=paths[id];
            path.node=e.node[1-way];
            path.offset=offset; path.road=e.road; path.rank=plan.rank;
            path.wide=many>1; path.coach=plan.coach;
            path.right=std::max(0.,plan.half-offset-1.3);
            path.left=std::max(0.,offset-1.35);
            if(many>1) { if(k) path.left=.3; else path.right=.3; }
            path.want=path.length/plan.gap;
            path.eastWest=wijk::Through(nodes[path.node].x,nodes[path.node].y,points[path.first+path.count-1].yaw);
            made[way][k]=id;
            side[way]->out.push_back(id); side[1-way]->in.push_back(id);
        }
        for(int way=0;way<2;way++) for(int k=0;k<many;k++) {
            Path& path=paths[made[way][k]];
            path.facing=k?-1:made[1-way][0];
            if(many>1) { path.beside=made[way][1-k]; path.side=k?-1:1; }
        }
    }
    // Connectors: a curve for every turn. Its bend starts and ends at nothing, so that no
    // steering wheel has to jump, and of a few shapes the roundest one is used.
    const auto curve=[&](const Point& a,const Point& b,std::vector<Waypoint>& out) {
        const double chord=std::hypot(b.x-a.x,b.y-a.y);
        double best=1e9;
        std::vector<Waypoint> trial;
        for(double m:{.7,.9,1.1,1.3,1.5,1.7,2.}) {
            const double ux=m*chord*std::cos(a.yaw),uy=m*chord*std::sin(a.yaw),wx=m*chord*std::cos(b.yaw),wy=m*chord*std::sin(b.yaw);
            trial.clear();
            constexpr int N=32;
            for(int k=0;k<=N;k++) {
                const double t=double(k)/N,t3=t*t*t,t4=t3*t,t5=t4*t;
                const double h0=1.-10.*t3+15.*t4-6.*t5,h1=t-6.*t3+8.*t4-3.*t5,h5=1.-h0,h4=-4.*t3+7.*t4-3.*t5;
                trial.push_back({a.x*h0+ux*h1+b.x*h5+wx*h4,a.y*h0+uy*h1+b.y*h5+wy*h4,a.z+(b.z-a.z)*h5});
            }
            double sharp=0.;
            for(int k=1;k<N;k++) {
                const double ax=trial[k].x-trial[k-1].x,ay=trial[k].y-trial[k-1].y,bx=trial[k+1].x-trial[k].x,by=trial[k+1].y-trial[k].y;
                const double la=std::hypot(ax,ay),lb=std::hypot(bx,by);
                sharp=std::max(sharp,std::abs(std::atan2(ax*by-ay*bx,ax*bx+ay*by))*2./std::max(1e-6,la+lb));
            }
            if(sharp<best) { best=sharp; out=trial; }
        }
    };
    const auto turnRound=[&](const Point& a,const Point& b,double half,std::vector<Waypoint>& out) {
        // A dead end: swing out to the edge, round in as wide a circle as fits, and back.
        const double ux=std::cos(a.yaw),uy=std::sin(a.yaw),mx=(a.x+b.x)*.5,my=(a.y+b.y)*.5;
        const double offset=std::hypot(b.x-a.x,b.y-a.y)*.5,wide=std::max(offset,half-1.35);
        out.clear();
        const auto put=[&](double along,double side) { out.push_back({mx+along*ux-side*uy,my+along*uy+side*ux,a.z}); };
        for(int k=0;k<12;k++) put(9.*k/12.,offset+(wide-offset)*Smooth(k/12.));
        for(int k=0;k<=24;k++) put(9.+wide*std::sin(TwoPi*.5*k/24.),wide*std::cos(TwoPi*.5*k/24.));
        for(int k=11;k>=0;k--) put(9.*k/12.,-offset-(wide-offset)*Smooth(k/12.));
    };
    // Round the island of a roundabout: in along the kerb, round with the island on the left, and out again.
    const auto roundel=[&](const Node& node,double middle,const Point& a,const Point& b,std::vector<Waypoint>& out) {
        const double wide=middle+4.4,from=std::atan2(a.y-node.y,a.x-node.x),to=std::atan2(b.y-node.y,b.x-node.x);
        double sweep=from-to;
        while(sweep<0.) sweep+=TwoPi;
        const double ease=.6;
        if(sweep<2.*ease+.12) return false;       // the first way out: a plain bend to the right
        const auto blend=[&](double x0,double y0,double h0,double x1,double y1,double h1) {
            const double chord=std::hypot(x1-x0,y1-y0)*1.05;
            for(int k=0;k<12;k++) {
                const double t=k/12.,q=t*t,c=q*t,u0=2.*c-3.*q+1.,v0=c-2.*q+t,u1=3.*q-2.*c,v1=c-q;
                out.push_back({u0*x0+v0*chord*std::cos(h0)+u1*x1+v1*chord*std::cos(h1),u0*y0+v0*chord*std::sin(h0)+u1*y1+v1*chord*std::sin(h1),0.});
            }
        };
        out.clear();
        const double on=from-ease,off=from-sweep+ease;
        blend(a.x,a.y,a.yaw,node.x+wide*std::cos(on),node.y+wide*std::sin(on),on-TwoPi*.25);
        const int pieces=std::max(2,int(std::ceil((on-off)*wide/1.)));
        for(int k=0;k<pieces;k++) { const double t=on+(off-on)*k/pieces; out.push_back({node.x+wide*std::cos(t),node.y+wide*std::sin(t),0.}); }
        blend(node.x+wide*std::cos(off),node.y+wide*std::sin(off),off-TwoPi*.25,b.x,b.y,b.yaw);
        out.push_back({b.x,b.y,0.});
        out=Evenly(out,std::max(12,int(std::ceil(ChainLength(out)))));
        for(int pass=0;pass<10;pass++) {
            Waypoint last=out[1];
            for(size_t k=2;k+2<out.size();k++) { const Waypoint here=out[k]; out[k].x=(last.x+2.*here.x+out[k+1].x)*.25; out[k].y=(last.y+2.*here.y+out[k+1].y)*.25; last=here; }
        }
        for(size_t k=0;k<out.size();k++) out[k].z=a.z+(b.z-a.z)*Smooth(double(k)/double(out.size()-1));
        return true;
    };
    for(size_t n=0;n<nodes.size();n++) {
        const double middle=island(nodes[n]);
        auto& list=arms[n];
        bool mixed=false,own=false;
        for(const Arm& arm:list) {
            mixed|=plans[arm.road].rank!=plans[list[0].road].rank;
            own|=plans[arm.road].rise==RoadPlan::Own || plans[arm.road].rise==RoadPlan::Laid;
        }
        const int firstHere=int(paths.size());
        for(size_t j=0;j<list.size();j++) {
            const int lanesIn=int(list[j].in.size());
            // The most nearly straight way on counts as straight.
            double least=.62;
            int ahead=-1;
            std::vector<double> turns(list.size(),0.);
            for(size_t k=0;k<list.size();k++) {
                turns[k]=Wrap(list[k].angle-list[j].angle-TwoPi*.5);
                if(k!=j && std::abs(turns[k])<least) { least=std::abs(turns[k]); ahead=int(k); }
            }
            bool right=false,left=false;
            for(size_t k=0;k<list.size();k++) if(k!=j && int(k)!=ahead && std::abs(turns[k])<2.45) (turns[k]>0.?right:left)=true;
            for(int lane=0;lane<lanesIn;lane++) {
                const int from=list[j].in[size_t(lane)];
                paths[from].ways=int(paths.size());
                for(size_t k=0;k<list.size();k++) {
                    if(k==j && list.size()>1) continue;
                    const double angle=turns[k];
                    const int kind=k==j?-1:int(k)==ahead?0:angle>0.?1:-1;
                    if(std::abs(angle)>2.45 && list.size()>2) continue;
                    const int lanesOut=int(list[k].out.size());
                    for(int to=0;to<lanesOut;to++) {
                        bool fits=true;
                        if(list.size()<3) fits=lanesIn==lanesOut?to==lane:true;
                        else if(kind==0) fits=lanesIn==lanesOut?to==lane:true;
                        // Turn right from the outer lane into the outer lane, and left from the inner one.
                        else if(kind>0) fits=(lane==lanesIn-1 || (ahead<0 && !left)) && to==(lanesIn==lanesOut?lane:lanesOut-1);
                        else fits=(lane==0 || (ahead<0 && !right)) && to==(lanesIn==lanesOut?lane:0);
                        if(!fits) continue;
                        const int into=list[k].out[size_t(to)];
                        const Point a=points[paths[from].first+paths[from].count-1],b=points[paths[into].first];
                        const double chord=std::hypot(b.x-a.x,b.y-a.y),across=std::abs((b.y-a.y)*std::cos(a.yaw)-(b.x-a.x)*std::sin(a.yaw));
                        const bool flat=std::abs(a.z-Ground)<.02 && std::abs(b.z-Ground)<.02 && std::abs(a.pitch)<.004 && std::abs(b.pitch)<.004;
                        const bool straight=k!=j && across<.02 && std::abs(Wrap(b.yaw-a.yaw))<.002;
                        std::vector<Waypoint> raw;
                        const bool goes=middle>0. && k!=j && roundel(nodes[n],middle,a,b,raw);
                        if(goes) {}
                        else if(straight && flat) raw={{a.x,a.y,a.z},{b.x,b.y,b.z}};
                        else if(straight) for(int i=0;i<=8;i++) raw.push_back({a.x+(b.x-a.x)*i/8.,a.y+(b.y-a.y)*i/8.,a.z+(b.z-a.z)*Smooth(i/8.)});
                        else if(k==j) turnRound(a,b,lanesIn>1 && lane==0?7.35:plans[list[j].road].half,raw);      // two lanes turn one inside the other
                        else curve(a,b,raw);
                        const RoadPlan &in=plans[list[j].road],&on=plans[list[k].road];
                        // Where nobody has the right of way everybody looks round first.
                        double limit=std::min(in.speed,on.speed);
                        if(list.size()>2 && !nodes[n].lamps) limit=std::min(limit,!mixed || middle>0.?9.5:in.rank<3 && kind==0?11.:kind?9.:30.);
                        const double ends[]={a.yaw,b.yaw,a.pitch,b.pitch};
                        const int id=Lay(raw,flat || own,straight && flat && !goes?1e9:goes?1.1:std::min(1.1,chord/6.),limit,3.1,ends);
                        Path& path=paths[id];
                        path.node=int(n); path.from=from; path.into=into;
                        path.turn=list.size()>2 || std::abs(angle)>.7?kind:0;
                        path.rank=in.rank; path.road=on.rank<in.rank?list[k].road:list[j].road;
                        // Straight on there is often room on the curb side, as much as before and after.
                        path.right=path.left=.8;
                        if(!path.turn) path.right=std::clamp(std::min(paths[from].right,paths[into].right),.8,1.5);
                        path.wide=paths[from].wide && paths[into].wide;
                        path.eastWest=paths[from].eastWest;
                        // Under the lamps a left turn lets oncoming traffic pass. Elsewhere the bigger
                        // road goes first, and between equals whoever came first.
                        path.yield=nodes[n].lamps?(kind<0?0:1):mixed && middle<=0.?in.rank*2+(kind<0?0:1):0;
                        nodes[n].top=std::max(nodes[n].top,path.yield);
                        ++paths[from].choices;
                    }
                }
            }
        }
        // On the boulevard two of them run side by side, like the lanes before and after.
        const int lastHere=int(paths.size());
        for(int a=firstHere;a<lastHere;a++) for(int b=firstHere;b<lastHere;b++) {
            const Path &q=paths[b],&in=paths[paths[a].from];
            if(paths[a].turn || q.turn || in.beside<0 || q.from!=in.beside || q.into!=paths[paths[a].into].beside) continue;
            paths[a].beside=b; paths[a].side=in.side; paths[a].offset=in.offset;
        }
        // Which of them get in each other's way, and from where to where.
        struct Dot { double x,y,swing,sweep; };   // how far the nose of a car and of a bus swings out here
        std::vector<std::vector<Dot>> trail;
        for(int k=firstHere;k<lastHere;k++) {
            auto& dots=trail.emplace_back();
            const Path& path=paths[k];
            const int pieces=std::max(2,int(std::ceil(path.length/.8)));
            for(int i=0;i<=pieces;i++) {
                const Spot q=At(path,path.length*i/pieces);
                // The nose is still outside when the middle of the car is well into the bend.
                double bend=0.;
                for(double d:{-4.,-2.,0.,2.,4.}) bend=std::max(bend,std::abs(At(path,path.length*i/pieces+d).bend));
                dots.push_back({q.x,q.y,std::min(.6,bend*3.6),std::min(1.6,bend*11.5)});
            }
        }
        for(int a=firstHere;a<lastHere;a++) for(int b=a+1;b<lastHere;b++) {
            const auto &u=trail[size_t(a-firstHere)],&w=trail[size_t(b-firstHere)];
            const float du=float(paths[a].length/double(u.size()-1)),dw=float(paths[b].length/double(w.size()-1));
            Zone here[2],there[2];
            for(size_t i=0;i<u.size();i++) for(size_t k=0;k<w.size();k++) {
                const double dx=u[i].x-w[k].x,dy=u[i].y-w[k].y,d=dx*dx+dy*dy;
                if(d>SquareOf(Elbow+u[i].sweep+w[k].sweep)) continue;
                const float at=float(i)*du,on=float(k)*dw;
                for(int bus=d>SquareOf(Elbow+u[i].swing+w[k].swing)?1:0;bus<2;bus++) {
                    Zone &m=here[bus],&o=there[bus];
                    m.from=o.enter=std::min(m.from,at); m.until=o.leave=std::max(m.until,at);
                    m.enter=o.from=std::min(m.enter,on); m.leave=o.until=std::max(m.leave,on);
                }
            }
            if(here[1].until<0.f) continue;
            if(middle>0.) for(int bus=0;bus<2;bus++) {
                Zone &m=here[bus],&o=there[bus];
                const double share=std::min(m.until-m.from,m.leave-m.enter);
                bool along=m.until>=0.f && share>5.;
                for(double f:{.35,.5,.65,.8,.95}) if(along) {
                    const Spot q=At(paths[a],m.from+share*f),r=At(paths[b],m.enter+share*f);
                    along=std::hypot(q.x-r.x,q.y-r.y)<1.6 && std::abs(Wrap(q.yaw-r.yaw))<.35;
                }
                m.along=o.along=along;
            }
            paths[a].clashes.push_back({b,{here[0],here[1]}});
            paths[b].clashes.push_back({a,{there[0],there[1]}});
        }
    }
    // Up onto the asphalt. It lies level across, at the height of the middle of the road, also where
    // the hill under it slopes. This comes last: it changes what he sees and not who goes where.
    const auto slope=[&](const Path& path) {
        const int n=path.count-1;
        for(int k=0;k<=n;k++) {
            const int a=std::max(0,k-1),b=std::min(n,k+1);
            points[path.first+k].pitch=float(std::atan2(points[path.first+b].z-points[path.first+a].z,(b-a)*path.step));
        }
    };
    std::vector<std::array<double,2>> lift(paths.size());
    for(size_t id=0;id<paths.size();id++) {
        const Path& path=paths[id];
        const RoadPlan& plan=plans[path.road];
        if(path.from>=0 || (plan.rise!=RoadPlan::Land && plan.rise!=RoadPlan::Laid)) continue;
        const double crust=Crust(plan);
        const auto base=[&](double x,double y,double at) {
            if(plan.rise==RoadPlan::Land) return Under(x,y,at);
            double away=0.,z=0.,along=0.; int which=0;
            if(!RoadNear(x,y,12.,away,z,which,along) || which!=plan.way) Beside(CountryRoads()[size_t(plan.way)].line,false,x,y,12.,away,z);
            return z+brug::Hoger(x,y); };           // and at the head of a bridge a little more (IslandBruggen.h)
        for(int k=0;k<path.count;k++) {
            Point& p=points[path.first+k];
            const double up=std::max(0.,base(p.x+path.offset*std::sin(p.yaw),p.y-path.offset*std::cos(p.yaw),p.z)+crust-p.z);
            p.z+=float(up);
            if(k==0) lift[id][0]=up;
            if(k==path.count-1) lift[id][1]=up;
        }
        if(lift[id][0]!=0. || lift[id][1]!=0.) slope(path);
    }
    for(const Path& path:paths) {
        if(path.from<0) continue;
        const double a=lift[path.from][1],b=lift[path.into][0];
        if(std::abs(a)+std::abs(b)<1e-3) continue;
        for(int k=0;k<path.count;k++) points[path.first+k].z+=float(a+(b-a)*Smooth(double(k)/(path.count-1)));
        slope(path);
        // The same slope on both sides of the line between a lane and a turn.
        const Path &in=paths[path.from],&out=paths[path.into];
        points[path.first].pitch=points[in.first+in.count-1].pitch;
        points[path.first+path.count-1].pitch=points[out.first].pitch;
    }
    roadCount=count;
}

RoadNetwork::Spot RoadNetwork::At(const Path& p,double s) const
{
    const double u=std::clamp(s/p.step,0.,double(p.count-1));
    const int k=std::min(int(u),p.count-2);
    const double t=u-k;
    const Point &a=points[p.first+k],&b=points[p.first+k+1];
    const auto mix=[t](float from,float to) { return from+(double(to)-from)*t; };
    // The direction follows the curvature at both points, so that nobody jerks the wheel there.
    const double turn=b.yaw-a.yaw,yaw=a.yaw+t*turn+t*(1.-t)*((1.-t)*(a.bend*p.step-turn)-t*(b.bend*p.step-turn));
    return {mix(a.x,b.x),mix(a.y,b.y),mix(a.z,b.z),yaw,mix(a.pitch,b.pitch),mix(a.speed,b.speed),mix(a.bend,b.bend)};
}

// The place `d` metres further along its route, as far as that is known.
bool RoadNetwork::Along(int car,double d,Spot& out) const
{
    const State& s=states[car];
    const Path* p=&paths[s.path];
    double at=s.s+d;
    if(at>p->length) {
        at-=p->length;
        const int next=p->from<0?s.next:p->into;
        if(next<0) return false;
        p=&paths[next];
        if(at>p->length && p->from>=0) { at-=p->length; p=&paths[p->into]; }
        if(at>p->length) return false;
    }
    out=At(*p,at);
    return true;
}

// Where the way of one car crosses the way of another, if it does. Buses need more space.
const RoadNetwork::Zone* RoadNetwork::Between(int mine,int me,int other,int him) const
{
    for(const Clash& c:paths[mine].clashes) if(c.other==other) {
        const Zone& zone=c.zone[cars[me].type==Body::Bus || cars[him].type==Body::Bus];
        return zone.until<0.f?nullptr:&zone;
    }
    return nullptr;
}

// How far it has come along the connector it has permission for: below zero while it still has
// to get there, beyond the length once it is through.
double RoadNetwork::Progress(int car) const
{
    const State& s=states[car];
    const Path& way=paths[s.conn];
    if(s.path==s.conn) return s.s;
    // What he has booked behind the crossing ends when he arrives there. The lane alone does not
    // tell: the mountain pass ends at the junction where it began, and leads into itself.
    return s.booked>0.?s.s-paths[way.from].length:way.length+s.s;
}

// ---- The cars, in order on every lane

void RoadNetwork::Link(int car,int path,double at)
{
    State& s=states[car];
    Path& p=paths[path];
    int behind=-1,ahead=p.tail;
    while(ahead>=0 && states[ahead].s<at) { behind=ahead; ahead=states[ahead].ahead; }
    s.path=path; s.s=at; s.ahead=ahead; s.behind=behind;
    (ahead>=0?states[ahead].behind:p.head)=car;
    (behind>=0?states[behind].ahead:p.tail)=car;
    ++p.busy;
    p.filled+=Berth(cars[car].type);
    p.astray+=s.strays;
    cars[car].highway=p.wide;
}

void RoadNetwork::Unlink(int car)
{
    State& s=states[car];
    if(s.path<0) return;
    Path& p=paths[s.path];
    (s.ahead>=0?states[s.ahead].behind:p.head)=s.behind;
    (s.behind>=0?states[s.behind].ahead:p.tail)=s.ahead;
    --p.busy;
    p.filled-=Berth(cars[car].type);
    if(!p.busy) p.filled=0.;
    p.astray-=s.strays;
    s.path=s.ahead=s.behind=-1;
}

void RoadNetwork::Grant(int car)
{
    State& s=states[car];
    Path& out=paths[paths[s.next].into];
    Node& node=nodes[paths[s.next].node];
    if(!node.lamps && paths[s.next].yield<node.top && clock>node.calm && Pushes(s,node)) {
        int queue=0;
        for(int j=s.behind;j>=0 && queue<9 && cars[j].p.speed<3.;j=states[j].behind) ++queue;
        node.open=clock+2.5+queue;
        node.calm=node.open+(node.top>5?30.:22.);
    }
    s.conn=s.next;
    s.order=++ticket;
    s.since=clock;
    s.booked=Berth(cars[car].type);
    out.booked+=s.booked;
    node.inside.push_back(car);
}

void RoadNetwork::Release(int car)
{
    State& s=states[car];
    if(s.conn<0) return;
    auto& inside=nodes[paths[s.conn].node].inside;
    inside.erase(std::remove(inside.begin(),inside.end(),car),inside.end());
    Path& out=paths[paths[s.conn].into];
    out.booked-=s.booked;
    if(out.booked<.01) out.booked=0.;        // not a rounding error left over: that looks like somebody who is always about to come
    s.booked=0.;
    s.conn=-1;
    s.wide=false;
}

// How many cars a minute each lane can have for as long as the game lasts. The wishes of the plans
// do not fit together: a boulevard that ends in a country road brings four times what that road
// wants, and all of it has nowhere else to go. Then the cities run empty in a quarter of an hour and
// the country fills up like a bag. Here every lane gets as much in as goes out, as near to the wish
// as that allows (the longer the lane the closer), and every turn its share of that.
void RoadNetwork::Balance()
{
    const int lanes=int(paths.size());
    struct Flow { double wish=0.,time=0.,hold=0.,most=1e9,in=0.,out=0.,u=1.,v=1.; };
    std::vector<Flow> flow(paths.size());
    std::vector<std::vector<int>> into(paths.size());
    std::vector<double> usual(paths.size(),0.);
    for(int id=0;id<lanes;id++) {
        const Path& p=paths[id];
        Flow& f=flow[size_t(id)];
        if(p.from>=0) {
            // The bigger the road, the longer people stay on it.
            const Path &from=paths[p.from],&to=paths[p.into];
            usual[size_t(id)]=p.turn==0?(from.rank==3?16.:from.rank==2?7.:4.6):p.turn>0?(to.rank>from.rank?2.4:1.6):from.rank==3?.9:1.2;
            into[size_t(p.into)].push_back(id);
            continue;
        }
        for(int k=0;k+1<p.count;k++) f.time+=p.step/std::max(2.,.9*double(points[p.first+k].speed));
        f.time+=nodes[p.node].lamps?18.:3.;
        f.wish=std::max(1e-5,p.want/f.time);
        f.hold=std::clamp(p.length/120.,.2,8.);
        // At a dead end they turn round one after another.
        if(p.choices==1 && paths[p.ways].turn<0) f.most=p.wide?.06:.04;
        // And at a light no more get across than the green lets through, with some to spare.
        else if(nodes[p.node].lamps) f.most=.15;
        // Nor out of a side road, that waits for the gaps in a bigger one.
        else if(p.choices && nodes[p.node].top>paths[p.ways].yield+1) f.most=.11;
    }
    // What it would be when everybody kept to his habits, seen from both sides of the turn.
    std::vector<double> way(paths.size(),0.);
    for(int id=0;id<lanes;id++) if(const Path& p=paths[id];p.from<0) {
        double sum=0.;
        for(int k=0;k<p.choices;k++) sum+=usual[size_t(p.ways+k)];
        for(int k=0;k<p.choices;k++) way[size_t(p.ways+k)]=flow[size_t(id)].wish*usual[size_t(p.ways+k)]/sum;
    }
    for(int id=0;id<lanes;id++) if(paths[id].from<0) {
        double sum=0.;
        for(int k:into[size_t(id)]) sum+=usual[size_t(k)];
        for(int k:into[size_t(id)]) way[size_t(k)]=std::sqrt(way[size_t(k)]*flow[size_t(id)].wish*usual[size_t(k)]/sum);
    }
    for(int round=0;round<400;round++) for(int id=0;id<lanes;id++) if(const Path& p=paths[id];p.from<0) {
        Flow& f=flow[size_t(id)];
        f.in=f.out=1e-12;
        for(int k:into[size_t(id)]) f.in+=way[size_t(k)]*flow[size_t(paths[k].from)].v;
        for(int k=0;k<p.choices;k++) f.out+=way[size_t(p.ways+k)]*flow[size_t(paths[p.ways+k].into)].u;
        const double y=std::min(f.most,std::pow(f.in*f.out*std::pow(f.wish,f.hold),1./(2.+f.hold)));
        f.u=y/f.in; f.v=y/f.out;
    }
    for(int id=0;id<lanes;id++) {
        Path& p=paths[id];
        if(p.from>=0) p.share=std::max(1e-6,way[size_t(id)]*flow[size_t(p.from)].v*flow[size_t(p.into)].u);
        else if(p.choices && !into[size_t(id)].empty()) p.want=flow[size_t(id)].u*flow[size_t(id)].in*flow[size_t(id)].time;
    }
    for(int id=0;id<lanes;id++) if(const Path& p=paths[id];p.from<0) {
        double sum=0.;
        for(int k=0;k<p.choices;k++) sum+=paths[p.ways+k].share;
        for(int k=0;k<p.choices;k++) paths[p.ways+k].share/=sum;
    }
}

// A driver picks where to go next: by the share of every turn, and rather to a road
// that can use some more traffic. That keeps every road alive without sending anybody anywhere.
int RoadNetwork::Choose(int car,int avoid)
{
    const Path& p=paths[states[car].path];
    const bool bus=cars[car].type==Body::Bus;
    double weight[16],sum=0.;
    const int n=std::min(p.choices,16);
    for(int k=0;k<n;k++) {
        const Path& way=paths[p.ways+k];
        const Path& to=paths[way.into];
        double w=way.share;
        if(bus) {
            w*=way.turn?.3:1.;
            w*=!to.coach?1e-5:to.rank>1?2.5:.5;
        }
        const double ratio=(to.want+.5)/(to.busy+to.booked/8.+.5);
        w*=std::clamp(ratio*ratio,.02,6.);
        if(p.ways+k==avoid) w*=1e-7;
        if(shut>=0 && to.city==shut) w*=1e-9;
        weight[k]=w; sum+=w;
    }
    double at=Random()*sum;
    for(int k=0;k<n;k++) if((at-=weight[k])<=0.) return p.ways+k;
    return p.ways+n-1;
}

void RoadNetwork::Populate()
{
    cars.clear(); states.clear(); adrift.clear();
    const auto lively=[](double x,double y) {
        // Fuller in the hearts of the two cities and on the road past the place where he starts.
        double more=1.;
        for(int town:{wijk::NewTown,wijk::OldTown}) { const wijk::Plan& t=wijk::Of(town); more+=.55*std::exp(-(SquareOf(x-t.x)+SquareOf(y-t.y))/SquareOf(t.reach*.7)); }
        if(std::abs(y-Boulevard)<12. && x>-640. && x<900.) more+=.3;
        return more;
    };
    const int lanes=int(paths.size());
    for(Path& p:paths) if(p.from<0) {
        const Spot middle=At(p,p.length*.5);
        p.want*=lively(middle.x,middle.y);
    }
    Balance();
    for(int id=0;id<lanes;id++) {
        Path& p=paths[id];
        if(p.from>=0) continue;
        const int n=std::min(int(p.want+Random()),int(p.length/14.));
        const double step=p.length/std::max(1,n),phase=.15+.7*Random();
        for(int i=0;i<n;i++) {
            const double d=std::clamp((i+phase+(Random()-.5)*.3)*step,6.,std::max(6.,p.length-7.));
            const double r=Random();
            auto type=r<.36?Body::Sedan:r<.57?Body::Crossover:r<.71?Body::Coupe:
                      r<.85?Body::Van:r<.95?Body::Cab:Body::Bus;
            if(type==Body::Bus && !p.coach) type=Body::Crossover;
            // Never two taxis, buses or vans in a row: there are few models of those.
            if(i>0 && !cars.empty() && states.back().path==id && cars.back().type==type && type!=Body::Sedan && type!=Body::Coupe) type=r<.85?Body::Sedan:Body::Coupe;
            const int car=int(cars.size());
            auto& c=cars.emplace_back();
            auto& s=states.emplace_back();
            c.type=type;
            c.paint=int(Random()*20.);
            // Everybody drives in his own way: how fast, how close, how lively and how patient.
            const bool heavy=type==Body::Bus || type==Body::Van;
            s.pace=(heavy?.84:.9)+Random()*.2;
            s.headway=(heavy?1.1:.8)+Random()*.6;
            s.pull=(type==Body::Bus?1.3:heavy?1.7:1.9)+Random()*.9;
            s.ease=1.8+Random()*.9;
            s.react=.1+Random()*.6;
            s.patience=6.+Random()*6.;
            s.phase=Random()*TwoPi;
            s.mind=Random()*2.;
            s.quiet=2.+Random()*4.;
            Link(car,id,d);
            if((s.ahead>=0 && states[s.ahead].s-d<HalfLength(cars[s.ahead].type)+HalfLength(type)+2.) ||
               (s.behind>=0 && d-states[s.behind].s<HalfLength(cars[s.behind].type)+HalfLength(type)+2.)) {
                Unlink(car); cars.pop_back(); states.pop_back();
                continue;
            }
            c.p.speed=At(p,d).speed*s.pace*.6;
            s.next=Choose(car);
            Show(car,0.,0.);
        }
    }
    // Nobody begins so fast that he has to stand on his brakes in the first second: he can always
    // come to rest calmly behind the one ahead of him, or before the end of his lane.
    for(int car=0;car<int(cars.size());car++) {
        const State& s=states[car];
        const double half=HalfLength(cars[car].type); double& speed=cars[car].p.speed;
        speed=std::min(speed,std::sqrt(2.*2.4*std::max(0.,paths[s.path].length-s.s-half-1.)));
        if(s.ahead>=0) speed=std::min(speed,std::sqrt(2.*1.4*std::max(0.,states[s.ahead].s-s.s-half-HalfLength(cars[s.ahead].type)-2.5)));
    }
}

// Where each lane and turn runs over the rails of a level crossing.
void RoadNetwork::Bars()
{
    bars.clear();
    for(int i=0;i<int(paths.size());i++) {
        const Path& p=paths[i];
        for(int g=0;g<int(gates.size());g++) {
            const Gate& gate=gates[g];
            const double reach=gate.half+6.;
            if(gate.x<std::min(p.x0,p.x1)-reach || gate.x>std::max(p.x0,p.x1)+reach ||
               gate.y<std::min(p.y0,p.y1)-reach || gate.y>std::max(p.y0,p.y1)+reach) continue;
            const double c=std::cos(gate.yaw),n=std::sin(gate.yaw);
            double before=0.;
            for(double at=0.;at<=p.length;at+=.5) {
                const Spot q=At(p,std::min(at,p.length));
                const double dx=q.x-gate.x,dy=q.y-gate.y,across=dy*c-dx*n,along=dx*c+dy*n;
                if(at>0. && (across>0.)!=(before>0.) && std::abs(along)<gate.half+2.) {
                    // The barrier stands 4.5 m from the middle of the rails, measured square to them.
                    const double skew=std::max(.3,std::abs(std::sin(q.yaw-gate.yaw)));
                    bars.push_back({i,g,at-4.5/skew});
                    break;
                }
                before=across;
            }
        }
    }
}

// The barriers that are down: the car stops in front of them, on this lane or the next.
void RoadNetwork::Barriers(int car,double half,Wish& wish) const
{
    const State& s=states[car];
    const Path& p=paths[s.path];
    const int after=p.from<0?s.next:p.into;
    for(const Bar& b:bars) {
        if(!gates[b.gate].shut) continue;
        double gap=-1e9;
        if(b.path==s.path) gap=b.along-s.s;
        else if(b.path==after) gap=p.length-s.s+b.along;
        gap-=half;
        if(gap<-.5 || gap>140.) continue;   // gone past it already: clear the crossing
        wish.acc=std::min(wish.acc,Follow(car,wish.limit,std::max(gap,.15),0.,1.));
    }
}

// The zebras with somebody on them, and where each lane and turn comes to them: that never changes, so it is kept.
void RoadNetwork::Stripes()
{
    for(Halt& h:halts) h.shut=false;
    for(const Stripe& z:stripes) {
        Halt* found=nullptr;
        for(Halt& h:halts) if(std::abs(h.x-z.x)<.1 && std::abs(h.y-z.y)<.1) { found=&h; break; }
        if(!found) {
            Halt now; now.x=z.x; now.y=z.y;
            const double c=std::cos(z.yaw),n=std::sin(z.yaw),reach=z.half+5.;
            for(int i=0;i<int(paths.size());i++) {
                const Path& p=paths[size_t(i)];
                if(z.x<std::min(p.x0,p.x1)-reach || z.x>std::max(p.x0,p.x1)+reach || z.y<std::min(p.y0,p.y1)-reach || z.y>std::max(p.y0,p.y1)+reach) continue;
                double before=0.;
                for(double at=0.;at<=p.length;at+=.5) {
                    const Spot q=At(p,std::min(at,p.length)); const double dx=q.x-z.x,dy=q.y-z.y,along=dx*c+dy*n,across=dy*c-dx*n;
                    if(at>0. && (along>0.)!=(before>0.) && std::abs(across)<z.half+.5 && std::abs(std::cos(q.yaw-z.yaw))>.6) { now.bars.push_back({i,0,at-3.5}); break; }
                    before=along;
                }
            }
            if(halts.size()>=96) halts.erase(halts.begin());
            halts.push_back(std::move(now)); found=&halts.back();
        }
        found->shut=true;
    }
}

// Somebody walks there: he stops in front of the zebra, on this lane or the next.
void RoadNetwork::Yield(int car,double half,Wish& wish) const
{
    const State& s=states[size_t(car)]; const Path& p=paths[size_t(s.path)]; const int after=p.from<0?s.next:p.into; const double v=std::abs(cars[size_t(car)].p.speed);
    for(const Halt& h:halts) if(h.shut && std::abs(h.x-cars[size_t(car)].p.x)<90. && std::abs(h.y-cars[size_t(car)].p.y)<90.) for(const Bar& b:h.bars) {
        double gap=-1e9;
        if(b.path==s.path) gap=b.along-s.s; else if(b.path==after) gap=p.length-s.s+b.along;
        gap-=half;
        if(gap<-.5 || gap>80. || v*v/12.>gap+1.2) continue;        // over it already, far away, or too close to stop: they look before they go
        wish.acc=std::min(wish.acc,Follow(car,wish.limit,std::max(gap,.15),0.,1.));
    }
}

void RoadNetwork::Build()
{
    halts.clear();
    clock=0.; seed=74096u; frame=ticket=0;
    scene={};
    plans=added;
    rounds.clear();
    for(int town=0;town<wijk::Towns();town++) Town(town);
    Country();
    Weave();
    for(Path& p:paths) { const Spot q=At(p,p.length*.5); p.city=wijk::Planned(q.x,q.y)?wijk::TownAt(q.x,q.y):-1; }
    shut=-1; elsewhere.clear(); guests.clear(); lamps=0.;
    Populate();
    Bars();
    // Settle queues before showing the first frame.
    const bool run=lookout;
    lookout=false;
    for(int k=0;k<200;++k) Step(.1,{9000.,9000.},false,false);
    lookout=run;
}

std::vector<RoadNetwork::Laid> RoadNetwork::Lines() const
{
    std::vector<Laid> out;
    for(const RoadPlan& plan:plans) {
        Laid l; l.line=Drawn(plan).p; l.half=plan.half; l.outer=plan.outer; l.rank=plan.rank;
        for(Waypoint& q:l.line) if(plan.rise==RoadPlan::Land) q.z=Surface(q.x,q.y);
        out.push_back(std::move(l));
    }
    return out;
}
std::vector<RoadNetwork::Meeting> RoadNetwork::Meetings() const
{
    std::vector<Meeting> out;
    for(const Node& n:nodes) out.push_back({n.x,n.y,n.lamps});
    // A roundabout is where everybody stays away from the middle, and somebody goes a good way round it at the same distance.
    std::vector<double> least(nodes.size(),1e9),ring(nodes.size(),1e9);
    for(const Path& p:paths) if(p.from>=0 && p.node>=0 && p.count>1) {
        const Node& n=nodes[size_t(p.node)]; double near=1e9,gone=0.,last=0.; bool on=false;
        const auto far=[&](double s,double& turn) { const Spot q=At(p,s); turn=std::atan2(q.y-n.y,q.x-n.x); return std::hypot(q.x-n.x,q.y-n.y); };
        double turn=0.;
        for(double s=0.;s<=p.length;s+=1.) near=std::min(near,far(s,turn));
        for(double s=0.;s<=p.length;s+=1.) {
            const bool here=far(s,turn)<near+.5;
            if(here && on) gone+=std::abs(std::remainder(turn-last,TwoPi));
            on=here; last=turn;
        }
        least[size_t(p.node)]=std::min(least[size_t(p.node)],near);
        if(gone>1.) ring[size_t(p.node)]=std::min(ring[size_t(p.node)],near);
    }
    for(size_t k=0;k<nodes.size();k++) if(ring[k]>8. && ring[k]<60. && least[k]>ring[k]*.75) out[k].island=ring[k]-4.25;
    return out;
}
std::vector<std::vector<Waypoint>> RoadNetwork::Turns() const
{
    std::vector<std::vector<Waypoint>> out;
    for(const Path& p:paths) if(p.from>=0 && p.node>=0 && p.count>1) {
        std::vector<Waypoint> line; const int n=std::max(2,int(std::ceil(p.length/2.)));
        for(int k=0;k<=n;k++) { const Spot q=At(p,p.length*k/n); line.push_back({q.x,q.y,q.z}); }
        out.push_back(std::move(line));
    }
    return out;
}

double RoadNetwork::MinimumGap() const
{
    double gap=999.;
    for(size_t i=0;i<states.size();++i) {
        const State& s=states[i];
        if(cars[i].loose || s.path<0) continue;
        const Path& p=paths[s.path];
        int front=s.ahead;
        double ahead=front>=0?states[front].s-s.s:0.;
        if(front<0 && p.from>=0) { front=paths[p.into].tail; if(front>=0) ahead=p.length-s.s+states[front].s; }
        else if(front<0 && s.conn>=0) { front=paths[s.conn].tail; if(front>=0) ahead=p.length-s.s+states[front].s; }
        if(front>=0) gap=std::min(gap,ahead-HalfLength(cars[i].type)-HalfLength(cars[front].type));
    }
    return gap;
}

RoadNetwork::Route RoadNetwork::Where(int car) const
{
    Route r;
    const State& s=states[car];
    if(s.path<0) return r;
    const Path& p=paths[s.path];
    r.road=p.road; r.turn=p.turn; r.wide=p.wide; r.eastWest=p.eastWest; r.still=s.still;
    if(p.from>=0) { r.junction=p.node; r.lamps=nodes[p.node].lamps; }
    return r;
}

// ---- Who may go

// Whoever has waited long enough is let in by the others, and so are those behind him. After that
// the bigger road has the right of way again for a while, or nothing would get through there.
bool RoadNetwork::Pushes(const State& s,const Node& node) const
{
    if(s.asked<0.) return false;
    const double waited=clock-s.asked;
    return (waited>s.patience*1.5 && (clock>node.calm || waited>55.)) || (clock<node.open && paths[s.next].yield<node.top-1);
}

// Would `other` cross before `me`?
bool RoadNetwork::First(int other,int me) const
{
    const State &a=states[other],&b=states[me];
    if(a.asked>=0. && !a.able) return false;       // it cannot go anyway
    const Node& node=nodes[paths[b.next].node];
    const auto rank=[&](const State& s) { return paths[s.next].yield+(Pushes(s,node)?10:0); };
    const int mine=rank(b),his=rank(a);
    if(his!=mine) return his>mine;
    if(a.asked<0.) return false;
    return a.asked<b.asked || (a.asked==b.asked && other<me);
}

// The soonest that a car with permission can be at the place where its way meets another.
double RoadNetwork::Arrival(int car,const Zone& k) const
{
    const Path& way=paths[states[car].conn];
    return TimeFor(k.enter-HalfLength(cars[car].type)-.5-Progress(car),cars[car].p.speed,1.1*points[paths[way.from].first].speed);
}

bool RoadNetwork::May(int car)
{
    State& s=states[car];
    const Path &way=paths[s.next],&lane=paths[way.from],&out=paths[way.into];
    const Node& node=nodes[way.node];
    if(shut>=0 && out.city==shut) return s.able=false;           // closed for the race
    const double half=HalfLength(cars[car].type),v=cars[car].p.speed,line=std::max(0.,lane.length-s.s-half);
    const double top=std::max(4.,points[way.first+way.count/2].speed*s.pace);
    s.able=false;
    // Never stop on the crossing: behind it there has to be room for him too, even if everybody
    // who is there or on his way there had to stop.
    const double mine=Berth(cars[car].type);
    bool full=out.filled+out.booked+mine>out.length-1.;
    if(out.filled+mine>out.length-1.) return false;
    if(clock<out.asks && out.filled+out.booked+mine>out.halt) return false;      // somebody is let past there
    if(out.tail>=0 && cars[out.tail].p.speed<2.5) {
        const double space=states[out.tail].s-HalfLength(cars[out.tail].type);
        if(space<mine) return false;
        full|=space-out.booked<mine;
    }
    if(node.lamps) {
        // The light has to be good when he gets there, not only when he looks.
        const double there=TimeFor(line,v,top);
        const Signal now=TrafficLight(node.x,node.y,lane.eastWest,clock+lamps),then=TrafficLight(node.x,node.y,lane.eastWest,clock+lamps+there+.1);
        if(then==Signal::Stop || (now==Signal::Stop && there>1.2)) return false;
        if(then==Signal::Amber && v<3. && way.turn>=0) return false;
    }
    // When he stands in that lane, the queue in front of him ends where he is.
    if(s.tier==0 && !things.empty()) {
        const double stop=Free(out,car);
        if(stop<out.length) {
            double queue=out.booked+mine;
            for(int j=out.tail;j>=0 && states[j].s<stop;j=states[j].ahead) queue+=Berth(cars[j].type);
            full|=queue>stop-1.;
        }
    }
    // From here on he could go if the others let him, and after a while they do.
    s.able=true;
    if(full) return false;
    // Somebody waits for an empty crossing to get round something in the way: he goes next.
    // Who stands at the line already may go first: the others stay back and leave the corners free.
    if(node.claim>=0 && node.claim!=car && clock<node.until && line>3.) return false;
    // Cars that are on the crossing already, or cannot stop any more.
    for(int j:node.inside) {
        if(states[j].wide) return false;       // he goes round something, and needs the whole crossing
        const Zone* k=Between(s.next,car,states[j].conn,j);
        if(!k || paths[states[j].conn].from==way.from) continue;       // the one in front of me
        const double left=k->leave+HalfLength(cars[j].type)+.5-Progress(j);
        if(left<=0.) continue;
        // On a roundabout: behind somebody who is past already there is room, when he keeps going. And in front of him
        // as soon as my tail is in.
        const double nose=HalfLength(cars[j].type);
        if(k->along && Progress(j)-nose>k->enter+1.) {
            const double t=TimeFor(line+k->from,v,top)+(v<.5?s.react:0.),his=cars[j].p.speed;
            if(Progress(j)-k->enter+std::min(his,6.)*t*.7>half+nose+4.+.4*v) continue;
        }
        const double until=k->along?std::min(double(k->until),k->from+2.+.4*std::min(v,8.)):double(k->until);
        // Slip through in front of him when he is still far away, or else go after him.
        if(TimeFor(line+until+2.*half,v,top)+(v<.5?s.react+.4:0.)+(k->along?.6:1.3)<Arrival(j,*k)) continue;
        const double speed=cars[j].p.speed,gone=TimeFor(left,speed,std::max(4.,double(points[paths[states[j].conn].first].speed)))+(speed<1.?.6:0.);
        if(gone+.5>TimeFor(line+k->from,v,top)) return false;
    }
    // And those that go first when they arrive.
    for(const Clash& clash:way.clashes) {
        const Path& other=paths[clash.other];
        if(other.from==way.from) continue;
        int j=paths[other.from].head;
        while(j>=0 && states[j].conn>=0) j=states[j].behind;
        if(j<0 || states[j].next!=clash.other || !First(j,car)) continue;
        const Zone& k=clash.zone[cars[car].type==Body::Bus || cars[j].type==Body::Bus];
        if(k.until<0.f) continue;
        if(node.lamps && TrafficLight(node.x,node.y,paths[other.from].eastWest,clock+lamps)==Signal::Stop) continue;
        const double his=paths[other.from].length-states[j].s-HalfLength(cars[j].type);
        const double comes=TimeFor(std::max(0.,his)+k.enter,cars[j].p.speed,std::max(4.,double(points[other.first].speed)));
        const double until=k.along?std::min(double(k.until),k.from+2.+.4*std::min(v,8.)):double(k.until);
        if(comes<TimeFor(line+until+2.*half,v,top)+(k.along?.3:.8)) return false;
    }
    return true;
}

// Has he parked on the crossing, right in this way over it?
bool RoadNetwork::Blocked(int car,int way) const
{
    const Path& p=paths[way];
    for(const Thing& t:things) {
        if(t.made==2 || t.x<p.x0-5. || t.x>p.x1+5. || t.y<p.y0-5. || t.y>p.y1+5. || SquareOf(t.vx)+SquareOf(t.vy)>2.6) continue;
        double nearest=1e18;
        Spot best{};
        for(int i=0,n=std::max(2,int(p.length/1.5));i<=n;i++) {
            const Spot q=At(p,p.length*i/n);
            const double d=SquareOf(t.x-q.x)+SquareOf(t.y-q.y);
            if(d<nearest) { nearest=d; best=q; }
        }
        const double c=std::cos(best.yaw),s=std::sin(best.yaw),dx=t.x-best.x,dy=t.y-best.y;
        const double cr=std::abs(std::cos(t.yaw-best.yaw)),sr=std::abs(std::sin(t.yaw-best.yaw));
        const double side=dy*c-dx*s,need=t.halfL*sr+t.halfW*cr+HalfWidth(cars[car].type)+(t.foot?.85:.45)+
            .5*SquareOf(HalfLength(cars[car].type))*std::abs(best.bend)+states[car].extra;
        if(std::abs(dx*c+dy*s)>t.halfL*cr+t.halfW*sr+1.5 || std::abs(t.z-best.z)>3.1) continue;
        if(side+need>p.right+.05 && side-need<-p.left-.05) return true;
    }
    return false;
}

// How much of a lane is free before something that stands in it, like him on foot.
double RoadNetwork::Free(const Path& lane,int car) const
{
    double free=lane.length;
    // What he built just past a crossing keeps nobody at the line for minutes: a bus cannot turn round there, so after a while it goes up to it.
    const bool enough=states[car].still>30.;
    for(const Thing& t:things) {
        if(t.made==2 || (t.made && enough) || t.x<lane.x0-6. || t.x>lane.x1+6. || t.y<lane.y0-6. || t.y>lane.y1+6. || SquareOf(t.vx)+SquareOf(t.vy)>2.6) continue;
        for(double at=0.;at<std::min(free,140.);at+=2.) {
            const Spot q=At(lane,at);
            const double c=std::cos(q.yaw),n=std::sin(q.yaw),dx=t.x-q.x,dy=t.y-q.y;
            if(std::abs(dx*c+dy*n)>1.01 || std::abs(t.z-q.z)>3.1) continue;
            const double cr=std::abs(std::cos(t.yaw-q.yaw)),sr=std::abs(std::sin(t.yaw-q.yaw));
            if(std::abs(dy*c-dx*n)<t.halfL*sr+t.halfW*cr+HalfWidth(cars[car].type)+(t.foot?.9:.5)) {
                free=std::max(0.,at-t.halfL*cr-t.halfW*sr-(t.foot?8.:4.));      // the first one keeps away from it
                break;
            }
        }
    }
    return free;
}

// Is nobody else busy on the crossing?
bool RoadNetwork::Alone(int car) const
{
    const State& s=states[car];
    const Path& way=paths[s.conn>=0?s.conn:s.next];
    for(int j:nodes[way.node].inside) {
        const State& other=states[j];
        if(j==car || (paths[other.conn].from==way.from && !other.wide)) continue;
        if(other.wide || cars[j].p.speed>.3 || other.path==other.conn) return false;
    }
    return true;
}

// ---- Driving

// The Intelligent Driver Model: what a driver does with his right foot for what is in front.
double RoadNetwork::Follow(int car,double limit,double gap,double lead,double rest) const
{
    const State& s=states[car];
    const double v=cars[car].p.speed;
    const double want=rest+std::max(0.,v*s.headway+v*(v-lead)/(2.*std::sqrt(s.pull*s.ease)));
    const double free=1.-SquareOf(SquareOf(v/std::max(limit,.5)));
    return s.pull*(std::max(-2.,free)-SquareOf(want/std::max(gap,.15)));
}

void RoadNetwork::Think(int car,double dt)
{
    State& s=states[car];
    Driver& c=cars[car];
    s.thought=clock;
    const double away=std::hypot(c.p.x-scene.last.x,c.p.y-scene.last.y);
    s.tier=away<scene.reach?0:away<850.?1:2;
    const double v=c.p.speed,half=HalfLength(c.type);
    if(paths[s.path].from<0 && s.next<0) s.next=Choose(car);
    s.still=v<.2?s.still+dt:0.;
    const Path& p=paths[s.path];
    const bool lane=p.from<0;
    const int after=lane?s.next:p.into;
    const double run=p.length-s.s;
    Wish wish{At(p,s.s).speed*s.pace,9.,false,false};
    wish.limit=std::min(wish.limit,std::sqrt(SquareOf(points[paths[after].first].speed*s.pace)+3.4*std::max(0.,run-1.)));
    // Two crossings close together: over the first one no faster than he can stop before the second.
    if(!lane) if(const double next=paths[p.into].length;next<50.) wish.limit=std::min(wish.limit,std::sqrt(5.2*std::max(1.,run+next-half-1.)));
    s.room=1e9;
    s.waits=false;
    const double wander=s.tier<2 && lane?.16*std::sin(s.trip*.021+s.phase)+.08*std::sin(s.trip*.057+2.*s.phase):0.;
    s.goal=wander;
    const Mood before=c.mood;
    c.mood=Mood::Calm;
    if(!things.empty()) Mind(car,dt,wish);
    // In the queue behind something he built: after a while they turn round as well.
    if(lane && s.tier==0 && s.still>12.+s.patience) for(const Lump& l:built)
        if(std::abs(l.at.x-c.p.x)<140. && std::abs(l.at.y-c.p.y)<140.) { s.about=true; break; }
    if(wish.hurry) wish.limit=std::max(wish.limit,18.);
    if(c.mood!=Mood::Waits) c.waiting=before==Mood::Waits && v<.3 && s.jam?c.waiting:0.;

    // The cars in front: in this lane, round the corner, and those that leave it the other way.
    const auto behind=[&](int j,double gap) {
        gap-=half+HalfLength(cars[j].type);
        // A little more room behind somebody who may have to back up to get round something.
        wish.acc=std::min(wish.acc,Follow(car,wish.limit,gap,cars[j].p.speed,1.9+.5*s.react+(states[j].tight?1.6:0.)));
        s.room=std::min(s.room,gap-.45);
    };
    if(s.ahead>=0) behind(s.ahead,states[s.ahead].s-s.s);
    if(!bars.empty()) Barriers(car,half,wish);
    if(!stripes.empty()) Yield(car,half,wish);
    if(!lane || (s.ahead<0 && run<v*4.+25.)) {
        const Path& from=lane?p:paths[p.from];
        const int mine=lane?s.next:s.path;
        const double done=lane?-run:s.s;
        bool own=s.ahead>=0;
        for(int k=0;k<from.choices;k++) {
            const int way=from.ways+k;
            int t=paths[way].tail;
            if(way==mine) { if(lane && t>=0) { behind(t,states[t].s-done); own=true; } continue; }
            // The first one ahead there. Who is beside me already does not count: our ways part.
            while(t>=0 && states[t].s-done<half+HalfLength(cars[t].type)-1.) t=states[t].ahead;
            if(t<0) continue;
            const Zone* fork=Between(mine,car,way,t);
            // Whoever goes round something on his way out sticks into my way for longer.
            if(fork && states[t].s-HalfLength(cars[t].type)<fork->leave+2.4*std::max(0.,std::abs(states[t].e)-.3)) behind(t,states[t].s-done);
        }
        if(!own) {
            const Path& conn=paths[mine];
            const int t=paths[conn.into].tail;
            if(t>=0) behind(t,conn.length-done+states[t].s);
        }
    }
    const auto sticksOut=[&](const Path& mine,double base) {
        // Somebody is changing lanes, or moves over for him: whoever sticks out into my lane, or
        // into the way back to it, counts as a car in front.
        const Path& q=paths[mine.beside];
        const double apart=q.offset-mine.offset,from=base>0.?s.s-base:Abreast(mine,s.s,q);
        for(int j=q.tail;j>=0;j=states[j].ahead) {
            const double d=states[j].s-from;
            if(d<=0.) continue;
            if(d>v*4.+30.) break;
            const double side=apart+states[j].e-s.e,then=apart+states[j].e-s.goal;
            if(std::min(std::abs(side),side*then<0.?0.:std::abs(then))<HalfWidth(c.type)+Breadth(j)+.3) { behind(j,d); break; }
            // And somebody who has been waiting for a gap gets one.
            if(states[j].shift==-mine.side && states[j].stand>1.5 && car%3 && d>half+9.+v*v/4.)
                wish.acc=std::min(wish.acc,Follow(car,wish.limit,d-half-6.,cars[j].p.speed,3.));
        }
    };
    if(p.beside>=0 && (p.astray || paths[p.beside].astray || (s.tier==0 && scene.pace<3.))) sticksOut(p,0.);
    if(after>=0 && paths[after].beside>=0 && paths[paths[after].beside].astray && run<v*4.+30.) sticksOut(paths[after],p.length);
    // Somebody from the other side who stands or comes in my lane, here or in the next one.
    const auto oncoming=[&](const Path& mine,double to) {
        if(mine.facing<0 || !paths[mine.facing].astray || to>v*5.+40.) return;
        const Path& f=paths[mine.facing];
        for(int j=f.head;j>=0;j=states[j].behind) {
            if(states[j].e>-1.) continue;
            const double side=-(mine.offset+f.offset)-states[j].e-(to>0.?0.:s.e),d=to+(1.-states[j].s/f.length)*mine.length;
            if(std::abs(side)>HalfWidth(c.type)+Breadth(j)+.35 || d<half || d>v*5.+40.) continue;
            wish.acc=std::min(wish.acc,Follow(car,wish.limit,d-half-HalfLength(cars[j].type)-6.,-cars[j].p.speed*.5,2.));
            wish.sudden=true;
        }
    };
    if(lane) oncoming(p,-s.s);
    else oncoming(paths[p.into],p.length-s.s);
    if(lane && s.next>=0) oncoming(paths[paths[s.next].into],run+paths[s.next].length);

    if(lane && clock<p.asks)
        if(const double line=p.halt-s.s-half;line>v*v/4.) wish.acc=std::min(wish.acc,Follow(car,wish.limit,line,0.,.7));
    if(lane) {
        const double line=run-half;
        if(s.conn>=0 && s.booked>0.) {
            // Still time to stop: a light that changes after all, or somebody who stands in the way.
            const bool stops=line>.3+.3*v && v*v<2.*4.*(line-.2*v);
            // Counted in the same way as in May(), or he would get and lose permission all the time.
            const Path& way=paths[s.conn];
            if(stops && nodes[p.node].lamps && TrafficLight(nodes[p.node].x,nodes[p.node].y,p.eastWest,
               clock+lamps+TimeFor(line,v,std::max(4.,points[way.first+way.count/2].speed*s.pace)))==Signal::Stop) Release(car);
            else if(stops && v<.2 && clock-s.since>2.2+s.react) Release(car);
            else if(stops && s.tier==0 && !s.wide && !things.empty()) {
                const auto& inside=nodes[p.node].inside;
                if(s.wall || Blocked(car,s.conn) || std::any_of(inside.begin(),inside.end(),[&](int j) { return states[j].wide; })) Release(car);
            }
        }
        if(s.conn<0) {
            const bool front=s.ahead<0 || states[s.ahead].conn>=0;
            if(front && line<v*v/4.2+v*1.1+9.) {
                if(s.asked<0.) s.asked=clock;
                // Whoever gets nowhere goes another way.
                if(s.still>s.patience+9. && p.choices>1 && clock-s.tried>7. && !(c.mood==Mood::Waits)) {
                    s.tried=clock;
                    s.next=Choose(car,s.next);
                }
                bool free=true;
                if(s.tier==0 && !things.empty() && (s.wall || Blocked(car,s.next))) {
                    // He stands in the way on the crossing. Another turn will do as well, and without
                    // one he goes the long way round him once there is nobody else.
                    if(v<4. && clock-s.tried>1.) {
                        s.tried=clock;
                        int open=-1,many=0;
                        for(int k=0;k<p.choices;k++) if(!Blocked(car,p.ways+k) && Random()*++many<1.) open=p.ways+k;
                        if(open>=0) { s.wall&=open==s.next; s.next=open; }
                    }
                    free=!s.wall && !Blocked(car,s.next);
                    Node& node=nodes[p.node];
                    if(!free && s.still>2.+.4*s.patience) {
                        if((clock>s.backed || (node.claim==car && clock<node.until)) && Alone(car)) s.wide=free=true;
                        // At a busy crossing that never happens by itself: after a while the others let him.
                        else if(s.still>20. && clock>node.until+8.) { node.claim=car; node.until=clock+12.; }
                    }
                    if(node.claim==car && (free || s.wide)) node.until=std::min(node.until,clock+1.);
                    // No way past him after all this time: then he turns round and drives back.
                    if(!free && std::max(s.still,s.stand)>45.+s.patience && Distance(c.p,scene.last)>6.) s.about=true;
                }
                if(free && May(car)) Grant(car);
                else s.wide=false;
            }
            if(s.conn<0) {
                // When he cannot get over the crossing in this lane he stays so far back that he can
                // still get into the next one.
                // Somebody goes the long way round something on the crossing: leave him room to get back.
                const auto& those=nodes[p.node].inside;
                const Node& here=nodes[p.node];
                const bool goesRound=std::any_of(those.begin(),those.end(),[&](int j) { return states[j].wide; }) ||
                    (here.claim>=0 && here.claim!=car && clock<here.until);
                const double keep=(s.wall && p.beside>=0?Aside:0.)+(goesRound?std::clamp(line-v*v/4.,0.,12.):0.);
                wish.acc=std::min(wish.acc,Follow(car,wish.limit,line+.3-keep,0.,.7));
                s.room=std::min(s.room,line);
            }
        }
    }
    if(s.conn>=0 && s.booked>0.) {
        // Nobody should be in the way now, but if somebody is, the one who came later stops,
        // unless he is there already or gets through long before the other arrives.
        const double done=lane?-run:s.s;
        for(int j:nodes[paths[s.conn].node].inside) {
            if(j==car || paths[states[j].conn].from==paths[s.conn].from) continue;
            const Zone* k=Between(s.conn,car,states[j].conn,j);
            if(!k) continue;
            // Both go into the same lane: once the other one is in it ahead of me, I only follow him.
            if(!k->along && paths[states[j].conn].into==paths[s.conn].into) {
                const double there=k->from+Progress(j)-k->enter;      // where he is, counted along my way
                if(there-HalfLength(cars[j].type)>k->from+1. && there>done) { behind(j,there-done); continue; }
                if(done-half>k->from+1. && done>there) continue;        // and he follows me when I am: else the two of them stood there for ever
            }
            // On a roundabout: who is on the shared piece ahead of me I follow, and who comes behind me follows me.
            if(k->along) {
                const double there=k->from+Progress(j)-k->enter,his=HalfLength(cars[j].type);
                if(Progress(j)-his>k->leave) continue;
                if(there-his>k->from+1. && there>done) { behind(j,there-done); continue; }
                if(done-half>k->from+1. && done>there) continue;
            }
            const double until=k->along?std::min(double(k->until),k->from+4.+2.*half):double(k->until);
            // Beside its own line it needs more room than the zone was made for.
            const double wider=std::max(0.,std::abs(states[j].e)-.5)+std::max(0.,std::abs(s.e)-.5);
            const double gap=k->from-wider-done-half,his=Progress(j),nose=HalfLength(cars[j].type);
            if(gap<-.4 || his-nose>k->leave+wider) continue;
            // Nobody keeps giving way to somebody who stands still himself: that would make a ring
            // of cars that all wait for each other.
            const bool out=his+nose<k->enter+.45;
            if(out && s.still>2. && states[j].still>2.) continue;
            if(states[j].order>s.order?out:TimeFor(until+half-done,v,std::max(4.,wish.limit))+.6<Arrival(j,*k)) continue;
            const double need=v*v/(2.*std::max(.25,gap-.2));
            if(need>6. && his+nose<k->enter-wider-1.) continue;       // too late to stop: the other one sees him
            if(need>1.6) wish.acc=std::min(wish.acc,-need*1.1);
            if(gap<4.) wish.limit=std::min(wish.limit,1.5*std::max(0.,gap-.1));
            if(gap<1.5) s.room=std::min(s.room,std::max(v*v/18.,gap+.3));
            wish.sudden|=need>6.;
        }
    }
    if(lane && p.beside>=0) Change(car,dt,wish);

    if(clock<s.hold) wish.acc=std::min(wish.acc,-1.);
    // Into motion: never faster than the road allows, and the foot moves gradually.
    double acc=std::min(wish.acc,v<wish.limit?s.pull*(1.-SquareOf(SquareOf(v/wish.limit))):std::max(-3.,(wish.limit-v)*1.8));
    if(wish.hurry && acc>0.) acc=4.5;
    acc=std::clamp(acc,wish.sudden?-9.5:-6.2,wish.hurry?4.5:s.pull);
    if(v<.05) {
        // Standing: it takes a moment before he sees that he can go.
        s.ready=acc>.2?s.ready+dt:0.;
        if(s.ready<s.react) acc=std::min(acc,0.);
        if(acc<=.2) { acc=std::min(acc,0.); s.acc=std::min(s.acc,0.); }
    } else s.ready=0.;
    if(v<.4 && acc<.1) acc=std::min(acc,-.8);
    const double jerk=acc<s.acc?(wish.sudden?90.:14.):wish.hurry?25.:5.;
    s.acc=Approach(s.acc,acc,jerk*dt);

    // What the others can see of his plans.
    double blink=0.;
    if(s.shift) blink=s.shift;
    else if(!lane) blink=p.turn;
    else if(paths[s.next].turn && run<std::max(34.,v*3.6)) blink=paths[s.next].turn;
    else if(std::abs(s.goal-s.e)>1. || (c.mood==Mood::GoesRound && std::abs(s.goal)>1.)) blink=std::copysign(1.,std::abs(s.goal-s.e)>1.?s.goal-s.e:s.goal);
    c.indicate=blink;
    if(s.still>75. && s.tier==2) Respawn(car,scene.last);        // a knot that nobody sees
}

// ---- Two lanes: overtaking

// The place on lane q that lies right beside this one on lane p. In a bend the inner lane is the shorter one: the same number of metres is somewhere else there.
double RoadNetwork::Abreast(const Path& p,double s,const Path& q) const
{
    double at=std::clamp(s/p.length*q.length,0.,q.length);
    const Spot mine=At(p,s);
    for(int k=0;k<3;k++) { const Spot there=At(q,at); at=std::clamp(at+(mine.x-there.x)*std::cos(there.yaw)+(mine.y-there.y)*std::sin(there.yaw),0.,q.length); }
    return at;
}

bool RoadNetwork::Safe(int car) const
{
    const State& s=states[car];
    const Path &p=paths[s.path],&q=paths[p.beside];
    const double v=cars[car].p.speed,half=HalfLength(cars[car].type),mine=Abreast(p,s.s,q);
    if(p.length-s.s<(s.jam?9.:std::max(18.,v*2.4)) || s.s<half+3. || (s.s<40. && q.booked>0.) ||
       q.filled+q.booked+Berth(cars[car].type)>q.length-2.) return false;
    int ahead=q.head,behind=-1;
    for(int j=q.tail;j>=0;j=states[j].ahead) {
        if(states[j].s>=mine) { ahead=j; break; }
        behind=j; ahead=-1;
    }
    if(q.tail<0) ahead=-1;
    // From standstill he needs a few metres in front of him to steer out of his lane.
    if(v<3. && s.room<3.8) return false;
    if(ahead>=0) {
        const double gap=states[ahead].s-mine-half-HalfLength(cars[ahead].type),u=cars[ahead].p.speed;
        if(gap<6.5+.3*v+SquareOf(std::max(0.,v-u))/5.) return false;
    }
    if(behind>=0) {
        const double gap=mine-states[behind].s-half-HalfLength(cars[behind].type),u=cars[behind].p.speed;
        // Somebody who stands still there may well be waiting for me.
        if(gap<(u<.3?.8:2.5)+.45*u+SquareOf(std::max(0.,u-v))/4.5) return false;
    }
    return true;
}

void RoadNetwork::Change(int car,double dt,const Wish& wish)
{
    State& s=states[car];
    const Path &p=paths[s.path],&q=paths[p.beside];
    const double v=cars[car].p.speed,half=HalfLength(cars[car].type);
    s.mind-=dt;
    if(s.shift) {
        // He indicates first, then waits for a gap, and gives up when none comes.
        s.blink-=dt;
        if(s.conn>=0 || s.blink<-9.) { s.shift=0; s.mind=2.; return; }
        if(s.blink>0. || !Safe(car)) return;
        const double at=std::clamp(Abreast(p,s.s,q),.01,q.length-.01),e=s.e-(q.offset-p.offset);
        const int to=p.beside;
        Unlink(car);
        s.e=e; s.goal=0.; s.shift=0; s.mind=3.5+2.*Random(); s.next=-1; s.asked=-1.;
        if(!s.strays) s.strays=true;
        Link(car,to,at);
        s.next=Choose(car);
        return;
    }
    if(s.mind>0. || s.conn>=0 || s.shut || (std::abs(s.e)>.8 && !s.jam) || (v<2. && !s.jam)) return;
    s.mind=.5+.5*Random();
    if(p.length-s.s<(s.jam?10.:std::max(26.,v*4.2)) || s.s<half+3.) return;
    // Would it go better over there? The middle lane is for overtaking, so he is quick to go back.
    double there=s.pull*(1.-SquareOf(SquareOf(v/std::max(1.,wish.limit))));
    const double mine=Abreast(p,s.s,q);
    for(int j=q.tail;j>=0;j=states[j].ahead) if(states[j].s>mine) {
        there=std::min(there,Follow(car,wish.limit,states[j].s-mine-half-HalfLength(cars[j].type),cars[j].p.speed,2.));
        break;
    }
    if(s.goal*p.side<-1. && !s.jam) return;
    if(paths[s.next].turn && !s.jam) return;       // from there he could not get round his corner
    const double here=std::min(wish.acc,s.pull*(1.-SquareOf(SquareOf(v/std::max(1.,wish.limit)))));
    if(there-here>(s.shy?-9.:p.side>0?.12:.45) && there>(s.shy?-1.5:-.5)) { s.shift=p.side; s.blink=.7+.5*Random(); }
}

// ---- The player

void RoadNetwork::Look(const Pose& player,bool onFoot,bool horn,double dt)
{
    scene.held=horn?scene.held+dt:0.;
    scene.horn=horn;
    scene.siren=scene.held>.5;
    scene.foot=onFoot;
    scene.quiet=std::max(0.,scene.quiet-dt);
    const double pace=std::abs(player.speed);
    scene.gain+=(std::clamp((pace-scene.pace)/dt,0.,30.)-scene.gain)*std::min(1.,dt*8.);   // how hard he pulls up
    scene.pace=pace;
    scene.way=player.speed<0.?player.yaw+TwoPi*.5:player.yaw;
    // He is on the run-up to a ramp.
    scene.opening=false;
    for(const Ramp& ramp:Ramps) {
        const double along=((ramp.north?player.y:player.x)-ramp.start)*ramp.dir;
        const double across=(ramp.north?player.x:player.y)-ramp.y;
        scene.opening|=!onFoot && ramp.base>1. && along> -230. && along<ramp.run && std::abs(across)<10. &&
            (ramp.north?std::sin(player.yaw):std::cos(player.yaw))*ramp.dir>.7;
    }
    scene.keen=!onFoot && (scene.opening || lookout || scene.siren);
    scene.rush=scene.keen || (!onFoot && (pace>23. || (scene.gain>7. && pace>3.)));
    scene.reach=onFoot?110.:std::clamp(scene.pace*3.6,130.,270.);
    if(std::hypot(player.x-scene.last.x,player.y-scene.last.y)>60.) { for(State& s:states) s.tier=0; scene.landed=3; }   // he was somewhere else a moment ago
    scene.last=player;
    things.clear();
    if(std::abs(player.x)<8000.) {
        const double turn=player.yaw,c=std::cos(turn),s=std::sin(turn);
        things.push_back({player.x,player.y,player.z,turn,player.speed*c,player.speed*s,onFoot?.4:rideLength*.5,onFoot?.4:rideWidth*.5,
                          true,onFoot,player.z-Under(player.x,player.y,player.z)<4.});
    }
    for(const Other& o:others) things.push_back({o.p.x,o.p.y,o.p.z,o.p.yaw,o.p.speed*std::cos(o.p.yaw),o.p.speed*std::sin(o.p.yaw),o.halfL,o.halfW,false,o.foot,false});
    for(const Pose& h:hazards) things.push_back({h.x,h.y,h.z,h.yaw,0.,0.,2.45,1.05,false,false,false});
    for(const Lump& l:built) things.push_back({l.at.x,l.at.y,l.at.z,l.at.yaw,0.,0.,l.halfL,l.halfW,false,false,false,l.loose?2:1});
    for(int i:adrift) {
        const Pose& q=cars[i].p;
        if(q.x>8000.) continue;
        things.push_back({q.x,q.y,q.z,q.yaw,q.speed*std::cos(q.yaw)*.5,q.speed*std::sin(q.yaw)*.5,HalfLength(cars[i].type),HalfWidth(cars[i].type)+.1,false,false,false});
    }
    // He has just been set down here, with his car beside him. Whoever drives in that place, or could no longer brake for it, is somewhere else as well:
    // a taxi stood right through his own car.
    if(scene.landed>0) {
        --scene.landed;
        for(int i=0;i<int(cars.size());++i) {
            const Pose at=cars[i].p;
            if(cars[i].loose || std::abs(at.x-player.x)>120. || std::abs(at.y-player.y)>120.) continue;
            const double co=std::cos(at.yaw),si=std::sin(at.yaw),v=std::abs(at.speed),halfL=HalfLength(cars[i].type),halfW=HalfWidth(cars[i].type);
            for(const Thing& t:things) {
                if(std::abs(t.z-at.z)>4.) continue;
                const double dx=t.x-at.x,dy=t.y-at.y,along=dx*co+dy*si,side=dy*co-dx*si;
                const double c=std::abs(std::cos(t.yaw-at.yaw)),s=std::abs(std::sin(t.yaw-at.yaw)),deep=halfL+c*t.halfL+s*t.halfW,wide=halfW+s*t.halfL+c*t.halfW;
                // And who is changing lanes: he is on his way to the middle of his new one.
                const double line=std::abs(states[size_t(i)].e)<5.?side+states[size_t(i)].e:side,near=side*line<0.?0.:std::min(std::abs(side),std::abs(line));
                if(along>-deep-.6 && along<deep+1.5+v*.6+v*v/9. && near<wide+.5) { Respawn(i,player); break; }
            }
        }
    }
}

// Is the other side of the road free for long enough to pass something over a stretch?
bool RoadNetwork::Clear(int car,double stretch) const
{
    const State& s=states[car];
    const Path &p=paths[s.path],&f=paths[p.facing];
    const double here=f.length*(1.-s.s/p.length),until=here-stretch;
    if(until<(s.stand>18.?0.:12.) || (until<45. && f.booked>0.)) return false;
    for(int j=f.head;j>=0;j=states[j].behind) {
        if(states[j].s>here+10.) continue;
        if(states[j].s>until-8.-cars[j].p.speed*std::min(6.5,1.5+stretch/5.)) return false;
    }
    return true;
}

// He comes up from behind, drives towards me on my side, or wants to get through with his horn.
void RoadNetwork::Mirror(int car,double along,double side,double speed,double need,Wish& wish,double& goal)
{
    State& s=states[car];
    Driver& c=cars[car];
    // Straight over a crossing he stays beside the same line.
    const Path& p=paths[s.path].from<0?paths[s.path]:paths[paths[s.path].from];
    const double v=c.p.speed,closing=speed-v;
    if(scene.horn && (along<0. || scene.pace>1.) && std::abs(side)<14. && along<(scene.siren?110.:50.) && along>-160.) s.courtesy=scene.siren?1.2:3.;
    bool give=s.courtesy>0. && std::abs(side)<(p.wide?8.5:6.5) && along<(speed<-1.?110.:6.);
    if(along<4.) {
        // How long until he is here, when he goes on pulling up like this?
        const double space=std::max(0.,-along-5.),gain=speed>1.?scene.gain:0.;
        const double time=gain>1.?(std::sqrt(closing*closing+2.*gain*space)-closing)/gain:closing>1.?space/closing:99.;
        // On the boulevard both lanes move over, so that there is a third one between them.
        give|=time<(scene.rush?6.:2.6) && std::abs(side)<(p.wide && scene.rush?6.8:need+.5);
        give|=along>-12. && std::abs(side)<need+.3;
    } else if(speed<-3. && along<(v-speed)*3.2) give|=std::abs(side)<need+1.;
    if(!give) return;
    const double most=p.beside<0?p.right:p.side>0?2.75:std::min(p.right,2.4);
    const double right=side+need,left=side-need;
    if(scene.siren || (p.wide && scene.rush)) goal=std::max(most*.9,std::min(right,most));
    else if(right<=most) goal=std::max(goal,right);
    else if(left>=-p.left) goal=std::min(goal,left);
    else goal=most;
    c.mood=Mood::MakesRoom;
    // Nobody turns left in front of him now: rather straight on then.
    if(scene.rush && along<0. && s.path>=0 && paths[s.path].from<0 && s.conn<0 && !s.shift && paths[s.next].turn<0 && p.choices>1) s.next=Choose(car,s.next);
    if(scene.siren) wish.limit=std::min(wish.limit,std::abs(along)<75.?5.5:9.);
    else if(speed<-3. && along>0.) { wish.limit=std::min(wish.limit,6.); wish.acc=std::min(wish.acc,-2.); }
}

// Does my way cross his, and will he be there? One driver in four does not look at side roads,
// except during a timed run, before a ramp or when he hears a siren.
void RoadNetwork::Cross(int car,const Thing& him,Wish& wish,bool& stopped)
{
    State& s=states[car];
    const double v=cars[car].p.speed,half=HalfLength(cars[car].type);
    const bool keen=scene.keen,waited=s.waits;
    const double hx=std::cos(scene.way),hy=std::sin(scene.way);
    const double far=scene.pace*(him.foot?1.6:scene.rush?4.4:3.)+(him.foot?.8:scene.opening?60.:keen?30.:10.);
    const double rim=him.foot?.5:keen?1.7:.9,wide=HalfWidth(cars[car].type);
    const double look=std::clamp(v*v/6.+v*1.2+12.,16.,64.);
    // Follow its own way: where does it come rather close, where would he be hit, where is it past?
    double in=-1.,hit=-1.,out=-1.,his=0.,spare=0.;
    bool begun=false,nears=false;
    for(double d=0.;d<look+18.;) {
        Spot q;
        if(!Along(car,d,q)) break;
        const double rx=q.x-std::sin(q.yaw)*s.e-him.x,ry=q.y+std::cos(q.yaw)*s.e-him.y,u=rx*hx+ry*hy,w=std::abs(ry*hx-rx*hy);
        const double askew=std::abs(std::sin(q.yaw-scene.way)),body=him.halfW+wide*std::abs(std::cos(q.yaw-scene.way))+half*askew;
        const bool ahead=u>-him.halfL-half && u<far,struck=ahead && w<body+.2,close=struck || (ahead && askew>.42 && w<body+rim);
        if(d<=0. && struck) {
            // In his way already, or with its nose against it. Straight on it can only move over.
            const Path& way=paths[s.path];
            if(way.from<0 || (!way.turn && askew<=.42)) return;
            begun=true;
            spare=w-body;
            nears=(ry*hx-rx*hy)*std::sin(q.yaw-scene.way)<0.;
        }
        if(close && in<0.) {
            if(d>look) return;
            in=d; his=u;
        }
        if(struck && hit<0.) hit=d;
        if(begun?!struck:!close && in>=0.) { out=d; break; }
        d+=in<0.?std::max(.75,(w-body-rim)*.8):.75;
    }
    if(in<0.) return;
    double space=in-.3;
    // How long it will be until he is there, if he goes on pulling up like this.
    const double gain=std::max(scene.gain,keen?15.:.5),comes=std::max(0.,his-him.halfL);
    const double soon=(std::sqrt(scene.pace*scene.pace+2.*gain*comes)-scene.pace)/gain;
    if(begun) {
        if(soon>3.5 || him.foot) return;
        // Get on with it, or stay where it is when it would not be over in time.
        const double clears=out<0.?99.:(std::sqrt(v*v+9.*out)-v)/4.5;
        if(nears && spare-v*v/17.>-.7 && clears+.3>soon) {
            wish.acc=std::min(wish.acc,-9.);
            wish.sudden=true;
            s.waits=stopped=true;
        } else wish.hurry=true;
        return;
    }
    if(out<0.) out=in+2.*(him.halfW+half);
    const auto hurry=[&] { if(!him.foot && soon<3.5) wish.hurry=true; };
    if(space<.1) {
        // Its nose is close to his line but not on it. Then it stands still right here, if it can.
        const double left=hit<0.?9.:hit-.15;
        if(v*v>2.*8.*std::max(.02,left)) { hurry(); return; }
        space=std::min(left,.4);
    } else if(!scene.opening) {
        const double top=std::max(5.,wish.limit);
        if(TimeFor(out,v,top)+(him.foot?.8:keen?2.2:1.2)<soon) return;
        if(!keen && (his+him.halfL+2.5)/std::max(.5,scene.pace)+.4<TimeFor(std::max(0.,space),v,top)) return;
    }
    // Once it brakes it goes on braking. Too late to stop: then it drives on.
    if(!waited && v*v>2.*(keen || space<.5?8.6:6.2)*std::max(.05,space)) { hurry(); return; }
    const double need=v*v/(2.*std::max(.1,space));
    wish.acc=std::min(wish.acc,std::min(Follow(car,wish.limit,std::max(.1,space),0.,.5),need>4.?-need*1.06:9.));
    wish.sudden|=need>4.;
    s.room=std::min(s.room,std::max(0.,space));
    s.waits=stopped=true;
}

// Everything about the player, and whatever else lies on the road.
void RoadNetwork::Mind(int car,double dt,Wish& wish)
{
    State& s=states[car];
    Driver& c=cars[car];
    const Path& p=paths[s.path];
    const bool lane=p.from<0;
    const double v=c.p.speed,half=HalfLength(c.type),wide=HalfWidth(c.type);
    const Spot here=At(p,s.s);
    const double fx=std::cos(here.yaw),fy=std::sin(here.yaw);
    double goal=s.goal,lacks=0.;
    bool held=false,mine=false,round=false,crossing=false,stopped=false,close=false;
    const bool waited=s.waits;
    s.jam=s.wall=s.shut=s.shy=s.tight=false;
    int made=0;
    s.courtesy=std::max(0.,s.courtesy-dt);
    s.quiet=std::max(0.,s.quiet-dt);
    for(const Thing& t:things) {
        const Wish was=wish;
        const double room=s.room;
        const double dx=t.x-here.x,dy=t.y-here.y,range=t.him?(scene.rush?540.:170.):60.;
        if(std::abs(dx)>range || std::abs(dy)>range) continue;
        const double apart=std::hypot(dx,dy);
        if(std::abs(t.z-c.p.z)>3.1+(t.level?.26*std::min(apart,130.):0.)) continue;
        if(t.made && s.shove>clock) {
            if(apart<16.+t.halfL) wish.limit=std::min(wish.limit,3.2);
            continue;
        }
        // Where it is along my way, and how far to the side of it.
        double along=dx*fx+dy*fy,side=dy*fx-dx*fy,turn=here.yaw,swings=0.;
        bool found=along<=0.;
        if(!found) {
            double nearest=1e18;
            Spot best=here;
            double at=0.;
            for(double d=0.;d<std::min(apart+8.,96.);d+=4.) {
                Spot q;
                if(!Along(car,d,q)) break;
                const double r=SquareOf(t.x-q.x)+SquareOf(t.y-q.y);
                if(r<nearest) { nearest=r; best=q; at=d; }
            }
            for(double step:{2.,1.}) for(const double d:{std::max(0.,at-step),at+step}) {
                Spot q;
                if(nearest>20.*20. || !Along(car,d,q)) continue;
                const double r=SquareOf(t.x-q.x)+SquareOf(t.y-q.y);
                if(r<nearest) { nearest=r; best=q; at=d; }
            }
            found=nearest<30.*30.;
            const double bx=std::cos(best.yaw),by=std::sin(best.yaw);
            along=at+(t.x-best.x)*bx+(t.y-best.y)*by;
            side=(t.y-best.y)*bx-(t.x-best.x)*by;
            turn=best.yaw;
            // In a bend the corners of a car stick out.
            swings=.5*half*half*std::abs(best.bend);
        }
        if(found) {
            const double cr=std::abs(std::cos(t.yaw-turn)),sr=std::abs(std::sin(t.yaw-turn));
            const double deep=t.halfL*cr+t.halfW*sr,broad=t.halfL*sr+t.halfW*cr;
            const bool beyond=lane && along>p.length-s.s && s.next>=0;       // on the crossing
            const double need=broad+wide+(t.foot?.9:.5)+(lane && !beyond?0.:swings+s.extra),speed=t.vx*std::cos(turn)+t.vy*std::sin(turn);
            if(t.him && !t.foot && (lane || std::abs(here.yaw-points[p.first].yaw)<.4)) Mirror(car,along,side,speed,need,wish,goal);
            const double gap=along-deep-half;
            if(p.beside>=0 && along>-(deep+half+2.) && gap<v*5.+45. && std::hypot(t.vx,t.vy)<1.6) {
                // No use to change lanes when it lies in the other one, unless he can get past it there.
                const Path& q=paths[p.beside];
                const double there=side-p.side*std::abs(q.offset-p.offset);
                s.shut|=std::abs(there)<need && (std::abs(side)>=need || (there+need>q.right+.05 && there-need<-q.left-.05));
            }
            // Nobody cuts in right in front of him: he may be about to pull up. And somebody on foot
            // on the road gets a wide berth: slowly past him, and in the other lane if there is one.
            const double berth=need+(t.foot?2.:.5);
            if(p.beside>=0 && t.him && along>-(70.+2.*std::max(0.,speed)) && (along<=0.?speed>-2.:t.foot && gap<v*5.+45.))
                (along>0.?close:s.shut)|=std::abs(side-p.side*std::abs(paths[p.beside].offset-p.offset))<berth;
            if(t.foot && std::abs(side)<berth && along>-half && gap<v*4.+40.) {
                s.shy=p.beside>=0;
                if(gap<v*1.8+8.) wish.limit=std::min(wish.limit,9.);
            }
            // In his way is whatever lies in his lane, or between the place where he is now and it.
            const bool inLane=std::abs(side)<need;
            if((inLane || std::abs(side-s.e)<need || (side-s.e)*(side-goal)<0.) && along>-(deep+half+.5) && gap<v*3.4+34.) {
                mine|=inLane;
                const bool slow=std::hypot(t.vx,t.vy)<1.6;
                bool way=!inLane;
                double shift=need+.3;      // how far he will have to go aside for it
                if(slow && inLane) {
                    // Round it: inside my own half of the road if it fits, over the middle when
                    // nobody comes. For somebody on foot he stops first and then creeps.
                    const double right=side+need,left=side-need;
                    const Path& there=beyond?paths[s.next]:p;
                    const bool may=!t.foot || s.over || along<0.,fits=right<=there.right+.05;
                    double to=1e9;
                    if(may && fits) to=right;
                    if(may && left>=-there.left-.05 && std::abs(left)<std::abs(to)) to=left;
                    if(to>1e8) {
                        const bool across=!beyond && p.beside<0 && p.facing>=0 && left>-2.*p.offset;
                        // On a crossing there is room on both sides, but only for one car at a time.
                        if(!s.over && s.stand>(t.foot?2.+.15*s.patience:.4*s.patience)) {
                            const double stretch=std::max(0.,gap)+2.*(deep+half)+9.;
                            s.over=(t.foot && fits) || (lane && across && Clear(car,stretch));
                            // When they keep coming from the other side, somebody there lets him and the ones behind him past.
                            if(!s.over && lane && across && s.stand>12.+.5*s.patience) {
                                Path& f=paths[p.facing];
                                if(clock>f.calm) { f.halt=std::max(0.,f.length*(1.-s.s/p.length)-stretch-13.); f.asks=clock+18.; f.calm=clock+38.; }
                            }
                            if(!s.over && !lane && clock>s.backed && Alone(car)) s.over=s.wide=true;
                        }
                        if((!lane || beyond) && s.wide) {
                            s.over=true;
                            const int bend=there.turn;
                            // Over there the ones who come the other way wait at the line: no way past them.
                            bool waits=false;
                            if((lane || v<2.) && paths[there.into].facing>=0 && paths[there.into].facing!=there.from) {      // not on a U-turn
                                const Path& f=paths[paths[there.into].facing];
                                waits=f.head>=0 && f.length-states[f.head].s-HalfLength(cars[f.head].type)<9.;
                            }
                            const bool canRight=right<(bend<0?4.:bend>0?.9:1.2),canLeft=left>(bend<0?-4.:bend>0?-4.5:-6.2);
                            if(canRight || (canLeft && !waits)) to=canRight && (waits || !canLeft || std::abs(right-s.e)<std::abs(left-s.e))?right:left;
                            else if(!lane) to=waits?right:left;
                            else {
                                // Not this way, then: another one, and round him there.
                                Release(car);
                                s.wide=false;
                                s.backed=std::max(s.backed,clock+3.);
                                if(p.choices>1) s.next=Choose(car,s.next);
                            }
                        } else if(s.over && (fits || across)) to=fits?right:left;
                    }
                    if(to<1e8) {
                        goal=to;
                        way=true;
                        round|=std::abs(to)>.9;
                        shift=std::abs(to-s.e);
                    } else { s.jam=true; s.wall|=beyond; if(t.made) made=std::max(made,3-t.made); }
                    if(s.jam && p.beside>=0) shift=side*p.side+need;
                }
                if(slow && gap<v*1.6+9.) wish.limit=std::min(wish.limit,t.foot?2.6:t.him?6.:8.);
                // How far aside he can get before he is there: a car does not move sideways.
                const double swing=std::max(0.,gap+.6),turned=std::max(0.,std::copysign(1.,goal-s.e)*s.slope);
                const double reach=std::min((slow?.6:.36)*swing,((clock<s.squeezes?.13:.036)*swing+.8*turned)*swing);
                const double at=s.e+std::clamp(goal-s.e,-reach,reach);
                s.tight|=slow && gap<16.;
                if(std::abs(side-at)<(gap<0.?broad+wide+.08:need-.12) && along>0.) {
                    held=true;
                    if(t.made) made=std::max(made,3-t.made);
                    crossing|=t.him;
                    // He stops where he can still steer round it, and only comes closer when that
                    // is no use because somebody stands behind him.
                    const double enough=std::clamp(std::sqrt(std::max(0.,shift)/.036)-.2,4.,13.);
                    const double rest=!slow?3.2:way && s.stand>3.5+.2*s.patience?1.1:enough;
                    if(slow) lacks=std::max(lacks,enough-gap);
                    const double stop=v*v/(2.*std::max(.2,gap-.8));
                    wish.acc=std::min(wish.acc,std::min(Follow(car,wish.limit,gap,speed,std::min(rest,std::max(1.,gap))),
                                                        stop>4.5 && speed<v-1.?-stop*1.05:9.));
                    wish.sudden|=stop>4.5 && speed<v-1.;
                    s.room=std::min(s.room,std::max(0.,gap-.5));
                }
            }
        }
        if(t.him && scene.pace>(t.foot?.6:scene.keen?1.5:3.) && (t.foot || scene.rush || car%4)) {
            Cross(car,t,wish,stopped);
            // Halfway across his way already: stopping there would be the worst of all, so it
            // gets out of it, whatever it would otherwise do for him.
            if(wish.hurry && !was.hurry && !t.foot) { wish.acc=was.acc; wish.sudden=was.sudden; s.room=room; }
        }
    }
    s.shut|=close && !s.jam;      // who cannot get past him here may try it over there
    // Nothing that he builds stops the traffic for long.
    s.stuck=held && made?(v<.6?s.stuck+dt:s.stuck):std::max(0.,s.stuck-dt);
    // Who has tried to turn round before it and found no room (his road ends behind him, and others stand there) goes on after a while.
    if(made && held && s.stuck>(made==1?2.+.25*s.patience:lane?22.:45.)) { s.shove=clock+9.; s.stuck=0.; }
    else if(made==2 && held && lane && s.stuck>3.+.3*s.patience && (c.type!=Body::Bus || s.stuck>9.)) s.about=true;
    if(!stopped) s.waits=false;
    if(!mine) s.over=false;
    s.stand=held || stopped?(v<.6?s.stand+dt:s.stand):0.;
    // On the boulevard nobody swerves into a car beside him, and if that one needs some of my lane
    // I leave it to him.
    const auto leave=[&](const Path& own,double base) {
        const Path& q=paths[own.beside];
        if(goal*own.side<=.35 && !q.astray) return;
        const double apart=std::abs(q.offset-own.offset),from=base>0.?s.s-base:Abreast(own,s.s,q);
        for(int j=q.tail;j>=0;j=states[j].ahead) {
            const double d=states[j].s-from,size=half+HalfLength(cars[j].type)+3.;
            if(d>size) break;
            if(d<-size || std::abs(states[j].e)>3.) continue;       // that one is on his way over
            const double free=std::max(own.side>0?-p.left:-p.right,apart+states[j].e*own.side-Breadth(car)-Breadth(j)-.3);
            goal=own.side>0?std::min(goal,free):std::max(goal,-free);
        }
    };
    if(p.beside>=0) leave(p,0.);
    const int after=lane?s.next:p.into;
    if(after>=0 && paths[after].beside>=0 && p.length-s.s<half+9.) leave(paths[after],p.length);
    s.goal=goal;
    if(round && c.mood==Mood::Calm) c.mood=Mood::GoesRound;
    if(crossing || stopped) {
        const double was=c.waiting;
        c.mood=Mood::Waits;
        if(v<.5) c.waiting+=dt;
        // First he flashes his lights, then he loses his patience. Never all of them at once.
        if((was<1.3 && c.waiting>=1.3) || (stopped && !waited && scene.pace<9. && !scene.keen)) s.wink=.9;
        if(crossing && c.waiting>(scene.foot?.75:.45)*s.patience && s.quiet<=0. && scene.quiet<=0.) {
            c.honk=.22+.5*Random();
            s.quiet=5.+7.*Random();
            scene.quiet=1.2;
        }
    }
    // Still at the beginning of the crossing: rather out of it again, and then another way.
    const double over=lane?s.s-p.length:s.s;
    if(lane && held && s.wall && s.conn<0 && p.beside>=0) lacks=std::max(lacks,over+half+Aside);
    if(s.conn>=0 && held && s.jam && !s.wide && over>-half-.4 && over<16.) lacks=std::max(lacks,over+half+.8);
    // Too close to get round him, and hardly any room to back up: after a while he turns the wheel as far as it goes. Two of them
    // could hold each other there for ever, with a dozen behind them.
    if(held && !made && lane && c.waiting>14.+.4*s.patience) s.squeezes=clock+7.;
    // Too close to get round it: back up, and then have another go.
    if(held && !made && lacks>1. && v<.1 && s.stand>2.2+.25*s.patience && clock>s.backed) {
        s.reverse=1.+(lacks+.5)/1.3;
        s.backed=clock+s.reverse+7.;
        // Who keeps failing to get round it on a crossing leaves the crossing to the others for a while.
        if(s.wide && (s.extra+=.45)>1.3) s.backed+=25.;
    }
}

// ---- Moving

// How far he can back up, and who stands in the way then.
double RoadNetwork::Behind(int car,int& who) const
{
    const State& s=states[car];
    const Path& p=paths[s.path];
    const double half=HalfLength(cars[car].type);
    // From the crossing he can go back into his own lane.
    const double before=p.from>=0?paths[p.from].length:0.;
    // At the beginning of a lane the nose of somebody on the crossing may stick out into it.
    double free=s.s+before-half-(p.from>=0?.5:3.6);
    who=s.behind;
    if(who>=0) free=std::min(free,s.s-states[who].s-half-HalfLength(cars[who].type)-1.2);
    else if(p.from>=0 && (who=paths[p.from].head)>=0) free=std::min(free,s.s+before-states[who].s-half-HalfLength(cars[who].type)-1.2);
    if(p.from>=0) for(int j:nodes[p.node].inside) {
        if(j==car || states[j].path!=states[j].conn || states[j].path==s.path) continue;
        const Pose &a=cars[car].p,&b=cars[j].p;
        const double c=std::cos(a.yaw),d=std::sin(a.yaw),along=(b.x-a.x)*c+(b.y-a.y)*d,side=(b.y-a.y)*c-(b.x-a.x)*d;
        const double cr=std::abs(std::cos(b.yaw-a.yaw)),sr=std::abs(std::sin(b.yaw-a.yaw)),L=HalfLength(cars[j].type),W=HalfWidth(cars[j].type);
        if(along>0. || std::abs(side)>HalfWidth(cars[car].type)+L*sr+W*cr+.4) continue;
        const double gap=-along-half-L*cr-W*sr-1.;
        if(gap<free) { free=gap; who=paths[states[j].path].from==p.from?j:-1; }
    }
    if(p.beside>=0 && (std::abs(s.e)>.5 || paths[p.beside].astray)) { const double mine=Abreast(p,s.s,paths[p.beside]); for(int j=paths[p.beside].head;j>=0;j=states[j].behind) {
        if(states[j].s>mine) continue;
        const double side=paths[p.beside].offset-p.offset+states[j].e-s.e,gap=mine-states[j].s-half-HalfLength(cars[j].type)-1.2;
        if(std::abs(side)>Breadth(car)+Breadth(j)+.3) continue;
        if(gap<free) { free=gap; who=j; }
        break;
    } }
    return free;
}

void RoadNetwork::Move(int car,double dt)
{
    State& s=states[car];
    Driver& c=cars[car];
    s.moved=clock;
    const double before=c.p.speed;
    double speed=before+s.acc*dt;
    if(before>=0. && s.reverse<=0.) speed=std::max(0.,speed);
    if(s.reverse>0.) {
        int tail=-1;
        const double free=Behind(car,tail);
        s.reverse-=free>.1 || tail<0?dt:.3*dt;       // he gives whoever is behind him time to make room
        speed=free>.1 && s.reverse>0.?std::max(-1.3,before-1.6*dt):0.;
        // Whoever stands behind him backs up too.
        if(tail>=0 && free<1. && cars[tail].p.speed<.1 && states[tail].reverse<=0. && clock>states[tail].backed) {
            states[tail].reverse=s.reverse+.5;
            states[tail].backed=clock+s.reverse+4.;
            states[tail].hold=clock+s.reverse+3.5;
        }
    } else if(before<0.) speed=std::min(0.,before+2.5*dt);
    double travel=.5*(before+speed)*dt;
    if(travel>s.room) {
        travel=std::max(0.,s.room);
        speed=std::min(speed,dt>0.?travel/dt:0.);
    }
    const int path=s.path;
    const double at=s.s,e=s.e,slope=s.slope,bow=s.bow;
    s.room-=travel;
    if(s.s+travel<0. && s.path==s.conn) {
        const int lane=paths[s.path].from;
        const double back=paths[lane].length+s.s+travel;
        Unlink(car); Link(car,lane,back);
    } else s.s=std::max(0.,s.s+travel);
    s.trip+=travel;
    while(s.s>=paths[s.path].length) {
        const Path& p=paths[s.path];
        const double rest=s.s-p.length;
        if(p.from<0) {
            if(s.conn<0) { s.s=p.length-.001; speed=0.; break; }
            const int way=s.conn;
            Unlink(car); Link(car,way,rest);
        } else {
            const int into=p.into;
            Unlink(car); Link(car,into,rest);
            paths[into].booked-=s.booked; s.booked=0.;
            if(paths[into].booked<.01) paths[into].booked=0.;
            s.next=-1; s.asked=-1.; s.wide=false; s.extra=0.;
        }
    }
    c.p.speed=speed;
    if(s.conn>=0 && s.booked<=0. && s.s>HalfLength(c.type)+.4) Release(car);
    if(paths[s.path].from<0 && s.next<0) s.next=Choose(car);
    const Pose stood=c.p;
    Show(car,dt,travel);
    if(s.tier==0 && travel>0. && !things.empty() && things[0].him && s.path==path) {
        // Whatever happens, he is never driven over: no step that would push further into him.
        const Thing& t=things[0];
        const auto depth=[&](const Pose& q) {
            const double dx=t.x-q.x,dy=t.y-q.y;
            if(dx*dx+dy*dy>120. || std::abs(t.z-q.z)>2.) return -1.;
            const double ac=std::cos(q.yaw),as=std::sin(q.yaw),bc=std::cos(t.yaw),bs=std::sin(t.yaw);
            const double cr=std::abs(ac*bc+as*bs),sk=std::abs(ac*bs-as*bc),L=HalfLength(c.type)+.12,W=HalfWidth(c.type)+.1;
            const double a=L+t.halfL*cr+t.halfW*sk-std::abs(dx*ac+dy*as),b=W+t.halfL*sk+t.halfW*cr-std::abs(dy*ac-dx*as);
            const double d=t.halfL+L*cr+W*sk-std::abs(dx*bc+dy*bs),g=t.halfW+L*sk+W*cr-std::abs(dy*bc-dx*bs);
            return std::min(std::min(a,b),std::min(d,g));
        };
        const double now=depth(c.p);
        if(now>0. && now>depth(stood)+1e-5) {
            s.s=at; s.e=e; s.slope=slope; s.bow=bow;
            // Only its flank touches him: it straightens up and squeezes past.
            const double off=(t.y-stood.y)*std::cos(stood.yaw)-(t.x-stood.x)*std::sin(stood.yaw);
            const double broad=t.halfL*std::abs(std::sin(t.yaw-stood.yaw))+t.halfW*std::abs(std::cos(t.yaw-stood.yaw));
            if(std::abs(off)>broad+HalfWidth(c.type)-.15) {
                s.e-=std::copysign(.35*dt,off);
                s.slope-=std::clamp(s.slope,-.4*dt,.4*dt);
            }
            c.p=stood;
            c.p.speed=0.; s.acc=0.;
            if((s.stand>1.5 || s.still>3.) && clock>s.backed) {
                s.reverse=2.6;
                s.backed=clock+8.;
                s.extra=std::min(1.5,s.extra+.45);
                if(s.wide && s.extra>1.3) s.backed+=25.;
            }
        }
    }
}

// How soft a car of the traffic stands on its springs: radians a second, part of critical, and how far it tips for
// every metre a second squared.
namespace wagons
{
struct Springy { double spring,damp,give; };
inline double Radius(Body type) { return type==Body::Bus?.465:type==Body::Coupe?.393:.335; }
const Springy& SpringyOf(Body type)
{
    static const Springy kinds[]={{8.,.42,.0115},{10.,.5,.008},{7.,.36,.014},{6.3,.32,.0165},{7.6,.36,.0125},{5.6,.3,.0165}};
    return kinds[std::clamp(int(type),0,5)];
}
}

// Puts the car where its driver has got to. Sideways he can only move by rolling forward, with
// the same steering for a lane change, a wreck and the small corrections everybody makes.
void RoadNetwork::Show(int car,double dt,double travel)
{
    State& s=states[car];
    Driver& c=cars[car];
    const Spot q=At(paths[s.path],s.s);
    const double v=std::max(1.,std::abs(c.p.speed));
    double roll=Guided(car)?0.:std::abs(travel);
    const double swerve=scene.rush && c.mood==Mood::MakesRoom?1.7:1.;
    // A queue shuffles aside for somebody who comes racing up to it.
    if(s.tier<2 && c.mood==Mood::MakesRoom && scene.rush && v<3. && (lookout || scene.pace>22.)) roll=std::max(roll,(scene.pace>40.?6.:3.5)*dt);
    const double ox=c.p.x,oy=c.p.y,oldYaw=c.p.yaw;
    if(s.tier==2 && std::abs(s.e)<.03 && std::abs(s.slope)<.006 && std::abs(s.goal)<.3) s.e=s.slope=s.bow=0.;
    else for(double left=roll;left>1e-6;) {
        const double ds=std::min(left,.5);
        left-=ds;
        const bool full=clock<s.squeezes && v<2.5;
        const double off=s.goal-s.e-(travel<0.?0.:1.5*s.slope),most=std::min(full?.95:s.tight?.65:.38,swerve*2.4/v),bend=std::min(full?.4:.17,swerve*3./(v*v));
        double want=std::copysign(std::min(std::min(most,.3*std::abs(off)),std::sqrt(1.1*bend*std::abs(off))),off);
        if(travel<0.) want*=-.3;          // backing up he steers the other way
        s.bow+=(std::clamp((want-s.slope)*.5,-bend,bend)-s.bow)*(1.-std::exp(-ds/(s.tight && v<2.?.4:1.5)));
        s.slope+=s.bow*ds;
        s.e+=s.slope*(travel<0.?-ds:ds);
    }
    const bool strays=std::abs(s.e)>1.;
    if(strays!=s.strays) { paths[s.path].astray+=strays?1:-1; s.strays=strays; }
    c.p.x=q.x; c.p.y=q.y; c.p.z=q.z; c.p.pitch=q.pitch; c.p.bank=0.;
    double yaw=q.yaw;
    if(s.e!=0. || s.slope!=0.) {
        c.p.x-=std::sin(q.yaw)*s.e;
        c.p.y+=std::cos(q.yaw)*s.e;
        yaw+=std::atan(s.slope);
    }
    c.p.yaw=Wrap(yaw);
    if(s.back>0.) {
        // Steer from the spot where it stood into the moving place in the lane.
        s.back=std::max(0.,s.back-dt);
        const double u=Smooth(1.-s.back/BackTime),laneYaw=c.p.yaw;
        c.p.x=s.start.x+(c.p.x-s.start.x)*u;
        c.p.y=s.start.y+(c.p.y-s.start.y)*u;
        c.p.z=s.start.z+(c.p.z-s.start.z)*u;
        c.p.pitch=s.start.pitch+(c.p.pitch-s.start.pitch)*u;
        c.p.bank=Wrap(s.start.bank)*(1.-u);
        const double mx=c.p.x-ox,my=c.p.y-oy;
        double wanted=std::hypot(mx,my)>.6*dt?std::atan2(my,mx):oldYaw;
        if(std::cos(wanted-oldYaw)<-.2) wanted=Wrap(wanted+TwoPi*.5);   // backs up instead of spinning round
        wanted=Wrap(wanted+Wrap(laneYaw-wanted)*Smooth((u-.55)/.45));
        c.p.yaw=Wrap(oldYaw+std::clamp(Wrap(wanted-oldYaw),-3.2*dt,3.2*dt));
    }
    c.wheels=Wrap(c.wheels-travel/wagons::Radius(c.type));
    const double base=c.type==Body::Bus?5.4:c.type==Body::Van?3.5:2.75,bend=q.bend+s.bow;
    const double wheel=std::clamp(std::atan(base*bend),-.6,.6);
    c.steer=dt>0.?Approach(c.steer,wheel,dt*1.7):wheel;
    c.brake=Approach(c.brake,s.acc<-.55 || std::abs(c.p.speed)<.12?1.:0.,dt*7.);
    c.honk=std::max(0.,c.honk-dt);
    s.wink=std::max(0.,s.wink-dt);
    c.flash=s.wink>0. && Cycle(s.wink,.3)>.12?1.:0.;
    if(s.tier<2 && dt>0.) {
        // The body on its springs, with the sums of his own car: what the tyres pull low down makes it nod and lean, and
        // every step in the road throws it up.
        const wagons::Springy& k=wagons::SpringyOf(c.type);
        const double part=std::min(dt,.06),most=.075/k.give;
        const double pull=std::clamp(std::abs(c.p.speed)<.05?0.:s.acc,-.93*most,.67*most),push=std::clamp(c.p.speed*c.p.speed*bend,-most,most);
        const double lift=std::abs(c.p.z-s.height)<.6?std::clamp((c.p.z-s.height)/dt-c.p.speed*std::sin(c.p.pitch),-1.2,1.2):0.;
        s.sprung.Step(k.spring,k.damp,1.,1.,k.give*k.spring*k.spring,k.give*k.spring*k.spring,pull,push,lift,part);
        c.lean=s.sprung.lean; c.dive=s.sprung.dive; c.heave=s.sprung.heave;
    } else if(s.tier==2) { s.sprung={}; c.lean=c.dive=c.heave=0.; }      // nobody sees it: it stands straight
    s.height=c.p.z;
}

void RoadNetwork::Tick(double dt,const Pose& player,bool onFoot,bool horn)
{
    clock+=dt;
    ++frame;
    if(shut>=0 || !elsewhere.empty()) Empty(player);
    Look(player,onFoot,horn,dt);
    // Whoever is pushed or rolls on out of his lane does so on his wheels, as long as he stands on them.
    for(int i:adrift) {
        Driver& c=cars[i];
        State& s=states[i];
        const double dx=c.p.x-s.wasX,dy=c.p.y-s.wasY;
        s.wasX=c.p.x; s.wasY=c.p.y;
        if(dx*dx+dy*dy<4. && std::cos(c.p.bank)>.8) c.wheels=Wrap(c.wheels-(dx*std::cos(c.p.yaw)+dy*std::sin(c.p.yaw))/wagons::Radius(c.type));
    }
    // Close to him everybody thinks in every step. Further away they think less often but still
    // move in every step, and out of sight they do both a few times a second.
    const uint32_t some=uint32_t(std::clamp(int(.07/dt),1,5)),few=uint32_t(std::clamp(int(.135/dt),1,10));
    lone.clear(); if(!guests.empty()) for(size_t i=0;i<states.size();++i) if(!cars[i].loose && (!Guided(int(i)) || guests[i].held) && std::abs(cars[i].p.x-player.x)<330. && std::abs(cars[i].p.y-player.y)<330.) lone.push_back(int(i));
    due.clear();
    for(size_t i=0;i<states.size();++i) {
        if(cars[i].loose) continue;
        if(Guided(int(i))) { Guide(int(i),dt); continue; }
        const int tier=states[i].tier;
        if(tier && (frame+uint32_t(i))%(tier==1?some:few)) continue;
        due.push_back(int(i));
    }
    for(int i:due) if(!cars[i].loose) Think(i,clock-states[i].thought);
    for(int i:due) if(states[i].about) About(i);
    size_t next=0;
    for(size_t i=0;i<states.size();++i) {
        const bool now=next<due.size() && due[next]==int(i);
        next+=now;
        if(!cars[i].loose && (now || states[i].tier<2) && !Guided(int(i))) Move(int(i),clock-states[i].moved);
    }
}

void RoadNetwork::Step(double dt,const Pose& player,bool onFoot,bool horn)
{
    if(dt<=0.) return;
    if(!stripes.empty()) Stripes();
    const int slices=std::max(1,int(std::ceil(dt/.1-.001)));
    for(int k=0;k<slices;k++) Tick(dt/slices,player,onFoot,horn);
}

// ---- Knocked out of its lane, and back

void RoadNetwork::Leave(int car)
{
    auto& c=cars[car];
    if(c.loose) return;
    State& s=states[car];
    Release(car); Unlink(car);
    c.loose=true;
    c.brake=1.; c.indicate=c.honk=c.flash=c.waiting=0.;
    c.lean=c.dive=c.heave=0.; s.sprung=Sway{};      // from here on the whole car tips, not the body on its springs
    c.mood=Mood::Calm;
    s.back=0.; s.reverse=0.;
    s.wasX=c.p.x; s.wasY=c.p.y;
    adrift.push_back(car);
}

// Puts a car between two others of a lane, if there is room for it there.
bool RoadNetwork::Room(int car,int path,double at) const
{
    const Path& p=paths[path];
    const double half=HalfLength(cars[car].type);
    // His tail swings out when he comes back from the side. After a while less room will do.
    const double rear=clock-states[car].thought>10.?2.5:4.2;
    if(at<half+1. || at>p.length-half-1.5) return false;
    // Whoever comes over the crossing behind this place needs time to see him.
    if(p.booked>0. && at<half+40.) for(size_t j=0;j<states.size();++j) {
        const int way=states[j].conn;
        if(way<0 || paths[way].into!=path || states[j].booked<=0.) continue;
        const double d=at+paths[way].length-Progress(int(j)),u=cars[j].p.speed;
        if(d<half+HalfLength(cars[j].type)+rear+u+u*u/7.) return false;
    }
    for(int j=p.tail;j>=0;j=states[j].ahead) {
        const double d=states[j].s-at,size=half+HalfLength(cars[j].type),u=cars[j].p.speed;
        if(d>=0. && d<size+2.5) return false;
        if(d<0. && -d<size+rear+u*u/9.) return false;
    }
    return true;
}

bool RoadNetwork::Insert(int car,int path,double at)
{
    if(!Room(car,path,at)) return false;
    State& s=states[car];
    s.e=s.slope=s.bow=s.goal=s.acc=s.room=0.;
    s.shift=0; s.next=s.conn=-1; s.asked=-1.;
    s.still=s.stand=s.ready=s.reverse=s.courtesy=s.back=0.;
    s.strays=s.waits=s.over=s.jam=s.able=false; s.extra=s.hold=0.;
    s.mind=3.; s.tier=1;
    s.thought=s.moved=clock;
    Link(car,path,at);
    s.next=Choose(car);
    cars[car].loose=false;
    adrift.erase(std::remove(adrift.begin(),adrift.end(),car),adrift.end());
    return true;
}

// Turns round on the road: into the oncoming lane beside him, as soon as there is room in it.
void RoadNetwork::About(int car)
{
    State& s=states[car];
    s.about=false;
    if(cars[car].loose || s.path<0 || paths[s.path].from>=0 || (s.conn>=0 && paths[s.conn].into!=s.path) || s.back>0.) return;
    const Path& p=paths[s.path];
    const int over=p.facing>=0?p.facing:p.beside>=0?paths[p.beside].facing:-1;
    if(over<0 || (cars[car].type==Body::Bus && !paths[over].coach)) return;
    const double at=std::clamp(paths[over].length*(1.-s.s/p.length)+2.,HalfLength(cars[car].type)+1.2,
                               std::max(HalfLength(cars[car].type)+1.2,paths[over].length-HalfLength(cars[car].type)-1.8));
    // Not into the thing itself on that side.
    const Spot q=At(paths[over],std::clamp(at+5.,0.,paths[over].length));
    for(const Lump& l:built) {
        const double dx=q.x-l.at.x,dy=q.y-l.at.y,co=std::cos(l.at.yaw),si=std::sin(l.at.yaw);
        if(std::abs(dx*co+dy*si)<l.halfL+1.2 && std::abs(dy*co-dx*si)<l.halfW+1.2) return;
    }
    if(!Room(car,over,at)) return;
    const Pose from=cars[car].p;
    Release(car); Unlink(car);
    if(!Insert(car,over,at)) { Insert(car,over,paths[over].length*.5); return; }
    states[car].start=from; states[car].back=BackTime; states[car].stuck=0.;
    cars[car].p.speed=0.;
    ++abouts;
}

bool RoadNetwork::Touches(const Pose& at,double halfL,double halfW) const
{
    const double far=std::hypot(halfL,halfW)+1.9;
    for(const Path& p:paths) {
        if(at.x<p.x0-far || at.x>p.x1+far || at.y<p.y0-far || at.y>p.y1+far) continue;
        const int n=std::max(1,int(p.length/1.2));
        for(int i=0;i<=n;i++) {
            const Spot q=At(p,p.length*i/n);
            if(std::abs(q.z-at.z)>3.) continue;
            const double dx=q.x-at.x,dy=q.y-at.y,co=std::cos(at.yaw),si=std::sin(at.yaw);
            if(std::abs(dx*co+dy*si)<halfL+1.7 && std::abs(dy*co-dx*si)<halfW+1.7) return true;
        }
    }
    return false;
}

bool RoadNetwork::Return(int car)
{
    auto& c=cars[car];
    // The nearest lane, rather one that goes the way it points. It rolls forward into it.
    int best=-1;
    double nearest=24.*24.,at=0.;
    for(int k=0;k<int(paths.size());++k) {
        const Path& p=paths[k];
        if(p.from>=0 || c.p.x<p.x0-24. || c.p.x>p.x1+24. || c.p.y<p.y0-24. || c.p.y>p.y1+24.) continue;
        if(c.type==Body::Bus && !p.coach) continue;
        const int n=std::max(2,int(p.length/1.5));
        for(int i=0;i<=n;i++) {
            const Spot q=At(p,p.length*i/n);
            if(std::abs(q.z-c.p.z)>2.5) continue;
            const double d=SquareOf(q.x-c.p.x-3.*std::cos(q.yaw))+SquareOf(q.y-c.p.y-3.*std::sin(q.yaw))+30.*(1.-std::cos(q.yaw-c.p.yaw));
            if(d<nearest) { nearest=d; best=k; at=p.length*i/n; }
        }
    }
    if(best<0) return false;
    const double half=HalfLength(c.type)+1.6;
    if(paths[best].length<2.*half) return false;
    const Pose from=c.p;
    if(!Insert(car,best,std::clamp(at,half,paths[best].length-half))) return false;
    states[car].start=from; states[car].back=BackTime;
    c.p.speed=0.;
    return true;
}

void RoadNetwork::Close(int city) { shut=city; }

// While a city is closed nobody is in it. Once it is open again a few of them come back in every step, far from him.
void RoadNetwork::Empty(const Pose& player)
{
    if(shut>=0) {
        for(int i=0;i<int(cars.size());i++) {
            const int at=cars[i].loose?-1:states[i].path;
            if(at<0) continue;
            // On a crossing: coming out of the city or going into it.
            if(paths[at].from<0?paths[at].city!=shut:paths[paths[at].into].city!=shut && paths[paths[at].from].city!=shut) continue;
            Leave(i);
            cars[i].p.x=cars[i].p.y=9000.; cars[i].p.speed=0.;
            elsewhere.push_back(i);
        }
        return;
    }
    for(int k=0;k<3 && !elsewhere.empty();k++) {
        const int car=elsewhere.back(); elsewhere.pop_back();
        Respawn(car,player);
        if(cars[car].loose) { elsewhere.insert(elsewhere.begin(),car); return; }
    }
}

void RoadNetwork::Respawn(int car,const Pose& away)
{
    auto& c=cars[car];
    State& s=states[car];
    const int old=s.path;
    const double stood=s.s;
    if(!c.loose) { Release(car); Unlink(car); }
    const int n=int(paths.size()),first=int(Random()*n);
    // Where there is room for one more, and otherwise anywhere.
    for(double far:{450.,260.,120.,0.}) for(int k=0;k<n;k++) {
        const int id=(first+k*37)%n;
        const Path& p=paths[id];
        if(p.from>=0 || (c.type==Body::Bus && !p.coach) || (far>0. && p.busy>=p.want+1.)) continue;
        for(double part:{.5,.25,.75}) {
            const Spot q=At(p,p.length*part);
            if(std::hypot(q.x-away.x,q.y-away.y)<far || !Insert(car,id,p.length*part)) continue;
            c.p={q.x,q.y,q.z,Wrap(q.yaw),q.pitch,0.,q.speed*.7,0.};
            s.sprung=Sway{}; s.height=q.z;
            c.brake=c.lean=c.dive=c.heave=c.honk=c.flash=c.waiting=0.;
            return;
        }
    }
    if(old>=0 && !c.loose) { Link(car,old,stood); s.next=-1; s.still=0.; return; }
    // No room anywhere: it waits behind the scenes and tries again later.
    c.p.x=c.p.y=9000.;
}

void RoadNetwork::Nudge(int car,double along,double aside)
{
    auto& c=cars[car];
    auto& s=states[car];
    if(c.loose) return;
    c.p.speed=std::clamp(c.p.speed+along,0.,32.);
    s.e=std::clamp(s.e+aside,-4.3,4.3);
    // The push comes in at the bumper, below the middle of gravity: the body stays behind for a moment and rocks.
    const wagons::Springy& k=wagons::SpringyOf(c.type);
    const double arm=k.give*k.spring*k.spring*.55;
    s.sprung.dip+=std::clamp(along,-5.,5.)*arm; s.sprung.roll-=std::clamp(aside*6.,-4.,4.)*arm;
}
}

namespace island
{
namespace
{
// A round trip that the water itself allows: from a point in the open water, in every direction as far as there is depth and room, but no further than `most`.
// Ships sail on it side by side: a lane further inside for each kind. Worked out when the first ship asks.
struct Round
{
    static constexpr int N=144; double x,y,length[3]={}; std::vector<Waypoint> lane[3];      // the point, and how far round
    Round(double cx,double cy,double most):x(cx),y(cy)
    {
        std::vector<double> r(N,0.);
        for(int k=0;k<N;k++) { const double a=TwoPi*k/N,c=std::cos(a),s=std::sin(a); double d=20.; while(d<most && Terrain(x+c*d,y+s*d)<-1.9 && shape::Shore(x+c*d,y+s*d)<-30.) d+=7.; r[size_t(k)]=std::max(30.,d-10.); }
        // No spikes into narrow bays: it goes no further out than its neighbours allow, and then it is smoothed inwards.
        const auto at=[&](const std::vector<double>& v,int k) { return v[size_t((k%N+N)%N)]; };
        { std::vector<double> o=r; for(int k=0;k<N;k++) for(int e=-7;e<=7;e++) r[size_t(k)]=std::min(r[size_t(k)],at(o,k+e)+14.*std::abs(e)); }
        for(int n=0;n<24;n++) { std::vector<double> o=r; for(int k=0;k<N;k++) r[size_t(k)]=std::min(o[size_t(k)],.25*at(o,k-1)+.5*o[size_t(k)]+.25*at(o,k+1)); }
        for(int l=0;l<3;l++) { double run=0.; for(int k=0;k<=N;k++) { const double a=TwoPi*k/N,d=std::max(16.,at(r,k)-l*std::min(24.,at(r,k)*.16)); Waypoint p{x+std::cos(a)*d,y+std::sin(a)*d,0.}; if(k) run+=std::hypot(p.x-lane[l].back().x,p.y-lane[l].back().y); p.z=run; lane[l].push_back(p); } length[l]=run; }
    }
    // Where one is after `far` metres, and which way it goes there.
    Pose At(int l,double far,bool back) const
    {
        const auto& p=lane[l]; double s=std::fmod(far,length[l]); if(s<0.) s+=length[l]; int k=0; { int a=0,b=N; while(b-a>1) { const int m=(a+b)/2; (p[size_t(m)].z<=s?a:b)=m; } k=a; }
        const auto q=[&](int i) -> const Waypoint& { return p[size_t((i%N+N)%N)]; }; const double t=(s-p[size_t(k)].z)/std::max(.01,p[size_t(k+1)].z-p[size_t(k)].z); const Waypoint &a=q(k-1),&b=q(k),&c=q(k+1),&d=q(k+2);
        const auto f=[&](double e,double u,double v,double w) { return .5*(2.*u+(v-e)*t+(2.*e-5.*u+4.*v-w)*t*t+(3.*u-e-3.*v+w)*t*t*t); }; const auto g=[&](double e,double u,double v,double w) { return .5*((v-e)+2.*(2.*e-5.*u+4.*v-w)*t+3.*(3.*u-e-3.*v+w)*t*t); };
        const double dx=g(a.x,b.x,c.x,d.x),dy=g(a.y,b.y,c.y,d.y); return {f(a.x,b.x,c.x,d.x),f(a.y,b.y,c.y,d.y),0.,back?std::atan2(-dy,-dx):std::atan2(dy,dx)};
    }
};
// The fjord with the harbour, the sea south of the new city, and the sound between the home island and the great land.
const Round& Waters(int which) { static const Round all[3]={{Lakes[0].x-120.,Lakes[0].y-20.,620.},{Lakes[1].x-190.,Lakes[1].y,560.},{-420.,-1190.,700.}}; return all[which]; }
}
// Each route is a closed path in real water. Headings, speed and wake length
// follow the derivative rather than assuming a circle has uniform speed.
// The sightseeing boats: round the ring of canals of the old town and under its four bridges, and up and down the harbour of the new city.
static SailingRoute Canals(int index,double seconds)
{
    const bool west=index<HarbourBoat;
    const wijk::Canal& c=wijk::Of(west?wijk::OldTown:wijk::NewTown).canals.front();
    const double off=c.closed?0.:c.half>10.?c.half-8.2:c.half-4.6,whole=wijk::Circuit(c,off),pace=west?2.3:3.1;
    const int first=west?CanalBoat:HarbourBoat,many=west?HarbourBoat-CanalBoat:SeaCount-HarbourBoat;
    const double s=whole*(index-first)/double(many)+seconds*pace;
    const Waypoint a=wijk::Round(c,off,s-4.),b=wijk::Round(c,off,s+4.);
    const Pose p{(a.x+b.x)*.5,(a.y+b.y)*.5,.06+.012*std::sin(seconds*1.3+index),std::atan2(b.y-a.y,b.x-a.x),.002*std::sin(seconds*.9),.008*std::sin(seconds*1.1+index),pace};
    return {Vessel::Yacht,index%8,.9,p};
}

SailingRoute SeaTraffic(int index,double seconds)
{
    if(index>=CanalBoat) return Canals(index,seconds);
    using V=Vessel;
    V model=V::Runabout;
    double x=0.,y=0.,a=0.,b=0.,angle=0.,w=0.;
    const double phi=2.39996323*index;
    if(index<28 || index>=62) {
        const int i=index<28?index%14:0; double part=0.,v=0.; int l=0; const Round& water=Waters(index<28?index/14:2);
        if(index>=62) { model=index%2==0?V::Sailing:V::Yacht; l=1; part=(index-62)/4.; v=4.6; }
        else if(i<6) { l=1; part=i/6.+.024; v=17.; }
        else if(i<11) { l=0; model=V::Sailing; part=(i-6)/5.+.115; v=-5.4; }
        else { l=2; model=V::Yacht; part=(i-11)/3.; v=7.; }
        const double size=model==V::Runabout?.94+.14*(index%4):.91+.079*(index%3),wave=std::sin(seconds*2.7+phi),scale=model==V::Runabout?1.:.45,speed=std::abs(v);
        Pose p=water.At(l,part*water.length[l]+seconds*v,v<0.); const Pose ahead=water.At(l,part*water.length[l]+(seconds+1.5)*v,v<0.); const double turn=std::remainder(ahead.yaw-p.yaw,TwoPi)/1.5;
        return {model,index%8,size,{p.x,p.y,.087+.078*wave*scale,p.yaw,(.014*wave+.0021*speed)*scale,scale*(.056*std::sin(seconds*1.72+phi)+std::clamp(.45*turn,-.12,.12)),speed}};
    }
    if(index<34) {
        // Sail past the marina on both sides of the arch, clear of the race buoys.
        const int i=index-28;
        x=i<3?-475.:-329.;
        y=316.; a=30.; b=27.;
        angle=TwoPi*(i%3)/3.+.15;
        w=i<3?.154:-.113;
        model=i%3==0?V::Sailing:i%3==1?V::Runabout:V::Yacht;
    } else if(index<48) {
        const int i=index-34;
        x=-456.; y=748.;
        a=i<6?151.:i<11?103.:75.;
        b=i<6?323.:i<11?299.:260.;
        if(i<6) {
            w=.067; angle=TwoPi*i/6.+.3;
        } else if(i<11) {
            model=V::Sailing; w=-.021; angle=TwoPi*(i-6)/5.;
        } else {
            model=i==11?V::Ferry:V::Yacht; w=.034; angle=TwoPi*(i-11)/3.;
        }
    } else if(index<62) {
        const int i=index-48;
        x=1207.; y=49.;
        a=i<6?91.:i<11?67.:34.;
        b=i<6?494.:i<11?437.:377.;
        if(i<6) {
            w=.058; angle=TwoPi*i/6.;
        } else if(i<11) {
            model=V::Sailing; w=-.013; angle=TwoPi*(i-6)/5.+.46;
        } else {
            model=i==11?V::Ferry:V::Yacht; w=.026; angle=TwoPi*(i-11)/3.;
        }
    }
    const double t=angle+seconds*w;
    const double u=std::cos(t),v=std::sin(t);
    const double dx=-a*v*w,dy=b*u*w;
    const double size=model==V::Runabout?.94+.14*(index%4):.91+.079*(index%3);
    const double wave=std::sin(seconds*2.7+phi);
    const double speed=std::hypot(dx,dy);
    const double scale=model==V::Runabout?1.:model==V::Ferry?.19:.45;
    Pose p{x+a*u,y+b*v,.087+.078*wave*scale,std::atan2(dy,dx),
           (.014*wave+.0021*speed)*scale,scale*(.056*std::sin(seconds*1.72+phi)+.45*w),speed};
    return {model,index%8,size,p};
}

Flyby AirTraffic(int index,double seconds)
{
    using A=Airframe;
    A model=A::Trainer;
    double size=1.,w=.1,x=0.,y=0.,rx=0.,ry=0.,h=0.,gain=0.,phase=0.;
    bool smoke=false;
    if(index<3) {
        // A tight tricolour pass, the first thing visible above the ramp.
        x=27.; y=0.; rx=-388.-(index-1)*17.; ry=-319.-(index-1)*13.;
        h=45.+(index-1)*4.3; gain=161.; phase=-.35-(index==1?-.039:.012);
        w=.142; size=1.14; smoke=true;
    } else if(index<6) {
        const int i=index-4;
        x=-404.; y=701.; rx=310.+i*17.; ry=-336.-i*24.;
        h=51.+i*3.; gain=85.; phase=-1.52+(i?0.:.067);
        w=.16; size=1.17; smoke=true;
    } else if(index<9) {
        const int i=index-7;
        x=1200.+i*14.; y=-90.; rx=116.+i*14.; ry=667.+i*8.;
        h=68.+i*6.; gain=98.; phase=-.77;
        w=.099; size=1.23; smoke=true;
    } else if(index<13) {
        const int i=index-9;
        const auto& lake=Lakes[i/2]; const double wide=i/2?730.:300.;
        x=lake.x; y=lake.y;
        rx=wide*.76; ry=lake.ry*.72; h=i%2?70.:29.;
        phase=i%2?2.22:.25; gain=i%2?41.:16.; w=i%2?-.119:.095;
        model=i%2?A::Trainer:A::Amphibian; size=i%2?1.32:1.;
        smoke=i%2==1;
    } else if(index<17) {
        const int i=index-13;
        model=A::Jet;
        x=i<2?60.:i==2?-2110.:2160.; y=i<2?-15.:23.;
        rx=i<2?1280.:1780.; ry=i<2?878.:1300.;
        h=i<2?183.+i*70.:365.+(i-2)*74.;
        gain=i<2?106.:133.; w=i%2?.054:-.062; phase=i*1.17;
        size=i<2?1.18:.96;
    } else if(index<20) {
        const int i=index-17;
        x=-215.; y=-2300.; rx=1067.+i*97.; ry=861.+i*36.;
        w=-.068; phase=i*.039; h=490.+i*8.; gain=68.;
        size=1.45; smoke=true;
    } else if(index<22) {
        const int i=index-20;
        model=A::Amphibian;
        x=i?1195.:-469.; y=i?183.:733.;
        rx=i?133.:159.; ry=i?505.:428.;
        h=i?73.:35.; gain=38.; phase=i?1.42:.17;
        w=.102;
    } else {
        // Aerostats drift slowly over the foothills and waterfront.
        static constexpr double sites[][3]={{-745.,-245.,115.},{-150.,197.,136.},{543.,-366.,159.},
            {1631.,656.,168.},{-2290.,-960.,118.},{2700.,1547.,76.},{1950.,-2250.,120.}};
        const auto& site=sites[index-22];
        const double t=seconds*.014+index*2.;
        static const std::array<double,7> over=[] { std::array<double,7> z{}; for(int k=0;k<7;k++) for(int e=0;e<48;e++) for(const double part:{1.,.5}) z[size_t(k)]=std::max(z[size_t(k)],Terrain(sites[k][0]+87.*part*std::cos(e*TwoPi/48.),sites[k][1]+124.*part*std::sin(e*TwoPi/48.))+48.-sites[k][2]); return z; }();
        return {A::Balloon,index%8,1.+.16*(index%3),
            {site[0]+87.*std::cos(t),site[1]+124.*std::sin(t),site[2]+over[size_t(index-22)]+9.*std::sin(.56*t),
            t,.015*std::sin(t*3.),.023*std::cos(t*4.),1.3},false};
    }
    const double t=seconds*w+phase;
    const double c=std::cos(t),s=std::sin(t);
    const double dx=-rx*s*w,dy=ry*c*w;
    const double speed=std::hypot(dx,dy);
    const bool across=index>=3 && index<6;
    // Mountains came where there was sea or meadow: a round flies as much higher as the land under it asks for.
    static std::array<double,AirCount> over=[] { std::array<double,AirCount> z; z.fill(-1.); return z; }();
    if(double& lift=over[size_t(index)];lift<0.) { double need=0.; for(int e=0;e<120;e++) { const double u=std::cos(e*TwoPi/120.),q=std::sin(e*TwoPi/120.); need=std::max(need,Terrain(x+rx*u,y+ry*q)+(size>1.4?120.:34.)-h-gain*SquareOf(across?u:q)); } lift=need; }
    const double height=h+over[size_t(index)]+gain*SquareOf(across?c:s);
    const double vz=(across?-1.:1.)*gain*w*std::sin(2.*t);
    const double turn=rx*ry*w*w*w/(speed*speed);
    Pose p{x+rx*c,y+ry*s,height,std::atan2(dy,dx),std::atan2(vz,speed),
           std::clamp(std::atan2(speed*turn,11.),-.71,.71),speed,vz};
    return {model,index%8,size,p,smoke};
}
}


namespace island
{
TrafficView::TrafficView()
{
    constexpr int pool[]={89,38,57,38,24,14};
    static_assert(sizeof(pool)/sizeof(pool[0])==int(Body::Count));
    for(int k=0;k<int(Body::Count);++k)
        for(int j=0;j<pool[k];++j) slots.push_back({Body(k)});
}

namespace
{
// Which model the n-th slot of a type wears: the same rows as Visitor() in IslandWorld.cpp. A model that stands in its row
// more than once has one number.
int Wears(Body type,int n)
{
    switch(type) {
    case Body::Coupe: return n%8;
    case Body::Sedan: return n%6%2?n%6:0;
    case Body::Crossover: return n%4%2?n%4:0;
    case Body::Van: return int(n%3==2);
    case Body::Bus: return n%3;
    default: return 0;
    }
}
// Do the houses of a city stand between him and that car? Down his own street he sees far.
bool Hidden(const Pose& from,const Pose& to,double distance)
{
    if(distance<150. || from.z>Ground+14.) return false;
    if(wijk::Planned(to.x,to.y)) {
        // A city with a plan: two houses in a row on the line between them.
        const int many=int(distance/5.);
        int walls=0;
        for(int k=1;k<many;k++) { walls=wijk::Housed(from.x+(to.x-from.x)*k/many,from.y+(to.y-from.y)*k/many)?walls+1:0; if(walls>1) return true; }
        return false;
    }
    return false;
}
}

void TrafficView::Focus(const std::vector<Driver>& cars,const Pose& listener)
{
    if(owners.size()!=cars.size()) {
        owners.assign(cars.size(),-1);
        for(auto& slot:slots) slot.driver=-1;
    }
    struct Candidate { double cost; int driver; };
    std::array<std::vector<Candidate>,int(Body::Count)> visible;
    const double vx=std::cos(listener.yaw),vy=std::sin(listener.yaw);
    // Only who drives looks further ahead: turning round on the spot changes nothing.
    const double lead=.24*std::min(1.,std::abs(listener.speed)/14.);
    for(int i=0;i<int(cars.size());++i) {
        const auto& c=cars[i];
        const double x=c.p.x-listener.x,y=c.p.y-listener.y;
        if(std::abs(x)>850. || std::abs(y)>850.) continue;
        const double distance=std::sqrt(x*x+y*y+.35*SquareOf(c.p.z-listener.z));
        if(distance>850.) continue;
        const double ahead=(x*vx+y*vy)/std::max(1.,distance);
        const double weight=(c.highway?.74:1.)*(1.-lead*ahead)*(Hidden(listener,c.p,distance)?1.35:1.);
        const double bonus=owners[i]>=0?60.:0.;
        visible[int(c.type)].push_back({distance*weight-bonus,i});
    }
    // Reserve the winners' previous slots before allocating the newcomers.
    int first=0;
    for(int k=0;k<int(Body::Count);++k) {
        int end=first;
        while(end<int(slots.size()) && int(slots[end].type)==k) ++end;
        auto& candidates=visible[k];
        const int size=end-first,chosen=std::min(size,int(candidates.size()));
        std::partial_sort(candidates.begin(),candidates.begin()+chosen,candidates.end(),
            [](const Candidate& a,const Candidate& b){return a.cost<b.cost;});
        for(int i=first;i<end;++i) slots[i].driver=-1;
        for(int j=0;j<chosen;++j) {
            const int d=candidates[j].driver;
            if(owners[d]>=0) slots[owners[d]].driver=d;
        }
        // Every driver has his own model and gets it back each time, as long as one of them is free and nobody close to him
        // wears the same: three equal jeeps in one queue look like a mistake. Those go first; then the others take what is left.
        const double apart=SquareOf(Body(k)==Body::Bus?90.:Body(k)==Body::Van?60.:40.);
        for(const int round:{0,1,2}) for(int j=0;j<chosen;++j) {
            const int d=candidates[j].driver;
            if(owners[d]>=0) continue;
            const int home=int(uint32_t(d)*2654435761u%uint32_t(size)),look=Wears(Body(k),home);
            unsigned near_=0;
            if(round<2) for(int i=first;i<end;++i) if(const int o=slots[i].driver;o>=0 && SquareOf(cars[o].p.x-cars[d].p.x)+SquareOf(cars[o].p.y-cars[d].p.y)<apart) near_|=1u<<Wears(Body(k),i-first);
            for(int n=0;n<size;++n) {
                const int at=(home+n)%size,worn=Wears(Body(k),at);
                if(slots[first+at].driver!=-1 || (round==0 && worn!=look) || (near_>>worn&1u)) continue;
                slots[first+at].driver=d;
                owners[d]=first+at;
                break;
            }
        }
        first=end;
    }
    // Cars that left the 850 m radius must also lose ownership.
    std::fill(owners.begin(),owners.end(),-1);
    for(int i=0;i<int(slots.size());++i)
        if(slots[i].driver>=0) owners[slots[i].driver]=i;
}

// Two invited drivers launch from the same grid. They separate on landing,
// clear the parked trainer's wings and turn onto the airport perimeter roads.
Pose JumpPartner(int index,double seconds)
{
    const double side=index?1.:-1.;
    const double start=index?-545.:-558.5;
    const double v=index?52.4:53.8,accel=index?12.4:14.3;
    const double cruise=v/accel;
    const double lip=(JumpEnd-start)/v+cruise*.5;
    const double air=(v*.4+std::sqrt(v*v*.16+30.*JumpRise))/15.;
    const double land=JumpEnd+v*air;
    const double t=std::max(0.,seconds);
    Pose p{start,side*4.44};
    if(t<lip+air) {
        p.x+=t<cruise?.5*accel*t*t:v*(t-.5*cruise);
        p.speed=std::min(v,accel*t);
        if(t>lip) {
            const double a=t-lip;
            p.z=Ground+JumpRise+v*.4*a-7.5*a*a;
            p.pitch=std::atan2(v*.4-15.*a,v);
        } else if(p.x>JumpStart) {
            p.z=Surface(p.x,p.y);
            p.pitch=.38;
        }
        return p;
    }
    const double a=t-lip-air;
    const double slow=(v-18.)/10.;
    double distance=a<slow?a*(v-5.*a):slow*(v+18.)*.5+(a-slow)*18.;
    p.speed=std::max(18.,v-10.*a);
    constexpr double radius=14.,quarter=TwoPi*radius*.25;
    const double lane=index?79.7:93.18;
    const double toCorner=-65.-radius-land;
    const double straight=lane-2.*radius-9.;
    if(distance<toCorner) {
        p.x=land+distance;
        p.y+=side*4.56*Smooth(distance/35.);
        p.yaw=side*.16*std::sin(TwoPi*.5*std::min(1.,distance/35.));
    } else if((distance-=toCorner)<quarter) {
        const double angle=distance/radius;
        p.x=-65.-radius*(1.-std::sin(angle));
        p.y=side*(9.+radius*(1.-std::cos(angle)));
        p.yaw=angle*side;
    } else if((distance-=quarter)<straight) {
        p.x=-65.; p.y=side*(9.+radius+distance); p.yaw=side*TwoPi*.25;
    } else if((distance-=straight)<quarter) {
        const double angle=distance/radius;
        p.x=-65.-radius*(1.-std::cos(angle));
        p.y=side*(lane-radius*(1.-std::sin(angle)));
        p.yaw=side*(TwoPi*.25+angle);
    } else {
        const double back=distance-quarter;
        const double stop=index?385.:346.;
        const double braking=std::clamp(back-stop,0.,54.);
        p.x=-65.-radius-std::min(back,stop)-braking*(1.-braking/108.);
        p.speed=18.*(1.-braking/54.);
        p.y=side*(lane+(index?-5.25:7.46)*Smooth((back-stop+6.)/47.));
        p.yaw=side*TwoPi*.5;
    }
    return p;
}
}

namespace island
{
void PaceGroup::Step(const Game& game,double dt)
{
    const auto& p=game.Player();
    const bool boat=game.Sailing();
    Run next=Free;
    double stage=0.;
    for(const auto& lane:Courses) {
        if((boat && lane.id==CrossingRun) || (!boat && (!game.Driving() || lane.id!=CrossingRun))) continue;
        const double a=(p.x-lane.x)*lane.dx+(p.y-lane.y)*lane.dy;
        const double side=(p.y-lane.y)*lane.dx-(p.x-lane.x)*lane.dy;
        const bool atGrid=a<=0. && a>-(boat?92.:243.) && std::abs(side)<lane.width*1.35;
        const bool racing=game.run==lane.id || (game.result==lane.id && game.show>0.);
        if(game.towing || (!atGrid && !racing)) continue;
        next=lane.id;
        stage=a;
    }
    if(next==Free) {course=Free;return;}
    const auto& lane=Courses[next-CrossingRun];
    const int count=boat?2:1;
    const double forward=p.speed*(lane.dx*std::cos(p.yaw)+lane.dy*std::sin(p.yaw));
    const double half=next==HarbourRun?11.2:9.;
    for(int i=0;i<count;++i) {
        const double sign=i?1.:-1.;
        // The outside boat leads into the arch, the inside boat accelerates
        // out of it. Both can be caught by holding the boost button.
        const double lap=std::clamp(stage/lane.length,0.,1.);
        const double lead=boat?(i?5.:12.):14.;
        if(course!=next || game.sound==Cue::Reset) {
            along[i]=std::max(boat?-5.:-187.,stage+lead);
            speed[i]=std::max(0.,forward);
        }
        const double wave=std::sin(lap*TwoPi+.32);
        const double pace=boat?31.5-sign*wave*3.1:78.+8.*wave;
        const double cruise=std::max(0.,forward+(stage+lead-along[i])*.89);
        const double top=boat?36.:90.;
        double target=stage<0.?cruise:std::clamp(.65*pace+.35*cruise,0.,top);
        if(stage>=0. && along[i]-stage>(boat?41.:96.)) target=std::max(0.,forward-4.);
        const double room=lane.length+(boat?38.:300.)-along[i];
        target=std::min(target,std::sqrt(std::max(0.,room*(boat?22.:48.))));
        speed[i]=Approach(speed[i],target,dt*(boat?17.:24.));
        along[i]+=dt*speed[i];
        Pose pos;
        const double offset=boat?sign*(half+.98*std::cos(along[i]*.024+i)):-5.75;
        pos.x=lane.x+lane.dx*along[i]-lane.dy*offset;
        pos.y=lane.y+lane.dy*along[i]+lane.dx*offset;
        pos.speed=speed[i];
        if(boat) {
            pos.yaw=std::atan2(lane.dy,lane.dx);
            pos.z=Afloat+.16; pos.pitch=.055;
            pos=game.Riding(pos,7.2,2.4);
        } else {
            pos.z=Crossing(pos.x);
            pos.pitch=std::atan((Crossing(pos.x+.8)-Crossing(pos.x-.8))/1.6);
        }
        racers[i]=pos;
    }
    leading=stage>=along[0] && (count==1 || stage>=along[1]);
    course=next;
}
}
namespace island
{
// The V behind every ship near him. Their course is known, so one that comes near has its whole wake at once.
void Game::Ships(const Pose& me)
{
    if(me.z>160.) return;
    for(int j=0;j<SeaCount;j++) {
        const SailingRoute now=SeaTraffic(j,time);
        if(std::abs(now.pose.x-me.x)>130. || std::abs(now.pose.y-me.y)>130.) continue;
        const double longest=(now.model==Vessel::Ferry?24.:now.model==Vessel::Yacht?14.:now.model==Vessel::Sailing?9.:7.2)*now.size;
        const double wide=longest*.31;
        bool known=false;
        for(const Wake& w:wakes) known|=w.id==j && w.count>0;
        if(!known) for(int k=Wake::Most;k>0;k--) {
            Pose then=SeaTraffic(j,time-k*(Wake::Every+.002)).pose;
            const double real=time; time-=k*(Wake::Every+.002);
            Furrow(j,then,longest,wide);
            time=real;
        }
        Furrow(j,now.pose,longest,now.model==Vessel::Sailing?wide*.4:wide);
    }
}
}
