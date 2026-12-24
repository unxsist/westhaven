// The lianas: he runs into one and hangs, goes higher with W, lets go with space and is caught by the next one ten metres on; every way off ends on his feet; he never goes
// through the ground or a wall, and nothing jerks.
#include "IslandSim.h"
#include <cassert>
#include <cmath>
#include <cstdio>
using namespace island;
static double X0=0.,Y0=0.,Z0=0.;
static Game World(double rope,int many,double apart)
{
    static const Game Fresh; Game g=Fresh; g.chutes.clear(); for(int i=0;i<many;i++) { const double x=X0+i*apart; g.chutes.push_back({"liaan",{{x-1.,Y0,Z0+.4},{x,Y0,Z0+.4+rope},{x+1.,Y0,Z0+.4}},{0.,1.,2.},1.,false,true,true,rope}); } return g;
}
static bool Flat(double x,double y) { const double z=Terrain(x,y); if(z<1.5) return false; for(int i=-3;i<=9;i++) for(int j=-3;j<=3;j++) if(std::abs(Terrain(x+i*5.,y+j*4.)-z)>.3) return false; return true; }
int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    for(double x=-5000.;x<5000. && Z0==0.;x+=37.) for(double y=-4000.;y<4000.;y+=41.) if(Flat(x,y)) { Game g; if(!g.Obstructed(x,y,Terrain(x,y)+.5,4.)) { X0=x; Y0=y; Z0=Terrain(x,y); break; } }
    printf("on the flat ground at %.0f %.0f, %.1f high\n",X0,Y0,Z0); const double dt=1./120.; int bad=0;
    // From one to the next: a child that holds W and presses space when he is on his way up.
    for(const double rope:{7.,9.,10.5}) for(const double apart:{9.,10.,11.}) for(const double when:{.35,.5,.62}) {
        Game g=World(rope,5,apart); Pose& p=g.fleet[Foot]; p=Pose{}; p.x=X0-7.; p.y=Y0; p.z=g.Floor(p.x,p.y,Z0+.5); double most=0.,jerk=0.,last=0.; int caught=0,on=-1; double held=0.; Waypoint was{p.x,p.y,p.z};
        for(int i=0;i<int(75./dt);i++) {
            Control c; c.viewYaw=0.; c.go=1.; const bool vine=g.OnVine(); if(vine && g.riding!=on) { on=g.riding; caught++; }
            if(vine && g.rideSpeed>0. && g.ridden>when) c.jump=true;
            g.Step(c,dt); const Pose& q=g.fleet[Foot]; if(q.z<Terrain(q.x,q.y)-.05) { printf("under the ground\n"); bad++; break; }
            const double v=std::hypot(q.x-was.x,q.y-was.y,q.z-was.z)/dt; held=g.OnVine()?held+dt:0.; if(vine && held>.6) jerk=std::max(jerk,std::abs(v-last)/dt); last=v; most=std::max(most,g.OnVine()?std::abs(g.ridden):0.); was={q.x,q.y,q.z};
            if(q.x>X0+4*apart+9.) break;
        }
        printf("  rope %.1f, %.0f m apart, lets go at %.2f: %d of 5 caught, %.0f degrees at most, jerk %.1f\n",rope,apart,when,caught,most*57.3,jerk); if(caught<1 || most>1.06 || jerk>14.) bad++;
    }
    // Every way off, at every moment, from every side.
    for(int side=0;side<8;side++) for(int key=0;key<4;key++) for(const double until:{1.,3.7,6.1,11.3}) {
        Game g=World(9.,1,10.); Pose& p=g.fleet[Foot]; const double a=side*.7854; p=Pose{}; p.x=X0-5.*std::cos(a); p.y=Y0-5.*std::sin(a); p.yaw=a; p.z=g.Floor(p.x,p.y,Z0+.5); double on=-1.,off=-1.;
        for(int i=0;i<int(40./dt);i++) { const double t=i*dt; Control c; c.viewYaw=a; c.go=on<0.?1.:key==3?1.:0.; c.steer=on>=0. && off<0. && key==2?1.:0.; if(on>=0. && off<0. && t>on+until) { if(key==1) c.use=true; else c.jump=true; } if(off>=0.) { c.go=0.; if(t>off+5.) break; }
            g.Step(c,dt); if(on<0. && g.OnVine()) on=t; if(on>=0. && off<0. && !g.OnVine()) off=t; }
        const Pose& q=g.fleet[Foot]; if(on<0. || off<0. || g.OnVine() || g.airborne || std::abs(q.z-g.Floor(q.x,q.y,q.z+.3))>.1 || std::hypot(q.x-X0,q.y-Y0)>24.) { printf("  LIANA FAIL side %d key %d until %.1f: on %.1f off %.1f far %.1f air %d\n",side,key,until,on,off,std::hypot(q.x-X0,q.y-Y0),int(g.airborne)); bad++; }
    }
    printf(bad?"LIANA %d BAD\n":"LIANA PASS\n",bad); return bad!=0;
}
