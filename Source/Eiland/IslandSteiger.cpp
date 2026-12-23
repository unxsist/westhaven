#include "IslandSteiger.h"
#include <algorithm>
#include <cmath>

namespace island::steiger
{
namespace { constexpr double Pile=4.4,Pi=3.14159265358979323846; }
// A line through these places, as smooth as rope, with a place every half metre.
std::vector<Waypoint> Smooth(const std::vector<Waypoint>& p)
{
    std::vector<Waypoint> fine,out;
    for(size_t i=0;i+1<p.size();i++) {
        const Waypoint a=i?p[i-1]:p[i],b=p[i],c=p[i+1],d=i+2<p.size()?p[i+2]:p[i+1];
        for(int k=0;k<60;k++) {
            const double t=k/60.,t2=t*t,t3=t2*t;
            const auto mix=[&](double A,double B,double C,double D) { return .5*(2.*B+(C-A)*t+(2.*A-5.*B+4.*C-D)*t2+(3.*B-A-3.*C+D)*t3); };
            fine.push_back({mix(a.x,b.x,c.x,d.x),mix(a.y,b.y,c.y,d.y),b.z+(c.z-b.z)*t});
        }
    }
    fine.push_back(p.back());
    double left=0.; out.push_back(fine.front());
    for(size_t i=1;i<fine.size();i++) {
        const double dx=fine[i].x-fine[i-1].x,dy=fine[i].y-fine[i-1].y,len=std::hypot(dx,dy); if(len<1.e-6) continue;
        double at=.5-left;
        for(;at<=len;at+=.5) { const double t=at/len; out.push_back({fine[i-1].x+dx*t,fine[i-1].y+dy*t,fine[i-1].z+(fine[i].z-fine[i-1].z)*t}); }
        left=len-(at-.5);
    }
    if(std::hypot(out.back().x-p.back().x,out.back().y-p.back().y)>.1) out.push_back(p.back());
    return out;
}
Waypoint On(const std::vector<Waypoint>& l,double run,double* yaw)
{
    const double k=std::clamp(run*2.,0.,double(l.size()-1)); const size_t i=std::min(size_t(k),l.size()-2); const double t=k-double(i); const Waypoint &a=l[i],&b=l[i+1];
    if(yaw) { const size_t p=i>1?i-2:0,q=std::min(i+3,l.size()-1); *yaw=std::atan2(l[q].y-l[p].y,l[q].x-l[p].x); }
    return {a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t};
}
void Works::Lay_(size_t nr,bool(*bare)(const void*,double,double),const void* what)
{
    const auto& l=jetties[nr].line; const double half=jetties[nr].half,whole=.5*double(l.size()-1); int nth=int(nr)*7;
    for(double run=.23;run<whole;run+=.46) {
        double yaw; const Waypoint q=On(l,run,&yaw),r=On(l,std::min(whole,run+.4)); nth++;
        boards.push_back({q.x,q.y,q.z,yaw+(nth*37%11-5)*.0035,std::atan2(r.z-q.z,.4),nth*5%4,half/1.5});
    }
    for(size_t i=0;i+1<l.size();i+=4) {
        const Waypoint a=l[i],b=l[std::min(i+4,l.size()-1)]; const double len=std::hypot(b.x-a.x,b.y-a.y),turn=std::atan2(b.y-a.y,b.x-a.x); if(len<.3 || std::abs(a.z-b.z)>.005) continue;
        for(int side:{-1,1}) rims.push_back({(a.x+b.x)*.5-std::sin(turn)*side*(half-.04),(a.y+b.y)*.5+std::cos(turn)*side*(half-.04),a.z,side>0?turn:turn+Pi,len});
    }
    // Piles on both sides, and a lantern on every third one; none before a door, and none where something else begins.
    int k=0;
    for(double run=2.2;run<whole-1.;run+=Pile,k++) for(int side:{-1,1}) {
        double yaw; const Waypoint q=On(l,run,&yaw); const double a=yaw+side*Pi*.5,x=q.x+std::cos(a)*(half+.15),y=q.y+std::sin(a)*(half+.15);
        bool door=false; for(const House& h:houses) door=door || (std::abs((x-h.x)*std::cos(h.yaw)+(y-h.y)*std::sin(h.yaw))<1.2 && std::abs((y-h.y)*std::cos(h.yaw)-(x-h.x)*std::sin(h.yaw))<h.wide*.5);
        for(size_t j=0;j<jetties.size() && !door;j++) if(j!=nr) for(const Waypoint& w:jetties[j].line) if(std::hypot(w.x-x,w.y-y)<jetties[j].half+.1) { door=true; break; }
        if(door || bare(what,x,y)) continue;
        posts.push_back({x,y,q.z});
        if((k+(side>0))%3==0) lamps.push_back({x,y,q.z,a});
    }
}
void Works::Floors(Game& g) const
{
    // Level pieces of two metres, each a little longer than it has to be; what climbs is a smooth stair.
    for(const Jetty& j:jetties) for(size_t i=0;i+1<j.line.size();i+=4) {
        const Waypoint a=j.line[i],b=j.line[std::min(i+4,j.line.size()-1)]; const double dx=b.x-a.x,dy=b.y-a.y,len=std::hypot(dx,dy); if(len<.05) continue;
        if(std::abs(a.z-b.z)>.005) { g.stairs.push_back({a.x,a.y,a.z,b.x,b.y,b.z,j.half}); continue; }
        Block f{(a.x+b.x)*.5,(a.y+b.y)*.5,len*.5+.08,j.half,a.z}; f.low=Wet; f.deck=true; f.turn=Askew(std::atan2(dy,dx)); g.walls.push_back(f);
    }
    const auto wall=[&](double x,double y,double half,double low,double top) { Block b{x,y,half,half,top}; b.low=low; g.walls.push_back(b); };
    for(const Post& p:posts) wall(p.x,p.y,.12,-9.,p.z+.8);
    for(const Lamp& l:lamps) wall(l.x,l.y,.09,l.z,l.z+2.2);
}
bool Works::Taken(double x,double y,double within) const
{
    for(const Jetty& j:jetties) for(size_t i=0;i<j.line.size();i+=2) if(std::hypot(j.line[i].x-x,j.line[i].y-y)<j.half+.6+within) return true;
    for(const House& h:houses) { const double ox=std::cos(h.yaw),oy=std::sin(h.yaw),dx=x-h.x,dy=y-h.y,u=dx*oy-dy*ox,v=dx*ox+dy*oy; if(std::abs(u)<h.wide*.5+within && v>-h.deep-within && v<within) return true; }
    return false;
}
}
