#pragma once

// What a controller of the PlayStation sort says, made into what Windows says of one of the Xbox sort. Windows itself knows nothing of
// them, so its reports are read as they come in. The shapes were laid beside those of SDL (src/joystick/hidapi/SDL_hidapi_ps4.c and _ps5.c).
//   by cable          4 and 5: report 1 of 64 bytes, each in a shape of its own
//   without a cable   report 1 in the short shape, the same for both: 10 bytes that count, but Windows hands over a box as large as
//                     the largest report (547 for the 4, 78 for the 5). In this shape IT ONLY SPEAKS WHEN SOMETHING CHANGES:
//                     whoever holds the stick quite still is silent, and has not gone.
//   without, and somebody (Steam) has asked for more: report 0x11 of the 4 and 0x31 of the 5
// No engine and no Windows in here: Tests/Greep.cpp.
#include <cstdint>

namespace island
{
namespace samen
{
struct Greep
{
    // The buttons as XInput numbers them.
    enum : uint16_t { Up=0x1, Down=0x2, Left=0x4, Right=0x8, Start=0x10, Back=0x20, ThumbL=0x40, ThumbR=0x80, ShoulderL=0x100, ShoulderR=0x200, Touch=0x800, A=0x1000, B=0x2000, X=0x4000, Y=0x8000 };
    uint16_t buttons=0; double axis[6]{};          // left x and y (up is more), right x and y: -1 to 1; the triggers 0 to 1

    // One of the shapes that keeps coming, a few hundred times a second, whether he does something or not. Then silence does mean something.
    static bool Steady(const uint8_t* r,int size) { return size>0 && (r[0]!=0x01 || size==64); }
    // False: that was something else, and what he does has not changed. The PS button and the microphone (the third
    // byte of the buttons) are nobody's: whoever leans on them by accident notices nothing. The click of the touch pad, in that same byte, is his map.
    bool Read(const uint8_t* r,int size,bool five)
    {
        const uint8_t *lever=nullptr,*face=nullptr,*pull=nullptr;
        if(size<10) return false;
        if(r[0]==0x01 && five && size==64) { lever=r+1; pull=r+5; face=r+8; }
        else if(r[0]==0x01) { if(!five && size==64 && (r[31]&4)) return false; lever=r+1; face=r+5; pull=r+8; }     // that bit: the little receiver of the 4, and nobody there
        else if(r[0]==0x31 && five && size>=12) { lever=r+2; pull=r+6; face=r+9; }
        else if(r[0]>=0x11 && r[0]<=0x19 && !five && size>=12) { lever=r+3; face=r+7; pull=r+10; }
        else return false;
        *this=Greep();
        for(int i=0;i<4;i++) { const double v=(lever[i]-127.5)/127.5; axis[i]=i%2?-v:v; }
        axis[4]=pull[0]/255.; axis[5]=pull[1]/255.;
        static constexpr uint16_t hat[8]={Up,Up|Right,Right,Right|Down,Down,Down|Left,Left,Left|Up};
        if((face[0]&15)<8) buttons=uint16_t(buttons|hat[face[0]&15]);
        static constexpr struct { int byte; uint8_t bit; uint16_t is; } map[]={{0,0x20,A},{0,0x40,B},{0,0x10,X},{0,0x80,Y},{1,0x01,ShoulderL},{1,0x02,ShoulderR},{1,0x10,Back},{1,0x20,Start},{1,0x40,ThumbL},{1,0x80,ThumbR},{2,0x02,Touch}};
        for(const auto& each:map) if(face[each.byte]&each.bit) buttons=uint16_t(buttons|each.is);
        return true;
    }
};

// Who holds which. One controller is for the half that has no keyboard, whichever of them it is that he picks up: another one may lie there
// asleep on its cable. A second one goes to the half with the keyboard, but only when the two are really in use at the same time and do
// different things: one controller may stand in the list twice, itself and a copy that a helper program (Steam, DS4Windows) makes of it.
// The real ones stand before the copies in the list, and are taken before them: then the pictures of the buttons are right as well.
struct Verdeler
{
    int lead=-1,mate=-1; double both=0.;
    static bool Busy(const Greep& g)
    {
        if(g.buttons) return true;
        for(int i=0;i<6;i++) if(g.axis[i]>.35 || g.axis[i]<-.35) return true;
        return false;
    }
    static bool Other(const Greep& a,const Greep& b)
    {
        if(a.buttons!=b.buttons) return true;
        for(int i=0;i<6;i++) if(const double d=a.axis[i]-b.axis[i]; d>.35 || d<-.35) return true;
        return false;
    }
    // Once a picture, in both halves alike. Which of the n is for this half, or -1. silent: how long ago each was heard. Without a cable one that
    // has just been switched off seems to hold its last stick for a while: that is not somebody else who plays.
    int Of(const Greep* g,const bool* here,const double* silent,int n,bool keys,double dt)
    {
        if(lead>=n || (lead>=0 && !here[lead])) { lead=mate; mate=-1; both=0.; }
        if(lead>=n || (lead>=0 && !here[lead])) lead=-1;
        if(mate>=n || (mate>=0 && !here[mate])) { mate=-1; both=0.; }
        for(int i=0;i<n && (mate<0 || lead<0);i++) if(i!=lead && i!=mate && here[i] && Busy(g[i]) && silent[i]<4.) {
            const bool same=lead>=0 && !Other(g[lead],g[i]);
            if(lead<0 || !Busy(g[lead]) || (silent[lead]>4. && !same)) { lead=i; both=0.; break; }          // this is the one he took
            if(same) { both=0.; if(i<lead) { lead=i; break; } continue; }
            if(silent[lead]<.5 || silent[i]<.5) both+=dt;
            if(both>.3) mate=i;
            break;
        }
        if(keys) return mate;
        if(lead>=0) return lead;
        for(int i=0;i<n;i++) if(here[i] && i!=mate) return i;
        return -1;
    }
};

// One game by itself. The engine reads the Xbox sort and we read the PlayStation sort: when the one is a copy of the other every press would count
// twice. While both are there his own is only told when it has done something for a while that none of the others did.
struct Kopie
{
    bool real=false; double apart=0.;
    bool Look(const Greep& his,const Greep* others,const bool* here,int n,double dt)
    {
        bool any=false,same=false;
        for(int i=0;i<n;i++) if(here[i]) { any=true; same=same || !Verdeler::Other(his,others[i]); }
        if(!any) { apart=0.; return real=true; }
        if(!Verdeler::Busy(his)) return real;
        if(same) { apart=0.; return real=false; }
        apart+=dt; if(apart>.15) real=true;
        return real;
    }
};
}
}
