#include "IslandVeer.h"
#include "IslandSim.h"
#include "IslandTraffic.h"
#include <algorithm>
#include <cmath>

namespace island
{
using namespace werf;

namespace veer
{
// The harbour at home, east of the pier, and the north beach of the fair; the beach of the city beside the road to the stadium, and that of the island of sports by the bowl.
const Jetty Jetties[4]={
    {"rad",-362.,155.5,true,1.,24.},{"rad",at::KX(-489.),at::KY(-124.),true,-1.,24.},
    {"bal",3262.,850.,false,1.,18.},{"bal",at::SX(422.),at::SY(54.),true,-1.,18.},
};
bool Mine(What w) { return w==What::Veer || w==What::Spook; }

static double Behind(const Rider& r,double from,double to) { const double whole=r.way.Long(); double d=to-from; return d-whole*std::floor(d/whole); }
// How many metres until somebody else crosses its way: the other boats of the bay, who never wait, and the great ship. It stops before their way and never in it.
double Clear(const Game& g,const Rider& r)
{
    const double whole=r.way.Long(); const auto Then=[&](double t) { const double up=std::min(t,std::max(0.,r.top-r.v)/1.2); return r.v*t+up*(1.2*t-.6*up); };      // how far it is by then, when nothing stops it
    double room=1.e9; const At a=r.Pose();
    if(!g.voyage.Hits(a.x,a.y,16.)) for(double d=12.;d<=84.;d+=8.) { const At q=r.way.On(std::fmod(r.s+d,whole)); if(g.voyage.Hits(q.x,q.y,22.)) { room=std::max(0.,d-12.); break; } }
    for(int j=0;j<SeaCount;j++) {
        const SailingRoute b=SeaTraffic(j,g.time); if(std::abs(b.pose.x-a.x)>150. || std::abs(b.pose.y-a.y)>150.) continue;
        const double wide=Nose+2.+.5*b.size*(b.model==Vessel::Ferry?24.:b.model==Vessel::Yacht?14.:b.model==Vessel::Sailing?9.:7.2); if(std::hypot(b.pose.x-a.x,b.pose.y-a.y)<wide) continue;      // past each other already
        bool here=false; double meet=-1.;
        for(double t=.75;t<=9.;t+=.75) { const Pose o=SeaTraffic(j,g.time+t).pose; here|=std::hypot(o.x-a.x,o.y-a.y)<wide-2.; if(meet<0.) { const double d=Then(t); const At q=r.way.On(std::fmod(r.s+d,whole)); if(std::hypot(o.x-q.x,o.y-q.y)<wide) meet=d; } }
        if(meet>=0. && !here) room=std::min(room,std::max(0.,meet-wide));
    }
    return room;
}
// A boat or a car without anybody in it, left in the way: after a few seconds of waiting it is pushed aside, softly, to where there is room. Else he sat in the boat for ever.
void Shove(Game& g,Werf& w,double dt)
{
    for(Rider& r:w.riders) if(r.what==What::Veer || r.what==What::Pendel) {
        r.shoves=r.blocked>1.5 || (r.shoves && r.blocked>.05); if(!r.shoves) continue;
        const bool boat=r.what==What::Veer; const Shape& k=Of(r.what); const At a=r.Pose();
        for(size_t i=0;i<g.fleet.size();i++) if(int(i)!=g.active && i!=size_t(Foot)) {
            Pose& f=g.fleet[i]; const double size=g.Ride(Vehicle(i)).length*.42; if(boat?f.z>.7:std::abs(f.z-a.z)>1.6) continue; if(std::hypot(f.x-a.x,f.y-a.y)>k.front+size+12.) continue;
            double best=1.e9; At by=a; for(double d=0.;d<k.front+size+4.;d+=.5) { const At q=r.way.On(std::fmod(r.s+d,r.way.Long())); if(const double far_=std::hypot(q.x-f.x,q.y-f.y);far_<best) { best=far_; by=q; } }
            if(best>k.half+size+2.2) continue;
            const double nx=-std::sin(by.yaw),ny=std::cos(by.yaw),side=(f.x-by.x)*nx+(f.y-by.y)*ny>=0.?1.:-1.;
            const auto Room=[&](double x,double y) {
                if(boat?Terrain(x,y)>-1.2:std::abs(g.Floor(x,y,f.z+.4)-f.z)>.35) return false;
                for(const Block& b:g.walls) if(b.top>f.z+.4 && b.low<f.z+1.5 && std::abs(b.x-x)<b.halfX+1.2 && std::abs(b.y-y)<b.halfY+1.2) return false;
                return true;
            };
            for(double to:{side,-side}) if(Room(f.x+nx*to*(size*.5+1.),f.y+ny*to*(size*.5+1.))) { f.x+=nx*to*1.3*dt; f.y+=ny*to*1.3*dt; auto& rope=g.hulls[i]; rope.ax+=nx*to*1.3*dt; rope.ay+=ny*to*1.3*dt; if(!boat) f.z=g.Floor(f.x,f.y,f.z+.4); break; }
        }
    }
}
double Most(const Werf& w,Rider& r,const Him& him,double dt)
{
    const bool boat=r.what==What::Veer; const double front=boat?Nose:spook::Nose,back=boat?Tail:spook::Gap*spook::Cars+spook::Tail,room0=boat?14.:1.2; double most=1.e9;
    const auto Stop=[&](double room,double soft) { most=std::min(most,room<.15?0.:std::sqrt(2.*soft*room)); };
    for(const Rider& o:w.riders) if(&o!=&r && o.what==r.what && (!boat || (o.colour>=10)==(r.colour>=10))) {
        const double apart=Behind(r,r.s,o.s); if(apart<=0. || apart>r.way.Long()*.5) continue;
        const double room=apart-back-front-room0; if(room<(boat?90.:12.)) Stop(std::max(0.,room),boat?.8:1.4);
    }
    if(boat && r.room<90.) Stop(std::max(0.,r.room-1.),1.1);
    // At a stop it waits a little for him when he comes walking to it.
    bool rests=false; for(const Halt& h:r.halts) { const double d=Behind(r,h.s,r.s); rests|=d<.6 || d>r.way.Long()-.6; }
    if(!rests) r.hold=0.;
    else if(him.foot && !him.aboard && him.speed>.8 && r.hold<9.) { const At a=r.Pose(); if(std::hypot(him.x-a.x,him.y-a.y)<(boat?26.:12.)) { r.hold+=dt; most=0.; } }
    return most;
}

void Lay(Werf& w)
{
    // Every line is a loop with its two jetties in it: along the one, over the sea, along the other and back.
    const std::vector<V> way[2]={
        // Past the ducks and under the two bridges of the bay, along the great ship on her quay, over the sea to the ghosts; back along her other side.
        {{-362,159.3,0.},{-380,160.6,0.},{-386,180,0.},{-380.5,206,0.},{-380,300,0.},{-364,342,0.},{-364,490,0.},{-446,542,0.},{-470,660,0.},{-470,900,0.},{-476,1100,0.},{-528,1290,0.},{-562,1400,0.},{-546,1472.2,0.},{-505,1472.2,0.},{-450,1472.2,0.},{-405,1420,0.},{-420,1290,0.},{-440,1100,0.},{-440,900,0.},{-436,660,0.},{-425,606,0.},{-378,584,0.},{-351,520,0.},{-351,366,0.},{-367,322,0.},{-367,222,0.},{-344,192,0.},{-333,172,0.},{-344,159.3,0.}},
        // Under the bridge to the stadium and between the legs of the railway bridge, both ways through a gap of their own.
        {{3265.8,850,0.},{3266,880,0.},{3284,906,0.},{3312,890,0.},{3340,800,0.},{3410,680,0.},{3476,600,0.},{3490,540,0.},{3461,494,0.},{3423,427,0.},{3411,392,0.},{3416,220,0.},{3430,100,0.},{3480,30,0.},{3540,30,0.},{3574,50.2,0.},{3590,50.2,0.},{3612,50.2,0.},{3622,10,0.},{3600,-30,0.},{3500,-40,0.},{3400,20,0.},{3385,150,0.},{3380,380,0.},{3376,455,0.},{3398,495,0.},{3422.6,526.6,0.},{3440,552,0.},{3432,590,0.},{3396,650,0.},{3326,745,0.},{3270,800,0.}},
    };

    for(int line=0;line<2;line++) {
        if(way[line].size()<4) continue;
        Rider r; r.what=What::Veer; r.wagons=0; r.top=13.; r.way.Set(way[line],26.,true); const double whole=r.way.Long();
        const Jetty& far=Jetties[line*2+1]; const double fx=far.x+(far.along?0.:far.side*Off),fy=far.y+(far.along?far.side*Off:0.); double best=1.e9,at=0.;
        for(double s=0.;s<whole;s+=.25) { const At a=r.way.On(s); const double d=std::hypot(a.x-fx,a.y-fy); if(d<best) { best=d; at=s; } }
        r.halts={{0.,15.},{at,15.}}; werf::Plan(r,60.,.9,.8);
        for(int i=0;i<Boats[line];i++) { r.phase=r.when.round*i/Boats[line]; r.colour=line*10+i; w.riders.push_back(r); }
    }
}
}

void spook::Lay(Werf& w)
{
    Rider r; r.what=What::Spook; r.wagons=Cars; r.gap=Gap; r.top=2.1; std::vector<V> line; for(const auto& q:Line) line.push_back({X+q[0],Y+q[1],Z});
    r.way.Set(line,Bend,true); r.halts={{0.,11.}}; werf::Plan(r,40.,.9,1.);
    for(int i=0;i<Trains;i++) { r.phase=r.when.round*i/Trains; r.colour=i; w.riders.push_back(r); }
}
}
