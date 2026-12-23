#pragma once
// Seven balls for the gate of the meadow, one for each toy. Whoever plays a toy until something funny happens gets its ball; with all seven there is a party on
// the meadow, and then the gate is empty again. It is one gate for everybody: what a friend gets hangs with the others as well, also when they play something
// else, so two of them fill it together and have the party at the same moment. Nobody can lose any.
#include "IslandSpelWeide.h"
#include <array>
#include <cstdint>

namespace island
{
struct SpelLampen
{
    static constexpr int All=(1<<Weide::Toys)-2;      // toys 1 to 7
    static constexpr double Party=13.;                // seconds
    static constexpr Spel::Deel Ballen=Spel::Band;    // its part of the message
    int on=0,lit=0,last=0,feasts=0; double since=99.,feast=99.;      // which balls hang there; how many there came, and the last one; parties; seconds since the last ball and since the party began

    bool Has(int t) const { return on>>t&1; }
    int Many() const { int n=0; for(int t=1;t<Weide::Toys;t++) n+=Has(t); return n; }
    bool Feasts() const { return feast<Party; }
    void Step(const Weide& m,double dt)
    {
        since+=dt; const bool was=Feasts(); feast+=dt; if(was && !Feasts()) on=0;
        const int t=m.me.on; if(t!=toy || !m.board.going) hops=m.board.n;      // the board goes on counting from whoever was on it before: only these jumps are his
        const int d=t?Done(m,t):0; if(t!=toy) { toy=t; seen=d; return; }
        if(t && d>seen) Gets(1<<t);
        seen=d;
    }
    void Gets(int balls)
    {
        const int fresh=balls&All&~on; if(!fresh || Feasts()) return;
        for(int t=1;t<Weide::Toys;t++) if(fresh>>t&1) { last=t; lit++; }
        on|=fresh; since=0.; if(on==All) { feasts++; feast=-1.2; }             // a moment later, so that the seventh ball is seen
    }

    // What hangs there, twice a second and at once when there is a new one. The full gate only in the first moments of the party: whoever comes later has the
    // next one with them, and a party never starts another.
    void Tells(Spel& s,double clock)
    {
        const int says=!Feasts()?on:feast<1.5?All:0; if(says==said && (!says || !s.Due(Ballen,clock,.5))) return;
        said=says; Bag b; b.Byte(uint32_t(says)>>1); s.Say(Ballen,b);
    }
    void Hears(const Words& w,const Spel& s)
    {
        for(int who=0;who<Spel::Friends;who++) {
            if(who==w.me || !w.There(who)) continue;
            const auto* h=s.Last(who,Ballen,w.clock,1.2); double& was=heard[size_t(who)]; if(!h || h->at==was) continue;
            was=h->at; Unbag b(h->bytes); const int his=int(b.Byte())<<1; if(b.End()) Gets(his);
        }
    }

    // A number that goes up at the moment that is worth it.
    int Done(const Weide& m,int t) const
    {
        switch(t) {
        case Weide::Reus: return m.lanes[0].phase==Weide::Lane::Shows?1:0;
        case Weide::Baan: return m.lanes[1].phase==Weide::Lane::Shows || m.lanes[2].phase==Weide::Lane::Shows?1:0;
        case Weide::Wip: return m.board.n-hops>=8?1:0;                         // when something hopped from head to head
        case Weide::Plons: return m.tub.dunks;
        case Weide::Trek: return m.rope.phase==Weide::Rope::Mud?1:0;
        case Weide::Zwaai: return m.swing.leaps;
        case Weide::Koe: return m.cow.phase==Weide::Cow::Falls?1:0;
        default: return 0;
        }
    }
private:
    int toy=0,seen=0,hops=0,said=0; std::array<double,size_t(Spel::Friends)> heard{};
};
}
