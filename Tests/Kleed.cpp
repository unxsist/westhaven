// What moves on the three dressed islands (IslandPendel, IslandSkate, IslandVeer), engine-free: the little train of the airport, the round of the children in the bowl, the boats between
// the islands and the little train of the ghost house. Do they keep to their way, off the land and the walls, apart from each other, and do they take him along? Kleed [trein|bak|boot|spook]
#include "IslandSim.h"
#include "IslandWerf.h"
#include "IslandSkate.h"
#include "IslandSpook.inl"
#include "IslandReis.h"
#include "WijkMuren.h"
#include <cmath>
#include <cstdio>
#include <cstring>
using namespace island; using werf::At; using werf::What;
static int bad=0;
static void Must(bool ok,const char* what,double got,double want) { std::printf("%s %-62s %8.2f (%g)\n",ok?"  ok ":" BAD ",what,got,want); if(!ok) ++bad; }
static constexpr double Dt=1./60.;
static void Stand(Game& g,double x,double y,double z) { g.active=Foot; Pose& q=g.fleet[size_t(Foot)]; q=Pose{}; q.x=x; q.y=y; q.z=z; g.rail.aboard=-1; }
// Walks towards a place; true when he is there.
static bool Go(const Game& g,Control& k,double x,double y,double near_=.6,double go=.7)
{
    const Pose& q=g.fleet[size_t(Foot)]; const double dx=x-q.x,dy=y-q.y,d=std::hypot(dx,dy); if(d<near_) return true;
    k.viewYaw=std::atan2(dy,dx); k.go=d<2.?.45:go; return false;
}
static std::vector<int> Own(const Werf& w,What what,int line=-1) { std::vector<int> v; for(size_t i=0;i<w.riders.size();i++) if(w.riders[i].what==what && (line<0 || w.riders[i].colour/10==line)) v.push_back(int(i)); return v; }
// Rides from where rider `what` stands with him beside it, to the other stop; gives the seconds, or -1.
static double Ride(Game& g,What what,int line,int car,double toX,double toY,double near_,double most)
{
    auto& w=g.werf; Control k; int phase=0; double since=0.; Pose& q=g.fleet[size_t(Foot)];
    for(double t=0.;t<most;t+=Dt) {
        k=Control{};
        if(phase==0) for(int o:Own(w,what,line)) { const auto& r=w.riders[size_t(o)]; const At a=r.Pose(car); if(r.v<.05 && std::hypot(a.x-q.x,a.y-q.y)<14.) { if(Go(g,k,a.x,a.y,.7)) { phase=1; since=t; } break; } }
        g.Step(k,Dt);
        // It leaves while he is still on his way to the middle of it: he is aboard all the same.
        if(phase==0) for(int o:Own(w,what,line)) { const auto& r=w.riders[size_t(o)]; const At a=r.Pose(car); if(r.v>.4 && q.z>a.z+.2 && std::abs((q.x-a.x)*std::cos(a.yaw)+(q.y-a.y)*std::sin(a.yaw))<5.5 && std::abs((q.y-a.y)*std::cos(a.yaw)-(q.x-a.x)*std::sin(a.yaw))<2.) { phase=1; since=t; } }
        if(phase==1 && std::hypot(q.x-toX,q.y-toY)<near_) return t-since;
    }
    std::printf("      stuck at %.1f %.1f %.2f, phase %d\n",q.x,q.y,q.z,phase); return -1.;
}
static void Trein()
{
    static Game g; auto& w=g.werf; w.Settle(g); const auto own=Own(w,What::Pendel); const auto& r=w.riders[size_t(own.at(0))]; double off=0.; for(double s=0.;s<r.way.Long();s+=2.) { const At a=r.way.On(s); off=std::max(off,std::abs(a.z-Surface(a.x,a.y))); }
    Must(off<.3,"train of the airport: furthest from the ground, m",off,.3); Stand(g,Pendel::StopX-3.,Pendel::StopY+3.,g.Floor(Pendel::StopX-3.,Pendel::StopY+3.,20.));
    const double t=Ride(g,What::Pendel,-1,1,Pendel::HallX,Pendel::HallY,9.,400.); Must(t>0. && t<260.,"train of the airport: seconds from the station to the hall",t,260.);
}
static void Bak()
{
    const double all=skate::Long(); double steep=0.,off=0.; for(double s=0.;s<all;s+=.25) { const auto a=skate::On(s); steep=std::max(steep,std::abs(a.pitch)); off=std::max(off,std::abs(a.z-Terrain(a.x,a.y))); }
    Must(off<.12,"bowl: the children follow the ground, m",off,.12); Must(steep<1.15,"bowl: steepest, rad",steep,1.15);
    // He walks in over the edge, stands on the bottom, and comes out again.
    static Game g; Stand(g,skate::X,skate::Y+4.,Terrain(skate::X,skate::Y+4.)); Control k; double t=0.; for(;t<40. && !Go(g,k,skate::X+24.,skate::Y);t+=Dt) { g.Step(k,Dt); k=Control{}; }
    Must(t<39.,"bowl: he walks out of it, s",t,39.);
}
static void Boot()
{
    static Game g; auto& w=g.werf; const auto firm=wijkmuren::Read(-1300.,-100.,4000.,2060.,true); for(const Block& b:firm) g.walls.push_back(b); w.Settle(g);
    for(int line=0;line<2;line++) {
        const auto own=Own(w,What::Veer,line); Must(int(own.size())==veer::Boats[line],"boats on this line",double(own.size()),veer::Boats[line]); if(own.empty()) continue;
        const auto& r=w.riders[size_t(own[0])]; double shoal=-1.e9,sx=0.,sy=0.,wall=1.e9,wx=0.,wy=0.,bend=0.; const double all=r.way.Long(); At was=r.way.On(0.);
        std::printf("      line %d: %.0f m, round %.0f s\n",line,all,r.when.round);
        for(double s=0.;s<all;s+=2.) {
            const At a=r.way.On(s); const double c=std::cos(a.yaw),n=std::sin(a.yaw); for(double u:{-5.,0.,5.}) for(double v:{-2.,2.}) { const double x=a.x+c*u-n*v,y=a.y+n*u+c*v,d=Terrain(x,y); if(d>shoal) { shoal=d; sx=x; sy=y; } }
            for(const Block& b:g.walls) if(b.low<6.5 && b.top>.6 && std::abs(b.x-a.x)<60. && std::abs(b.y-a.y)<60.) { const double d=std::hypot(std::max(0.,std::abs(b.x-a.x)-b.halfX),std::max(0.,std::abs(b.y-a.y)-b.halfY)); if(d<wall) { wall=d; wx=b.x; wy=b.y; } }
            if(s>0.) { double q=a.yaw-was.yaw; q-=2.*M_PI*std::floor(q/2./M_PI+.5); bend=std::max(bend,std::abs(q)/2.); } was=a;
        }
        std::printf("      shallowest at %.0f %.0f, nearest wall %.0f %.0f\n",sx,sy,wx,wy); Must(shoal<-1.1,"boats: water over the shallowest place, m",-shoal,1.1); Must(wall>2.06,"boats: nearest wall to the middle of the way, m",wall,2.06); Must(bend<.14,"boats: sharpest bend, rad/m",bend,.14);
        const veer::Jetty &J=veer::Jetties[line*2],&K=veer::Jetties[line*2+1]; const auto Shore=[](const veer::Jetty& j,double out) { return werf::V{j.x-(j.along?0.:j.side*out),j.y-(j.along?j.side*out:0.),0.}; };
        // From the beach over the gangway onto the pontoon, into the boat, and over the other one up the other beach.
        const werf::V a=Shore(J,J.gang+4.),b=Shore(K,K.gang+4.); Stand(g,a.x,a.y,g.Floor(a.x,a.y,20.)); Control k; double t=0.; bool there=false; for(;t<60. && !there;t+=Dt) { k=Control{}; there=Go(g,k,J.x,J.y,.5); g.Step(k,Dt); }
        const Pose& q=g.fleet[size_t(Foot)]; Must(there && q.z>.8,"boats: from the shore onto the jetty, height",q.z,.8);
        // Somebody left a boat right in the way: it is pushed aside, and the crossing goes on.
        { Pose& left=g.fleet[43]; const At at_=r.way.On(70.); left.x=at_.x; left.y=at_.y; left.z=.13; left.yaw=at_.yaw+1.; }
        const werf::V to{K.x+(K.along?0.:K.side*veer::Off),K.y+(K.along?K.side*veer::Off:0.),0.}; const double ride=Ride(g,What::Veer,line,0,to.x,to.y,5.,r.when.round+300.); Must(ride>0. && ride<r.when.round*.8,"boats: seconds of the crossing",ride,r.when.round*.8);
        there=false; for(t=0.;t<60. && !there;t+=Dt) { k=Control{}; const bool on=std::hypot(q.x-K.x,q.y-K.y)<1.2 || std::hypot(q.x-b.x,q.y-b.y)<K.gang+3.4; there=on?Go(g,k,b.x,b.y,1.):(Go(g,k,K.x,K.y,.4),false); g.Step(k,Dt); }
        Must(there,"boats: over the other jetty up the shore, s",t,60.);
        // Hull to hull: they pass each other in ways 13 m apart, and queue behind each other.
        double near_=1.e9; for(t=0.;t<r.when.round;t+=Dt) { g.Step(Control{},Dt); for(int i:own) for(int j:own) if(i<j) { const At p=w.riders[size_t(i)].Pose(),o=w.riders[size_t(j)].Pose(); if(std::hypot(p.x-o.x,p.y-o.y)<40.) for(double u:{-5.,0.,5.}) for(double v:{-5.,0.,5.}) near_=std::min(near_,std::hypot(p.x+u*std::cos(p.yaw)-o.x-v*std::cos(o.yaw),p.y+u*std::sin(p.yaw)-o.y-v*std::sin(o.yaw))); } }
        Must(near_>8.,"boats: nearest to each other in a round, m",near_,8.);
    }
}
static void Spook()
{
    static Game g; auto& w=g.werf; g.Furnish(SpookInside); w.Settle(g); const auto own=Own(w,What::Spook); const auto& r=w.riders[size_t(own.at(0))]; double wall=1.e9,wx=0.,wy=0.;
    for(double s=0.;s<r.way.Long();s+=.1) { const At a=r.way.On(s); for(int i=0;i<SpookInside.slabCount;i++) { const Slab& b=SpookInside.slabs[i]; if(b.low>1.9 || b.top<.32) continue; const double c=std::cos(a.yaw),n=std::sin(a.yaw);
        for(double u:{-.95,0.,1.05}) for(double v:{-.62,.62}) { const double x=a.x+c*u-n*v-spook::X,y=a.y+n*u+c*v-spook::Y,d=std::hypot(std::max(0.,std::abs(x-b.x)-b.halfX),std::max(0.,std::abs(y-b.y)-b.halfY)); if(d<wall) { wall=d; wx=x; wy=y; } } } }
    std::printf("      way %.0f m, round %.0f s, tightest at %.1f %.1f\n",r.way.Long(),r.when.round,wx,wy); Must(wall>.12,"ghost train: nearest wall to a car, m",wall,.12);
    // He steps in from the platform, rides through all four rooms and is back at the platform.
    Stand(g,spook::X,spook::Y-4.,spook::Z+.30); auto& q=g.fleet[size_t(Foot)]; Control k; int phase=0; bool room[4]{}; double since=0.,back=-1.; for(double t=0.;t<240. && back<0.;t+=Dt) {
        k=Control{}; if(phase==0) for(int o:own) { const auto& c=w.riders[size_t(o)]; const At a=c.Pose(0); if(c.v<.05 && std::hypot(a.x-q.x,a.y-q.y)<6.) { if(Go(g,k,a.x,a.y,.35)) { phase=1; since=t; } break; } }
        g.Step(k,Dt); const double x=q.x-spook::X,y=q.y-spook::Y; if(phase==1) { if(y>4.) room[x>6.8?0:x>0.?1:x>-6.8?2:3]=true; if(t-since>20. && y<-1. && std::abs(x)<3.) back=t-since; } }
    Must(room[0] && room[1] && room[2] && room[3],"ghost train: rooms he came through",room[0]+room[1]+room[2]+room[3],4.); Must(back>0.,"ghost train: seconds of a round",back,240.);
}
int main(int n,char** a)
{
    const auto Want=[&](const char* s) { return n<2 || !std::strcmp(a[1],s); };
    if(Want("trein")) Trein(); if(Want("bak")) Bak(); if(Want("boot")) Boot(); if(Want("spook")) Spook();
    std::printf(bad?"%d BAD\n":"KLEED PASS\n",bad); return bad?1:0;
}
