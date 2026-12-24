#pragma once

// A cloud of starlings at the end of the day. Three hundred and more of them turn as one, thin out to a ribbon, ball together, and when it gets dark they
// pour down into the trees like water. Where they fly follows from the land and the clock alone, so two PCs see the same cloud. No engine types.
#include "IslandDinoBody.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace island
{
class Zwerm
{
public:
    static constexpr int Meest=340;
    bool wit=false;                                    // the waders of the mud flats, by day: white below and dark above, lower over the ground
    double aan=0.;                                     // how much of the cloud is there: 0 none, 1 all
    double x=0.,y=0.,z=0.;                             // over which place
    double wend=0.;                                    // how sharp it turns now, for its sound
    dino::V3 mid;                                      // its middle

    // time: it is their hour (the sun low in the evening, and dry); t: seconds that go on and on; bang: somebody honks under it
    void Step(bool time,double hx,double hy,double (*land)(double,double),double t,bool bang,double dt)
    {
        if(aan<=0.) { if(!time) return; Woont(hx,hy,land); }
        const double far=std::hypot(x-hx,y-hy);
        if(far>620.) { aan=0.; if(!time) return; Woont(hx,hy,land); }
        if(aan>=1.) komt=time;
        const double want=time?1.:0.; aan+=std::clamp(want-aan,-dt/14.,dt/16.); aan=std::clamp(aan,0.,1.); if(aan<=0.) { komt=true; return; }
        if(bang) schrik=1.;
        schrik=std::max(0.,schrik-dt*.5); knal+=(schrik-knal)*std::min(1.,dt*3.2);
        tijd=t; for(int k=0;k<Stappen;k++) baan[size_t(k)]=Baan(t-k*Stap);
        mid={baan[4].cx,baan[4].cy,baan[4].cz}; double d=baan[0].yaw-baan[3].yaw; while(d>3.1416) d-=6.2832; while(d<-3.1416) d+=6.2832; wend=std::abs(d)/(3.*Stap);
    }
    // Bird i: where it is, which way it flies, how far its wings are up (-1..1).
    void Vogel(int i,dino::V3& at,dino::V3& way,double& flap) const
    {
        const double u1=Dob(i,1),u2=Dob(i,2),u3=Dob(i,3),r=std::pow(u1,.42),a=6.28318*u2,c=2.*u3-1.,s=std::sqrt(std::max(0.,1.-c*c)); const dino::V3 u{r*s*std::cos(a),r*s*std::sin(a),r*c};
        const double late=(.5-.5*u.x)*1.15+.12*Dob(i,4); at=Plaats(i,u,late); const dino::V3 was=Plaats(i,u,late+.10); way={at.x-was.x,at.y-was.y,at.z-was.z};
        // They come from all sides of the land, and they go down into the trees one after the other.
        const double turn=Dob(i,5),k=std::clamp((aan*1.6-turn*.6),0.,1.),e=k*k*(3.-2.*k); if(e<1.) {
            const double q=6.28318*Dob(i,6); const dino::V3 from=komt?dino::V3{x+210.*std::cos(q),y+210.*std::sin(q),z+46.+30.*Dob(i,7)}:dino::V3{x+9.*r*std::cos(a),y+9.*r*std::sin(a),z+2.5+3.*Dob(i,7)};
            const dino::V3 before=at; at={from.x+(at.x-from.x)*e,from.y+(at.y-from.y)*e,from.z+(at.z-from.z)*e}; const double g=(1.-e); const dino::V3 to=komt?dino::V3{before.x-from.x,before.y-from.y,before.z-from.z}:dino::V3{from.x-before.x,from.y-before.y,from.z-before.z}; const double l=std::max(1.,std::sqrt(to.x*to.x+to.y*to.y+to.z*to.z)); way={way.x*e+to.x/l*g,way.y*e+to.y/l*g,way.z*e+to.z/l*g}; }
        flap=std::sin(tijd*(62.+14.*Dob(i,8))+6.28318*Dob(i,9))*(std::fmod(tijd*.8+Dob(i,10)*3.,1.)<.72?1.:.15);                       // a burst of beats, and a moment of gliding
    }
    int Hoeveel() const { return aan>0.?Meest:0; }

private:
    struct Punt { double cx=0.,cy=0.,cz=0.,yaw=0.,a=1.,b=1.,c=1.,twist=0.; };
    static constexpr int Stappen=16; static constexpr double Stap=.10;
    std::array<Punt,Stappen> baan; double tijd=0.,schrik=0.,knal=0.; bool komt=true;
    static double Dob(int i,int k) { unsigned h=unsigned(i)*2654435761u^unsigned(k)*40503u*65537u; h^=h>>15; h*=2246822519u; h^=h>>13; return double(h&0xffffffu)/16777216.; }
    void Woont(double hx,double hy,double (*land)(double,double))
    {
        // In every square of 560 m one place, the same for everybody; high enough over whatever stands there.
        const double cel=560.; double best=1.e9; const int ci=int(std::floor(hx/cel)),cj=int(std::floor(hy/cel));
        for(int i=ci-1;i<=ci+1;i++) for(int j=cj-1;j<=cj+1;j++) { const double px=(i+.2+.6*Dob(i*131+j,21))*cel,py=(j+.2+.6*Dob(i*131+j,22))*cel,q=std::abs(std::hypot(px-hx,py-hy)-95.); if(q<best) { best=q; x=px; y=py; } }
        z=std::max(0.,land(x,y));
    }
    Punt Baan(double t) const
    {
        const auto cx=[&](double q) { return 46.*std::sin(.19*q)+12.*std::sin(.43*q+1.); }; const auto cy=[&](double q) { return 40.*std::cos(.19*q)+9.*std::sin(.37*q+2.); }; const auto cz=[&](double q) { return 38.+9.*std::sin(.29*q)+6.*std::sin(.61*q+.7); };
        Punt p; p.cx=x+cx(t); p.cy=y+cy(t); p.cz=z+(wit?.55:1.)*cz(t); p.yaw=std::atan2(cy(t+.1)-cy(t-.1),cx(t+.1)-cx(t-.1));
        const double thin=.5+.5*std::sin(.27*t+.4),burst=1.+1.1*knal*knal; p.a=(13.+17.*thin*thin)*burst; p.b=(11.-5.*thin+3.*std::sin(.5*t))*burst; p.c=(6.2-3.4*thin+1.5*std::sin(.7*t+1.))*burst; p.twist=.9*std::sin(.23*t)+.5*std::sin(.6*t+1.); return p;
    }
    dino::V3 Plaats(int i,dino::V3 u,double late) const
    {
        const double k=std::clamp(late/Stap,0.,Stappen-1.001); const int n=int(k); const double f=k-n; const Punt &p=baan[size_t(n)],&q=baan[size_t(n+1)]; const auto mix=[&](double a,double b) { return a+(b-a)*f; };
        double d=q.yaw-p.yaw; while(d>3.1416) d-=6.2832; while(d<-3.1416) d+=6.2832;
        const double yaw=p.yaw+d*f,wave=1.+.22*std::sin(2.1*(tijd-late)+4.*u.x),bx=u.x*mix(p.a,q.a),t=mix(p.twist,q.twist)*u.x,by0=u.y*mix(p.b,q.b)*wave,bz0=u.z*mix(p.c,q.c)*wave,by=by0*std::cos(t)-bz0*std::sin(t),bz=by0*std::sin(t)*.6+bz0*std::cos(t)+3.*std::sin(u.x*2.2+.5*tijd),c=std::cos(yaw),s=std::sin(yaw);
        const double w1=.35*std::sin(tijd*2.3+i),w2=.35*std::sin(tijd*2.9+i*1.7); return {mix(p.cx,q.cx)+c*bx-s*by+w1,mix(p.cy,q.cy)+s*bx+c*by+w2,mix(p.cz,q.cz)+bz};
    }
};
}
