// The brothers see each other's suits: what comes over the line (IslandHeldSamen.h) becomes the clothes, the pose, the cape, the thread, the sail and the show of a friend, with the
// same drawing as his own. Where a friend is and how he is turned IslandSamenShow.cpp knows already; his bones are in IslandAlive.cpp (EnlivenMate).
#include "IslandSamenGame.h"
#include "IslandHeldKern.h"
#include "IslandHeldShow.h"
#include "Camera/CameraComponent.h"

using namespace island;
using held::Pak; using held::Doet;

namespace { constexpr double Wissel1[4]={0.,.74,.62,.10}; }        // so long after he took it he has it on (Wissel in IslandHeldKleed.cpp)

// Once a picture, from SamenWords: what the others tell, and what they hear of him.
void AIslandPilot::HeldSamen(double Dt)
{
    if(!Samen) return;
    if(!HeldMaat) { if(!Game.words.on) return; HeldMaat=MakeShared<FHeldVrienden>(); } auto& M=*HeldMaat; auto& W=Game.words;
    // Playing together anew has a clock and friends of its own: nothing of the last time goes on in it.
    if(M.Met!=Samen.Get()) { M.Met=Samen.Get(); M.Praat=held::Samen(); M.Film.Reset(); M.FilmNext=0.; for(auto& One:M.Al) One.NetT=0.; }
    // To bed, in space and in the shirt of his team he wears something else: then he has no suit on for them either.
    const int P=int(Game.heldpak.pak); const auto* K=Game.heldpak.operator->(); const bool bDraagt=P && (HeldWorn || (K && K->aan<1.) || bDress);
    // The friends of a film do what he did a moment ago, beside him, each in colours of his own.
    if(Samen->Bots.Num() && W.on) {
        M.Film.Add({W.clock,M.Praat.ik}); while(M.Film.Num()>600) M.Film.RemoveAt(0);
        if(W.clock>=M.FilmNext) { M.FilmNext=W.clock+.08; for(const auto& Bot:Samen->Bots) if(Bot->Link.In()) {
            const FHeldVrienden::FToen* Toen=nullptr; for(const auto& One:M.Film) if(One.When<=W.clock-Bot->Behind) Toen=&One; if(!Toen) continue;
            auto Maat=Toen->M; if(Maat.pak) Maat.set=(Maat.set+Bot->Link.slot)%6; const held::V Weg{Bot->Off.X,Bot->Off.Y,Bot->Off.Z}; Maat.haak=Maat.haak+Weg; Maat.net=Maat.net+Weg; W.Saw(Topic::Held,Bot->Link.slot,W.clock,held::Schrijf(Maat)); } }
    }
    M.Praat.Step(Game,P?HeldKeus.Kleur[P-1]:0,HeldKeus.Kleur[0],Dt,bDraagt);
    for(int i=0;i<Words::Friends;i++) { const auto& R=Samen->Buddies[i].Raw; M.Al[i].V=FVector(R.vx,R.vy,R.vz); }
}

// Which suit a friend has on for the eye, and in which colours (as HeldStaat for himself).
int AIslandPilot::HeldVan(int Friend) const
{
    const auto* M=HeldMaat?HeldMaat->Praat.Van(Friend):nullptr; if(!M || M->aan<Wissel1[M->pak&3]) return 0;
    if(const auto* F=Game.stadion.Of(Friend); F && F->wears) return 0;                       // on the pitch he wears his number
    return M->pak|M->set<<4|int(M->pak==3 && held::Kern::Sluit(M->aan,13)>=1.)<<8;
}
bool AIslandPilot::HeldAnders(int Friend,int Staat) { if(!HeldMaat || Friend<0 || Friend>=Words::Friends) return false; int& Was=HeldMaat->Al[Friend].Kleren; const bool bNew=Was!=Staat; Was=Staat; return bNew; }

void AIslandPilot::HeldAnderen(double Dt)
{
    if(!HeldMaat) return;
    // All of them gone at once: what hung round them goes with them.
    if(!Samen) { for(int i=0;i<Words::Friends;i++) if(auto& One=HeldMaat->Al[i]; One.Show) { FHeldWie W; W.Wie=i; W.bGarage=true; HeldStukken(W,*One.Show,Dt); if(One.Show->bShown) HeldTeken(W,*One.Show,Dt,false); One.Show->bHad=false; One.Show->Deed=0; One.Show->Open=0.; } HeldMaat->Met=nullptr; return; }
    for(int i=0;i<Words::Friends;i++) {
        auto& One=HeldMaat->Al[i]; const auto& B=Samen->Buddies[i]; const auto* M=HeldMaat->Praat.Van(i); const bool bZien=B.bDrawn && B.bKnown && B.Body.bSeen;
        if(!One.Show) { if(!M || !bZien) continue; One.Show=MakeShared<FHeldShow>(); } auto& S=*One.Show;
        FHeldWie W; W.Wie=i; W.Lijf=B.Body.Body; W.Was=B.Body.Was; W.At=W.Was.GetLocation()*.01; W.V=One.V; W.bGarage=!bZien; W.bZit=B.Raw.mode!=samen::Mode::Foot; const FVector Voor=W.Was.GetUnitAxis(EAxis::Y); W.H.koers=FMath::Atan2(Voor.Y,Voor.X); W.H.v={W.V.X,W.V.Y,W.V.Z};
        if(M) {
            W.Pak=M->pak; W.Set=M->set; W.Aan=M->aan; W.Mark=bZien?HeldVan(i)&15:0; W.bBusy=M->bezig && !W.bZit && bZien; W.bDoet=W.bBusy || B.Pace>4.2 || (B.Raw.flags&samen::Flag::Aloft); auto& H=W.H; H.pak=M->pak; H.beurt=M->beurt; H.strak=M->strak; H.bank=M->bank; H.ruimte=M->ruimte; H.knop=M->knop;
            if(W.bBusy) { H.doet=M->doet; H.draad=M->draad; H.touw=M->touw; H.haak={M->haak.x-W.At.X,M->haak.y-W.At.Y,M->haak.z-W.At.Z}; if(M->doet==int(Doet::Zwaai)) H.hoek=M->getal; else if(M->doet==int(Doet::Boog)) H.boog=M->getal; else if(M->doet==int(Doet::Zweeft)) H.klapt=M->getal; }
            // A hook further off than a thread can be is one from before he was put down elsewhere.
            if(held::Lengte(H.haak)>90.) H.draad=H.touw=false;
            One.NetT=M->werpt?One.NetT+Dt:0.; W.bNet=M->werpt; W.Net=FVector(M->net.x,M->net.y,M->net.z); W.NetT=One.NetT;
        }
        const bool bGoed=bZien && !bGarage && !bDress && B.Far<400.; HeldStukken(W,S,Dt); const bool bShown=bGoed && (M || S.UitAge<1.); if(bShown || S.bShown) HeldTeken(W,S,Dt,bShown);
        if(!bZien) { S.bHad=false; S.Deed=0; S.Open=0.; }
    }
}

void AIslandPilot::HeldKlinkt(ESound Which,const FVector& At,double Gain,double Reach,double Rate,double Late)
{
    const FVector To=At-Camera->GetComponentLocation()*.01; const double Q=Gain*FMath::Square(FMath::Clamp(1.06-To.Size()/Reach,0.,1.)); if(Q>.012) Sounds.Play(Which,Q,.6*FVector::DotProduct(To/FMath::Max(1.,To.Size()),Camera->GetRightVector()),Rate,Late);
}

// What is heard of a friend, and the dust and steam that go with him: nothing of it is told, it follows from what he does.
void AIslandPilot::HeldHoort(const FHeldWie& W,FHeldShow& S,double Dt)
{
    using N=ESound; auto& R=Effects.Random; const auto Any=[&](double A,double Z) { return double(R.FRandRange(float(A),float(Z))); }; const double Var=Any(.95,1.06); const FVector Hier=W.At+FVector(0.,0.,1.); const int Nu=W.bBusy?W.H.doet:0;
    if(W.Pak && W.Aan<.3 && S.UitAge>.4) { S.UitAge=.4; HeldKlinkt(N::kleren,Hier,.5,40.); HeldKlinkt(N::magic_sparkle,Hier,.3,60.,1.1,.2); HeldKlinkt(N::level_up,Hier,.25,60.,1.1,1.1); } else if(W.Pak && W.Aan>.5) S.UitAge=9.;
    if(!W.Pak && S.UitAge<=Dt) HeldKlinkt(N::kleren,Hier,.5,40.,.9);
    if(S.bHad && S.Gooi<=0.) { if(W.H.touw) { HeldKlinkt(N::haven_lier,Hier,.3,50.,1.6*Var); HeldKlinkt(N::whoosh,Hier,.35,50.,1.6); } else { HeldKlinkt(N::spel_elastiek,Hier,.42,50.,1.35*Var); HeldKlinkt(N::whoosh,Hier,.25,50.,1.9*Var); } }
    if(Nu!=S.Deed) {
        switch(Doet(Nu)) {
            case Doet::Knielt: HeldKlinkt(N::landing_thud,Hier,.75,90.,.8); HeldKlinkt(N::reus_stap,Hier,.25,90.,1.4); Toon(EToon::Stofring,W.At,2.2); break;
            case Doet::Hangt: HeldKlinkt(N::boost_whoosh,Hier,.5,90.,.9*Var); if(W.H.ruimte<3.) Toon(EToon::Stofring,W.At-FVector(0.,0.,W.H.ruimte),1.4); break;
            case Doet::Zweeft: case Doet::Zeilt: HeldKlinkt(N::wagen_zeil_wapper,Hier,.35,50.,1.2*Var); HeldKlinkt(N::whoosh,Hier,.35,50.,.7*Var); break;
            case Doet::Vliegt: if(!S.Deed || S.Deed==int(Doet::Zit)) HeldKlinkt(N::whoosh,Hier,.30,50.,1.25*Var); break;
            case Doet::Loopt: if(S.Deed==int(Doet::Vliegt) || S.Deed==int(Doet::Zweeft) || S.Deed==int(Doet::Zeilt)) { HeldKlinkt(N::landing_thud,Hier,.30,50.,1.15*Var); Toon(EToon::Stofring,W.At,.9); } break;
            default: break;
        }
        S.Deed=Nu; S.Klapte=9.;
    }
    if(Nu==int(Doet::Zweeft)) { if(W.H.klapt<S.Klapte-.3 && S.Klapte<8.) HeldKlinkt(N::dier_vleugelklap,Hier,.5,60.,.8*Var); S.Klapte=W.H.klapt; }
    if(W.Pak==3 && Nu==int(Doet::Hangt)) {
        const double Hard=W.V.Size(),Duwt=FMath::Clamp(.35+Hard/40.+FMath::Max(0.,W.V.Z)*.04,0.,1.3); const FTransform Lijf(W.Was.GetRotation(),W.At);
        for(double E:{1.,-1.}) if(R.FRand()<Dt*30.) Effects.Emit(Lijf.TransformPosition(FVector(E*.17,-.26,1.05)),W.V*.55+Lijf.TransformVectorNoScale(FVector(0.,-.12*Hard,0.))+FVector(Any(-.5,.5),Any(-.5,.5),-5.5-2.*Duwt),FLinearColor(.72f,.93f,1.f,.5f),EIslandMask::Smoke,float(Any(.28,.5)),.05f,.34f,0.f);
    }
}
