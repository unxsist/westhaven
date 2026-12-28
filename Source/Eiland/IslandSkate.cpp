#include "IslandSkate.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace island::skate
{
double Edge(double u,double v)
{
    double d=1.e9; for(const Round& c:Rounds) { const double e=std::hypot(u-c.x,v-c.y)-c.r; if(d>1.e8) { d=e; continue; } const double h=std::max(Flow-std::abs(d-e),0.)/Flow; d=std::min(d,e)-h*h*Flow*.25; }
    return d;
}
double Rise(double u,double v)
{
    const double d=Edge(u,v);
    if(d>=0.) return d<Deck?High:High-(d-Deck)*Slope;
    const double s=std::max(0.,Run+d); double z=Radius-std::sqrt(Radius*Radius-s*s);
    const double r=std::hypot(u-VolcanoX,v-VolcanoY)/VolcanoR; if(r<1.) { const double k=1.-r*r; z+=VolcanoH*k*k*(3.-2.*k); }
    return z;
}
void Own(double x,double y,double& u,double& v) { const double c=std::cos(Turn),s=std::sin(Turn),dx=x-X,dy=y-Y; u=dx*c+dy*s; v=dy*c-dx*s; }
void Map(double u,double v,double& x,double& y) { const double c=std::cos(Turn),s=std::sin(Turn); x=X+u*c-v*s; y=Y+u*s+v*c; }
namespace
{
constexpr double Half=3.14159265358979,Whole=Half*2.;
struct Line { std::vector<double> u,v; double each=0.; };
const Line& Round8()
{
    static const Line line=[] {
        // Round the pool with the hill, across the middle, round the last pool the other way, and back.
        double pu[14],pv[14]; for(int k=0;k<7;k++) { const double a=(45.+45.*k)*Half/180.,b=(130.-44.*k)*Half/180.; pu[k]=-13.+8.*std::cos(a); pv[k]=8.*std::sin(a); pu[7+k]=14.+8.*std::cos(b); pv[7+k]=-1.+8.*std::sin(b); }
        constexpr int Many=14*24; std::vector<double> u(Many),v(Many);
        for(int k=0;k<14;k++) for(int j=0;j<24;j++) { const double t=j/24.; const auto Mix=[&](const double* p) { const double a=p[(k+13)%14],b=p[k],c=p[(k+1)%14],d=p[(k+2)%14]; return .5*(2.*b+(c-a)*t+(2.*a-5.*b+4.*c-d)*t*t+(3.*b-a-3.*c+d)*t*t*t); }; u[size_t(k*24+j)]=Mix(pu); v[size_t(k*24+j)]=Mix(pv); }
        for(int pass=0;pass<6;pass++) for(auto* p:{&u,&v}) { const std::vector<double> was=*p; for(int i=0;i<Many;i++) { double sum=0.; for(int j=-6;j<=6;j++) sum+=was[size_t((i+j+Many)%Many)]; (*p)[size_t(i)]=sum/13.; } }
        // The same steps everywhere.
        std::vector<double> run(size_t(Many)+1,0.); for(int i=0;i<Many;i++) run[size_t(i)+1]=run[size_t(i)]+std::hypot(u[size_t((i+1)%Many)]-u[size_t(i)],v[size_t((i+1)%Many)]-v[size_t(i)]);
        Line l; const int n=int(run.back()/.25); l.each=run.back()/n; int at=0;
        for(int i=0;i<n;i++) { const double s=i*l.each; while(at+1<Many && run[size_t(at)+1]<s) ++at; const double t=(s-run[size_t(at)])/(run[size_t(at)+1]-run[size_t(at)]); const size_t a=size_t(at),b=size_t((at+1)%Many); l.u.push_back(u[a]+(u[b]-u[a])*t); l.v.push_back(v[a]+(v[b]-v[a])*t); }
        return l;
    }();
    return line;
}
}
double Long() { const Line& l=Round8(); return l.each*double(l.u.size()); }
Rit On(double s)
{
    const Line& l=Round8(); const int n=int(l.u.size()); double f=s/l.each; f-=std::floor(f/n)*n;
    const auto At=[&](double q,double& u,double& v) { q-=std::floor(q/n)*n; const int i=int(q)%n,j=(i+1)%n; const double t=q-std::floor(q); u=l.u[size_t(i)]+(l.u[size_t(j)]-l.u[size_t(i)])*t; v=l.v[size_t(i)]+(l.v[size_t(j)]-l.v[size_t(i)])*t; };
    double u,v,ua,va,ub,vb,uc,vc,ud,vd; At(f,u,v); At(f-1.2,ua,va); At(f+1.2,ub,vb); At(f-7.,uc,vc); At(f+7.,ud,vd);
    const double yaw=std::atan2(vb-va,ub-ua),way=std::hypot(ub-ua,vb-va),z=Rise(u,v),ru=-std::sin(yaw),rv=std::cos(yaw);      // to its right
    const double before=std::atan2(v-vc,u-uc),after=std::atan2(vd-v,ud-u),turns=std::remainder(after-before,Whole)/(7.*l.each),speed=std::sqrt(std::max(4.8,31.4-10.8*z));
    Rit r{}; Map(u,v,r.x,r.y); r.z=Floor+z; r.yaw=std::remainder(yaw+Turn,Whole); r.v=speed; r.pitch=std::atan2(Rise(ub,vb)-Rise(ua,va),way);
    r.roll=-std::atan((Rise(u+ru*.25,v+rv*.25)-Rise(u-ru*.25,v-rv*.25))/.5)+std::clamp(speed*speed*turns/9.81,-.5,.5)*.45;
    return r;
}
double Ground(double x,double y,double land)
{
    for(const Pad& p:{Lookout,Home,Fright,Broer}) { const double dx_=x-p.x,dy_=y-p.y,q=dx_*dx_+dy_*dy_,all=p.r+p.soft; if(q<all*all) { const double t=std::clamp((all-std::sqrt(q))/p.soft,0.,1.); return land+(p.z-land)*t*t*(3.-2.*t); } }
    const double dx=x-X,dy=y-Y; if(dx*dx+dy*dy>Reach*Reach) return land;
    double u,v; Own(x,y,u,v); const double d=Edge(u,v),z=Floor+Rise(u,v);
    if(d<=Deck) return z;
    // Behind the edge the bank goes down until it meets the land, and where the land lies higher it comes down to the edge.
    const double up=Floor+High+(d-Deck)*Slope*1.4; return std::min(std::max(land,z),std::max(up,z));
}
}
