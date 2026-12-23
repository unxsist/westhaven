// The circuits while he drives there: the stands jump up where he comes past, the big screen shows his place or his name, and a pit box
// gives him a stop: drive in, stand still, and the crew washes the car, changes the wheels and waves him off.
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;

void AIslandPilot::AnimateRaces(double Dt)
{
    auto& S=Plek;
    const Pose& P=Game.Player();
    const FVector Eye=Camera->GetComponentLocation()*.01;
    const double Far[2]={FVector2D::Distance({Eye.X,Eye.Y},{TrackStartX,TrackStartY}),FVector2D::Distance({Eye.X,Eye.Y},{CircuitX,CircuitY})};
    const int Which=Far[0]<Far[1]?0:1;
    if(Far[Which]>760.) { S.bRace=false; if(S.PitLit>0.) { S.PitLit=0.; for(auto* Light:S.PitLamp) if(Light) Light->SetVisibility(false); } return; }
    auto& Dice=Effects.Random;
    // ---- The people. They cheer when he crosses the line, and wherever he comes past with some speed.
    if(Contest.finished!=S.RaceDone) { S.RaceDone=Contest.finished; S.RaceCheer=7.; Sounds.Play(ESound::crowd_cheer,.6); }
    S.RaceCheer=FMath::Max(0.,S.RaceCheer-Dt);
    S.RaceJoy+=(FMath::Clamp(S.RaceCheer*.5,0.,1.)-S.RaceJoy)*(1.-FMath::Exp(-Dt*(S.RaceCheer>0.?6.:1.2)));
    if(auto* Skin=S.RaceSkin[Which]) {
        const double Cx=Which?CircuitX:TrackStartX, Cy=Which?CircuitY:TrackStartY;
        const bool bPast=P.z<Ground+30. && (Game.active!=Foot || HornEcho>0.);
        Skin->SetScalarParameterValue(TEXT("Joy"),float(S.RaceJoy));
        Skin->SetScalarParameterValue(TEXT("Reach"),float(Game.active==Foot?20.:30.+FMath::Min(26.,FMath::Abs(P.speed)*.6)));
        Skin->SetVectorParameterValue(TEXT("Him"),bPast || Game.active==Foot?FLinearColor(float(P.x-Cx),float(P.y-Cy),0.f,0.f):FLinearColor(9999.f,9999.f,0.f,0.f));
    }
    // ---- The screens: the film of the stadium, with a page of their own.
    if(S.RaceBoards.Num() && Far[Which]<620.) {
        if(!S.Film) DrawPlekScreen();
        if(S.Film && !S.bRace) for(auto* Board:S.RaceBoards) Board->SetTextureParameterValue(TEXT("Map"),S.Film);
        if(!S.bRace) { S.bRace=true; S.PageAge=0.; S.NextDraw=0.; }
        S.Page=100; S.PageAge+=Dt; S.NextDraw-=Dt;
        if(S.NextDraw<=0.) { S.NextDraw=.05; DrawPlekScreen(); }
    }
    // ---- The lamps in the boxes slide along the row with him.
    {
        const FPlekShow::FRow* Row=nullptr; double Best=46.,Along=0.;
        for(const auto& R:S.Rows) {
            const FVector D(P.x-R.At.X,P.y-R.At.Y,0.);
            const double A=D|R.Along,I=D|R.In,Off=FMath::Max(FMath::Abs(A)-R.Half,FMath::Max(-I,I-9.));
            if(Off<Best && P.z<R.At.Z+4.) { Best=Off; Row=&R; Along=A; }
        }
        const double Was=S.PitLit,Want=Row?1.-FMath::SmoothStep(14.,38.,Best):0.;
        S.PitLit+=(Want-S.PitLit)*(1.-FMath::Exp(-Dt*4.)); if(S.PitLit<.004 && Want<=0.) S.PitLit=0.;
        for(int k=0;k<2;k++) if(auto* Light=S.PitLamp[k]) {
            if(S.PitLit<=0.) { if(Was>0.) Light->SetVisibility(false); continue; }
            if(Was<=0.) Light->SetVisibility(true);
            if(Row) Light->SetRelativeLocation((Row->At+Row->Along*FMath::Clamp(Along,3.-Row->Half,Row->Half-3.)+Row->In*(k?-5.2:4.2)+FVector(0.,0.,k?6.:3.9))*100.);
            Light->SetIntensity(float((k?90.:46.)*S.PitLit*(1.-.55*Game.weather.Night())));
        }
    }
    // ---- A stop in a pit box.
    S.PitRest=FMath::Max(0.,S.PitRest-Dt);
    const bool bCar=Game.active!=Foot && Game.Ride().kind==Kind::Car;
    const FPlekShow::FBox* In=nullptr;
    if(bCar && !Contest.Holding()) for(const auto& B:S.Boxes) if(FMath::Abs(P.x-B.At.X)<B.Half.X && FMath::Abs(P.y-B.At.Y)<B.Half.Y && FMath::Abs(P.z-B.At.Z)<3.) { In=&B; break; }
    if(!In) { S.PitAge=-1.; return; }
    if(S.PitAge<0.) { if(FMath::Abs(P.speed)<2.4 && S.PitRest<=0.) { S.PitAge=0.; S.PitRest=14.; } else return; }
    const double Was=S.PitAge; S.PitAge+=Dt;
    const auto Past=[&](double At) { return Was<=At && S.PitAge>At; };
    const FVector Me(P.x,P.y,P.z);
    const FVector Fore(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.),Side(-Fore.Y,Fore.X,0.);
    const double Long=Game.Ride().wheelbase*.5,Wide=Game.Ride().track*.5+.25;
    for(int k=0;k<4;k++) if(Past(.25+k*.42)) {
        // Wheel by wheel: the whirr of the gun, and sparks.
        const FVector At=Me+Fore*(k<2?Long:-Long)+Side*(k%2?Wide:-Wide)+FVector(0.,0.,.35);
        Sounds.Play(ESound::metal_clank,.42,k%2?.4:-.4,1.7+.1*k); Sounds.Play(ESound::whoosh,.3,k%2?.4:-.4,2.1);
        for(int i=0;i<16;i++) Effects.Emit(At,FVector(Dice.FRandRange(-1.4f,1.4f),Dice.FRandRange(-1.4f,1.4f),Dice.FRandRange(.6f,2.6f)),{1.f,.74f,.26f,1.f},EIslandMask::Core,.6,.035,.0,5.,0.);
    }
    if(S.PitAge<2.1) {
        // Foam and water: it comes out clean.
        Shine[Game.active].Mud=FMath::Max(0.,Shine[Game.active].Mud-Dt*1.2);
        if(int(S.PitAge*30.)!=int(Was*30.)) for(int i=0;i<2;i++) Effects.Emit(Me+Fore*Dice.FRandRange(-2.f,2.f)+Side*Dice.FRandRange(-1.1f,1.1f)+FVector(0.,0.,1.3),FVector(Dice.FRandRange(-.4f,.4f),Dice.FRandRange(-.4f,.4f),.7),{.92f,.97f,1.f,.55f},EIslandMask::Drop,1.2,.10,.25,-.2,0.);
    }
    if(Past(2.15)) {
        Sounds.Play(ESound::chime_win,.5); Sounds.Play(ESound::kids_yay,.4); Sounds.Play(ESound::applause_short,.45);
        Lore.Confetti=FMath::Max(Lore.Confetti,1.3); S.RaceCheer=FMath::Max(S.RaceCheer,3.);
        for(int i=0;i<26;i++) Effects.Emit(Me+FVector(Dice.FRandRange(-2.f,2.f),Dice.FRandRange(-1.6f,1.6f),Dice.FRandRange(.6f,1.8f)),FVector(0.,0.,Dice.FRandRange(.4f,1.4f)),{1.f,.88f,.45f,1.f},EIslandMask::Core,1.4,.06,.0,-.2,Dice.FRandRange(-3.f,3.f));
    }
}
