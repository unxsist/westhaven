// The land of Dino-eiland: see IslandDinoLand.h. Worked out once on a net of two metres; everything that asks for the ground here
// (wheels, feet, the camera, the picture) gets the same land between the same knots.
#include "IslandSim.h"
#include "IslandDinoLand.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace dino
{
namespace
{
double Ease(double p) { p=std::clamp(p,0.,1.); return p*p*(3.-2.*p); }
double Hash(int x,int y) { unsigned h=unsigned(x)*2654435761u^(unsigned(y)*40503u+977u); h^=h>>15; h*=2246822519u; h^=h>>13; return double(h&0xffffffu)/16777215.; }
double Noise(double x,double y)
{
    const int ix=int(std::floor(x)),iy=int(std::floor(y)); const double u=Ease(x-ix),v=Ease(y-iy);
    return (Hash(ix,iy)*(1.-u)+Hash(ix+1,iy)*u)*(1.-v)+(Hash(ix,iy+1)*(1.-u)+Hash(ix+1,iy+1)*u)*v;
}
double Hump(double x,double y,double cx,double cy,double r) { const double d=std::hypot(x-cx,y-cy)/r; return d<1.?(1.-d*d)*(1.-d*d):0.; }

std::vector<Waypoint> Smooth(const std::vector<At>& k,bool loop,int parts)
{
    std::vector<Waypoint> out; const int n=int(k.size());
    const auto p=[&](int i) { return loop?k[size_t((i%n+n)%n)]:k[size_t(std::clamp(i,0,n-1))]; };
    for(int i=0;i<(loop?n:n-1);i++) for(int s=0;s<parts;s++) {
        const double t=double(s)/parts,t2=t*t,t3=t2*t; const At a=p(i-1),b=p(i),c=p(i+1),d=p(i+2);
        const auto f=[&](double q0,double q1,double q2,double q3) { return .5*((2.*q1)+(q2-q0)*t+(2.*q0-5.*q1+4.*q2-q3)*t2+(3.*q1-q0-3.*q2+q3)*t3); };
        out.push_back({dino::X+f(a.x,b.x,c.x,d.x),dino::Y+f(a.y,b.y,c.y,d.y),0.});
    }
    out.push_back(loop?out.front():Waypoint{dino::X+k.back().x,dino::Y+k.back().y,0.});
    return out;
}
double Off(const std::vector<Waypoint>& line,double x,double y,double far)
{
    double best=far*far;
    for(size_t i=0;i+1<line.size();i++) {
        const double ax=line[i].x,ay=line[i].y,bx=line[i+1].x-ax,by=line[i+1].y-ay,px=x-ax,py=y-ay;
        if(std::abs(px)>far+12. || std::abs(py)>far+12.) continue;
        const double t=std::clamp((px*bx+py*by)/std::max(1.e-9,bx*bx+by*by),0.,1.);
        best=std::min(best,(px-bx*t)*(px-bx*t)+(py-by*t)*(py-by*t));
    }
    return std::sqrt(best);
}
// The river: from the pool under the falls to the sea in the west; half its width, and how deep.
struct Reach { double x,y,half,deep; };
constexpr Reach Bed[]={{-62.,34.,19.,1.9},{-70.,8.,9.,1.5},{-92.,-18.,6.6,1.0},{-122.,-32.,6.2,.9},{-158.,-38.,6.8,1.0},{-196.,-44.,8.5,1.1},{-236.,-58.,12.,1.2},{-278.,-74.,14.,1.4},{-330.,-92.,20.,2.2},{-420.,-120.,34.,4.}};

double Raw(double wx,double wy,bool ways)
{
    const double x=wx-X,y=wy-Y, d=Rim(wx,wy);
    double h=-4.+(Ground+4.)*Ease((1.-d)*6.2);
    if(d>1.1) h=-4.-3.*Ease((d-1.1)*8.);
    const double in=Ease((.90-d)*7.);                        // inland
    h+=in*(1.1*Noise(x*.021+3.,y*.021)+.45*Noise(x*.07,y*.07+8.)-.3);
    // Low hills to the east and the west, so the valley is a bowl.
    h+=in*(7.*Hump(x,y,292.,-34.,86.)+9.*Hump(x,y,262.,96.,92.)+8.*Hump(x,y,-168.,150.,88.)+6.5*Hump(x,y,-276.,92.,70.)+5.*Hump(x,y,-150.,-108.,58.)+4.*Hump(x,y,214.,-150.,60.));
    // The volcano.
    {
        const double cx=x-Volcano.x,cy=y-Volcano.y,t2=std::atan2(cy,cx);
        const double r=std::hypot(cx,cy)*(1.+.045*std::sin(t2*5.+1.)+.03*std::sin(t2*11.));
        if(r<ConeR) {
            const double u=1.-r/ConeR; double c=ConeHigh*(.42*u+.58*std::pow(u,1.75))*1.12;
            c-=c*.10*std::pow(std::abs(std::sin(t2*7.+.6*std::sin(r*.06))),3.)*Ease(u*4.)*Ease((r-CraterR)/30.);     // gullies
            const double rim=ConeHigh*(.42*(1.-CraterR/ConeR)+.58*std::pow(1.-CraterR/ConeR,1.75))*1.12;
            if(r<CraterR+6.) c=std::min(c,rim-(rim-Lava+3.)*Ease((CraterR+2.-r)/10.));
            h+=c;
        }
    }
    // The shoulder the river comes from, with a wall towards the pool.
    {
        const double sx=(x-Falls.x)/58.,edge=(y-(Falls.y-6.+9.*sx*sx+2.5*std::sin(x*.21)))/9.;
        const double side=Ease((1.12-std::abs(sx))*2.6),back=Ease((186.-y)/60.);
        const double top=FallTop+2.4*Noise(x*.05,y*.05)+.05*std::max(0.,y-Falls.y);
        const double wall=Ease(edge)*side*back;
        h=std::max(h,h+(top-h)*wall);
        // the stream on top
        const double s=std::abs(x-Falls.x-5.*std::sin((y-Falls.y)*.05))/4.4;
        if(wall>.5 && s<1. && y<150.) h-=1.5*(1.-s*s)*Ease((wall-.5)*2.);
    }
    // The meadows, the airstrip and the squares are level.
    const auto level=[&](double cx,double cy,double hx,double hy,double soft,double at) {
        const double o=std::hypot(std::max(0.,std::abs(x-cx)-hx),std::max(0.,std::abs(y-cy)-hy)); if(o<soft) h=at+(h-at)*Ease(o/soft); };
    level((StripWest.x+StripEast.x)*.5,StripWest.y,(StripEast.x-StripWest.x)*.5+4.,11.,30.,Ground);
    level(Pad.x,Pad.y,14.,14.,12.,Ground);
    level(Gate.x,Gate.y-14.,22.,24.,16.,Ground);
    // The swamp: mud and water by turns.
    {
        const double s=std::hypot((x-Swamp.x)/62.,(y-Swamp.y)/50.);
        if(s<1.) { const double mud=1.05*Noise(x*.075,y*.075)+.5*Noise(x*.23+4.,y*.23)-.78; h+=(std::min(h,mud)-h)*Ease((1.-s)*2.6); }
    }
    // The river.
    {
        double best=1.e9,deep=0.,from=0.;
        for(size_t i=0;i+1<std::size(Bed);i++) {
            const Reach& p=Bed[i]; const Reach& q=Bed[i+1]; const double vx=q.x-p.x,vy=q.y-p.y,t=std::clamp(((x-p.x)*vx+(y-p.y)*vy)/(vx*vx+vy*vy),0.,1.);
            const double half=p.half+(q.half-p.half)*t,r=std::hypot(x-p.x-vx*t,y-p.y-vy*t); const double k=r/half;
            if(k<best) { best=k; deep=p.deep+(q.deep-p.deep)*t; from=half; }
        }
        // the bank slopes gently: he can always walk out
        const double bank=(best-1.)*from;                                             // metres from the edge of the water
        const double low=best<1.?-deep*(1.-best*best):std::min(h,.24*bank);
        if(bank<26.) h=best<1.?std::min(h,low):h+(std::min(h,low)-h)*Ease((26.-bank)/14.);
    }
    if(!ways) return h;
    return h;
}

struct Net {
    static constexpr double Cell=2.;
    int w=0,n=0; double x0=0.,y0=0.; std::vector<float> h;
    Net()
    {
        x0=X-Rx*1.16-8.; y0=Y-Ry*1.2-8.; w=int((2.32*Rx+16.)/Cell)+2; n=int((2.36*Ry+16.)/Cell)+2;
        // How high the track lies: the land under it, evened out along the way.
        const auto grade=[](const std::vector<Waypoint>& line,bool loop) {
            const int k=int(line.size()); std::vector<double> z(line.size());
            for(int i=0;i<k;i++) z[size_t(i)]=std::max(Raw(line[size_t(i)].x,line[size_t(i)].y,false),-.16);
            for(int round=0;round<60;round++) { auto q=z; for(int i=0;i<k;i++) { const int a=loop?(i+k-2)%(k-1):std::max(0,i-1),b=loop?(i+1)%(k-1):std::min(k-1,i+1); q[size_t(i)]=.25*z[size_t(a)]+.5*z[size_t(i)]+.25*z[size_t(b)]; } z=q; }
            // Down into the ford, a hand deep; and dry over the swamp, on a dam of logs.
            std::vector<double> way(line.size()),low=z; for(int i=1;i<k;i++) way[size_t(i)]=way[size_t(i-1)]+std::hypot(line[size_t(i)].x-line[size_t(i-1)].x,line[size_t(i)].y-line[size_t(i-1)].y);
            for(int m=0;m<k;m++) { const Waypoint& f=line[size_t(m)]; if(f.x<X-200. || River(f.x,f.y)>.92) continue; for(int i=0;i<k;i++) { const double a=std::abs(way[size_t(i)]-way[size_t(m)]); if(a<40.) low[size_t(i)]=std::min(low[size_t(i)],-.27+.0035*a*a); } }
            for(int i=0;i<k;i++) { const Waypoint& f=line[size_t(i)]; if(std::hypot((f.x-X-Swamp.x)/62.,(f.y-Y-Swamp.y)/50.)<.8) low[size_t(i)]=std::max(low[size_t(i)],.55); }
            for(int round=0;round<3;round++) { auto q=low; for(int i=1;i+1<k;i++) q[size_t(i)]=.25*low[size_t(i-1)]+.5*low[size_t(i)]+.25*low[size_t(i+1)]; low=q; }
            return low; };
        const auto& loop=Track(); const auto& path=Path();
        const auto zl=grade(loop,true),zp=grade(path,false);
        h.resize(size_t(w)*size_t(n));
        for(int j=0;j<n;j++) for(int i=0;i<w;i++) {
            const double x=x0+i*Cell,y=y0+j*Cell; double v=Raw(x,y,true);
            const auto lay=[&](const std::vector<Waypoint>& line,const std::vector<double>& z) {
                double best=22.,at=0.;
                for(size_t k=0;k+1<line.size();k++) {
                    const double ax=line[k].x,ay=line[k].y; if(std::abs(x-ax)>30. || std::abs(y-ay)>30.) continue;
                    const double bx=line[k+1].x-ax,by=line[k+1].y-ay,t=std::clamp(((x-ax)*bx+(y-ay)*by)/std::max(1.e-9,bx*bx+by*by),0.,1.),r=std::hypot(x-ax-bx*t,y-ay-by*t);
                    if(r<best) { best=r; at=z[k]+(z[k+1]-z[k])*t; }
                }
                // Through the river it stays a ford: the way there is a hand deep.
                if(best<22.) { const double mud=Ease((1.05-std::hypot((x-X-Swamp.x)/62.,(y-Y-Swamp.y)/50.))*5.); v=at+(v-at)*Ease((best-5.2+1.4*mud)/(16.-11.*mud)); }      // through the swamp it is a dam, with water on both sides
            };
            lay(loop,zl); lay(path,zp);
            // The ford: shallow water over sand, wherever the way crosses the river.
            const double o=std::min(Off(loop,x,y,14.),Off(path,x,y,14.));
            if(o<9. && x>X-200. && River(x,y)<1.25) v=std::max(v,-.30);
            h[size_t(j)*size_t(w)+size_t(i)]=float(v);
        }
    }
    double operator()(double x,double y) const
    {
        const double u=std::clamp((x-x0)/Cell,0.,w-1.001),v=std::clamp((y-y0)/Cell,0.,n-1.001); const int i=int(u),j=int(v); const double p=u-i,q=v-j;
        const float* c=&h[size_t(j)*size_t(w)+size_t(i)];
        return (c[0]*(1.-p)+c[1]*p)*(1.-q)+(c[w]*(1.-p)+c[w+1]*p)*q;
    }
};
}

const std::vector<Waypoint>& Track()
{
    static const auto line=Smooth({{20.,-150.},{66.,-142.},{122.,-134.},{180.,-116.},{226.,-72.},{246.,-14.},{238.,42.},{204.,66.},{172.,30.},{124.,-14.},{66.,-24.},{12.,-22.},{-30.,-34.},{-76.,-52.},{-116.,-44.},{-142.,-14.},{-160.,28.},{-172.,72.},{-202.,96.},{-244.,84.},{-268.,40.},
        {-262.,-10.},{-252.,-58.},{-250.,-104.},{-214.,-146.},{-158.,-160.},{-96.,-152.},{-36.,-156.}},true,8);
    return line;
}
const std::vector<Waypoint>& Path()
{
    static const auto line=Smooth({{Jetty.x,Jetty.y+14.},{20.,-222.},{20.,-196.},{20.,-172.},{20.,-150.}},false,6);
    return line;
}
double TrackOff(double x,double y) { return Near(x,y)?std::min(Off(Track(),x,y,40.),Off(Path(),x,y,40.)):40.; }
bool Fords(double x,double y) { double h=-9.; return Near(x,y) && TrackOff(x,y)<11. && Isle(x,y,h) && h>-.46; }
double River(double wx,double wy)
{
    const double x=wx-X,y=wy-Y; double best=9.;
    for(size_t i=0;i+1<std::size(Bed);i++) {
        const Reach& p=Bed[i]; const Reach& q=Bed[i+1]; const double vx=q.x-p.x,vy=q.y-p.y,t=std::clamp(((x-p.x)*vx+(y-p.y)*vy)/(vx*vx+vy*vy),0.,1.);
        best=std::min(best,std::hypot(x-p.x-vx*t,y-p.y-vy*t)/(p.half+(q.half-p.half)*t));
    }
    return best;
}
double Rim(double wx,double wy)
{
    const double a=(wx-X)/Rx,b=(wy-Y)/Ry,turn=std::atan2(b,a);
    return std::hypot(a,b)*(1.+.060*std::sin(turn*3.+.6)+.036*std::sin(turn*7.+2.)+.018*std::sin(turn*13.));
}
double Sand(double x,double y) { return Near(x,y)?std::clamp((Rim(x,y)-.835)*18.,0.,1.):0.; }
double Shore(double x,double y,double h)
{
    const double coast=std::max((2.85-h)*1.62,Sand(x,y)),bank=(.32-h)*1.25,w=Ease((Rim(x,y)-.80)*22.);
    return std::clamp(bank+(coast-bank)*w,0.,1.);
}
double Calm(double x,double y)
{
    if(!Near(x,y)) return 0.;
    const double rim=Rim(x,y),wet=std::max(Ease((2.1-River(x,y))*1.6),Ease((1.08-std::hypot((x-X-Swamp.x)/62.,(y-Y-Swamp.y)/50.))*6.));
    return std::max(1.-Ease((rim-.77)*16.),wet*(1.-Ease((rim-.91)*14.)));
}
void Soil(double wx,double wy,double h,double& edge,double& wild,double& damp)
{
    const double x=wx-X,y=wy-Y; const auto far=[&](const At& p) { return std::hypot(x-p.x,y-p.y); };
    // Trodden earth where he drives and where they lie; the airstrip and the grass round the helipad are mown.
    edge=std::clamp((TrackOff(wx,wy)-2.7)*1.05,-.36,12.);
    edge=std::min(edge,std::max(-.12,std::min(far(Nest)-3.4,far(Melons)-2.8)));
    // Nothing grows round the crater: ash and stones.
    { const double v=std::hypot(x-Volcano.x,y-Volcano.y); if(v<CraterR+34.) edge=std::min(edge,std::max(-.9,(v-CraterR-20.)*.35)); }
    const double strip=std::max(std::abs(x-(StripWest.x+StripEast.x)*.5)-(StripEast.x-StripWest.x)*.5,std::abs(y-StripWest.y)-9.),pad=far(Pad)-12.;
    const double lawn=std::min(strip,pad); if(lawn<6.) { edge=std::min(edge,std::max(2.4,lawn+3.)); wild=std::min(wild,.14+.5*std::clamp(lawn/6.,0.,1.)); }
    // The small ones would drown in high grass; the valley and the other meadows are grazed.
    const auto graze=[&](const At& p,double r,double most) { const double o=far(p); if(o<r+14.) wild=std::min(wild,most+std::max(0.,o-r)/14.*(1.-most)); };
    graze(Troop,42.,.30); graze(Horns,40.,.42); graze(Valley,60.,.50); graze(Plates,34.,.50); graze(RexField,34.,.42); graze(Nest,12.,.30);
    const double s=std::hypot((x-Swamp.x)/66.,(y-Swamp.y)/54.);
    if(s<1.1) { const double k=Ease((1.1-s)*4.); damp=std::max(damp,k); if(h<.55) edge=std::min(edge,12.+(0.-12.)*k); }
    damp=std::max(damp,.9*Ease((2.2-River(wx,wy))*1.2)*Ease((1.8-h)*1.2));
}
bool Isle(double x,double y,double& h,double& sea)
{
    if(!Near(x,y,-8.)) return false;
    static const Net net;
    h=net(x,y);
    // At the edge of its square the bottom of the sea takes over.
    const double out=std::max(std::abs(x-X)/(Rx*1.16-8.),std::max((y-Y)/(Ry*1.16-8.),(Y-y)/(Ry*1.2-8.)));
    sea=out>.90?Ease((out-.90)/.10):0.;
    return true;
}
}
}
