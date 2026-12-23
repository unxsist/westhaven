// What hangs over the streets of the towns (IslandLines): enough of it, never in the way of a bus, a train or a flyover, never two through each other; and
// whoever lands on it is thrown up, whoever flies through it takes the wash along, and all of it comes to rest. Exit code 1 when not.
#include "IslandLines.h"
#include "IslandCityPlan.h"
#include "IslandRail.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#define TCHAR char
#define TEXT(x) x
#include "IslandGevelVorm.inl"
using namespace island;
int main()
{
    int bad=0; const auto need=[&](bool ok,const char* what) { if(!ok) { std::printf("  FAIL %s\n",what); bad++; } };
    for(int town=0;town<2;town++) {
        std::vector<lines::Front> fronts;
        for(const wijk::Lot& l:wijk::Lots(town)) {
            if(l.kind==wijk::Build::Gate || l.kind==wijk::Build::Mark) continue;
            double top=l.kind==wijk::Build::Row?4.2+3.1*l.storeys:l.kind==wijk::Build::Tower?40.:8.;
            if(!std::strncmp(l.name,"gevel/",6)) for(const auto& s:gevel::Shapes) if(!std::strcmp(s.Id,l.name+6)) { top=0.; for(int k=0;k<s.NumBoxes;k++) { const auto& b=s.Boxes[k]; if(!b.bDeck && b.Low<=0.f && b.X0<-.2f*s.Front && b.X1>.2f*s.Front && b.Y0<-1.f && b.Y1>-1.2f) top=std::max(top,double(b.Top)); } }
            fronts.push_back({l.x,l.y,l.z,l.yaw,l.front*.5,l.z+top,town==wijk::OldTown});
        }
        const auto clear=[&](double x,double y,double z) { double s,side,rz; (void)z; if(RailNear(x,y,7.,s,side,rz)) return false; for(const auto& f:wijk::Of(town).overs) if(std::hypot(f.x-x,f.y-y)<30.) return false; return true; };
        const auto all=lines::Hang(fronts,clear);
        int kinds[lines::Kinds]{}; double low=1e9,longest=0.; for(const auto& l:all) { kinds[l.kind]++; low=std::min(low,l.z-wijk::Level(l.x,l.y)); longest=std::max(longest,l.span); }
        std::printf("%s: %zu fronts, %zu lines (wash %d %d %d, pennants %d, paper %d, lampions %d, bulbs %d), lowest %.1f m above the street, longest %.1f m\n",town==wijk::OldTown?"old city":"new city",fronts.size(),all.size(),kinds[0],kinds[1],kinds[2],kinds[3],kinds[4],kinds[5],kinds[6],low,longest);
        need(low>5.4,"a line hangs too low over the street");
        for(size_t i=0;i<all.size();i++) for(size_t j=0;j<i;j++) need(std::hypot(all[i].x-all[j].x,all[i].y-all[j].y)>5.,"two lines through each other");
        if(town==wijk::OldTown) need(all.size()>40,"hardly any lines in the old city");
    }
    // One line, and what he does with it.
    lines::Ropes r; r.Set({{0.,0.,8.,0.,8.,lines::Wash1},{0.,20.,8.,.4,10.,lines::Lampions}});
    std::vector<lines::Event> out; double z=12.,vz=0.,best=0.; int bounces=0,flown=0; double launch=0.;
    for(double t=0.;t<14.;t+=1./60.) {                             // he falls on the middle again and again
        const double was=z; vz-=16./60.; z+=vz/60.; if(z<0.) { z=0.; vz=0.; }
        out.clear(); r.Step(1./60.,{{.3,0.,z,.3,0.,was,vz,.4,true,0}},out,launch);
        if(launch>0.) { vz=launch; bounces++; } for(const auto& e:out) flown+=e.what==lines::Does::Fly;
        if(bounces) best=std::max(best,z);
    }
    std::printf("on the line: %d times up, highest %.1f m over the street, the wash flew away %d times\n",bounces,best,flown);
    need(bounces>=5,"the line does not throw him up"); need(best<13.,"the line throws him over the roofs"); need(flown==1,"the wash flies away once, not every time");
    r.Set(r.lines); out.clear(); for(double x=-20.;x<8.;x+=.4) r.Step(1./60.,{{1.,x,7.6,1.,x-.4,7.6,0.,1.6,false,0}},out,launch);
    int fly=0,brush=0; for(const auto& e:out) { fly+=e.what==lines::Does::Fly; brush+=e.what==lines::Does::Brush; }
    need(fly==1 && brush==0,"through the wash: it goes along, once");
    for(int k=0;k<60*8;k++) r.Step(1./60.,{},out,launch);
    need(!r.Awake(0) && !r.Awake(1),"it does not come to rest");
    std::printf(bad?"NOT YET: %d\n":"LINES OK\n",bad); return bad?1:0;
}
