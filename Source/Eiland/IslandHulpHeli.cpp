// Setting a helicopter down: whoever holds "down" without the gas gets a flat free spot right by, and comes down on it level and softly. With the gas
// he simply flies on. See IslandHulp.h; Tests/Heli.cpp has the sums.
#include "IslandSim.h"
#include "IslandHulp.h"
#include "IslandCrash.h"
#include "IslandOutline.h"
#include "IslandDinoLand.h"
#include <algorithm>
#include <cmath>

namespace island::handje
{
namespace
{
constexpr double Near=8.;                  // metres it moves aside for a better spot, never more
constexpr double Wide=20.;                 // over the sea further: a deck, a jetty, the beach
constexpr double Dry=4.;                   // and without any it hangs this high above the water
constexpr double Ear=36.;                  // from this height above what lies under it
}

// Does another ride stand there, under any part of this one? On nearly every pad a helicopter waits for him, and there is room for his skids beside it
// long before there is for his tail.
bool Daal::Taken(const Game& g,double x0,double y0,double z0)
{
    const Outline& mine=OutlineOf(g.Ride()); const Pose at{x0,y0,z0,g.Player().yaw};
    for(int v=1;v<VehicleCount;v++) {
        if(!g.present[size_t(v)] || v==int(g.active)) continue;
        const Pose& q=g.fleet[size_t(v)]; const Outline& other=OutlineOf(g.Ride(Vehicle(v)));
        if(std::abs(q.z-z0)>6. || std::hypot(q.x-x0,q.y-y0)>mine.reach+other.reach+2.) continue;
        for(int k=0;k<other.count;k++) {
            double x1=1.e9,x2=-1.e9,y1=1.e9,y2=-1.e9; const Rim& rim=other.rims[k];
            for(int i=0;i<rim.count;i++) { x1=std::min(x1,rim.x[i]); x2=std::max(x2,rim.x[i]); y1=std::min(y1,rim.y[i]); y2=std::max(y2,rim.y[i]); }
            const double c0=std::cos(q.yaw),s0=std::sin(q.yaw),mx=(x1+x2)*.5,my=(y1+y2)*.5;
            Block b{}; b.x=q.x+mx*c0-my*s0; b.y=q.y+mx*s0+my*c0; b.halfX=(x2-x1)*.5+1.; b.halfY=(y2-y1)*.5+1.; b.top=q.z+5.; b.turn=q.yaw;
            Dent d; for(int r=0;r<mine.count;r++) if(Dented(mine.rims[r],at,at,b,d)) return true;
        }
    }
    return false;
}

// Flat, and nothing in the way of the skids and the rotor. How good it is: 0 is right where he was going.
bool Daal::Free(const Game& g,double x0,double y0,double from,double& z0) const
{
    const Model& m=g.Ride();
    const double feet=std::clamp(.22*m.length,1.6,3.4),blades=std::clamp(.42*m.length,3.,7.);
    z0=g.Floor(x0,y0,from);
    if(z0<.2) return false;
    for(int k=0;k<8;k++) { const double a=k*.785398; if(std::abs(g.Floor(x0+feet*std::cos(a),y0+feet*std::sin(a),z0+1.)-z0)>.4) return false; }
    if(g.Obstructed(x0,y0,z0+1.2,feet+.4,std::max(3.,from-z0))) return false;
    for(int i=0;i<vain;i++) if(std::hypot(x0-bad[i][0],y0-bad[i][1])<3.) return false;
    // What is parked there or drives by is no wall, but it holds it up all the same.
    const Pose afar{x0+60.,y0,z0,0.};          // seen from a distance: whoever touches a thing already is not stopped by it
    for(double up:{.3,1.9}) if(g.Hits(afar,x0,y0,z0+up,feet+.3,true)) return false;
    if(Taken(g,x0,y0,z0)) return false;
    bool free=true;
    g.crash.Posts(x0,y0,blades+1.,[&](int,const Frail& f) { free&=f.down || f.z+f.high<z0+.3 || f.z>from || std::hypot(f.x-x0,f.y-y0)>blades+std::min(2.,f.wide); });
    return free;
}

bool Daal::Step(const Game& g,const Control& c,double dt,bool bumped)
{
    const Pose& p=g.Player();
    // What it comes over in the next moment counts as well: beside a deck it does not drop and then drift over the edge.
    double under=std::max(0.,g.Floor(p.x,p.y,p.z)); { const double c0=std::cos(p.yaw),s0=std::sin(p.yaw); for(double t:{.25,.5,.8}) under=std::max(under,g.Floor(p.x+(p.speed*c0+g.crash.kickX)*t,p.y+(p.speed*s0+g.crash.kickY)*t,p.z)); }
    const double high=p.z-under;
    if(!g.airborne || c.go>.1 || c.brake>.04 || c.up>.08 || !(g.autoLand || (c.up<-.08 && g.wens.hulp!=speler::Groot)) || (high>Ear && !g.autoLand && !(on && spot && p.z<z+Ear))) { on=false; since=hangs=0.; vain=0; return false; }
    const double side=std::hypot(g.crash.kickX,g.crash.kickY);
    const double brakes=std::clamp(1.4*g.Ride().drive.power,6.,27.);        // m/s2: a little less than it can with its nose up. Quicker than this and .7 below, and a heavy one swings to and fro over the spot
    wait-=dt; since+=dt;
    // It does not get any lower although there is room below: something is in the way. Another spot then.
    if(!on || p.z<lowest-.25 || high<.3 || std::hypot(x-p.x,y-p.y)>2.5) { hangs=0.; lowest=p.z; } else hangs+=dt;
    if(hangs>1.1 && spot) { hangs=0.; if(vain==int(bad.size())) vain=0; bad[size_t(vain)][0]=x; bad[size_t(vain++)][1]=y; on=false; since=1.; }
    // The spot: where it comes to a stop by itself, or the nearest one that is flat and free. Looked for once; and again when it is not there any more.
    if(on && spot && std::abs(g.Floor(x,y,z+1.)-z)>.5) on=false;
    if(!on || (!spot && wait<=0.)) {
        const double stops=p.speed*(.12+std::abs(p.speed)/(2.*brakes)),sx=p.x+std::cos(p.yaw)*stops,sy=p.y+std::sin(p.yaw)*stops;
        double best=1.e9; spot=false; x=sx; y=sy; z=under; wait=.5;
        const auto look=[&](double x0,double y0,double cost) { double z0=0.; if(cost<best && Free(g,x0,y0,p.z+.5,z0)) { best=cost; x=x0; y=y0; z=z0; spot=true; } };
        // The middle of a pad draws from a little further.
        const double pads[][2]={{g.heliport.x,g.heliport.y},{g.base[Parked+16].x,g.base[Parked+16].y},{RigX+8.,RigY},{dino::Pad.X(),dino::Pad.Y()},{HomeX-44.,HomeY+40.},{LinerX+44.,LinerY-150.}};      // hospital, tower, rig, Dino-eiland, his own roof, the big ship
        for(const auto& pad:pads) if(std::hypot(pad[0]-sx,pad[1]-sy)<1.5*Near) look(pad[0],pad[1],-1.);
        look(sx,sy,0.);
        for(double r=2.;r<=Near && best>r;r+=2.) for(int k=0;k<12;k++) { const double a=p.yaw+k*.523599; look(sx+r*std::cos(a),sy+r*std::sin(a),r); }
        if(!spot && (Terrain(sx,sy)<-.2 || vain>0 || Taken(g,sx,sy,under))) for(double r=Near+2.;r<=Wide && !spot;r+=3.) for(int k=0;k<16;k++) { const double a=p.yaw+k*.392699; look(sx+r*std::cos(a),sy+r*std::sin(a),r); }
        on=true;
    }
    const double dx=x-p.x,dy=y-p.y,far=std::hypot(dx,dy),pace=std::hypot(p.speed,side);
    // Towards it: as fast as it can still stop there.
    const double goes=far>.02?std::min({.7*far,std::sqrt(2.*brakes*far),spot?1.e9:0.})/far:0.;
    vx=spot?dx*goes:0.; vy=spot?dy*goes:0.;
    // Down: the lower the slower, and not onto the ground before it hangs still above the spot.
    const double most=g.autoLand && c.up>-.08?9.:12.*std::clamp(-c.up,0.,1.),still=std::clamp(std::max((spot?far:0.)-1.,.8*(pace-1.2)),0.,6.)*std::clamp((6.-since)*.5,0.,1.);        // and whoever cannot get there comes down where he is
    climb=-std::min(most,.5+1.15*std::max(0.,high-.13));
    if(high<1.2+still && still>0.) climb=std::max(climb,.9*(1.2+still-high)*(high<1.2?1.:0.));
    // The spot lies higher than what is under it now (a roof, a deck): first over its edge.
    if(spot && far>1. && z>under+1. && p.z<z+3.) {
        climb=std::max(climb,std::clamp(1.6*(z+3.-p.z),0.,9.));
        const double over=std::clamp((p.z-z-.4)/1.2,0.,1.); vx*=over; vy*=over;       // up beside it, and not against its side
    }
    // It has just touched something: slowly, and not down past it.
    if(bumped) climb=std::max(climb,-1.5);
    // Nothing but water: there it hangs, and does not go in.
    if(!spot && under<.3 && Terrain(p.x,p.y)<-.2) climb=std::max(climb,std::clamp(1.4*(Dry-p.z),-12.,3.));
    return true;
}
}
