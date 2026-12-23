// Something with two on foot. See IslandSamenHand.h.
#include "IslandSamenHand.h"
#include "IslandSim.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace
{
constexpr double Reaches=1.35;                 // from here they slide together by themselves
double Turned2(double a) { return std::remainder(a,6.283185307179586); }
}

double Twosome::Long(Does which)
{
    switch(which) { case Does::Five: return 1.8; case Does::Hug: return 2.8; case Does::Selfie: return 3.2; case Does::Swing: return 1.45; default: return 0.; }
}

// On his own two feet, with nothing else on his hands.
bool Twosome::Free(const Game& g) const
{
    return g.active==Foot && !g.airborne && !g.swim && !g.Hauled() && !g.space.Busy() && !g.toybox.open && !g.romp.Busy() && g.riding<0 && g.throne<=0.;
}

int Twosome::Near(const Game& g) const
{
    if(!Free(g)) return -1;
    const Pose& p=g.fleet[Foot]; int best=-1; double least=4.5;
    for(int i=0;i<samen::Most;i++) {
        const auto& f=g.company.all[size_t(i)];
        if(!f.here || f.rides || f.guest || f.aloft || f.swims || f.still || std::abs(f.z-p.z)>1.3) continue;
        const double d=std::hypot(f.x-p.x,f.y-p.y); if(d<least) { least=d; best=i; }
    }
    return best;
}

void Twosome::Send(Means m)
{
    samen::Event e; e.say=samen::Say::Duo; e.to=uint8_t(with); e.k=uint8_t(what); e.m=uint8_t(m); e.n=m==Throws?thrown:began;
    const Place& a=me; e.x=a.x; e.y=a.y; e.z=a.z; e.yaw=a.yaw; e.a=you.x-a.x; e.b=you.y-a.y; e.c=you.yaw;
    if(m==Begins) e.m|=uint8_t(first?8:0);
    if(out.size()<16) out.push_back(e);
}

bool Twosome::Ask(Does which,int who,Game& g)
{
    if(which<=Does::None || which>=Does::Count || who<0 || who>=samen::Most || !Free(g)) return false;
    if(Busy()) { if(with==who && what==which) return false; Let(g); Ends(g); }
    wants=which; whom=who; tries=0.;
    return true;
}

void Twosome::Begin(Game& g)
{
    const Pose& p=g.fleet[Foot]; const auto& f=g.company.all[size_t(whom)];
    what=wants; with=whom; wants=Does::None; whom=-1; off=-1.; began=clock; beat=0; throwing=false; click=false; pushed=0.; staged=false;
    me={p.x,p.y,p.z,p.yaw}; you={f.x,f.y,f.z,f.yaw};
    // The biggest one carries, whoever of them asked. Between two boys the one who asks has the other one on his back.
    first=what!=Does::Piggyback || grown==bigs[size_t(with)] || grown;
    holds=what==Does::Ball;
    Send(Begins);
}

void Twosome::Let(Game& g)
{
    wants=Does::None; whom=-1;
    if(!Busy() || off>=0.) return;
    Send(LetsGo); off=0.; (void)g;
}

// Both stand on their own feet again. Whoever was carried comes down beside the other, where there is ground and nothing in the way.
void Twosome::Ends(Game& g)
{
    if(what==Does::Piggyback && !first && g.active==Foot) {
        const auto& f=g.company.all[size_t(with)]; Pose& p=g.fleet[Foot];
        if(f.here) for(double side:{.8,-.8,1.3,-1.3,0.}) {
            const double x=f.x-std::sin(f.yaw)*side,y=f.y+std::cos(f.yaw)*side,z=g.Floor(x,y,f.z+.6);
            if(side!=0. && (std::abs(z-f.z)>.7 || g.Obstructed(x,y,z+.05,.3))) continue;
            p.x=x; p.y=y; p.z=std::max(z,f.z-.7); p.yaw=f.yaw; p.speed=p.vz=0.; break;
        }
        g.airborne=false; g.airTime=0.;
    }
    what=Does::None; with=-1; off=-1.; throwing=false; holds=false; click=false;
}

void Twosome::Hears(const samen::Event& e,Game& g)
{
    if(e.say!=samen::Say::Duo || e.from>=samen::Most || int(e.from)==slot || int(e.m>>4)!=slot || e.k<1 || e.k>=int(Does::Count)) return;
    const int who=e.from; const Does which=Does(e.k); const int means=e.m&7;
    if(means==int(LetsGo)) { if(Busy() && with==who && off<0.) off=0.; if(whom==who) { wants=Does::None; whom=-1; } return; }
    if(means==int(Throws)) {
        if(what==Does::Ball && with==who && off<0. && !holds) { throwing=true; thrown=std::abs(int32_t(clock-e.n))<4000?e.n:clock; throws++; }
        return;
    }
    if(means!=int(Begins)) return;
    const Pose& p=g.fleet[Foot];
    // They both asked at the same moment: the one of the lowest number counts.
    if(Busy() && !(with==who && who<slot && Since()<.7)) { if(with!=who) { samen::Event no; no.say=samen::Say::Duo; no.to=e.from; no.k=e.k; no.m=LetsGo; if(out.size()<16) out.push_back(no); } return; }
    const double x=e.x+e.a,y=e.y+e.b;
    const auto& f=g.company.all[size_t(who)];
    if(!Free(g) || !f.here || f.rides || !std::isfinite(x+y+e.z+e.yaw+e.c) || std::hypot(x-p.x,y-p.y)>(which==Does::Ball?14.:4.) || std::abs(e.z-p.z)>2.) {
        samen::Event no; no.say=samen::Say::Duo; no.to=e.from; no.k=e.k; no.m=LetsGo; if(out.size()<16) out.push_back(no); return;
    }
    wants=Does::None; whom=-1; what=which; with=who; first=!(e.m&8); off=-1.; beat=0; throwing=false; holds=false; click=false; pushed=0.; staged=false;
    if(which!=Does::Piggyback) first=false;
    began=std::abs(int32_t(clock-e.n))<3000?e.n:clock;
    me={x,y,p.z,e.c}; you={e.x,e.y,e.z,e.yaw};
}

// The picture that belongs to it: a hug from the side, so that he sees both faces, and a selfie as the camera in their hands sees it.
void Twosome::Shows(Game& g,double looks,double t)
{
    const auto& f=g.company.all[size_t(with)]; const Pose& p=g.fleet[Foot]; Framing& v=g.framing;
    const double big=grown || bigs[size_t(with)]?1.28:1., x=(p.x+f.x)*.5,y=(p.y+f.y)*.5;
    if(what==Does::Dance) { v.x=x; v.y=y; v.z=p.z+.8*big; v.share=.5; v.range=std::max(v.range,.5); return; }
    if((what!=Does::Hug && what!=Does::Selfie && what!=Does::Five) || t>Long(what)-.35) return;
    v.hold=true; v.x=x; v.y=y; v.z=std::min(p.z,f.z)+(what==Does::Selfie?1.02:what==Does::Five?.95:.80)*big; v.away=(what==Does::Hug?2.7:what==Does::Five?3.3:2.05)*big; v.tilt=what==Does::Selfie?-.03:-.10;
    if(what==Does::Selfie) { v.yaw=Turned2((first?me:you).yaw+3.14159265358979); return; }
    // Square to the line between them, on the side where the picture already is.
    const double line=std::atan2(you.y-me.y,you.x-me.x), one=line+1.5707963267949, other=line-1.5707963267949;
    if(!staged) { flank=std::cos(looks-one)>=std::cos(looks-other)?1:-1; staged=true; }
    // For a high five no further than his friend's face asks: it is over in a moment, and then he walks on.
    v.yaw=Turned2(line+(flank>0?1.:-1.)*(what==Does::Five?1.0:1.5707963267949));
}

void Twosome::Step(Game& g,Control& c,double dt)
{
    // On his way to him: a few steps by himself.
    if(wants!=Does::None) {
        const auto& f=g.company.all[size_t(whom)]; const Pose& p=g.fleet[Foot];
        const double far=std::hypot(f.x-p.x,f.y-p.y); tries+=dt;
        const bool ball=wants==Does::Ball;
        if(!f.here || f.rides || f.guest || !Free(g) || tries>3. || far>16.) { wants=Does::None; whom=-1; }
        else if(ball?far>1.4 && far<12.:far<Reaches) Begin(g);
        else {
            const double way=std::atan2(f.y-p.y,f.x-p.x);
            c.viewYaw=way; c.steer=0.; c.brake=ball && far<1.4?1.:0.; c.go=ball && far<1.4?0.:std::clamp(.35+(far-Reaches)*.3,.4,.8);
        }
        return;
    }
    if(!Busy()) return;
    const auto& f=g.company.all[size_t(with)]; Pose& p=g.fleet[Foot];
    if(off>=0.) { off+=dt; if(off>.35) Ends(g); return; }
    if(!f.here || f.rides || f.guest || g.active!=Foot || g.swim || g.space.Busy() || g.rail.aboard>=0) { Let(g); Ends(g); return; }
    const double t=Since(),last=Long(what); const bool moves=std::abs(c.go)+std::abs(c.steer)+std::abs(c.brake)>.3;
    if(last>0. && t>last) { Ends(g); return; }
    if(t<-1. || t>3600.) { Let(g); return; }
    pushed=moves?pushed+dt:0.;
    const bool leaves=c.jump || (c.use && what!=Does::Ball) || (what==Does::Dance && pushed>.35 && t>.8) || (last>0. && pushed>.3 && t>.4) || (what==Does::Ball && std::hypot(f.x-p.x,f.y-p.y)>15.);
    if(leaves && t>.25) { c.jump=c.use=false; Let(g); if(what==Does::Piggyback || what==Does::Hands) return; }
    // Every clap, squeeze, beat and beep.
    const double at=what==Does::Five?(beat==0?Claps:-1.):what==Does::Hug?(beat==0?.72:-1.):what==Does::Dance?beat*.6:what==Does::Selfie?(beat<3?.7+.6*beat:beat==3?2.5:-1.):-1.;
    click=false; if(at>=0. && t>=at) { beat++; moment++; click=what==Does::Selfie && beat==4; }
    switch(what) {
    case Does::Hands:
        if(first) { c.boost=false; break; }
        [[fallthrough]];
    case Does::Piggyback:
        if(first) { c.jump=false; break; }
        // He goes along. The camera is behind both of them.
        p.x=f.x; p.y=f.y; p.z=f.z; p.yaw=f.yaw; p.vz=0.; p.speed=std::hypot(f.vx,f.vy); p.pitch=p.bank=0.;
        if(what==Does::Hands) { const double side=std::sin(Turned2(std::atan2(me.y-you.y,me.x-you.x)-you.yaw))>=0.?.55:-.55; p.x-=std::sin(f.yaw)*side; p.y+=std::cos(f.yaw)*side; const double z=g.Floor(p.x,p.y,f.z+.6); if(std::abs(z-f.z)<.7) p.z=z; }
        g.airborne=g.skydive=g.chute=false; g.airTime=0.; c.go=c.brake=c.steer=0.; c.jump=c.boost=false;
        break;
    case Does::Ball: {
        const double far=std::hypot(f.x-p.x,f.y-p.y),flies=.4+.34+.105*std::min(12.,far);
        if(throwing && Flown()>flies) { throwing=false; holds=!holds; moment++; said=0.; }
        // The button throws it back. Whoever waits a long time has it thrown for him: the game goes on.
        said+=dt;
        if(holds && !throwing && (c.use || said>6.)) { throwing=true; thrown=clock; throws++; Send(Throws); }
        if(c.use) c.use=false;
        if(holds || throwing) { p.yaw+=std::clamp(Turned2(std::atan2(f.y-p.y,f.x-p.x)-p.yaw),-dt*6.,dt*6.); }
        break; }
    default:
        // A moment for the two of them: nobody walks away in the middle of a hug, unless he really wants to.
        c.go=c.brake=c.steer=0.; c.boost=false; p.speed=0.;
        Shows(g,c.viewYaw,t);
        break;
    }
}
}
