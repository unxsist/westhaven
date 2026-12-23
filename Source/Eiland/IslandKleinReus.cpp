#include "IslandSim.h"
#include "IslandCrash.h"
#include "IslandKleinIn.h"
#include "IslandTraffic.h"
#include <algorithm>
#include <cmath>

// As big as a tower: nobody is ever under his feet, a car rides along in his hand, the cruise ship is his bath toy. See IslandKleinIn.h.
namespace island
{
using namespace klein;
namespace
{
constexpr double Pi=3.14159265358979323846;
double Zacht3(double k) { k=std::clamp(k,0.,1.); return k*k*(3.-2.*k); }
}

// Whoever is in front of his feet goes aside, always to the side where he already is: so nobody jumps from left to right while the giant steps over him.
bool Klein::Opzij(const Game& g,double& x,double& y,double z,double half,double ver) const
{
    const Pose& p=g.fleet[Foot]; if(z>p.z+.35*Hoog*size || z<p.z-16.) return false;
    const double k=Voet()*(in?in->groei:1.),c=std::cos(p.yaw),s=std::sin(p.yaw),dx=x-p.x,dy=y-p.y,langs=dx*c+dy*s,dwars=dy*c-dx*s,a=std::abs(langs),l=std::abs(dwars),lang=VoetLang*k+half;
    if(a>=lang+ver) return false;
    const double breed=(VoetBreed*k+half)*(a<=lang?1.:Zacht3(1.-(a-lang)/ver)); double to=breed;
    if(ver>0.) { if(l>=2.*breed || breed<1.e-6) return false; to=breed+l*l/(4.*breed); } else if(l>=breed) return false;
    if(dwars<0.) to=-to;
    x=p.x+langs*c-to*s; y=p.y+langs*s+to*c; return true;
}

bool Klein::Draagt(int car) const { return in && in->reus.wagen==car; }

void Klein::Weg(const Game& g,RoadNetwork& roads) const
{
    if(size<=1.5) return;
    const Pose& p=g.fleet[Foot]; if(p.z-Surface(p.x,p.y)>6.) return;
    RoadNetwork::Lump voet; voet.at=p; const double groot=Voet()*(in?in->groei:1.); voet.halfL=VoetLang*groot; voet.halfW=VoetBreed*groot+.3; roads.built.push_back(voet);
}

namespace klein
{
P3 Reus::Hand(const Game& g) const
{
    const Pose& p=g.fleet[Foot]; const double s=g.klein.size*g.klein.in->groei,c=std::cos(p.yaw),d=std::sin(p.yaw); return {p.x+(c*.21-d*.15)*s,p.y+(d*.21+c*.15)*s,p.z+(.73-.34*Zacht3(zakt))*s};      // the palm of his right hand as it is drawn: IslandGrijp.inl, EHolds::Flat
}

int Reus::Bij(const Game& g) const
{
    if(wagen>=0 || !g.crash.roads) return -1;
    const Pose& p=g.fleet[Foot]; const double x=p.x+7.*std::cos(p.yaw),y=p.y+7.*std::sin(p.yaw); int best=-1; double near=10.5;
    const auto& all=g.crash.roads->Cars();
    for(int i=0;i<int(all.size());i++) { const Pose& q=all[size_t(i)].p; if(all[size_t(i)].loose || std::abs(q.x-x)>near || std::abs(q.y-y)>near || std::abs(q.z-p.z)>5.) continue; const double d=std::hypot(q.x-x,q.y-y); if(d<near) { near=d; best=i; } }
    return best;
}

bool Reus::Use(Game& g)
{
    const Pose& p=g.fleet[Foot];
    if(wagen>=0) {
        if(omlaag || til<.99) return true;
        // Only where there is land before his feet; in the water he keeps it.
        const double x=p.x+7.5*std::cos(p.yaw),y=p.y+7.5*std::sin(p.yaw); if(Surface(x,y)<.2) { g.crash.roads->Car(wagen).honk=.5; return true; }
        omlaag=true; van={x,y,Surface(x,y)}; vanYaw=Wrap(p.yaw+Pi*.5); g.sound=Cue::Switch; return true;
    }
    if(const int i=Bij(g);i>=0) {
        zit=false; wagen=i; til=0.; los=0.; omlaag=false; ++getild; Driver& d=g.crash.roads->Car(i); van={d.p.x,d.p.y,d.p.z}; g.klein.Wijk(g,van.x,van.y,van.z,1.6,22.); vanYaw=d.p.yaw; g.crash.roads->Leave(i); d.honk=.7; d.p.speed=0.; g.sound=Cue::Switch; return true;
    }
    if(!zit && g.klein.in->lijf.doet==Doet::Drijft) return true;
    zit=!zit; if(zit) ++zitten;
    return true;
}

void Reus::Laat(Game& g)
{
    if(wagen>=0 && g.crash.roads) { Pose& q=g.crash.roads->Car(wagen).p; q.x=van.x; q.y=van.y; q.z=std::max(0.,Surface(van.x,van.y)); q.pitch=q.bank=0.; if(!g.crash.roads->Return(wagen)) g.crash.roads->Respawn(wagen,g.fleet[Foot]); }
    wagen=-1; til=los=0.; omlaag=false; zit=false; zakt=0.; stil.clear();
}

double Reus::Romp(const Pose& p,double r,double& nx,double& ny) const
{
    const double c=std::cos(schip.yaw),s=std::sin(schip.yaw),dx=p.x-LinerX-schip.x,dy=p.y-LinerY-schip.y,u=dx*c+dy*s,v=dy*c-dx*s;
    const auto af=[](double a,double b) { const double l=Voyage::Length*.5,k=std::abs(b)/l,half=k<.62?24.:24.*std::sqrt(std::max(0.,1.-(std::min(1.,k)-.62)/.38)); return std::max(std::abs(a)-half,std::abs(b)-l); };
    const double here=af(u,v); nx=ny=0.; if(here>=r) return 0.;
    double gu=af(u+.05,v)-af(u-.05,v),gv=af(u,v+.05)-af(u,v-.05); const double n=std::hypot(gu,gv); if(n<1.e-9) { gu=u<0.?-1.:1.; gv=0.; } else { gu/=n; gv/=n; }
    nx=gu*c-gv*s; ny=gu*s+gv*c; return r-here;
}

// With both hands against her side: slowly she begins to move, and where he pushes at her bow or her stern she turns.
void Reus::Duw(double px,double py,double nx,double ny,double v,double dt)
{
    const double k=1.-std::exp(-dt*.8),want=.30*v,arm=((px-LinerX-schip.x)*-ny+(py-LinerY-schip.y)*nx)/(Voyage::Length*.5);
    schip.vx+=(-nx*want-schip.vx)*k; schip.vy+=(-ny*want*.6-schip.vy)*k; schip.vw+=(arm*want*.006-schip.vw)*k; schip.vh+=(nx>0.?1.:-1.)*.05*std::min(1.,v*.2)*dt; schip.rust=0.;
}

void Reus::Terug(double dt)
{
    if(!schip.Weg() && schip.vx==0. && schip.vy==0. && schip.vw==0. && schip.vh==0.) return;
    Schip& b=schip; b.rust+=dt; const bool thuis=b.rust>2.5; const double k=.022,d=.30;
    if(thuis) { b.vx+=(-k*b.x-d*b.vx)*dt; b.vy+=(-k*b.y-d*b.vy)*dt; b.vw+=(-k*1.7*b.yaw-d*b.vw)*dt; }
    else { const double e=std::exp(-dt*.22); b.vx*=e; b.vy*=e; b.vw*=e; }
    b.vh+=(-1.7*b.helt-.42*b.vh)*dt; b.helt=std::clamp(b.helt+b.vh*dt,-.07,.07);
    b.x+=b.vx*dt; b.y+=b.vy*dt; b.yaw+=b.vw*dt;
    // Not through the quay, not out of the bay, never across it.
    b.yaw=std::clamp(b.yaw,-.30,.30); b.y=std::clamp(b.y,-40.,40.); b.x=std::max(b.x,-75.);
    const double kade=.5-Voyage::Length*.42*std::abs(std::sin(b.yaw)); if(b.x>kade) { if(b.vx>.5) { ++b.bots; b.vh-=.02*std::min(3.,b.vx); } b.x=kade; b.vx=std::min(0.,-.12*b.vx); b.vw*=std::exp(-dt*1.5); }
    if(thuis && std::abs(b.x)+std::abs(b.y)<.03 && std::abs(b.yaw)<2.e-4 && std::abs(b.helt)<4.e-4 && std::abs(b.vx)+std::abs(b.vy)<.02 && std::abs(b.vh)<4.e-4) { const int n=b.bots; b=Schip{}; b.bots=n; }
}

// A ball against his toe flies off as a marble does.
void Reus::Bal(Game& g)
{
    const Pose& p=g.fleet[Foot]; if(wacht>0. || zit || p.speed<2.) return;
    const double c=std::cos(p.yaw),s=std::sin(p.yaw);
    for(Prop& toy:g.props) {
        if(toy.kind!=Toy::Football || toy.gone || toy.held || toy.body<0 || std::abs(toy.z-p.z)>4.) continue;
        const double dx=toy.x-p.x,dy=toy.y-p.y,langs=dx*c+dy*s,dwars=dy*c-dx*s; if(langs<-1. || langs>VoetLang+1.5 || std::abs(dwars)>VoetBreed+1.) continue;
        auto& b=g.bodies.bodies[size_t(toy.body)]; const double v=std::min(26.,8.+p.speed*.7),scheef=std::clamp(dwars*.12,-.35,.35);
        b.v={v*(c-scheef*s),v*(s+scheef*c),4.5+.12*v}; g.bodies.Wake(toy.body); toy.awake=true; toy.rest=0.; wacht=.5; ++schoppen; return;
    }
}

void Reus::Step(Game& g,const Control& c,double dt)
{
    const Pose& p=g.fleet[Foot]; wacht=std::max(0.,wacht-dt); klap+=dt;
    if(zit && (std::abs(c.go)+std::abs(c.brake)+std::abs(c.steer)>.3 || c.jump)) zit=false;
    zakt=Approach(zakt,zit?1.:0.,dt*1.1);
    // His hands together: the gulls go up all round.
    if(c.horn && klap>.55 && wagen<0) {
        klap=0.; ++klappen;
        if(g.gulls.on) for(auto& b:g.gulls.all) if(std::hypot(b.x-p.x,b.y-p.y)<320. && b.mode==Gulls::Mode::Stand) { b.mode=Gulls::Mode::Circle; b.wait=4.+3.*b.luck; b.spot=-1; }
    }
    Bal(g);
    if(wagen<0 || !g.crash.roads) return;
    RoadNetwork& r=*g.crash.roads; Driver& d=r.Car(wagen); if(!d.loose) { wagen=-1; return; }
    if(los>0.) {           // back on the road: as soon as there is a gap; after a while it is somewhere else
        los+=dt; d.p={}; d.p.x=van.x; d.p.y=van.y; d.p.z=van.z; d.p.yaw=vanYaw;
        if(std::fmod(los,.5)<dt && r.Return(wagen)) { wagen=-1; return; }
        if(los>12. && std::hypot(p.x-van.x,p.y-van.y)>60.) { r.Respawn(wagen,p); wagen=-1; }
        return;
    }
    til=Approach(til,omlaag?0.:1.,dt/(omlaag?1.0:1.25)); const double k=Zacht3(til),op=Zacht3(til*1.6),w=Wrap(p.yaw+Pi*.5); const P3 h=Hand(g);
    // First straight up, then to him; and it rocks a little in his hand as he walks.
    const double wieg=k*.05*std::sin(g.time*3.1)+k*.03*std::sin(g.klein.in->lijf.stap*5.);
    d.p.x=van.x+(h.x-van.x)*k; d.p.y=van.y+(h.y-van.y)*k; d.p.z=van.z+(h.z-van.z)*op; d.p.yaw=Wrap(vanYaw+Wrap(w-vanYaw)*k); d.p.pitch=wieg; d.p.bank=.6*wieg; d.p.speed=0.; d.wheels+=dt*6.*k; d.brake=0.;
    if(omlaag && til<=0.) { los=dt; ++gezet; d.p.z=van.z; d.p.pitch=d.p.bank=0.; d.honk=.6; if(r.Return(wagen)) wagen=-1; }
}
}
}
