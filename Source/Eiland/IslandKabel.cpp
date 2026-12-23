#include "IslandKabel.h"
#include "IslandCityPlan.h"
#include "IslandHamletSpel.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island::kabel
{
namespace
{
#include "IslandKabelPlan.inl"
constexpr double Pi=3.14159265358979323846;
constexpr double NeedleDeck=143.65,NeedleHeart=-14.7;       // its deck above its floor, and how far behind its front (Naald in Tools/gevel/torens.py)
double Lawn(double x,double y)
{
    double high=-1.e9; for(double f:{0.,.5,.8,1.}) for(int k=0;k<24;k++) { high=std::max(high,Terrain(x+std::cos(k*Pi/12)*Half*1.02*f,y+std::sin(k*Pi/12)*Half*1.02*f)); if(f==0.) break; }
    return high+.14;
}
std::vector<Post> Stand()
{
    std::vector<Post> all; int nth=0;
    for(const Paal& p:Palen) { if(p.to<-1) continue; all.push_back({p.town,p.x,p.y,Lawn(p.x,p.y),p.yaw,p.mirror,nth++}); }
    return all;
}
const wijk::Lot* Naald() { for(const wijk::Lot& l:wijk::Lots(wijk::NewTown)) if(!std::strcmp(l.name,"gevel/Naald")) return &l; return nullptr; }
// From a to b with a little sag, for his feet. over: b lies on a back, behind the soft rolls on its edge.
void Lay(Line& l,int side,const Waypoint& a,Waypoint b,bool over)
{
    const Waypoint end=b; if(over) { b.x-=l.dx*1.6; b.y-=l.dy*1.6; b.z+=.90; }
    const double far=std::hypot(b.x-a.x,b.y-a.y),sag=std::min(9.,.011*far); const int n=std::clamp(int(far/9.),12,64);
    for(int k=0;k<=n;k++) { const double t=double(k)/n; l.path[side].push_back({a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t-4.*sag*t*(1.-t)}); }
    l.cable[side]=l.path[side]; if(!over) return;
    l.path[side].push_back({end.x-l.dx*.55,end.y-l.dy*.55,end.z+.68}); l.path[side].push_back(end);
    l.cable[side].push_back({end.x-l.dx*.55,end.y-l.dy*.55,end.z+.62}); l.cable[side].push_back({end.x,end.y,end.z+.46});
}
std::vector<Line> Hanging()
{
    std::vector<Line> all; const auto posts=Posts(); size_t nth=0;
    const auto hang=[&](int from,int to,const Waypoint (&a)[2],double bx,double by,double bz,double in) {
        Line l{from,to,{},{},{},0.,0.,0.,0.}; const double mx=(a[0].x+a[1].x)*.5,my=(a[0].y+a[1].y)*.5,far=std::hypot(bx-mx,by-my); l.dx=(bx-mx)/far; l.dy=(by-my)/far;
        for(int e:{0,1}) { const double o=e?Apart:-Apart; Lay(l,e,a[e],{bx-l.dx*in-l.dy*o,by-l.dy*in+l.dx*o,bz+.05},to>=0); }
        l.run.push_back(0.); for(size_t k=1;k<l.path[0].size();k++) { const auto &p=l.path[0][k-1],&q=l.path[0][k]; l.length+=std::sqrt((q.x-p.x)*(q.x-p.x)+(q.y-p.y)*(q.y-p.y)+(q.z-p.z)*(q.z-p.z)); l.run.push_back(l.length); }
        l.speed=std::clamp(12.5+(l.length-120.)*.012,12.,22.); all.push_back(std::move(l)); };
    for(const Paal& p:Palen) {
        if(p.to<-1) continue;
        const Post& a=posts[nth]; const int from=int(nth++); double bx=0.,by=0.,bz=0.,in=4.5;
        if(p.to>=0) { const Post& b=posts[size_t(p.to)]; bx=b.x; by=b.y; bz=b.z+Back; }
        else { bool any=false; for(const Neer& n:Landings) if(n.from==from) { bx=n.x; by=n.y; bz=Terrain(n.x,n.y); in=0.; any=true; } if(!any) continue; }
        // Red on his left: that is -x of the model, for he goes to -y.
        const double ox=std::cos(a.yaw),oy=std::sin(a.yaw),sx=oy,sy=-ox; Waypoint s[2]; for(int e:{0,1}) { const double u=e?Apart:-Apart; s[e]={a.x+sx*u-ox*3.75,a.y+sy*u-oy*3.75,a.z+Crown+.05}; }
        hang(from,p.to,s,bx,by,bz,in);
    }
    if(const wijk::Lot* l=Needle>=0?Naald():nullptr) {      // out over its front, on both sides of the lift
        const double ox=std::cos(l->yaw),oy=std::sin(l->yaw),sx=oy,sy=-ox,z=Ground+l->z+.15+NeedleDeck; const Post& b=posts[size_t(Needle)]; Waypoint s[2];
        for(int e:{0,1}) { const double u=e?-2.9:2.9; s[e]={l->x+sx*u+ox*(NeedleHeart+6.05),l->y+sy*u+oy*(NeedleHeart+6.05),z+.05}; }
        hang(-1,Needle,s,b.x,b.y,b.z+Back,4.5);
    }
    return all;
}
}
std::span<const Post> Posts() { static const std::vector<Post> all=Stand(); return all; }
std::span<const Line> Lines() { static const std::vector<Line> all=Hanging(); return all; }
std::vector<Piece> Rails()
{
    // Round every back but for the hole of the lift, the beginning of the slide and where cables come in.
    std::vector<Piece> all; const auto posts=Posts(); const auto lines=Lines(); constexpr double Step=Pi/12.,Rim=5.45;
    for(size_t i=0;i<posts.size();i++) {
        const Post& p=posts[i]; std::vector<std::pair<double,double>> open{{Pi*.5-.362,Pi*.5+.362}}; const double slide=(p.mirror?Pi-.908:.908); open.push_back({slide-.135,slide+.135});
        const double ox=std::cos(p.yaw),oy=std::sin(p.yaw);
        for(const Line& l:lines) if(l.to==int(i)) { const double x=-l.dx*oy+l.dy*ox,y=-l.dx*ox-l.dy*oy,a=std::atan2(y,x); open.push_back({a-.30,a+.30}); }      // in the model: x to its right
        for(auto& o:open) { const double m=std::remainder((o.first+o.second)*.5-Pi*.5,2.*Pi),h=(o.second-o.first)*.5; o={m<-1.e-9?m+2.*Pi-h:m-h,m<-1.e-9?m+2.*Pi+h:m+h}; }
        std::sort(open.begin(),open.end()); double at=open[0].second; const double end=open[0].first+2.*Pi;
        for(size_t k=1;k<=open.size();k++) { const double to=k<open.size()?open[k].first:end;
            if(const double gap=to-at; gap>.06) { const int n=std::max(1,int(std::lround(gap/Step))); for(int m=0;m<n;m++) { const double a=Pi*.5+at+gap*(m+.5)/n,u=std::cos(a)*Rim,v=std::sin(a)*Rim; all.push_back({p.x+oy*u+ox*v,p.y-ox*u+oy*v,p.z+Back,p.yaw+a-Pi*.5,gap/n/Step}); } }
            if(k<open.size()) at=std::max(at,open[k].second); }
    }
    return all;
}
std::vector<Piece> Mats()
{
    std::vector<Piece> all; const auto posts=Posts();
    for(const Line& l:Lines()) if(l.to>=0) { const Post& p=posts[size_t(l.to)]; all.push_back({p.x-l.dx*5.33,p.y-l.dy*5.33,p.z+Back,std::atan2(-l.dy,-l.dx),1.}); }
    return all;
}
std::vector<Arch> Arches()
{
    std::vector<Arch> all; const auto posts=Posts(); int nth=0;
    for(const Line& l:Lines()) { const Waypoint &a=l.path[0].back(),&b=l.path[1].back(); const double more=l.to>=0?1.15:1.3; all.push_back({(a.x+b.x)*.5+l.dx*more,(a.y+b.y)*.5+l.dy*more,l.to>=0?posts[size_t(l.to)].z+Back:a.z-.05,std::atan2(-l.dy,-l.dx),nth}); nth++; }
    return all;
}
bool Zips(const char* id) { return !std::strcmp(id,Id); }
Waypoint At(int line,int side,double s,bool grip)
{
    const Line& l=Lines()[size_t(line)]; const auto& p=grip?l.cable[side]:l.path[side]; s=std::clamp(s,0.,l.length);
    size_t k=size_t(std::upper_bound(l.run.begin(),l.run.end(),s)-l.run.begin()); k=std::clamp<size_t>(k,1,p.size()-1)-1; const double f=std::clamp((s-l.run[k])/std::max(1.e-9,l.run[k+1]-l.run[k]),0.,1.);
    return {p[k].x+(p[k+1].x-p[k].x)*f,p[k].y+(p[k+1].y-p[k].y)*f,p[k].z+(p[k+1].z-p[k].z)*f};
}
Spot On(double x,double y,double z,const Spot& before)
{
    const auto lines=Lines(); const auto fits=[&](int i,Spot& out) {
        const Line& l=lines[size_t(i)]; for(int e:{0,1}) { const Waypoint &a=l.path[e].front(),&b=l.path[e].back(); const double dx=b.x-a.x,dy=b.y-a.y,far=std::hypot(dx,dy),s=((x-a.x)*dx+(y-a.y)*dy)/far; if(s<.35 || s>far+.4 || std::abs((x-a.x)*dy-(y-a.y)*dx)/far>.55) continue;
            const double run=std::min(1.,s/far)*l.length; const Waypoint w=At(i,e,run); if(std::abs(w.z-z)>1.) continue; out={i,e,run}; return true; }
        return false; };
    Spot found; if(before.line>=0 && fits(before.line,found)) return found;
    for(size_t i=0;i<lines.size();i++) if(fits(int(i),found)) return found;
    return {};
}
void Flights::Step(double dt,std::span<const hamlet::Hand> hands,std::vector<News>& out)
{
    const auto lines=Lines(); if(last.size()!=lines.size()) { last.assign(lines.size(),-99.); taken.assign(lines.size(),-99.); whose.assign(lines.size(),-1); }
    clock+=dt; many=int(std::min<size_t>(hands.size(),std::size(now)));
    for(int h=0;h<many;h++) {
        const auto& p=hands[size_t(h)]; was[h]=now[h]; const bool moves=std::hypot(p.vx,p.vy)>1.2;
        Spot s=p.foot && (moves || was[h].line>=0)?On(p.x,p.y,p.z,was[h]):Spot{};
        if(was[h].line<0 && s.line>=0 && s.s>30.) s={};                      // whoever turns up halfway flies by
        now[h]=s; const bool own=p.who==0;
        if(s.line>=0) taken[size_t(s.line)]=clock;
        if(s.line>=0 && was[h].line!=s.line) { out.push_back({What::Off,s.line,s.side,row[h],own}); left[h]=clock; }
        if(was[h].line>=0 && s.line!=was[h].line) {
            const size_t i=size_t(was[h].line); if(was[h].s<lines[i].length-12.) { row[h]=0; continue; }      // let go on the way
            row[h]++; out.push_back({What::In,int(i),was[h].side,row[h],own});
            bool race=false; for(int o=0;o<many;o++) race|=o!=h && now[o].line==int(i) && now[o].side!=was[h].side && std::abs(left[o]-left[h])<6.;
            if(race) out.push_back({What::First,int(i),was[h].side,row[h],own});
            else if(clock-last[i]<8. && whose[i]!=h && whose[i]>=0) out.push_back({What::Second,int(i),was[h].side,row[h],own});
            last[i]=clock; whose[i]=h; done[h]|=uint64_t(1)<<i;
            const auto town=[&](size_t k) { return Posts()[size_t(lines[k].to>=0?lines[k].to:lines[k].from)].town; }; bool every=true; for(size_t k=0;k<lines.size();k++) every=every && (town(k)!=town(i) || (done[h]>>k&1));
            if(every) { out.push_back({What::Round,int(i),was[h].side,row[h],own}); for(size_t k=0;k<lines.size();k++) if(town(k)==town(i)) done[h]&=~(uint64_t(1)<<k); }
        }
    }
}
double Flights::Bear(int line) const
{
    const Line& l=Lines()[size_t(line)]; const double v=l.speed*.62,ride=l.length/v,whole=ride+34.,at=std::fmod(clock+line*17.3,whole);
    if(at>ride || (size_t(line)<taken.size() && clock-taken[size_t(line)]<at+3.)) return -1.;      // since somebody hung there no new one has begun
    return at*v;
}
}
