// What the dinosaurs do: see IslandDino.h. No engine types.
#include "IslandSim.h"
#include "IslandDino.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace dinos
{
using dino::V3;
using dino::Breed;
constexpr double Pi=3.14159265358979;
double Turned(double a) { while(a>Pi) a-=2.*Pi; while(a<-Pi) a+=2.*Pi; return a; }
constexpr double StrokeLong=3.2;        // seconds of stroking
constexpr double TurnRound=1.1;          // so long he takes to turn round before he slides
double Soft(double x) { x=std::clamp(x,0.,1.); return x*x*(3.-2.*x); }
double Toward(double a,double b,double most) { return a+std::clamp(b-a,-most,most); }
double Go(double a,double b,double rate,double dt) { return a+(b-a)*(1.-std::exp(-rate*dt)); }
// How long it is before and behind its middle, and half its width; how it walks, runs, turns (radians a second) and gets going.
struct Kin { double front,rear,half,walk,run,turn,push,reach; };
constexpr Kin Kins[dino::BreedCount]={
    {2.4,-3.2,1.0,1.9,4.2,.62,1.3,46.},        // rex
    {2.9,-2.9,.95,1.5,9.8,.85,3.4,22.},        // triceratops
    {2.9,-3.0,.80,1.0,2.6,.50,.8,22.},         // stegosaurus
    {3.4,-6.5,1.8,1.5,2.4,.25,.45,52.},        // long-neck
    {.35,-.60,.16,1.5,13.,4.6,11.,26.},        // the small ones
    {0.,0.,0.,0.,0.,0.,0.,90.},                // pterosaurs
    {.30,-.25,.10,.9,7.2,5.,8.,18.},           // baby
};
const Kin& Of(const Dinos::Beast& b) { return Kins[size_t(b.breed)]; }
// Where the mouth is when it grazes and when it sleeps, in its own space.
struct Mouths { V3 eats,sleeps; };
constexpr Mouths Meals[dino::BreedCount]={
    {{0.,-4.2,.6},{.7,-3.9,.42}}, {{.1,-2.45,.16},{.3,-2.5,.26}}, {{.1,-2.6,.14},{.3,-2.6,.20}}, {{1.0,-6.8,.4},{3.0,-5.9,.55}}, {{0.,-.46,.04},{.12,-.46,.09}}, {{0.,-2.,2.4},{0.,-2.,2.4}}, {{0.,-.33,.03},{.04,-.33,.05}} };
bool Small(Breed b) { return b==Breed::Klein || b==Breed::Baby; }
}
using namespace dinos;

// The trees the long-necks eat from stand round their meadow (IslandDino.inl plants them there).
namespace dino
{
const std::array<Leaves,5>& Trees()
{
    static const std::array<Leaves,5> all{{{X+Valley.x-31.,Y+Valley.y-6.,10.6},{X+Valley.x-10.,Y+Valley.y+27.,11.4},{X+Valley.x+30.,Y+Valley.y+12.,10.2},{X+Valley.x+24.,Y+Valley.y-24.,11.0},{X+Valley.x-20.,Y+Valley.y-29.,9.6}}};
    return all;
}
}

double Dinos::Land(double x,double y) const { double h=0.; return dino::Isle(x,y,h)?h:-9.; }
dino::At Dinos::Nest(int i) const { static constexpr double A[3]={.4,2.5,4.6}; return {dino::Nest.x+.42*std::cos(A[i%3]),dino::Nest.y+.42*std::sin(A[i%3])}; }

void Dinos::Unpack(const std::string& s)
{
    const size_t cut=s.find(',');
    hatched=std::clamp(std::atoi(s.c_str()),0,(1<<Babies)-1);
    fed=cut==std::string::npos?0:std::clamp(std::atoi(s.c_str()+cut+1),0,99999);
    awake=false;
}

void Dinos::Settle(double)
{
    const auto put=[&](int i,Breed breed,double scale,double x,double y,double range,double yaw) {
        Beast& b=all[size_t(i)]; const double luck=Rand();
        if(b.body.breed!=breed || b.body.high<=1.e-6 || i!=Rex || !b.body.feet) b.body.Make(breed);
        b.breed=breed; b.scale=scale; b.hx=dino::X+x; b.hy=dino::Y+y; b.range=range; b.x=b.hx; b.y=b.hy; b.z=Land(b.x,b.y); b.yaw=yaw; b.luck=luck;
        b.speed=b.spin=b.vz=b.pitch=b.bank=0.; b.what=Do::Stand; b.clock=0.; b.wait=1.+4.*luck; b.call=6.+20.*luck; b.met=0.; b.going=false; b.notice=0.; b.stroke=0.; b.feel={}; b.at={}; b.stuck=b.tired=0.;
        b.body.Forget();
    };
    using namespace dino;
    put(Rex,Breed::Rex,1.,dino::RexField.x+4.,dino::RexField.y-2.,20.,-.4);
    put(Tric,Breed::Tric,1.,dino::Horns.x-8.,dino::Horns.y+4.,22.,2.6); put(Tric+1,Breed::Tric,.94,dino::Horns.x+11.,dino::Horns.y-6.,22.,.7);
    put(Stego,Breed::Stego,1.,dino::Plates.x+4.,dino::Plates.y-3.,20.,1.2); put(Stego+1,Breed::Stego,.52,dino::Plates.x-5.,dino::Plates.y+6.,20.,.2);
    put(Lang,Breed::Lang,1.,dino::Valley.x-4.,dino::Valley.y-2.,20.,-1.1); put(Lang+1,Breed::Lang,.46,dino::Valley.x+12.,dino::Valley.y+7.,22.,-.6);
    for(int i=0;i<Kleins;i++) { const double a=i*2.4; put(Klein+i,Breed::Klein,1.12+.05*(i%4),Troop.x+(1.8+1.1*i)*std::cos(a),Troop.y+(1.8+1.1*i)*std::sin(a),16.,a*1.7); }
    for(int i=0;i<Pteros;i++) { const double a=i*1.26; put(Ptero+i,Breed::Ptero,1.-.06*i,20.+(95.+16.*i)*std::cos(a),96.+(95.+16.*i)*std::sin(a),0.,a+Pi*.5); Beast& b=all[size_t(Ptero+i)]; b.z=58.+8.*i; b.what=Do::Fly; b.speed=13.; b.tired=a; }
    for(int i=0;i<Babies;i++) { const At n=Nest(i); put(Baby+i,Breed::Baby,1.-.05*i,n.x,n.y,6.,i*2.); Beast& b=all[size_t(Baby+i)]; b.what=hatched>>i&1?Do::Home:Do::Egg; if(b.what==Do::Home) { b.x=b.hx+(1.9+.3*i)*std::cos(1.+i); b.y=b.hy+(1.9+.3*i)*std::sin(1.+i); b.z=Land(b.x,b.y); } }
    trail.clear(); trailAt=0; metRex=false; melon.flies=false; juice=0.; warm=0.; hatching=-1; crack=0.; raceOver=0.; gate=0.; visit=0.; greet=-1.; blobs.clear();
    awake=true;
}

namespace dinos
{
double Beside(const Kin& k,double scale,double bx,double by,double yaw,double x,double y)
{
    const double c=std::cos(yaw),s=std::sin(yaw),dx=x-bx,dy=y-by,a=std::clamp(dx*c+dy*s,k.rear*scale,k.front*scale);
    return std::hypot(dx-a*c,dy-a*s)-k.half*scale;
}
}
double Dinos::Gap(const Beast& b,double x,double y) const { return Beside(Of(b),b.scale,b.x,b.y,b.yaw,x,y); }

// May it stand there, turned like that? It never walks into him, his dog, his car, a brother, the water, a hill or the way of the jeep.
bool Dinos::Free(const Game& g,const Beast& b,double x,double y,double yaw) const
{
    const Kin& k=Of(b); const bool small=Small(b.breed); const double s=b.scale,c=std::cos(yaw),n=std::sin(yaw);
    const double h=Land(x,y), here=Land(b.x,b.y);
    if(h<(small?-.34:.35) && h<here) return false;
    const double f=Land(x+c*k.front*s,y+n*k.front*s),r=Land(x+c*k.rear*s,y+n*k.rear*s);
    if(std::min(f,r)<(small?-.36:.2) && std::min(f,r)<here-.05) return false;
    if(std::abs(f-r)>(small?1.3:.55)*(k.front-k.rear)*s+.05) return false;
    if(!small) { const double keep=k.half*s+3.6, off=dino::TrackOff(x,y); if(off<keep && off<dino::TrackOff(b.x,b.y)) return false; }
    const auto clear=[&](double px,double py,double room) { const double gap=Beside(k,s,x,y,yaw,px,py); return gap>room || gap>=Gap(b,px,py)-1.e-9; };
    if(!clear(him.x,him.y,him.size+(small?.45:him.foot?.9:1.4)) || (!small && Gap(b,him.x,him.y)<him.size+.1)) return false;
    if(g.pet.met && !clear(g.pet.x,g.pet.y,small?.3:.7)) return false;
    if(!small) for(const Beast& o:all) {
        if(&o==&b || Small(o.breed) || o.breed==Breed::Ptero) continue;
        const Kin& q=Of(o); if(std::hypot(o.x-x,o.y-y)>(k.front+q.front-k.rear-q.rear)) continue;
        for(double t:{0.,.5,1.}) { const double a=(q.rear+(q.front-q.rear)*t)*o.scale; if(!clear(o.x+a*std::cos(o.yaw),o.y+a*std::sin(o.yaw),q.half*o.scale+.6)) return false; }
    }
    return true;
}

void Dinos::Stop(Beast& b,double dt)
{
    const Kin& k=Of(b); b.speed=Toward(b.speed,0.,k.push*1.6*dt); b.spin=Toward(b.spin,0.,k.turn*3.*dt);
    const double yaw=Turned(b.yaw+b.spin*dt),x=b.x+std::cos(yaw)*b.speed*dt,y=b.y+std::sin(yaw)*b.speed*dt;
    b.x=x; b.y=y; b.yaw=yaw;
}

// One step of the way to a place. True when it is there. It turns the way its size allows.
bool Dinos::Walk(const Game& g,Beast& b,double x,double y,double pace,double near,double dt)
{
    const Kin& k=Of(b); const double dx=x-b.x,dy=y-b.y,d=std::hypot(dx,dy);
    if(d<near) { Stop(b,dt); return true; }
    const double e=Turned(std::atan2(dy,dx)-b.yaw), slow=.5*b.speed*b.speed/std::max(.2,k.push)+near*.5;
    double want=pace*std::clamp(1.2-std::abs(e)*(Small(b.breed)?.55:1.1),Small(b.breed)?.25:.10,1.); if(d<slow+near) want=std::min(want,std::max(.35*k.walk,pace*(d-near*.6)/std::max(.1,slow)));
    b.speed=Toward(b.speed,want,k.push*dt);
    // It cannot turn on a plate: the faster it goes the wider its bend, and near the place it slows down for it.
    b.spin=Toward(b.spin,std::clamp(e*2.4,-k.turn,k.turn),k.turn*3.*dt);
    const double yaw=Turned(b.yaw+b.spin*dt),ahead=b.speed*(Small(b.breed)?.10:.45);
    const double nx=b.x+std::cos(yaw)*b.speed*dt,ny=b.y+std::sin(yaw)*b.speed*dt;
    if(!Free(g,b,nx+std::cos(yaw)*ahead,ny+std::sin(yaw)*ahead,yaw)) {
        b.speed=Toward(b.speed,0.,k.push*4.*dt); b.stuck+=dt;
        if(Free(g,b,b.x,b.y,yaw)) b.yaw=yaw; else b.spin=0.;
        return false;
    }
    b.stuck=std::max(0.,b.stuck-dt); b.x=nx; b.y=ny; b.yaw=yaw;
    return false;
}

void Dinos::Look(Beast& b,double share)
{
    b.at.watching=share>.02; b.at.look={him.x,him.y,him.z+(him.foot?1.05:1.2)};
}

// It lives its own life: some steps, some grass, some looking about.
void Dinos::Roam(const Game& g,Beast& b,double dt)
{
    const Kin& k=Of(b); const Mouths& m=Meals[size_t(b.breed)];
    b.clock+=dt; b.wait-=dt;
    if(b.what==Do::Walk) {
        const bool there=Walk(g,b,b.gx,b.gy,b.pace,1.2*b.scale+.3,dt);
        if(there || b.stuck>1.4 || b.clock>40.) { b.stuck=0.; b.clock=0.; const bool eats=b.breed!=Breed::Rex && Rand()<.78; b.what=eats?Do::Eat:Do::Stand; b.wait=eats?7.+9.*Rand():2.5+4.*Rand(); }
        return;
    }
    Stop(b,dt);
    if(b.what==Do::Eat && b.wait>0.) {
        b.at.reach=1.; b.at.nose=.95; b.feel.chew=.5+.5*std::sin(clock*.9+b.luck*6.)>.25?1.:0.;
        V3 to=m.eats; to.x+=.10*k.half*std::sin(clock*.5+b.luck*9.); to.z+=(b.scale*k.half)*.10*(1.+std::sin(clock*1.1+b.luck*4.));
        if(b.breed==Breed::Lang) {
            // From the crown of a tree when there is one before it, else from the ground.
            for(const dino::Leaves& t:dino::Trees()) { const V3 p=b.body.In({t.x,t.y,Land(t.x,t.y)+t.high*(b.scale<.8?.55:1.)}); const double far=std::hypot(p.x,p.y+1.7); if(far<13. && p.y<-2.) { const double back=std::min(8.6,far-1.6)/far; to={p.x*back+.25*std::sin(clock*.6),-1.7+(p.y+1.7)*back+.2*std::cos(clock*.45),p.z+.35*std::sin(clock*.38)}; b.at.nose=.05; b.near=1.; break; } }
        }
        b.at.to=b.body.Out(to);
        if(b.breed==Breed::Lang && b.near>0. && Rand()<dt*.5) { const V3 q=b.body.Mouth(); Tell(Say::Leaves,q.x,q.y,q.z,1.,int(&b-all.data())); }
        return;
    }
    b.near=0.;
    if(b.wait>0. || him.speed<0.) return;
    // Another place in its own meadow.
    for(int n=0;n<6;n++) {
        double a=Rand()*2.*Pi,r=b.range*std::sqrt(Rand()); double x=b.hx+r*std::cos(a),y=b.hy+r*std::sin(a);
        if(b.breed==Breed::Lang && Rand()<.75) { const dino::Leaves& t=dino::Trees()[size_t(Rand()*4.99)]; const double w=std::atan2(b.hy-t.y,b.hx-t.x); x=t.x+std::cos(w)*(b.scale<.8?5.5:10.5); y=t.y+std::sin(w)*(b.scale<.8?5.5:10.5); }
        const double far=std::hypot(x-b.x,y-b.y); if(far<4.*b.scale*k.half+1.) continue;
        if(Land(x,y)<.5 || (!Small(b.breed) && dino::TrackOff(x,y)<k.half*b.scale+4.5)) continue;
        b.gx=x; b.gy=y; b.pace=k.walk*std::sqrt(b.scale)*(b.breed==Breed::Klein && Rand()<.4?2.6:1.); b.what=Do::Walk; b.clock=b.stuck=0.; return;
    }
    b.wait=2.;
}

// Everybody who walks and is not busy with him.
void Dinos::Tread(Game& g,Beast& b,int i,double dt)
{
    const Kin& k=Of(b); const Mouths& m=Meals[size_t(b.breed)];
    const double gap=Gap(b,him.x,him.y), sees=std::clamp((k.reach-gap)/8.,0.,1.);
    b.feel={}; b.at.reach=0.; b.at.nose=0.; b.at.watching=false;
    if(nightly>.6 && gap>(b.what==Do::Sleep?11.:16.)) {
        // Night: it lies down and sleeps with its head on the ground.
        if(b.what!=Do::Sleep) { b.what=Do::Sleep; b.clock=0.; }
        b.clock+=dt; Stop(b,dt); b.feel.lie=1.; b.feel.sleep=b.clock>2.5?1.:0.; b.at.reach=b.clock>1.2+b.luck?1.:0.; b.at.to=b.body.Out(m.sleeps); b.at.nose=.15;
        return;
    }
    if(b.what==Do::Sleep) { b.what=Do::Look; b.clock=0.; b.wait=3.+2.*b.luck; }
    // He is here: it looks up, says hello, and goes on with what it did.
    b.met=std::max(0.,b.met-dt); b.stroke=std::max(0.,b.stroke-dt); b.call-=dt;
    if(b.stroke>0.) {
        // It brings its head round to him, shuts its eyes and swishes its tail.
        Stop(b,dt); Look(b,1.); b.feel.stroke=1.; b.feel.happy=1.; b.what=Do::Look; b.wait=2.;
        const double dx=b.x-him.x,dy=b.y-him.y,l=std::max(.1,std::hypot(dx,dy)); const V3 to=b.body.In({him.x,him.y,him.z});
        if(!Small(b.breed) && to.y<-.2) { b.at.reach=Soft((StrokeLong-b.stroke)/.8)*Soft(b.stroke/.7)*.85; b.at.to={him.x+dx/l*1.25,him.y+dy/l*1.25,him.z+1.25+.05*std::sin(clock*3.)}; b.at.nose=.1; }
        return;
    }
    if(sees>0. && b.met<=0. && gap<k.reach*.72) { b.met=35.+20.*b.luck; b.what=Do::Look; b.clock=0.; b.wait=3.5+2.*Rand(); if(b.call<0.) { b.call=9.+14.*Rand(); const V3 q=b.body.Mouth(); Tell(b.breed==Breed::Lang?Say::Song:b.breed==Breed::Klein?Say::Chirp:Say::Snort,q.x,q.y,q.z,b.scale,i); } }
    if(b.what==Do::Look) {
        b.clock+=dt; b.wait-=dt; Stop(b,dt); Look(b,1.); b.feel.alert=std::clamp(1.4-b.clock,0.,1.); b.feel.happy=b.clock>1.2 && gap<k.reach*.5?.85:0.;
        if(b.breed==Breed::Stego && gap<12.) b.feel.happy=1.;
        if(b.wait<0.) { b.what=Do::Stand; b.wait=.5+2.*Rand(); }
        return;
    }
    Roam(g,b,dt);
    // Whoever is close by gets a look between two bites.
    if(sees>.4 && b.what!=Do::Eat && std::sin(clock*.31+b.luck*20.)>-.3) Look(b,sees);
}

// ---- The small ones. When he goes fast they run along on both sides of him; when he stands still they come and look at him.
void Dinos::Race(const Game& g,Beast& b,int i,double dt)
{
    const Kin& k=Of(b); const int n=i-Klein; const double side=n&1?1.:-1., rank=n/2;
    const double c=std::cos(him.yaw),s=std::sin(him.yaw);
    double lat=him.size+1.7+.85*rank+.25*std::sin(clock*.7+n), ahead=((n%3)-1)*1.7+.18*him.speed+.8*std::sin(clock*.43+n*2.);
    b.feel={}; b.at.reach=0.; b.at.watching=std::sin(clock*.8+n*1.7)>.1; b.at.look={him.x,him.y,him.z+1.1}; b.feel.open=std::sin(clock*1.3+n)>.6?.5:0.;
    const double tx=him.x+c*ahead-s*side*lat,ty=him.y+s*ahead+c*side*lat, dx=tx-b.x,dy=ty-b.y,d=std::hypot(dx,dy);
    const double along=dx*c+dy*s;
    // Beside him it runs as fast as he does; it makes good what it is behind.
    const double want=std::clamp(him.speed+along*1.1,0.,k.run*b.scale), aim=std::atan2(dy+s*him.speed*.7,dx+c*him.speed*.7);
    double e=Turned((d<.7?him.yaw:aim)-b.yaw);
    b.speed=Toward(b.speed,want*std::clamp(1.25-std::abs(e)*.7,.2,1.),k.push*dt); b.spin=std::clamp(e*5.,-k.turn,k.turn);
    double yaw=Turned(b.yaw+b.spin*dt); bool ok=false;
    Pose from; from.x=b.x; from.y=b.y; from.z=b.z;
    for(double veer:{0.,.5,-.5,1.1,-1.1}) {
        const double w=yaw+veer*(side>0.?1.:-1.), nx=b.x+std::cos(w)*b.speed*dt,ny=b.y+std::sin(w)*b.speed*dt, px=nx+std::cos(w)*(.25+b.speed*.12),py=ny+std::sin(w)*(.25+b.speed*.12);
        if(!Free(g,b,nx,ny,w) || g.Hits(from,px,py,b.z+.12,.22)) continue;
        b.x=nx; b.y=ny; b.yaw=veer==0.?yaw:Turned(b.yaw+std::clamp(veer*(side>0.?1.:-1.),-k.turn*dt,k.turn*dt)); ok=true; break;
    }
    if(!ok) { b.speed=Toward(b.speed,0.,k.push*3.*dt); b.stuck+=dt; b.yaw=yaw; } else b.stuck=0.;
    if((b.call-=dt)<0.) { b.call=2.+5.*Rand(); Tell(Say::Chirp,b.x,b.y,b.z+.8,b.scale,i); }
}

// ---- The pterosaurs: round the volcano and over the falls, and beside him when he flies.
void Dinos::Fly(const Game&,Beast& b,int i,double dt)
{
    const int n=i-Ptero; b.feel={}; b.at.watching=false; b.clock+=dt; b.call-=dt;
    const double d=std::hypot(him.x-b.x,him.y-b.y,him.z-b.z), out=std::hypot(him.x-dino::X,him.y-dino::Y);
    const bool with=him.flies && nightly<.6 && out<720. && (b.what==Do::Follow?d<520.:d<330.) && b.tired>=0.;
    double tx,ty,tz,least=9.,most=22.,cruise=13.;
    if(with) {
        if(b.what!=Do::Follow) { b.what=Do::Follow; b.clock=0.; Tell(Say::Screech,b.x,b.y,b.z,1.,i); }
        const double c=std::cos(him.yaw),s=std::sin(him.yaw),side=n&1?1.:-1.,rank=(n+1)/2, slow=std::clamp((9.-him.speed)/6.,0.,1.);
        double lat=n==0?0.:side*(him.size+4.2+4.4*(rank-1.)),back=n==0?-(him.size+9.):-3.4+3.2*rank,up=n==0?2.6:1.2-.5*rank;
        lat+=.8*std::sin(clock*.5+n); up+=.7*std::sin(clock*.7+n*2.);
        tx=him.x-c*back-s*lat+c*him.speed*.55; ty=him.y-s*back+c*lat+s*him.speed*.55; tz=him.z+up;
        // Under a parachute or in a hanging helicopter: round him in a ring.
        if(slow>0.) { const double a=clock*.55+n*2.*Pi/Pteros,r=him.size+13.+2.*n; tx+=(him.x+r*std::cos(a)-tx)*slow; ty+=(him.y+r*std::sin(a)-ty)*slow; tz+=(him.z+2.+n-tz)*slow; }
        least=std::max(9.,him.speed*.55); most=std::clamp(him.speed+16.,20.,96.);
        b.at.watching=std::sin(clock*.9+n*1.3)>-.2; b.at.look={him.x,him.y,him.z+.5}; b.feel.happy=.6;
        if(b.call<0.) { b.call=6.+9.*Rand(); Tell(Say::Screech,b.x,b.y,b.z,1.,i); }
    } else if(nightly>.6) {
        // Night: they sit in a row on the edge of the falls.
        const double px=dino::X+dino::Falls.x+(n-2)*5.2+(n>1?9.:-6.),py=dino::Y+dino::Falls.y+6.+std::abs(n-2)*1.5,pz=Land(px,py);
        const double far=std::hypot(px-b.x,py-b.y,pz-b.z);
        if(b.what==Do::Perch || far<17.) {
            // The last stretch straight down to its place, with great flaps.
            const double step=std::min(1.,(1.2+.32*far)*dt/std::max(.01,far)); b.what=Do::Perch; b.x+=(px-b.x)*step; b.y+=(py-b.y)*step; b.z+=(pz-b.z)*step; if(far>1.2) { b.feel.flap=1.; b.yaw=Turned(b.yaw+std::clamp(Turned(std::atan2(py-b.y,px-b.x)-b.yaw),-dt,dt)); b.pitch=Go(b.pitch,.25,2.,dt); b.bank=Go(b.bank,0.,3.,dt); b.speed=Go(b.speed,2.,1.,dt); b.spin=0.; return; }
            b.speed=Go(b.speed,0.,3.,dt); b.bank=Go(b.bank,0.,3.,dt); b.pitch=Go(b.pitch,0.,3.,dt); b.yaw=Turned(b.yaw+Turned(-Pi*.5+.2*(n-2)-b.yaw)*(1.-std::exp(-1.5*dt)));
            b.feel.fold=1.; b.feel.sleep=1.; return;
        }
        b.what=Do::Home; tx=px; ty=py; tz=pz+std::min(18.,far*.35); most=16.; least=5.;
        if(far<22.) { tz=pz+.4+far*.12; }
    } else if(greet>1.e-6) {
        const double r=17.+3.2*n,cx=dino::Gate.X(),cy=dino::Gate.Y()+6.,far=std::hypot(b.x-cx,b.y-cy),a=std::atan2(b.y-cy,b.x-cx)+.75;
        b.what=Do::Fly; tx=cx+(far>60.?0.:r*std::cos(a)); ty=cy+(far>60.?0.:r*std::sin(a)); tz=20.+2.6*n+(far>60.?10.:1.2*std::sin(clock*.8+n)); cruise=far>60.?32.:12.5; most=34.;
        b.at.watching=true; b.at.look={him.x,him.y,him.z+.8}; b.feel.happy=.5; b.tired=1.;
        if(b.call<0.) { b.call=3.+4.*Rand(); if(far<90.) Tell(Say::Screech,b.x,b.y,b.z,1.,i); }
    } else {
        if(b.what!=Do::Fly) { b.what=Do::Fly; b.clock=0.; b.tired=std::atan2(b.y-dino::Y-96.,b.x-dino::X-20.); }
        const double r=92.+15.*n, turn=n&1?-1.:1.;
        b.tired=std::atan2(b.y-dino::Y-96.,b.x-dino::X-20.)+turn*.42; tx=dino::X+20.+r*std::cos(b.tired); ty=dino::Y+96.+r*std::sin(b.tired); tz=58.+8.*n+9.*std::sin(clock*.11+n*1.9);
        if(b.call<0. && d<170.) { b.call=9.+16.*Rand(); Tell(Say::Screech,b.x,b.y,b.z,1.,i); }
        b.tired=std::abs(b.tired);
    }
    double floor=0.; for(double a:{0.,14.,30.,48.}) floor=std::max(floor,Land(b.x+std::cos(b.yaw)*a,b.y+std::sin(b.yaw)*a)); floor+=b.what==Do::Home?3.:8.;
    tz=std::max(tz,floor);
    const double under=std::max(0.,Land(b.x,b.y))+4.; if(b.z<under) b.z+=std::min(under-b.z,14.*dt);
    const double dx=tx-b.x,dy=ty-b.y,dz=tz-b.z,flat=std::hypot(dx,dy);
    const double want=std::clamp(with?him.speed+(dx*std::cos(him.yaw)+dy*std::sin(him.yaw)-him.speed*.55)*.8:cruise,least,most);
    b.speed=Toward(b.speed,want,(with?16.:4.)*dt);
    double e=Turned(std::atan2(dy,dx)-b.yaw);
    // The mountain in the way: round it, on the side where the land is lower.
    if(b.what!=Do::Home) { const auto ahead=[&](double a) { double h=0.; for(double q:{16.,32.,50.}) h=std::max(h,Land(b.x+std::cos(b.yaw+a)*q,b.y+std::sin(b.yaw+a)*q)); return h; }; if(ahead(0.)>b.z-5.) e=ahead(.6)<ahead(-.6)?1.2:-1.2; }
    const double turn=std::clamp(e*(with?2.2:1.1),-1.1,1.1);
    b.spin=Toward(b.spin,turn,2.6*dt); b.yaw=Turned(b.yaw+b.spin*dt);
    b.vz=Toward(b.vz,std::clamp(dz*.8,-7.,with?14.:b.z<floor?9.:5.),(with?14.:b.z<floor?10.:5.)*dt);
    b.x+=std::cos(b.yaw)*b.speed*dt; b.y+=std::sin(b.yaw)*b.speed*dt; b.z+=b.vz*dt;
    b.z=std::max(b.z,std::max(0.,Land(b.x,b.y))+2.);
    // Never into him: it slides off to the side.
    if(const double close=him.size+2.6;d<close && !him.foot) { const double q=(close-d)/std::max(.3,flat); (void)q; const double ax=(b.x-him.x)/std::max(.1,d),ay=(b.y-him.y)/std::max(.1,d),az=(b.z-him.z)/std::max(.1,d); b.x+=ax*(close-d)*4.*dt; b.y+=ay*(close-d)*4.*dt; b.z+=az*(close-d)*4.*dt; }
    b.bank=Go(b.bank,std::clamp(b.spin*b.speed*.055,-.85,.85),3.,dt); b.pitch=Go(b.pitch,std::clamp(std::atan2(b.vz,std::max(4.,b.speed)),-.5,.6),3.,dt);
    const double wave=.5+.5*std::sin(clock*.37+n*1.7);
    b.feel.flap=std::clamp(b.vz*.28+(want-b.speed)*.12+(wave>.72?.55:0.)+(with?.25:0.),0.,1.);
}

// ---- The little ones: they walk where he walked.
void Dinos::Tag(const Game& g,Beast& b,int i,double dt)
{
    const int n=i-Baby; b.feel={}; b.at.reach=0.; b.at.watching=false; b.stroke=std::max(0.,b.stroke-dt); b.call-=dt; b.clock+=dt;
    if(b.what==Do::Egg || b.what==Do::Crack) return;
    const double d=std::hypot(him.x-b.x,him.y-b.y); const bool here=!him.flies && !him.swims && Land(him.x,him.y)>-.35 && dino::Near(him.x,him.y);
    const Kin& k=Of(b);
    if(b.what==Do::Home) {
        if(here && d<(him.foot?34.:16.) && nightly<.6) { b.what=Do::Follow; b.stuck=0.; Tell(Say::Peep,b.x,b.y,b.z+.4,1.2,i); }
        else {
            // Back to the nest, or playing round it.
            const dino::At q=dino::Nest; const double a=clock*.12+n*2.1+std::sin(clock*.2+n)*1.2,r=2.2+.5*n; const double tx=q.X()+r*std::cos(a),ty=q.Y()+r*std::sin(a), far=std::hypot(tx-b.x,ty-b.y);
            if(far>40. && d>90.) { b.x=tx; b.y=ty; b.z=Land(tx,ty); b.body.Forget(); }
            if(nightly>.6 && far<4.) { Stop(b,dt); b.feel.lie=b.feel.sleep=1.; b.at.reach=1.; b.at.to=b.body.Out(Meals[size_t(b.breed)].sleeps); return; }
            Walk(g,b,tx,ty,far>6.?3.2:k.walk,.8,dt);
            if(b.stuck>2.5 && d>60.) { b.x=tx; b.y=ty; b.z=Land(tx,ty); b.stuck=0.; b.body.Forget(); }
            if(far<2. && std::sin(clock*.7+n*2.)>.3) { b.at.reach=1.; b.at.to=b.body.Out(Meals[size_t(b.breed)].eats); b.at.nose=.9; b.feel.chew=1.; }
            return;
        }
    }
    if(!here || d>60.) { b.tired+=dt; Stop(b,dt); b.feel.sit=1.; Look(b,1.); if(b.tired>7.) { b.tired=0.; b.what=Do::Home; } if(b.call<0.) { b.call=3.; Tell(Say::Peep,b.x,b.y,b.z+.4,1.,i); } return; }
    b.tired=0.;
    if(b.stroke>0.) { Stop(b,dt); Look(b,1.); b.feel.stroke=b.feel.happy=1.; return; }
    // Along his own footsteps, one behind the other.
    double tx=him.x,ty=him.y; const int have=int(trail.size()); const double back=him.size+1.1+.85*n;
    if(have>2) {
        const auto crumb=[&](int ago) { return trail[size_t(((trailAt-1-ago)%have+have)%have)]; };
        const int goal=std::min(have-1,int(back/.35)); int at=-1; double best=1.e9;
        for(int q=0;q<have;q++) { const V3 p=crumb(q); const double e=std::hypot(p.x-b.x,p.y-b.y); if(e<best) { best=e; at=q; } }
        const int to=best<3.5?std::max(goal,at-5):goal; const V3 p=crumb(to); tx=p.x; ty=p.y;
    }
    // He walks: beside him, one on his right, one on his left, where he sees them.
    const bool beside=him.foot && d<5.5 && b.stuck<.5;
    if(beside) {
        const double side=n&1?-1.:1.,wide=1.35+.5*(n/2),ahead=.55-.7*(n/2)+.22*him.speed,c=std::cos(him.yaw),s=std::sin(him.yaw),x=him.x+c*ahead-s*side*wide,y=him.y+s*ahead+c*side*wide;
        if(Land(x,y)>.05 && !g.Obstructed(x,y,Land(x,y)+.12,.2)) { tx=x; ty=y; }
    }
    const double far=std::hypot(tx-b.x,ty-b.y);
    if(far<(him.speed<.5 && beside && b.wait>0.?1.3:.55) || (!beside && d<back*.8 && him.speed<.5)) {
        Stop(b,dt); Look(b,1.); b.wait+=dt;
        const double turn=Turned(std::atan2(him.y-b.y,him.x-b.x)-b.yaw); if(std::abs(turn)>.5) b.yaw=Turned(b.yaw+std::clamp(turn*3.,-3.,3.)*dt);
        b.feel.happy=std::sin(clock*.9+n*2.)>.2?1.:0.; b.feel.sit=b.wait>6. && std::sin(clock*.23+n)>.1?1.:0.;
        if(b.call<0.) { b.call=3.+5.*Rand(); Tell(Say::Peep,b.x,b.y,b.z+.4,1.,i); }
    } else { b.wait=0.; Walk(g,b,tx,ty,std::clamp(him.speed*.9+far*1.6,1.,k.run),.4,dt); if(b.call<0.) { b.call=2.5+4.*Rand(); Tell(Say::Peep,b.x,b.y,b.z+.4,1.,i); } }
    if(b.stuck>1.2) { b.stuck=0.; b.x+=(tx-b.x)*std::min(1.,.5/std::max(.5,far)); b.y+=(ty-b.y)*std::min(1.,.5/std::max(.5,far)); }
}

// ---- The T-rex. He roars once, for less than a second, and it gives him the hiccups. After that he only wants melon.
void Dinos::King(Game& g,Beast& b,double dt)
{
    const double d=std::hypot(him.x-b.x,him.y-b.y), pile=std::hypot(him.x-dino::Melons.X(),him.y-dino::Melons.Y());
    const auto mouth=[&](Say what,double size) { const V3 q=b.body.Mouth(); Tell(what,q.x,q.y,q.z,size,Rex); };
    if(nightly>.6 && std::min(d,pile)>14. && b.what<Do::Roar) { Tread(g,b,Rex,dt); return; }
    b.clock+=dt; b.call-=dt; b.feel={}; b.at.reach=0.; b.at.nose=0.; b.at.watching=false; b.wait-=dt; b.stroke=std::max(0.,b.stroke-dt);
    const double before=b.clock-dt; const auto at=[&](double t) { return before<t && b.clock>=t; };
    const auto face=[&](double x,double y) { const double e=Turned(std::atan2(y-b.y,x-b.x)-b.yaw); b.speed=Toward(b.speed,0.,2.*dt); b.spin=Toward(b.spin,std::clamp(e*2.,-.8,.8),2.5*dt); const double yaw=Turned(b.yaw+b.spin*dt); if(Free(g,b,b.x,b.y,yaw)) b.yaw=yaw; else b.spin=0.; return std::abs(e)<.35; };
    switch(b.what) {
    case Do::Roar:
        Look(b,1.); face(him.x,him.y);
        b.feel.alert=b.clock<.45?1.:0.; b.feel.roar=b.clock>.35 && b.clock<1.35?1.:0.; b.feel.open=b.clock>.40 && b.clock<1.30?1.:0.;
        if(at(.42)) mouth(Say::Roar,1.);
        if(b.clock>2.) { b.what=Do::Hic; b.clock=0.; }
        return;
    case Do::Hic:
        // Hic! What was that? It looks behind it, and there it goes again.
        Stop(b,dt); Look(b,1.);
        if(b.clock>1.1 && b.clock<1.9) { b.at.look=b.body.Out({3.5,-1.5,4.2}); }
        for(double t:{.35,1.95,2.75}) { if(at(t)) mouth(Say::Hic,1.); if(b.clock>t && b.clock<t+.18) { b.feel.hiccup=1.; b.feel.open=.6; } }
        b.feel.alert=.8;
        if(b.clock>3.5) { b.what=Do::Sit; b.clock=0.; b.wait=0.; mouth(Say::Glad,.5); }
        return;
    case Do::Catch: {
        Stop(b,dt); b.at.reach=1.; b.at.to={juiceAt.x,juiceAt.y,juiceAt.z}; b.at.nose=.05; b.feel.open=1.; b.feel.alert=1.;
        if(!melon.flies) { b.what=Do::Chew; b.clock=0.; mouth(Say::Snap,1.); juice=.5; juiceAt=b.body.Mouth(); }
        return; }
    case Do::Chew:
        Stop(b,dt); Look(b,1.); b.feel.chew=1.; b.feel.happy=.6; b.feel.sit=0.;
        for(double t:{.25,.8,1.35}) if(at(t)) mouth(Say::Chew,1.);
        if(b.clock>1.9) { b.what=Do::Cheer; b.clock=0.; }
        return;
    case Do::Cheer:
        // Happy: a glad roar and a dance on the spot, and then a burp.
        Stop(b,dt); Look(b,1.);
        b.feel.open=b.clock>.10 && b.clock<.95?.85:0.; b.feel.roar=b.clock<.95?.55:0.; if(at(.12)) mouth(Say::Glad,1.);
        b.feel.dance=b.clock>.7 && b.clock<5.2?1.:0.; b.feel.happy=1.;
        if(b.clock>6. && b.clock<6.45) b.feel.open=.5;
        if(at(6.02)) { mouth(Say::Burp,1.); for(int i=Klein;i<Klein+Kleins;i++) all[size_t(i)].met=0.; }
        if(b.clock>7.) { b.what=Do::Sit; b.clock=0.; b.wait=0.; }
        return;
    case Do::Sit: {
        Stop(b,dt); b.feel.sit=1.; b.feel.happy=d<26.?1.:.35; Look(b,1.);
        if(b.stroke>0.) { b.feel.stroke=1.; b.at.look={him.x,him.y,him.z+.6}; }
        const bool asks=pile<7. && b.clock>1.5;
        if(asks) { const double p=std::sin(clock*1.1); if(p>.2) b.at.look={dino::Melons.X(),dino::Melons.Y(),b.z+.5}; b.feel.open=.25+.25*std::max(0.,std::sin(clock*2.2)); if(b.call<0.) { b.call=5.; mouth(Say::Snort,.8); } }
        if(d>38. || (std::hypot(b.x-dino::Melons.X(),b.y-dino::Melons.Y())>10.5 && pile<20. && b.clock>2.)) { b.what=Do::Stand; b.clock=0.; b.wait=1.; b.going=false; }
        return; }
    default: break;
    }
    if(d>150.) metRex=false;
    if(!metRex && d<34. && !him.flies && (d>7. || b.clock>2.)) {
        Look(b,1.); b.feel.alert=1.;
        if(face(him.x,him.y) || b.wait<-2.5) { metRex=true; b.what=Do::Roar; b.clock=0.; }
        return;
    }
    // He stands by the melons: it comes and sits down across from him.
    const double sx=dino::Melons.X()-8.2,sy=dino::Melons.Y()+1.;
    if(metRex && pile<24. && !him.flies) {
        const double far=std::hypot(sx-b.x,sy-b.y); Look(b,1.);
        if(far>1.6 && b.stuck<3.) { b.what=Do::Walk; Walk(g,b,sx,sy,far>9.?3.6:2.,1.4,dt); return; }
        b.what=Do::Stand; if(face(dino::Melons.X(),dino::Melons.Y()) || b.stuck>3.) { b.what=Do::Sit; b.clock=0.; b.stuck=0.; }
        return;
    }
    if(metRex && d<24. && b.what!=Do::Walk) { if(face(him.x,him.y)) { b.what=Do::Sit; b.clock=0.; } Look(b,1.); return; }
    if(b.what==Do::Look || b.what==Do::Sleep) b.what=Do::Stand;
    b.clock-=dt; b.wait+=dt; Roam(g,b,dt); if(d<50.) Look(b,1.);
}

// ---- The long-neck. She puts her head down before him; he climbs on, she lifts him over the trees, and he slides down her back.
void Dinos::Tall(Game& g,const Control& c,Beast& b,double dt)
{
    const V3 chest=b.body.Out({0.,-1.7,0.}); const double d=std::hypot(him.x-chest.x,him.y-chest.y);
    const bool mine=on==Neck;
    if(!mine && b.what!=Do::Bow) {
        if(b.what==Do::Lift || b.what==Do::Top || b.what==Do::Slide) { b.what=Do::Stand; b.wait=3.; b.clock=0.; }
        // He walks up to her: she stops and her head comes down.
        bowRest-=dt;
        if(him.foot && d<17.5 && him.speed<8. && bowRest<=0.) { b.what=Do::Bow; b.clock=0.; b.tired=0.; const V3 q=b.body.Mouth(); Tell(Say::Song,q.x,q.y,q.z,1.,Lang); }
        else { Tread(g,b,Lang,dt); return; }
    }
    b.clock+=dt; b.feel={}; b.at.watching=false; b.at.nose=0.; b.call-=dt;
    if(b.what==Do::Bow) {
        const V3 local=b.body.In({him.x,him.y,him.z}); const double side=std::atan2(local.x,-(local.y+1.7)), far=std::hypot(local.x,local.y+1.7);
        // Right behind her: she turns round to him, one step after the other.
        if(std::abs(side)>(b.spin!=0.?.5:1.05)) { const double e=Turned(std::atan2(him.y-b.y,him.x-b.x)-b.yaw); b.speed=Toward(b.speed,0.,dt); b.spin=Toward(b.spin,std::clamp(e,-.24,.24),.3*dt); const double yaw=Turned(b.yaw+b.spin*dt); if(Free(g,b,b.x,b.y,yaw)) b.yaw=yaw; else b.spin=0.; } else Stop(b,dt);
        const double a=std::clamp(side,-1.3,1.3)+(far<6.6?(side<0.?.5:-.5)*std::clamp((6.6-far)*.5,0.,1.):0.),r=std::clamp(far-2.1,4.6,7.0);
        const V3 want=b.body.Out({r*std::sin(a),-1.7-r*std::cos(a),1.05}); const double low=Land(want.x,want.y);
        if(b.clock<.05) b.at.to={want.x,want.y,low+1.05};
        b.at.to={Go(b.at.to.x,want.x,1.6,dt),Go(b.at.to.y,want.y,1.6,dt),Go(b.at.to.z,low+1.05,1.6,dt)};
        b.at.reach=Soft(b.clock/1.2); b.at.nose=.05; b.feel.happy=b.clock>3.?.5:0.; b.feel.alert=.4;
        if(b.call<0. && b.clock>4.) { b.call=9.; const V3 q=b.body.Mouth(); Tell(Say::Snort,q.x,q.y,q.z,1.,Lang); }
        b.tired=!him.foot || d>21.?b.tired+dt:0.;
        if(b.tired>1.2) { b.what=Do::Stand; b.wait=4.; b.clock=0.; b.met=12.; bowRest=4.; }
        return;
    }
    Stop(b,dt); since+=dt;
    if(b.what==Do::Lift) {
        b.at.reach=1.-Soft(b.clock/3.6); turned=0.;
        if(b.clock>4.4) { b.what=Do::Top; b.clock=0.; const V3 q=b.body.Mouth(); Tell(Say::Song,q.x,q.y,q.z,1.2,Lang); cheer=1.6; }
        return;
    }
    if(b.what==Do::Top) {
        b.at.reach=0.; turned=std::clamp(turned+std::clamp(c.steer,-1.,1.)*.95*dt,-1.35,1.35);
        const double way=b.yaw+turned; const V3 h=b.body.World(b.body.head,{0.,-7.,12.6});
        b.at.watching=true; b.at.look={h.x+60.*std::cos(way),h.y+60.*std::sin(way),h.z-9.+20.*std::clamp(c.brake,0.,1.)}; b.feel.happy=.3;
        if(b.clock>.5 && (c.go>.35 || c.jump)) { b.what=Do::Slide; b.clock=0.; slide=0.; slideV=.2; cheer=9.; Tell(Say::Whee,h.x,h.y,h.z,1.,-1); }
        return;
    }
    // Down the neck, over the back and along the tail.
    b.at.watching=false; b.feel.happy=.0; b.at.reach=0.;
    const double all0=std::max(6.,b.body.SlideLong()); const V3 p=b.body.Slide(slide),q=b.body.Slide(std::min(1.,slide+.02)),o=b.body.Slide(std::max(0.,slide-.02));
    const double run=std::max(.05,std::hypot(q.x-o.x,q.y-o.y,q.z-o.z)), drop=(o.z-q.z)/run;
    // First he turns round where he sits, then off he goes.
    const double off=b.clock-TurnRound*.8;
    slideV=off<0.?.2:std::clamp(slideV+(9.81*drop-.9-.02*slideV*slideV)*dt,std::min(3.4,.2+off*3.),11.5); slide+=slideV*dt/all0;
    if(slide>=.985) {
        // Off the end of the tail with a little hop, onto his own feet.
        Pose& me=g.fleet[Foot]; me.x=p.x; me.y=p.y; me.z=std::max(p.z,g.Floor(p.x,p.y,p.z+1.)+.15); me.yaw=std::atan2(q.y-o.y,q.x-o.x); me.speed=std::min(5.5,slideV*.6); me.vz=3.; me.pitch=me.bank=0.;
        on=None; mount=-1; g.airborne=true; ++slides; cheer=.8; Tell(Say::Thud,p.x,p.y,p.z,.4,-1); b.what=Do::Look; b.clock=0.; b.wait=5.; b.met=20.; bowRest=9.; b.call=1.2;
    }
}

// ---- The triceratops under him. Gas, steer and brake like any ride; it goes where a big beast can go.
void Dinos::Trot(Game& g,const Control& c,Beast& b,double dt)
{
    b.clock+=dt; since+=dt; b.feel={}; b.at.reach=0.; b.at.watching=false; b.call=std::max(0.,b.call-dt);
    const double gas=std::clamp(c.go,0.,1.),brake=std::clamp(c.brake,0.,1.),steer=std::clamp(c.steer,-1.,1.);
    double want=gas*(c.boost?10.4:7.6); if(brake>.05) want=b.speed>.4?0.:-1.7*brake;
    if(std::abs(steer)>.1 && std::abs(want)<.9 && brake<.05) want=.9*std::abs(steer);        // it turns by taking a few steps
    const bool up=b.vz!=0. || b.tired>0.;                                                   // tired: how high it has jumped
    b.speed=Toward(b.speed,want,(up?.5:std::abs(want)<std::abs(b.speed)?7.5:4.2)*dt);
    const double grip=std::clamp(std::abs(b.speed)/1.2,.35,1.)*(b.speed<-.2?-1.:1.);
    b.spin=Go(b.spin,steer*grip*(1.55-.062*std::abs(b.speed)),up?1.2:5.,dt);
    const double yaw=Turned(b.yaw+b.spin*dt);
    if(c.jump && !up) { b.vz=5.6; b.tired=.001; Tell(Say::Snort,b.x,b.y,b.z+2.,1.,mount); }
    if(up || c.jump) { b.vz-=12.*dt; b.tired+=b.vz*dt; if(b.tired<=0.) { b.tired=b.vz=0.; Tell(Say::Step,b.x,b.y,b.z,2.4,mount); } }
    Pose from; from.x=b.x; from.y=b.y; from.z=b.z+.35; from.yaw=b.yaw;
    const auto can=[&](double x,double y) {
        const double co=std::cos(yaw),si=std::sin(yaw);
        const double f=g.Floor(x+co*1.9,y+si*1.9,b.z+1.3);
        if((f<-.5 && f<Land(b.x,b.y)-.02) || f>b.z+b.tired+1.25) return false;                                  // deep water, a wall of rock
        if((g.Floor(x+co*3.2,y+si*3.2,b.z+2.2)-g.Floor(x,y,b.z+1.3))/3.2>.95) return false;
        for(double a:{1.55,-.9}) { Pose at=from; at.x=b.x+std::cos(b.yaw)*a; at.y=b.y+std::sin(b.yaw)*a; if(g.Hits(at,x+co*a,y+si*a,b.z+.35+b.tired,.92)) return false; }
        return true; };
    const double nx=b.x+std::cos(yaw)*b.speed*dt,ny=b.y+std::sin(yaw)*b.speed*dt;
    if(can(nx,ny)) { b.x=nx; b.y=ny; b.yaw=yaw; b.stuck=0.; }
    else if(can(nx,b.y)) { b.x=nx; b.yaw=yaw; b.speed*=1.-1.2*dt; }
    else if(can(b.x,ny)) { b.y=ny; b.yaw=yaw; b.speed*=1.-1.2*dt; }
    else { if(can(b.x,b.y)) b.yaw=yaw; if(std::abs(b.speed)>3.) Tell(Say::Thud,b.x+std::cos(yaw)*3.,b.y+std::sin(yaw)*3.,b.z+1.,.7,mount); b.speed=-.12*b.speed; }
    if(c.horn && b.call<=0.) { b.call=1.1; const V3 q=b.body.Mouth(); Tell(Say::Bellow,q.x,q.y,q.z,1.,mount); Horn(g); }
    b.feel.open=b.call>.35?.9:0.; b.feel.roar=b.call>.35?.6:0.; b.feel.happy=std::abs(b.speed)<.3?.5:0.;
    if(std::abs(b.speed)>8. && cheer<=0. && Rand()<dt*.12) cheer=1.5;
}

void Dinos::Horn(const Game&)
{
    if(!awake) return;
    // They all lift their heads, and the small ones jump.
    for(int i=0;i<Count;i++) {
        Beast& b=all[size_t(i)]; const double d=std::hypot(b.x-him.x,b.y-him.y); if(d>75. || i==mount || b.what>=Do::Roar || b.what==Do::Sleep) continue;
        b.met=30.; b.what=Do::Look; b.clock=-.3-d/60.; b.wait=3.5; b.call=.4+d/60.+.8*b.luck;
        const V3 q=b.body.Mouth(); Tell(b.breed==Breed::Lang?Say::Song:b.breed==Breed::Klein?Say::Chirp:Say::Snort,q.x,q.y,q.z,b.scale,i);
    }
}

// ---- The nest. He stays with it for a while, an egg starts to wobble, and somebody comes out who thinks he is its mother.
void Dinos::Eggs(Game&,double dt)
{
    const double d=std::hypot(him.x-dino::Nest.X(),him.y-dino::Nest.Y());
    const bool cosy=him.foot && d<3.1 && him.speed<1.6;
    if(hatching<0) {
        int next=-1; double most=-1.; const double qx=dino::Nest.X()-him.x,qy=dino::Nest.Y()-him.y;
        if(warm>0. && !(hatched>>due&1)) next=due;
        else for(int i=0;i<Babies;i++) if(!(hatched>>i&1)) { const dino::At e=Nest(i); const double off=std::abs(qx*(e.Y()-him.y)-qy*(e.X()-him.x)); if(off>most) { most=off; next=i; } }
        if(next>=0) due=next;
        if(next<0) { warm=0.; shake=0.; return; }
        const double was=warm; warm=std::clamp(warm+dt*(cosy?1./4.6:-1./25.),0.,1.);
        for(double t:{.12,.4,.66,.86}) if(was<t && warm>=t) { const dino::At e=Nest(next); Tell(Say::Shake,e.X(),e.Y(),Land(e.X(),e.Y())+.3,t,next); }
        shake=warm*warm*(.5+.5*std::sin(clock*2.3))*(warm>.1?1.:0.);
        // He comes near, and somebody in there knocks: a little shake every few seconds, until he sits down by it.
        const double knock=std::fmod(clock,3.4);
        if(warm<=.1 && him.foot && d<16.) {
            if(knock<.7) shake=.22*std::sin(knock/.7*Pi);
            if(knock<dt) { const dino::At e=Nest(next); Tell(Say::Shake,e.X(),e.Y(),Land(e.X(),e.Y())+.3,0.,next); }
        }
        if(warm>=1.) { hatching=next; crack=0.; warm=0.; const dino::At e=Nest(next); Tell(Say::Crack,e.X(),e.Y(),Land(e.X(),e.Y())+.3,.5,next); }
        return;
    }
    const double was=crack; crack+=dt; shake=crack<1.7?1.:0.;
    Beast& b=all[size_t(Baby+hatching)]; const dino::At e=Nest(hatching); const double z=Land(e.X(),e.Y());
    if(was<.8 && crack>=.8) Tell(Say::Crack,e.X(),e.Y(),z+.3,.7,hatching);
    if(was<1.7 && crack>=1.7) { Tell(Say::Crack,e.X(),e.Y(),z+.4,1.,hatching); b.what=Do::Crack; b.x=e.X(); b.y=e.Y(); b.z=z+.12; b.yaw=std::atan2(him.y-b.y,him.x-b.x); b.speed=b.spin=0.; b.body.Forget(); }
    if(crack>=1.7) {
        b.feel={}; Look(b,1.); b.feel.alert=crack<2.6?1.:0.; b.feel.happy=crack>2.6?1.:0.; b.yaw=Turned(b.yaw+std::clamp(Turned(std::atan2(him.y-b.y,him.x-b.x)-b.yaw)*3.,-3.,3.)*dt);
        for(double t:{2.2,2.9,3.5}) if(was<t && crack>=t) { b.feel.open=1.; Tell(Say::Peep,b.x,b.y,b.z+.4,1.2,Baby+hatching); }
        for(double t:{2.2,2.9,3.5}) if(crack>t && crack<t+.22) b.feel.open=1.;
        // One hop over the edge, and it stands beside him.
        const double hop=std::clamp((crack-3.1)/.62,0.,1.);
        if(hop>0.) {
            if(was<=3.1) { const double nx=him.x-dino::Nest.X(),ny=him.y-dino::Nest.Y(),l=std::max(.1,std::hypot(nx,ny)),side=nx*(e.Y()-him.y)-ny*(e.X()-him.x)>0.?-1.:1.; hopX=him.x-nx/l*.35-ny/l*1.3*side; hopY=him.y-ny/l*.35+nx/l*1.3*side; }
            b.x=e.X()+(hopX-e.X())*hop; b.y=e.Y()+(hopY-e.Y())*hop; const double low=Land(b.x,b.y); b.z=z+.12+(low-z-.12)*hop+2.6*hop*(1.-hop)*.95; b.speed=hop<1.?2.2:0.; b.feel.alert=hop<1.?1.:0.;
            if(was<3.72 && crack>=3.72) Tell(Say::Mount,b.x,b.y,b.z,.4,Baby+hatching);
        }
    }
    if(crack>4.2) { hatched|=1<<hatching; b.what=Do::Follow; b.z=z; b.clock=0.; b.stuck=0.; hatching=-1; crack=0.; }
}

Dinos::Seat Dinos::Sits(int which,double far) const
{
    const Beast& b=all[size_t(std::clamp(which,0,Count-1))]; const dino::Rig& r=dino::Skeleton(b.breed);
    const double c=std::cos(b.body.Where().yaw),s=std::sin(b.body.Where().yaw);
    const auto way=[&](const dino::M3& m,V3 v) { const V3 d{m.m[0][0]*v.x+m.m[0][1]*v.y+m.m[0][2]*v.z,m.m[1][0]*v.x+m.m[1][1]*v.y+m.m[1][2]*v.z,m.m[2][0]*v.x+m.m[2][1]*v.y+m.m[2][2]*v.z}; return V3{-d.y*c+d.x*s,-d.y*s-d.x*c,d.z}; };
    if(b.what==Do::Slide) {
        V3 p=b.body.Slide(far); const V3 q=b.body.Slide(std::min(1.,far+.035)),o=b.body.Slide(std::max(0.,far-.035));
        V3 f{q.x-o.x,q.y-o.y,q.z-o.z}; double l=std::max(1.e-6,std::sqrt(f.x*f.x+f.y*f.y+f.z*f.z)); f={f.x/l,f.y/l,f.z/l};
        if(b.clock<TurnRound) {
            const dino::M3 m=b.body.Turn(b.body.head); const V3 w=way(m,{0.,-1.,0.}),t=b.body.World(b.body.head,{r.seat[0],r.seat[1],r.seat[2]}); const double k=Soft(b.clock/TurnRound);
            const double a0=std::atan2(w.y,w.x),a=a0+Turned(std::atan2(f.y,f.x)-a0)*k,ez=w.z+(f.z-w.z)*k,eh=std::sqrt(std::max(.01,1.-ez*ez));
            f={eh*std::cos(a),eh*std::sin(a),ez}; p={t.x+(p.x-t.x)*k,t.y+(p.y-t.y)*k,t.z+(p.z-t.z)*k};
        }
        const double h=std::max(1.e-6,std::hypot(f.x,f.y)); const V3 side{-f.y/h,f.x/h,0.}, up{f.y*side.z-f.z*side.y,f.z*side.x-f.x*side.z,f.x*side.y-f.y*side.x};
        return {p.x,p.y,p.z+.05,f.x,f.y,f.z,up.x,up.y,up.z};
    }
    const int bone=b.breed==Breed::Lang?b.body.head:b.body.Find("chest"); const dino::M3 m=b.body.Turn(bone);
    const V3 p=b.body.World(bone,{r.seat[0],r.seat[1],r.seat[2]}),f=way(m,{0.,-1.,0.}),u=way(m,{0.,0.,1.});
    return {p.x,p.y,p.z,f.x,f.y,f.z,u.x,u.y,u.z};
}

double Dinos::Pace() const { return on==None?0.:Sliding()?slideV:std::abs(all[size_t(mount)].speed); }

void Dinos::Carry(Game& g)
{
    const Seat s=Sits(); Pose& p=g.fleet[Foot];
    p.x=s.x; p.y=s.y; p.z=s.z-.25; p.yaw=std::atan2(s.fy,s.fx); p.pitch=p.bank=0.; p.speed=0.; p.vz=0.; g.airborne=false;
}

void Dinos::Drop(Game& g)
{
    if(on==None) return;
    Beast& b=all[size_t(mount)]; const Kin& k=Of(b); Pose p=g.fleet[Foot]; p.pitch=p.bank=p.speed=p.vz=0.;
    const bool neck=on==Neck; on=None; mount=-1; blobs.clear();
    // Beside it, where there is room.
    for(double r:{0.,.8,1.8,3.2}) for(double a:{1.57,-1.57,2.5,-2.5,.6,-.6,3.14}) {
        const double way=b.yaw+a,far=(neck?4.5:k.half*b.scale+1.1)+r+(std::abs(a)<1.?2.4:0.),x=b.x+far*std::cos(way),y=b.y+far*std::sin(way),z=g.Floor(x,y,b.z+1.6);
        if(z<.25 || std::abs(z-b.z)>2.2 || g.Obstructed(x,y,z+.05,.35)) continue;
        p.x=x; p.y=y; p.z=z; p.yaw=Turned(b.yaw+(a>0.?-.5:.5)); g.fleet[Foot]=p; goto down;
    }
    p.x=b.x+std::cos(b.yaw+1.57)*(k.half*b.scale+1.2); p.y=b.y+std::sin(b.yaw+1.57)*(k.half*b.scale+1.2); p.z=g.Floor(p.x,p.y,b.z+2.); g.fleet[Foot]=p;
down:
    b.what=Do::Look; b.clock=0.; b.wait=4.; b.met=20.; b.speed=0.; b.vz=b.tired=0.; b.stuck=0.;
    g.airborne=false; g.sound=Cue::Switch;
}

Dinos::Offer Dinos::Near(const Game& g) const
{
    if(!awake) return Offer::Nothing;
    if(on==Horns) return Offer::Off;
    if(on==Neck) return all[size_t(Lang)].what==Do::Top?Offer::Down:Offer::Nothing;
    if(g.active!=Foot || g.Swimming() || g.airborne) return Offer::Nothing;
    const Pose& p=g.fleet[Foot];
    const Beast& tall=all[size_t(Lang)];
    if(tall.what==Do::Bow && tall.clock>1.4) { const V3 q=tall.body.Mouth(); if(std::hypot(q.x-p.x,q.y-p.y)<4.2 && q.z<p.z+2.6) return Offer::Climb; }
    if(std::hypot(p.x-dino::Melons.X(),p.y-dino::Melons.Y())<4.8 && !melon.flies) { const Beast& r=all[size_t(Rex)]; if((r.what==Do::Sit || r.what==Do::Stand || r.what==Do::Walk) && std::hypot(r.x-p.x,r.y-p.y)<19. && metRex) return Offer::Melon; }
    for(int i=Tric;i<Stego;i++) if(!all[size_t(i)].taken && Gap(all[size_t(i)],p.x,p.y)<1.7 && std::abs(p.z-all[size_t(i)].z)<1.6) return Offer::Mount;
    for(int i=0;i<Count;i++) { const Beast& b=all[size_t(i)]; if(b.breed==Breed::Ptero || (b.breed==Breed::Baby && b.what!=Do::Follow && b.what!=Do::Home) || b.what==Do::Race) continue; if(b.stroke<=0. && b.breed!=Breed::Lang && Gap(b,p.x,p.y)<(b.breed==Breed::Rex?1.9:Small(b.breed)?1.:1.5)) return Offer::Stroke; }
    return Offer::Nothing;
}

bool Dinos::Use(Game& g)
{
    const Offer o=Near(g); const Pose& p=g.fleet[Foot];
    switch(o) {
    case Offer::Nothing: return on!=None;
    case Offer::Off: if(since>.5) Drop(g); return true;
    case Offer::Down: { Beast& b=all[size_t(Lang)]; if(b.clock>.4) { b.what=Do::Slide; b.clock=0.; slide=0.; slideV=.2; cheer=9.; const V3 h=b.body.Mouth(); Tell(Say::Whee,h.x,h.y,h.z,1.,-1); } return true; }
    case Offer::Climb: { Beast& b=all[size_t(Lang)]; on=Neck; mount=Lang; since=0.; turned=0.; b.what=Do::Lift; b.clock=0.; ++rides; const V3 h=b.body.Mouth(); Tell(Say::Song,h.x,h.y,h.z,1.,Lang); Tell(Say::Mount,p.x,p.y,p.z,1.,Lang); blobs.clear(); g.sound=Cue::Switch; return true; }
    case Offer::Mount: {
        int best=Tric; if(all[size_t(Tric)].taken || (!all[size_t(Tric+1)].taken && Gap(all[size_t(Tric+1)],p.x,p.y)<Gap(all[size_t(Tric)],p.x,p.y))) best=Tric+1;
        Beast& b=all[size_t(best)]; on=Horns; mount=best; since=0.; b.what=Do::Carry; b.clock=b.vz=b.tired=0.; b.call=0.; ++rides; ++mounts; Tell(Say::Mount,p.x,p.y,p.z,1.,best); const V3 h=b.body.Mouth(); Tell(Say::Snort,h.x,h.y,h.z,1.,best); blobs.clear(); g.sound=Cue::Switch; return true; }
    case Offer::Melon: {
        Beast& b=all[size_t(Rex)]; b.what=Do::Catch; b.clock=0.; b.speed=0.; melon={}; melon.flies=true; melon.x=p.x+.3*std::cos(p.yaw); melon.y=p.y+.3*std::sin(p.yaw); melon.z=p.z+1.05;
        // Where it opens its mouth: before it and a little lower than its head is.
        const double a=std::clamp(Turned(std::atan2(p.y-b.y,p.x-b.x)-b.yaw),-.8,.8)+b.yaw; juiceAt={b.x+4.*std::cos(a),b.y+4.*std::sin(a),b.z+3.5};
        melon.took=1.15; melon.vx=(juiceAt.x-melon.x)/melon.took; melon.vy=(juiceAt.y-melon.y)/melon.took; melon.vz=(juiceAt.z-melon.z)/melon.took+.5*9.81*melon.took;
        g.fleet[Foot].yaw=std::atan2(b.y-p.y,b.x-p.x); g.fleet[Foot].speed=0.; Tell(Say::Throw,p.x,p.y,p.z+1.,1.,-1); return true; }
    case Offer::Stroke: {
        int best=-1; double near=9.; for(int i=0;i<Count;i++) { const Beast& b=all[size_t(i)]; if(b.breed==Breed::Ptero || b.breed==Breed::Lang || b.stroke>0. || b.what==Do::Egg || b.what==Do::Crack) continue; const double q=Gap(b,p.x,p.y); if(q<near) { near=q; best=i; } }
        if(best<0) return false;
        Beast& b=all[size_t(best)]; b.stroke=StrokeLong; petting=StrokeLong; pats=best; const V3 h=b.body.Mouth(); Tell(b.breed==Breed::Baby?Say::Peep:b.breed==Breed::Klein?Say::Chirp:Say::Snort,h.x,h.y,h.z,b.scale,best);
        g.fleet[Foot].yaw=std::atan2(b.y-p.y,b.x-p.x); g.fleet[Foot].speed=0.; him.speed=0.; return true; }      // in the middle of a step too: he stops for it
    }
    return false;
}

void Dinos::Step(Game& g,const Control& c,double dt)
{
    const Pose& me=g.Player();
    const double out=std::hypot(me.x-dino::X,me.y-dino::Y);
    if(out>980.) { if(awake) { awake=false; on=None; mount=-1; blobs.clear(); } return; }
    if(!awake) Settle(g.weather.hour);
    clock+=dt; cheer=std::max(0.,cheer-dt); petting=him.speed>.6?0.:std::max(0.,petting-dt); juice=std::max(0.,juice-dt); nightly=g.weather.Night(); visit=out<330.?visit+dt:0.;
    him.x=me.x; him.y=me.y; him.z=me.z; him.yaw=me.yaw; him.foot=g.active==Foot && !Busy(); him.speed=Busy()?Pace():std::abs(me.speed); him.swims=g.Swimming();
    him.flies=(g.active!=Foot && g.airborne && g.Aloft()) || (g.active==Foot && g.airborne && (g.chute || g.skydive)); him.car=g.active!=Foot && !him.flies;
    him.size=g.active==Foot?(Busy()?1.3:.3):g.Ride().length*.5*.72;
    // The way he goes, every hand's breadth: for the little ones.
    if(!him.flies && !him.swims && (trail.empty() || std::hypot(trail[size_t((trailAt-1+int(trail.size()))%int(trail.size()))].x-him.x,trail[size_t((trailAt-1+int(trail.size()))%int(trail.size()))].y-him.y)>.35)) {
        constexpr int Long=260; if(int(trail.size())<Long) { trail.push_back({him.x,him.y,him.z}); trailAt=int(trail.size())%Long; } else { trail[size_t(trailAt)]={him.x,him.y,him.z}; trailAt=(trailAt+1)%Long; }
    }
    // The gate swings open for whoever comes, in good time, and shuts when nobody is there any more.
    {
        const double gx=me.x-dino::Gate.X(),gy=me.y-dino::Gate.Y(),d=std::hypot(gx,gy); const bool comes=d<std::max(27.,std::abs(me.speed)*3.4) && me.z<14.;
        if(comes && gate<.01) { ++opened; Tell(Say::Gate,dino::Gate.X(),dino::Gate.Y(),Ground+2.,1.,-1); }
        const double was=gate; gate=std::clamp(gate+dt*(comes?1./2.4:d>48.?-1./5.:0.),0.,1.);
        // The welcome: they come flying as soon as he is on the beach, and when the doors are halfway open the long-neck sings behind them.
        if(greet<0. && d<140. && !him.flies && nightly<.6) greet=30.;
        if(was<.5 && gate>=.5) { greet=greet>0.?std::max(greet,12.):greet; if(nightly<.6) { const Beast& b=all[size_t(Lang)]; Tell(Say::Song,b.x,b.y,b.z+12.*b.scale,1.,Lang); } }
        if(greet>0.) greet=std::max(1.e-9,greet-dt);
    }
    if(melon.flies) {
        melon.t+=dt; melon.x+=melon.vx*dt; melon.y+=melon.vy*dt; melon.vz-=9.81*dt; melon.z+=melon.vz*dt; melon.spin+=dt*7.;
        if(melon.t>=melon.took) { melon.flies=false; fed+=melon.his; }
    }
    if(out>560. && !him.flies) return;
    // The small ones: do they run along?
    {
        double x=0.,y=0.; int racing=0; for(int i=0;i<Kleins;i++) { const Beast& b=all[size_t(Klein+i)]; x+=b.x/Kleins; y+=b.y/Kleins; racing+=b.what==Do::Race; }
        const double d=std::hypot(him.x-x,him.y-y); raceOver-=dt;
        const bool land=Land(him.x,him.y)>-.34 && !him.flies && !him.swims;
        if(!racing && raceOver<0. && land && him.speed>3.1 && d<46. && nightly<.6) { for(int i=0;i<Kleins;i++) { Beast& b=all[size_t(Klein+i)]; b.what=Do::Race; b.clock=0.; b.stuck=0.; b.call=.2+Rand(); } ++races; first=0.; }
        if(racing) { first=him.speed<1.4?first+dt:0.; if(first>2.2 || d>75. || !land) { raceOver=d>75. || !land?14.:5.; for(int i=0;i<Kleins;i++) { Beast& b=all[size_t(Klein+i)]; if(b.what!=Do::Race) continue; b.what=Do::Look; b.clock=0.; b.wait=5.+3.*Rand(); b.met=20.; b.stuck=0.; } } }
    }
    Eggs(g,dt);
    for(int i=0;i<Count;i++) {
        Beast& b=all[size_t(i)]; if(b.led>=0 && i!=mount) continue;
        if(b.breed==Breed::Ptero) { Fly(g,b,i,dt); continue; }
        if(i==mount && on==Horns) Trot(g,c,b,dt);
        else if(i==Rex) King(g,b,dt);
        else if(i==Lang) Tall(g,c,b,dt);
        else if(b.breed==Breed::Baby) { if(b.what!=Do::Crack) Tag(g,b,i,dt); }
        else if(b.what==Do::Race) Race(g,b,i,dt);
        else {
            if(b.breed==Breed::Klein) {
                // Far from home after a race: back again, and where nobody looks it goes quickly.
                const double home=std::hypot(b.x-b.hx,b.y-b.hy), d=std::hypot(b.x-him.x,b.y-him.y);
                if(home>b.range+6. && b.what!=Do::Look) { b.feel={}; b.at.reach=0.; b.at.watching=false; if(d>95. || b.stuck>4.) { if(d>70.) { b.x=b.hx+3.*b.luck; b.y=b.hy+3.*(i-Klein)*.5; b.body.Forget(); b.stuck=0.; b.what=Do::Stand; b.wait=1.; } else { Stop(b,dt); b.stuck+=dt; if(b.stuck>9.) b.stuck=0.; } } else { b.what=Do::Walk; b.gx=b.hx; b.gy=b.hy; Walk(g,b,b.hx,b.hy,5.,4.,dt); } goto stood; }
                // He stands still: they come round him and look.
                if(him.foot && him.speed<.6 && d<17. && nightly<.6 && std::sin(clock*.11+.3*(i-Klein))>-.35 && b.stroke<=0.) {
                    const double a=(i-Klein)*2.*Pi/Kleins+.7,r=2.5+.35*((i-Klein)%3),tx=him.x+r*std::cos(a),ty=him.y+r*std::sin(a);
                    b.feel={}; b.at.reach=0.; Look(b,1.);
                    if(Land(tx,ty)>.3 && Walk(g,b,tx,ty,std::clamp(d*.6,1.4,5.),.5,dt)) { const double e=Turned(std::atan2(him.y-b.y,him.x-b.x)-b.yaw); if(std::abs(e)>.3) b.yaw=Turned(b.yaw+std::clamp(e*3.,-3.,3.)*dt); b.feel.happy=std::sin(clock*1.1+i)>.35?1.:0.; b.feel.alert=.4; if((b.call-=dt)<0.) { b.call=2.5+5.*Rand(); b.feel.open=1.; Tell(Say::Chirp,b.x,b.y,b.z+.8,b.scale,i); } }
                    b.what=Do::Stand; b.wait=1.; goto stood;
                }
            }
            Tread(g,b,i,dt);
        }
    stood:
        if(Small(b.breed) && him.foot && b.stroke<=0. && b.what!=Do::Egg && b.what!=Do::Crack && !him.flies) {
            const double dx=b.x-him.x,dy=b.y-him.y,d=std::hypot(dx,dy),miss=.45-Gap(b,him.x,him.y); if(miss>0. && d>1.e-3) { const double off=std::min(miss,7.5*dt); Pose from; from.x=b.x; from.y=b.y; from.z=b.z; if(!g.Hits(from,b.x+dx/d*off,b.y+dy/d*off,b.z+.12,.15)) { b.x+=dx/d*off; b.y+=dy/d*off; } }
        }
        // Out of the way of his wheels, whatever it was doing.
        if(Small(b.breed) && (him.car || on==Horns) && him.speed>.4) {
            const double co=std::cos(him.yaw),si=std::sin(him.yaw),dx=b.x-him.x,dy=b.y-him.y,lx=dx*co+dy*si,ly=dy*co-dx*si,hl=on==Horns?3.1:him.size/.72,hw=1.70+.32*b.scale;
            if(lx>-hl-.5 && lx<hl+.9+him.speed*.42 && std::abs(ly)<hw) { const double out1=(ly<0.?-1.:1.)*std::min(11.*dt,hw-std::abs(ly)); Pose from; from.x=b.x; from.y=b.y; from.z=b.z; const double x=b.x-si*out1,y=b.y+co*out1; if(!g.Hits(from,x,y,b.z+.12,.2)) { b.x=x; b.y=y; } }
        }
        if(b.what!=Do::Crack) { const double z=i==mount && on==Horns?g.Floor(b.x,b.y,b.z+1.3):Land(b.x,b.y); b.z=std::abs(z-b.z)>1.5?z:Go(b.z,z,14.,dt); }
        if(!Busy() || i!=mount) closest=std::min(closest,b.breed==Breed::Baby || him.flies?99.:Gap(b,him.x,him.y)-him.size);
    }
}

// Once for every picture: where they are goes to the bones, and what is solid is measured again.
void Dinos::Show(Game& g,double dt)
{
    if(!awake) return;
    blobs.clear(); beatAt++;
    for(int i=0;i<Count;i++) {
        Beast& b=all[size_t(i)]; if(b.breed==Breed::Baby && b.what==Do::Egg) continue;
        const double d=std::hypot(b.x-him.x,b.y-him.y); b.lag+=dt;
        if(d>300. && i!=mount && ((beatAt+i)&1)) continue;
        dino::Place p=b.at; p.x=b.x; p.y=b.y; p.z=b.z; p.yaw=b.yaw; p.scale=b.scale; p.speed=b.speed; p.pitch=b.pitch; p.bank=b.bank; p.flying=b.breed==Breed::Ptero;
        const bool jumps=((i==mount && on==Horns) || b.led>=0) && b.tired>0.; if(jumps) { p.z+=b.tired; p.flying=true; }
        const int falls=b.body.falls, beats=b.body.beats; const bool built=i==mount || b.what==Do::Follow || b.what==Do::Race;
        if(built) b.body.Step(p,b.feel,b.lag,[&](double x,double y) { return g.Floor(x,y,b.z+.8*b.scale*b.body.high); });
        else b.body.Step(p,b.feel,b.lag,[&](double x,double y) { return Land(x,y); });
        b.lag=0.;
        if(!Small(b.breed) && d<130.) for(int f=std::max(falls,b.body.falls-2);f<b.body.falls;f++) { const V3 q=b.body.fallAt[f&3]; Tell(Say::Step,q.x,q.y,q.z,b.body.fallHard[f&3]*b.body.high*b.scale*.29,i); }
        (void)beats;
        if(d>170. || i==mount || Small(b.breed) || b.breed==Breed::Ptero) continue;
        const double c=std::cos(b.yaw),s=std::sin(b.yaw),k=b.scale; const auto disc=[&](double ahead,double r,double high) { blobs.push_back({b.x+c*ahead*k,b.y+s*ahead*k,r*k,b.z-1.,b.z+high*k}); };
        if(b.breed==Breed::Lang || b.breed==Breed::Rex) {
            for(int f=0;f<b.body.feet;f++) if(b.body.planted[f]) blobs.push_back({b.body.foot[f].x,b.body.foot[f].y,(b.breed==Breed::Lang?.55:.46)*k,b.z-1.,b.z+3.*k});
            if(b.body.now.lie>.4 || b.body.now.sit>.4) for(double a:{1.2,-.4,-1.8}) disc(a*(b.breed==Breed::Lang?1.7:1.),b.breed==Breed::Lang?1.6:.95,3.);
            if(b.breed==Breed::Lang) for(const char* n:{"tail4","tail5","tail6"}) { const int t=b.body.Find(n); const dino::Joint& j=dino::Skeleton(b.breed).joint[t]; const V3 q=b.body.World(t,{j.x,j.y,j.z}); blobs.push_back({q.x,q.y,.34*k,q.z-1.,q.z+.3*k}); }
        } else { disc(1.9,.50,2.2); disc(.8,.86,2.5); disc(-.7,.86,2.5); disc(-2.1,.36,2.); }
    }
    if(gate<.4) { const double open=dino::Gate.X(); for(double a=-GateHalf+.6;a<GateHalf;a+=.9) blobs.push_back({open+a,dino::Gate.Y(),.45,Ground-1.,Ground+5.}); }
    if(on!=None) { since+=0.; Carry(g); }
    Framed(g);
}

// While he strokes one, throws a melon, is roared at or invited up a neck, that beast belongs in the picture with him: the view
// comes round calmly and a big one is seen from further back. Only while he stands still; the mouse and the keys always win.
void Dinos::Framed(Game& g) const
{
    if(!him.foot || him.flies || him.swims || him.speed>.8 || g.framing.share>0. || g.framing.hold) return;
    int who=-1; double most=6.;
    const Beast& king=all[size_t(Rex)]; const Beast& tall=all[size_t(Lang)];
    if(petting>0. && pats>=0) who=pats;
    else if(king.what>=Do::Roar && king.what<=Do::Cheer && king.what!=Do::Sit) { who=Rex; most=9.; }
    else if(tall.what==Do::Bow) { who=Lang; most=8.; }
    if(who<0) return;
    const Beast& b=all[size_t(who)]; const bool small=Small(b.breed);
    // Where its head is when it does nothing: the picture does not nod along.
    double x=b.x+(small?.25:1.6)*b.scale*std::cos(b.yaw),y=b.y+(small?.25:1.6)*b.scale*std::sin(b.yaw),up=small?.55*b.scale:b.breed==Breed::Rex?3.4:1.7;
    if(who==Lang) { const V3 q=b.body.Mouth(); x=q.x; y=q.y; up=3.2; }
    const double dx=x-him.x,dy=y-him.y,d=std::hypot(dx,dy); if(d>32. || d<.2) return;
    const double k=std::min(1.,most/d);
    Framing& f=g.framing; f.x=him.x+dx*k; f.y=him.y+dy*k; f.z=him.z+up; f.share=.62;
    f.range=small?-.5:b.breed==Breed::Rex || who==Lang?2.6:1.4; f.pitch=small?.04:-.06;
}

bool Dinos::Solid(double x,double y,double z,double radius,double tall,const Pose* from) const
{
    if(blobs.empty() || !dino::Near(x,y)) return false;
    for(const Blob& b:blobs) {
        const double r=b.r+radius,dx=x-b.x,dy=y-b.y;
        if(std::abs(dx)>r || std::abs(dy)>r || z>b.high || z+tall<b.low || dx*dx+dy*dy>=r*r) continue;
        if(from) { const double was=std::hypot(from->x-b.x,from->y-b.y); if(was<r && std::hypot(dx,dy)>=was-1.e-9) continue; }
        return true;
    }
    return false;
}

// ---- The picture. Behind him and above the beast; from over his shoulder up on the head; and along with him down the back.
void DinoView::Step(const Game& g,const Dinos& d,double dx,double dy,double dt,bool fresh)
{
    if(!d.Busy()) return;
    const Dinos::Seat s=d.Sits(); const Dinos::Beast& b=d.all[size_t(d.mount)];
    const int now=d.on==Dinos::Horns?0:d.Sliding()?2:1;
    if(dx!=0. || dy!=0.) still=0.; else still+=dt;
    if(fresh) { lookX=lookY=0.; still=9.; way=std::atan2(s.fy,s.fx); swing=beam=0.; fx=s.x; fy=s.y; fz=s.z; mode=now; back=now==0?7.2:5.4; rise=now==0?2.6:1.9; }
    lookX=std::clamp(lookX+dx,-3.1,3.1); lookY=std::clamp(lookY+dy,-.95,.8);
    if(still>1.8 && (now!=1 || still>6.)) { const double k=1.-std::exp(-dt*1.6*Soft((still-1.8)/1.4)); lookX-=lookX*k; lookY-=lookY*k; }
    mode=now;
    double heading=now==0?b.yaw:std::atan2(s.fy,s.fx);
    if(now==2 && b.clock<TurnRound) { const V3 u=b.body.Slide(.02),v=b.body.Slide(.14); heading=std::atan2(v.y-u.y,v.x-u.x); }      // where he will look when he has turned round
    const double calm=now==2?Soft(b.clock/.9):1.;
    if(now==0) { const double by=Turned(heading-way)*(1.-std::exp(-dt*2.6)); way=Turned(way+by); swing=by/std::max(1.e-4,dt); }
    else {
        // Up on her head he turns right round before he slides: the picture swings along with him, and never whips.
        // Down her neck he is seen from the side, for in front of him is her head; over her back the picture comes round behind him.
        if(now==1) beam=0.; else if(beam==0.) {
            // From the side where no tree stands in the way; with room on both, the shortest way round.
            double room[2]={9.,9.}; const double hx=d.all[size_t(d.mount)].x,hy=d.all[size_t(d.mount)].y;
            for(int k=0;k<2;k++) for(double t:{.0,.5,1.}) { const double a=heading+(k?1.:-1.)*1.35,x1=s.x+(hx-s.x)*t-8.*std::cos(a),y1=s.y+(hy-s.y)*t-8.*std::sin(a); for(const dino::Leaves& q:dino::Trees()) room[k]=std::min(room[k],std::hypot(x1-q.x,y1-q.y)); }
            beam=std::abs(room[0]-room[1])>1.?(room[1]>room[0]?1.:-1.):Turned(heading-way)>0.?-1.:1.;
        }
        const double e=Turned(heading+beam*(1.35-.95*Soft((d.slide-.34)/.36))-way);
        const double w=now==1?2.2:2.6+3.*Soft((b.clock-1.6)/1.5); swing+=(w*w*e*(now==2?Soft(b.clock/.6):1.)-2.*w*swing)*dt; way=Turned(way+swing*dt);
    }
    // Its steps rock him, not the picture.
    firm+=((now==2?14.:now==0?9.:5.)-firm)*(fresh?1.:1.-std::exp(-dt*1.6)); const double hold=1.-std::exp(-dt*firm); const double wx=now==0?b.x-.4*std::cos(b.yaw):s.x,wy=now==0?b.y-.4*std::sin(b.yaw):s.y,wz=now==0?b.z+2.9+.6*b.tired:s.z+.35;
    fx+=(wx-fx)*(now==0?1.-std::exp(-dt*22.):hold); fy+=(wy-fy)*(now==0?1.-std::exp(-dt*22.):hold); fz+=(wz-fz)*(1.-std::exp(-dt*(now==0?5.:std::min(12.,firm))));
    const double pace=d.Pace(), farther=now==0?7.4+.16*pace:now==1?6.0:8.2-2.6*Soft((d.slide-.4)/.4), higher=now==0?1.75:now==1?1.55:1.7;
    back+=(farther-back)*(1.-std::exp(-dt*1.6*calm)); rise+=(higher-rise)*(1.-std::exp(-dt*1.6*calm));
    tilt+=((now==0?-.17:now==1?-.20:-.24-.10*Soft((d.slide-.4)/.4))-tilt)*(fresh?1.:1.-std::exp(-dt*1.8*calm)); yaw=way+lookX; const double low=tilt+lookY;
    const double ex=std::cos(yaw)*std::cos(low),ey=std::sin(yaw)*std::cos(low),ez=std::sin(low);
    x=fx-ex*back; y=fy-ey*back; z=fz+rise*.55-ez*back;
    // Up there the leaves she eats are close by: the camera leans out round their crowns.
    double px=0.,py=0.;
    if(now!=0) for(const dino::Leaves& t:dino::Trees()) {
        const double cx=x+ax-t.x,cy=y+ay-t.y,r=std::hypot(cx,cy),up=z-Terrain(t.x,t.y),room=6.6*Soft((up-.15*t.high)/3.)*Soft((t.high+3.-up)/2.);
        if(r<room) { const double k=(room-r)/std::max(.3,r); px+=cx*k; py+=cy*k; }
    }
    if(fresh) { ax=px; ay=py; vx=vy=0.; px=py=0.; }
    const bool push=px!=0. || py!=0.; const double w=push?5.5:1.2,tx=push?ax+px:0.,ty=push?ay+py:0.;
    vx+=(w*w*(tx-ax)-2.*w*vx)*dt; vy+=(w*w*(ty-ay)-2.*w*vy)*dt; ax+=vx*dt; ay+=vy*dt;
    x+=ax; y+=ay; if(std::abs(ax)+std::abs(ay)>1.e-3) yaw=std::atan2(fy-y,fx-x);
    z=std::max(z,g.Floor(x,y,z+1.)+.7); pitch=std::atan2(fz+rise*.45-z,back*std::cos(low)); if(now!=0) pitch=std::max(pitch,-1.1);
    fov+=((now==0?80.+.6*pace:now==1?84.:86.)-fov)*(fresh?1.:1.-std::exp(-dt*2.5));
}
}
