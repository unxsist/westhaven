// He walks up to everything that is parked, pushes against it, round it and away again. How often does it disappear from the
// picture because the lens would be in it, and how often does it hide him? The rule itself is in IslandView.h (sight::Hiding).
//   (nothing)      every ride once, judged, for Tests/run.sh
//   BESIDE_OLD=1   the rule as it was until 22 December 2026: his child saw every car he walked up to disappear
//   BESIDE_EACH=1  a line for every ride
#undef NDEBUG
#include "IslandView.h"
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <thread>
#include <vector>

using namespace island;
using sight::Point;

namespace
{
constexpr double Pi=3.14159265358979,Wide=3440./1440.;
struct Dice
{
    uint64_t s;
    explicit Dice(uint64_t seed):s(seed*0x9E3779B97F4A7C15ull+0x1234567ull) { for(int i=0;i<4;i++) Next(); }
    uint64_t Next() { s^=s<<13; s^=s>>7; s^=s<<17; return s*0x2545F4914F6CDD1Dull; }
    double R() { return double(Next()>>11)/9007199254740992.; }
    double R(double a,double b) { return a+(b-a)*R(); }
};
// How high the imported rides really are, in metres (Art/Mods/index.json).
const struct { const char* id; double high; } Highs[]={{"AmarokPolitie",2.15},{"Aventador",1.15},{"Bell407",3.47},{"Borismaster",4.25},{"Canadair",9.27},{"Cirrus",3.14},{"Crossmotor",1.33},{"DaytonaSP3",1.09},{"Hornet",4.65},{"HotRod",1.37},{"Jesko",1.19},{"LadderTruck",2.90},{"LionsCity",3.32},{"Luchtballon",24.67},{"Niniette",2.97},{"SeaRay510",6.28},{"Sprinter",2.61},{"SprinterBrand",2.86},{"Stinger",1.40},{"Wrangler",1.84},{"YellowCab",1.52}};
double HighOf(const Model& m,double otherwise)
{
    for(const auto& h:Highs) if(!std::strcmp(h.id,m.body?m.body:m.id)) return h.high;
    return otherwise;
}
struct Count { double seconds=0.,gone=0.,cut=0.,lost=0.,longest=0.; int times=0; };

bool Way(const Point& o,const Point& d,const Point& half,double from,double to) { return sight::Crosses(o,d,half,from,to); }

// As it was: whatever crosses one of three lines to him, or comes within a good three quarters of a metre of the lens.
struct Before
{
    double wait=0.;
    bool Step(const sight::Pane& s,const Point& him,const sight::Crate& c,const Point& half,double dt)
    {
        const double fat=wait>0.?.3:0.,deep=std::max(.75,s.clip+.05)+fat;
        const Point h{half.x+.06+fat,half.y+.06+fat,half.z+.06+fat},o=sight::Within(c,s.eye,true);
        bool hit=false;
        for(int i=0;i<=8 && !hit;i++) for(int j=0;j<=4 && !hit;j++) hit=Way(o,sight::Within(c,s.way+s.right*((2.*i/8-1.)*s.wide*1.02)+s.up*((2.*j/4-1.)*s.high*1.02),false),h,0.,deep);
        const Point n=half*(fat>0.?1.04:.94);
        for(int k=-1;k<=1 && !hit;k++) hit=Way(o,sight::Within(c,him+Point{0.,0.,1.1}+s.right*(.25*k)-s.eye,false),n,0.,.97);
        wait=hit?.25:wait-dt;
        return wait>0.;
    }
};

Count Play(const Game& world,int model,uint64_t seed,bool old)
{
    Game g(world);
    Dice dice(seed*977+uint64_t(model));
    const double dt=1./60.;
    const Model& type=ModelAt(model);
    const bool boat=type.kind==Kind::Boat;
    // On the runway, where nothing else stands. Round a boat he swims, off the pier.
    g.model[Garage]=model; g.present[Garage]=true;
    Pose& r=g.fleet[Garage]; r={}; r.x=boat?PierX-120.:-330.; r.y=boat?520.:0.; r.yaw=dice.R(-Pi,Pi); r.z=boat?Afloat:g.Floor(r.x,r.y,2.);
    const double reach=.5*type.length+6.,a0=dice.R(-Pi,Pi);
    Pose& p=g.fleet[Foot]; p={}; p.x=r.x+reach*std::cos(a0); p.y=r.y+reach*std::sin(a0); p.z=boat?-1.:g.Floor(p.x,p.y,2.); p.yaw=a0+Pi;
    g.SetActiveForTest(Foot); g.swim=boat;
    sight::Chase view; view.yaw=p.yaw;
    g.Step({},dt); view.Follow(g,{},0.);
    Count out; Before was; sight::Hiding now;
    Control c; double until=0.,goalUntil=0.,run=0.; Point goal{r.x,r.y,0.}; bool hidden=false; int leg=0;
    for(double t=0.;t<60.;t+=dt) {
        const Pose& q=g.Player();
        if(t>goalUntil || std::hypot(goal.x-q.x,goal.y-q.y)<.8) {
            // To it, along it, away from it, and to it again.
            goalUntil=t+dice.R(2.5,6.);
            const double a=dice.R(-Pi,Pi),far=leg%3==0?0.:leg%3==1?.5*type.length+1.2:reach+2.; ++leg;
            goal={r.x+far*std::cos(a),r.y+far*std::sin(a),0.};
        }
        if(t>until) {
            until=t+dice.R(.25,.8);
            const double to=std::atan2(goal.y-q.y,goal.x-q.x),turn=std::round(Wrap(to-view.yaw)/(Pi*.25))*Pi*.25;
            c.go=std::cos(turn)>.3?1.:0.; c.brake=std::cos(turn)<-.3?1.:0.; c.steer=std::sin(turn)>.3?1.:std::sin(turn)<-.3?-1.:0.;
            if(dice.R()<.12) c=Control{};
        }
        Control given=c;
        view.Look(g,given,{},dt);
        g.Step(given,dt);
        view.given=given;
        sight::Scene scene; scene.aspect=Wide;
        const sight::Lens lens=view.Follow(g,scene,dt);
        const sight::Pane s=sight::Picture(lens,Wide);
        const Pose& at=g.Player();
        sight::Crate body; bool there=false;
        sight::Crates(g,r.x,r.y,1.,[&](const sight::Crate& b) { if(std::abs(b.x-r.x)+std::abs(b.y-r.y)<.01) { body=b; there=true; } });
        assert(there);
        // His real height; of what flies only the body counts, not its tail and rotor.
        const double high=HighOf(type,body.high); body.high=type.kind==Kind::Car?high:std::min(high,body.high);
        const Point him{at.x,at.y,at.z},whole{type.length*.485,type.width*.485,body.high*.45},tight{body.halfL,body.halfW,body.high*.5};
        Point spots[sight::Spots]; sight::Whole(him,s.right,spots);
        for(Point& spot:spots) spot=sight::Within(body,spot,true);
        const sight::Pane near=sight::Within(body,s);
        const bool cut=sight::Cuts(near,tight,now.wait>0.?.2:0.),behind=sight::Behind(near.eye,spots,sight::Spots,tight);
        const bool gone=old?was.Step(s,him,body,whole,dt):now.Step(cut,behind,true,dt);
        out.seconds+=dt; out.gone+=gone?dt:0.; out.times+=gone && !hidden; hidden=gone;
        const bool lost=!gone && behind; out.cut+=cut?dt:0.;
        out.lost+=lost?dt:0.; run=lost?run+dt:0.; out.longest=std::max(out.longest,run);
    }
    return out;
}
}

int main()
{
    const bool old=std::getenv("BESIDE_OLD"),each=std::getenv("BESIDE_EACH");
    auto world=std::make_unique<Game>(); world->Settle();
    struct Job { int model; uint64_t seed; Count out; };
    std::vector<Job> jobs;
    const int seeds=std::getenv("BESIDE_SEEDS")?std::atoi(std::getenv("BESIDE_SEEDS")):2;
    for(int m=1;m<ModelCount();m++) for(int s=0;s<seeds;s++) jobs.push_back({m,uint64_t(s),{}});
    std::atomic<size_t> next{0}; std::vector<std::thread> crew;
    for(int j=0;j<4;j++) crew.emplace_back([&] { for(size_t k=next++;k<jobs.size();k=next++) jobs[k].out=Play(*world,jobs[k].model,jobs[k].seed,old); });
    for(auto& w:crew) w.join();
    const auto add=[](Count& a,const Count& b) { a.seconds+=b.seconds; a.gone+=b.gone; a.cut+=b.cut; a.lost+=b.lost; a.times+=b.times; a.longest=std::max(a.longest,b.longest); };
    Count low,tall,air,boats,all;
    for(int m=1;m<ModelCount();m++) {
        Count one; for(const Job& j:jobs) if(j.model==m) add(one,j.out);
        const Model& type=ModelAt(m);
        const bool flat=type.kind==Kind::Car && type.length<5.4 && type.wheel<.45;
        add(flat?low:type.kind==Kind::Car?tall:type.kind==Kind::Boat?boats:air,one); add(all,one);
        if(each) std::printf("%-14s %4.1f x %4.1f  gone %5.1f %%  %4.1f times a minute, he is behind it %4.1f %%, at most %.1f s\n",type.id,type.length,type.width,100.*one.gone/one.seconds,60.*one.times/one.seconds,100.*one.lost/one.seconds,one.longest);
    }
    const auto say=[](const char* name,const Count& c) { std::printf("%-22s not drawn or glass %5.1f %% of the time (the lens in it %4.1f %%), %4.1f times a minute; he is behind it %4.1f %%, at most %.1f s\n",name,100.*c.gone/c.seconds,100.*c.cut/c.seconds,60.*c.times/c.seconds,100.*c.lost/c.seconds,c.longest); };
    say("cars",low); say("vans and trucks",tall); say("planes, helicopters",air); say("boats",boats); say("all",all);
    std::fflush(stdout);
    if(old) return 0;
    assert(low.gone<.12*low.seconds && all.gone<.27*all.seconds);     // it was 26 and 36 % when his child saw them disappear, and then really gone
    assert(all.longest<.5);                                            // and he himself is never lost behind one
    std::printf("ok beside\n");
}
