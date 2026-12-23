// How bowling pins fall. See IslandSpelPins.h. A pin is a row of round pieces with a flat foot, the ball is a ball; they push each other
// apart with friction, a few rounds in every tick. In `Once` only sums and roots, no sines: those differ from one processor to the next, and
// after ten bumps a difference in the last digit is another pin that falls.
#include "IslandSpelPins.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace island::pins
{
namespace
{
constexpr double G=9.81, Foot=.42;
V operator+(const V& a,const V& b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
V operator-(const V& a,const V& b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
V operator*(const V& a,double k) { return {a.x*k,a.y*k,a.z*k}; }
double Dot(const V& a,const V& b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
V Cross(const V& a,const V& b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
double Size(const V& a) { return std::sqrt(Dot(a,a)); }
Q Times(const Q& a,const Q& b) { return {a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w,a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z}; }
Q Unit(Q q) { const double n=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w); return {q.x/n,q.y/n,q.z/n,q.w/n}; }
// Its round pieces, from the foot up: how high and how wide, in pin heights.
struct Round { double z,r; };
constexpr Round Shape[]={{.115,.112},{.23,.148},{.33,.157},{.45,.132},{.58,.090},{.70,.062},{.80,.066},{.90,.084},{.916,.084}};
constexpr double Sole=.070, Rim[8][2]={{1.,0.},{.70710678,.70710678},{0.,1.},{-.70710678,.70710678},{-1.,0.},{-.70710678,-.70710678},{0.,-1.},{.70710678,-.70710678}};
constexpr double Along=.0072, Across=.072;                             // how hard it is to turn: about its own length, and over
struct Touch { int a=0,b=-1; V at,n; double deep=0.,bounce=0.,rub=0.; double push=0.,sx=0.,sy=0.,want=0.; V t1{},t2{},ra{},rb{}; double m=0.,m1=0.,m2=0.; };       // b: another pin, 10 the ball, -1 the floor or a wall
}
V Turned(const Q& q,const V& v) { const V u{q.x,q.y,q.z},t=Cross(u,v)*2.; return v+t*q.w+Cross(u,t); }

V Alley::Spot(int which)
{
    int row=0; while((row+1)*(row+2)/2<=which) row++;
    const int k=which-row*(row+1)/2; return {row*.8021*.8660254,(k-row*.5)*-.8021,0.};
}

void Alley::Rack(unsigned which)
{
    for(int i=0;i<Count;i++) { Body& p=pin[size_t(i)]; p=Body(); p.at=Home(i); gone[size_t(i)]=!(which>>i&1u); }
    rolls=false; first=0; curve=0.; left=0.; ball=Body(); ball.at={0.,0.,ballR};
}

void Alley::Throw(double y,double way,double speed,double spin)
{
    ball=Body(); ball.still=false; ball.at={0.,std::clamp(y,-half+ballR,half-ballR),ballR}; ball.v={speed*std::cos(way),speed*std::sin(way),0.};
    ball.w={-ball.v.y/ballR*.6,ball.v.x/ballR*.6,spin}; rolls=true; first=0; left=0.; ticks=0;
}

double Alley::Tilt(int which) const { const V up=Turned(pin[size_t(which)].q,{0.,0.,1.}); return std::acos(std::clamp(up.z,-1.,1.)); }
double Alley::Upright(int which) const { return Turned(pin[size_t(which)].q,{0.,0.,1.}).z; }
unsigned Alley::Down() const { unsigned m=0u; for(int i=0;i<Count;i++) if(!gone[size_t(i)] && (Upright(i)<.8776 || pin[size_t(i)].at.x>End() || pin[size_t(i)].at.z<.2*high)) m|=1u<<i; return m; }
bool Alley::Calm() const { for(int i=0;i<Count;i++) if(!gone[size_t(i)] && !pin[size_t(i)].still) return false; return !rolls || ball.still; }

double Alley::Line() const { return run-ballR-.2*high; }
bool Alley::Meets() const { return rolls && ball.at.x>=Line(); }
void Alley::Hits(double y,double vx,double vy,double wx,double wy,double wz)
{
    ball=Body(); ball.still=false; ball.at={Line(),y,ballR}; ball.v={vx,vy,0.}; ball.w={wx,wy,wz}; rolls=true; first=0; left=0.; ticks=0; curve=0.;
}
bool Alley::Beat(long until,int most) { for(int n=0;ticks<until && n<most;n++) { if(ticks>24 && Calm()) return true; Once(); } return ticks>24 && Calm(); }

void Alley::Step(double seconds) { left+=seconds; for(int n=0;left>=Tick && n<60;n++) { left-=Tick; Once(); } }

void Alley::Once()
{
    ++ticks; if(first) ++first;
    const double dt=Tick,unit=high*high;
    thread_local std::vector<Touch> all; all.clear();
    const auto body=[&](int i)->Body& { return i==Count?ball:pin[size_t(i)]; };
    const auto weight=[&](int i) { return i==Count?1./ballM:1.; };
    // How it gives way to a twist, in the world.
    const auto give=[&](int i,const V& t) { if(i==Count) return t*(1./(ballM*.4*ballR*ballR)); const V up=Turned(pin[size_t(i)].q,{0.,0.,1.}); const V along=up*Dot(up,t); return along*(1./(Along*unit))+(t-along)*(1./(Across*unit)); };
    const auto wake=[&](int i) { Body& b=body(i); if(b.still) b.rest=0.; b.still=false; };

    if(rolls && !ball.still) {
        ball.v.z-=G*dt;
        // What he does with his whole body, the ball does as well: it creeps that way for as long as it has not hit anything.
        // Among the pins the floor slopes a little: it never stays lying there, and it never comes back.
        if(first && ball.at.x<End()-ballR*1.7 && ball.v.x<1.5*std::sqrt(high/.38)) { const double pull=3.2*dt; ball.v.x+=pull; ball.w.y+=pull/ballR; }
        if(!first && ball.at.x>0.) ball.v.y+=curve*.115*ball.v.x*ball.v.x/std::max(6.,run)*dt*2.6;
    }
    for(int i=0;i<Count;i++) if(!gone[size_t(i)] && !pin[size_t(i)].still) pin[size_t(i)].v.z-=G*dt;

    // ---- Who touches whom.
    std::array<std::array<V,9>,size_t(Count)> piece; for(int i=0;i<Count;i++) if(!gone[size_t(i)]) for(size_t k=0;k<9;k++) piece[size_t(i)][k]=pin[size_t(i)].at+Turned(pin[size_t(i)].q,{0.,0.,(Shape[k].z-Foot)*high});
    const auto plane=[&](int i,const V& at,const V& n,double deep,double bounce,double rub) { all.push_back({i,-1,at,n,deep,bounce,rub}); };
    for(int i=0;i<Count;i++) if(!gone[size_t(i)] && !pin[size_t(i)].still) {
        const Body& p=pin[size_t(i)];
        for(const auto& edge:Rim) { const V at=p.at+Turned(p.q,{Sole*high*edge[0],Sole*high*edge[1],-Foot*high}); if(at.z<.002*high) plane(i,at,{0.,0.,1.},-at.z,.18,.34); }
        for(size_t k=0;k<9;k++) { const V& c=piece[size_t(i)][k]; const double r=Shape[k].r*high; if(c.z<r) plane(i,{c.x,c.y,0.},{0.,0.,1.},r-c.z,.30,.30);
            if(std::abs(c.y)>half*1.12-r) plane(i,{c.x,std::copysign(half*1.12,c.y),c.z},{0.,c.y>0.?-1.:1.,0.},std::abs(c.y)-half*1.12+r,.35,.3);
            if(c.x>End()+.3*high-r) plane(i,{End()+.3*high,c.y,c.z},{-1.,0.,0.},c.x-End()-.3*high+r,.05,.5); }
    }
    if(rolls && !ball.still) {
        const V& c=ball.at; const bool lane=c.x<run-.5*high;
        if(c.z<ballR) plane(Count,{c.x,c.y,0.},{0.,0.,1.},ballR-c.z,.05,lane?.06:.16);
        if(std::abs(c.y)>half-ballR) plane(Count,{c.x,std::copysign(half,c.y),c.z},{0.,c.y>0.?-1.:1.,0.},std::abs(c.y)-half+ballR,.55,.02);       // no gutter: a soft edge sends it back
        if(c.x>End()-ballR) plane(Count,{End(),c.y,c.z},{-1.,0.,0.},c.x-End()+ballR,0.,.6);
        for(int i=0;i<Count;i++) if(!gone[size_t(i)]) { const Body& p=pin[size_t(i)]; const V d=p.at-c; if(Dot(d,d)>(ballR+.62*high)*(ballR+.62*high)) continue;
            int best=-1; double deep=0.; for(size_t k=0;k<9;k++) { const double far=Size(piece[size_t(i)][k]-c),in=ballR+Shape[k].r*high-far; if(in>deep) { deep=in; best=int(k); } }
            if(best>=0) { const V n=(c-piece[size_t(i)][size_t(best)])*(1./std::max(1e-9,Size(c-piece[size_t(i)][size_t(best)]))); all.push_back({Count,i,c-n*ballR,n,deep,.62,.18}); if(!first) first=1; wake(i); } }
    }
    for(int i=0;i<Count;i++) if(!gone[size_t(i)]) for(int j=i+1;j<Count;j++) if(!gone[size_t(j)] && !(pin[size_t(i)].still && pin[size_t(j)].still)) {
        const V d=pin[size_t(i)].at-pin[size_t(j)].at; if(Dot(d,d)>1.44*high*high) continue;
        double deep=0.; int a=-1,b=-1; for(size_t k=0;k<9;k++) for(size_t l=0;l<9;l++) { const V e=piece[size_t(i)][k]-piece[size_t(j)][l]; const double r=(Shape[k].r+Shape[l].r)*high,s=Dot(e,e); if(s<r*r) { const double in=r-std::sqrt(s); if(in>deep) { deep=in; a=int(k); b=int(l); } } }
        if(a<0) continue;
        const V e=piece[size_t(i)][size_t(a)]-piece[size_t(j)][size_t(b)]; const V n=e*(1./std::max(1e-9,Size(e))); all.push_back({i,j,piece[size_t(j)][size_t(b)]+n*(Shape[b].r*high),n,deep,.55,.2});
        // A quiet neighbour is only woken by a real push.
        const V rel=pin[size_t(i)].v-pin[size_t(j)].v; if(Size(rel)>.08*std::sqrt(high/.38)) { wake(i); wake(j); }
    }

    // ---- Apart again.
    const auto speed=[&](const Touch& c) { const Body& a=body(c.a); V v=a.v+Cross(a.w,c.ra); if(c.b>=0) { const Body& b=body(c.b); v=v-(b.v+Cross(b.w,c.rb)); } return v; };
    const auto kick=[&](const Touch& c,const V& j) { Body& a=body(c.a); a.v=a.v+j*weight(c.a); a.w=a.w+give(c.a,Cross(c.ra,j)); if(c.b>=0) { Body& b=body(c.b); b.v=b.v-j*weight(c.b); b.w=b.w-give(c.b,Cross(c.rb,j)); } };
    for(Touch& c:all) {
        c.ra=c.at-body(c.a).at; if(c.b>=0) c.rb=c.at-body(c.b).at;
        c.t1=std::abs(c.n.z)<.8?Cross(c.n,{0.,0.,1.}):Cross(c.n,{1.,0.,0.}); c.t1=c.t1*(1./Size(c.t1)); c.t2=Cross(c.n,c.t1);
        const auto mass=[&](const V& n) { double k=weight(c.a)+Dot(n,Cross(give(c.a,Cross(c.ra,n)),c.ra)); if(c.b>=0) k+=weight(c.b)+Dot(n,Cross(give(c.b,Cross(c.rb,n)),c.rb)); return 1./k; };
        c.m=mass(c.n); c.m1=mass(c.t1); c.m2=mass(c.t2);
        const double in=Dot(speed(c),c.n); c.want=(in<-.35*std::sqrt(high/.38)?-in*c.bounce:0.)+std::min(1.2*std::sqrt(high/.38),std::max(0.,c.deep-.004*high)*.14/dt);
        if(c.b>=0 && in<-.4) { const double hard=-in*(c.a==Count?1.4:1.); if(hard>loud*.7 || ticks%6==0) { ++knocks; loud=hard; where=c.at; } }
    }
    loud*=.9;
    for(int round=0;round<8;round++) for(Touch& c:all) {
        const V v=speed(c); const double was=c.push; c.push=std::max(0.,c.push+(c.want-Dot(v,c.n))*c.m); kick(c,c.n*(c.push-was));
        const V u=speed(c); const double most=c.rub*c.push,s1=c.sx,s2=c.sy; c.sx-=Dot(u,c.t1)*c.m1; c.sy-=Dot(u,c.t2)*c.m2; const double n=std::sqrt(c.sx*c.sx+c.sy*c.sy); if(n>most) { const double k=n>1e-12?most/n:0.; c.sx*=k; c.sy*=k; }
        kick(c,c.t1*(c.sx-s1)+c.t2*(c.sy-s2));
    }

    // ---- And on.
    const double scale=std::sqrt(high/.38);
    for(int i=0;i<=Count;i++) {
        if(i==Count?!rolls:gone[size_t(i)]) continue;
        Body& b=body(i); if(b.still) continue;
        const double spin=Size(b.w); if(spin>60./scale) b.w=b.w*(60./scale/spin);
        b.w=b.w*(1.-dt*(i==Count?.05:.5)); b.at=b.at+b.v*dt; const Q d{b.w.x*dt*.5,b.w.y*dt*.5,b.w.z*dt*.5,0.}; const Q e=Times(d,b.q); b.q=Unit({b.q.x+e.x,b.q.y+e.y,b.q.z+e.z,b.q.w+e.w});
        if(i==Count) { if(b.at.x>End()-ballR*1.6) b.v=b.v*(1.-std::min(1.,dt*6.)); }
        // A pin that lies rolls out, and after a few seconds the whole heap grows tired.
        else {
            const double late=std::max(0.,first*dt-2.4-.4*scale)*3.2,tired=late+(Upright(i)<.3624 && b.at.z<.3*high?1.6:0.);
            const double k=std::max(0.,1.-dt*tired); b.v.x*=k; b.v.y*=k; b.w=b.w*k;
        }
        const bool over=i==Count && b.at.x>End()-ballR*1.7;       // the ball against the curtain: its last turn is nobody's business
        if(over) b.w=b.w*(1.-std::min(1.,dt*3.));
        // Trembling is not moving: whoever is where he was a moment ago has come to rest; and the longer it takes, the sooner it is good enough.
        const V now=i==Count?V():Turned(b.q,{0.,0.,1.}); const bool leans=i<Count && Upright(i)<.9982 && Upright(i)>.4536 && first*dt<2.5+scale*.6;
        const double lazy=1.+std::max(0.,first*dt-2.4-.4*scale)*.7;
        if(leans || Size(b.at-b.then)>.012*high*lazy || Size(now-b.up)>.02*lazy) { b.then=b.at; b.up=now; b.rest=0.; } else b.rest+=dt;
        if(b.rest>.3*std::sqrt(scale)) { b.still=true; b.v=b.w=V(); if(i<Count && Upright(i)>.9982) { b.q={0.,0.,b.q.z,b.q.w}; b.q=Unit(b.q); b.at.z=Foot*high; } }
    }
}
}
