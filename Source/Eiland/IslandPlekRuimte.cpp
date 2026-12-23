// The launch centre while he is there. Every planet beside the path has a note of its own: it lights up, spins and sings when he comes
// past, and whoever greets all eight gets fireworks. The big astronaut waves at him, and at every rocket that leaves.
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

void AIslandPilot::AnimatePlanets(double Dt)
{
    auto& S=Plek;
    if(!S.Planet[0]) return;
    const FVector Eye=Camera->GetComponentLocation()*.01, Here=S.PlanetAt[4];
    if(FVector::Dist2D(Eye,Here)>700.) { S.Tour=0; return; }
    const Pose& P=Game.Player();
    const FVector Me(P.x,P.y,P.z);
    auto& Dice=Effects.Random;
    const bool bNear=P.z<Ground+6.;
    static const FLinearColor Hues[]={{.75f,.68f,.62f,1.f},{1.f,.72f,.30f,1.f},{.25f,.62f,1.f,1.f},{1.f,.32f,.16f,1.f},{1.f,.66f,.38f,1.f},{1.f,.84f,.42f,1.f},{.42f,.95f,1.f,1.f},{.28f,.46f,1.f,1.f}};
    constexpr double Notes[]={0.,2.,4.,5.,7.,9.,11.,12.};
    S.TourAge+=Dt;
    if(S.TourAge>75.) S.Tour=0;
    for(int i=0;i<8;i++) {
        const double Off=FVector::Dist2D(Me,S.PlanetAt[i]);
        double& Age=S.PlanetAge[i]; Age+=Dt;
        if(Off>5.6) S.bGreeted[i]=false;
        if(bNear && Age>1.5 && Off<4.4 && !S.bGreeted[i]) {
            Age=0.; S.bGreeted[i]=true;
            Sounds.Play(ESound::chime_star,.6,0.,.72*FMath::Pow(2.,Notes[i]/12.));
            for(int k=0;k<18;k++) {
                const double A=k*PI/9.;
                Effects.Emit(S.PlanetAt[i]+FVector(FMath::Cos(A),FMath::Sin(A),Dice.FRandRange(-.4f,.6f))*1.3,FVector(FMath::Cos(A)*1.3,FMath::Sin(A)*1.3,Dice.FRandRange(.3f,1.7f)),Hues[i],EIslandMask::Core,1.3,.085,.0,.5,Dice.FRandRange(-4.f,4.f));
            }
            if(!S.Tour) S.TourAge=0.;
            S.Tour|=1<<i;
            if(S.Tour==255) {
                S.Tour=0; S.Wave=1.;
                Sounds.Play(ESound::fanfare_hero,.6); Sounds.Play(ESound::kids_yay,.4);
                Lore.Confetti=FMath::Max(Lore.Confetti,1.6);
                for(int k=0;k<5;k++) Heavens.Shells.Add({FVector(RocketX-60.+Dice.FRandRange(-14.f,14.f),RocketY+46.+k*7.,Ground+3.),Game.time+.4+k*.4,48.+k%3*9.,uint32(1+Dice.RandRange(1,1<<28))});
                Heavens.Launched+=5;
            }
        }
        const double Joy=FMath::Exp(-Age*1.5), Hop=Age<1.4?FMath::Abs(FMath::Sin(Age*7.))*FMath::Exp(-Age*2.6):0.;
        S.PlanetTurn[i]=FMath::Fmod(S.PlanetTurn[i]+Dt*(16.-i+Joy*560.),360.);
        S.Planet[i]->SetRelativeLocationAndRotation((S.PlanetAt[i]+FVector(0.,0.,.38*Hop))*100.,FRotator(0.,(i%2?180.:0.)+S.PlanetTurn[i],0.));
        S.Planet[i]->SetRelativeScale3D(FVector(1.+.14*Joy));
    }
    // ---- The astronaut: he sways in the wind, and waves when somebody comes or a rocket goes.
    if(!S.Spaceman || !S.Waver) return;
    const FVector Man=S.Spaceman->GetRelativeLocation()*.01;
    const bool bGreets=FVector::Dist2D(Me,Man)<62. || Game.space.stage==Spaceport::Rising || S.TourAge<4.;
    S.Wave+=((bGreets?1.:.16)-S.Wave)*(1.-FMath::Exp(-Dt*2.4));
    S.WavePhase=FMath::Fmod(S.WavePhase+Dt*(1.1+4.6*S.Wave),2.*PI);
    const double T=Game.time;
    S.Spaceman->SetRelativeRotation(FRotator(1.1*FMath::Sin(T*.9),270.+2.4*FMath::Sin(T*.37),.9*FMath::Sin(T*.71+1.)));
    S.Waver->SetRelativeRotation(FQuat(FVector::RightVector,FMath::DegreesToRadians(14.+(8.+17.*S.Wave)*FMath::Sin(S.WavePhase))));
}
