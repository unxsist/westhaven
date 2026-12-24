#include "IslandHof.h"
#include "IslandCityPlan.h"
#include "IslandCityPlaces.h"
#include "IslandHamletSpel.h"
#include "IslandRail.h"
#include "IslandSim.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace island::hof
{
namespace
{
using hamlet::Toy;
#include "IslandHofVorm.inl"
constexpr double Turn=6.283185307179586;
constexpr double Steepest=1.5;                              // so much may the ground fall under one: its wall goes 2.6 m down, its steps 1.8
// How the ground lies within r of a place.
void Lie(double x,double y,double r,double& low,double& high)
{
    low=1.e9; high=-1.e9;
    for(double f:{0.,.4,.75,1.}) for(int k=0;k<20;k++) { const double z=wijk::Level(x+std::cos(k*Turn/20)*r*f,y+std::sin(k*Turn/20)*r*f); low=std::min(low,z); high=std::max(high,z); if(f==0.) break; }
}
bool Free(int town,double x,double y,double r)
{
    for(const wijk::Stek& s:wijk::Steden) if(s.room>0. && std::abs(x-s.x)<s.room+r && std::abs(y-s.y)<s.room+r) return false;
    const wijk::RacePlace& race=wijk::RaceStart(town); if(std::hypot(x-race.ring.x,y-race.ring.y)<r+7. || std::hypot(x-race.line.x,y-race.line.y)<r+17.) return false;
    const auto& line=RailLine(); for(size_t i=0;i<line.size();i++) if(std::abs(line[i].x-x)<r+9. && std::abs(line[i].y-y)<r+9. && std::hypot(line[i].x-x,line[i].y-y)<r+9.) return false;
    return true;
}
struct Site { double x,y,z,yaw,room,away; int town; };       // room: so large can one be here
std::vector<Garden> Find()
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
    std::vector<Garden> all; std::vector<int> what; int often[std::size(Kinds)]={};
    for(const Site& s:sites) {
        bool near=false; for(const Garden& g:all) near|=std::hypot(g.mx-s.x,g.my-s.y)<82.; if(near) continue;
        // The kind that lies furthest from its double, and of those the one that is there least often.
        int best=-1; double most=-1.;
        for(size_t k=0;k<std::size(Kinds);k++) {
            if(Kinds[k].r>s.room+.01) continue;
            double d=700.; for(size_t i=0;i<all.size();i++) if(what[i]==int(k)) d=std::min(d,std::hypot(all[i].mx-s.x,all[i].my-s.y));
            const double score=d-often[k]*60.+(Kinds[k].r>Smallest+.01 || s.room<Largest-.01?40.:0.); if(score>most) { most=score; best=int(k); }
        }
        if(best<0) continue;
        const Kind& kind=Kinds[best]; often[best]++; what.push_back(best);
        all.push_back({kind.model,s.x+std::cos(s.yaw)*kind.r,s.y+std::sin(s.yaw)*kind.r,s.z,s.yaw,kind.r,s.x,s.y,s.town});
    }
    return all;
}
}
std::span<const Garden> Gardens() { static const std::vector<Garden> all=Find(); return all; }
bool Taken(double x,double y,double more)
{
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
