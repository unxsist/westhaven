#include "IslandSim.h"
#include "IslandKleinIn.h"
#include <algorithm>
#include <cmath>

// The lawn before his house is a jungle for a boy of eight centimetres: toadstools to bounce on, dandelions that carry him up, drops of dew that ring when
// they burst, a snail that is the bus. Where it all stands comes from Tools/klein/tuin.py. See IslandKleinIn.h.
namespace island
{
namespace klein
{
namespace
{
#include "IslandKleinTuin.inl"
constexpr double Rond5=2.*3.14159265358979323846;
}

const std::vector<Paddo1>& Paddos() { static const std::vector<Paddo1> all=[] { std::vector<Paddo1> v; for(const auto& q:TuinPaddo) v.push_back({{HomeX+double(q[0]),HomeY+double(q[1]),HomeZ+TuinZ},double(q[2]),double(q[3]),int(q[4]+.5f)}); return v; }(); return all; }
const std::vector<P3>& Pluizen() { static const std::vector<P3> all=[] { std::vector<P3> v; for(const auto& q:TuinPluis) v.push_back({HomeX+double(q[0]),HomeY+double(q[1]),HomeZ+double(q[2])}); return v; }(); return all; }
const std::vector<P3>& Dauw() { static const std::vector<P3> all=[] { std::vector<P3> v; for(const auto& q:TuinDauw) v.push_back({HomeX+double(q[0]),HomeY+double(q[1]),HomeZ+double(q[2])}); return v; }(); return all; }
P3 Dorpje() { return {HomeX+TuinX,HomeY+TuinY,HomeZ+TuinZ}; }
double Paddo1::Kap(double af) const { const double q=std::clamp(af/r,0.,1.),z=q<.3?1.-.05*q:q<.6?.985-.183*(q-.3):q<.84?.93-.375*(q-.6):.84-.84*(q-.84); return hoog*z; }

bool Tuin1::Hier(const P3& p) { const P3 d=Dorpje(); return std::hypot(p.x-d.x,p.y-d.y)<16. && std::abs(p.z-d.z)<12.; }

// The round of the snail: an ellipse over the lawn; `s` is an angle that goes with its speed.
P3 Tuin1::Rups(double s,double& yaw) const { const P3 d=Dorpje(); yaw=std::atan2(SlakY*std::cos(s),-SlakX*std::sin(s)); return {d.x+SlakX*std::cos(s),d.y+SlakY*std::sin(s),d.z}; }

int Tuin1::BijPluis(const P3& p) const { const auto& all=Pluizen(); for(size_t i=0;i<all.size();i++) if(pluis[i]<=0. && std::hypot(p.x-all[i].x,p.y-all[i].y)<.12 && p.z-all[i].z<.45 && p.z-all[i].z>-.1) return int(i); return -1; }
bool Tuin1::BijSlak(const P3& p) const { double w; const P3 q=Rups(slak,w); return std::hypot(p.x-q.x,p.y-q.y)<.26 && std::abs(p.z-q.z)<.25; }
bool Tuin1::BijDeur(const P3& p) const { const P3 d=Dorpje(); return std::hypot(p.x-d.x-.25,p.y-d.y)<.11 && std::abs(p.z-d.z)<.08; }
P3 Tuin1::Bank(double& yaw) const { const P3 q=Rups(slak,yaw); return {q.x-.026*std::cos(yaw),q.y-.026*std::sin(yaw),q.z+.181+.0015*std::sin(klok*3.)}; }

bool Tuin1::Use(Game& g,Lijf& l,Zit1& zit)
{
    Pose& p=g.fleet[Foot]; const P3 q{p.x,p.y,p.z}; if(!Hier(q)) return false;
    if(BijSlak(q)) { zit=Zit1{}; zit.op=Zit1::Slak; l=Lijf{}; g.sound=Cue::Switch; return true; }
    if(const int i=BijPluis(q);i>=0) {
        // The whole ball lets go, and he with it: up, over the blades, over the toadstools.
        pluis[size_t(i)]=40.f; ++gevlogen; const double v=l.v; l=Lijf{}; l.v=v; l.doet=Doet::Zweeft; l.grond=false; l.vz=3.; l.stijg=6.5; p.z=std::max(p.z,Pluizen()[size_t(i)].z+.05); g.sound=Cue::Chute; return true;
    }
    if(BijDeur(q) && deur>2.) { deur=0.; ++geklopt; if(!piep.Hier()) piep.Roep(Dorpje()); return true; }
    return false;
}

// ---- Piep. Everything in metres and seconds of the world: she is as quick as a mouse.
void Piep1::Roep(const P3& deur) { if(doet!=Binnen) return; doet=Komt; t=0.; at={deur.x+.10,deur.y,deur.z}; yaw=0.; v=vz=0.; lucht=bus=false; geweest=true; stil=wijst=gids=0.; rust=3.; ++piept; }

void Piep1::Loop(Game& g,const P3& naar,double snel,double dt)
{
    const Vorm1 vorm{.021,.030,.060,Muis}; const double dx=naar.x-at.x,dy=naar.y-at.y,d=std::hypot(dx,dy); if(snel>.01 && d>.004) yaw=Wrap(yaw+std::clamp(Wrap(std::atan2(dy,dx)-yaw),-11.*dt,11.*dt));
    v=Approach(v,snel,dt*(snel>v?3.5:6.)); const double x0=at.x,y0=at.y,go=std::min(v*dt,d); double x=at.x+(d>1e-6?dx/d:0.)*go,y=at.y+(d>1e-6?dy/d:0.)*go; Voel f;
    for(int k=0;k<4;k++) { f=FeelAls(g,x,y,at.z,vorm); if(f.deep<=1e-7) break; x+=f.nx*f.deep; y+=f.ny*f.deep; }
    if(f.deep>.012 || Water(g,x,y)>at.z+.02) { x=x0; y=y0; f=FeelAls(g,x,y,at.z,vorm); }
    const double went=std::hypot(x-x0,y-y0); vast=snel>.05 && went<.3*go+1e-9?vast+dt:0.; at.x=x; at.y=y; if(!lucht) poot+=went; const double floor=f.floor>-1e8?f.floor:at.z;
    if(lucht) {
        vz-=1.9*dt; at.z+=vz*dt; if(vz<0. && at.z<=floor) {
            at.z=floor; lucht=false; vz=0.;                // on a cap she goes up again, just as he does
            for(const Paddo1& c:Paddos()) { const double af=std::hypot(at.x-c.at.x,at.y-c.at.y); if(af<c.r+.008 && std::abs(at.z-c.at.z-c.Kap(af))<.04) { lucht=true; vz=1.05; ++springt; } }
        }
    } else if(at.z>floor+.035) { lucht=true; vz=0.; } else at.z+=(floor-at.z)*(1.-std::exp(-24.*dt));
    if(!lucht && vast>.18) { lucht=true; vz=.52+.25*std::abs(std::sin(t*7.)); vast=0.; }      // a hop over whatever is in the way
}

void Piep1::Step(Game& g,const Lijf& l,Tuin1& t1,const Zit1& zit,double dt)
{
    const Pose& p=g.fleet[Foot]; const P3 deur=Dorpje(); const double thuis=std::hypot(p.x-deur.x,p.y-deur.y); t+=dt;
    if(doet==Binnen) { if(!geweest && thuis<1.5 && std::abs(p.z-deur.z)<.6) { t1.deur=0.; Roep(deur); } else if(thuis>9.) geweest=false; return; }
    if(doet==Komt) { Loop(g,{deur.x+.36,deur.y+.02,deur.z},t<.5?0.:.24,dt); zwaai=Approach(zwaai,t>1.7?1.:0.,dt*4.); staat=Approach(staat,t>1.7?1.:0.,dt*5.); if(t>3.) doet=Mee; return; }
    const double d=std::hypot(p.x-at.x,p.y-at.y); const bool hoog=p.z>at.z+.30;
    if(doet==Thuis || thuis>8.) {                          // he goes away: she waves, and goes in again
        doet=Thuis; bus=false; if(thuis<6. && d<3.) { doet=Mee; return; }
        const double huis=std::hypot(at.x-deur.x-.24,at.y-deur.y); if(huis<.05 || t>90.) { doet=Binnen; return; }
        if(thuis>12.) { doet=Binnen; return; }
        Loop(g,{deur.x+.24,deur.y,deur.z},.45,dt); staat=Approach(staat,0.,dt*5.); zwaai=0.; return;
    }
    // On the bus with him: she sits on the back of his bench and lets her legs dangle.
    if(bus) {
        double w; const P3 b=t1.Bank(w); at={b.x+.006*std::cos(w)+.043*std::sin(w),b.y+.006*std::sin(w)-.043*std::cos(w),b.z+.020}; yaw=w; v=0.; lucht=false; staat=Approach(staat,.55,dt*4.); zwaai=Approach(zwaai,std::sin(t*.9)>.6?1.:0.,dt*4.);
        if(zit.op!=Zit1::Slak) { bus=false; lucht=true; vz=.5; at.z+=.01; } return;
    }
    if(zit.op==Zit1::Slak && d<.30) { bus=true; ++piept; return; }
    const bool gaat=l.v>.4 || !l.grond || zit.op!=Zit1::Niets; stil=gaat?0.:stil+dt; rust=std::max(0.,rust-dt);
    // He stands still for a while: she shows him something nice, runs there, hops and beckons, and comes back for him.
    if(gids>0.) {
        gids-=dt; const double ver=std::hypot(daar.x-at.x,daar.y-at.y),hem=std::hypot(daar.x-p.x,daar.y-p.y); if(hem<.35 || gids<=0. || d>2.6) { gids=0.; rust=7.; if(hem<.35) { ++danst; draai=1.; } }
        const double ho=ver<.14?1.:0.; Loop(g,daar,ho>0.?0.:.75,dt); if(ho>0.) { yaw=Wrap(yaw+std::clamp(Wrap(std::atan2(p.y-at.y,p.x-at.x)-yaw),-8.*dt,8.*dt)); if(!lucht && std::fmod(t,.9)<dt) { lucht=true; vz=.42; } }
        staat=Approach(staat,ho,dt*6.); zwaai=Approach(zwaai,ho,dt*5.); return;
    }
    if(stil>3.5 && rust<=0. && d<.6) {
        double near=2.4; const auto kijk=[&](const P3& q,int nr) { const double e=std::hypot(q.x-p.x,q.y-p.y); if(e>.45 && e<near && nr!=wees) { near=e; daar=q; wijst=nr; } };
        for(size_t i=0;i<Pluizen().size();i++) if(t1.pluis[i]<=0.) kijk(Pluizen()[i],int(i));
        for(size_t i=0;i<Dauw().size() && i<t1.dauw.size();i++) if(t1.dauw[i]<=0.f && i%5==0) kijk(Dauw()[i],100+int(i));
        for(size_t i=0;i<Paddos().size();i++) if(Paddos()[i].hoog<.16) kijk(Paddos()[i].at,200+int(i));
        rust=5.; if(near<2.4) { wees=int(wijst); gids=9.; ++piept; return; }
    }
    // Beside him, a little behind: on whichever side she is. High in the air above her he gets a wave.
    if(hoog && d<1.2) { Loop(g,at,0.,dt); yaw=Wrap(yaw+std::clamp(Wrap(std::atan2(p.y-at.y,p.x-at.x)-yaw),-7.*dt,7.*dt)); staat=Approach(staat,1.,dt*5.); zwaai=Approach(zwaai,1.,dt*5.); return; }
    const double c=std::cos(p.yaw),s=std::sin(p.yaw),kant=(at.y-p.y)*c-(at.x-p.x)*s<0.?-1.:1.; const P3 plek{p.x-.05*c-kant*.105*s,p.y-.05*s+kant*.105*c,p.z}; const double e=std::hypot(plek.x-at.x,plek.y-at.y);
    const double snel=e<(gaat?.02:.07)?0.:std::min(1.7,.12+4.2*e); Loop(g,plek,snel,dt);
    if(!lucht && !l.grond && l.lucht<dt*2.5 && l.vz>0. && d<.8) { lucht=true; vz=.55; }      // he jumps, she jumps
    const bool rustig=snel==0. && !lucht; if(rustig) yaw=Wrap(yaw+std::clamp(Wrap(std::atan2(p.y-at.y,p.x-at.x)-yaw),-5.*dt,5.*dt));
    staat=Approach(staat,rustig && stil>.6?1.:0.,dt*(rustig?3.:8.)); zwaai=Approach(zwaai,0.,dt*4.); draai=std::max(0.,draai-dt);
    if(rustig && stil>1.6 && std::fmod(t,4.3)<dt) { ++danst; draai=1.; lucht=true; vz=.40; }
}

void Tuin1::Step(Game& g,const Control& c,Lijf& l,const Zit1& zit,double dt)
{
    klok+=dt; deur+=dt; Pose& p=g.fleet[Foot]; const P3 q{p.x,p.y,p.z}; for(float& t:dauw) t=std::max(0.f,t-float(dt));
    for(float& t:pluis) t=std::max(0.f,t-float(dt));
    for(float& t:veer) t=std::max(0.f,t-float(dt)*1.4f);
    if(g.klein.Muisje()) piep.Step(g,l,*this,zit,dt);
    if(!Hier(q)) return;
    // ---- The bus. It creeps on; whoever stands before it or beside it can get on, then it waits.
    double w; const P3 s=Rups(slak,w); double wil=.20; const double dx=q.x-s.x,dy=q.y-s.y,langs=dx*std::cos(w)+dy*std::sin(w),naast=dy*std::cos(w)-dx*std::sin(w); const bool zitter=zit.op==Zit1::Slak;
    if(zitter) { const double gas=std::clamp(c.go,0.,1.)-std::clamp(c.brake,0.,1.); wil=gas<-.1?0.:gas>.1?(c.boost?.75:.5):.20; } else if(std::abs(naast)<.26 && langs>-.22 && langs<.45 && std::abs(q.z-s.z)<.3 && gewacht<14.) { wil=0.; gewacht+=dt; } else if(std::hypot(dx,dy)>.9) gewacht=0.;
    // A friend sits on it: he steers, unless I was there first.
    if(const Vriend* v=g.words.on?g.klein.in->samen.Op(OpIets+Zit1::Slak):nullptr; v && (!zitter || int(v-g.klein.in->samen.al.data())<g.words.me)) { double ga=Wrap(v->getal-slak); ga*=std::hypot(SlakX*std::sin(slak),SlakY*std::cos(slak)); vaart+=(std::clamp(ga/std::max(1e-6,dt),0.,1.5)-vaart)*(1.-std::exp(-dt*6.)); kroop+=std::max(0.,ga); slak=v->getal; } else {
    vaart+=(wil-vaart)*(1.-std::exp(-dt*(wil<vaart?4.:1.3))); if(wil==0. && vaart<.004) vaart=0.;
    slak=std::fmod(slak+vaart*dt/std::max(.5,std::hypot(SlakX*std::sin(slak),SlakY*std::cos(slak))),Rond5); kroop+=vaart*dt; }
    // ---- Drops of dew: every one is a note.
    const auto& all=Dauw(); for(size_t i=0;i<all.size() && i<dauw.size();i++) if(dauw[i]<=0.f) { const P3& d=all[i]; const double hz=q.z+(zitter?.0:.04)-d.z; if(std::hypot(q.x-d.x,q.y-d.y)<.062 && hz>-.09 && hz<.09) { dauw[i]=45.f; laatst=int(i); ++gebarsten; } }
    // ---- The caps throw him up; whoever keeps the space bar down goes higher.
    if(zit.op==Zit1::Niets) {
        op=-1; const auto& caps=Paddos(); for(size_t i=0;i<caps.size();i++) { const double af=std::hypot(q.x-caps[i].at.x,q.y-caps[i].at.y); if(af<caps[i].r+.01 && std::abs(q.z-caps[i].at.z-caps[i].Kap(af))<.05) op=int(i); }
        if(op>=0 && l.grond && l.klappen!=gehoord) { l.vz=c.up>.5 || c.jump?11.:9.; l.grond=false; l.lucht=0.; l.hield=0.; l.last=0.; p.z+=.004; veer[size_t(op)]=1.f; ++gesprongen; }
        gehoord=l.klappen;
    }
}
}
}
