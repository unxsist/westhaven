// The climbing trees on the cliffs of the Old Fire Mountain, high over the lagoon: four giant trees with a floor of planks, rope ways between them, a swing over the
// edge, handholds up every trunk; and any cliff in the world, if he keeps pushing against it. Whoever lets go or walks off the edge floats down.
#include "IslandTochtKern.h"

namespace island::tocht
{
const Boom::Huis& Boom::Van(int nr)
{
    static const std::array<Huis,size_t(Huizen)> all=[] { static const double k[Huizen][4]={{2641.5,2731.9,13.5,6.6},{2634.8,2785.9,12.6,5.2},{2621.8,2837.9,13.3,5.2},{2591.5,2722.5,12.7,6.4}}; std::array<Huis,size_t(Huizen)> v; for(int i=0;i<Huizen;i++) v[size_t(i)]={{k[i][0],k[i][1],Terrain(k[i][0],k[i][1])+k[i][2]},k[i][3]}; return v; }();
    return all[size_t(std::clamp(nr,0,Huizen-1))];
}
constexpr double StamR=1.35;
const Boom::Stam& Boom::Klimt(int nr)
{
    // On the side where the ground is highest, so that he stands there well and has the shortest way up; but not where he would come up against the wall of the hut.
    static const std::array<Stam,size_t(Stammen)> all=[] { std::array<Stam,size_t(Stammen)> v; for(int i=0;i<Stammen;i++) { const V m=Van(i).at; double best=-1.e9,w=0.; for(int a=0;a<24;a++) { bool hut=false; for(const Hut& q:Hut_) hut=hut || (q.huis==i && std::abs(Rond(a*.2618-q.hoek))<1.05); if(hut) continue; if(const double h=Terrain(m.x+std::cos(a*.2618)*2.1,m.y+std::sin(a*.2618)*2.1);h>best) { best=h; w=a*.2618; } } v[size_t(i)]={{m.x,m.y,best},StamR,m.z-best,w}; } return v; }();
    return all[size_t(std::clamp(nr,0,Stammen-1))];
}
const Boom::Richel& Boom::Rots_(int nr)
{
    static const std::array<Richel,size_t(Huizen)> all=[] { std::array<Richel,size_t(Huizen)> v; for(int i=0;i<Huizen;i++) { const V m=Van(i).at; double laag=1.e9,gx=0.,gy=0.; for(int a=0;a<8;a++) laag=std::min(laag,Terrain(m.x+std::cos(a*.785)*1.9,m.y+std::sin(a*.785)*1.9)); for(int a=0;a<16;a++) { const double w=a*.3926991,h=Terrain(m.x+std::cos(w)*4.,m.y+std::sin(w)*4.); gx+=std::cos(w)*h; gy+=std::sin(w)*h; } v[size_t(i)]={{m.x,m.y,laag-.35},i%2?5.45:5.,std::atan2(-gy,-gx)}; } return v; }();
    return all[size_t(std::clamp(nr,0,Huizen-1))];
}
double Boom::Steen(double x,double y)
{
    double f=Terrain(x,y); if(x<2575. || x>2675. || y<2705. || y>2862.) return f;
    for(int i=0;i<Huizen;i++) { const Richel& q=Rots_(i); const double d=std::hypot(x-q.voet.x,y-q.voet.y); if(d<q.r+1.6) f=std::max(f,q.voet.z+RichelZ-(d<q.r-.2?0.:(d-q.r+.2)*9.)); }      // its side as steep as a height can be
    return f;
}
const Boom::Touw& Boom::Lijn(int nr)
{
    static const std::array<Touw,size_t(Touwen)> all=[] { std::array<Touw,size_t(Touwen)> v; for(int i=0;i<Touwen;i++) { const Huis &a=Van(i),&b=Van(i+1); const double w=std::atan2(b.at.y-a.at.y,b.at.x-a.at.x); v[size_t(i)]={{a.at.x+std::cos(w)*(a.r-.7),a.at.y+std::sin(w)*(a.r-.7),a.at.z+3.3},{b.at.x-std::cos(w)*(b.r-1.7),b.at.y-std::sin(w)*(b.r-1.7),b.at.z+2.7},0.}; v[size_t(i)].zak=std::hypot(v[size_t(i)].naar.x-v[size_t(i)].van.x,v[size_t(i)].naar.y-v[size_t(i)].van.y)*.03; } return v; }();
    return all[size_t(std::clamp(nr,0,Touwen-1))];
}
double Boom::Lang(int i) { return Weg(Lijn(i).van,Lijn(i).naar); }
V Boom::OpTouw(int i,double t) { const Touw& q=Lijn(i); V p=Plus(q.van,Plus(q.naar,q.van,-1.),t); p.z-=q.zak*4.*t*(1.-t); return p; }
const Boom::Schommel& Boom::Zwaai(int nr)
{
    // Side by side on a long branch over the edge of the cliff: swinging out there is nothing below him but the bay.
    static const std::array<Schommel,size_t(Zwaaien)> all=[] { const Huis& h=Van(1); std::array<Schommel,size_t(Zwaaien)> v; const double w=3.05; for(int i=0;i<Zwaaien;i++) { const double zij=(i?1.:-1.)*1.05; v[size_t(i)]={{h.at.x+std::cos(w)*(h.r+.55)-std::sin(w)*zij,h.at.y+std::sin(w)*(h.r+.55)+std::cos(w)*zij,h.at.z+7.4},6.7,w}; } return v; }();
    return all[size_t(std::clamp(nr,0,Zwaaien-1))];
}
bool Boom::AanRichel(double x,double y,double z)
{
    if(x<2575. || x>2675. || y<2705. || y>2862.) return false;
    for(int i=0;i<Huizen;i++) { const Richel& q=Rots_(i); const double d=std::hypot(x-q.voet.x,y-q.voet.y); if(d>StamR+1.2 && d<q.r+1.5 && z<q.voet.z+RichelZ) return true; }
    return false;
}
double Boom::Vloer(double x,double y,double z,double f)
{
    if(x<2575. || x>2675. || y<2705. || y>2862.) return f;
    for(int i=0;i<Huizen;i++) { const Huis& h=Van(i); const double d=std::hypot(x-h.at.x,y-h.at.y); if(d<h.r && h.at.z>f && h.at.z<=z+.62) f=h.at.z; }
    for(int i=0;i<Huizen;i++) { const Richel& q=Rots_(i); const double t=q.voet.z+RichelZ; if(t>f && t<=z+.62 && std::hypot(x-q.voet.x,y-q.voet.y)<q.r-.15) f=t; }
    return f;
}
const std::vector<Boom::Open_>& Boom::Open(int nr)
{
    static const std::array<std::vector<Open_>,size_t(Huizen)> all=[] {
        std::array<std::vector<Open_>,size_t(Huizen)> v; const auto Naar_=[](int i,int j) { return std::atan2(Van(j).at.y-Van(i).at.y,Van(j).at.x-Van(i).at.x); };
        for(int i=0;i<Huizen;i++) { if(i) v[size_t(i)].push_back({Naar_(i,i-1),1.4}); if(i<Huizen-1) v[size_t(i)].push_back({Naar_(i,i+1),1.1}); }
        v[0].push_back({3.41,1.6}); v[1].push_back({3.05,2.1}); v[size_t(Huizen-1)].push_back({std::atan2(2462.-Van(Huizen-1).at.y,1836.-Van(Huizen-1).at.x),1.5}); return v; }();      // the geese, the swings, the cannon
    return all[size_t(std::clamp(nr,0,Huizen-1))];
}
bool Boom::Vast(double x,double y,double z,double radius)
{
    if(x<2575. || x>2675. || y<2705. || y>2862.) return false;
    for(int i=0;i<Huizen;i++) {
        const Huis& h=Van(i); const double dx=x-h.at.x,dy=y-h.at.y,d=std::hypot(dx,dy); if(d>h.r+1.) continue;
        if(const Richel& q=Rots_(i);z<q.voet.z+RichelZ-.62 && d<q.r-.3+radius) { const double u=d>.1?std::max(0.,1.-radius/d):0.; if(Terrain(q.voet.x+dx*u,q.voet.y+dy*u)<z+.62) return true; }      // the ledge from the side; where the hill itself is higher the hill is what stops him
        if(d<StamR-.15+radius && z<h.at.z+9.) return true;      // the trunk goes on through the floor
        if(z<h.at.z-1. || z>h.at.z+2.6) continue;
        // The rail of rope keeps him on it; he can hop over it.
        if(z<h.at.z+.75 && z>h.at.z-.4 && std::abs(d-h.r+.12)<.07+radius*.6) { bool open=false; for(const Open_& o:Open(i)) open=open || std::abs(Rond(std::atan2(dy,dx)-o.hoek))*h.r<o.half; if(!open) return true; }
        // The walls of the hut; its door looks at the trunk.
        for(const Hut& q:Hut_) if(q.huis==i) { const double c=std::cos(q.hoek),s=std::sin(q.hoek),u=dx*c+dy*s-q.ver,v=-dx*s+dy*c,a=std::abs(u)-q.diep,b=std::abs(v)-q.wijd,e=.05+radius; if(a>e || b>e || (a<-e && b<-e)) continue; if(u<0. && b<-e && std::abs(v)<.78-radius*.9) continue; return true; }
    }
    return false;
}
Zit Boom::Zitten(const Kern& k) const
{
    if(k.on==Rit::Touw) { const V a=OpTouw(touw,t),b=OpTouw(touw,std::min(1.,t+.02)),c=OpTouw(touw,std::max(0.,t-.02)); const V voor=Een(Plus(b,c,-1.)),r=Een({-voor.y,voor.x,0.}); const V hang=Een(Plus({0.,0.,1.},r,std::sin(wieg))); return {Plus(a,hang,-2.05),Een({voor.x,voor.y,0.}),hang}; }
    if(k.on==Rit::Schommel) { const Schommel& q=Zwaai(zwaai); const V voor{std::cos(q.yaw),std::sin(q.yaw),0.}; const V touw_{voor.x*std::sin(hoek),voor.y*std::sin(hoek),-std::cos(hoek)}; return {Plus(q.haak,touw_,q.lang),{voor.x*std::cos(hoek),voor.y*std::cos(hoek),std::sin(hoek)},{-touw_.x,-touw_.y,-touw_.z}}; }
    if(rots) return {{rx+nx*.36,ry+ny*.36,rz},{-nx,-ny,0.},{0.,0.,1.}};
    const Stam& q=Klimt(std::max(0,stam)); return {{q.voet.x+std::cos(om)*(q.r+.36),q.voet.y+std::sin(om)*(q.r+.36),q.voet.z+hoog},{-std::cos(om),-std::sin(om),0.},{0.,0.,1.}};
}

void Boom::Step(Kern& k,Game& g,const Control& c,double dt)
{
    // The empty swings hang still again after a while.
    for(int i=0;i<Zwaaien;i++) if(!(k.on==Rit::Schommel && zwaai==i)) { double &a=vrij[size_t(i)],&v_=vvrij[size_t(i)]; v_+=(-Val/Zwaai(i).lang*std::sin(a)-.35*v_)*dt; a+=v_*dt; }
    if(k.on==Rit::Touw) {
        const double l=Lang(touw); const V a=OpTouw(touw,std::max(0.,t-.02)),b=OpTouw(touw,std::min(1.,t+.02)); const double daal=(a.z-b.z)/std::max(.1,Weg(a,b)),rest=(1.-t)*l;
        v+=(Val*daal*.8+.9*std::max(0.,c.go)-.055*v*v*.5)*dt; v=std::clamp(v,2.2,std::min(14.,1.6+rest*.85)); const double was=t; t+=v*dt/l; vwieg+=(-7.*wieg-.9*vwieg+3.2*std::clamp(c.steer,-1.,1.))*dt; wieg=std::clamp(wieg+vwieg*dt,-.8,.8);
        if(int(was*l/9.)!=int(t*l/9.)) k.Tell(Zeg::Rol,OpTouw(touw,t),std::min(1.,v/9.));
        if(t>=1.) { const int naar=touw+1; const Huis& h=Van(naar); const V e=OpTouw(touw,1.); k.gedaan|=1024u; k.Tell(Zeg::Land,{e.x,e.y,h.at.z}); k.juich=1.; const double w=std::atan2(e.y-OpTouw(touw,.9).y,e.x-OpTouw(touw,.9).x); touw=-1; k.Los(g,{e.x,e.y,h.at.z},w,1.5,0.); g.airborne=false; }
        return;
    }
    if(k.on==Rit::Schommel) {
        const Schommel& q=Zwaai(zwaai); zwier=std::max(0.,zwier-dt);
        // Every push at the right moment is a big one, at the wrong moment a small one; by itself it goes gently on.
        const bool duw=k.drukt || (c.go>.4 && zwier<=0.); if(duw && zwier<=0.) { zwier=.7; const bool goed=vhoek*(hoek>0.?1.:-1.)>-.1 || std::abs(hoek)<.25; vhoek+=(vhoek>=0.?1.:-1.)*(goed?.42:.18); k.Tell(Zeg::Zwaai,Zitten(k).at,std::min(1.6,.6+std::abs(vhoek))); }
        const double doel=.42,maat=std::sqrt(hoek*hoek+vhoek*vhoek*q.lang/Val); vhoek+=(-Val/q.lang*std::sin(hoek)-(maat>1.25?.9:.05)*vhoek+(maat<doel?.35*(vhoek>=0.?1.:-1.):0.))*dt; const double was=hoek; hoek+=vhoek*dt; if(was<=0. && hoek>0.) k.Tell(Zeg::Piep,q.haak,std::min(1.,std::abs(vhoek)));
        return;
    }
    if(k.on==Rit::Klim && !rots) {
        const Stam& q=Klimt(stam); const double op=c.go-c.brake; hoog+=op*2.1*dt; om-=std::clamp(c.steer,-1.,1.)*1.1*dt; { const double uit=Rond(om-q.yaw),ruim=.24*Zacht((q.hoog-hoog)/2.); if(std::abs(uit)>ruim) om=Rond(om+(std::clamp(uit,-ruim,ruim)-uit)*Traag(dt,8.)); } if((greep-=std::abs(op)*dt*2.1)<=0. && op!=0.) { greep=.62; k.Tell(Zeg::Greep,Zitten(k).at); }
        if(hoog<=0. && k.since>.4) { hoog=0.; const double w=om; stam=-1; const V e{q.voet.x+std::cos(w)*(q.r+.9),q.voet.y+std::sin(w)*(q.r+.9),0.}; k.Los(g,{e.x,e.y,g.Floor(e.x,e.y,q.voet.z+1.)},w,0.,0.); g.airborne=false; return; }
        hoog=std::max(0.,hoog); if(hoog>=q.hoog-.15) { const double w=om; stam=-1; k.gedaan|=4096u; k.Tell(Zeg::Juich,Zitten(k).at); k.juich=1.; const double h=q.voet.z+q.hoog; k.Los(g,{q.voet.x+std::cos(w)*(q.r+1.15),q.voet.y+std::sin(w)*(q.r+1.15),h},w,0.,0.); g.airborne=false; return; }
        if(k.drukt && k.since>.3) { const double w=om; stam=-1; k.Tell(Zeg::Hop,Zitten(k).at); k.Los(g,{q.voet.x+std::cos(w)*(q.r+.9),q.voet.y+std::sin(w)*(q.r+.9),q.voet.z+hoog},w,4.,3.); }
        return;
    }
    if(k.on==Rit::Geen && Rent(k,g)) return;
    Rots(k,g,c,dt);
}

void Boom::Pakt(Kern& k,Game& g,int nr,double begin,double vaart)
{
    const V a=OpTouw(nr,begin); touw=nr; t=begin; v=std::clamp(vaart,2.2,8.); wieg=vwieg=0.; k.Stap(g,Rit::Touw); k.Tell(Zeg::Rol,a); k.Tell(Zeg::Lach,a);
}

// In the rail is a gap where the rope begins. Who comes running and shoots through it does not fall twelve metres: he takes the rope as he goes by.
bool Boom::Rent(Kern& k,Game& g)
{
    Pose& p=g.fleet[size_t(Foot)]; if(p.x<2575. || p.x>2675. || p.y<2705. || p.y>2862. || g.active!=Foot) return false;
    // Whoever is put in the middle of a ledge (an old save, a friend's place) comes out on top of it.
    for(int i=0;i<Huizen;i++) { const Richel& q=Rots_(i); const double top=q.voet.z+RichelZ; if(p.z<top-.7 && p.z>top-14. && std::hypot(p.x-q.voet.x,p.y-q.voet.y)<q.r-1.2 && Terrain(p.x,p.y)<top-.7) { p.z=top; p.vz=0.; g.airborne=false; } }
    if(g.chute || g.Hauled() || g.Swimming()) return false;
    for(int i=0;i<Touwen;i++) {
        if(i==1 && !open::Rotstouw) continue;
        const Huis& h=Van(i); const Touw& q=Lijn(i); const double dx=p.x-h.at.x,dy=p.y-h.at.y,d=std::hypot(dx,dy); if(d<h.r+.05 || d>h.r+1.6 || p.z<h.at.z-1.6 || p.z>h.at.z+2.2) continue;
        if(std::abs(Rond(std::atan2(dy,dx)-std::atan2(q.naar.y-q.van.y,q.naar.x-q.van.x)))*d>1.35) continue;
        Pakt(k,g,i,std::clamp((d-h.r+.7)/Lang(i),0.,.08),p.speed); return true;
    }
    return false;
}

// Any cliff: he pushes against it for a moment, takes hold, and up he goes. No getting tired, no slipping; at the edge he pulls himself over it.
void Boom::Rots(Kern& k,Game& g,const Control& c,double dt)
{
    const auto Kant=[](double x,double y,double& gx,double& gy) { constexpr double e=.7; gx=(Steen(x+e,y)-Steen(x-e,y))/(2.*e); gy=(Steen(x,y+e)-Steen(x,y-e))/(2.*e); return std::hypot(gx,gy); };
    if(k.on==Rit::Geen) {
        const Pose& p=g.fleet[size_t(Foot)]; const double ga=std::hypot(c.go-c.brake,c.steer);
        if(g.active!=Foot || g.airborne || g.Hauled() || g.Swimming() || ga<.5 || p.speed>2.2 || (c.go-c.brake)<.2) { duwt=0.; return; }
        const double w=c.viewYaw+std::atan2(c.steer,c.go-c.brake),dx=std::cos(w),dy=std::sin(w),hier=Steen(p.x,p.y); double gx,gy; if(std::abs(hier-p.z)>.35 || p.z<-.4 || shape::Kept(p.x,p.y)>.3 || Steen(p.x+dx*1.1,p.y+dy*1.1)-hier<1.7 || Steen(p.x+dx*2.4,p.y+dy*2.4)-hier<3.2) { duwt=0.; return; }
        // Not where somebody put a wall, a door, a tunnel or a road.
        if(InTunnel(p.x,p.y,p.z+1.) || InTunnel(p.x+dx*2.,p.y+dy*2.,p.z+1.) || (g.Obstructed(p.x+dx*1.2,p.y+dy*1.2,p.z+3.,.3) && !AanRichel(p.x+dx*1.2,p.y+dy*1.2,p.z+3.))) { duwt=0.; return; }
        if((duwt+=dt)<.38) return;
        duwt=0.; const double s=Kant(p.x+dx*.7,p.y+dy*.7,gx,gy); if(s<1.) return;
        rots=true; rx=p.x+dx*.35; ry=p.y+dy*.35; rz=std::max(p.z,Steen(rx,ry)); nx=-gx/s; ny=-gy/s; moe=0.; k.Stap(g,Rit::Klim); k.Tell(Zeg::Greep,{rx,ry,rz+1.}); return;
    }
    if(k.on!=Rit::Klim || !rots) return;
    double gx,gy; const double s=Kant(rx,ry,gx,gy); if(s>.2) { const double e=Traag(dt,6.); nx+=(-gx/s-nx)*e; ny+=(-gy/s-ny)*e; const double l=std::max(.01,std::hypot(nx,ny)); nx/=l; ny/=l; }
    const double op=c.go-c.brake,zij=std::clamp(c.steer,-1.,1.); const double ox=rx,oy=ry,oz=rz; rz+=op*(2.3+2.7*Zacht((rz-duikt-12.)/40.))*dt*(s<1.3?std::max(.35,s/1.3):1.);      // up a high wall he gets quicker and quicker, like a gecko
    rx+=-ny*-zij*1.5*dt; ry+=nx*-zij*1.5*dt;
    for(int i=0;i<4;i++) { const double te=rz-Steen(rx,ry); if(std::abs(te)<.01) break; const double stap=std::clamp(te/std::max(.8,s),-.12,.12); rx-=nx*stap; ry-=ny*stap; }
    if((greep-=(std::abs(op)+std::abs(zij))*dt*2.3)<=0.) { greep=.66; k.Tell(Zeg::Greep,{rx,ry,rz+1.2}); }
    const double nu=Steen(rx,ry); if(std::abs(nu-rz)>1.6) { rz=Naar(oz,nu,3.*dt); rx=ox; ry=oy; moe+=dt; } else moe=std::max(0.,moe-dt);
    // At the edge, back on the ground, or where a wall begins: he stands.
    const double verder=Steen(rx-nx*1.3,ry-ny*1.3)-rz,terug=rz-Steen(rx+nx*1.3,ry+ny*1.3); const bool boven=op>.1 && verder<1.05 && k.since>.5,onder=op<-.1 && terug<1.05 && k.since>.5; if(boven || onder || moe>.6 || (k.since>.5 && g.Obstructed(rx-nx*.6,ry-ny*.6,rz+.8,.3) && !AanRichel(rx-nx*.6,ry-ny*.6,rz+.8))) {
        const double e=boven?-.9:onder?.9:.3,tx=rx+nx*e,ty=ry+ny*e; rots=false; if(boven && rz-duikt>8.) { k.juich=1.2; k.gedaan|=4096u; k.Tell(Zeg::Juich,{tx,ty,rz+1.}); }
        k.Los(g,{tx,ty,std::max(g.Floor(tx,ty,rz+1.4),Steen(tx,ty))},boven?std::atan2(-ny,-nx):std::atan2(ny,nx),boven?1.6:0.,0.); g.airborne=false; return; }
    if(k.since<.05) duikt=rz;
    if(k.drukt && k.since>.3) { rots=false; k.Tell(Zeg::Hop,{rx,ry,rz}); k.Los(g,{rx+nx*.6,ry+ny*.6,rz+.2},std::atan2(ny,nx),4.5,3.4); }
}
}
