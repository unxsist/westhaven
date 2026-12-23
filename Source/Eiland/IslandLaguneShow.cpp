// The jury of the diving tower in the lagoon: IslandLagune.cpp says what they think of it, this file lets the three pelicans look, hop, hold up their cards
// and jump in themselves. IslandLagune.inl puts them down.
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;
using LSays=lagune::Says;

void AIslandPilot::AnimateLagune(double Dt)
{
    auto& L=Lagune; if(!L.Bird[0] || Dt<=0.) return;
    const FVector Eye=Camera->GetComponentLocation()*.01,Mid(lagune::TowerX,lagune::TowerY+8.,2.);
    if(FVector::DistSquared2D(Eye,Mid)>170.*170.) return;
    // ---- Who dives: he himself, and the friends in this world.
    TArray<lagune::Swimmer,TInlineAllocator<9>> Who;
    if(const Pose& P=Game.Player(); Game.active==Foot && Game.riding<0) Who.Add({P.x,P.y,P.z,Game.salto>0.,0});
    for(int K=0;K<Gevel.Others.Num() && K<8;K++) { const FVector& O=Gevel.Others[K]; Who.Add({O.X,O.Y,O.Z,false,K+1}); }
    L.Out.clear(); L.Jury.Step(FMath::Min(Dt,.1),std::span<const lagune::Swimmer>(Who.GetData(),size_t(Who.Num())),L.Out);
    const auto Judges=lagune::Judges(); const double T=Game.time;
    const auto Ring=[&](ESound Which,double Gain,const FVector& At,double Rate,double Near=18.) { Sounds.PlayAt(Which,Gain,At-Eye,ViewYaw,Near,Rate); };
    const auto Seat=[&](int K) { const lagune::Judge& J=Judges[size_t(K)]; return FVector(J.x,J.y,J.z); };
    for(const lagune::Event& E:L.Out) switch(E.what) {
    case LSays::Splash:
        Ring(ESound::splash_big,.35+.09*(E.points-6),Mid,1.15-.05*(E.points-6)); Ring(ESound::drum_fill,.34,Seat(1),1.15); L.Best=0; break;
    case LSays::Card: {
        const FVector At=Seat(E.judge)+FVector(0.,0.,1.2); L.Best=FMath::Max(L.Best,E.points);
        Ring(ESound::pop,.5,At,.9+.12*E.judge); Ring(Sounds.Has(ESound::dier_ooievaar)?ESound::dier_ooievaar:ESound::duck_quack,.42,At,1.12-.14*E.judge);
        if(E.points==10) { Toon(EToon::Confetti,At+FVector(0.,0.,.6),.7); Ring(ESound::chime_star,.4,At,1.+.1*E.judge); } else Toon(EToon::Glitter,At+FVector(0.,0.,.6),.4);
        // The last card: the people on the deck have seen it as well.
        if(E.judge==2) { Ring(L.Best>=9?ESound::crowd_cheer:ESound::applause_short,.30+.05*(L.Best-6),FVector(lagune::PlazaX,lagune::PlazaY,3.),1.05,40.); if(L.Best>=9) Ring(ESound::kids_yay,.4,Mid,1.1); }
        break; }
    case LSays::Together: Ring(ESound::chime_win,.6,Mid,1.); for(int K=0;K<3;K++) Toon(EToon::Hartjes,Seat(K)+FVector(0.,0.,1.8),.6); break;
    case LSays::Dive: Ring(ESound::whoosh,.4,Seat(E.judge),1.3); Ring(ESound::duck_quack,.5,Seat(E.judge),.8); L.bWet[E.judge]=false; break;
    case LSays::Back: Ring(ESound::splash_small,.3,Seat(E.judge),1.3); Toon(EToon::Veren,Seat(E.judge)+FVector(0.,0.,.7),.5); break;
    }
    // ---- The birds: they look at him when he is near, doze when he is not, hop for a good one, and now and then one goes in itself.
    const Pose& Him=Game.Player();
    for(int K=0;K<3;K++) {
        const lagune::Judge& J=Judges[size_t(K)]; FVector At(J.x,J.y,J.z); double Pitch=0.,Roll=0.;
        const double Dx=Him.x-J.x,Dy=Him.y-J.y,Near=FMath::Sqrt(Dx*Dx+Dy*Dy),Rest=FMath::RadiansToDegrees(J.yaw);
        // Not further round than a neck and a pole allow: it turns its whole self, at its own pace.
        const double Want=Near<34. && Near>.6?FMath::Clamp(FMath::FindDeltaAngleDegrees(Rest,FMath::RadiansToDegrees(FMath::Atan2(Dy,Dx))),-100.,100.):20.*FMath::Sin(T*.21+K*2.1);
        L.Turn[K]=FMath::FInterpTo(L.Turn[K],Want,Dt,2.2+.4*K); double Yaw=Rest+L.Turn[K];
        const double Breath=FMath::Sin(T*(1.7+.2*K)+K*1.3); Pitch=1.6*Breath+(Near>34.?-6.:0.); Roll=1.2*FMath::Sin(T*.9+K*2.);
        if(const double H=L.Jury.Hops(K);H>0.) { At.Z+=.22*FMath::Abs(FMath::Sin(H*PI/.4)); Roll+=9.*FMath::Sin(H*TWO_PI/.8); }
        if(const double D=L.Jury.Dives(K);D>0.) {
            // Up and over, head down into the water; there it bobs and shakes; and with a few beats of its wings back on its pole.
            const FVector Out(FMath::Cos(J.yaw)*3.6,FMath::Sin(J.yaw)*3.6,0.); const double Low=-.12-J.z;
            Yaw=Rest;
            if(D<.24) { const double S=D/.24; At+=Out*S; At.Z+=Low*S*S+1.5*FMath::Sin(PI*S)*(1.-.4*S); Pitch=30.*(1.-S)-105.*S*S; }
            else if(D<.62) { const double S=(D-.24)/.38; At+=Out; At.Z+=Low-.75*FMath::Exp(-S*7.)+.05*FMath::Sin(T*5.); Pitch=-75.*FMath::Exp(-S*8.); Roll=S>.5?16.*FMath::Sin(T*22.)*(1.-S):0.; Yaw+=180.*FMath::SmoothStep(0.,1.,S); }
            else { const double S=(D-.62)/.38,E=FMath::SmoothStep(0.,1.,S); At+=Out*(1.-E); At.Z+=Low*(1.-E)+1.1*FMath::Sin(PI*S)+.09*FMath::Sin(T*26.)*(1.-S); Pitch=22.*FMath::Sin(PI*S); Yaw+=180.+180.*FMath::SmoothStep(.6,1.,S); }
            if(D>=.24 && !L.bWet[K]) { L.bWet[K]=true; Toon(EToon::Plons,FVector(At.X,At.Y,.1),1.1); Ring(ESound::splash_big,.5,At,1.2); }
        }
        // (The model looks along its own x; a figure that is put down by hand is turned as in Solo.)
        const FQuat Q(FRotator(Pitch,Yaw,Roll)); L.Bird[K]->SetWorldLocationAndRotation(At*100.,Q);
        // The card comes up from behind its wing, a little too far, and falls back.
        const double U=L.Jury.Up(K); const int Points=L.Jury.Card(K);
        for(int n=0;n<5;n++) if(auto* Card=L.Card[K][n]) {
            const bool bShow=U>.01 && Points==n+6; if(Card->IsVisible()!=bShow) Card->SetVisibility(bShow); if(!bShow) continue;
            const double Over=U<1.?1.10*FMath::Sin(U*PI*.5)*(1.+.12*FMath::Sin(U*PI)):1.; const double Lean=-150.*(1.-FMath::Min(1.12,Over))+3.*FMath::Sin(T*3.+K);
            Card->SetWorldLocationAndRotation((At+Q.RotateVector(FVector(.16,.40,.48)))*100.,Q*FQuat(FRotator(0.,0.,Lean)));
        }
    }
}
