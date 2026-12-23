// The drilling tower on the platform at sea. He climbs the steps and hits the big red button: the block comes down with the turning pipe,
// the deck hums, and then a fountain with a rainbow shoots up through the tower while the crew cheers.
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandBoor.inl"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;

void AIslandPilot::AnimateRig(double Dt)
{
    using namespace boor_;
    auto& S=Plek;
    if(!S.DrillBlock) return;
    const FVector Well(RigX+TowerX,RigY+TowerY,RigDeck+FloorZ), Eye=Camera->GetComponentLocation()*.01;
    if(FVector::Dist2D(Eye,Well)>1500.) return;
    const Pose& P=Game.Player();
    auto& Dice=Effects.Random;
    const double T=Game.time, Loud=FMath::Exp(-FMath::Square(FVector::Dist(Eye,Well)/60.));
    if(Game.used>=0 && Game.used<int(Game.spots.size()) && !FCStringAnsi::Strcmp(Game.spots[Game.used].id,"boorknop") && S.DrillAge>13.) {
        S.DrillAge=0.; Sounds.Play(ESound::ding,.6,0.,.7); Sounds.Play(ESound::horn_truck,.35,0.,.8);
    }
    const double Was=S.DrillAge, A=(S.DrillAge+=Dt);
    // Down in five seconds, a while on the bottom, and slowly up again. Left alone it dips a little, so there is always something moving.
    const double Down=FMath::SmoothStep(0.,5.,A)*(1.-FMath::SmoothStep(10.,18.,A)), Idle=.5+.5*FMath::Sin(T*.21);
    const double High=FMath::Lerp(22.5-3.*Idle,2.6,Down), Turn=Down>0.?FMath::SmoothStep(0.,1.6,A)*(1.-FMath::SmoothStep(8.5,11.,A)):0.;
    S.DrillTurn=FMath::Fmod(S.DrillTurn+Dt*(26.+Turn*900.),360.);
    const FVector Block=Well+FVector(0.,0.,High);
    S.DrillBlock->SetRelativeLocation(Block*100.);
    // The pipe stands in the block; what is under the deck nobody sees.
    if(S.DrillPipe) S.DrillPipe->SetRelativeLocationAndRotation(Block*100.,FRotator(0.,S.DrillTurn,0.));
    // The lamps on the tower light up when he comes, and run while it drills.
    const bool bHere=FVector(P.x-Well.X,P.y-Well.Y,P.z-Well.Z).Size()<70.;
    if(S.DrillLamps) {
        S.DrillLamps->SetVectorParameterValue(TEXT("At"),FLinearColor(float(Well.X),float(Well.X-60.+FMath::Fmod(T*70.,120.)),60.f,0.f));
        S.DrillLamps->SetScalarParameterValue(TEXT("Near"),bHere?float(.55+.45*FMath::Sin(T*(Turn>.05?11.:2.2))):0.f);
    }
    if(Turn>.01) {
        if(Sounds.Has(ESound::drill_rig)) Sounds.Hold(ESound::drill_rig,.6*Turn*Loud,.8+.2*Turn);
        else Sounds.Hold(ESound::boat_motor,.5*Turn*Loud,.55+.2*Turn);
        Sounds.Hold(ESound::volcano_rumble,.35*Turn*Loud,1.1);
        if(Loud>.3) Wreck.Jolt=FMath::Max(Wreck.Jolt,.035*Turn);
        if(int(A*24.)!=int(Was*24.)) Effects.Emit(Well+FVector(Dice.FRandRange(-.5f,.5f),Dice.FRandRange(-.5f,.5f),.3),FVector(Dice.FRandRange(-2.f,2.f),Dice.FRandRange(-2.f,2.f),Dice.FRandRange(1.f,3.f)),
            FLinearColor(1.f,.72f,.3f,1.f),EIslandMask::Core,.5,.05,0.,9.);
    }
    if(Was<5.6 && A>=5.6) {
        Sounds.Play(ESound::splash_big,.8*Loud); Sounds.Play(ESound::kids_yay,.5*Loud); Sounds.Play(ESound::chime_win,.45*Loud);
        Lore.Confetti=FMath::Max(Lore.Confetti,1.6);
    }
    // The fountain: clear water in all colours, straight up through the crown of the tower, that falls down round it.
    if(A>5.4 && A<11.) {
        const double Force=FMath::SmoothStep(5.4,6.2,A)*(1.-FMath::SmoothStep(9.4,11.,A));
        Sounds.Hold(ESound::waterfall,.55*Force*Loud,1.25);
        if(int(A*60.)!=int(Was*60.)) for(int i=0;i<4;i++) {
            const double Way=Dice.FRandRange(0.f,6.28f), Out=Dice.FRandRange(.3f,3.4f);
            const FLinearColor Hue=FLinearColor::MakeFromHSV8(uint8(int(T*70.+i*24)%256),110,255);
            Effects.Emit(Well+FVector(0.,0.,12.),FVector(FMath::Cos(Way)*Out,FMath::Sin(Way)*Out,Force*Dice.FRandRange(17.f,24.f)),FLinearColor(Hue.R,Hue.G,Hue.B,.75f),i%2?EIslandMask::Drop:EIslandMask::Spray,3.,i%2?.13:.5,i%2?0.:.7,11.);
        }
        // And before his eyes: a ring of seven jets round the turning pipe, each in a colour of the rainbow.
        if(int(A*60.)!=int(Was*60.)) for(int i=0;i<7;i++) {
            const double Way=i*2.*PI/7.+.3, Up=Force*(6.4+1.5*FMath::Sin(A*3.+i*.9))*Dice.FRandRange(.9f,1.04f), C=FMath::Cos(Way), N=FMath::Sin(Way);
            const FLinearColor Hue=FLinearColor::MakeFromHSV8(uint8(i*36),190,255);
            Effects.Emit(Well+FVector(C*1.9,N*1.9,.15),FVector(C*1.1+Dice.FRandRange(-.2f,.2f),N*1.1+Dice.FRandRange(-.2f,.2f),Up),FLinearColor(Hue.R,Hue.G,Hue.B,.85f),EIslandMask::Drop,1.25,.17,.05,9.8);
        }
    }
}
