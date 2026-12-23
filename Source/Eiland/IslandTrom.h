#pragma once

// The big drum of the supporters, beside the pitch before the south stand. Every blow is a boom and the stand jumps with it; when he stops for a moment,
// thousands of people clap back exactly what he drummed. When he goes on without stopping they clap along with him. Every answer is bigger than the
// one before: first the hands, then a shout and everybody up, then the wave goes round with paper and fireworks, and it begins anew.
// There is no wrong rhythm and nothing that ends when he walks away.
//
// No engine types, nothing of Game. Seconds.
#include <algorithm>
#include <array>
#include <cmath>

namespace island
{
class Trom
{
public:
    enum class Says : unsigned char { Boom, Clap, Hoe, Wave };      // a blow; all hands at once; the shout after an answer; and the great one
    struct Word { Says what; int size; };           // size: how many answers there were already, or which hand of the answer it is
    std::array<Word,16> words{}; int said=0;        // counts on; whoever shows this reads what is new

    double since=99.;                               // since the last blow
    double heat=0.;                                 // 0 to 1: how much they are in it
    int answers=0;                                  // since the last wave

    void Hit()
    {
        if(since<Least) return;                      // two fingers at once is one blow
        if(echo>=0 || since>=Pause()) { count=0; echo=-1; }                       // he begins something new: they listen again
        if(count==Most) { const double off=at[1]; for(int i=1;i<count;i++) at[size_t(i-1)]=at[size_t(i)]-off; --count; clock-=off; }      // he goes on and on: the oldest is forgotten
        if(!count) { clock=0.; row=0; }
        if(count) { const double gap=clock-at[size_t(count-1)]; beat=row>1?beat+(gap-beat)*.5:gap; }
        at[size_t(count++)]=clock; ++row; ++met; since=0.; heat=std::min(1.,heat+.10); Say(Says::Boom,row);
        if(row>=Along) Say(Says::Clap,row);          // they have it: together
    }
    void Step(double dt)
    {
        const double was=since; since+=dt; clock+=dt; heat=std::max(0.,heat-dt*(since>4.?.25:.02));
        if(count && echo<0 && was<Pause() && since>=Pause()) { echo=0; back=at[0]-.30; }      // a breath, and then they
        if(echo<0) return;
        back+=dt;
        while(echo<count && back>=at[size_t(echo)]) { Say(Says::Clap,echo+1); ++met; ++echo; }
        if(echo>=count && back>=at[size_t(count-1)]+.42) {
            const bool real=count>=3; count=0; echo=-1; since=std::max(since,9.);
            if(!real) return;                        // one or two blows: clapped back, and that is that
            heat=std::min(1.,heat+.2);
            if(++answers>=3) { answers=0; Say(Says::Wave,3); } else Say(Says::Hoe,answers);
        }
    }
    bool Answers() const { return echo>=0; }
    bool Busy() const { return count>0 || since<1.6; }                             // the stand is with him, and with nothing else
    bool Claps() const { return echo>=0 || (row>=Along && count>0 && since<Pause()); }
    // Where the hands are: they meet when this is a whole number, and are furthest apart halfway.
    double Hands() const
    {
        if(echo>=0) {
            if(echo>=count) return met+std::min(.5,(back-at[size_t(count-1)])*1.6);
            const double from=echo?at[size_t(echo-1)]:at[0]-.30, gap=std::max(.05,at[size_t(echo)]-from), k=std::clamp((back-from)/gap,0.,1.);
            return met+(gap>.9?(k<.5?std::min(.5,k*gap/.45*.5):std::max(.5,1.-(1.-k)*gap/.45*.5)):k);      // long pauses: they wait with their hands open
        }
        return count?met+std::clamp(since/std::max(.1,beat),0.,.92):met+.5;
    }
    void Restart() { *this=Trom(); }

    static constexpr int Most=16, Along=6;           // so many blows they remember; from the so-manieth in a row they clap along
    static constexpr double Least=.07;
    // How long he must be quiet before they answer: longer than the longest pause in what he drums, but never long.
    double Pause() const { double most=0.; for(int i=1;i<count;i++) most=std::max(most,at[size_t(i)]-at[size_t(i-1)]); return std::clamp(most*1.45,.62,1.25); }
private:
    std::array<double,Most> at{}; int count=0,row=0,echo=-1; double clock=0.,back=0.,beat=.5,met=0.;
    void Say(Says what,int size) { words[size_t(said%int(words.size()))]={what,size}; ++said; }
};
}
