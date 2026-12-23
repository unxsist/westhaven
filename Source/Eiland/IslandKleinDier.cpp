#include "IslandSim.h"
#include "IslandKleinIn.h"
#include <algorithm>
#include <cmath>

// Whatever carries him while he is eight centimetres tall: his own dog, that is as high as a house now, a beetle, a ladybird that flies. See IslandKleinIn.h.
namespace island
{
namespace klein
{
namespace
{
constexpr double Half=3.14159265358979323846;
double Mix(double a,double b,double k) { return a+(b-a)*k; }
double Zacht1(double k) { k=std::clamp(k,0.,1.); return k*k*(3.-2.*k); }
double Traag(double rate,double dt) { return 1.-std::exp(-rate*dt); }
// Can the dog stand there? It keeps its own size, so the walls of everybody else hold for it.
bool HondPast(const Game& g,double x,double y,double z,double& floor)
{
    floor=g.Stand(x,y,z+.35); return std::abs(floor-z)<.45 && !g.Obstructed(x,y,floor+.05,.24,.75) && Water(g,x,y)<floor+.15;
}
// One step for it: straight on, or else a little to the side of that.
bool HondStap(const Game& g,Pet& dog,double heading,double v,double dt,double draai)
{
    dog.yaw=Wrap(dog.yaw+std::clamp(Wrap(heading-dog.yaw),-draai*dt,draai*dt)); const double far=v*dt; if(far<=1e-9) return true;
    for(const double off:{0.,.35,-.35,.8,-.8,1.3,-1.3}) { double f; const double a=dog.yaw+off,x=dog.x+std::cos(a)*far,y=dog.y+std::sin(a)*far; if(!HondPast(g,x+std::cos(a)*.16,y+std::sin(a)*.16,dog.z,f) || !HondPast(g,x,y,dog.z,f)) continue; dog.x=x; dog.y=y; dog.z=Mix(dog.z,f,Traag(14.,dt)); if(off!=0.) dog.yaw=Wrap(dog.yaw+off*std::min(1.,dt*4.)); return off==0.; }
    return false;
}
}

// Where the tip of its nose is: the picture knows it, and else about there.
P3 Hond1::Neus(const Pet& dog) const
{
    const double c=std::cos(dog.yaw),s=std::sin(dog.yaw); double ax=.62,ay=0.,az=ligt>.5?.22:.50; if(dog.mouthAge<.5) { ax=dog.mouthX; ay=dog.mouthY; az=dog.mouthZ; } return {dog.x+ax*c-ay*s,dog.y+ax*s+ay*c,dog.z+az};
}

bool Hond1::Step(Game& g,Pet& dog,double dt)
{
    const Klein& me=g.klein; const Pose& p=g.fleet[Foot]; const bool hier=me.Muisje() && me.in && g.active==Foot && OpKaart(p.x,p.y);
    if(!hier) { if(mijn) { mijn=false; dog.Place(g,dog.x,dog.y,dog.z,dog.yaw); } return false; }
    if(!mijn) {
        // It only comes when it was with him: walking about, or just lost from sight.
        if(dog.where==Pet::Where::Home || !dog.met || dog.aloft) return false;
        double f; bool good=dog.where==Pet::Where::Walking && std::hypot(dog.x-p.x,dog.y-p.y)<14. && HondPast(g,dog.x,dog.y,dog.z,f);
        for(int n=0;n<60 && !good;n++) { const double a=n*2.4,d=1.6+.06*n,x=p.x+d*std::cos(a),y=p.y+d*std::sin(a); if(HondPast(g,x,y,p.z,f)) { dog.Place(g,x,y,f,std::atan2(p.y-y,p.x-x)); good=true; } }
        if(!good) return false;
        mijn=true; ligt=stil=vast=0.; dog.ride=-1; dog.where=Pet::Where::Walking; dog.doing=Pet::Doing::Nothing; dog.pitch=dog.bank=dog.vz=0.; dog.carry=-1;
    }
    dog.where=Pet::Where::Walking; dog.unseen=false; Rit& r=me.in->rit; Zit1& zit=me.in->zit; const P3 neus=Neus(dog);
    if(zit.op==Zit1::Hond) {
        // Up on its nose: it goes where he looks, as fast as he likes, and it is ever so careful with him.
        const Control& c=toets; const double ahead=std::clamp(c.go,0.,1.)-std::clamp(c.brake,0.,1.),side=std::clamp(c.steer,-1.,1.),move=std::min(1.,std::hypot(ahead,side)); ligt=Approach(ligt,0.,dt*1.4);
        const double want=ligt>.35?0.:move*(c.boost?3.9:2.0); dog.speed=Approach(dog.speed,want,dt*(want>dog.speed?3.:6.));
        const bool vrij=HondStap(g,dog,move>.05?c.viewYaw+std::atan2(side,ahead):dog.yaw,dog.speed,dt,2.6); if(!vrij) dog.speed=std::min(dog.speed,1.1);
        dog.mood.lie=Zacht1(ligt); dog.mood.happy=.8; dog.mood.wag=.7; dog.mood.head=std::clamp(dog.speed*.12,0.,.4); dog.mood.pant=dog.speed>2.5?.6:.15; return true;
    }
    // Else it looks for him, lies down with its nose near him and keeps still: he is so small.
    const double dx=p.x-dog.x,dy=p.y-dog.y,d=std::hypot(dx,dy),to=std::atan2(dy,dx),hoogte=std::abs(p.z-dog.z); const bool auto1=r.Bezig(); snuf=std::max(0.,snuf-dt); zoek=std::max(0.,zoek-dt);
    const double ver=auto1?1.9:1.02; const bool wil=d>ver+.35 && zoek<=0. && (hoogte<1.4 || d>2.6);
    if(gaat?d>ver+.04 && zoek<=0.:wil) {
        gaat=true; stil=0.; ligt=Approach(ligt,0.,dt*2.); const double v=ligt>.3?0.:std::min(d>4.?3.6:1.7,.5+1.4*(d-ver)); dog.speed=Approach(dog.speed,v,dt*4.); const double x0=dog.x,y0=dog.y; HondStap(g,dog,to,dog.speed,dt,3.4);
        vast=std::hypot(dog.x-x0,dog.y-y0)<.3*dog.speed*dt+1e-6 && ligt<=.3?vast+dt:0.; if(vast>1.2) { vast=0.; zoek=3.; gaat=false; }
        dog.mood.wag=.6; dog.mood.sniff=d<2.2?.5:0.;
    } else {
        gaat=false; dog.speed=Approach(dog.speed,0.,dt*6.); stil+=dt; const double weg=Wrap(to-dog.yaw); if(std::abs(weg)>.28 && d>.5) dog.yaw=Wrap(dog.yaw+std::clamp(weg,-dt*1.3,dt*1.3));
        // Too near its paws: it takes a step back.
        if(d<.62 && hoogte<.5) { double f; const double x=dog.x-std::cos(to)*dt*.7,y=dog.y-std::sin(to)*dt*.7; if(HondPast(g,x,y,dog.z,f)) { dog.x=x; dog.y=y; dog.speed=.2; } }
        ligt=Approach(ligt,stil>.5 && d<2.6?1.:0.,dt*1.1); dog.mood.lie=Zacht1(ligt); dog.mood.wag=d<2.2?.9:.25; dog.mood.happy=d<1.6?.7:.2;
        // Now and then a big careful sniff at him.
        if(ligt>.9 && std::hypot(neus.x-p.x,neus.y-p.y)<.7 && (volgende-=dt)<0.) { volgende=5.5+3.*std::abs(std::sin(dog.clock)); snuf=1.4; ++snuffels; }
        dog.mood.sniff=snuf>0.?1.:0.;
    }
    dog.looks=true; dog.lookX=p.x; dog.lookY=p.y; dog.lookZ=p.z+.04; return true;
}

bool Hond1::Dicht(const Game& g,const P3& p) const
{
    if(!mijn) return false;
    const P3 n=Neus(g.pet); return ligt>.6 && std::hypot(n.x-p.x,n.y-p.y)<.42 && std::abs(n.z-p.z)<.45;
}

// ---- Beetles and ladybirds. The place of each is where it lives; there it walks about, and there it goes back to when he has got off.
const std::vector<Woning>& Woningen()
{
    static const std::vector<Woning> all={
#include "IslandKleinDieren.inl"
    };
    return all;
}
void Beesten::Zet(const Game& g)
{
    vers=false; all.clear(); int n=0; for(const Woning& w:Woningen()) { Beest1 b; b.soort=w.soort; b.at=w.plek.Echt(); b.thuis=b.at; const Voel v=FeelAls(g,b.at.x,b.at.y,b.at.z+.03,Vorm(b.soort)); if(v.floor>-1e8 && std::abs(v.floor-b.at.z)<.6) b.at.z=v.floor; b.yaw=n*2.1; b.t=n*.7; all.push_back(b); ++n; }
}
Vorm1 Beesten::Vorm(int soort) { return soort==Woning::Neushoorn?Vorm1{.052,.05,.10,Muis}:Vorm1{.050,.04,.09,Muis}; }

int Beesten::Bij(const P3& p) const
{
    int best=-1; double near=.20; for(size_t i=0;i<all.size();i++) { const Beest1& b=all[i]; const double d=std::hypot(p.x-b.at.x,p.y-b.at.y); if(d<near && std::abs(p.z-b.at.z)<.12 && b.hoog<.05) { near=d; best=int(i); } } return best;
}
P3 Beesten::Rug(int i) const { const Beest1& b=all[size_t(i)]; const double c=std::cos(b.yaw),s=std::sin(b.yaw),z=b.soort==Woning::Neushoorn?.066:.058; return {b.at.x-.008*c,b.at.y-.008*s,b.at.z+z}; }

void Beesten::Loop(const Game& g,Beest1& b,double heading,double v,double dt,double draai)
{
    b.yaw=Wrap(b.yaw+std::clamp(Wrap(heading-b.yaw),-draai*dt,draai*dt)); b.v=Approach(b.v,v,dt*(v>b.v?3.2:5.)); const Vorm1 vorm=Vorm(b.soort); double x=b.at.x+std::cos(b.yaw)*b.v*dt,y=b.at.y+std::sin(b.yaw)*b.v*dt; const double x0=b.at.x,y0=b.at.y; Voel f;
    for(int k=0;k<4;k++) { f=FeelAls(g,x,y,b.at.z,vorm); if(f.deep<=1e-7) break; x+=f.nx*f.deep; y+=f.ny*f.deep; }
    if(f.deep>.02 || Water(g,x,y)>b.at.z+.02) { x=x0; y=y0; b.v*=.3; f=FeelAls(g,x,y,b.at.z,vorm); }
    b.geblokt=std::hypot(x-x0,y-y0)<.35*b.v*dt?b.geblokt+dt:0.; b.at.x=x; b.at.y=y; b.poot+=std::hypot(x-x0,y-y0);
    const double floor=f.floor>-1e8?f.floor:b.at.z; if(b.hoog<=0.) { if(b.at.z>floor+.03) { b.val+=4.*dt; b.at.z=std::max(floor,b.at.z-b.val*dt); } else { b.val=0.; b.at.z=Mix(b.at.z,floor,Traag(22.,dt)); } } b.vloer=floor;
}

void Beesten::Step(Game& g,int zijn,const Control& c,double dt)
{
    if(vers) Zet(g);
    const Pose& he=g.fleet[Foot];
    for(size_t i=0;i<all.size();i++) {
        Beest1& b=all[i]; b.t+=dt; const bool kan=b.soort==Woning::Lieveheer;
        if(const Vriend* vr=g.words.on?g.klein.in->samen.Op(OpIets+Zit1::Beest,int(i)):nullptr; vr && int(i)!=zijn) {
            // A friend rides it: it is where he is.
            const double w=std::atan2(vr->ahead.y,vr->ahead.x),x=vr->at.x+.008*std::cos(w),y=vr->at.y+.008*std::sin(w),z=vr->at.z-(kan?.058:.066); const double ver=std::hypot(x-b.at.x,y-b.at.y); b.v=ver<.3?b.v+(std::min(3.,ver/std::max(1e-6,dt))-b.v)*Traag(9.,dt):0.; b.poot+=ver<.3?ver:0.; b.at={x,y,z}; b.yaw=w; const Voel f=FeelAls(g,x,y,z,Vorm(b.soort)); b.vloer=f.floor>-1e8?f.floor:z; b.hoog=std::max(0.,z-b.vloer); b.vliegt=kan && b.hoog>.02; if(!b.vliegt) b.hoog=0.;
        } else if(int(i)==zijn) {
            const double ahead=std::clamp(c.go,0.,1.)-std::clamp(c.brake,0.,1.),side=std::clamp(c.steer,-1.,1.),move=std::min(1.,std::hypot(ahead,side)),want=move>.05?c.viewYaw+std::atan2(side,ahead):b.yaw;
            // A ladybird: the space bar and it flies; hold it to go up. Let go and it comes down by itself, ever so softly.
            const bool op=kan && (c.up>.5 || c.jump); if(op && !b.vliegt) { b.vliegt=true; b.vz=.35; ++b.gevlogen; }
            Loop(g,b,want,b.vliegt?move*(c.boost?3.0:1.9):move*(b.soort==Woning::Neushoorn?(c.boost?2.1:1.35):(c.boost?1.1:.7)),dt,b.vliegt?2.6:4.2);
            if(b.vliegt) {
                b.vz=Approach(b.vz,op?.85:-.24,dt*2.4); const Voel v=FeelAls(g,b.at.x,b.at.y,b.at.z,Vorm(b.soort)); double z=b.at.z+b.vz*dt; if(z+.11>v.roof) { z=std::max(b.at.z-.2*dt,v.roof-.11); b.vz=std::min(b.vz,0.); }
                const double most=std::max(v.floor,HomeZ)+9.; if(z>most) { z=most; b.vz=0.; } b.at.z=z; b.hoog=z-v.floor; if(b.hoog<=.004 && b.vz<=0.) { b.at.z=v.floor; b.hoog=0.; b.vliegt=false; b.vz=0.; }
            }
        } else {
            if(b.vliegt) { b.at.z-=.35*dt; const Voel v=FeelAls(g,b.at.x,b.at.y,b.at.z,Vorm(b.soort)); if(b.at.z<=v.floor+.003) { b.at.z=v.floor; b.vliegt=false; b.hoog=0.; } else b.hoog=b.at.z-v.floor; }
            const double d=std::hypot(he.x-b.at.x,he.y-b.at.y); if(d>14.) continue;
            // He is near: it stands still and turns its head to him. Else it pokes about where it lives, or walks home.
            const double weg=std::hypot(b.thuis.x-b.at.x,b.thuis.y-b.at.y); if(d<.42) { Loop(g,b,std::atan2(he.y-b.at.y,he.x-b.at.x)+Half*.5,0.,dt,1.2); continue; }
            if((b.keuze-=dt)<0. || b.geblokt>.4) { b.keuze=1.5+2.5*std::abs(std::sin(b.t*3.7+double(i))); b.wil=weg>1.1?std::atan2(b.thuis.y-b.at.y,b.thuis.x-b.at.x)+(b.geblokt>.4?1.4*std::sin(b.t*5.):0.):b.yaw+2.4*std::sin(b.t*2.3+double(i)*1.9); b.gaat=weg>1.1 || std::sin(b.t*1.3+double(i))>-.25; b.geblokt=0.; }
            Loop(g,b,b.wil,b.gaat && !b.vliegt?.16:0.,dt,1.6);
        }
        b.vleugel=Approach(b.vleugel,b.vliegt?1.:0.,dt*6.); b.helt+=(std::clamp(Wrap(b.yaw-b.yaw0)/std::max(1e-6,dt)*.12*b.v,-.6,.6)-b.helt)*Traag(5.,dt); b.yaw0=b.yaw;
    }
}
}

bool Klein::Hond(Game& g,Pet& dog,double dt)
{
    if(!in) return false;
    const bool mijn=in->hond.Step(g,dog,dt); if(mijn && in->zit.op==klein::Zit1::Hond) in->Zitten(g,in->hond.toets,0.); return mijn;      // it has just moved: so has he
}
}
