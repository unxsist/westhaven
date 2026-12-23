#include "IslandBak.h"
#include <algorithm>
#include <cmath>

namespace island
{
static constexpr double Pi=3.14159265358979323846,Tau=2.*Pi;
static double Dice(unsigned n) { n=(n^61u)^(n>>16); n*=9u; n^=n>>4; n*=0x27d4eb2du; n^=n>>15; return n*(1./4294967296.); }
static double Turned(double a) { while(a>Pi) a-=Tau; while(a<-Pi) a+=Tau; return a; }

Bak::Spot Bak::At(double u,double w,double up)
{
    const double z=Ground+up;
    if(u<Leg) return {WallX-w,South-u,z,-Pi/2.};
    if(u<Leg+Bend) { const double a=(u-Leg)/Bend*Pi/2.; return {WallX+Round-(Round+w)*std::cos(a),WallY+Round-(Round+w)*std::sin(a),z,a-Pi/2.}; }
    return {WallX+Round+(u-Leg-Bend),WallY-w,z,0.};
}

void Bak::Of(double x,double y,double& u,double& w)
{
    const double cx=WallX+Round,cy=WallY+Round;
    if(x<cx && y<cy) { u=Leg+Bend*std::atan2(cy-y,cx-x)/(Pi/2.); w=std::hypot(cx-x,cy-y)-Round; }
    else if(x<cx) { u=South-y; w=WallX-x; }
    else { u=Leg+Bend+(x-cx); w=WallY-y; }
}

// ---------------------------------------------------------------- the drawings: strokes that close, x to the right of who looks, y up, about three metres wide
namespace
{
struct Stroke { std::vector<std::array<double,2>> at; std::vector<double> sum; double length() const { return sum.back(); } };
struct Sketch { std::vector<Stroke> strokes; double all=0.; };

void Line(Sketch& s,std::vector<std::array<double,2>> p)
{
    p.push_back(p.front()); Stroke k; k.at=std::move(p); k.sum.assign(1,0.);
    for(size_t i=1;i<k.at.size();i++) k.sum.push_back(k.sum.back()+std::hypot(k.at[i][0]-k.at[i-1][0],k.at[i][1]-k.at[i-1][1]));
    s.all+=k.length(); s.strokes.push_back(std::move(k));
}
void Ring(Sketch& s,double x,double y,double r)
{
    std::vector<std::array<double,2>> p; for(int i=0;i<24;i++) p.push_back({x+r*std::cos(i*Tau/24.),y+r*std::sin(i*Tau/24.)}); Line(s,std::move(p));
}
const Sketch& Of_(int what)
{
    static const std::array<Sketch,Bak::Drawings> all=[] {
        std::array<Sketch,Bak::Drawings> a; std::vector<std::array<double,2>> p;
        for(int i=0;i<60;i++) { const double t=i*Tau/60.,s=std::sin(t); p.push_back({1.45*s*s*s,(13.*std::cos(t)-5.*std::cos(2.*t)-2.*std::cos(3.*t)-std::cos(4.*t))*.088+.12}); }
        Line(a[Bak::Heart],p);
        Line(a[Bak::Car],{{-1.7,-.55},{-1.7,.05},{-1.45,.22},{-.85,.30},{-.45,.92},{.55,.92},{1.0,.30},{1.55,.18},{1.72,-.05},{1.72,-.55}});
        Ring(a[Bak::Car],-.92,-.62,.40); Ring(a[Bak::Car],.95,-.62,.40);
        p.clear(); for(int i=0;i<10;i++) { const double r=i%2?.62:1.5,t=Pi/2.+i*Tau/10.; p.push_back({r*std::cos(t),r*std::sin(t)}); } Line(a[Bak::Star],p);
        Ring(a[Bak::Smile],0.,0.,1.4); Ring(a[Bak::Smile],-.48,.42,.17); Ring(a[Bak::Smile],.48,.42,.17);
        p.clear(); for(int i=0;i<=14;i++) { const double t=Pi+.35+(Pi-.70)*i/14.; p.push_back({.88*std::cos(t),.80*std::sin(t)-.06}); } for(int i=13;i>0;i--) { const double t=Pi+.35+(Pi-.70)*i/14.; p.push_back({.88*std::cos(t),.52*std::sin(t)-.16}); } Line(a[Bak::Smile],p);
        Line(a[Bak::Rocket],{{0.,1.6},{.38,1.05},{.50,.35},{.50,-.45},{.95,-1.0},{.95,-1.3},{.35,-1.0},{.22,-1.55},{0.,-1.2},{-.22,-1.55},{-.35,-1.0},{-.95,-1.3},{-.95,-1.0},{-.50,-.45},{-.50,.35},{-.38,1.05}});
        Ring(a[Bak::Rocket],0.,.42,.24);
        Line(a[Bak::Whale],{{1.70,.05},{1.62,.50},{1.20,.82},{.50,.90},{-.25,.70},{-.85,.32},{-1.15,.36},{-1.30,.85},{-1.75,1.05},{-1.55,.55},{-1.80,.15},{-1.35,.10},{-1.05,-.25},{-.50,-.66},{.30,-.82},{1.05,-.72},{1.55,-.35}});
        Ring(a[Bak::Whale],1.12,.24,.11); Line(a[Bak::Whale],{{.62,1.05},{.62,1.40},{.30,1.55},{.62,1.42},{.94,1.55},{.64,1.40}});
        return a; }();
    return all[size_t(std::clamp(what,0,Bak::Drawings-1))];
}
}

int Bak::Points(int drawing) { return int(Of_(drawing).strokes.size()); }

// Fish number `part` (0..1) of a drawing: each stroke has as many as its length asks for, and they swim along it.
bool Bak::OnLine(int drawing,double part,double along,double& x,double& y) const
{
    const Sketch& s=Of_(drawing); double at=std::clamp(part,0.,.99999)*s.all;
    for(const Stroke& k:s.strokes) {
        if(at>=k.length()) { at-=k.length(); continue; }
        at=std::fmod(at+along,k.length()); if(at<0.) at+=k.length();
        const size_t i=size_t(std::clamp(int(std::upper_bound(k.sum.begin(),k.sum.end(),at)-k.sum.begin()),1,int(k.at.size())-1));
        const double f=(at-k.sum[i-1])/std::max(1.e-9,k.sum[i]-k.sum[i-1]); x=k.at[i-1][0]+(k.at[i][0]-k.at[i-1][0])*f; y=k.at[i-1][1]+(k.at[i][1]-k.at[i-1][1])*f; return true;
    }
    x=y=0.; return false;
}

// ---------------------------------------------------------------- the water
Bak::Bak()
{
    for(int i=0;i<Many;i++) {
        Fish& f=fish[size_t(i)]; const unsigned n=unsigned(i)*7919u+11u; f.a=Dice(n)*2.-1.; f.b=Dice(n+1u)*2.-1.; f.c=Dice(n+2u); f.beat=Dice(n+3u)*Tau;
        double fast; Aim(i,f.u,f.w,f.z,fast); f.u=std::clamp(f.u,Side,Long-Side); f.w=std::clamp(f.w,Back,Deep-Front); f.z=std::clamp(f.z,Low,High);
    }
}

void Bak::Friends(const std::vector<std::array<double,5>>& at,double dt)
{
    for(auto& w:watchers) w.seen=false;
    for(const auto& p:at) {
        double u,w; Of(p[1],p[2],u,w); const double feet=p[3]-Ground;
        const auto was=std::find_if(watchers.begin(),watchers.end(),[&](const Watcher& q) { return q.who==int(p[0]); });
        const bool old=was!=watchers.end();
        if(u<-.6 || u>Long+1.5 || w<Deep-.1 || w>Deep+(old?7.5:6.) || feet<-1. || feet>3.5) continue;
        Watcher now=old?*was:Watcher{}; now.who=int(p[0]); now.seen=true; now.far=w-Deep;
        now.v=old && dt>1.e-6?std::clamp((u-now.u)/dt,-9.,9.):0.; now.u=std::clamp(u,0.,Long); now.up=std::clamp(p[4],0.,2.2); now.eye=std::clamp(feet-p[4],-.5,2.)+1.15;
        now.since=old?now.since+dt:0.; now.still=old && std::abs(now.v)<.25 && now.up<.05 && now.far<4.?now.still+dt:0.;
        if(old) *was=now; else watchers.push_back(now);
    }
    watchers.erase(std::remove_if(watchers.begin(),watchers.end(),[](const Watcher& q) { return !q.seen; }),watchers.end());
}

// The first who came has the gold ones, the second the blue ones; who is alone has both.
const Bak::Watcher* Bak::Whose(int school) const
{
    if(watchers.empty()) return nullptr;
    return &watchers[watchers.size()>1?size_t(school):0u];
}

void Bak::Knock(int who,double u)
{
    knocks++; events.push_back({Event::Knock,std::clamp(u,0.,Long),1.5,who});
    const bool two=last.who>=0 && last.who!=who && time-last.t<2.6 && std::abs(last.u-u)<14.;
    if(two) {
        const double mid=std::clamp((last.u+u)*.5,2.6,Long-2.6); shows[0]={Heart,mid,0.,1.55,true}; shows[1]=shows[0]; drawn[0]=drawn[1]=false;
        hearts++; last={}; events.push_back({Event::Together,mid,2.8,0}); return;
    }
    last={who,time,u};
    int school=0; const bool apart=watchers.size()>1 && std::abs(watchers[0].u-watchers[1].u)>3.;
    for(size_t i=0;i<watchers.size();i++) if(watchers[i].who==who) school=int(i%2);
    const Show s{(knocks-1)%int(Drawings),std::clamp(u,2.45,Long-2.45),0.,1.12,false};
    if(apart) { shows[size_t(school)]=s; drawn[school]=false; } else { shows[0]=shows[1]=s; shows[0].both=shows[1].both=true; drawn[0]=drawn[1]=false; }
}

// Where this fish wants to be, and how fast it may go there.
void Bak::Aim(int i,double& u,double& w,double& z,double& fast) const
{
    const Fish& f=fish[size_t(i)];
    if(i<2*School) {
        const int s=i/School,k=i%School; const double way=s?-1.:1.;
        const Show& show=shows[size_t(s)];
        if(show.what>=0) {
            if(show.age<Flees) { const double a=Dice(unsigned(i)*31u+5u)*Tau; u=f.u+std::cos(a)*3.; z=f.z+std::sin(a)*2.; w=f.w-1.; fast=5.5; return; }
            double x,y; const double part=show.both?(i+.5)/(2.*School):(k+.5)/School;
            OnLine(show.what,part,(show.age-Flees)*.38,x,y); u=show.u-x*show.size; z=2.75+y*show.size; w=3.35+.12*f.b; fast=std::clamp(1.2*std::abs(u-f.u),5.,10.); return;
        }
        if(const Watcher* p=Whose(s)) {              // a ring round his face: he looks through the middle of it
            const bool two=watchers.size()<2; const double a=k*Tau/School+way*time*(.75+.10*s),r=(two && s?1.55:1.05)+.24*f.a;
            u=p->u+r*std::cos(a)+.30*p->v; z=std::max(.62+.2*f.c,p->eye+.75+r*.74*std::sin(a)+1.15*p->up); w=Deep-1.45+.45*f.b-(two && s?.55:0.); fast=std::clamp(.9*std::abs(u-f.u),std::max(3.4,1.4+std::abs(p->v)*1.25),10.); return;
        }
        const double t=time*(s?.9:1.)-k*.085-(s?37.:0.); u=Long*.5+(Long*.5-1.8)*std::sin(t*.115); w=2.5+1.1*std::sin(t*.31+s)+.45*f.a; z=2.9+1.1*std::sin(t*.23+s*2.)+.42*f.b; fast=2.4; return;
    }
    const int sort=i<First[Striped]?Yellow:i<First[Parrot]?Striped:Parrot; const double t=time*(.5+.3*f.c);
    if(sort==Striped && !watchers.empty()) {          // these are curious: they come and look at who stands still
        const Watcher& p=watchers[size_t(i)%std::min<size_t>(2,watchers.size())];
        if(p.still>1.6 && shows[0].what<0 && shows[1].what<0) { const int k=i-First[Striped]; u=p.u+((k%4)-1.5)*.34+.04*std::sin(t*2.+k); z=p.eye+.10+(k/4?.42:-.12)+.05*std::sin(t*2.6+k*1.7); w=Deep-.55; fast=1.8; return; }
    }
    const double home=Side+1.+(Long-2.*Side-2.)*f.c; u=home+1.6*std::sin(t*.8+f.a*3.); w=(sort==Parrot?1.5:2.4)+.9*std::sin(t*.55+f.b*3.); z=(sort==Parrot?1.25:sort==Yellow?1.9:2.5)+.5*std::sin(t*.9+f.a*7.); fast=.9;
}

void Bak::Step(double dt)
{
    if(!(dt>0.)) return;
    dt=std::min(dt,.1); time+=dt;
    for(size_t s=0;s<2;s++) {
        Show& q=shows[s]; if(q.what<0) continue; q.age+=dt;
        if(!drawn[s] && q.age>2.1) { drawn[s]=true; if(s==0 || !q.both) events.push_back({Event::Drawn,q.u,2.75,q.what}); }
        if(q.age>Holds+(q.size>1.3?2.5:0.)) q={};
    }
    // ---- Every fish to its place.
    for(int i=0;i<Many;i++) {
        Fish& f=fish[size_t(i)]; double u,w,z,fast; Aim(i,u,w,z,fast);
        u=std::clamp(u,Side,Long-Side); w=std::clamp(w,Back,Deep-Front); z=std::clamp(z,Low,High);
        double du=(u-f.u)*3.4,dw=(w-f.w)*3.4,dz=(z-f.z)*3.4; const double much=std::sqrt(du*du+dw*dw+dz*dz),cut=much>fast?fast/much:1.; const double g=1.-std::exp(-dt*(fast>5.2?14.:6.5));
        f.vu+=(du*cut-f.vu)*g; f.vw+=(dw*cut-f.vw)*g; f.vz+=(dz*cut-f.vz)*g;
        f.u=std::clamp(f.u+f.vu*dt,Side,Long-Side); f.w=std::clamp(f.w+f.vw*dt,Back,Deep-Front); f.z=std::clamp(f.z+f.vz*dt,Low,High);
        const double flat=std::hypot(f.vu,f.vw),pace=std::hypot(flat,f.vz); double yaw=f.yaw,pitch=0.;
        const bool looks=i>=First[Striped] && i<First[Parrot] && pace<.35 && f.w>Deep-.9 && !watchers.empty();
        if(looks) yaw=-Pi/2.; else if(flat>.10) yaw=-std::atan2(f.vw,f.vu);
        if(!looks && pace>.10) pitch=std::clamp(std::atan2(f.vz,std::max(flat,.12)),-1.25,1.25);
        const double turn=Turned(yaw-f.yaw); f.yaw=Turned(f.yaw+std::clamp(turn*std::min(1.,dt*7.),-dt*9.,dt*9.)); f.pitch+=(pitch-f.pitch)*std::min(1.,dt*6.);
        f.beat+=dt*(5.+6.*std::min(pace,4.));
    }
    // ---- The turtle: rounds at the back; whoever stands still gets a visit.
    {
        Turtle& t=turtle; double u=Long*.5+(Long*.5-2.6)*std::sin(time*.052+1.),w=1.75+.35*std::sin(time*.19),z=2.7+.9*std::sin(time*.087),fast=.75; t.rest-=dt; const Watcher* p=nullptr;
        if(t.with>=0) for(const auto& q:watchers) if(q.who==t.with) p=&q;
        if(t.with>=0 && (!p || p->still<=0.)) { t.with=-1; t.rest=9.; t.stays=-1.; }
        if(t.with<0 && t.rest<=0.) for(const auto& q:watchers) if(q.still>3.) { t.with=q.who; t.stays=-1.; p=&q; break; }
        if(p && t.with>=0) {
            u=std::clamp(p->u,1.4,Long-1.4); w=Deep-1.15; z=p->eye+.12+.05*std::sin(time*1.7); fast=1.7;
            if(t.stays<0. && std::hypot(t.u-u,t.w-w)<.45) { t.stays=0.; hellos++; events.push_back({Event::Hello,t.u,t.z,p->who}); }
            if(t.stays>=0. && (t.stays+=dt)>5.) { t.with=-1; t.rest=22.; t.stays=-1.; }
        }
        double du=(u-t.u)*1.2,dw=(w-t.w)*1.2,dz=(z-t.z)*1.2; const double much=std::sqrt(du*du+dw*dw+dz*dz),cut=much>fast?fast/much:1.,g=1.-std::exp(-dt*2.2);
        t.vu+=(du*cut-t.vu)*g; t.vw+=(dw*cut-t.vw)*g; t.vz+=(dz*cut-t.vz)*g; t.u=std::clamp(t.u+t.vu*dt,1.1,Long-1.1); t.w=std::clamp(t.w+t.vw*dt,1.1,Deep-1.05); t.z=std::clamp(t.z+t.vz*dt,.9,High-.5);
        const double flat=std::hypot(t.vu,t.vw); const double yaw=t.stays>=0.?-Pi/2.:flat>.06?-std::atan2(t.vw,t.vu):t.yaw; t.yaw=Turned(t.yaw+std::clamp(Turned(yaw-t.yaw),-dt*1.5,dt*1.5));
        t.pitch+=((t.stays>=0.?.16*std::sin(t.stays*4.2):std::clamp(std::atan2(t.vz,std::max(.3,flat)),-.5,.5))-t.pitch)*std::min(1.,dt*3.); t.beat+=dt*(1.6+2.2*std::hypot(flat,t.vz));
    }
    // ---- The crab: sideways along with him, it hops when he hops; without anybody it sits in the sand.
    {
        Crab& c=crab; const Watcher* p=nullptr; for(const auto& q:watchers) if(!p || std::abs(q.u-c.u)<std::abs(p->u-c.u)) p=&q;
        const double want=p?std::clamp(p->u+.55,1.,Long-1.)-c.u:0.,v=std::clamp(want*3.,-2.3,2.3); c.v+=(v-c.v)*std::min(1.,dt*8.); c.u=std::clamp(c.u+c.v*dt,.8,Long-.8);
        c.in+=((p?0.:1.)-c.in)*std::min(1.,dt*(p?6.:1.2));
        if(p && p->up>.12 && c.up<=0. && c.vup<=0.) { c.vup=2.6; events.push_back({Event::Hop,c.u,.2,0}); }
        if(c.vup>0. || c.up>0.) { c.up+=c.vup*dt; c.vup-=6.5*dt; if(c.up<=0.) c.up=c.vup=0.; }
        c.wave=p && p->still>1.?c.wave<0.?0.:c.wave+dt:-1.;
    }
}
}
