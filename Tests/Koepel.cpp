// Koepeldorp (IslandKoepel.h), engine-free and with the game's own rules: he climbs from the harbour to the rim over every stair, bounces over the domes down and
// up again until the bells ring, goes up in the cabin and down the slide, climbs out of the harbour, and nowhere in the village he can get stuck.
#include "IslandSim.h"
#include "IslandKoepel.h"
#include "WijkMuren.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
using namespace island;
namespace kd=island::koepel;
static int bad=0;
static void Check(bool ok,const char* what,double a=0.,double b=0.) { std::printf("%s  %s (%.2f, %.2f)\n",ok?"PASS":"FAIL",what,a,b); std::fflush(stdout); bad+=!ok; }
static Control To(const Game& g,double x,double y,double gas=1.) { Control c; c.go=gas; c.viewYaw=std::atan2(y-g.Player().y,x-g.Player().x); return c; }
static void Put(Game& g,double x,double y,double z,double yaw=0.) { Pose& p=g.fleet[Foot]; p={}; p.x=x; p.y=y; p.z=z; p.yaw=yaw; g.SetActiveForTest(); }
static double Walk(Game& g,const Waypoint& to,double near=.8,double most=20.) { for(double t=0.;t<most;t+=1./60.) { if(std::hypot(g.Player().x-to.x,g.Player().y-to.y)<near) return t; g.Step(To(g,to.x,to.y),1./60.); } return -1.; }
static bool Along(Game& g,int row,double a0,double a1) { const double r=kd::Edge(row)+1.8,d=a1>a0?1.:-1.; for(double a=a0;(a1-a)*d>0.;a+=d*2.5/r) if(Walk(g,kd::At(r,a),1.,8.)<0.) return false; return Walk(g,kd::At(r,a1),.8,8.)>=0.; }
int main() {
    if(!kd::Open) { std::printf("KOEPEL is not open yet\n"); return 0; }
    Game g; kd::Build(g); { std::vector<wijkmuren::Stand> put; for(int row=0;row<kd::Rows;row++) for(char k='a';k<'j';k++) put.push_back({"SM_StadKoepelrij"+std::to_string(row)+k,kd::X,kd::Y,90.});
        for(const char* n:{"SM_StadBovenplein","SM_StadCabinespoor","SM_StadGlijgoot"}) put.push_back({n,kd::X,kd::Y,90.});
        for(const auto& h:kd::Houses()) put.push_back({std::string("SM_Stad")+h.model,h.x,h.y,h.yaw*57.29577951308232});
        wijkmuren::Lay(g,-2125.,3160.,-1900.,3390.,put,kd::Stands()); }
    std::printf("%zu houses, %zu domes, %zu stairs, %zu openings, the slide has %zu places\n",kd::Houses().size(),kd::Domes().size(),kd::Flights().size(),kd::Gaps().size(),kd::Slide().size());
    // ---- The land: never through a floor, and at the edge of the bowl it is what it was.
    { double most=-99.; Waypoint at{}; for(int row=0;row<kd::Rows;row++) for(double r=kd::Edge(row)+.2;r<kd::First+kd::Deep*(row+1);r+=.8) for(double a=-kd::Wide;a<=kd::Wide;a+=1./r) { const Waypoint p=kd::At(r,a); const double h=Terrain(p.x,p.y)-kd::Level(row); if(h>most) { most=h; at=p; } }
      Check(most<-.2,"the ground lies under every terrace",most); if(most>=-.2) std::printf("  at %.1f %.1f\n",at.x,at.y);
      most=-99.; for(double r=kd::First+kd::Deep*kd::Rows;r<kd::PleinBack;r+=1.) for(double a=-kd::PleinHalf;a<=kd::PleinHalf;a+=.02) { const Waypoint p=kd::At(r,a); most=std::max(most,Terrain(p.x,p.y)-kd::Level(kd::Rows-1)); } Check(most<-.05,"and under the square on the rim",most);
      double step=0.; for(double a=-3.14;a<3.14;a+=.02) for(double r=15.;r<150.;r+=1.) { const Waypoint p=kd::At(r,a),q=kd::At(r+.5,a); const double d=std::abs(Terrain(p.x,p.y)-Terrain(q.x,q.y))/.5; if(d>step) { step=d; at=p; } } Check(step<7.,"no cut in the land that is like a knife",step); std::printf("  the steepest at %.1f %.1f\n",at.x,at.y);
      double least=99.; for(double r=0.;r<kd::Edge(0)-1.2;r+=1.) for(double a=-1.5;a<1.5;a+=.1) { const Waypoint p=kd::At(r,a); if(std::abs(a)<1.02) least=std::min(least,-Terrain(p.x,p.y)); } Check(least>1.2,"water enough in the harbour",least); }
    for(size_t k=0;k<kd::Slide().size();k+=3) { const Waypoint& q=kd::Slide()[k]; const double h=Terrain(q.x,q.y); if(h>q.z-.15) { Check(false,"the slide lies above the ground",q.z,h); std::printf("  at %.1f %.1f\n",q.x,q.y); break; } }
    for(int k=0;k<=20;k++) { const double r=kd::RopeLowR+(kd::RopeHighR-kd::RopeLowR)*k/20.,z=kd::Level(0)+(kd::Level(kd::Rows-1)-kd::Level(0))*k/20.; const Waypoint q=kd::At(r,kd::RopeA); if(Terrain(q.x,q.y)>z-.15) { Check(false,"the rails lie above the ground",z,Terrain(q.x,q.y)); break; } }
    // ---- Every house: a floor before its door and nothing in the way.
    { int shut=0; for(const auto& h:kd::Houses()) { const double x=h.x+std::cos(h.yaw)*.75,y=h.y+std::sin(h.yaw)*.75; if(std::abs(g.Floor(x,y,h.z+.4)-h.z)>.1 || g.Obstructed(x,y,h.z+.05,.3)) { shut++; std::printf("  %s on terrace %d at %.2f\n",h.model,h.row,h.a); } } Check(!shut,"room before every door",shut); }
    // ---- The garden on the slopes: on the ground, beside the village, clear of the slide and the cabin; both sides have theirs.
    { int south=0,north=0,wrong=0; std::vector<int> kinds(size_t(kd::Kinds),0);
      for(const auto& p:kd::Garden()) {
          (p.y>kd::Y?south:north)++; kinds[size_t(p.kind)]++; const double land=Terrain(p.x,p.y); bool ok=p.z<=land && p.z>land-1.4 && land>2.;
          for(const Waypoint& q:kd::Slide()) if(std::hypot(q.x-p.x,q.y-p.y)<1.6 && q.z<p.z+1.6*p.size) ok=false;
          for(int k=0;k<=40;k++) { const Waypoint q=kd::At(kd::RopeLowR+(kd::RopeHighR-kd::RopeLowR)*k/40.,kd::RopeA); if(std::hypot(q.x-p.x,q.y-p.y)<2.4) ok=false; }
          for(const Block& b:g.walls) if(std::abs(b.x-p.x)<12. && std::abs(b.y-p.y)<12. && b.top>(b.firm?land+3.2:p.z+.3) && b.low<p.z+1.) {            // firm: the crag beside the rails, measured in layers of 2.8 m; its face lies about level with the soil
              const double dx=p.x-b.x,dy=p.y-b.y; if(std::abs(dx*b.turn.c+dy*b.turn.s)<b.halfX && std::abs(dy*b.turn.c-dx*b.turn.s)<b.halfY) { ok=false; break; }
          }
          if(!ok && wrong++<60) std::printf("  plant %d at %.1f %.1f %.1f, land %.1f\n",p.kind,p.x,p.y,p.z,land);
      }
      int least=9999; for(int n:kinds) least=std::min(least,n); std::printf("  %d plants in the south, %d in the north, the rarest kind %d times\n",south,north,least);
      Check(!wrong && south>90 && north>70 && south+north<450 && least>5,"the garden on both slopes",wrong,south+north); }
    // ---- From the harbour to the rim over the stairs, in the south and in the north, and down again.
    for(int s:{1,-1}) { Waypoint p=kd::At(kd::Edge(0)+2.,0.); Put(g,p.x,p.y,kd::Level(0)); bool ok=true; double at=0.,took=0.; int row=0; std::vector<kd::Flight> mine; for(const auto& f:kd::Flights()) if(f.foot*s>0.) mine.push_back(f);
        for(const auto& f:mine) { if(!ok) break; const double base=kd::Edge(f.row)+(f.row?0.:2.),r=base+(kd::FlightIn+kd::FlightOut)*.5,away=(f.foot>f.top?1.:-1.)*1.1/r; row=f.row;
            ok=Along(g,f.row,at,f.foot+away) && Walk(g,kd::At(r,f.foot+away),.6)>=0.; for(int k=1;k<=8 && ok;k++) ok=Walk(g,kd::At(r,f.foot+(f.top-f.foot)*k/8.),.6)>=0.; const double mid=(f.top+f.rest)*.5; if(ok) ok=Walk(g,kd::At(r,mid),.5)>=0. && Walk(g,kd::At(kd::Edge(f.row+1)+1.8,mid),.6)>=0.; at=mid; if(ok) ok=std::abs(g.Player().z-kd::Level(f.row+1))<.3; }
        if(ok) { took=g.time; ok=Along(g,kd::Rows-1,at,0.) && Walk(g,kd::At(96.,0.),1.)>=0.; }
        Check(ok,s>0?"up over the southern stairs, through the gate to the square":"up over the northern stairs",row,g.Player().z); if(!ok) std::printf("  he stands at %.1f %.1f %.1f on the way from terrace %d\n",g.Player().x,g.Player().y,g.Player().z,row);
        for(size_t k=mine.size();k-- && ok;) { const auto& f=mine[k]; const double base=kd::Edge(f.row)+(f.row?0.:2.),r=base+(kd::FlightIn+kd::FlightOut)*.5,mid=(f.top+f.rest)*.5; ok=(k+1==mine.size()?Walk(g,kd::At(88.,0.),1.)>=0. && Along(g,f.row+1,0.,mid):Along(g,f.row+1,mine[k+1].foot,mid)) && Walk(g,kd::At(r,mid),.6)>=0.; for(int q=8;q-- && ok;) ok=Walk(g,kd::At(r,f.foot+(f.top-f.foot)*q/8.),.6)>=0.; if(ok) ok=std::abs(g.Player().z-kd::Level(f.row))<.6; row=f.row; if(ok) { const double away=(f.foot>f.top?1.:-1.)*1.2/r; ok=Walk(g,kd::At(kd::Edge(f.row)+1.8,f.foot+away),.9)>=0.; } }
        Check(ok,"and down again",row,g.Player().z); if(!ok) std::printf("  he stands at %.1f %.1f %.1f\n",g.Player().x,g.Player().y,g.Player().z); }
    // ---- Over the domes, with the jump key held: down, and up again.
    for(int chain:{0,1}) for(bool down:{true,false}) { kd::Choir life; std::vector<kd::Event> out; std::vector<const kd::Dome*> way; for(const auto& d:kd::Domes()) if(d.chain==chain) way.push_back(&d); std::sort(way.begin(),way.end(),[&](auto* a,auto* b) { return down?a->row>b->row:a->row<b->row; });
        Put(g,way[0]->x,way[0]->y,way[0]->z+4.5); g.fleet[Foot].vz=-3.; g.airborne=true; size_t next=0; int notes=0,rows=0,most=0; double t=0.; double high=0.;
        for(;t<90. && !rows;t+=1./60.) { const Pose& p=g.Player(); const size_t to=std::min(next,way.size()-1); const double dx=way[to]->x-p.x,dy=way[to]->y-p.y,far=std::hypot(dx,dy);
            // Up: he leaves for the next one only when he is on his way up from a good bounce, as a child does after a few tries.
            Control c=To(g,way[to]->x,way[to]->y,std::clamp(far*.9,0.,1.)); if(!down && next && far>2.6 && p.z<way[to]->z-.8 && g.fleet[Foot].vz<11.) { const Waypoint b{way[next-1]->x,way[next-1]->y,0.}; if(p.z<way[to]->z-3.) c=To(g,b.x,b.y,std::clamp(std::hypot(b.x-p.x,b.y-p.y)*.9,0.,1.)); }
            c.up=g.airborne || std::fmod(t,.5)<.25?1.:0.; g.Step(c,1./60.); high=std::max(high,g.Player().z); const kd::Someone me{g.Player().x,g.Player().y,g.Player().z,true}; out.clear(); life.Step(1./60.,{&me,1},out); for(const auto& e:out) { if(e.what==kd::Does::Row) rows++; else { notes++; most=std::max(most,e.count); if(kd::Domes()[size_t(e.dome)].row==way[to]->row) next=std::min(way.size()-1,to+1); } } }
        Check(rows==1,down?"from dome to dome down to the harbour, and the bells ring":"and up again, dome after dome",t,most); if(!rows) std::printf("  chain %d: %d notes, at most %d in a row, he is at %.1f %.1f %.1f, next is terrace %d\n",chain,notes,most,g.Player().x,g.Player().y,g.Player().z,way[next]->row); }
    // ---- The cabin up and down, the slide into the water, and out of it.
    { const Waypoint lo=kd::At(kd::RopeLowR,kd::RopeA),hi=kd::At(kd::RopeHighR,kd::RopeA),in=kd::At(kd::Edge(0)+3.5,-.98); Put(g,in.x,in.y,kd::Level(0)); bool ok=Walk(g,lo,.9)>=0.; double t=0.; for(;t<40. && !(g.riding<0 && g.Player().z>kd::Level(kd::Rows-1)-.5);t+=1./60.) g.Step(To(g,lo.x,lo.y,g.riding<0 && t<3.?1.:0.),1./60.);
      ok=ok && t<40.; Check(ok,"the cabin brings him up",t,g.Player().z); const double r=kd::Edge(kd::Rows-1)+1.8; if(ok) ok=Walk(g,kd::At(r,-1.0),1.,20.)>=0.; Check(ok,"and he walks out of it onto the top terrace",g.Player().x,g.Player().y); if(!ok) std::printf("  at %.1f %.1f %.1f, riding %d\n",g.Player().x,g.Player().y,g.Player().z,g.riding);
      if(ok) { ok=Walk(g,kd::At(kd::RopeHighR,kd::RopeA+.06),.7,20.)>=0. ; for(t=0.;t<40. && g.Player().z>kd::Level(0)+.5;t+=1./60.) g.Step(To(g,hi.x,hi.y,g.riding<0?1.:0.),1./60.); Check(t<40.,"and down again",t,g.Player().z); }
      const auto& way=kd::Slide(); const Waypoint q=kd::At(kd::Edge(kd::Rows-1)+1.8,.98); Put(g,q.x,q.y,kd::Level(kd::Rows-1)); ok=Walk(g,way.front(),.7,10.)>=0. || g.riding>=0; double fast=0.; for(t=0.;t<60. && !(g.riding<0 && g.Player().z<3.);t+=1./60.) { const Pose was=g.Player(); g.Step(To(g,way.front().x,way.front().y,g.riding<0?1.:0.),1./60.); fast=std::max(fast,std::hypot(g.Player().x-was.x,g.Player().y-was.y)*60.); }
      Check(ok && t<60.,"the slide takes him down into the harbour",t,fast); for(double u=0.;u<2.;u+=1./60.) g.Step({},1./60.); const Waypoint out=kd::At(kd::Edge(0)+2.,.80); for(t=0.;t<40.;t+=1./60.) { g.Step(To(g,out.x,out.y),1./60.); if(!g.Swimming() && g.Player().z>1.2) break; } Check(t<40.,"and he climbs out onto the quay",t,g.Player().z); if(t>=40.) std::printf("  at %.1f %.1f %.1f\n",g.Player().x,g.Player().y,g.Player().z); }
    { int tries=0,out=0; for(double r=3.;r<18.;r+=4.) for(double a=-1.4;a<1.45;a+=.35) { const Waypoint p=kd::At(r,a); if(Terrain(p.x,p.y)>-.7) continue; ++tries; Put(g,p.x,p.y,-.6); const Waypoint to=kd::At(kd::Edge(0)+2.,std::clamp(a,-.9,.9)); double t=0.; for(;t<40.;t+=1./60.) { g.Step(To(g,to.x,to.y),1./60.); if(!g.Swimming() && g.Player().z>1.2) break; } if(t<40.) out++; else std::printf("  not out from %.1f %.1f: he is at %.1f %.1f %.1f\n",p.x,p.y,g.Player().x,g.Player().y,g.Player().z); } Check(out==tries && tries>15,"swimmers climb out by themselves",out,tries); }
    // ---- Wherever he comes down in the village, he gets away from there.
    { int tries=0,stuck=0; unsigned dice=7; const auto roll=[&] { dice=dice*1664525u+1013904223u; return double(dice>>8)/16777216.; };
      for(int k=0;k<260;k++) { const double r=kd::Edge(0)+roll()*86.,a=(roll()*2.-1.)*1.25; const Waypoint p=kd::At(r,a); const double z=g.Stand(p.x,p.y,80.); if(z<.2) continue; ++tries; bool free=false; double far=0.;
        for(int way=0;way<8 && !free;way++) { Put(g,p.x,p.y,z+.05); for(double t=0.;t<4. && !free;t+=1./60.) { Control c; c.go=1.; c.viewYaw=way*6.28318530718/8.; c.up=std::fmod(t,1.)<.1?1.:0.; g.Step(c,1./60.); far=std::max(far,std::hypot(g.Player().x-p.x,g.Player().y-p.y)); free=far>6.; } }
        if(!free) { stuck++; std::printf("  stuck at %.1f %.1f %.1f (r %.1f, a %.2f): %.1f m\n",p.x,p.y,z,r,a,far); } } Check(!stuck && tries>150,"he can always get away",stuck,tries); }
    std::printf(bad?"KOEPEL: %d WRONG\n":"KOEPEL PASS\n",bad); return bad?1:0;
}
