// The choir in the shop windows: who sings when, and which note.
#include "IslandKoor.h"
#include <algorithm>
#include <cmath>

namespace island
{
const Koor::Window Koor::At[Koor::Count]={
    {-1,-32.75,Boek},{-1,-26.792,Sok},{-1,-8.918,Lolly},{-1,2.998,Pizza},{-1,8.956,Doos},{-1,14.914,Lolly},{-1,20.872,Sok},{-1,26.83,Brood},{-1,32.788,Pizza},
    {1,-32.9,Doos},{1,22.6,Sok},{1,32.7,Boek}};

namespace
{
struct Note { double at,length; int half,head; };                             // beats; half tones from C; which of the five sings it
constexpr int G0=-5,C=0,D=2,E=4,F=5,G=7,A=9;
constexpr Note Jacob[]={
    {0,1,C,0},{1,1,D,1},{2,1,E,2},{3,1,C,0},{4,1,C,0},{5,1,D,1},{6,1,E,2},{7,1,C,0},
    {8,1,E,2},{9,1,F,3},{10,2,G,4},{12,1,E,2},{13,1,F,3},{14,2,G,4},
    {16,.5,G,4},{16.5,.5,A,4},{17,.5,G,4},{17.5,.5,F,3},{18,1,E,2},{19,1,C,0},{20,.5,G,4},{20.5,.5,A,4},{21,.5,G,4},{21.5,.5,F,3},{22,1,E,2},{23,1,C,0},
    {24,1,C,0},{25,1,G0,1},{26,2,C,0},{28,1,C,0},{29,1,G0,1},{30,2,C,0}};
}

int Koor::Nearest(double x,double y,double reach)
{
    int to=-1; double best=reach;
    for(int i=0;i<Count;i++) {
        const double dx=std::max(0.,std::fabs(x-At[i].side*9.)-.2), dy=std::max(0.,std::fabs(y-At[i].y)-2.1), d=std::hypot(dx,dy);
        if(d<best) { best=d; to=i; }
    }
    return to;
}

// Whoever sings goes on for as long as another one falls in.
void Koor::Hold()
{
    for(Voice& v:voice) if(v.on) while(v.till<clock+Song*Rounds) v.till+=Song;
}

bool Koor::Press(int window)
{
    if(window<0 || window>=Count) return false;
    Voice& v=voice[size_t(window)]; v.pressed=0.;
    if(v.on) { v.on=false; return false; }
    int others=0; const Voice* first=nullptr; for(const Voice& o:voice) if(o.on) { ++others; first=&o; }
    v.on=true;
    if(!others) { clock=0.; v.start=1.; }                                     // one beat to take a breath
    else { const double sung=clock-first->start+.5; v.start=first->start+Entry*std::ceil(std::max(0.,sung)/Entry); }
    v.till=v.start+Song*Rounds;
    Hold();
    return true;
}

void Koor::Friend(int window,bool on,double sung)
{
    if(window<0 || window>=Count || !(sung>-9.) || !(sung<1.e4)) return;
    Voice& v=voice[size_t(window)];
    if(!on) { v.on=false; return; }
    if(v.on) return;
    const Voice* first=nullptr; for(const Voice& o:voice) if(o.on) first=&o;
    v.pressed=0.; v.on=true;
    if(!first) { clock=0.; v.start=-sung; }
    else v.start=first->start+Entry*std::round((clock-sung-first->start)/Entry);
    v.till=v.start+Song*Rounds; while(v.till<clock+Entry) v.till+=Song;
    Hold();
}

void Koor::Around(double dt)
{
    tones.clear();
    dt=std::clamp(dt,0.,.25);
    for(Voice& v:voice) v.pressed=std::min(99.,v.pressed+dt);
    const double was=clock; clock+=dt/Beat;
    int now=0;
    for(int w=0;w<Count;w++) {
        Voice& v=voice[size_t(w)];
        if(!v.on) continue;
        if(clock>=v.till) { v.on=false; continue; }
        if(clock<v.start) continue;
        ++now;
        const double a=std::max(0.,was-v.start),b=clock-v.start; const bool begins=was<v.start;
        for(int round=int(a/Song);round<=int(b/Song);round++) for(const Note& n:Jacob) {
            const double t=round*double(Song)+n.at;
            if((t>a || (begins && t>=a) || (a==0. && t==0.)) && t<=b) tones.push_back({w,n.head,n.half,n.length});
        }
    }
    if(now>=4 && together<4) ++parties;
    together=now;
}
}
