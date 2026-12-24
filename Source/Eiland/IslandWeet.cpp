// Where the things stand with which the island remembers him, what stays of it, and what goes with him: the dolls, the balloons, his flags on the tops, the
// child that comes running. See IslandWeet.h; what each thing does is in IslandWeetSpel.cpp.
#include "IslandWeet.h"
#include "IslandGeheim.h"
#include "IslandSim.h"
#include "IslandShape.h"
#include "IslandSites.h"
#include "IslandRegieSpul.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace island
{
using namespace regie;
namespace regie::thing::tuin { double Room(int gift); }
namespace
{
using K=Weet::Kind;
struct Town { double x,y,near,far; };
// Home, the old city, the new city, the village, the gold town, the farm and the winter village: a wall for the first seven, the statues and stalls in the first ones.
const Town Towns[]={{HomeX+70.,HomeY-10.,60.,230.},{-2050.,1000.,8.,190.},{2250.,350.,8.,220.},{2350.,2250.,8.,190.},{WestX,WestY,8.,200.},{FarmX,FarmY,12.,190.},{WinterX,WinterY,8.,190.}};
static_assert(std::size(Towns)==size_t(Weet::Walls));
constexpr int Deserves[Weet::Statues]={2,5,9,14};               // after how many great deeds each statue is made
struct Roll { uint32_t s; explicit Roll(uint32_t seed):s(seed*2654435761u^0x51ED270Bu) { for(int i=0;i<3;i++) R(); } double R() { s^=s<<13; s^=s>>17; s^=s<<5; return double(s>>8)/16777216.; } double R(double a,double b) { return a+(b-a)*R(); } };
V Ahead(double x,double y,double yaw,double d) { return {x+d*std::cos(yaw),y+d*std::sin(yaw),0.}; }
// Free grass, also within the garden (Flat keeps out of it: there nothing may begin by itself).
bool Lawn(const Game& g,double x,double y,double radius,double bend,double& z)
{
    if(!Dry(x,y)) return false;
    z=Surface(x,y); if(z<.6 || std::abs(g.Floor(x,y,z+30.)-z)>.3 || std::abs(z-Terrain(x,y))>.4) return false;
    const Pose far{1.e6,1.e6};
    for(double r=0.;r<=radius+.01;r+=std::max(.8,radius*.5)) for(int k=0;k<(r<.1?1:8);k++) {
        const double a=k*Pi*.25,px=x+r*std::cos(a),py=y+r*std::sin(a),h=g.Floor(px,py,z+1.6); if(std::abs(h-z)>bend || g.Obstructed(px,py,h+.06,.7,3.) || g.crash.Post(far,px,py,h+.06,.7) || (g.paved && g.paved(px,py,h))) return false;
    }
    return !OnWay(g,x,y,radius+.6);
}
void String(Scene& s,const V& a,const V& b) { const double dx=b.x-a.x,dy=b.y-a.y,dz=b.z-a.z,h=std::hypot(dx,dy),n=std::hypot(h,dz); regie::Prop& p=s.Put(regie::Model::Rope,a.x,a.y,a.z,std::atan2(dy,dx),.16); p.pitch=std::atan2(dz,h); p.wide=n/.16; }
double RoomOf(K k,int nth) { switch(k) { case K::Wall: return 3.; case K::Statue: return 2.; case K::Stall: return 2.4; case K::Gate: return 1.; case K::Tree: return 3.4; case K::Book: return .9; default: return regie::thing::tuin::Room(nth); } }
}

const char* Weet::KindName(Kind k) { static const char* const N[]={"muur","beeld","kraam","poort","boom","boekje","tuin"}; static_assert(std::size(N)==size_t(Kind::Count)); return size_t(k)<std::size(N)?N[size_t(k)]:""; }

Weet::Weet()
{
    const auto add=[&](Kind k,int many) { for(int n=0;n<many;n++) { Thing t; t.kind=k; t.nth=n; things.push_back(t); } };
    add(K::Tree,1); add(K::Book,1); add(K::Gate,1); add(K::Toy,int(Regie::Gift::Count)); add(K::Wall,Walls); add(K::Statue,Statues); add(K::Stall,3);
}
bool Weet::Place(const Game& g,const Regie& r,int k)
{
    Thing& q=things[size_t(k)]; if(q.tried) return q.here;
    q.tried=true; const double room=RoomOf(q.kind,q.nth); const bool home=q.kind==K::Tree || q.kind==K::Book || q.kind==K::Toy || q.kind==K::Gate;
    const auto lone=[&](double x,double y,double more) {
        for(const Thing& o:things) if(&o!=&q && o.here && std::hypot(o.x-x,o.y-y)<room+RoomOf(o.kind,o.nth)+more) return false;
        if(r.geheim) for(const auto& o:r.geheim->spots) if(o.here) { if(std::hypot(o.x-x,o.y-y)<room+4.+more) return false; for(const V& w:o.way) if(std::hypot(w.x-x,w.y-y)<room+1.5) return false; }
        return true;
    };
    const auto open=[&](double x,double y,double from,int least) { int n=0; for(int i=0;i<8;i++) { const V b=Ahead(x,y,i*Pi*.25,from),e=Ahead(x,y,i*Pi*.25,from+7.); n+=Walks(g,e.x,e.y,b.x,b.y); } return n>=least; };
    Roll d(uint32_t(k+1)*1201u+77u+uint32_t(q.kind)*31u);
    if(home) {
        // In the garden: from its own corner outwards, as near to the house as there is room, so that he sees it from the door.
        const double corner=q.kind==K::Tree?2.2:q.kind==K::Book?1.2:q.kind==K::Gate?0.:.7+q.nth*2.399963;
        for(int n=0;n<900;n++) {
            const double a=corner+(n%2?1.:-1.)*.09*(n%36),s=(q.kind==K::Gate?40.:24.)+n*.075; const double x=HomeX+1.05*s*std::cos(a),y=HomeY+s*std::sin(a); double z=0.;
            if(x<-797. || x>-631. || std::abs(y-HomeY)>85.) continue;
            if(!Lawn(g,x,y,room,.45,z) || !lone(x,y,q.kind==K::Toy?1.6:.8) || !open(x,y,room+.3,3)) continue;
            q.x=x; q.y=y; q.z=z; q.yaw=std::atan2(HomeY-y,HomeX-x); q.here=true; return true;
        }
        return false;
    }
    const Town& town=Towns[q.kind==K::Stall?(q.nth==0?0:q.nth):q.nth==3 && q.kind==K::Statue?4:q.nth];
    for(int n=0;n<700;n++) {
        // Beside a street or a square, where people come by; later wherever there is room.
        const bool strict=n<380; const double wide=town.far*(n<500?1.:1.5),e=std::sqrt(d.R(town.near*town.near,wide*wide)),a=d.R(0.,2.*Pi),x=town.x+e*std::cos(a),y=town.y+e*std::sin(a); double z=0.;
        if(!Flat(g,x,y,room,.4,z)) continue;
        double to=0.,best=1.e9; for(int i=0;i<16;i++) for(double f:{room+2.,room+5.,room+9.,room+14.}) { const V p=Ahead(x,y,i*Pi/8.,f); double away=0.,pz=0.,along=0.; int which=0; const bool way=(g.paved && g.paved(p.x,p.y,Surface(p.x,p.y))) || (RoadNear(p.x,p.y,3.,away,pz,which,along) && away<CountryRoads()[size_t(which)].half); if(way && f<best) { best=f; to=i*Pi/8.; } }
        if(strict && best>room+14.5) continue;
        if(best>1.e8) to=std::atan2(town.y-y,town.x-x);
        if(OnWay(g,x,y,room+.4) || !lone(x,y,strict?14.:6.) || !open(x,y,room+.4,strict?4:3)) continue;
        const V f0=Ahead(x,y,to,room+.3),f1=Ahead(x,y,to,room+4.5); if(!Walks(g,f1.x,f1.y,f0.x,f0.y)) continue;       // he can come before it
        q.x=x; q.y=y; q.z=z; q.yaw=to; q.here=true; return true;
    }
    return false;
}
bool Weet::Shows(const Regie& r,const Thing& t) const
{
    if(!t.here) return false;
    switch(t.kind) {
    case K::Statue: return statues>>t.nth&1u || deeds>=Deserves[t.nth];
    case K::Stall: return deeds>0;
    case K::Gate: return party>r.clock;
    case K::Book: return r.geheim && r.geheim->Finds()>0;
    case K::Toy: return r.Has(Regie::Gift(t.nth));
    default: return true;
    }
}
double Weet::Size() const { return tree<0.?0.:1.-.86*std::exp(-tree/75.); }
int Weet::Near(const Regie& r,double x,double y,double within) const
{
    int best=-1; double least=within; for(size_t k=0;k<things.size();k++) if(Shows(r,things[k])) { const double d=std::hypot(things[k].x-x,things[k].y-y); if(d<least) { least=d; best=int(k); } } return best;
}

// "deeds.p0-p1-...-p6.statues.tree.x_y_z,...": a field in what the director saves. Whatever is damaged counts as nothing.
std::string Weet::Save() const
{
    char b[96]; std::snprintf(b,sizeof b,"%d.",deeds); std::string s=b;
    for(size_t k=0;k<painted.size();k++) { std::snprintf(b,sizeof b,"%s%d",k?"-":"",painted[k]); s+=b; }
    std::snprintf(b,sizeof b,".%x.%d.",statues,tree<0.?-1:int(std::min(tree,9.e5)*10.)); s+=b;
    for(size_t k=0;k<flags.size();k++) { std::snprintf(b,sizeof b,"%s%d_%d_%d",k?",":"",int(std::lround(flags[k].x)),int(std::lround(flags[k].y)),int(std::lround(flags[k].z*10.))); s+=b; }
    return s;
}
void Weet::Load(const std::string& w)
{
    std::vector<std::string> part(1); for(char c:w) { if(c=='.') part.emplace_back(); else part.back()+=c; } if(part.size()!=5) return;
    const auto whole=[](const std::string& s,int base,long lo,long hi,long& out) { char* e=nullptr; const long v=std::strtol(s.c_str(),&e,base); if(e==s.c_str() || *e || v<lo || v>hi) return false; out=v; return true; };
    long n=0; if(!whole(part[0],10,0,100000,n)) return;
    const int all=int(n); std::array<int,size_t(Walls)> p{}; { size_t k=0; std::string one; for(char c:part[1]+"-") { if(c!='-') { one+=c; continue; } if(k>=p.size() || !whole(one,10,0,all,n)) return; p[k++]=int(n); one.clear(); } if(k!=p.size()) return; }
    long up=0,old=0; if(!whole(part[2],16,0,(1l<<Statues)-1,up) || !whole(part[3],10,-1,9000000,old)) return;
    std::vector<V> f; if(!part[4].empty()) { std::string one; for(char c:part[4]+",") { if(c!=',') { one+=c; continue; } int x=0,y=0,z=0; if(std::sscanf(one.c_str(),"%d_%d_%d",&x,&y,&z)==3 && std::abs(x)<20000 && std::abs(y)<20000 && z>-500 && z<30000 && f.size()<size_t(Tops)) f.push_back({double(x),double(y),z*.1}); one.clear(); } }
    deeds=all; painted=p; statues=unsigned(up); tree=old<0?-1.:old*.1; flags=std::move(f);
}

void Weet::Did(const Regie& r,int what)
{
    // Twice the same within a minute is one deed.
    if(what==last && r.clock<lastAt+60. && r.clock>=lastAt) return;
    last=what; lastAt=r.clock; deeds=std::min(deeds+1,100000); if(tree>=0.) tree+=12.; party=std::max(party,r.clock+600.); fan.due=std::min(fan.due+2,3); changed=true;
}

// ---------------------------------------------------------------- his flag on a top
bool Weet::Top(const Game& g) const
{
    const Pose& p=g.Player(); if(p.z<55. || g.active!=Foot || g.airborne || std::abs(p.speed)>.4 || std::abs(p.z-Terrain(p.x,p.y))>.6) return false;
    for(int i=0;i<12;i++) { const double a=i*Pi/6.; if(Terrain(p.x+9.*std::cos(a),p.y+9.*std::sin(a))>p.z+.5 || Terrain(p.x+26.*std::cos(a),p.y+26.*std::sin(a))>p.z-.6) return false; }
    for(const V& f:flags) if(std::hypot(f.x-p.x,f.y-p.y)<110.) return false;
    return true;
}
bool Weet::Plant(Game& g,Regie& r)
{
    if(!Top(g)) return false;
    const Pose& p=g.Player(); const V at=Ahead(p.x,p.y,p.yaw,1.4); flag={at.x,at.y,Surface(at.x,at.y)}; planted=r.clock; top=false; still=0.;
    if(flags.size()>=size_t(Tops)) flags.erase(flags.begin());
    flags.push_back(flag); changed=true;
    r.Say(Hear::Thud,flag.x,flag.y,flag.z,.7); r.Say(Hear::Fanfare,flag.x,flag.y,flag.z+2.); r.Say(Hear::Confetti,flag.x,flag.y,flag.z+2.5); return true;
}

// ---------------------------------------------------------------- what goes along with him
void Weet::Follow(const Game& g,Regie& r,double dt)
{
    if(dolls>0 && (r.clock>wound || g.space.Busy())) { dolls=0; }
    for(int i=0;i<Most;i++) {
        Trail& t=trail[size_t(i)]; const Body b=Who(g,i); const int want=!b.here?0:i==r.self?dolls:r.parts[size_t(i)].dolls;
        if(want!=t.dolls) {
            for(int j=t.dolls;j<want;j++) { const V p=Ahead(b.x,b.y,b.yaw+Pi*.7,1.6+j*.7); t.at[size_t(j)]={p.x,p.y,Surface(p.x,p.y)}; t.yaw[size_t(j)]=b.yaw; r.Say(Hear::Pop,p.x,p.y,b.z+.4,.8,j); }
            for(int j=want;j<t.dolls;j++) { const V& p=t.at[size_t(j)]; r.Say(j?Hear::Pop:Hear::Goodbye,p.x,p.y,p.z+.4,.8,j); }
            t.dolls=want;
        }
        if(!t.dolls) continue;
        t.sat=b.speed<.3 && !b.rides?t.sat+dt:0.; double px=b.x,py=b.y; const double under=std::max(g.Floor(b.x,b.y,b.z+.6),0.);
        t.hop=!b.rides && b.z>under+.25?1.:std::max(0.,t.hop-dt*2.);
        for(int j=0;j<t.dolls;j++) {
            V& p=t.at[size_t(j)]; double& yaw=t.yaw[size_t(j)]; double dx=px-p.x,dy=py-p.y,d=std::hypot(dx,dy);
            if(b.rides) { p={b.x,b.y,b.z+b.high}; yaw=b.yaw; px=p.x; py=p.y; continue; }
            if(d>28.) { const V q=Ahead(px,py,b.yaw+Pi,1.2); p={q.x,q.y,std::max(g.Floor(q.x,q.y,b.z+1.),0.)}; r.Say(Hear::Pop,p.x,p.y,p.z+.4,.7,j); dx=px-p.x; dy=py-p.y; d=std::hypot(dx,dy); }
            const double gap=j?.85:1.35,v=std::min((d-gap)*3.4,b.speed*1.15+2.6); if(d>gap+.05) { p.x+=dx/d*v*dt; p.y+=dy/d*v*dt; yaw+=std::clamp(Angle(std::atan2(dy,dx)-yaw),-dt*9.,dt*9.); }
            t.go[size_t(j)]=d>gap+.05?std::max(0.,v):0.; const double z=std::max(g.Floor(p.x,p.y,std::max(p.z,b.z)+.8),0.); p.z+=std::clamp(z-p.z,-dt*7.,dt*9.); if(std::abs(z-p.z)>6.) p.z=z;
            px=p.x; py=p.y;
        }
    }
}
// The child that comes running with a balloon after he did something great: in a town, when he walks there and has nothing else to do.
void Weet::Fans(Game& g,Regie& r,double dt)
{
    const Pose me=g.Real(); const bool foot=g.active==Foot && !g.airborne && !g.Swimming(); if(balloons && (r.clock>gave+200. || g.space.Busy())) { balloons=0; }
    Fan& f=fan; const double t=r.clock-f.since;
    if(f.stage==0) {
        if(f.due<=0 || !foot || !r.leads || r.mine.On() || !r.Calm(g)) { f.wait=0.; return; }
        bool town=false; for(const Town& w:Towns) town|=std::hypot(w.x-me.x,w.y-me.y)<w.far+40.; if(!town) return;
        f.wait+=dt; if(f.wait<12.) return;
        f.wait=8.; for(int n=0;n<6;n++) { const double a=(r.look<1.e8?r.look:me.yaw)+(r.Luck()<.5?-1.:1.)*(.4+.4*r.Luck()),e=17.+9.*r.Luck(); const V p=Ahead(me.x,me.y,a,e),near=Ahead(me.x,me.y,a,1.8); if(!Dry(p.x,p.y) || !regie::Walks(g,p.x,p.y,near.x,near.y)) continue; f.x=p.x; f.y=p.y; f.z=g.Floor(p.x,p.y,me.z+1.); f.yaw=a+Pi; f.since=r.clock; f.stage=1; f.due--; r.Say(Hear::Call,p.x,p.y,f.z+1.,1.,0); break; }
        return;
    }
    const double dx=me.x-f.x,dy=me.y-f.y,d=std::hypot(dx,dy);
    const auto walk=[&](double toX,double toY,double v) { const double ex=toX-f.x,ey=toY-f.y,e=std::max(.01,std::hypot(ex,ey)),go=std::min(v*dt,e); const double nx=f.x+ex/e*go,ny=f.y+ey/e*go,z=g.Floor(nx,ny,f.z+.8); f.yaw+=std::clamp(Angle(std::atan2(ey,ex)-f.yaw),-dt*8.,dt*8.); if(!g.Obstructed(nx,ny,z+.06,.3) && std::abs(z-f.z)<.7) { f.x=nx; f.y=ny; f.z=z; return true; } return false; };
    switch(f.stage) {
    case 1: if(d<1.9) { f.stage=2; f.since=r.clock; if(balloons<3) balloons++; gave=r.clock; r.Say(Hear::Giggle,f.x,f.y,f.z+1.,1.,1); r.Say(Hear::Chime,me.x,me.y,me.z+2.,.7,balloons); } else if(!walk(me.x,me.y,4.4) || t>14. || d>45. || !foot) { f.stage=3; f.since=r.clock; } break;
    case 2: f.yaw+=std::clamp(Angle(std::atan2(dy,dx)-f.yaw),-dt*6.,dt*6.); if(t>3.6) { f.stage=3; f.since=r.clock; r.Say(Hear::Goodbye,f.x,f.y,f.z+1.4,.7); } break;
    default: walk(f.x-dx,f.y-dy,3.4); if((t>5. && d>16.) || t>12.) f.stage=0; break;
    }
}

// ---------------------------------------------------------------- the step
void Weet::Step(Game& g,Regie& r,double dt)
{
    // Where the things stand: after the secrets, one after the other.
    if(placed<things.size() && r.geheim && r.geheim->Ready()) { Place(g,r,int(placed)); placed++; }
    if(tree>=0.) { const double was=tree; tree+=dt/60.; if(int(was/10.)!=int(tree/10.)) changed=true; }
    const Pose me=g.Real(); const bool quiet=g.space.Busy() || g.toybox.open || g.Splashing();
    // ---- Awake or asleep, in the same lane as the secrets.
    nap-=dt;
    if(Act& a=r.nook;a.On() && a.what==regie::Story::Thing) {
        const int k=int(a.seed)-1; const double d=r.Nearest(g,a.x,a.y); alone=d>60.?alone+dt:0.;
        bool twice=false; for(int i=0;i<r.self;i++) twice|=r.nooks[size_t(i)].On() && r.nooks[size_t(i)].what==a.what && r.nooks[size_t(i)].seed==a.seed;
        const bool rests=(a.phase==0 || a.phase==thing::After || (a.phase==1 && a.beats==0 && k>=0 && k<int(things.size()) && things[size_t(k)].kind==K::Wall)) && r.Riders(a)==0;
        if(k<0 || k>=int(things.size()) || twice || alone>3.) { r.Ends(a); nap=.5; }
        else if(rests && d>5.) {
            // Only one is awake at a time: the one that he stands nearest to.
            const int n=Near(r,me.x,me.y,12.),s=r.geheim?r.geheim->Near(me.x,me.y,12.):-1; const double dn=n>=0 && n!=k?std::hypot(things[size_t(n)].x-me.x,things[size_t(n)].y-me.y):1.e9,ds=s>=0?std::hypot(r.geheim->spots[size_t(s)].x-me.x,r.geheim->spots[size_t(s)].y-me.y):1.e9;
            if(std::min(dn,ds)+1.5<d) { r.Ends(a); nap=ds<dn?1.5:0.; if(dn<=ds && r.geheim) r.geheim->nap=1.; }
        }
    } else if(!r.nook.On() && nap<=0. && !quiet && r.leads && Ready()) {
        nap=.3; const int k=Near(r,me.x,me.y,26.+.6*std::min(r.pace,30.));
        if(k>=0 && std::abs(me.z-things[size_t(k)].z)<24.) {
            const Thing& q=things[size_t(k)]; const uint32_t seed=uint32_t(k+1); bool taken=false;
            for(int i=0;i<Most;i++) if(i!=r.self) { taken|=r.nooks[size_t(i)].On() && r.nooks[size_t(i)].what==regie::Story::Thing && r.nooks[size_t(i)].seed==seed; if(i<r.self) if(const Body b=Who(g,i);b.here && std::hypot(b.x-q.x,b.y-q.y)<26.) taken=true; }
            if(!taken) {
                Act w; w.what=regie::Story::Thing; r.ids=r.ids%250+1; w.id=r.ids; w.owner=r.self+Most; w.seed=seed; w.x=q.x; w.y=q.y; w.z=q.z; w.yaw=q.yaw; w.began=w.since=r.clock; w.phase=thing::After;
                if(q.kind==K::Wall) { bool hangs=false; for(int p:painted) hangs|=p==deeds; if(deeds>0 && !hangs) w.phase=1; }
                if(q.kind==K::Statue && !(statues>>q.nth&1u)) w.phase=0;
                if(q.kind==K::Tree && tree<0.) w.phase=0;
                if(q.kind==K::Tree) w.v[0]=Size();
                r.nook=w; r.told=0.; for(int i=0;i<Most;i++) r.tapped2[size_t(i)]=r.parts[size_t(i)].taps; alone=0.;
            }
        }
    }
    // ---- On a top: his flag.
    look-=dt; if(look<=0.) { look=.3; top=r.leads && !r.Busy() && Top(g); still=top?still+.3:0.; }
    for(int i=0;i<Most;i++) if(i!=r.self) if(const Regie::Part& p=r.parts[size_t(i)];p.flags!=heard[size_t(i)]) {        // somebody else planted one: it stands here too
        heard[size_t(i)]=p.flags; if(p.flags>0) { bool known=false; for(const V& f:flags) known|=std::hypot(f.x-p.flag.x,f.y-p.flag.y)<30.; if(!known) { if(flags.size()>=size_t(Tops)) flags.erase(flags.begin()); flags.push_back(p.flag); flag=p.flag; planted=r.clock; changed=true; } }
    }
    Follow(g,r,dt); Fans(g,r,dt);
}

void Weet::Draw(const Game& g,Regie& r,Scene& s)
{
    const Pose me=g.Real(); if(g.space.Busy()) return;
    for(int k=0;k<int(things.size());k++) {
        const Thing& q=things[size_t(k)]; if(!q.here || std::abs(q.x-me.x)>200. || std::abs(q.y-me.y)>200.) continue;
        Act* a=nullptr; for(int i=Most;i<2*Most && !a;i++) if(Act* b=r.ActOf(i);b && b->what==regie::Story::Thing && b->seed==uint32_t(k+1)) a=b;
        if(a || Shows(r,q)) thing::Show(g,r,k,a,s);
    }
    // ---- His flags: far away they are what makes a mountain his.
    for(const V& f:flags) {
        const double d=std::hypot(f.x-me.x,f.y-me.y); if(d>1500.) continue;
        const bool fresh=std::hypot(f.x-flag.x,f.y-flag.y)<1. && r.clock<planted+3.; const double up=fresh?Spring((r.clock-planted)/.9):1.,big=1.+std::clamp((d-60.)/400.,0.,1.6);
        { regie::Prop& p=s.Put(regie::Model::TopFlag,f.x,f.y,f.z-2.4*(1.-up),0.,big); if(d<40.) { p.round=.28; p.tall=2.5; } }
        regie::Prop& p=s.Put(regie::Model::TopCloth,f.x,f.y,f.z-2.4*(1.-up),.7+.5*std::sin(r.clock*.04)+.22*std::sin(r.clock*2.3+f.x),big); p.tint=Wears(2,r.self); p.roll=.07*std::sin(r.clock*5.1+f.y);
    }
    // ---- The dolls.
    for(int i=0;i<Most;i++) { const Trail& t=trail[size_t(i)]; if(!t.dolls) continue; const Body b=Who(g,i); if(!b.here || std::hypot(b.x-me.x,b.y-me.y)>120.) continue;
        for(int j=0;j<t.dolls;j++) {
            const V& p=t.at[size_t(j)]; const double go=t.go[size_t(j)],w=r.clock*(6.+std::min(go,6.)*1.4)+j*1.7; double x=p.x,y=p.y,z=p.z,yaw=t.yaw[size_t(j)],lean=0.,size=1.;
            if(b.rides) { z=p.z+.62*j; x+=.05*j*std::sin(r.clock*4.); y+=.05*j*std::cos(r.clock*3.3); lean=.10*(j+1)*std::sin(r.clock*4.-j*.6); }                     // a tower on the roof
            else if(go>.15) { lean=.22*std::sin(w); z+=.07*std::abs(std::sin(w)); }
            else if(t.sat>3.) { const double u=std::fmod(r.clock*.5+j*.21,4.); yaw+=u<1.?2.*Pi*Soft(u):0.; z+=.16*std::abs(std::sin(r.clock*7.+j)); if(j==t.dolls-1 && u>2.6) lean=1.45*Soft((u-2.6)/.25)*(1.-Soft((u-3.5)/.3)); }
            if(t.hop>0. && !b.rides) z+=.8*t.hop*std::abs(std::sin(r.clock*8.+j*.6));
            thing::Doll(s,x,y,z,yaw,size,i,r.clock*(go>.15?9.:4.),lean);
        }
    }
    // ---- The balloons on strings to his hand.
    for(int i=0;i<Most;i++) { const int n=i==r.self?balloons:r.parts[size_t(i)].balloons; if(!n) continue; const Body b=Who(g,i); if(!b.here || b.swims) continue;
        constexpr uint32_t Tint[3]={0xff4a5au,0xffd23au,0x3aa8ffu}; const double back=std::min(1.3,b.speed*.06),hx=b.x+.28*std::sin(b.yaw),hy=b.y-.28*std::cos(b.yaw),hz=b.z+(b.rides?b.high-.1:.85);
        for(int j=0;j<n;j++) { const double a=j*2.1+.3*std::sin(r.clock*.9+j),x=hx+.38*std::cos(a)-back*std::cos(b.yaw)*1.5,y=hy+.38*std::sin(a)-back*std::sin(b.yaw)*1.5,z=hz+1.75-.5*back+.09*std::sin(r.clock*1.7+j*2.); regie::Prop& p=s.Put(regie::Model::Balloon,x,y,z,a,.42); p.tint=Tint[j]; String(s,{hx,hy,hz},{x,y,z-.02}); }
    }
    // ---- The child that brings it.
    if(fan.stage) {
        Actor& c=s.Who(Role::Child,390,fan.x,fan.y,fan.z,fan.yaw,fan.stage==2?(r.clock-fan.since<2.?Act_::Hop:Act_::Wave):Act_::Walk); (void)c;
        if(fan.stage==1) { const double x=fan.x+.2*std::cos(fan.yaw+1.5),y=fan.y+.2*std::sin(fan.yaw+1.5); regie::Prop& p=s.Put(regie::Model::Balloon,x-.35*std::cos(fan.yaw),y-.35*std::sin(fan.yaw),fan.z+2.3,0.,.42); p.tint=balloons==0?0xff4a5au:balloons==1?0xffd23au:0x3aa8ffu; String(s,{x,y,fan.z+.9},{p.x,p.y,p.z}); }
    }
}
}
