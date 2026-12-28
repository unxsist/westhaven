// See IslandBlokKar.h.
#include "IslandBlokWereld.h"
#include <algorithm>
#include <cmath>

namespace island::blok
{
namespace
{
constexpr double Pi=3.14159265358979,Rail=.10;                 // so high above the ground its wheels run
int Vl(double a) { return int(std::floor(a)); }
double Om(double a) { while(a>Pi) a-=2.*Pi; while(a<-Pi) a+=2.*Pi; return a; }
double Mee(double k,double dt) { return 1.-std::exp(-k*dt); }
// The next rail on from here: the one beside it that lies most straight ahead, up or down a block as well. Where one or two are missing, or it goes round a corner aslant, it looks a little further.
bool Volgende(const Grond& g,const Cel& c,double fx,double fy,bool eerst,const std::vector<Cel>& was,Cel& uit)
{
    double beste=1.e9; const size_t terug=was.size()>14?was.size()-14:1;
    for(int j=-4;j<=4;j++) for(int i=-4;i<=4;i++) {
        if(!i && !j) continue;
        const double ver=std::hypot(i,j); if(ver>4.3) continue; const double recht=(i*fx+j*fy)/ver; if(!eerst && recht<(ver<1.1?-.2:ver<1.5?.0:.42)) continue;
        for(int k=ver>1.6?-2:-1;k<=(ver>1.6?2:1);k++) { const Cel n{c.i+i,c.j+j,c.k+k}; if(g.At(n)!=Spoor) continue; bool al=false; for(size_t q=was.size();q-->terug && !al;) al=was[q]==n; if(al) continue; const double kost=ver*1.6+(eerst?0.:1.-recht)*1.5+std::abs(k)*.2; if(kost<beste) { beste=kost; uit=n; } }
    }
    return beste<1.e8;
}
}

Baan1::P Baan1::At(double q) const
{
    if(p.empty()) return {};
    if(rond) { const double l=Lang(); q=std::fmod(q,l); if(q<0.) q+=l; } q=std::clamp(q,0.,Lang()); const size_t n=std::min(size_t(std::upper_bound(s.begin(),s.end(),q)-s.begin()),s.size()-1); if(!n) return p[0];
    const double a=std::max(1.e-9,s[n]-s[n-1]),t=(q-s[n-1])/a; return {p[n-1].x+(p[n].x-p[n-1].x)*t,p[n-1].y+(p[n].y-p[n-1].y)*t,p[n-1].z+(p[n].z-p[n-1].z)*t};
}
void Baan1::Richting(double q,double& yaw,double& helt) const
{
    const double l=Lang(); const P a=At(rond?q-.45:std::clamp(q-.45,0.,std::max(0.,l-.9))),b=At(rond?q+.45:std::clamp(q+.45,std::min(.9,l),l)); yaw=std::atan2(b.y-a.y,b.x-a.x); helt=std::atan2(b.z-a.z,std::max(1.e-6,std::hypot(b.x-a.x,b.y-a.y)));
}
double Baan1::Dichtst(double x,double y,double z,double* ver) const
{
    double beste=1.e18,waar=0.; for(size_t n=0;n<p.size();n++) { const double d=(p[n].x-x)*(p[n].x-x)+(p[n].y-y)*(p[n].y-y)+(p[n].z-z)*(p[n].z-z); if(d<beste) { beste=d; waar=s[n]; } } if(ver) *ver=std::sqrt(beste); return waar;
}

bool Volg(const Grond& g,const Cel& van,Baan1& uit)
{
    uit=Baan1{}; if(g.At(van)!=Spoor) return false; std::vector<Cel> rij[2]; bool rond=false;
    for(int kant=0;kant<2 && !rond;kant++) {
        std::vector<Cel>& r=rij[kant]; r.push_back(van); double fx=0.,fy=0.; bool eerst=!kant; if(kant) { if(rij[0].size()<2) break; fx=rij[0][0].i-rij[0][1].i; fy=rij[0][0].j-rij[0][1].j; const double l=std::hypot(fx,fy); fx/=l; fy/=l; }
        std::vector<Cel> was; was.push_back(van); if(kant) for(size_t n=1;n<std::min(size_t(3),rij[0].size());n++) was.push_back(rij[0][n]);
        while(r.size()<900) {
            Cel n; const Cel c=r.back(); if(!Volgende(g,c,fx,fy,eerst,was,n)) break; eerst=false; const double l=std::hypot(n.i-c.i,n.j-c.j); fx=fx*.35+(n.i-c.i)/l; fy=fy*.35+(n.j-c.j)/l; const double m=std::hypot(fx,fy); fx/=m; fy/=m; r.push_back(n); was.push_back(n);
            if(!kant && r.size()>7 && std::abs(n.i-van.i)<=1 && std::abs(n.j-van.j)<=1 && std::abs(n.k-van.k)<=1 && (n.i-van.i==0 || n.j-van.j==0) && !(n==van)) { rond=true; break; }      // it bites its own tail
            if(kant || r.size()>7) { bool al=false; for(size_t q=0;q+1<r.size() && !al;q++) al=r[q]==n; if(al) { r.pop_back(); break; } }
        }
    }
    std::vector<Cel> al(rij[1].rbegin(),rij[1].rend()); if(!al.empty()) al.pop_back(); al.insert(al.end(),rij[0].begin(),rij[0].end()); uit.stukken=int(al.size()); if(al.size()<5) return false;
    // From edge to edge: between two rails it is as high as the highest of the two, for the lower one slopes up to it (IslandBlokNet.cpp draws them so).
    std::vector<Baan1::P> p; const size_t C=al.size(); const auto rand=[&](size_t a,size_t b) { return Onder+std::max(al[a].k,al[b].k)+Rail; };
    for(size_t n=0;n<C;n++) {
        const Cel& c=al[n]; const bool voor=n>0 || rond,na=n+1<C || rond; const double vz=voor?rand(n?n-1:C-1,n):Onder+c.k+Rail,nz=na?rand(n,n+1<C?n+1:0):Onder+c.k+Rail; p.push_back({c.i+.5,c.j+.5,(vz+nz)*.5});
        if(!na) continue;
        const Cel& d=al[n+1<C?n+1:0]; const double l=std::hypot(d.i-c.i,d.j-c.j); const int veel=std::max(2,int(l*2.+.4)); for(int q=1;q<veel;q++) p.push_back({c.i+.5+(d.i-c.i)*double(q)/veel,c.j+.5+(d.j-c.j)*double(q)/veel,nz}); }
    if(rond) p.push_back(p.front());
    // Round off the corners.
    const size_t N=p.size(); for(int keer=0;keer<14;keer++) {
        std::vector<Baan1::P> q=p; for(size_t n=0;n<N;n++) {
            if(!rond && (n==0 || n+1==N)) continue;
            const Baan1::P& a=p[n?n-1:N-2]; const Baan1::P& b=p[n+1<N?n+1:1]; q[n].x=p[n].x*.5+(a.x+b.x)*.25; q[n].y=p[n].y*.5+(a.y+b.y)*.25; if(keer<3) q[n].z=p[n].z*.5+(a.z+b.z)*.25;
        }
        p=std::move(q);
    }
    // Past the posts that hold up the roof: a hand further from them.
    for(int keer=0;keer<9;keer++) {
        std::vector<Baan1::P> q=p; for(size_t n=0;n<N;n++) {
            double wx=0.,wy=0.; for(int d=0;d<8;d++) { const double a=d*Pi/4.,cx=std::cos(a),cy=std::sin(a); if(Dicht(g,p[n].x+.46*cx,p[n].y+.46*cy,p[n].z+.75,.04,.5)) { wx-=cx; wy-=cy; } }
            const double l=std::hypot(wx,wy); if(l>.3) { q[n].x+=wx/l*.07; q[n].y+=wy/l*.07; }
        }
        for(size_t n=0;n<N;n++) if(rond || (n && n+1<N)) { const Baan1::P& a=q[n?n-1:N-2]; const Baan1::P& b=q[n+1<N?n+1:1]; p[n].x=q[n].x*.8+(a.x+b.x)*.1; p[n].y=q[n].y*.8+(a.y+b.y)*.1; }
    }
    // Where a corner of a block still sticks up through the line, it goes over it.
    for(int keer=0;keer<3;keer++) {
        for(size_t n=0;n<N;n++) for(const double d:{-.3,0.,.3}) for(const double e:{-.3,.3}) { const double h=Stahoogte(g,p[n].x+d,p[n].y+e,p[n].z+.4); if(h>p[n].z-.05 && h<p[n].z+1.01) p[n].z=std::max(p[n].z,h-(keer<2?.02:.16)); }
        if(keer<2) { std::vector<Baan1::P> q=p; for(size_t n=0;n<N;n++) if(rond || (n && n+1<N)) q[n].z=p[n].z*.5+(p[n?n-1:N-2].z+p[n+1<N?n+1:1].z)*.25; p=std::move(q); }
    }
    uit.rond=rond; uit.p=std::move(p); uit.s.assign(uit.p.size(),0.); for(size_t n=1;n<uit.p.size();n++) uit.s[n]=uit.s[n-1]+std::sqrt((uit.p[n].x-uit.p[n-1].x)*(uit.p[n].x-uit.p[n-1].x)+(uit.p[n].y-uit.p[n-1].y)*(uit.p[n].y-uit.p[n-1].y)+(uit.p[n].z-uit.p[n-1].z)*(uit.p[n].z-uit.p[n-1].z)); return true;
}

// The nearest rail round somebody, and the cart on it.
bool Kar::Haal(const Wereld& w,double px,double py,double pz,double ver)
{
    double beste=ver; Cel c; const int r=int(ver)+1; for(int j=-r;j<=r;j++) for(int i=-r;i<=r;i++) for(int k=-3;k<=3;k++) { const Cel q{Vl(px)+i,Vl(py)+j,Vl(pz+.1-Onder)+k}; if(w.g.At(q)!=Spoor) continue; const double d=std::hypot(q.i+.5-px,q.j+.5-py)+std::abs(k)*.6; if(d<beste) { beste=d; c=q; } }
    if(c.i<0 || beste>=ver) return false;
    Baan1 b; if(!Volg(w.g,c,b)) return false;
    baan=std::move(b); double dicht=0.; m=baan.Dichtst(px,py,pz,&dicht); if(!baan.rond) m=std::clamp(m,.6,std::max(.6,baan.Lang()-.6)); thuis=m; v=0.; nog[0]=nog[1]=nog[2]=keer=0.; is=true; heel=w.heel; gezien=w.eerder+w.log.size(); Zet(); return true;
}
void Kar::Zet() { const Baan1::P q=baan.At(m); x=q.x+nog[0]; y=q.y+nog[1]; z=q.z+nog[2]; double a=0.; baan.Richting(m,a,helt); if(om>0.) { a+=Pi; helt=-helt; } yaw=Om(a); }

void Kar::Stap(Wereld& w,double gas,double px,double py,double pz,double pyaw,bool hij,double dt)
{
    dt=std::min(dt,.1); tijd+=dt; for(double& e:nog) e*=1.-Mee(7.,dt); schok=std::max(0.,schok-dt*2.5); bij=false; if(is) maat=std::min(1.,maat+dt*3.);
    // ---- Was something built or taken away near its rails: what does the row look like now?
    const size_t tot=w.eerder+w.log.size(); if(is && (heel!=w.heel || gezien!=tot)) {
        bool raakt=heel!=w.heel || gezien<w.eerder; for(size_t n=raakt?tot:gezien;n<tot && !raakt;n++) { const Ruil& r=w.log[n-w.eerder]; raakt=r.oud==Spoor || r.nieuw==Spoor; } heel=w.heel; gezien=tot;
        if(raakt) { const double ov=v,oy=yaw,o[3]={x,y,z}; Baan1 nieuw; bool goed=false; double ver=1.6; Cel c; for(int j=-1;j<=1;j++) for(int i=-1;i<=1;i++) for(int k=-1;k<=1;k++) { const Cel q{Vl(x)+i,Vl(y)+j,Vl(z-Onder)+k}; if(w.g.At(q)!=Spoor) continue; const double d=std::hypot(q.i+.5-x,q.j+.5-y)+std::abs(Onder+q.k+Rail-z)*.5; if(d<ver) { ver=d; c=q; goed=true; } }
            if(goed && Volg(w.g,c,nieuw)) { baan=std::move(nieuw); m=baan.Dichtst(x,y,z); thuis=std::clamp(thuis,0.,baan.Lang()); double a=0.,h=0.; baan.Richting(m,a,h); om=std::abs(Om(a-oy))>Pi*.5?1.:0.; v=ov; nog[0]=nog[1]=nog[2]=0.; Zet(); nog[0]=o[0]-x; nog[1]=o[1]-y; nog[2]=o[2]-z; x=o[0]; y=o[1]; z=o[2]; yaw=oy; keer=1.; } else if(!zit) { is=false; maat=0.; } else v=0.; }
    }
    // ---- Where it waits: beside whoever stands by a row of rails.
    if(!zit && (zoek-=dt)<0.) { zoek=.5; const double ver=is?std::hypot(x-px,y-py):1.e9; if(hij && ver>14.) { const bool was=is; const double oud=maat; maat=0.; if(!Haal(w,px,py,pz,3.4)) maat=was?oud:0.; else w.Meld(Wat::KarKomt,Spoor,x,y,z+.4); } }
    if(!is) return;
    // ---- Rolling. It has a small motor of its own: six metres a second by itself, eleven with forward, and backwards when he keeps braking.
    const double teken=om>0.?-1.:1.; double doel=0.; if(zit) doel=gas>.2?6.+5.*gas:gas<-.2?-4.5:v>=-.3?6.:-4.5; else { const double naar=thuis-m; doel=std::abs(naar)<.3?0.:std::clamp(naar*teken,-2.5,2.5); if(baan.rond) doel=0.; }
    if(wacht>0.) { wacht-=dt; doel=0.; }
    // Before a sharp bend it holds back by itself.
    if(std::abs(v)>2.) for(double q=.3;q<3.2;q+=.5) { double a=0.,b=0.,h=0.; const double r=v*teken>0.?1.:-1.; if(!baan.rond && (m+r*q<.6 || m+r*q>baan.Lang()-.6)) break; baan.Richting(m+r*(q-.5),a,h); baan.Richting(m+r*(q+.5),b,h); const double krom=std::abs(Om(b-a)),mag=std::sqrt(std::pow(3.6/std::max(.05,krom),2.)+2.*7.*std::max(0.,q-.3)); if(std::abs(v)>mag) { v=std::copysign(std::max(mag,std::abs(v)-14.*dt),v); if(std::abs(doel)>mag) doel=std::copysign(mag,doel); } }
    const double kracht=std::abs(doel)<std::abs(v) || doel*v<0.?6.5:4.2; v+=std::clamp(doel-v,-kracht*dt,kracht*dt); v-=(zit?2.6:0.)*std::sin(helt)*dt;
    double nm=m+v*teken*dt; const double lang=baan.Lang();
    if(!baan.rond) {
        // At the end of the rails it brakes, stops against the buffer, and goes back the way it came.
        const double rest=v*teken>0.?lang-.55-m:m-.55,mag=std::sqrt(std::max(0.,2.*5.*rest)); if(std::abs(v)>mag+.35) v=std::copysign(std::max(.35,mag),v); nm=m+v*teken*dt;
        if(nm>lang-.55 || nm<.55) { nm=std::clamp(nm,.55,std::max(.55,lang-.55)); if(std::abs(v)>.2) { schok=1.; w.Meld(Wat::KarStoot,Spoor,x,y,z+.4); } v=0.; if(zit) { om=om>0.?0.:1.; wacht=1.1; } }
    } else { nm=std::fmod(nm,lang); if(nm<0.) nm+=lang; }
    // Something in its way: it stops before it.
    { const Baan1::P q=baan.At(nm+std::copysign(.75,v*teken)); if(std::abs(v)>.05 && Dicht(w.g,q.x,q.y,q.z+.35,.30,zit?1.25:.6)) { if(std::abs(v)>1.) { schok=1.; w.Meld(Wat::KarStoot,Spoor,x,y,z+.4); } v=0.; nm=m; if(zit) { om=om>0.?0.:1.; wacht=1.1; } } }
    const double was=rolt; rolt+=std::abs(v)*dt; m=nm; const double oy=yaw,oh=helt; Zet(); helt=oh+std::clamp(helt-oh,-dt*3.2,dt*3.2); if(zit && wacht>0.) { keer=1.; } if(keer>0.) { const double d=Om(yaw-oy); keer=std::abs(d)<.02?0.:keer; yaw=Om(oy+std::clamp(d,-dt*3.6,dt*3.6)); }
    if(std::floor(was/1.6)!=std::floor(rolt/1.6) && std::hypot(x-px,y-py)<30.) w.Meld(Wat::KarRolt,Spoor,x,y,z);
    if(zit) gereden=int(rolt);
    if(hij && !zit) { const double ver=std::hypot(x-px,y-py),hoek=std::abs(Om(std::atan2(y-py,x-px)-pyaw)); bij=ver<2.2 && std::abs(z-pz)<1.8 && (hoek<1.2 || ver<1.1); }
}

void Kar::In(Wereld& w)
{
    if(!is || zit) return;
    zit=true; v=0.; wacht=.5; rolt=0.; w.Meld(Wat::KarIn,Spoor,x,y,z+.6);
    // It leaves for the side where the longest piece of rails is.
    if(!baan.rond) om=m>baan.Lang()*.5?1.:0.;
    keer=1.;
}
void Kar::Uit(Wereld& w,double& ux,double& uy,double& uz)
{
    zit=false; v=0.; thuis=m; ux=x; uy=y; uz=z+.5; for(const double ver:{1.15,1.6,2.2}) for(const double a:{Pi*.5,-Pi*.5,2.3,-2.3,Pi,.7,-.7}) { const double nx=x+ver*std::cos(yaw+a),ny=y+ver*std::sin(yaw+a),h=Stahoogte(w.g,nx,ny,z+.7); if(h<-50. || std::abs(h-z)>1.6 || !Past(w.g,nx,ny,h+.02) || w.g.Nat(Vl(nx),Vl(ny),Vl(h+.1-Onder))) continue; ux=nx; uy=ny; uz=h; w.Meld(Wat::KarUit,Spoor,x,y,z+.6); return; }
    w.Meld(Wat::KarUit,Spoor,x,y,z+.6);
}
}
