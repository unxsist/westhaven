// ZOEF, the little plane that does what his arms say (IslandZwaai.h). No engine types.
#include "IslandSim.h"
#include "IslandWerf.h"
#include <algorithm>
#include <cmath>

namespace island
{
using Z=Zwaai;
static constexpr double PI_=3.14159265358979323846;
static double Ease(double q) { q=std::clamp(q,0.,1.); return q*q*(3.-2.*q); }
static double Part(double t,double a,double b) { return b>a?std::clamp((t-a)/(b-a),0.,1.):t>=a?1.:0.; }
static double Round_(double a) { return std::remainder(a,2.*PI_); }
static Z::V Plus(const Z::V& a,const Z::V& b,double k=1.) { return {a.x+b.x*k,a.y+b.y*k,a.z+b.z*k}; }
static Z::V Less(const Z::V& a,const Z::V& b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
static double Long(const Z::V& a) { return std::sqrt(a.x*a.x+a.y*a.y+a.z*a.z); }
static double Dot_(const Z::V& a,const Z::V& b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
static Z::V One(const Z::V& a) { const double l=std::max(1e-9,Long(a)); return {a.x/l,a.y/l,a.z/l}; }

// Its axes, as the pictures turn it: yaw, then the nose up, then over on its side (a positive roll puts the right wing down).
static void Axes(const Z::Body& b,Z::V& f,Z::V& r,Z::V& u)
{
    const double cy=std::cos(b.yaw),sy=std::sin(b.yaw),cp=std::cos(b.pitch),sp=std::sin(b.pitch),cr=std::cos(b.roll),sr=std::sin(b.roll);
    f={cp*cy,cp*sy,sp}; r={sr*sp*cy-cr*sy,sr*sp*sy+cr*cy,-sr*cp}; u={-(cr*sp*cy+sr*sy),cy*sr-cr*sp*sy,cr*cp};
}
Z::V Zwaai::Point(const Body& b,double x,double y,double z) const
{
    V f,r,u; Axes(b,f,r,u); return {b.at.x+f.x*x+r.x*y+u.x*z,b.at.y+f.y*x+r.y*y+u.y*z,b.at.z+f.z*x+r.z*y+u.z*z};
}

// ------------------------------------------------------------------ the flight
// A line through a few places, made round; the time along it; and which way is up for whoever sits in it: against what pulls at him, so that it leans into every
// bend and hangs upside down at the top of a loop all by itself.
void Zwaai::Plan()
{
    if(planned==count && plannedFrom.at.x==from.at.x && plannedFrom.at.y==from.at.y && !way.empty()) return;
    planned=count; plannedFrom=from; way.clear();
    // Written as if it flies off to the east; the town stands there, so the whole line is turned over at the end and it goes to the west, over the runway.
    constexpr double F=at::VY(-66.);                                                          // what lies far from the field keeps its place between the buildings, wherever the field is
    const double x0=2.*X-from.at.x,y0=from.at.y,g=Floor,sky=Floor+Sky; const int which=Which();
    std::vector<V> c; const auto P=[&](double x,double y,double z) { c.push_back({x,y,z}); };
    P(x0,y0,g); P(x0,y0+5.,g); P(x0,y0+11.,g); P(x0+.5,y0+18.,g+1.); P(x0+3.,y0+27.,g+4.);
    P(X+15.,F+55.,g+9.); P(X+35.,F+72.,g+13.); P(X+54.,F+83.,sky); for(int i=0;i<5;i++) { const double a=PI_*.25*i; P(X+66.+13.5*std::sin(a),F+73.5+13.5*std::cos(a),sky); } P(X+52.,StripY,sky); P(X+40.,StripY,sky);
    const auto Ring=[&](double at,double y,double r,double aside,int n) { for(int i=1;i<n;i++) { const double a=2.*PI_*i/n; P(at-r*std::sin(a),y-aside*i,sky+r-r*std::cos(a)); } };      // upwards and round; a hair aside, so that it does not fly into its own smoke
    if(which==Loop) { P(X+26.,StripY,sky); P(X+13.,StripY,sky); P(X,StripY,sky); Ring(X,StripY,11.,.2,14); P(X-1.,StripY-2.8,sky); P(X-15.,StripY-3.,sky); }
    else if(which==Twice) { P(X+28.,StripY,sky); P(X+16.,StripY,sky); Ring(X+16.,StripY,8.5,.2,12); P(X+15.,StripY-2.4,sky); P(X+2.,StripY-2.6,sky); P(X-12.,StripY-2.8,sky); Ring(X-12.,StripY-2.8,12.5,.2,14); P(X-13.,StripY-5.6,sky); P(X-26.,StripY-6.,sky); }
    else if(which==Rolls) { for(double q=28.;q>-31.;q-=14.) P(X+q,StripY,sky+1.); }
    else {                                                                              // an eight that lies on its side, as wide as a house is long
        P(X+27.,StripY,sky+.3); P(X+14.,StripY,sky+2.5); for(int i=0;i<=24;i++) { const double a=2.*PI_*i/24; P(X-19.*std::sin(a),StripY-.15*i,sky+11.+9.*std::sin(2.*a)); } P(X-13.,StripY-4.,sky+17.); P(X-27.,StripY-4.,sky+13.);
    }
    P(X-38.,StripY-5.,sky); P(X-51.,StripY-11.,g+14.); P(X-60.,F+42.,g+14.); P(X-61.,F+20.,g+13.); P(X-53.,F-6.,g+12.);
    // Round behind him and from there right over his head; over the field, a turn above the runway, and in. (On the other side of the field stands a hangar.)
    P(X-45.,F-27.,g+11.); P(X-31.,F-43.,g+10.); P(X-14.,F-47.,g+9.); P(X-2.5,F-35.,g+7.8); P(X,SpotY,g+6.5); P(X,SpotY+17.,g+6.6); P(X-.5,SpotY+36.,g+7.6); P(X-1.,SpotY+57.,g+9.4);
    P(X+5.,Y+57.,g+10.8); P(X+13.5,Y+73.,g+11.3); P(X+14.,Y+90.,g+11.); P(X+3.,Y+100.,g+10.2); P(X-9.,Y+92.,g+9.2); P(X-9.,Y+77.,g+8.); P(X-2.5,Y+63.,g+6.7);
    P(HomeX,HomeY+48.,g+5.4); P(HomeX,HomeY+36.,g+2.9); P(HomeX,HomeY+25.,g+.9); P(HomeX,HomeY+16.,g+.06); P(HomeX,HomeY+9.,g); P(HomeX,HomeY+4.,g); P(HomeX,HomeY,g);
    for(V& p:c) p.x=2.*X-p.x;
    // Through the places (Catmull and Rom, evenly by distance), then rubbed smooth.
    std::vector<V> fine; const size_t n=c.size();
    for(size_t i=0;i+1<n;i++) {
        const V &a=c[i?i-1:0],&b=c[i],&d=c[i+1],&e=c[std::min(n-1,i+2)]; const double l=Long(Less(d,b)); const int m=std::max(1,int(l/.5));
        const auto Knot=[](const V& p,const V& q) { return std::max(1e-3,std::sqrt(Long(Less(q,p)))); }; const double t1=Knot(a,b),t2=t1+Knot(b,d),t3=t2+Knot(d,e);
        for(int k=0;k<m;k++) {
            const double u=t1+(t2-t1)*k/m; const auto Mix=[](const V& p,const V& q,double ta,double tb,double at) { const double w=(at-ta)/(tb-ta); return V{p.x+(q.x-p.x)*w,p.y+(q.y-p.y)*w,p.z+(q.z-p.z)*w}; };
            const V a1=i?Mix(a,b,0.,t1,u):b,a2=Mix(b,d,t1,t2,u),a3=i+2<n?Mix(d,e,t2,t3,u):d; const V b1=i?Mix(a1,a2,0.,t2,u):a2,b2=i+2<n?Mix(a2,a3,t1,t3,u):a2; fine.push_back(Mix(b1,b2,t1,t2,u));
        }
    }
    fine.push_back(c.back());
    const size_t N=fine.size();
    for(int k=0;k<24;k++) { std::vector<V> soft=fine; for(size_t i=2;i+2<N;i++) { soft[i]={(fine[i-1].x+2.*fine[i].x+fine[i+1].x)*.25,(fine[i-1].y+2.*fine[i].y+fine[i+1].y)*.25,(fine[i-1].z+2.*fine[i].z+fine[i+1].z)*.25}; } fine=soft; }
    for(V& p:fine) p.z=std::max(p.z,g);
    way.resize(N); double s=0.; for(size_t i=0;i<N;i++) { if(i) s+=Long(Less(fine[i],fine[i-1])); way[i].p=fine[i]; way[i].s=s; }
    const double whole=s;
    // How fast: away with a roar, seventeen metres a second, slower to the ground.
    double at=1.7;
    for(size_t i=0;i<N;i++) {
        const double q=way[i].s,left=whole-q; way[i].v=std::max(.35,std::min({17.,std::sqrt(.3+2.*8.5*q),std::sqrt(.06+2.*3.3*std::max(0.,left)),11.+std::max(0.,left-34.)*.09}));
        if(i) at+=2.*(way[i].s-way[i-1].s)/(way[i].v+way[i-1].v);
        way[i].t=at;
    }
    lasts=at+.7;
    // Which way is up.
    std::vector<V> up(N); const int w=6;
    for(size_t i=0;i<N;i++) {
        const size_t a=i<size_t(w)?0:i-size_t(w),b=std::min(N-1,i+size_t(w)); if(b<=a+1) { up[i]={0.,0.,1.}; continue; }
        const V f=One(Less(way[b].p,way[a].p)),f0=One(Less(way[i].p,way[a].p)),f1=One(Less(way[b].p,way[i].p)); const double l=std::max(.2,(way[b].s-way[a].s)*.5),v2=way[i].v*way[i].v;
        V pull=i>a && b>i?V{(f1.x-f0.x)/l*v2,(f1.y-f0.y)/l*v2,(f1.z-f0.z)/l*v2}:V{}; const double air=Ease((way[i].p.z-g)/2.5); pull={pull.x*air,pull.y*air,pull.z*air+9.81}; const double along=Dot_(pull,f); pull=Plus(pull,f,-along);
        up[i]=One(pull);
    }
    for(int k=0;k<18;k++) { std::vector<V> soft=up; for(size_t i=1;i+1<N;i++) soft[i]=One({up[i-1].x+2.*up[i].x+up[i+1].x,up[i-1].y+2.*up[i].y+up[i+1].y,up[i-1].z+2.*up[i].z+up[i+1].z}); up=soft; }
    for(size_t i=0;i<N;i++) way[i].up=up[i];
    // Where the trick is, for the smoke and for the rolls.
    double tricky=0.,tricked=0.; for(size_t i=1;i<N;i++) { const Dot& d=way[i]; if(std::abs(d.p.y-StripY)>8.5 || d.p.z<g+Sky-3. || d.p.x<=way[i-1].p.x) continue; if(tricky==0. && d.p.x>X-40.) tricky=d.t; if(d.p.x<X+27.) tricked=d.t; }
    smokeFrom=tricky-.4; smokeTo=tricked+2.5; turns=which==Rolls?2.:0.; rollFrom=tricky+.5; rollTo=tricked-.1;
}
double Zwaai::Speed(double at) const
{
    if(way.empty() || at<way.front().t || at>=way.back().t) return 0.;
    const auto it=std::upper_bound(way.begin(),way.end(),at,[](double q,const Dot& d) { return q<d.t; }); const Dot& b=*it; const Dot& a=*(it-1); const double k=(at-a.t)/std::max(1e-6,b.t-a.t); return a.v+(b.v-a.v)*k;
}
Z::Body Zwaai::Where(double at) const
{
    Body b=from; if(way.empty()) return b;
    const double begins=way.front().t;
    if(at<begins) {                                                                     // it turns round on its wheels, its nose to the runway, and shakes with impatience
        const double k=Ease(Part(at,.15,begins-.25)); b.yaw=from.yaw+Round_(PI_*.5-from.yaw)*k; b.roll=.012*std::sin(at*61.)*Part(at,.3,1.); b.pitch=.010*std::sin(at*47.)*Part(at,.3,1.); return b;
    }
    if(at>=way.back().t) { b.at=way.back().p; b.yaw=-PI_*.5; return b; }
    const auto it=std::upper_bound(way.begin(),way.end(),at,[](double q,const Dot& d) { return q<d.t; }); const size_t i=size_t(it-way.begin()); const Dot& d=way[i]; const Dot& a=way[i-1]; const double k=(at-a.t)/std::max(1e-6,d.t-a.t);
    b.at=Plus(a.p,Less(d.p,a.p),k);
    const auto Way=[&](size_t j) { const size_t p=j>3?j-3:0,q=std::min(way.size()-1,j+3); return One(Less(way[q].p,way[p].p)); };
    const V f=One(Plus(Way(i-1),Less(Way(i),Way(i-1)),k)); V u=One(Plus(a.up,Less(d.up,a.up),k)); u=One(Plus(u,f,-Dot_(u,f)));
    // Away from the ground and back to it the nose comes up a little: it leans on its wings.
    b.pitch=std::asin(std::clamp(f.z,-1.,1.)); b.yaw=std::atan2(f.y,f.x);
    // Its own right side for this yaw and pitch, and how far `up` stands from what would be up without any roll.
    Body flat=b; flat.roll=0.; V ff,fr,fu; Axes(flat,ff,fr,fu); b.roll=std::atan2(Dot_(u,fr),Dot_(u,fu));
    if(turns>0. && at>rollFrom && at<rollTo) b.roll+=2.*PI_*turns*Ease(Part(at,rollFrom,rollTo));
    const double near=1.-Ease((b.at.z-Floor)/3.),pace=Speed(at); if(near>0.) b.pitch+=.10*near*Ease((pace-7.)/6.)*(at<begins+6.?1.:Ease((b.at.z-Floor+.35)/.6));
    return b;
}
Z::V Zwaai::Calm(double at) const
{
    V sum; double all=0.; for(int i=-8;i<=8;i++) { const double q=i/9.,w=.5+.5*std::cos(PI_*q),when=std::clamp(at+q*2.1,0.,lasts); const V p=when<1.7?from.at:Where(when).at; sum=Plus(sum,p,w); all+=w; }
    return {sum.x/all,sum.y/all,sum.z/all};
}
void Zwaai::Start(double clock)
{
    from=plane; from.pitch=from.roll=0.; ++count; began=clock; t=0.; v=spin=0.; Plan(); Tell(Say::Rev,plane.at,1.,Which());
}

// ------------------------------------------------------------------ what stands there
void Zwaai::Stand(Game& g)
{
    // The round floor in strips, the lane to the taxiway, the dot he stands on.
    for(int i=-5;i<=5;i++) { const double y=i*3.40,half=std::sqrt(std::max(4.9,(Round+.3)*(Round+.3)-(std::abs(y)+.8)*(std::abs(y)+.8))); g.walls.push_back({X,Y+y,half,1.70,Floor,Ground-.4,true}); }
    g.walls.push_back({X,Y+16.6,7.6,1.2,Ground+.05,Ground-.4,true}); g.walls.push_back({SpotX,SpotY,2.2,2.2,Floor,Ground-.4,true});
    // The shed: two low walls, the round roof in strips, the back, the sign; what stands in it.
    constexpr double Wide=4.6,Tall=5.2,Mid=ShedX+4.;
    for(double s:{-1.,1.}) {
        g.walls.push_back({Mid,ShedY+s*(Wide+.02),4.05,.12,Ground+1.5,Ground});
        double y0=Wide; for(double y1:{4.2,3.55,2.6}) { const auto Arch=[&](double y,double r) { return .9+(Tall-.9)*r*std::pow(std::sqrt(std::max(0.,1.-y*y/(r*r*Wide*Wide))),.92); }; g.walls.push_back({Mid,ShedY+s*(y0+y1)*.5,4.05,(y0-y1)*.5,Ground+Arch(y1,1.),Ground+Arch(std::min(y0,.96*Wide),.965)}); y0=y1; }
    }
    g.walls.push_back({Mid,ShedY,4.05,2.6,Ground+Tall,Ground+4.35}); g.walls.push_back({ShedX+7.98,ShedY,.08,4.5,Ground+4.4,Ground}); g.walls.push_back({ShedX-.2,ShedY,.14,2.3,Ground+Tall+1.25,Ground+Tall});
    g.walls.push_back({ShedX+7.1,ShedY+3.4,.30,.30,Ground+.93,Ground}); g.walls.push_back({ShedX+7.05,ShedY-3.5,.45,.40,Ground+.87,Ground});
    g.walls.push_back({BenchX,BenchY,1.45,.30,Ground+.48,Ground});
}

// ------------------------------------------------------------------ what it means to him
Zwaai::Offer Zwaai::Near(const Game& g) const
{
    if(g.active!=Foot || g.airborne || g.Swimming()) return Offer::Nothing;
    const Pose& p=g.fleet[size_t(Foot)]; if(std::abs(p.x-X)>60. || std::abs(p.y-Y)>60. || p.z>6.) return Offer::Nothing;
    if(!mine && std::hypot(p.x-SpotX,p.y-SpotY)<1.9) return by<0?Offer::Wave:Offer::Nothing;
    if(!mine && p.z<Floor+.6 && Tile(p.x,p.y)>=0) return Offer::Swap;
    if(!Flies() && !mine && std::abs(v)<.6 && std::hypot(p.x-plane.at.x,p.y-plane.at.y)<3.3 && !(Other(0) && Other(1))) return Offer::In;
    return Offer::Nothing;
}
bool Zwaai::Use(Game& g,Werf& w)
{
    switch(Near(g)) {
    case Offer::Wave: { Pose& p=g.fleet[size_t(Foot)]; mine=true; since=0.; by=-1; send=0.; p.x=SpotX; p.y=SpotY; p.yaw=PI_*.5; p.speed=0.; Tell(Say::Take,{SpotX,SpotY,Floor}); return false; }
    case Offer::In: place=Other(0)?1:0; alone=0.; w.told.push_back({Sitting,(g.words.me&7)|1<<4|place<<3,0.,0.,0.,0.}); Tell(Say::Aboard,plane.at,1.,place); return true;
    case Offer::Swap: {
        const Pose& p=g.fleet[size_t(Foot)]; const int part=Tile(p.x,p.y); Put(part,(parts[size_t(part)]+1)%Kinds); ++stamps[size_t(part)]; whose[size_t(part)]=uint8_t(g.words.me&7);
        w.told.push_back({Builds,part*8+parts[size_t(part)],double(stamps[size_t(part)]),double(g.words.me&7),0.,0.}); return true; }
    default: return false;
    }
}
void Zwaai::Put(int part,int kind)
{
    if(part<0 || part>=Parts || kind<0 || kind>=Kinds) return;
    const size_t k=size_t(part); last[k]=parts[k]; parts[k]=uint8_t(kind); swapped[k]=0.;
    Tell(Say::Swap,Point(plane,part==Neus?2.2:part==Staart?-2.3:0.,0.,1.2),1.,part*8+kind); if(Whole()) Tell(Say::Set,Point(plane,0.,0.,1.2),1.,kind);
}
void Zwaai::Greets(const Game& g,Werf& w)
{
    if(!g.words.Leads()) return;
    for(size_t k=0;k<size_t(Parts);k++) { if(!stamps[k]) { stamps[k]=1; whose[k]=uint8_t(g.words.me&7); } w.told.push_back({Builds,int(k)*8+parts[k],double(stamps[k]),double(whose[k]),0.,0.}); }
}
void Zwaai::Leave(Pose& p) const
{
    // On the ground beside it, on the side where he stands; out of the air with a parachute (IslandWerf.cpp).
    const V o=Point(plane,-.3,-1.9,0.); p.x=o.x; p.y=o.y; p.z=Floor; p.yaw=plane.yaw-PI_*.5; p.vz=0.;
}
bool Zwaai::Solid(double x,double y,double z,double radius,double tall) const
{
    if(z>plane.at.z+High || z+tall<plane.at.z+.2 || std::abs(x-plane.at.x)>8. || std::abs(y-plane.at.y)>8.) return false;
    const double c=std::cos(plane.yaw),s=std::sin(plane.yaw),dx=x-plane.at.x,dy=y-plane.at.y,u=dx*c+dy*s,q=dy*c-dx*s;
    if(u>-Nose-radius && u<Nose+radius && std::abs(q)<.72+radius) return true;                                      // its body
    return u>-.35-radius && u<1.05+radius && std::abs(q)<3.5+radius && z+tall>plane.at.z+1.05 && z<plane.at.z+1.35;      // its wings, at the height of his chest
}

void Zwaai::Hear(int kind,int which,double a,double b,double c,double d,double clock)
{
    if(!std::isfinite(a+b+c+d)) return;
    if(kind==Builds) {
        const int part=which>>3,to=which&7; if(which<0 || part>=Parts || to>=Kinds || a<1. || a>30000. || b<0. || b>7.) return;
        // The later one counts; of two at the same moment the one of the lowest number, on both sides alike.
        const size_t k=size_t(part); const int stamp=int(a+.5); const uint8_t from_=uint8_t(b+.5); if(stamp<stamps[k] || (stamp==stamps[k] && from_>=whose[k])) return;
        stamps[k]=stamp; whose[k]=from_; if(parts[k]!=to) Put(part,to);
    } else if(kind==Rolls_) {
        const int who=which&7,how=(which>>3)&7; if(mine || Flies() || (by>=0 && by!=who && heard<1.)) return;
        if(std::hypot(a-X,b-Y)>Room+1.) return;
        if(how>int(Arm::Up)) return;
        if(which&64) { by=-1; arm=Arm::Down; heard=99.; Tell(Say::Give,{SpotX,SpotY,Floor}); return; }
        if(by!=who) Tell(Say::Take,{SpotX,SpotY,Floor});
        by=who; heard=0.; const Arm was=arm; arm=Arm(how);
        if(arm!=was && arm!=Arm::Down) Tell(Say::Point,plane.at,1.,how);
        // Softly to where it is on the other side: it goes on from there at that speed.
        aim={a,b,Floor}; aimYaw=c; v=std::clamp(d,-3.,8.);
    } else if(kind==Goes) {
        if(which<1 || which>1000000 || std::hypot(a-X,b-Y)>Room+1. || std::abs(d-clock)>60.) return;
        if(Flies() && which<=count) return;
        plane.at={a,b,Floor}; plane.yaw=c; count=which-1; Start(d); t=std::max(0.,clock-d);
    } else if(kind==Sitting) {
        const int who=which&7; mates[size_t(who)]=which&16?int8_t((which>>3)&1):int8_t(-1); Tell(which&16?Say::Aboard:Say::Out,plane.at,.7,which>>3&1);
    }
}

void Zwaai::Keys(Game& g,Control& c)
{
    go=steer=0.; jump=false; if(!mine) return;
    const Pose& p=g.fleet[size_t(Foot)];
    if(g.active!=Foot || std::hypot(p.x-SpotX,p.y-SpotY)>2.5 || g.airborne || g.Swimming()) { mine=false; arm=Arm::Down; stop=true; return; }      // a call, a trip, the reset key
    if(c.use && since>.5) { mine=false; arm=Arm::Down; stop=true; c.use=false; Tell(Say::Give,{SpotX,SpotY,Floor}); return; }
    c.use=false; go=std::clamp(c.go-c.brake,-1.,1.); steer=std::clamp(c.steer,-1.,1.); jump=c.jump; c.go=c.brake=c.steer=0.; c.jump=c.boost=false;
}

bool Zwaai::Clear(const Game& g,double x,double y) const
{
    if(std::hypot(x-X,y-Y)>Room) return false;
    const auto By=[&](double px,double py) { return std::hypot(px-x,py-y)<2.9 && std::hypot(px-x,py-y)<std::hypot(px-plane.at.x,py-plane.at.y); };
    if(!mine && g.active==Foot && g.werf.on!=Werf::Zoef && By(g.Player().x,g.Player().y)) return false;
    if(g.active!=Foot && By(g.Player().x,g.Player().y)) return false;
    for(size_t i=0;i<g.werf.others.size();i++) if(const auto& o=g.werf.others[i]; o.z<Floor+1. && By(o.x,o.y)) return false;
    return true;
}

void Zwaai::Step(Game& g,Werf& w,const Control& c,double dt)
{
    since+=dt; heard+=dt; nod+=dt; knock+=dt; idle=Waving()?0.:idle+dt;
    const double clock=w.clock; const bool aboard=w.on==Werf::Zoef; for(double& q:swapped) q+=dt;
    if(!w.outside) mates.fill(-1); else if(g.words.on) for(int k=0;k<8;k++) if(!(g.words.who>>k&1)) mates[size_t(k)]=-1;      // whoever left the game does not sit here any more
    // His own body turns after it as far as his neck would hurt otherwise; on the ground he looks straight ahead again.
    if(mine && g.active==Foot) { Pose& p=g.fleet[size_t(Foot)]; const double points=std::atan2(plane.at.y-p.y,plane.at.x-p.x),far_=std::hypot(plane.at.y-p.y,plane.at.x-p.x),want=PI_*.5+(Flies() && far_>9.?std::abs(Round_(points-PI_*.5))>2.2?0.:std::clamp(Round_(points-PI_*.5),-1.7,1.7):Flies()?Round_(p.yaw-PI_*.5):0.); p.yaw=Round_(p.yaw+std::clamp(Round_(want-p.yaw)*3.,-1.9,1.9)*dt); p.speed=0.; }
    if(stop) { stop=false; if(w.outside) w.told.push_back({Rolls_,(g.words.me&7)|64,plane.at.x,plane.at.y,plane.yaw,0.}); }
    if(by>=0 && heard>2.5) { by=-1; arm=Arm::Down; }
    near_=std::hypot(g.Player().x-X,g.Player().y-Y); const bool awake=near_<700. || Waving() || Flies() || aboard;
    if(aboard && c.jump && !toots) Tell(Say::Toot,plane.at,1.);
    toots=c.jump;
    if(Flies()) {
        const double was=t; t=clock-began; if(t<was) { began=clock-was-dt; t=was+dt; }      // the clock goes on, also when it is set right a little
        plane=Where(t); prop=std::min(1.,prop+dt*1.5); v=Speed(t); arm=mine?(jump || t<5.?Arm::Up:Arm::Down):arm;
        const auto Over=[&](double at) { return was<at && t>=at; };
        if(Over(1.7)) Tell(Say::Off,plane.at);
        if(Over(rollFrom)) Tell(Say::Trick,plane.at,1.,Which());
        if(t>smokeTo && !low && std::hypot(plane.at.x-SpotX,plane.at.y-SpotY)<14.) { low=true; Tell(Say::Low,plane.at); }
        if(!landed && t>smokeTo+4. && plane.at.z<Floor+.12) { landed=true; Tell(Say::Land,plane.at); }
        if(!Flies()) { low=landed=false; plane=Where(lasts); v=0.; Tell(Say::Home,plane.at,1.,Which()); aim=plane.at; aimYaw=plane.yaw; }
        return;
    }
    if(!awake) { plane=Body{{HomeX,HomeY,Floor},-PI_*.5,0.,0.}; v=spin=0.; prop=.0; return; }
    low=landed=false;

    // ---- Which way his arms say, seen from behind him.
    double want=0.,turn=plane.yaw; bool goes=false;
    if(mine) {
        const Arm was=arm; const double k=std::hypot(go,steer);
        arm=show?arm:k<.25?Arm::Down:std::abs(steer)>std::abs(go)?steer>0.?Arm::Right:Arm::Left:go>0.?Arm::Away:Arm::Come;
        if(arm!=was && arm!=Arm::Down) Tell(Say::Point,{SpotX,SpotY,Floor+1.6},1.,int(arm));
        if(k>=.25) { turn=PI_*.5+std::atan2(steer,go); want=6.4*std::min(1.,k); goes=true; }      // he looks to the south: his right hand is the west
    } else if(by>=0) {
        const double k=1.-std::exp(-7.*dt); plane.at.x+=(aim.x-plane.at.x)*k; plane.at.y+=(aim.y-plane.at.y)*k; aim.x+=std::cos(aimYaw)*v*dt; aim.y+=std::sin(aimYaw)*v*dt;
        if(std::hypot(aim.x-X,aim.y-Y)>Room) { aim.x=plane.at.x; aim.y=plane.at.y; }
        plane.yaw+=Round_(aimYaw-plane.yaw)*k;
    } else {
        // Nobody waves: after a while it goes home by itself, and looks where he is.
        const double dx=HomeX-plane.at.x,dy=HomeY-plane.at.y,far=std::hypot(dx,dy);
        if(idle>9. && far>.7) { turn=std::atan2(dy,dx); want=std::min(3.,far*.9); goes=true; }
        else if(idle>9. && std::abs(Round_(-PI_*.5-plane.yaw))>.04) { turn=-PI_*.5; goes=true; }
        // He sits in it and nobody else waves: the man with the ear muffs does it.
        if(aboard && std::abs(v)<.2) { alone+=dt; if(alone>2.6) { alone=0.; Start(clock); if(w.outside) w.told.push_back({Goes,count,from.at.x,from.at.y,from.yaw,began}); return; } }
    }
    if(by<0) {
        const double off=goes?Round_(turn-plane.yaw):0.; const double round=std::clamp(off*4.5,-2.7,2.7); spin+=(round-spin)*(1.-std::exp(-9.*dt)); plane.yaw=Round_(plane.yaw+spin*dt);
        const double due=want*std::max(0.,std::cos(off))*(std::abs(off)>1.2?0.:1.); v+=std::clamp(due-v,-9.*dt,6.5*dt);
        const double nx=plane.at.x+std::cos(plane.yaw)*v*dt,ny=plane.at.y+std::sin(plane.yaw)*v*dt,out=std::hypot(nx-X,ny-Y);
        if(v>.01) {
            if(Clear(g,nx,ny) || out<std::hypot(plane.at.x-X,plane.at.y-Y)) { plane.at.x=nx; plane.at.y=ny; }
            else { v=0.; if(nod>1.4) { nod=0.; Tell(Say::Nod,plane.at); } }                       // to here and no further: it shakes its nose
        }
        if(mine && jump && since>.4) { Start(clock); if(w.outside) w.told.push_back({Goes,count,from.at.x,from.at.y,from.yaw,began}); return; }
        if(mine && w.outside && (send-=dt)<=0.) { send=.1; w.told.push_back({Rolls_,(g.words.me&7)|int(arm)<<3,plane.at.x,plane.at.y,plane.yaw,v}); }
    }
    plane.at.z=Floor; prop+=((Waving() || aboard || goes?.55+.06*std::abs(v):.0)-prop)*(1.-std::exp(-1.6*dt));
    const double shake=nod<.9?std::sin(nod*21.)*std::exp(-3.*nod):0.; plane.roll=.02*std::clamp(-spin*v*.35,-3.,3.)+.10*shake; plane.pitch=.004*prop*std::sin(clock*43.)-.012*std::clamp(v-want,-3.,3.);

    // ---- What it bumps into: the pins and the great ball, or whatever he put there.
    if(near_<160. && std::abs(v)>.5) {
        const double cs=std::cos(plane.yaw),sn=std::sin(plane.yaw);
        for(Prop& toy:g.props) {
            if(toy.body<0 || toy.held || toy.gone || std::abs(toy.x-plane.at.x)>6. || std::abs(toy.y-plane.at.y)>6. || toy.z>Floor+2.) continue;
            const double dx=toy.x-plane.at.x,dy=toy.y-plane.at.y,u=dx*cs+dy*sn,q=dy*cs-dx*sn,r=toy.kind==Toy::Ball || toy.kind==Toy::Football?toy.size:.22*toy.size; if(u<0. || u>Nose+.15+r || std::abs(q)>.7+r) continue;
            body::Body& b=g.bodies.bodies[size_t(toy.body)]; const double along=b.v.x*cs+b.v.y*sn; if(along>v*1.05) continue;
            const bool fresh=!toy.moved; g.bodies.Wake(toy.body); b.touched=true; toy.rest=0.; const double push=v*1.25+.5-along,side=q*1.3; b.v.x+=cs*push-sn*side; b.v.y+=sn*push+cs*side; b.v.z+=toy.kind==Toy::Pin && fresh?1.4:.1;
            if(toy.kind==Toy::Pin && fresh) { b.w.x-=sn*3.; b.w.y+=cs*3.; }
            if(knock>.16) { knock=0.; Tell(toy.kind==Toy::Pin?Say::Pins:Say::Ball,{toy.x,toy.y,toy.z+.5},std::min(1.,v/5.)); }
        }
    }
}
}
