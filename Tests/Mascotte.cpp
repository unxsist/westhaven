// The mascot of the stadium: it greets him, walks ahead through the gate, keeps out of everybody's way, runs to whoever scored, and never gets stuck.
#include "IslandMascotte.h"
#include "IslandSites.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

using namespace island::mascotte; namespace at=island::at;
namespace
{
int failed=0; constexpr double dt=1./60.,Pi=3.14159265358979323846;
void Expect(bool good,const std::string& what) { if(!good) { ++failed; std::printf("FAIL %s\n",what.c_str()); } }
struct Kid { double x,y,yaw=0.,v=0.; void To(double tx,double ty,double pace) { const double d=std::hypot(tx-x,ty-y); v+=std::clamp((d<.3?0.:pace)-v,-9.*dt,7.*dt); if(d>.05) { yaw=std::atan2(ty-y,tx-x); x+=std::cos(yaw)*std::min(d,v*dt); y+=std::sin(yaw)*std::min(d,v*dt); } } One Is(bool foot=true,double room=1.25) const { return {x,y,yaw,v,foot,room}; } };
// What is solid on its way: the turnstiles, the bus, the front of the stadium with its gate, the stands.
bool Free(double x,double y)
{
    const auto box=[&](double cx,double cy,double hx,double hy) { return std::abs(x-cx)<hx+.3 && std::abs(y-cy)<hy+.3; };
    if(box(at::SX(675.4),at::SY(-15.35),.8,2.7) || box(at::SX(675.4),at::SY(15.35),.8,2.7) || box(at::SX(664.8),at::SY(-21.),6.,1.3) || box(at::SX(669.),at::SY(-48.),1.9,1.9) || box(at::SX(667.),at::SY(25.),3.1,5.2)) return false;
    return !(x>at::SX(682.5) && x<at::SX(697.5) && std::abs(y)>9.) && y>-39.6 && y<39.6;
}
}

int main()
{
    // He comes over the square, lets himself be taken along, and it is ahead of him all the way in.
    {
        Zebra z; Kid k{at::SX(655.),at::SY(-24.)}; Sees s; s.many=1; bool waved=false,open=false,came=false,free=true; double least=9.,most=0.,when=-1.; double turned=0.,was=0.;
        for(double t=0.;t<90.;t+=dt) {
            if(t<2.) k.v=0.; else if(t<8.) k.To(at::SX(670.),-10.,3.); else if(!z.Inside() || t<12.) { if(std::hypot(z.x-k.x,z.y-k.y)>3.) k.To(z.x,z.y,3.6); else k.v=0.; } else k.To(at::SX(720.),-30.,3.6);
            s.who[0]=k.Is(); s.football=true; s.ballX=750.; z.Step(s,dt);
            waved|=z.act==Act::Wave; open|=z.act==Act::Open; came|=z.act==Act::Come; free&=Free(z.x,z.y); if(t>1.) least=std::min(least,std::hypot(z.x-k.x,z.y-k.y)); most=std::max(most,z.speed);
            if(z.Inside() && when<0.) when=t;
            turned=std::max(turned,t>0.?std::abs(std::remainder(z.yaw-was,2.*Pi))/dt:0.); was=z.yaw;
        }
        std::printf("greets: wave %d, arms %d, come %d; inside after %.0f s; nearest %.2f m, fastest %.1f m/s, turns %.1f rad/s\n",waved,open,came,when,least,most,turned);
        Expect(waved && (open || came),"it greets him"); Expect(when>0. && when<60.,"it takes him along to the pitch"); Expect(free,"never through something solid"); Expect(least>.75,"not on top of him"); Expect(most<6.,"no faster than a child"); Expect(turned<12.5,"it turns round like somebody in a suit");
    }
    // He does not come along: it stops after a while, and does not keep asking.
    {
        Zebra z; Kid k{at::SX(664.),at::SY(-9.)}; Sees s; s.many=1; int leads=0; bool was=false,free=true;
        for(double t=0.;t<120.;t+=dt) { k.v=0.; s.who[0]=k.Is(); z.Step(s,dt); free&=Free(z.x,z.y); const bool now=z.x>at::SX(679.); leads+=now && !was; was=now; }
        std::printf("he stays: %d times ahead in 120 s, now at %.1f %.1f\n",leads,z.x,z.y); Expect(leads<=4,"it does not nag"); Expect(z.x<at::SX(699.) && free,"it stays with him");
    }
    // Alone on the square, for ten minutes: it walks about and never into anything.
    {
        Zebra z; Kid k{at::SX(652.),at::SY(60.)}; Sees s; s.many=1; bool free=true; double way=0.; int acts=0; Act last=Act::Stand; bool places[3]={};
        for(double t=0.;t<600.;t+=dt) { s.who[0]=k.Is(); z.Step(s,dt); free&=Free(z.x,z.y); way+=z.speed*dt; acts+=z.act!=last; last=z.act; places[0]|=std::hypot(z.x-at::SX(672.6),z.y+9.)<1.5; places[1]|=std::hypot(z.x-at::SX(672.6),z.y+33.)<1.5; places[2]|=std::hypot(z.x-at::SX(672.6),z.y-11.)<1.5; }
        std::printf("alone: %.0f m in ten minutes, %d movements\n",way,acts); Expect(free,"alone and through nothing"); Expect(way>100. && acts>60,"it is alive"); Expect(places[0] && places[1] && places[2],"it comes to all three places");
    }
    // During a match: along with the ball, off the grass, and he can always get past it.
    {
        Zebra z; Kid k{at::SX(740.),at::SY(5.)}; Sees s; s.many=1; s.football=true; double off=0.,n=0.,on=0.,least=9.; int hops=0;
        for(double t=0.;t<240.;t+=dt) {
            s.ballX=at::SX(761.)+45.*std::sin(t*.13); s.ballY=20.*std::sin(t*.31); s.heat=.5+.5*std::sin(t*.05);
            if(std::fmod(t,40.)<20.) k.To(s.ballX,s.ballY,5.); else k.To(at::SX(761.)+35.*std::sin(t*.4),-36.,5.);      // sometimes he runs along the line, right through where it stands
            s.who[0]=k.Is(); z.Step(s,dt); if(t<10.) continue; off+=std::abs(z.x-(at::SX(761.)+(s.ballX-at::SX(761.))*.72)); n+=1.; on+=z.y>-34.; least=std::min(least,std::hypot(z.x-k.x,z.y-k.y)); hops=z.passes;
        }
        std::printf("match: %.1f m from its place on average, %.0f%% on the grass, nearest %.2f m, %d hops\n",off/n,100.*on/n,least,hops); Expect(off/n<9.,"it goes along with the ball"); Expect(on/n<.05,"beside the pitch"); Expect(least>.5,"it steps aside"); Expect(hops>0,"a hop when he runs past");
    }
    // A goal: to him, and back to the line afterwards.
    {
        Zebra z; Kid k{at::SX(780.),at::SY(-6.)}; Sees s; s.many=1; s.football=true; s.ballX=at::SX(790.); double near=99.; bool danced=false;
        for(double t=0.;t<60.;t+=dt) { s.feast=t>12. && t<24.; s.feastX=k.x; s.feastY=k.y; s.who[0]=k.Is(); z.Step(s,dt); if(s.feast) { near=std::min(near,std::hypot(z.x-k.x,z.y-k.y)); danced|=t>20. && (z.act==Act::Cheer || z.act==Act::Dance || z.act==Act::Clap); } }
        std::printf("goal: %.1f m from him, danced %d, afterwards at y=%.1f\n",near,danced,z.y); Expect(near<4. && near>1.2 && danced,"the feast is with him"); Expect(z.y<-34.5,"and back to the line");
    }
    // Somebody drives straight at it, from everywhere, at every speed: it is never touched.
    {
        double least=99.; int runs=0;
        for(int from=0;from<16;from++) for(double v:{4.,9.,16.,26.}) {
            Zebra z; Sees s; s.many=1; s.drives=from%2; s.who[0]={at::SX(761.),at::SY(20.),0.,0.,false,3.6}; for(double t=0.;t<4.;t+=dt) z.Step(s,dt);
            const double a=from*Pi/8.,sx=z.x-std::cos(a)*v*2.6,sy=z.y-std::sin(a)*v*2.6; ++runs;
            for(double t=0.;t<4.;t+=dt) { const double x=sx+std::cos(a)*v*t,y=sy+std::sin(a)*v*t; s.who[0]={x,y,a,v,false,3.6}; z.Step(s,dt); const double ax=z.x-x,ay=z.y-y,ah=std::abs(ax*std::cos(a)+ay*std::sin(a)),sd=std::abs(-ax*std::sin(a)+ay*std::cos(a)); least=std::min(least,std::max(ah-2.2,sd-.95)); }
        }
        std::printf("driven at %d times: nearest %.2f m from the bodywork\n",runs,least); Expect(least>.25,"never hit");
    }
    // Four children round it, and a hug.
    {
        Zebra z; Sees s; s.many=4; Kid k[4]={{at::SX(740.),at::SY(-34.)},{at::SX(746.),at::SY(-37.)},{at::SX(743.),at::SY(-39.)},{at::SX(750.),at::SY(-35.)}}; bool sane=true;
        for(double t=0.;t<60.;t+=dt) { for(int i=0;i<4;i++) { k[i].To(at::SX(745.)+4.*std::sin(t*.7+i*1.6),-36.+3.*std::cos(t*.9+i*1.6),2.5); s.who[size_t(i)]=k[i].Is(); } z.held=t>30. && t<34.; const double x=z.x; z.Step(s,dt); if(z.held) sane&=x==z.x; sane&=std::isfinite(z.x) && std::abs(z.x-at::SX(761.))<70. && std::abs(z.y)<45.; }
        Expect(sane,"four children and a hug");
    }
    std::printf(failed?"%d wrong\n":"Mascot tests passed.\n",failed); return failed?1:0;
}
