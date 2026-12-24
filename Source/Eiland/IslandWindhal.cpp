// The wind hall of the old airfield (IslandWindhal.h). No engine types.
#include "IslandSim.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace
{
constexpr double PI_=3.141592653589793;
double Ease(double a,double b,double x) { x=std::clamp((x-a)/(b-a),0.,1.); return x*x*(3.-2.*x); }
}

void Windhal::Stand(Game& g)
{
    const double low=Ground-.4,top=Ground+Top,s=Half-.2; auto& w=g.walls;
    w.push_back({X,Y,Half,Half,Floor,low,true}); w.push_back({X,Y+Half+1.6,DoorHalf+1.,1.7,Floor-.02,low,true});                   // the floor, and the step before the door
    for(double q:{-1.,1.}) { w.push_back({X+q*s,Y,.35,Half,top,low}); w.push_back({X+q*(DoorHalf+Half)*.5,Y+s,(Half-DoorHalf)*.5,.35,top,low}); }
    w.push_back({X,Y-s,Half,.35,top,low}); w.push_back({X,Y+s,DoorHalf,.35,top,Floor+DoorHigh});
    // The roof round its two lids; the lids themselves carry him as well: they open only for who is blown out.
    const double y0=Y-Half,y1=CY-Lid,y2=CY+Lid,y3=Y+Half; w.push_back({X,(y0+y1)*.5,Half,(y1-y0)*.5,top,top-.5,true}); w.push_back({X,(y2+y3)*.5,Half,(y3-y2)*.5,top,top-.5,true});
    for(double q:{-1.,1.}) w.push_back({X+q*(Half+Lid)*.5,CY,(Half-Lid)*.5,Lid,top,top-.5,true}); 
    w.push_back({CX,CY,Lid,Lid,top+.05,top-.5,true});
    // The glass tube on its foot, the wheel, the pipes behind it, the lockers and the seats.
    for(int k=0;k<20;k++) { const double a=2.*PI_*k/20.; Block b{CX+R*std::cos(a),CY+R*std::sin(a),.14,.74,Floor+High_,low}; b.turn=a; w.push_back(b); Block f{CX+(R+.35)*std::cos(a),CY+(R+.35)*std::sin(a),.55,.80,Net,low,true}; f.turn=a; w.push_back(f); }
    w.push_back({WheelX,WheelY,.55,.45,Floor+1.25,low}); for(double q:{-1.,1.}) { w.push_back({CX+q*8.6,CY-7.6,2.7,2.9,Floor+7.6,low}); w.push_back({X+q*(Half-1.1),Y+7.,.55,4.2,Floor+2.05,low}); w.push_back({X+q*12.6,CY+9.4,1.7,.32,Floor+.48,low}); }
}

double Windhal::Open() const { const double f=Fires(); return f<0.?0.:Ease(.5,1.9,f)*(1.-Ease(Siren+.9,Siren+After,f)); }
double Windhal::Turned() const { return flip<.8?Ease(0.,1.,flip/.8):0.; }

Windhal::Offer Windhal::Near(const Game& g) const
{
    if(gone || in || g.active!=Foot || g.airborne || g.Swimming()) return Offer::Nothing;
    const Pose& p=g.fleet[size_t(Foot)]; if(std::abs(p.x-X)>Half || std::abs(p.y-Y)>Half+1. || p.z>Floor+1.5) return Offer::Nothing;
    if(std::hypot(p.x-WheelX,p.y-WheelY)<2.) return Offer::Wheel;
    const double d=std::hypot(p.x-CX,p.y-CY); return p.y>CY+1.5 && std::abs(p.x-CX)<4.4 && d<R+2.4?Offer::In:Offer::Nothing;
}

void Windhal::Harder(Game& g,Werf& w,bool his)
{
    if(Fires()>=0.) return;
    turned=0.; ++stamp; whose=g.words.me&7;
    if(power<Hardest) { ++power; w.told.push_back({Blows,power,double(stamp),double(whose),0.,0.}); Tell(Say::Wheel,{WheelX,WheelY,Floor+1.2},power,his); return; }
    fired=now; said=-1.; ended=false; w.told.push_back({Shoots,power,double(stamp),fired,0.,0.}); Tell(Say::Siren,{CX,CY,Floor+High_},0,his);
}

bool Windhal::Use(Game& g,Werf& w)
{
    const Pose& p=g.fleet[size_t(Foot)];
    switch(Near(g)) {
    case Offer::Wheel: Harder(g,w,true); return false;
    case Offer::In: in=true; t=0.; shot=-1.; start={p.x,p.y,p.z+.46}; at=start; v={}; yaw=p.yaw; spin=0.; flip=still=9.; flips=0; ++trips; held=true; with=-1; together=0.; Tell(Say::In,start,power,true); return true;
    default: return false;
    }
}

void Windhal::Tumble(Game& g,Werf& w)
{
    if(!Floats() || flip<.7 || shot>=0.) return;
    flip=0.; ++flips; v.z+=3.; Tell(Say::Flip,at,flips,true); if(flips%3==0) Harder(g,w,false);      // he likes it: the man at the wheel gives him more
}

void Windhal::Leave(Pose& p) const { p.x=CX; p.y=CY+R+1.9; p.z=Floor; p.yaw=PI_*.5; p.pitch=p.bank=p.speed=p.vz=0.; }

void Windhal::Hear(int kind,int which,double a,double b,double clock)
{
    if(!std::isfinite(a+b) || a<1. || a>30000.) return;
    const int s=int(a+.5);
    if(kind==Blows && which>=1 && which<=Hardest && b>=0. && b<=7.) {
        const int from=int(b+.5); if(s<stamp || (s==stamp && from>=whose)) return;
        stamp=s; whose=from; if(which!=power) { const bool up=which>power; power=which; if(up) { turned=0.; Tell(Say::Wheel,{WheelX,WheelY,Floor+1.2},power); } }
    } else if(kind==Shoots && std::abs(b-clock)<30.) {
        if(s<stamp || (Fires()>=0. && fired<=b)) return;
        stamp=std::max(stamp,s); const bool fresh=Fires()<0.; power=Hardest; fired=b; ended=false; if(fresh) { said=-1.; turned=0.; Tell(Say::Siren,{CX,CY,Floor+High_}); }      // two who turn it at the same moment: the first counts
    }
}
void Windhal::Greets(const Game& g,Werf& w)
{
    if(!g.words.Leads()) return;
    if(!stamp) { stamp=1; whose=g.words.me&7; }
    if(Fires()<0.) w.told.push_back({Blows,power,double(stamp),double(whose),0.,0.});
}

void Windhal::Step(Game& g,Werf& w,const Control& c,double dt)
{
    if(gone) return;
    now=w.clock; turned+=dt; if(in && w.on!=Werf::Blown) in=false;                      // something else took him away
    if(now<fired-1.) { fired=-1e6; ended=true; }                                         // the clock was set back
    const double f=Fires();
    if(f>=0.) { for(double beep:{0.,.8,1.6}) if(said<beep && f>=beep) Tell(Say::Beep,{CX,CY,Floor+High_},int(beep/.8+.5)); if(said<Siren && f>=Siren) Tell(Say::Shot,{CX,CY,Floor+High_}); said=f; }
    else if(!ended) { ended=true; said=-1.; power=2; }                                   // and it blows calmly again, everywhere at the same moment
    if(!in) return;
    const double before=t; t+=dt; flip+=dt;
    if(t<Hop) {                                                                        // through the door of glass and up on the wind
        const double k=Ease(0.,Hop,t),front=Ease(0.,.55,t),in_=Ease(.22,Hop,t); at.x=start.x+(CX-start.x)*front; const double before_=start.y+(CY+R+1.2-start.y)*Ease(0.,.3,t); at.y=before_+(CY+1.-before_)*in_;      // first before the door, then in
        at.z=start.z+(Net+1.7-start.z)*k+1.1*k*(1.-k); v={0.,0.,1.5}; return;
    }
    if(before<Hop) v.z=2.;
    if(f>=Siren && shot<0.) { shot=0.; flip=9.; }
    if(shot>=0.) {
        // Out of the roof: straight up, faster and faster, and then he flies.
        shot+=dt; v.x=(CX-at.x)*6.; v.y=(CY-at.y)*6.; v.z=std::min(38.,v.z+90.*dt); at.x+=v.x*dt; at.y+=v.y*dt; at.z+=v.z*dt; spin+=(7.-spin)*dt*3.; yaw+=spin*dt;
        if(at.z>Ground+Top+4.) {
            Pose& p=g.fleet[size_t(Foot)]; in=false; shot=-1.; w.on=Werf::None; p.x=at.x; p.y=at.y; p.z=at.z-.46; p.yaw=0.; p.pitch=p.bank=0.; p.speed=9.; p.vz=v.z; g.airborne=true; g.skydive=true; g.chute=false; Tell(Say::Out,at,0,true);
        }
        return;
    }
    // Who floats beside him: they drift to each other and go round together.
    int near_=-1; double least=1e9; for(int i=0;i<int(w.others.size()) && i<8;i++) { const auto& o=w.others[size_t(i)]; const double z=o.z+.46; if(std::hypot(o.x-CX,o.y-CY)>R || z<Net+.5 || z>Floor+High_+4.) continue; const double d=std::hypot(o.x-at.x,o.y-at.y,z-at.z); if(d<least) { least=d; near_=i; } }
    if(near_>=0 && least<(with>=0?3.2:2.5)) { if(with<0) { with=near_; together=0.; } const double was=together; together+=dt; if(was<.3 && together>=.3) { ++meets; Tell(Say::Meet,at,meets,true); } } else if(with>=0) { with=-1; together=0.; }
    const double shakes=f>=0.?Ease(0.,Siren,f):0.,aim=Net+Rises(power)+.30*std::sin(t*1.15)+.16*std::sin(t*2.3+1.)+1.8*(c.go-c.brake)+shakes*1.2;
    still=std::abs(c.steer)+std::abs(c.go-c.brake)>.1?0.:still+dt;
    double ax=c.steer*12.+(CX-at.x)*.55,ay=(CY-at.y)*.55+1.1*std::sin(t*.8+2.),az=(aim-at.z)*5.-v.z*2.6;
    ax+=shakes*7.*std::sin(t*31.); ay+=shakes*7.*std::sin(t*37.+1.);
    if(near_>=0 && least<4.5 && still>.5) {
        const auto& o=w.others[size_t(near_)]; const double mx=(o.x+at.x)*.5,my=(o.y+at.y)*.5,dx=at.x-mx,dy=at.y-my,l=std::max(.15,std::hypot(dx,dy)); 
        ax+=(mx+dx/l*.85-at.x)*7.-dy/l*4.; ay+=(my+dy/l*.85-at.y)*7.+dx/l*4.; az+=((o.z+.46+at.z)*.5-at.z)*3.;
    }
    v.x+=(ax-v.x*1.9)*dt; v.y+=(ay-v.y*1.9)*dt; v.z+=az*dt; at.x+=v.x*dt; at.y+=v.y*dt; at.z+=v.z*dt;
    if(const double r=std::hypot(at.x-CX,at.y-CY),far_=R-1.;r>far_) { const double nx=(at.x-CX)/r,ny=(at.y-CY)/r,hard=v.x*nx+v.y*ny; at.x=CX+nx*far_; at.y=CY+ny*far_; if(hard>0.) { v.x-=nx*hard*1.6; v.y-=ny*hard*1.6; if(hard>2.4) Tell(Say::Bump,at,0,true); } }
    if(at.z<Net+.8) { at.z=Net+.8; v.z=std::max(v.z,1.2); } if(at.z>Floor+High_-1.) { at.z=Floor+High_-1.; v.z=std::min(v.z,0.); }
    const double want=with>=0?std::atan2(w.others[size_t(with)].y-at.y,w.others[size_t(with)].x-at.x):0.; spin+=((with>=0?std::remainder(want-yaw,2.*PI_)*4.:.5+c.steer*2.8)-spin)*(1.-std::exp(-3.*dt)); yaw=std::remainder(yaw+spin*dt,2.*PI_);
    const bool pushed=c.jump; if(pushed && !held) Tumble(g,w); held=pushed;
}
}
