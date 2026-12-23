// Right through the earth: see IslandAarde.h.
#include "IslandSim.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace
{
constexpr double PI_=3.141592653589793,Arc=PI_*Aarde::Side,Turns=Aarde::High,Rises=Aarde::High+Arc;
double Ease(double a,double b,double x) { x=std::clamp((x-a)/(b-a),0.,1.); return x*x*(3.-2.*x); }
double Chance(unsigned& d) { d=d*1664525u+1013904223u; return double(d>>8)*(1./16777216.); }
}

const Aarde::End_ Aarde::Ends[2]={{RigX+1.,RigY-17.,RigDeck,1.15},{RocketX-160.,RocketY-44.,Ground,.27}};
const Aarde::V Aarde::Mid{RigX,RigY,700.};

// ------------------------------------------------------------------ the way
Aarde::Frame Aarde::On(double q,int from)
{
    q=std::clamp(q,0.,Long); Frame f; double ax,az;                                      // ahead for who comes from the rig
    if(q<Turns) { f.at={Mid.x-Side,Mid.y,Mid.z+High-q}; ax=0.; az=-1.; f.up={1.,0.,0.}; }
    else if(q<Rises) { const double a=(q-Turns)/Side,c=std::cos(a),s=std::sin(a); f.at={Mid.x-Side*c,Mid.y,Mid.z-Side*s}; ax=s; az=-c; f.up={c,0.,s}; }
    else { f.at={Mid.x+Side,Mid.y,Mid.z+q-Rises}; ax=0.; az=1.; f.up={-1.,0.,0.}; }
    const double way=from==1?-1.:1.; f.ahead={ax*way,0.,az*way}; f.right={0.,way,0.}; return f;
}
bool Aarde::Finds(const V& p,double& q,double& right,double& up)
{
    const double x=p.x-Mid.x,y=p.y-Mid.y,z=p.z-Mid.z; if(std::abs(y)>Free+3. || std::abs(x)>Side+Free+3. || z>High+4. || z<-Side-Free-3.) return false;
    if(z>0.) { if(std::abs(std::abs(x)-Side)>Free+3.) return false; q=x<0.?Turns-z:Rises+z; up=Side-std::abs(x); }
    else { const double r=std::hypot(x,z); if(std::abs(r-Side)>Free+3.) return false; q=Turns+std::atan2(-z,-x)*Side; up=Side-r; }
    q=std::clamp(q,0.,Long); right=y; return true;
}
int Aarde::Room(double q) { return q<Tube?std::clamp(int(q/30.),0,3):q>Long-Tube?8-std::clamp(int((Long-q)/30.),0,3):4; }
double Aarde::Pace(double s)
{
    const double falls=6.+8.5*Ease(0.,18.,s),slow=Ease(High-24.,High+6.,s)*(1.-Ease(Long-High-6.,Long-High+26.,s)),leaps=2.5*Ease(Long-60.,Long-10.,s);
    return falls+(6.3-falls)*slow+leaps;
}
double Aarde::Drilled() const { return boring?depth+Ease(0.,1.5,drills):double(depth); }
Aarde::Frame Aarde::Body() const
{
    Frame f=On(Q(),std::max(0,from)); f.at.x+=f.up.x*up; f.at.y+=f.right.y*right; f.at.z+=f.up.z*up;
    if(from>=0 && out>=0.) { const End_& e=Ends[1-from]; f.at={e.x,e.y,e.z-1.7}; f.ahead={std::cos(e.yaw),std::sin(e.yaw),0.}; f.up={0.,0.,1.}; f.right={-std::sin(e.yaw),std::cos(e.yaw),0.}; }
    else if(!Inside() && from>=0) {                                                            // the hop: up over the rim, and feet first into the dark
        const End_& e=Ends[from]; const double k=std::clamp(t/Hop,0.,1.),in=Ease(0.,.55,k); f.at={start.x+(e.x-start.x)*in,start.y+(e.y-start.y)*in,start.z+(e.z+Rim-start.z)*in+3.4*k*(1.-k)*1.5-2.4*Ease(.5,1.,k)};
        f.ahead={0.,0.,-1.}; f.up={std::cos(e.yaw),std::sin(e.yaw),0.}; f.right={-std::sin(e.yaw),std::cos(e.yaw),0.};
    }
    return f;
}
double Aarde::Turned() const { return flip<.9?Ease(0.,1.,flip/.9):0.; }
void Aarde::Tumble() { if(Inside() && flip>.75) { flip=0.; ++flips; Tell(Say::Flip,Body().at,flips,true); } }
Aarde::V Aarde::At(const Toy& o) const { Frame f=On(o.q,0); f.at.x+=f.up.x*o.in; f.at.y+=o.side; f.at.z+=f.up.z*o.in; return f.at; }

// ------------------------------------------------------------------ the pipes, the lever and the boards
void Aarde::Stand(Game& g)
{
    for(int i=0;i<2;i++) {
        const End_& e=Ends[i]; g.walls.push_back({e.x,e.y,Round*.9,Round*.9,e.z+Rim,e.z-.2,true});
        for(double s:{-1.,1.}) g.walls.push_back({e.x+s*1.5,e.y+BoardY,.22,.22,e.z+5.,e.z-.1});
    }
    g.walls.push_back({Ends[0].x+LeverX,Ends[0].y+LeverY,.45,.35,Ends[0].z+1.1,Ends[0].z-.1});
}

Aarde::Offer Aarde::Near(const Game& g,int* end) const
{
    if(gone || Falls() || g.active!=Foot || g.airborne || g.Swimming()) return Offer::Nothing;
    const Pose& p=g.fleet[size_t(Foot)];
    for(int i=0;i<2;i++) {
        const End_& e=Ends[i]; if(std::abs(p.z-e.z)>1.2) continue;
        if(i==0 && std::hypot(p.x-e.x-LeverX,p.y-e.y-LeverY)<1.7) { if(end) *end=0; return Offer::Lever; }
        if((i==1 || Open()) && std::hypot(p.x-e.x,p.y-e.y)<Round+1.) { if(end) *end=i; return Offer::Hole; }
    }
    return Offer::Nothing;
}

bool Aarde::Use(Game& g,Werf& w)
{
    int end=0; const Offer o=Near(g,&end); const Pose& p=g.fleet[size_t(Foot)];
    if(o==Offer::Lever) {
        const End_& e=Ends[0]; pulled=0.; Tell(Say::Lever,{e.x+LeverX,e.y+LeverY,e.z+1.1},depth,true);
        if(Open()) { const int which=burps++%Layers; popped[0]=0.; what[0]=which; Tell(Say::Burp,{e.x,e.y,e.z+Rim},which,true); w.told.push_back({Pops,0,2.,double(which),0.,0.}); Throw(g,0,7.5,false); return false; }
        if(boring) Burst(g);                                                             // who pulls fast drills fast
        if(!Open()) { boring=true; drills=0.; w.told.push_back({Drills,depth+1,0.,0.,0.,0.}); }
        return false;
    }
    if(o!=Offer::Hole) return false;
    from=end; t=s=0.; out=-1.; v=Pace(0.); rate=1.; right=up=vr=vu=0.; still=9.; flip=9.; flips=touched=0; start={p.x,p.y,p.z}; ++trips; held=true; with=-1; together=0.;
    // What floats in each room, elsewhere every time.
    unsigned dice=unsigned(trips*7919+end*104729+13);
    for(int k=0;k<Toys;k++) { const int room=k/4; Toy& o2=toys[size_t(k)]; o2.gone=99.; o2.q=(room<4?room*30.:Long-Tube+(room-4)*30.)+4.+(k%4)*6.6+Chance(dice)*3.; const double a=Chance(dice)*2.*PI_,r=.7+2.2*Chance(dice); o2.side=std::cos(a)*r; o2.in=std::sin(a)*r; }
    Tell(Say::In,{Ends[end].x,Ends[end].y,Ends[end].z+Rim},end,true); w.told.push_back({Pops,end,1.,0.,0.,0.}); return true;
}

// Whoever stands on the lid flies up, and comes down on his feet.
void Aarde::Throw(Game& g,int end,double fast,bool over)
{
    if(g.active!=Foot || g.Hauled() || Falls()) return;
    Pose& p=g.fleet[size_t(Foot)]; const End_& e=Ends[end]; const double x=p.x-e.x,y=p.y-e.y,off=std::hypot(x,y); if(off>Round+.35 || p.z<e.z-.3 || p.z>e.z+3.) return;
    p.vz=std::max(p.vz,fast); g.airborne=true; if(over) { g.salto=1.; g.saltoTime=2.*fast/16.*.82; g.saltoWay=1; }
    if(Open()) { p.yaw=e.yaw; p.speed=std::max(p.speed,6.4); }                                    // the hole is open now: beside it (in the air his pace goes down 6 a second)
}

void Aarde::Burst(Game& g)
{
    if(!boring) return;
    boring=false; drills=0.; const int which=depth++; const End_& e=Ends[0]; popped[0]=0.; what[0]=which; Tell(Open()?Say::Through:Say::Burst,{e.x,e.y,e.z+Rim},which);
    if(Open()) { popped[1]=0.; what[1]=which; Tell(Say::Through,{Ends[1].x,Ends[1].y,Ends[1].z+Rim},which); }
    Throw(g,0,Open()?21.:6.+depth*.95,depth>=3); if(Open()) Throw(g,1,21.,true);
}

void Aarde::Leave(Game& g,bool through)
{
    if(!Falls()) return;
    Pose& p=g.fleet[size_t(Foot)]; const int end=through?1-from:from; const End_& e=Ends[end]; from=-1; out=-1.; with=-1; together=0.; p.yaw=e.yaw; p.pitch=p.bank=0.;
    if(!through) { p.x=e.x+std::cos(e.yaw)*3.4; p.y=e.y+std::sin(e.yaw)*3.4; p.z=g.Floor(p.x,p.y,e.z+.5); p.speed=p.vz=0.; return; }
    p.x=e.x+std::cos(e.yaw)*.4; p.y=e.y+std::sin(e.yaw)*.4; p.z=e.z+Rim+.1; p.speed=6.4; p.vz=13.5; g.airborne=true; g.salto=1.; g.saltoTime=1.35; g.saltoWay=1; depth=std::max(depth,Layers); boring=false;
    popped[end]=0.; what[end]=end?8:0; Tell(Say::Out,{e.x,e.y,e.z+Rim},end,true);
}

// ------------------------------------------------------------------ with friends
void Aarde::Hear(int kind,int which,double a,double b)
{
    if(!std::isfinite(a+b)) return;
    if(kind==Drills && which>0 && which<=Layers) {
        if(a>.5) { if(which>depth) { depth=which; boring=false; } return; }               // how it stands there
        if(which<=depth) return;
        depth=which-1; boring=true; drills=0.; pulled=0.; Tell(Say::Lever,{Ends[0].x+LeverX,Ends[0].y+LeverY,Ends[0].z+1.1},depth);
    } else if(kind==Pops && (which==0 || which==1)) {
        const V at{Ends[which].x,Ends[which].y,Ends[which].z+Rim}; const int how=int(std::clamp(a,0.,2.));
        if(how==1) { Tell(Say::In,at,which); return; }
        if(how==0) { depth=Layers; boring=false; }
        popped[which]=0.; what[which]=how==2?int(std::clamp(b,0.,8.)):which?8:0; if(how==2) { pulled=0.; burps=what[which]+1; } Tell(how==2?Say::Burp:Say::Out,at,how==2?what[which]:which);
    }
}
void Aarde::Greets(const Game& g,Werf& w) const { if(depth && g.words.Leads()) w.told.push_back({Drills,depth,1.,0.,0.,0.}); }

// ------------------------------------------------------------------ every step
void Aarde::Step(Game& g,Werf& w,const Control& c,double dt)
{
    if(gone) return;
    drills+=dt; pulled+=dt; for(double& p:popped) p+=dt;
    if(boring && drills>1.5) { Burst(g); }
    if(from>=0 && w.on!=Werf::Earth) from=-1;                                            // something else took him away
    // Who else is in it, and which way he goes: both follow from where he is.
    for(int i=0;i<Friends;i++) {
        Mate& m=mates[size_t(i)]; double q=0.,r=0.,u=0.; const bool in=i<int(w.others.size()) && Finds({w.others[size_t(i)].x,w.others[size_t(i)].y,w.others[size_t(i)].z+.46},q,r,u);
        if(!in) { m=Mate{}; continue; }
        if(!m.in) { m.fast=q<Half?6.:-6.; } else if(dt>0.) m.fast+=(std::clamp((q-m.q)/dt,-40.,40.)-m.fast)*(1.-std::exp(-dt*5.));
        m.in=true; m.q=q; m.right=r; m.up=u;
    }
    if(from<0) {
        // Who simply walks over the edge of an open pipe falls in as well.
        const Pose& p=g.fleet[size_t(Foot)];
        if(g.active==Foot && !g.Hauled() && !g.airborne) for(int i=0;i<2;i++) if((i==1 || Open()) && popped[i]>1.2 && std::hypot(p.x-Ends[i].x,p.y-Ends[i].y)<Wide*.8 && std::abs(p.z-Ends[i].z-Rim)<.3) if(int e=0;Near(g,&e)==Offer::Hole && Use(g,w)) { w.on=Werf::Earth; w.since=0.; g.airborne=false; break; }
        return;
    }
    const double was=t; t+=dt; flip+=dt; if(t<Hop) return;
    if(out>=0.) { out+=dt; if(out>=Waits) { const int end=1-from; w.on=Werf::None; w.told.push_back({Pops,end,0.,0.,0.,0.}); Leave(g,true); } return; }
    if(was<Hop) Tell(Say::Enter,Body().at,from,true);
    // Two find each other: who is behind falls faster, who is ahead slower; and two who come from both sides are at the heart at the same time.
    const double half=Half-s; double want=1.; int near_=-1; double least=1e9;
    for(int i=0;i<Friends;i++) {
        const Mate& m=mates[size_t(i)]; if(!m.in) continue;
        const bool same=m.Back()==(from==1); const double his=same?(from==1?Long-m.q:m.q):(from==1?m.q:Long-m.q);      // how far along his own way
        const double gap=std::abs(m.q-Q()); const Frame a=Body(),b=On(m.q,0); const double dx=b.at.x+b.up.x*m.up-a.at.x,dy=Mid.y+m.right-a.at.y,dz=b.at.z+b.up.z*m.up-a.at.z,d=std::sqrt(dx*dx+dy*dy+dz*dz);
        if(d<least) { least=d; near_=i; }
        if(same) { const double ahead=his-s; if(std::abs(ahead)<90.) want=ahead>.8?1.+std::min(.6,ahead*.06):ahead<-.8?1.-std::min(.42,-ahead*.05):want; }
        else if(half>-2. && Half-his>-2.) { if(gap<11. && together<3.6) want=.30; else want=1.+std::clamp((half-(Half-his))*.03,-.45,.7); }
    }
    if(near_>=0 && least<(with>=0?5.:3.6)) {
        if(with<0) { with=near_; together=0.; } const double before=together; together+=dt; if(before<.25 && together>=.25) { ++meets; Tell(Say::Meet,Body().at,meets,true); }
    } else if(with>=0) { with=-1; together=0.; }
    rate+=(want-rate)*(1.-std::exp(-dt*3.)); v+=(Pace(s)-v)*(1.-std::exp(-dt*6.)); const double before=s; s+=v*rate*dt;
    if(before<High-Cave*.5 && s>=High-Cave*.5) Tell(Say::Heart,Mid,from,true);
    // He steers: across the picture, and up and down in it. Left alone he drifts; beside a friend he turns round him.
    const double sx=c.steer,sy=c.go-c.brake; still=std::abs(sx)+std::abs(sy)>.1?0.:still+dt; double ar=sx*19.,au=sy*19.;
    if(still>.9 && near_>=0 && least<6. && mates[size_t(near_)].Back()==(from==1)) {
        const Mate& m=mates[size_t(near_)]; const double way=from==1?-1.:1.,mr=m.right*way,rr=right-mr,uu=up-m.up,far_=std::max(.2,std::hypot(rr,uu)),k=2.6; ar+=((mr*.5+rr/far_*1.1)-right)*k-uu/far_*3.2; au+=((m.up*.5+uu/far_*1.1)-up)*k+rr/far_*3.2;
    }
    vr+=(ar-vr*3.4)*dt; vu+=(au-vu*3.4)*dt; right+=vr*dt; up+=vu*dt;
    if(const double r=std::hypot(right,up);r>Free) { const double nx=right/r,ny=up/r,hard=vr*nx+vu*ny; right=nx*Free; up=ny*Free; if(hard>0.) { vr-=nx*hard*1.5; vu-=ny*hard*1.5; if(hard>3.2) Tell(Say::Bump,Body().at,Room(Q()),true); } }
    const bool now=c.jump; if(now && !held) Tumble(); held=now;
    for(int k=0;k<Toys;k++) {
        Toy& o=toys[size_t(k)]; if(o.gone<90.) { o.gone+=dt; continue; }
        if(std::abs(o.q-Q())>2.5) continue;
        const V a=At(o),b=Body().at; const double dx=b.x-a.x,dy=b.y-a.y,dz=b.z-a.z; if(dx*dx+dy*dy+dz*dz>1.25*1.25) continue;
        o.gone=0.; ++touched; const int room=Room(o.q); if(room==5) { const double w2=from==1?-1.:1.,rr=right-o.side*w2,uu=up-o.in,l=std::max(.2,std::hypot(rr,uu)); vr+=rr/l*5.; vu+=uu/l*5.; } Tell(Say::Touch,a,room,true);
    }
    if(s>=Long) out=0.;
}
}
