#pragma once
// The rhythm of the picture, worked out without the engine (Tests/Rhythm.cpp).
#include <algorithm>
#include <cmath>

namespace island
{
// On a screen that is waited for, every picture stays for a whole number of beats. The clock that measures how long
// the last one took trembles by a millisecond or two, and a world that is moved on by that clock trembles with it.
// So as long as the measured times lie around whole beats the world moves on in whole beats, and what that differs
// from the clock is paid back in crumbs nobody sees. A screen that follows the game, or a game that cannot keep up,
// gives times between the beats: then the clock is simply right.
struct Metronome
{
    double beat=0.;                 // seconds between two pictures of the screen, 0: unknown
    double lean=0., spread=1.;      // how far the times lie from whole beats, on average and in size (in beats)
    double debt=0.;
    bool steady=false;
    double Tick(double raw)
    {
        if(beat<=0. || raw<=0.) return raw;
        const double times=raw/beat, off=times-std::max(1.,std::round(times));
        // One slow picture says nothing about the rhythm.
        const double seen=std::clamp(off,-.5,.5);
        lean+=(seen-lean)*.04; spread+=(seen*seen-spread)*.04;
        steady=std::abs(lean)<(steady?.06:.03) && spread<(steady?.05:.03);
        if(!steady) { debt=0.; return raw; }
        debt+=raw;
        const double whole=std::max(1.,std::round(debt/beat))*beat;
        debt=std::clamp(debt-whole,-beat,beat);
        const double crumb=debt*.03;
        debt-=crumb;
        return whole+crumb;
    }
};

// A dark curtain while a place is being set up. It falls at once, stays at least a moment and at most as long as was
// agreed, and opens when the place has been ready for a few pictures in a row.
struct Curtain
{
    static constexpr double Opening=.38;
    double cover=0.;                // 1 shut, 0 gone
    double age=0., least=0., most=0.;
    int good=0;
    bool shut=false;
    void Fall(double atLeast,double atMost)
    {
        // A second one while it is still down only makes it last as long as the second needs.
        shut=true; cover=1.; age=0.; good=0; least=atLeast; most=atMost;
    }
    void Step(double real,bool ready)
    {
        if(shut) {
            age+=real; good=ready?good+1:0;
            if((age>=least && good>=3) || age>=most) shut=false;
            return;
        }
        // However long the first picture behind it takes, he sees it open.
        if(cover>0.) cover=std::max(0.,cover-std::min(real,1./30.)/Opening);
    }
    double Dark() const { const double t=std::clamp(cover,0.,1.); return t*t*(3.-2.*t); }
};
}
