#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island
{
namespace speel
{
constexpr double Tau=6.283185307179586;
double Clamp(double v,double a,double b) { return std::min(b,std::max(a,v)); }
double Turned(double a) { while(a>Tau*.5) a-=Tau; while(a<-Tau*.5) a+=Tau; return a; }
constexpr double Half=Speel::Side*Speel::Tile*.5;
int TileAt(double x,double y)
{
    const int i=int(std::floor((x-Speel::FloorX+Half)/Speel::Tile)),j=int(std::floor((y-Speel::FloorY+Half)/Speel::Tile));
    return i<0 || j<0 || i>=Speel::Side || j>=Speel::Side?-1:j*Speel::Side+i;
}
}
using namespace speel;

// ---- The floor of light

void Speel::Friends(const std::vector<std::array<double,4>>& others)
{
    for(size_t i=1;i<walkers.size();i++) if(i>others.size()) walkers[i].who=-1;
    for(size_t i=0;i<others.size() && i+1<walkers.size();i++) {
        Walker& w=walkers[i+1]; const auto& o=others[i];
        if(std::fabs(o[3]-Ground)>.35 || TileAt(o[1],o[2])<0) { w.who=-1; w.tile=-1; continue; }
        if(w.who!=int(o[0])) w.tile=-1;
        w.who=int(o[0]); w.x=o[1]; w.y=o[2];
    }
}

void Speel::Hatch(int i)
{
    // Out of a corner, as far as possible from whoever stands there; every next one is another animal.
    Fish& f=fish[size_t(i)]; const int was=f.sort; const double seen=f.phase;
    f=Fish{}; f.on=true; f.phase=seen;
    f.sort=catches+i<2?0:(was+1+int(Rand()*3.))%Sorts;
    double best=-1.;
    for(int k=0;k<8;k++) {
        const double a=Rand()*Tau,x=FloorX+std::cos(a)*Half*.8,y=FloorY+std::sin(a)*Half*.8; double near=99.;
        for(const Walker& w:walkers) if(w.who>=0) near=std::min(near,std::hypot(w.x-x,w.y-y));
        for(const Fish& o:fish) if(&o!=&f && o.on) near=std::min(near,.6*std::hypot(o.x-x,o.y-y));
        if(near>best) { best=near; f.x=x; f.y=y; }
    }
    f.way=std::atan2(FloorY-f.y,FloorX-f.x);
}

void Speel::Swim(Fish& f,double dt)
{
    f.born+=dt; f.phase+=dt*(2.+2.5*std::hypot(f.vx,f.vy));
    if(f.gone>=0.) { f.gone+=dt; if(f.gone>.5) f.on=false; return; }
    double dx=0.,dy=0.,near=99.;
    for(const Walker& w:walkers) if(w.who>=0) { const double d=std::hypot(f.x-w.x,f.y-w.y); if(d<near) { near=d; dx=(f.x-w.x)/(d+.01); dy=(f.y-w.y)/(d+.01); } }
    f.chased=near<2.4?f.chased+dt:std::max(0.,f.chased-dt*.4);
    // It teases: away from his feet, along the edge, and after a few seconds it gets tired and lets itself be caught.
    const double tired=Clamp(1.-(f.chased-2.2)/4.5,.10,1.)*(1.+.22*std::min(rounds,3)),fast[]={2.5,2.1,1.5,0.,1.0},swim[]={1.0,.8,.5,0.,.5};
    double wx=std::cos(f.way)*swim[f.sort],wy=std::sin(f.way)*swim[f.sort];
    f.way+=dt*(1.3*std::sin(f.born*1.7+f.phase*.13)+.5*std::sin(f.born*.61));
    if(near<2.4 && f.sort!=3) {
        const double k=(1.-near/2.4)*fast[f.sort]*tired*1.6; double ax=dx,ay=dy;
        if(f.sort==1) { ax=.35*dx-.94*dy; ay=.35*dy+.94*dx; }                       // a crab goes sideways
        wx=wx*(1.-k*.4)+ax*k; wy=wy*(1.-k*.4)+ay*k;
    }
    if(f.sort==2) { f.wait-=dt; if(f.wait<0.) { f.wait=1.1+.7*tired; const double k=4.6*(.35+.65*tired),a=near<2.6?std::atan2(dy,dx)+.7*(Rand()-.5):f.way; f.vx=std::cos(a)*k; f.vy=std::sin(a)*k; } }
    if(f.sort==3) {                                                                 // the star hops to another tile
        f.wait-=dt; f.vx=f.vy=0.;
        if(f.wait<0.) { f.wait=1.25+.25*f.taps; f.taps++; const int t=int(Rand()*Tiles)%Tiles; f.x=FloorX-Half+(t%Side+.5)*Tile; f.y=FloorY-Half+(t/Side+.5)*Tile; f.phase=0.; }
        return;
    }
    // The edge pushes it back; in a corner it slips past him.
    const double ex=f.x-FloorX,ey=f.y-FloorY,edge=Half-.34;
    if(std::fabs(ex)>edge-.5) wx-=(ex>0.?1.:-1.)*(std::fabs(ex)-edge+.5)*5.;
    if(std::fabs(ey)>edge-.5) wy-=(ey>0.?1.:-1.)*(std::fabs(ey)-edge+.5)*5.;
    const double sharp=1.-std::exp(-dt*(f.sort==2?1.7:6.5));
    f.vx+=(wx-f.vx)*sharp; f.vy+=(wy-f.vy)*sharp;
    f.x=Clamp(f.x+f.vx*dt,FloorX-edge,FloorX+edge); f.y=Clamp(f.y+f.vy*dt,FloorY-edge,FloorY+edge);
    if(std::hypot(f.vx,f.vy)>.25 && f.sort!=1) f.way+=Turned(std::atan2(f.vy,f.vx)-f.way)*(1.-std::exp(-dt*9.));
}

void Speel::Got(int i,int who)
{
    Fish& f=fish[size_t(i)];
    if(!f.on || f.gone>=0.) return;
    lastX=f.x; lastY=f.y; lastBy=who;
    Ring* free=&rings[0]; for(Ring& r:rings) if(r.age<0. || r.age>free->age) free=&r;
    *free={f.x,f.y,0.,(catches+i)%Shades};
    if(f.sort==4 && f.taps<2) {                                                     // the turtle first turns round, giggling, and runs on
        ++giggles; ++f.taps; f.chased=0.; f.way=Turned(f.way+Tau*.5); f.vx=std::cos(f.way)*3.4; f.vy=std::sin(f.way)*3.4; f.wait=.45;
        return;
    }
    f.gone=0.; ++caught; ++catches;
    if(caught>=Goal) { caught=0; ++rounds; ++parties; party=9.; for(Fish& o:fish) if(o.on && o.gone<0.) o.gone=0.; }
}

int Speel::Mix() const { return caught|(rounds&15)<<4|(fish[0].on && fish[0].gone<0.?fish[0].sort+1:0)<<8|(fish[1].on && fish[1].gone<0.?fish[1].sort+1:0)<<12|(catches&255)<<16; }

void Speel::Follow(double his,int mix,double x0,double y0,double vx0,double vy0,double x1,double y1)
{
    // Whoever has been on the floor longest knows where they swim; the other floors only correct their own.
    const int count=mix>>16&255;
    const int ahead=((count-catches)%256+256)%256;
    if(ahead>0 && ahead<100) {                                                      // he caught one that still swims here
        if(ahead==1) { int one=-1; for(int i=0;i<2;i++) if(fish[size_t(i)].on && fish[size_t(i)].gone<0. && (one<0 || std::hypot(fish[size_t(i)].x-x0,fish[size_t(i)].y-y0)<std::hypot(fish[size_t(one)].x-x0,fish[size_t(one)].y-y0))) one=i;
            if(one>=0) { Fish& f=fish[size_t(one)]; f.taps=9; Got(one,1); } }
        catches+=((count-catches)%256+256)%256; caught=std::min(mix&15,Goal-1);
        if((rounds&15)!=(mix>>4&15)) { rounds+=(((mix>>4&15)-rounds)%16+16)%16; if(party<=0.) { ++parties; party=9.; } }
    }
    if(his<=since && since>.3) return;
    followed=0.;
    if(!std::isfinite(x0+y0+vx0+vy0+x1+y1)) return;
    const double px[2]={x0,x1},py[2]={y0,y1},vx[2]={vx0,0.},vy[2]={vy0,0.};
    for(int i=0;i<2;i++) {
        const int sort=(mix>>(8+4*i)&15)-1; Fish& f=fish[size_t(i)];
        if(sort<0 || sort>=Sorts) { if(f.on && f.gone<0. && f.born>1.) f.on=false; continue; }
        const double x=Clamp(px[i],FloorX-Half,FloorX+Half),y=Clamp(py[i],FloorY-Half,FloorY+Half);
        if(!f.on || f.gone>=0. || f.sort!=sort) { f=Fish{}; f.on=true; f.sort=sort; f.x=x; f.y=y; f.wait=1.; }
        const double off=std::hypot(f.x-x,f.y-y),k=off>1.6 || sort==3?1.:.35;
        f.x+=(x-f.x)*k; f.y+=(y-f.y)*k; if(!i) { f.vx+=(vx[i]-f.vx)*.5; f.vy+=(vy[i]-f.vy)*.5; }
    }
}

void Speel::Around(Game& g,double dt)
{
    // ---- Who is on it?
    for(int m=0;m<Machines;m++) if(claws[size_t(m)].dice==1u) Fill(m);
    const Pose& me=g.fleet[Foot]; Walker& he=walkers[0];
    const double mx=me.x-LinerX,my=me.y-LinerY;
    const bool here=g.active==Foot && g.riding<0 && std::fabs(me.z-Ground)<.35 && TileAt(mx,my)>=0;
    he.x=mx; he.y=my; if(!here) { he.who=-1; he.tile=-1; } else he.who=0;
    since=here?since+dt:0.; followed+=dt;
    bool any=false; for(const Walker& w:walkers) any=any || w.who>=0;
    quiet=any?0.:quiet+dt;
    for(double& v:glow) v=std::max(0.,v-dt*1.5);
    for(Ring& r:rings) if(r.age>=0. && (r.age+=dt)>1.6) r.age=-1.;
    strip+=dt;
    for(int m=0;m<Machines;m++) if(m!=machine) { Claw& c=claws[size_t(m)]; if(c.phase!=Free || std::fabs(c.sway)+std::fabs(c.swayV)>.002) Machine(m,0.,0.,false,dt); }
    if(quiet>20.) { if(quiet<21.) { caught=0; for(Fish& f:fish) f.on=false; } return; }
    // ---- Their feet light the tiles, each step a note.
    for(Walker& w:walkers) if(w.who>=0) {
        const int t=TileAt(w.x,w.y);
        if(t>=0) { if(t!=w.tile) { shade[size_t(t)]=(t%Side+t/Side+steps)%Shades; if(&w==&he) { ++steps; lastTile=t; } } glow[size_t(t)]=1.; }
        w.tile=t;
    }
    if(party>0.) {                                                                  // the whole floor dances, and then it begins again
        party-=dt;
        for(int t=0;t<Tiles;t++) {
            const double x=t%Side-2.5,y=t/Side-2.5,r=std::hypot(x,y),turn=std::atan2(y,x);
            const int way=(rounds+int((9.-party)/3.))%3;
            const double k=way==0?std::sin(r*1.9-party*-7.):way==1?std::sin(turn*2.+party*6.):std::sin(x*1.3+y*.9+party*7.);
            if(k>.1) { glow[size_t(t)]=std::max(glow[size_t(t)],.35+.65*k); shade[size_t(t)]=(int(r*1.4+(9.-party)*3.)+t%2)%Shades; }
        }
    }
    else if(any) {
        const int want=rounds?2:1;                                                  // after the first party two at a time
        int swims=0; for(const Fish& f:fish) swims+=f.on && f.gone<0.;
        note+=dt;
        if(swims<want && note>.55) { for(int i=0;i<2;i++) if(!fish[size_t(i)].on) { Hatch(i); note=0.; break; } }
    }
    for(int i=0;i<2;i++) {
        Fish& f=fish[size_t(i)];
        if(!f.on) continue;
        Swim(f,dt);
        if(!f.on || f.gone>=0. || f.born<.35) continue;
        if(f.sort==4 && f.wait>0.) { f.wait-=dt; continue; }
        // Only his own feet catch here; what a friend catches comes from his own game. A dog may catch as well.
        if(here && std::hypot(f.x-mx,f.y-my)<.62) { Got(i,0); tell=true; }
        else for(size_t k=1;k<walkers.size();k++) if(walkers[k].who>=90 && std::hypot(f.x-walkers[k].x,f.y-walkers[k].y)<.42) { Got(i,walkers[k].who); tell=true; break; }
    }
}

// ---- The claw

void Speel::Fill(int m)
{
    Claw& c=claws[size_t(m)]; c.dice=unsigned(m)*977u+31u+unsigned(plays[m])*13u;
    for(int i=0;i<InBox;i++) {
        Toy& t=c.toys[size_t(i)]; t=Toy{};
        t.kind=(i+m*3)%Toys; t.u=-.38+.38*(i%3)+.05*(Rand(c)-.5); t.v=-.27+.27*(i/3)+.04*(Rand(c)-.5); t.up=.02*(i%2); t.turn=Rand(c)*Tau; t.tip=.5*(Rand(c)-.5);
    }
}

void Speel::Machine(int m,double du,double dv,bool drop,double dt)
{
    Claw& c=claws[size_t(m)]; c.t+=dt;
    const auto go=[&](double u,double v,double fast) { const double d=std::hypot(u-c.u,v-c.v),k=std::min(d,fast*dt); if(d>1.e-6) { c.u+=(u-c.u)/d*k; c.v+=(v-c.v)/d*k; } return d<.01; };
    const auto next=[&](int p) { c.phase=p; c.t=0.; };
    const double wasU=c.vu;
    if(c.phase==Free) {
        const double sharp=1.-std::exp(-dt*9.);
        c.vu+=(du*.62-c.vu)*sharp; c.vv+=(dv*.50-c.vv)*sharp;
        c.u=Clamp(c.u+c.vu*dt,-HalfW+.08,HalfW-.08); c.v=Clamp(c.v+c.vv*dt,-HalfD+.08,HalfD-.08);
        c.open=std::min(1.,c.open+dt*3.);
        if(drop) { ++drops; ++plays[m]; next(Down); }
    }
    else c.vu=c.vv=0.;
    // It swings on its cable.
    c.swayV+=(-c.sway*46.-c.swayV*2.2-(c.vu-wasU)/std::max(dt,1.e-4)*.9)*dt; c.sway=Clamp(c.sway+c.swayV*dt,-.35,.35);
    const double floor=Heap+.20;
    if(c.phase==Down) {
        // While it comes down it slides towards the nearest one: whoever nearly aims right has it.
        int best=-1; double near=.26;
        for(int i=0;i<InBox;i++) { const double d=std::hypot(c.toys[size_t(i)].u-c.u,c.toys[size_t(i)].v-c.v); if(d<near) { near=d; best=i; } }
        c.has=best; if(best>=0) go(c.toys[size_t(best)].u,c.toys[size_t(best)].v,.30);
        c.h=std::max(floor,c.h-dt*.95);
        if(c.h<=floor) next(Close);
    }
    else if(c.phase==Close) {
        c.open=std::max(0.,c.open-dt*3.4);
        if(c.t>.42) {
            if(c.has>=0) { ++grabs; c.toys[size_t(c.has)].held=true; }
            else { ++misses; for(Toy& t:c.toys) { t.vup=.9+.8*Rand(c); t.turn+=Rand(c)-.5; } }          // they all jump: nearly!
            next(Up);
        }
    }
    else if(c.phase==Up) {
        c.h=std::min(Rail,c.h+dt*.85);
        // Once in a while it slips and tumbles back, a little nearer to the front. The next one holds.
        if(c.has>=0 && plays[m]%5==3 && c.h>Heap+.62) { Toy& t=c.toys[size_t(c.has)]; t.held=false; t.up=c.h-Heap-.30; t.vup=.4; t.v+=(-.1-t.v)*.5; c.has=-1; ++slips; c.open=.7; }
        if(c.h>=Rail) next(c.has>=0?Carry:Free);
    }
    else if(c.phase==Carry) { if(go(-HalfW+.06,-HalfD+.06,.75) && c.t>.3) next(Drop); }                 // the hole is at his left, in front
    else if(c.phase==Drop) {
        c.open=std::min(1.,c.open+dt*5.);
        if(c.has>=0 && c.t>.16) { Toy& t=c.toys[size_t(c.has)]; if(t.held) { t.held=false; t.up=c.h-Heap-.30; t.vup=0.; } }
        if(c.t>.75) {
            const int kind=c.has>=0?c.toys[size_t(c.has)].kind:0;
            ++wins; if(m==machine) { prize=kind; won=0.; if(!(have>>kind&1u)) { have|=1u<<kind; ++fresh; } }
            // Another one drops out of the roof in its place, one he has not got yet if there is one.
            if(c.has>=0) { Toy& t=c.toys[size_t(c.has)]; int k=int(Rand(c)*Toys)%Toys; for(int i=0;i<Toys;i++,k=(k+1)%Toys) { bool in=(have>>k&1u)!=0u; for(const Toy& o:c.toys) in=in || (&o!=&t && o.kind==k); if(!in) break; }
                t=Toy{}; t.kind=k; t.u=.30*(Rand(c)-.5)+.08; t.v=.30*(Rand(c)-.5)+.08; t.up=.95; t.turn=Rand(c)*Tau; t.tip=.5*(Rand(c)-.5); }
            c.has=-1; next(Out);
        }
    }
    else if(c.phase==Out && c.t>1.1) next(Free);
    for(Toy& t:c.toys) {
        if(t.held) { t.u=c.u; t.v=c.v; t.up=c.h-Heap-.30; t.vup=0.; continue; }
        // They fall, bounce softly, and move over for each other. Down the hole goes only the one that was let go there.
        const bool hole=c.phase==Drop && &t==(c.has>=0?&c.toys[size_t(c.has)]:nullptr);
        t.vup-=7.*dt; t.up+=t.vup*dt;
        if(!hole && t.up<0.) { t.up=0.; t.vup=t.vup<-.5?-t.vup*.42:0.; }
        for(Toy& o:c.toys) if(&o!=&t && !o.held && !hole) { const double x=t.u-o.u,y=t.v-o.v,d=std::hypot(x,y); if(d<.22 && d>1.e-4) { const double k=(.22-d)*.5*std::min(1.,dt*8.); t.u+=x/d*k; t.v+=y/d*k; } }
        if(!hole) { t.u=Clamp(t.u,-HalfW+.11,HalfW-.11); t.v=Clamp(t.v,-HalfD+.11,HalfD-.11); const double hx=t.u+HalfW,hy=t.v+HalfD; if(hx<.30 && hy<.30) { t.u+=dt*.6; t.v+=dt*.4; } }
    }
}

void Speel::Far(int m,double u,double v)
{
    if(m<0 || m>=Machines || m==machine || !std::isfinite(u+v)) return;
    Claw& c=claws[size_t(m)];
    if(c.phase!=Free) return;
    c.u=Clamp(u,-HalfW,HalfW); c.v=Clamp(v,-HalfD,HalfD); c.phase=Down; c.t=0.; ++plays[m];
}

// ---- He himself

bool Speel::Begin(Game& g,const char* nook,double y)
{
    const Pose& me=g.fleet[Foot];
    if(!std::strcmp(nook,"grijper")) {
        machine=std::fabs(y-LinerY-BoxY(0))<std::fabs(y-LinerY-BoxY(1))?0:1; at=0.; won=-1.; prize=-1; use=jump=false;
        g.hoistFrom=me; g.hoistTo=Pose{}; g.hoistTo.x=LinerX+StandX; g.hoistTo.y=LinerY+BoxY(machine)+Beside; g.hoistTo.z=Ground; g.hoistTo.yaw=Tau*.5; g.hoist=g.hoistTime=.35; g.hoistArc=.1;
        return true;
    }
    if(!std::strcmp(nook,"fotohokje")) {
        booth=0.; flash=beeps=0; use=jump=false;
        g.hoistFrom=me; g.hoistTo=Pose{}; g.hoistTo.x=LinerX+BoothX; g.hoistTo.y=LinerY+BoothY; g.hoistTo.z=Ground; g.hoistTo.yaw=0.; g.hoist=g.hoistTime=.45; g.hoistArc=.12;
        return true;
    }
    return false;
}

void Speel::Keys(Game& g,Control& c)
{
    if(!On()) return;
    if(g.active!=Foot || g.riding>=0 || g.swim) { machine=-1; booth=-1.; return; }
    use=use || c.use; jump=jump || c.jump;
    c.use=c.jump=c.boost=c.build=false;
}

void Speel::Stop(Game& g)
{
    if(!On()) return;
    machine=-1; booth=-1.; use=jump=false; won=-1.;
    g.fleet[Foot].speed=g.fleet[Foot].vz=0.; g.motion.gait=0.;
}

bool Speel::Step(Game& g,const Control& c,double dt)
{
    if(!On()) return false;
    if(g.active!=Foot || g.riding>=0 || g.swim) { machine=-1; booth=-1.; return false; }
    Pose& me=g.fleet[Foot]; at+=dt;
    const double go=Clamp(c.go-c.brake+c.up,-1.,1.),side=Clamp(c.steer,-1.,1.);
    double x=0.,y=0.,yaw=0.;
    if(machine>=0) {
        const int m=machine; Claw& claw=claws[size_t(m)];
        const bool drop=jump && claw.phase==Free;
        if(use && at>.4 && (claw.phase==Free || claw.phase==Out)) { Stop(g); return true; }
        if(jump && claw.phase!=Free) jump=false;
        if((std::fabs(side)>.2 || std::fabs(go)>.2) && claw.phase==Free) ++moves;
        Machine(m,side,go,drop,dt); jump=false; if(claw.phase==Free || claw.phase==Out) { if(at<=.4) use=false; }
        if(won>=0. && (won+=dt)>2.6) won=-1.;
        x=StandX; y=BoxY(m)+Beside; yaw=Tau*.5+.32;
        // Before the glass, a little above his head, so that he sees the claw and the whole heap. When something came out, he turns round with it.
        if(won>=0.) yaw+=2.5*Clamp(won*4.,0.,1.)*Clamp((2.6-won)*4.,0.,1.);
        g.framing.hold=true; g.framing.x=LinerX+(won>=0.?StandX-.2:BoxX+.35); g.framing.y=LinerY+BoxY(m)+(won>=0.?Beside*.8:.10); g.framing.z=Ground+(won>=0.?1.05:1.42); g.framing.yaw=Tau*.5; g.framing.tilt=won>=0.?.10:.17; g.framing.away=won>=0.?2.9:2.75;
    }
    else {
        booth+=dt; x=BoothX; y=BoothY;
        while(flash<4 && booth>=Flashes[flash]) ++flash;
        beeps=int(Clamp(booth/Flashes[0]*3.,0.,3.));
        if(booth>6.6 || (use && booth>.6)) { if(flash>=4) { ++strips; strip=0.; } Stop(g); return true; }
        use=jump=false;
        g.framing.hold=true; g.framing.x=LinerX+BoothX; g.framing.y=LinerY+BoothY+.12; g.framing.z=LensZ; g.framing.yaw=Tau*.5; g.framing.tilt=.02; g.framing.away=LensX-BoothX;
    }
    const double k=1.-std::exp(-dt*14.);
    me.x+=(LinerX+x-me.x)*k; me.y+=(LinerY+y-me.y)*k; me.z=Ground; me.yaw=Turned(me.yaw+Turned(yaw-me.yaw)*(1.-std::exp(-dt*11.)));
    me.speed=me.vz=me.pitch=me.bank=0.; g.airborne=false; g.airTime=0.; g.motion.gait=g.motion.squat=g.motion.landing=0.;
    return true;
}
}
