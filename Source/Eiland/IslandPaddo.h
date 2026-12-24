#pragma once
// The singing toadstools in his garden (Tools/house/padden.py): eight notes in a row. The one that calls hops and glitters: whoever jumps on that one plays the next note of a
// song. When the song is done they all sing it back to him. Another one than the one that calls just sings its own note: nothing can go wrong. IslandPaddoShow.cpp draws it.
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace island
{
struct Paddo
{
    static constexpr int Many=8, Songs=4;
    static constexpr int Scale[Many]={0,2,4,5,7,9,11,12};          // half tones above the lowest
    struct Tune { int count; signed char note[16]; float beat[16]; };
    static const Tune& Book(int song)
    {
        static const Tune tunes[Songs]={
            {8,{0,1,2,3,4,5,6,7},{1,1,1,1,1,1,1,2}},                                                    // up the ladder: so he finds out what they want
            {11,{2,2,2,2,2,2,2,4,0,1,2},{1,1,2,1,1,2,1,1,1.5f,.5f,3}},                                  // Jingle bells
            {14,{0,1,2,0,0,1,2,0,2,3,4,2,3,4},{1,1,1,1,1,1,1,1,1,1,2,1,1,2}},                           // Vader Jacob
            {14,{0,0,4,4,5,5,4,3,3,2,2,1,1,0},{1,1,1,1,1,1,2,1,1,1,1,1,1,2}},                           // Altijd is Kortjakje ziek
        };
        return tunes[((song%Songs)+Songs)%Songs];
    }
    static double Rate(int k) { return std::pow(2.,(Scale[std::clamp(k,0,Many-1)]-6)/12.); }

    struct Event { enum What { Hit, Right, Touch, Together, Start, Sing, Done } what; int k; int who; };
    std::vector<Event> events;
    struct Hat { double x=0.,y=0.,top=0.; double squash=0.,push=0.,tilt=0.,tiltPush=0.,tiltWay=0.,up=0.,yaw=0.,quiet=0.; bool on=false; } hats[Many];
    int song=0,at=0,played=0;                 // which song, how far, how many songs were sung to the end
    double time=0.,sing=-1.,alone=9.;         // the clock; how long they have been singing back (-1: they are not); how long ago somebody jumped
    int sung=0,lastHat=-1,lastWho=-1; double lastTime=-9.;

    int Calls() const { return sing<0.?Book(song).note[at]:-1; }
    // Somebody (0 = he himself) landed on one.
    void Bounce(int k,int who)
    {
        if(k<0 || k>=Many) return;
        hats[k].push+=3.4; hats[k].quiet=.6;
        const bool right=k==Calls();
        events.push_back({right?Event::Right:Event::Hit,k,who});
        if(who!=lastWho && k!=lastHat && time-lastTime<.45) events.push_back({Event::Together,k,who});
        lastHat=k; lastWho=who; lastTime=time; alone=0.;
        if(right && ++at>=Book(song).count) { at=Book(song).count-1; sing=-.0001; sung=0; sing=0.; events.push_back({Event::Start,k,who}); }
    }
    // What a friend's game says about the song: the last one who jumped is right.
    void Agree(int s,int a) { if(sing<0.) { song=((s%Songs)+Songs)%Songs; at=std::clamp(a,0,Book(song).count-1); } }
    static constexpr double Beat=.36, Wait=.9;
    double Long() const { double t=Wait; for(int i=0;i<Book(song).count;i++) t+=Book(song).beat[i]*Beat; return t+.8; }

    struct Child { int who; double x,y,z,speed; };
    void Step(const std::vector<Child>& near,double dt)
    {
        dt=std::clamp(dt,0.,.05); time+=dt; alone+=dt;
        if(sing>=0.) {
            sing+=dt; double t=Wait; const Tune& b=Book(song);
            for(int i=0;i<b.count;i++) { if(i==sung && sing>=t) { events.push_back({Event::Sing,b.note[i],-1}); hats[b.note[i]].push-=2.6; ++sung; } t+=b.beat[i]*Beat; }
            if(sing>=t+.8) { sing=-1.; sung=0; at=0; song=(song+1)%Songs; ++played; events.push_back({Event::Done,-1,-1}); }
        }
        const int calls=Calls();
        const double wave=std::fmod(time,6.5);
        for(int k=0;k<Many;k++) {
            Hat& h=hats[k]; h.quiet=std::max(0.,h.quiet-dt); h.on=false;
            const Child* best=nullptr; double far=14.;
            for(const Child& c:near) {
                const double d=std::hypot(c.x-h.x,c.y-h.y); if(d<far) { far=d; best=&c; }
                if(d<.62 && c.z>h.top-.08 && c.z<h.top+.3) h.on=true;
                // He walks into its stem, or friends do: it wobbles and hums.
                if(d<1.02 && c.z<h.top-.12 && c.speed>.8 && h.quiet<=0.) { h.quiet=1.1; h.tiltWay=std::atan2(h.y-c.y,h.x-c.x); h.tiltPush+=2.6; events.push_back({Event::Touch,k,c.who}); }
            }
            // The face turns to whoever is there, never fast.
            if(best && far>.7) { const double want=std::atan2(best->y-h.y,best->x-h.x),turn=std::remainder(want-h.yaw,2.*3.14159265358979); h.yaw=std::remainder(h.yaw+std::clamp(turn*(1.-std::exp(-3.*dt)),-2.4*dt,2.4*dt),2.*3.14159265358979); }
            // Soft springs.
            h.push+=(-140.*h.squash-7.5*h.push)*dt; h.squash=std::clamp(h.squash+h.push*dt,-.16,.26);
            h.tiltPush+=(-90.*h.tilt-5.5*h.tiltPush)*dt; h.tilt=std::clamp(h.tilt+h.tiltPush*dt,-.24,.24);
            // The one that calls hops on the spot; when nobody plays, a wave runs along the row now and then.
            double want=0.;
            if(!h.on && best) {
                if(k==calls) want=.11*std::fabs(std::sin(time*5.2));
                else if(alone>5. && sing<0.) { const double u=(wave-.16*k)/.42; if(u>0. && u<1.) want=.07*std::sin(u*3.14159265358979); }
            }
            h.up+=(want-h.up)*(1.-std::exp(-22.*dt));
        }
    }
};
}
