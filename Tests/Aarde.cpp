// Right through the earth: nine pulls of the lever and the hole is open, whoever stands on the lid is thrown and stands on his feet again; he falls through from both
// ends and comes out at the other; he can steer, turn over and be called away at any moment; two who jump after each other find each other, two from both sides meet
// at the heart, and a friend sees the drill and the pipes do the same; both pipes stand on free, level ground.
#include "IslandAtlas.h"
#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
using namespace island;
namespace
{
constexpr double Dt=1./60.; using A=Aarde; int wrong=0;
void Must(bool good,const char* what) { if(!good) { std::printf("FAIL %s\n",what); ++wrong; } }
Control E() { Control c; c.use=true; return c; }
void Sit_(Game& g,double s,const Control& c={}) { for(int i=0;i<int(s/Dt);i++) g.Step(c,Dt); }
void Put(Game& g,double x,double y,double z) { g.SetActiveForTest(Foot); Pose& p=g.fleet[size_t(Foot)]; p=Pose{}; p.x=x; p.y=y; p.z=g.Floor(x,y,z+.5); g.airborne=false; }
std::unique_ptr<Game> New(int end,double dx=2.3,double dy=0.)
{
    auto g=std::make_unique<Game>(); g->walls.push_back({RigX,RigY,33.,24.,RigDeck,RigDeck-1.,true}); A::Stand(*g); const auto& e=A::Ends[end]; Put(*g,e.x+dx,e.y+dy,e.z); Sit_(*g,.2); return g;
}
bool Stands(const Game& g) { const Pose& p=g.Player(); return !g.airborne && g.werf.on==Werf::None && !g.Obstructed(p.x,p.y,p.z,.3) && std::abs(p.z-g.Floor(p.x,p.y,p.z+.4))<.12; }
}
int main(int n,char** a)
{
    const auto Want=[&](const char* one) { if(n<2) { std::printf("== %s\n",one); return true; } for(int i=1;i<n;i++) if(!std::strcmp(a[i],one)) return true; return false; };
    if(Want("weg")) {                                                                    // the way and its other way round
        double worst=0.,step=0.; for(int from=0;from<2;from++) for(double q=0.;q<=A::Long;q+=.37) {
            const auto f=A::On(q,from); double r=0.,w=0.,u=0.; const double side=1.3,in=-.8; const A::V p{f.at.x+f.up.x*in,f.at.y+side,f.at.z+f.up.z*in}; Must(A::Finds(p,r,w,u),"he is not found in it"); worst=std::max({worst,std::abs(r-q),std::abs(w-side),std::abs(u-in)});
            const auto o=A::On(q+.01,from); step=std::max(step,std::abs(o.ahead.x-f.ahead.x)+std::abs(o.ahead.z-f.ahead.z)); Must(std::abs(f.ahead.x*f.up.x+f.ahead.z*f.up.z)<1e-9,"not square");
        }
        std::printf("found within %.3f m; the way turns at most %.4f in a centimetre; %.0f m long\n",worst,step,A::Long); Must(worst<.05 && step<.01,"the way does not fit");
    }
    if(Want("boren")) {
        auto g=New(0); auto& q=g->werf.aarde; const auto& e=A::Ends[0]; Must(g->werf.Near(*g)==Werf::Offer::Nothing,"the pipe is open before he drilled");
        Put(*g,e.x+A::LeverX,e.y+A::LeverY+1.,e.z); Must(g->werf.Near(*g)==Werf::Offer::Drill,"he cannot reach the lever"); int bursts=0,seen=q.events; const auto Count=[&]{ for(;seen<q.events;seen++) bursts+=q.ring[size_t(seen&31)].what==A::Say::Burst; };
        for(int k=0;k<4;k++) { g->Step(E(),Dt); Must(q.boring,"it does not drill"); Sit_(*g,1.2+.2*k); Count(); } Sit_(*g,2.); Count(); std::printf("four pulls: depth %d, %d bursts\n",q.depth,bursts); Must(q.depth==4 && bursts==4,"a pull is lost");
        for(int k=0;k<3;k++) { g->Step(E(),Dt); Sit_(*g,.12); } Must(q.depth==6 && q.boring,"pulling fast does not go faster"); Sit_(*g,2.); Must(q.depth==7,"the last one of three is lost");
        // Somebody stands on the lid.
        double high=0.; for(int k=0;k<2;k++) { Put(*g,e.x+.3,e.y-.2,e.z+A::Rim); Must(std::abs(g->Player().z-e.z-A::Rim)<.02,"he cannot stand on the lid"); q.boring=true; q.drills=0.; double top=0.,t=0.; bool up=false; for(;t<9.;t+=Dt) { g->Step({},Dt); top=std::max(top,g->Player().z-e.z-A::Rim); up|=g->airborne; if(up && !g->airborne) break; }
            std::printf("the lid, layer %d: %.1f m up, %.1f s, lands %.1f m from the pipe\n",q.depth,top,t,std::hypot(g->Player().x-e.x,g->Player().y-e.y)); Must(up && Stands(*g) && top>high,"he is not thrown well"); high=top; }
        Must(q.Open() && high>10.,"it is not through"); Must(std::hypot(g->Player().x-e.x,g->Player().y-e.y)>A::Wide,"he falls back into it");
        Put(*g,e.x+A::LeverX,e.y+A::LeverY+1.,e.z); for(int k=0;k<12;k++) { g->Step(E(),Dt); Sit_(*g,.3); } Must(q.Open() && q.burps==12,"it does not burp any more");
    }
    if(Want("vallen")) for(int end=0;end<2;end++) for(int way=0;way<4;way++) {
        auto g=New(end,way==3?-2.6:2.3); auto& q=g->werf.aarde; if(end==0) q.depth=A::Layers; const auto &e=A::Ends[end],&o=A::Ends[1-end]; Must(g->werf.Near(*g)==Werf::Offer::Hole,"he cannot get in"); if(way==3) { Control c; c.go=1.; Sit_(*g,.9,c); } else g->Step(E(),Dt); Must(g->werf.on==Werf::Earth,"he is not in it");
        double t=0.,far_=0.,fast=0.,step=0.,turn=0.; A::Frame last=q.Body(); bool inside=false; int events=0;
        for(;t<60. && g->werf.on==Werf::Earth;t+=Dt) {
            Control c; if(way==1) { const double k=t*1.7; c.steer=std::sin(k); (std::cos(k*.7)>0.?c.go:c.brake)=std::abs(std::cos(k*.7)); c.use=int(t/Dt)%70==0; } else if(way==2) { c.steer=1.; c.go=1.; c.jump=int(t)%2==0; }
            g->Step(c,Dt); if(g->werf.on!=Werf::Earth) break; const auto now=q.Body(); if(inside && q.Inside() && q.out<0.) { step=std::max(step,std::sqrt(std::pow(now.at.x-last.at.x,2.)+std::pow(now.at.y-last.at.y,2.)+std::pow(now.at.z-last.at.z,2.))); turn=std::max(turn,std::hypot(now.ahead.x-last.ahead.x,now.ahead.z-last.ahead.z)); far_=std::max(far_,std::hypot(q.right,q.up)); fast=std::max(fast,q.v); }
            inside=q.Inside(); last=now; const Pose& p=g->Player(); Must(std::isfinite(p.x+p.y+p.z),"no place"); events=q.events;
        }
        const double rides=t; Must(g->Player().x>o.x-3. && g->Player().x<o.x+3.,"not at the other side"); double high=0.; for(t=0.;t<8. && (g->airborne || t<.3);t+=Dt) { g->Step({},Dt); high=std::max(high,g->Player().z-o.z); }
        std::printf("from %d, way %d: %.1f s, %.1f m from the middle, %.1f m/s, step %.2f, turn %.3f, touched %d, over %d times; out %.1f m high, stands %.1f m from the pipe\n",end,way,rides,far_,fast,step,turn,q.touched,q.flips,high,std::hypot(g->Player().x-o.x,g->Player().y-o.y));
        Must(rides>20. && rides<36.,"too short or too long"); Must(far_<A::Free+.05 && step<.42 && turn<.03,"it jolts"); Must(Stands(*g),"he does not stand"); Must(std::hypot(g->Player().x-o.x,g->Player().y-o.y)>A::Wide+.3,"he falls straight back in"); Must(high>4.,"he does not pop out"); if(way==1) Must(q.flips>8,"no somersaults");
        Sit_(*g,3.); Must(g->werf.on==Werf::None && Stands(*g),"he is taken in again"); Must(q.Open(),"the hole is shut behind him"); (void)e; (void)events;
    }
    if(Want("weggeroepen")) for(double when:{.4,3.,12.,20.}) for(int how=0;how<2;how++) {
        auto g=New(1); g->Step(E(),Dt); Sit_(*g,when); Must(g->werf.on==Werf::Earth,"he is not in it"); if(how) { Control c; c.reset=true; g->Step(c,Dt); } else g->werf.Drop(*g); Sit_(*g,1.5); Must(Stands(*g) && !g->werf.aarde.Falls() && g->Player().z<60.,"called away he does not stand"); }
    // He chooses a train on the map while he falls: then he sits in the train, and nowhere else.
    if(Want("weggeroepen")) {
        auto g=New(1); g->Step(E(),Dt); Sit_(*g,5.); Must(g->werf.on==Werf::Earth && !g->Rests(),"he falls on while he looks at the map"); const bool caught=!g->rail.trains.empty() && g->Catch(0); Sit_(*g,1.);
        Must(!caught || (g->rail.aboard==0 && !g->werf.Busy() && !g->werf.aarde.Falls()),"he sits in the train and falls through the earth"); std::printf("train: %s\n",caught?"caught":"there is none");
    }
    if(Want("samen")) for(int kind=0;kind<3;kind++) {
        // 0: four seconds after each other; 1: from both ends at once; 2: from both ends, one three seconds later.
        std::unique_ptr<Game> g[2]; for(int k=0;k<2;k++) { g[k]=New(kind?1-k:0); g[k]->werf.outside=true; g[k]->words.on=true; g[k]->words.me=uint8_t(k); g[k]->words.who=3; if(kind) g[k]->werf.aarde.depth=A::Layers; if(kind==0) { Pose& p=g[k]->fleet[size_t(Foot)]; if(k) p.x-=4.6; } }
        double clock=100.; struct Mail { double at; Werf::Note n; }; std::vector<Mail> post[2]; struct Place { double at; Werf::V v; }; std::vector<Place> seen[2]; double least=1e9,beside=0.,meets=0.; bool early=false;
        const auto Both=[&](double s,const Control& c0,const Control& c1) { for(int i=0;i<std::max(1,int(s/Dt));i++) { clock+=Dt; for(int k=0;k<2;k++) { Game& me=*g[k]; me.werf.clock=clock; const Pose& his=g[1-k]->Player(); seen[k].push_back({clock+.1,{his.x,his.y,his.z}}); while(seen[k].size()>1 && seen[k][1].at<=clock) seen[k].erase(seen[k].begin()); me.werf.others.assign(8,Werf::V{0.,0.,-1e5}); me.werf.others[size_t(1-k)]=seen[k][0].v;
            for(size_t m=0;m<post[k].size();) if(post[k][m].at<=clock) { me.werf.Hear(post[k][m].n); post[k].erase(post[k].begin()+long(m)); } else ++m;
            me.Step(k?c1:c0,Dt); for(const auto& note:me.werf.told) post[1-k].push_back({clock+.08,note}); me.werf.told.clear(); }
            const auto &p=g[0]->Player(),&q=g[1]->Player(); const double d=std::sqrt(std::pow(p.x-q.x,2.)+std::pow(p.y-q.y,2.)+std::pow(p.z-q.z,2.)); if(g[0]->werf.aarde.Inside() && g[1]->werf.aarde.Inside()) { least=std::min(least,d); if(d<3.) beside+=Dt; const double q0=g[0]->werf.aarde.Q(); if(d<3. && std::abs(q0-A::Half)<14.) early=true; } } };
        Both(.3,{},{});
        if(kind==0) { // The first drills, the other sees it.
            Pose& p=g[0]->fleet[size_t(Foot)]; const Pose was=p; p.x=A::Ends[0].x+A::LeverX; p.y=A::Ends[0].y+A::LeverY+1.; for(int k=0;k<9;k++) { Both(Dt,E(),{}); Both(k%2?1.7:.4,{},{}); } Both(2.5,{},{}); Must(g[0]->werf.aarde.Open() && g[1]->werf.aarde.Open(),"it is open for one of them only"); std::printf("depths %d and %d\n",g[0]->werf.aarde.depth,g[1]->werf.aarde.depth); p=was; Pose& o=g[1]->fleet[size_t(Foot)]; o.x=A::Ends[0].x-2.3; o.y=A::Ends[0].y; o.z=A::Ends[0].z; g[1]->airborne=false; Both(.3,{},{}); }
        Both(Dt,E(),{}); if(kind==0) Both(4.,{},{}); if(kind==2) Both(3.,{},{}); Both(Dt,{},E()); Must(g[1]->werf.on==Werf::Earth,"the other one is not in it"); double t=0.; for(;t<70. && (g[0]->werf.on==Werf::Earth || g[1]->werf.on==Werf::Earth);t+=.1) Both(.1,{},{});
        Both(4.,{},{}); meets=std::min(g[0]->werf.aarde.meets,g[1]->werf.aarde.meets); std::printf("together %d: nearest %.1f m, beside each other for %.1f s, met %.0f times, %.0f s\n",kind,least,beside,meets,t);
        Must(meets>=1 && least<3.,"they do not find each other"); if(kind) Must(early && beside>.8,"they do not meet at the heart"); else Must(beside>10.,"they do not stay together"); Must(t<45.,"it takes too long"); Must(Stands(*g[0]) && Stands(*g[1]),"they do not stand");
        // Somebody new knows that it is open.
        if(kind==0) { g[1]=New(0); g[1]->werf.outside=true; g[1]->words.on=true; g[1]->words.me=1; g[1]->words.who=3; g[0]->words.who=1; Both(.5,{},{}); g[0]->words.who=3; Both(3.,{},{}); Must(g[1]->werf.aarde.Open(),"who comes later finds it shut"); }
    }
    if(Want("plek")) {
        // The list of walls is written out of the whole world, so the pipe itself stands in it as well: its lid, its board, its lever. Those are no obstacle to it.
        auto bare=std::make_unique<Game>(); const size_t before=bare->walls.size(); A::Stand(*bare); const std::vector<Block> own(bare->walls.begin()+long(before),bare->walls.end()); int mine=0;
        const auto Own=[&](const Block& b) { for(const Block& o:own) if(std::abs(o.x-b.x)<.02 && std::abs(o.y-b.y)<.02 && std::abs(o.halfX-b.halfX)<.02 && std::abs(o.halfY-b.halfY)<.02 && std::abs(o.top-b.top)<.02) return true; return false; };
        auto g=std::make_unique<Game>(); const Atlas map; std::ifstream in("Tests/World.txt"); std::string line; int walls=0;
        while(std::getline(in,line)) if(line.size()>2 && line[0]=='W') { std::istringstream s(line.substr(1)); Block b{}; int deck=0; s>>b.x>>b.y>>b.halfX>>b.halfY>>b.top>>b.low>>deck; if(double turn=0.;s>>turn) b.turn=turn; b.deck=deck!=0; if(Own(b)) { ++mine; continue; } if(std::hypot(b.x-A::Ends[0].x,b.y-A::Ends[0].y)<120. || std::hypot(b.x-A::Ends[1].x,b.y-A::Ends[1].y)<120.) { g->walls.push_back(b); ++walls; } }
        std::printf("%d walls, and %d of the pipes themselves\n",walls,mine);
        for(int i=0;i<2;i++) {
            const auto& f=A::Ends[i]; double low=1e9,high=-1e9; int shut=0; const auto Look=[&](double cx,double cy,double r1) { for(int k=0;k<24;k++) for(double r:{0.,r1*.5,r1}) { const double x=cx+r*std::cos(k*.2618),y=cy+r*std::sin(k*.2618),z=g->Floor(x,y,f.z+.3); low=std::min(low,z); high=std::max(high,z); shut+=g->Obstructed(x,y,f.z+.05,.35); } };
            Look(f.x,f.y,3.4); if(i==0) Look(f.x+A::LeverX,f.y+A::LeverY,1.4); for(double k=0.;k<=6.;k+=1.) Look(f.x+k*std::cos(f.yaw),f.y+k*std::sin(f.yaw),1.2); for(double s:{-1.5,1.5}) Look(f.x+s,f.y+A::BoardY,.5);
            Pose road; const bool way=i && map.OnRoad(f.x,f.y,9.,road); double near=1e9; const char* what="-"; const auto Is=[&](double x,double y,double z,const char* w) { if(std::abs(z-f.z)<8. && std::hypot(x-f.x,y-f.y)<near) { near=std::hypot(x-f.x,y-f.y); what=w; } };
            for(int t=0;t<TripCount;t++) Is(Trip(t).start.x,Trip(t).start.y,Trip(t).start.z,"trip");
            for(const auto& s:g->spots) Is(s.x,s.y,s.z,s.id);
            for(size_t v=1;v<g->fleet.size();v++) Is(g->fleet[v].x,g->fleet[v].y,g->fleet[v].z,"ride");
            std::printf("pipe %d (%.1f,%.1f,%.1f): ground %.2f to %.2f, %d places shut%s, nearest %s at %.1f m\n",i,f.x,f.y,f.z,low,high,shut,way?", ON A ROAD":"",what,near); Must(std::abs(low-f.z)<.12 && std::abs(high-f.z)<.12,"not level"); Must(shut==0,"something stands there"); Must(!way,"on a road"); Must(near>5.,"too close to something he uses");
        }
    }
    if(wrong) std::printf("%d THINGS WRONG\n",wrong); else std::printf("ALL GOOD\n"); return wrong?1:0;
}
