#include "IslandFlume.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace flume
{
#include "IslandFlumeLine.inl"
constexpr int Count=int(sizeof(FlumeLine)/sizeof(FlumeLine[0]));
constexpr double Gravity=9.81;
double Wrapped(double s) { s=std::fmod(s,FlumeLong); return s<0.?s+FlumeLong:s; }
void Point(double s,double& x,double& y,double& z)
{
    const double u=Wrapped(s)/FlumeLong*Count; const int i=int(u)%Count; const double t=u-std::floor(u);
    const auto &a=FlumeLine[(i+Count-1)%Count],&b=FlumeLine[i],&c=FlumeLine[(i+1)%Count],&d=FlumeLine[(i+2)%Count];
    const auto curve=[&](int k) { return .5*(2.*b[k]+(c[k]-a[k])*t+(2.*a[k]-5.*b[k]+4.*c[k]-d[k])*t*t+(3.*b[k]-a[k]-3.*c[k]+d[k])*t*t*t); };
    x=at::KX(curve(0)); y=at::KY(curve(1)); z=curve(2);
}
FlumeSpot Between(double back,double front)
{
    double x0,y0,z0,x1,y1,z1; Point(back,x0,y0,z0); Point(front,x1,y1,z1);
    const double dx=x1-x0,dy=y1-y0,dz=z1-z0,n=std::max(1e-6,std::sqrt(dx*dx+dy*dy+dz*dz)),h=std::max(1e-6,std::hypot(dx,dy));
    FlumeSpot o{(x0+x1)*.5,(y0+y1)*.5,(z0+z1)*.5,dx/n,dy/n,dz/n,0.,0.,0.};
    o.ux=-dx/h*dz/n; o.uy=-dy/h*dz/n; o.uz=h/n;
    return o;
}
}

double FlumeLength() { return flume::FlumeLong; }
double FlumeMark(int which) { constexpr double at[]={flume::F_lift,flume::F_high,flume::F_drop,flume::F_pool}; return at[std::clamp(which,0,3)]; }
FlumeSpot FlumeAt(double s) { FlumeSpot o=flume::Between(s-.3,s+.3); flume::Point(s,o.x,o.y,o.z); return o; }
FlumeSpot FlumeLogAt(double s) { return flume::Between(s-1.35,s+1.35); }

Flume::Flume()
{
    logs[0].s=Stop; logs[0].open=true;
    logs[1].s=flume::F_high+14.; logs[1].v=2.2;
    logs[2].s=flume::F_lift-6.; logs[2].v=2.;
}

int Flume::Standing() const
{
    for(int i=0;i<Logs;i++) if(logs[i].open) return i;
    return -1;
}

bool Flume::Falls(int log) const { const double s=logs[log].s; return s>flume::F_drop-.5 && s<flume::F_pool+3.; }

void Flume::Step(double dt,int his,bool waits,unsigned mates,unsigned keeps)
{
    using namespace flume;
    const auto ahead=[](double from,double to) { double d=std::fmod(to-from,FlumeLong); return d<0.?d+FlumeLong:d; };
    for(int i=0;i<Logs;i++) {
        FlumeLog& t=logs[i];
        t.clock+=dt;
        double room=1e9;                 // to the log before it
        bool pool=false;                 // somebody still lies where he would come down
        for(int k=0;k<Logs;k++) if(k!=i) {
            room=std::min(room,ahead(t.s,logs[k].s));
            pool|=logs[k].s>F_drop-1. && logs[k].s<F_pool+12.;
        }
        if(t.open) {
            t.v=t.a=0.; t.s=Stop;
            // It lies there until he has made up his mind, and it takes a moment before it goes with him.
            const bool rides=i==his || (mates>>i&1u), stay=(keeps>>i&1u) || (rides?t.clock<1.6:waits);
            if(!stay && t.clock>(rides?1.6:7.) && room>7.5) { t.open=false; t.clock=0.; ++leaves; }
            continue;
        }
        const FlumeSpot here=Between(t.s-1.35,t.s+1.35);
        const double was=t.s;
        if(t.s>F_lift-1.5 && t.s<F_high-.5) t.a=std::clamp((1.9-t.v)*3.,-2.5,1.6);                       // the belt has it
        else {
            const double stream=t.s>F_high && t.s<F_drop?2.6:2.3;
            t.a=here.fz<-.10?-Gravity*here.fz-.35:std::clamp((stream-t.v)*.9,-1.2,1.2);
            // In the pool the water stops it, and flies up on both sides.
            if(t.s>F_pool-2.5 && t.v>stream) t.a-=.062*t.v*t.v+.5;
        }
        // Not into the log before it, and not down the hill before the pool is free.
        double left=room-5.2;
        if(pool && t.s<F_drop-1.2 && t.s>F_high) left=std::min(left,F_drop-1.4-t.s);
        // The landing.
        const double land=ahead(t.s,Stop);
        const bool gone=t.clock<4. && std::abs(std::remainder(t.s-Stop,FlumeLong))<5.;        // it has only just left
        if(land<14. && !gone) left=std::min(left,land);
        if(left<9.) { const double want=std::max(land<.5 && !gone?.16:0.,std::sqrt(std::max(0.,2.*.7*(left-.01)))); if(t.v>want) t.a=std::min(t.a,std::max(-6.,(want-t.v)*8.)); }
        t.v=std::max(0.,t.v+t.a*dt);
        t.s+=t.v*dt;
        if(was<F_pool-.5 && t.s>=F_pool-.5) { ++splashes; splashed=i; }
        if(t.s>=FlumeLong) t.s-=FlumeLong;
        const double near=std::abs(std::remainder(t.s-Stop,FlumeLong));
        if(near<.012 && t.v<.5 && !gone) { t.open=true; t.clock=0.; t.v=t.a=0.; t.s=Stop; ++stops; }
    }
}
}
