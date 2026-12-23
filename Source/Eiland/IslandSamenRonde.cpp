#include "IslandSamenRonde.h"
#include <algorithm>
#include <cmath>

namespace island
{
namespace samen
{
namespace ronde
{
int32_t Since(uint32_t a,uint32_t b) { return int32_t(a-b); }
}
using ronde::Since;

double Referee::Lasts(Fun sort,Phase phase)
{
    //                                         asks  ready plays over
    static const double all[int(Fun::Count)][4]={{0.,0.,0.,0.},{16.,4.5,100.,9.},{16.,14.,170.,9.},{16.,6.,260.,10.},{16.,5.,200.,10.},{16.,7.,100.,10.}};
    return all[int(sort)][int(phase)];
}

void Referee::Enter(Phase phase,uint32_t now)
{
    round.phase=phase; round.from=now; round.till=now+uint32_t(Lasts(round.sort,phase)*1000.);
    if(phase==Phase::Ready) round.done=0;
    calm=now; shot.fill(now-1000u);
}

int Referee::Next(int after) const
{
    for(int i=1;i<=8;i++) if(const int k=(after+i)%8; round.in>>k&1u) return k;
    return after;
}

bool Referee::Ask(int slot,int sort,int what,double x,double y,double z,uint32_t now,int present)
{
    if(slot<0 || slot>7 || sort<=0 || sort>=int(Fun::Count) || !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) return false;
    // One at a time. After it is over a new one may begin at once, and so may one that he asked for himself and nobody has answered.
    const bool own=round.phase==Phase::Asks && round.lead==slot && !(round.in&~(1u<<slot));
    if(round.id && round.phase!=Phase::Over && !own) return false;
    round=Round(); round.id=last=uint8_t(last%250u+1u); round.sort=Fun(sort); round.what=uint8_t(std::clamp(what,0,255));
    round.x=x; round.y=y; round.z=z; round.lead=uint8_t(slot); round.in=round.said=uint8_t(1u<<slot);
    Enter(Phase::Asks,now); Tick(now,present);
    return true;
}

void Referee::Says(int slot,int id,bool yes,uint32_t now,int present)
{
    if(!round.id || id!=round.id || slot<0 || slot>7) return;
    round.said|=uint8_t(1u<<slot);
    // Whoever comes later can still join where that is no trouble.
    const bool late=round.phase==Phase::Asks || (round.phase!=Phase::Over && (round.sort==Fun::Tag || round.sort==Fun::Ball || round.sort==Fun::Fight)) || (round.phase==Phase::Ready && round.sort==Fun::Dash);
    if(yes) { if(late) round.in|=uint8_t(1u<<slot); } else Gone(slot,now);
    Tick(now,present);
}

void Referee::Gone(int slot,uint32_t now)
{
    if(!round.id || slot<0 || slot>7) return;
    const bool was=round.in>>slot&1u;
    round.in&=uint8_t(~(1u<<slot)); round.done&=uint8_t(~(1u<<slot));
    if(!was) return;
    if(round.phase==Phase::Asks) { if(round.lead==slot) round.id=0; return; }       // he takes it back
    if(round.phase==Phase::Over) return;
    if(round.Count()<2) { Enter(Phase::Over,now); return; }
    if(round.lead==slot && round.sort!=Fun::Fight) {
        round.lead=uint8_t(Next(slot));
        if(round.sort==Fun::Hide) Enter(Phase::Ready,now); else calm=now+Breath;
    }
}

void Referee::Point(int slot,int id,int what,int who,uint32_t now)
{
    if(!round.Has(slot) || id!=round.id || round.phase!=Phase::Plays || what!=1) return;
    const auto more=[&](int k) { if(round.points[size_t(k)]<99) round.points[size_t(k)]++; };
    switch(round.sort) {
    case Fun::Tag:
        // Only whoever is it can tag, only somebody who joins, and not at once back.
        if(slot!=round.lead || !round.Has(who) || who==slot || Since(now,calm)<0) return;
        more(slot); round.lead=uint8_t(who); calm=now+Breath;
        break;
    case Fun::Hide:
        if(slot!=round.lead || !round.Has(who) || who==slot || (round.done>>who&1u)) return;
        more(slot); round.done|=uint8_t(1u<<who);
        // All of them: a moment to laugh, and then it is the turn of the next one.
        if(const int hiders=round.in&~(1<<round.lead); (round.done&hiders)==hiders && Since(round.till,now)>3500) round.till=now+3500u;
        break;
    case Fun::Dash: {
        if(round.done>>slot&1u) return;
        int before=0; for(int i=0;i<8;i++) before+=round.done>>i&1u;
        round.done|=uint8_t(1u<<slot); round.points[size_t(slot)]=uint8_t(before+1);
        if(!before) round.till=Since(round.till,now)>40000?now+40000u:round.till;                 // the others get the time to arrive as well
        break; }
    case Fun::Ball: more(slot); break;
    case Fun::Fight:
        // Whoever throws says so. Not faster than an arm can.
        if(!round.Has(who) || who==slot || Since(now,shot[size_t(slot)])<150) return;
        shot[size_t(slot)]=now; more(slot); round.lead=uint8_t(who); round.turn=uint8_t(round.turn+1u);
        break;
    default: break;
    }
}

void Referee::Tick(uint32_t now,int present)
{
    if(!round.id) return;
    const int here=round.in&present;
    if(here!=round.in) for(int i=0;i<8;i++) if((round.in&~present)>>i&1) { Gone(i,now); if(!round.id) return; }
    const bool due=Since(now,round.till)>=0;
    switch(round.phase) {
    case Phase::Asks:
        // As soon as everybody has answered, or when the time is up with whoever wants to.
        if((round.said&present)==present || due) {
            if(round.Count()<2) { if(due || round.said==present) round.id=0; return; }
            if(round.sort==Fun::Hide) round.lead=uint8_t(Next(round.lead));                           // whoever asks hides first
            Enter(Phase::Ready,now);
        }
        break;
    case Phase::Ready: if(due) Enter(Phase::Plays,now); break;
    case Phase::Plays:
        if(round.sort==Fun::Hide) {
            if(!due) break;
            // Everybody seeks once.
            if(++round.turn<round.Count()) { round.lead=uint8_t(Next(round.lead)); Enter(Phase::Ready,now); } else Enter(Phase::Over,now);
        } else if(round.sort==Fun::Dash) { if(due || (round.done&round.in)==round.in) Enter(Phase::Over,now); }
        else if(due) Enter(Phase::Over,now);
        break;
    case Phase::Over: if(due) round=Round(); break;
    default: break;
    }
}
}
}
