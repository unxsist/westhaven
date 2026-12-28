#pragma once
// One button, eight pictures (round eight). What his hands do on the wheel, what the arrow to the right remembers, which buttons he knows by now and
// how long he has played today. Engine free: Tests/Wiel.cpp looks at it. IslandWielGame.cpp reads his keys and does what he chose, IslandWielShow.cpp draws it.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace island::wiel
{
// Round the ring with the clock, the first one at the top.
enum Plaat : int { Garage, Kaart, Speelgoed, Potlood, Kleren, Weer, Hond, Huis, Aantal };
constexpr double Tau=6.283185307179586, Slice=Tau/double(int(Aantal));
// Which way a picture lies: x to the right, y down (as on the screen).
inline double PlaceX(int i) { return std::sin(i*Slice); }
inline double PlaceY(int i) { return -std::cos(i*Slice); }
// Which picture lies that way. The one he is on already holds on a little longer, so that a trembling thumb does not flicker between two.
inline int Toward(double x,double y,int was=-1)
{
    const double a=std::atan2(x,-y);
    if(was>=0 && std::abs(std::remainder(a-was*Slice,Tau))<Slice*.62) return was;
    return ((int(std::lround(a/(Slice)))%Aantal)+Aantal)%Aantal;
}
// One press of an arrow: along the ring to the neighbour that lies more that way, and straight across when both do. From the middle to that side.
inline int Walk(int at,int x,int y)
{
    if(!x && !y) return at;
    if(at<0) return Toward(x,y);
    const auto far=[&](int i) { return PlaceX(i)*x+PlaceY(i)*y; };
    const int right=(at+1)%Aantal,left=(at+Aantal-1)%Aantal; const double here=far(at),r=far(right)-here,l=far(left)-here;
    if(std::max(r,l)<1.e-6) return at;                                    // it lies there already
    if(std::abs(r-l)<1.e-6) return Toward(x,y);
    return r>l?right:left;
}

// His hands in one picture. Sticks as the controller gives them: x to the right, y up. The mouse from the middle of the ring, in parts of its radius, y down.
struct Hands
{
    bool press=false,down=false;            // the button of the wheel: pressed just now, and still down
    double lx=0.,ly=0.,rx=0.,ry=0.;
    double mx=0.,my=0.; bool moved=false,click=false;
    int stepX=0,stepY=0;                    // arrows and letters, one step each; y down
    bool yes=false,no=false;
};

enum class Zegt { Niets, Open, Beweegt, Kiest, Dicht };

struct Ring
{
    static constexpr double Small=.25;      // shorter than this is a tap: then it stays open, whatever his other hand did meanwhile
    static constexpr double Long=.75;       // held so long without looking at anything: he changed his mind
    static constexpr double Rest=.28;       // a thumb leaves the stick a moment before the other one lets the button go
    static constexpr double Slow=.12;       // how fast the world goes meanwhile
    static constexpr double Idle=25.;       // nobody does anything any more: it goes away by itself

    bool open=false;
    int pick=-1;                            // the picture he is on, -1: none
    int chosen=-1;                          // what he took, for the picture in which Step says Kiest
    double age=99.,held=0.,pace=1.;         // seconds open; seconds the button is down; how fast the world goes
    bool calm=false;                        // another row of pictures is open (the weather): the world stays slow for that as well
    bool holding=false,seen=false;          // the button is still down from opening it; he has been on a picture
    double still=0.,away=0.;                // nothing happened for so long; since when the stick is back in the middle
    double shut=99.;                        // seconds since it closed

    void Open(const Hands& h)
    {
        open=true; pick=-1; chosen=-1; age=held=still=away=0.; holding=h.down; seen=false; shut=99.;
        side[0]={h.lx,h.ly,std::hypot(h.lx,h.ly)<.4}; side[1]={h.rx,h.ry,std::hypot(h.rx,h.ry)<.4};
    }
    void Close() { if(open) { open=false; shut=0.; } pick=-1; }
    // A stick belongs to the wheel once it has been let go, or was clearly pushed somewhere else: who steers when he opens it goes on steering.
    bool Mine(int which) const { return open && side[which].free; }
    // Closed, and the thumb that chose is still out there: it must not make him walk away.
    bool Mutes(int which) const { return !open && side[which].mute; }

    // may: he can open it here. alone: the world may go slow for him.
    Zegt Step(const Hands& h,double dt,bool may,bool alone)
    {
        const double want=(open || calm) && alone?Slow:1.; pace+=(want-pace)*(1.-std::exp(-dt/(want<pace?.055:.11))); if(std::abs(want-pace)<.004) pace=want;
        shut+=dt; chosen=-1;
        const double push[2]={std::hypot(h.lx,h.ly),std::hypot(h.rx,h.ry)};
        if(!open) {
            for(int i=0;i<2;i++) if(side[i].mute && (push[i]<.3 || shut>.9)) side[i].mute=false;
            if(!h.press || !may) return Zegt::Niets;
            Open(h); return Zegt::Open;
        }
        age+=dt; still+=dt;
        if(h.no || (h.press && !holding)) { Leave(); return Zegt::Dicht; }
        const int was=pick;
        // ---- what he points at
        const double x[2]={h.lx,h.rx},y[2]={h.ly,h.ry}; int by=-1;
        for(int i=0;i<2;i++) {
            if(!side[i].free) { side[i].free=push[i]<.35 || std::hypot(x[i]-side[i].x,y[i]-side[i].y)>.75; if(!side[i].free) continue; }
            if(push[i]>.5 && (by<0 || push[i]>push[by])) by=i;
        }
        if(by>=0) { pick=Toward(x[by],-y[by],pick); away=0.; stick=true; still=0.; }
        else if(h.stepX || h.stepY) { pick=Walk(pick,h.stepX,h.stepY); stick=false; still=0.; }
        else if(h.moved || h.click) {
            const double r=std::hypot(h.mx,h.my); stick=false; still=0.;
            if(r>(pick>=0?.36:.44)) pick=Toward(h.mx,h.my,pick); else pick=-1;
        } else if(stick && holding && pick>=0 && std::max(push[0],push[1])<.35 && (away+=dt)>Rest) pick=-1;      // back to the middle: nothing after all
        seen=seen || pick>=0;
        // ---- and whether he takes it
        bool take=(h.yes && pick>=0) || (h.click && pick>=0);
        if(h.click && pick<0) { Leave(); return Zegt::Dicht; }
        if(holding) {
            held+=dt;
            if(!h.down) {
                holding=false;
                if(held>=Small) { if(pick>=0) take=true; else if(seen || held>=Long) { Leave(); return Zegt::Dicht; } }
            }
        }
        if(take) { chosen=pick; Leave(); return Zegt::Kiest; }
        if(!holding && still>Idle) { Leave(); return Zegt::Dicht; }
        return pick!=was && pick>=0?Zegt::Beweegt:Zegt::Niets;
    }
private:
    struct Side { double x=0.,y=0.; bool free=false,mute=false; } side[2];
    bool stick=false;
    void Leave() { for(Side& s:side) s.mute=s.free; Close(); }
};

// The arrow to the right: once more what he chose last. Only what does no harm when he presses it by accident: a map, the clothes, the weather. The garage
// and the dog have arrows of their own, and his house would take him away. Never the toy box or the pencil, not even when he used them a moment ago: under
// one arrow they were opened and shut again by accident, six times in a minute (evening of 27 Dec 2026). Those are on the wheel, and under B and P.
struct Laatst
{
    int calm=-1;
    void Chose(int what) { if(what==Kaart || what==Kleren || what==Weer) calm=what; }
    int Again() const { return calm; }
};

// The buttons he knows, on the keyboard and on a controller each by themselves. What he did three times needs no picture any more; what he has not done for
// days comes back for a while.
enum Les : int { Instappen, Doen, Uitstappen, Lopen, Rijden, Varen, Vliegen, Heli, Toveren, HetWiel, Lessen_ };
struct Lessen
{
    static constexpr int Often=3,Forgets=6;      // times, days
    int times[Lessen_]={},day[Lessen_]={};
    bool Knows(int which,int today) const { return times[which]>=Often && today-day[which]<Forgets; }
    void Did(int which,int today)
    {
        if(which<0 || which>=Lessen_) return;
        if(times[which]>=Often && today-day[which]>=Forgets) times[which]=Often-2;        // he sees it twice more
        times[which]=std::min(Often,times[which]+1); day[which]=today;
    }
    std::string Pack() const { std::string s; char b[24]; for(int i=0;i<Lessen_;i++) { std::snprintf(b,sizeof b,"%s%d:%d",i?",":"",times[i],day[i]); s+=b; } return s; }
    void Read(const char* s)
    {
        for(int i=0;i<Lessen_ && s && *s && *s!=';';i++) {
            int t=0,d=0; if(std::sscanf(s,"%d:%d",&t,&d)!=2) return;
            times[i]=std::clamp(t,0,Often); day[i]=std::clamp(d,0,100000);
            while(*s && *s!=',' && *s!=';') s++;
            if(*s==',') s++;
        }
    }
};

// How long he has played today, for his father: whole minutes, and a new day begins at nought.
struct Vandaag
{
    int day=0; double seconds=0.;
    void Step(double dt,int today) { if(today!=day) { day=today; seconds=0.; } seconds+=dt; }
    int Minutes() const { return int(seconds/60.); }
};

// The one line of all this in his save: day,minutes;times:day,times:day ... of the keyboard;the same of the controller
inline std::string Pack(const Vandaag& v,const Lessen (&l)[2]) { char b[40]; std::snprintf(b,sizeof b,"%d,%d;",v.day,v.Minutes()); return b+l[0].Pack()+";"+l[1].Pack(); }
inline void Read(const char* s,Vandaag& v,Lessen (&l)[2])
{
    int d=0,m=0; if(!s || std::sscanf(s,"%d,%d",&d,&m)!=2) return;
    v.day=std::clamp(d,0,100000); v.seconds=std::clamp(m,0,1440)*60.;
    for(Lessen& each:l) { while(*s && *s!=';') s++; if(!*s) return; each.Read(++s); }
}
}
