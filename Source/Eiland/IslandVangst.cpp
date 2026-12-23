// The net at the end of the pier (IslandVangst.h): a turn at the winch, what comes up, and who lives down there.
#include "IslandSim.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace
{
constexpr double PI_=3.14159265358979,Quarter=PI_*.5,G=14.;
double Soft(double k) { k=std::clamp(k,0.,1.); return k*k*(3.-2.*k); }
double Dice(int a,int b,int c=0) { unsigned h=unsigned(a)*374761393u+unsigned(b)*668265263u+unsigned(c)*2147483647u+97u; h=(h^(h>>13))*1274126177u; h^=h>>16; return double(h&0xffffffu)/16777216.; }
double Wide(int a,int b,int c=0) { return Dice(a,b,c)*2.-1.; }
double Turned_(double a) { return std::remainder(a,2.*PI_); }
Vangst::V Mix(const Vangst::V& a,const Vangst::V& b,double k) { return {a.x+(b.x-a.x)*k,a.y+(b.y-a.y)*k,a.z+(b.z-a.z)*k}; }
Vangst::V Curve(const Vangst::V& a,const Vangst::V& b,const Vangst::V& c,const Vangst::V& d,double u) { const auto p=Mix(a,b,u),q=Mix(b,c,u),r=Mix(c,d,u); return Mix(Mix(p,q,u),Mix(q,r,u),u); }
constexpr double Rest=1.9,Deep=11.4,Radius[]={.42,.2,.7,.62,.5,0.,.85};        // the rope at rest and at its longest; how wide what he pushes is
const double Inland=std::atan2(Vangst::DropY-Vangst::MastY,Vangst::DropX)+2.*PI_;      // the arm swings there past the west
}

Vangst::Catch Vangst::Turnip(int n) { constexpr Catch Row[]={Catch::Boot,Catch::Fish,Catch::Crab,Catch::Chest,Catch::Octopus,Catch::Bike,Catch::Duck}; return Row[(std::max(1,n)-1)%7]; }

double Vangst::Yaw() const
{
    if(kind==Catch::Octopus || t>=Back) return Quarter+(Octo()?.05*std::sin(t*2.3):0.);
    const double k=t<High?0.:t<Over?Soft((t-High+.05)/(Over-High+.05)):t<Home?1.:1.-Soft((t-Home)/(Back-Home)); return Quarter+(Inland-Quarter)*k;
}
double Vangst::Rope() const
{
    // Down it falls, for the brake is off; up it goes as fast as he turns.
    if(t<Under) return Rest+(Deep-Rest)*.86*std::pow(t/Under,1.7);
    if(t<Lift) return Deep-(Deep-Rest)*.14*(1.-Soft((t-Under)/.4))+.35*Tug()*std::sin(t*19.);
    if(kind==Catch::Octopus) { const double o=t-Lift; return o<.8?Deep+(1.15-Deep)*Soft(o/.8):o<OctoLong-1.2?1.15-.5*hop:Rest+(1.15-Rest)*(1.-Soft((o-OctoLong+1.2)/.8)); }
    if(t<High) return Deep+(Rest-.4-Deep)*Soft((t-Lift)/(High-Lift));
    return t<Over?Rest-.4+.2*Soft((t-High)/.6):Rest-.2+.2*Soft((t-Over)/.5);
}
double Vangst::Open() const { return kind==Catch::Octopus?(t>Lift+.3 && t<Lift+OctoLong-1.?1.:0.):t<Over?0.:t<Home+.5?Soft((t-Over)/.12):1.-Soft((t-Home-.5)/.5); }
double Vangst::Tug() const { return t<Under+.35 || t>=Lift?0.:Soft((t-Under-.35)/.3)*(both?1.:.7); }
double Vangst::Handle(int which) const
{
    // The one that he turns goes round with the rope; the other one shakes: here, for you.
    const double rope=-(Rope()-Rest)*1.9; if(which==by || both) return rope;
    return t<Lift?.35*std::sin(t*26.)*Soft(t/.2)*Soft((Lift-t)/.3):0.;
}
Vangst::V Vangst::Tip() const { const double a=Yaw(); return {PierX+std::cos(a)*ArmLong,MastY+std::sin(a)*ArmLong,Deck+TipHigh-.12*Tug()}; }
Vangst::V Vangst::Ring() const { const V q=Tip(); const double r=Rope(); return {q.x+swayX*std::min(1.,r/Rest),q.y+swayY*std::min(1.,r/Rest),q.z-std::sqrt(std::max(.04,r*r-(swayX*swayX+swayY*swayY)*std::min(1.,r/Rest)))}; }
Vangst::V Vangst::Hangs() const { V q=Ring(); q.z-=1.55; return q; }

// ------------------------------------------------------------------ a turn at the winch
void Vangst::Turn(int which,int n)
{
    if(now.kind!=Catch::Nothing) { old=now; old.age=0.; old.step=0; old.vz=0.; now=Thing(); }
    t=0.; by=which; count=n; both=false; kind=Turnip(n); scoops=false; Tell(Say::Crank,PierX+(which?WinchX:-WinchX),WinchY,Deck+.9,1.,which);
}
void Vangst::Join() { if(both || t>=Lift) return; both=true; kind=Catch::Octopus; Tell(Say::Both,PierX,WinchY,Deck+1.5); Tell(Say::Crank,PierX+(by?-WinchX:WinchX),WinchY,Deck+.9,1.,1-by); }

int Vangst::Near(const Game& g) const
{
    if(!awake || g.active!=Foot || g.airborne || g.Swimming()) return -1;
    const Pose& p=g.fleet[size_t(Foot)]; if(std::abs(p.z-Deck)>1.) return -1;
    const bool idle=t>=(kind==Catch::Octopus?Lift+OctoLong:Ready);
    for(int k=0;k<2;k++) if(std::hypot(p.x-PierX-(k?WinchX:-WinchX),p.y-WinchY)<1.9) return idle || (t<Lift-.05 && k!=by && !both)?k:-1;
    return -1;
}

bool Vangst::Use(Game& g,Werf& w)
{
    const int k=Near(g); if(k<0) return false;
    if(t<Lift) { Join(); w.told.push_back({Joined,k,double(count),0.,0.,0.}); } else { Turn(k,count+1); w.told.push_back({Turned,k,double(count),0.,0.,0.}); }
    return true;
}

void Vangst::Hear(int what,int which,double a)
{
    if(which<0 || which>1 || !std::isfinite(a) || a<1. || a>1e6) return;
    const int n=int(a+.5);
    if(what==Counts && n>count && t>=Ready) count=n;
    if(what==Turned) { if(t<Lift && n==count && which!=by) Join(); else if(n>count || t>=Ready) Turn(which,n); }          // both at the same moment is together as well
    if(what==Joined) { if(t>=Lift && t<Lift+.6 && kind!=Catch::Octopus && now.kind==Catch::Nothing) t=Lift-.05; if(t<Lift) Join(); }
}

// ------------------------------------------------------------------ what comes up
void Vangst::Bring(Game& g,Werf& w)
{
    // Is somebody swimming there? Then he is the catch, and nobody can be cross about that.
    const V q=Tip(); const Pose& p=g.fleet[size_t(Foot)]; const auto Below=[&](double x,double y,double z) { return std::hypot(x-q.x,y-q.y)<2.1 && z<.7 && z>-6.5; };
    scoops=g.active==Foot && g.Swimming() && !w.Busy() && !g.space.Busy() && Below(p.x,p.y,p.z);
    bool other=false; for(const auto& o:w.others) other=other || Below(o.x,o.y,o.z);
    if(scoops || other) { kind=Catch::Friend; both=false; Tell(Say::Scoop,q.x,q.y,0.); }
}

bool Vangst::FishAt(int i,double age,int n,Body& at) const
{
    // A heap that falls out of the net; then every one of them finds the way back by itself, in hops, on the side where it lies.
    const double a=Dice(i,n)*2.*PI_,r=.25+.75*Dice(i,n,1),x0=DropX+std::cos(a)*r,y0=DropY+std::sin(a)*r,side=std::cos(a)>=0.?1.:-1.,wait=.9+Dice(i,n,2)*2.6,fall=.42;
    at=Body(); at.size=1.5+.9*Dice(i,n,3); at.yaw=a+1.3*Wide(i,n,4); at.x=PierX+x0; at.y=y0; const double low=Deck+.09*at.size;
    if(age<fall) { const double k=age/fall; at.x=PierX+DropX+(x0-DropX)*k; at.y=DropY+(y0-DropY)*k; at.z=low+1.3*(1.-k*k); at.roll=k*Quarter; at.pitch=std::sin(age*30.+i)*.4; return true; }
    at.roll=Quarter; if(age<wait) { const double f=std::abs(std::sin((age-fall)*(7.+3.*Dice(i,n,5))+i)); at.z=low+.10*f; at.pitch=.45*f*(i%2?1.:-1.); at.yaw+=.5*std::sin(age*5.+i); return true; }
    constexpr double Each=.52; const double way=side*Edge+side*.5-x0,to=1.05+.35*Dice(i,n,6),turn=.35*Wide(i,n,7); const int hops=std::max(1,int(std::ceil(std::abs(way)/to))); const double step=way/hops,s=(age-wait)/Each; const int h=int(s); const double k=s-h;
    at.yaw=(side>0.?0.:PI_)+turn; at.roll=.25*std::sin(age*22.+i);
    if(h<hops) { at.x=PierX+x0+step*(h+k); at.y=y0+std::abs(step)*turn*(h+k); const double tall=h==hops-1?.95:.55+.35*Dice(i,h,n); at.z=low+4.*tall*k*(1.-k); at.pitch=(.5-k)*1.5; return true; }
    const double d=(s-hops)*Each,vx=step/Each,z=low-3.*d-.5*G*d*d; at.x=PierX+x0+way+vx*d; at.y=y0+std::abs(step)*turn*hops; at.z=z; at.pitch=-1.1; return z>Sea-.4;
}

double Vangst::Lid() const { return now.kind!=Catch::Chest || !now.lies?0.:Soft((now.age-.55)/.35)*(1.+.12*std::exp(-5.*std::max(0.,now.age-.9))*std::sin(18.*now.age)); }

void Vangst::Splashes(Thing& o) { if(!o.wet && o.at.z<Sea+.1) { o.wet=true; Tell(Say::Splash,o.at.x,o.at.y,Sea,o.kind==Catch::Duck || o.kind==Catch::Chest?1.4:1.,int(o.kind)); } }

void Vangst::Lie(Game& g,Werf& w,double dt)
{
    Thing& o=now; if(o.kind==Catch::Nothing) return;
    Body& b=o.at; const double was=o.age; o.age+=dt; o.busy=std::max(0.,o.busy-dt); o.pressed=std::max(0.,o.pressed-dt); const auto At=[&](double when) { return was<when && o.age>=when; };
    Pose& p=g.fleet[size_t(g.active)]; const bool foot=g.active==Foot; const double r=Radius[int(o.kind)];
    if(o.kind==Catch::Fish) { Body f,q; for(int i=0;i<Fishes;i++) { const bool up=FishAt(i,o.age,o.count,f); if(!up && FishAt(i,was,o.count,q)) Tell(Say::Plip,q.x,q.y,Sea,1.,i); else if(up && At(.42+.03*i)) Tell(Say::Hop,f.x,f.y,f.z,.6,i); } if(o.age>9.) o=Thing(); return; }
    // Falling, on the planks, or over the edge.
    const bool over=std::abs(b.x-PierX)>Edge+.1 || b.y>EndY+.1; const double floor=over?-9.:Deck;
    if(b.z>floor+1e-6 || o.vz>0.) {
        o.vz-=G*dt; b.z+=o.vz*dt;
        if(b.z<=floor) { b.z=floor; const double hit=-o.vz; if(!o.lies) { o.lies=true; o.age=0.; Tell(Say::Thud,b.x,b.y,b.z,1.,int(o.kind)); if(foot && !w.Busy() && std::hypot(p.x-b.x,p.y-b.y)<r+.7 && std::abs(p.z-b.z)<1.5) { const double a=std::atan2(p.y-b.y,p.x-b.x+.01); g.crash.kickX+=std::cos(a)*5.; g.crash.kickY+=std::sin(a)*4.; p.vz=3.4; g.airborne=true; } }
            o.vz=hit>1.2?hit*(o.kind==Catch::Duck?.62:o.kind==Catch::Chest?.12:.30):0.; o.pressed=std::max(o.pressed,std::min(.3,hit*.05)); }
        if(over) { b.roll+=(b.x>PierX?1.:-1.)*dt*2.2; Splashes(o); if(b.z<Sea-2.) { if(o.kind==Catch::Duck) { old=o; old.age=1.; old.step=1; old.at.z=Sea; old.at.roll=0.; } o=Thing(); return; } }
    }
    if(!o.lies) return;
    // Whoever walks or drives against it pushes it along; whoever comes fast sends it flying.
    const auto Push=[&](double x,double y,double z,double vx,double vy,double wide,bool heavy) {
        const double dx=b.x-x,dy=b.y-y,d=std::hypot(dx,dy),need=r+wide; if(d>=need || z>b.z+1.3 || z<b.z-1.6) return false;
        const double nx=d>.01?dx/d:1.,ny=d>.01?dy/d:0.,along=std::max(0.,vx*nx+vy*ny),v=o.vx*nx+o.vy*ny; b.x+=nx*(need-d)*.5; b.y+=ny*(need-d)*.5;
        const double want=along*(heavy?1.25:1.1)+.4; if(v<want) { o.vx+=nx*(want-v); o.vy+=ny*(want-v); if(along>1.5 && o.busy<=0.) { o.tiltV+=2.5; o.spin+=Wide(o.step,o.count,9)*2.; o.vz=std::max(o.vz,heavy?2.+along*.25:1.6); b.z+=.002; return true; } } return false;
    };
    bool touched=Push(p.x,p.y,p.z,std::cos(p.yaw)*p.speed,std::sin(p.yaw)*p.speed,foot?.32:1.5,!foot);
    for(const auto& q:w.others) touched=Push(q.x,q.y,q.z,0.,0.,.32,false) || touched;
    const bool ground=b.z<=Deck+1e-6; if(ground) { const double k=std::exp(-dt*(o.kind==Catch::Chest?7.:o.kind==Catch::Duck?1.6:4.)); o.vx*=k; o.vy*=k; }
    b.x+=o.vx*dt; b.y+=o.vy*dt; b.yaw+=o.spin*dt; o.spin*=std::exp(-dt*2.5); o.tiltV+=(-60.*o.tilt-6.*o.tiltV)*dt; o.tilt+=o.tiltV*dt; if(!over) b.roll=o.tilt*.5;
    // The mast and the winches stay where they are.
    if(!over) for(const auto& q:{V{PierX,MastY,.5},V{PierX-WinchX,WinchY,.5},V{PierX+WinchX,WinchY,.5}}) { const double dx=b.x-q.x,dy=b.y-q.y,d=std::hypot(dx,dy); if(d<r+q.z && d>.01) { b.x=q.x+dx/d*(r+q.z); b.y=q.y+dy/d*(r+q.z); } }
    double near=99.,nx=0.,ny=0.; const auto See=[&](double x,double y,double z) { const double d=std::hypot(x-b.x,y-b.y); if(d<near && std::abs(z-Deck)<3.) { near=d; nx=x; ny=y; } }; See(p.x,p.y,p.z); for(const auto& q:w.others) See(q.x,q.y,q.z);
    switch(o.kind) {
    case Catch::Boot:
        if(At(.7) || At(1.5) || At(3.2) || (touched && o.busy<=0.)) { if(touched) o.busy=1.1; ++o.step; o.pressed=.3; Tell(Say::Squirt,b.x,b.y,b.z+1.45,touched?.7:1.,o.step); } break;
    case Catch::Chest:
        if(At(.55)) Tell(Say::Lid,b.x,b.y,b.z+.6);
        if(At(.8) || (touched && o.busy<=0. && o.age>1.6)) { if(touched) o.busy=1.; ++o.step; o.pressed=.25; Tell(Say::Coins,b.x,b.y,b.z+.7,touched?.5:1.,o.step); } break;
    case Catch::Duck: {
        // Something to bounce on: the higher he comes from, the higher he goes.
        const double top=Deck+1.25; if(foot && !w.Busy() && g.airborne && p.vz<0. && std::hypot(p.x-b.x,p.y-b.y)<1.15 && p.z<b.z+1.35 && p.z>b.z+.5) { p.z=std::max(p.z,b.z+1.25); p.vz=std::clamp(-p.vz*1.02+1.4,7.,11.5); o.pressed=.35; ++o.step; Tell(Say::Squeak,b.x,b.y,top,1.2,o.step); }
        else if(touched && o.busy<=0.) { o.busy=.5; o.pressed=.22; ++o.step; Tell(Say::Squeak,b.x,b.y,top,.8,o.step); }
        for(const auto& q:w.others) if(o.busy<=0. && std::hypot(q.x-b.x,q.y-b.y)<1.1 && q.z>b.z+.8 && q.z<b.z+1.5) { o.busy=.6; o.pressed=.35; Tell(Say::Squeak,b.x,b.y,top,1.,++o.step); }
        break; }
    case Catch::Crab: {
        // Sideways, and always away from whoever is near. He may chase it as long as he likes; when it has had enough it waves and hops in.
        if(o.age<.7) break;
        if(!over && o.age>16. && std::abs(b.x-PierX)>Edge-1.1) { if(o.step<1000) { o.step=1000; o.busy=.9; Tell(Say::Click,b.x,b.y,b.z+.6,1.,2); } if(o.busy<=0.) { b.x=PierX+(b.x>PierX?1.:-1.)*(Edge+.15); o.vx=(b.x>PierX?1.:-1.)*2.2; o.vz=4.6; b.z+=.01; } break; }
        const double away=near<9.?std::atan2(b.y-ny,b.x-nx):b.yaw+Quarter,v=o.age>16.?3.:near<2.4?4.4:near<5.5?2.4:near<9.?1.1:.5; double go=o.age>16.?(b.x>PierX?0.:PI_):away;
        double wx=std::cos(go),wy=std::sin(go); if(o.age<=16.) { wx-=std::max(0.,std::abs(b.x-PierX)-2.4)*.9*(b.x>PierX?1.:-1.); wy-=std::max(0.,b.y-171.5)*.5-std::max(0.,157.-b.y)*.5; const double s=std::sin(o.age*1.7)*.6,q=wx; wx-=wy*s; wy+=q*s; }
        go=std::atan2(wy,wx); const double left=Turned_(go-Quarter-b.yaw),right=Turned_(go+Quarter-b.yaw),turn=std::abs(left)<std::abs(right)?left:right; b.yaw+=std::clamp(turn,-dt*7.,dt*7.);
        if(ground) { const double k=1.-std::exp(-dt*9.); o.vx+=(std::cos(go)*v-o.vx)*k; o.vy+=(std::sin(go)*v-o.vy)*k; }
        if(near<r+.75 && o.busy<=0. && ground) { o.busy=.9; o.vz=4.2; b.z+=.01; o.pressed=.2; ++o.step; Tell(Say::Click,b.x,b.y,b.z+.6,1.,o.step%2); } break; }
    case Catch::Bike: {
        // Nobody sits on it, and still it rings and rides: round once, and off the end again.
        if(At(.35) || At(.62) || At(4.3)) Tell(Say::Bell,b.x,b.y,b.z+1.);
        if(over) { b.pitch=std::max(-1.1,b.pitch-dt*1.8); break; }
        const double v=3.7*Soft((o.age-.5)/.9); if(o.age>4.8) o.step=1; const double side=o.step?Turned_((o.count%2?0.:PI_)-b.yaw)*3.:v/2.3*(o.count%2?1.:-1.); const double turn=std::clamp(side,-2.6,2.6); b.yaw=Turned_(b.yaw+turn*dt*std::min(1.,v)); o.vx=std::cos(b.yaw)*v; o.vy=std::sin(b.yaw)*v; b.roll=std::atan(v*turn/9.8)*.8+.10*std::sin(o.age*9.)*std::exp(-o.age*.8);
        if(!o.step && std::abs(b.x-PierX)>Edge-1.) b.x+=(PierX-b.x)*dt*1.5;
        if(near<1.5 && o.busy<=0. && ground && v>1.) { o.busy=1.; o.vz=5.2; b.z+=.01; Tell(Say::Bell,b.x,b.y,b.z+1.,1.,1); } break; }
    default: break;
    }
}

void Vangst::Leave(double dt)
{
    // What was still there hops back in before the net comes up again; the duck stays about, on the waves.
    if(old.kind==Catch::Nothing) return;
    Thing& o=old; Body& b=o.at; const double was=o.age; o.age+=dt; const double side=b.x>PierX?1.:-1.;
    if(o.step==0) {
        if(was<=0.) { o.vz=5.6; const double d=1.05; o.vx=side*(Edge+1.8-std::abs(b.x-PierX))/d; o.vy=0.; Tell(Say::Hop,b.x,b.y,b.z,1.,int(o.kind)); }
        o.vz-=G*dt; b.x+=o.vx*dt; b.z+=o.vz*dt; b.roll+=side*dt*(o.kind==Catch::Duck?0.:2.6); if(b.z<Deck && std::abs(b.x-PierX)<Edge+Radius[int(o.kind)]*.6) { b.z=Deck; o.vz=1.5; }
        Splashes(o); if(o.kind==Catch::Duck && o.wet) { o.step=1; o.age=1.; } else if(b.z<Sea-2.) o=Thing();
    } else {
        b.z=Sea+.55*b.size*.5+.06*std::sin(clock*1.9)-.5*std::exp(-(o.age-1.)*3.)*std::cos((o.age-1.)*7.); b.roll=.06*std::sin(clock*1.4); b.pitch=.05*std::sin(clock*1.1+1.); b.x+=side*dt*.35*std::exp(-(o.age-1.)*.06); b.y+=dt*.12; b.yaw+=dt*.08; if(o.age>240.) o=Thing();
    }
}

// ------------------------------------------------------------------ who lives down there
double Vangst::Up() const
{
    if(!Octo()) return 0.;
    const double o=t-Lift,rise=1.-std::exp(-3.2*o)*(std::cos(4.5*o)+.711*std::sin(4.5*o));      // out of the deep in one push, a little too far, and back
    return rise*(1.-Soft((o-OctoLong+1.5)/1.4));
}
Vangst::V Vangst::Head() const { const double u=Up(); return {PierX+.18*std::sin(clock*.9)*u,182.3,-6.2+(6.2+1.35)*u+.10*std::sin(clock*1.7)+hop}; }

Vangst::V Vangst::Arm(int i,double u) const
{
    const V h=Head(); const double up=Up(),o=t-Lift,s=i%2?1.:-1.,c=clock*2.1+i*1.7,grab=Soft((o-.6)/1.3)*(1.-Soft((o-OctoLong+2.6)/1.4)),wave=1.+1.2*Soft((o-OctoLong+4.6)/.6)*(1.-Soft((o-OctoLong+2.4)/.6)); const V foot{h.x+s*(i<2?1.6:i<4?2.1:.9),h.y+(i<4?-.5:1.4),h.z-1.6};
    const V low{foot.x+s*1.2,foot.y-.4,foot.z-1.}; V a,b,tip;
    if(i<2) {                                                                         // two hold on to the pier, over the edge, their tips on the planks
        a={PierX+s*4.6,180.6,Deck+2.6*up}; b={PierX+s*4.35,178.3,Deck+1.9}; tip={PierX+s*(4.25-.10*std::sin(c)),176.5,Deck+.22+.10*std::max(0.,std::sin(c*1.3))};
    } else if(i==2) {                                                                 // one waves
        a={foot.x+s*2.2,foot.y+.2,h.z+2.4}; b={foot.x+s*3.1+.5*std::sin(c),181.4,h.z+4.6}; tip={foot.x+s*(2.2-1.1*wave*std::sin(c*1.5)),180.3,h.z+5.9+.3*std::cos(c)};
    } else if(i==3) {                                                                 // and one gives five to whoever comes near
        const double hit=slap<.6?std::exp(-7.*slap)*std::sin(slap*16.):0.; a={PierX+2.9,180.9,Deck+3.4}; b={hand.x+.6,hand.y+2.4,hand.z+1.5}; tip={hand.x+.10*std::sin(c),hand.y+.9*hit,hand.z+.10*std::cos(c)+.5*hit};
    } else {                                                                          // the others dance behind it
        a={foot.x+s*1.6,foot.y+1.,h.z+1.6}; b={foot.x+s*(2.6+.4*std::sin(c)),foot.y+.8,h.z+3.4}; tip={foot.x+s*(1.7+.9*std::sin(c+.6)),foot.y+.2,h.z+4.3+.5*std::cos(c)};
    }
    const V q=Curve(foot,a,b,tip,u); return Mix(Curve(foot,{low.x,low.y,low.z},{low.x,low.y,low.z-1.},{low.x+s*.8,low.y,low.z-1.6},u),q,i<4?grab:up);
}

void Vangst::Rises(Game& g,Werf& w,double dt)
{
    const double o=t-Lift,was=o-dt; const auto At=[&](double when) { return was<when && o>=when; }; const V h=Head(); Pose& p=g.fleet[size_t(g.active)]; slap+=dt;
    // Who is nearest: that is who it looks at and gives its arm to.
    double best=30.; V who{PierX+2.4,176.,Deck}; const auto See=[&](double x,double y,double z) { const double d=std::hypot(x-PierX,y-179.); if(d<best && z>Deck-1.) { best=d; who={x,y,z}; } }; if(!w.Busy()) See(p.x,p.y,p.z); for(const auto& q:w.others) See(q.x,q.y,q.z);
    const double k=1.-std::exp(-dt*6.),goal=std::clamp(std::atan2(who.x-h.x,std::max(1.5,h.y-who.y)),-.9,.9); gaze+=(goal-gaze)*k; gazeUp+=(std::clamp(std::atan2(who.z+1.-h.z-2.8,std::max(2.,h.y-who.y)),-.6,.5)-gazeUp)*k;
    const double reach=Soft((o-3.)/.8); V want{std::clamp(who.x+.35,PierX-4.2,PierX+4.6),std::clamp(who.y+1.05,174.8,179.6),who.z+1.35}; if(best>7.5) want={PierX+2.6+.4*std::sin(clock*1.6),178.6,Deck+3.2}; const double m=1.-std::exp(-dt*4.5); if(o<.3) hand={PierX+3.4,180.4,2.}; hand=Mix(hand,want,m*(.15+.85*reach));
    if(At(.05)) Tell(Say::OctoUp,h.x,h.y,Sea,1.);
    if(At(1.7)) Tell(Say::OctoLaugh,h.x,h.y-2.,h.z+2.);
    if(At(2.6)) { Tell(Say::OctoSpout,h.x,h.y-1.8,h.z+1.,1.); if(g.active==Foot && !w.Busy() && std::abs(p.x-PierX)<Edge && p.y>164. && p.y<EndY && p.z<Deck+2.) { g.crash.kickY-=3.6; p.vz=std::max(p.vz,2.4); g.airborne=true; } }
    // Five! And it jumps along with whoever jumps.
    if(o>3.2 && o<OctoLong-2.8 && slap>1.1) { const auto Touch=[&](double x,double y,double z) { return std::hypot(x-hand.x,y-hand.y)<.8 && std::abs(z+1.35-hand.z)<1.2; }; bool hit=!w.Busy() && Touch(p.x,p.y,p.z); for(const auto& q:w.others) hit=hit || Touch(q.x,q.y,q.z); if(hit) { slap=0.; Tell(Say::Five,hand.x,hand.y,hand.z); hopV=std::max(hopV,3.); } }
    bool leaps=g.active==Foot && !w.Busy() && g.airborne && p.vz>2.5 && best<14.; for(const auto& q:w.others) leaps=leaps || (q.z>Deck+.55 && q.z<Deck+3. && std::hypot(q.x-PierX,q.y-179.)<14.);
    airs=std::max(0.,airs-dt); if(leaps && airs<=0. && o>1.6 && o<OctoLong-2.) { airs=.75; hopV=5.2; }
    const double fell=hop; hopV-=13.*dt; hop+=hopV*dt; if(hop<0.) { if(fell>0. && hopV<-3.) Tell(Say::OctoClap,h.x,h.y,Sea); hop=0.; hopV=0.; }
    if(At(OctoLong-1.5)) Tell(Say::OctoDown,h.x,h.y,Sea);
}

// ------------------------------------------------------------------ every step
void Vangst::Step(Game& g,Werf& w,const Control&,double dt)
{
    clock+=dt; const Pose& p=g.Player(); awake=std::hypot(p.x-PierX,p.y-165.)<260.;
    const double was=t; t=std::min(99.,t+dt); const auto At=[&](double when) { return was<when && t>=when; };
    if(!awake && !scoops) { if(t>=Ready && kind!=Catch::Octopus) { now=Thing(); old=Thing(); } swayX=swayY=vX=vY=0.; fresh=true; if(t>=Lift && was<Lift && kind!=Catch::Octopus) Bring(g,w); return; }
    // The net hangs from the tip and swings.
    const V q=Tip(); if(fresh) { oldTipX=q.x; oldTipY=q.y; fresh=false; }
    const double ax=q.x-oldTipX,ay=q.y-oldTipY; oldTipX=q.x; oldTipY=q.y; swayX-=ax; swayY-=ay; vX+=(-swayX*5.4-vX*1.3)*dt; vY+=(-swayY*5.4-vY*1.3)*dt; swayX+=vX*dt; swayY+=vY*dt; const double wide=std::hypot(swayX,swayY); if(wide>1.3) { swayX*=1.3/wide; swayY*=1.3/wide; }
    if(At(Under*.82)) Tell(Say::Plunge,q.x,q.y,Sea);
    for(int i=0;i<5;i++) if(At(Under+.15+.25*i)) Tell(Say::Bubble,q.x,q.y,Sea,.6+.15*i,i);
    if(At(Under+.40)) Tell(Say::Tug,PierX,MastY,Deck+3.,both?1.4:1.);
    if(At(Lift) && kind!=Catch::Octopus) Bring(g,w);
    if(kind!=Catch::Octopus) {
        if(At(Lift+.02)) Tell(Say::Crank,PierX+(by?WinchX:-WinchX),WinchY,Deck+.9,.8,by);
        if(At(Lift+(High-Lift)*.62)) Tell(Say::Rise,q.x,q.y,Sea);
        if(At(High)) Tell(Say::Creak,PierX,MastY,Deck+4.4);
        if(At(Over)) {
            const V n=Ring(); Tell(Say::Open,n.x,n.y,n.z-1.5);
            if(kind!=Catch::Friend) { now=Thing(); now.kind=kind; now.count=count; now.at={n.x,n.y,n.z-1.95,kind==Catch::Bike?PI_:-Quarter+.5*Wide(count,3),0.,0.,kind==Catch::Duck?1.35:kind==Catch::Boot?.9+.25*Dice(count,4):1.}; if(kind==Catch::Fish) { now.lies=true; now.at.z=Deck; } }
        }
    } else if(Octo()) Rises(g,w,dt);
    Lie(g,w,dt); Leave(dt);
    if(scoops) {
        if(w.on==Werf::None && g.active==Foot && t<Lift+.1) { w.on=Werf::Scooped; w.since=0.; g.swim=g.airborne=false; g.hoist=g.wade=0.; }
        if(t>=Over && w.on==Werf::Scooped) w.Drop(g);
        if(w.on!=Werf::Scooped) scoops=false;
    }
}
}
