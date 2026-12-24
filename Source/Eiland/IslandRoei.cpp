// SPUTTER, the dragon boat, and the bells of Vader Jacob: see IslandRoei.h.
#include "IslandSim.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace
{
constexpr double PI_=3.141592653589793;
double Soft(double k) { k=std::clamp(k,0.,1.); return k*k*(3.-2.*k); }
double Round_(double a) { return std::remainder(a,2.*PI_); }
static_assert(Roei::HomeX<PierX-7. && Roei::HomeX>PierX-8.);
// Vader Jacob: do re mi do, mi fa sol, sol la sol fa mi do, do sol do, every line twice. Semitones above the low do (the sol below it is -5), and how long.
struct Tone { int high; double long_; };
constexpr Tone Song[Roei::Notes]={{0,1.},{2,1.},{4,1.},{0,1.},{0,1.},{2,1.},{4,1.},{0,1.},{4,1.},{5,1.},{7,2.},{4,1.},{5,1.},{7,2.},
    {7,.75},{9,.25},{7,.75},{5,.25},{4,1.},{0,1.},{7,.75},{9,.25},{7,.75},{5,.25},{4,1.},{0,1.},{0,1.},{-5,1.},{0,2.},{0,1.},{-5,1.},{0,2.}};
}

int Roei::Pitch(int i) { return Song[std::clamp(i,0,Notes-1)].high; }
double Roei::Beat(int i) { double b=0.; for(int k=0;k<i && k<Notes;k++) b+=Song[k].long_; return b; }
double Roei::Angle(int i) { return Round_(-.95+Beat(i)/32.*2.*PI_); }                       // it begins where he comes from, and goes round with the sun
Roei::V Roei::Buoy(int i) { const double a=Angle(i); return {RingX+RingR*std::cos(a),RingY+RingR*std::sin(a),Water}; }

Roei::V Roei::Point(const Body& b,double x,double y,double z)
{
    const double cy=std::cos(b.yaw),sy=std::sin(b.yaw),cp=std::cos(b.pitch),sp=std::sin(b.pitch),cr=std::cos(b.roll),sr=std::sin(b.roll);
    // The axes of the engine's own turn: ahead, to the right, up.
    const double rx=sr*sp*cy-cr*sy,ry=sr*sp*sy+cr*cy,rz=-sr*cp,ux=-(cr*sp*cy+sr*sy),uy=cy*sr-cr*sp*sy,uz=cr*cp;
    return {b.at.x+x*cp*cy+y*rx+z*ux,b.at.y+x*cp*sy+y*ry+z*uy,b.at.z+x*sp+y*rz+z*uz};
}
double Roei::Leaps() const { return hop<1.15?std::sin(PI_*hop/1.15):0.; }
Roei::Body Roei::Now() const
{
    Body b=boat; const double up=Leaps(),swing=std::sin(phase*2.*PI_);
    b.at.z+=.95*up+.035*std::sin(since*1.3)+.03*swing*std::min(1.,std::abs(v)/4.); b.pitch=.020*std::sin(since*1.1+.6)+.018*swing*std::min(1.,std::abs(v)/4.)+(hop<1.15?.20*std::cos(PI_*hop/1.15):0.);
    b.roll=std::clamp(turn*v*.030,-.16,.16)+.022*std::sin(since*.9)+(bump<.8?.08*std::sin(bump*17.)*std::exp(-4.*bump):0.);
    if(dive>=0.) { const double k=dive<2.?Soft(dive/2.):Soft((4.-dive)/2.); b.at.z-=4.6*k; b.pitch+=(dive<2.?-.42:.36)*std::sin(PI_*std::clamp(dive<2.?dive/2.:(dive-2.)/2.,0.,1.)); }
    return b;
}

void Roei::Stand(Game& g)
{
    // A bell buoy is something to bump into, softly; and at the pier there is a board with a bell.
    for(int i=0;i<Notes;i++) { const V b=Buoy(i); g.walls.push_back({b.x,b.y,.34,.34,1.35,-.8}); }
    g.walls.push_back({PierX-4.55,HomeY+4.3,.10,.74,Vangst::Deck+2.05,Vangst::Deck-.3});
}

bool Roei::Free(const Game& g,double x,double y,double yaw) const
{
    struct Aside { bool& on; Aside(bool& b):on(b) { on=true; } ~Aside() { on=false; } } aside_(itself);
    const double c=std::cos(yaw),s=std::sin(yaw);
    for(double u:{Bow-.8,2.4,0.,-2.4,-Bow+.8}) {
        const double px=x+c*u,py=y+s*u; if(Terrain(px,py)>-.75 || g.Obstructed(px,py,.05,.80,1.1)) return false;
        for(int i=1;i<VehicleCount;i++) if(g.present[size_t(i)] && i!=int(g.active) && g.KindOf(Vehicle(i))==Kind::Boat) { const Pose& o=g.fleet[size_t(i)]; const double dx=px-o.x,dy=py-o.y; if(std::abs(dx)>16. || std::abs(dy)>16.) continue;
            const Model& m=g.Ride(Vehicle(i)); const double cs=std::cos(o.yaw),sn=std::sin(o.yaw),f=std::abs(dx*cs+dy*sn),q=std::abs(dy*cs-dx*sn); if(f<m.length*.5+.7 && q<m.width*.5+.8) return false; }
    }
    return true;
}

// ------------------------------------------------------------------ getting in and out
bool Roei::Near(const Game& g) const
{
    if(g.active!=Foot || g.airborne || dive>=0. || (Other(0) && Other(1)) || std::abs(v)>3.) return false;
    const Pose& p=g.fleet[size_t(Foot)]; if(p.z>6.5) return false;
    const double c=std::cos(boat.yaw),s=std::sin(boat.yaw),dx=p.x-boat.at.x,dy=p.y-boat.at.y,u=std::max(0.,std::abs(dx*c+dy*s)-Bow*.7),q=std::abs(dy*c-dx*s);
    return std::hypot(u,q)<(g.Swimming()?2.6:4.4);
}
bool Roei::Use(Game& g,Werf& w)
{
    if(!Near(g)) return false;
    place=Other(0)?1:0; idle=0.; pulled=theirs=99.; jumped=true; w.told.push_back({Sitting,(g.words.me&7)|1<<4|place<<3,0.,0.,0.,0.}); Tell(Say::Aboard,Sits(boat,place),1.,place); return true;
}
void Roei::Leave(const Game& g,Pose& p) const
{
    // The nearest planks or stones within a step; otherwise he lets himself slide into the water beside it.
    const V s=Sits(boat,place); double best=5.2; V to; bool dry=false;
    for(int i=0;i<40;i++) for(double r:{1.9,2.6,3.4,4.3,5.}) {
        const double a=2.*PI_*i/40.,x=s.x+r*std::cos(a),y=s.y+r*std::sin(a),z=g.Floor(x,y,5.2); if(r>=best || z<.35 || z>5. || g.Obstructed(x,y,z,.34)) continue;
        if(Solid(x,y,z,.3,1.6)) continue;
        best=r; to={x,y,z}; dry=true;
    }
    if(!dry) { to=Point(boat,-3.05,place?-2.1:2.1,0.); to.z=-.3; for(double q:{2.1,-2.1}) { const V o=Point(boat,-3.05,place?-q:q,0.); if(!g.Obstructed(o.x,o.y,-.3,.34)) { to=o; to.z=-.3; break; } } }
    p.x=to.x; p.y=to.y; p.z=to.z; p.yaw=std::atan2(to.y-s.y,to.x-s.x); p.vz=0.; p.speed=0.;
}
bool Roei::Solid(double x,double y,double z,double radius,double tall) const
{
    if(itself || dive>=0. || z>1.0 || z+tall<-.35 || std::abs(x-boat.at.x)>8. || std::abs(y-boat.at.y)>8.) return false;
    const double c=std::cos(boat.yaw),s=std::sin(boat.yaw),dx=x-boat.at.x,dy=y-boat.at.y,u=std::abs(dx*c+dy*s),q=std::abs(dy*c-dx*s); if(u>Bow+radius) return false;
    return q<Half*std::sqrt(std::max(0.,1.-u*u/((Bow+.5)*(Bow+.5))))+radius;
}

// ------------------------------------------------------------------ together
void Roei::Together(const V& at)
{
    if(paired<.7 || std::abs(pulled-theirs)>.5 || std::max(pulled,theirs)>.6) return;
    paired=0.; hop=0.; ++doubles; v=std::min(17.,std::max(v,2.)+6.2); Tell(Say::Double,at,1.,doubles);
}
void Roei::Hear(int kind,int which,double a,double b,double c,double d,double clock)
{
    if(!std::isfinite(a+b+c+d)) return;
    const int who=which&7;
    if(kind==Sails) {
        if(std::abs(a)>9000. || std::abs(b)>9000.) return;
        aim={{a,b,Water},Round_(c),0.,0.}; aside=0.; v=std::clamp(d,-4.,18.); aim.at.x+=std::cos(aim.yaw)*v*.09; aim.at.y+=std::sin(aim.yaw)*v*.09; fresh=true; idle=0.; dive=-1.;
    } else if(kind==Sitting) {
        const bool in=(which&16)!=0; mates[size_t(who)]=in?int8_t((which>>3)&1):int8_t(-1); if(in) { idle=0.; dive=-1.; } theirSteer=0.; Tell(in?Say::Aboard:Say::Out,Sits(boat,which>>3&1),.7,which>>3&1);
    } else if(kind==Pulls) {
        theirSteer=std::clamp(b,-1.,1.); if(a>0. && std::abs(clock-a)<3.) { theirs=std::max(0.,clock-a); Tell(Say::Pull,Sits(boat,mates[size_t(who)]==1),.8,1); }
    }
}

// ------------------------------------------------------------------ the bells
void Roei::Bells(Game& g,double dt)
{
    for(double& r:rang) r+=dt;
    song+=dt;
    const auto Goes=[&](size_t who,double x,double y,double z,bool on) {
        Track& t=tracks[who]; const double dx=x-RingX,dy=y-RingY,r=std::hypot(dx,dy),a=std::atan2(dy,dx); const bool close=on && z<3.2 && std::abs(r-RingR)<9.5;
        if(close && t.near && std::hypot(x-t.x,y-t.y)<6.) {
            const double from=t.angle,way=Round_(a-from); if(std::abs(way)>1e-9) for(int i=0;i<Notes;i++) {
                const double off=Round_(Angle(i)-from); if((way>0.?off>0. && off<=way:off<0. && off>=way) && rang[size_t(i)]>.25) {
                    rang[size_t(i)]=0.; Tell(Say::Bell,Buoy(i),1.,i); heard|=1u<<i;
                    if(heard==0xffffffffu) { heard=0u; ++rounds; song=0.; Tell(Say::Song,{RingX,RingY,Water},1.,rounds); }
                }
            }
        }
        t.angle=a; t.near=close; t.x=x; t.y=y;
    };
    const Pose& p=g.Player(); const bool aboard=g.werf.on==Werf::Draak;
    Goes(9,boat.at.x,boat.at.y,0.,dive<0. && std::abs(v)>.2); Goes(8,p.x,p.y,p.z,!aboard);
    for(size_t i=0;i<8;i++) { const bool on=i<g.werf.others.size(); const auto o=on?g.werf.others[i]:Werf::V{}; Goes(i,o.x,o.y,o.z,on && std::hypot(o.x-boat.at.x,o.y-boat.at.y)>6.); }
}

// ------------------------------------------------------------------ every step
void Roei::Step(Game& g,Werf& w,const Control& c,double dt)
{
    since+=dt; hop+=dt; bump+=dt; pulled+=dt; theirs+=dt; paired+=dt;
    if(!w.outside) mates.fill(-1); else if(g.words.on) for(int k=0;k<8;k++) if(!(g.words.who>>k&1)) mates[size_t(k)]=-1;      // whoever left the game does not sit here any more
    const Pose& he=g.Player(); const bool aboard=w.on==Werf::Draak; const double far=std::hypot(he.x-boat.at.x,he.y-boat.at.y);
    // Both sat down on the same place in the same moment: the one with the higher number moves up.
    if(aboard) for(int k=0;k<8;k++) if(mates[size_t(k)]==place && int(g.words.me&7)>k && !Other(1-place)) { place=1-place; w.told.push_back({Sitting,(g.words.me&7)|1<<4|place<<3,0.,0.,0.,0.}); break; }
    if(std::hypot(he.x-RingX,he.y-RingY)<900. || aboard) Bells(g,dt);
    const bool steers=aboard && (place==0 || !Other(0)),company_=aboard && Mates(); idle=aboard || Mates()?0.:idle+dt;

    // ---- Nobody in it any more: it takes a breath, dives, and comes up at its own place.
    const double away=std::hypot(boat.at.x-HomeX,boat.at.y-HomeY);
    if(dive>=0.) {
        const double was=dive; dive+=dt; v=0.; turn=0.;
        if(was<2. && dive>=2.) { boat=Body{{HomeX,HomeY,Water},HomeYaw,0.,0.}; Tell(Say::Up,boat.at); }
        if(dive>=4.) dive=-1.;
        return;
    }
    if(idle>0. && away>1.5) {
        if(far>420.) { boat=Body{{HomeX,HomeY,Water},HomeYaw,0.,0.}; v=turn=0.; }
        else if(idle>14.) { dive=0.; Tell(Say::Dive,boat.at); return; }
    }

    // ---- His own paddle.
    const double go=aboard?std::clamp(c.go-c.brake,-1.,1.):0.,steer=aboard?std::clamp(c.steer,-1.,1.):0.;
    if(aboard && c.jump && !jumped && pulled>.38) {
        pulled=0.; ++pulls; Tell(Say::Pull,Sits(boat,place),1.,0); if(w.outside) w.told.push_back({Pulls,g.words.me&7,w.clock,steer,0.,0.});
        if(steers) { const bool third=pulls%3==0; v=std::min(10.5,std::max(v,0.)+(third?3.6:2.3)); if(third && !company_) { hop=std::min(hop,1.15)<1.15?hop:.35; Tell(Say::Hup,boat.at,1.,pulls/3); } }
    }
    jumped=aboard && c.jump;
    if(aboard && !steers && w.outside && (steerWait-=dt)<=0. && std::abs(steer-steerSaid)>.05) { steerWait=.12; steerSaid=steer; w.told.push_back({Pulls,g.words.me&7,-1.,steer,0.,0.}); }
    if(aboard && company_) Together(boat.at);

    if(steers || !Mates()) {
        // The one in front of the rudder says where it is.
        double both=std::clamp(steer+(company_?theirSteer:0.),-1.,1.);
        if(std::abs(both)<.05 && v>1.) {
            // Along the bells it follows the ring by itself: whoever only rows plays the whole song. One touch of the rudder and it goes where he wants.
            const double rx=boat.at.x-RingX,ry=boat.at.y-RingY,r=std::hypot(rx,ry),a=std::atan2(ry,rx),round=std::cos(boat.yaw-a-PI_*.5)>0.?1.:-1.;
            const double off=Round_(a+round*(PI_*.5+std::clamp((r-RingR-3.2)*.14,-.6,.6))-boat.yaw); if(std::abs(r-RingR)<8.5 && std::abs(off)<.75) both=std::clamp(off*2.6,-.85,.85);
        }
        const double want=go>0.?go*(company_?6.4:5.4):go*2.1;
        v+=(want-v)*(1.-std::exp(-dt*(std::abs(want)>std::abs(v) && want*v>=0.?.95:go<0.?1.3:aboard?.36:2.6)));
        const double round=both*(.34+.30*std::min(1.,std::abs(v)/6.))*(v<-.3?-1.:1.); turn+=(round-turn)*(1.-std::exp(-3.2*dt));
        if(steers || std::abs(v)>.02) {
            const bool was=Free(g,boat.at.x,boat.at.y,boat.yaw); const double yaw=Round_(boat.yaw+turn*dt); if(!was || Free(g,boat.at.x,boat.at.y,yaw)) boat.yaw=yaw; else turn=0.;
            const double way=boat.yaw+(v<0.?PI_:0.),step=std::abs(v)*dt; bool went=step<1e-6;
            for(double off:{0.,.3,-.3,.7,-.7,1.15,-1.15}) {
                if(went) break;
                const double x=boat.at.x+std::cos(way+off)*step*std::cos(off),y=boat.at.y+std::sin(way+off)*step*std::cos(off); if(was && !Free(g,x,y,boat.yaw)) continue;
                boat.at.x=x; boat.at.y=y; went=true; if(off!=0.) { v*=std::exp(-dt*2.2*std::abs(off)); const double to=Round_(boat.yaw+(off>0.?.9:-.9)*dt*(v<0.?-1.:1.)); if(Free(g,x,y,to)) boat.yaw=to; }
            }
            if(!went) { if(std::abs(v)>1.2 && bump>.8) { bump=0.; Tell(Say::Bump,Point(boat,v>0.?Bow:-Bow,0.,.3),std::min(1.,std::abs(v)/8.)); } v*=-.28; }
        }
        if(steers && w.outside && (send-=dt)<=0.) { send=.1; w.told.push_back({Sails,g.words.me&7,boat.at.x,boat.at.y,boat.yaw,v}); }
    } else {
        // Somebody else steers: softly after where it is there.
        if(fresh) { fresh=false; if(std::hypot(aim.at.x-boat.at.x,aim.at.y-boat.at.y)>14.) boat=aim; }
        const double k=1.-std::exp(-6.*dt); aside+=dt; const double on=aside<.5?1.:0.; aim.at.x+=std::cos(aim.yaw)*v*dt*on; aim.at.y+=std::sin(aim.yaw)*v*dt*on;
        boat.at.x+=std::cos(boat.yaw)*v*dt*on; boat.at.y+=std::sin(boat.yaw)*v*dt*on;               // it runs along by itself, and only the difference is made up softly
        const double gap=Round_(aim.yaw-boat.yaw); boat.at.x+=(aim.at.x-boat.at.x)*k; boat.at.y+=(aim.at.y-boat.at.y)*k; boat.yaw=Round_(boat.yaw+gap*k); turn+=(std::clamp(gap*6.,-.7,.7)-turn)*(1.-std::exp(-4.*dt));
    }
    boat.at.z=Water; phase+=dt*(std::abs(v)>.25?(.42+.075*std::abs(v))*(v<0.?-1.:1.):0.);
}
}
