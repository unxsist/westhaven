// In the air: the height he chose, the sea that never gets him, and down onto a strip. See IslandHulp.h; Tests/Vlucht.cpp has the sums.
#include "IslandSim.h"
#include "IslandHulp.h"
#include "IslandStrook.h"
#include "IslandCrash.h"
#include <algorithm>
#include <cmath>
#include <iterator>

namespace island::handje
{
namespace
{
constexpr double Skim=1.7;                 // the wheels above the water, at the lowest
constexpr double Wide=38.,Close=9.;        // how far above the land it keeps by itself; and when he chose to fly low
constexpr double Slope=.20;                // the steepest it comes down to a strip: eleven degrees
constexpr double Runs=80.;                 // metres of strip that have to be left behind the place where the wheels touch
constexpr double In=45.;                   // and that far behind the beginning they touch, if he has the room
constexpr double Tau_=6.283185307179586;
double Skims(const Game& g) { return Skim+1.3*g.weather.wind; }
// The strips, as the list has them. (As long as the airfield lies in the middle of the island, before package 11, a hall and a gate stand on the last piece of it.)
constexpr int Many=int(std::size(strook::Strips));
constexpr strook::Strip Baan(int i) { strook::Strip b=strook::Strips[i]; if(i==0 && at::vliegveld.x==0.) { b.x1=660.; b.ends=1; } return b; }
}

// What lies ahead, eighteen seconds far: the first places close together, the last ones further apart.
void Vlucht::Scan(const Game& g,double level,double over,double house,double reach)
{
    const Pose& p=g.Player();
    const double v=std::max(20.,p.speed),cy=std::cos(p.yaw),sy=std::sin(p.yaw),half=.5*g.Ride().width+2.;
    need=0.; crest=-1.e9; must=false;
    double before=0.;
    const double clear=std::max(4.,p.z-std::max(0.,Terrain(p.x,p.y)));
    for(int i=1;i<=20;i++) {
        const double a=v*(.35*i+.0275*i*i),stride=a-before;
        if(a>reach) break;
        const double x=p.x+cy*a,y=p.y+sy*a; double ground=Terrain(x,y);
        // A bridge is a hill, unless it passes well under it.
        if(a<v*6.) for(double d=before+10.;d<a+10.;d+=10.) {
            const double e=std::min(d,a),deck=Surface(p.x+cy*e,p.y+sy*e);
            if(deck>ground+.5 && std::max(level,p.z-9.*e/v)>deck-8.) ground=deck;
        }
        double top=ground<.3?Skims(g):ground+over;
        // Room above the land it takes gently, five metres a second: only what really stands there is worth a pull.
        const double near=std::max(a-.6*stride,.4*stride),room=ground<.3?top:ground+std::min(over,clear+5.*near/v); bool stands=false;
        g.crash.Walls(g.walls).Near(x,y,std::max(.5*stride,half),[&](int k) {                    // (as wide as its wings are)
            const Block& b=g.walls[size_t(k)];
            if(b.top+house<=top || b.low>std::max(p.z,level)+5.) return;                  // low enough, or it flies under it
            const double dx=b.x-x,dy=b.y-y,big=std::hypot(b.halfX,b.halfY);
            if(std::abs(dy*cy-dx*sy)<half+big && std::abs(dx*cy+dy*sy)<.5*stride+big && b.Away(x+std::clamp(dx*cy+dy*sy,-.5*stride,.5*stride)*cy,y+std::clamp(dx*cy+dy*sy,-.5*stride,.5*stride)*sy)<half) { top=b.top+house; stands=true; }
        });
        // Every palm, oak and lamp stands there on its own trunk.
        g.crash.Posts(x,y,std::max(.5*stride,half),[&](int,const Frail& f) {
            Block b{}; if(!Crash::Upright(f,b) || b.top+house<=top) return;
            const double dx=b.x-x,dy=b.y-y; if(std::abs(dy*cy-dx*sy)<half+b.halfX && std::abs(dx*cy+dy*sy)<.5*stride+2.) { top=b.top+house; stands=true; }
        });
        for(const Ramp& r:Ramps) {                                                        // the big jump before the runway, and those over the water
            const double u=(r.north?y-r.start:x-r.start)*r.dir,w=std::abs((r.north?x:y)-r.y);
            if(u>-stride && u<r.run+stride && w<r.half+half && r.base+r.rise+house>top) { top=r.base+r.rise+house; stands=true; }
        }
        // And what is no wall in the list: the tower of the rig, the lifting bridge, a train on the high line. As high as it takes to get over it.
        if(a<v*6.) {
            const double low=std::max({top-house,level,p.z-9.*a/v}),wide=std::max(half,.5*stride);       // (as low as it can be there by then)
            double hit=-1.e9;
            for(double z=low-2.;z<std::min(p.z,low+9.)+4.;z+=3.) if(g.Obstructed(x,y,z,wide,3.)) hit=z;
            for(int up=0;up<24 && hit>-1.e8;up++) { if(!g.Obstructed(x,y,hit+3.,wide,3.)) break; hit+=3.; }
            if(hit>-1.e8 && hit+4.+house>top) { top=hit+4.+house; stands=true; }
        }
        if(a<v*5.) crest=std::max(crest,top);
        // (Ground that rises between two places is steeper than it looks: counted from the near side of each.)
        const double up=(stands?top:room)-p.z,left_=near/v; need=std::max(need,up/left_);
        // It goes up when the time has come for it, not from the moment it sees a hill in the distance.
        // (Whoever holds the stick down to skim has it go up later, and a little steeper.)
        if(up>0. && left_<(over<5.?1.6+up/10.:2.2+up/6.)) must=true;
        before=a;
    }
}

double Vlucht::Sea(const Game& g) const
{
    const Pose& p=g.Player();
    if(p.z>60. || Terrain(p.x,p.y)>-.2 || Terrain(p.x+.35*p.speed*std::cos(p.yaw),p.y+.35*p.speed*std::sin(p.yaw))>.3) return -1.e9;
    return (Skims(g)-p.z)*2.2;
}

void Vlucht::Stays(const Game& g,double high)
{
    const double under=std::max(0.,Terrain(g.Player().x,g.Player().y));
    rider=int(g.active); wasZ=g.Player().z; chose=true; hold=std::max(high,under+12.); margin=std::clamp(hold-under,Close,Wide); held=0.; scan=0;
}

double Vlucht::Lift(const Game& g,const Control& c,double auto_,double dt)
{
    const Pose& p=g.Player();
    if(rider!=int(g.active) || std::abs(p.z-wasZ)>6.) { rider=int(g.active); chose=false; hold=p.z; held=0.; scan=0; }
    wasZ=p.z;
    const bool light=g.wens.hulp!=speler::Groot,gas=c.go>.25,presses=std::abs(c.up)>.08;
    const double under=std::max(0.,Terrain(p.x,p.y));
    // Pulled up, and kept there, at more than its own top speed: over it goes. Once; he lets go before the next one.
    if(c.up>.9 && p.speed>1.06*g.Ride().drive.top && !looped) { held+=dt; if(held>.7) { wants=looped=true; held=0.; } }
    else if(c.up<.3) { held=0.; looped=false; }
    if(presses) {
        hold=p.z+.35*p.vz;                                              // where it comes to rest when he lets go now
        // Pulling it off the ground is no choice yet: then it goes on up by itself.
        if(c.up<0. || p.z-under>20.) { chose=true; margin=std::clamp(hold-under,Close,Wide); }
    }
    const bool hugs=presses && c.up<0. && light && gas;                  // down with the gas open: as low as it goes, and no lower
    if(--scan<=0) { scan=6; if(hugs) Scan(g,p.z,4.5,3.5); else Scan(g,chose?hold:std::max(p.z,auto_),chose?margin:Wide,4.); }
    double up;
    if(presses) {
        up=c.up*24.;
        if(c.up<0. && !hugs) return up;
        if(hugs) up=std::max({up,(crest-p.z)*1.2,((under>.3?under+4.5:Skims(g))-p.z)*1.6});
    }
    else if(!chose) { up=std::max(p.z,crest)<auto_?std::clamp((std::max(auto_,crest)-p.z)*.65,0.,auto_>150.?32.:15.):0.; }
    else {
        up=std::clamp((hold-p.z)*1.6,-9.,14.);
        if(up<0.) up=std::max(up,std::min(0.,(crest-p.z)*.6));           // not down between two hills, or two houses
    }
    climbs=need>.8 && (climbs || must);
    if(climbs) up=std::max(up,std::min(need*1.12,48.));
    return up;
}

// Can it come down on this one, that way round? `on`: it is on its way there already, and is not given up for a trifle.
bool Vlucht::Fits(const Game& g,int which,bool turned,bool on,double& cost)
{
    const strook::Strip b=Baan(which);
    const Pose& p=g.Player();
    const double long_=std::hypot(b.x1-b.x0,b.y1-b.y0),ux=(b.x1-b.x0)/long_*(turned?-1.:1.),uy=(b.y1-b.y0)/long_*(turned?-1.:1.);
    const double dx=p.x-(turned?b.x1:b.x0),dy=p.y-(turned?b.y1:b.y0),s=dx*ux+dy*uy,o=dy*ux-dx*uy,high=p.z-b.z-.13;
    const double course=std::atan2(uy,ux),off=std::abs(std::remainder(p.yaw-course,Tau_));
    if(high>(on?130.:95.) || high<-3. || s<-1100. || off>(on?1.5:.95)) return false;
    // So much further on the wheels can touch at the earliest: it has to go down, and to get in line.
    // (Once it is on its way the place no longer runs ahead of it: the last metres it simply sinks onto the strip.)
    const double way=std::max({on?6.:50.,high/Slope,std::abs(o)*(on?1.2:1.9)+60.*off}),first=std::max(In,s+way);
    // What stands on the strip (his own little plane does, at the beginning) it flies over, and it comes down behind it.
    double at=first,keep=5.;
    for(int again=0;again<2;again++) for(int i=0;i<VehicleCount;i++) if(i!=Foot && i!=int(g.active)) {
        const Pose& q=g.fleet[size_t(i)]; if(std::abs(q.z-b.z)>4.) continue;
        const double qx=q.x-(turned?b.x1:b.x0),qy=q.y-(turned?b.y1:b.y0),qs=qx*ux+qy*uy;
        if(std::abs(qy*ux-qx*uy)<.5*(g.Ride().width+g.Ride(Vehicle(i)).width)+3. && qs>std::max(s,at-90.) && qs<at+Runs) { at=qs+90.; keep=10.; }
    }
    if(at>long_-(on?(high<6.?20.:45.):Runs) || (!on && std::abs(o)>std::max(b.half,.5*(at-s)))) return false;
    cost=at-s+400.*off;
    left=at-s; out=-s; over=s>0. && std::abs(o)<b.half && keep<6.;
    // In line: towards the middle, and the closer it is the straighter.
    const double aim=course-std::atan(o/std::clamp(.30*left,30.,170.)),turn=std::clamp(1.7*std::remainder(aim-p.yaw,Tau_),-.55,.55);
    const Handling& craft=g.Ride().drive;
    steer=std::clamp(turn/(.89*craft.agility*std::clamp(std::pow(craft.top/std::max(10.,p.speed),.3),.86,1.18)),-.85,.85);
    const double slow=std::min(15.,craft.top*.33);
    speed=std::min(craft.top*.56,std::sqrt(slow*slow+2.*4.*std::max(0.,left-30.)));
    // Down along one line. Far out and low it first flies on level; and before the strip begins it stays above whatever is there.
    const double steep=high/std::max(left,20.);
    lift=left>60. && steep<.09?0.:-std::max(p.speed,10.)*steep;
    if(left<45.) lift=std::min(lift,-.8);
    if(left>90. && high<keep) lift=std::max(lift,(keep-high)*1.3);
    if(s<-20.) {
        if(crest>b.z+7.) lift=std::max(lift,std::min(0.,(crest-p.z)*.6));      // (a row of palms before the strip: not down behind them already)
        if(need>.8 && must) lift=std::max(lift,std::min(need*1.15,40.));
    }
    return true;
}

bool Vlucht::Land(const Game& g,const Control& c,double dt)
{
    rest=std::max(0.,rest-dt);
    if(g.wens.oud || g.wens.hulp==speler::Groot || g.guided || g.roll>0. || g.Floats(Vehicle(g.active))) { strip=-1; return false; }
    if(c.go>.3 || c.up>.2) {
        if(strip>=0) { strip=-1; chose=true; hold=g.Player().z; margin=std::clamp(hold-std::max(0.,Terrain(g.Player().x,g.Player().y)),Close,Wide); }
        if(c.up>.2) rest=2.5;
        return false;
    }
    if(rest>0.) return false;
    double cost=0.;
    if(strip>=0) {
        if(--scan<=0) { scan=6; Scan(g,g.Player().z,7.,4.,out); }
        if(!Fits(g,strip,back,true,cost)) { strip=-1; chose=true; hold=g.Player().z; rest=1.; return false; }
    } else {
        if(--look>0) return false;
        look=12;
        double best=1.e9;
        for(int i=0;i<Many;i++) for(const bool turned:{false,true})
            if((Baan(i).ends&(turned?2:1)) && Fits(g,i,turned,false,cost) && cost<best) { best=cost; strip=i; back=turned; }
        if(strip<0) return false;
        scan=0; Fits(g,strip,back,true,cost);
    }
    if(c.brake>.04 && over) { lift=std::min(lift,-17.); speed=0.; }       // he brakes above the strip: down, now
    if(std::abs(c.steer)>.12) steer=std::clamp(c.steer,-1.,1.);          // he steers: his
    if(c.up<-.2) lift=std::min(lift,-24.);                               // down is quicker down; the air under the wings still lays it on its wheels
    return true;
}
}
