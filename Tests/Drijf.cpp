// The blow-up animals in his pool and on his ship: getting on, paddling, bumping, leaping, getting off, falling on them, and two at once.
#include "../Source/Eiland/IslandSim.h"
#include "../Source/Eiland/IslandInside.h"
#include "../Source/Eiland/IslandHouse.inl"
#include "../Source/Eiland/IslandShip.inl"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace island;
static int bad=0;
#define CHECK(x) do { if(!(x)) { ++bad; std::printf("  WRONG line %d: %s\n",__LINE__,#x); } } while(0)
static constexpr double Dt=1./60.;

static void Place(Game& g,double x,double y,double z,double yaw,double wait=.4) { Pose p{}; p.x=x; p.y=y; p.z=z; p.yaw=yaw; g.fleet[Foot]=p; g.airborne=true; g.swim=false; for(int i=0;i<int(wait/Dt);i++) g.Step({},Dt); }
static void Wait(Game& g,const Control& c,double time) { for(int i=0;i<int(time/Dt);i++) g.Step(c,Dt); }
static void Press(Game& g,bool use,bool jump=false) { Control c; c.use=use; c.jump=jump; g.Step(c,Dt); }
static bool InPool(const Game& g,const Drijf::Toy& t) { const Basin& b=g.basins[size_t(t.pool)]; const double r=Drijf::Radius(t.kind)-.02; return std::fabs(t.x-b.x)<=b.halfX-r && std::fabs(t.y-b.y)<=b.halfY-r; }

int main()
{
    for(int deck=0;deck<2;deck++) {
        Game g; g.Furnish(HouseInside); g.Furnish(ShipInside); g.SetActiveForTest(Foot); Drijf& d=g.drijf;
        Wait(g,{},.2); CHECK(d.ready);
        const int one=deck?6:0; const Drijf::Toy& t=d.toys[size_t(one)]; const Basin& b=g.basins[size_t(t.pool)];
        // ---- In the water beside it, E: he sits on it.
        Place(g,t.x+1.3,t.y,b.level-.6,3.1,1.2);
        CHECK(g.swim); CHECK(g.nook>=0 && !std::strcmp(g.spots[size_t(g.nook)].id,"zwemdier"));
        Press(g,true); Wait(g,{},.8);
        CHECK(d.mine==one); CHECK(!g.swim && !g.airborne); CHECK(std::hypot(g.fleet[Foot].x-t.x,g.fleet[Foot].y-t.y)<.01);
        // ---- Paddling all over the pool for a minute: it never leaves it, and it bumps the others.
        double fast=0.,high=0.; int out=0; const int bumps=d.bumps;
        for(int i=0;i<60*60;i++) {
            // Towards another animal, every five seconds the next: what a child does with bumpers.
            size_t aim=size_t(one); for(int k=0,left=1+i/300%3;left && k<int(d.toys.size());k++) if(k!=one && d.toys[size_t(k)].pool==t.pool) { aim=size_t(k); left--; }
            Control c; c.go=1.; c.viewYaw=std::atan2(d.toys[aim].y-t.y,d.toys[aim].x-t.x); g.Step(c,Dt);
            fast=std::fmax(fast,std::hypot(t.vx,t.vy)); high=std::fmax(high,t.up); for(const auto& o:d.toys) out+=!InPool(g,o);
            CHECK(d.mine==one);
        }
        std::printf("%s: fastest %.2f m/s, %d bumps in a minute, %d strokes, out of the pool %d\n",deck?"ship":"house",fast,d.bumps-bumps,d.strokes,out);
        CHECK(out==0); CHECK(fast>1.8 && fast<5.); CHECK(d.bumps-bumps>8);
        // ---- Three leaps in a row: each higher than the one before.
        Wait(g,{},3.); double tops[3]={};
        for(int k=0;k<3;k++) { Press(g,false,true); for(int i=0;i<60*4 && (i<6 || t.up>0. || t.vup>.4);i++) { g.Step({},Dt); tops[k]=std::fmax(tops[k],t.up); } }
        std::printf("   leaps %.2f %.2f %.2f m, %d splashes\n",tops[0],tops[1],tops[2],d.splashes); CHECK(tops[1]>tops[0]+.05 && tops[2]>tops[1]+.05 && tops[2]<2.);
        // ---- Off: into the water or onto the side, and he does not sit down again by himself.
        Wait(g,{},2.); Press(g,true); Wait(g,{},2.5); CHECK(d.mine<0); CHECK(!g.airborne);
        const Pose& me=g.fleet[Foot]; std::printf("   off: %.2f %.2f %.2f %s\n",me.x-b.x,me.y-b.y,me.z-b.level,g.swim?"in the water":"on the side");
        // ---- From the side of the pool he jumps on; from high up it throws him back.
        const Drijf::Toy& u=d.toys[size_t(one+1)];
        Place(g,u.x,u.y,b.level+1.6,0.,.9); CHECK(d.mine==one+1); Wait(g,{},.5); Press(g,true); Wait(g,{},2.); CHECK(d.mine<0);
        const int thrown=d.throws; double up=0.; Place(g,u.x,u.y,b.level+7.,0.,0.); bool down=false;
        for(int i=0;i<60*4;i++) { g.Step({},Dt); down=down || d.throws>thrown; if(down) up=std::fmax(up,g.fleet[Foot].z-b.level); }
        std::printf("   from 7 m: thrown back to %.2f m\n",up); CHECK(d.throws>thrown && up>1.5 && up<5.);
        // ---- He swims against one: it goes.
        Drijf::Toy& v=d.toys[size_t(one+2)]; if(d.mine>=0) Press(g,true); Wait(g,{},3.); v.x=b.x; v.y=b.y; v.vx=v.vy=0.; const double x0=v.x,y0=v.y;      // in the middle, where there is room to go
        Place(g,v.x-2.2 > b.x-b.halfX+.4?v.x-2.2:v.x+2.2,v.y,b.level-.8,0.,.8);
        Control c; c.go=1.; for(int i=0;i<60*3;i++) { const Pose& p=g.fleet[Foot]; c.viewYaw=std::atan2(v.y-p.y,v.x-p.x); g.Step(c,Dt); if(std::getenv("ZIE") && i%20==0) { std::printf("     him %.2f %.2f %.2f swim %d speed %.2f |",p.x-b.x,p.y-b.y,p.z-b.level,int(g.swim),p.speed); for(const auto& o:d.toys) if(std::hypot(o.x-b.x,o.y-b.y)<20.) std::printf(" %d(%.2f %.2f)",o.kind,o.x-b.x,o.y-b.y); std::printf("\n"); } }
        std::printf("   shoved %.2f m\n",std::hypot(v.x-x0,v.y-y0)); CHECK(std::hypot(v.x-x0,v.y-y0)>.5);
    }
    {   // ---- Two at once, eight messages a second: both see the same, and one bumps the other.
        Game a,b; for(Game* g:{&a,&b}) { g->Furnish(HouseInside); g->Furnish(ShipInside); g->SetActiveForTest(Foot); Wait(*g,{},.2); }
        Game* two[2]={&a,&b}; const int seat[2]={0,1};
        for(int k=0;k<2;k++) { const auto& t=two[k]->drijf.toys[size_t(seat[k])]; Place(*two[k],t.x+1.2,t.y,HomeZ-.7,3.1,1.); Press(*two[k],true); Wait(*two[k],{},.8); CHECK(two[k]->drijf.mine==seat[k]); }
        double worst=0.,sum=0.; int n=0; const int wasA=a.drijf.bumps,wasB=b.drijf.bumps;
        for(int i=0;i<60*60;i++) {
            for(int k=0;k<2;k++) {
                const auto &me=two[k]->drijf.toys[size_t(seat[k])],&him=two[k]->drijf.toys[size_t(seat[1-k])];
                Control c; c.go=1.; c.viewYaw=std::atan2(him.y-me.y,him.x-me.x)+((i/240)%2?3.1:0.);
                if(i%200==60*k) c.jump=true; 
                two[k]->Step(c,Dt);
            }
            if(i%8==0) for(int k=0;k<2;k++) for(int t=0;t<Drijf::AtHome;t++) { const auto& o=two[k]->drijf.toys[size_t(t)]; const bool rides=two[k]->drijf.mine==t; if(rides || (o.pushed>0. && o.who<0)) two[1-k]->drijf.Heard(*two[1-k],t,7+k,rides,o.x,o.y,o.yaw,o.vx,o.vy,o.w,o.hops,rides?two[k]->drijf.at:0.); }
            for(int t=0;t<Drijf::AtHome;t++) { const auto &p=a.drijf.toys[size_t(t)],&q=b.drijf.toys[size_t(t)]; const double off=std::hypot(p.x-q.x,p.y-q.y); worst=std::fmax(worst,off); sum+=off; n++; }
        }
        std::printf("two together: %.2f m apart on average, %.2f at worst, %d and %d bumps, both still on: %d %d\n",sum/n,worst,a.drijf.bumps-wasA,b.drijf.bumps-wasB,a.drijf.mine,b.drijf.mine);
        CHECK(sum/n<.35); CHECK(a.drijf.mine==0 && b.drijf.mine==1); CHECK(a.drijf.bumps-wasA>5 && b.drijf.bumps-wasB>5);
        // Both on one animal: the one who sat there first stays.
        Press(a,true); Wait(a,{},2.5); a.drijf.toys[1].who=-1; Place(a,a.drijf.toys[1].x,a.drijf.toys[1].y,HomeZ+1.5,0.,.9); CHECK(a.drijf.mine==1);
        a.drijf.Heard(a,1,8,true,b.drijf.toys[1].x,b.drijf.toys[1].y,b.drijf.toys[1].yaw,0.,0.,0.,b.drijf.toys[1].hops,b.drijf.at); Wait(a,{},.3);
        CHECK(a.drijf.mine<0); CHECK(a.drijf.toys[1].who==8);
    }
    std::printf(bad?"Drijf: %d WRONG\n":"Drijf ok\n",bad); return bad!=0;
}
