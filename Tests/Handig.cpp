// How a controller feels (Source/Eiland/IslandHandig.h): g++ -std=c++20 -I. Tests/Handig.cpp
#include "../Source/Eiland/IslandHandig.h"
#include <cstdio>
using namespace island::hand;
static int bad=0;
static void Is(bool good,const char* what,double was) { if(!good) { ++bad; std::printf("FAIL %s: %.4f\n",what,was); } }
int main()
{
    for(int i=0;i<360;i++) {
        const double a=i*.0174533; const Two rest=Move(.12*std::cos(a),.12*std::sin(a)), half=Move(.5*std::cos(a),.5*std::sin(a)), full=Move(.95*std::cos(a),.95*std::sin(a));
        Is(rest.Long()==0.,"a resting thumb walks",rest.Long()); Is(full.Long()>.999,"the rim is not full speed",full.Long());
        Is(std::abs(std::remainder(std::atan2(half.y,half.x)-a,6.2831853))<1e-6,"the direction bends",a); Is(half.Long()>.3 && half.Long()<.5,"half a stick",half.Long());
    }
    for(double x=0.;x<1.;x+=.01) { Is(Steer(x+.01)>=Steer(x),"steering goes back",x); Is(Steer(-x)==-Steer(x),"left is not right",x); }
    for(double hz:{30.,60.,120.}) for(int pace=0;pace<3;pace++) {
        Look l; double turned=0.,was=0.,rough=0.; const double dt=1./hz;
        for(int i=0;i<int(hz*2.);i++) { const Two d=l.Step(i<hz?1.:0.,0.,pace,dt); turned+=d.x; rough=std::max(rough,std::abs(d.x/dt-was)*dt/.0333333); was=d.x/dt; }
        std::printf("%3.0f Hz, pace %d: %.2f rad in a second, %.1f degrees a second at the most\n",hz,pace,turned,57.2958*(pace==0?.62:pace==1?1.:1.5)*Look::Most);
        Is(l.yaw==0.,"it never stops",l.yaw);
        const double k=pace==0?.62:pace==1?1.:1.5; Is(turned>2.3*k && turned<3.2*k,"a second at the rim",turned);
    }
    { Look l; double t=0.; for(int i=0;i<60;i++) t+=l.Step(.3,0.,1,1./60.).x; std::printf("a third of the stick: %.2f rad in a second\n",t); Is(t>.05 && t<.4,"aiming finely",t); }
    { Look l; Two d; for(int i=0;i<60;i++) d=l.Step(0.,1.,1,1./60.); Is(d.y>0. && d.x==0.,"up is not up",d.y); }
    { Run r; r.Step(true,1.,.016); Is(r.on,"no run",0.); for(int i=0;i<60;i++) r.Step(false,.9,.016); Is(r.on,"the run stops by itself",0.); for(int i=0;i<20;i++) r.Step(false,0.,.016); Is(!r.on,"standing still he still runs",0.); }
    { Held h; int n=0; for(int i=0;i<20;i++) n+=h.Step(true,.8,.016); Is(n==0,"a tap counts",n); h.Step(false,.8,.016); for(int i=0;i<200;i++) n+=h.Step(true,.8,.016); Is(n==1,"held counts once",n); }
    std::printf(bad?"HANDIG_FAIL %d\n":"HANDIG_PASS\n",bad); return bad!=0;
}
