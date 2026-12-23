// The board that throws them up: one lands on the high end, and off goes the other. See IslandSpelWeide.h.
// A flight is one number and a moment, so both screens show the same one. Whoever lands decides how hard, on his own screen: the space bar
// just before the ground makes it a stamp. Until that word has come over the line the other flies as he would have without it, and then it
// is set right so softly that nobody sees it: at that moment he has only just left the ground.
#include "IslandSim.h"
#include "IslandSpelSport.h"
#include <algorithm>
#include <cmath>

namespace island
{
double Weide::Airtime(double v) { return (v+std::sqrt(std::max(0.,v*v-2.*WipG*(WipHigh-WipLow))))/WipG; }
double Weide::Height(double t) const
{
    if(!board.going || t<board.t0) return WipLow;
    const double s=t-board.t0,all=Airtime(board.v); if(s>=all) return WipHigh;
    return std::max(WipLow,WipLow+board.v*s-.5*WipG*s*s+board.slip);
}
// Who was there first stands on the low end, and goes up first. On both screens the same one.
int Weide::First() const
{
    const Kid* a=Of(Who(Wip,0)); const Kid* b=Of(Who(Wip,1)); return !a?1:!b?0:std::abs(a->since-b->since)<.3?0:a->since<b->since?0:1;
}
double Weide::Tilt() const
{
    if(!board.going) { const int a=Who(Wip,0),b=Who(Wip,1); if(a==Nobody || b==Nobody) return b==Nobody?-1.:1.; return First()?1.:-1.; }
    // It tips over the moment somebody comes down on it.
    const double k=std::clamp((now-board.t0)/.11,0.,1.),down=board.flyer?1.:-1.; return down*(1.-2.*k);
}

void Weide::Jumps(int who,double t,double v,bool guess)
{
    board.n++; board.flyer=who; board.t0=t; board.v=std::clamp(v,4.9,WipMost); board.guess=guess; board.slip=0.; board.from=t; if(!guess) urgent[Wip]=true;
    if(board.v>11.4 && !guess) { board.top++; if(board.top%3==1) { wins++; if(me.on==Wip) me.joy=2.; } }
}

void Weide::Wipt(Control& c,double dt)
{
    board.slip*=std::exp(-dt*9.);
    if(me.on==Wip) {
        if(c.jump) { board.pressed=now; me.taps++; }
        const bool flies=board.going && board.flyer==Place(me) && now>=board.t0; const double left_=board.t0+Airtime(board.v)-now;
        // Up there every key is a trick: head over heels forwards, backwards, or round and round. It is always done before he comes down.
        if(!flies) { me.a=me.b=0.; me.c=0.; } else if(me.a==0. && left_>.55) { const int kind=c.steer>.5?3:c.steer<-.5?4:c.go>.5?1:c.go<-.5 || c.brake>.5?2:0; if(kind) { me.a=kind; me.b=0.; me.c=std::min(left_-.18,.6+.2*std::floor(left_)); me.joy=std::max(me.joy,.8); } }
        if(me.a>0.) { me.b=std::min(1.,me.b+dt/std::max(.2,me.c)); if(me.b>=1. && left_>.75) { me.a=0.; me.b=0.; } }
        me.holds=c.up>.5;
    }
    if(!board.going) {
        if(!Mine(Wip) || !Both(Wip)) { board.from=now; return; }
        // Who was there first stands on the low end; the other one hops on the high one.
        if(now-board.from<.7) return;
        board.going=true; Jumps(First(),now+.9,6.2,false); return;
    }
    for(int more=0;more<4 && board.going;more++) {
        const double lands=board.t0+Airtime(board.v); if(now<lands) return;
        const int lander=board.flyer,who=Who(Wip,lander);
        if(!Both(Wip)) { if(me.on==Wip || Boss(Wip)==Nobody) { board.going=false; board.n++; board.from=now; board.guess=false; urgent[Wip]=true; } else if(now>lands+1.5) board.going=false; return; }
        // His father weighs more: when he comes down the boy flies far higher, and when the boy comes down father gets only half as high.
        const bool his=Big(who),up=Big(Who(Wip,1-lander)); const double weighs=his==up?1.:his?1.30:.74;
        if(who==Self || (who==Town && Mine(Wip))) {
            double well=0.; if(who==Self) { const double early=lands-board.pressed; if(early>-.02 && early<.5) well=early<.14?1.:1.-.7*(early-.14)/.36; }
            else { const uint32_t d=uint32_t(board.n)*2654435761u>>16; well=d%5u?.55+.4*double(d%7u)/7.:0.; }       // the child of the town is good at it, but not always
            if(well>0.) { board.good++; if(well>.95) board.perfect++; }
            Jumps(1-lander,lands,(board.v*.955+(well>0.?.45+1.15*well:-.55))*weighs,false);
        } else Jumps(1-lander,lands,(board.v*.96+.2)*weighs,true);
    }
}
}
