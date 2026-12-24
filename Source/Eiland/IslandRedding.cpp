// The lifeboat on the oil rig (IslandRedding.h): where it is so many seconds after somebody stepped in, who sits in it, and the two valves of the flame.
#include "IslandSim.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace
{
constexpr double PI_=3.14159265358979,G=9.81,Slip=4.6,Zee=Redding::Deep+.35;          // Slip: how fast it gathers speed on the slide; Zee: its middle when it floats
constexpr double Dive=1.7,OutX=15.5,OutU=7.5,OutW=9.5,Rock=3.2,Turn_=5.5,Sail=8.2,Hook=1.3,Hoist=7.4,Back=5.2,Reach=13.6,High=6.4,Over=3.;
double Soft(double k) { k=std::clamp(k,0.,1.); return k*k*(3.-2.*k); }
struct Flow { double p,v; };
Flow Hermite(double p0,double v0,double p1,double v1,double T,double u)
{
    const double q=u*u,c=q*u,a=v0*T,b=v1*T;
    return {(2.*c-3.*q+1.)*p0+(c-2.*q+u)*a+(3.*q-2.*c)*p1+(c-q)*b,((6.*q-6.*u)*p0+(3.*q-4.*u+1.)*a+(6.*u-6.*q)*p1+(3.*q-2.*u)*b)/T};
}
struct Line { double fast,ex,ez,ux,uz,fall,sx,sw,ox,lx,rx,ru; };                      // the numbers of the trip that follow from the slide
Line Work()
{
    Line l{}; l.fast=std::sqrt(2.*Slip*Redding::Rail); l.ex=std::cos(Redding::Slope)*Redding::Rail; l.ez=Redding::LieZ-std::sin(Redding::Slope)*Redding::Rail;
    l.ux=l.fast*std::cos(Redding::Slope); l.uz=-l.fast*std::sin(Redding::Slope);
    l.fall=(l.uz+std::sqrt(l.uz*l.uz+2.*G*(l.ez-Zee)))/G; l.sx=l.ex+l.ux*l.fall; l.sw=l.uz-G*l.fall;
    l.ox=l.sx+OutX; l.lx=l.ox+OutU*2.*OutW/G; l.ru=3.+4.5*std::exp(-1.4*Rock); l.rx=l.lx+3.*Rock+4.5*(1.-std::exp(-1.4*Rock))/1.4; return l;
}
const Line& L() { static const Line l=Work(); return l; }
}

Redding::Redding()
{
    Slides=Waits+std::sqrt(2.*Rail/Slip); Falls=Slides+L().fall; Under=Falls+Dive; Leaps=Under+2.*OutW/G; Rocks=Leaps+Rock; Turns=Rocks+Turn_; Sails=Turns+Sail; Hangs=Sails+Hook; Up=Hangs+Hoist; Home=Up+Back;
    deck={RigX,RigY,RigDeck};
}

void Redding::Stand(Game& g)
{
    const double x=RigX+HatchX,y=RigY+LieY,high=RigDeck+Platform,foot=y+1.75+33.*.262,mid=x-.03;
    const auto Rail=[&](double cx,double cy,double hx,double hy) { g.walls.push_back({cx,cy,hx,hy,high+1.1,high-.2}); };
    g.walls.push_back({x,y,1.25,1.75,high,high-.25,true}); g.stairs.push_back({mid,foot,RigDeck,mid,y+1.75,high,.72});
    // The rails as they are drawn: open over the whole width of the stairs, and towards the boat.
    Rail(x,y-1.72,1.25,.05); Rail(x-1.025,y+1.72,.175,.05); Rail(x+1.,y+1.72,.2,.05); Rail(x-1.22,y,.05,1.75); for(double s:{-1.,1.}) Rail(x+1.23,y+s*1.25,.05,.45);
    // The handrails of the stairs, that go up with them; and low down, where he cannot stand under the steps, they are closed to the deck.
    constexpr int Parts=9; const double part=(foot-y-1.75)/Parts; for(int k=0;k<Parts;k++) { const double z=RigDeck+Platform*(k+.5)/Parts; for(double s:{-1.,1.}) g.walls.push_back({mid+s*.80,foot-part*(k+.5),.05,part*.5,z+1.2,k<4?RigDeck-.1:z-.8}); }
    g.stairs.push_back({RigX+LieX-3.93,RigY+LieY,RigDeck+LieZ+1.10,RigX+LieX+7.97,RigY+LieY,RigDeck+LieZ-6.63,1.25});              // without the boat it is a slide for whoever dares
}

Redding::Body Redding::Where(double at) const
{
    const Line& l=L(); Body b; double x=0.,y=0.,z=LieZ; b.pitch=-Slope;
    if(at<Waits || at>=Home) { if(at<Waits && at>Waits-.5) z+=.02*std::sin(at*60.); }                                     // it trembles before it goes
    else if(at<Slides) { const double s=.5*Slip*(at-Waits)*(at-Waits); x=std::cos(Slope)*s; z-=std::sin(Slope)*s; }
    else if(at<Falls) { const double k=at-Slides; x=l.ex+l.ux*k; z=l.ez+l.uz*k-.5*G*k*k; b.pitch=std::atan2(l.uz-G*k,l.ux); }
    else if(at<Under) { const double u=(at-Falls)/Dive; const Flow X=Hermite(l.sx,l.ux,l.ox,OutU,Dive,u),Z=Hermite(Zee,l.sw,Zee,OutW,Dive,u); x=X.p; z=Z.p; b.pitch=std::atan2(Z.v,X.v); }
    else if(at<Leaps) { const double k=at-Under; x=l.ox+OutU*k; z=Zee+OutW*k-.5*G*k*k; b.pitch=std::atan2(OutW-G*k,OutU); b.roll=.5*std::sin(k/(Leaps-Under)*PI_)*(count%2?1.:-1.); }
    else {
        const double r=at-Leaps,calm=Soft((at-Leaps)/4.),swell=calm*(1.-Soft((at-Sails)/Hook));
        if(at<Rocks) { x=l.lx+3.*r+4.5*(1.-std::exp(-1.4*r))/1.4; b.roll=.25*std::exp(-.8*r)*std::sin(r*4.); }
        else if(at<Turns) { const double u=(at-Rocks)/Turn_; const Flow X=Hermite(l.rx,l.ru,l.rx-4.,-4.5,Turn_,u),Y=Hermite(0.,0.,17.,0.,Turn_,u); x=X.p; y=Y.p; b.yaw=std::atan2(Y.v,X.v); if(b.yaw<-.5) b.yaw+=2.*PI_; b.roll=.16*std::sin(u*PI_); }
        else if(at<Sails) { const double u=(at-Turns)/Sail; const Flow X=Hermite(l.rx-4.,-4.5,Reach,-.7,Sail,u),Y=Hermite(17.,0.,0.,0.,Sail,u); x=X.p; y=Y.p; b.yaw=std::atan2(Y.v,X.v); if(b.yaw<0.) b.yaw+=2.*PI_; }
        else { const double k=std::min(1.,(at-Sails)/Hook); x=Reach-.7*Hook*.5*(1.-(1.-k)*(1.-k))*(1.-Soft((at-Hangs)/2.)); b.yaw=PI_; }
        z=Zee; b.pitch=0.;
        if(at<Rocks+1.5) { const double fade=1.-Soft((at-Rocks)/1.5); z-=OutW/5.*std::exp(-1.5*r)*std::sin(5.*r)*fade; b.pitch=-std::atan2(OutW,OutU)*std::exp(-2.2*r)*std::cos(5.*r)*fade; }
        const double sea=at+held; z+=swell*.13*std::sin(sea*1.7); b.pitch+=swell*.035*std::sin(sea*1.7+1.); b.roll+=swell*.05*std::sin(sea*1.2);      // it bobs on while it waits
        if(at>=Hangs) {
            const double k=std::min(1.,(at-Hangs)/Hoist),h=k*k*k*(k*(k*6.-15.)+10.); z=Zee+(High-Zee)*h; b.yaw=PI_+PI_*Soft((k-.35)/.65); b.roll=.05*std::sin(at*1.9)*std::sin(k*PI_); b.pitch=.04*std::sin(at*1.4)*std::sin(k*PI_);
            if(at>=Up) { const double q=(at-Up)/Back; b.yaw=0.; x=Reach*(1.-Soft(q/.92)); const double d=Soft((q-.55)/.45); z=High+(LieZ-High)*d; b.pitch=-Slope*Soft((q-.45)/.5); b.roll=0.; }
        }
    }
    b.at={deck.x+LieX+x,deck.y+LieY+y,deck.z+z}; return b;
}

double Redding::Speed(double at) const { const Body a=Where(at-.02),b=Where(at+.02); return std::hypot(b.at.x-a.at.x,b.at.y-a.at.y,b.at.z-a.at.z)*25.; }
// The hook hangs high until the boat comes sailing back; it is lowered to where the boat will lie, takes it, and goes up with it.
double Redding::Rope(double at) const
{
    const double park=Beam-High-Over;
    if(at<Rocks || at>=Home+1.5) return park;
    if(at<Hangs) return park+(Beam-Zee-Over-park)*Soft((at-Rocks)/(Sails-Rocks-1.));
    if(at<Home) return Beam-(Where(at).at.z-deck.z)-Over;
    return Beam-LieZ-Over+(park-Beam+LieZ+Over)*Soft((at-Home)/1.5);
}
double Redding::Trolley(double at) const { return at<Slides || at>=Home?LieX:at<Hangs?LieX+Reach*Soft((at-Slides)/5.)+(at>Sails?Where(at).at.x-deck.x-LieX-Reach:0.)*Soft((at-Sails)/Hook):Where(at).at.x-deck.x; }

Redding::V Redding::Point(const Body& b,double x,double y,double z) const
{
    const double cy=std::cos(b.yaw),sy=std::sin(b.yaw),cp=std::cos(b.pitch),sp=std::sin(b.pitch),cr=std::cos(b.roll),sr=std::sin(b.roll);
    const double ry=y*cr-z*sr,rz=y*sr+z*cr,fx=x*cp-rz*sp,fz=x*sp+rz*cp;                // rolled, then the nose up, then turned
    return {b.at.x+fx*cy-ry*sy,b.at.y+fx*sy+ry*cy,b.at.z+fz};
}
Redding::V Redding::Sits(int which,double at) const { return Point(Where(at),1.32,which?.56:-.56,-.34); }
double Redding::Flame() const { const double one=burst<4.?std::sin(PI_*std::pow(burst/4.,.45)):0.,two=both<6.5?Soft(both/.5)*(1.-Soft((both-4.6)/1.9)):0.; return 1.+1.3*one+4.2*two; }

// ------------------------------------------------------------------ what it means to him
Redding::Offer Redding::Near(const Game& g,int* which) const
{
    if(g.active!=Foot || g.airborne) return Offer::Nothing;
    if(g.Swimming()) { const Pose& p=g.fleet[size_t(Foot)]; const Body b=Now(); return Floats() && !(Other(0) && Other(1)) && p.z>b.at.z-3. && std::hypot(p.x-b.at.x,p.y-b.at.y)<Climbs?Offer::In:Offer::Nothing; }
    const Pose& p=g.fleet[size_t(Foot)]; const double x=p.x-deck.x,y=p.y-deck.y,z=p.z-deck.z;
    if(std::abs(x)>36. || std::abs(y)>26. || z<-2. || z>9.) return Offer::Nothing;
    if(z>Platform-.6 && std::hypot(x-HatchX,y-LieY)<2.3) return !Away() || t<Waits-.35?Offer::In:Offer::Nothing;
    for(int k=0;k<2;k++) if(z<1.5 && std::hypot(x-ValveX[k],y-ValveY[k])<2.1) { if(which) *which=k; return turned[k]>.8?Offer::Valve:Offer::Nothing; }
    return Offer::Nothing;
}

bool Redding::Use(Game& g,Werf& w)
{
    int k=0;
    switch(Near(g,&k)) {
    case Offer::In:
        place=Away() && Other(0)?1:0;                                                                                       // somebody sits in it already: beside him
        missed=0; if(!Away()) { t=held=0.; ++count; mates.fill(-1); w.told.push_back({Goes,0,0.,double(count),0.,0.}); }
        w.told.push_back({Sitting,(g.words.me&7)|place<<3|1<<4,0.,0.,0.,0.});
        Tell(Say::Aboard,Point(Now(),-4.2,0.,0.)); return true;
    case Offer::Valve: Turn(k); w.told.push_back({Burns,k,double(colour),0.,0.,0.}); return true;
    default: return false;
    }
}

void Redding::Turn(int which)
{
    turned[which]=0.; const V at{deck.x+ValveX[which],deck.y+ValveY[which],deck.z+1.4};
    if(turned[1-which]<2.4 && both>8.) { both=0.; Tell(Say::Both,at,1.,which); }
    else { colour=(colour+1)%6; burst=0.; Tell(Say::Flame,at,1.,colour); }
}

void Redding::Hear(int kind,int which,double a)
{
    if(!std::isfinite(a)) return;
    if(kind==Sitting) { mates[size_t(which&7)]=which>>4&1?int8_t(which>>3&1):int8_t(-1); return; }
    if(kind==Holds) { if(Away() && t<Hangs) { waits=1.3; if(std::abs(a-t)<4.) t+=std::clamp(a-t,-.04,.04); } return; }
    if(kind==Goes) { if(!Away()) { t=held=0.; ++count; mates.fill(-1); Tell(Say::Aboard,Point(Now(),-4.2,0.,0.)); } }
    if(kind==Burns && which>=0 && which<2) { Turn(which); if(both>.01) colour=std::clamp(int(a+.5),0,5); }
}

// Out of it: on the landing while it still lies there, else over the side with a jump.
void Redding::Leave(Pose& p) const
{
    const Body b=Now();
    if(!Away() || t<Waits || t>Home-1.2) { p.x=deck.x+HatchX-.2; p.y=deck.y+LieY; p.z=deck.z+Platform+.02; p.yaw=0.; p.vz=0.; return; }
    const V o=Point(b,-.6,(place?1.:-1.)*2.3,.6); p.x=o.x; p.y=o.y; p.z=std::max(o.z,deck.z+Deep+.4); p.yaw=b.yaw+(place?1.:-1.)*PI_*.5; p.vz=4.5;
}

// The yellow rail round the deck, as Tools/plek/rig.py draws it, with its gate for the slide. It holds whoever walks; over it he can jump, into the sea.
// What flies or drives here goes over the edge as it always did.
bool Redding::Rim(double x,double y,double z,double radius) const
{
    constexpr double X=32.85,Y=23.85,Thick=.06; const double dx=x-deck.x,dy=y-deck.y;
    if(radius>.5 || z>deck.z+1.08 || z<deck.z-1.5 || std::abs(dx)>X+1. || std::abs(dy)>Y+1.) return false;
    if(std::abs(std::abs(dy)-Y)<radius+Thick && std::abs(dx)<X+Thick+radius) return true;
    return std::abs(std::abs(dx)-X)<radius+Thick && std::abs(dy)<Y+Thick+radius && !(dx>0. && dy>-7.7 && dy<-3.5);
}

bool Redding::Solid(double x,double y,double z,double radius,double tall) const
{
    if(Rim(x,y,z,radius)) return true;
    // Where it lies on its slide. On its way it is nobody's wall: it goes too fast to get out of its way, and a swimmer it only rocks.
    if(Away() && t>Waits) return false;
    const double dx=x-deck.x-LieX,dy=std::abs(y-deck.y-LieY); if(dy>1.5+radius || dx<-4.3*std::cos(Slope)-radius || dx>4.4*std::cos(Slope)+radius) return false;
    const double mid=deck.z+LieZ-dx*std::tan(Slope); return z<mid+1.5 && z+tall>mid-1.4;
}

// Somebody swims by the rig: there is no other way up. It comes down for him, and at its rope it waits until he sits in it.
void Redding::Fetch(const Game& g,Werf& w,double dt)
{
    rest=Away()?0.:rest+dt; waits=std::max(0.,waits-dt);
    const Pose& p=g.fleet[size_t(Foot)]; const bool swims=g.Swimming() && g.tide==0. && std::abs(p.x-deck.x)<33.+Round_ && std::abs(p.y-deck.y)<24.+Round_;
    wet=swims?wet+dt:std::max(0.,std::min(wet,6.)-dt); if(wet<=0.) missed=0;
    if(!swims) return;
    if(!Away() && t>=Home+2. && wet>1.6 && rest>4.+30.*missed) { t=held=0.; ++count; ++missed; mates.fill(-1); w.told.push_back({Goes,0,0.,double(count),0.,0.}); Tell(Say::Aboard,Point(Now(),-4.2,0.,0.)); }
    if(Away() && t>Rocks && t<Hangs && held<(Other(0) || Other(1)?35.:80.) && !(Other(0) && Other(1))) { waits=1.3; if((says-=dt)<=0.) { says=.5; w.told.push_back({Holds,0,t,0.,0.,0.}); } }
}

void Redding::Step(Game& g,Werf& w,const Control&,double dt)
{
    Fetch(g,w,dt);
    burst+=dt; both+=dt; for(int k=0;k<2;k++) { turned[k]+=dt; if(turned[k]<1.6) wheel[k]+=dt*9.*(1.-turned[k]/1.6); }
    if(t>=Home+2.) { mates.fill(-1); return; }
    // It comes to rest at its rope as long as somebody still has to climb in.
    const double want=waits>0. && t<=Sails?std::clamp((Sails-t)/1.5,0.,1.):1.; pace=std::min(want,pace+dt*.9); held+=dt*(1.-pace);
    const double was=t; t+=dt*pace; if(pace<.35 && (toots-=dt)<=0.) { toots=5.; Tell(Say::Toot,Now().at); }
    const auto Over_=[&](double at) { return was<at && t>=at; }; const Body b=Now(); const V sea{b.at.x,b.at.y,deck.z+Deep};
    for(int k=0;k<3;k++) if(Over_(.02+Lamp*(k+1)*.98)) Tell(Say::Lamp,b.at,1.,k);
    if(Over_(Waits)) Tell(Say::Go,b.at);
    if(Over_(Falls-.03)) Tell(Say::Dive,sea,1.);
    if(Over_(Under-.03)) Tell(Say::Burst,sea,.9,Guest());
    if(Over_(Leaps-.02)) Tell(Say::Fall,sea,.75);
    if(Over_(Leaps+1.25)) Tell(Say::Bob,sea,.4);
    if(Over_(Hangs-.25)) Tell(Say::Hook,b.at);
    if(Over_(Hangs+.2)) Tell(Say::Lift,b.at);
    if(Over_(Home-.05)) Tell(Say::Dock,b.at);
}
}
