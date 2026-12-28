// The rides of the fair: E in, E out, never stuck, his place is always a sane one, and the picture is calm.
#include "IslandSim.h"
#include "IslandView.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
using namespace island;
static int faults=0;
static void Check(bool ok,const char* what,const char* where,double a=0.,double b=0.) { if(!ok) { ++faults; std::printf("FAIL %s, %s: %.3f %.3f\n",where,what,a,b); } }

int main()
{
    constexpr double dt=1./60.;
    const auto Fresh=[] {
        auto g=std::make_unique<Game>(); g->SetActiveForTest(Foot);
        // The platform of De Draak, which the builder makes in the game.
        g->walls.push_back(Block{(Park::DeckX0+Park::DeckX1)*.5,(Park::DeckY0+Park::DeckY1)*.5,(Park::DeckX1-Park::DeckX0)*.5,(Park::DeckY1-Park::DeckY0)*.5,Dragon::DeckZ,2.,true});
        return g;
    };
    const auto Put=[](Game& g,Park::Ride r) {
        Pose p=g.fair.Gate(r); p.speed=p.vz=0.; g.fleet[Foot]=p; g.airborne=false;
    };
    for(int k=1;k<Park::Rides;k++) {
        const auto ride=Park::Ride(k);
        const char* name=Park::Name(ride);
        auto g=Fresh();
        Control c;
        for(int i=0;i<60*11;i++) g->Step(c,dt);
        Put(*g,ride);
        // He walks up: whatever it was doing, it stops for him.
        for(int i=0;i<60*9;i++) { Put(*g,ride); g->Step(c,dt); }
        Check(g->fair.Near(*g)==ride,"nothing to get into",name,g->fair.Near(*g));
        c.use=true; g->Step(c,dt); c.use=false;
        Check(g->fair.on==ride,"E did not get him in",name);
        // ---- The ride, and the picture of it.
        ParkView v; double fast=0.,quick=0.,sweep=0.,roll=0.,top=0.,far=0.,low=99.;
        double lx=0.,ly=0.,lz=0.,ux=0.,uy=0.,uz=0.,wasV=0.,wx=0.,wy=0.,wz=0.; bool first=true;
        const double lasts=k==Park::Draak?125.:k==Park::Logs?90.:75.;
        double t=0.;
        for(;t<lasts && g->fair.on==ride && !(k==Park::Draak && t>20. && g->fair.dragon.trains[g->fair.train].phase==CoasterTrain::Open) && !(k==Park::Logs && t>20. && g->fair.stream.logs[g->fair.train].open);t+=dt) {
            if(k==Park::Bumpers) { c.go=1.; c.steer=std::sin(t*.9)>.2?1.:std::sin(t*.9)<-.4?-1.:0.; }
            g->Step(c,dt); c.jump=std::fmod(t,9.)<dt;
            v.Step(g->fair,0.,0.,0,dt,first);
            const Pose& p=g->fleet[Foot];
            Check(std::isfinite(p.x+p.y+p.z+p.yaw+v.x+v.y+v.z+v.yaw+v.pitch+v.roll),"nonsense",name,t);
            const double fx=std::cos(v.pitch)*std::cos(v.yaw),fy=std::cos(v.pitch)*std::sin(v.yaw),fz=std::sin(v.pitch);
            if(!first) {
                const double turn=std::acos(std::clamp(fx*ux+fy*uy+fz*uz,-1.,1.))/dt;
                const double vx=(v.x-lx)/dt,vy=(v.y-ly)/dt,vz=(v.z-lz)/dt;
                sweep=std::max(sweep,turn);
                fast=std::max(fast,std::sqrt(vx*vx+vy*vy+vz*vz));
                const double q0=quick; if(t>.1) quick=std::max(quick,std::sqrt(std::pow(vx-wx,2)+std::pow(vy-wy,2)+std::pow(vz-wz,2))/dt);
                if(quick>q0+3. && quick>20.) std::printf("   %s %.2f s: %.1f\n",name,t,quick);
                wx=vx; wy=vy; wz=vz;
            }
            first=false; lx=v.x; ly=v.y; lz=v.z; ux=fx; uy=fy; uz=fz; (void)wasV;
            roll=std::max(roll,std::abs(v.roll)); top=std::max(top,p.z); low=std::min(low,v.z-std::max(0.,Terrain(v.x,v.y)));
            const Perched s=g->fair.Seat();
            far=std::max(far,std::sqrt(std::pow(v.x-s.x,2)+std::pow(v.y-s.y,2)+std::pow(v.z-s.z,2)));
        }
        std::printf("%-12s %5.1f s  lens %4.1f m/s, gains %5.1f m/s2, turns %5.1f deg/s, leans %5.1f deg, %4.1f m from him, never lower than %.1f m; up to %.0f m; bangs %d\n",
            name,t,fast,quick,sweep*57.3,roll*57.3,far,low,top,g->fair.bangs);
        Check(sweep*57.3<(k==Park::Draak?190.:118.),"the picture turns too fast",name,sweep*57.3);
        Check(far<8.,"the lens is far from him",name,far);
        Check(low>.8,"the lens is in the ground",name,low);
        if(k!=Park::Draak) Check(roll<.35,"the horizon leans",name,roll*57.3);
        // ---- Out again: soon, on his feet, at the gate, and free to walk.
        c=Control{};
        g->Step(c,dt);
        c.use=true; g->Step(c,dt); c.use=false;
        double out=0.;
        while(g->fair.on!=Park::None && out<20.) { g->Step(c,dt); out+=dt; }
        Check(g->fair.on==Park::None,"he cannot get out",name,out);
        Check(out<13.,"it takes long before he is out",name,out);
        const Pose at=g->fleet[Foot];
        c.go=1.; c.viewYaw=at.yaw+3.14159;
        for(int i=0;i<50;i++) g->Step(c,dt);
        Check(std::hypot(g->fleet[Foot].x-at.x,g->fleet[Foot].y-at.y)>1.,"he cannot walk away",name,out);
        // ---- In trouble: set beside it at once, in the middle of everything.
        c=Control{}; Put(*g,ride);
        for(int i=0;i<60*70 && g->fair.on==Park::None;i++) { Put(*g,ride); c.use=i%60==59; g->Step(c,dt); }
        c.use=false;
        Check(g->fair.on==ride,"he cannot go twice",name);
        for(int i=0;i<60*17;i++) g->Step(c,dt);
        c.reset=true; g->Step(c,dt); c.reset=false;
        Check(g->fair.on==Park::None && g->fleet[Foot].z<4.5 && !g->Obstructed(g->fleet[Foot].x,g->fleet[Foot].y,g->fleet[Foot].z,.3,1.2),"help did not put him down",name,g->fleet[Foot].z);
        // ---- The map takes him away in the middle of a ride; his own ride is where he left it.
        Put(*g,ride);
        for(int i=0;i<60*70 && g->fair.on==Park::None;i++) { Put(*g,ride); c.use=i%60==59; g->Step(c,dt); }
        c.use=false;
        for(int i=0;i<60*8;i++) g->Step(c,dt);
        g->Teleport(-700.,470.,0.);
        g->Step(c,dt);
        Check(g->fair.on==Park::None && std::hypot(g->fleet[Foot].x+700.,g->fleet[Foot].y-470.)<40.,"the map did not take him along",name,g->fleet[Foot].x,g->fleet[Foot].y);
    }
    // The bumper cars stay on their floor, whatever happens, and he is not the only one who drives.
    {
        auto g=Fresh(); Control c; Put(*g,Park::Bumpers);
        c.use=true; g->Step(c,dt); c.use=false;
        double moved=0.;
        for(int i=0;i<60*180;i++) {
            c.go=i%400<330; c.brake=i%400>=330; c.steer=(i/170)%3-1.;
            g->Step(c,dt);
            for(const Bumper& b:g->fair.cars) Check(std::abs(b.x-Park::RinkX)<Park::RinkL && std::abs(b.y-Park::RinkY)<Park::RinkW,"off the floor","bumper cars",b.x,b.y);
            for(int k=0;k<Park::BumperCount;k++) if(k!=g->fair.seat) moved+=std::hypot(g->fair.cars[size_t(k)].vx,g->fair.cars[size_t(k)].vy)*dt/(Park::BumperCount-1);
        }
        std::printf("bumper cars: %d bangs in three minutes, the others drove %.0f m each\n",g->fair.bangs,moved);
        Check(moved>120. && g->fair.bangs>40,"a dull floor","bumper cars",moved,g->fair.bangs);
    }
    // While he walks somewhere else on the fair they drive and bump by themselves, and none of those bumps is his: he would hear it as loud as his own.
    {
        auto g=Fresh(); Control c; g->Teleport(Park::RinkX+60.,Park::RinkY+40.,0.); int bangs=0,his=0;
        for(int i=0;i<60*180;i++) { const int was=g->fair.bangs; g->Step(c,dt); if(g->fair.bangs!=was) { ++bangs; his+=g->fair.bangHis; } }
        std::printf("bumper cars without him: %d bangs in three minutes, %d of them called his\n",bangs,his);
        Check(g->fair.on==Park::None && bangs>5 && his==0,"a bump that is not his","bumper cars",bangs,his);
    }
    // The counters: he is given what is there, it is eaten or stays with him, and the cans always end in a bear.
    {
        auto g=Fresh(); Control c;
        const auto stand=[&](int at,double off) { const auto& s=Treats::At[at]; const double a=s.turn/57.29578; g->SetActiveForTest(Foot); Pose& p=g->fleet[Foot]; p=Pose(); p.z=Park::Ground; p.x=s.x+std::sin(a)*off; p.y=s.y-std::cos(a)*off; p.yaw=std::atan2(s.y-p.y,s.x-p.x); };
        const auto press=[&] { c.use=true; g->Step(c,dt); c.use=false; };
        Treats& t=g->fair.treats;
        for(int at=0;at<Treats::Stalls;at++) if(at!=Treats::Throwing) {
            stand(at,1.9); g->Step(c,dt);
            Check(t.Near(*g)==at && g->fair.Near(*g)==Park::None,"he is not at the counter","stall",at);
            press(); Check(t.holds==Treats::At[at].gives && t.left==1.,"he gets something else","stall",at,t.holds);
            const int shade=t.shade; press(); Check(t.shade==shade+1,"the same again is no other colour","stall",at);
        }
        for(int i=0;i<60*40;i++) g->Step(c,dt);
        Check(t.holds==Treats::Nothing && t.bites>=8,"the chips are never finished","stall",t.left);
        int most=0,least=99;
        for(int game=0;game<40;game++) {
            stand(Treats::Throwing,1.4+(game%4)*.4); const int had=t.wins; int threw=t.throws; double time=0.;
            while(t.wins==had && time<40.) { press(); for(int i=0;i<60;i++) { g->Step(c,dt); for(const auto& can:t.cans) Check(std::isfinite(can.x) && can.z>Park::Ground && can.z<9. && std::abs(can.x-at::KX(-587.8))<2.6 && std::abs(can.y-at::KY(73.5))<2.4,"a can flew out of the stall","cans",can.x,can.y); } time+=1.; }
            threw=t.throws-threw; most=std::max(most,threw); least=std::min(least,threw);
            Check(t.wins==had+1 && t.holds==Treats::Teddy,"no bear","cans",game,threw);
            for(int i=0;i<60*5;i++) g->Step(c,dt);
            Check(t.Standing()==Treats::CanCount,"nobody put the cans back","cans",game);
        }
        Check(least>=2 && most<=9 && t.bears==Treats::BearsAll,"the cans are too easy or too hard","cans",least,most);
        g->Teleport(HomeX,HomeY,0.); for(int i=0;i<30;i++) g->Step(c,dt);
        Check(t.holds==Treats::Nothing && t.homes==1,"the bear is not in his room","cans",g->fleet[Foot].x,g->fleet[Foot].z);
        std::printf("the counters: a bear in %d to %d throws\n",least,most);
    }
    {   // From the map to the fair, into the kart and straight on: in under the gate, not into a pillar of it.
        // With everything solid of the real game round him (Tests/World.txt), and also when the kart stands a little aside.
        auto g=Fresh(); std::ifstream in("Tests/World.txt"); std::string line; int walls=0;
        while(std::getline(in,line)) if(line.size()>2 && line[0]=='W') {
            std::istringstream s(line.substr(1)); Block b{}; int deck=0; s>>b.x>>b.y>>b.halfX>>b.halfY>>b.top>>b.low>>deck; if(double turn=0.;s>>turn) b.turn=turn; if(int firm=0;s>>firm) b.firm=firm!=0; if(b.low<-98.) b.low=-1.e9; b.deck=deck!=0; g->walls.push_back(b); ++walls;
        }
        Check(walls>1000,"no walls to drive into","gate",walls);
        const auto kart=Trip(11).ride; double least=1.e9;
        for(double aside:{0.,-1.5,1.}) {
            Control c; g->Travel(11); g->fleet[kart].x+=aside; const Pose from=g->fleet[kart];
            Check(!g->Obstructed(g->Player().x,g->Player().y,g->Player().z,.4),"he arrives inside something","gate",aside);
            c.use=true; g->Step(c,dt); c.use=false; c.go=1.; c.boost=true;
            Check(g->active==kart,"he is not in the kart","gate",aside);
            double far=0.; for(int i=0;i<60*5;i++) { g->Step(c,dt); far=std::max(far,std::hypot(g->Player().x-from.x,g->Player().y-from.y)); }
            Check(far>35.,"the kart runs into something at once","gate",aside,far); least=std::min(least,far);
        }
        std::printf("from the map in the kart straight on: %.0f m under the gate\n",least);
    }
    std::printf(faults?"%d faults\n":"fair ok\n",faults);
    return faults?1:0;
}
