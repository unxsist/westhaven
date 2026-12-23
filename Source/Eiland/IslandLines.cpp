#include "IslandLines.h"
#include <algorithm>
#include <cmath>

namespace island::lines
{
namespace
{
constexpr double Pi=3.14159265358979323846;
uint32_t Mix(int a,int b,int c) { uint32_t h=uint32_t(a)*73856093u^uint32_t(b)*19349663u^uint32_t(c)*83492791u; h^=h>>13; h*=0x5bd1e995u; return h^(h>>15); }
}

std::vector<Line> Hang(const std::vector<Front>& fronts,const std::function<bool(double,double,double)>& clear)
{
    std::vector<Line> all;
    // Which fronts lie near one another: a grid of 26 m.
    constexpr double Cell=26.; const auto key=[](double x,double y) { return (long long)(std::floor(x/Cell))*100003LL+(long long)(std::floor(y/Cell)); };
    std::vector<std::pair<long long,int>> grid; for(size_t i=0;i<fronts.size();i++) grid.push_back({key(fronts[i].x,fronts[i].y),int(i)});
    std::sort(grid.begin(),grid.end());
    for(size_t i=0;i<fronts.size();i++) {
        const Front& a=fronts[i]; if(a.top-a.z<6.6) continue;
        const double ox=std::cos(a.yaw),oy=std::sin(a.yaw),sx=-oy,sy=ox;
        const int spots=a.half>6.?3:a.half>3.4?2:1;
        for(int s=0;s<spots;s++) {
            const uint32_t h=Mix(int(std::lround(a.x*3.)),int(std::lround(a.y*3.)),s*7+1);
            const double u=spots==1?0.:(double(s)/(spots-1)*2.-1.)*(a.half-1.6), px=a.x+sx*u,py=a.y+sy*u;
            // The house it looks at, straight across.
            int best=-1; double far=1e9;
            for(int gx=-1;gx<=1;gx++) for(int gy=-1;gy<=1;gy++) {
                const long long k=key(a.x+ox*10.+gx*Cell,a.y+oy*10.+gy*Cell);
                for(auto it=std::lower_bound(grid.begin(),grid.end(),std::make_pair(k,-1));it!=grid.end() && it->first==k;++it) {
                    const Front& b=fronts[size_t(it->second)]; const double qx=std::cos(b.yaw),qy=std::sin(b.yaw),face=ox*qx+oy*qy;
                    if(face>-.94 || b.top-b.z<6.6) continue;
                    const double t=((b.x-px)*qx+(b.y-py)*qy)/face; if(t<4.6 || t>20. || t>=far) continue;
                    const double hx=px+ox*t-b.x,hy=py+oy*t-b.y; if(std::abs(-hx*qy+hy*qx)>b.half-.5) continue;
                    best=it->second; far=t;
                }
            }
            if(best<0 || int(i)>best) continue;                  // every pair of houses once
            const Front& b=fronts[size_t(best)];
            const double low=std::max(a.z,b.z)+(far>11.5?6.9:6.1),high=std::min(a.top,b.top)-.45; if(high<low) continue;
            Line l; l.x=px+ox*far*.5; l.y=py+oy*far*.5; l.yaw=a.yaw; l.span=far-.1; l.z=low+std::min(high-low,2.4)*double(h%97)/96.;
            bool free=true; for(double f:{.1,.35,.5,.65,.9}) free=free && clear(px+ox*far*f,py+oy*far*f,l.z);
            if(!free) continue;
            // Not every gap has one; but where they hang, more hang: whole streets with the wash out, others dressed for a feast.
            const uint32_t street=Mix(int(std::floor(l.x/70.)),int(std::floor(l.y/70.)),11);
            if(h%100>=(street%3?74u:38u)) continue;
            bool close=false; for(const Line& o:all) if(std::hypot(o.x-l.x,o.y-l.y)<(far>11.5?6.4:5.2)) { close=true; break; }
            if(close) continue;
            const int feast=int(street/7%5);
            if(a.old && b.old && feast<3) l.kind=h/100%10<8?int(h/1000%3):Pennants;
            else l.kind=feast%2?(h/100%4?Lampions:Bulbs):(h/100%4?Paper:Pennants);
            all.push_back(l);
        }
    }
    return all;
}

void Ropes::Step(double dt,const std::vector<Body>& bodies,std::vector<Event>& out,double& launch)
{
    launch=0.; if(dt<=0.) return;
    now+=dt;
    for(size_t k=0;k<lines.size();k++) {
        const Line& l=lines[k]; State& s=states[k];
        // The rope is a string: it springs back and trembles for two seconds.
        s.rate+=(-190.*s.dip-5.2*s.rate)*dt; s.dip+=s.rate*dt; s.kick=std::max(0.,s.kick-dt*.55);
        if(std::abs(s.dip)<.0005 && std::abs(s.rate)<.005) s.dip=s.rate=0.;
        for(const Body& b:bodies) {
            const double dx=b.x-l.x,dy=b.y-l.y; if(dx*dx+dy*dy>300. || std::abs(b.z-l.z)>9.) continue;
            const double cx=std::cos(l.yaw),cy=std::sin(l.yaw),along=dx*cx+dy*cy,across=-dx*cy+dy*cx,half=l.span*.5;
            const double was=-(b.wx-l.x)*cy+(b.wy-l.y)*cx;
            if(std::abs(along)>half-.15) continue;
            const double rope=l.z+Rope(along/half,l.span)-s.dip;
            const bool wash=l.kind<=Wash3 && now>s.bare;
            if(b.foot) {
                // His feet come down on the rope: it gives way and throws him up again, a little higher every time.
                if(b.vz<-1.2 && std::abs(across)<.55 && b.wz>=rope-.05 && b.z<=rope+.22 && now-s.last>.25) {
                    s.times=now-s.last<3.5?s.times+1:0; s.last=now; s.dip+=.05; s.rate+=std::min(6.,2.2-b.vz*.35); s.kick=1.;
                    const double up=std::min(9.6,5.6+.9*std::min(s.times,4)-.12*b.vz); if(b.who==0) launch=up;
                    out.push_back({Does::Bounce,int(k),b.who,up/9.6,b.x,b.y,rope});
                    if(s.times>=2 && wash) { s.bare=now+45.; out.push_back({Does::Fly,int(k),b.who,.6,l.x,l.y,l.z}); }
                }
                continue;
            }
            const bool through=std::abs(across)<b.size || (was<0.)!=(across<0.);
            if(!through || b.z+b.size<rope-1.35 || b.z-b.size>rope+.25) continue;
            const double pace=std::hypot(b.x-b.wx,b.y-b.wy)/dt; if(pace<2. || now-s.last<1.2) { if(now-s.last<1.2) s.kick=std::max(s.kick,.6); continue; }
            s.last=now; s.kick=1.; s.rate+=2.5;
            if(wash) { s.bare=now+45.; out.push_back({Does::Fly,int(k),b.who,std::min(1.,pace/25.),b.x,b.y,rope-.5}); }
            else out.push_back({Does::Brush,int(k),b.who,std::min(1.,pace/25.),b.x,b.y,rope-.3});
        }
    }
}
}
