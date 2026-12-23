// Pulling the rope over the pool of mud. See IslandSpelWeide.h. Whoever is behind gets help, one after the other: a child, a dog, a sheep.
// And whoever wins goes into the mud as well: the rope is made of rubber. One of them reckons it (the lowest number there); how often
// somebody pulls goes along with his place, and his own heave moves his own arms at once.
#include "IslandSim.h"
#include "IslandSpelSport.h"
#include <algorithm>
#include <cmath>

namespace island
{
double Weide::Lasts(Rope::Phase p,int ends) { return p==Rope::Counts?2.2:p==Rope::Mud?ends==2?5.2:5.6:p==Rope::Washes?2.8:1.e9; }

void Weide::Trekt(Control& c,double dt)
{
    auto& r=rope; const double s=now-r.since;
    if(me.on==Trek) { if(c.jump && (r.phase==Rope::Pulls || r.phase==Rope::Counts)) { me.taps++; r.heaves++; me.c=1.; } me.c=std::max(0.,me.c-dt*4.); me.holds=me.c>.4; }
    if(Boss(Trek)==Nobody) { if(r.phase!=Rope::Waits && s>40.) { r.phase=Rope::Waits; r.since=now; r.at=r.v=0.; } else if(r.phase>=Rope::Mud && s>Lasts(r.phase,r.ends)) { r.phase=r.phase==Rope::Mud?Rope::Washes:Rope::Waits; r.since=now; r.at=0.; } else if(r.phase==Rope::Pulls || r.phase==Rope::Counts) { r.phase=Rope::Waits; r.since=now; r.at=0.; } return; }
    const auto next=[&](Rope::Phase p) { r.phase=p; r.since=now; r.n++; urgent[Trek]=true; };
    if(!Mine(Trek)) {
        // In between it goes on as it went. Has he gone who reckons it, then the next one takes it from here.
        if(r.phase==Rope::Pulls) r.at=std::clamp(r.at+r.v*dt,-3.,3.);
        return;
    }
    for(int p=0;p<2;p++) { const int who=Who(Trek,p); const Kid* k=Of(who); const int taps=k?k->taps&255:0; int n=k?(taps-r.seen[p])&255:0; r.seen[p]=taps; if(n>12) n=0;
        if(who==Town && r.phase==Rope::Pulls) r.drive[p]=std::min(1.3,.62+.22*std::sin(now*1.3)+.12*(p?-r.at:r.at)); else r.drive[p]=std::min(1.5,r.drive[p]*std::exp(-dt*1.5)+n*.23); }
    switch(r.phase) {
    case Rope::Waits: r.at-=r.at*std::min(1.,dt*4.); r.v=0.; r.help[0]=r.help[1]=0; if(Both(Trek) && s>.9) next(Rope::Counts); break;
    case Rope::Counts: if(!Both(Trek)) next(Rope::Waits); else if(s>Lasts(Rope::Counts,0)) { next(Rope::Pulls); r.nextHelp=now+3.5; } break;
    case Rope::Pulls: {
        if(!Both(Trek)) { next(Rope::Waits); break; }
        const double pull=(r.drive[1]+.34*r.help[1])-(r.drive[0]+.34*r.help[0]); const double sways=.60*std::sin((s+1.)*1.15+r.n)+.35*std::sin((s+1.)*2.6+r.n*2.);      // as strong as each other? Then it goes to and fro all the more
        r.v+=(pull*.95+sways-r.v)*(1.-std::exp(-dt*3.)); r.at=std::clamp(r.at+r.v*dt,-3.,3.);
        if(now>r.nextHelp) { const int weak=r.at>.35?0:r.at<-.35?1:-1; r.nextHelp=now+(weak<0?1.5:3.6); if(weak>=0 && r.help[weak]<HelpMost) { r.help[weak]++; urgent[Trek]=true; } }
        if(std::abs(r.at)>=TrekEdge || s>17.) { r.ends=std::abs(r.at)>=TrekEdge?r.at>0.?0:1:2; next(Rope::Mud); r.v=0.; wins++; me.joy=2.5; }
        break; }
    case Rope::Mud: if(s>Lasts(Rope::Mud,r.ends)) next(Rope::Washes); break;
    case Rope::Washes: if(s>1.4) r.at=0.; if(s>Lasts(Rope::Washes,0)) { next(Rope::Waits); r.help[0]=r.help[1]=0; } break;
    }
}
}
