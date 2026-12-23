#include "IslandLavaStroom.h"
#include "IslandSim.h"
#include "IslandShape.h"
#include "IslandSites.h"
#include "IslandRail.h"
#include "IslandZuidHart.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace island::stroom
{
namespace
{
constexpr double Step=2.5;
double Ease(double a,double b,double x) { const double t=std::clamp((x-a)/(b-a),0.,1.); return t*t*(3.-2.*t); }
// A road, a rail or a place stops it: it never runs over what somebody built.
bool Shut(double x,double y,double wide)
{
    double away,z,along; int which;
    if(RoadNear(x,y,wide+12.,away,z,which,along)) return true;
    double s,side; if(RailNear(x,y,wide+14.,s,side,z)) return true;
    const Site* at=SiteAt(x,y,wide+4.); return at!=nullptr && at->hx>0.;
}
struct Bed { double x,y; };
// Along the beds the land has for it, from one to the next, and between them downhill, slowly in its bends as something thick is.
Flow Down(const std::vector<Bed>& beds,double wide,double hot,double cold,int from)
{
    Flow f; f.from=from; size_t next=1; double x=beds[0].x,y=beds[0].y,run=0.,far=0.;
    for(size_t i=1;i<beds.size();i++) far+=std::hypot(beds[i].x-beds[i-1].x,beds[i].y-beds[i-1].y);
    double ax=beds[1].x-x,ay=beds[1].y-y; { const double l=std::hypot(ax,ay); ax/=l; ay/=l; }
    const double own=x*.013+y*.007;
    while(run<far*1.8) {
        if(Terrain(x,y)<-.7) { f.sea=true; break; }
        while(next<beds.size()) { const Bed &p=beds[next-1],&q=beds[next]; if(std::hypot(q.x-x,q.y-y)<11. || (q.x-p.x)*(x-q.x)+(q.y-p.y)*(y-q.y)>0.) next++; else break; }
        if(next==beds.size()) break;
        const auto slope=[&](double e,double& gx,double& gy) { gx=(Terrain(x-e,y)-Terrain(x+e,y))/(2.*e); gy=(Terrain(x,y-e)-Terrain(x,y+e))/(2.*e); };
        double nx,ny,fx,fy; slope(4.,nx,ny); slope(9.,fx,fy);
        double gx=.4*nx+.6*fx,gy=.4*ny+.6*fy; const double steep=std::hypot(gx,gy); if(steep>1e-6) { gx/=steep; gy/=steep; }
        double qx=beds[next].x-x,qy=beds[next].y-y; { const double l=std::hypot(qx,qy); qx/=l; qy/=l; }
        const double fall=.16*Ease(.06,.6,steep),wander=.05*(std::sin(run*.061+own)+.7*std::sin(run*.027+own*3.));
        double wx=ax*.72+qx*.16+gx*fall-ay*wander,wy=ay*.72+qy*.16+gy*fall+ax*wander; const double size=std::hypot(wx,wy); ax=wx/size; ay=wy/size;
        // Narrow and quick where it falls, a broad slow tongue where the land is flat.
        const double swell=1.+.22*std::sin(run*.071+own*2.)+.13*std::sin(run*.19+own),half=wide*swell*(1.35-.6*Ease(.12,1.,steep))*(.2+.8*Ease(0.,16.,run));
        if(run>8. && Shut(x,y,half)) break;
        f.line.push_back({x,y,ax,ay,half,run,hot+(cold-hot)*std::min(1.,run/far),steep,0.});
        x+=ax*Step; y+=ay*Step; run+=Step;
    }
    const size_t n=f.line.size();
    // Where something stopped it, it ends in a tongue that has gone cold, not in a cut.
    if(!f.sea) for(size_t i=0;i<n;i++) { const double left=double(n-1-i)*Step; f.line[i].hot*=.15+.85*Ease(0.,34.,left); f.line[i].half*=.25+.75*Ease(0.,14.,left); }
    // It fills the hollows on its way and never runs uphill: as high as the next sill, though no more than his knees.
    double level=-1.e9;
    for(size_t i=n;i-->0;) { Spot& s=f.line[i]; const double z=Terrain(s.x,s.y); level=std::max(level,z); s.lift=std::min(.8,level-z); level=z+s.lift; }
    // Without steps in its surface or its width.
    for(int k=0;k<3;k++) for(size_t i=1;i+1<n;i++) { Spot& s=f.line[i]; const Spot &a=f.line[i-1],&b=f.line[i+1]; s.lift=.25*a.lift+.5*s.lift+.25*b.lift; s.half=.25*a.half+.5*s.half+.25*b.half; }
    return f;
}
}

const std::vector<Flow>& Flows()
{
    // The land has beds for it (Tools/land/vulkaan.h): the notch in the rim in the south with a black field below it down to the sea, and another field in the north-east
    // below the road. The first comes out of the crater itself, the second wells up from a crack; both fall over the edge of their field into the water, and both split.
    static const std::vector<Flow> all=[] {
        std::vector<Flow> v;
        v.push_back(Down({{802.,2121.},{802.,2080.},{812.,2040.},{818.,2008.},{836.,1978.},{852.,1948.},{874.,1912.},{889.,1880.},{889.,1840.},{904.,1800.},{914.,1770.},{921.,1738.},{926.,1714.},{926.,1688.},{915.,1658.},{899.,1624.},{880.,1592.},{872.,1560.},{868.,1530.}},4.8,1.,.62,-1));
        v.push_back(Down({{1022.,2492.},{1080.,2492.},{1118.,2496.},{1150.,2506.},{1181.,2524.},{1192.,2562.},{1204.,2606.},{1230.,2638.},{1252.,2652.},{1278.,2662.},{1310.,2672.}},4.4,1.,.70,-1));
        v.push_back(Down({{889.,1872.},{942.,1868.},{958.,1836.},{990.,1800.},{1020.,1760.},{1048.,1722.},{1050.,1662.},{1062.,1620.},{1078.,1580.},{1086.,1540.}},3.6,.86,.5,0));
        v.push_back(Down({{892.,1818.},{862.,1800.},{846.,1776.},{840.,1752.}},2.8,.78,.35,0));
        v.push_back(Down({{1194.,2566.},{1178.,2618.},{1166.,2664.},{1164.,2710.},{1144.,2750.},{1138.,2786.}},3.2,.82,.4,1));
        v.push_back(Down({{1100.,2494.},{1096.,2530.},{1118.,2566.},{1120.,2602.},{1112.,2640.}},2.6,.88,.3,1));
        return v;
    }();
    return all;
}

bool Near(double x,double y,double more)
{
    static const std::vector<Flow>& all=Flows();
    if(std::abs(x-VolcanoX)>1200. || std::abs(y-VolcanoY)>1200.) return false;
    for(const Flow& f:all) for(const Spot& s:f.line) if(const double r=s.half*1.5+more;std::abs(x-s.x)<r && std::abs(y-s.y)<r && std::hypot(x-s.x,y-s.y)<r) return true;
    return false;
}
bool Hot(double x,double y)
{
    if(std::abs(x-VolcanoX)>1200. || std::abs(y-VolcanoY)>1200.) return false;
    for(const Flow& f:Flows()) for(const Spot& s:f.line) if(s.hot>.3) if(const double r=std::max(1.3,s.half*.92);std::abs(x-s.x)<r && std::abs(y-s.y)<r && std::hypot(x-s.x,y-s.y)<r) return true;
    return false;
}

double Lake::Top(int i,int j,double land) const
{
    const size_t at=size_t(j)*size_t(nx)+size_t(i);
    if(!in[at]) return land-1.;
    const double top=std::min(level,land+Shin); return top-(top-land+.8)*dry[at];
}
const Lake& Crater()
{
    static const Lake lake=[] {
        // The floor: everything that hangs together with the middle and is no more than two metres up its walls.
        Lake a; constexpr int Half=60; a.nx=a.ny=2*Half+1; a.x0=VolcanoX-Half*Lake::step; a.y0=VolcanoY-Half*Lake::step;
        a.in.assign(size_t(a.nx*a.ny),0); a.dry.assign(size_t(a.nx*a.ny),0.f); std::vector<double> low; std::vector<int> open{Half*a.nx+Half}; const double middle=Terrain(VolcanoX,VolcanoY);
        a.in[size_t(open[0])]=1;
        while(!open.empty()) {
            const int at=open.back(); open.pop_back(); const int i=at%a.nx,j=at/a.nx; low.push_back(Terrain(a.x0+i*Lake::step,a.y0+j*Lake::step));
            for(int k=0;k<4;k++) { const int u=i+(k==0)-(k==1),v=j+(k==2)-(k==3); if(u<0 || v<0 || u>=a.nx || v>=a.ny || a.in[size_t(v*a.nx+u)]) continue; if(Terrain(a.x0+u*Lake::step,a.y0+v*Lake::step)<middle+1.8) { a.in[size_t(v*a.nx+u)]=1; open.push_back(v*a.nx+u); } }
        }
        // As high as leaves more than half of the floor dry.
        std::sort(low.begin(),low.end()); a.level=low[size_t(double(low.size()-1)*.42)];
        for(const auto& w:zuid::Wonders()) for(int j=0;j<a.ny;j++) for(int i=0;i<a.nx;i++) if(const double d=std::hypot(a.x0+i*Lake::step-w.x,a.y0+j*Lake::step-w.y),r=2.6+2.2*w.size;d<r+2.6) { float& f=a.dry[size_t(j*a.nx+i)]; f=std::max(f,float(1.-Ease(r,r+2.6,d))); }
        return a;
    }();
    return lake;
}
}
