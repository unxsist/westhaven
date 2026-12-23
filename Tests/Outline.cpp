// The whole ride is solid (IslandOutline.cpp): every ride with wheels, wings or a hull against walls, corners, posts and alleys, from
// any angle and at any speed, straight and turned. How deep its own outline gets into anything, and whether he still gets on.
//   OUTLINE_ALL=1   all of them; otherwise one in seven, another seventh for every ride
//   OUTLINE_SAY=1   every kind of run by itself     OUTLINE_PART=k/n   that share of the rides
//   OUTLINE_ONE="ride kind angle speed steer turn"  one run, step by step
#include "IslandOutline.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <set>
#include <string>
#include <vector>
using namespace island;
static constexpr double Tau0=6.283185307179586;
static double Turned(double a) { return std::remainder(a,Tau0); }
static int bad=0;
static void need(bool ok,const char* what,double a=0.,double b=0.,double c=0.) { if(!ok && ++bad<=40) std::printf("FAIL  %s (%.3f %.3f %.3f)\n",what,a,b,c); }

// Open, level ground without anything on it.
static constexpr double X0=-1800.,Y0=60.;
struct Kind2 { const char* name; int rows; };
enum Sort { Along, Corner, Post, Alley, Gate, Pocket, Row, Sorts };
static const char* const Names[Sorts]={"along a wall","past a corner","past a post","in an alley","through a gate","out of a pocket","along a row of pieces"};
static void lay(std::vector<Block>& walls,Sort sort,double turn,double wide,double tall)
{
    const auto put=[&](double u,double v,double hu,double hv) {
        Block b{X0+u*std::cos(turn)-v*std::sin(turn),Y0+u*std::sin(turn)+v*std::cos(turn),hu,hv,tall};
        if(turn!=0.) b.turn=turn;
        walls.push_back(b);
    };
    switch(sort) {
    case Along: put(0.,0.,400.,.15); break;
    case Corner: put(30.,8.,30.,8.); break;
    case Post: for(int i=-6;i<=6;i++) for(int k=0;k<(wide>5.?1:3);k++) put(i*(9.+wide)+k*3.,k*(7.+wide),.12,.12); break;
    case Alley: put(0.,wide*.5+1.2+.5,60.,.5); put(0.,-(wide*.5+1.2+.5),60.,.5); break;
    case Gate: put(0.,wide*.5+.35+3.,.3,3.); put(0.,-(wide*.5+.35+3.),.3,3.); break;
    case Pocket: put(0.,8.,14.,.3); put(0.,-8.,14.,.3); put(14.,0.,.3,8.3); break;
    case Row: for(int i=-100;i<100;i++) put(i*3.+1.5,(i&1)*.004,1.5,.15); break;
    default: break;
    }
}
struct Ridden { double gave=0.,deep=0.,still=0.,far=0.,twitch=0.,wall=0.,gaveFor=0.; int at=0; };
static Ridden play(Game& g,Vehicle v,Pose p,const Control& c,double seconds,double begun,bool say=false)
{
    Ridden r;
    g.active=v; g.fleet[size_t(v)]=p; g.airborne=g.Hovering();
    g.motion=Motion{};
    g.present[size_t(v)]=true;
    g.hold=p.z;
    double quiet=0.,rate=0.; bool loose=false;
    for(int i=0;i<int(seconds*60.);i++) {
        const Pose was=g.Player();
        g.Step(c,1./60.);
        if(g.active!=v || g.hoist>0.) break;
        const Pose& q=g.Player();
        int wall=-2;
        const double deep=Buried(g,v,q,&wall);
        // Really wedged and trying to get out: then the sides give for a moment (Crash::Contour). Counted by itself, until he is out of it.
        if(g.crash.Given()>0.) loose=true; else if(deep<.03) loose=false;
        if(loose) { r.gave=std::max(r.gave,deep); r.gaveFor+=1./60.; }
        else if(i>int(begun*60.) && deep>r.deep) { r.deep=deep; r.at=i; r.wall=wall; }
        const double went=std::hypot(q.x-was.x,q.y-was.y)*60.,turn=Turned(q.yaw-was.yaw)*60.;
        quiet=went<.4?quiet+1./60.:0.;
        r.still=std::max(r.still,quiet);
        r.twitch+=std::abs(turn-rate)>1.6;
        rate=turn;
        if(say) std::printf("%4d  %8.2f %8.2f  yaw %6.1f  speed %6.2f  slip %5.2f  yawrate %5.2f  deep %.3f (%d)\n",i,q.x-X0,q.y-Y0,q.yaw*57.2958,q.speed,g.motion.slip,g.motion.yawRate,deep,wall);
    }
    r.far=std::hypot(g.Player().x-p.x,g.Player().y-p.y);
    return r;
}

int main()
{
    auto fresh=std::make_unique<Game>();
    fresh->walls.clear(); fresh->props.clear(); fresh->stairs.clear();
    for(int v=1;v<VehicleCount;v++) fresh->present[size_t(v)]=false;
    int part=0,parts=1; if(const char* p=std::getenv("OUTLINE_PART")) std::sscanf(p,"%d/%d",&part,&parts);
    const bool say=std::getenv("OUTLINE_SAY")!=nullptr;
    int oneRide=-1,oneSort=0; double oneAngle=0.,oneSpeed=0.,oneSteer=0.,oneTurn=0.;
    if(const char* p=std::getenv("OUTLINE_ONE")) std::sscanf(p,"%d %d %lf %lf %lf %lf",&oneRide,&oneSort,&oneAngle,&oneSpeed,&oneSteer,&oneTurn);
    // One of every sort of ride.
    std::vector<int> rides;
    std::set<int> known;
    for(int v=Rally;v<VehicleCount;v++) {
        const Model& m=fresh->Ride(Vehicle(v));
        if(m.kind==Kind::Boat || m.kind==Kind::Heli || !known.insert(fresh->model[size_t(v)]).second) continue;
        rides.push_back(v);
    }
    struct Sum { int runs=0,held=0; double deep=0.,far=0.,twitch=0.; int ride=-1; double angle=0.,speed=0.,steer=0.,turn=0.; } sums[Sorts],all;
    std::vector<double> depth;
    int gave=0; double gaveDeep=0.,gaveFor=0.;
    int index=0,turnOf=0; const bool every=std::getenv("OUTLINE_ALL")!=nullptr || oneRide>=0;
    for(int v:rides) {
        if(oneRide>=0?v!=oneRide:index++%parts!=part) continue;
        const Model& m=fresh->Ride(Vehicle(v));
        double ride=0.; int rideRun=0; std::string where;
        const Outline& o=OutlineOf(m);
        double wide=0.; for(int r=0;r<o.count;r++) for(int i=0;i<o.rims[r].count;i++) wide=std::max(wide,2.*std::abs(o.rims[r].y[i]));
        for(int sort=0;sort<Sorts;sort++) for(double turn:{0.,.37}) for(double angle:{.0,.12,.5,1.1,1.5}) for(double speed:{0.,4.,14.,30.}) for(double steer:{0.,.7,-.7}) {
            if(oneRide>=0 && (sort!=oneSort || std::abs(angle-oneAngle)>.01 || std::abs(speed-oneSpeed)>.01 || std::abs(steer-oneSteer)>.01 || std::abs(turn-oneTurn)>.01)) continue;
            if(sort==Gate && (angle>.2 || speed>20.)) continue;
            if(m.kind==Kind::Plane && speed>5.) continue;
            if(++turnOf%7!=v%7 && !every) continue;
            auto g=std::make_unique<Game>(*fresh);
            lay(g->walls,Sort(sort),turn,wide,m.kind==Kind::Plane?80.:12.);      // an aeroplane may leave the ground: not over the wall
            // Where he starts, seen from the middle of it all: clear of everything.
            double u=0.,w=0.;
            const double back=m.length*.5+1.+speed*.35;
            if(sort==Along || sort==Row) { u=-60.; w=-(wide*.5+m.length*.5*std::sin(angle)+.6+speed*.35*std::sin(angle)); }
            else if(sort==Corner) { u=-back*std::cos(angle); w=-back*std::sin(angle)-.6; }
            else if(sort==Post) { u=-20.; w=-back*std::sin(angle)-wide; }
            else if(sort==Alley) { u=-40.; w=0.; if(angle>.2) continue; }
            else if(sort==Gate) { u=-back-3.; w=-(back+3.)*std::tan(angle); }
            else { u=4.-m.length*.5; w=angle>.4?-1.:1.; if(m.length>13. || wide>9.) continue; }
            Pose p; p.x=X0+u*std::cos(turn)-w*std::sin(turn); p.y=Y0+u*std::sin(turn)+w*std::cos(turn); p.yaw=Turned(angle+turn); p.speed=speed; p.z=g->Floor(p.x,p.y,40.);
            if(Buried(*g,Vehicle(v),p)>0.) { if(oneRide>=0) std::puts("starts inside"); continue; }
            Control c; c.go=1.; c.steer=steer;
            const Ridden r=play(*g,Vehicle(v),p,c,6.,0.,oneRide>=0);
            depth.push_back(r.deep); gave+=r.gave>.05; gaveDeep=std::max(gaveDeep,r.gave); gaveFor+=r.gaveFor;
            for(Sum* s:{&sums[sort],&all}) {
                s->runs++; s->held+=r.still>1.5; s->far+=r.far; s->twitch+=r.twitch;
                if(r.deep>s->deep) { s->deep=r.deep; s->ride=v; s->angle=angle; s->speed=speed; s->steer=steer; s->turn=turn; }
            }
            if(r.deep>ride) { ride=r.deep; char t[120]; std::snprintf(t,sizeof t,"\"%d %d %.2f %.0f %.1f %.2f\"",v,sort,angle,speed,steer,turn); where=t; }
            if(say && r.still>1.5) std::printf("  held up %.1f s: \"%d %d %.2f %.0f %.1f %.2f\"  %s\n",r.still,v,sort,angle,speed,steer,turn,m.id);
            rideRun++;
        }
        if(say) std::printf("  %-14s %4d runs, deepest %.3f m  %s\n",m.id,rideRun,ride,where.c_str());
    }
    std::sort(depth.begin(),depth.end());
    if(depth.empty()) return 0;
    const auto at=[&](double part_) { return depth[std::min(depth.size()-1,size_t(part_*double(depth.size())))]; };
    for(int s=0;s<Sorts;s++) if(sums[s].runs) std::printf("%-22s %5d runs: deepest %.3f m (\"%d %d %.2f %.0f %.1f %.2f\"), %d held up, %.1f m on average, %.2f jerks a run\n",Names[s],sums[s].runs,sums[s].deep,sums[s].ride,s,sums[s].angle,sums[s].speed,sums[s].steer,sums[s].turn,
        sums[s].held,sums[s].far/sums[s].runs,sums[s].twitch/sums[s].runs);
    std::printf("%d of %zu runs he sat wedged and it gave way: %.2f m at most, %.1f s in all\n",gave,depth.size(),gaveDeep,gaveFor);
    std::printf("%d runs: half of them no deeper than %.3f m, 19 in 20 %.3f, 99 in 100 %.3f, the worst %.3f; %d held up\n",all.runs,at(.5),at(.95),at(.99),all.deep,all.held);
    need(all.deep<=.05,"no part of a ride goes into anything solid",all.deep,all.ride);
    if(bad) { std::printf("%d failures\n",bad); return 1; }
    std::puts("PASS  outline: the whole ride is solid");
}
