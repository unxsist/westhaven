#pragma once

// One child plays, and his brother takes the other controller and presses a button: he wants to join. Who is who follows from what the hands do, for no controller
// says so itself: the one that plays the game keeps it as long as it was used a moment ago, and a press on another one meanwhile is somebody else. With a keyboard
// and one controller it takes a little longer: whoever plays with the keys may take a controller himself, but nobody does both for seconds on end.
// Two devices that say the same (a controller of the PlayStation sort, and the copy that Steam or DS4Windows makes of it) are one pair of hands.
// No engine and no Windows in here; Tests/Erbij.cpp.
#include "IslandSamenGreep.h"

namespace island
{
namespace samen
{
struct Erbij
{
    static constexpr int Most=8;
    static constexpr double Rust=4.,Same=.15,Beide=1.2,Weg=12.;       // so long unused and it plays no longer; a copy says it within; both at once; nobody chooses any more
    int lead=-1,his=-1;                                // which one plays the game, and which one belongs to whoever wants in
    double open=0.,quiet=0.;                           // how long the faces have been there, and how long he has done nothing
    Greep hand;                                        // what he does now, for the row with the faces
    uint16_t press=0;                                  // and what he pressed in this picture

    // Once a picture. board: a key or a button of the mouse is down.
    void Look(const Greep* g,const bool* here,int n,bool board,double dt)
    {
        n=n<Most?n:Most; press=0; keys=board?0.:keys+dt;
        for(int i=0;i<n;i++) {
            const uint16_t now=here[i]?g[i].buttons:uint16_t(0); fresh[i]=uint16_t(now&~had[i]); had[i]=now; age[i]+=dt; since[i]=here[i] && Verdeler::Busy(g[i])?0.:since[i]+dt;
            if(fresh[i]) { last[i]=fresh[i]; age[i]=0.; }
        }
        if(lead>=0 && (lead>=n || !here[lead] || since[lead]>Rust)) lead=-1;
        if(his>=0) {
            open+=dt; if(his>=n || !here[his]) { Dicht(); return; }
            hand=g[his]; press=fresh[his]; quiet=since[his]<=0.?0.:quiet+dt;
            if(quiet>Weg) { Dicht(); return; }
        }
        for(int i=0;i<n && lead<0;i++) if(here[i] && since[i]<=0. && i!=his && !Paar(i,his)) { lead=i; knock=-1; }
        if(his>=0) return;
        // A press on one that does not play, and that is not the same press as on the one that does.
        if(knock<0) for(int i=0;i<n;i++) if(here[i] && i!=lead && (fresh[i]&Vraagt)) { knock=i; knocked=0.; seen=0; break; }
        if(knock>=0 && lead>=0) {
            knocked+=dt; seen++;                       // and a few pictures as well: one that took half a second says nothing
            if(!here[knock]) knock=-1;
            else if(age[lead]<knocked+Same && (last[lead]&last[knock])) { pair[knock]=lead; pair[lead]=knock; alone[knock]=0; knock=-1; }
            else if(knocked>Same && seen>4) {
                // What was taken for a copy once may have been chance: a second press that the other one does not know is somebody.
                if(Paar(knock,lead) && ++alone[knock]<2) knock=-1;
                else { if(Paar(knock,lead)) pair[knock]=pair[lead]=-1; Open(knock,n,here); return; }
            }
        } else knock=-1;
        // With the keys and a controller: at the same time, and not for a moment.
        if(lead>=0 && keys<.4 && since[lead]<.4) { both+=dt; if(fresh[lead]&Vraagt) asked=true; if(both>Beide && asked) { const int who=lead; lead=-1; Open(who,n,here); } }
        else if(keys>1.5 || lead<0 || since[lead]>1.5) { both=0.; asked=false; }
    }
    // He went in, or he does not want to.
    void Dicht() { his=-1; open=quiet=both=0.; asked=false; knock=-1; hand=Greep(); press=0; }
    // "It is me": whoever played took another controller. From now on that one plays the game.
    void Ik() { const int i=his; Dicht(); if(i>=0) { lead=i; since[i]=0.; } }
    // Does the game itself have to listen to this one?
    bool Speelt(int i) const { return i!=his && !Paar(i,his); }
    bool Paar(int a,int b) const { return a>=0 && b>=0 && pair[a]==b; }
private:
    static constexpr uint16_t Vraagt=Greep::A|Greep::B|Greep::X|Greep::Y|Greep::Start|Greep::Back;
    uint16_t had[Most]{},fresh[Most]{},last[Most]{}; double since[Most]{9.,9.,9.,9.,9.,9.,9.,9.},age[Most]{9.,9.,9.,9.,9.,9.,9.,9.}; int pair[Most]{-1,-1,-1,-1,-1,-1,-1,-1};
    int knock=-1,seen=0,alone[Most]{}; double knocked=0.,keys=9.,both=0.; bool asked=false;
    void Open(int i,int n,const bool* here)
    {
        for(int j=0;j<n;j++) if(j!=i && j!=lead && here[j] && age[j]<2.*Same+.05 && (last[j]&last[i])) { pair[i]=j; pair[j]=i; }       // the copy of his own
        his=i; open=quiet=0.; knock=-1; both=0.; asked=false; press=0;
    }
};
}
}
