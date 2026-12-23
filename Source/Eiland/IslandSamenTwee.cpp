// The mission for two in the game: who asks whom, where each of them is led, and one call for both. The rules are in IslandSamenVerhaal.cpp.
#include "IslandGame.h"
#include "IslandSamenGame.h"
#include "IslandSamenBank.h"
#include "IslandSamenBrug.h"

using namespace island;
using samen::Mode;
using samen::Say;

// Whoever sits in one ride with him.
uint8 AIslandPilot::SamenNear2() const
{
    if(!Samen || !Samen->Link.In()) return 0;
    const FSamen& S=*Samen; const int Host=Game.company.Busy()?Game.company.host:-1; uint8 Who=0;
    if(Host>=0 && Host<samen::Most) Who|=uint8(1<<Host);
    for(int i=0;i<samen::Most;i++) if(const auto& B=S.Buddies[i]; B.bHere && B.bKnown && B.Now.mode==Mode::Guest && (int(B.Now.host)==S.Link.slot || int(B.Now.host)==Host)) Who|=uint8(1<<i);
    return Who;
}

void AIslandPilot::SamenStory(double Dt)
{
    FSamen& S=*Samen; auto& L=S.Link; auto& D=S.Duet;
    if(!bStory || Dt<=0.) return;
    uint8 Here=0;
    if(L.In()) for(int i=0;i<samen::Most;i++) if(i!=L.slot && S.Buddies[i].bHere && S.Buddies[i].bKnown) Here|=uint8(1<<i);
    D.couch=bank::On();
    const bool Was=D.On();
    const int Offered=D.offer;
    D.Step(Saga,Game,Dt,Lore.WordsTime>0.,Contest.Active(),Here);
    S.Alarm.me=FMath::Max(0,L.slot); S.Alarm.Step(Game,Dt,uint8(D.crew|SamenNear2()));
    for(auto* Box:{&D.out,&S.Alarm.out}) { for(const samen::Event& E:*Box) L.Tell(E); Box->clear(); }
    // He is asked: a card with the face of whoever needs help. On the sofa nobody asks, they simply do it.
    if(D.offer>=0 && D.age>.8 && !D.couch) { if(S.Invite.Who<0) { S.Invite={D.from,0.,FSamen::Mission}; if(Offered!=D.offer || D.age<1.) Sounds.Play(ESound::chime_win,.4,0.,1.1); } }
    else if(S.Invite.What==FSamen::Mission) S.Invite.Who=-1;
    if(S.Invite.Who>=0 && S.Invite.What==FSamen::Mission && S.Invite.Age>13.5) { D.No(); S.Invite.Who=-1; }
    if(!Was && D.On()) {
        for(int i=0;i<samen::Most;i++) if(D.crew>>i&1) SamenNote(i,FSamen::Together,3.5);
        if(!bank::Right()) Sounds.Play(ESound::magic_sparkle,.4);
    }
    if(D.with!=S.Done2) {
        S.Done2=D.with;
        // Both jump for joy, and it is a picture for the book.
        Lore.Cheered++; Lore.Confetti=FMath::Max(Lore.Confetti,1.6);
        for(int i=0;i<samen::Most;i++) if(D.bond>>i&1) { S.Buddies[i].Claps=2.2; samenbrug::Snaps(*this,TEXT("ster"),i); break; }
    }
}

// Two do not run after the same thing: each is led to another one. And when his friend drives there, there is a seat beside him.
bool AIslandPilot::SamenLed(FVector& At,double& Reach) const
{
    if(!Samen || !Samen->Duet.On()) return false;
    const FSamen& S=*Samen; const Goal* Now=Saga.Now(); const Pose& P=Game.Player();
    if(!Now) return false;
    int Mate=-1; double Near=1.e9;
    for(int i=0;i<samen::Most;i++) if(S.Duet.crew>>i&1 && S.Buddies[i].bKnown) { const auto& M=S.Buddies[i].Now; const double D=std::hypot(M.x-P.x,M.y-P.y); if(D<Near) { Near=D; Mate=i; } }
    if(Mate<0) return false;
    const auto& B=S.Buddies[Mate]; const auto& M=B.Now;
    if(const int Mine=S.Duet.Spot(Saga,P.x,P.y,M.x,M.y); Mine>=0) {
        const Waypoint W=Saga.Place(size_t(Mine)); At=FVector(W.x,W.y,Now->what==Do::Rings && !Now->a?W.z:FMath::Max(W.z,0.));
    }
    const auto& F=Game.company.all[size_t(Mate)];
    if(Game.active==Foot && !Game.Hauled() && samen::Beside(Now->what) && M.mode==Mode::Ride && Near<90. && std::hypot(At.X-P.x,At.Y-P.y)>45. && F.guests<Company::Seats(F.model)) {
        At=FVector(M.x,M.y,FMath::Max(M.z,0.)); Reach=3.;
    }
    return true;
}
