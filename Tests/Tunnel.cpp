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
constexpr unsigned Afternoons=72;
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
// He looks round with the stick in a long ride: up, down, aside and all the way round. The lens stays outside his ride and out of the rock, his roof never fills the picture, and nothing is cut open.
void Looks()
{
    const char* const looks[]={"down","up","left","right","round"}; const double sx[]={0.,0.,.5,-.5,1.4},sy[]={-.35,.35,0.,0.,-.1};
    for(double aspect:{1.7778,1.19}) for(const char* id:{"Bus","Scania"}) for(int look=0;look<5;look++) {      // the whole screen, and half of it
        double side=0.,most=0.,much=0.,cut=0.,rock=0.,inside=0.,secs=0.;
        for(const shape::Hall& h:shape::Halls()) if(!h.cave) {
            double run=0.; for(size_t i=1;i<h.line.size();i++) run+=std::hypot(h.line[i].x-h.line[i-1].x,h.line[i].y-h.line[i-1].y);
            Game g=Seated(id,On(h.line,0.),0.); sight::Chase chase; sight::Scene s; s.aspect=aspect; int k=0; const double L=g.Ride().length*.5,W=g.Ride().width*.5,H=g.Ride().length>7.5?3.3:2.2;
            for(double d=0.;d<std::min(run,260.)-L;d+=13.*Dt) {
                g.fleet[Garage]=On(h.line,d); g.fleet[Garage].speed=13.; g.time+=Dt; const double t=k*Dt; sight::Hand hand; if(t>3. && t<4.6) { hand.stickX=sx[look]*Dt*1.2; hand.stickY=sy[look]*Dt*1.2; }
                Control c; c.go=.5; chase.Look(g,c,hand,Dt); chase.given=c; s.cut=k++==0; const sight::Lens e=chase.Follow(g,s,Dt); const Pose& p=g.Player(); if(t<2.5) continue;
                const sight::Point way=sight::Along(e.yaw,e.pitch),right{-std::sin(e.yaw),std::cos(e.yaw),0.},up{-way.z*std::cos(e.yaw),-way.z*std::sin(e.yaw),std::cos(e.pitch)}; const double high=sight::High(e.fov),cs=std::cos(p.yaw),sn=std::sin(p.yaw);
                const sight::Point at{(e.eye.x-p.x)*cs+(e.eye.y-p.y)*sn,(e.eye.y-p.y)*cs-(e.eye.x-p.x)*sn,e.eye.z-p.z}; int hits=0,cuts=0;
                { const sight::Point d=sight::Point{p.x,p.y,p.z+1.}-e.eye; side=std::max(side,std::abs(d.x*right.x+d.y*right.y)/(std::max(1.,d.x*way.x+d.y*way.y+d.z*way.z)*high*aspect)); }
                for(int i=0;i<16;i++) for(int j=0;j<9;j++) {        // rays through the picture against the box of his ride
                    const sight::Point r=way+right*(((i+.5)/8.-1.)*high*aspect)+up*(((j+.5)/4.5-1.)*high); const double go[3]={r.x*cs+r.y*sn,r.y*cs-r.x*sn,r.z},o[3]={at.x,at.y,at.z},lo[3]={-L,-W,.4},hi[3]={L,W,H}; double in=-1.e9,out=1.e9;
                    for(int a=0;a<3;a++) { if(std::abs(go[a])<1.e-9) { if(o[a]<lo[a] || o[a]>hi[a]) in=1.e9; continue; } double x=(lo[a]-o[a])/go[a],y=(hi[a]-o[a])/go[a]; if(x>y) std::swap(x,y); in=std::max(in,x); out=std::min(out,y); }
                    if(out>std::max(0.,in)) { ++hits; cuts+=in<e.clip && out>e.clip; }
                }
                most=std::max(most,hits/144.); secs+=Dt; much+=hits>65?Dt:0.; cut+=cuts>1?Dt:0.;
                double top=0.; if(!shape::Roofed(e.eye.x,e.eye.y,e.eye.z,top) && Terrain(e.eye.x,e.eye.y)>e.eye.z) rock+=Dt; if(std::abs(at.x)<L+.1 && std::abs(at.y)<W+.1 && at.z<H+.1) inside+=Dt;
            }
        }
        std::printf("   %-7s looks %-6s his ride fills %.0f %% at most, more than 45: %.1f of %.0f s; cut open %.1f s, in the rock %.1f, in the ride %.1f; to the side at most %.2f\n",id,looks[look],100.*most,much,secs,cut,rock,inside,side);
        Say(side<.7,"his ride goes out of the picture over the side",side,aspect); Say(much<.02*secs,"his own roof fills the picture",much,secs); Say(cut<=0.,"his ride is cut open",cut); Say(rock<.01*secs,"the lens is in the rock while he looks",rock,secs); Say(inside<=0.,"the lens is in his ride",inside);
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
// The same child in the rides that ask for a lens of their own there, and he steps out and in again, and looks round now and then: the picture never jerks, not while he drives, not when he gets out.
void Calm()
{
    std::vector<Pose> from; for(const shape::Hall& h:shape::Halls()) if(!h.cave) { double run=0.; for(size_t i=1;i<h.line.size();i++) run+=std::hypot(h.line[i].x-h.line[i-1].x,h.line[i].y-h.line[i-1].y); for(double s=6.;s<run-6.;s+=9.) from.push_back(On(h.line,s)); }
    const char* const rides[]={"MonsterTruck","Bus","Scania","MonsterTruck","Tractor","Bus"}; double secs=0.,turns=0.,kicks=0.,nods=0.,jolts=0.; int outs=0,rough=0,sharp=0;
    for(unsigned k=0;k<Afternoons;k++) {
        std::mt19937 dice(k*6151u+7u); Pose at=from[dice()%from.size()]; if(dice()%2) at.yaw=Wrap(at.yaw+3.14159265); Game g=Seated(rides[k%6],at,0.); sight::Chase chase; sight::Scene s; s.aspect=k%4==3?1.19:1.7778;
        Control c; double next=0.,swaps=3.+4.*(dice()%1000)*.001,look=4.,sx=0.,yaw=0.,pitch=0.,turnWas=0.,nodWas=0.,quiet=0.; int ready=0; auto ride=g.active;
        for(int i=0;i<60*30;i++) {
            const double t=i*Dt; c.use=false; if(t>=next) { next=t+.4+1.8*(dice()%1000)*.001; const unsigned w=dice()%10; c.go=w<8?1.:0.; c.brake=w>=8?1.:0.; c.boost=dice()%4==0; c.steer=double(int(dice()%3)-1); }
            if(t>=swaps) { swaps=t+2.+6.*(dice()%1000)*.001; c.use=true; }
            if(t>=look) { look=t+3.+6.*(dice()%1000)*.001; sx=(int(dice()%3)-1)*.9; } sight::Hand hand; if(look-t<.7) hand.stickX=sx*Dt; 
            const double was=chase.yaw,tilt=chase.pitch; chase.Look(g,c,hand,Dt); const double asked=Wrap(chase.yaw-was),tilts=chase.pitch-tilt; c.viewYaw=chase.yaw; g.Step(c,Dt); chase.given=c; s.cut=i==0; const sight::Lens e=chase.Follow(g,s,Dt); const Pose& p=g.Player();
            if(g.active!=ride) { ride=g.active; ++outs; }
            quiet=asked!=0. || tilts!=0. || hand.stickX!=0.?.25:quiet-Dt; if(e.cut) ready=0;
            const double turn=(Wrap(e.yaw-yaw)-asked)/Dt*57.29578,nod=(e.pitch-pitch)/Dt*57.29578,kick=std::abs(turn-turnWas)/Dt,jolt=std::abs(nod-nodWas)/Dt; double top=0.;
            if(++ready>3 && quiet<=0. && shape::Roofed(p.x,p.y,p.z+.3,top)) {
                secs+=Dt; turns=std::max(turns,std::abs(turn)); nods=std::max(nods,std::abs(nod)); if(jolt>800. && ++sharp<6) std::printf("   afternoon %u %s at %.2f s (%.1f %.1f): the nodding changes with %.0f degrees/s2, from %.0f to %.0f\n",k,g.active==Foot?"on foot":g.Ride().id,t,p.x,p.y,jolt,nodWas,nod); jolts=std::max(jolts,jolt);
                if(kick>800.) { if(++rough<6) std::printf("   afternoon %u %s at %.2f s (%.1f %.1f): the turning changes with %.0f degrees/s2, from %.0f to %.0f\n",k,g.active==Foot?"on foot":g.Ride().id,t,p.x,p.y,kick,turnWas,turn); } kicks=std::max(kicks,kick);
            }
            yaw=e.yaw; pitch=e.pitch; turnWas=turn; nodWas=nod;
        }
    }
    std::printf("   %.0f s in the tunnels with the lens, %d times out or in: turns %.0f degrees/s and changes that by %.0f degrees/s2 at most (%d times over 800), nods %.0f and %.0f (%d times over 800)\n",secs,outs,turns,kicks,rough,nods,jolts,sharp);
    Say(rough==0,"the picture jerks in a tunnel",kicks,rough); Say(outs>100 && secs>300.,"too little seen of the picture in tunnels",outs,secs);
}
}
int main() { Picture(); Looks(); Calm(); Wild(); std::puts(bad?"TUNNELS NOT GOOD":"TUNNELS PASS"); return bad?1:0; }
