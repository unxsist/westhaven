// Pancakes: the pan from the hob, throwing and catching, the ceiling, the stack, what falls and the dog, and throwing to a friend.
#include "../Source/Eiland/IslandSim.h"
#include "../Source/Eiland/IslandInside.h"
#include "../Source/Eiland/IslandHouse.inl"
#include <cmath>
#include <cstdio>
#include <cstring>

using namespace island;
static int bad=0;
#define CHECK(x) do { if(!(x)) { ++bad; std::printf("  WRONG line %d: %s\n",__LINE__,#x); } } while(0)
static constexpr double Dt=1./60.;
static void Wait(Game& g,const Control& c,double time) { for(int i=0;i<int(time/Dt);i++) g.Step(c,Dt); }
static void Place(Game& g,double x,double y,double z,double yaw,double wait=.4) { Pose p{}; p.x=x; p.y=y; p.z=z; p.yaw=yaw; g.fleet[Foot]=p; g.airborne=true; g.swim=false; Wait(g,{},wait); }
static void Press(Game& g,bool use,bool jump=false) { Control c; c.use=use; c.jump=jump; g.Step(c,Dt); }
static bool Here(const Game& g,const char* id) { return g.nook>=0 && !std::strcmp(g.spots[size_t(g.nook)].id,id); }

int main()
{
    Game g; g.Furnish(HouseInside); g.SetActiveForTest(Foot); Pan& k=g.pan;
    // ---- The hob is a place of its own beside the oven.
    Place(g,HomeX+3.45,HomeY-16.62,HomeZ+.05,1.571); CHECK(Here(g,"bakken"));
    Place(g,HomeX+Pan::HobX,HomeY-16.62,HomeZ+.05,1.571); CHECK(Here(g,"pannenkoek"));
    Press(g,true); CHECK(k.holds); CHECK(k.load==0); Wait(g,{},.8); CHECK(k.load==1);
    // ---- Standing still, a press whenever there is something in the pan: how a child does it. Nearly always caught; the ceiling; the stack grows.
    const double room=g.Roof(HomeX+1.8,HomeY-17.5,HomeZ+.1)-HomeZ; std::printf("ceiling at %.2f m\n",room); CHECK(room>3.5 && room<5.);
    Place(g,HomeX+3.6,HomeY-18.2,HomeZ+.05,-1.571);
    double high=0.,longest=0.,since=0.; int t0=k.tosses,fallen=k.splats; const double hisX=g.fleet[Foot].x;
    for(int n=0;n<60*150;n++) {
        const int was=k.catches+k.plates+k.splats; Control c; c.jump=k.load>0 && n%7==0; g.Step(c,Dt); CHECK(!g.airborne);
        for(const auto& q:k.cakes) if(q.is==Pan::Is::Air || q.is==Pan::Is::Ceiling) high=std::fmax(high,q.z-HomeZ);
        if(k.splats!=fallen) { fallen=k.splats; if(fallen<5) std::printf("   fell at %.2f %.2f from him, row %d, height %.2f\n",k.atX-g.fleet[Foot].x,k.atY-g.fleet[Foot].y,k.best,k.atZ-HomeZ); }
        since=k.catches+k.plates+k.splats!=was?0.:since+Dt; longest=std::fmax(longest,since);
    }
    std::printf("150 s on one place: %d thrown, %d caught, best row %d, %d on the ceiling, %d on the floor, %d on the stack, %d feasts; highest %.2f m, never longer than %.1f s without something\n",k.tosses-t0,k.catches,k.best,k.stuck,k.splats,k.plates,k.feasts,high,longest);
    CHECK(k.catches>.80*(k.tosses-t0)); CHECK(k.best>=8); CHECK(k.stuck>=3); CHECK(k.stuck<k.catches*.6); CHECK(k.stuck-k.peels<=1); CHECK(k.plates>=8); CHECK(high<room+.01); CHECK(longest<5.); CHECK(std::fabs(g.fleet[Foot].x-hisX)<.05);
    // ---- He walks about with it, in all directions: some fall, nothing sticks in a wall, it goes on.
    int thrown=k.tosses,caught=k.catches,fell=k.splats; double worst=0.,turn=0.,fast=0.;
    for(int n=0;n<60*90;n++) {
        Control c; c.viewYaw=turn; c.go=n%140<100?1.:0.; c.jump=k.load>0 && n%40==0; const Pose& p=g.fleet[Foot];
        if(p.x>HomeX+8.6) turn=3.14159; else if(p.x<HomeX-.4) turn=0.; else if(p.y>HomeY-17.) turn=-.6; else if(p.y<HomeY-19.3) turn=.6;
        g.Step(c,Dt); fast=std::fmax(fast,g.fleet[Foot].speed); for(const auto& q:k.cakes) if(q.is==Pan::Is::Floor) worst=std::fmax(worst,std::fabs(q.z-g.Floor(q.x,q.y,q.z+.3)));
    }
    std::printf("90 s walking about, up to %.1f m/s: %d thrown, %d caught, %d on the floor\n",fast,k.tosses-thrown,k.catches-caught,k.splats-fell); CHECK(k.tosses-thrown>=20); CHECK(k.catches-caught>.5*(k.tosses-thrown)); CHECK(k.splats>fell); CHECK(worst<.05);
    // ---- One he throws up and walks away from: on the floor, new batter in the pan at once; his dog comes and eats it.
    Place(g,HomeX+3.6,HomeY-18.2,HomeZ+.05,0.); Wait(g,{},4.); g.pet.on=true; g.pet.met=true; g.pet.Place(g,HomeX+8.,HomeY-18.4,HomeZ,3.14); Wait(g,{},1.);
    const int on=k.splats,ate=k.eaten; k.row=0; k.sides=0; Press(g,false,true); Place(g,HomeX-.2,HomeY-18.2,HomeZ+.05,3.14,2.5);
    double took=0.; while(k.eaten==ate && took<15.) { g.Step({},Dt); took+=Dt; }
    std::printf("dropped: %d on the floor, eaten by the dog after %.1f s\n",k.splats-on,took); CHECK(k.splats>on); CHECK(k.eaten>ate); CHECK(k.load==1);
    g.pet.on=false;
    // ---- To a friend, in front of him; never to one behind him or on another floor.
    Place(g,HomeX+2.,HomeY-18.2,HomeZ+.05,0.); Wait(g,{},4.);
    for(double far:{1.6,3.,5.,8.}) {
        k.mate={true,g.fleet[Foot].x+far,g.fleet[Foot].y+.3,g.fleet[Foot].z}; CHECK(k.Aimed(g)); for(int n=0;n<300 && k.load==0;n++) g.Step({},Dt);
        const int gave=k.gifts; Press(g,false,true); CHECK(k.gifts==gave+1);
        // The same cake in the game of the friend: with a pan, without one.
        for(int pan=0;pan<2;pan++) {
            Game f; f.Furnish(HouseInside); f.SetActiveForTest(Foot); Place(f,k.mate.x,k.mate.y,HomeZ+.05,3.14); if(pan) f.pan.Begin(f,"pannenkoek"); Wait(f,{},1.);
            f.pan.Gift(k.sent); double t=0.; const int had=f.pan.catches; while(t<6. && f.pan.catches==had && f.pan.heads==0 && f.pan.splats==0) { f.Step({},Dt); t+=Dt; }
            std::printf("to a friend %.1f m away, %s: after %.2f s %s\n",far,pan?"with a pan":"without",t,f.pan.catches>had?"in the pan":f.pan.heads?"on the head":"on the floor");
            if(pan) { CHECK(f.pan.catches==had+1); CHECK(f.pan.load==2); CHECK(f.pan.thanks==1); } else CHECK(f.pan.heads==1);
            Wait(f,{},6.); CHECK(!f.airborne); if(!pan) CHECK(f.pan.splats==1);
        }
        Wait(g,{},3.); CHECK(k.load==1);
    }
    k.mate={true,g.fleet[Foot].x-3.,g.fleet[Foot].y,g.fleet[Foot].z}; CHECK(!k.Aimed(g)); k.mate={true,g.fleet[Foot].x+3.,g.fleet[Foot].y,g.fleet[Foot].z+5.}; CHECK(!k.Aimed(g)); k.mate={};
    Pan::Cake odd; odd.x=NAN; k.Gift(odd); odd.x=0.; odd.vz=1.e9; k.Gift(odd); for(const auto& q:k.cakes) CHECK(q.is!=Pan::Is::Air);
    // ---- Back on the hob; and by itself when he goes away, takes a pillow or jumps in the pool.
    Place(g,HomeX+Pan::HobX,HomeY-16.62,HomeZ+.05,1.571); CHECK(Here(g,"pannenkoek")); Press(g,true); CHECK(!k.holds); Press(g,true); CHECK(k.holds);
    g.kussen.Begin(g,"kussens"); Wait(g,{},.1); CHECK(!k.holds); CHECK(g.kussen.holds); k.Begin(g,"pannenkoek"); CHECK(!g.kussen.holds); Place(g,HomeX-120.,HomeY,HomeZ+.5,0.); CHECK(!k.holds);
    const bool was=g.airborne; Press(g,false,true); CHECK(was || g.airborne);       // Space is a jump again
    std::printf(bad?"Pan: %d WRONG\n":"Pan ok\n",bad); return bad!=0;
}
