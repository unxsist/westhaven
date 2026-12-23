// The pirate ship while he is there: the wheel that spins and fills the sails, the bell, the chest that opens with a fountain of gold,
// and the parrot on the rail that turns to him and flaps up when he comes close.
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandPiraat.inl"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;

void AIslandPilot::AnimateShip(double Dt)
{
    using namespace piraat_;
    auto& S=Plek;
    if(!S.Helm) return;
    const FVector Base(PirateX,PirateY,PirateZ), Eye=Camera->GetComponentLocation()*.01;
    const Pose& P=Game.Player();
    const FVector Me=FVector(P.x,P.y,P.z)-Base;
    if(FVector::Dist2D(Eye,Base)>700.) return;
    const double T=Game.time;
    auto& Dice=Effects.Random;
    if(Game.used>=0 && Game.used<int(Game.spots.size())) {
        const char* Id=Game.spots[Game.used].id;
        if(!FCStringAnsi::Strcmp(Id,"piratenroer")) {
            S.HelmSpin+=9.; S.Gust=1.; Sounds.Play(ESound::whoosh,.6,0.,.6); Sounds.Play(ESound::wood_smash,.10,0.,.5); Sounds.Play(ESound::seagull,.4,.4);
        } else if(!FCStringAnsi::Strcmp(Id,"scheepsbel")) {
            S.BellSwing=1.; if(Sounds.Has(ESound::ship_bell)) Sounds.Play(ESound::ship_bell,.8); else { Sounds.Play(ESound::fair_bell,.8,0.,.8); Sounds.Play(ESound::harbour_bells,.35); }
            S.ParrotUp=FMath::Max(S.ParrotUp,1.6);
        } else if(!FCStringAnsi::Strcmp(Id,"piratenkist") && S.ChestAge>6.) {
            S.ChestAge=0.; Sounds.Play(ESound::chest_open,.8); Sounds.Play(ESound::magic_sparkle,.6);
        }
    }
    // The wheel runs out by itself; the sails fill with it, and the whole ship creaks.
    S.HelmSpin*=FMath::Exp(-Dt*.9); S.HelmAngle+=S.HelmSpin*Dt; S.Gust=FMath::Max(0.,S.Gust-Dt/5.);
    S.Helm->SetRelativeRotation(FQuat(FVector::ForwardVector,S.HelmAngle+.05*FMath::Sin(T*.7)));
    if(S.Sails) S.Sails->SetScalarParameterValue(TEXT("Blow"),float(14.+46.*FMath::SmoothStep(0.,.5,S.Gust)));
    S.BellSwing*=FMath::Exp(-Dt*.8);
    if(S.Bell) S.Bell->SetRelativeRotation(FRotator(0.,0.,46.*S.BellSwing*FMath::Sin(T*6.2)+1.6*FMath::Sin(T*1.1)));
    // The chest: open while he stands there, and for a while after.
    const double Was=S.ChestAge; S.ChestAge+=Dt;
    const FVector Chest=Base+FVector(ChestX,ChestY,ChestZ);
    const double Want=S.ChestAge<9.?1.:0.;
    S.ChestOpen+=(Want-S.ChestOpen)*(1.-FMath::Exp(-Dt*(Want>0.?5.:2.)));
    if(S.ChestLid) S.ChestLid->SetRelativeRotation(FRotator(112.*S.ChestOpen+(Want>0.?6.*FMath::Exp(-S.ChestAge*3.)*FMath::Sin(S.ChestAge*14.):0.),0.,0.));
    if(S.ChestAge>.25 && S.ChestAge<2.6 && int(S.ChestAge*42.)!=int(Was*42.)) for(int i=0;i<3;i++) {
        // A fountain of coins that fall back on the deck.
        const double A=Dice.FRandRange(0.f,6.28f), R=Dice.FRandRange(.4f,2.2f);
        Effects.Emit(Chest+FVector(Dice.FRandRange(-.3f,.3f),Dice.FRandRange(-.5f,.5f),.8),FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,Dice.FRandRange(3.6f,6.f)),i?FLinearColor(1.f,.74f,.16f,1.f):FLinearColor(1.f,.93f,.6f,1.f),EIslandMask::Core,1.5,i?.075:.05,.0,9.,Dice.FRandRange(-6.f,6.f));
        if(i==0) Sounds.Play(ESound::coin_get,.10,Dice.FRandRange(-.4f,.4f),Dice.FRandRange(.9f,1.5f));
    }
    if(Was<1.1 && S.ChestAge>=1.1) { Lore.Confetti=FMath::Max(Lore.Confetti,1.); Sounds.Play(ESound::kids_yay,.35); }
    // The parrot.
    if(S.Parrot) {
        const FVector Perch(8.25,1.4,9.85), To=Me-Perch;
        const double Near=To.Size();
        if(Near<2.6 && S.ParrotUp<=0. && S.ParrotRest<=0.) { S.ParrotUp=2.6; S.ParrotRest=9.; if(Sounds.Has(ESound::parrot)) Sounds.Play(ESound::parrot,.6); else Sounds.Play(ESound::seagull,.5,0.,1.9); }
        S.ParrotRest=FMath::Max(0.,S.ParrotRest-Dt); S.ParrotUp=FMath::Max(0.,S.ParrotUp-Dt);
        const double Look=Near<14.?FMath::RadiansToDegrees(FMath::Atan2(To.Y,To.X)):180.+30.*FMath::Sin(T*.4);
        S.ParrotYaw+=FRotator::NormalizeAxis(Look-S.ParrotYaw)*(1.-FMath::Exp(-Dt*5.));
        const double Up=S.ParrotUp>0.?FMath::Sin(FMath::Min(1.,S.ParrotUp/2.6)*PI):0., Bob=FMath::Max(0.,FMath::Sin(T*2.3+2.*FMath::Sin(T*.31)))*.03;
        S.Parrot->SetRelativeLocationAndRotation((Base+Perch+FVector(.6*Up*FMath::Sin(T*5.),.6*Up*FMath::Cos(T*5.),1.3*Up+Bob))*100.,FRotator(Near<14.?6.*FMath::Sin(T*3.1):0.,S.ParrotYaw,18.*Up*FMath::Sin(T*22.)));
    }
}
