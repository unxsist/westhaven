// The nodding pumps in the desert and the gas
// flares. Nothing here touches the simulation: it only has to look like fun.
#include "IslandGame.h"
#include "IslandPace.h"
#include "Camera/CameraComponent.h"

using namespace island;

void AIslandPilot::AnimateRides(double Dt)
{
    const double T=Game.time;
    const FVector Eye=Camera->GetComponentLocation()*.01;
    { PACE(Fair); AnimateFair(Dt); }
    if(Pumps.Num() && FVector::Dist2D(Eye,Pumps[0].Hub)<1200.) for(const FPump& Each:Pumps) {
        const double Turn=2.*PI*(T/Each.Period)+Each.Phase, Nod=FMath::DegreesToRadians(18.)*FMath::Sin(Turn);
        Each.Beam->SetRelativeRotation(FRotator(-FMath::RadiansToDegrees(Nod),0.,0.));
        Each.Crank->SetRelativeRotation(FQuat(FVector::YAxisVector,FMath::Fmod(Turn,2.*PI)));
        const FVector Low=Each.Pin+FVector(-.803*FMath::Cos(Turn),0.,.803*FMath::Sin(Turn));
        const FVector High=Each.Hub+FVector(-2.6*FMath::Cos(Nod)+.02*FMath::Sin(Nod),0.,2.6*FMath::Sin(Nod)+.02*FMath::Cos(Nod));
        const FVector Rod=High-Low;
        Each.Link->SetRelativeLocationAndRotation(Low*100.,FRotator(-FMath::RadiansToDegrees(FMath::Atan2(Rod.X,Rod.Z)-FMath::Atan2(.803,3.12)),0.,0.));
    }
    if(Dt>0. && T>=NextTorch) {
        NextTorch=T+.07;
        using Mask=EIslandMask;
        const auto Sample=[&](double A,double B){ return A+(B-A)*Effects.Random.FRand(); };
        for(const FVector& Fire:Torches) {
            const double Far=FVector::Dist(Eye,Fire);
            if(Far>1500.) continue;
            if(FVector::DistSquared2D(Fire,FVector(RigX,RigY,0.))<1600.) { RigFlame(Fire,Far); continue; }       // the oil rig: he turns at its valves
            Effects.Emit(Fire+FVector(Sample(-.3,.3),Sample(-.3,.3),0.),FVector(Sample(.4,1.6),Sample(-.5,.5),Sample(4.5,7.5)),
                FLinearColor(1.f,float(Sample(.3,.62)),.07f,.75f),Mask::Core,Sample(.5,.95),Sample(1.3,2.1),-.9,0.,Sample(-2.,2.));
            if(Effects.Random.FRand()<.22) Effects.Emit(Fire+FVector(.8,0.,5.),FVector(Sample(1.,2.2),Sample(-.5,.5),Sample(2.4,3.6)),
                FLinearColor(.2f,.19f,.18f,.3f),Mask::Smoke,Sample(3.5,6.),Sample(1.2,1.9),1.1,0.,Sample(-.3,.3));
            if(Far<700. && Effects.Random.FRand()<.3) Flare(Fire+FVector(0.,0.,2.),FLinearColor(1.f,.5f,.16f),5200.,70.,.3);
        }
    }
}
