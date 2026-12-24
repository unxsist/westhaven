// The hockey table: nobody cheats, nothing gets stuck, a young child wins, and two screens see the same match.
#include "IslandSim.h"
#include "IslandInside.h"
#include "IslandHouse.inl"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <tuple>
#include <vector>
#include <algorithm>

using namespace island;
static int bad=0;
#define CHECK(What) do { if(!(What)) { std::printf("FAILED %s:%d %s\n",__FILE__,__LINE__,#What); bad++; } } while(0)
static unsigned dice=7; static double Roll() { dice=dice*1103515245u+12345u; return ((dice>>8)&0xffff)/65536.; }

// How a child plays: he sees it late, presses whole keys, holds them a while, and often just bangs forward.
struct Kid { double late,wild; double go=0.,across=0.,next=0.; std::vector<std::pair<double,double>> seen={};
    void Play(const Hockey& h,double dt) { const double s=h.mine?-1.:1.; seen.push_back({h.u*s,h.v*s}); const size_t n=size_t(late/dt); if(seen.size()>n+1) seen.erase(seen.begin());
        next-=dt; if(next>0.) return; next=.12+.18*Roll(); const double pu=seen[0].first,pv=seen[0].second,mu=h.side[h.mine].u*s,mv=h.side[h.mine].v*s;
        if(Roll()<wild) { go=Roll()<.6?1.:-1.; across=Roll()<.5?1.:-1.; return; }
        across=pv>mv+.06?1.:pv<mv-.06?-1.:0.; go=pu<.0 && pu>mu && std::abs(pv-mv)<.14?1.:pu>.0 || pu<mu?-1.:0.; } };

int main()
{
    // Eight hours of matches for three children, each hour with dice of its own: a clumsy one, an ordinary one and his father. (One hour is twenty matches: too few to tell luck from skill.)
    for(auto [late,wild,least,most,name]:{std::tuple{.40,.45,.35,.80,"clumsy"},std::tuple{.28,.25,.50,.90,"young"},std::tuple{.15,.03,.55,1.,"father"}}) {
        int goals=0,hits=0,walls=0,games=0,won=0,fewest=999; double longest=0.,widest=0.,skill=0.; const double dt=1./60.;
        for(unsigned hour=0;hour<8;hour++) { dice=7u+hour*7919u; Hockey h; h.Sit(0); Kid kid{late,wild}; double still=0.,gap=0.;
            for(double t=0.;t<3600.;t+=dt) { const double u=h.u,v=h.v; kid.Play(h,dt); h.Step(kid.go,kid.across,dt);
                for(int i=0;i<h.count;i++) { const auto& e=h.heard[i]; goals+=e.what==Hockey::What::Goal || e.what==Hockey::What::Won; hits+=e.what==Hockey::What::Bat; walls+=e.what==Hockey::What::Wall; }
                CHECK(std::isfinite(h.u+h.v+h.vu+h.vv) && std::abs(h.v)<=Hockey::HalfW && std::abs(h.u)<=Hockey::HalfL+Hockey::Puck+.05); if(bad>3) return 1;
                const bool live=h.wait<=0. && h.winner<0; if(live && std::hypot(h.u-u,h.v-v)<.0004) still+=dt; else still=0.; longest=std::max(longest,still); gap=live?gap+dt:0.; widest=std::max(widest,gap); }
            games+=h.games; won+=h.won; fewest=std::min(fewest,h.games); skill+=h.skill/8.; }
        const double wins=double(won)/std::max(1,games);
        std::printf("%-10s %3d matches, wins %2.0f%%, a goal every %4.1f s, %4.1f hits and %.1f walls a goal, longest rally %.0f s, longest still %.1f s, robot %.2f\n",name,games,wins*100.,8.*3600./goals,double(hits)/goals,double(walls)/goals,widest,longest,skill);
        CHECK(fewest>12 && wins>least && wins<=most && longest<4. && widest<120.); }
    // Two screens with a delay of 80 thousandths of a second: the same score at the end, and the puck nearly at the same place.
    { Hockey a,b; a.Sit(0); b.Sit(1); a.Arrives(1); b.Arrives(0); Kid ka{.28,.2},kb{.2,.1}; const double dt=1./60.; struct Post { double t; int kind; double p[4]; }; std::vector<Post> toA,toB; double off=0.; int n=0,far_=0; double beat=0.;
      const auto Out=[&](Hockey& h,std::vector<Post>& to,double t,bool tick) { bool goal=false; for(int i=0;i<h.count;i++) goal|=h.heard[i].what==Hockey::What::Goal || h.heard[i].what==Hockey::What::Won;
          if(h.told) { if(goal) to.push_back({t+.08,2,{0,0,0,0}}); else to.push_back({t+.08,1,{h.u,h.v,h.vu,h.vv}}); } if(tick) to.push_back({t+.08,0,{h.side[h.mine].u,h.side[h.mine].v,0,0}}); };
      const auto In=[&](Hockey& h,std::vector<Post>& from,double t) { while(!from.empty() && from[0].t<=t) { const Post m=from[0]; from.erase(from.begin()); const int o=1-h.mine; if(m.kind==0) h.Moves(o,m.p[0],m.p[1]); else if(m.kind==1) h.Struck(o,m.p[0],m.p[1],m.p[2],m.p[3]); else h.Scored(h.mine); } };
      int sa=0,sb=0,goals=0; for(double t=0.;t<900.;t+=dt) { beat+=dt; const bool tick=beat>=.125; if(tick) beat=0.; In(a,toA,t); In(b,toB,t); ka.Play(a,dt); kb.Play(b,dt); a.Step(ka.go,ka.across,dt); b.Step(kb.go,kb.across,dt); Out(a,toB,t,tick); Out(b,toA,t,tick);
          for(int i=0;i<a.count;i++) goals+=a.heard[i].what==Hockey::What::Goal || a.heard[i].what==Hockey::What::Won;
          if(a.side[0].goals!=b.side[0].goals || a.side[1].goals!=b.side[1].goals) { far_++; } sa=a.games; sb=b.games;
          if(a.wait<=0. && b.wait<=0. && a.winner<0 && b.winner<0) { off+=std::hypot(a.u-b.u,a.v-b.v); n++; } }
      std::printf("two screens: %d and %d matches, %d goals, puck %.3f m apart on average, other score %.1f%% of the time\n",sa,sb,goals,off/n,100.*far_/(900.*60.)); CHECK(std::abs(sa-sb)<=1 && goals>10 && off/n<.25 && far_<900.*60.*.05); }
    // The other falls away: the robot takes over again.
    { Hockey a; a.Sit(0); a.Arrives(1); CHECK(a.side[1].who==Hockey::Who::Far); for(int i=0;i<300;i++) a.Step(0.,0.,1./60.); CHECK(a.side[1].who==Hockey::Who::Robot); a.Struck(1,1e300,0,0,0); a.Moves(5,0,0); a.Arrives(-1); }
    // In the house: he walks to the table, plays with his keys, and walks away with the same key.
    { Game g; g.Furnish(HouseInside); g.SetActiveForTest(Foot); Pose& me=g.fleet[Foot]; int seen=0;
      for(size_t i=0;i<g.spots.size();i++) if(!std::strcmp(g.spots[i].id,"airhockey")) { const auto s=g.spots[i]; me.x=s.x; me.y=s.y; me.z=s.z; me.yaw=s.yaw; me.speed=0.; Control c; g.Step(c,1./60.); CHECK(g.nook==int(i)); c.use=true; g.Step(c,1./60.); c.use=false; CHECK(g.hockey.mine==seen);
          for(int k=0;k<240;k++) { c.go=1.; c.steer=k%40<20?1.:-1.; g.Step(c,1./60.); } CHECK(g.framing.hold && g.hockey.mine==seen && std::hypot(me.x-s.x,me.y-s.y)<1.); c.go=c.steer=0.; c.use=true; g.Step(c,1./60.); CHECK(g.hockey.mine<0); c.use=false; for(int k=0;k<60;k++) g.Step(c,1./60.);
          c.go=1.; c.viewYaw=s.yaw+3.14159; const double x=me.x; for(int k=0;k<60;k++) g.Step(c,1./60.); CHECK(std::abs(me.x-x)>.8); seen++; }
      CHECK(seen==2); }
    // The album on the landing: two arrow keys turn its leaves, one leaf at a time, and he gets away from it.
    { Game g; g.Furnish(HouseInside); g.SetActiveForTest(Foot); Pose& me=g.fleet[Foot]; bool seen=false; g.reading.pages=5; g.reading.page=4;
      for(size_t i=0;i<g.spots.size();i++) if(!std::strcmp(g.spots[i].id,"album")) { seen=true; const auto s=g.spots[i]; me.x=s.x; me.y=s.y; me.z=s.z; me.yaw=s.yaw; Control c; g.Step(c,1./60.); c.use=true; g.Step(c,1./60.); c.use=false; CHECK(g.reading.on);
          for(int k=0;k<40;k++) { g.Step(c,1./60.); }
          for(int k=0;k<6;k++) { c.steer=-1.; for(int q=0;q<10;q++) g.Step(c,1./60.); c.steer=0.; for(int q=0;q<10;q++) g.Step(c,1./60.); CHECK(g.reading.page==std::max(0,3-k)); }
          c.steer=1.; for(int k=0;k<60*5;k++) g.Step(c,1./60.); CHECK(g.reading.page==4 && g.framing.hold); c.steer=0.; c.use=true; g.Step(c,1./60.); c.use=false; CHECK(!g.reading.on); for(int k=0;k<40;k++) g.Step(c,1./60.); CHECK(!g.reading.on); }
      CHECK(seen); }
    std::puts(bad?"HOCKEY FAILED":"Hockey ok");
    return bad?1:0;
}
