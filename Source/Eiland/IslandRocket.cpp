#include "IslandSim.h"
#include "IslandRuimte.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
namespace {
constexpr double Pi=3.141592653589793;
double Smooth(double t) { t=std::clamp(t,0.,1.); return t*t*(3.-2.*t); }
double Mix(double a,double b,double t) { return a+(b-a)*t; }
double Near0(double from,double to,double step) { return from<to?std::min(to,from+step):std::max(to,from-step); }
// A curve through points with a time, a place and a speed each: it never jerks.
struct Knot { double t,at,v; };
template<size_t N> double Curve(const Knot (&k)[N],double t)
{
    if(t<=k[0].t) return k[0].at;
    if(t>=k[N-1].t) return k[N-1].at;
    size_t i=1; while(t>k[i].t) ++i;
    const Knot &a=k[i-1],&b=k[i]; const double h=b.t-a.t,u=(t-a.t)/h,uu=u*u,uuu=uu*u;
    return (2.*uuu-3.*uu+1.)*a.at+(uuu-2.*uu+u)*h*a.v+(-2.*uuu+3.*uu)*b.at+(uuu-uu)*h*b.v;
}
const Spot3* Nearest(const Game& g,const char* id)
{
    if(g.nook<0 || g.nook>=int(g.spots.size())) return nullptr;
    const Spot3& s=g.spots[g.nook];
    return std::strcmp(s.id,id)==0?&s:nullptr;
}
}

// ------------------------------------------------------------------ where every part is
double Spaceport::Over(double high)
{
    // Straight up for the first two kilometres, then over the islands towards the station.
    const double t=std::clamp((high-1900.)/(StationZ-Seat-1900.-400.),0.,1.);
    return t*t*t*(10.-15.*t+6.*t*t);
}

double Spaceport::Thrust() const
{
    if(stage==Counting) return clock<Ignition?std::min(1.,(Ignition-clock)/1.6)*.7:0.;
    if(stage==Rising) return aboard && height>StationZ-Seat-1500.?0.:1.;   // above the sky the engine stops: all is quiet
    if(stage==Landing) return clock>Descent*.35 && clock<Held?.75*(clock>Grip?1.-(clock-Grip)/(Held-Grip):1.):0.;
    return 0.;
}

Spaceport::Loose Spaceport::Body() const
{
    Loose b{RocketX,RocketY,Table}; b.flame=Thrust();
    if(stage==Rising) {
        double high=height;
        if(height>TopOff) {                                          // let go: it stays behind and turns round
            const double u=(height-TopOff); high=TopOff+u*.35; b.flame=0.; b.tilt=Smooth(u/900.)*2.6; b.seen=u<1400.;
        }
        b.x+=OverX(high); b.y+=OverY(high); b.z+=high; b.way=std::atan2(StationY-RocketY,StationX-RocketX);
        if(height<=TopOff) b.tilt=.10*Smooth((height-300.)/2000.);
    } else if(stage==Away) b.seen=false;
    else if(stage==Landing) {
        b.z+=height; const double far_=Smooth((height-60.)/1500.); b.x+=OverX(2600.)*far_; b.y+=OverY(2600.)*far_; b.way=std::atan2(StationY-RocketY,StationX-RocketX); b.tilt=.16*Smooth((height-80.)/900.);
        b.legs=0.;
    }
    return b;
}

Spaceport::Loose Spaceport::Side(int i) const
{
    const double arm=i?1.:-1.; Loose b{RocketX+arm*SideX,RocketY,Table};
    if(stage==Rising && apart<0.) { const Loose m=Body(); b.x=m.x+arm*SideX; b.y=m.y; b.z=m.z; b.tilt=m.tilt; b.way=m.way; b.flame=m.flame; return b; }
    if(stage==Counting) { b.flame=Thrust(); return b; }
    if(apart>=0. && apart<SideDown) {
        // Out, up, a somersault, and down on a flame, both at the same moment.
        const double t=apart; static constexpr Knot z[]={{0.,Table+SideOff,158.},{7.,Table+1180.,0.},{19.,Table+430.,-92.},{25.2,Ground+5.4,-3.2},{SideDown,Ground+.3,-2.}};
        const double go=Smooth((t-3.)/17.),out=arm*(SideX+34.*std::sin(Pi*std::clamp(t/15.,0.,1.))*(1.-go)+3.*Smooth(t*.8)*(1.-go));
        b.x=Mix(RocketX+out,PadX[i],go)+(1.-go)*0.; b.y=Mix(RocketY,PadY[i],go); b.z=Curve(z,t);
        b.tilt=2.*Pi*Smooth((t-1.2)/6.4); b.way=arm>0.?0.:Pi; b.legs=Smooth((t-21.8)/2.2);
        b.flame=t>3.4 && t<7.2?.45*std::sin(Pi*(t-3.4)/3.8):t>18.2?std::min(1.,(t-18.2)*1.6)*(t>25.4?1.-(t-25.4)/.6:1.):0.;
        return b;
    }
    const double u=made-(i?1.6:0.);                                  // after the body is home they hop back, one just after the other
    if(stage!=Waiting && apart>=SideDown) { b.x=PadX[i]; b.y=PadY[i]; b.z=Ground+.3; b.legs=1.; return b; }
    if(stage==Waiting && u<11.) {
        static constexpr Knot up[]={{0.,Ground+.3,0.},{3.6,Ground+44.,0.},{7.2,Ground+44.,0.},{10.4,Table,-.5},{11.,Table,0.}};
        const double go=Smooth((u-1.2)/6.4),in=Smooth((u-8.2)/2.4),high=Curve(up,std::max(0.,u))+(i?0.:7.*std::sin(Pi*std::clamp((u-1.)/7.,0.,1.)));
        b.x=Mix(PadX[i],RocketX+arm*SideX,go); b.y=Mix(PadY[i],RocketY+15.,go)-15.*in; b.z=high;
        b.legs=1.-Smooth((u-1.)/2.); b.flame=u>0. && u<10.6?.34:0.; b.way=std::atan2(-1.,-.5); b.tilt=.10*std::sin(Pi*std::clamp((u-1.2)/6.4,0.,1.));
    }
    return b;
}

double Spaceport::CraneWay() const
{
    const double u=made-9.;                                          // seconds of its own work
    if(stage!=Waiting || u<0.) return stage==Waiting && made<9.?Mix(Pi*.5+1.2,ShaftWay,Smooth((made-2.)/6.)):Pi*.5+1.2;
    if(u<7.6) return ShaftWay;
    if(u<11.6) return Mix(ShaftWay,Pi*.5,Smooth((u-7.6)/4.));
    if(u<14.) return Pi*.5;
    return Mix(Pi*.5,Pi*.5+1.2,Smooth((made-23.)/5.));
}
double Spaceport::Lid() const
{
    if(stage!=Waiting) return 0.;
    return Smooth((made-7.6)/1.4)*(1.-Smooth((made-16.6)/1.6));
}
Spaceport::Loose Spaceport::Nose() const
{
    if(stage==Rising) { Loose b=Body(); if(height>TopOff) { b=Loose{}; b.x=RocketX+OverX(height); b.y=RocketY+OverY(height); b.z=Table+height; b.tilt=.10*(1.-Smooth((height-StationZ+Seat+1700.)/1200.)); b.way=std::atan2(StationY-RocketY,StationX-RocketX); b.flame=Thrust(); }
        const double s=std::sin(b.tilt)*NoseFoot; b.x+=s*std::cos(b.way); b.y+=s*std::sin(b.way); b.z+=std::cos(b.tilt)*NoseFoot; return b; }
    Loose b{RocketX,RocketY,Table+NoseFoot};
    if(stage==Away || stage==Landing) { b.seen=false; return b; }
    if(stage==Waiting && made<Building) {
        const double u=made-9.,way=CraneWay(); if(u<0.) { b.seen=false; b.x=RocketX+Reach*std::cos(ShaftWay); b.y=TowerY+Reach*std::sin(ShaftWay); b.z=Deck-NoseLong-1.; return b; }
        const double top=Table+NoseFoot+1.6,low=Deck-NoseLong-1.;
        b.x=RocketX+Reach*std::cos(way); b.y=TowerY+Reach*std::sin(way);
        b.z=u<7.6?Mix(low,top,Smooth(u/7.6)):u<11.6?top:Mix(top,Table+NoseFoot,Smooth((u-11.6)/1.4));
    }
    return b;
}
double Spaceport::HookHigh() const
{
    // The hook holds the nose at its tip; without one it hangs high.
    const double rest=Table+NoseFoot+NoseLong+9.;
    if(stage!=Waiting || made>=Building) return rest;
    const double u=made-9.;
    if(u<0.) return Mix(rest,Deck-.4,Smooth((made-4.)/4.6));
    if(u<13.4) { const Loose n=Nose(); return n.z+NoseLong; }
    return Mix(Table+NoseFoot+NoseLong,rest,Smooth((u-13.4)/1.6));
}
double Spaceport::ArmsOpen() const
{
    if(stage==Landing) return clock<Grip?38.:38.*(1.-Smooth((clock-Grip)/(Held-Grip)));
    if(stage==Waiting && made<5.) return 168.*Smooth((made-.4)/3.6);
    return stage==Away?Mix(168.,38.,Smooth((Beyond-clock)/5.)):168.;
}
double Spaceport::ArmsHigh() const
{
    if(stage==Landing) return clock<Held?Caught:Caught*(1.-Smooth((clock-Held)/(Descent-Held)));
    if(stage==Waiting && made<9.) return Caught*Smooth((made-4.)/4.);
    return Caught;
}

// ------------------------------------------------------------------ the arm with the hatch room
// Seen from the pad: the part that slides, from the tower to the rocket. A floor, a roof, two rails or walls, and a door at the end while it is away from the rocket.
template<class F> void Spaceport::Arm(F f) const
{
    const double back=Retreat(),x=RocketX,y=RocketY-back;
    f(Block{x,y-11.7,1.6,7.3,HatchZ,HatchZ-.6,true});                                    // the floor, from inside the tower to the rocket
    for(double k:{-1.,1.}) f(Block{x+k*1.55,y-13.6,.08,5.4,HatchZ+1.1,HatchZ-.6,false});  // rails
    for(double k:{-1.,1.}) f(Block{x+k*1.62,y-6.3,.12,2.0,HatchZ+2.9,HatchZ-.6,false});   // the hatch room
    f(Block{x,y-6.3,1.7,2.0,HatchZ+3.2,HatchZ+2.8,true});
    f(Block{x,y-4.35,1.7,.12,HatchZ+2.9,HatchZ-.6,false});                                 // the hatch itself
}
// Whether someone of this size touches booster i, and how deep he is in it.
bool Spaceport::Within(int i,double x,double y,double z,double radius,double tall,double* deep) const
{
    if(i==2) {
        const double dx=x-RocketX,dy=y-RocketY,up=z-Table; if(std::abs(dx)>SideX+Hull+radius || std::abs(dy)>3.8+radius || up+tall<0. || up>(Whole()?71.:44.)) return false;
        double most=3.8*std::sqrt(1.-std::pow(std::clamp((up-57.)/14.,0.,1.),1.9))+radius-std::hypot(dx,dy);          // the nose runs to a point
        if(up<38. && apart<0. && (stage==Counting || made>=12.6)) most=std::max(most,Hull+radius-std::hypot(std::abs(dx)-SideX,dy));
        if(deep) *deep=most;
        return most>0.;
    }
    if(i==3) {
        const Pose c=CapsuleAt(rest,driftX,driftY); const double up=z-c.z-.3; if(up+tall<0. || up>4.55) return false;
        const double most=(up<1.3?2.76:Mix(2.7,1.1,std::clamp((up-1.3)/2.8,0.,1.)))+radius-std::hypot(x-c.x,y-c.y);
        if(deep) *deep=most;
        return most>0.;
    }
    const double dx=x-PadX[i],dy=y-PadY[i],far=std::hypot(dx,dy); if(far>LegTo+radius || z>Ground+38.) return false;
    double most=Hull+radius-far;
    if(most<=0.) for(int k=0;k<4;k++) {
        const double a=Pi*(.25+.5*k),out=dx*std::cos(a)+dy*std::sin(a),off=std::abs(dy*std::cos(a)-dx*std::sin(a));
        const double end=std::min(out-LegFrom,LegTo-out)+radius,side=LegWide+radius-off; if(end<=0. || side<=0.) continue;
        const double top=LegHigh(std::clamp(out,LegFrom,LegTo)); if(z+(radius<.5?.55:.25)>=top || z+tall<top-.5) continue;          // on foot he steps onto its end
        most=std::max(most,std::min(end,side));
    }
    if(deep) *deep=most;
    return most>0.;
}
bool Spaceport::Solid(double x,double y,double z,double radius,double tall,const Pose* from) const
{
    for(int i=0;i<4;i++) if(double now=0.,was=0.;stands[size_t(i)] && Within(i,x,y,z,radius,tall,&now) && !(from && Within(i,from->x,from->y,from->z,radius,tall,&was) && now<=was+1e-9)) return true;
    if(z<HatchZ-3. || z>HatchZ+4. || std::abs(x-RocketX)>6. || std::abs(y-RocketY+14.)>18.) return false;
    bool found=false;
    Arm([&](const Block& b) {
        if(found || z+tall<b.low || z>=b.top-.02 || (b.deck && b.top<=z+.55)) return;
        const double ax=b.halfX+radius-std::abs(x-b.x),ay=b.halfY+radius-std::abs(y-b.y); if(ax<=0. || ay<=0.) return;
        if(from) { const double bx=b.halfX+radius-std::abs(from->x-b.x),by=b.halfY+radius-std::abs(from->y-b.y); if(bx>0. && by>0. && std::min(ax,ay)<=std::min(bx,by)+1e-9) return; }
        found=true;
    });
    return found;
}
double Spaceport::Floor(double x,double y,double z,double f) const
{
    if(stands[3]) if(const Pose c=CapsuleAt(rest,driftX,driftY);std::hypot(x-c.x,y-c.y)<1.1 && c.z+4.86>f && c.z+4.86<=z+.6) f=c.z+4.86;          // on top of the capsule, for who jumps that high
    for(int i=0;i<2;i++) if(stands[size_t(i)] && std::abs(x-PadX[i])<LegTo && std::abs(y-PadY[i])<LegTo) for(int k=0;k<4;k++) {
        const double a=Pi*(.25+.5*k),out=(x-PadX[i])*std::cos(a)+(y-PadY[i])*std::sin(a),off=std::abs((y-PadY[i])*std::cos(a)-(x-PadX[i])*std::sin(a));
        if(out>LegFrom-.4 && out<LegTo && off<LegWide+.08) if(const double top=LegHigh(out);top>f && top<=z+.6) f=top;
    }
    if(z<HatchZ-3. || z>HatchZ+6. || std::abs(x-RocketX)>4. || std::abs(y-RocketY+14.)>18.) return f;
    Arm([&](const Block& b) { if(b.deck && b.top>f && b.top<=z+.6 && std::abs(x-b.x)<b.halfX && std::abs(y-b.y)<b.halfY) f=b.top; });
    return f;
}

// ------------------------------------------------------------------ what he can do
bool Spaceport::AtLift(const Game& g) const
{
    const Pose& p=g.fleet[Foot];
    if(g.active!=Foot || g.airborne || Busy() || !Whole() || !(stage==Waiting || (stage==Counting && clock>4.))) return false;
    if(std::hypot(p.x-LiftX,p.y-LiftY)<6.5 && p.z<Ground+3.) return true;
    return bridge>.97 && std::hypot(p.x-HatchX,p.y-HatchY)<2.2 && std::abs(p.z-HatchZ)<1.2;
}

bool Spaceport::AtButton(const Game& g) const
{
    return g.active==Foot && !Busy() && (stage==Waiting || (stage==Counting && clock>4.)) && Nearest(g,"knop");
}

bool Spaceport::AtSuit(const Game& g) const
{
    return g.active==Foot && !Busy() && Nearest(g,"pak");
}

bool Spaceport::Use(Game& g)
{
    if(aboard) { Leave(g); return true; }
    if(trip==Floating) { if(!g.ruimte.Use(g)) Return(g); return true; }
    if(trip==Returning) { if(tripClock>Glow) Land(g); return true; }
    if(AtLift(g)) { Board(g); return true; }
    if(AtButton(g)) { Press(g); return true; }
    if(AtSuit(g)) { Dress(g); return true; }
    return false;
}

void Spaceport::Board(Game& g)
{
    if(aboard || !AtLift(g)) return;
    const Pose& p=g.fleet[Foot];
    hatch=std::abs(p.z-HatchZ)<3.;
    aboard=true; bail=false;
    if(!suit) { suit=true; events|=Suited; }
    if(stage==Waiting || clock>Boarded) { stage=Counting; clock=Boarded; events|=Started; }
    g.sound=Cue::Switch;
    Carry(g);
}

void Spaceport::Carry(Game& g) const
{
    Pose& p=g.fleet[Foot];
    if(trip==Returning) {
        const Pose c=Capsule();
        p.x=c.x; p.y=c.y; p.z=c.z; p.yaw=c.yaw;
    } else {
        p.x=RocketX+OverX(height); p.y=RocketY+OverY(height); p.z=Seat+height;
    }
    p.speed=0.; p.vz=0.; p.pitch=p.bank=0.;
    g.airborne=g.chute=g.skydive=false;
}

void Spaceport::Leave(Game& g)
{
    if(!aboard) return;
    Pose& p=g.fleet[Foot];
    if(stage==Waiting || (stage==Counting && clock>Ignition)) {
        // Out again before it goes: where he came in.
        aboard=false; bail=false;
        if(hatch) p={HatchX,HatchY-1.-Retreat(),HatchZ,-Pi*.5};
        else p={LiftX,LiftY,g.Floor(LiftX,LiftY,Ground+1.),Pi};
        g.airborne=false;
        g.sound=Cue::Switch;
    } else if(stage==Rising && height>Low && !Weightless()) {
        // Out through the hatch, sideways over the land, and the rest is falling. Higher than the
        // rocket ever goes by itself, he starts where the sky is still blue.
        aboard=false; bail=false; fell=true; ++trips; events|=Hatch;
        p.z=std::min(p.z,Seat+TopHeight);
        if(height>TopHeight) { p.x=RocketX+OverX(TopHeight); p.y=RocketY+OverY(TopHeight); }
        p.x-=14.; p.yaw=Pi; p.speed=16.; p.vz=6.;
        g.airborne=true; g.skydive=true; g.chute=false;
        g.Announce(Toast::Skydive,0);
        g.sound=Cue::Lift;
    } else if(stage!=Rising || height<=Low) bail=true;   // too low to jump yet: the hatch opens as soon as it may
}

void Spaceport::Press(Game& g)
{
    if(stage==Counting) { Call(g); return; }                          // it counts already: every press is a number
    if(stage!=Waiting) return;
    stage=Counting; clock=std::max(Count,Building-made+8.); events|=Started|Button; ++presses; pressed=true;
    if(made<Building) { stage=Waiting; clock=std::max(.05,Building-made); }      // first it is made whole; then it counts
    g.sound=Cue::Switch;
}

void Spaceport::Dress(Game& g)
{
    suit=!suit;
    if(suit) events|=Suited;
    g.sound=Cue::Switch;
}

void Spaceport::Return(Game& g)
{
    if(trip!=Floating) return;
    trip=Returning; tripClock=0.;
    vx=vy=vz=0.; driftX=driftY=driftU=driftV=0.;
    // Somebody has just left for home: then he sits beside him.
    for(size_t i=0;i<mates.size();i++) if(const double t=Homing(int(i),g.werf.clock); t>=0. && t<8.) { tripClock=t; driftX=mates[i].x; driftY=mates[i].y; mates[i].joined=true; break; }
    if(g.werf.outside) g.werf.told.push_back({Comes,g.words.me&7,tripClock,g.werf.clock,driftX,driftY});
    g.ruimte.Leave(g);
    events|=Homebound;
    g.sound=Cue::Switch;
    Carry(g);
}

Pose Spaceport::CapsuleAt(double tripClock,double driftX,double driftY)
{
    Pose c;
    const double z0=StationZ-Dock,floor=Ground+CushionHigh;
    if(tripClock<Glow) {
        // Away from the port, then down through the sky towards the launch centre, glowing.
        const double t=tripClock/Glow,b=Smooth((t-.12)/.88),fall=std::max(0.,(t-.12)/.88);
        c.x=StationX+(LandX-StationX)*b;
        c.y=StationY+(LandY-StationY)*b;
        c.z=z0-14.*Smooth(t/.2)+(floor+Chutes-z0+14.)*std::pow(fall,1.4);
        c.vz=-(z0-floor-Chutes)/(Glow*.88);
    } else {
        // Under the parachutes, slower and slower; onto the cushion, that throws it up again, twice, or softly into the grass beside it.
        const double u=std::min(1.,(tripClock-Glow)/(Bounce-Glow));
        c.x=LandX+driftX; c.y=LandY+driftY;
        const double off=std::hypot(driftX,driftY); const bool soft=off<Cushion-1.; const double end=Mix(floor,Ground+.1,Smooth((off-Cushion+1.)/3.));
        c.z=end+Chutes*(1.-u)*(1.-u*.7);
        c.vz=-Chutes*(1.7-1.4*u)/(Bounce-Glow);
        if(tripClock>Bounce) {
            const double t=tripClock-Bounce; c.vz=0.;
            if(soft) c.z=t<1.9?floor+4.6*(1.-std::pow(t/.95-1.,2.)):t<3.1?floor+1.8*(1.-std::pow((t-1.9)/.6-1.,2.)):floor+.45*std::max(0.,1.-std::pow((t-3.1)/.3-1.,2.));
        }
    }
    c.yaw=Pi;
    return c;
}

void Spaceport::Land(Game& g)
{
    // He climbs out beside the capsule, in the middle of the launch centre, and everybody cheers.
    const bool home=trip!=Grounded; rest=trip==Returning?std::max(tripClock,Glow):-1.;              // got out early: the capsule comes down after him by itself
    if(trip==Floating) driftX=driftY=0.;
    trip=Grounded; tripClock=0.; vx=vy=vz=0.;
    aboard=false; bail=false; suit=false;
    g.ruimte.Leave(g);
    Pose& p=g.fleet[Foot];
    p={LandX+driftX-4.2,LandY+driftY,0.,Pi};
    p.z=g.Floor(p.x,p.y,Ground+5.);
    g.airborne=g.chute=g.skydive=false;
    if(home) { ++trips; events|=Landed; g.sound=Cue::Cheer; }
}

void Spaceport::Recover(Game& g)
{
    if(aboard && (stage==Waiting || (stage==Counting && clock>Ignition))) { Leave(g); suit=false; return; }
    if(trip!=Grounded) { Land(g); return; }
    if(!aboard) return;
    // Up in the rocket: straight back down beside the gate.
    aboard=false; bail=false; suit=false;
    Pose& p=g.fleet[Foot];
    p={LiftX-6.,LiftY,0.,Pi};
    p.z=g.Floor(p.x,p.y,Ground+2.);
    g.airborne=g.chute=g.skydive=false;
    g.sound=Cue::Reset;
}

void Spaceport::Off(Game& g)
{
    aboard=false; bail=false; suit=false; hatch=false; fell=false; pressed=false;
    trip=Grounded; tripClock=0.; vx=vy=vz=0.;
    g.ruimte.Leave(g);
    g.airborne=g.chute=g.skydive=false;
}

void Spaceport::Float(Game& g,const Control& c,double dt)
{
    if(trip!=Floating) return;
    tripClock+=dt;
    g.ruimte.Swim(g,c,dt);
}

// Nobody stays under the flames. Whoever stands too near when the engines light, or where a booster comes down, is lifted up by a cloud of steam and set
// down on his feet a good way off; in the control room and in the hall behind their walls nothing happens.
void Spaceport::Blow(Game& g)
{
    if(g.active!=Foot || Busy() || g.Hauled() || g.chute || g.skydive) return;
    Pose& p=g.fleet[Foot]; constexpr double Heavy=15.6;   // how hard he falls (his leap in Step)
    const auto Push=[&](double x,double y,double reach,double low,double high) {
        const double dx=p.x-x,dy=p.y-y,far_=std::hypot(dx,dy); if(far_>reach || p.z<low || p.z>high) return false;
        const double way=far_>.5?std::atan2(dy,dx):Pi,up=7.5+7.5*(1.-far_/reach); p.yaw=way; p.vz=std::max(p.vz,up); p.speed=std::max(p.speed,std::max(11.,(reach+3.-far_)*Heavy/(2.*up))); g.airborne=true; events|=Blown; return true;
    };
    if(g.airborne && (p.vz>2. || p.speed>7.)) return;   // one great leap, as far as he has to go, and then he stands
    const bool roars=(stage==Counting && clock<Ignition-.5) || (stage==Rising && height<90.) || (stage==Landing && clock<Held && height<70. && Thrust()>.1);
    if(roars && p.z<HatchZ-12. && Push(RocketX,RocketY,44.,Ground-3.,Ground+30.)) return;
    for(int i=0;i<2;i++) { const Loose b=Side(i); if(b.flame>.1 && b.z<Ground+26. && std::hypot(b.x-RocketX,b.y-RocketY)>40.) Push(b.x,b.y,15.,Ground-3.,Ground+9.); }
}

// ------------------------------------------------------------------ with friends
void Spaceport::Climb(double t,double& high,double& fast)
{
    // The same as in Step, in one go: it pushes harder and harder, and then evenly.
    constexpr double Even=22./1.9; const double a=std::min(t,Even);
    fast=5.*a+.95*a*a; high=2.5*a*a+.95/3.*a*a*a;
    if(t>Even) { const double u=t-Even; high+=fast*u+13.5*u*u; fast+=27.*u; }
}
void Spaceport::Call(Game& g)
{
    if(stage!=Counting || clock<=4.) return;                          // the last three say themselves
    clock=std::ceil(clock-1e-6)-1.; events|=Button; g.sound=Cue::Switch;
    if(g.werf.outside) g.werf.told.push_back({Called,g.words.me&7,clock,g.werf.clock,0.,0.});
}
bool Spaceport::Watched(const Game& g) const
{
    const Pose& p=g.Player(); if(std::hypot(p.x-RocketX,p.y-RocketY)<FirstSight) return true;
    for(const auto& o:g.werf.others) if(std::hypot(o.x-RocketX,o.y-RocketY)<FirstSight) return true;
    return false;
}
void Spaceport::Say(Game& g)
{
    const bool lifts=stage==Rising || stage==Away;
    g.werf.told.push_back({Stands,(g.words.me&7)|Rank()<<3|int(stage)<<5|int(hand)<<8|int(aboard)<<9|coat<<10|smoke<<13,clock,g.werf.clock,lifts || stage==Landing?apart:made,double(hat)});
}
void Spaceport::Adopt(Stage now,double at,double more,bool close)
{
    const bool falls=now==Waiting || now==Counting || now==Away;      // these clocks run down, the others up
    if(now==stage && close) {
        const double ahead=falls?clock-at:at-clock;                   // so much further it is over there
        if(std::abs(ahead)<1.5 && now!=Waiting) { slip=std::abs(ahead)<.04?0.:ahead; return; }
    }
    const Stage was=stage; stage=now; clock=at; slip=0.;
    if(now==Waiting) { made=std::clamp(more,0.,Building); height=speed=0.; if(made>=12.6) apart=-1.; }
    else if(now==Counting) { made=Building; apart=-1.; height=speed=0.; if(was==Waiting) events|=Started; }
    else { apart=more; if(now==Rising) { Climb(at,height,speed); if(was!=Rising) { events|=Liftoff; ++flights; } } else if(now==Away) speed=0.; }
}
void Spaceport::Hear(Game& g,int kind,int which,double a,double b,double c,double d)
{
    if(which<0 || !std::isfinite(a+b+c+d)) return;
    const size_t who=size_t(which&7); if(int(who)==(g.words.me&7) && g.words.me>=0) return;
    Mate& m=mates[who]; const double ago=std::clamp(g.werf.clock-b,0.,6.);
    if(kind==Called) { if(stage==Counting && clock>3. && a>=3. && a<clock) { clock=a; events|=Button; } return; }
    if(kind==Comes) {
        if(a<0. || a>=Homeward) { m.home=-1.; return; }
        const bool with=m.joined; m.home=a; m.at=b; m.x=std::clamp(c,-Drifts,Drifts); m.y=std::clamp(d,-Drifts,Drifts);
        m.joined=trip==Returning && std::abs(a+ago-tripClock)<(with?1.5:.6); return;
    }
    if(kind==Painted) { coat=std::clamp(which>>3&7,0,4); smoke=std::clamp(which>>6&7,0,5); hat=int(std::clamp(c,-1.,Hats-1.)); worn=Paint(); return; }
    if(kind!=Stands) return;
    const int rank=which>>3&3; const Stage now=Stage(std::min(which>>5&7,int(Landing)));
    m.aboard=(which>>9&1)!=0; m.heard=g.werf.clock;
    const int own=Rank(); if(rank>own || (rank==own && int(who)>(g.words.me&7))) return;                 // he looks to me, not I to him
    if(aboard && stage==Rising) return;                               // on his way: nothing shakes him
    if(aboard && !(now==Counting || (now==Rising && a+ago<3.))) return;
    if(rank>=3 && now==Rising) return;                     // that rocket is far away already
    hand=(which>>8&1)!=0; coat=std::clamp(which>>10&7,0,4); smoke=std::clamp(which>>13&7,0,5); hat=int(std::clamp(d,-1.,Hats-1.)); worn=Paint();
    const bool falls=now==Waiting || now==Counting || now==Away; const double pace=now==Counting && hand && a<=10.4?Slow:1.;
    double at=a+(falls?-ago*pace:ago);
    if(now==Waiting) { const bool seen=Watched(g); at=a-ago*(seen || rank==1?1.:.3); if(seen && at>8.) at=std::max(8.,at-ago*5.); }        // on the pad its clock has three speeds (Step)
    Adopt(now,now==Rising || now==Landing?std::clamp(at,0.,60.):std::clamp(at,.01,400.),std::clamp(now==Waiting?c+ago:c<0.?-1.:c+ago,-1.,99.),true);
}
void Spaceport::Share(Game& g,double dt)
{
    for(Mate& m:mates) { if(m.aboard && g.werf.clock-m.heard>7.) m.aboard=false; if(m.home>=0. && g.werf.clock-m.at>Homeward) { m.home=-1.; m.joined=false; } }
    if(!g.werf.outside) { hand=false; slip=0.; toldAs=worn=-1; for(Mate& m:mates) m=Mate(); return; }
    // Whoever sits on top with the lowest number looks whether somebody stands at the button.
    if(aboard && stage==Counting) {
        bool first=true; for(size_t i=0;i<mates.size();i++) if(mates[i].aboard && int(i)<(g.words.me&7)) first=false;
        if(first) { bool there=false; for(const auto& o:g.werf.others) there|=std::hypot(o.x-ButtonX,o.y-ButtonY)<13. && o.z<Ground+6.; hand=there; }
    } else if(stage!=Counting) hand=false;
    if(const int paint=Paint(); paint!=worn) { if(worn>=0) g.werf.told.push_back({Painted,(g.words.me&7)|coat<<3|smoke<<6,0.,g.werf.clock,double(hat),0.}); worn=paint; }
    const int as=int(stage)|int(aboard)<<3|int(hand)<<4|Rank()<<5|coat<<8|smoke<<12|(hat+1)<<16;
    nextTold-=dt; if(as!=toldAs || nextTold<=0.) { toldAs=as; nextTold=2.; Say(g); if(trip==Returning) g.werf.told.push_back({Comes,g.words.me&7,tripClock,g.werf.clock,driftX,driftY}); }
}

void Spaceport::Step(Game& g,const Control& c,double dt)
{
    Share(g,dt);
    const double whole=dt; if(slip!=0. && !(aboard && stage==Rising)) { const double more=std::clamp(slip,-.35*dt,.6*dt); dt+=more; slip-=more; }
    // Anything that puts him somewhere else also takes him out of the rocket.
    if(aboard && g.active!=Foot) aboard=false;
    if(trip!=Grounded && g.active!=Foot) Off(g);
    if(fell && !aboard && (!g.airborne || g.active!=Foot)) { fell=false; suit=false; }
    if(apart>=0.) { const double before=apart; apart+=dt; if(before<SideDown && apart>=SideDown) events|=SidesDown; }
    if(trip==Grounded) {
        int comes=-1; double at=0.; for(int i=0;i<int(mates.size()) && comes<0;i++) if(const double h=Homing(i,g.werf.clock);h>=0.) { comes=i; at=h; }
        if(comes>=0) { guest=comes; guestAt=at; rest=-1.; } else if(guest>=0) { rest=guestAt; driftX=mates[size_t(guest)].x; driftY=mates[size_t(guest)].y; guest=-1; }
    } else guest=-1;
    if(rest>=0.) { const double before=rest; rest+=dt; if(before<Bounce && rest>=Bounce) events|=Bounced; if(trip!=Grounded || stage==Rising || std::hypot(g.Player().x-LandX,g.Player().y-LandY)>140.) rest=-1.; }
    for(int i=0;i<4;i++) if(bool& on=stands[size_t(i)];!Home(i)) on=false;
        else if(!on) { on=true; for(size_t k=0;k<g.fleet.size() && on;k++) { const Pose& p=g.fleet[k]; on=std::abs(p.x-(i<2?PadX[i]:i==2?RocketX:LandX))>40. || !Within(i,p.x,p.y,p.z,int(k)==Foot?.5:2.6,1.6); } }
    switch(stage) {
    case Waiting: {
        // Put together again: the boosters, the nose. Quicker when he stands at the gate and wants to go.
        const double before=made; made=std::min(Building,made+dt);
        if(before<11. && made>=11.) events|=SideOn;
        if(before<12.6 && made>=12.6) { events|=SideOn; apart=-1.; }
        if(before<22. && made>=22.) events|=NoseOn;
        // When somebody comes to watch, he does not have to wait long. With nobody near it goes up once in five minutes: from the old town it must stay something to look up for.
        const bool watched=Watched(g);
        clock-=dt*(watched || pressed?1.:.3);
        if(clock>8. && watched) clock=std::max(8.,clock-dt*5.);
        clock=std::max(clock,made<Building?(pressed?.05:8.):-1.);             // never away again before it is whole
        if(clock<=0.) { stage=Counting; clock=Count; events|=Started; }
        break;
    }
    case Counting: {
        const double before=clock;
        clock-=dt*(hand && clock<=10.4 && clock>3.2?Slow:1.);
        if(before>=Ignition && clock<Ignition) events|=Ignited;
        if(clock<=0.) { stage=Rising; clock=height=speed=0.; apart=-1.; events|=Liftoff; ++flights; }
        break;
    }
    case Rising: {
        clock+=dt;
        const double before=height;
        speed+=dt*(5.+std::min(22.,clock*1.9));
        // With him in it, it slows down to dock, slower and slower, and touches the port as softly as a feather.
        const double left=std::max(0.,StationZ-Dock-Seat-height);
        if(aboard) speed=std::min(speed,std::min(420.,2.2+left*.42));
        height+=dt*speed;
        if(before<SideOff && height>=SideOff) { apart=0.; events|=Parted; }
        if(before<TopOff && height>=TopOff) events|=TopParted;
        if(aboard && before<=StationZ-Seat-1500. && height>StationZ-Seat-1500.) events|=Quiet;
        if(aboard && bail && height>Low) Leave(g);
        if(aboard && Seat+height>=StationZ-Dock) {
            // At the station: the capsule is fast, the hatch opens above his head, and he floats up into the hall.
            aboard=false; trip=Floating; tripClock=0.; vx=vy=0.; vz=1.6;
            g.fleet[Foot]={StationX,StationY,StationZ-6.4,Pi};
            g.ruimte.Arrive(g);
            events|=Orbiting;
            stage=Away; clock=Beyond; speed=0.;
        }
        if(!aboard && stage==Rising && height>=TopHeight) { stage=Away; clock=Beyond; speed=0.; }
        break;
    }
    case Away:
        clock-=dt;
        if(clock<=0. && apart>=0. && apart<SideDown-6.) clock=dt;    // first the boosters, then the body
        if(clock<=0.) { stage=Landing; clock=0.; height=Caught+1486.*.35+1486.*.65; }
        break;
    case Landing: {
        const double before=clock; clock+=dt;
        const double left=std::max(0.,1.-clock/Grip);
        height=clock<Held?Caught+1486.*left*left*(.35+.65*left):Caught*(1.-Smooth((clock-Held)/(Descent-Held)));
        if(before<Held && clock>=Held) events|=Clasped;
        if(clock>=Descent) { stage=Waiting; clock=Rest; height=speed=0.; made=0.; pressed=false; events|=Touchdown; }
        break;
    }
    }
    dt=whole;
    // The arm goes back before the start, slowly enough to walk along on, and comes again when there is a nose to go to.
    {
        const bool there=(stage==Waiting && made>=Building-1.) || (stage==Counting && clock>8.5);
        const double before=bridge; bridge=Near0(bridge,there?1.:0.,dt/3.2);
        Pose& p=g.fleet[Foot];
        if(g.active==Foot && !Busy() && !g.airborne && before!=bridge && std::abs(p.z-HatchZ)<.2 && std::abs(p.x-RocketX)<1.6 && p.y>RocketY-19.-Slide*(1.-before) && p.y<RocketY-4.) p.y+=Slide*(bridge-before);
    }
    Blow(g);
    if(trip==Returning) {
        const double before=tripClock;
        tripClock+=dt;
        if(before<Glow && tripClock>=Glow) events|=Parachutes;
        if(before<Bounce && tripClock>=Bounce) events|=Bounced;
        // He pulls at the lines: a little that way. Let go, and the wind brings him back over the cushion.
        if(tripClock>Glow+2. && tripClock<Bounce) {
            const double ahead=c.go-c.brake,yaw=c.viewYaw; double wx=std::cos(yaw)*ahead-std::sin(yaw)*c.steer,wy=std::sin(yaw)*ahead+std::cos(yaw)*c.steer; const double w=std::hypot(wx,wy); if(w>1.) { wx/=w; wy/=w; }
            const double home=w<.05?.16:0.,off=std::hypot(driftX,driftY);
            driftU+=((wx*5.2-driftX*home)-driftU)*std::min(1.,dt*1.1); driftV+=((wy*5.2-driftY*home)-driftV)*std::min(1.,dt*1.1);
            if(tripClock>Bounce-7. && off>Cushion-3. && off<Cushion+9.) { driftU-=driftX/off*14.*dt; driftV-=driftY/off*14.*dt; }          // nearly on it: then the wind blows him the last bit
            const double nx=driftX+driftU*dt,ny=driftY+driftV*dt; if(std::hypot(nx,ny)<Drifts) { driftX=nx; driftY=ny; } else { driftU=driftV=0.; }
        }
        if(tripClock>=Homeward) Land(g);
    }
    if(aboard || trip==Returning) Carry(g);
}
}

namespace island
{
// What the launch centre covers, so that nothing grows or parks in its way (Tools/werf/lanceerplan.py): the pad with its tower, mission control, the assembly
// hall with the apron before its door, the tanks, the two landing circles, the great cushion, the dish, the rocket garden.
bool Launching(double x,double y)
{
    struct Area { double x0,x1,y0,y1; };
    static constexpr Area Areas[]={{-42.,36.,-40.,32.},{-38.,38.,122.,178.},{-68.,38.,-236.,-140.},{70.,140.,-150.,-30.},{94.,130.,187.,303.},{-108.,-68.,38.,78.},{-212.,-188.,188.,212.},{-230.,-130.,150.,196.}};
    const double lx=x-RocketX,ly=y-RocketY;
    for(const Area& a:Areas) if(lx>a.x0 && lx<a.x1 && ly>a.y0 && ly<a.y1) return true;
    return false;
}
}
