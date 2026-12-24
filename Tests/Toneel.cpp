// He on stage in the theatre of his ship: every key answers, nothing gets lost, the hall gets warm, the finale comes, and he steps down again.
#include "../Source/Eiland/IslandSim.h"
#include "../Source/Eiland/IslandInside.h"
#include "../Source/Eiland/IslandShip.inl"
#include "../Source/Eiland/IslandHouse.inl"
#include <cmath>
#include <cstdio>
#include <cstring>

using namespace island;
static int bad=0;
#define CHECK(x) do { if(!(x)) { ++bad; std::printf("  WRONG line %d: %s\n",__LINE__,#x); } } while(0)
static constexpr double Dt=1./60.;

int main()
{
    int number=0;
    for(const char* nook:{"theater","podium"}) {
        const Toneel::Stage& s=Toneel::Places[number++];
        std::printf("-- %s\n",nook);
        for(int kind=0;kind<3;kind++) {
            Game g; g.Furnish(ShipInside); g.SetActiveForTest(Foot); Pose& me=g.fleet[Foot];
            bool found=false;
            for(const Spot3& n:g.spots) if(!std::strcmp(n.id,nook)) { Pose p{}; p.x=n.x; p.y=n.y; p.z=n.z; p.yaw=n.yaw; me=p; g.airborne=g.swim=false; for(int i=0;i<20;i++) g.Step({},Dt); found=g.nook>=0; }
            CHECK(found);
            { Control c; c.use=true; g.Step(c,Dt); } CHECK(g.toneel.On());
            for(int i=0;i<80;i++) g.Step({},Dt);
            CHECK(std::fabs(me.z-s.z)<.02 && std::fabs(me.y-LinerY-s.y)<.05);
            unsigned seed=11+unsigned(kind)*7; const auto Dice=[&] { seed=seed*1103515245u+12345u; return ((seed>>16)&32767)/32767.; };
            double first=-1.,most=0.,wide=0.,high=0.; Pose was=me; int asked=0,done=0; double slow=0.;
            Control held; int left=0;
            for(int i=0;i<60*60;i++) {
                Control c;
                if(kind==0) {                                   // holds one key down for a while, then another
                    if(left--<=0) { held=Control{}; const double d=Dice(); if(d<.3) held.steer=1.; else if(d<.6) held.steer=-1.; else if(d<.75) held.go=1.; else if(d<.85) held.brake=1.; left=20+int(Dice()*70.); }
                    c=held; c.jump=i%150==0;
                } else if(kind==1) {                            // one key every second and a half: each must be answered, and at once
                    if(i%90==0) { ++asked; const int before=g.toneel.leaps+g.toneel.bows+g.toneel.tricks; const int d=int(Dice()*3.); Control k; if(d==0) k.go=1.; else if(d==1) k.brake=1.; else k.jump=true; g.Step(k,Dt); int wait=1; while(g.toneel.leaps+g.toneel.bows+g.toneel.tricks==before && wait<60) { g.Step({},Dt); ++wait; } done+=wait<60; slow=std::fmax(slow,wait*Dt); }
                } else c.jump=i%40==0;                          // hammers on one key only
                g.Step(c,Dt);
                CHECK(std::isfinite(me.x+me.y+me.z+me.yaw));
                { const double v=std::hypot(std::hypot(me.x-was.x,me.y-was.y),me.z-was.z)/Dt; if(v>12.) std::printf("   leap in the picture: %.2f %.2f %.2f to %.2f %.2f %.2f, act %d at %.2f of %.2f, spot %d\n",was.x-LinerX,was.y-LinerY,was.z,me.x-LinerX,me.y-LinerY,me.z,int(g.toneel.act),g.toneel.t,g.toneel.time,g.nook); most=std::fmax(most,v); } was=me;
                wide=std::fmax(wide,std::fabs(me.x-LinerX)); high=std::fmax(high,me.z-s.z);
                if(first<0. && g.toneel.finales) first=i*Dt;
            }
            std::printf("child %d: %d steps, %d leaps, %d bows, %d tricks; first finale after %.0f s, %d in a minute; %.2f m aside, %.2f m high, %.1f m/s\n",kind,g.toneel.steps,g.toneel.leaps,g.toneel.bows,g.toneel.tricks,first,g.toneel.finales,wide,high,most);
            CHECK(g.toneel.finales>=1 && g.toneel.finales<=6 && wide<=s.half+.05 && high>(kind<2?.5:-1.) && high<1.3 && most<9.);
            if(kind==1) { std::printf("         %d of %d keys answered, the slowest after %.2f s\n",done,asked,slow); CHECK(done==asked && slow<.3); }
            { Control c; c.use=true; g.Step(c,Dt); } CHECK(!g.toneel.On());
            for(int i=0;i<90;i++) g.Step({},Dt);
            CHECK(std::fabs(me.z-s.ground)<.06 && !g.airborne);
            const Pose from=me; for(int i=0;i<60;i++) { Control c; c.go=1.; c.viewYaw=1.5708; g.Step(c,Dt); }
            CHECK(std::hypot(me.x-from.x,me.y-from.y)>.8);
        }
        {   // Two of them: the same at the same time counts double, a friend who goes away is forgotten.
            Game g; g.Furnish(ShipInside); g.SetActiveForTest(Foot);
            for(const Spot3& n:g.spots) if(!std::strcmp(n.id,nook)) { Pose p{}; p.x=n.x; p.y=n.y; p.z=n.z; p.yaw=n.yaw; g.fleet[Foot]=p; g.airborne=g.swim=false; for(int i=0;i<20;i++) g.Step({},Dt); }
            Control c; c.use=true; g.Step(c,Dt); for(int i=0;i<80;i++) g.Step({},Dt);
            for(int n=0;n<4;n++) { if(n%2) g.toneel.Does(3,Toneel::Leap); Control k; k.go=1.; g.Step(k,Dt); for(int i=0;i<24;i++) g.Step({},Dt); if(!(n%2)) g.toneel.Does(3,Toneel::Leap); for(int i=0;i<90;i++) g.Step({},Dt); }
            std::printf("two: %d of 4 together\n",g.toneel.together); CHECK(g.toneel.together==4);
            for(int i=0;i<60*30;i++) g.Step({},Dt);
            CHECK(g.toneel.friends[0].who<0);
        }
    }
    // From everything that holds him he can be somewhere else at once (the map, a friend): it lets go and never pulls him back.
    for(const bool ship:{true,false}) for(const bool map:{true,false}) {
        Game g; g.Furnish(ship?ShipInside:HouseInside); g.SetActiveForTest(Foot); Pose& me=g.fleet[Foot]; int held=0; const auto spots=g.spots;
        for(const Spot3& n:spots) {
            if(!std::strcmp(n.id,"entree")) continue;          // there she casts off, and the rest of the places with her: Los and Varen look at that
            Pose p{}; p.x=n.x; p.y=n.y; p.z=n.z; p.yaw=n.yaw; me=p; g.airborne=g.swim=false; g.hoist=0.; g.riding=-1; for(int i=0;i<20;i++) g.Step({},Dt);
            if(std::hypot(me.x-n.x,me.y-n.y)>1.2) continue;
            Control c; c.use=true; g.Step(c,Dt); for(int i=0;i<100;i++) g.Step({},Dt);
            const bool sits=g.throne>0.; if(!g.Playing() && !sits) continue;
            ++held; const double x=ship?HomeX-40.:LinerX+42.,y=ship?HomeY-2.:LinerY-30.;
            if(map) g.Teleport(x,y,0.); else { Pose q{}; q.x=x; q.y=y; q.z=g.Floor(x,y,8.); me=q; }
            for(int i=0;i<120;i++) g.Step({},Dt);
            if(g.Playing() || g.throne>0. || std::hypot(me.x-x,me.y-y)>25.) { ++bad; std::printf("  WRONG: %s holds on to him (%.0f m away, by %s)\n",n.id,std::hypot(me.x-x,me.y-y),map?"the map":"a friend"); }
        }
        std::printf("%s: %d places let go of him, by %s\n",ship?"ship":"house",held,map?"the map":"a friend"); CHECK(held>=(ship?8:5));
    }
    {   // At the hockey table, the arrow keys in every direction for a minute: the safety net for "he pushes and nothing moves" must leave him there.
        Game g; g.Furnish(HouseInside); g.SetActiveForTest(Foot); Pose& me=g.fleet[Foot];
        for(const Spot3& n:g.spots) if(!std::strcmp(n.id,"airhockey")) { Pose p{}; p.x=n.x; p.y=n.y; p.z=n.z; p.yaw=n.yaw; me=p; for(int i=0;i<20;i++) g.Step({},Dt); break; }
        Control c; c.use=true; g.Step(c,Dt); CHECK(g.Playing()); const Pose from=me; double far=0.;
        for(int i=0;i<60*60;i++) { const double a=i*.02; Control k; k.go=std::fmax(0.,std::cos(a)); k.brake=std::fmax(0.,-std::cos(a)); k.steer=std::sin(a); g.Step(k,Dt); far=std::fmax(far,std::hypot(me.x-from.x,me.y-from.y)); }
        std::printf("at the hockey table: never further than %.2f m from his place\n",far); CHECK(g.Playing() && far<1.3); }
    std::printf(bad?"Toneel: %d WRONG\n":"Toneel ok\n",bad);
    return bad?1:0;
}
