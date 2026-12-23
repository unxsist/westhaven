// The children who play football with him: the ball comes back, softly and to his feet, however he kicks it; nobody is ever hit; they stay near
// their own place; and whoever drives right over the field finds nobody in front of his bumper.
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
unsigned dice=20261221u;
double Roll(double a,double b) { dice=dice*1664525u+1013904223u; return a+(b-a)*double(dice>>8&0xffffff)/16777216.; }
}

int main()
{
    constexpr double dt=1./120.,X=TownX+8.,Y=TownY+4.;
    int back=0,far=0,touching=0; double slowest=0.,hardest=0.,out=0.; int stuck=0;
    for(int round=0;round<60;round++) {
        Game g; g.active=Foot;
        g.mates.Add(g,X,Y,Roll(-3.,3.));
        Pose& p=g.fleet[Foot];
        const double a=Roll(-3.14,3.14);
        p.x=X+Roll(5.,14.)*std::cos(a); p.y=Y+Roll(5.,14.)*std::sin(a); p.z=g.Floor(p.x,p.y,50.); p.yaw=a+3.14159;
        Control none;
        double waited=0.; int seen=0;
        for(double t=0.;t<70.;t+=dt) {
            // He stands where he is, turns to the ball, and when it lies at his feet he kicks it away, somewhere.
            Prop& ball=g.props[size_t(g.mates.all[0].ball)];
            const double bx=ball.x-p.x,by=ball.y-p.y,d=std::hypot(bx,by);
            p.yaw=std::atan2(by,bx); p.speed=0.;
            g.Step(none,dt);
            const auto& m=g.mates.all[0];
            out=std::max(out,std::hypot(m.x-m.homeX,m.y-m.homeY));
            if(std::hypot(m.x-p.x,m.y-p.y)<.34) ++touching;
            waited+=dt; slowest=std::max(slowest,waited);
            if(g.mates.passes>seen) { seen=g.mates.passes; body::Body& b=g.bodies.bodies[size_t(ball.body)]; hardest=std::max(hardest,std::hypot(b.v.x,b.v.y)); }
            if(d<1.4 && waited>1.) {
                ++back; waited=0.;
                body::Body& b=g.bodies.bodies[size_t(ball.body)];
                const double to=std::atan2(m.y-p.y,m.x-p.x)+Roll(-.9,.9),v=Roll(2.,8.);
                b.v={v*std::cos(to),v*std::sin(to),Roll(0.,1.5)}; b.touched=true; b.calm=0.; g.bodies.Wake(ball.body);
            }
            // Walks up to a ball that stays out of reach, as he would.
            if(waited>9. && d>1.) { p.x+=bx/d*2.5*dt; p.y+=by/d*2.5*dt; }
            if(waited>30.) { ++stuck; waited=0.; }
            if(std::hypot(ball.x-m.homeX,ball.y-m.homeY)>30.) ++far;
        }
    }
    std::printf("60 games: the ball came to his feet %d times, longest wait %.1f s, hardest pass %.1f m/s, child at most %.1f m from its place, stuck %d, too close %d, ball far %d\n",back,slowest,hardest,out,stuck,touching,far);
    Expect(back>60*6,"the ball comes back"); Expect(stuck==0,"never waits for ever"); Expect(hardest<8.6,"softly"); Expect(out<22.,"stays near its place"); Expect(touching==0,"not in his way");

    // Straight over the field with everything on wheels.
    int hits=0,rides=0; double deepest=0.;
    for(int model=0;model<ModelCount();model++) {
        const Model& type=ModelAt(model);
        if(type.kind!=Kind::Car) continue;
        for(double v:{3.,9.,18.,35.,60.}) {
            Game g; g.active=Foot; g.mates.Add(g,X,Y,0.);
            Pose& he=g.fleet[Foot]; he.x=X+6.; he.y=Y; he.z=g.Floor(he.x,he.y,50.);
            Control none; for(int i=0;i<200;i++) g.Step(none,dt);          // the game has begun
            g.model[Garage]=model; g.active=Garage; ++rides;
            Pose& p=g.fleet[Garage]; const auto& m=g.mates.all[0];
            const double a=Roll(0.,6.28),off=Roll(-1.,1.);
            p.x=m.x-60.*std::cos(a)-off*std::sin(a); p.y=m.y-60.*std::sin(a)+off*std::cos(a); p.yaw=a; p.speed=v;
            for(double gone=0.;gone<120.;gone+=v*dt) {
                p.x+=v*std::cos(a)*dt; p.y+=v*std::sin(a)*dt; p.z=Surface(p.x,p.y); g.time+=dt;
                g.mates.Step(g,dt);
                const double ox=m.x-p.x,oy=m.y-p.y,along=ox*std::cos(a)+oy*std::sin(a),side=oy*std::cos(a)-ox*std::sin(a);
                const double in=std::min(type.length*.5+.25-std::abs(along),type.width*.5+.25-std::abs(side));
                if(in>0.) { ++hits; deepest=std::max(deepest,in); if(hits<6) std::printf("  %s at %.0f m/s: %.2f m\n",type.id,v,in); break; }
            }
        }
    }
    std::printf("%d rides over the field, %d hits, deepest %.2f m\n",rides,hits,deepest);
    Expect(hits==0,"nobody is ever hit");
    // Everything back to the beginning: the children are still there, at home, each with the ball it had.
    {
        Game g; g.active=Foot; g.mates.Add(g,X,Y,.4); g.mates.Add(g,X+30.,Y,1.2);
        Pose& p=g.fleet[Foot]; p.x=X+7.; p.y=Y; p.z=g.Floor(p.x,p.y,50.);
        Control none; for(int i=0;i<3000;i++) g.Step(none,dt);
        g.Restart();
        Expect(g.mates.all.size()==2,"the children are still there after a restart");
        for(const auto& m:g.mates.all) Expect(m.x==m.homeX && m.y==m.homeY && m.ball>=0 && m.ball<int(g.props.size()) && g.props[size_t(m.ball)].kind==Toy::Ball,"at home with a ball after a restart");
        for(int i=0;i<3000;i++) g.Step(none,dt);
        Expect(g.mates.all.size()==2,"and they play on");
    }
    if(failed) { std::printf("%d FAILED\n",failed); return 1; }
    std::printf("ok\n");
    return 0;
}
