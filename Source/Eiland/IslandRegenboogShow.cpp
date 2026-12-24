// Regenboogbaai lives: boats that rock, the bell that swings, and the whale who waves back (IslandRegenboog.cpp says when). IslandRegenboog.inl puts them down.
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;
using VDoes=regenboog::Does;

void AIslandPilot::AnimateRegenboog(double Dt)
{
    auto& V=Regenboog; if(!V.Bell || Dt<=0.) return;
    const FVector Eye=Camera->GetComponentLocation()*.01,Mid(regenboog::LichtX,regenboog::LichtY,2.),Whale(regenboog::StaartX,regenboog::StaartY,0.);
    if(FVector::DistSquared2D(Eye,Mid)>320.*320.) return;
    const double T=Game.time;
    // ---- The boats rock, each in its own time.
    for(int K=0;K<8 && K<int(regenboog::Boats().size());K++) if(auto* One=V.Boats[K]) {
        const auto& B=regenboog::Boats()[size_t(K)]; const double Big=B.half>3.?.6:1.;
        One->SetWorldLocationAndRotation(FVector(B.x,B.y,.05*Big*FMath::Sin(T*1.1+K*1.9)-.02)*100.,FRotator(1.5*Big*FMath::Sin(T*.93+K*2.3),FMath::RadiansToDegrees(B.yaw),2.6*Big*FMath::Sin(T*1.27+K*1.1)));
    }
    // ---- Who comes to the rope: he himself on foot, and the friends in this world.
    TArray<regenboog::Someone,TInlineAllocator<9>> Who;
    if(const Pose& P=Game.Player(); Game.active==Foot && Game.riding<0) Who.Add({P.x,P.y,P.z}); else Who.Add({0.,0.,-99.});
    for(int K=0;K<Gevel.Others.Num() && K<8;K++) { const FVector& O=Gevel.Others[K]; Who.Add({O.X,O.Y,O.Z}); }
    V.Out.clear(); V.Life.Step(FMath::Min(Dt,.1),std::span<const regenboog::Someone>(Who.GetData(),size_t(Who.Num())),V.Out);
    const auto Sound=[&](ESound Which,double Gain,const FVector& At,double Rate,double Near=22.) { Sounds.PlayAt(Which,Gain,At-Eye,ViewYaw,Near,Rate); };
    const FVector Bell(regenboog::BelX,regenboog::BelY,regenboog::Deck+2.5);
    for(const regenboog::Event& E:V.Out) switch(E.what) {
    case VDoes::Ring: Sound(ESound::ship_bell,.75,Bell,1.,30.); Toon(EToon::Glitter,Bell,.5); break;
    case VDoes::Rise: Sound(ESound::whale_song,.7,Whale,1.15,60.); Toon(EToon::Bubbels,Whale+FVector(0.,0.,.1),1.4); Toon(EToon::Plons,Whale+FVector(0.,0.,.1),1.5); break;
    case VDoes::Wave: Sound(ESound::splash_small,.4,Whale,.9,30.); break;
    case VDoes::Slap: Sound(ESound::splash_big,.95,Whale,.75,45.); for(double A:{0.,1.6,3.1,4.7}) Toon(EToon::Plons,Whale+FVector(2.2*FMath::Cos(A),2.2*FMath::Sin(A)-1.5,.1),2.2); Sound(ESound::kids_yay,.35,Mid,1.05); break;
    case VDoes::Spout: Sound(ESound::whale_song,.8,Whale,.95,60.); Sound(ESound::splash_big,.45,Whale,1.4,40.); break;
    case VDoes::Gone: Toon(EToon::Bubbels,Whale+FVector(0.,0.,.1),1.2); Sound(ESound::splash_small,.3,Whale,.8,30.); break;
    }
    V.Bell->SetWorldRotation(FRotator(FMath::RadiansToDegrees(V.Life.swing),180.,0.));
    // ---- The tail: up out of the water, to and fro, and flat down on it.
    if(auto* Tail=V.Tail) {
        const bool bShow=V.Life.up>.01; if(Tail->IsVisible()!=bShow) Tail->SetVisibility(bShow);
        if(bShow) Tail->SetWorldLocationAndRotation((Whale+FVector(0.,0.,-3.7*(1.-V.Life.up)-.35*FMath::Max(0.,V.Life.lean)))*100.,FQuat(FVector::UpVector,PI)*FQuat(FVector::ForwardVector,-1.35*V.Life.lean)*FQuat(FVector::RightVector,.34*V.Life.sway));
    }
    if(auto* Back=V.Back) {
        const bool bShow=V.Life.back>.01; if(Back->IsVisible()!=bShow) Back->SetVisibility(bShow);
        if(bShow) {
            const FVector At=Whale+FVector(-2.+1.2*V.Life.back,3.,-1.15*(1.-V.Life.back)); Back->SetWorldLocationAndRotation(At*100.,FRotator(4.*FMath::Sin(T*1.1),-70.,2.*FMath::Sin(T*1.7)));
            // The fountain: drops and mist, higher than the light.
            if(V.Life.back>.97 && T>V.Next) { V.Next=T+.09; const FVector Hole=At+FRotator(0.,-70.,0.).RotateVector(FVector(2.15,0.,.4)); for(int n=0;n<3;n++) Toon(EToon::Plons,Hole+FVector(0.,0.,.9*n),1.1-.2*n); }
        }
    }
}
