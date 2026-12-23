// The hollow volcano: the rails of the mine train and the shape of who sleeps there. Pure arithmetic, no Terrain() (IslandTochtHol.h).
#include "IslandTochtHol.h"
#include <algorithm>

namespace island::tocht::hol
{
namespace
{
struct Punt3 { double x,y,z; };
double Meng(double a,double b,double t) { return a+(b-a)*t; }
double Tussen(double x,const double (*t)[2],int n) { if(x<=t[0][0]) return t[0][1]; for(int i=1;i<n;i++) if(x<=t[i][0]) return Meng(t[i-1][1],t[i][1],Zacht((x-t[i-1][0])/(t[i][0]-t[i-1][0]))); return t[n-1][1]; }

Rondbaan Leg()
{
    // Control points some eight metres apart; a uniform B-spline through them turns without a jerk.
    std::vector<Punt3> c; const auto V=[&](double r,double w,double z) { const Plat q=Voor(r,w); c.push_back({q.x,q.y,z}); };
    const double Op=.28;                                                       // the top of the sleepers above the floor
    size_t halt=0,k0=0,k1=0,zaal=0,uit=0;
    for(double w:{-3.,4.}) V(485.,w,VoorZ+Op);
    V(484.4,8.6,VoorZ+Op); V(480.8,12.2,VoorZ+Op); V(474.5,13.3,VoorZ+Op); V(467.,12.6,VoorZ+Op+.15);
    k0=c.size();
    // Up through the tunnel: the same line as `Klim`.
    const auto Hoogte=[](double r) { for(size_t i=1;i<Klim.size();i++) if(r>=Klim[i].r) return Meng(Klim[i].z,Klim[i-1].z,Zacht((r-Klim[i].r)/(Klim[i-1].r-Klim[i].r))*.35+.65*(r-Klim[i].r)/(Klim[i-1].r-Klim[i].r)); return Klim.back().z; };
    const auto Zij=[](const auto& t,double r) { for(size_t i=1;i<t.size();i++) if(r>=t[i].r) return Meng(t[i].w,t[i-1].w,(r-t[i].r)/(t[i-1].r-t[i].r)); return t.back().w; };
    for(double r=458.;r>84.;r-=8.) V(r,Zij(Klim,r),Hoogte(r)+Op);
    k1=c.size(); zaal=c.size()+1;
    // The hall: in high up, once round and down. Angle in degrees, metres from the middle, height.
    constexpr double Hoog[][2]={{0.,58.4},{16.,57.6},{40.,49.},{62.,45.5},{84.,44.},{100.,45.},{122.,40.},{140.,34.},{165.,31.},{190.,31.5},{214.,28.},{238.,24.},{262.,20.2},{284.,18.2},{302.,15.},{312.,14.35},{340.,14.3}};
    constexpr double Ver[][2]={{0.,74.},{6.,67.},{14.,61.},{24.,60.},{40.,63.},{60.,66.},{130.,66.},{160.,69.},{180.,73.5},{280.,73.5},{298.,68.},{310.,63.6},{318.,62.}};
    bool gezet=false;
    for(double f=0.;f<=321.;) {      // f: degrees since he came in, at 200 degrees; the angle goes down
        const double r=Tussen(f,Ver,int(std::size(Ver))); const Plat q=Pool(r,(200.-f)*Rad); if(f>311. && !gezet) { halt=c.size(); gezet=true; }
        c.push_back({q.x,q.y,Tussen(f,Hoog,int(std::size(Hoog)))+Op}); f+=8./r/Rad;
    }
    // And out: a quarter turn into the tunnel, beside the footpath.
    for(const auto& q:{Punt3{59.6,-11.4,14.1},Punt3{61.2,-7.2,14.1},Punt3{64.2,-3.6,14.1},Punt3{68.2,-1.5,14.1},Punt3{73.4,-.7,14.05},Punt3{80.,-.4,14.}}) V(q.x,q.y,q.z+Op);
    uit=c.size();
    const auto Vlak=[](double r) { for(size_t i=1;i<Gang.size();i++) if(r>=Gang[i].r) return Meng(Gang[i].z,Gang[i-1].z,Zacht((r-Gang[i].r)/(Gang[i-1].r-Gang[i].r))); return Gang.back().z; };
    for(double r=88.;r<456.;r+=8.) V(r,Zij(Gang,r)-1.75,Vlak(r)+Op);
    V(462.,-9.6,VoorZ+Op+.1); V(469.5,-11.6,VoorZ+Op); V(477.,-11.4,VoorZ+Op); V(482.8,-8.6,VoorZ+Op);
    const int m=int(c.size()); const auto P=[&](double u) {
        const int i=int(std::floor(u)); const double t=u-i; const Punt3 &a=c[size_t(((i-1)%m+m)%m)],&b=c[size_t((i%m+m)%m)],&d=c[size_t((i+1)%m)],&e=c[size_t((i+2)%m)];
        const double w0=(1.-t)*(1.-t)*(1.-t)/6.,w1=(3.*t*t*t-6.*t*t+4.)/6.,w2=(-3.*t*t*t+3.*t*t+3.*t+1.)/6.,w3=t*t*t/6.;
        return Punt3{a.x*w0+b.x*w1+d.x*w2+e.x*w3,a.y*w0+b.y*w1+d.y*w2+e.y*w3,a.z*w0+b.z*w1+d.z*w2+e.z*w3}; };
    // Metres along it, then a point at every metre (a hair more or less, so that it closes).
    std::vector<double> run(1,0.); constexpr int Fijn=24; Punt3 was=P(0.); std::vector<Punt3> fijn(1,was);
    for(int i=1;i<=m*Fijn;i++) { const Punt3 q=P(double(i)/Fijn); run.push_back(run.back()+std::hypot(q.x-was.x,q.y-was.y,q.z-was.z)); fijn.push_back(q); was=q; }
    Rondbaan s; s.n=std::min(MaxSpoor,int(std::lround(run.back()))+1); const double stap=run.back()/(s.n-1);
    const auto Langs=[&](size_t k) { return run[k*size_t(Fijn)]; };
    size_t j=0; for(int i=0;i<s.n;i++) { const double at=std::min(run.back(),i*stap); while(j+2<run.size() && run[j+1]<at) j++; const double t=(at-run[j])/std::max(1.e-9,run[j+1]-run[j]); const Punt3 &a=fijn[j],&b=fijn[j+1]; s.p[i][0]=float(Meng(a.x,b.x,t)-Cx); s.p[i][1]=float(Meng(a.y,b.y,t)-Cy); s.p[i][2]=float(Meng(a.z,b.z,t)); }
    // Leaning into the bends, as it drives there: not more than children like.
    const int n=s.n-1; std::vector<double> scheef(size_t(n),0.),glad(size_t(n),0.);
    for(int i=0;i<n;i++) {
        const auto Q=[&](int k) { return s.p[((i+k)%n+n)%n]; }; const float *a=Q(-4),*b=Q(0),*d=Q(4); const double x0=b[0]-a[0],y0=b[1]-a[1],x1=d[0]-b[0],y1=d[1]-b[1];
        const double bocht=std::atan2(x0*y1-y0*x1,x0*x1+y0*y1)/4.,v=b[2]>VoorZ+12.?12.:4.;
        const double plat=double(i)>Langs(k0) && double(i)<Langs(k1)-10.?.4:1.;      // hardly in the tunnel up
        scheef[size_t(i)]=std::clamp(std::atan(v*v*bocht/9.81)*plat,-.42,.42);
    }
    for(int keer=0;keer<3;keer++) { for(int i=0;i<n;i++) { double t=0.; for(int k=-5;k<=5;k++) t+=scheef[size_t(((i+k)%n+n)%n)]; glad[size_t(i)]=t/11.; } scheef=glad; }
    for(int i=0;i<=n;i++) s.p[i][3]=float(scheef[size_t(i%n)]);
    s.klim0=Langs(k0); s.klim1=Langs(k1); s.zaal0=Langs(zaal); s.hal=Langs(halt)+2.; s.uit=Langs(uit);
    for(int i=int(s.zaal0);i<s.n;i++) { const double h=std::atan2(double(s.p[i][1]),double(s.p[i][0])); if(s.gordijn==0. && std::abs(Rond(h-100.*Rad))<.012) s.gordijn=i*stap; if(s.kop==0. && i>s.gordijn+20. && s.gordijn>0. && std::abs(Rond(h-(DraakH0+.18)))<.012) s.kop=i*stap; }
    return s;
}
}
const Rondbaan& Rails() { static const Rondbaan s=Leg(); return s; }

void Omvang(double u,double& half,double& hoog)
{
    if(u<=Lijf.front().u) { half=Lijf.front().half; hoog=Lijf.front().hoog; return; }
    for(size_t i=1;i<Lijf.size();i++) if(u<=Lijf[i].u) { const double t=Zacht((u-Lijf[i-1].u)/(Lijf[i].u-Lijf[i-1].u)); half=Meng(Lijf[i-1].half,Lijf[i].half,t); hoog=Meng(Lijf[i-1].hoog,Lijf[i].hoog,t); return; }
    half=Lijf.back().half; hoog=Lijf.back().hoog;
}
bool OpDraak(double x,double y,double ruim,double& z,double& u,double& opzij)
{
    const double dx=x-Cx,dy=y-Cy,r=std::hypot(dx,dy); if(std::abs(r-DraakR)>8.+ruim) return false;
    double h=Rond(std::atan2(dy,dx)-DraakH0); if(h<-.06) h+=6.283185307179586; u=h*DraakR; if(u<-ruim || u>DraakLang+ruim) return false;
    double half,hoog; Omvang(u,half,hoog); opzij=r-DraakR; const double q=std::abs(opzij)/half; if(std::abs(opzij)>half+ruim) return false;
    z=Vloer0+hoog*(q<1.?std::sqrt(1.-q*q):0.); return true;
}
}
