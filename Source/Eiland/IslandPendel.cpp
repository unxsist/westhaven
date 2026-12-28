#include "IslandPendel.h"
#include "IslandSim.h"
#include "IslandShape.h"
#include <algorithm>
#include <cmath>

namespace island
{
using namespace werf;
static constexpr double PI_=3.14159265358979323846;

double Pendel::Ground(double x,double y)
{
    if(Hall.Has(x,y)) return 3.064;
    if(Station.Has(x,y)) return Terrain((Station.x0+Station.x1)*.5,y)+.03;
    if(std::abs(y-Werf::LineY)<19.) return 3.07;
    return Surface(x,y);
}

double Pendel::Ahead(double from,double to) const { double d=to-from; return d-whole*std::floor(d/whole+.5); }

void Pendel::Lay(Werf& w)
{
    const auto P=[](double x,double y) { return V{X(x),Y(y),3.05}; };
    Rider r; r.what=What::Pendel; r.wagons=Cars; r.gap=Gap; r.top=9.;
    // Out of the station to the east, over the road and the runway, past the end of the fence, along the hall on the far side of the square; back past its doors.
    r.way.Set({P(1018.,-938.),P(1040.,-938.),P(1060.,-931.),P(1090.,-931.),P(1090.,-1217.),P(892.,-1217.),P(874.,-1224.),P(799.,-1224.),P(799.,-1211.),P(1086.,-1211.),P(1086.,-937.),P(1062.,-937.),P(1040.,-945.),P(985.,-945.),P(985.,-938.)},9.,true);
    // On the ground as it lies there: the asphalt of the road is not as high as that of the runway.
    {
        std::vector<V> fine; const double L=r.way.Long(); const int n=int(L); for(int i=0;i<n;i++) { const At a=r.way.On(L*i/n); fine.push_back({a.x,a.y,Ground(a.x,a.y)+.03}); }
        std::vector<double> z(size_t(n),0.); for(int i=0;i<n;i++) { double sum=0.; for(int k=-3;k<=3;k++) sum+=fine[size_t((i+k+n)%n)].z; z[size_t(i)]=std::max(fine[size_t(i)].z-.02,sum/7.); }
        for(int i=0;i<n;i++) fine[size_t(i)].z=z[size_t(i)];
        r.way.Trace(fine);
    }
    whole=r.way.Long();
    const auto Along=[&](double x,double y,bool north) { double best=1.e9,at=0.; for(double s=0.;s<whole;s+=.25) { const At a=r.way.On(s); if((std::sin(a.yaw)<0.)!=north && std::abs(a.x-x)<8. && std::abs(std::sin(a.yaw))>.5) continue; const double d=std::hypot(a.x-x,a.y-y); if(d<best) { best=d; at=s; } } return at; };
    r.halts={{0.,15.},{Along(HallX,HallY,false),15.}};
    werf::Plan(r,60.);
    // The crossings. Where the road runs is asked of the road.
    cross[0]=Road();
    cross[1].x=(Up+Down)*.5; cross[1].y=Werf::LineY; cross[1].reach=20.;
    for(Cross& c:cross) for(int back=0;back<2;back++) {
        const double x=back?Down:Up,sign=back?1.:-1.;
        c.before[back]=Along(x,c.y-sign*(c.reach+3.4),!back); c.after[back]=Along(x,c.y+sign*c.reach,!back)+Cars*Gap+Tail;
    }
    for(int i=0;i<Trains;i++) { r.phase=r.when.round*i/Trains; r.colour=i; w.riders.push_back(r); }
}

Pendel::Cross Pendel::Road()
{
    Cross c; const CountryRoad& road=RoadOf("vliegring"); const double mid=(Up+Down)*.5; double best=1.e9;
    for(double s=0.;s<RoadLength(road);s+=1.) { const Waypoint p=RoadAt(road,s); if(p.y>Y(-1100.) && std::abs(p.x-mid)<best) { best=std::abs(p.x-mid); c.x=mid; c.y=p.y; } }
    c.reach=road.half+1.2; return c;
}

Pendel::Post Pendel::Arm(int crossing,int arm) const
{
    const Cross& c=cross[size_t(crossing)]; const double side=arm?1.:-1.; Post p;
    if(crossing==0) { p.x=c.x+side*4.8; p.y=c.y-side*(c.reach-.5); p.yaw=side*PI_*.5; }            // the cars keep right: who comes from the west drives on the south side
    else { p.x=arm?Down-2.2:Up+2.2; p.y=c.y-side*(c.reach+1.5); p.yaw=arm?0.:PI_; }                // the little train: up on the east side, waiting south of the runway
    p.z=std::max(3.03,Surface(p.x,p.y))+1.05; return p;
}

void Pendel::Step(const Game& g,const Werf& w,double dt)
{
    if(whole<=0.) return;
    // Is something flying low here, or rolling onto the runway? Then the arms go down for the little train, and the wind of the engines blows over its square.
    const auto& j=w.jet; plane=std::abs(j.at.y-Werf::LineY)<27. && j.at.z<22. && j.at.x>X(840.) && j.v>.25;
    const Pose& p=g.fleet[size_t(g.active)];
    if(g.active!=Foot && g.Ride().kind==Kind::Plane && std::abs(p.y-Werf::LineY)<60. && p.z<60. && p.speed>9.) { const double dx=cross[1].x-p.x,to=std::cos(p.yaw)*(dx>0.?1.:-1.); if(to>.8 && std::abs(dx)<60.+p.speed*8.) plane=true; }
    for(size_t k=0;k<cross.size();k++) {
        Cross& c=cross[k]; c.want=k==1 && plane;
        if(k==0) for(const Rider& r:w.riders) if(r.what==What::Pendel) for(int d=0;d<2;d++) {
            const double to=Ahead(r.s+Nose,c.before[d]),over=Ahead(r.s,c.after[d]);
            if((to>-1. && to<14.+r.v*5.) || (to<=0. && over>0. && over<60.)) c.want=true;
        }
        c.shut=std::clamp(c.shut+(c.want?dt/2.1:-dt/2.6),0.,1.); c.closed=c.shut>.97?c.closed+dt:0.;
    }
}

double Pendel::Most(const Werf& w,Rider& r,const Him& him,double dt) const
{
    double most=1.e9; const auto Stop=[&](double room,double soft) { most=std::min(most,room<.15?0.:std::sqrt(2.*soft*room)); };
    const double nose=r.s+Nose;
    for(size_t k=0;k<cross.size();k++) {
        const Cross& c=cross[k]; const bool free=k==0?c.shut>.95 && !c.busy:!c.want && c.shut<.25; if(free) continue;
        for(double before:c.before) if(const double room=Ahead(nose,before);room>-.6 && room<70.) Stop(room,1.9);
    }
    for(const Rider& o:w.riders) if(&o!=&r && o.what==What::Pendel) { double room=o.s-Cars*Gap-Tail-nose; room-=whole*std::floor(room/whole); if(room>whole-4.) room=0.; if(room<60.) Stop(std::max(0.,room-1.6),1.8); }
    // At a stop: he comes walking to it, so it waits a little.
    bool rests=false; for(const Halt& h:r.halts) rests|=std::abs(Ahead(r.s,h.s))<.5;
    if(!rests) r.hold=0.;
    else if(him.foot && !him.aboard && him.speed>.8 && r.hold<Patience) { double near=1.e9; for(int k=0;k<=r.wagons;k++) { const At a=r.Pose(k); near=std::min(near,std::hypot(him.x-a.x,him.y-a.y)); } if(near<17.) { r.hold+=dt; most=0.; } }
    return most;
}
}
