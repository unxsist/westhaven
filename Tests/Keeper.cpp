// Football in the stadium: whoever runs into the ball on the penalty spot scores more often than not, the keeper never has two in a row,
// the ball always comes back to the spot, both nets hold it, and nobody stands in front of a bumper.
#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

using namespace island;

namespace
{
int failed=0;
void Expect(bool good,const std::string& what) { if(!good) { ++failed; std::printf("FAIL %s\n",what.c_str()); } }
unsigned dice=20261222u;
double Roll(double a,double b) { dice=dice*1664525u+1013904223u; return a+(b-a)*double(dice>>8&0xffffff)/16777216.; }
void Ground0(Game& g)
{
    g.active=Foot;
    g.AddProp(Toy::Football,PitchX,0.,0.,1.);
    g.AddProp(Toy::Football,PitchX+41.5,0.,0.,Keeper::Size);
    // What stands round the pitch.
    for(double s:{-1.,1.}) { g.walls.push_back({PitchX,s*53.,65.,11.5,24.}); g.walls.push_back({PitchX-71.,s*27.,7.5,16.,22.}); }
    g.walls.push_back({PitchX+72.,0.,7.5,44.,24.});
}
}

int main()
{
    constexpr double dt=1./120.;
    // He runs up to the ball again and again, from anywhere, as a young child would: at the ball, looking more or less at the goal.
    int shots=0,goals=0,saved=0,row=0,worst=0,lost=0; double slowest=0.,wide=0.,over=0.;
    for(int round=0;round<14;round++) {
        Game g; Ground0(g);
        Pose& p=g.fleet[Foot];
        Control none;
        int before=0,seen=0;
        for(int turn=0;turn<12;turn++) {
            Prop& ball=g.props[1];
            // Wait until it lies ready.
            double waited=0.;
            while(waited<30. && (std::hypot(ball.x-ball.hx,ball.y-ball.hy)>.6 || std::hypot(ball.vx,ball.vy)>.2 || std::abs(g.keeper.tilt)>0.)) { p.x=PitchX+20.; p.y=-8.; p.z=g.Floor(p.x,p.y,50.); p.speed=0.; g.Step(none,dt); waited+=dt; wide=std::max(wide,std::abs(g.keeper.y)); }
            slowest=std::max(slowest,waited); if(waited>=30.) { ++lost; break; }
            const double a=Roll(-1.,1.),r=Roll(2.5,7.);
            p.x=ball.x-r*std::cos(a); p.y=ball.y-r*std::sin(a); p.z=g.Floor(p.x,p.y,50.);
            const int kicks=g.keeper.kicks; before=g.goals; seen=g.keeper.saves;
            for(double t=0.;t<4. && g.keeper.kicks==kicks;t+=dt) { p.yaw=std::atan2(ball.y-p.y,ball.x-p.x); p.speed=4.; p.x+=4.*std::cos(p.yaw)*dt; p.y+=4.*std::sin(p.yaw)*dt; g.Step(none,dt); }
            Expect(g.keeper.kicks>kicks,"running into the ball kicks it");
            ++shots;
            for(double t=0.;t<4.;t+=dt) { p.speed=0.; g.Step(none,dt); over=std::max(over,std::abs(ball.x-PitchX)); }
            const bool good=g.goals>before,held=g.keeper.saves>seen;
            goals+=good; saved+=held; row=held?row+1:0; worst=std::max(worst,row);
            if(!good && !held) std::printf("  neither: ball at %.1f %.1f %.1f, from %.1f m at %.2f\n",ball.x-PitchX,ball.y,ball.z,r,a);
            if(turn<2) Expect(good,"the first shots go in");
        }
    }
    std::printf("%d shots: %d goals, %d saved, at most %d in a row; the ball was back in %.1f s, never beyond %.1f m; keeper at most %.1f m from the middle; %d lost\n",shots,goals,saved,worst,slowest,over,wide,lost);
    Expect(goals>=shots*7/10,"most of them go in"); Expect(saved>=shots/12,"now and then the keeper has one"); Expect(goals+saved>=shots*95/100,"a shot at the goal is a goal or a save");
    Expect(worst<=1,"never two saves in a row"); Expect(lost==0,"the ball always comes back"); Expect(slowest<14.,"soon"); Expect(over<57.,"the net holds it"); Expect(wide<4.,"the keeper stays in his goal");

    // He runs past the ball, straight on, by up to a big step: it still comes to his foot, whether he strolls or runs.
    int past=0,kicked=0;
    for(double pace:{2.6,4.,6.}) for(double by:{-1.5,-1.2,-.9,-.5,.5,.9,1.2,1.5}) for(double way:{-.35,0.,.35}) {
        Game g; Ground0(g);
        Pose& p=g.fleet[Foot]; Control none;
        Prop& ball=g.props[1];
        p.x=ball.x-7.*std::cos(way)-by*std::sin(way); p.y=ball.y-7.*std::sin(way)+by*std::cos(way); p.z=g.Floor(p.x,p.y,50.); p.yaw=way;
        for(double t=0.;t<9./pace && !g.keeper.kicks;t+=dt) { p.yaw=way; p.speed=pace; p.x+=pace*std::cos(way)*dt; p.y+=pace*std::sin(way)*dt; g.Step(none,dt); }
        ++past; kicked+=g.keeper.kicks>0;
        if(!g.keeper.kicks) std::printf("  missed it: %.1f m beside him at %.1f m/s\n",by,pace);
    }
    std::printf("%d times past the ball: %d kicks\n",past,kicked);
    Expect(kicked==past,"a ball a step beside him still comes to his foot");

    // The big ball, pushed in by a car: always a goal at either end.
    for(double side:{-1.,1.}) for(int k=0;k<6;k++) {
        Game g; Ground0(g);
        Pose& p=g.fleet[Foot]; p.x=PitchX; p.y=-20.; p.z=g.Floor(p.x,p.y,50.);
        Control none; g.Step(none,dt);
        Prop& ball=g.props[0]; body::Body& b=g.bodies.bodies[size_t(ball.body)];
        b.x.x=PitchX+side*40.; b.x.y=Roll(-1.2,1.2); g.bodies.Moved(ball.body); b.v={side*Roll(9.,16.),0.,0.}; b.touched=true; g.bodies.Wake(ball.body);
        double far=0.;
        for(double t=0.;t<3.4;t+=dt) { g.Step(none,dt); far=std::max(far,std::abs(ball.x-PitchX)); }
        if(g.goals!=1) std::printf("  big: %d goals, ball at %.1f %.1f %.1f, small at %.1f %.1f %.1f\n",g.goals,ball.x-PitchX,ball.y,ball.z,g.props[1].x-PitchX,g.props[1].y,g.props[1].z);
        Expect(g.goals==1,"the big ball in the "+std::string(side>0.?"east":"west")+" goal counts"); Expect(far<56.4,"and the net holds it: "+std::to_string(far));
    }

    // With everything on wheels along the goal line and through the goal.
    int hits=0,rides=0; double closest=99.;
    for(int model=0;model<ModelCount();model++) {
        const Model& type=ModelAt(model);
        if(type.kind!=Kind::Car) continue;
        ++rides;
        for(int k=0;k<4;k++) {
            Game g; Ground0(g);
            g.model[Garage]=model; g.SetActiveForTest(Garage);
            Pose& p=g.fleet[Garage];
            const double way=k<2?Roll(-.3,.3):k==2?1.571:-1.571,v=std::min(26.,type.drive.top*.8);
            const double gx=PitchX+51.6,far=34.;
            p.yaw=way; double x=gx-std::cos(way)*far,y=0.-std::sin(way)*far; Control none;
            for(double t=0.;t<far*1.35/v;t+=dt) {
                x+=std::cos(way)*v*dt; y+=std::sin(way)*v*dt; p.x=x; p.y=y; p.z=g.Floor(x,y,50.); p.speed=v; p.yaw=way;
                g.keeper.Step(g,dt);
                const double ox=g.keeper.x-x,oy=g.keeper.y-y,a=ox*std::cos(way)+oy*std::sin(way),s=-ox*std::sin(way)+oy*std::cos(way);
                if(std::abs(a)<type.length*.5+.3) { closest=std::min(closest,std::abs(s)-type.width*.5); if(std::abs(s)<type.width*.5+.2) ++hits; }
            }
        }
    }
    std::printf("%d rides, four times each: %d times too close, the nearest at %.2f m\n",rides,hits,closest);
    Expect(rides>5,"there are rides"); Expect(hits==0,"the keeper is out of the way of everything on wheels");
    if(failed) { std::printf("%d FAILED\n",failed); return 1; }
    std::printf("KEEPER PASS\n");
    return 0;
}
