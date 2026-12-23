// The little world in the terminal as he sees and hears it: two toy trains with steam, his own ship and a pirate ship that sail along with whoever walks past the glass, and a volcano
// that smokes. The rules are in IslandWereld.h, the model in Tools/ship/wereld.py.
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandThuis.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;

// He knocks on the glass, or a friend does.
void AIslandPilot::WereldPress(int Who,const FVector& At)
{
    if(!Thuiswerk || !Thuiswerk->Wereldje.bBuilt) return;
    Thuiswerk->Wereldje.W.Press(Who?1:0,At.Y-LinerY);
    if(Who==0 && HomeOthers.Num() && HomeTold.Num()<16) HomeTold.Add({FName(TEXT("speel")),10u,At,0.f,0.f});
}

void AIslandPilot::AnimateWereld(double Dt)
{
    if(!Thuiswerk || !Thuiswerk->Wereldje.bBuilt) return;
    auto& T=Thuiswerk->Wereldje; Wereld& W=T.W; const FVector Ship(LinerX,LinerY,0.), Eye=Camera->GetComponentLocation()*.01-Ship;
    const bool bNear=Eye.X>0. && Eye.X<WereldLane[0] && Eye.Y>WereldFrom-45. && Eye.Y<WereldTo+45. && Eye.Z<30.;
    if(bNear!=T.bSeen) {
        T.bSeen=bNear; for(int I=0;I<2;I++) { for(auto* One:T.Cars[I]) if(One) One->SetVisibility(bNear); T.Ships[I]->SetVisibility(bNear); T.Wakes[I]->SetVisibility(bNear); }
    }
    if(!bNear || Dt<=0.) return;
    auto& Luck=Effects.Random; const Pose& P=Game.Player();
    std::vector<Wereld::Child> All;
    if(Game.riding<0) All.push_back({0,P.x-Ship.X,P.y-Ship.Y});                                // also from his car: she sails along with that too
    for(const FOther& Mate:HomeOthers) All.push_back({1+Mate.Who%80,Mate.At.X-Ship.X,Mate.At.Y-Ship.Y});
    W.Step(All,Dt);
    // ---- Two trains, each half a round behind the other.
    FVector Funnel[2]; bool bHill[2];
    for(int I=0;I<2;I++) for(int K=0;K<Wereld::Cars;K++) {
        const double S=W.Train(I)-K*Wereld::Gap; const auto A=Wereld::On(S+.12),B=Wereld::On(S-.12); const double Yaw=FMath::Atan2(A.y-B.y,A.x-B.x); const FVector At(.5*(A.x+B.x),.5*(A.y+B.y),WereldRail+.004*FMath::Sin(W.time*17.+K*2.1+I));
        T.Cars[I][K]->SetWorldLocationAndRotation((Ship+At)*100.,FRotator(0.,FMath::RadiansToDegrees(Yaw),0.));
        if(K==0) { Funnel[I]=Ship+At+FVector(FMath::Cos(Yaw)*.11,FMath::Sin(Yaw)*.11,.26); bHill[I]=A.hill; }
    }
    // ---- The ships, with a wake that grows with their speed.
    for(int I=0;I<2;I++) {
        const auto& Me=W.ships[I]; const double Bob=.008*FMath::Sin(W.time*1.7+I*2.), Fast=FMath::Abs(Me.v), Along=FMath::Sin(Me.yaw)*Me.v>=0.?1.:-1.;
        const FVector At=Ship+FVector(WereldLane[I],Me.y,WereldSea+.012+Bob);
        T.Ships[I]->SetWorldLocationAndRotation(At*100.,FQuat(FRotator(0.,FMath::RadiansToDegrees(Me.yaw),0.))*FQuat(FRotator(FMath::RadiansToDegrees(.012*FMath::Sin(W.time*1.3+I)+.010*FMath::Min(Fast,3.)*Along),0.,FMath::RadiansToDegrees(Me.roll+.02*FMath::Sin(W.time*1.1+I*3.)))));
        const double Much=FMath::Clamp(Fast*.55,.02,1.2);
        T.Wakes[I]->SetWorldTransform(FTransform(FRotator(0.,FMath::RadiansToDegrees(Me.yaw)+(Along<0.?180.:0.),0.),(At+FVector(0.,0.,.004-Bob))*100.,FVector(FMath::Clamp(.35+Much*.8,.35,1.3),.6+.5*Much,1.)));
    }
    // ---- What happened.
    for(const auto& E:W.events) {
        const FVector At(E.x,E.y,E.z); const double Loud=FMath::Clamp(1.15-FVector::Dist(At,Eye)/26.,0.,1.);
        const auto Hear=[&](ESound Which,double Gain,double Rate) { if(Loud*Gain>.015) Sounds.Play(Which,Gain*Loud,0.,Rate); };
        switch(E.what) {
        case Wereld::Event::Toot:
            Hear(E.side?ESound::ship_bell:ESound::horn_boat,.34,E.side?1.3:1.7); Hear(Klank(TEXT("ruit_tik"),ESound::ding),.18,.62);
            for(int I=0;I<9;I++) Effects.Emit(Ship+At+FVector(Luck.FRandRange(-.05f,.05f),Luck.FRandRange(-.4f,.4f),Luck.FRandRange(.0f,.15f)),FVector(0.,0.,Luck.FRandRange(.15f,.4f)),{1.f,.86f,.34f,1.f},EIslandMask::Halo,Luck.FRandRange(.5f,.9f),.022,0.,0.);
            break;
        case Wereld::Event::Whistle: { const ESound Own=Klank(TEXT("treintje_fluit"),ESound::train_horn); Hear(Own,.36,Own==ESound::train_horn?1.9:1.); T.NextSteam=0.; break; }
        case Wereld::Event::Fire: Hear(ESound::volcano_rumble,.40,1.5); break;
        case Wereld::Event::Greet:
            Hear(ESound::horn_boat,.3,1.7); Hear(ESound::ship_bell,.3,1.3); Hear(ESound::kids_yay,.3,1.1); AlbumAsk(TEXT("wereldje"),HomeOthers.Num()?0:-1,-1,.8);
            for(int I=0;I<16;I++) Effects.Emit(Ship+At+FVector(Luck.FRandRange(-.2f,.2f),Luck.FRandRange(-.5f,.5f),0.),FVector(0.,Luck.FRandRange(-.2f,.2f),Luck.FRandRange(.3f,.8f)),{1.f,.28f,.45f,1.f},EIslandMask::Halo,Luck.FRandRange(.8f,1.4f),.035,.01,0.);
            break;
        default: break;
        }
    }
    W.events.clear();
    // ---- Steam from the funnels, smoke and sparks from the volcano.
    if((T.NextSteam-=Dt)<=0.) {
        T.NextSteam=W.hurry>0.?.09:.20;
        for(int I=0;I<2;I++) if(!bHill[I] && FVector::Dist(Funnel[I]-Ship,Eye)<17.) Effects.Emit(Funnel[I],FVector(Luck.FRandRange(-.04f,.04f),Luck.FRandRange(-.04f,.04f),.28),{.96f,.97f,1.f,.55f},EIslandMask::Core,1.1,.026,.055,-.02);
    }
    if((T.NextPuff-=Dt)<=0. && FMath::Abs(Eye.Y-WereldFire[1])<20.) {
        const FVector Mouth=Ship+FVector(WereldFire[0],WereldFire[1],WereldFire[2]-.15); T.NextPuff=W.fire>0.?.05:.24;
        Effects.Emit(Mouth+FVector(Luck.FRandRange(-.07f,.07f),Luck.FRandRange(-.07f,.07f),0.),FVector(-.03,.05,W.fire>0.?.8:.34),{.36f,.30f,.32f,.6f},EIslandMask::Core,2.1,.06,.09,-.02);
        if(W.fire>0.) for(int I=0;I<3;I++) Effects.Emit(Mouth,FVector(Luck.FRandRange(-.55f,.55f),Luck.FRandRange(-.55f,.55f),Luck.FRandRange(1.1f,2.f)),FLinearColor(1.f,float(Luck.FRandRange(.25f,.6f)),.06f,1.f),EIslandMask::Halo,Luck.FRandRange(.7f,1.2f),.030,0.,2.2);
    }
    // ---- The rattle of the nearest train.
    { double Far=99.; for(int I=0;I<2;I++) if(!bHill[I]) Far=FMath::Min(Far,FVector::Dist(Funnel[I]-Ship,Eye)); const ESound Rattle=Klank(TEXT("treintje_rijdt"),ESound::Count); if(Rattle!=ESound::Count && Far<11.) Sounds.Hold(Rattle,.16*FMath::Square(1.-Far/11.),.7+.3*W.pace); }
}
