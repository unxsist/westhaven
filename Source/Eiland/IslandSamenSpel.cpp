#include "IslandSamenSpel.h"
#include "IslandSim.h"
#include "IslandKleinIn.h"
#include "IslandTochtKern.h"
#include "IslandWagens.h"
#include <cmath>
#include <cstring>

namespace island
{
namespace samenspel
{
double Hold(double v,double low,double high) { return v<low?low:v>high?high:v; }
// The ground there is what he stands on now: nobody is pushed off a bridge, a quay or a roof, or into the water.
bool Level(const Game& g,double x,double y,double z,double dx,double dy)
{
    for(double far:{1.2,2.6}) if(std::abs(g.Floor(x+dx*far,y+dy*far,z+.4)-g.Floor(x,y,z+.4))>.5) return false;
    return true;
}
}
using namespace samenspel;

// How far behind this ride the camera of its driver hangs (the numbers of Chase::Follow, IslandView.cpp). Whoever rides along sees it
// from there as well: from his own 4.75 m that much further.
static double Behind(int model)
{
    if(model<=0 || model>=ModelCount()) return 6.57;
    const Model& m=ModelAt(model);
    if(const wagen::Lens* perch=m.wagen?wagen::LensFor(m.id):nullptr) return perch->Far();
    const bool hover=m.kind==Kind::Heli,flying=m.kind==Kind::Plane || hover,boat=m.kind==Kind::Boat;
    const double bulk=std::max(m.length/(flying?7.6:boat?7.2:4.9),m.width/(flying?12.5:2.4));
    return Hold(bulk,.82,5.2)*(flying?(hover?14.2:16.8):boat?9.4:m.wheel>.45?7.34:6.57);
}

int Company::Seats(int model)
{
    if(model<=0 || model>=ModelCount()) return 0;
    const Model& m=ModelAt(model);
    // On the back of something small there is room for one; the rest takes three.
    if(m.kind==Kind::Walk) return 0;
    return m.length<3.3 || m.width<1.3?1:samen::MostSeats;
}

void Company::Look(Game& g)
{
    lift=hand=paw=-1;
    if(g.active!=Foot || Busy() || g.space.Busy() || g.Hauled() || g.riding>=0 || g.skydive || g.chute || g.toybox.open) return;
    const Pose& me=g.fleet[Foot];
    double best=1.e9,close=2.1;
    for(int i=0;i<Most;i++) {
        const Friend& f=all[size_t(i)];
        if(!f.here || f.still) continue;
        const double dx=me.x-f.x,dy=me.y-f.y,c=std::cos(f.yaw),s=std::sin(f.yaw);
        if(f.rides) {
            if(f.guests>=Seats(f.model) || std::abs(me.z-f.z)>3.2 || std::hypot(f.vx,f.vy)>9.) continue;
            // From its side, not from its middle: a ferry is long.
            const double away=std::hypot(std::max(0.,std::abs(dx*c+dy*s)-f.length*.5),std::max(0.,std::abs(dy*c-dx*s)-f.width*.5));
            if(away<best && away<(g.swim?5.:3.4)) { best=away; lift=i; }
        } else if(!f.guest && !f.swims && !g.swim && !g.romp.Plays() && std::abs(me.z-f.z)<1.2) {
            const double away=std::hypot(dx,dy);
            if(away<close) { close=away; hand=i; }
        }
    }
    // His own ride is closer: then the button means that one.
    if(lift>=0) if(const Vehicle own=g.Nearby(); own!=Foot && Distance(me,g.fleet[own])-g.Ride(own).length*.5<best-.2) lift=-1;
    // A friend, his dog, his own dog: the button is for the one he looks at. And only where it would do nothing else.
    const auto askew=[&](double x,double y) { return std::abs(std::remainder(std::atan2(y-me.y,x-me.x)-me.yaw,6.283185307179586)); };
    if(g.Nearby()!=Foot || g.nook>=0 || g.spel.Wants(g) || g.dorp.Near(g)!=Dorp::Offer::Nothing || g.werf.Near(g)!=Werf::Offer::Nothing || g.space.AtLift(g) || g.space.AtButton(g) || g.space.AtSuit(g)
       || g.fair.Near(g)!=Park::None || g.fair.treats.Near(g)>=0 || g.dinos.Near(g)!=Dinos::Offer::Nothing || g.pencil.Near(g)>=0 || g.tocht->Wat(g)!=tocht::Aanbod::Niets
       || (g.klein.in && g.words.on && (g.klein.in->samen.houdt>=0 || g.klein.in->samen.Bij(g)>=0))) { hand=-1; return; }      // everything made for two: there the button does that
    double least=hand>=0?askew(all[size_t(hand)].x,all[size_t(hand)].y):9.; if(g.pet.strokable) if(const double a=askew(g.pet.x,g.pet.y); a<least) { least=a; hand=-1; }
    if(std::abs(me.speed)<.9 && pats<=0. && !g.swim && !g.romp.Plays()) for(int i=0;i<Most;i++) {
        const Friend& f=all[size_t(i)]; if(!f.here || !f.dog || std::hypot(f.dogX-me.x,f.dogY-me.y)>1.7 || std::abs(f.dogZ-me.z)>.7) continue;
        if(const double a=askew(f.dogX,f.dogY); a<std::min(least,1.2)) { least=a; hand=-1; paw=i; }
    }
}

bool Company::Use(Game& g)
{
    if(Busy()) {
        if(aboard<.6) return true;
        Out(g); return true;
    }
    // The train goes first, as the words at the button say: getting in and out, the lever and the wheel of the gold.
    bool front=false;
    if(g.rail.aboard>=0 || g.rail.Boardable(g,front)>=0 || g.rail.AtLever(g)>=0 || g.rail.AtWheel(g)) return false;
    if(lift>=0) { asks=lift; return true; }
    if(paw>=0) { patted=paw; pats=2.8; strokes=true; return true; }
    if(hand>=0) { claps=hand; return true; }
    return false;
}

void Company::Sit(Game& g,int who,int place)
{
    if(who<0 || who>=Most || place<1 || g.active!=Foot || g.space.Busy() || g.Hauled() || !all[size_t(who)].here) { leaves=true; return; }
    if(g.toybox.open) g.toybox.Shut(g);
    host=who; seat=place; aboard=0.; hop=0.;
    g.airborne=g.skydive=g.chute=g.swim=false;
    g.sound=Cue::Aboard;
}

void Company::Out(Game& g)
{
    if(!Busy()) return;
    const Friend f=all[size_t(host)];
    host=-1; seat=0; aboard=0.; leaves=true;
    Pose& me=g.fleet[Foot];
    const double c=std::cos(f.yaw),s=std::sin(f.yaw);
    me.pitch=me.bank=0.; me.speed=0.; me.vz=0.; me.yaw=f.yaw;
    const double floor=g.Floor(me.x,me.y,me.z+.5), high=me.z-std::max(floor,0.);
    if(f.aloft && high>4.) {
        // Out of a plane or a balloon: the parachute, and where it is high first a while without.
        g.airborne=true; me.z-=1.6; me.speed=Hold(std::hypot(f.vx,f.vy),0.,14.);
        if(high>45.) g.skydive=true; else g.chute=true;
        return;
    }
    // Beside the door, on the side where there is room: his own first.
    for(double far:{f.width*.5+.8,f.width*.5+1.8,f.length*.5+1.2}) for(double side:{1.,-1.}) for(double along:{0.,-1.5,1.5}) {
        const bool behind=far>f.width*.5+1.9;
        const double a=behind?-far*side:along,b=behind?along:far*side;
        const double x=f.x+a*c-b*s,y=f.y+a*s+b*c,z=g.Floor(x,y,f.z+1.);
        if(std::abs(z-f.z)>1.6 || g.Obstructed(x,y,z,.4)) continue;
        me.x=x; me.y=y; me.z=z; return;
    }
    me.z=std::max(me.z,floor);
}

// The ride of his friend went off. Both of them go up, side by side, and nothing happens to either.
void Company::Flung(Game& g)
{
    const Friend f=all[size_t(host)];
    again=host; since=0.; thrown=true; host=-1; seat=0; aboard=parted=0.; leaves=true;
    const double c=std::cos(f.yaw),s=std::sin(f.yaw),z=std::max(f.z,0.)+1.;
    Pose& me=g.fleet[Foot]; me.x=f.x; me.y=f.y;
    for(double side:{2.4,-2.4}) if(!g.Obstructed(f.x-s*side,f.y+c*side,z,.6,40.)) { me.x=f.x-s*side; me.y=f.y+c*side; break; }
    me.z=z; me.yaw=f.yaw; me.pitch=me.bank=0.; me.vz=std::max(20.,f.vz); me.speed=Hold(std::hypot(f.vx,f.vy),4.,12.);
    g.airborne=true; g.skydive=g.chute=g.swim=false; g.airTime=0.; g.hold=me.z;
    g.toast=Toast::Boom; g.toastValue=0; g.toastTime=3.4;
}

void Company::Give(Game& g,int who,int place)
{
    if(g.active==Foot || Busy() || who<0 || who>=Most || place<1) return;
    const Vehicle mine=g.active; const Pose at=g.Player();
    g.SetActiveForTest(Foot);
    // It drives on in the hands of his friend. His own one goes back to where it lives.
    if(mine==Garage) g.present[Garage]=false; else g.Return(mine);
    host=who; seat=place; aboard=.7; hop=0.;
    Friend& f=all[size_t(who)]; f.here=true; f.x=at.x; f.y=at.y; f.z=at.z; f.yaw=at.yaw;
    Pose& me=g.fleet[Foot]; me=at; me.z+=.5; me.pitch=me.bank=me.speed=me.vz=0.;
    g.airborne=g.skydive=g.chute=g.swim=false;
}

void Company::Take(Game& g,int model,uint32_t paint,const Pose& at,bool aloft)
{
    if(model<=0 || model>=ModelCount()) return;
    const int was=host;
    host=-1; seat=0; aboard=0.; leaves=false;
    g.airborne=g.skydive=g.chute=g.swim=false;
    g.model[Garage]=model; g.present[Garage]=true; g.paint[Garage]=int(paint); g.crash.condition[Garage]=1.;
    g.fleet[Garage]=at; g.fleet[Garage].pitch=0.; g.fleet[Garage].bank=0.;
    g.SetActiveForTest(Garage);
    g.fleet[Garage]=at; g.airborne=aloft; if(aloft) g.hold=at.z;
    if(was>=0) { all[size_t(was)].solid=0.; all[size_t(was)].rides=false; all[size_t(was)].guest=true; }
}

// Two that touch: on the ground, on the water, in the air. Only he is moved, and each does the half of it in his own game.
void Company::Meet(Game& g,double dt)
{
    if(Busy() || g.space.Busy() || g.Hauled() || g.riding>=0) { for(Friend& f:all) { f.held=0.; } return; }
    Pose& me=g.fleet[g.active];
    const bool foot=g.active==Foot;
    const Model& mine=g.Ride();
    if(hop>0.) {
        // Out of the way of a car. Never over an edge, never into a wall.
        hop-=dt;
        const double x=me.x+hopX*dt,y=me.y+hopY*dt;
        if(foot && !g.Obstructed(x,y,me.z+.05,.35) && Level(g,me.x,me.y,me.z,hopX*.2,hopY*.2)) { me.x=x; me.y=y; }
    }
    for(int i=0;i<Most;i++) {
        Friend& f=all[size_t(i)];
        if(!f.here || f.guest) continue;
        const double wide=foot?.3:mine.width*.5,longest=foot?.3:mine.length*.5;
        const double tall=foot?1.3:1.6;
        const double dx=me.x-f.x,dy=me.y-f.y;
        const double reach=std::hypot(longest,wide)+std::hypot(f.length,f.width)*.5+2.;
        bool touches=false; Contact hit{}; Body2 a,b;
        if(dx*dx+dy*dy<reach*reach && me.z<f.z+f.high && f.z<me.z+tall) {
            a.x=me.x; a.y=me.y; a.z=me.z; a.yaw=me.yaw; a.halfL=longest; a.halfW=wide; a.mass=1.;
            b.x=f.x; b.y=f.y; b.z=f.z; b.yaw=f.yaw; b.halfL=f.length*.5; b.halfW=f.width*.5; b.mass=1.;
            const double way=me.yaw-(foot?0.:g.motion.slip);
            a.vx=me.speed*std::cos(way)+(foot?0.:g.crash.kickX); a.vy=me.speed*std::sin(way)+(foot?0.:g.crash.kickY); b.vx=f.vx; b.vy=f.vy;
            // A car that comes at him: he jumps aside before it is there, to the side where he already is.
            const double pace=std::hypot(f.vx,f.vy);
            if(foot && f.rides && !f.aloft && pace>2.5 && hop<=0. && f.solid>.5 && !g.swim) {
                const double ux=f.vx/pace,uy=f.vy/pace,ahead=dx*ux+dy*uy,beside=dy*ux-dx*uy;
                if(ahead>-1. && ahead<f.length*.5+1.+pace*.35 && std::abs(beside)<f.width*.5+.55) {
                    double side=beside<0.?-1.:1.;
                    if(!Level(g,me.x,me.y,me.z,-uy*side,ux*side) || g.Obstructed(me.x-uy*side*1.2,me.y+ux*side*1.2,me.z+.05,.35)) side=-side;
                    hopX=-uy*side*5.6; hopY=ux*side*5.6; hop=.42; leaps++;
                    if(!g.airborne) { me.vz=2.9; g.airborne=true; }
                }
            }
            touches=Touching(a,b,hit);
        }
        if(touches) { f.held+=dt; f.free=0.; } else { f.free+=dt; if(f.free>.7) f.held=std::max(0.,f.held-dt*.7); }
        // Whoever stands still in a menu is air at once, and after a second of pushing so is everybody.
        const bool air=f.held>1. || f.still || hop>0.;
        f.solid=Hold(f.solid+(air?-dt*4.:f.free>.7?dt*2.5:0.),0.,1.);
        if(!touches || f.solid<=0.) continue;
        const double nx=-hit.nx,ny=-hit.ny;                       // away from the friend
        const double off=std::min(hit.depth*.5,(foot?2.2:3.4)*dt)*f.solid;
        if(Level(g,me.x,me.y,me.z,nx,ny) || g.Aloft()) {
            const double x=me.x+nx*off,y=me.y+ny*off;
            if(!g.Obstructed(x,y,me.z+.1,foot?.3:wide*.7)) { me.x=x; me.y=y; }
        }
        if(foot) continue;
        const double into=-((a.vx-b.vx)*nx+(a.vy-b.vy)*ny);
        if(into<=.2) continue;
        // Half of it each, and it stays a push: rubber bumpers, whatever the speed.
        const double give=Hold(into*.62,0.,5.5)*f.solid;
        if(Level(g,me.x,me.y,me.z,nx,ny) && !g.Aloft()) {
            g.crash.kickX=Hold(g.crash.kickX+nx*give*.8,-6.,6.); g.crash.kickY=Hold(g.crash.kickY+ny*give*.8,-6.,6.);
        }
        const double cx=std::cos(me.yaw),sy=std::sin(me.yaw),front=nx*cx+ny*sy;
        me.speed=std::max(0.,std::abs(me.speed)-give*std::abs(front)*.35)*(me.speed<0.?-1.:1.);
        if(into>1.4) { f.held+=.3; knocks++; knock=into; knockX=(me.x+f.x)*.5; knockY=(me.y+f.y)*.5; }
    }
}

double Company::Near(double x,double y,double z,int but) const
{
    double least=1.e9;
    for(int i=0;i<Most;i++) if(const Friend& f=all[size_t(i)]; i!=but && f.here && !f.guest) least=std::min(least,std::hypot(x-f.x,y-f.y,z-f.z)-(f.rides?f.length*.5:0.));
    return least;
}
int Company::Balls(const Game& g,samen::Thing* out,int most)
{
    int n=0;
    const Pose& me=g.Player();
    const double own=g.active==Foot?0.:g.Ride().length*.5;
    for(size_t i=0;i<g.props.size() && n<most;i++) {
        const Prop& p=g.props[i];
        if(p.kind!=Toy::Football || !p.awake || p.mine || p.gone || p.body<0 || i>65535u) continue;
        const double far=std::hypot(p.x-me.x,p.y-me.y,p.z-me.z)-own;
        if(far>90. || Near(p.x,p.y,p.z)<far) continue;
        const body::Body& b=g.bodies.bodies[size_t(p.body)];
        samen::Thing& t=out[n++];
        t.id=uint16_t(i); t.x=b.x.x; t.y=b.x.y; t.z=b.x.z; t.vx=b.v.x; t.vy=b.v.y; t.vz=b.v.z; t.q={b.q.x,b.q.y,b.q.z,b.q.w};
    }
    return n;
}
void Company::Roll(Game& g,int who,const samen::Thing& t,double dt)
{
    if(size_t(t.id)>=g.props.size() || who<0 || who>=Most) return;
    Prop& p=g.props[t.id];
    if(p.kind!=Toy::Football || p.mine || p.gone || p.body<0) return;
    const Pose& me=g.Player();
    const Friend& f=all[size_t(who)];
    const double his=std::hypot(t.x-f.x,t.y-f.y,t.z-f.z)-(f.rides?f.length*.5:0.), own=std::hypot(p.x-me.x,p.y-me.y,p.z-me.z)-(g.active==Foot?0.:g.Ride().length*.5);
    if(own<his-.3) return;                         // it is at his own feet: from here on it is his
    body::Body& b=g.bodies.bodies[size_t(p.body)];
    if(!b.awake) g.bodies.Wake(p.body);
    const body::Vec to{t.x-b.x.x,t.y-b.x.y,t.z-b.x.z};
    const double off=std::hypot(to.x,to.y,to.z);
    if(off>6.) { b.x={t.x,t.y,t.z}; b.v={t.vx,t.vy,t.vz}; g.bodies.Moved(p.body); }
    else {
        // Drawn there within a tenth of a second, so that it rolls and never jumps.
        const double k=std::min(1.,dt*30.);
        b.v={b.v.x+(t.vx+to.x*9.-b.v.x)*k,b.v.y+(t.vy+to.y*9.-b.v.y)*k,b.v.z+(t.vz+to.z*9.-b.v.z)*k};
    }
    b.touched=true; p.rest=0.;
}
int Company::InLift(const Chute& r,double& z) const
{
    if(!r.lift || r.line.size()<2) return -1;
    const Waypoint &a=r.line.front(),&b=r.line.back(); const double low=std::min(a.z,b.z),high=std::max(a.z,b.z);
    for(int i=0;i<Most;i++) {
        const Friend& f=all[size_t(i)]; if(!f.here || f.rides || f.guest || f.z<low-.5 || f.z>high+.5) continue;
        const double k=high>low?std::clamp((f.z-a.z)/(b.z-a.z),0.,1.):0.; if(std::hypot(f.x-a.x-(b.x-a.x)*k,f.y-a.y-(b.y-a.y)*k)<1.2) { z=f.z; return i; }
    }
    return -1;
}

bool Company::Waits(const Game& g,const Chute& r,double dt)
{
    const Pose& p=g.Player(); double z=0.; if(waited>4.) return false;
    if(InLift(r,z)>=0 && std::abs(z-p.z)<.8) return false;                       // he is in: off we go
    for(const Friend& f:all) {
        if(!f.here || f.rides || f.guest || f.still || std::abs(f.z-p.z)>1.6) continue;
        const double dx=p.x-f.x,dy=p.y-f.y,far=std::hypot(dx,dy),comes=(dx*f.vx+dy*f.vy)/std::max(.1,far);
        if(far<2.6 || (far<8. && comes>.6)) { waited+=dt; return true; }
    }
    return false;
}

void Company::Even(Game& g,const Chute& r,double dt)
{
    const Pose& p=g.Player(); double z=0.; const int who=InLift(r,z); const bool with=who>=0 && std::abs(z-p.z)<3.;
    const double to=with?(g.words.me<who?-.4:.4):0.; aside+=std::clamp(to-aside,-dt*1.2,dt*1.2);
    // The lower number has the button, the other one goes along with him.
    if(!with || who>g.words.me || g.ridden<.02) return;
    const double up=(g.rideBack?-1.:1.)*(r.line.back().z>r.line.front().z?1.:-1.), gap=(z+all[size_t(who)].vz*g.words.Behind(who)-p.z)*up;
    g.ridden=std::max(.02,g.ridden+std::clamp(gap,-1.,1.)*std::min(1.,dt*3.));
}

int Company::Struck(double x,double y,double z,int from) const
{
    for(int i=0;i<Most;i++) if(const Friend& f=all[size_t(i)]; i!=from && f.here && !f.rides && !f.guest && z>f.z-.2 && z<f.z+1.6 && std::hypot(x-f.x,y-f.y)<.75) return i;
    return -1;
}

void Company::Step(Game& g,const Control&,double dt)
{
    if(thrown) {
        Pose& me=g.fleet[Foot];
        if(!g.airborne || g.active!=Foot || g.chute || g.skydive) thrown=false;
        else if(me.vz<0.) { thrown=false; if(me.z-std::max(0.,g.Floor(me.x,me.y,me.z))>110.) g.skydive=true; else { g.chute=true; g.sound=Cue::Chute; } }
    }
    if(again>=0) {
        since+=dt; const Friend& f=all[size_t(again)]; const Pose& me=g.fleet[Foot];
        if(!f.here || since>40. || g.active!=Foot || Busy()) again=-1;
        else if(f.rides && f.model>0 && ModelAt(f.model).kind==Kind::Boat && g.Swimming() && std::hypot(f.x-me.x,f.y-me.y)<45.) { asks=again; again=-1; }
    }
    if(Alone()) { if(Busy()) Out(g); lift=hand=-1; return; }
    if(Busy()) {
        const Friend& f=all[size_t(host)];
        // The friend got out himself, or went away: then he stands there too.
        // Just after they changed places his friend is still on foot in what is told of him.
        // Did it go off under them, then that friend flies straight up; the first word of it does not say so yet, and is waited for.
        if(f.here && !f.rides && aboard>2. && g.active==Foot && f.aloft && parted<.35) {
            parted+=dt; if(f.vz>8.) { Flung(g); return; }
        } else if(!f.here || (!f.rides && aboard>2.) || g.active!=Foot) { parted=0.; Out(g); return; }
        else parted=0.;
        aboard+=dt;
        Pose& me=g.fleet[Foot];
        me.x=f.x; me.y=f.y; me.z=f.z+.5; me.yaw=f.yaw; me.pitch=me.bank=0.; me.vz=0.;
        me.speed=0.;
        g.airborne=g.skydive=g.chute=g.swim=false; g.airTime=0.;
        g.framing.range=std::max(g.framing.range,Behind(f.model)-4.75);
        g.framing.pitch=std::max(g.framing.pitch,.02);
        return;
    }
    if(pats>0.) {
        // Down by the dog of his friend, his face to it, until it is enough or he walks on.
        Pose& me=g.fleet[Foot]; const double was=pats; pats-=dt; const bool there=patted>=0 && patted<Most && all[size_t(patted)].here && all[size_t(patted)].dog;
        if(!there || g.active!=Foot || g.airborne || std::abs(me.speed)>.5) pats=0.;
        else { const Friend& f=all[size_t(patted)]; me.yaw+=std::clamp(std::remainder(std::atan2(f.dogY-me.y,f.dogX-me.x)-me.yaw,6.283185307179586),-dt*5.,dt*5.); if(int(was/.42)!=int(pats/.42)) ++hearts; }
    }
    Look(g);
    Meet(g,dt);
}
}
