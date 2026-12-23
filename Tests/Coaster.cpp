// De Draak: is this a coaster a child can sit in? Speeds and forces a body can stand, no kinks, pillars that never stand in
// the way of a rider or on a road, and two trains that always come home and never meet.
#include "IslandCoaster.h"
#include "IslandSim.h"
#include "IslandAtlas.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
using namespace island;

static int faults=0;
static void Check(bool ok,const char* what,double a=0.,double b=0.) { if(!ok) { ++faults; std::printf("FAIL %s: %.3f %.3f\n",what,a,b); } }
static double Apart(const Beam& b,double x,double y,double z)
{
    const double dx=b.bx-b.ax,dy=b.by-b.ay,dz=b.bz-b.az,l=dx*dx+dy*dy+dz*dz;
    const double t=std::clamp(((x-b.ax)*dx+(y-b.ay)*dy+(z-b.az)*dz)/std::max(1e-9,l),0.,1.);
    return std::sqrt(std::pow(x-b.ax-t*dx,2)+std::pow(y-b.ay-t*dy,2)+std::pow(z-b.az-t*dz,2))-b.r;
}

int main()
{
    const double all=DragonLength();
    // ---- The line: closed, and every bend comes on gently.
    double turnMost=0.,rollMost=0.;
    for(double s=0.;s<all;s+=.25) {
        const TrackPoint a=DragonAt(s),b=DragonAt(s+.25);
        const double hop=std::sqrt(std::pow(b.x-a.x,2)+std::pow(b.y-a.y,2)+std::pow(b.z-a.z,2));
        Check(std::abs(hop-.25)<.02,"the line jumps",s,hop);
        turnMost=std::max(turnMost,std::acos(std::clamp(a.fx*b.fx+a.fy*b.fy+a.fz*b.fz,-1.,1.))/.25);
        rollMost=std::max(rollMost,std::acos(std::clamp(a.ux*b.ux+a.uy*b.uy+a.uz*b.uz,-1.,1.))/.25);
    }
    Check(turnMost<.19,"a bend is too sharp",turnMost);
    Check(rollMost<.3,"it rolls too fast",rollMost);
    // ---- What holds it up.
    const auto pillars=DragonPillars();
    double tight=99.;
    for(const Beam& b:pillars) for(double s=0.;s<all;s+=1.) {
        const TrackPoint p=DragonAt(s);
        // The heads and hands of the riders: from their knees to well above their heads.
        for(double up:{0.,.7,1.3}) for(double side:{-.9,0.,.9}) {
            const double rx=p.uy*p.fz-p.uz*p.fy,ry=p.uz*p.fx-p.ux*p.fz,rz=p.ux*p.fy-p.uy*p.fx;
            tight=std::min(tight,Apart(b,p.x+p.ux*up+rx*side,p.y+p.uy*up+ry*side,p.z+p.uz*up+rz*side));
        }
    }
    Check(tight>.45,"a pillar in the way of a rider",tight);
    Atlas map;
    for(const Beam& b:pillars) if(std::min(b.az,b.bz)<Terrain(b.az<b.bz?b.ax:b.bx,b.az<b.bz?b.ay:b.by)+.1) {
        const double x=b.az<b.bz?b.ax:b.bx,y=b.az<b.bz?b.ay:b.by;
        for(const auto& r:map.Roads()) for(size_t i=1;i<r.line.size();i++) {
            const auto &p=r.line[i-1],&q=r.line[i];
            const double dx=q.x-p.x,dy=q.y-p.y,t=std::clamp(((x-p.x)*dx+(y-p.y)*dy)/std::max(1e-9,dx*dx+dy*dy),0.,1.);
            Check(std::hypot(x-p.x-t*dx,y-p.y-t*dy)>r.width*.5+1.,"a pillar on a road",x,y);
        }
    }
    // The line itself: high above every road, and never in the ground.
    double lowest=99.,near=99.;
    for(double s=0.;s<all;s+=1.) {
        const TrackPoint p=DragonAt(s);
        lowest=std::min(lowest,p.z-1.9-std::max(0.,Terrain(p.x,p.y)));
        for(double q=s+12.;q<all+s-12.;q+=1.) { const TrackPoint o=DragonAt(q); near=std::min(near,std::sqrt(std::pow(o.x-p.x,2)+std::pow(o.y-p.y,2)+std::pow(o.z-p.z,2))); }
        for(const auto& r:map.Roads()) for(size_t i=1;i<r.line.size();i++) {
            const auto &a=r.line[i-1],&b=r.line[i];
            const double dx=b.x-a.x,dy=b.y-a.y,t=std::clamp(((p.x-a.x)*dx+(p.y-a.y)*dy)/std::max(1e-9,dx*dx+dy*dy),0.,1.);
            Check(std::hypot(p.x-a.x-t*dx,p.y-a.y-t*dy)>r.width*.5+3.,"the line over a road",p.x,p.y);
        }
    }
    Check(near>3.9,"two pieces of the line too close",near);
    Check(lowest>-1.6,"the line is in the ground",lowest);

    // ---- A round, at the pace of a slow computer and of a fast one.
    for(double dt:{1./120.,1./60.}) {
        Coaster c;
        double t=0.,top=0.,slow=99.,most=-9.,least=9.,side=0.,jerk=0.,out=0.,lap=0.;
        double lastUp=1.; bool first=true;
        while(c.trains[0].rounds<1 && t<400.) {
            c.Step(dt,0,false,false);
            const CoasterTrain& r=c.trains[0];
            if(r.phase==CoasterTrain::Open && r.clock>1. && out==0.) { c.trains[0].phase=CoasterTrain::Closing; c.trains[0].clock=0.; out=t; }
            t+=dt;
            if(r.phase!=CoasterTrain::Out && r.phase!=CoasterTrain::Coming) continue;
            top=std::max(top,r.v);
            const double at=r.Car(0);
            const Dragon::On on=DragonPart(r.s);
            if(int(on)>int(Dragon::On::Drop) && on!=Dragon::On::Brakes) slow=std::min(slow,r.v);
            // What his body feels there: from the change of speed and direction over a car's length.
            const double h=.9; const TrackPoint a=DragonAt(at-h),b=DragonAt(at),d=DragonAt(at+h);
            const double v2=r.v*r.v;
            const double fx=(d.fx-a.fx)/(2*h)*v2+b.fx*r.a,fy=(d.fy-a.fy)/(2*h)*v2+b.fy*r.a,fz=(d.fz-a.fz)/(2*h)*v2+b.fz*r.a+9.81;
            const double up=(fx*b.ux+fy*b.uy+fz*b.uz)/9.81;
            const double rx=b.uy*b.fz-b.uz*b.fy,ry=b.uz*b.fx-b.ux*b.fz,rz=b.ux*b.fy-b.uy*b.fx;
            const double lat=(fx*rx+fy*ry+fz*rz)/9.81;
            most=std::max(most,up); least=std::min(least,up); side=std::max(side,std::abs(lat));
            if(!first) jerk=std::max(jerk,std::abs(up-lastUp)/dt);
            lastUp=up; first=false;
        }
        lap=t-out;
        std::printf("line %.0f m, round %.1f s, top %.0f km/h, slowest %.1f m/s, up %.2f..%.2f g, side %.2f g, onset %.0f g/s, pillars %d (%.2f m free), pieces %.1f m apart\n",
            all,lap,top*3.6,slow,least,most,side,jerk,int(pillars.size()),tight,near);
        Check(lap>75. && lap<115.,"the round takes too long or too short",lap);
        Check(top<31.,"too fast",top);
        Check(slow>6.,"nearly stands still on the way",slow);
        Check(most<4.6 && least>-1.05,"more than a body likes",most,least);
        Check(side<1.45,"pressed against the side",side);
        Check(jerk<22.,"a blow",jerk);
        Check(c.trains[0].rounds==1,"it never came home",t);
    }
    // ---- An hour of trains, with somebody who gets in, dawdles, and stands on the track.
    Coaster c;
    double closest=1e9,longest=0.,since=0.;
    int his=-1,ridden=0;
    unsigned dice=7;
    const auto roll=[&](int n) { dice=dice*1103515245u+12345u; return int((dice>>16)%unsigned(n)); };
    bool waits=false,blocked=false;
    for(int i=0;i<120*3600;i++) {
        if(i%600==0) { waits=roll(3)==0; blocked=roll(6)==0; }
        if(his<0 && waits && c.Standing()>=0 && roll(900)==0) { his=c.Standing(); c.trains[his].phase=CoasterTrain::Closing; c.trains[his].clock=0.; }
        const int rounds=his>=0?c.trains[his].rounds:0;
        c.Step(1./120.,his,waits && his<0,blocked);
        if(his>=0 && c.trains[his].rounds>rounds) { ++ridden; his=-1; }
        const double d=std::abs(std::remainder(c.trains[0].s-c.trains[1].s,all));
        closest=std::min(closest,d);
        since+=1./120.;
        if(his<0 || c.trains[his].phase!=CoasterTrain::Closing) { longest=std::max(longest,his<0?0.:since); if(his<0) since=0.; }
        Check(std::isfinite(c.trains[0].s+c.trains[1].s+c.trains[0].v+c.trains[1].v),"nonsense");
    }
    std::printf("an hour: %d and %d rounds, %d with him, longest %.0f s, trains never nearer than %.1f m\n",c.trains[0].rounds,c.trains[1].rounds,ridden,longest,closest);
    Check(closest>Dragon::Cars*Dragon::Gap+3.,"the trains meet",closest);
    Check(c.trains[0].rounds>12 && c.trains[1].rounds>12,"a train got stuck",c.trains[0].rounds,c.trains[1].rounds);
    Check(ridden>5 && longest<190.,"he did not come home",ridden,longest);
    std::printf(faults?"%d faults\n":"coaster ok\n",faults);
    return faults?1:0;
}
