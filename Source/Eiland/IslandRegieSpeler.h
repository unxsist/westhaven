#pragma once
// A child who plays along in whatever story there is: he goes to where the button would do something (Script::goal), and presses it. For the tests without
// the engine (Tests/Verrassing.cpp) and for the films (regiespeelt 1 in the act= of a line): never in the game itself.
#include "IslandSim.h"
#include "IslandRegieSpul.h"
#include <algorithm>
#include <cmath>
namespace island
{
struct RegieKid
{
    uint32_t dice=7u; double Luck(double lo,double hi) { dice=dice*1664525u+1013904223u; return lo+(hi-lo)*double(dice>>8)/16777216.; }
    double wait=0.,turns=0.; regie::V by; int pressed=0; bool sulks=false; double rode=0.,stands=0.,around=0.,side=1.;
    void Play(Game& g,Control& c,double dt,int who=0)
    {
        c=Control(); Regie& r=g.regie; const regie::Act* a=nullptr;
        for(int k=0;k<2*regie::Most && !(k>=regie::Most && a);k++) if(const auto* q=r.ActOf(k)) a=q;       // a story goes before a secret
        if(!a || sulks) return;
        const Pose& p0=g.fleet[Foot];
        wait-=dt; r.look=p0.yaw;
        // The gnome comes nearer only while nobody looks: a while with his back to him, and a quick look round.
        if(a->what==regie::Story::Gnome && a->phase==0) { const double to=std::atan2(a->y+a->v[1]-p0.y,a->x+a->v[0]-p0.x); c.viewYaw=r.look=to+(std::fmod(r.clock,3.6)<2.7?3.14159265:0.); return; }
        if(r.peeping) { rode+=dt; if(rode>12.) { c.use=true; rode=0.; } return; }
        if(r.Busy()) { rode+=dt; if(wait<=0. && (r.can.word==regie::Word::Throw || (r.can.word==regie::Word::Slide && rode>4.) || (r.can.word==regie::Word::Toot && Luck(0.,1.)<.02) || (a->what==regie::Story::Market && r.aboard>38.))) { c.use=true; wait=Luck(1.,3.); } return; }
        const Pose& p=g.fleet[Foot]; const regie::Script* s=regie::ScriptOf(a->what); regie::Goal to{0.,0.,1.3};
        if(s && s->goal && s->goal(g,r,*a,who,to)) { const double e=std::hypot(to.x-p.x,to.y-p.y); if(e>to.close) { c.go=1.; c.viewYaw=std::atan2(to.y-p.y,to.x-p.x); c.boost=e>12.;
            // Something stands in his way: he walks round it, as any child would.
            around=std::max(0.,around-dt); turns=std::max(0.,turns-dt); stands=around<=0. && std::abs(p.speed)<.3?stands+dt:0.;
            if(stands>.5) { stands=0.; if(turns<=0. && regie::Comes(g,p.x,p.y,to.x,to.y,std::max(1.,to.close*.8),&by) && std::hypot(by.x-p.x,by.y-p.y)>1.5) turns=9.; else { turns=0.; around=1.1; side=-side; } }
            if(turns>0. && std::hypot(by.x-p.x,by.y-p.y)<.8) turns=0.;
            if(turns>0. && around<=0.) c.viewYaw=std::atan2(by.y-p.y,by.x-p.x); if(around>0.) c.viewYaw+=1.35*side; } else c.viewYaw=p.yaw; }
        if(wait<=0. && r.can.word!=regie::Word::None) { c.use=true; pressed++; wait=a->what==regie::Story::Market?Luck(.6,1.6):Luck(.22,.5); }
    }
};
}
