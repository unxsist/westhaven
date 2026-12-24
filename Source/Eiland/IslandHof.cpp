#include "IslandHof.h"
#include "IslandCityPlan.h"
#include "IslandCityPlaces.h"
#include "IslandHamletSpel.h"
#include "IslandKabel.h"
#include "IslandRail.h"
#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <queue>

namespace island::hof
{
namespace
{
using hamlet::Toy;
#include "IslandHofVorm.inl"
constexpr double Turn=6.283185307179586;
constexpr double Steepest=1.5;                              // so much may the ground fall under one: its wall goes 2.6 m down, its steps 1.8
// How the ground lies within r of a place: as it is drawn. Beside a country road that climbs to a bridge the empty fields of a town come up with it, metres above wijk::Level.
void Lie(double x,double y,double r,double& low,double& high)
{
    low=1.e9; high=-1.e9;
    for(double f:{0.,.4,.75,1.}) for(int k=0;k<20;k++) { const double z=Terrain(x+std::cos(k*Turn/20)*r*f,y+std::sin(k*Turn/20)*r*f)-Ground; low=std::min(low,z); high=std::max(high,z); if(f==0.) break; }
}
bool Free(int town,double x,double y,double r)
{
    for(const wijk::Stek& s:wijk::Steden) if(s.room>0. && std::abs(x-s.x)<s.room+r && std::abs(y-s.y)<s.room+r) return false;
    const wijk::RacePlace& race=wijk::RaceStart(town); if(std::hypot(x-race.ring.x,y-race.ring.y)<r+7. || std::hypot(x-race.line.x,y-race.line.y)<r+17.) return false;
    const auto& line=RailLine(); for(size_t i=0;i<line.size();i++) if(std::abs(line[i].x-x)<r+9. && std::abs(line[i].y-y)<r+9. && std::hypot(line[i].x-x,line[i].y-y)<r+9.) return false;
    return true;
}
struct Site { double x,y,z,yaw,room,away; int town; };       // room: so large can one be here
std::vector<Site> Search()
{
    std::vector<Site> sites;
    for(int town:{int(wijk::NewTown),int(wijk::OldTown)}) {
        const wijk::Plan& plan=wijk::Of(town);
        for(const wijk::Opening& o:wijk::Openings(town)) {
            if(o.r<9.3) break;
            if(o.park) continue;
            // Which way is the street, and how near?
            double yaw=0.,away=1.e9; for(int k=0;k<32;k++) { const double a=k*Turn/32,d=wijk::Clear(plan,o.x+std::cos(a)*o.r*.8,o.y+std::sin(a)*o.r*.8,60.); if(d<away) { away=d; yaw=a; } }
            away=wijk::Clear(plan,o.x,o.y,60.); if(away>44.) continue;
            for(double want:{Largest,Smallest}) {
                if(o.r<want*1.05+.5) continue;
                // Not further from the street than it has to: he should see it when he drives past.
                bool found=false;
                for(double shift=std::clamp(away-want*1.05-3.,0.,o.r-want*1.05-.5);!found;shift=std::max(0.,shift-2.5)) {
                    const double x=o.x+std::cos(yaw)*shift,y=o.y+std::sin(yaw)*shift; double low,high; Lie(x,y,want*1.02,low,high);
                    if(high-low<Steepest && Free(town,x,y,want*1.05)) { sites.push_back({x,y,Ground+high+.14,yaw,want,wijk::Clear(plan,x,y,60.),town}); found=true; }
                    if(shift<=0.) break;
                }
                if(found) break;
            }
        }
    }
    // First those beside a street; between two of them always some room, so that every one stays a find.
    std::stable_sort(sites.begin(),sites.end(),[](const Site& a,const Site& b) { return a.away-a.room<b.away-b.room; });
    return sites;
}
// The shortest walk from the pavement to a garden: over ground that is not too steep, round the houses and the other gardens, one point every 1.2 m from the garden on.
// `gate`: its front looks that way and it has an opening on all four sides; without one it may begin anywhere round it. Empty: nobody gets there.
using Line=std::vector<Waypoint>;
Line Walk(int town,double x,double y,double r,const double* gate,const std::vector<Garden>& others)
{
    constexpr double C=1.2,Far=64.; constexpr int N=2*int(Far/C)+1; const wijk::Plan& plan=wijk::Of(town); const double x0=x-(N/2)*C,y0=y-(N/2)*C;
    std::vector<uint8_t> shut(size_t(N*N),0); std::vector<float> high(size_t(N*N),-1.e9f),cost(size_t(N*N),1.e9f); std::vector<int> from(size_t(N*N),-1);
    const auto fill=[&](double cx,double cy,double c,double s,double hu,double hv) { const double w=std::hypot(hu,hv);
        for(int j=std::max(0,int((cy-w-y0)/C));j<=std::min(N-1,int((cy+w-y0)/C)+1);j++) for(int i=std::max(0,int((cx-w-x0)/C));i<=std::min(N-1,int((cx+w-x0)/C)+1);i++) { const double dx=x0+i*C-cx,dy=y0+j*C-cy; if(std::abs(dx*c+dy*s)<hu && std::abs(dy*c-dx*s)<hv) shut[size_t(j*N+i)]=1; } };
    for(const wijk::Lot& l:wijk::Lots(town)) if(std::abs(l.x-x)<Far+60. && std::abs(l.y-y)<Far+60.) { const double c=std::cos(l.yaw),s=std::sin(l.yaw); fill(l.x-c*l.depth*.5,l.y-s*l.depth*.5,c,s,l.depth*.5+1.1,l.front*.5+1.1); }
    const auto round=[&](double cx,double cy,double far) { for(int j=std::max(0,int((cy-far-y0)/C));j<=std::min(N-1,int((cy+far-y0)/C)+1);j++) for(int i=std::max(0,int((cx-far-x0)/C));i<=std::min(N-1,int((cx+far-x0)/C)+1);i++) if(std::hypot(x0+i*C-cx,y0+j*C-cy)<far) shut[size_t(j*N+i)]=1; };
    for(const Garden& g:others) if(std::hypot(g.mx-x,g.my-y)>1.) round(g.mx,g.my,g.r*1.03+.6);
    round(x,y,r*1.03);
    const bool wet=wijk::Canalside(plan,x,y,Far)<Far-1.; const auto H=[&](int i,int j) -> double { float& h=high[size_t(j*N+i)]; if(h<-1.e8f) h=float(Terrain(x0+i*C,y0+j*C)); return h; };
    double low,lawn; Lie(x,y,r*1.02,low,lawn); lawn+=Ground+.14;                   // its steps go 1.8 m down
    using Step=std::pair<float,int>; std::priority_queue<Step,std::vector<Step>,std::greater<>> next;
    for(int k=0;k<48;k++) { const double a=(gate?*gate:0.)+k*Turn/48; if(gate && k%12) continue; const double far=r+(gate?2.2:1.5); if(gate && lawn-Terrain(x+std::cos(a)*far,y+std::sin(a)*far)>1.6) continue; const int i=int(std::lround((x+std::cos(a)*far-x0)/C)),j=int(std::lround((y+std::sin(a)*far-y0)/C)); const size_t at=size_t(j*N+i); if(shut[at]) continue; cost[at]=gate && k?5.f:0.f; next.push({cost[at],int(at)}); }
    int end=-1;
    while(!next.empty()) {
        const auto [d,at]=next.top(); next.pop(); if(d>cost[size_t(at)]) continue; const int i=at%N,j=at/N; if(i<2 || j<2 || i>N-3 || j>N-3) continue;
        const double px=x0+i*C,py=y0+j*C; if(wijk::Clear(plan,px,py,2.)<.35) { end=at; break; }
        if(wet && wijk::Canalside(plan,px,py,3.)<1.4) continue;
        const double h=H(i,j); if(std::hypot(H(i+1,j)-h,H(i,j+1)-h)/C>.55 && from[size_t(at)]>=0) continue;
        for(int b=-1;b<=1;b++) for(int a=-1;a<=1;a++) if(a || b) { const int to=(j+b)*N+i+a; if(shut[size_t(to)]) continue; const double len=C*std::hypot(a,b),rise=std::abs(H(i+a,j+b)-h)/len; if(rise>.5) continue;
            const float c=d+float(len*(1.+rise*rise*18.)); if(c<cost[size_t(to)] && c<110.f) { cost[size_t(to)]=c; from[size_t(to)]=at; next.push({c,to}); } }
    }
    Line l; for(int at=end;at>=0;at=from[size_t(at)]) l.push_back({x0+(at%N)*C,y0+(at/N)*C,0.}); std::reverse(l.begin(),l.end());
    for(int n=0;n<7;n++) for(size_t k=1;k+1<l.size();k++) { l[k].x=(l[k-1].x+l[k].x*2.+l[k+1].x)*.25; l[k].y=(l[k-1].y+l[k].y*2.+l[k+1].y)*.25; }
    return l;
}
struct Laid { std::vector<Garden> gardens; std::vector<Line> walks; };
Laid Find()
{
    const std::vector<Site> sites=Search();
    Laid out; std::vector<Garden>& all=out.gardens; std::vector<int> what; int often[std::size(Kinds)]={};
    // The giraffes with the zip lines stand where their cables are free (IslandKabel.h).
    for(const kabel::Post& p:kabel::Posts()) { all.push_back({p.mirror?"gevel/HofGiraf4":"gevel/HofGiraf3",p.x+std::cos(p.yaw)*kabel::Half,p.y+std::sin(p.yaw)*kabel::Half,p.z,p.yaw,kabel::Half,p.x,p.y,p.town}); what.push_back(-1); }
    const size_t tall=all.size(); for(size_t i=0;i<tall;i++) out.walks.push_back(Walk(all[i].town,all[i].mx,all[i].my,all[i].r,&all[i].yaw,all));
    for(const Site& s:sites) {
        bool near=false; for(size_t i=0;i<all.size();i++) near|=std::hypot(all[i].mx-s.x,all[i].my-s.y)<(i<tall?s.room+22.:82.); if(near) continue;
        for(const Line& l:out.walks) for(const Waypoint& w:l) near|=std::hypot(w.x-s.x,w.y-s.y)<s.room*1.05+1.4;
        if(near) continue;
        // The kind that lies furthest from its double, and of those the one that is there least often.
        int best=-1; double most=-1.;
        for(size_t k=0;k<std::size(Kinds);k++) {
            if(Kinds[k].r>s.room+.01 || !std::strncmp(Kinds[k].model,"gevel/HofGiraf",14)) continue;
            double d=700.; for(size_t i=0;i<all.size();i++) if(what[i]==int(k)) d=std::min(d,std::hypot(all[i].mx-s.x,all[i].my-s.y));
            const double score=d-often[k]*60.+(Kinds[k].r>Smallest+.01 || s.room<Largest-.01?40.:0.); if(score>most) { most=score; best=int(k); }
        }
        if(best<0) continue;
        // Only where he can walk to it from the pavement; and it looks to where he comes from.
        const Kind& kind=Kinds[best]; Line walk=Walk(s.town,s.x,s.y,kind.r,nullptr,all); if(walk.size()<3) continue;
        const double yaw=std::atan2(walk.front().y-s.y,walk.front().x-s.x); often[best]++; what.push_back(best); out.walks.push_back(std::move(walk));
        all.push_back({kind.model,s.x+std::cos(yaw)*kind.r,s.y+std::sin(yaw)*kind.r,s.z,yaw,kind.r,s.x,s.y,s.town});
    }
    return out;
}
const Laid& All() { static const Laid one=Find(); return one; }
}
std::vector<Garden> Places()
{
    std::vector<Garden> all; for(const Site& s:Search()) { bool near=false; for(const Garden& g:all) near|=std::hypot(g.mx-s.x,g.my-s.y)<45.; if(!near) all.push_back({"",s.x,s.y,s.z,s.yaw,s.room,s.x,s.y,s.town}); }
    return all;
}
std::span<const Garden> Gardens() { return All().gardens; }
bool Reached(int town,double x,double y,double r,const double* yaw) { return Walk(town,x,y,r,yaw,{}).size()>2; }
namespace
{
std::vector<Way> Lay()
{
    std::vector<Way> all; const Laid& laid=All(); constexpr double Step=.80;
    for(size_t i=0;i<laid.gardens.size();i++) {
        const Garden& g=laid.gardens[i]; const Line& l=laid.walks[i]; if(l.size()<3) continue; const wijk::Plan& plan=wijk::Of(g.town); Way w; w.garden=int(i);
        double left=.1,lamp=2.6; int nth=0;
        for(size_t k=1;k<l.size();k++) {
            const double len=std::hypot(l[k].x-l[k-1].x,l[k].y-l[k-1].y); if(len<.01) continue; const double ux=(l[k].x-l[k-1].x)/len,uy=(l[k].y-l[k-1].y)/len,head=std::atan2(uy,ux);
            for(;left<len;left+=Step) {
                const double x=l[k-1].x+ux*left,y=l[k-1].y+uy*left; const uint32_t h=uint32_t(int(std::lround(x*8.)))*73856093U ^ uint32_t(int(std::lround(y*8.)))*19349663U;
                const auto dice=[&](int n) { uint32_t q=h ^ uint32_t(n)*83492791U; q^=q>>15; q*=2246822519U; q^=q>>13; return double(q%1000U)/1000.; };
                const double off=(dice(1)-.5)*.28,sx=x-uy*off,sy=y+ux*off,sz=Terrain(sx,sy); lamp-=Step;
                if(wijk::Clear(plan,sx,sy,3.)<.30) continue;
                w.stones.push_back({sx,sy,sz,head+(dice(2)-.5)*1.4,.86+.30*dice(3),Terrain(sx+.5,sy)-Terrain(sx-.5,sy),Terrain(sx,sy+.5)-Terrain(sx,sy-.5),0});
                if(lamp<0.) { const double q=nth++%2?1.3:-1.3,lx=x-uy*q,ly=y+ux*q; if(wijk::Clear(plan,lx,ly,3.)>.6) { bool free=true; for(const Garden& o:laid.gardens) free&=std::hypot(o.mx-lx,o.my-ly)>o.r*1.03+.5;
                    for(const wijk::Lot& b:wijk::Lots(g.town)) if(free && std::abs(b.x-lx)<60. && std::abs(b.y-ly)<60.) { const double c=std::cos(b.yaw),s=std::sin(b.yaw),dx=lx-b.x,dy=ly-b.y,v=-(dx*c+dy*s),u=-dx*s+dy*c; free=std::max(std::abs(u)-b.front*.5,std::max(-v,v-b.depth))>.4; }
                    if(free) { w.lamps.push_back({lx,ly,Terrain(lx,ly),head,4}); lamp=7.2; } } }
            }
            left-=len;
        }
        std::erase_if(w.lamps,[&](const hamlet::Lamp& q) { for(const auto& t:w.stones) if(std::hypot(t.x-q.x,t.y-q.y)<.85) return true; return false; });
        if(w.stones.size()) all.push_back(std::move(w));
    }
    return all;
}
}
const std::vector<Way>& Ways() { static const std::vector<Way> all=Lay(); return all; }
bool Taken(double x,double y,double more)
{
    const double by=.9+std::min(more,2.); for(const Way& w:Ways()) { const auto& a=w.stones.front(); if(std::abs(a.x-x)>62. || std::abs(a.y-y)>62.) continue; for(const auto& s:w.stones) if(std::hypot(s.x-x,s.y-y)<by) return true; }
    for(const Garden& g:Gardens()) { const double far=g.r*1.05+more; if(std::abs(g.mx-x)<far && std::abs(g.my-y)<far && std::hypot(g.mx-x,g.my-y)<far) return true; }
    return false;
}
void Toys(std::vector<hamlet::Play>& out,int group)
{
    for(const Garden& g:Gardens()) {
        const double c=std::cos(g.yaw),n=std::sin(g.yaw); bool any=false;
        for(const Thing& t:Things) if(!std::strcmp(t.model,g.model)) { out.push_back({t.kind,g.x+n*t.x+c*t.y,g.y-c*t.x+n*t.y,g.z+t.z,g.yaw+t.turn,t.size,t.note,group}); any=true; }
        group+=any;
    }
}
std::vector<Visitor> Visitors()
{
    std::vector<Visitor> all;
    for(const Garden& g:Gardens()) {
        const double c=std::cos(g.yaw),n=std::sin(g.yaw);
        for(const Body& b:People) if(!std::strcmp(b.model,g.model)) all.push_back({b.child,g.x+n*b.x+c*b.y,g.y-c*b.x+n*b.y,g.z+b.z,g.yaw+b.turn,b.does});
    }
    return all;
}
std::span<const Mouth> Mouths()
{
    static const std::vector<Mouth> all=[] { std::vector<Mouth> put; const auto gardens=Gardens();
        for(size_t i=0;i<gardens.size();i++) { const Garden& g=gardens[i]; const double c=std::cos(g.yaw),n=std::sin(g.yaw);
            for(const Blow& b:Blows) if(!std::strcmp(b.model,g.model)) put.push_back({int(i),b.act,g.x+n*b.x+c*b.y,g.y-c*b.x+n*b.y,g.z+b.z,n*b.dx+c*b.dy,-c*b.dx+n*b.dy,b.dz}); }
        return put; }();
    return all;
}
std::span<const Slide> Slides()
{
    static const std::vector<Slide> all=[] { std::vector<Slide> put;
        for(const Garden& g:Gardens()) { const double c=std::cos(g.yaw),n=std::sin(g.yaw); Slide s{0.,0.,-1.e9,0.,0.,-1.e9};
            for(const Chute& b:Chutes) if(!std::strcmp(b.model,g.model)) s={g.x+n*b.tx+c*b.ty,g.y-c*b.tx+n*b.ty,g.z+b.tz,g.x+n*b.ex+c*b.ey,g.y-c*b.ex+n*b.ey,g.z+b.ez};
            put.push_back(s); }
        return put; }();
    return all;
}
Wonders::Wonders():each(Gardens().size())
{
    for(size_t i=0;i<each.size();i++) { each[i].self=6.+double(i*7%23); for(double& t:each[i].top) t=-99.; }
}
void Wonders::Blow(int garden,Why why,double strong,double lasts,bool own,std::vector<Reply>& out)
{
    One& e=each[size_t(garden)]; if(strong>=e.blow || e.left<.6) { e.blow=strong; e.left=std::max(e.left,lasts); }
    e.self=now+24.+double((garden*11+int(now))%19); out.push_back({garden,why,strong,own,e.times});
}
void Wonders::Step(double dt,std::span<const hamlet::Hand> hands,std::vector<Reply>& out)
{
    now+=dt; const auto gardens=Gardens(); const auto slides=Slides();
    for(size_t i=0;i<each.size();i++) {
        One& e=each[i]; if(e.left>0.) { e.left-=dt; if(e.left<=0.) e.blow=0.; }
        double least=1.e9; for(const hamlet::Hand& h:hands) least=std::min(least,std::max(std::abs(h.x-gardens[i].mx),std::abs(h.y-gardens[i].my)));
        if(least>70.) { e.self=std::max(e.self,now+2.+double(i%5)); continue; }
        const Slide& s=slides[i];
        for(const hamlet::Hand& h:hands) {
            if(!h.foot || h.who<0 || h.who>8 || s.tz<-1.e8) continue;
            double& top=e.top[h.who];
            if(std::hypot(h.x-s.tx,h.y-s.ty)<1.5 && std::abs(h.z-s.tz)<1.1) {
                if(now-e.greeted>25. && now-e.down>9.) { e.greeted=now; Blow(int(i),Why::Top,.45,1.1,h.who==0,out); }
                top=now;
            }
            else if(now-top<14. && std::hypot(h.x-s.ex,h.y-s.ey)<1.7 && std::abs(h.z-s.ez)<1.3) {
                top=-99.; e.times++; const bool both=now-e.down<7. && e.by!=h.who; e.down=now; e.by=h.who;
                if(both) Blow(int(i),Why::Both,1.6,5.,true,out); else if(e.times%3==0) Blow(int(i),Why::Third,1.35,4.2,h.who==0,out); else Blow(int(i),Why::Down,1.,2.8,h.who==0,out);
            }
        }
        if(now>e.self) Blow(int(i),Why::Self,.35,1.3,false,out);
    }
}
}
