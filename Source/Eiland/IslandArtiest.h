#pragma once
// The artists on the squares of both cities: a clown who juggles, somebody who plays the guitar, somebody who makes giant soap bubbles, and a
// statue of gold that turns out to be alive.
// Here is only what needs no engine: where five balls are at a moment, and the tune. Tools/hero/straat.py makes the movements with the same
// numbers (BEAT, GRASP, NEAR, WIDE, AHEAD, HIGH), IslandArtiestShow.inl shows them, Tests/Artiest.cpp watches over them.
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace island::artiest
{
struct Point { double x=0.,y=0.,z=0.; };                      // to his left, ahead of him, up; metres, of a man of 1.76
constexpr double Beat=.3,Five=5.*Beat,Grasp=.60,Flight=Five-Grasp*2.*Beat,Pull=9.81;       // a throw every beat, the hands in turn; a ball is in the air this long
constexpr int Balls=5,Throws=100;                             // of one show
constexpr double Opens=-Five,Ends=Throws*Beat+Flight;         // the balls jump out of his box, and the last ones go back into it
inline constexpr Point Chest{.92,.50,.34};                    // that box
inline double Soft(double u) { u=std::clamp(u,0.,1.); return u*u*(3.-2.*u); }
// The ball in a hand (0 the right one, 1 the left one); 0 = it lets go, .4 = it catches.
inline Point Hand(int which,double ph)
{
    ph-=std::floor(ph); const double free=1.-Grasp,u=(ph-free)/Grasp;
    const double out=ph<free?.10+.17*Soft(ph/free):.27-.17*Soft(u), up=ph<free?.035*std::sin(3.14159265*ph/free):-.085*std::sin(3.14159265*std::max(u,0.));
    return {(which?1.:-1.)*(out-.03),.444,1.112+up};
}
struct Where { Point at; bool there=false,flies=false; double age=0.; };       // age: seconds since this throw
inline Where Ball(int i,double t)
{
    const int b=int(std::floor((t/Beat-i)/Balls))*Balls+i; const double u=t-b*Beat; Where w; w.age=u;
    if(b<i-Balls || b>=Throws) return w;
    const bool first=b<0,last=b>=Throws-Balls; const int from=((b%2)+2)%2;
    const Point p=first?Chest:Hand(from,0.),q=last?Chest:Hand(1-from,1.-Grasp);
    if(u<Flight) { const double s=u/Flight; w.there=w.flies=true; w.at={p.x+(q.x-p.x)*s,p.y+(q.y-p.y)*s,p.z+(q.z-p.z)*s+.5*Pull*u*(Flight-u)}; return w; }
    if(last) return w;
    w.there=true; w.at=Hand(1-from,1.-Grasp+(u-Flight)/(2.*Beat)); return w;
}

// The guitar. Eight bars of four, a chord each, twice over; a stroke in the middle of every eighteen pictures of the movement. Semitones from the C of the string.
constexpr double Tick=.3; constexpr int Song=128;             // eighths
inline constexpr int8_t Rest=-99;
inline constexpr int8_t Chords[8][5]={{-12,-5,0,4,7},{-15,-8,-3,0,4},{-19,-12,-3,0,5},{-17,-10,-5,-1,2},{-12,-5,0,4,7},{-19,-12,-3,0,5},{-17,-10,-5,-1,2},{-12,-5,0,4,7}};
inline constexpr int8_t Tune[64]={
    12,-99,16,-99, 19,16,12,-99,   12,-99,16,-99, 21,19,16,-99,   17,-99,21,-99, 24,21,17,-99,   19,-99,-99,17, 14,-99,-99,-99,
    12,-99,16,-99, 19,16,12,14,    17,-99,17,-99, 21,19,17,-99,   14,16,17,-99, 19,17,14,11,     12,-99,-99,7, 12,-99,-99,-99};
struct Notes { int count=0; int8_t key[5]{}; float loud[5]{}; };
inline Notes At(int eighth)
{
    Notes n; if(eighth<0 || eighth>=Song) return n;
    const auto& c=Chords[(eighth/8)%8]; const int k=eighth%8;
    const auto put=[&](int8_t key,float loud) { n.key[n.count]=key; n.loud[n.count++]=loud; };
    if(k==0) put(c[0],.75f); else if(k==4) put(c[1],.62f);
    else if(k==2 || k==6) { put(c[2],.40f); put(c[3],.44f); put(c[4],.40f); }
    else if(k==7) { put(c[3],.24f); put(c[4],.24f); }
    if(eighth>=Song/2 || eighth%64>=32 || eighth<8) if(const int8_t t=Tune[eighth%64];t!=Rest) put(t,.72f);      // first the chords alone for a while, then he sings along on the high strings
    return n;
}
constexpr double Played=Song*Tick;

// The soap bubbles. One sweep of the ring takes 156 pictures; from picture 66 on a bubble leaves it every now and then, where the ring is at that moment.
constexpr int Bubbles=16; constexpr double Sweep=156./30.;
inline constexpr Point Loop[11]={{-.39,.54,1.59},{-.41,.42,1.73},{-.37,.25,1.88},{-.29,.16,1.94},{-.16,.15,1.97},{-.05,.14,1.97},{.05,.13,1.96},{.13,.12,1.94},{.16,.16,1.92},{.17,.30,1.88},{.14,.31,1.77}};      // of a woman of 1.68, every six pictures (tmp/zeep.py of leven)
inline constexpr double Leaves[4]={72.,86.,99.,114.}; inline constexpr float Broad[4]={.34f,.62f,.46f,.24f};      // and how wide that one is
inline constexpr Point Pail{-.36,.06,0.};
inline Point RingAt(double frame) { const double u=std::clamp((frame-66.)/6.,0.,9.999); const int i=int(u); const double k=u-i; const Point a=Loop[i],b=Loop[i+1]; return {a.x+(b.x-a.x)*k,a.y+(b.y-a.y)*k,a.z+(b.z-a.z)*k}; }
struct Bubble
{
    bool on=false; double x=0.,y=0.,z=0.,vx=0.,vy=0.,vz=0.,wide=.4,age=0.,life=10.,hangs=1.4,luck=0.,floor=0.;
    double Size() const { const double u=std::clamp(age/.45,0.,1.); return wide*(.35+.65*Soft(u)); }                    // it grows out of the ring
    // Hangs in the air at about the height of a child, with the wind, and goes up at the end.
    void Step(double dt,double windx,double windy,double soil)
    {
        if(!on) return;
        age+=dt; const double k=std::min(1.,dt*1.1),t=age*1.3+luck*40.;
        const double aim=age>life-3.?soil+hangs+(age-life+3.)*.8:soil+hangs;
        vx+=(windx+.16*std::sin(t)-vx)*k; vy+=(windy+.16*std::cos(t*.83)-vy)*k; vz+=(std::clamp((aim-z)*.55,-.50,.45)+.07*std::sin(t*1.7)-vz)*k;
        x+=vx*dt; y+=vy*dt; z=std::max(z+vz*dt,soil+Size()*.5+.02);
    }
    // Does somebody touch it: a round post of this width from `foot` up to `top`?
    bool Touched(double px,double py,double foot,double top,double r) const
    {
        const double h=std::clamp(z,foot,top)-z,d=std::hypot(px-x,py-y)-r,far=std::hypot(std::max(0.,d),h); return on && age>.5 && far<Size()*.5;
    }
};
}
