// The little cape of his dog (workshop helden): five points in a line from its collar to its tail, in the wind of its own running, that never go through its back.
// Four lengths of cloth hang between them, and a mesh of its own (Tools/hero/pak.py, hondkaap) follows those. No engine types: IslandHeldHond.cpp draws it, Tests/Held.cpp tries it.
#pragma once
#include "IslandPaws.h"
#include <algorithm>
#include <cmath>

namespace island::held
{
struct HondKaap
{
    using V3=paws::V3; static constexpr int Punten=5, Botten=5, Getallen=Botten*12;
    // Where the cloth lies on a dog that stands still (pak.HOND): metres, it looks along -y.
    static constexpr V3 Rust[Punten]={{0.,-.152,.622},{0.,-.060,.592},{0.,.045,.580},{0.,.150,.588},{0.,.252,.590}};
    V3 p[Punten], v[Punten]; double golf=0., traag=0., groei=0.; bool nieuw=true;
    void Forget() { nieuw=true; }

    // d: the dog as it is drawn now, in the place `at` (IslandPaws.h). waait: metres a second it goes, for the wind. bGroot: it should be there (it rolls out from the collar and in again).
    void Step(const paws::Dog& d,const paws::Stance& at,double dt,bool bGroot)
    {
        using paws::Bone; static constexpr Bone Bij[Punten]={Bone::Neck,Bone::Chest,Bone::Loin,Bone::Hips,Bone::Hips};
        dt=std::clamp(dt,0.,.066); groei=std::clamp(groei+(bGroot?dt/.55:-dt/.3),0.,1.); V3 rug[Punten]; for(int i=0;i<Punten;i++) rug[i]=d.World(Bij[i],Rust[i]);
        const double c=std::cos(at.yaw),s=std::sin(at.yaw); const V3 opzij{s,-c,0.};      // its left
        const V3 rond=d.World(Bone::Chest,{0.,-.04,.80}),laag=d.World(Bone::Chest,{0.,-.04,.40}); const V3 op=Een(Min(rond,laag),{0.,0.,1.}); const V3 rij=Min(rug[Punten-1],rug[0]),achter=Een(Min(rij,Maal(op,In(rij,op))),{-c,-s,0.});
        if(!nieuw && Lang(Min(rug[0],p[0]))>1.2) nieuw=true;
        if(nieuw) { nieuw=false; for(int i=0;i<Punten;i++) { p[i]=rug[i]; v[i]={}; } was=rug[0]; }
        if(dt<=0.) return;
        const int delen=std::clamp(int(dt*120.+.9999),1,8); const double h=dt/delen; const V3 van=was; const double hard=Lang(Min(rug[0],was))/dt; vaart+=(std::min(hard,16.)-vaart)*(1.-std::exp(-dt*9.));
        golf=Deel(golf+dt*(1.0+vaart*.34)); traag=Deel(traag+dt*.29); const V3 wind=Maal(Een(Min(was,rug[0]),{0.,0.,0.}),vaart);
        for(int n=1;n<=delen;n++) {
            V3 oud[Punten]; for(int i=0;i<Punten;i++) oud[i]=p[i]; p[0]=Plus(van,Maal(Min(rug[0],van),double(n)/delen));
            for(int i=1;i<Punten;i++) {
                // The wind gets under it: the faster, the higher it stands behind him, and it waves.
                const V3 langs=Een(Min(p[i],p[i-1]),{0.,0.,-1.}); const V3 zij=opzij, boven=Een(Kruis(langs,zij),op); const V3 rel=Min(wind,v[i]);
                const double wave=std::sin(6.2832*(golf-i*.20))+.45*std::sin(6.2832*(2.*golf-i*.31+traag));
                V3 a=Plus(Maal(boven,In(rel,boven)*2.4),Maal(rel,.55)); a=Plus(a,Maal(boven,vaart*(.95+.3*i)*(1.+.4*wave))); a=Plus(a,Maal(zij,vaart*.16*std::sin(6.2832*(golf*.5+traag-i*.13)))); a.z-=8.8;
                v[i]=Maal(Plus(v[i],Maal(a,h)),1.-3.4*h); p[i]=Plus(p[i],Maal(v[i],h));
            }
            for(int k=0;k<6;k++) {
                for(int i=1;i<Punten;i++) {
                    const V3 lijn=Min(p[i],p[i-1]); const double l=Lang(lijn),wil=Lang(Min(Rust[i],Rust[i-1])); if(l<1.e-6) continue; const V3 m=Maal(lijn,(l-wil)/l);
                    if(i>1) { p[i-1]=Plus(p[i-1],Maal(m,.5)); p[i]=Min(p[i],Maal(m,.5)); } else p[i]=Min(p[i],m); }
                // Not through its back, and not far off to one side of it.
                double som=0.; for(int i=1;i<Punten;i++) {
                    const double diep=In(Min(p[i],Rug(rug,p[i])),op); if(diep<0.) p[i]=Min(p[i],Maal(op,diep));
                    // It streams behind him: never up on end, never over his head when he stops.
                    const double lengte=Lang(Min(Rust[i],Rust[i-1])); som+=lengte; const V3 stuk=Min(p[i],p[i-1]); if(const double mis=.62*lengte-In(stuk,achter);mis>0.) p[i]=Plus(p[i],Maal(achter,mis));
                    if(const double hoog=In(Min(p[i],Rug(rug,p[i])),op)-.46*som;hoog>0.) p[i]=Min(p[i],Maal(op,hoog));
                    const double naast=In(Min(p[i],Rug(rug,p[i])),opzij),mag=.02+.03*i; if(std::abs(naast)>mag) p[i]=Min(p[i],Maal(opzij,naast-(naast>0.?mag:-mag))); }
            }
            for(int i=1;i<Punten;i++) { v[i]=Maal(Min(p[i],oud[i]),1./h); if(const double l=Lang(v[i]);l>20.) v[i]=Maal(v[i],20./l); }
        }
        was=rug[0];
    }

    // Five rows of three times four numbers for the card, in the way of paws::Dog::Export: where a point of the standing cape goes, centimetres, y the other way.
    void Export(const paws::Dog& d,const paws::Stance& at,float* uit) const
    {
        const double c=std::cos(at.yaw),s=std::sin(at.yaw); const auto Eigen=[&](const V3& w) { const double x=w.x-at.x,y=w.y-at.y; return V3{x*s-y*c,-(x*c+y*s),w.z-at.z}; };
        const double groot=std::max(.001,groei*groei*(3.-2.*groei)); V3 q[Punten]; for(int i=0;i<Punten;i++) q[i]=Eigen(p[i]);
        const auto Zet=[&](const V3 (&nu)[3],const V3 (&toen)[3],const V3& hier,const V3& daar) {      // three axes now and at rest, and the point that goes from there to here
            double r[3][3]; for(int i=0;i<3;i++) for(int j=0;j<3;j++) { r[i][j]=0.; for(int k=0;k<3;k++) r[i][j]+=As(nu[k],i)*As(toen[k],j); r[i][j]*=groot; }
            static constexpr double f[3]={1.,-1.,1.}; const double h[3]={hier.x,hier.y,hier.z},w[3]={daar.x,daar.y,daar.z};
            for(int i=0;i<3;i++) { double t=h[i]; for(int j=0;j<3;j++) { *uit++=float(f[i]*r[i][j]*f[j]); t-=r[i][j]*w[j]; } *uit++=float(f[i]*t*100.); }
        };
        // The collar goes with its neck.
        const V3 n0=Eigen(d.World(paws::Bone::Neck,Rust[0])),nx=Een(Min(Eigen(d.World(paws::Bone::Neck,{.1,Rust[0].y,Rust[0].z})),n0),{1.,0.,0.}),ny=Een(Min(Eigen(d.World(paws::Bone::Neck,{0.,Rust[0].y+.1,Rust[0].z})),n0),{0.,1.,0.});
        { const V3 nu[3]={nx,ny,Kruis(nx,ny)},toen[3]={{1.,0.,0.},{0.,1.,0.},{0.,0.,1.}}; Zet(nu,toen,n0,Rust[0]); }
        V3 hier=n0;
        for(int i=1;i<Punten;i++) {
            const V3 l1=Een(Min(q[i],q[i-1]),{0.,1.,0.}),l0=Een(Min(Rust[i],Rust[i-1]),{0.,1.,0.}); const V3 x1=Een(Min(nx,Maal(l1,In(nx,l1))),{1.,0.,0.}),x0{1.,0.,0.};
            const V3 nu[3]={x1,l1,Kruis(x1,l1)},toen[3]={x0,l0,Kruis(x0,l0)}; Zet(nu,toen,hier,Rust[i-1]); hier=Plus(hier,Maal(l1,groot*Lang(Min(Rust[i],Rust[i-1]))));
        }
    }

private:
    V3 was; double vaart=0.;
    static V3 Plus(const V3& a,const V3& b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
    static V3 Min(const V3& a,const V3& b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
    static V3 Maal(const V3& a,double k) { return {a.x*k,a.y*k,a.z*k}; }
    static double In(const V3& a,const V3& b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
    static V3 Kruis(const V3& a,const V3& b) { return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
    static double Lang(const V3& a) { return std::sqrt(In(a,a)); }
    static V3 Een(const V3& a,const V3& anders) { const double l=Lang(a); return l>1.e-9?Maal(a,1./l):anders; }
    static double As(const V3& a,int i) { return i==0?a.x:i==1?a.y:a.z; }
    static double Deel(double x) { return x-std::floor(x); }
    // The nearest place on the line of its back.
    static V3 Rug(const V3 (&rug)[Punten],const V3& q)
    {
        V3 best=rug[0]; double ver=1.e9; for(int i=1;i<Punten;i++) { const V3 l=Min(rug[i],rug[i-1]); const double k=std::clamp(In(Min(q,rug[i-1]),l)/std::max(1.e-9,In(l,l)),0.,1.); const V3 b=Plus(rug[i-1],Maal(l,k)); const double a=Lang(Min(q,b)); if(a<ver) { ver=a; best=b; } }
        return best;
    }
};
}
