// The land of the island: see IslandShape.h, and IslandShapePlan.inl for the drawing itself. Everything here is worked out once, square by
// square and only where somebody asks, on a net of four metres. Between its knots the land is a smooth surface (Catmull-Rom), the same for
// the wheels, the camera, the traffic and the picture.
#include "IslandSim.h"
#include "IslandShape.h"
#include "IslandNoordHart.h"
#include "IslandZuidHart.h"
#include "IslandSites.h"
#include "IslandRail.h"
#include "IslandCityPlan.h"
#include "IslandHavens.h"
#include "IslandTochtHol.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include "IslandSnel.h"

namespace island
{
double Former(double x,double y);         // the island as it was: IslandSim.cpp
double RailGround(double x,double y,double land);

namespace shape
{
namespace
{
#include "IslandShapePlan.inl"
#include "IslandShapeRoads.inl"

double Sq(double a) { return a*a; }
double Ease(double p) { p=std::clamp(p,0.,1.); return p*p*(3.-2.*p); }
double Mix(double a,double b,double t) { return a+(b-a)*t; }
double Dice(int x,int y) { uint32_t h=uint32_t(x)*1619U+uint32_t(y)*31337U+1500450271U; h=(h^(h>>13))*1274126177U; return double(h^(h>>16))/4294967295.; }
double Noise(double x,double y)
{
    const int ix=int(std::floor(x)),iy=int(std::floor(y)); const double u=Ease(x-ix),v=Ease(y-iy);
    return (Dice(ix,iy)*(1.-u)+Dice(ix+1,iy)*u)*(1.-v)+(Dice(ix,iy+1)*(1.-u)+Dice(ix+1,iy+1)*u)*v;
}
// ---- The land as rivers left it: a grid of ten metres out of an erosion simulation, and how far every spot is from the water.
#include "IslandLandGrid.inl"
struct Baked
{
    std::vector<float> h,d,steep;             // height; metres from the water's edge, above zero on land; how steep the land is around here
    Baked():h(size_t(GridW)*GridH),d(h.size()),steep(h.size())
    {
        for(size_t k=0;k<h.size();k++) h[k]=float(int16_t(uint16_t(Grid[k/4]>>(k%4*16))))/32.f;
        Weather(); Drain(); Unstep(); Drain(); Capes(); Lake();
        const auto far=[&](bool land) {       // the exact distance to the nearest spot of the other sort (Felzenszwalb and Huttenlocher)
            constexpr double Far=1.e12; std::vector<double> f(h.size()); for(size_t k=0;k<h.size();k++) f[k]=(h[k]>0.f)==land?Far:0.;
            const int most=std::max(GridW,GridH); std::vector<double> in(size_t(most),0.),out(size_t(most),0.),z(size_t(most)+1,0.); std::vector<int> v(size_t(most),0);
            const auto line=[&](int n,size_t at,size_t step) {
                for(int q=0;q<n;q++) in[size_t(q)]=f[at+size_t(q)*step];
                int k=0; v[0]=0; z[0]=-1.e20; z[1]=1.e20;
                for(int q=1;q<n;q++) { double s; for(;;) { const int p=v[size_t(k)]; s=((in[size_t(q)]+double(q)*q)-(in[size_t(p)]+double(p)*p))/(2.*q-2.*p); if(s<=z[size_t(k)] && k>0) --k; else break; }
                    if(s<=z[size_t(k)]) { v[0]=q; z[0]=-1.e20; z[1]=1.e20; k=0; continue; } ++k; v[size_t(k)]=q; z[size_t(k)]=s; z[size_t(k)+1]=1.e20; }
                k=0;
                for(int q=0;q<n;q++) { while(z[size_t(k)+1]<q) ++k; const int p=v[size_t(k)]; out[size_t(q)]=double(q-p)*(q-p)+in[size_t(p)]; }
                for(int q=0;q<n;q++) f[at+size_t(q)*step]=out[size_t(q)]; };
            for(int i=0;i<GridW;i++) line(GridH,size_t(i),size_t(GridW));
            for(int j=0;j<GridH;j++) line(GridW,size_t(j)*GridW,1);
            return f; };
        const auto in=far(true),out=far(false);
        for(size_t k=0;k<h.size();k++) d[k]=float(h[k]>0.f?(std::sqrt(in[k])-.5)*GridStep:-(std::sqrt(out[k])-.5)*GridStep);
        // The real edge lies between two samples: near it the distance follows from the height and the slope there.
        std::vector<float> raw(h.size());
        for(int j=0;j<GridH;j++) for(int i=0;i<GridW;i++) { const auto at=[&](int a,int b) { return double(std::max(-3.f,h[size_t(std::clamp(b,0,GridH-1))*GridW+size_t(std::clamp(a,0,GridW-1))])); };
            raw[size_t(j)*GridW+size_t(i)]=float(std::hypot(at(i+1,j)-at(i-1,j),at(i,j+1)-at(i,j-1))/(2.*GridStep)); }
        for(int j=0;j<GridH;j++) for(int i=0;i<GridW;i++) { double s=0.; int n=0; for(int b=-3;b<=3;b++) for(int a=-3;a<=3;a++) if(i+a>=0 && j+b>=0 && i+a<GridW && j+b<GridH) { s+=raw[size_t(j+b)*GridW+size_t(i+a)]; ++n; } steep[size_t(j)*GridW+size_t(i)]=float(s/n); }
    }
    // The layered rock of the red plateau: its steps came out of the generator as even as stairs. Here they get coves and noses, notches where
    // the rain runs off, slopes of rubble where a ledge has come down, and layers that dip a little. Roads, railway, river and places keep the
    // land they were laid on, and the shore stays where it is.
    void Weather()
    {
        const int i0=int((Strata.x-Strata.r-GridX)/GridStep),j0=int((Strata.y-Strata.r-GridY)/GridStep),n=int(2.*Strata.r/GridStep)+1; constexpr int Every=4,Reach_=7; const int m=n/Every+2;
        std::vector<float> free(size_t(m*m),0.f),was(size_t(n*n)),now(size_t(n*n)),worn(size_t(n*n)); const auto X=[&](double i) { return GridX+(i0+i)*GridStep; }; const auto Y=[&](double j) { return GridY+(j0+j)*GridStep; };
        std::vector<std::array<double,4>> kept; const auto Along=[&](double ax,double ay,double bx,double by) { if(std::min(std::hypot(ax-Strata.x,ay-Strata.y),std::hypot(bx-Strata.x,by-Strata.y))<Strata.r+200.) kept.push_back({ax,ay,bx,by}); };
        for(const Route& w:Routes()) for(size_t k=0;k+1<w.through.size();k++) Along(w.through[k].x,w.through[k].y,w.through[k+1].x,w.through[k+1].y);
        for(size_t k=0;k+1<std::size(RiverBeds);k++) if(RiverBeds[k].river==RiverBeds[k+1].river) Along(RiverBeds[k].x,RiverBeds[k].y,RiverBeds[k+1].x,RiverBeds[k+1].y);
        for(size_t k=0;k+1<Course.size();k++) Along(Course[k].x,Course[k].y,Course[k+1].x,Course[k+1].y);
        for(const auto& q:StrataKeeps) for(const double a:{-30.,30.}) Along(q[0]+a,q[1]-30.,q[0]+a,q[1]+30.);
        for(int k=0;k<8;k++) Along(SaltLake[0],SaltLake[1],SaltLake[0]+SaltLake[2]*std::cos(k*.7854),SaltLake[1]+SaltLake[2]*std::sin(k*.7854));
        for(int j=0;j<m;j++) for(int i=0;i<m;i++) {
            const double x=X(i*Every),y=Y(j*Every); double far=130.*(1.-std::clamp((std::hypot(x-Strata.x,y-Strata.y)-Strata.r*.8)/(Strata.r*.18),0.,1.)); if(far<=0.) continue;
            for(const auto& a:kept) { const double dx=a[2]-a[0],dy=a[3]-a[1],t=std::clamp(((x-a[0])*dx+(y-a[1])*dy)/std::max(1.e-6,dx*dx+dy*dy),0.,1.); far=std::min(far,std::hypot(x-a[0]-t*dx,y-a[1]-t*dy)); }
            for(const Site& q:Sites()) far=std::min(far,std::hypot(std::max(0.,std::abs(x-q.nx)-q.hx),std::max(0.,std::abs(y-q.ny)-q.hy))-std::max(q.soft,q.wide)*.6);
            double s,side,z; if(RailNear(x,y,130.,s,side,z)) far=std::min(far,std::abs(side)); free[size_t(j*m+i)]=float(Ease((far-34.)/80.));
        }
        const auto At=[&](const std::vector<float>& f,int i,int j) { return double(f[size_t(std::clamp(j,0,n-1)*n+std::clamp(i,0,n-1))]); };
        const auto In=[&](const std::vector<float>& f,double u,double v) { u=std::clamp(u,0.,n-1.001); v=std::clamp(v,0.,n-1.001); const int i=int(u),j=int(v); const double a=u-i,b=v-j; return (At(f,i,j)*(1.-a)+At(f,i+1,j)*a)*(1.-b)+(At(f,i,j+1)*(1.-a)+At(f,i+1,j+1)*a)*b; };
        const auto Loose_=[&](int i,int j) { const double u=double(i)/Every,v=double(j)/Every; const int a=int(u),b=int(v); const double p=u-a,q=v-b; const float* r=&free[size_t(b*m+a)]; return (r[0]*(1.-p)+r[1]*p)*(1.-q)+(r[m]*(1.-p)+r[m+1]*p)*q; };
        for(int j=0;j<n;j++) for(int i=0;i<n;i++) was[size_t(j*n+i)]=h[size_t(j0+j)*GridW+size_t(i0+i)];
        now=was;
        for(int j=0;j<n;j++) for(int i=0;i<n;i++) {
            const size_t k=size_t(j*n+i); const double z=was[k],f=Loose_(i,j)*Ease((z-4.)/24.); if(f<=0.) continue; const double x=X(i),y=Y(j);
            const double wx=88.*(Noise(x*.0068+3.,y*.0068)-.5)+44.*(Noise(x*.017,y*.017+9.)-.5)+20.*(Noise(x*.041+7.,y*.041)-.5),wy=88.*(Noise(x*.0068,y*.0068+21.)-.5)+44.*(Noise(x*.017+13.,y*.017)-.5)+20.*(Noise(x*.041,y*.041+5.)-.5);
            now[k]=float(std::max(4.,In(was,i+f*wx/GridStep,j+f*wy/GridStep)+f*17.*(Noise(x*.0031+5.,y*.0031)-.5)));
        }
        worn=now;
        for(int j=0;j<n;j++) for(int i=0;i<n;i++) {
            const size_t k=size_t(j*n+i); const double z=now[k],f=Loose_(i,j)*Ease((z-4.)/24.); if(f<=0.) continue; const double x=X(i),y=Y(j);
            const double notch=1.-std::abs(Noise(x*.0085+31.,y*.0085)+.35*(Noise(x*.027,y*.027+3.)-.5)-.5)/.042,rubble=Ease((Noise(x*.0056,y*.0056+17.)-.50)/.14); if(notch<=0. && rubble<=0.) continue;
            double low=z,sum=0.,all=0.; for(int b=-Reach_;b<=Reach_;b++) for(int a=-Reach_;a<=Reach_;a++) { const double r=std::hypot(a,b); if(r>Reach_+.2) continue; const double o=At(now,i+a,j+b),w=1.-r/(Reach_+1.); if(r<=5.) low=std::min(low,o); sum+=o*w; all+=w; }
            double to=z+(sum/all-z)*rubble*.92; if(notch>0.) to+=(std::max(low,to-34.)-to)*.85*Ease(notch*1.6); worn[k]=float(z+(to-z)*f);
        }
        for(int j=0;j<n;j++) for(int i=0;i<n;i++) h[size_t(j0+j)*GridW+size_t(i0+i)]=worn[size_t(j*n+i)];
    }
    // Where the notches of the rain broke off, single samples lay ten to thirty metres deep in level ground: shafts he fell into and could not climb out of.
    // Every hollow deeper than a metre and a half and smaller than some fifty metres across fills up to where its water would run over the edge.
    void Drain()
    {
        std::vector<int> in,rim; const int around[8]={-1,1,-GridW,GridW,-GridW-1,-GridW+1,GridW-1,GridW+1};
        for(int j=2;j<GridH-2;j++) for(int i=2;i<GridW-2;i++) {
            const int k=j*GridW+i; const float low=h[size_t(k)]; if(low<1.5f) continue;
            bool least=true; for(int a:around) if(h[size_t(k+a)]<low) { least=false; break; } if(!least) continue;
            in.assign(1,k); rim.clear(); float level=low; bool out=false;
            while(in.size()<=24) {
                for(int a:around) { const int q=in.back()+a,x=q%GridW,y=q/GridW; if(x<1 || y<1 || x>=GridW-1 || y>=GridH-1) { out=true; break; } if(std::find(in.begin(),in.end(),q)==in.end() && std::find(rim.begin(),rim.end(),q)==rim.end()) rim.push_back(q); }
                if(out) break;
                const auto next=std::min_element(rim.begin(),rim.end(),[&](int a,int b) { return h[size_t(a)]<h[size_t(b)]; });
                if(h[size_t(*next)]<level) { out=true; break; }                 // here it runs over
                level=h[size_t(*next)]; in.push_back(*next); *next=rim.back(); rim.pop_back();
            }
            if(!out || level-low<1.5f) continue;
            for(int q:in) h[size_t(q)]=std::max(h[size_t(q)],level);
            for(int turn=0;turn<2;turn++) for(int q:in) { float sum=0.f; for(int a:around) sum+=h[size_t(q+a)]; h[size_t(q)]=std::max(level,sum*.125f); }      // no flat lid: it follows the ground round it
        }
    }
    // A cliff that runs askew over a grid of ten metres comes out as a row of equal teeth. Along the foot and the brink the line is drawn straight again
    // (every contour moves by how sharply it bends): how high and how steep the cliff is stays, and so do its coves and noses.
    void Unstep()
    {
        std::vector<float> now(h.size()); for(int pass=0;pass<4;pass++) {
            now=h; for(int j=1;j<GridH-1;j++) for(int i=1;i<GridW-1;i++) {
                const size_t k=size_t(j)*GridW+size_t(i); const auto at=[&](int m,int n) { return double(h[size_t(j+n)*GridW+size_t(i+m)]); };
                const double hx=(at(1,0)-at(-1,0))*.5,hy=(at(0,1)-at(0,-1))*.5,sum=hx*hx+hy*hy; if(sum<12.) continue; const double z=h[k],grade=std::sqrt(sum)/GridStep;
                const double hxx=at(1,0)-2.*z+at(-1,0),hyy=at(0,1)-2.*z+at(0,-1),hxy=(at(1,1)-at(1,-1)-at(-1,1)+at(-1,-1))*.25;
                double lo=z,hi=z; for(int n=-1;n<=1;n++) for(int m=-1;m<=1;m++) { lo=std::min(lo,at(m,n)); hi=std::max(hi,at(m,n)); }
                now[k]=float(std::clamp(z+.2*Ease((grade-.34)/.3)*(hxx*hy*hy-2.*hx*hy*hxy+hyy*hx*hx)/sum,lo,hi));      // (never lower or higher than all that lies round it: that made shafts and needles)
            }
            h.swap(now);
        }
    }
    // Metres outside the box of a place, below zero inside it.
    static double Beside_(const Site& s,double x,double y) { const double a=std::abs(x-s.nx)-s.hx,b=std::abs(y-s.ny)-s.hy; return std::hypot(std::max(0.,a),std::max(0.,b))+std::min(0.,std::max(a,b)); }
    // Two islands were cut out round the place that lies on them, and it shows. The sea bed round them comes up into capes with a head of rock, spits and coves between:
    // never less land than there was, and nothing in the way of a road, the railway or a boat.
    void Capes()
    {
        for(const Ragged& q:Rags) {
            const Site* site=nullptr; for(const Site& t:Sites()) if(!std::strcmp(t.name,q.site)) site=&t;
            if(!site) continue;
            const double far=q.reach*1.4+q.wide+20.; std::vector<std::array<double,4>> kept; const auto Along=[&](double ax,double ay,double bx,double by) { if(std::hypot(std::max(0.,std::abs((ax+bx)*.5-site->nx)-site->hx),std::max(0.,std::abs((ay+by)*.5-site->ny)-site->hy))<far+200.) kept.push_back({ax,ay,bx,by}); };
            for(const Route& w:Routes()) for(size_t k=0;k+1<w.through.size();k++) { const auto &a=w.through[k],&b=w.through[k+1]; if(std::hypot(std::max(0.,std::abs((a.x+b.x)*.5-site->nx)-site->hx),std::max(0.,std::abs((a.y+b.y)*.5-site->ny)-site->hy))>25.) Along(a.x,a.y,b.x,b.y); }      // the streets of the place itself are no matter
            for(const Haven& w:Havens) Along(w.x,w.y,w.Along(260.,0.),w.Across(260.,0.));
            const int i0=int((site->nx-site->hx-far-GridX)/GridStep),i1=int((site->nx+site->hx+far-GridX)/GridStep),j0=int((site->ny-site->hy-far-GridY)/GridStep),j1=int((site->ny+site->hy+far-GridY)/GridStep);
            for(int j=std::max(0,j0);j<=std::min(GridH-1,j1);j++) for(int i=std::max(0,i0);i<=std::min(GridW-1,i1);i++) {
                float& z=h[size_t(j)*GridW+size_t(i)]; const double x=GridX+i*GridStep,y=GridY+j*GridStep,off=Beside_(*site,x,y),away=off-q.wide; if(off<-46. || away>q.reach*1.4 || x<q.x0 || y<q.y0 || x>q.x1 || y>q.y1) continue;
                double room=200.; for(const auto& a:kept) { const double dx=a[2]-a[0],dy=a[3]-a[1],t=std::clamp(((x-a[0])*dx+(y-a[1])*dy)/std::max(1.e-6,dx*dx+dy*dy),0.,1.); room=std::min(room,std::hypot(x-a[0]-t*dx,y-a[1]-t*dy)); }
                double s,side,track; if(RailNear(x,y,130.,s,side,track)) room=std::min(room,std::abs(side));
                const double free=Ease((room-40.)/70.)*Ease(std::min({x-q.x0,y-q.y0,q.x1-x,q.y1-y})/70.); if(free<=0.) continue;
                const double reach=free*q.reach*(1.15*Ease((Noise(x*.0052+q.seed,y*.0052)-.40)/.34)+.22*(Noise(x*.019,y*.019+q.seed)-.5)),in=reach-away;      // metres inland of the new shore
                const double head=Ease((Noise(x*.0105+q.seed*2.,y*.0105+7.)-.52)/.16)*Ease((reach-60.)/50.),land=in>0.?std::min(3.4,.075*in)+q.head*head*(4.+15.*Noise(x*.021+4.,y*.021+q.seed))*Ease((in-4.)/26.)+1.2*Ease((in-30.)/60.)*Noise(x*.03,y*.03):in*Mix(.07,.34,head);
                if(reach>8. && land>z) z=float(land);
            }
        }
    }
    // The mountain lake: the deep end of the bay of the mud flats, under the wall of the mountains. How much of it is here, 0 to 1: to the south it goes
    // over into the flats and the way for boats.
    static double InLake(double x,double y)
    {
        if(x<-2470. || x>-1900. || y<-1680. || y>-1020.) return 0.;
        const double edge=Mix(-1222.,-1088.,Ease((x+2235.)/95.))+46.*(Noise(x*.017+3.,y*.017)-.5);
        return Ease((edge-y)/46.)*Ease((x+2462.+30.*(Noise(y*.02,x*.02)-.5))/60.);
    }
    // The rivers had filled it with silt to a hand under the water. Now it is a bowl: a clean beach all along its shore that runs out for twenty metres,
    // and then the bottom goes down to where a boat has room and he can dive.
    void Lake()
    {
        const int i0=int((-2470.-GridX)/GridStep),i1=int((-1900.-GridX)/GridStep),j0=int((-1680.-GridY)/GridStep),j1=int((-1020.-GridY)/GridStep);
        std::vector<std::array<double,2>> shore; const auto at=[&](int i,int j) -> float& { return h[size_t(j)*GridW+size_t(i)]; };
        for(int j=j0-6;j<=j1+6;j++) for(int i=i0-6;i<=i1+6;i++) if(at(i,j)>1.5f && (at(i-1,j)<=1.5f || at(i+1,j)<=1.5f || at(i,j-1)<=1.5f || at(i,j+1)<=1.5f)) shore.push_back({double(i),double(j)});
        for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) {
            float& z=at(i,j); const double x=GridX+i*GridStep,y=GridY+j*GridStep,k=InLake(x,y); if(k<=0. || z>1.5f) continue;
            double off=1.e9; for(const auto& q:shore) off=std::min(off,std::hypot(q[0]-i,q[1]-j)); off*=GridStep;
            const double to=off<30.?1.35-.075*off:std::max(-9.5+2.6*Noise(x*.012,y*.012+5.),-.9-.19*(off-30.));
            z=float(z+(std::min(double(z),to)-z)*k);
        }
    }
    double Smooth(const std::vector<float>& f,double x,double y) const
    {
        const double u=std::clamp((x-GridX)/GridStep,1.,GridW-2.001),v=std::clamp((y-GridY)/GridStep,1.,GridH-2.001); const int i=int(u),j=int(v); const double a=u-i,b=v-j;
        const auto w=[](double t,double* p) { p[0]=.5*(-t+2.*t*t-t*t*t); p[1]=.5*(2.-5.*t*t+3.*t*t*t); p[2]=.5*(t+4.*t*t-3.*t*t*t); p[3]=.5*(t*t*t-t*t); }; double p[4],q[4]; w(a,p); w(b,q);
        double s=0.; for(int n=0;n<4;n++) { const float* r=&f[size_t(j-1+n)*GridW+size_t(i-1)]; s+=q[n]*(p[0]*r[0]+p[1]*r[1]+p[2]*r[2]+p[3]*r[3]); } return s;
    }
    double Flat(const std::vector<float>& f,double x,double y) const
    {
        const double u=std::clamp((x-GridX)/GridStep,0.,GridW-1.001),v=std::clamp((y-GridY)/GridStep,0.,GridH-1.001); const int i=int(u),j=int(v); const double a=u-i,b=v-j; const float* r=&f[size_t(j)*GridW+size_t(i)];
        return (r[0]*(1.-a)+r[1]*a)*(1.-b)+(r[GridW]*(1.-a)+r[GridW+1]*a)*b;
    }
};
const Baked& Land_() { static const Baked land; return land; }
double Grid16(const unsigned long long* a,int k) { return double(int16_t(uint16_t(a[k/4]>>(k%4*16))))/32.; }
double Grid8(const unsigned long long* a,int k) { return double(uint8_t(a[k/8]>>(k%8*8)))/255.; }
template<class F> double Between(int w,int h,double u,double v,F&& at)
{
    u=std::clamp(u,0.,w-1.001); v=std::clamp(v,0.,h-1.001); const int i=int(u),j=int(v); u-=i; v-=j; return (at(j*w+i)*(1.-u)+at(j*w+i+1)*u)*(1.-v)+(at((j+1)*w+i)*(1.-u)+at((j+1)*w+i+1)*u)*v;
}
// How open the sea lies here, 0 a cove or a lake, 1 the ocean coast; and how much fresh lava there is.
double Open_(double x,double y) { return Between(OpenW,OpenH,(x-GridX)/OpenStep,(y-GridY)/OpenStep,[](int k) { return Grid8(OpenGrid,k); }); }
// The volcanoes have a grid of their own: which one lies here, or none.
int OnBerg(double x,double y,double less=0.) { for(int k=0;k<Bergs;k++) if(x>BergAt[k][0]+less && y>BergAt[k][1]+less && x<BergAt[k][0]+(BergN-1)*BergStep-less && y<BergAt[k][1]+(BergN-1)*BergStep-less) return k; return -1; }
double Lava_(double x,double y) { const int n=OnBerg(x,y); return n>=0?Between(BergN,BergN,(x-BergAt[n][0])/BergStep,(y-BergAt[n][1])/BergStep,[n](int k) { return Grid8(BergLava,n*BergN*BergN+k); }):0.; }
// The ground a site brought along. The kart track was an island: now that it lies in the land, its old sea is filled up and the hills of its old neighbour stay behind.
// The gold town lay in a pit of rock walls; the canyon has better ones a little further out.
// The four islets in the fjord and in the lagoon. On the old island they were round as a coin; now each has a rocky head to the weather, a cove
// with a beach on the other side, and a shore that goes in and out. n: which one.
double Islet(int n,double x,double y)
{
    struct Kind_ { double head,cove,high,size; }; static constexpr Kind_ kinds[]={{2.5,-.9,24.,1.},{-2.2,.7,31.,1.06},{-.6,2.2,9.,.98},{.9,-2.6,12.,1.04}}; const Kind_& k=kinds[n];
    const double r=std::hypot(x,y),a=std::atan2(y,x),cx=std::cos(a),cy=std::sin(a),s=n*17.3+4.;
    const double edge=k.size*(74.+46.*(Noise(cx*1.25+s,cy*1.25+s)-.5)+26.*(Noise(cx*2.9+s,cy*2.9-s)-.5)+14.*(Noise(x*.045+s,y*.045)-.5));
    const double bx=72.*std::cos(k.cove),by=72.*std::sin(k.cove),bay=std::hypot(x-bx,y-by),in=std::min(edge-r-34.*std::exp(-Sq(bay/27.)),46.);      // metres from the water's edge
    const double steep=Ease((std::cos(a-k.head)+.35)/.7),rough=Noise(x*.07+s,y*.07)-.5;
    if(in<0.) return std::max(-13.,in*Mix(.12,.42,steep)-.5*Ease(-in/6.));
    const double hx=x-24.*std::cos(k.head),hy=y-24.*std::sin(k.head),top=k.high*std::exp(-(hx*hx+hy*hy)/Sq(33.*k.size))+.34*k.high*std::exp(-(Sq(x+20.*cy)+Sq(y-20.*cx))/Sq(26.));
    const double beach=std::min(in*.085,2.2)+std::max(0.,in-22.)*.05,cliff=(5.+.24*k.high)*Ease(in/7.);
    return Mix(beach,cliff,steep)+top*Ease(in/22.)*(1.+.55*rough)+1.1*rough*Ease(in/9.);
}
double Own(const Site& s,double x,double y)
{
    static const int islet=[] { int n=0; for(const Site& t:SiteTable) { if(&t-SiteTable>=0 && !std::strcmp(t.name,"meereiland1")) return n; ++n; } return -99; }();
    if(const int n=int(&s-SiteTable)-islet;n>=0 && n<5 && n!=2) return Islet(n>2?n-1:n,x-s.nx,y-s.ny);      // two in the fjord, the harbour of the lagoon between them in the table, two in the lagoon
    static constexpr double KartX=at::kartbaan.X(-3050.),KartY=at::kartbaan.Y(2450.),GoldX=at::goudstad.X(1600.),GoldY=at::goudstad.Y(-1700.);
    double z=Former(x-s.nx+s.x,y-s.ny+s.y)+s.lift;
    if(s.nx==KartX && s.ny==KartY) return std::clamp(z,Ground,Ground+.5);
    if(s.nx==GoldX && s.ny==GoldY) return std::clamp(z,57.4,61.);
    // Where a cape begins the old shore of the place is gone.
    // Water of the old island along the edge of the box goes too, along a line that wanders: else a straight ditch stays behind.
    for(const Ragged& q:Rags) if(!std::strcmp(s.name,q.site)) if(const double off=Baked::Beside_(s,x,y)+44.*Noise(x*.017+q.seed,y*.017+5.)*Ease((1.5-z)/1.6),near=Ease(std::min({x-q.x0,y-q.y0,q.x1-x,q.y1-y})/70.);off>0. && near>0.)
        if(const double cape=Land_().Smooth(Land_().h,x,y);cape>z) z+=(cape-z)*Ease(off/(26.+46.*Noise(x*.021,y*.021+q.seed)))*near;
    // The empty field north of the container harbour is sand that blew together: rows of dunes with a hollow between them.
    if(!std::strcmp(s.name,"overkant") && y<-640.) { const double rows=1.-std::abs(2.*Noise(x*.013+y*.009+3.,y*.031-x*.007)-1.),free=Ease((-640.-y)/48.)*Ease((z-2.1)/.8)*Ease((1660.-x)/70.); return z+free*(8.5*rows*rows+2.2*(Noise(x*.06,y*.06+4.)-.35)); }
    return z;
}
int Biome_(int i,int j) { const int k=std::clamp(j,0,BiomeH-1)*BiomeW+std::clamp(i,0,BiomeW-1); return int(BiomeGrid[k/16]>>(k%16*4))&15; }

// ---- The rivers: a bed cut into the land, the water a little lower than its banks, never uphill. It goes down in steps, as brooks do: a pool, a rapid, a pool; and where it is steep, a fall.
using shape::Reach;
double Deep(double half) { return 1.28+.09*half; }
std::vector<std::vector<Reach>> Rivers_()
{
    std::vector<std::vector<Bend>> raw; constexpr int n=int(std::size(RiverBeds)); int last=-1;
    for(int k=0;k<n;k++) { const Bed_& b=RiverBeds[k]; if(b.river!=last) raw.emplace_back(); last=b.river; raw.back().push_back({double(b.x),double(b.y),double(b.z),double(b.half),0.}); }
    for(auto& r:raw) std::reverse(r.begin(),r.end());          // from the spring down
    { auto &up=raw[size_t(CourseAfter)],&down=raw[size_t(CourseBefore)]; const auto near=[](const Bend& a,const Bend& b) { return std::hypot(a.x-b.x,a.y-b.y); };
      while(up.size()>2 && (up.back().x>Course.front().x-14. || near(up.back(),Course.front())<14.)) up.pop_back();
      size_t first=0; for(size_t i=0;i<down.size();i++) if(near(down[i],Course.back())<14.) first=i+1;
      up.insert(up.end(),Course.begin(),Course.end()); up.insert(up.end(),down.begin()+long(first),down.end()); raw[size_t(CourseBefore)].clear(); for(const int k:Dry) raw[size_t(k)].clear(); std::erase_if(raw,[](const std::vector<Bend>& r) { return r.empty(); }); }
    // Where it ran under the shoulder of a road it moves over a little.
    for(auto& r:raw) for(Bend& b:r) for(const Aside& go:Asides) if(const double w=1.-Ease(std::hypot(b.x-go.x,b.y-go.y)/go.reach);w>0.) { b.x+=go.dx*w; b.y+=go.dy*w; }
    std::vector<std::vector<Reach>> out;
    for(const auto& r:raw) {
        std::vector<Reach> v; const int m=int(r.size()); double run=0.,next=0.;
        for(int i=0;i+1<m;i++) { // through the points, without kinks (centripetal)
            const Bend &b=r[size_t(i)],&c=r[size_t(i+1)],&a=r[size_t(std::max(0,i-1))],&d=r[size_t(std::min(m-1,i+2))]; const auto gap=[](const Bend& p,const Bend& q) { return std::max(1.e-3,std::sqrt(std::hypot(p.x-q.x,p.y-q.y))); };
            const double t0=i?gap(a,b):gap(b,c),t1=gap(b,c),t2=i+2<m?gap(c,d):gap(b,c),l=std::hypot(c.x-b.x,c.y-b.y);
            const auto curve=[&](double p,double q,double u,double w,double t) { const double m1=t1*((q-p)/t0-(u-p)/(t0+t1)+(u-q)/t1),m2=t1*((u-q)/t1-(w-q)/(t1+t2)+(w-u)/t2),t_2=t*t,t_3=t_2*t; return q+m1*t+(-3.*q+3.*u-2.*m1-m2)*t_2+(2.*q-2.*u+m1+m2)*t_3; };
            for(;next<run+l;next+=4.) { const double t=(next-run)/l; v.push_back({curve(a.x,b.x,c.x,d.x,t),curve(a.y,b.y,c.y,d.y,t),Mix(b.z,c.z,t),Mix(b.half,c.half,t),0.,0.,Mix(b.gorge,c.gorge,t),b.under && (c.under || t<.06)}); } run+=l; }
        { const Bend& e=r.back(); v.push_back({e.x,e.y,e.z,e.half,0.,0.,e.gorge,false}); }
        for(size_t i=1;i<v.size();i++) { v[i].run=v[i-1].run+std::hypot(v[i].x-v[i-1].x,v[i].y-v[i-1].y); v[i].z=std::min(v[i].z,v[i-1].z); }
        for(Reach& e:v) e.half*=1.+1.15*(1.-Ease(e.run/24.));          // it springs from a round pool
        // The steps. The water goes down first and then stands: so it lies lower than the even line, never higher than its banks.
        std::vector<double> z; for(const Reach& e:v) z.push_back(e.z);
        for(size_t i=0;i+2<v.size();) {
            size_t to=i+1; const double slope=(z[i]-z[std::min(v.size()-1,i+6)])/std::max(1.,v[std::min(v.size()-1,i+6)].run-v[i].run),long_=std::clamp(4.2/std::max(.02,slope),15.,38.)*(.8+.4*Noise(v[i].x*.07,v[i].y*.07));
            while(to+1<v.size() && v[to].run-v[i].run<long_) to++;
            bool calm=slope<.02 || z[to]<.7; for(size_t k=i;k<=to;k++) calm=calm || v[k].under;
            if(!calm) for(size_t k=i;k<=to;k++) { const double t=(v[k].run-v[i].run)/std::max(1.,v[to].run-v[i].run); v[k].z=z[i]+(z[to]-z[i])*Mix(t,Ease(t/.42),.86); }
            i=to;
        }
        for(size_t i=0;i<v.size();i++) { const size_t a=i?i-1:0,b=std::min(v.size()-1,i+1); v[i].slope=std::max(0.,(v[a].z-v[b].z)/std::max(1.,v[b].run-v[a].run)); }
        out.push_back(std::move(v));
    }
    // A brook that ends in another one comes down to its water and runs on to the middle of it.
    for(auto& v:out) if(v.back().z>.3) {
        const Reach* to=nullptr; double best=40.; for(const auto& other:out) if(&other!=&v) for(const Reach& e:other) if(const double d=std::hypot(e.x-v.back().x,e.y-v.back().y);d<best) { best=d; to=&e; }
        if(!to) continue;
        const double level=std::min(v.back().z,to->z);
        if(best>1.) { Reach e=v.back(); const double run=e.run; e.x=to->x; e.y=to->y; e.run=run+best; v.push_back(e); }
        for(Reach& e:v) e.z=std::min(e.z,level+.16*std::max(0.,v.back().run-e.run-4.));
        for(size_t i=0;i<v.size();i++) { const size_t c=i?i-1:0,d=std::min(v.size()-1,i+1); v[i].slope=std::max(0.,(v[c].z-v[d].z)/std::max(1.,v[d].run-v[c].run)); }
    }
    return out;
}
struct Beds
{
    struct Bit { double x0,y0,x1,y1,z0,z1,h0,h1,g0,g1,s0,s1; bool under; };
    static constexpr double Cell=80.; static constexpr int Side=180; std::vector<int> first,bits; std::vector<Bit> all;
    static int Index(double v) { return std::clamp(int((v+world::Far)/Cell),0,Side-1); }
    Beds() { std::vector<std::vector<int>> c(size_t(Side)*Side); for(const auto& r:shape::Rivers()) for(size_t k=0;k+1<r.size();k++) { const Reach &a=r[k],&b=r[k+1]; const int nth=int(all.size()); all.push_back({a.x,a.y,b.x,b.y,a.z,b.z,a.half,b.half,a.gorge,b.gorge,a.slope,b.slope,a.under});
            for(int y=Index(std::min(a.y,b.y)-46.);y<=Index(std::max(a.y,b.y)+46.);y++) for(int x=Index(std::min(a.x,b.x)-46.);x<=Index(std::max(a.x,b.x)+46.);x++) c[size_t(y)*Side+size_t(x)].push_back(nth); }
        first.push_back(0); for(const auto& v:c) { bits.insert(bits.end(),v.begin(),v.end()); first.push_back(int(bits.size())); } }
};
struct Flowing { double d=1.e9,z=0.,half=1.,dx=0.,dy=0.,gorge=0.,slope=0.,side=0.; bool under=false; };       // metres from the middle, how high the water, half its width, which way it runs (down), how much of a gorge, how steeply it goes down
bool River_(double x,double y,Flowing& f)
{
    static const Beds beds; const size_t c=size_t(Beds::Index(y))*Beds::Side+size_t(Beds::Index(x)); double best=46.*46.; const Beds::Bit* in=nullptr; double at=0.;
    for(int i=beds.first[c];i<beds.first[c+1];i++) { const Beds::Bit& b=beds.all[size_t(beds.bits[size_t(i)])]; const double dx=b.x1-b.x0,dy=b.y1-b.y0,l=std::max(1.e-6,dx*dx+dy*dy),t=std::clamp(((x-b.x0)*dx+(y-b.y0)*dy)/l,0.,1.),d=Sq(x-b.x0-t*dx)+Sq(y-b.y0-t*dy); if(d<best) { best=d; in=&b; at=t; } }
    if(!in) return false;
    const double dx=in->x1-in->x0,dy=in->y1-in->y0,l=std::max(1.e-6,std::hypot(dx,dy));
    f={std::sqrt(best),Mix(in->z0,in->z1,at),Mix(in->h0,in->h1,at),dx/l,dy/l,Mix(in->g0,in->g1,at),Mix(in->s0,in->s1,at),((x-in->x0)*-dy+(y-in->y0)*dx)/l,in->under}; return true;
}
double Bedded(double x,double y,double h)
{
    Flowing f; if(!River_(x,y,f) || f.under) return h;
    const double half=f.half*(1.+.22*(Noise(x*.045+3.,y*.045)-.5)),out=f.d-half;
    if(out<=0.) return std::min(h,f.z-Deep(f.half)*Ease(-out/std::max(1.,half*.75)))+.0;
    // The bank: a hand above the water, then as steep as the valley is deep; and where the ground lies lower than the water it is held in.
    const double bank=f.z+.12+.30*Ease(out/2.2),top=bank+std::max(0.,out-2.)*Mix(.30+.25*Noise(x*.03,y*.03+9.),1.25+.7*Noise(x*.05,y*.05+9.),f.gorge)+Sq(std::max(0.,out-14.))*.05;
    h=std::min(h,top); return std::max(h,bank-std::max(0.,out-5.)*.35-Sq(std::max(0.,out-9.))*.05);
}

double Outside(const Site& k,double x,double y)
{
    const double a=std::max(0.,std::abs(x-k.nx)-k.hx+k.round),b=std::max(0.,std::abs(y-k.ny)-k.hy+k.round); return std::hypot(a,b)-k.round;
}

// What can matter in one square of the net: the rest is not looked at.
struct Near { std::vector<const Site*> sites; bool rail=true; };
Near Around(double x,double y,double reach)
{
    Near n; for(const Site& s:Sites()) if(Outside(s,x,y)<std::max(s.soft,s.wide)+reach) n.sites.push_back(&s);
    double s,side,z; n.rail=RailNear(x,y,240.+reach,s,side,z); return n;
}
// How much of this place belongs to a piece of the old island, and what the ground of those pieces is here.
double Weight(double x,double y,const Near& near) { double k=0.; for(const Site* s:near.sites) if(const double o=Outside(*s,x,y);o<s->soft) k=std::max(k,o<=0.?1.:1.-Ease(o/s->soft)); return k; }
double Before(double x,double y,const Near& near)
{
    double h=0.,sum=0.; for(const Site* s:near.sites) if(const double o=Outside(*s,x,y);o<s->soft) { const double w=o<=0.?1.e6:1.-Ease(o/s->soft); h+=w*Own(*s,x,y); sum+=w; }
    return sum>0.?h/sum:Former(x,y);
}

// The islands of ice in the far north: plates that broke off each other, with lanes of open water between them where a boat can go, heaped ice
// where they press together, and loose floes round about. The two landing places with their hamlets keep the ground they have.
constexpr double PackIce[][3]={{2580.,-4000.,112.},{1185.,-4225.,104.}};
double Floes(const Baked& b,double x,double y,double h)
{
    constexpr double Plate=88.,Group=270.; if(h<=0. && b.Smooth(b.d,x,y)<-230.) return h;
    double keep=0.; for(const auto& q:PackIce) keep=std::max(keep,1.-Ease((std::hypot(x-q[0],y-q[1])-q[2])/44.)); if(keep>=1.) return h;
    struct Cell { double x,y,d; int i,j; bool ice; int group; }; Cell c[25]; int n=0; const int u=int(std::floor(x/Plate)),v=int(std::floor(y/Plate));
    for(int j=v-2;j<=v+2;j++) for(int i=u-2;i<=u+2;i++) { Cell& e=c[n++]; e.i=i; e.j=j; e.x=(i+.5+.78*(Dice(i*3+1,j)-.5))*Plate; e.y=(j+.5+.78*(Dice(i,j*3+2)-.5))*Plate; e.d=std::hypot(x-e.x,y-e.y); e.ice=false; e.group=-2; }
    std::sort(c,c+n,[](const Cell& p,const Cell& q) { return p.d<q.d; });
    const int m=9; for(int k=0;k<m;k++) {
        Cell& e=c[k]; const double in=b.Smooth(b.d,e.x,e.y),luck=Dice(e.i*7+3,e.j*5+1); e.ice=in>78. || (in>-8. && luck<.70) || (in>-170. && in<=-30. && luck<.27); if(!e.ice) continue;
        if(in<=-8.) { e.group=1000+k; continue; }      // a loose floe
        double near=1.e9; const int gu=int(std::floor(e.x/Group)),gv=int(std::floor(e.y/Group)); for(int gj=gv-1;gj<=gv+1;gj++) for(int gi=gu-1;gi<=gu+1;gi++) if(const double d=std::hypot(e.x-(gi+.5+.7*(Dice(gi,gj*9+4)-.5))*Group,e.y-(gj+.5+.7*(Dice(gi*9+4,gj)-.5))*Group);d<near) { near=d; e.group=(gj&63)*64+(gi&63)+5000; }
    }
    const auto edge=[&](const Cell& p,const Cell& q) { return (q.d*q.d-p.d*p.d)/(2.*std::max(1.,std::hypot(p.x-q.x,p.y-q.y))); };      // metres to the line between two plates, above zero on the side of the first
    const auto inside=[&](const Cell& p) { double s=90.; for(int k=0;k<m;k++) if(&c[k]!=&p && c[k].group!=p.group) s=std::min(s,edge(p,c[k])); return s; };
    const double sea=h>0.?-7.:h,fray=2.4*(Noise(x*.11,y*.11+3.)-.5); double z;
    if(c[0].ice) {
        double s=inside(c[0]); const double e=edge(c[0],c[1]); if(c[1].ice && c[1].group==c[0].group && e<10.) s=Mix(.5*(s+inside(c[1])),s,Ease(e/10.));
        const double plate=Mix(.9+1.5*Dice(c[0].i+5,c[0].j*3),1.6,1.-Ease(e/9.)),top=std::max(h,plate)*(h>0.?1.:.8)+(c[1].ice && c[1].group==c[0].group && Dice(c[0].i+c[1].i,c[0].j+c[1].j)<.55?(1.5+3.*Noise(x*.16+7.,y*.16))*(1.-Ease(e/6.5)):0.);
        z=std::min(top,-3.4+.44*(s+fray));
    } else { z=sea; for(int k=1;k<m;k++) if(c[k].ice) z=std::max(z,-3.4+.44*fray+.9*edge(c[k],c[0])); }
    return z+(h-z)*keep;
}
// The land before anybody laid a road on it or set a place down in it.
double Natural(double x,double y)
{
    const Baked& b=Land_(); double h=b.Smooth(b.h,x,y); const double d=b.Smooth(b.d,x,y),s=std::max(0.,b.Flat(b.steep,x,y)); double lava=0.;
    if(const int nth=OnBerg(x,y,8.);nth>=0) { // the volcano: smooth on its own grid of four metres
        const double u=(x-BergAt[nth][0])/BergStep,v=(y-BergAt[nth][1])/BergStep; const int i=int(u),j=int(v); const double m=u-i,n=v-j; const auto w=[](double t,double* p) { p[0]=.5*(-t+2.*t*t-t*t*t); p[1]=.5*(2.-5.*t*t+3.*t*t*t); p[2]=.5*(t+4.*t*t-3.*t*t*t); p[3]=.5*(t*t*t-t*t); }; double p[4],q[4]; w(m,p); w(n,q);
        double z=0.; for(int e=0;e<4;e++) for(int a=0;a<4;a++) z+=q[e]*p[a]*Grid16(BergGrid,(nth*BergN+j-1+e)*BergN+i-1+a);
        if(z>-1.) { lava=Lava_(x,y); h=z>0.?z:std::max(z,std::min(h,0.)); }
    }
    if(PackIceAt(x,y)) if(const double f=Floes(b,x,y,h);f!=h) return f>0.?f+Ease(f/1.2)*(.8*(Noise(x*.031,y*.031+3.)-.5)+.35*(Noise(x*.17+5.,y*.17)-.5)):f;
    if(h>0. && d>-6.) {
        // What a grid of ten metres does not know: turf, boulders, ribs in the rock. More of it where the land is steep.
        const double rock=Ease((s-.32)/.4),up=Ease((h-2.5)/9.);
        h+=up*(1.1*(Noise(x*.031,y*.031+3.)-.5)+.45*(Noise(x*.083+5.,y*.083)-.5));
        h+=up*rock*(7.*(Noise(x*.024+9.,y*.024)-.5)+4.2*(Noise(x*.058,y*.058+2.)-.5)+1.7*(Noise(x*.13+4.,y*.13)-.5));
        // Along flat water the sand runs up slowly: a beach, and a low bank of turf behind it. Further inland that ends little by little (it stopped all at once at 70 metres: a wall of five metres along every coast).
        const double soft=(1.-Ease((s-.10)/.22))*(1.-lava)*(1.-Ease((d-60.)/75.)); if(soft>0.) {
            const double sand=Ground*(1.-std::exp(-std::max(0.,d)/19.)),over=std::max(0.,h-sand-std::max(0.,d-26.)*.16);
            h-=over*soft*(1.-Ease((d-40.)/35.)*Ease((over-17.)/15.));      // high land behind the shore is no bank: that stays (a gully of twelve metres ran beside the houses of Kaapkamp)
        }
        return Bedded(x,y,h);
    }
    if(d<-14.) h-=Ease((-d-14.)/70.)*(1.8*Noise(x*.043,y*.043)+4.*Ease((Noise(x*.0071+11.,y*.0071-4.)-.56)*5.));
    return Bedded(x,y,h);
}
// The same with the slopes that lead to the places set down in it.
double Ground_(double x,double y,const Near& near)
{
    double h=Natural(x,y);
    for(const Site* s:near.sites) if(s->wide>0.) if(const double o=Outside(*s,x,y);o<s->wide && (h>.4 || s->z>.4)) { const double t=Ease(o/s->wide); if(h>.4) h=s->z+(h-s->z)*t; }
    return h;
}
constexpr double Step_=4.;               // from knot to knot
struct Hit_ { double d,c; };
Hit_ Nearest(double x,double y) { const Baked& b=Land_(); return {b.Smooth(b.d,x,y),Ease((b.Flat(b.steep,x,y)-.22)/.35)}; }
double Lower(double a,double b,double k) { const double h=std::max(0.,k-std::abs(a-b))/k; return std::min(a,b)-h*h*k*.25; }
// What is dug and heaped up for the ravines and the railway, in the land and in the strip where the old land takes over.
// last: how far away the railway can be at most, for who goes from knot to knot; the next one is a step farther at most, and that keeps the search small.
double Dug(double x,double y,double h,double inland,double kept,const Near& near,double* last=nullptr)
{
    if(h<=.4 || kept>=1. || !near.rail || wijk::Planned(x,y)) { if(last) *last=230.; return h; }      // through a town the trains go on a viaduct (wijk)
    const double before=h,rough=Noise(x*.013+2.,y*.013+8.);
    double s=0.,side=0.,z=0.;
    bool found=false; if(last && *last<230.) found=RailNear(x,y,*last,s,side,z);
    if(!found) found=RailNear(x,y,230.,s,side,z);
    if(last) *last=found?std::min(230.,std::abs(side)*1.02+Step_+1.):230.;
    if(found) {
        const double a=std::abs(side),wide=std::max(0.,a-13.),bank=std::max(0.,a-9.); const RailSpan* r=RailSpanAt(s);
        const double q=r?std::min(s-r->from,r->to-s):0.;
        // Farther out ever steeper, so that nothing breaks off where the line stops asking for anything.
        const double far=Sq(std::max(0.,a-90.)/10.),slant=.24+.34*rough;
        double top=z+1.+wide*slant+far,low=z-.8-bank*.36-far;
        // Over a tunnel the hill climbs away from the mouth, steep but never like a wall: a wall leaves pits beside it.
        if(r && r->on==Footing::Tunnel) { top+=std::min(q,19.)*.78+std::max(0.,q-19.)*1.4+8.*Ease((a-9.)/12.); low=z+std::min(q*.62,11.)-std::max(0.,a-15.)*.36-far; }
        if(r && r->on==Footing::Bridge) { top=z-1.5-std::min(q*.4,6.)+std::max(0.,a-9.)*.6+far; low=z-1.5-q*.62-bank*.36-far; }
        // Beside the mouth of a tunnel the hill comes down to the line.
        if(!r) for(const RailSpan& n:RailSpans()) {
            const double m=std::min(std::abs(s-n.from),std::abs(s-n.to)),by=1.-Ease(m/70.); if(m>70.) continue;
            if(n.on==Footing::Tunnel) top+=8.*by*Ease((a-9.)/12.);
            if(n.on==Footing::Bridge) top+=by*(std::max(0.,a-9.)*.6-wide*slant-2.5);
        }
        h=Lower(h,top,5.); h=std::max(h,std::min(low,inland*.8+1.));
    }
    return before+(h-before)*Ease((1.-kept)*3.);
}
// One place, the slow way: for the roads, that are laid before there is a net.
[[maybe_unused]] double Bare(double x,double y)
{
    const Near near=Around(x,y,0.); const double k=Weight(x,y,near); if(k>=1.) return Before(x,y,near);
    const double h=Ground_(x,y,near); return Dug(x,y,k>0.?h+(Before(x,y,near)-h)*k:h,Nearest(x,y).d,k,near);
}
double Ground0(double x,double y) { const Near near=Around(x,y,0.); return Before(x,y,near); }

// ---- The roads
struct Paths
{
    std::vector<CountryRoad> ways; std::vector<RoadSpan> spans; std::vector<std::vector<double>> loose;      // loose: 1 where a road through a site does not follow the ground of the site, because no car gets up it
    static constexpr double Cell=48.; static constexpr int Side=300;
    struct Bit { int way,at; };
    std::vector<int> first; std::vector<Bit> bits;
    static int Index(double v) { return std::clamp(int((v+world::Far)/Cell),0,Side-1); }
    Paths();
    template<class F> void Around(double x,double y,double within,F&& f) const
    {
        const int x0=Index(x-within),x1=Index(x+within),y0=Index(y-within),y1=Index(y+within);
        for(int cy=y0;cy<=y1;cy++) for(int cx=x0;cx<=x1;cx++) { const size_t c=size_t(cy)*Side+size_t(cx); for(int k=first[c];k<first[c+1];k++) f(bits[size_t(k)]); }
    }
};
const Paths& Laid() { static const Paths paths; return paths; }
double Onto(const Waypoint& a,const Waypoint& b,double x,double y,double& t)
{
    const double dx=b.x-a.x,dy=b.y-a.y; t=std::clamp(((x-a.x)*dx+(y-a.y)*dy)/std::max(1.e-9,dx*dx+dy*dy),0.,1.); return std::hypot(x-a.x-dx*t,y-a.y-dy*t);
}
double Level(double x,double y) { return RailGround(x,y,Ground0(x,y)); }
Paths::Paths()
{
    constexpr double Apart=6.;
    std::vector<Route> routes=Routes(); routes.push_back(Hillside()); routes.push_back(Rondweg()); routes.push_back(Reuzenpad());
    for(const Route& r:routes) {
        const bool ledge=!std::strcmp(r.id,"reuspad"); const double Grade=ledge?.34:r.rank==3?.17:!std::strcmp(r.id,"pas")?.1:.082;         // a footpath may climb, and the mountain road is a real one
        // A side road begins in the middle of the road it leaves, wherever the finder let go of it.
        Route r1=r; for(const int k:{0,int(r.through.size())-1}) if(!r.loop && r.through[size_t(k)].z==Join) { double best=60.; const Waypoint p=r.through[size_t(k)]; for(const CountryRoad& o:ways) for(size_t e=0;e+1<o.line.size();e++) { double t; if(const double d=Onto(o.line[e],o.line[e+1],p.x,p.y,t);d<best) { best=d; r1.through[size_t(k)].x=o.line[e].x+(o.line[e+1].x-o.line[e].x)*t; r1.through[size_t(k)].y=o.line[e].y+(o.line[e+1].y-o.line[e].y)*t; } } }
        CountryRoad w; w.id=r.id; w.name=r.name; w.half=r.half; w.speed=r.speed; w.gap=r.gap; w.offset=r.offset; w.rank=r.rank; w.loop=r.loop;
        // A smooth line, in even steps.
        const int n=int(r.through.size()),legs=r.loop?n:n-1; std::vector<Waypoint> fine; std::vector<double> mark(size_t(n),0.);
        const auto at=[&](int i) -> const Waypoint& { return r.loop?r.through[size_t((i%n+n)%n)]:r1.through[size_t(std::clamp(i,0,n-1))]; };
        for(int k=0;k<legs;k++) { const Waypoint &a=at(k-1),&b=at(k),&c=at(k+1),&d=at(k+2);
            // The pull at each end goes by the distances there: a long straight beside a short bit makes no loop and no kink.
            const double ab=std::sqrt(std::max(1.,std::hypot(b.x-a.x,b.y-a.y))),bc=std::sqrt(std::max(1.,std::hypot(c.x-b.x,c.y-b.y))),cd=std::sqrt(std::max(1.,std::hypot(d.x-c.x,d.y-c.y))); const bool head=!r.loop && !k,tail=!r.loop && k==legs-1;
            for(int i=0;i<24;i++) { const double t=i/24.; const auto f=[&](double e,double u,double v,double z) { const double g=head?v-u:bc*((u-e)/ab-(v-e)/(ab+bc)+(v-u)/bc),q=tail?v-u:bc*((v-u)/bc-(z-u)/(bc+cd)+(z-v)/cd); return u+g*t+(3.*(v-u)-2.*g-q)*t*t+(2.*(u-v)+g+q)*t*t*t; }; fine.push_back({f(a.x,b.x,c.x,d.x),f(a.y,b.y,c.y,d.y),0.}); } }
        fine.push_back(r.loop?r.through.front():r1.through.back());
        std::vector<double> run{0.}; for(size_t i=1;i<fine.size();i++) run.push_back(run.back()+std::hypot(fine[i].x-fine[i-1].x,fine[i].y-fine[i-1].y));
        for(int k=0;k<n;k++) mark[size_t(k)]=run[size_t(std::min(k*24,int(run.size())-1))];
        const int count=std::max(2,int(run.back()/Apart+.5)); const double step=run.back()/count; size_t j=0;
        for(int i=0;i<=count;i++) { const double s=std::min(run.back(),i*step); while(j+2<run.size() && run[j+1]<s) ++j; const double t=std::clamp((s-run[j])/std::max(1.e-9,run[j+1]-run[j]),0.,1.); w.line.push_back({fine[j].x+(fine[j+1].x-fine[j].x)*t,fine[j].y+(fine[j+1].y-fine[j].y)*t,0.}); w.run.push_back(s); }
        // How high: the land with its bumps taken off, no steeper than a car likes, and through every height that is fixed.
        const int m=int(w.line.size()); std::vector<double> land(size_t(m),0.),want(size_t(m),0.),lo(size_t(m),-1.e9),hi(size_t(m),1.e9);
        for(int i=0;i<m;i++) land[size_t(i)]=Bare(w.line[size_t(i)].x,w.line[size_t(i)].y);
        const auto wrap=[&](int i) { return size_t(w.loop?((i%(m-1))+(m-1))%(m-1):std::clamp(i,0,m-1)); };
        for(int i=0;i<m;i++) { double s=0.,q=0.; for(int k=-9;k<=9;k++) { const double g=std::exp(-k*k/32.); s+=g*std::max(3.2,land[wrap(i+k)]); q+=g; } want[size_t(i)]=s/q; }
        const auto hold=[&](double from,double to,double z) { for(int i=0;i<m;i++) if(w.run[size_t(i)]>=from-Apart*.6 && w.run[size_t(i)]<=to+Apart*.6) lo[size_t(i)]=hi[size_t(i)]=z; };
        std::vector<double> fixed(size_t(n),Free);
        for(int k=0;k<n;k++) {
            double z=r.through[size_t(k)].z;
            if(z==Join) { double best=1.e9; for(const CountryRoad& o:ways) for(size_t e=0;e+1<o.line.size();e++) { double t; if(const double d=Onto(o.line[e],o.line[e+1],r.through[size_t(k)].x,r.through[size_t(k)].y,t);d<best) { best=d; z=o.line[e].z+(o.line[e+1].z-o.line[e].z)*t; } } }
            fixed[size_t(k)]=z; if(z>Free+1.) { const double flat=ledge?-2.:(r.half<5.6 && !std::strcmp(r.id,"winter")) || (!std::strcmp(r.id,"kust") && k==n-1)?8.:22.; hold(mark[size_t(k)]-flat,mark[size_t(k)]+flat,z); if(w.loop && !k) hold(run.back()-flat,run.back()+flat,z); }
            // Level all the way between two that are the same.
            if(k && z>Free+1. && fixed[size_t(k-1)]==z) hold(mark[size_t(k-1)],mark[size_t(k)],z);
        }
        // Where it crosses the railway on the level it lies as high as the rails.
        std::vector<std::pair<double,double>> flush;
        // (Under a bridge of its own the railway is no business of this road, however low the ground is there.)
        const auto aloft=[&](int i) { for(const Spanning& d:Decks) if(d.look!=0 && !std::strcmp(d.way,r.id)) { const double u=d.x1-d.x0,v=d.y1-d.y0,t=((w.line[size_t(i)].x-d.x0)*u+(w.line[size_t(i)].y-d.y0)*v)/std::max(1.,u*u+v*v); if(t>0. && t<1. && std::hypot(d.x0+u*t-w.line[size_t(i)].x,d.y0+v*t-w.line[size_t(i)].y)<90.) return true; } return false; };
        if(r.rank<3) for(int i=0;i+1<m;i++) {
            if(aloft(i)) continue;
            double s=0.,a=0.,b=0.,z=0.; if(!RailNear(w.line[size_t(i)].x,w.line[size_t(i)].y,9.,s,a,z) || !RailNear(w.line[size_t(i+1)].x,w.line[size_t(i+1)].y,9.,s,b,z) || a*b>0. || RailSpanAt(s) || std::abs(want[size_t(i)]-z)>2.5) continue;
            for(int k=0;k<m;k++) if(std::abs(w.run[size_t(k)]-w.run[size_t(i)]-3.)<19. && lo[size_t(k)]<-1.e8) lo[size_t(k)]=hi[size_t(k)]=z;
            flush.push_back({w.run[size_t(i)]+(w.run[size_t(i+1)]-w.run[size_t(i)])*std::abs(a)/std::max(.01,std::abs(a)+std::abs(b)),z});
        }
        // A bridge high enough for the boats.
        // Where it crosses a river and has no bridge by hand, it gets one: high enough that he floats through under it.
        static const char* const RiverBridge="De Rivierbrug"; std::vector<Spanning> decks(Decks.begin(),Decks.end());
        if(r.rank<3) for(const auto& river:shape::Rivers()) for(size_t k=0;k+1<river.size();k++) {
            const shape::Reach &a=river[k],&b=river[k+1]; if(a.under || a.z<.4) continue;
            for(int i=0;i+1<m;i++) {
                const Waypoint &p=w.line[size_t(i)],&q=w.line[size_t(i+1)]; if(std::abs(p.x-a.x)+std::abs(p.y-a.y)>30.) continue;
                const double rx=q.x-p.x,ry=q.y-p.y,sx=b.x-a.x,sy=b.y-a.y,c=rx*sy-ry*sx; if(std::abs(c)<1.e-9) continue; const double t=((a.x-p.x)*sy-(a.y-p.y)*sx)/c,u=((a.x-p.x)*ry-(a.y-p.y)*rx)/c; if(t<0. || t>=1. || u<0. || u>=1.) continue;
                const double here=w.run[size_t(i)]+(w.run[size_t(i+1)]-w.run[size_t(i)])*t,across=std::clamp(std::abs(c)/std::max(1.e-6,std::hypot(rx,ry)*std::hypot(sx,sy)),.3,1.),wide=std::min(44.,(w.half+3.+a.half)*std::sqrt(1.-across*across)/across+(a.half+4.5)/across); bool known=false;      // the more they run alongside each other, the longer
                const auto place=[&](double x,double y) { double best=1.e9,s=0.; for(int n2=0;n2<m;n2++) if(const double e=std::hypot(w.line[size_t(n2)].x-x,w.line[size_t(n2)].y-y);e<best) { best=e; s=w.run[size_t(n2)]; } return s; };
                for(const Spanning& d:decks) if(!std::strcmp(d.way,r.id)) { const double from=place(d.x0,d.y0),to=place(d.x1,d.y1); known=known || (here>std::min(from,to)-6. && here<std::max(from,to)+6.); }
                if(known || here<wide+4. || here>w.run.back()-wide-4.) continue;
                const Waypoint e0=RoadAt(w,here-wide),e1=RoadAt(w,here+wide); decks.push_back({r.id,e0.x,e0.y,e1.x,e1.y,a.z+3.1,RiverBridge,0});
            }
        }
        for(const Spanning& d:decks) if(!std::strcmp(d.way,r.id)) {
            const auto place=[&](double x,double y) { double best=1.e9,s=0.; for(int i=0;i<m;i++) if(const double e=std::hypot(w.line[size_t(i)].x-x,w.line[size_t(i)].y-y);e<best) { best=e; s=w.run[size_t(i)]; } return s; };
            const double from=place(d.x0,d.y0),to=place(d.x1,d.y1); spans.push_back({int(ways.size()),from,to,d.name,d.look});
            // From both banks it climbs to that height as a hump, or goes down to it: a low road on posts lies hardly above the water.
            const auto Bank=[&](double where) { for(int k=0;k<n;k++) if(fixed[size_t(k)]>Free+1. && std::abs(mark[size_t(k)]-where)<45.) return fixed[size_t(k)]; double z=3.2,best=1.e9; for(int i=0;i<m;i++) if(const double e=std::abs(w.run[size_t(i)]-where);e<best) { best=e; z=std::max(3.2,land[size_t(i)]); } return z; }; const double bank0=Bank(from-8.),bank1=Bank(to+8.);
            for(int i=0;i<m;i++) if(const double s=w.run[size_t(i)];s>=from-1. && s<=to+1.) {
                if(d.least<=0.) { if(d.look!=2) want[size_t(i)]=land[size_t(i)]=-1.e6; continue; }
                const double t=std::clamp((s-from)/std::max(1.,to-from),0.,1.),line=bank0+(bank1-bank0)*t,far=std::max(0.,std::min(s-from,to-s)); double z=line;
                if(d.look==6) z=d.least+(line-d.least)*(1.-Ease(far/70.)); else if(d.name==RiverBridge) z=std::max(line,d.least); else if(d.least>line) { const auto climb=[&](double end,double off) { return end+(d.least-end)*Ease(std::max(0.,off)/std::max(40.,(d.least-end)/.05)); }; z=std::min(climb(bank0,s-from),climb(bank1,to-s)); }
                lo[size_t(i)]=hi[size_t(i)]=std::max(z,d.look==6?z:line);
            }
            // Through a hill it goes straight from mouth to mouth, and the hill stays as it is.
            if(d.look==2) { int a=0,b=m-1; while(w.run[size_t(a)]<from) a++; while(w.run[size_t(b)]>to) b--; for(int i=a+1;i<b;i++) { const double t=double(i-a)/(b-a); want[size_t(i)]=want[size_t(a)]+(want[size_t(b)]-want[size_t(a)])*t; land[size_t(i)]=-1.e6; } }
            // Over a ravine it runs straight on from the edges; into a hillside that begins at the end of the bridge it makes a cutting.
            if(d.least<=0. && d.look!=2) { int a=0,b=m-1; while(w.run[size_t(a)]<from-7.) a++; while(w.run[size_t(b)]>to+7.) b--; const auto edge=[&](int i) { double s=0.,begin=0.; for(int k=0;k<8;k++) { const Waypoint& p=w.line[wrap(i+(i==a?-k:k))]; const double site=Weight(p.x,p.y,shape::Around(p.x,p.y,0.)); const double g=std::max(3.2,site>.5?Level(p.x,p.y):Bare(p.x,p.y)); if(!k) begin=g; s+=g; } return std::min(s/8.,begin+2.); }; const double za=edge(a),zb=edge(b); for(int i=a;i<=b;i++) want[size_t(i)]=za+(zb-za)*(i-a)/std::max(1,b-a); }
        }
        // Where people live the road lies on the ground as it is, and along the water no higher than the bank can carry.
        std::vector<double> stays(size_t(m),0.),free(size_t(m),0.);
        if(r.rank<3 && std::strcmp(r.id,"heuvel")) {      // (the road over the hill behind the airfield is as steep as it always was)
            std::vector<double> flat(size_t(m),0.); std::vector<char> in(size_t(m),0); for(int i=0;i<m;i++) { const Waypoint& p=w.line[size_t(i)]; in[size_t(i)]=Weight(p.x,p.y,shape::Around(p.x,p.y,0.))>.5; if(in[size_t(i)]) flat[size_t(i)]=Level(p.x,p.y); }
            for(int i=1;i+1<m;i++) if(in[size_t(i-1)] && in[size_t(i)] && in[size_t(i+1)] && std::abs(flat[size_t(i+1)]-flat[size_t(i-1)])>(Grade+.03)*2.*step) for(int k=-8;k<=8;k++) if(i+k>=0 && i+k<m) free[size_t(i+k)]=std::max(free[size_t(i+k)],1.-Ease((std::abs(k)-3)/5.));
        }
        for(int i=0;i<m;i++) {
            const double x=w.line[size_t(i)].x,y=w.line[size_t(i)].y,far=w.run[size_t(i)]; bool over=false;
            for(const RoadSpan& b:spans) over|=b.way==int(ways.size()) && far>b.from-30. && far<b.to+30.;
            if(over) continue;
            stays[size_t(i)]=Ease((Weight(x,y,shape::Around(x,y,0.))-.9)/.09)*(1.-free[size_t(i)]);
            if(stays[size_t(i)]>.5) { const double flat=Level(x,y); if(lo[size_t(i)]<-1.e8 || std::abs(lo[size_t(i)]-flat)>.06) lo[size_t(i)]=hi[size_t(i)]=flat; } else if(lo[size_t(i)]<-1.e8) hi[size_t(i)]=std::min(hi[size_t(i)],std::max({3.2,(Nearest(x,y).d-w.half)*.9+1.2,free[size_t(i)]>0.?std::max(Level(x,y),land[size_t(i)])+14.:land[size_t(i)]}));
        }
        std::vector<double> top=hi,low=lo; const int turns=w.loop?3*(m-1):m-1;
        const auto sweep=[&](std::vector<double>& v,double sign) {
            for(int i=1;i<=turns;i++)
            { double& e=v[wrap(i)]; e=sign>0.?std::min(e,v[wrap(i-1)]+Grade*step):std::max(e,v[wrap(i-1)]-Grade*step); }
            for(int i=turns-1;i>=0;i--) { double& e=v[wrap(i)]; e=sign>0.?std::min(e,v[wrap(i+1)]+Grade*step):std::max(e,v[wrap(i+1)]-Grade*step); } };
        sweep(top,1.); sweep(low,-1.); for(int i=0;i<m;i++) want[size_t(i)]=std::clamp(want[size_t(i)],std::min(low[size_t(i)],top[size_t(i)]),top[size_t(i)]);
        std::vector<double> up=want,down=want; sweep(down,1.); sweep(up,-1.);
        std::vector<double> z(size_t(m),0.); for(int i=0;i<m;i++) z[size_t(i)]=std::clamp(.5*(up[wrap(i)]+down[wrap(i)]),std::min(low[wrap(i)],top[wrap(i)]),top[wrap(i)]);
        for(int turn=0;turn<2;turn++) { const auto old=z; for(int i=0;i<m;i++) { double s=0.,q=0.; for(int k=-3;k<=3;k++) { const double g=4.-std::abs(k); const int e=w.loop?int(wrap(i+k)):std::clamp(i+k,0,m-1); s+=g*old[size_t(e)]; q+=g; } z[size_t(i)]=s/q; } }
        for(int i=0;i<m;i++) if(stays[size_t(i)]>0.) z[size_t(i)]+=(Level(w.line[size_t(i)].x,w.line[size_t(i)].y)-z[size_t(i)])*stays[size_t(i)];
        // What is left of kinks goes out, where the old ground does not hold the road: over a kink he hops at speed.
        for(int turn=0;turn<8;turn++) { const auto old=z; for(int i=w.loop?0:1;i<(w.loop?m:m-1);i++) z[size_t(i)]+=(.25*(old[wrap(i-1)]+old[wrap(i+1)])+.5*old[size_t(i)]-z[size_t(i)])*(1.-stays[size_t(i)]); }
        const auto cross_=[&](double ends) { for(const auto& [cross,level]:flush) { double now=level; for(int i=0;i+1<m;i++) if(w.run[size_t(i)]<=cross && w.run[size_t(i+1)]>cross) now=z[size_t(i)]+(z[size_t(i+1)]-z[size_t(i)])*(cross-w.run[size_t(i)])/(w.run[size_t(i+1)]-w.run[size_t(i)]);
            for(int i=0;i<m;i++) { const double off=std::abs(w.run[size_t(i)]-cross),end=std::min(w.run[size_t(i)],run.back()-w.run[size_t(i)]),free_=ends>0.?Ease((end-1.)/ends):1.; if(off<18.) z[size_t(i)]+=(level-z[size_t(i)])*free_; else z[size_t(i)]+=(level-now)*(1.-Ease((off-18.)/24.))*free_; } } };
        cross_(0.);
        // Both ends come out exactly as high as what they come out on.
        if(!w.loop && r.rank<3) for(const int k:{0,n-1}) if(fixed[size_t(k)]>Free+1.) { const double end=k?run.back():0.,off=fixed[size_t(k)]-z[size_t(k?m-1:0)]; for(int i=0;i<m;i++) z[size_t(i)]+=off*(1.-Ease((std::abs(w.run[size_t(i)]-end)-6.)/60.)); }
        cross_(16.);      // and once more: near an end that had pulled the rails out of the road
        // Where that lifts it off the ground of a site, the ground comes along.
        if(r.rank<3 && std::strcmp(r.id,"heuvel")) for(int i=0;i<m;i++) { const Waypoint& p=w.line[size_t(i)]; if(Weight(p.x,p.y,shape::Around(p.x,p.y,0.))<=.5 || std::abs(z[size_t(i)]-Level(p.x,p.y))<.3) continue; for(int k=-6;k<=6;k++) if(i+k>=0 && i+k<m) free[size_t(i+k)]=std::max(free[size_t(i+k)],1.-Ease((std::abs(k)-2)/4.)); }
        // Where the old ground of a place leans aside under a road, the asphalt stuck into the slope on one side and hung over it on the other: there it gets a bed of its own as well. (Not where a bridge goes over it or lands.)
        if(r.rank<3) for(int i=1;i+1<m;i++) { if(std::strcmp(r.id,"heuvel")) { bool no=Weight(w.line[size_t(i)].x,w.line[size_t(i)].y,shape::Around(w.line[size_t(i)].x,w.line[size_t(i)].y,0.))<=.5; for(const RoadSpan& b:spans) no=no || (b.way==int(ways.size()) && w.run[size_t(i)]>b.from-30. && w.run[size_t(i)]<b.to+30.); if(no) continue; } const Waypoint &p=w.line[size_t(i)],&a=w.line[size_t(i-1)],&b=w.line[size_t(i+1)]; const double long_=std::max(.01,std::hypot(b.x-a.x,b.y-a.y)),nx=-(b.y-a.y)/long_*w.half,ny=(b.x-a.x)/long_*w.half;
            if(std::max(std::abs(z[size_t(i)]-Level(p.x+nx,p.y+ny)),std::abs(z[size_t(i)]-Level(p.x-nx,p.y-ny)))>.3) for(int k=-7;k<=7;k++) if(i+k>=0 && i+k<m) free[size_t(i+k)]=std::max(free[size_t(i+k)],1.-Ease((std::abs(k)-3)/4.)); }
        // And a round foot: from nothing to one in two within ten metres is a kerb, the cars hung over it.
        if(!std::strcmp(r.id,"heuvel")) for(int turn=0;turn<60;turn++) { const auto old=z; for(int i=1;i+1<m;i++) z[size_t(i)]+=.25*(old[size_t(i-1)]-2.*old[size_t(i)]+old[size_t(i+1)])*free[size_t(i)]; }
        // A rope bridge hangs through.
        for(const RoadSpan& b:spans) if(b.way==int(ways.size()) && b.look==3) for(int i=0;i<m;i++) { const double t=(w.run[size_t(i)]-b.from)/(b.to-b.from); if(t>0. && t<1.) z[size_t(i)]-=std::min(4.2,.065*(b.to-b.from))*4.*t*(1.-t); }
        for(int i=0;i<m;i++) { w.line[size_t(i)].z=z[size_t(i)]; w.lift.push_back(z[size_t(i)]-std::max(land[size_t(i)],-1.e5)); }
        for(int i=0;i<m;i++) if(w.lift[size_t(i)]>1.e4) w.lift[size_t(i)]=0.;
        loose.push_back(std::move(free)); ways.push_back(std::move(w));
    }
    std::vector<std::vector<Bit>> cells(size_t(Side)*Side);
    for(int i=0;i<int(ways.size());i++) for(int k=0;k+1<int(ways[size_t(i)].line.size());k++) {
        const Waypoint &p=ways[size_t(i)].line[size_t(k)],&q=ways[size_t(i)].line[size_t(k+1)];
        for(int y=Index(std::min(p.y,q.y));y<=Index(std::max(p.y,q.y));y++) for(int x=Index(std::min(p.x,q.x));x<=Index(std::max(p.x,q.x));x++) cells[size_t(y)*Side+size_t(x)].push_back({i,k});
    }
    first.push_back(0); for(const auto& c:cells) { bits.insert(bits.end(),c.begin(),c.end()); first.push_back(int(bits.size())); }
}
constexpr double Reach_=150.,Broad=440.;     // so far a road cuts and heaps, and so far the hills lean towards it
struct Stretch { int way,from,to; };     // pieces of one road, one after the other, that can matter in a square
std::vector<Stretch> Roadside(double x,double y,double reach)
{
    std::vector<Paths::Bit> all; const Paths& p=Laid(); p.Around(x,y,reach,[&](const Paths::Bit& b) { all.push_back(b); });
    std::sort(all.begin(),all.end(),[](const Paths::Bit& a,const Paths::Bit& b) { return a.way!=b.way?a.way<b.way:a.at<b.at; });
    std::vector<Stretch> out; for(const auto& b:all) { if(!out.empty() && out.back().way==b.way && b.at<=out.back().to+1) out.back().to=std::max(out.back().to,b.at); else out.push_back({b.way,b.at,b.at}); }
    return out;
}
// How much the hills around come up or go down so that a road can lie in them, instead of in a slot or on a wall.
double Lean(double x,double y,const std::vector<Stretch>& roads)
{
    const Paths& all=Laid(); double sum=0.,share=0.,least=Broad;
    for(const Stretch& s:roads) {
        const CountryRoad& w=all.ways[size_t(s.way)];      // always the even points: two squares side by side must find the same
        for(int k=s.from&~1;k<=s.to+1;k+=2) { const size_t i=size_t(std::min(k,s.to+1)); const double a=std::hypot(w.line[i].x-x,w.line[i].y-y); if(a>=Broad) continue;
            const double q=Sq(1.-a/Broad)/(1.+Sq(Sq(a/45.))); sum+=q*w.lift[i]; share+=q; least=std::min(least,a); }
    }
    return share>1.e-12?sum/share*Ease(1.-least/Broad):0.;
}
// How far a site has to let go of its own ground here for a road that is loose in it.
double Loose(double x,double y,const std::vector<Stretch>& roads)
{
    const Paths& all=Laid(); double most=0.;
    for(const Stretch& s:roads) { const std::vector<double>& v=all.loose[size_t(s.way)]; const CountryRoad& w=all.ways[size_t(s.way)];
        for(int k=s.from;k<=s.to;k++) if(v[size_t(k)]>0. || v[size_t(k+1)]>0.) { double t; const double d=Onto(w.line[size_t(k)],w.line[size_t(k+1)],x,y,t); most=std::max(most,(v[size_t(k)]+(v[size_t(k+1)]-v[size_t(k)])*t)*(1.-Ease((d-w.half-6.)/40.))); } }
    for(const Bay& q:Bays) if(std::abs(q.x-x)<40. && std::abs(q.y-y)<40.) most=std::max(most,1.-Ease((std::hypot(x-q.x,y-q.y)-14.)/24.));      // a lay-by with a view lies level, also on the hill of a place
    return most;
}
// The roads along the cliffs and through the red canyons lie between rocks. All others have soft shoulders.
bool Rocky_(const CountryRoad& w) { for(const char* id:{"noord","kop","goud","staart","kloofpad"}) if(!std::strcmp(w.id,id)) return true; return false; }
// The land as the roads want it: hillsides run through them, cut away above and heaped up below, and level under the asphalt.
// The bridges of 27 December stand in deep water right from the shore. There the bank goes on under their first metres, or the drawn ground, a smooth line through knots of four metres, swings up through the deck.
bool Afoot(const CountryRoad& w) { return !std::strcmp(w.id,"noord") || !std::strcmp(w.id,"sport") || !std::strcmp(w.id,"kermis"); }
double Graded(double x,double y,double h,double inland,double kept,const std::vector<Stretch>& roads)
{
    if(roads.empty()) return h;
    const Paths& all=Laid(); const double before=h,rough=Noise(x*.017+5.,y*.017-3.);
    struct Touch { double a,z,half,deck,bore; bool rocky; double steep,mouth,drop; bool path,foot; }; Touch hit[24]; int hits=0;      // bore: metres into a tunnel
    for(const Stretch& s:roads) {
        const CountryRoad& w=all.ways[size_t(s.way)]; double last=1.e9,here=1.e9,t0=0.; bool falling=false; const bool rocky=Rocky_(w);
        const auto keep=[&](int k,double d,double t) {
            if(d>=Reach_ || hits>=24) return;
            const size_t i=size_t(k); double deck=0.,bore=0.,steep=0.,mouth=0.,drop=.8,sunk=0.;      // sunk: under the first metres of a bridge the ground already lies half a metre lower, or grass and rock stick up through the deck. drop: how steeply the ground goes down under a bridge; steep: 1 beside a bridge or a tunnel, 0 from ninety metres on. mouth: beside a tunnel
            for(const RoadSpan& n:all.spans) if(n.way==s.way) { const double at=w.run[i]+(w.run[i+1]-w.run[i])*t; const double gap=std::max(n.from-at,at-n.to); steep=std::max(steep,1.-Ease((gap-4.)/90.)); if(n.look==2) mouth=std::max(mouth,1.-Ease(gap/60.)); if(n.look==2) bore=std::max(bore,std::min(at-n.from,n.to-at)); else { const double in=std::min(at-n.from,n.to-at)-7.; if(w.rank<3) sunk=std::max(sunk,Afoot(w)?.8*Ease((in+5.4)/3.4):.55*Ease((in+5.7)/4.)); if(in>deck) { deck=in; drop=n.look==3?4.:n.look==1?1.3:.8; } } }      // the ground goes on under both ends of a bridge
            hit[hits++]={d,w.line[i].z+(w.line[i+1].z-w.line[i].z)*t-sunk,w.rank==3?w.half-.9:w.half,deck,bore,rocky,steep,mouth,drop,w.rank==3,Afoot(w)}; };  
        // Every place where this road comes nearest: both sides of a hairpin count.
        for(int k=s.from;k<=s.to;k++) {
            double t; const double d=Onto(w.line[size_t(k)],w.line[size_t(k+1)],x,y,t);
            if(k==s.from) { falling=true; here=d; t0=t; continue; }
            if(d>here+1.e-9 && falling) { keep(k-1,here,t0); falling=false; } else if(d<here-1.e-9) falling=true;
            last=here; here=d; t0=t;
        }
        if(falling) keep(s.to,here,t0);
        (void)last;
    }
    if(!hits) return h;
    double top=1.e9,low=-1.e9,topOut=0.,lowOut=0.;
    // On a road and beside it that road alone says how high: another one close by, higher or lower, begins where its shoulder ends.
    int first=0; for(int i=1;i<hits;i++) if(hit[i].a-hit[i].half<hit[first].a-hit[first].half) first=i;
    const double mine=hit[first].bore>8.?0.:1.-Ease((hit[first].a-hit[first].half-4.)/14.);
    for(int i=0;i<hits;i++) {
        const Touch& t=hit[i]; const double u=std::max(0.,t.a-t.half-3.),edge=Sq(std::max(0.,u-95.)/4.5),turn=Sq(std::max(0.,u-24.)/13.)+edge;      // ever steeper: nothing breaks off where the road stops asking
        const double e=t.rocky && t.half>4.?Sq(std::max(0.,u-2.))/(std::max(0.,u-2.)+2.):u;                                    // a verge five metres wide before the rock begins
        double over=t.z+e*(.42+.5*rough+(.38-.5*rough)*t.steep*(1.-t.mouth))+turn,under=t.z-e*(.36+.22*rough+(.24-.22*rough)*t.steep)-turn;
        if(t.path) { over=t.z+u*1.1+turn; under=t.z-u*(.8+.9*t.steep)-turn; }      // a footpath asks for no more than a ledge
        // Beside a road that many cars take the land runs up and down gently, with a round foot: whoever misses the bend rolls out there.
        if(!t.rocky) { const double v=u*u/(u+4.*(1.-t.steep)+.01),far=Sq(std::max(0.,u-30.)/12.)+edge; over=t.z+v*(.24+.26*rough+(.56-.26*rough)*t.steep)+far; under=t.z-v*(.24+.16*rough+(.36-.16*rough)*t.steep)-far; }
        if(t.steep>0. && u>4.) { const double rock=t.steep*(1.-t.mouth)*std::min(u-4.,30.)*(.55*(Noise(x*.047+2.,y*.047)-.5)+.28*(Noise(x*.13,y*.13+3.)-.5)); over+=rock; under+=rock; }
        if(t.mouth>0.) over+=t.mouth*(12.5*Ease((u-5.)/14.)+u*.12);
        if(t.bore>8.) { over=t.z+12.5+(t.bore-8.)*1.1+u*.79+turn+Ease((t.bore-8.)/26.)*std::min(75.,t.bore-8.+u)*(.62*Noise(x*.019+4.,y*.019)+.42*Noise(x*.052,y*.052+7.)+.2*Noise(x*.14,y*.14)); under=u<12.?t.z+std::min((t.bore-8.)*1.7,10.5)-std::max(0.,u-3.)*.7:-1.e9; }     // the hill goes on over a tunnel
        else if(t.deck>0.) { const double far=t.rocky?turn:Sq(std::max(0.,u-30.)/12.)+edge; over=t.z-1.6-std::min(t.deck*.5,6.)+u*.8+far; under=t.z-1.6-t.deck*t.drop*(t.path?1.:.66+.42*Noise(x*.031+5.,y*.031)+.4*Noise(x*.09,y*.09+2.))-u*(t.path?1.7:.42+.55*Noise(x*.037,y*.037+8.))-far; }
        if(i!=first && mine>0.) { const double z=hit[first].z-(hit[first].deck>0.?1.6+hit[first].deck:0.); over+=(std::max(over,z)-over)*mine; under+=(std::min(under,z)-under)*mine; }
        if(over<top) { top=over; topOut=u; } if(under>low) { low=under; lowOut=u; }
    }
    // The sea is not filled up for a road, but the road itself lies on something: a steep bank goes down from its shoulder. Without that the ground broke off right beside the asphalt on a cliff, along the mountain lake and at the head of a bridge.
    double bank=-1.e9; for(int i=0;i<hits;i++) if(const Touch& t=hit[i];t.deck<=0. && t.bore<=0. && !t.path) { const double u=std::max(0.,t.a-t.half-2.); bank=std::max(bank,t.z-u*u/(u+1.5)*(1.25+.3*rough)); }
    for(int i=0;i<hits;i++) if(const Touch& t=hit[i];t.foot && t.deck>0. && t.deck<16.) { const double u=std::max(0.,t.a-t.half-1.); bank=std::max(bank,t.z-1.6-t.deck*.8-u*u/(u+1.5)*(1.25+.3*rough)); }
    low=std::min(low,std::max({inland>0. || before>.4?inland*.9+1.6+mine*2.5:-1.e9,low>before && (inland>0. || before>.4)?std::min(low,3.4):-1.e9,bank}));
    if(low<=top) {
        // Where the bank meets the hill there is no sharp edge: a car that flies over one comes down hard.
        const double k=std::min(6.,.3*std::max(0.,hit[first].a-hit[first].half-3.));
        if(k>.05) { h=Lower(h,top,k); h=-Lower(-h,-low,k); }
        h=std::clamp(h,low,top);
    } else h=low+(top-low)*(lowOut/std::max(1.e-6,lowOut+topOut));
    const double on=(1.-Ease((hit[first].a-hit[first].half-2.)/8.))*(hit[first].bore>8.?0.:1.)*Ease((1.-kept)*14.);      // the road itself goes all the way through the strip where old meets new
    // And where the old ground lies a hand higher or lower than the road, across a lookout or by the beach, the road is level all the same.
    const double level=first>=0 && hit[first].bore<=0. && hit[first].deck<=0. && kept>.5?(1.-Ease((hit[first].a-hit[first].half)/3.))*(1.-Ease((std::abs(h-before)-.18)/.12)):0.;
    return before+(h-before)*std::max(level,std::max(on,Ease((1.-kept)*3.)));
}

// So close to a road that lies on the ground here that it has to carry it, also where the water was.
bool Carries(double x,double y,const std::vector<Stretch>& roads)
{
    const Paths& all=Laid();
    for(const Stretch& s:roads) { const CountryRoad& w=all.ways[size_t(s.way)]; if(w.rank==3) continue; const double lip=Afoot(w)?22.:7.;
        for(int k=s.from;k<=s.to;k++) { double t; const double d=Onto(w.line[size_t(k)],w.line[size_t(k+1)],x,y,t); if(d>w.half+12.) continue;
            const double at=w.run[size_t(k)]+(w.run[size_t(k+1)]-w.run[size_t(k)])*t; bool aloft=false; for(const RoadSpan& n:all.spans) aloft=aloft || (n.way==s.way && at>n.from+lip && at<n.to-lip); if(!aloft) return true; } }
    return false;
}

// The roads threw their banks into the rivers: the bed is dug once more, up to the edge of the road and of the railway, and whole under a bridge.
double Rebed(double x,double y,double h,double kept,const std::vector<Stretch>& roads)
{
    Flowing f; if(!River_(x,y,f) || f.under) return h;
    const double cut=Bedded(x,y,h); if(std::abs(cut-h)<.01) return h; double keep=0.; const Paths& all=Laid();
    for(const Stretch& s:roads) { const CountryRoad& w=all.ways[size_t(s.way)]; for(int k=s.from;k<=s.to;k++) { double t; const double d=Onto(w.line[size_t(k)],w.line[size_t(k+1)],x,y,t)-w.half; if(d>4.) continue; const double at=w.run[size_t(k)]+(w.run[size_t(k+1)]-w.run[size_t(k)])*t; bool aloft=false; for(const RoadSpan& n:all.spans) aloft=aloft || (n.way==s.way && n.look!=2 && at>n.from+1. && at<n.to-1.); if(!aloft) keep=std::max(keep,1.-Ease((d-1.1)/2.9)); } }
    if(double s,side,z;RailNear(x,y,13.,s,side,z) && !RailSpanAt(s)) keep=std::max(keep,1.-Ease((std::abs(side)-5.)/6.));
    return h+(cut-h)*(1.-keep)*(1.-Ease((kept-.55)/.35));      // at the soft edge of a place the river still goes first
}

// ---- What is hollow: caves and the tunnels of the roads. The land above stays whole; who is inside stands on a floor of its own (Below).
struct Bore
{
    const char* name; bool cave; std::vector<Waypoint> line; std::vector<double> half,high,run; double open0,open1;      // open: does that end come out in the open?
    double x0=1.e9,y0=1.e9,x1=-1.e9,y1=-1.e9;
    void Close() { run.assign(1,0.); for(size_t i=1;i<line.size();i++) run.push_back(run.back()+std::hypot(line[i].x-line[i-1].x,line[i].y-line[i-1].y)); for(size_t i=0;i<line.size();i++) { const double e=half[i]+6.; x0=std::min(x0,line[i].x-e); x1=std::max(x1,line[i].x+e); y0=std::min(y0,line[i].y-e); y1=std::max(y1,line[i].y+e); } }
};
const std::vector<Bore>& Bores_()
{
    static const std::vector<Bore> all=[] {
        std::vector<Bore> out;
        const auto smooth=[](Bore& b,const Cavern* c,int n,double even=0.) {      // even: how much of the climb goes straight on from knot to knot (rails do not go in waves)
            for(int i=0;i+1<n;i++) for(int k=0;k<8;k++) { const Cavern &p=c[std::max(0,i-1)],&q=c[i],&r=c[i+1],&s=c[std::min(n-1,i+2)]; const double t=k/8.;
                const auto f=[&](double e,double u,double v,double z) { return .5*(2.*u+(v-e)*t+(2.*e-5.*u+4.*v-z)*t*t+(3.*u-e-3.*v+z)*t*t*t); };
                b.line.push_back({f(p.x,q.x,r.x,s.x),f(p.y,q.y,r.y,s.y),Mix(q.z,r.z,Mix(Ease(t),t,even))}); b.half.push_back(Mix(q.half,r.half,Ease(t))); b.high.push_back(Mix(q.high,r.high,Ease(t))); }
            b.line.push_back({c[n-1].x,c[n-1].y,c[n-1].z}); b.half.push_back(c[n-1].half); b.high.push_back(c[n-1].high); };
        for(const auto& c:Caverns) { Bore b; b.name="grot"; b.cave=true; b.open0=1.; b.open1=c.through?1.:0.; int n=0; while(n<8 && c.line[size_t(n)].half>0.) n++; smooth(b,c.line.data(),n); b.Close(); out.push_back(b); }
        const Paths& p=Laid();
        for(const RoadSpan& n:p.spans) if(n.look==2) {
            Bore b; b.name=n.name; b.cave=false; b.open0=b.open1=1.; const CountryRoad& w=p.ways[size_t(n.way)]; const int bits=std::max(2,int((n.to-n.from)/6.));
            for(int i=0;i<=bits;i++) { b.line.push_back(RoadAt(w,n.from+(n.to-n.from)*i/bits)); b.half.push_back(w.half+1.7); b.high.push_back(7.2); }
            b.Close(); out.push_back(b);
        }
        // The volcano (IslandTochtHol.h): from the door to the hall, and where the mine train goes up.
        const auto berg=[&](const auto& knik,const char* name,double open,double even) { Bore b; b.name=name; b.cave=true; b.open0=open; b.open1=0.; std::vector<Cavern> c; for(const auto& k:knik) { const tocht::hol::Plat q=tocht::hol::Voor(k.r,k.w); c.push_back({q.x,q.y,k.z,k.half,k.high}); } smooth(b,c.data(),int(c.size()),even); b.Close(); out.push_back(b); };
        berg(tocht::hol::Gang,"vuurberg",1.,0.); 
        // The floor of the climb lies thirty centimetres under the rails, a knot every fourteen metres (reckoned from them: the same list as KLIM in Tools/tocht/gang.py).
        constexpr std::array<tocht::hol::Knik,31> Klimvloer{{{470,11.2,5,3.4,5.6},{463,11.6,5.27,3.3,5.5},{456,12,5.6,3.2,5.4},{448,12.44,6.3,3.2,5.4},{434,13.22,8.05,3.2,5.4},{420,14,9.63,3.2,5.4},{406,14.73,11.52,3.2,5.4},{392,15.47,13.96,3.2,5.4},{378,16.2,16.67,3.2,5.4},{364,16.94,19.33,3.2,5.4},{350,17.68,21.65,3.2,5.4},{336,18.41,23.49,3.2,5.4},{322,19.16,25.6,3.2,5.4},{308,19.91,28.18,3.2,5.4},{294,20.65,30.98,3.2,5.4},{280,21.4,33.77,3.2,5.4},{266,22.15,36.29,3.2,5.4},{252,22.89,38.31,3.2,5.4},{238,23.64,40,3.2,5.4},{224,24.39,42.06,3.2,5.4},{210,25.13,44.41,3.2,5.4},{196,25.88,46.84,3.2,5.4},{182,26.63,49.13,3.2,5.4},{168,27.37,51.07,3.2,5.4},{154,28.12,52.46,3.22,5.45},{140,28.88,53.91,3.28,5.56},{126,29.64,55.5,3.34,5.67},{112,30.39,56.75,3.39,5.78},{98,31.16,57.27,3.78,6.31},{84,31.94,57.75,4.22,6.89},{72,32.6,58,4.6,7.4}}};
        berg(Klimvloer,"vuurklim",0.,1.);
        { Bore b; b.name="vuurschat"; b.cave=true; b.open0=1.; b.open1=0.; std::vector<Cavern> c; for(const auto& t:tocht::hol::Schacht) c.push_back({tocht::hol::SchatX,t.y,t.z,t.half,t.high}); smooth(b,c.data(),int(c.size())); b.Close(); out.push_back(b); }      // the treasure hall under the sunken city
        return out;
    }();
    return all;
}
const Bore& Berghal_() { static const Bore b=[]{ Bore h; h.name="vuurhal"; h.cave=true; h.open0=h.open1=0.; return h; }(); return b; }
struct Hole { double room=-1.e9,floor=0.,top=0.,edge=0.,side=0.; const Bore* in=nullptr; };       // room: metres to the wall, above zero inside; edge: metres to the nearest open end
bool Hollow_(double x,double y,double within,Hole& h)
{
    for(const Bore& b:Bores_()) {
        if(x<b.x0 || x>b.x1 || y<b.y0 || y>b.y1) continue;
        double best=-1.e9; bool outside=false; const Hole was=h;
        for(size_t i=0;i+1<b.line.size();i++) {
            const Waypoint &p=b.line[i],&q=b.line[i+1]; const double dx=q.x-p.x,dy=q.y-p.y,u=((x-p.x)*dx+(y-p.y)*dy)/std::max(1.e-9,dx*dx+dy*dy);
            const double t=std::clamp(u,0.,1.),a=std::hypot(x-p.x-dx*t,y-p.y-dy*t),half=Mix(b.half[i],b.half[i+1],t),room=half-a; if(room<=best) continue;
            best=room; outside=(i==0 && b.open0>0. && u<0.) || (i+2==b.line.size() && b.open1>0. && u>1.);      // in front of the mouth: that is outside, however near the next bit is
            if(outside) { h=was; continue; } if(room<=was.room || room<-within) continue;
            const double s=b.run[i]+(b.run[i+1]-b.run[i])*t,high=Mix(b.high[i],b.high[i+1],t),z=Mix(p.z,q.z,t),part=std::min(1.,a/std::max(.1,half));
            h.room=room; h.in=&b; h.side=a; h.floor=z; h.top=z+high*(.5+.5*std::sqrt(1.-part*part)); h.edge=std::min(b.open0>0.?s:1.e9,b.open1>0.?b.run.back()-s:1.e9);
        }
    }
    if(tocht::hol::Gat q;tocht::hol::Hal(x,y,q) && q.room>=-within && (!h.in || q.room>h.room)) { h.room=q.room; h.in=&Berghal_(); h.side=q.side; h.floor=q.floor; h.top=q.top; h.edge=1.e9; }      // the hall under the crater
    if(!h.in) return false;
    if(Flowing f;h.in->cave && h.in->open1>0. && River_(x,y,f)) h.floor=std::min(h.floor,f.d<f.half?f.z-Deep(f.half)*Ease((f.half-f.d)/(f.half*.75)):h.floor);      // the river runs through it
    if(h.in->cave) for(const Bowl& w:Bowls) if(w.cave) { const double d=std::hypot(x-w.x,y-w.y); if(d<w.r) h.floor=std::min(h.floor,w.z-w.deep*Ease((w.r-d)/(w.r*.62))); }
    return true;
}
// In its gorge a river takes the ground of a place along, and so does the mouth of its cave.
double Washed(double x,double y)
{
    Flowing f; if(!River_(x,y,f)) return 0.; double w=!f.under && f.gorge>0.?Ease(f.gorge*2.)*(1.-Ease((f.d-f.half-4.)/16.)):0.;
    if(Hole o;Hollow_(x,y,14.,o) && o.in->cave && o.in->open1>0.) w=std::max(w,(1.-Ease((o.edge-12.)/10.))*(1.-Ease((-o.room-5.)/8.)));
    return w;
}
// What the land has to do for them: open up at a mouth, close over the rest, and make bowls for the small lakes.
// kept above 0: the strip round an old place. There only the pools are dug (without their hollows the water lay on the grass as a flat disc) and the dunes run out (they were cut off like a wall).
double Hollows(double x,double y,double h,bool shaped,double kept=0.)
{
    const double was=h; const bool margin=kept>0.; if(!margin) h=noord::Relief(x,y,h);
    if(shaped) h=margin?zuid::Margin(x,y,h,kept):zuid::Relief(x,y,h);
    if(Flowing f;h>was+.01 && River_(x,y,f) && !f.under && f.d<f.half*1.9) h=was+(h-was)*Ease((f.d/f.half-1.2)/.7);      // a pond beside a river does not dam it
    if(margin) return h;
    for(const Bowl& w:Bowls) if(!w.cave && std::abs(x-w.x)<w.r+7. && std::abs(y-w.y)<w.r+7.) { const double d=std::hypot(x-w.x,y-w.y); if(d<w.r+7.) h=d<w.r?w.z-w.deep*Ease((w.r-d)/(w.r*.62)):w.z+(h-w.z)*Ease((d-w.r)/7.); }
    Hole o; if(!Hollow_(x,y,14.,o) || !o.in->cave) return h;
    const double out=std::max(0.,-o.room);
    if(o.edge<6.) return o.floor+(h-o.floor)*Ease((out-1.)/9.);
    return std::max(h,o.floor+std::min((o.edge-6.)*1.8,o.top-o.floor+3.)-std::max(0.,out-5.)*.8);
}

// How high the sandbar lies here, or very deep where it is not.
double Bar_(double x,double y,double& off)
{
    off=1.e9; constexpr int n=int(Sandbar.size()); if(!n) return -99.;
    double z=0.,half=0.;
    for(int i=0;i+1<n;i++) { const Sand &p=Sandbar[size_t(i)],&q=Sandbar[size_t(i+1)]; double t; const Waypoint a{p.x,p.y,0.},b{q.x,q.y,0.}; const double d=Onto(a,b,x,y,t); if(d<off) { off=d; z=Mix(p.z,q.z,Ease(t)); half=Mix(p.half,q.half,t); } }
    const double out=std::max(0.,off-half*(.8+.5*Noise(x*.03+7.,y*.03)));
    return z-out*.06-Sq(out)*.0016;
}

// The shelves of rock: a frayed edge, humps and pools, and the rock at the end. in: metres inside its edge (below zero outside); land: 0 at its foot in the beach, 1 from there on.
double Shelf_(const Shelf& q,double x,double y,double& in,double& land)
{
    const double a=q.dir*.017453292519943295,c=std::cos(a),s=std::sin(a),dx=x-q.x,dy=y-q.y,u=dx*c+dy*s,v=-dx*s+dy*c,side=std::abs(v)/q.wide;
    const double fray=15.*(Noise(x*.047+q.seed,y*.047)-.5)+7.*(Noise(x*.12,y*.12+q.seed)-.5);
    in=std::min(q.out*(1.-.62*side*side)+fray-u,q.wide*(1.-.25*Ease((u-8.)/q.out))+fray*.7-std::abs(v)); in=std::min(in,u+16.); land=Ease((u+15.)/11.);
    const double ku=q.out*.60,kv=(Dice(int(q.seed*7.),3)-.5)*q.wide*.8,far=std::hypot((u-ku)*(u>ku?1.25:.8),(v-kv)*.95)+4.*(Noise(x*.09+q.seed*3.,y*.09)-.5),knoll=1.-Ease((far-2.5)/12.);      // steep to the sea, easy to climb from the beach
    double z=.42+.95*Noise(x*.071+q.seed*2.,y*.071)+.35*Noise(x*.19,y*.19+q.seed)+q.knoll*knoll;
    const double pool=Ease((Noise(x*.064+q.seed*5.,y*.064+2.)-.50)/.10)*Ease((in-4.5)/4.5)*(1.-Ease((knoll-.02)/.14));
    return z+(-.62-z)*pool;
}
// A headland: sand along its foot, a back of turf, and a head of rock at the end that falls into the sea.
double Head_(const Head& q,double x,double y,double h,bool& there)
{
    const double a=q.dir*.017453292519943295,c=std::cos(a),s=std::sin(a),dx=x-q.x,dy=y-q.y,u=dx*c+dy*s,t=u/q.far; if(t<-.5 || t>1.6) return h;
    const double v=-dx*s+dy*c-q.bend*t*std::abs(t),fray=17.*(Noise(x*.031+q.seed,y*.031)-.5)+8.*(Noise(x*.083,y*.083+q.seed)-.5),half=Mix(q.wide,q.tip,Ease(std::clamp(t*1.25,0.,1.)));
    const double in=(t<1.?half-std::abs(v):q.tip-std::hypot(u-q.far,v))+fray; if(in<-60.) return h;
    const double rock=Ease((t-.40)/.30)*Ease((Noise(x*.024+q.seed,y*.024+4.)-.16)/.2),low=in>0.?std::min(3.2,Mix(.25+.085*in,.6+.42*in,rock)):in*Mix(.085,.62,rock);
    const double z=low+(in>0.?rock*q.high*Ease((in-1.5)/11.)*(.62+.76*Noise(x*.042,y*.042+q.seed)):0.)+Ease((in-22.)/30.)*1.1*Noise(x*.03,y*.03)+std::min(0.,u)*.085;      // at its root it goes under the land that is there
    if(z>h) { h=z; there=true; }
    return h;
}
double Shelved_(double x,double y,double h,bool& there)
{
    for(const Head& q:Heads) if(std::hypot(x-q.x,y-q.y)<q.far+q.wide+70.) h=Head_(q,x,y,h,there);
    for(const Shelf& q:Shelves) {
        const double reach=std::max(q.out,q.wide)+34.; if(std::abs(x-q.x)>reach || std::abs(y-q.y)>reach) continue;
        double in,land; const double z=Shelf_(q,x,y,in,land); if(in<-24.) continue;
        const double on=in>=0.?Mix(z,std::max(h,z),Ease((h-1.1)/1.1)):std::max(h,z+in*(.55+.5*Noise(x*.08,y*.08+q.seed))-.02*in*in);
        h+=(on-h)*land; there=true;
    }
    return h;
}

// ---- The net
constexpr double Cell=Step_,X0=-world::HalfX-256.,Y0=-world::HalfY-256.;
constexpr int Per=32,NX=int(-X0/64.),NY=int(-Y0/64.),Wide_=Per+3;                    // a square of 128 m has one knot more on the west and north side and two on the other
struct Square_ { float h[Wide_*Wide_],kept[(Per+1)*(Per+1)],shore[(Per/4+1)*(Per/4+1)],rocky[(Per/4+1)*(Per/4+1)]; uint8_t all=0; bool deck=false; };      // all: 0 nowhere the old land, 1 here and there, 2 everywhere
std::atomic<Square_*> net[NX*NY];

Square_* Make(int tx,int ty)
{
    auto made=std::make_unique<Square_>(); Square_& s=*made;
    const double left=X0+tx*Per*Cell,top=Y0+ty*Per*Cell;
    const Near near=Around(left+Per*Cell*.5,top+Per*Cell*.5,(Per*.5+2.)*Cell*1.4143);
    const auto roads=Roadside(left+Per*Cell*.5,top+Per*Cell*.5,(Per*.5+2.)*Cell*1.4143+Reach_),wide=Roadside(left+Per*Cell*.5,top+Per*Cell*.5,(Per*.5+8.)*Cell*1.4143+Broad);
    float kept[Wide_*Wide_],site[Wide_*Wide_]; int full=0,none=0; bool barred=false;
    // What lies too far away to matter anywhere in this square is not asked for at every knot.
    const double midX=left+Per*Cell*.5,midY=top+Per*Cell*.5,round=(Per*.5+2.)*Cell*1.4143; const bool shaped=zuid::Reaches(midX,midY,round); bool sandy=false;
    for(const Sand& q:Sandbar) sandy|=std::hypot(q.x-midX,q.y-midY)<round+300.;
    bool stony=false; for(const Shelf& q:Shelves) stony|=std::hypot(q.x-midX,q.y-midY)<round+q.out+q.wide+34.; for(const Head& q:Heads) stony|=std::hypot(q.x-midX,q.y-midY)<round+q.far+q.wide+70.;
    bool heaped[Wide_*Wide_]={};
    std::array<const Plot*,Plots.size()> plots{}; int flat=0; for(const Plot& q:Plots) if(std::hypot(q.x-midX,q.y-midY)<round+q.r+q.edge) plots[size_t(flat++)]=&q;
    for(int j=0;j<Wide_;j++) for(int i=0;i<Wide_;i++) { const double x=left+(i-1)*Cell,y=top+(j-1)*Cell; const float in=near.sites.empty()?0.f:float(Weight(x,y,near)),k=in>0.f?float(in*(1.-std::max(Loose(x,y,roads),Washed(x,y)))):0.f;
        site[j*Wide_+i]=in; kept[j*Wide_+i]=k; full+=k>=1.f; none+=k<=0.f; }
    for(int j=0;j<=Per;j++) for(int i=0;i<=Per;i++) s.kept[j*(Per+1)+i]=kept[(j+1)*Wide_+i+1];
    s.all=full==Wide_*Wide_?2:none==Wide_*Wide_?0:1;
    // How far from the water: exact on a coarse net, smooth in between.
    constexpr int M=Per/4+5; const double Mesh=Cell*4.;
    const Baked& land=Land_();
    double d[M*M],lean[M*M];
    for(int j=0;j<M;j++) for(int i=0;i<M;i++) {
        const double x=left+(i-2)*Mesh,y=top+(j-2)*Mesh; d[j*M+i]=land.Smooth(land.d,x,y);
        lean[j*M+i]=wide.empty() || d[j*M+i]<=0.?0.:Lean(x,y,wide)*Ease(d[j*M+i]/90.)*(1.-wijk::Built(x,y));      // a town lies on the hills as they are: it was planned on them
    }
    for(int j=0;j<=Per/4;j++) for(int i=0;i<=Per/4;i++) { s.shore[j*(Per/4+1)+i]=float(d[(j+2)*M+i+2]); s.rocky[j*(Per/4+1)+i]=float(Nearest(left+i*Mesh,top+j*Mesh).c); }
    double rail=230.;
    const auto weights=[](double t,double* w) { w[0]=.5*(-t+2.*t*t-t*t*t); w[1]=.5*(2.-5.*t*t+3.*t*t*t); w[2]=.5*(t+4.*t*t-3.*t*t*t); w[3]=.5*(-t*t+t*t*t); };
    for(int j=0;j<Wide_;j++) for(int i=0;i<Wide_;i++) {
        const double x=left+(i-1)*Cell,y=top+(j-1)*Cell; const float k=kept[j*Wide_+i],in=site[j*Wide_+i];
        double h=0.,inland=0.;
        if(k<1.f) {
            const double u=(i-1)/4.+2.,v=(j-1)/4.+2.; const int a=std::clamp(int(u),1,M-3),b=std::clamp(int(v),1,M-3); double p[4],q[4]; weights(u-a,p); weights(v-b,q);
            double off=0.,pull=0.; for(int n=0;n<4;n++) for(int m=0;m<4;m++) { off+=p[m]*q[n]*d[(b-1+n)*M+a-1+m]; pull+=p[m]*q[n]*lean[(b-1+n)*M+a-1+m]; }
            inland=off; h=Ground_(x,y,near); if(h>.4) h=std::max(std::min(h,2.+std::max(0.,off)*.3),h+pull);
        }
        if(in>0.f) { const double old=Before(x,y,near); h+=(old-h)*in; }
        if(!i) rail=230.;
        h=Dug(x,y,h,inland,k,near,&rail);
        const auto level=[&](const Plot& q) { if(k>=1.) return; const double off=std::hypot(x-q.x,y-q.y); if(off<q.r+q.edge) h+=(q.z-h)*(1.-Ease((off-q.r)/q.edge))*(1.-k); };
        if(k<1.f) for(const Bay& q:Bays) { const double off=std::hypot(x-q.x,y-q.y); if(off<26.) h=q.z+(h-q.z)*Ease((off-8.6)/17.4); }
        for(int n=0;n<flat;n++) if(plots[size_t(n)]->early) level(*plots[size_t(n)]);
        if((h>.4 || inland>0. || (k<=0.f && !roads.empty() && Carries(x,y,roads))) && !((stony || sandy) && k>=1.f)) h=Graded(x,y,h,k<1.f?inland:1.e4,k,roads);      // (the squares beside a shelf leave the old land alone altogether: no step between them)
        if(k<1.f) h=Rebed(x,y,h,k,roads);
        if(k<=0. || (shaped && k<1.)) h=Hollows(x,y,h,shaped,k);
        for(int n=0;n<flat;n++) if(!plots[size_t(n)]->early) level(*plots[size_t(n)]);
        if(sandy) { double off; const double bar=Bar_(x,y,off); if(bar>h) { h=bar; barred=true; heaped[j*Wide_+i]=true; } }
        if(stony) { const double was=h; bool on=false; h=Shelved_(x,y,h,on); barred|=on; heaped[j*Wide_+i]=std::abs(h-was)>.004; }
        s.h[j*Wide_+i]=float(h);
    }
    // The sandbar, a shelf or a headland also runs over ground that a place keeps for itself: there, and one knot round it, the place lets go.
    if(barred) {
        for(int j=0;j<=Per;j++) for(int i=0;i<=Per;i++) { bool on=false; for(int b=0;b<=2;b++) for(int a=0;a<=2;a++) on|=heaped[(j+b)*Wide_+i+a]; if(on) s.kept[j*(Per+1)+i]=0.f; }
        s.all=1;
    }
    return made.release();
}
const Square_& At(int tx,int ty)
{
    auto& place=net[ty*NX+tx]; Square_* s=place.load(std::memory_order_acquire);
    if(s) return *s;
    Square_* mine=Make(tx,ty);
    if(place.compare_exchange_strong(s,mine,std::memory_order_acq_rel)) return *mine;
    delete mine; return *s;
}
bool On(double x,double y,int& tx,int& ty,double& u,double& v)
{
    u=(x-X0)/Cell; v=(y-Y0)/Cell; if(!(u>=0. && v>=0. && u<NX*Per && v<NY*Per)) return false;
    tx=int(u)/Per; ty=int(v)/Per; u-=tx*Per; v-=ty*Per; return true;
}
double Deep_(double x,double y) { return -29.5+3.*(Noise(x*.011,y*.011)-.5); }
}

const std::vector<Waypoint>& Bar() { static const std::vector<Waypoint> all=[] { std::vector<Waypoint> v; for(const Sand& q:Sandbar) v.push_back({q.x,q.y,q.z}); return v; }(); return all; }
// Did a shelf or a headland set down by hand make the shore here?
bool Handmade(double x,double y) { bool there=false; Shelved_(x,y,-4.,there); return there; }
// How much of the ground here is the bare rock of such a shelf.
double Shelved(double x,double y)
{
    double most=0.; for(const Shelf& q:Shelves) { const double reach=std::max(q.out,q.wide)+20.; if(std::abs(x-q.x)>reach || std::abs(y-q.y)>reach) continue; double in,land; Shelf_(q,x,y,in,land); most=std::max(most,Ease((in+9.)/6.)*Ease((land-.35)/.5)); }
    return most;
}
bool Fords(double x,double y) { double off; const double z=Bar_(x,y,off); return off<17. && z>-.6; }
double Land(double x,double y)
{
    int tx,ty; double u,v; if(!On(x,y,tx,ty,u,v)) return Deep_(x,y);
    const Square_& s=At(tx,ty); const int i=int(u),j=int(v); const double a=u-i,b=v-j;
    if(s.all) {
        // Where nothing changed the old land answers by itself.
        double k=1.;
        if(s.all==1) { const float* w=&s.kept[j*(Per+1)+i]; k=(w[0]*(1.-a)+w[1]*a)*(1.-b)+(w[Per+1]*(1.-a)+w[Per+2]*a)*b; }
        if(k>=.9999) { const Site* s2=SiteAt(x,y,2.); return s2?Own(*s2,x,y):Former(x,y); }
    }
    const double a2=a*a,a3=a2*a,b2=b*b,b3=b2*b;
    const double p0=.5*(-a+2.*a2-a3),p1=.5*(2.-5.*a2+3.*a3),p2=.5*(a+4.*a2-3.*a3),p3=.5*(a3-a2);
    const float* r=&s.h[j*Wide_+i];
    const auto row=[&](const float* w) { return p0*w[0]+p1*w[1]+p2*w[2]+p3*w[3]; };
    const double h=.5*(-b+2.*b2-b3)*row(r)+.5*(2.-5.*b2+3.*b3)*row(r+Wide_)+.5*(b+4.*b2-3.*b3)*row(r+2*Wide_)+.5*(b3-b2)*row(r+3*Wide_);
    // Towards the edge of the world the bottom goes over into the deep sea.
    const double out=std::max(std::abs(x)-world::HalfX-128.,std::abs(y)-world::HalfY-128.);
    return out>0.?h+(Deep_(x,y)-h)*Ease(out/110.):h;
}
double SiteGround(const Site& s,double x,double y) { return Own(s,x,y); }
double Kept(double x,double y) { const double k=Weight(x,y,Around(x,y,0.)); return k>0.?k*(1.-std::max(Loose(x,y,Roadside(x,y,60.)),Washed(x,y))):0.; }
namespace { double Coarse(const float* w,double u,double v) { const int i=int(u*.25),j=int(v*.25); const double a=u*.25-i,b=v*.25-j; w+=j*(Per/4+1)+i; return (w[0]*(1.-a)+w[1]*a)*(1.-b)+(w[Per/4+1]*(1.-a)+w[Per/4+2]*a)*b; } }
double Shore(double x,double y) { int tx,ty; double u,v; if(!On(x,y,tx,ty,u,v)) return -900.; return Coarse(At(tx,ty).shore,u,v); }
double Rocky(double x,double y) { int tx,ty; double u,v; if(!On(x,y,tx,ty,u,v)) return 0.; return Coarse(At(tx,ty).rocky,u,v); }
double Stream(double x,double y) { Flowing f; return River_(x,y,f) && !f.under?f.d/f.half:9.; }
const std::vector<std::vector<Reach>>& Rivers() { static const std::vector<std::vector<Reach>> all=Rivers_(); return all; }
// How fast the water runs: a slow walk in a pool, as fast as he can run in a rapid; slower along the banks.
bool Current(double x,double y,Flow& o) { Flowing f; if(!River_(x,y,f) || f.d>f.half*1.12) return false; o={f.z,f.half,f.d,f.side,f.dx,f.dy,std::min(7.2,2.6+10.*f.slope)*(1.-.55*Ease((f.d/f.half-.45)/.55)),Deep(f.half),f.under}; return true; }
bool River(double x,double y,double& z,double& half,double& dx,double& dy) { Flowing f; if(!River_(x,y,f) || f.d>f.half) return false; z=f.z; half=f.half; dx=f.dx; dy=f.dy; return true; }
// The longest river; on its bank at so many metres from the spring, on the side that is asked for (0: where the road is nearest).
static Waypoint Bank_(double run,double off,int side,double* looks)
{
    const std::vector<Reach>* r=&Rivers().front(); for(const auto& e:Rivers()) if(e.back().run>r->back().run) r=&e;
    run+=run<0.?r->back().run:0.; size_t k=1; while(k+2<r->size() && (*r)[k].run<run) k++;
    const Reach &a=(*r)[k-1],&b=(*r)[k+1],&c=(*r)[k]; const double l=std::max(.01,std::hypot(b.x-a.x,b.y-a.y)),nx=-(b.y-a.y)/l,ny=(b.x-a.x)/l; const auto at=[&](int s) { return Waypoint{c.x+nx*s*(c.half+off),c.y+ny*s*(c.half+off),0.}; };
    if(!side) { double best=1.e9; for(int s:{-1,1}) { const Waypoint q=at(s); double d,z,al; int w; if(RoadNear(q.x,q.y,120.,d,z,w,al) && d<best) { best=d; side=s; } } if(!side) side=1; }
    Waypoint q=at(side); q.z=Terrain(q.x,q.y); if(looks) *looks=std::atan2(-ny*side,-nx*side); return q;
}
Waypoint DuckStart(double* looks) { return Bank_(312.,5.,0,looks); }
Waypoint DuckEnd(double* looks) { return Bank_(-70.,6.,0,looks); }
double Lava(double x,double y) { return Lava_(x,y); }
double RedRock(double x,double y) { const double d=std::hypot(x-Strata.x+260.*(Noise(x*.0031,y*.0031+2.)-.5),y-Strata.y+260.*(Noise(x*.0031+6.,y*.0031)-.5))/Strata.r; return d>=.98?0.:1.-Ease((d-.84)/.14); }
// ---- The country: which biomes meet here, and how much there is of each. The borders on the map are hard; here they wander and run into each other over some sixty metres.
const char* const BiomeNames[Biomes]={"zee","wei","bos","dennen","sneeuw","woestijn","jungle","moeras","lava","heide","bloemen","stad","savanne","reuzenbos","palmstrand","toendra","steppe"};
// The map holds sixteen kinds; the seventeenth is the dry grass land of the cold side: savanna north of this line.
constexpr double Steppes=-1000.;
static Country Wild_(double x,double y)
{
    const double u=(x+46.*(Noise(x*.0117+3.,y*.0117)-.5)+17.*(Noise(x*.041,y*.041+7.)-.5)-GridX)/BiomeStep-.5,v=(y+46.*(Noise(x*.0117,y*.0117+11.)-.5)+17.*(Noise(x*.041+5.,y*.041)-.5)-GridY)/BiomeStep-.5;
    const int i=int(std::floor(u)),j=int(std::floor(v)); const double a=u-i,b=v-j; double part[16]={};
    const auto w=[](double t,double* p) { const double q=1.-t; p[0]=q*q*q/6.; p[1]=(3.*t*t*t-6.*t*t+4.)/6.; p[2]=(-3.*t*t*t+3.*t*t+3.*t+1.)/6.; p[3]=t*t*t/6.; }; double p[4],q[4]; w(a,p); w(b,q);
    const int all=Biome_(i,j); bool same=true; for(int n=-1;n<3 && same;n++) for(int m=-1;m<3;m++) if(Biome_(i+m,j+n)!=all) { same=false; break; }
    const auto Kind=[&](int k) { return k==int(Biome::Savanna) && y<Steppes?Biome::Steppe:Biome(k); };
    Country c; if(same) { c.first=c.second=Kind(all); return c; }
    for(int n=0;n<4;n++) for(int m=0;m<4;m++) part[Biome_(i-1+m,j-1+n)]+=p[m]*q[n];
    part[0]*=.001;                                    // the sea only counts where nothing else is
    int one=0,two=0; for(int k=1;k<16;k++) if(part[k]>part[one]) one=k; two=one?0:1; for(int k=0;k<16;k++) if(k!=one && part[k]>part[two]) two=k;
    c.first=Kind(one); c.second=Kind(two); c.share=Ease(part[two]/std::max(1.e-9,part[one]+part[two])*1.); return c;
}
// Between the houses of a city lies lawn, with a tree of the meadows here and there; behind the last street the wood of that country begins (wijk).
Country CountryAt(double x,double y)
{
    Country c=Wild_(x,y); const double t=c.first==Biome::Sea?0.:wijk::Lawn(x,y); if(t<=0.) return c;
    if(t<=.5) return {c.first,Biome::Town,t};
    return t<.75?Country{Biome::Town,c.first,1.-t}:Country{Biome::Town,Biome::Meadow,.25};
}
// What the bottom of the sea is made of, with a border that frays.
Seabed SeabedAt(double x,double y)
{
    const int i=int(std::lround((x+34.*(Noise(x*.021+3.,y*.021)-.5)+16.*(Noise(x*.083,y*.083+7.)-.5)-GridX)/BiomeStep)),j=int(std::lround((y+34.*(Noise(x*.021,y*.021+11.)-.5)+16.*(Noise(x*.083+5.,y*.083)-.5)-GridY)/BiomeStep));
    const int k=std::clamp(j,0,BiomeH-1)*BiomeW+std::clamp(i,0,BiomeW-1); const Seabed bed=Seabed(int(BedGrid[k/16]>>(k%16*4))&15);
    return bed==Seabed::Mud && Baked::InLake(x,y)>.45?Seabed::Any:bed;          // the mountain lake has clean sand, and no tide
}
// The border of SeabedAt frays by at most 25 m (half of 34 and of 16): look at every square of the map that a spot in this rectangle could take its answer from.
bool BedNear(Seabed bed,double x0,double y0,double x1,double y1)
{
    constexpr double Fray=25.1; const auto col=[](double x) { return std::clamp(int(std::lround((x-GridX)/BiomeStep)),0,BiomeW-1); }; const auto row=[](double y) { return std::clamp(int(std::lround((y-GridY)/BiomeStep)),0,BiomeH-1); };
    const int i0=col(x0-Fray),i1=col(x1+Fray),j0=row(y0-Fray),j1=row(y1+Fray);
    for(int j=j0;j<=j1;j++) for(int i=i0;i<=i1;i++) { const int k=j*BiomeW+i; const Seabed b=Seabed(int(BedGrid[k/16]>>(k%16*4))&15); if(b==bed || (bed==Seabed::Any && b==Seabed::Mud)) return true; }
    return false;
}
double Part(Biome what,double x,double y) { const Country c=CountryAt(x,y); return (c.first==what?1.-c.share:0.)+(c.second==what?c.share:0.); }
// The two highest tops besides the summit itself, each on a mountain of its own.
const std::array<Peak,2>& Peaks()
{
    static const std::array<Peak,2> two=[] {
        std::array<Peak,2> out{}; int have=0;
        for(Peak& p:out) {
            double most=-1.;
            for(int j=8;j<GridH-8;j++) for(int i=8;i<GridW-8;i++) {
                const double z=Grid16(Grid,j*GridW+i); if(z<=most) continue;
                const double x=GridX+i*GridStep,y=GridY+j*GridStep; bool free=std::hypot(x-SummitX,y-SummitY)>1500. && OnBerg(x,y)<0;
                for(int k=0;k<have;k++) free=free && std::hypot(x-out[size_t(k)].x,y-out[size_t(k)].y)>1500.;
                if(free) { most=z; p={x,y}; }
            }
            have++;
        }
        return out;
    }();
    return two;
}
double Open(double x,double y) { return Open_(x,y); }
double Calm(double x,double y) { return 1.-Ease((Open_(x,y)-.06)/.22); }
// Inside a cave or a tunnel he stands on its floor; beside it, in the hill, is its wall. On the land above nothing changes.
double Below(double x,double y,double z,double floor)
{
    // Under a bridge of a road the ground is the ground, not the deck over his head.
    if(double deck=0.;floor>z+1.2 && Deck(x,y,deck) && deck>=floor-.01) { const double g=Terrain(x,y); if(deck-g>2.) floor=g; }
    Hole h; if(!Hollow_(x,y,3.,h) || z<h.floor-3.) return floor;
    if(h.room>0.) return z<h.top-.6?h.floor:z<h.top+9.?std::max(floor,h.top):floor;
    return z>=std::min(floor,h.top)-.6 || z>=h.top?floor:std::max(floor,h.top+1.);
}
bool Roofed(double x,double y,double z,double& top) { Hole h; if(!Hollow_(x,y,1.,h) || z>=h.top+.4 || z<h.floor-3.) return false; top=h.top; return true; }
bool Vault(double x,double y,double& top) { Hole h; if(!Hollow_(x,y,1.,h)) return false; top=h.top; return true; }
bool Mouth(double x,double y,double z) { Hole h; return Hollow_(x,y,.1,h) && h.edge>(h.in->cave?5.:7.) && h.edge<36. && z>h.floor-.35 && z<h.top+.6; }
// The first metres of a road tunnel, from the mouth to where the hill is cut away (Mouth: 7 m; not further, or a slit opens above the front): here the land is drawn no higher than the road (z). Only for GroundMesh() in IslandWorld.cpp, which declares it itself.
bool Sill(double x,double y,double& z);
bool Sill(double x,double y,double& z) { Hole h; if(!Hollow_(x,y,1.5,h) || h.in->cave || h.edge>7.2) return false; z=h.floor; return true; }
// ---- Guard rails: where the land falls away beside a road, and all along the outside of a sharp bend that has anything lower behind it.
const std::vector<Guard>& Guards()
{
    static const std::vector<Guard> all=[] {
        std::vector<Guard> out; const auto& ways=CountryRoads();
        for(size_t nth=0;nth<ways.size();nth++) {
            const CountryRoad& w=ways[nth]; const int n=int(w.line.size()); const bool path=w.rank==3;
            for(const double side:{-1.,1.}) {
                std::vector<Waypoint> edge(size_t(n),Waypoint{}); std::vector<char> may(size_t(n),0),want(size_t(n),0);
                for(int i=2;i+2<n;i++) {
                    const Waypoint &p=w.line[size_t(i)],&q=w.line[size_t(i+1)],&o=w.line[size_t(i-1)]; const double l=std::max(.1,std::hypot(q.x-o.x,q.y-o.y)),nx=-(q.y-o.y)/l*side,ny=(q.x-o.x)/l*side;
                    const double x=p.x+nx*(w.half+1.),y=p.y+ny*(w.half+1.),z=Terrain(x,y); edge[size_t(i)]={x,y,z};
                    bool free=!RoadSpanAt(int(nth),w.run[size_t(i)]) && !RoadSpanAt(int(nth),w.run[size_t(i+1)]) && !RailKeep(x,y) && !Launching(x,y);
                    for(const CountryRoad& r:ways) if(free && &r!=&w) for(const Waypoint& end:{r.line.front(),r.line.back()}) free=free && std::hypot(end.x-p.x,end.y-p.y)>=26.;
                    for(const CountryRoad& r:ways) if(free && &r!=&w) for(size_t k=0;k<r.line.size();k+=2) if(std::hypot(r.line[k].x-x,r.line[k].y-y)<r.half+4.) { free=false; break; }
                    if(!free) continue;
                    may[size_t(i)]=1;
                    const double fall=z-Terrain(p.x+nx*(w.half+9.),p.y+ny*(w.half+9.));
                    if(path) { want[size_t(i)]=fall>4.5; continue; }
                    want[size_t(i)]=fall>2.6;
                    // How sharp the bend is here, over some thirty metres. The outside is where a car goes that comes in too fast.
                    const int a=std::max(1,i-3),b=std::min(n-2,i+3); const Waypoint &a0=w.line[size_t(a-1)],&a1=w.line[size_t(a)],&b0=w.line[size_t(b)],&b1=w.line[size_t(b+1)];
                    const double ax=a1.x-a0.x,ay=a1.y-a0.y,bx=b1.x-b0.x,by=b1.y-b0.y,bend=std::atan2(ax*by-ay*bx,ax*bx+ay*by)/std::max(1.,w.run[size_t(b)]-w.run[size_t(a)]);
                    const double deep=std::max(fall/.8*3.,z-Terrain(p.x+nx*(w.half+25.),p.y+ny*(w.half+25.)));
                    if(bend*side<-1./140. && deep>2.6 && Kept(p.x,p.y)<.5) { bool bay=false; for(const auto& v:Laybys()) bay|=std::hypot(v.x-x,v.y-y)<24.; want[size_t(i)]|=!bay; }
                }
                // No loose ends: a gap of two pieces is closed, and a rail begins a piece before it is needed.
                if(!path) {
                    std::vector<char> more=want;
                    for(int i=2;i+2<n;i++) if(!want[size_t(i)] && may[size_t(i)]) {
                        bool before=false,after=false; for(int k=1;k<=2;k++) { before|=want[size_t(std::max(0,i-k))]!=0; after|=want[size_t(std::min(n-1,i+k))]!=0; }
                        bool bay=false; for(const auto& v:Laybys()) bay|=std::hypot(v.x-edge[size_t(i)].x,v.y-edge[size_t(i)].y)<24.;
                        if(!bay && ((before && after) || want[size_t(i-1)] || want[size_t(i+1)])) more[size_t(i)]=1;
                    }
                    want=more;
                }
                for(int i=2;i+3<n;i++) if(want[size_t(i)] && may[size_t(i+1)]) out.push_back({edge[size_t(i)],edge[size_t(i+1)],path});
            }
        }
        return out;
    }();
    return all;
}

const std::vector<Bay>& Laybys() { static const std::vector<Bay> all(std::begin(Bays),std::end(Bays)); return all; }
const std::vector<Hall>& Halls()
{
    static const std::vector<Hall> all=[] { std::vector<Hall> v; for(const Bore& b:Bores_()) v.push_back({b.name,b.cave,b.line,b.half,b.high,b.open0>0.,b.open1>0.}); return v; }();
    return all;
}
// (A pool where a town stands now has been filled in: no water there either.)
const std::vector<Basin>& Tarns()
{
    static const std::vector<Basin> all=[] { std::vector<Basin> v; for(const Bowl& w:Bowls) v.push_back({w.x,w.y,w.r,w.r,w.z-w.under,w.deep,true}); for(const auto& w:zuid::Wonders()) if(w.what==zuid::Find::Pool && Terrain(w.x,w.y)<w.z-w.a*.5) v.push_back({w.x,w.y,w.size,w.size,w.z-w.b,w.a,true}); return v; }();
    return all;
}
bool Deck(double x,double y,double& z)
{
    const Paths& all=Laid(); bool on=false; double least=1.e9;
    for(const RoadSpan& n:all.spans) if(n.look!=2) {
        const CountryRoad& w=all.ways[size_t(n.way)]; const int from=std::max(0,int(n.from/w.run[1])-1),to=std::min(int(w.line.size())-2,int(n.to/w.run[1])+1);
        const Waypoint& mid=w.line[size_t((from+to)/2)]; if(std::hypot(x-mid.x,y-mid.y)>(n.to-n.from)*.6+20.) continue;
        for(int k=from;k<=to;k++) { double t; const double d=Onto(w.line[size_t(k)],w.line[size_t(k+1)],x,y,t),s=w.run[size_t(k)]+(w.run[size_t(k+1)]-w.run[size_t(k)])*t; if(d<=w.half+(w.rank==3?.1:.9) && d<least) { least=d; on=s>=n.from && s<=n.to; if(on) z=w.line[size_t(k)].z+(w.line[size_t(k+1)].z-w.line[size_t(k)].z)*t; } }
    }
    return on;
}
}

double LandShape(double x,double y) { return shape::Natural(x,y); }
double WildLand(double x,double y)
{
    using namespace shape;
    Near near; for(const Site& k:Sites()) if(Outside(k,x,y)<std::max(k.soft,k.wide)) near.sites.push_back(&k);
    if(near.sites.empty()) return Natural(x,y);
    const double k=Weight(x,y,near); if(k>=1.) return Before(x,y,near);
    const double h=Ground_(x,y,near); return k>0.?h+(Before(x,y,near)-h)*k:h;
}
const std::vector<CountryRoad>& CountryRoads() { return shape::Laid().ways; }
const std::vector<RoadSpan>& RoadSpans() { return shape::Laid().spans; }
const RoadSpan* RoadSpanAt(int way,double along) { for(const RoadSpan& s:RoadSpans()) if(s.way==way && along>=s.from && along<=s.to) return &s; return nullptr; }
const CountryRoad& RoadOf(const char* id) { for(const CountryRoad& w:CountryRoads()) if(!std::strcmp(w.id,id)) return w; return CountryRoads().front(); }
double RoadLength(const CountryRoad& way) { return way.run.back(); }
Waypoint RoadAt(const CountryRoad& way,double along,double* yaw)
{
    const double all=way.run.back(); if(way.loop) { along=std::fmod(along,all); if(along<0.) along+=all; }
    const double u=std::clamp(along/all*double(way.line.size()-1),0.,double(way.line.size()-1)-1.e-9); const size_t k=size_t(u); const double t=u-double(k);
    const Waypoint &a=way.line[k],&b=way.line[k+1]; if(yaw) *yaw=std::atan2(b.y-a.y,b.x-a.x);
    return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t};
}
bool RoadNear(double x,double y,double within,double& away,double& z,int& which,double& along)
{
    const auto& all=shape::Laid(); double best=within; bool found=false;
    all.Around(x,y,within,[&](const shape::Paths::Bit& b) {
        const CountryRoad& w=all.ways[size_t(b.way)]; const size_t k=size_t(b.at); double t; const double d=shape::Onto(w.line[k],w.line[k+1],x,y,t);
        if(d<best) { best=d; found=true; away=d; z=w.line[k].z+(w.line[k+1].z-w.line[k].z)*t; which=b.way; along=w.run[k]+(w.run[k+1]-w.run[k])*t; } });
    return found;
}
}
#undef hypot
