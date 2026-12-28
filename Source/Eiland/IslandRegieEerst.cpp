// The first six stories of the hidden director: the little ship that lost three parts, the giant duck adrift, the market by night, the whale whose
// calf lies on the sand, the star that fell, and the parade with himself on the float. What a script is: IslandRegie.h.
// Everything that is seen and heard (draw) follows from the state and the clock alone, so it is the same on every screen.
#include "IslandSim.h"
#include "IslandShape.h"
#include "IslandRegieSpul.h"
#include "IslandWeet.h"
#include <algorithm>
#include <cmath>

namespace island::regie
{
namespace
{
double Mix(double a,double b,double t) { return a+(b-a)*t; }
double Bump(double t) { return t<=0. || t>=1.?0.:std::sin(t*Pi); }                 // up and down again
double Hop(double t,double each) { return std::abs(std::sin(t/each*Pi)); }
double Hour(const Game& g) { return g.weather.hour; }
bool Evening(const Game& g) { const double h=Hour(g); return h>19. || h<5.4; }
struct Spot { double x,y; };
Spot From(const Act& a,double ahead,double right) { const double c=std::cos(a.yaw),s=std::sin(a.yaw); return {a.x+ahead*c-right*s,a.y+ahead*s+right*c}; }
double Away(const Pose& p,double x,double y) { return std::hypot(p.x-x,p.y-y); }
// What he brings home stays with whoever was there.
void Brings(const Game& g,Regie& r,Act& a,int key,Regie::Gift what) { if(r.Cue(a,key,.05)) { const Body me=Who(g,r.self); if(std::hypot(me.x-a.x,me.y-a.y)<260.) r.Give(what); } }

// ================================================================ the little ship
// How long nobody did anything in it.
double Idle(const Regie& r,const Act& a) { double last=std::max(a.since,a.beaten); for(int k=0;k<Deeds;k++) if(a.Has(k)) last=std::max(last,a.when[size_t(k)]); for(int k=0;k<a.items;k++) if(a.holder[size_t(k)]>=0) return 0.; return r.clock-last; }
namespace ship
{
enum : int { Falls, Waits, Mended, Boards, Flies, Goes, Helps };
constexpr double Down=8.2,Trip=62.,High=300.,Wide=86.,MoonBig=42.;
constexpr double PartX[3]={-2.1,1.5,-.3},PartY[3]={0.,0.,-2.0},PartZ[3]={1.25,1.75,.95};
constexpr Model Parts[3]={Model::Fin,Model::Lamp,Model::Gear}; constexpr uint32_t Tints[3]={0xff5a4a,0xffd23c,0x46c8ff};

bool Fits(const Game& g,Regie& r,Act& a)
{
    if(g.Player().z>90. || g.weather.rain>.7) return false;
    const Range q=Reach(g,r); double z=0.;
    return Seek(g,r,q.near,q.far,14,[&](double x,double y,double way) {
        if(!Flat(g,x,y,3.6,.6,z) || OnWay(g,x,y,5.) || !Roomy(g,x,y,7.) || !Sees(g,x,y,z+2.)) return false;
        const double first=r.Luck()*2.*Pi;
        for(int k=0;k<3;k++) {
            bool ok=false;
            for(int n=0;n<9 && !ok;n++) { const double b=first+k*2.1+(n%2?-1.:1.)*.18*n,d=15.+13.*r.Luck()-n*.6,px=x+d*std::cos(b),py=y+d*std::sin(b); double pz=0.; if(Flat(g,px,py,.9,.4,pz) && !OnWay(g,px,py,2.) && Walks(g,x+4.4*std::cos(b),y+4.4*std::sin(b),px,py)) { a.item[size_t(k)]={px,py,pz}; ok=true; } }
            if(!ok) return false;
        }
        a.items=3; a.x=x; a.y=y; a.z=z; a.yaw=way+Pi+.7; return true;
    });
}
struct Fly { double x,y,z,yaw,pitch,roll,squash; };
Fly Path(const Act& a,double t)
{
    const double r=Wide*Soft((t-2.)/13.)*Soft((Trip-2.-t)/13.),w=2.*Pi*2.4/Trip,th=a.yaw-Pi*.5+w*t,up=Soft(t/19.)*Soft((Trip-t)/19.);
    // Round and round while it climbs, once and a half round the moon, and down again to where it stood.
    const double cx=a.x,cy=a.y; return {cx+r*std::cos(th),cy+r*std::sin(th),a.z+.9+High*up+16.*std::sin(t*.42)*Soft((t-12.)/8.)*Soft((Trip-12.-t)/8.),Angle(th+Pi*.5),.10*std::sin(t*.42),-.16*Soft((t-4.)/6.)*Soft((Trip-4.-t)/6.)+.05*std::sin(t*1.7),1.};
}
Fly Ship(const Act& a,double t)
{
    Fly f{a.x,a.y,a.z,a.yaw,0.,0.,1.};
    switch(a.phase) {
    case Falls: {
        const double u=Clamp01(t/5.4); if(u<1.) { const double far=(1.-u)*170.,up=(1.-u*u*u)*150.; f.x-=far*std::cos(a.yaw); f.y-=far*std::sin(a.yaw); f.z+=up; f.roll=std::sin(t*7.)*.5; f.pitch=-.35; f.yaw+=t*2.6*(1.-u); f.x+=std::sin(t*3.1)*9.*(1.-u); f.y+=std::cos(t*2.7)*9.*(1.-u); break; }
        const double b=Clamp01((t-5.4)/1.9),h=b<.5?4.*b/.5*(1.-b/.5)*3.2:b<.85?4.*(b-.5)/.35*(1.-(b-.5)/.35)*.9:0.; f.z+=h-.18*Soft(b*2.); f.squash=1.-.38*std::exp(-9.*(t-5.4))-.2*(b>.5?std::exp(-14.*(b-.5)):0.); f.roll=.26*Soft(b); f.pitch=.16*std::sin(b*9.)*(1.-b); break; }
    case Waits: case Helps: f.z-=.18; f.roll=.26-.07*a.Count(0,3)+.012*std::sin(t*2.); f.squash=1.+.012*std::sin(t*3.2); for(int k=0;k<3;k++) if(a.Has(k)) { const double s=a.since+t-a.when[size_t(k)]; if(s<1.2) f.squash+=.16*std::sin(s*14.)*std::exp(-4.*s); } break;
    case Mended: { const double u=Soft(t/1.2); f.z+=-.18*(1.-u)+.9*Soft((t-1.)/1.4)+.06*std::sin(t*4.); f.roll=.05*(1.-u); f.yaw+=2.*Pi*Soft((t-.7)/1.7); f.squash=1.+.2*std::sin(t*13.)*std::exp(-2.6*t); break; }
    case Boards: f.z+=.9+.07*std::sin(t*2.2); f.roll=.02*std::sin(t*1.6); f.pitch=.02*std::sin(t*1.9); break;
    case Flies: return Path(a,std::clamp(t,0.,Trip));
    case Goes: {
        const Fly e=a.Has(20)?Path(a,Trip):Fly{a.x,a.y,a.z+.9,a.yaw,0.,0.,1.}; f=e; const double u=t-3.4; if(u<0.) { f.roll=.18*std::sin(t*8.)*Bump(t/3.); f.squash=1.-.22*Soft((t-2.8)/.6); break; }
        // A loop for a goodbye, and off to the stars.
        const double k=std::min(u,6.),loop=Clamp01((u-.8)/1.4)*2.*Pi; f.z+=3.*k*k*k+0.*loop; f.x+=22.*k*std::cos(f.yaw)+8.*std::sin(loop); f.y+=22.*k*std::sin(f.yaw)+8.*(1.-std::cos(loop)); f.pitch=.9*Soft(u); f.squash=1.+.35*std::exp(-3.*u); break; }
    default: break;
    }
    return f;
}
V On(const Fly& f,double ahead,double right,double up)
{
    const double c=std::cos(f.yaw),s=std::sin(f.yaw),cp=std::cos(f.pitch),sp=std::sin(f.pitch),cr=std::cos(f.roll),sr=std::sin(f.roll); const double x=ahead*cp-up*sp*cr,z=ahead*sp+up*cp*cr-right*sr,y=right*cr+up*sr; return {f.x+x*c-y*s,f.y+x*s+y*c,f.z+z*f.squash};
}
void Run(Game& g,Regie& r,Act& a,double)
{
    const double t=r.T(a); bool left=false;
    switch(a.phase) {
    case Falls: if(t>Down) r.Goes(a,Waits); break;
    case Waits:
        for(int k=0;k<3;k++) if(const int h=a.holder[size_t(k)];h>=0) if(const Body b=Who(g,h);std::hypot(b.x-a.x,b.y-a.y)<(b.rides?6.+b.length*.5:4.8)) r.Deed(g,a,k);
        if(a.Count(0,3)==3 && t>a.when[0]-a.since+.9 && t>a.when[1]-a.since+.9 && t>a.when[2]-a.since+.9) r.Goes(a,Mended);
        else if(a.lonely>120. || Idle(r,a)>200.) r.Goes(a,Helps);
        break;
    case Helps: if(t>5.) { a.done|=7u; r.Goes(a,Goes); } break;
    case Mended: if(t>3.2) r.Goes(a,Boards); break;
    case Boards: if(Aboard(r,a,g,a.x,a.y,55.,left)) { a.done|=1u<<20; a.when[20]=r.clock; r.Goes(a,Flies); } else if(left) r.Goes(a,Goes); break;
    case Flies: if(t>Trip) r.Goes(a,Goes); break;
    case Goes: if(t>10.) r.Ends(a); break;
    default: r.Ends(a);
    }
}
Can Offer(const Game& g,const Regie& r,const Act& a)
{
    const Pose& p=g.Player();
    if(a.phase==Waits && r.Holds(g,a)<0) for(int k=0;k<a.items;k++) if(!a.Has(k) && a.holder[size_t(k)]<0 && std::hypot(p.x-a.item[size_t(k)].x,p.y-a.item[size_t(k)].y)<(g.active==Foot?2.3:3.+g.Ride().length*.5) && std::abs(p.speed)<9. && std::abs(p.z-a.item[size_t(k)].z)<4.) return {Word::Take,k};
    if(a.phase==Boards && r.part.seat<0 && g.active==Foot && Away(p,a.x,a.y)<4.6) return {Word::Board,0};
    return {};
}
void Does(Game& g,Regie& r,Act& a,Can c) { if(c.word==Word::Take) { r.Grab(g,a,c.n); r.Say(Hear::Pop,a.item[size_t(c.n)].x,a.item[size_t(c.n)].y,a.item[size_t(c.n)].z+.6); } else if(c.word==Word::Board) r.Board(g,a); }
bool Wants(const Game& g,const Regie& r,const Act& a,int who,Goal& to)
{
    if(a.phase==Boards) { to={a.x,a.y,1.3}; return true; }
    if(a.phase!=Waits) return false;
    if(r.Holds(g,a)>=0) { to={a.x,a.y,1.3}; return true; }
    bool any=false; for(int k=0;k<3;k++) if(!a.Has(k) && a.holder[size_t(k)]<0 && (!any || k%2==who || a.Count(0,3)==2)) { to={a.item[size_t(k)].x,a.item[size_t(k)].y,1.3}; any=true; }
    return any;
}
bool Sits(const Game&,const Act& a,int k,double clock,Seat& q)
{
    if(a.phase!=Boards && a.phase!=Flies) return false;
    const double t=clock-a.since; const Fly f=Ship(a,t); constexpr double X[4]={.15,.15,-.9,-.9},Y[4]={1.62,-1.62,1.45,-1.45};
    q.at=On(f,X[k&3],Y[k&3],1.62); q.ahead={std::cos(f.yaw),std::sin(f.yaw),0.}; q.up={0.,0.,1.}; q.back=9.; q.rise=2.9;
    q.look={a.x,a.y,a.z+High+6.}; q.share=a.phase==Flies?.62*Soft((t-9.)/5.)*Soft((Trip-15.-t)/5.):0.; return true;
}
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a); const Fly f=Ship(a,t); const bool ok=a.phase>=Mended && a.phase!=Helps;
    if(a.phase==Goes && t>9.4) return;
    { Prop& p=s.Put(Model::Saucer,f.x,f.y,f.z,f.yaw,1.); p.pitch=f.pitch; p.roll=f.roll; p.squash=f.squash; p.glow=ok?.75+.25*std::sin(t*6.):a.phase==Falls?.5+.5*std::sin(t*31.):.12+.1*(std::sin(t*17.)>.6); if(a.phase>=Waits && a.phase<=Mended) { p.round=2.3; p.tall=2.2; } }
    if(ok) s.Light(f.x,f.y,f.z+.4,0x9fe8ff,1.4,14.);
    const double out=a.phase==Falls?Spring((t-7.3)/.8):1.; const V top=On(f,.2,0.,1.55);
    int miss=-1; double least=1.e9; for(int k=0;k<3;k++) if(!a.Has(k) && a.holder[size_t(k)]<0) { const double d=std::hypot(a.item[size_t(k)].x-a.x,a.item[size_t(k)].y-a.y); if(d<least) { least=d; miss=k; } }
    // He looks at what is missing and points, jumps when somebody brings it, and waves goodbye.
    if(out>0. && !(a.phase==Goes && t>3.4)) {
        double yaw=f.yaw,up=0.; if(a.phase==Waits) { bool held=false; int who=-1; for(int k=0;k<3;k++) if(a.holder[size_t(k)]>=0) { held=true; who=a.holder[size_t(k)]; } if(held) { const Body b=Who(g,who); yaw=std::atan2(b.y-a.y,b.x-a.x); up=.5*Hop(t,.38); } else if(miss>=0) { yaw=std::atan2(a.item[size_t(miss)].y-a.y,a.item[size_t(miss)].x-a.x); up=std::fmod(t,3.2)<.7?.3*Hop(t,.35):0.; } }
        else if(a.phase==Boards || a.phase==Goes) { const int who=0; (void)who; const Body b=Who(g,r.self); yaw=std::atan2(b.y-f.y,b.x-f.x); up=.35*Hop(t,.42); }
        Prop& p=s.Put(Model::Pilot,top.x,top.y,top.z-1.1*(1.-out)+up,yaw,1.); p.squash=(.6+.4*out)*(1.+.08*std::sin(t*7.)); p.roll=.12*std::sin(t*3.3);
    }
    for(int k=0;k<3;k++) {
        const V& i=a.item[size_t(k)];
        if(a.phase==Falls) {
            const double go=2.2+.7*k,u=(t-go)/2.; if(u<=0.) { const V p=On(f,PartX[k],PartY[k],PartZ[k]); Prop& q=s.Put(Parts[k],p.x,p.y,p.z,f.yaw,1.); q.roll=f.roll; q.tint=Tints[k]; continue; }
            const Fly from=Ship(a,go); const double v=Clamp01(u); Prop& q=s.Put(Parts[k],Mix(from.x,i.x,v),Mix(from.y,i.y,v),Mix(from.z,i.z+.5,v)+30.*v*(1.-v),t*9.,1.25); q.pitch=t*7.; q.glow=.8; q.tint=Tints[k];
            if(r.Cue(a,3+k,go)) r.Say(Hear::Pop,from.x,from.y,from.z,1.4,k);
            if(r.Cue(a,6+k,go+2.)) r.Say(Hear::Thud,i.x,i.y,i.z,.7,k);
            continue;
        }
        if(a.Has(k) || ok) {
            const double u=a.phase==Helps?Clamp01(t/2.2-.3*k):a.Has(k)?Spring((r.clock-a.when[size_t(k)])/.55):1.; const V to=On(f,PartX[k],PartY[k],PartZ[k]); Prop& q=s.Put(Parts[k],to.x,to.y,to.z,f.yaw,.4+.6*u); q.roll=f.roll; q.pitch=f.pitch; q.glow=.5; q.tint=Tints[k]; continue;
        }
        if(a.phase==Helps) { const double u=Soft(t/2.4-.35*k); const V to=On(f,PartX[k],PartY[k],PartZ[k]); Prop& q=s.Put(Parts[k],Mix(i.x,to.x,u),Mix(i.y,to.y,u),Mix(i.z+.5,to.z,u)+5.*Bump(u),f.yaw+(1.-u)*9.,1.); q.tint=Tints[k]; q.glow=.6; continue; }
        if(const int h=a.holder[size_t(k)];h>=0) { const V p=Hands(g,h,t*7.); const Body b=Who(g,h); Prop& q=s.Put(Parts[k],p.x,p.y,p.z+.35,b.yaw,1.); q.tint=Tints[k]; q.glow=.6; q.roll=.08*std::sin(t*5.); continue; }
        Prop& q=s.Put(Parts[k],i.x,i.y,i.z+.75+.14*std::sin(t*2.4+k),t*1.1+k*2.,1.25); q.glow=.7; q.tint=Tints[k];
        Prop& b=s.Put(Model::Beam,i.x,i.y,i.z,0.,1.); b.tint=Tints[k]; b.glow=.55+.15*std::sin(t*3.+k); b.squash=1.+.1*std::sin(t*2.+k);
        s.Light(i.x,i.y,i.z+1.2,Tints[k],.7,7.);
    }
    if(a.phase==Falls || a.phase==Waits) {
        // Smoke: a trail behind it, and puffs out of the side that is broken.
        for(int k=0;k<14;k++) { const double born=a.phase==Falls?std::floor(t/.16-k)*.16:std::floor(t/.5-k)*.5,age=t-born; if(born<0. || (a.phase==Waits && k>5)) continue; const Fly o=Ship(a,born); Prop& p=s.Put(Model::Smoke,o.x+.4*std::sin(born*9.),o.y+.4*std::cos(born*7.),o.z+1.4+age*1.5,born*5.,(a.phase==Falls?1.3:.7)*Soft(age/.5)*(1.-Soft((age-1.4)/1.2))); p.tint=k%3?0xdfe6ee:0xffc4d8; }
    }
    // ---- What there is to hear.
    if(a.phase==Falls) {
        if(r.Cue(a,0,.05)) r.Say(Hear::Whistle,f.x,f.y,f.z,1.6);
        if(r.Cue(a,1,5.4)) r.Say(Hear::Bang,a.x,a.y,a.z,1.3);
        if(r.Cue(a,2,6.35)) r.Say(Hear::Thud,a.x,a.y,a.z,1.);
        if(r.Cue(a,10,7.4)) r.Say(Hear::Pop,a.x,a.y,a.z+2.,.8);
        if(r.Cue(a,11,7.9)) r.Say(Hear::Peep,a.x,a.y,a.z+2.,1.,1);
    }
    for(int k=0;k<3;k++) if(r.Fresh(a,k)) { const int n=a.Count(0,3); r.Say(Hear::Click,a.x,a.y,a.z+1.2); r.Say(Hear::Tone,a.x,a.y,a.z+1.4,1.,n); r.Say(Hear::Giggle,a.x,a.y,a.z+2.,1.); }
    if(a.phase==Waits && a.close) { const int k=int(t/7.); if(k>0 && k<30 && r.Cue(a,k,k*7.)) r.Say(Hear::Peep,top.x,top.y,top.z,.7,k); }
    if(a.phase==Mended) { if(r.Cue(a,0,.1)) r.Say(Hear::Magic,a.x,a.y,a.z+1.,1.2); if(r.Cue(a,1,1.)) r.Say(Hear::Whoosh,a.x,a.y,a.z,.8); if(r.Cue(a,2,2.6)) r.Say(Hear::Giggle,a.x,a.y,a.z+2.,1.); }
    if(ok) s.hums.push_back({Loop::Hum,{f.x,f.y,f.z},a.phase==Flies?1.:.6,a.phase==Flies?1.05+.12*std::sin(t*.42):.9});
    if(a.phase==Flies) {
        const double big=MoonBig*Spring((t-3.)/2.2)*(1.-Soft((t-Trip+3.)/2.4));
        if(big>.4) { const double near=std::atan2(f.y-a.y,f.x-a.x); Prop& m=s.Put(Model::Moon,a.x,a.y,a.z+High+4.*std::sin(t*.7),near,big); m.glow=.55; m.squash=1.+.03*std::sin(t*2.1); m.roll=.08*std::sin(t*.8); s.Light(f.x,f.y,f.z+4.,0xfff0c0,1.6,26.); }
        for(int k=0;k<26;k++) { const double b=k*2.399,o=Wide*(k%2?1.24:.8),z=a.z+High+22.*std::sin(k*1.7),x=a.x+o*std::cos(b),y=a.y+o*std::sin(b),d=std::hypot(x-f.x,y-f.y,z-f.z),in=Soft((t-8.-.2*k)/2.)*(1.-Soft((t-Trip+9.)/4.)); if(in<=.02) continue; Prop& p=s.Put(Model::Star,x,y,z,t*1.4+k,in*(1.6+1.6*Soft(1.-d/26.))); p.glow=1.; p.tint=k%3==0?0xffe27a:k%3==1?0xa6f0ff:0xffb4e0; }
        for(int k=0;k<20;k++) if(r.Cue(a,k,11.+k*2.)) r.Say(Hear::Twinkle,f.x,f.y,f.z,.8,k);
        if(r.Cue(a,24,.1)) r.Say(Hear::Whoosh,f.x,f.y,f.z,1.2);
        if(r.Cue(a,25,14.)) r.Say(Hear::Song,a.x,a.y,a.z+High,.6,1);
        if(r.Cue(a,26,30.)) r.Say(Hear::Giggle,a.x,a.y,a.z+High,1.6,2);
    }
    if(a.phase==Goes) {
        if(a.Count(0,3)==3 && a.Has(20)) Brings(g,r,a,9,Regie::Gift::Saucer);
        if(r.Cue(a,0,.3)) r.Say(Hear::Goodbye,f.x,f.y,f.z+1.5);
        if(r.Cue(a,1,3.4)) { r.Say(Hear::Launch,f.x,f.y,f.z,1.); r.Say(Hear::Whoosh,f.x,f.y,f.z,1.4); }
        if(t>3.4) for(int k=0;k<26;k++) { const double born=t-k*.09; if(born<3.4) break; const Fly o=Ship(a,born); Prop& p=s.Put(Model::Star,o.x,o.y,o.z+.5,k*1.3,.9*(1.-k/26.)); p.glow=1.; p.tint=k%2?0xffe27a:0xffb4e0; }
        // Where it stood flowers grow.
        for(int k=0;k<11;k++) { const double b=k*2.399,d=1.2+.28*k; const double u=Spring((t-3.8-.12*k)/.6); if(u<=0.) continue; s.Put(Model::Bloom,a.x+d*std::cos(b),a.y+d*std::sin(b),Surface(a.x+d*std::cos(b),a.y+d*std::sin(b)),b,u).tint=Tints[k%3]; }
    }
}
}

// ================================================================ a round over the water, for whatever swims
struct Round { double cx,cy,r0,f0; };
Round Course(const Act& a,double sx,double sy) { const double cx=a.v[0],cy=a.v[1]; return {cx,cy,std::hypot(sx-cx,sy-cy),std::atan2(sy-cy,sx-cx)}; }
struct Swim { double x,y,yaw; };
Swim Laps(const Round& c,double wide,double laps,double whole,double t)
{
    const auto at=[&](double u) { u=std::clamp(u,0.,whole); const double k=Soft(u/9.)*Soft((whole-u)/9.),r=c.r0+(wide-c.r0)*k,e=u/whole,th=c.f0+2.*Pi*laps*(e*e*(3.-2.*e)); return Spot{c.cx+r*std::cos(th),c.cy+r*std::sin(th)}; };
    const Spot p=at(t),q=at(t+.12),b=at(t-.12); return {p.x,p.y,std::atan2(q.y-b.y,q.x-b.x)};
}
// So many laps that it swims at about this speed, and ends where it began.
double Turns(double wide,double whole,double speed) { return std::max(1.,std::round(speed*whole*.82/(2.*Pi*wide))); }

// ================================================================ the giant duck
namespace duck
{
enum : int { Comes, Waits, There, Boards, Swims, Goes, Alone };
constexpr double Whole=50.,Big=1.;
constexpr int Young=5;
struct At { double x,y,yaw,z,pitch,roll,squash; };
double Path(const Act& a) { return a.v[4]; }          // how far she still has to come when it begins
At Mother(const Game& g,const Act& a,double t)
{
    const double c=std::cos(a.yaw),s=std::sin(a.yaw); const double near=9.; At m{0.,0.,0.,0.,0.,0.,1.};
    const auto out=[&](double d) { m.x=a.x+(near+d)*c; m.y=a.y+(near+d)*s; };
    const double sway=.06*std::sin(t*1.1),lift=.18*std::sin(t*1.35);
    switch(a.phase) {
    case Comes: { const double u=Soft(t/9.); out(Path(a)+34.*(1.-u)); m.yaw=a.yaw+Pi*.5+t*.35; break; }
    case Waits: case Alone: { const double left=Path(a)*Clamp01(1.-a.v[5]); out(left); const double pull=Clamp01(a.v[5]*8.); m.yaw=Mix(a.yaw+Pi*.5+3.15,a.yaw+Pi,pull)+(1.-pull)*.35*std::sin(t*.45); const double k=a.phase==Waits && a.beats>0?std::exp(-3.*std::max(0.,a.since+t-a.beaten)):0.; m.pitch=-.12*k; m.squash=1.+.07*std::sin((a.since+t-a.beaten)*15.)*k; break; }
    case There: out(0.); m.yaw=a.yaw+Pi-(Pi*.5)*Soft(t/3.); m.pitch=-.22*Bump((t-3.)/2.6); m.squash=1.+.1*std::sin(t*9.)*std::exp(-1.2*t); break;
    case Boards: out(0.); m.yaw=a.yaw+Pi*.5; break;
    case Swims: { const Round q=Course(a,a.x+near*c,a.y+near*s); const Swim p=Laps(q,a.v[2]*.86,Turns(a.v[2]*.86,Whole,6.5),Whole,t); m.x=p.x; m.y=p.y; const double fresh=Soft(t/2.5)*Soft((Whole-t)/2.5); m.yaw=a.yaw+Pi*.5+Angle(p.yaw-a.yaw-Pi*.5)*fresh; for(double h:{14.,25.,36.}) { const double u=(t-h)/1.5; if(u>0. && u<1.) { m.z=3.4*Bump(u); m.pitch=.42*std::cos(u*Pi); } else if(u>=1. && u<1.7) m.squash=1.-.22*Bump((u-1.)/.7); } break; }
    case Goes: { const Round q=Course(a,a.x+near*c,a.y+near*s); const double u=Soft(t/7.),r=q.r0*(1.-u); m.x=q.cx+r*std::cos(q.f0); m.y=q.cy+r*std::sin(q.f0); m.yaw=a.yaw+Pi*.5*(1.-Soft(t/2.)); const double d=t-8.; if(d>0.) { m.pitch=-1.45*Soft(d/1.1); m.z=-14.*Soft((d-.9)/2.2)+1.6*Bump(d/1.4); } break; }
    default: break;
    }
    m.z+=lift; m.roll+=sway; (void)g; return m;
}
bool Fits(const Game& g,Regie& r,Act& a)
{
    if(g.weather.rain>.8) return false;
    Cove c; if(!Bay(g,r,25.,1.4,c)) return false;
    a.x=c.sx; a.y=c.sy; a.z=Terrain(c.sx,c.sy); a.yaw=c.out; a.v[0]=c.cx; a.v[1]=c.cy; a.v[2]=c.round; a.v[4]=std::min(34.,std::hypot(c.cx-c.sx,c.cy-c.sy)-9.); a.v[5]=0.; return a.v[4]>14.;
}
void Run(Game& g,Regie& r,Act& a,double dt)
{
    const double t=r.T(a); bool left=false;
    switch(a.phase) {
    case Comes: if(t>9.) r.Goes(a,Waits); break;
    case Waits: {
        // Every pull gives her way; pulling together at the same moment gives much more. And a boat may push her home.
        if(a.beats!=int(a.v[7])) { const int n=std::min(4,a.beats-int(a.v[7])); a.v[7]=a.beats; const bool both=a.beater!=int(a.v[8]) && r.clock-a.when[23]<.9 && a.beats>1; a.v[8]=a.beater; a.when[23]=r.clock; a.v[6]=std::min(5.,a.v[6]+n*(both?3.4:1.7)); }
        const At m=Mother(g,a,t); for(int k=0;k<Most;k++) if(const Body b=Who(g,k);b.here && b.rides && std::hypot(b.x-m.x,b.y-m.y)<7.5+b.length*.5 && Terrain(b.x,b.y)<0. && b.speed>.6) a.v[6]=std::max(a.v[6],std::min(3.,b.speed*.6));
        a.v[5]=std::min(1.,a.v[5]+a.v[6]*dt/Path(a)); a.v[6]*=std::exp(-dt*1.5);
        if(a.v[5]>=1.) r.Goes(a,There); else if(a.lonely>110. || Idle(r,a)>200.) r.Goes(a,Alone);
        break; }
    case Alone: a.v[5]=std::min(1.,a.v[5]+dt/9.); if(t>10.) r.Goes(a,Goes); break;
    case There: if(t>7.) r.Goes(a,Boards); break;
    case Boards: if(Aboard(r,a,g,a.x,a.y,55.,left)) { a.done|=1u<<20; a.when[20]=r.clock; r.Goes(a,Swims); } else if(left) r.Goes(a,Goes); break;
    case Swims: if(t>Whole) r.Goes(a,Goes); break;
    case Goes: if(t>13.) r.Ends(a); break;
    default: r.Ends(a);
    }
}
Can Offer(const Game& g,const Regie& r,const Act& a)
{
    if(g.active!=Foot || g.airborne) return {};
    const double d=Away(g.Player(),a.x,a.y);
    if(a.phase==Waits && d<4.4) return {Word::Heave,0};
    if(a.phase==Boards && r.part.seat<0 && d<8.) return {Word::Board,0};
    return {};
}
void Does(Game& g,Regie& r,Act& a,Can c) { if(c.word==Word::Heave) { r.Tap(g,a); const Pose& p=g.Player(); r.Say(Hear::Heave,p.x,p.y,p.z+1.,1.,a.beats); } else if(c.word==Word::Board) r.Board(g,a); }
bool Wants(const Game&,const Regie&,const Act& a,int,Goal& to)
{
    if(a.phase!=Waits && a.phase!=Boards) return false;
    to={a.x-1.2*std::cos(a.yaw),a.y-1.2*std::sin(a.yaw),1.3}; return true;
}
bool Sits(const Game& g,const Act& a,int k,double clock,Seat& q)
{
    if(a.phase!=Boards && a.phase!=Swims) return false;
    const double t=clock-a.since; const At m=Mother(g,a,t); constexpr double X[4]={-1.3,-1.3,-2.7,-2.7},Y[4]={.75,-.75,.7,-.7}; const double c=std::cos(m.yaw),s=std::sin(m.yaw),up=6.05*m.squash,x=X[k&3],y=Y[k&3];
    q.at={m.x+x*c-y*s,m.y+x*s+y*c,m.z+up+x*std::sin(m.pitch)-y*std::sin(m.roll)}; q.ahead={c,s,0.}; q.up={0.,0.,1.}; q.back=13.; q.rise=3.4; return true;
}
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a); const At m=Mother(g,a,t); const double c=std::cos(a.yaw),si=std::sin(a.yaw);
    if(!(a.phase==Goes && t>11.6)) {
        Prop& p=s.Put(Model::Duck,m.x,m.y,m.z,m.yaw,Big); p.pitch=m.pitch; p.roll=m.roll; p.squash=m.squash;
        if(m.z<1.2 && m.z>-2.) { Prop& w=s.Put(Model::Ring,m.x,m.y,.06,t*.2,5.2+.5*std::sin(t*2.)); w.glow=.1; }
    }
    // The rope: from her nose to the sand. It hangs, and is tight for as long as somebody pulls.
    if(a.phase==Comes || a.phase==Waits) {
        const double in=a.phase==Comes?Soft((t-6.)/2.5):1.,tight=a.beats>0?std::exp(-2.2*std::max(0.,r.clock-a.beaten)):0.; const double hx=a.x-1.2*c,hy=a.y-1.2*si,hz=Terrain(hx,hy)+.35+.5*tight,nx=m.x+4.2*std::cos(m.yaw),ny=m.y+4.2*std::sin(m.yaw),nz=2.3+m.z;
        if(in>0.) { double px=hx,py=hy,pz=hz; constexpr int N=14; for(int k=1;k<=N;k++) { const double u=double(k)/N,sag=(1.-tight*.9)*3.2*4.*u*(1.-u); const double x=Mix(hx,nx,u),y=Mix(hy,ny,u); double z=Mix(hz,nz,u)-sag; z=std::max(z,std::max(Terrain(x,y),0.)+.05); const double lx=x-px,ly=y-py,lz=z-pz,len=std::hypot(lx,ly,lz); Prop& q=s.Put(Model::Rope,px,py,pz,std::atan2(ly,lx),1.); q.pitch=std::atan2(lz,std::hypot(lx,ly)); q.wide=len; q.size=in; px=x; py=y; pz=z; }
            Prop& q=s.Put(Model::Grip,hx,hy,hz,a.yaw+Pi*.5,1.); q.glow=.5+.5*std::sin(t*4.); s.Light(hx,hy,hz+.8,0xffd23c,.5,5.); }
    }
    // Her young: they call on the beach, pull along with every pull, and jump in one after the other as soon as she is there.
    for(int k=0;k<Young;k++) {
        const double side=(k-2)*1.35,back=1.7+.7*(k%2); const Spot h{a.x-back*c-side*si,a.y-back*si+side*c}; const double go=.7+.55*k;
        const double in=a.phase==Comes?Spring((t-2.-.35*k)/.7):1.; if(in<=0.) continue;
        double x=h.x,y=h.y,z=Terrain(h.x,h.y),yaw=std::atan2(m.y-h.y,m.x-h.x),sq=1.,pitch=0.;
        const auto follow=[&](double lag) { const At o=Mother(g,a,std::max(0.,t-lag)); x=o.x-6.5*std::cos(o.yaw); y=o.y-6.5*std::sin(o.yaw); z=.05+.1*std::sin(t*3.+k); yaw=o.yaw; };
        const Spot w{a.x+(5.4+.9*(k%2))*c-side*1.5*si,a.y+(5.4+.9*(k%2))*si+side*1.5*c};
        if(a.phase==Comes || a.phase==Waits || a.phase==Alone) { const double k1=a.beats>0?std::exp(-3.*std::max(0.,r.clock-a.beaten)):0.; z+=.55*Hop(t+k*.21,.34)*(std::fmod(t*.4+k*.37,1.)<.45?1.:0.)+.5*k1*Hop(t,.2); sq=1.+.1*std::sin(t*9.+k); }
        else if(a.phase==There) { const double u=Clamp01((t-go)/.8); x=Mix(h.x,w.x,u); y=Mix(h.y,w.y,u); z=Mix(Terrain(h.x,h.y),.05,u)+2.2*Bump(u); pitch=u<1.?.5*std::cos(u*Pi):0.; if(r.Cue(a,8+k,go+.8)) { r.Say(Hear::Splash,w.x,w.y,0.,.5); r.Say(Hear::Peep,w.x,w.y,.5,.8,k); } }
        else if(a.phase==Boards) { x=w.x; y=w.y; z=.05+.1*std::sin(t*3.+k); yaw=a.yaw+Pi*.5+.5*std::sin(t+k); }
        else if(a.phase==Swims) { const double lag=1.2+.55*k; follow(lag); const double u=Soft(t/3.),v=Soft((Whole-t)/3.)*u; x=Mix(w.x,x,v); y=Mix(w.y,y,v); for(double hop:{14.,25.,36.}) z+=2.4*Bump((t-hop-1.2-.3*k)/.9); }
        else if(a.phase==Goes) { const double u=Soft(t/6.); const Round q=Course(a,a.x+9.*c,a.y+9.*si); const double b=q.f0+k*1.2566+.6; x=Mix(w.x,q.cx+5.*std::cos(b),u); y=Mix(w.y,q.cy+5.*std::sin(b),u); z=.05+.1*std::sin(t*3.+k); yaw=std::atan2(q.cy-y,q.cx-x); const double d=t-9.6-.28*k; if(d>0.) { pitch=-1.4*Soft(d/.4); z-=1.6*Soft((d-.3)/.5)-.5*Bump(d/.5); if(r.Cue(a,8+k,9.6+.28*k+.5)) r.Say(Hear::Pop,x,y,.2,.6,k); } if(d>1.) continue; }
        Prop& p=s.Put(Model::Duckling,x,y,z,yaw,in); p.squash=sq; p.pitch=pitch; p.roll=.06*std::sin(t*4.+k);
    }
    // Out of her beak a fountain that everybody gets wet of.
    if((a.phase==There && t>3. && t<6.4) || (a.phase==Swims && std::fmod(t,11.)<2.6 && t>6.)) {
        const double u=a.phase==There?t-3.:std::fmod(t,11.); for(int k=0;k<16;k++) { const double age=std::fmod(u*1.4+k/16.,1.),v=k*.7; if(u*1.4<age) continue; const double e=6.5*age,x=m.x+(3.6+e)*std::cos(m.yaw+.16*std::sin(v)),y=m.y+(3.6+e)*std::sin(m.yaw+.16*std::sin(v)),z=m.z+7.8+9.*age-14.*age*age; s.Put(Model::Jet,x,y,z,v,.5+.6*age).tint=0xbfeaff; }
    }
    if(a.phase==Comes) { if(r.Cue(a,0,.6)) r.Say(Hear::Quack,m.x,m.y,6.,1.8); if(r.Cue(a,1,4.2)) r.Say(Hear::Quack,m.x,m.y,6.,1.8,1); for(int k=0;k<4;k++) if(r.Cue(a,2+k,2.6+k*1.5)) r.Say(Hear::Peep,a.x,a.y,a.z+.5,.8,k); }
    if(a.phase==Waits) { const int k=int(t/6.); if(k>0 && k<32 && r.Cue(a,k,k*6.)) r.Say(k%2?Hear::Peep:Hear::Quack,k%2?a.x:m.x,k%2?a.y:m.y,k%2?a.z:6.,k%2?.7:1.4,k); }
    if(r.Beaten(a) && a.phase==Waits) { if(a.beater!=r.self) r.Say(Hear::Heave,a.x,a.y,a.z+1.,1.,a.beats); if(a.beats%4==0) r.Say(Hear::Quack,m.x,m.y,6.,1.2,a.beats/4); }
    if(a.phase==There) { if(r.Cue(a,0,.1)) r.Say(Hear::Quack,m.x,m.y,6.,2.,2); if(r.Cue(a,1,.4)) r.Say(Hear::Chime,a.x,a.y,a.z+2.); if(r.Cue(a,2,3.)) r.Say(Hear::Blow,m.x,m.y,7.,1.); if(r.Cue(a,3,3.7)) r.Say(Hear::Giggle,a.x,a.y,a.z+1.); }
    if(a.phase==Boards && r.Cue(a,0,.5)) r.Say(Hear::Quack,m.x,m.y,6.,1.4,3);
    if(a.phase==Swims) { s.hums.push_back({Loop::Bubble,{m.x,m.y,.5},.7,1.}); int k=0; for(double h:{14.,25.,36.}) { if(r.Cue(a,k,h)) r.Say(Hear::Quack,m.x,m.y,7.,1.6,k); if(r.Cue(a,k+1,h+1.5)) r.Say(Hear::Splash,m.x,m.y,0.,2.4); k+=2; } for(int n=0;n<5;n++) if(r.Cue(a,10+n,8.+n*8.)) r.Say(Hear::Peep,m.x,m.y,1.,.7,n); }
    if(a.phase==Goes) { if(a.Has(20)) Brings(g,r,a,20,Regie::Gift::Duckpond); if(r.Cue(a,0,.4)) r.Say(Hear::Goodbye,m.x,m.y,6.); if(r.Cue(a,1,1.)) r.Say(Hear::Quack,m.x,m.y,6.,1.6,4); if(r.Cue(a,2,9.2)) r.Say(Hear::Splash,m.x,m.y,0.,2.6); if(t>9. && t<12.6) s.hums.push_back({Loop::Bubble,{m.x,m.y,0.},1.,.8}); }
}
}

// ================================================================ the whale and her calf
namespace whale
{
enum : int { Comes, Waits, Free, Boards, Swims, Goes, Alone };
constexpr double Whole=58.,Long=16.,Near=15.;
struct At { double x,y,z,yaw,pitch,roll; };
double Fount(double t) { double u=0.; for(double h:{17.,38.}) u=std::max(u,Soft((t-h)/1.1)*Soft((h+5.6-t)/1.2)); return u; }
At Mother(const Act& a,double t)
{
    const double c=std::cos(a.yaw),s=std::sin(a.yaw),wave=.22*std::sin(t*.9); At m{a.v[0],a.v[1],-.9+wave,a.yaw+Pi*.5,0.,.03*std::sin(t*.7)}; const double sx=a.x+Near*c,sy=a.y+Near*s;
    switch(a.phase) {
    case Comes: { const double u=t/7.; m.z=-9.+8.1*Soft(u)+wave*Soft(u); m.pitch=.28*Bump(u); break; }
    case Waits: case Alone: { const double w=.13*t; m.x=a.v[0]+9.*std::cos(w)-9.; m.y=a.v[1]+9.*std::sin(w); m.yaw=Angle(a.yaw+Pi*.5+0.*w)+.25*std::sin(w); break; }
    case Free: { const double u=(t-4.6)/2.2; if(u>0. && u<1.) { m.z+=10.5*Bump(u); m.pitch=1.15*std::cos(u*Pi); m.x+=9.*(u-.5)*std::cos(m.yaw); m.y+=9.*(u-.5)*std::sin(m.yaw); m.roll=.5*Bump(u); } else if(u>=1.) m.z-=1.2*Bump((u-1.)/1.2); break; }
    case Boards: { const double u=Soft(t/5.); m.x=Mix(a.v[0],sx,u); m.y=Mix(a.v[1],sy,u); m.yaw=a.yaw+Pi*.5+.2*Bump(u); break; }
    case Swims: { const Round q=Course(a,sx,sy); const Swim p=Laps(q,a.v[2]*.84,Turns(a.v[2]*.84,Whole,7.2),Whole,t); m.x=p.x; m.y=p.y; const double fresh=Soft(t/3.)*Soft((Whole-t)/3.); m.yaw=a.yaw+Pi*.5+Angle(p.yaw-a.yaw-Pi*.5)*fresh; m.pitch=.07*std::sin(t*.8)*fresh; m.z+=.35*std::sin(t*.8)*fresh; m.roll=-.08*fresh; break; }
    case Goes: { const double u=Soft(t/7.); const bool rode=a.Has(20) || a.Has(19); m.x=Mix(rode?sx:a.v[0],a.v[0],u); m.y=Mix(rode?sy:a.v[1],a.v[1],u); const double d=t-7.; if(d>0.) { m.pitch=-1.2*Soft(d/1.8); m.z-=17.*Soft((d-2.6)/3.); m.z+=1.5*Bump(d/2.4); } break; }
    default: break;
    }
    return m;
}
bool Fits(const Game& g,Regie& r,Act& a)
{
    Cove c; if(!Bay(g,r,34.,3.,c)) return false;
    // The calf lies where the last wave ends.
    double d=0.; while(d<14. && Terrain(c.sx+d*std::cos(c.out),c.sy+d*std::sin(c.out))>.12) d+=.5;
    if(d>=14.) return false;
    a.x=c.sx+d*std::cos(c.out); a.y=c.sy+d*std::sin(c.out);
    // In front of him, never at his heels or on top of him.
    const Body me=Who(g,Me(g)); if(std::hypot(a.x-me.x,a.y-me.y)<7. || (a.x-me.x)*std::cos(c.out)+(a.y-me.y)*std::sin(c.out)<5.) return false;
    a.z=std::max(.05,Terrain(a.x,a.y)); a.yaw=c.out; a.v[0]=c.cx; a.v[1]=c.cy; a.v[2]=c.round; a.v[5]=0.; return Sees(g,a.x,a.y,a.z+3.);
}
void Run(Game& g,Regie& r,Act& a,double dt)
{
    const double t=r.T(a); bool left=false;
    switch(a.phase) {
    case Comes: if(t>8.) r.Goes(a,Waits); break;
    case Waits:
        if(a.beats!=int(a.v[7])) { const int n=std::min(4,a.beats-int(a.v[7])); a.v[7]=a.beats; const bool both=a.beater!=int(a.v[8]) && r.clock-a.when[23]<.9 && a.beats>1; a.v[8]=a.beater; a.when[23]=r.clock; a.v[6]=std::min(6.,a.v[6]+n*(both?3.6:2.2)); }
        a.v[5]=std::min(9.,a.v[5]+a.v[6]*dt); a.v[6]*=std::exp(-dt*1.9);
        if(a.v[5]>=8.9) { a.done|=1u<<19; a.when[19]=r.clock; r.Goes(a,Free); } else if(a.lonely>120. || Idle(r,a)>200.) r.Goes(a,Alone);
        break;
    case Alone: a.v[5]=std::min(9.,a.v[5]+dt*1.1); if(a.v[5]>=8.9 && t>8.) r.Goes(a,Goes); break;
    case Free: if(t>9.) r.Goes(a,Boards); break;
    case Boards: if(t>5. && Aboard(r,a,g,a.x,a.y,60.,left)) { a.done|=1u<<20; a.when[20]=r.clock; r.Goes(a,Swims); } else if(t>5. && left) r.Goes(a,Goes); break;
    case Swims: if(t>Whole) r.Goes(a,Goes); break;
    case Goes: if(t>14.) r.Ends(a); break;
    default: r.Ends(a);
    }
}
Spot Little(const Act& a) { return {a.x+a.v[5]*std::cos(a.yaw),a.y+a.v[5]*std::sin(a.yaw)}; }
Can Offer(const Game& g,const Regie& r,const Act& a)
{
    if(g.active!=Foot) return {};
    const Spot l=Little(a); const Pose& p=g.Player();
    if(a.phase==Waits && Away(p,l.x,l.y)<3.6 && std::abs(p.z)<4.) return {Word::Push,0};
    if(a.phase==Boards && r.T(a)>5. && r.part.seat<0 && Away(p,a.x,a.y)<11.) return {Word::Board,0};
    return {};
}
void Does(Game& g,Regie& r,Act& a,Can c) { if(c.word==Word::Push) { r.Tap(g,a); const Spot l=Little(a); r.Say(Hear::Heave,l.x,l.y,.6,1.,a.beats); } else if(c.word==Word::Board) r.Board(g,a); }
bool Wants(const Game&,const Regie&,const Act& a,int,Goal& to)
{
    if(a.phase!=Waits && a.phase!=Boards) return false;
    const double in=a.v[5]-1.6; to={a.x+in*std::cos(a.yaw),a.y+in*std::sin(a.yaw),1.3}; return true;
}
bool Sits(const Game&,const Act& a,int k,double clock,Seat& q)
{
    if(a.phase!=Boards && a.phase!=Swims) return false;
    const double t=clock-a.since; if(a.phase==Boards && t<4.9) return false;
    const At m=Mother(a,t); constexpr double X[4]={2.1,1.,-.1,-1.2}; const double c=std::cos(m.yaw),s=std::sin(m.yaw),x=X[k&3],f=a.phase==Swims?Fount(t):0.;
    // Twice she lifts him up on her fountain.
    q.at={m.x+x*c,m.y+x*s,m.z+2.75+x*std::sin(m.pitch)+f*(8.2+.35*std::sin(t*9.+k*2.))}; q.ahead={c,s,0.}; q.up={0.,0.,1.}; q.back=14.+4.*f; q.rise=3.4; return true;
}
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a); const At m=Mother(a,t);
    if(m.z>-12.) { Prop& p=s.Put(Model::Whale,m.x,m.y,m.z,m.yaw,1.); p.pitch=m.pitch; p.roll=m.roll; if(m.z>-3. && m.z<1.) s.Put(Model::Ring,m.x,m.y,.05,t*.1,8.+.6*std::sin(t*1.3)); }
    if(a.phase==Goes && t>8.6 && t<12.6) { Prop& p=s.Put(Model::Fluke,m.x-2.*std::cos(m.yaw),m.y-2.*std::sin(m.yaw),-.6+4.4*Bump((t-8.6)/4.),m.yaw,1.); p.roll=.35*std::sin((t-8.6)*5.); }
    // The calf: flaps on the sand, slides back into the water, and then never leaves her side.
    { double x,y,z,yaw=a.yaw+Pi*.12,pitch=0.,roll=0.,sq=1.; const Spot l=Little(a); x=l.x; y=l.y; const double deep=Clamp01(a.v[5]/9.);
      z=Mix(a.z,-.35,deep);
      if(a.phase<=Waits || a.phase==Alone) { const double k=a.beats>0?std::exp(-3.5*std::max(0.,r.clock-a.beaten)):0.; pitch=.16*Hop(t,.6)*(std::fmod(t,3.4)<1.2?1.:.15)+.1*k; roll=.12*std::sin(t*2.6)*(.3+k); sq=1.+.12*std::sin((r.clock-a.beaten)*16.)*k+.03*std::sin(t*3.); yaw+=.15*std::sin(t*1.3)*(.3+k); }
      else if(a.phase==Free) { const double u=Soft(t/4.2); const double bx=a.v[0]+5.5*std::cos(m.yaw+Pi*.5),by=a.v[1]+5.5*std::sin(m.yaw+Pi*.5); x=Mix(x,bx,u); y=Mix(y,by,u); yaw=u<.96?std::atan2(by-l.y,bx-l.x):m.yaw; z=-.4+.3*std::sin(t*5.); const double j=(t-4.9)/1.7; if(j>0. && j<1.) { z+=6.*Bump(j); pitch=1.2*std::cos(j*Pi); } }
      else { const double lag=a.phase==Swims?.9:0.; const At o=Mother(a,std::max(0.,t-lag)); const double sd=a.phase==Swims?-6.2:5.5; const double hop=a.phase==Swims?Bump(std::fmod(t,6.)/1.3):a.phase==Boards?Bump(std::fmod(t,7.)/1.3)*.6:0.; x=o.x+sd*std::cos(o.yaw+Pi*.5)*(a.phase==Boards && t<5.?-1.+0.*t:1.); y=o.y+sd*std::sin(o.yaw+Pi*.5)*(a.phase==Boards && t<5.?-1.+0.*t:1.); z=-.4+3.*hop; yaw=o.yaw; const double w=std::fmod(t,6.)/1.3; pitch=hop>0.?.9*std::cos(w*Pi):.05*std::sin(t*2.); if(a.phase==Goes) { z=-.4+.2*std::sin(t*2.)-6.*Soft((t-9.6)/2.); pitch=-1.*Soft((t-9.)/1.); } if(a.phase==Boards) { x=o.x-5.5*std::cos(a.yaw)*-1.; y=o.y+5.5*std::sin(a.yaw); } }
      if(z>-5.) { Prop& p=s.Put(Model::Calf,x,y,z,yaw,1.); p.pitch=pitch; p.roll=roll; p.squash=sq; if(a.phase<=Waits) { p.round=1.; p.tall=1.3; } if(a.phase==Waits) s.Light(x,y,1.8,0x9fe0ff,.45,6.); }
      if(a.phase==Waits && a.close) { const double u=std::fmod(t,5.); if(u<.8) for(int k=0;k<6;k++) { const double age=u+k*.06; s.Put(Model::Jet,x+.3*std::cos(k*1.),y+.3*std::sin(k*1.),z+1.2+3.*age-3.6*age*age,k,.28).tint=0xc8f0ff; } }
      if(r.Beaten(a) && a.phase==Waits) { if(a.beater!=r.self) r.Say(Hear::Heave,x,y,.6,1.,a.beats); r.Say(Hear::Splash,x,y,z,.35); if(a.beats%3==0) r.Say(Hear::Giggle,x,y,z+1.,1.,1); }
      if(a.phase==Waits) { const int k=int(t/5.); if(k>0 && k<32 && r.Cue(a,k,k*5.)) r.Say(k%3==2?Hear::Song:Hear::Peep,k%3==2?m.x:x,k%3==2?m.y:y,1.,k%3==2?1.:.8,k); } }
    // Her breath stands over her like a tree of water.
    const double blow=a.phase==Comes?Bump((t-5.)/2.4):a.phase==Waits?Bump(std::fmod(t,9.)/2.2):a.phase==Swims?Fount(t):a.phase==Goes?Bump((t-2.)/2.4):0.;
    if(blow>.02 && m.z>-3.) { const double bx=m.x+(a.phase==Swims?.5:3.4)*std::cos(m.yaw),by=m.y+(a.phase==Swims?.5:3.4)*std::sin(m.yaw),top=a.phase==Swims?8.6*blow:6.5; for(int k=0;k<22;k++) { const double age=std::fmod(t*.9+k/22.,1.),b=k*2.399,w=a.phase==Swims?.7+1.8*age*age:.3+2.4*age*age; const double z=m.z+2.3+top*(a.phase==Swims?std::min(1.,1.5*age)-(age>.7?(age-.7)*1.6:0.):1.6*age-1.*age*age); s.Put(Model::Jet,bx+w*std::cos(b)*.6,by+w*std::sin(b)*.6,z,b,blow*(.45+.75*age)).tint=0xd8f4ff; } }
    if(a.phase==Comes) { if(r.Cue(a,0,.2)) r.Say(Hear::Song,m.x,m.y,1.,1.6); if(r.Cue(a,1,5.)) r.Say(Hear::Blow,m.x,m.y,2.,1.6); if(r.Cue(a,2,6.6)) r.Say(Hear::Peep,a.x,a.y,1.,1.,2); }
    if(a.phase==Free) { if(r.Cue(a,0,.05)) r.Say(Hear::Chime,a.x,a.y,2.); if(r.Cue(a,1,1.2)) r.Say(Hear::Song,m.x,m.y,1.,1.4,1); if(r.Cue(a,2,4.7)) r.Say(Hear::Whoosh,m.x,m.y,2.,1.2); if(r.Cue(a,3,6.7)) { r.Say(Hear::Splash,m.x,m.y,0.,3.4); r.Say(Hear::Boom,m.x,m.y,0.,.7); } if(r.Cue(a,4,6.5)) r.Say(Hear::Splash,m.x+5.,m.y,0.,1.4); if(r.Cue(a,5,7.4)) r.Say(Hear::Giggle,a.x,a.y,2.,1.,1); }
    if(a.phase==Boards) { if(r.Cue(a,0,5.)) r.Say(Hear::Song,m.x,m.y,1.,1.,2); if(r.Cue(a,1,2.)) r.Say(Hear::Blow,m.x,m.y,2.,1.); }
    if(a.phase==Swims) { s.hums.push_back({Loop::Bubble,{m.x,m.y,.5},.8,.8}); if(r.Cue(a,0,17.)) r.Say(Hear::Blow,m.x,m.y,3.,2.); if(r.Cue(a,1,38.)) r.Say(Hear::Blow,m.x,m.y,3.,2.); if(r.Cue(a,2,8.)) r.Say(Hear::Song,m.x,m.y,1.,1.4,3); if(r.Cue(a,3,30.)) r.Say(Hear::Song,m.x,m.y,1.,1.4,1); if(r.Cue(a,4,18.4)) r.Say(Hear::Twinkle,m.x,m.y,10.,1.,4); if(r.Cue(a,5,39.4)) r.Say(Hear::Twinkle,m.x,m.y,10.,1.,8); for(int k=0;k<9;k++) if(r.Cue(a,8+k,1.3+k*6.)) r.Say(Hear::Splash,m.x-6.*std::sin(m.yaw)*-1.,m.y-6.*std::cos(m.yaw),0.,.8); }
    if(a.phase==Goes) { if(a.Has(20) || a.Has(19)) Brings(g,r,a,20,Regie::Gift::Shell); if(r.Cue(a,0,.6)) r.Say(Hear::Goodbye,m.x,m.y,2.); if(r.Cue(a,1,1.4)) r.Say(Hear::Song,m.x,m.y,1.,1.6,2); if(r.Cue(a,2,8.6)) r.Say(Hear::Splash,m.x,m.y,0.,2.); if(r.Cue(a,3,12.4)) r.Say(Hear::Splash,m.x,m.y,0.,2.8); }
}
}

// ================================================================ the star that fell
namespace star
{
enum : int { Falls, Lies, Hops1, Hops2, Held, Thrown, Up, Drawn, Alone };
constexpr double Long=5.;
bool Fits(const Game& g,Regie& r,Act& a)
{
    if(!Evening(g) || g.weather.rain>.3 || g.weather.mist>.5 || g.weather.snow>.6 || g.Player().z>120.) return false;
    const Range q=Reach(g,r); double z=0.;
    return Seek(g,r,q.near*.9,q.far*.85,16,[&](double x,double y,double way) {
        if(!Flat(g,x,y,1.6,.4,z) || OnWay(g,x,y,4.) || !Roomy(g,x,y,5.) || !Sees(g,x,y,z+1.)) return false;
        a.item[0]={x,y,z}; double px=x,py=y;
        for(int k=1;k<3;k++) { bool ok=false; for(int n=0;n<10 && !ok;n++) { const double b=way+(r.Luck()-.5)*3.4,d=6.+2.*r.Luck(),nx=px+d*std::cos(b),ny=py+d*std::sin(b); double nz=0.; if(Flat(g,nx,ny,1.,.4,nz) && !OnWay(g,nx,ny,2.) && Walks(g,px,py,nx,ny)) { a.item[size_t(k)]={nx,ny,nz}; px=nx; py=ny; ok=true; } } if(!ok) return false; }
        a.items=1; a.x=x; a.y=y; a.z=z; a.yaw=way; a.v[6]=double(r.sky.size()%8); return true;
    });
}
void Run(Game& g,Regie& r,Act& a,double dt)
{
    const double t=r.T(a); (void)dt;
    const auto near=[&](const V& p) { return r.Nearest(g,p.x,p.y); };
    // The two places it hops to stand in the free numbers, so that the others know them as well.
    if(a.phase==Falls && t<.2) { a.v[0]=a.item[1].x; a.v[1]=a.item[1].y; a.v[2]=a.item[2].x; a.v[3]=a.item[2].y; }
    switch(a.phase) {
    case Falls: if(t>3.6) r.Goes(a,Lies); break;
    case Lies: if(near(a.item[0])<6. && t>.8) { a.v[7]=a.item[0].x; a.v[8]=a.item[0].y; a.item[0]={a.v[0],a.v[1],Surface(a.v[0],a.v[1])}; r.Goes(a,Hops1); } else if(a.lonely>100. || t>170.) r.Goes(a,Alone); break;
    case Hops1: if(near(a.item[0])<5. && t>1.6) { a.v[7]=a.item[0].x; a.v[8]=a.item[0].y; a.item[0]={a.v[2],a.v[3],Surface(a.v[2],a.v[3])}; r.Goes(a,Hops2); } else if(a.lonely>100. || t>170.) r.Goes(a,Alone); break;
    case Hops2: if(a.holder[0]>=0) r.Goes(a,Held); else if(a.lonely>100. || t>170.) r.Goes(a,Alone); break;
    case Held: {
        const int h=a.holder[0]; if(h<0) { if(t>.6) r.Goes(a,Hops2); break; }
        const Body b=Who(g,h); a.x=b.x; a.y=b.y; a.z=b.z;
        if(a.Has(10)) { a.done&=~(1u<<10); }
        break; }
    case Thrown: if(a.holder[0]>=0 && t>.7) { a.v[4]+=1.; r.Goes(a,Held); } else if(t>2.6) { a.v[4]+=2.; a.item[0]={a.v[7],a.v[8],Surface(a.v[7],a.v[8])}; a.v[2]=a.v[7]; a.v[3]=a.v[8]; r.Goes(a,Hops2); } break;
    case Alone: if(t>4.) { a.v[7]=a.item[0].x; a.v[8]=a.item[0].y; r.Goes(a,Up); } break;
    case Up: if(t>Long) r.Goes(a,Drawn); break;
    case Drawn: if(t>16.) r.Ends(a); break;
    default: r.Ends(a);
    }
    // What he does with it when he has it: bit 11 is the throw to a friend, bit 12 is up to the sky.
    if((a.phase==Held || a.phase==Hops2) && a.Has(12)) { const Body b=Who(g,a.holder[0]>=0?a.holder[0]:r.self); a.v[7]=b.x; a.v[8]=b.y; a.x=b.x; a.y=b.y; a.z=b.z; a.done|=1u; r.Goes(a,Up); }
    else if(a.phase==Held && a.beats!=int(a.v[9])) {
        a.v[9]=a.beats; const int from=a.holder[0]; int to=-1; double d=34.; const Body b=Who(g,from); for(int k=0;k<Most;k++) if(k!=from) if(const Body o=Who(g,k);o.here && std::hypot(o.x-b.x,o.y-b.y)<d) { d=std::hypot(o.x-b.x,o.y-b.y); to=k; }
        if(to>=0) { a.v[5]=to; a.v[7]=b.x; a.v[8]=b.y; a.item[0]={b.x,b.y,b.z}; a.holder[0]=-1; r.Goes(a,Thrown); }
    }
}
int Friend(const Game& g,const Regie& r) { const Body me=Who(g,r.self); for(int k=0;k<Most;k++) if(k!=r.self) if(const Body o=Who(g,k);o.here && std::hypot(o.x-me.x,o.y-me.y)<30.) return k; return -1; }
Can Offer(const Game& g,const Regie& r,const Act& a)
{
    const Pose& p=g.Player(); const bool foot=g.active==Foot;
    if(a.phase==Hops2 && a.holder[0]<0 && r.T(a)>1. && Away(p,a.item[0].x,a.item[0].y)<(foot?2.4:5.)) return {Word::Take,0};
    if(a.phase==Held && r.Holds(g,a)==0 && r.T(a)>2.4 && foot && !g.airborne && g.Nearby()==Foot) return {Friend(g,r)>=0 && a.v[4]<3.5?Word::Throw:Word::Up,0};
    return {};
}
void Does(Game& g,Regie& r,Act& a,Can c)
{
    const Pose& p=g.Player();
    if(c.word==Word::Take) { r.Grab(g,a,0); r.Say(Hear::Giggle,p.x,p.y,p.z+1.5,1.,2); }
    else if(c.word==Word::Throw) { r.Tap(g,a); r.LetGo(); r.Say(Hear::Whoosh,p.x,p.y,p.z+2.,.6); }
    else if(c.word==Word::Up) { r.Deed(g,a,12); r.Say(Hear::Whoosh,p.x,p.y,p.z+2.,1.); }
}
V Rise(const Act& a,double t) { const double u=Clamp01(t/Long),k=u*u; const double z0=a.z+2.2; return {a.v[7]+300.*k*std::cos(a.yaw)+(1.-u)*5.*std::sin(t*3.)*u,a.v[8]+300.*k*std::sin(a.yaw)+(1.-u)*5.*std::cos(t*3.)*u,z0+240.*k}; }
bool Wants(const Game&,const Regie&,const Act& a,int,Goal& to)
{
    if(a.phase<Lies || a.phase>Hops2 || a.holder[0]>=0) return false;
    to={a.item[0].x,a.item[0].y,1.3}; return true;
}
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    // Thrown to him: it lands in his hands by itself.
    if(a.phase==Thrown && int(a.v[5]+.5)==r.self && r.T(a)>.8 && r.T(a)<2.2 && a.holder[0]<0 && !r.Busy() && Who(g,r.self).here && !g.airborne) { r.Grab(g,a,0); r.Say(Hear::Twinkle,g.Player().x,g.Player().y,g.Player().z+2.,1.); }
    const double t=r.T(a),pulse=.8+.2*std::sin(t*4.); double x=a.item[0].x,y=a.item[0].y,z=a.item[0].z+.45,size=1.+.22*a.v[4],roll=.12*std::sin(t*3.),sq=1.+.06*std::sin(t*6.); bool shows=true;
    const auto hop=[&](double at) { const double u=Clamp01(at/.95); x=Mix(a.v[7],a.item[0].x,u); y=Mix(a.v[8],a.item[0].y,u); z=Mix(Surface(a.v[7],a.v[8]),a.item[0].z,u)+.45+2.6*Bump(u); roll+=2.*Pi*u; if(u>=1.) { sq*=1.-.3*std::exp(-7.*(at-.95)); z+=.18*Hop(at,.45); } };
    switch(a.phase) {
    case Falls: { const double u=Clamp01(t/2.7),k=1.-u; if(u<1.) { x-=230.*k*std::cos(a.yaw-1.); y-=230.*k*std::sin(a.yaw-1.); z+=190.*k; roll=t*9.; for(int n=1;n<22;n++) { const double v=std::min(1.,k+n*.012); Prop& p=s.Put(Model::Spark,a.item[0].x-230.*v*std::cos(a.yaw-1.),a.item[0].y-230.*v*std::sin(a.yaw-1.),a.item[0].z+.5+190.*v,n,1.9*(1.-n/22.)); p.glow=1.; p.tint=n%2?0xfff2b0:0xa6e4ff; } } else { const double b=(t-2.7)/.9; z+=1.7*(b<.6?Bump(b/.6):.3*Bump((b-.6)/.4)); sq=1.-.35*std::exp(-9.*(t-2.7)); } break; }
    case Lies: z+=.12*Hop(t,.6); break;
    case Hops1: case Hops2: hop(t); break;
    case Held: { const V h=Hands(g,a.holder[0]>=0?a.holder[0]:r.self,t*3.); x=h.x+.25*std::sin(t*1.7); y=h.y+.25*std::cos(t*1.7); z=h.z+.7+.12*std::sin(t*2.6); break; }
    case Thrown: { const Body b=Who(g,int(a.v[5])); const double u=Clamp01(t/.85); const double tx=b.here?b.x:a.v[7],ty=b.here?b.y:a.v[8],tz=(b.here?b.z+b.high:a.z)+.7; x=Mix(a.v[7],tx,u); y=Mix(a.v[8],ty,u); z=Mix(a.item[0].z+2.,tz,u)+std::min(7.,2.+std::hypot(tx-a.v[7],ty-a.v[8])*.22)*Bump(u); roll=u*4.*Pi;
        // Whoever it is for catches it by himself.
        if(int(a.v[5])==r.self && t>.85 && a.holder[0]<0) { r.Grab(g,a,0); r.Say(Hear::Tone,x,y,z,1.,int(a.v[4])+2); r.Say(Hear::Giggle,x,y,z,.8,2); }
        break; }
    case Alone: z+=.5*Hop(t,.4); break;
    case Up: { const V p=Rise(a,t); x=p.x; y=p.y; z=p.z; roll=t*7.; size*=1.+t*1.6; for(int n=1;n<24;n++) { const V q=Rise(a,std::max(0.,t-n*.05)); Prop& e=s.Put(Model::Spark,q.x,q.y,q.z,n,(1.4+t)*(1.-n/24.)); e.glow=1.; e.tint=n%3==0?0xffb4e0:n%3==1?0xfff2b0:0xa6e4ff; } break; }
    case Drawn: shows=false; break;
    default: break;
    }
    if(shows) { Prop& p=s.Put(Model::Star,x,y,z,a.yaw+Pi+.4*std::sin(t*.9),size); p.roll=roll; p.squash=sq; p.glow=.75+.25*pulse; p.tint=0xffe06a; s.Light(x,y,z+.3,0xffdf80,1.5*pulse*size,15.); if(a.phase>=Lies && a.phase<=Held) s.hums.push_back({Loop::Shimmer,{x,y,z},.5,1.}); }
    if(a.phase==Lies) { Prop& b=s.Put(Model::Beam,x,y,a.item[0].z,0.,1.); b.tint=0xffe68a; b.glow=.4+.1*std::sin(t*2.); }
    // Wherever he carries it, flowers of light open behind him.
    if(a.phase==Held && a.holder[0]>=0) { const Body b=Who(g,a.holder[0]); if(!b.flies && !b.swims && Terrain(b.x,b.y)>.3 && (r.track.empty() || std::hypot(r.track.back().x-b.x,r.track.back().y-b.y)>1.7)) { const int n=int(r.track.size()); const double sd=(n%2?1.:-1.)*(.7+.5*a.Luck(n)); r.track.push_back({b.x-sd*std::sin(b.yaw),b.y+sd*std::cos(b.yaw),b.z,r.clock}); if(r.track.size()>46) r.track.erase(r.track.begin()); if(n%5==0) r.Say(Hear::Twinkle,b.x,b.y,b.z,.35,n); } }
    for(size_t k=0;k<r.track.size();k++) { const auto& f=r.track[k]; const double age=r.clock-f.when; if(age<0. || age>26.) continue; Prop& p=s.Put(Model::Bloom,f.x,f.y,f.z,double(k)*1.9,.95*Spring(age/.7)*(1.-Soft((age-23.)/3.))); p.glow=.8; constexpr uint32_t C[4]={0xff8ad0,0x8ad8ff,0xffe06a,0xb8ff9a}; p.tint=C[k%4]; if(k%4==0) s.Light(f.x,f.y,f.z+.6,C[k/4%4],.35,4.); }
    if(a.phase==Falls) { if(r.Cue(a,0,.05)) r.Say(Hear::Fizz,x,y,z,1.4); if(r.Cue(a,1,2.7)) { r.Say(Hear::Chime,a.item[0].x,a.item[0].y,a.item[0].z,1.); r.Say(Hear::Thud,a.item[0].x,a.item[0].y,a.item[0].z,.5); } }
    if(a.phase==Hops1 || a.phase==Hops2) { if(t<3. && r.Cue(a,0,.02)) r.Say(Hear::Giggle,x,y,z,1.,2); if(t<3. && r.Cue(a,1,.95)) r.Say(Hear::Tone,x,y,z,.7,a.phase==Hops1?1:2); }
    if((a.phase==Lies || a.phase==Hops2) && a.close) { const int k=int(t/6.); if(k>0 && k<28 && r.Cue(a,2+k,k*6.)) r.Say(Hear::Twinkle,x,y,z,.6,k); }
    if(a.phase==Up) { if(r.Cue(a,0,.02)) r.Say(Hear::Fizz,x,y,z,1.2,1); for(int k=0;k<6;k++) if(r.Cue(a,1+k,.4+k*.7)) r.Say(Hear::Tone,x,y,z,1.,k); }
    if(a.phase==Drawn) {
        if(r.Cue(a,0,.02)) { r.Say(Hear::Magic,x,y,z,1.4); if(a.Has(0)) { const uint8_t k=uint8_t(std::clamp(a.v[6],0.,7.)); const Body me=Who(g,r.self); if(std::hypot(me.x-a.x,me.y-a.y)<400. && std::find(r.sky.begin(),r.sky.end(),k)==r.sky.end()) { r.sky.push_back(k); r.Give(Regie::Gift::Stars); r.changed=true; } } }
        Heaven(int(std::clamp(a.v[6],0.,7.)),a.v[7]+0.,a.v[8]+0.,a.z,a.yaw,t,1.-Soft((t-14.)/2.),s);
        for(int k=0;k<9;k++) if(r.Cue(a,1+k,.35+k*.28)) r.Say(Hear::Tone,a.x,a.y,a.z+20.,.7,k);
        if(r.Cue(a,12,4.)) r.Say(Hear::Chime,a.x,a.y,a.z+20.,1.2);
    }
    if(a.phase==Falls && t<1.) r.track.clear();
}
}

// ================================================================ the parade
namespace parade
{
enum : int { Opens, March, Halt, Rides, Ends };
constexpr double Pace=1.75,Tail=36.,First=13.,Second=25.;
struct On { double x,y,yaw; };
On Line(const Act& a,double s,double side=0.)
{
    const double k=a.v[1]; double x=s,y=0.,w=0.; if(std::abs(k)>1.e-5) { w=k*s; x=std::sin(w)/k; y=(1.-std::cos(w))/k; }
    x-=side*std::sin(w); y+=side*std::cos(w); const Spot p=From(a,x,y); return {p.x,p.y,a.yaw+w};
}
bool Fits(const Game& g,Regie& r,Act& a)
{
    const double h=Hour(g); if(h<7. || h>21.2 || g.weather.rain>.5 || g.weather.snow>.8 || g.Player().z>90.) return false;
    const Range q=Reach(g,r); const double half=44.;
    return Seek(g,r,std::max(18.,q.near*.62),q.far*.72,26,[&](double x,double y,double way) {
        const double z=Surface(x,y); if(!Dry(x,y) || OnWay(g,x,y,5.)) return false;
        for(int n=0;n<5;n++) {
            Act b=a; b.x=x; b.y=y; b.z=z; b.yaw=way+Pi*.5+(n==0?0.:(n%2?1.:-1.)*.3*((n+1)/2)); b.v[0]=half; b.v[1]=(r.Luck()-.5)*.016; bool ok=true; double was=z;
            for(int side:{1,-1}) { was=z; for(double s=0.;ok && s<=half+4.;s+=3.) { const On p=Line(b,s*side); const double w=Surface(p.x,p.y); ok=Dry(p.x,p.y) && std::abs(w-was)<.9 && std::abs(g.Floor(p.x,p.y,w+20.)-w)<.3 && !g.Obstructed(p.x,p.y,w+.3,3.,4.6) && !g.crash.Post(Pose{1.e6,1.e6},p.x,p.y,w+.2,2.6) && !OnWay(g,p.x,p.y,3.) && Roomy(g,p.x,p.y,3.); was=w; } }
            if(!ok || !Sees(g,x,y,z+3.)) continue;
            // It comes from the side he does not look at first, and goes the other way.
            b.v[2]=-half-2.; a=b; return true;
        }
        return false;
    });
}
void Run(Game& g,Regie& r,Act& a,double dt)
{
    const double t=r.T(a); bool left=false; double& s=a.v[2]; const double half=a.v[0];
    // Whoever stands in front of the drum major: she waits politely, and nobody is walked over.
    double go=Pace; { const On p=Line(a,s+1.4),f=Line(a,s-First+4.2); for(int k=0;k<Most;k++) if(const Body b=Who(g,k);b.here && r.Rider(a,k)<0) { bool rides=false; for(int n=0;n<4;n++) rides|=r.Rider(a,n)==k; if(!rides && (std::hypot(b.x-p.x,b.y-p.y)<2.+b.length*.5 || std::hypot(b.x-f.x,b.y-f.y)<2.2+b.length*.5)) go=0.; } }
    a.v[3]+=(go-a.v[3])*(1.-std::exp(-dt*3.));
    switch(a.phase) {
    case Opens: a.v[3]=0.; if(t>5.4) r.Goes(a,March); break;
    case March: s+=a.v[3]*dt; if(s>=First+1.) r.Goes(a,Halt); break;
    case Halt: a.v[3]=0.; if(Aboard(r,a,g,a.x,a.y,34.,left)) { a.done|=1u<<20; a.when[20]=r.clock; r.Goes(a,Rides); } else if(left) r.Goes(a,Rides); break;
    case Rides: s+=a.v[3]*dt; if(s>half+Tail) r.Goes(a,Ends); break;
    case Ends: if(t>9.) r.Ends(a); break;
    default: r.Ends(a);
    }
}
Can Offer(const Game& g,const Regie& r,const Act& a)
{
    if(r.part.seat>=0 && r.part.owner==a.owner) return r.aboard>.5 && a.phase==Rides?Can{Word::Throw,1}:Can{};
    const On f=Line(a,a.v[2]-First); if(g.active==Foot && !g.airborne && (a.phase==Halt || (a.phase==Rides && a.v[2]-First<a.v[0]-16.)) && Away(g.Player(),f.x,f.y)<5.6) return {Word::Join,0};
    return {};
}
void Does(Game& g,Regie& r,Act& a,Can c) { if(c.word==Word::Join) r.Board(g,a); else if(c.word==Word::Throw) { r.Tap(g,a); const Pose& p=g.Player(); r.Say(Hear::Confetti,p.x,p.y,p.z+2.,1.,a.beats); } }
double Ground1(double x,double y) { return Surface(x,y); }
bool Wants(const Game&,const Regie&,const Act& a,int,Goal& to)
{
    if(a.phase!=Halt) return false;
    const double f=a.v[2]-13.,k=a.v[1],x=std::abs(k)>1.e-5?std::sin(k*f)/k:f,y=std::abs(k)>1.e-5?(1.-std::cos(k*f))/k:0.,c=std::cos(a.yaw),s=std::sin(a.yaw); to={a.x+x*c-y*s,a.y+x*s+y*c,1.3}; return true;
}
bool Sits(const Game&,const Act& a,int k,double clock,Seat& q)
{
    (void)clock; if(a.phase!=Halt && a.phase!=Rides) return false;
    const double s=a.v[2]-First; if(s>a.v[0]-7.) return false;           // before it goes through the curtain he hops off
    constexpr double X[4]={2.35,2.35,-2.5,-2.5},Y[4]={.7,-.7,.8,-.8}; const On p=Line(a,s+X[k&3],Y[k&3]),m=Line(a,s); q.at={p.x,p.y,.5*(Ground1(m.x,m.y)+Ground1(p.x,p.y))+1.72}; q.ahead={std::cos(p.yaw),std::sin(p.yaw),0.}; q.up={0.,0.,1.}; q.back=11.; q.rise=2.7; return true;
}
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a),half=a.v[0],front=a.v[2]; const bool walks=(a.phase==March || a.phase==Rides) && a.v[3]>.25; const double beat=r.clock*2.05;
    const double gone=a.phase==Ends?Soft((t-6.2)/1.6):0.,open=a.phase==Opens?Spring((t-.3)/1.2)*(1.-gone):1.-gone;
    // Two gates of air with a curtain, and a red carpet between them.
    for(int e:{-1,1}) {
        const On p=Line(a,e*(half+1.5)); const double z=Ground1(p.x,p.y); if(open>.01) { Prop& q=s.Put(Model::Arch,p.x,p.y,z,p.yaw,1.); q.squash=.08+.92*open+.015*std::sin(t*3.+e); q.tint=e<0?0xff5a7a:0x46b4ff; }
        const double part1=e<0?(a.phase==Opens?Soft((t-4.2)/1.):a.phase==March?1.-Soft((front+half-Tail-4.)/3.):0.):a.phase==Rides?Soft((front-half+4.)/2.5):a.phase==Ends?1.-Soft((t-.4)/1.):0.;
        if(open>.3) for(int d:{-1,1}) { const On c=Line(a,e*(half+1.5),d*(1.5+1.2*part1)); Prop& q=s.Put(Model::Curtain,c.x,c.y,z,p.yaw,1.); q.wide=1.-.62*part1; q.squash=open; q.tint=0xe83a5a; }
    }
    { const double roll=a.phase==Opens?Soft((t-1.4)/2.6):1.-gone; constexpr int N=22; for(int k=0;k<N;k++) { const double q0=-half+2.*half*k/N,q1=q0+2.*half/N; if((k+1.)/N>roll+.001) break; const On p=Line(a,q0),e=Line(a,q1); const double z0=Ground1(p.x,p.y),z1=Ground1(e.x,e.y); Prop& c=s.Put(Model::Carpet,p.x,p.y,z0+.05,std::atan2(e.y-p.y,e.x-p.x),1.); c.pitch=std::atan2(z1-z0,std::hypot(e.x-p.x,e.y-p.y)); c.wide=std::hypot(e.x-p.x,e.y-p.y,z1-z0)/4.; } }
    const auto in=[&](double q) { return q>-half+1. && q<half+1.; };
    const auto man=[&](Role who,int nth,double off,double side,Act_ go,double size=1.) -> Actor* { const double q=front-off; if(a.phase==Opens || a.phase==Ends || !in(q)) return nullptr; const On p=Line(a,q,side); Actor& w=s.Who(who,nth,p.x,p.y,Ground1(p.x,p.y),p.yaw,walks?Act_::Walk:go); w.size=size; return &w; };
    // The drum major with her stick, the band, the float with himself, dancing children, the second float, and the clown with the balloons.
    if(man(Role::Grown,11,0.,0.,Act_::Wave)) { const On p=Line(a,front+.35,.45); Prop& f=s.Put(Model::Flag,p.x,p.y,Ground1(p.x,p.y)+.7+.35*std::abs(std::sin(beat*Pi)),p.yaw,1.); f.tint=0xffd23c; f.roll=.3*std::sin(beat*Pi); }
    for(int k=0;k<6;k++) { const double off=2.6+1.7*(k/2),side=k%2?.95:-.95; if(man(Role::Drummer,k,off,side,Act_::Dance)) { const On p=Line(a,front-off+.42,side); const double z=Ground1(p.x,p.y); Prop& q=s.Put(k<2?Model::SideDrum:Model::Trumpet,p.x,p.y,z+(k<2?.78:1.28)+.04*std::sin(beat*2.*Pi),p.yaw,1.); if(k<2) q.squash=1.+.12*std::pow(std::abs(std::sin(beat*Pi)),6.); else q.pitch=.16*std::sin(beat*Pi); q.tint=k<2?0xff5a4a:0xffc93c; } }
    const auto wagon=[&](double off,int who,bool dog,uint32_t tint) {
        const double q=front-off; if(a.phase==Opens || a.phase==Ends || !in(q)) return; const On p=Line(a,q),n=Line(a,q+2.),b=Line(a,q-2.); const double z=.5*(Ground1(n.x,n.y)+Ground1(b.x,b.y)),pitch=std::atan2(Ground1(n.x,n.y)-Ground1(b.x,b.y),4.);
        Prop& f=s.Put(Model::Float,p.x,p.y,z,p.yaw,1.); f.pitch=pitch; f.tint=tint; f.squash=1.+.02*std::sin(beat*2.*Pi); f.round=1.35; f.tall=1.4;
        Actor& h=s.Who(dog?Role::Dog:Role::Self,who,p.x-.3*std::cos(p.yaw),p.y-.3*std::sin(p.yaw),z+1.32,p.yaw+.35*std::sin(t*.9),dog?Act_::Hop:std::fmod(t,9.)<5.?Act_::Wave:Act_::Cheer); h.size=dog?5.:4.2;
        s.Light(p.x,p.y,z+3.4,0xfff0d0,.5,9.);
    };
    wagon(First,a.owner,false,0xff8ac4);
    for(int k=0;k<4;k++) man(Role::Child,k,18.+1.3*(k/2),k%2?1.05:-1.05,Act_::Hop);
    int other=-1; for(int k=0;k<Most;k++) if(k!=a.owner) if(const Body b=Who(g,k);b.here && std::hypot(b.x-a.x,b.y-a.y)<300.) { other=k; break; }
    wagon(Second,other,other<0,0x7ad0ff);
    if(man(Role::Clown,0,31.,0.,Act_::Dance)) for(int k=0;k<9;k++) { const On p=Line(a,front-31.-.2,.35); const double b=k*2.399,d=.22*std::sqrt(k+.5); constexpr uint32_t C[5]={0xff4a5a,0xffd23c,0x46b4ff,0x6adf7a,0xc88aff}; Prop& q=s.Put(Model::Balloon,p.x+d*std::cos(b)*1.6+.15*std::sin(t+k),p.y+d*std::sin(b)*1.6+.15*std::cos(t*1.1+k),Ground1(p.x,p.y)+3.1+.35*std::cos(k*1.9)+.1*std::sin(t*1.7+k),b,1.); q.tint=C[k%5]; }
    // Whoever watches stands along the carpet: they are there when it comes, and they cheer when it passes.
    if(a.phase!=Opens || t>2.) for(int k=0;k<8;k++) { const double q=-half*.62+k*half*.18; const double side=k%2?4.6:-4.6; const On p=Line(a,q+a.Luck(k)*2.,side); if(gone>.5) break; const double d=std::abs(front-8.-q); s.Who(k%3==2?Role::Grown:Role::Child,k+4,p.x,p.y,Ground1(p.x,p.y),p.yaw+(side>0.?-1.:1.)*Pi*.5,d<15.?(k%2?Act_::Cheer:Act_::Clap):k%3?Act_::Wave:Act_::Stand); }
    // ---- What there is to hear.
    if(a.phase==Opens) { if(r.Cue(a,0,.2)) r.Say(Hear::Whoosh,a.x,a.y,a.z+3.,1.); if(r.Cue(a,1,1.3)) r.Say(Hear::Pop,a.x,a.y,a.z+3.,1.4); if(r.Cue(a,2,2.2)) r.Say(Hear::Drumroll,Line(a,-half).x,Line(a,-half).y,a.z+1.,1.); if(r.Cue(a,3,4.6)) r.Say(Hear::Fanfare,Line(a,-half).x,Line(a,-half).y,a.z+1.,1.); }
    if(a.phase==March || a.phase==Rides || a.phase==Halt) { const On p=Line(a,std::clamp(front-5.,-half,half)); if(front-5.<half+3.) s.hums.push_back({Loop::Band,{p.x,p.y,a.z+1.4},a.phase==Halt?.75:1.,1.}); }
    if(a.phase==Halt) { if(r.Cue(a,0,.1)) r.Say(Hear::Toot,a.x,a.y,a.z+1.5,1.); if(r.Cue(a,1,1.)) r.Say(Hear::Cheer,a.x,a.y,a.z+1.5,.8); if(r.Cue(a,2,12.)) r.Say(Hear::Toot,a.x,a.y,a.z+1.5,1.,1); }
    if(a.phase==Rides) { if(r.Cue(a,0,.1)) r.Say(Hear::Fanfare,a.x,a.y,a.z+1.5,.8,1); for(int k=0;k<5;k++) if(r.Cue(a,1+k,3.+k*5.)) { const On p=Line(a,std::clamp(front-First,-half,half)); r.Say(Hear::Confetti,p.x,p.y,a.z+6.,1.,k); r.Say(Hear::Cheer,p.x,p.y,a.z+1.5,.8,k); } }
    if(r.Beaten(a) && a.phase==Rides) { const On p=Line(a,front-First); if(a.beater!=r.self) r.Say(Hear::Confetti,p.x,p.y,a.z+2.4,1.,a.beats); if(a.beats%3==0) r.Say(Hear::Cheer,p.x,p.y,a.z+1.5,.7,a.beats); }
    if(a.phase==Ends) {
        Brings(g,r,a,20,Regie::Gift::Giant); const On p=Line(a,half+1.5);
        // His own giant looks over the gate once more, and bows.
        if(gone<.2) { Actor& h=s.Who(Role::Self,a.owner,p.x+1.5*std::cos(p.yaw),p.y+1.5*std::sin(p.yaw),Ground1(p.x,p.y)+1.2*Spring((t-1.)/.8)-1.2+.4,p.yaw+Pi,Act_::Wave); h.size=4.2; }
        if(r.Cue(a,0,.3)) r.Say(Hear::Fanfare,p.x,p.y,a.z+3.,1.,2);
        for(int k=0;k<7;k++) if(r.Cue(a,1+k,.8+k*.7)) { const On q=Line(a,(k%2?1.:-1.)*half*(.3+.1*k)); r.Say(Hear::Launch,q.x,q.y,a.z+1.,1.,k); }
        if(r.Cue(a,10,2.)) r.Say(Hear::Cheer,a.x,a.y,a.z+1.5,1.2);
        if(r.Cue(a,11,6.4)) r.Say(Hear::Blow,p.x,p.y,a.z+2.,1.);
        if(r.Cue(a,12,7.6)) r.Say(Hear::Pop,p.x,p.y,a.z+.4,1.);
    }
}
}

// ================================================================ the market by night
namespace market
{
enum : int { Comes, Open, Ends };
enum : int { Lights, Kernels, Boom, Toys, Rockets, Cakes, Bells, Shops };          // what they sell
constexpr double Ring1=9.6;
constexpr uint32_t Roofs[Shops]={0xff5a4a,0xffc93c,0x8a5ad8,0x3cb4a0,0x3c78d8,0xff8ac4,0x6ac850};
struct Place1 { double x,y,yaw; };
Place1 Shop(const Act& a,int k) { const double b=a.yaw+(k+1.)*2.*Pi/(double(Shops)+1.); return {a.x+Ring1*std::cos(b),a.y+Ring1*std::sin(b),b+Pi}; }
bool Fits(const Game& g,Regie& r,Act& a)
{
    const double h=Hour(g); if((h>5. && h<18.6) || g.weather.rain>.45 || g.Player().z>90.) return false;
    const Range q=Reach(g,r); double z=0.;
    return Seek(g,r,std::max(32.,q.near),std::max(62.,q.far),14,[&](double x,double y,double way) {
        if(!Dry(x,y) || OnWay(g,x,y,14.) || !Roomy(g,x,y,13.) || !Flat(g,x,y,12.,1.1,z) || !Sees(g,x,y,z+3.)) return false;
        a.x=x; a.y=y; a.z=z; a.yaw=way+Pi; for(double& v:a.v) v=-100.; a.v[9]=0.; return true;       // the open side looks at him
    });
}
void Run(Game& g,Regie& r,Act& a,double)
{
    const double t=r.T(a);
    switch(a.phase) {
    case Comes: if(t>11.) r.Goes(a,Open); break;
    case Open: {
        if(a.beats!=a.heard || a.beats!=int(a.v[9])) if(a.beats!=int(a.v[9])) {
            a.v[9]=a.beats; const int k=std::clamp(a.struck,0,int(Shops)-1); const double now=r.clock-a.began;
            if(k==Boom && a.beater!=int(a.v[8]) && now-a.v[size_t(Boom)]<1.1) a.v[7]=now;             // two on the drum at once
            if(k==Boom) a.v[8]=a.beater;
            a.v[size_t(k)]=now;
            if(k==Lights) { int n=0; for(int i=1;i<12;i++) if(!a.Has(i) || (a.Has(n) && a.when[size_t(i)]<a.when[size_t(n)])) { n=i; if(!a.Has(i)) break; } if(!a.Has(0)) n=0; a.done|=1u<<n; a.when[size_t(n)]=r.clock; }
        }
        // It stays for as long as somebody has a look round, but not for ever.
        if((a.lonely>45. || t>330. || (r.Nearest(g,a.x,a.y)>26. && t>200.)) && (r.Riders(a)==0 || t>400.)) r.Goes(a,Ends);
        break; }
    case Ends: if(t>17.) r.Ends(a); break;
    default: r.Ends(a);
    }
}
Can Offer(const Game& g,const Regie& r,const Act& a)
{
    if(a.phase!=Open || g.active!=Foot || g.airborne || r.part.seat>=0) return {};
    const Pose& p=g.Player(); if(Away(p,a.x,a.y)<3.7) return {Word::Join,9};
    for(int k=0;k<Shops;k++) { const Place1 q=Shop(a,k); if(Away(p,q.x+1.5*std::cos(q.yaw),q.y+1.5*std::sin(q.yaw))<1.9) return {k==Lights?Word::Up:k==Boom || k==Bells?Word::Knock:k==Toys?Word::Wind:k==Rockets?Word::Launch:Word::Take,k}; }
    return {};
}
void Does(Game& g,Regie& r,Act& a,Can c) { if(c.word==Word::Join) r.Board(g,a); else { r.Tap(g,a,c.n); const Place1 q=Shop(a,c.n); r.Say(Hear::Click,q.x,q.y,a.z+1.,.8); } }
double Turned(double t) { return t*.62; }
bool Wants(const Game&,const Regie& r,const Act& a,int who,Goal& to)
{
    if(a.phase!=Open) return false;
    const int k=int(std::fmod(r.T(a)/7.+who*3.,double(Shops)+1.)); if(k==Shops) { to={a.x,a.y,1.3}; return true; }          // from one stall to the next
    const double b=a.yaw+(k+1.)*2.*Pi/(double(Shops)+1.); to={a.x+8.2*std::cos(b),a.y+8.2*std::sin(b),1.3}; return true;
}
bool Sits(const Game&,const Act& a,int k,double clock,Seat& q)
{
    if(a.phase!=Open) return false;
    const double t=clock-a.since,b=a.yaw+Turned(t)+k*Pi*.5,z=a.z+.95+.28*std::sin(t*2.2+k*1.57); q.at={a.x+2.05*std::cos(b),a.y+2.05*std::sin(b),z}; q.ahead={-std::sin(b),std::cos(b),0.}; q.up={0.,0.,1.}; q.back=8.; q.rise=2.; q.look={a.x,a.y,a.z+2.}; q.share=.25; return true;
}
void Draw(const Game& g,Regie& r,Act& a,Scene& s)
{
    const double t=r.T(a); const bool here=a.phase==Open; const double now=r.clock-a.began;
    const auto age=[&](int k) { return here?now-a.v[size_t(k)]:99.; };
    const double boom=age(Boom),super=age(7),jump=(boom<1.3?Bump(boom/.55)*std::exp(-1.4*boom):0.)+(super<1.6?1.6*Bump(super/.9):0.);
    const auto rise=[&](double from) { return a.phase==Comes?Spring((t-from)/.75):a.phase==Ends?1.-Soft((t-7.-from*.35)/.8):1.; };
    // The light comes first: lamp after lamp, hung between the poles.
    constexpr int Poles=8; constexpr uint32_t C[6]={0xff5a4a,0xffb43c,0xffe06a,0x7adf8a,0x5ab4ff,0xd88aff};
    for(int k=0;k<Poles;k++) {
        const double b=a.yaw+(k+.5)*2.*Pi/Poles,e=b+2.*Pi/Poles,u=rise(1.+.3*k); if(u<=0.01) continue; const double x=a.x+11.6*std::cos(b),y=a.y+11.6*std::sin(b),z=Surface(x,y); Prop& p=s.Put(Model::Pole,x,y,z,b,1.); p.squash=u; p.round=.16; p.tall=3.;
        if(k==Poles-1) continue;          // the way in stays open
        const double x1=a.x+11.6*std::cos(e),y1=a.y+11.6*std::sin(e),z1=Surface(x1,y1);
        for(int n=1;n<6;n++) { const double w=n/6.,on=a.phase==Comes?Spring((t-3.-.3*k-.12*n)/.4):1.; if(on<=0.) continue; const int id=k*5+n; double lx=Mix(x,x1,w),ly=Mix(y,y1,w),lz=Mix(z,z1,w)+3.75-1.1*4.*w*(1.-w)*.8+.25*jump*std::sin(id*1.),big=on;
            // When it is over they all let go, and float up together.
            if(a.phase==Ends) { const double q=t-.8-.09*id; if(q>0.) { lz+=.5*q*q*(q<4.?.5:1.)+1.2*q; lx+=.5*std::sin(q*.8+id)*std::min(q,3.)+q*.5; ly+=.5*std::cos(q*.7+id)*std::min(q,3.); } big*=1.-Soft((t-14.)/2.6); }
            Prop& l=s.Put(Model::Lantern,lx,ly,lz-.35,id*1.3+.2*std::sin(t+id),.62*big); l.glow=.9; l.tint=C[id%6]; l.roll=.12*std::sin(t*1.3+id)+.3*jump*std::sin(id*2.); }
        if(u>.5 && k%2==0) s.Light(.5*(x+x1),.5*(y+y1),z+2.6,0xffc880,1.5*u*(a.phase==Ends?1.-Soft((t-2.)/6.):1.),11.);
    }
    for(int k=0;k<Shops;k++) {
        const Place1 q=Shop(a,k); const double from=4.2+.55*k,u=rise(from),z=Surface(q.x,q.y),old=age(k),c=std::cos(q.yaw),si=std::sin(q.yaw);
        if(a.phase==Comes && t>from-2.2 && u<=0.) { const double v=Spring((t-from+2.2)/.6); Prop& p=s.Put(Model::Crate,q.x,q.y,z,q.yaw,v); p.squash=1.+.1*std::sin(t*23.)*Soft((t-from+.6)/.4); }
        if(a.phase==Comes && r.Cue(a,1+k,from)) r.Say(Hear::Pop,q.x,q.y,z+1.,1.,k);
        if(u<=.01) continue;
        Prop& p=s.Put(Model::Stall,q.x,q.y,z+.35*jump*(.6+.4*std::sin(k*2.)),q.yaw,1.); p.squash=u*(1.+(old<.6?.14*std::sin(old*24.)*std::exp(-6.*old):0.)); p.tint=Roofs[k]; p.round=1.15; p.tall=2.4;
        if(u<.6) continue;
        s.Light(q.x+.5*c,q.y+.5*si,z+1.9,0xffd9a0,.8*u,5.5);
        const double bx=q.x+.95*c,by=q.y+.95*si,bz=z+1.02;                 // on the counter
        if(here || a.phase==Comes) s.Who(k%2?Role::Grown:Role::Child,k+20,q.x-.55*c,q.y-.55*si,z+.35*jump,q.yaw,old<2.4?Act_::Cheer:k%3==0?Act_::Wave:Act_::Stand);
        if(k==Lights) for(int n=0;n<3;n++) { Prop& l=s.Put(Model::Lantern,bx-(n-1.)*.5*si,by+(n-1.)*.5*c,bz,n,.42); l.glow=.8; l.tint=C[n*2]; }
        if(k==Kernels) { Prop& l=s.Put(Model::Kettle,bx,by,bz,q.yaw,1.); l.squash=1.+(old<2.6?.1*std::sin(old*40.):0.); if(old<4.) for(int n=0;n<44;n++) { const double b=n*2.399,born=.25+.045*n,v=old-born; if(v<0.) break; const double sp=1.+.9*a.Luck(n),h=bz+.5+(5.6+1.6*a.Luck(n+50))*v-4.9*v*v,fx=bx+sp*std::cos(b)*v*1.2+c*v*1.3,fy=by+sp*std::sin(b)*v*1.2+si*v*1.3,low=Surface(fx,fy)+.05; if(h<low && v>1.9) continue; s.Put(Model::Popcorn,fx,fy,std::max(h,low),b+v*6.,.9+.5*a.Luck(n+9)); } }
        if(k==Boom) { Prop& l=s.Put(Model::Drum,bx+.5*c,by+.5*si,z,q.yaw,1.); l.squash=1.-(boom<.8?.24*std::exp(-7.*boom)*std::cos(boom*26.):0.); l.round=.75; l.tall=1.4; }
        if(k==Toys) { for(int n=0;n<7;n++) { const double w=old<14.?std::max(0.,old-.35*n):-1.; if(w<0. || old>13.+.2*n) { s.Put(Model::Windup,bx-(n-3.)*.22*si,by+(n-3.)*.22*c,bz,q.yaw,.8); continue; } const double b=a.yaw+(k+1.)*2.*Pi/(double(Shops)+1.)+w*.55,d=5.4; const double u1=Soft(w/1.4),x=Mix(bx,a.x+d*std::cos(b),u1),y=Mix(by,a.y+d*std::sin(b),u1); Prop& l=s.Put(Model::Windup,x,y,Mix(bz,Surface(x,y),u1)+.12*Hop(old+n*.2,.18)+.8*Bump(w/1.2),b+Pi*.5,1.5); l.tint=C[n%6]; l.roll=.22*std::sin(old*16.+n); } }
        if(k==Rockets) for(int n=0;n<4;n++) { double lz=bz,lx=bx-(n-1.5)*.36*si,ly=by+(n-1.5)*.36*c,sz=.9; const bool goes=n==a.beats%4 && old<2.2; if(goes) { lz+=.6*old+17.*old*old*.5; if(old>1.9) sz=0.; } Prop& l=s.Put(Model::Rocket,lx,ly,lz,0.,sz); l.tint=C[n]; if(goes && old<1.9) for(int m=0;m<8;m++) { Prop& e=s.Put(Model::Spark,lx,ly,lz-.2-.18*m*(1.+old*3.),m,.5*(1.-m/8.)); e.glow=1.; e.tint=0xffd080; } }
        if(k==Cakes) { const double v=old/1.7; const bool fl=v>0. && v<1.; for(int n=0;n<4;n++) s.Put(Model::Pancake,bx,by,bz+.09*n,n,.8); double x=bx+.3*c,y=by+.3*si,h=bz+.45,w=old*0.; if(fl) { h+=5.2*Bump(v); w=v*6.*Pi; const Body b=Who(g,a.beater>=0?a.beater:0); if(b.here && v>.5) { const double m=Soft((v-.5)/.5); x=Mix(x,b.x,m); y=Mix(y,b.y,m); h=Mix(h,b.z+b.high+.36+5.2*Bump(v),m); } } else if(old<16. && old>=1.7) { const Body b=Who(g,a.beater>=0?a.beater:0); if(b.here) { x=b.x; y=b.y; h=b.z+b.high+.28+.02*std::sin(t*6.); } }        // it lands on his head, like a hat
            Prop& l=s.Put(Model::Pancake,x,y,h,w*.5,1.25); l.pitch=w; }
        if(k==Bells) for(int n=0;n<5;n++) { Prop& l=s.Put(Model::Spark,bx-(n-2.)*.32*si,by+(n-2.)*.32*c,bz+.75+(old<2.5?.25*std::abs(std::sin(old*9.+n)):0.),n,.5); l.glow=old<2.5 && int(old*4.)%5==n?1.:.35; l.tint=C[n]; }
    }
    { // The little roundabout in the middle, with four beasts on it.
        const double u=rise(9.); if(u>.01) { const double turn=here?Turned(t):0.; Prop& p=s.Put(Model::Carousel,a.x,a.y,a.z,a.yaw+turn,1.); p.squash=u; p.glow=.8; p.round=1.2; p.tall=2.4; for(int k=0;k<4;k++) { const double b=a.yaw+turn+k*Pi*.5; Prop& h=s.Put(Model::Horse,a.x+2.05*std::cos(b),a.y+2.05*std::sin(b),a.z+.3+(here?.28*std::sin(t*2.2+k*1.57):0.),b+Pi*.5,u); h.tint=C[(k*2+1)%6]; } s.Light(a.x,a.y,a.z+2.8,0xffe0b0,1.3*u,9.); }
    }
    // Who has a look round: they dance when the drum goes.
    if(here || (a.phase==Ends && t<6.)) for(int k=0;k<7;k++) { const double b=a.yaw+.7+k*.8,d=5.9+1.1*a.Luck(k); s.Who(k%2?Role::Child:Role::Grown,k+30,a.x+d*std::cos(b),a.y+d*std::sin(b),Surface(a.x+d*std::cos(b),a.y+d*std::sin(b))+.9*jump,a.phase==Ends?b:b+Pi+.5*std::sin(k*3.),a.phase==Ends?Act_::Wave:boom<9.?Act_::Dance:k%3==0?Act_::Talk:k%3==1?Act_::Stand:Act_::Point); }
    // The lamps somebody let go.
    if(a.phase==Open || a.phase==Ends) for(int k=0;k<12;k++) if(a.Has(k)) { const double q=r.clock-a.when[size_t(k)]; if(q<0. || q>40.) continue; const Place1 p=Shop(a,Lights); Prop& l=s.Put(Model::Lantern,p.x+1.4*std::cos(p.yaw)+.9*std::sin(q*.5+k)+.35*q,p.y+1.4*std::sin(p.yaw)+.9*std::cos(q*.45+k),a.z+1.6+1.5*q+.02*q*q,q*.3+k,.8*Spring(q/.6)*(1.-Soft((q-34.)/6.))); l.glow=1.; l.tint=C[k%6]; if(q<9.) s.Light(l.x,l.y,l.z,C[k%6],.8,7.); }
    if(super<3.) for(int k=0;k<40;k++) { const double b=k*2.399,v=super,sp=2.+2.4*a.Luck(k); const Place1 q=Shop(a,Boom); const double z=a.z+1.6+(9.+3.*a.Luck(k+40))*v-4.9*v*v; if(z<a.z) continue; Prop& e=s.Put(Model::Spark,q.x+sp*std::cos(b)*v,q.y+sp*std::sin(b)*v,z,b,.8); e.glow=1.; e.tint=C[k%6]; }
    if(a.phase==Comes) { if(r.Cue(a,0,.3)) r.Say(Hear::Twinkle,a.x,a.y,a.z+3.,1.,0); for(int k=0;k<4;k++) if(r.Cue(a,10+k,3.2+k*.6)) r.Say(Hear::Tone,a.x,a.y,a.z+3.,.6,k); if(r.Cue(a,16,9.4)) r.Say(Hear::Chime,a.x,a.y,a.z+2.,1.); }
    if(a.phase!=Comes || t>7.) { const double loud=a.phase==Comes?Soft((t-7.)/3.):a.phase==Ends?1.-Soft((t-1.)/5.):1.; if(loud>.02) { s.hums.push_back({Loop::Musicbox,{a.x,a.y,a.z+2.},loud,1.}); s.hums.push_back({Loop::Murmur,{a.x,a.y,a.z+1.5},.6*loud,1.}); } }
    if(r.Beaten(a) && here) {
        const Place1 q=Shop(a,std::clamp(a.struck,0,int(Shops)-1)); constexpr Hear H[Shops]={Hear::Magic,Hear::Popcorn,Hear::Boom,Hear::Click,Hear::Launch,Hear::Whoosh,Hear::Tone}; const int k=std::clamp(a.struck,0,int(Shops)-1);
        r.Say(H[k],q.x+1.4*std::cos(q.yaw),q.y+1.4*std::sin(q.yaw),a.z+1.2,k==Boom?1.5:1.,a.beats); if(k==Boom || k==Rockets) r.Say(Hear::Cheer,a.x,a.y,a.z+1.5,.6,a.beats); if(k==Bells) for(int n=1;n<4;n++) r.Say(Hear::Tone,q.x,q.y,a.z+1.2,1.,a.beats+n*2);
    }
    if(super<.2 && r.Cue(a,31,0.)) r.Say(Hear::Bang,a.x,a.y,a.z+2.,1.4);
    if(a.phase==Ends) { if(r.Cue(a,20,.05)) Brings(g,r,a,21,Regie::Gift::Lampion); if(r.Cue(a,0,.3)) r.Say(Hear::Goodbye,a.x,a.y,a.z+2.); if(r.Cue(a,1,1.)) r.Say(Hear::Magic,a.x,a.y,a.z+4.,1.4); for(int k=0;k<6;k++) if(r.Cue(a,2+k,1.6+k*.5)) r.Say(Hear::Tone,a.x,a.y,a.z+6.+k*2.,.7,k); for(int k=0;k<Shops;k++) if(r.Cue(a,10+k,7.+(4.2+.55*k)*.35+.6)) r.Say(Hear::Pop,Shop(a,k).x,Shop(a,k).y,a.z+1.,.6,Shops-k); }
}
}
}

// ================================================================ the pictures he made in the sky
// Eight little drawings of stars, in squares from -1 to 1: right and up. The lines run from star to star.
const SkyPicture& SkyOf(int k)
{
    static const std::array<SkyPicture,8> all={{
        {"hond",{{-.95,.35},{-.6,.55},{-.45,.3},{.3,.3},{.75,.6},{.38,-.15},{.4,-.75},{-.35,-.15},{-.38,-.75},{-.75,.1}},{{0,1},{1,2},{2,3},{3,4},{3,5},{5,6},{5,7},{7,8},{7,2},{0,9},{9,2}}},
        {"boot",{{-.9,-.3},{-.6,-.75},{.6,-.75},{.9,-.3},{0.,-.3},{0.,.85},{.62,-.1},{-.45,0.}},{{0,1},{1,2},{2,3},{3,4},{4,0},{4,5},{5,6},{6,4},{5,7},{7,4}}},
        {"eend",{{-.98,.42},{-.68,.48},{-.5,.75},{-.2,.6},{-.18,.2},{.45,.2},{.92,.45},{.7,-.35},{.1,-.6},{-.45,-.35}},{{0,1},{1,2},{2,3},{3,4},{4,5},{5,6},{6,7},{7,8},{8,9},{9,4},{0,3}}},
        {"raket",{{0.,.98},{-.3,.45},{.3,.45},{-.3,-.4},{.3,-.4},{-.7,-.8},{.7,-.8},{0.,-.95}},{{0,1},{0,2},{1,2},{1,3},{2,4},{3,4},{3,5},{4,6},{3,7},{4,7}}},
        {"walvis",{{-.95,-.1},{-.6,.3},{0.,.4},{.5,.15},{.8,.55},{.98,.75},{.62,.8},{.35,-.3},{-.4,-.45},{-.5,.85},{-.72,.95}},{{0,1},{1,2},{2,3},{3,4},{4,5},{4,6},{3,7},{7,8},{8,0},{1,9},{9,10}}},
        {"kroon",{{-.9,.5},{-.7,-.55},{.7,-.55},{.9,.5},{.4,-.05},{0.,.8},{-.4,-.05}},{{0,1},{1,2},{2,3},{3,4},{4,5},{5,6},{6,0}}},
        {"hart",{{0.,-.9},{-.75,-.1},{-.85,.4},{-.45,.75},{0.,.4},{.45,.75},{.85,.4},{.75,-.1}},{{0,1},{1,2},{2,3},{3,4},{4,5},{5,6},{6,7},{7,0}}},
        {"auto",{{-.95,-.2},{-.6,0.},{-.35,.4},{.3,.4},{.6,0.},{.95,-.1},{.95,-.45},{-.95,-.45},{-.5,-.7},{.5,-.7}},{{0,1},{1,2},{2,3},{3,4},{4,5},{5,6},{6,9},{9,8},{8,7},{7,0}}},
    }};
    return all[size_t(k&7)];
}
void Heaven(int k,double x,double y,double z,double yaw,double t,double bright,Scene& s,double far,double wide,double high)
{
    const SkyPicture& p=SkyOf(k); const double c=std::cos(yaw),si=std::sin(yaw),cu=std::cos(high),su=std::sin(high); std::vector<V> at;
    const V m{x+far*cu*c,y+far*cu*si,z+far*su};
    for(const auto& q:p.stars) at.push_back({m.x-q.x*wide*si-q.y*wide*su*c,m.y+q.x*wide*c-q.y*wide*su*si,m.z+q.y*wide*cu});
    for(size_t n=0;n<at.size();n++) { const double u=Spring((t-.3*double(n)*.95-.2)/.5); if(u<=0.) continue; Prop& e=s.Put(Model::Star,at[n].x,at[n].y,at[n].z,yaw+Pi,u*wide*.075*(1.+.14*std::sin(t*2.+double(n)*1.7))); e.glow=bright; e.tint=0xfff4c8; e.roll=.2*std::sin(t*.8+double(n)); }
    for(size_t n=0;n<p.lines.size();n++) { const V &a=at[size_t(p.lines[n].a)],&b=at[size_t(p.lines[n].b)]; const double u=Soft((t-1.2-.22*double(n))/.6); if(u<=0.) continue; const double lx=(b.x-a.x)*u,ly=(b.y-a.y)*u,lz=(b.z-a.z)*u; Prop& e=s.Put(Model::Line,a.x,a.y,a.z,std::atan2(ly,lx),wide*.011); e.pitch=std::atan2(lz,std::hypot(lx,ly)); e.wide=std::hypot(lx,ly,lz)/(wide*.011); e.glow=.6*bright; e.tint=0x9fd8ff; }
}

const char* ModelName(Model m)
{
    static const char* const Names[]={"","Schotel","Vin","Zwaailamp","Tandwiel","Piloot","Maan","Straal","Wolkje",
        "Eend","Kuiken","Touw","Greep","Druppel",
        "Kraam","Lampion","Paal","Trom","Ketel","Pop","Molen","Paard","Kist","Vuurpijl","Opwind","Pannenkoek",
        "Walvis","Kalf","Staart","Kring",
        "Ster","Bloem","Vonk","Lijn",
        "Boog","Doek","Wagen","Ballon","Vlag","Trompet","Trommel","Loper",
        "Rots","Rotsdeur","Kabouter","Puntmuts","Egel","Kikker","Muis","Uil","Uilkop","Pluis","Krab","Geest","Olielamp","Steen","SteenZingt","Telefoonhuis","Hoorn","Leeuw","LeeuwBlij","Sokkel","Voetstap","Struik","Stronk","Muizenkamer",
        "Hendelpaal","Hendelarm","Reuzenhand","Periscoop","Duveldoos","Duvelkop","Put","Emmer","HolleBoom","Ogen","Schelpkruis","Kuil","Schatkist","Deksel","Kroon","Paddenstoel","Dwaallicht",
        "Muur","Ladder","Kwast","Verfpot","Klodder","Laken","PopJas","PopBroek","PopHoofd","PopMuts","PopSleutel","Wonderboom","Spruit","Bergje","Schop","Gieter","Boomhut","Lezenaar","Topvlag","Topdoek","Landingsplek","Zwembad","Schelp","Telescoop",
        "Reus","Reuzenoog","Reuzendeken","Reuzenpalm","Zet","Ei","EiDop","Draakje","Vleugel","Locje","Wagonnetje","Rails","Kanon","KanonKar","Kussens","WolkSip","WolkBlij","Blaadje","Regenboog","Bloempjes","Veer",
        "Pinguin","Koffer","Bushalte","IJsbaan","Iglo","Slak","Bellenblazer","Blaasarm","Bel","Brievenbus","Brief","Hart","Vis","Goudpot","Munt","Schaap","Hekje","Gans","GansVleugel","Taart","Kaars","Vlam","GansZit",
        "Wolkster","Mand","Poesje","Tram","Plank","Vangnet","Luchtolifant","Vlieger","Tekening","Sterlamp"};
    static_assert(std::size(Names)==size_t(Model::Count)); return size_t(m)<std::size(Names)?Names[size_t(m)]:"";
}

const Script* ScriptOf(Story s)
{
    static const Script all[]={
        {Story::Ship,"scheepje",1.3,true,120.,ship::Fits,ship::Run,ship::Offer,ship::Does,ship::Draw,4,ship::Sits,ship::Wants},
        {Story::Duck,"eend",1.2,true,110.,duck::Fits,duck::Run,duck::Offer,duck::Does,duck::Draw,4,duck::Sits,duck::Wants},
        {Story::Market,"markt",1.1,true,45.,market::Fits,market::Run,market::Offer,market::Does,market::Draw,4,market::Sits,market::Wants},
        {Story::Whale,"walvis",1.2,true,120.,whale::Fits,whale::Run,whale::Offer,whale::Does,whale::Draw,4,whale::Sits,whale::Wants},
        {Story::Star,"ster",1.2,true,100.,star::Fits,star::Run,star::Offer,star::Does,star::Draw,0,nullptr,star::Wants},
        {Story::Parade,"optocht",.8,true,34.,parade::Fits,parade::Run,parade::Offer,parade::Does,parade::Draw,4,parade::Sits,parade::Wants},
        {Story::Secret,"geheim",0.,false,1.e9,nullptr,secret::Run,secret::Offer,secret::Does,[](const Game&,Regie&,Act&,Scene&) {},0,nullptr,secret::Wants},
        {Story::Thing,"ding",0.,false,1.e9,nullptr,thing::Run,thing::Offer,thing::Does,[](const Game&,Regie&,Act&,Scene&) {},2,thing::Sits,thing::Wants},
    };
    for(const Script& q:all) if(q.what==s) return &q;
    const Script* more=MoreOf(s); if(!more) more=EvenMoreOf(s);
    return more?more:HeroOf(s);
}
}
