// See IslandDrift.h.
#include "IslandDrift.h"
#include <algorithm>
#include <cmath>
namespace island::drift
{
#if __has_include("IslandDriftNoord.inl")
#include "IslandDriftNoord.inl"
#define DRIFT_NOORD 1
#endif
#if __has_include("IslandDriftZuid.inl")
#include "IslandDriftZuid.inl"
#define DRIFT_ZUID 1
#endif
namespace
{
double Ease(double a,double b,double x) { x=std::clamp((x-a)/(b-a),0.,1.); return x*x*(3.-2.*x); }
// How much of this hour belongs to from .. to; half an hour to come and to go.
double Hours(double h,double from,double to)
{
    if(to-from>=24.) return 1.;
    const double long_=from<to?to-from:to+24.-from; double in=h-from; if(in<0.) in+=24.; return in>long_?0.:std::min(Ease(0.,.5,in),Ease(0.,.5,long_-in));
}
constexpr double Tau=6.283185307179586;
}
std::span<const Sort> Sorts()
{
    static const std::vector<Sort> all=[] { std::vector<Sort> v;
#ifdef DRIFT_NOORD
        v.insert(v.end(),std::begin(NoordDrift),std::end(NoordDrift));
#endif
#ifdef DRIFT_ZUID
        v.insert(v.end(),std::begin(ZuidDrift),std::end(ZuidDrift));
#endif
        return v; }();
    return all;
}
double Gust(double x,double y,double t)
{
    const double along=x*WindX+y*WindY,across=y*WindX-x*WindY,front=(along-t*9.+9.*std::sin(across*.045+t*.07))/110.,ph=front-std::floor(front);
    const double where=.5+.5*std::sin(along*.0031+t*.05)*std::sin(across*.0047-t*.03); return Ease(1.,.86,ph)*Ease(.15,.86,ph)*Ease(.25,.8,where);
}
double Bit::Shown() const { return size*Ease(0.,.4,age)*(1.-Ease(life-.8,life,age)); }
int Air::Count(int sort) const { int n=0; for(const Bit& b:bits) n+=b.sort==sort; return n; }
int Air::Stuck() const { int n=0; for(const Bit& b:bits) n+=b.state==2; return n; }
// What belongs to the ground here and falls down: petals, needles, leaves.
int Air::Local(double x,double y,int what) const
{
    const auto rows=Sorts(); if(what>=0) return what<int(rows.size())?what:-1;
    double best=.15; for(size_t k=0;k<rows.size();k++) if(rows[k].go==Go::Fall && rows[k].shade>0. && !rows[k].glow) { const double p=shape::Part(rows[k].biome,x,y); if(p>best) { best=p; what=int(k); } }
    return what;
}
Bit& Air::Make(int what)
{
    // Full? Then what has been lying about longest makes room.
    if(int(bits.size())>=Most) { size_t old=0; for(size_t i=1;i<bits.size();i++) if((bits[i].state==1?100.:0.)+bits[i].age>(bits[old].state==1?100.:0.)+bits[old].age) old=i; bits.erase(bits.begin()+long(old)); }
    Bit b; b.phase=Rand()*Tau; b.yaw=Rand()*Tau; b.life=14.+6.*Rand(); b.size=float(Sorts()[size_t(what)].size*(.8+.45*Rand())); b.sort=uint8_t(what); b.age=.25; b.id=++born; bits.push_back(b); return bits.back();
}
void Air::Shake(double x,double y,double z,double high,int n,int what)
{
    what=Local(x,y,what); if(what<0) return;
    for(int k=0;k<n;k++) { Bit& b=Make(what); const double a=Rand()*Tau,r=std::sqrt(Rand())*1.9; b.x=x+std::cos(a)*r; b.y=y+std::sin(a)*r; b.z=z+high*(.55+.45*Rand()); b.vx=std::cos(a)*.7*Rand(); b.vy=std::sin(a)*.7*Rand(); b.vz=.4-Rand(); }
}
void Air::Toss(double x,double y,double z,double vx,double vy,double vz,int n,int what)
{
    what=Local(x,y,what); if(what<0) return;
    for(int k=0;k<n;k++) { Bit& b=Make(what); const double a=Rand()*Tau,r=.9*std::sqrt(Rand()); b.x=x+std::cos(a)*r; b.y=y+std::sin(a)*r; b.z=z+.08+.3*Rand(); b.vx=vx*(.5+Rand())+std::cos(a)*1.4; b.vy=vy*(.5+Rand())+std::sin(a)*1.4; b.vz=vz*(.6+.8*Rand()); b.life=5.+4.*Rand(); }
}
void Air::Step(double dt,const Look& v,const std::function<double(double,double)>& ground)
{
    if(!(dt>0.)) return;
    dt=std::min(dt,.1); const auto rows=Sorts(); due.resize(rows.size(),0.); const double gust=Gust(v.x,v.y,v.time),cy=std::cos(v.yaw),sy=std::sin(v.yaw);
    // What should there be round him?
    double sum=0.,want[64]={}; again-=dt; if(again<=0. || share.size()!=rows.size()) { again=.4; share.resize(rows.size()); for(size_t k=0;k<rows.size();k++) share[k]=shape::Part(rows[k].biome,v.x,v.y); }
    for(size_t k=0;k<rows.size() && k<64;k++) {
        const Sort& s=rows[k]; double w=s.many*share[k]; if(w<=0.) continue;
        w*=Hours(v.hour,s.from,s.to)*(s.shade>0.?1.-s.shade*(1.-v.shade):1.+s.shade*v.shade);
        if(s.when==When::Dry) w*=1.-Ease(.02,.25,v.rain); else if(s.when==When::Cold) w*=Ease(.1,.5,v.snow); else if(s.when==When::Gust) w*=Ease(.25,.8,gust)*(.4+v.wind);
        if(s.go==Go::Fall) w*=.55+.9*gust;
        want[k]=std::max(0.,w); sum+=want[k];
    }
    if(sum>Most*.85) for(double& w:want) w*=Most*.85/sum;
    int have[64]={}; for(const Bit& b:bits) if(b.sort<64 && b.state!=1) have[b.sort]++;
    for(size_t k=0;k<rows.size() && k<64;k++) {
        const Sort& s=rows[k]; const double lack=want[k]-have[k]; due[k]=lack>0.?std::min(due[k]+lack*dt/(s.go==Go::Blow?.5:1.4),6.):0.;
        while(due[k]>=1. && int(bits.size())<Most) {
            due[k]-=1.; Bit b; const double a=std::atan2(v.fy,v.fx)+(Rand()-.5)*(Rand()<.75?2.2:Tau),r=2.5+(Far-5.)*std::sqrt(Rand());
            b.x=v.x+std::cos(a)*r; b.y=v.y+std::sin(a)*r; const double floor=b.floor=ground(b.x,b.y); b.z=floor+s.low+(s.high-s.low)*Rand();
            if(s.shade>0. || s.biome!=shape::Biome::Sea) if(shape::Part(s.biome,b.x,b.y)<.2) continue;
            b.phase=Rand()*Tau; b.yaw=Rand()*Tau; b.pitch=Rand()*Tau; b.life=s.go==Go::Hover?9.+9.*Rand():s.go==Go::Blow?1.6+1.8*Rand():(b.z-floor)/std::max(.12,s.fall)+7.+4.*Rand(); b.life=std::min(b.life,34.); b.size=float(s.size*(.75+.5*Rand())); b.sort=uint8_t(k); b.id=++born; bits.push_back(b);
        }
    }
    // Where he stands still the fireflies come nearer.
    calm=v.still>3.?std::min(1.,calm+dt*.25):std::max(0.,calm-dt*1.5);
    for(Bit& b:bits) {
        const Sort& s=rows[b.sort]; b.age+=dt; const double g=Gust(b.x,b.y,v.time),wind=(.35+1.9*g)*(.35+v.wind*1.6);
        if(b.state==2) {
            // On his car. It slides off when he goes fast, and flies away behind him.
            if(v.foot || std::abs(v.speed)>13.+4.*std::sin(b.phase)) { b.state=0; b.ask=0.; b.vx=cy*v.speed*.35; b.vy=sy*v.speed*.35; b.vz=1.6+Rand(); b.age=std::min(b.age,b.life-3.); }
            else { b.x=v.hx+cy*b.a-sy*b.b; b.y=v.hy+sy*b.a+cy*b.b; b.z=v.hz+b.c; continue; }
        }
        if(b.state==1) { if(g>.75 && Rand()<dt*.35) { b.state=0; b.ask=0.; b.vz=.9; b.vx=WindX*2.; b.vy=WindY*2.; } continue; }
        if(s.go==Go::Hover) {
            const double t=v.time*.55+b.phase; double tx=std::cos(t*1.3+b.phase*3.)*s.sway,ty=std::sin(t*.9+b.phase*5.)*s.sway,tz=std::sin(t*1.7+b.phase)*.35; const double dx=v.hx-b.x,dy=v.hy-b.y,d=std::hypot(dx,dy)+1.e-6;
            if(s.glow) { if(d<14. && d>2.2) { tx+=dx/d*1.1*calm; ty+=dy/d*1.1*calm; } if(d<1.3) { tx-=dx/d*1.6; ty-=dy/d*1.6; } } else { tx+=WindX*wind*.35; ty+=WindY*wind*.35; }
            b.vx+=(tx-b.vx)*std::min(1.,dt*1.6); b.vy+=(ty-b.vy)*std::min(1.,dt*1.6); b.vz+=(tz-b.vz)*std::min(1.,dt*1.6);
        } else if(s.go==Go::Blow) { const double q=s.fall*(3.5+7.*g); b.vx+=(WindX*q-b.vx)*std::min(1.,dt*4.); b.vy+=(WindY*q-b.vy)*std::min(1.,dt*4.); b.vz=std::sin(v.time*5.+b.phase)*s.sway; }
        else {
            // Swings from side to side as it comes down, and goes with the wind.
            const double w=2.1+.8*std::sin(b.phase*7.),q=v.time*w+b.phase; const double tx=WindX*wind+std::cos(q)*s.sway*w*.5*std::cos(b.phase),ty=WindY*wind+std::cos(q)*s.sway*w*.5*std::sin(b.phase),tz=-s.fall*(1.-.55*std::cos(2.*q)*std::min(1.,s.sway))+g*.35;
            const double k=std::min(1.,dt*3.); b.vx+=(tx-b.vx)*k; b.vy+=(ty-b.vy)*k; b.vz+=(tz-b.vz)*k; b.roll=std::sin(q)*.9; b.pitch+=dt*(1.1+.6*std::sin(b.phase*3.)); b.yaw+=dt*.8*std::cos(b.phase);
            // His car pushes the air aside: what is close to its nose goes up and over it.
            if(!v.foot && std::abs(v.speed)>3.) { const double dx=b.x-v.hx,dy=b.y-v.hy,fa=dx*cy+dy*sy,as=-dx*sy+dy*cy,up=b.z-v.hz; if(std::abs(fa)<v.half+2.2 && std::abs(as)<v.wide+1.2 && up>-.5 && up<v.high+1.5) { b.vx+=cy*v.speed*dt*1.3-sy*(as>0.?1.:-1.)*dt*6.; b.vy+=sy*v.speed*dt*1.3+cy*(as>0.?1.:-1.)*dt*6.; b.vz+=dt*(6.+std::abs(v.speed)*.7); } }
        }
        b.x+=b.vx*dt; b.y+=b.vy*dt; b.z+=b.vz*dt;
        // High above the ground it is enough to ask twice a second how high that is.
        b.ask-=dt; if(b.ask<=0.) { b.floor=ground(b.x,b.y); const double up=b.z-b.floor,fast=std::hypot(b.vx,b.vy); const double ahead=up>2.+fast?-1.e9:ground(b.x+b.vx*.14,b.y+b.vy*.14); b.ask=up>2.+fast?.5:up<.5+.25*fast || ahead>b.z-.2?0.:.12;
            if(s.go==Go::Hover && ahead>b.z-.05) { b.vx*=-.7; b.vy*=-.7; b.vz=std::max(b.vz,.4); } } const double floor=b.floor;      // a cliff ahead: fireflies turn round
        if(s.go!=Go::Fall) { if(floor+.08-b.z>.5) { b.age=b.life; continue; } b.z=std::max(b.z,floor+.08); if(s.go==Go::Hover) b.z=std::max(std::min(b.z,floor+s.high+1.),b.z-1.6*dt); continue; }      // over an edge they sink, they do not hop; what runs into a wall is gone
        if(s.sticks && !v.foot && std::abs(v.speed)<9. && b.vz<0.) {
            const double dx=b.x-v.hx,dy=b.y-v.hy,fa=dx*cy+dy*sy,as=-dx*sy+dy*cy,top=std::abs(fa)<v.half*.45?v.high:v.high*.62; if(std::abs(fa)<v.half*.9 && std::abs(as)<v.wide*.85 && b.z<v.hz+top+.03 && b.z>v.hz+top-.35 && Stuck()<28) { b.state=2; b.a=fa; b.b=as; b.c=top+.02; b.z=v.hz+b.c; b.pitch=b.roll=0.; b.life=b.age+16.+12.*Rand(); continue; }
        }
        if(b.z<=floor+.03) { b.z=floor+.03; b.state=1; b.vx=b.vy=b.vz=0.; b.roll=b.pitch=0.; b.life=std::min(b.life,b.age+6.+4.*Rand()); }
    }
    bits.erase(std::remove_if(bits.begin(),bits.end(),[&](const Bit& b) { return b.age>=b.life || (b.state!=2 && std::hypot(b.x-v.x,b.y-v.y)>Far+6.); }),bits.end());
}
}
