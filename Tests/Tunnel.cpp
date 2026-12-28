// In the tunnels of the roads: the picture stays behind him, and the rock stops a ride with its sides and not only with its middle.
#include "Measure.h"
#include "IslandOutline.h"
#include "IslandShape.h"
#include "IslandView.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
using namespace measure;
namespace
{
int bad=0;
void Say(bool good,const char* what,double a=0.,double b=0.) { if(!good) { ++bad; std::printf("FAIL  %s (%.2f, %.2f)\n",what,a,b); } }
Pose On(const std::vector<Waypoint>& w,double s)
{
    size_t i=0; double l=0.; for(;;i++) { l=std::hypot(w[i+1].x-w[i].x,w[i+1].y-w[i].y); if(s<=l || i+2>=w.size()) break; s-=l; }
    const double t=std::min(1.,s/l); return {w[i].x+(w[i+1].x-w[i].x)*t,w[i].y+(w[i+1].y-w[i].y)*t,w[i].z+(w[i+1].z-w[i].z)*t+.02,std::atan2(w[i+1].y-w[i].y,w[i+1].x-w[i].x)};
}
// Right through, both ways: how far the lens stands from him, and whether there is rock between them.
void Picture()
{
    for(const shape::Hall& h:shape::Halls()) if(!h.cave) for(const char* id:{"Sport","Bus","Scania"}) for(int back=0;back<2;back++) {
        auto line=h.line; if(back) std::reverse(line.begin(),line.end()); double run=0.; for(size_t i=1;i<line.size();i++) run+=std::hypot(line[i].x-line[i-1].x,line[i].y-line[i-1].y);
        Game g=Seated(id,On(line,0.),0.); sight::Chase chase; sight::Scene s; s.aspect=back?1.19:2.39; int k=0,n=0,shut=0; double least=1.e9,sum=0.;
        for(double d=0.;d<run;d+=.25) {
            g.fleet[Garage]=On(line,d); g.fleet[Garage].speed=15.; g.time+=Dt; chase.given=Control{}; s.cut=k++==0; const sight::Lens e=chase.Follow(g,s,Dt); const Pose& p=g.Player(); if(d<10.) continue;
            const double far=std::hypot(std::hypot(e.eye.x-p.x,e.eye.y-p.y),e.eye.z-p.z-1.); least=std::min(least,far); sum+=far; ++n;
            double floor=0.; if(!sight::Tube(e.eye,0.,floor) && Terrain(e.eye.x,e.eye.y)>e.eye.z) ++shut;
        }
        const double want=g.Ride().length*.5+2.; if(back==0 || least<want) std::printf("   %-16s %-7s the lens is %.1f m away, %.1f at least; %d of %d pictures out of the rock itself\n",h.name,id,sum/n,least,shut,n);
        Say(least>want*.8,"the lens sits in his roof",least,want); Say(shut*50<n,"the lens is in the rock",shut,n);
    }
}
// Like a child: gas, turbo, brake, and the wheel anywhere.
void Wild()
{
    std::vector<Pose> from; for(const shape::Hall& h:shape::Halls()) if(!h.cave) { double run=0.; for(size_t i=1;i<h.line.size();i++) run+=std::hypot(h.line[i].x-h.line[i-1].x,h.line[i].y-h.line[i-1].y); for(double s=6.;s<run-6.;s+=9.) from.push_back(On(h.line,s)); }
    const char* const rides[]={"MonsterTruck","Bus","Sport","Tractor","Scania","Rally","Kart","Mini"}; double in=0.,half=0.,deepest=0.,still=0.,longest=0.;
    for(unsigned k=0;k<64;k++) {
        std::mt19937 dice(k*7919u+13u); Pose at=from[dice()%from.size()]; if(dice()%2) at.yaw=Wrap(at.yaw+3.14159265); Game g=Seated(rides[k%8],at,0.); Control c; double next=0.,here=0.;
        for(int i=0;i<60*45 && g.active==Garage;i++) {
            if(i*Dt>=next) { next=i*Dt+.4+1.8*(dice()%1000)*.001; c=Control{}; const unsigned w=dice()%10; c.go=w<8?1.:0.; c.brake=w>=8?1.:0.; c.boost=dice()%3==0; c.steer=double(int(dice()%3)-1); }
            g.Step(c,Dt); const Pose& p=g.Player(); double top=0.; if(!shape::Roofed(p.x,p.y,p.z+.3,top) || Terrain(p.x,p.y)<p.z+3.) { here=0.; continue; }
            in+=Dt; const double deep=Buried(g,Garage,p); deepest=std::max(deepest,deep); if(deep>.5) half+=Dt; if(std::abs(p.speed)<.5 && c.go>.5) { still+=Dt; here+=Dt; longest=std::max(longest,here); } else here=0.;
        }
    }
    std::printf("   %.0f s wild in the tunnels: %.1f %% of it half a metre into the rock, %.2f m at the most; %.1f %% standing with the gas down, %.1f s on end\n",in,100.*half/in,deepest,100.*still/in,longest);
    Say(half<.01*in,"rides drive in the rock",half,in); Say(longest<4.,"and he gets stuck there",longest);
}
}
int main() { Picture(); Wild(); std::puts(bad?"TUNNELS NOT GOOD":"TUNNELS PASS"); return bad?1:0; }
