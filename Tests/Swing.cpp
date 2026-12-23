// The swings of the playground: he sits down by walking into one, it goes higher and never over the bar, every key lets
// him off, he lands on his feet nearby, and nothing keeps him there when he is taken away.
#include "IslandSim.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
using namespace island;
// The swing stands on the first level piece of dry land of 30 by 30 metres round the airfield, wherever the land of today has it.
static double X=0.,Y=0.,Z=0.;
static void Level()
{
    const Game g;
    for(double out=0.;out<2500.;out+=20.) for(int k=0;k<24;k++) {
        const double x=std::round(325.+out*std::cos(k*.2618)),y=std::round(135.+out*std::sin(k*.2618)),z=g.Floor(x,y,900.);
        bool flat=z>Ground-.05;
        for(int i=-5;flat && i<=5;i++) for(int j=-5;flat && j<=5;j++) flat=std::abs(g.Floor(x+3.*i,y+3.*j,900.)-z)<.01;
        if(flat && !g.Obstructed(x,y,z,12.)) { X=x; Y=y; Z=z; return; }
    }
    printf("SWING FAIL no level piece of land\n"); std::exit(1);
}
static Game World()
{
    Game g;
    const double x=X,y=Y;
    Chute c{"schommel",{{x,y-1.2,Z+.6},{x,y,Z+2.36},{x,y+1.2,Z+.6}},{0.,1.,2.},1.,false,true,true};
    g.chutes.push_back(c);
    return g;
}
static void Put(Game& g,double away,double yaw)
{
    Pose& p=g.fleet[Foot]; p=Pose{}; p.x=X-away*std::cos(yaw); p.y=Y-away*std::sin(yaw); p.z=g.Floor(p.x,p.y,Z+.5); p.yaw=yaw;
}
int main()
{
    const double pi=3.14159265358979; Level();
    for(const double yaw:{pi*.5,-pi*.5,pi*.5+.5}) for(int key=0;key<6;key++) for(const double until:{2.,5.3,9.7,14.1}) {
        Game g=World(); Put(g,3.,yaw);
        double most=0.,top=0.,sat=-1.,off=-1.,jerk=0.,last=0.;
        const double dt=1./120.;
        for(int i=0;i<int(30./dt);i++) {
            const double t=i*dt;
            Control c; c.viewYaw=yaw; c.go=t<1.8 || (key==0 && t<until)?1.:0.;
            if(sat>=0. && off<0. && t>until) {
                if(key==0) c.go=std::fmod(t,.4)<.2?1.:0.;
                if(key==1) c.jump=true;
                if(key==2) c.use=true;
                if(key==3) c.brake=1.;
                if(key==4) c.steer=1.;
                if(key==5) { g.Teleport(X-40.,Y+61.,0.); }
            }
            if(off>=0.) c.go=0.;
            const Pose was=g.fleet[Foot];
            g.Step(c,dt);
            const Pose& p=g.fleet[Foot];
            if(g.Swinging()) {
                if(sat<0.) sat=t;
                most=std::max(most,std::abs(g.ridden)); top=std::max(top,p.z);
                const double v=std::hypot(p.x-was.x,p.y-was.y,p.z-was.z)/dt;
                if(t-sat>.6) jerk=std::max(jerk,std::abs(v-last)/dt);
                last=v;
            } else if(sat>=0. && off<0.) off=t;
            if(off>=0. && t>off+4.) break;
        }
        const Pose& p=g.fleet[Foot];
        const double far=std::hypot(p.x-X,p.y-Y);
        if(sat<0. || off<0. || off>until+1. || most>1.1 || most<.12 || top>Z+2. || (key!=5 && (far>5.5 || g.airborne || std::abs(p.z-g.Floor(p.x,p.y,p.z+.3))>.1 || g.riding>=0)) || jerk>16.) {
            printf("SWING FAIL yaw %.1f key %d until %.1f: sat %.2f off %.2f most %.2f top %.2f far %.2f air %d jerk %.1f\n",yaw,key,until,sat,off,most,top-Z,far,int(g.airborne),jerk); return 1;
        }
        if(key==1) printf("  %.1f s on it: %.0f degrees, his feet %.2f m up, lands %.1f m away, %.1f m/s2\n",off-sat,most*180./pi,top-Z,far,jerk);
    }
    printf("SWING PASS\n");
}
