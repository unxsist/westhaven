#include "IslandSim.h"
#include "IslandMorgen.h"
#include "IslandRegieHulp.h"
#include "IslandWeet.h"
#include "IslandGeheim.h"
#include <algorithm>
#include <cmath>

namespace island
{
using namespace regie; using namespace regie::hulp;
namespace regie::secret { Prop& Gnome(Scene& s,double x,double y,double z,double yaw,double size,uint32_t coat,uint32_t cap,double up,double nod); }
namespace
{
// Brahms, Wiegenlied (opus 49, 1868): half tones, and how many beats each one lasts. His own lullaby in the bedroom begins with the same line (thuis).
constexpr struct { int tone; double beats; } Song[Morgen::Lamps]={{4,.5},{4,.5},{7,1.5},{4,.5},{4,1.},{7,2.},{4,.5},{7,.5},{12,1.},{11,1.5},{9,.5},{9,1.},{7,1.}};
constexpr double First=1.1,Beat1=.56;
constexpr double Curls=6.3,Lies=8.1;                                 // the dog begins to turn, and lies
V Lamp(const Morgen& e,int k) { const int row=k/2; return k==Morgen::Lamps-1?hulp::Off(e.x,e.y,e.yaw,.75,1.75):hulp::Off(e.x,e.y,e.yaw,14.6-2.3*row,k%2?-1.75:1.75); }
}
double Morgen::Out(int lamp) { double t=First; for(int k=0;k<std::min(lamp,Lamps-1);k++) t+=Song[k].beats*Beat1; return t; }
int Morgen::Tone(int lamp) { return Song[std::clamp(lamp,0,Lamps-1)].tone; }
double Morgen::Dark() const { return !On()?0.:std::max(at<Garden?Soft((at-Garden+.4)/.38):1.-Soft((at-Garden-.25)/.7),Soft((at-Nods+.7)/.7)); }
double Morgen::Words() const { return !On()?0.:Soft((at-Nods-.05)/.5); }

// An open strip of lawn that leads towards the house: free of what others put there, and room behind it for the lens.
bool Morgen::Search(const Game& g)
{
    const Regie& r=g.regie;
    const auto taken=[&](double px,double py,double room) {
        if(r.weet) for(const auto& q:r.weet->things) if(q.here && std::hypot(q.x-px,q.y-py)<room+1.4) return true;
        if(r.geheim) for(const auto& q:r.geheim->spots) if(q.here && std::hypot(q.x-px,q.y-py)<room+1.2) return true;
        return false; };
    double best=1.e9; for(int n=0;n<72;n++) for(double far:{34.,40.,28.,48.,56.}) for(double turn:{.32,-.32,.0,.6}) {
        const double a=n*Pi/36.,px=HomeX+1.05*far*std::cos(a),py=HomeY+far*std::sin(a); if(px<-800. || px>-628. || std::abs(py-HomeY)>86.) continue;
        const double to=std::atan2(HomeY-py,HomeX-px)+turn,h=Surface(px,py); if(h<.6 || std::abs(g.Floor(px,py,h+30.)-h)>.3) continue;
        double bad=std::abs(far-36.)*.02+std::abs(std::abs(turn)-.32); int shut=0;
        for(double e=-6.2;e<=14.7 && shut<4;e+=2.3) for(double s:{-1.75,0.,1.75}) {
            const V p=hulp::Off(px,py,to,e,s); const double z1=Surface(p.x,p.y); if(std::abs(z1-h)>.12*std::abs(e)+.25) shut++;
            else if(g.Obstructed(p.x,p.y,z1+.1,.45,2.2) || std::abs(g.Floor(p.x,p.y,z1+3.)-z1)>.35) shut++;
            else if(e>-1. && taken(p.x,p.y,.5)) shut++;
            bad+=.3*std::abs(z1-h); }
        if(shut || bad>=best) continue;
        best=bad; x=px; y=py; z=h; yaw=to; }
    return best<1.e8;
}

void Morgen::Begin(Game& g,int which)
{
    side=which; at=0.; lies=skip=false; cuts++; Regie& r=g.regie;
    // Whatever he rode stays where it is; what hung in the air stands at home again.
    if(g.active!=Foot) { const Vehicle was=g.active; Pose& p=g.fleet[was]; p.speed=p.vz=0.; const bool up=g.airborne || g.flightTime>=0. || p.z-Surface(p.x,p.y)>3.; g.SetActiveForTest(Foot); if(up) g.fleet[was]=Game::Home(was); }
    found=Search(g); if(!found) { at=Garden; }
    const V me=hulp::Off(x,y,yaw,-.55,side?-1.9:-.95);
    if(found) { g.Teleport(me.x,me.y,yaw+.35); r.Off(); }
    r.scene.Clear();
}

void Morgen::After(Game& g,double dt)
{
    if(!On()) return;
    Regie& r=g.regie; const double was=at; at+=dt;
    if(at<Garden) {
        Pose& me=g.fleet[Foot]; const V p=hulp::Off(x,y,yaw,-.55,side?-1.9:-.95); g.airborne=g.swim=false; me.x=p.x; me.y=p.y; me.z=Surface(p.x,p.y); me.speed=me.vz=me.pitch=me.bank=0.; me.yaw=yaw+(at<Curls?.25:.75);
        if(g.pet.on) {
            // Three times round, and down.
            const double u=Clamp01((at-Curls)/(Lies-Curls)),e=yaw+Pi*.5+2.*Pi*3.*Soft(u),w=.22*Bump(u); const V d=hulp::Off(x,y,yaw,.15+w*std::cos(e),.55+w*std::sin(e)); g.pet.Place(g,d.x,d.y,Surface(d.x,d.y),e); g.pet.speed=u>0. && u<1.?1.1:0.;
            auto& m=g.pet.mood; m={}; m.sit=at<Curls?1.:0.; m.wag=at<Curls?.8:.3*(1.-u); if(at>=Lies) { m.lie=1.; m.wag=0.; m.sleep=at>Lies+.45?1.:0.; } if(at<Curls) { const V l=Lamp(*this,std::min(Lamps-1,int(at*1.6))); g.pet.looks=true; g.pet.lookX=l.x; g.pet.lookY=l.y; g.pet.lookZ=z+1.; } else g.pet.looks=false; }
        Draw(g);
        for(int k=0;k<Lamps;k++) if(was<Out(k) && at>=Out(k)) { const V l=Lamp(*this,k); r.Say(Hear::Puff,l.x,l.y,z+1.,.5,k); r.Say(Hear::Note,l.x,l.y,z+1.2,1.1,Tone(k)); r.Say(Hear::Twinkle,l.x,l.y,z+2.,.4,k); }
        return;
    }
    if(!lies) {
        // His own bed: the way thuis made it, with the photographs of today over his head.
        lies=true; cuts++; r.scene.Clear(); double bx=0.,by=0.,bz=0.,turn=0.; const int bed=side?1:0;
        if(!g.slaap.On() && Slaap::Beside(g,bed,bx,by,bz,turn)) { if(g.active!=Foot) g.SetActiveForTest(Foot); g.Teleport(bx,by,turn); Pose& me=g.fleet[Foot]; me.x=bx; me.y=by; me.z=bz; me.yaw=turn; me.speed=me.vz=0.; g.swim=g.airborne=false; g.hoist=0.; g.feetX=bx; g.feetY=by; if(g.slaap.Begin(g,"bed")) { g.hoist=.001; g.slaap.at=1.; } }
    }
    r.scene.Clear();
}

Morgen::Lens Morgen::View(const Game&) const
{
    const double u=Soft(at/Garden); const V p=hulp::Off(x,y,yaw,-6.6+1.0*u,.35); return {p.x,p.y,std::max(z,Surface(p.x,p.y))+1.55-.12*u,yaw,.035+.035*Bump((at-2.)/6.),74.};
}

void Morgen::Draw(Game& g)
{
    Scene& s=g.regie.scene; s.Clear(); const double t=at;
    int now=0; while(now<Lamps && t>=Out(now)) now++;                       // how many are out
    for(int k=0;k<Lamps;k++) {
        const V l=Lamp(*this,k); const double h=Surface(l.x,l.y),e=t-Out(k),on=e<0.?1.:std::max(0.,1.-e/.16),sway=.05*std::sin(t*1.7+k)+(e>=0. && e<1.4?.35*std::exp(-2.6*e)*std::sin(e*11.):0.);
        { regie::Prop& p=s.Put(regie::Model::Pole,l.x,l.y,h,yaw,.55); p.round=.12; p.tall=1.6; }
        { regie::Prop& p=s.Put(regie::Model::Lantern,l.x,l.y,h+1.18,yaw+k,.62); p.tint=Bright[k%7]; p.glow=.08+.92*on; p.roll=sway; }
        if(on>.01 && (k>=6 || k==now)) s.Light(l.x,l.y,h+1.3,0xffc873u,1.1*on,7.);
        // What was in it goes up and stays there: thirteen stars, a heart over the house.
        if(e>0.) {
            const double q=2.*Pi*((k*5)%Lamps)/Lamps,hx=16.*std::pow(std::sin(q),3.)*.42,hz=(13.*std::cos(q)-5.*std::cos(2.*q)-2.*std::cos(3.*q)-std::cos(4.*q))*.42; const V far=hulp::Off(x,y,yaw,42.,-6.5+hx); const double zz=z+15.5+hz,u=Soft(e/2.3),curl=.9*Bump(u);
            const double px=Mix(l.x,far.x,u*u)+curl*std::cos(e*5.),py=Mix(l.y,far.y,u*u)+curl*std::sin(e*5.),pz=Mix(h+1.35,zz,u),size=Mix(.16,1.05,u*u)*(1.+.10*std::sin(t*3.+k*1.7)); regie::Prop& p=s.Put(regie::Model::Star,px,py,pz,yaw+Pi+.25*std::sin(t*.8+k),size); p.tint=0xffe27au; p.glow=1.;
            if(u<.95) for(int j=1;j<4;j++) { const double b=Soft(std::max(0.,e-.09*j)/2.3); regie::Prop& w=s.Put(regie::Model::Spark,Mix(l.x,far.x,b*b)+.9*Bump(b)*std::cos((e-.09*j)*5.),Mix(l.y,far.y,b*b)+.9*Bump(b)*std::sin((e-.09*j)*5.),Mix(h+1.35,zz,b),t*3.+j,size*(.5-.1*j)); w.tint=0xfff0b0u; w.glow=1.; }
        }
    }
    // The moon looks on from beside the house, and nods off.
    { const V m=hulp::Off(x,y,yaw,46.,17.); const double nod=t>Lies?.14*Soft((t-Lies)/.8):0.; regie::Prop& p=s.Put(regie::Model::Moon,m.x,m.y,z+11.+2.6*Soft(t/7.),std::atan2(y-m.y,x-m.x),3.3); p.glow=.75; p.roll=.06*std::sin(t*.7)+nod; }
    // The gnome: beside a lamp just when its note comes, and puff.
    const int next=std::min(now,Lamps-1); const double from=next?Out(next-1)+.12:-1.2,till=Out(next)-.10,u=t>=Out(Lamps-1)?1.:Clamp01((t-from)/std::max(.05,till-from));
    const auto by=[&](int k) { const V l=Lamp(*this,k); return hulp::Off(l.x,l.y,yaw,-.35,k==Lamps-1?-.55:k%2?.55:-.55); };
    const V a=next?by(next-1):hulp::Off(x,y,yaw,17.5,0.),b=by(next),l=Lamp(*this,next); const double e=t-Out(Lamps-1); V p{Mix(a.x,b.x,Soft(u)),Mix(a.y,b.y,Soft(u))}; const double hops=std::max(1.,std::round(std::hypot(b.x-a.x,b.y-a.y)/1.6));
    double up=u<1.?.42*std::abs(std::sin(Pi*hops*u)):0.,nod=0.,look=u<.7?std::atan2(b.y-a.y,b.x-a.x):std::atan2(l.y-p.y,l.x-p.x),size=.95,sq=1.;
    for(int k=std::max(0,now-1);k<std::min(Lamps,now+1);k++) { const double d=t-Out(k); if(d>-.16 && d<.2) nod=.42*Bump((d+.16)/.36); }
    if(e>.35) {
        // Round three times as well, and down against the dog.
        const V d=hulp::Off(x,y,yaw,.35,1.15); const double w=Soft((e-.35)/.55),r3=Clamp01((e-.35)/1.1); p={Mix(b.x,d.x,w),Mix(b.y,d.y,w)}; up=.3*std::abs(std::sin(Pi*3.*r3))*(r3<1.); look=yaw+Pi+2.*Pi*3.*Soft(r3); sq=1.-.30*Soft((e-1.4)/.35); nod=.30*Soft((e-1.4)/.35); size=.95;
    }
    regie::Prop& body=regie::secret::Gnome(s,p.x,p.y,Surface(p.x,p.y),look,size,0x2f8fe8u,0xe8463cu,up,nod); body.squash=sq; s.props[s.props.size()-2].z-=.76*size*(1.-sq);       // his cap goes down with him
    // Everybody sleeps.
    if(t>Lies+.5) for(int k=0;k<4;k++) { const double q=std::fmod(t*.42+k*.25,1.); const V d=hulp::Off(x,y,yaw,.3,k%2?1.15:.5); s.Put(regie::Model::Zed,d.x+.25*q,d.y,z+(k%2?.95:.6)+.9*q,yaw+Pi,.17*Bump(q)).tint=0xbfe0ffu; }
    if(!g.pet.on) { const V d=hulp::Off(x,y,yaw,.15,.45); regie::Prop& m=s.Put(regie::Model::Sheep,d.x,d.y,Surface(d.x,d.y),yaw+Pi*.5+2.*Pi*3.*Soft((t-Curls)/(Lies-Curls)),.62); m.squash=t>Lies?.72+.03*std::sin(t*1.6):1.; }
}
}
