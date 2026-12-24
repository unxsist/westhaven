// What keeps going by itself in the new places: the rocket with its fire, smoke and
// countdown, and the cranes that never stop working.
#include "IslandTaal.h"
#include "IslandGame.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"

using namespace island;

void AIslandPilot::AnimatePlaces(double Dt)
{
    const double T=Game.time;
    // Crane trolleys ride out over the ship and back, and wait a moment at both ends.
    for(auto& Item:Trolleys) {
        const double Round=FMath::Frac(T/52.+Item.Phase*.37);
        const double Out=Round<.4?FMath::SmoothStep(0.,.4,Round):Round<.5?1.:Round<.9?1.-FMath::SmoothStep(.5,.9,Round):0.;
        Item.Body->SetRelativeLocation(Item.Foot+FVector(-(11.+Out*24.)*100.,0.,3076.));
    }
    for(int i=0;i<Jibs.Num();i++) Jibs[i]->SetRelativeRotation(FRotator(0.,35.+80.*FMath::Sin(T*.09+i*2.)+24.*FMath::Sin(T*.031+i),0.));

    Spaceport& S=Game.space;
    AnimateRaket(Dt);                                                  // the rocket with its fire and its smoke: IslandRaketShow.cpp
    if(Countdown) {
        const int Left=FMath::CeilToInt(FMath::Max(0.,S.clock));
        const FString Line=S.stage==Spaceport::Waiting?FString::Printf(TEXT("%d:%02d"),(Left+20)/60,(Left+20)%60):
            S.stage==Spaceport::Counting?FString::FromInt(Left):S.stage==Spaceport::Rising?FString(TEXT("START!")):
            S.stage==Spaceport::Away?FString(TEXT("HOERA!")):FString(TEXT("LANDING"));
        if(Line!=BoardLine) { BoardLine=Line; Countdown->SetText(FText::FromString(taal::Zeg(Line))); }
    }
}

// The steam train of the sunny village: round the oval, a stop at the station, and off
// again. Every carriage rides on its own two points of the rails, and the rods really turn.
void AIslandPilot::AnimateTrain(double Dt)
{
    if(!Wagons.Num()) return;
    // Where it is follows from the clock of Game.dorp (IslandDorp.cpp), because he can ride along and two who play together see the same train.
    const dorp::Stoomtijd Steam=dorp::Stoom(Game.dorp.stoomklok); const double Speed=Steam.v,Rolled=Steam.om; FVector Chimney=FVector::ZeroVector;
    for(int i=0;i<Wagons.Num();i++) {
        const dorp::Punt P=dorp::Rijtuig(i,Game.dorp.stoomklok); Wagons[i]->SetRelativeLocationAndRotation(FVector(P.at.x,P.at.y,P.at.z)*100.,FRotator(0.,FMath::RadiansToDegrees(FMath::Atan2(P.ahead.y,P.ahead.x)),0.));
        if(i==0) Chimney=FVector(P.at.x+P.ahead.x*4.2,P.at.y+P.ahead.y*4.2,Ground+4.5);
    }
    for(const FAxle& Axle:Axles) Axle.Wheel->SetRelativeRotation(FQuat(FVector::XAxisVector,-FMath::Fmod(Rolled/Axle.Radius,2.*PI)));
    constexpr double Crank=.33, Wheel=.915, Long=2.95;
    const double Turn=FMath::Fmod(Rolled/Wheel,2.*PI);
    for(const FRods& Rod:Rods) {
        // The pin goes round with the driving wheel; the piston rod follows it to and fro.
        const double Py=-Crank*FMath::Sin(Turn+Rod.Phase), Pz=-Crank*FMath::Cos(Turn+Rod.Phase);
        const double Cross=-.35+Py+FMath::Sqrt(Long*Long-Pz*Pz);
        if(Rod.Coupling) Rod.Coupling->SetRelativeLocation(FVector(Rod.Side*.905,1.75+Py,Wheel+Pz)*100.);
        if(Rod.Crosshead) Rod.Crosshead->SetRelativeLocation(FVector(Rod.Side*1.05,Cross,Wheel)*100.);
        if(Rod.Connecting) Rod.Connecting->SetRelativeLocationAndRotation(FVector(Rod.Side*1.05,Cross,Wheel)*100.,FQuat(FVector::XAxisVector,-FMath::Asin(Pz/Long)));
    }
    // A puff for every stroke, thick when it pulls away, and a wisp while it waits.
    if(Dt>0. && Game.time>=NextChuff && FVector2D::DistSquared(FVector2D(Chimney.X,Chimney.Y),FVector2D(Game.Player().x,Game.Player().y))<600.*600.) {
        const auto Sample=[&](double A,double B){ return A+(B-A)*Effects.Random.FRand(); };
        const bool Works=Speed>.2 && Speed>=PuffWas-1.e-6;
        PuffWas=Speed; NextChuff=Game.time+(Works?FMath::Clamp(1.4/FMath::Max(1.,Speed),.1,.6):.5);
        const float Pale=float((Works?.82:.95)-.45*Game.weather.Night());
        Effects.Emit(Chimney,FVector(Sample(-.5,.5),Sample(-.5,.5),Works?Sample(3.4,5.4):1.4),FLinearColor(Pale,Pale,Pale,Works?.6f:.25f),EIslandMask::Smoke,Sample(2.2,3.6),Works?Sample(.8,1.3):.5,Sample(1.1,1.9),-.3,Sample(-.5,.5));
    }
}

// The trip to space: the station and the capsule show high up, the capsule brings him home and stays
// where it landed while he is near, and while he wears the suit the astronaut stands in his place.
void AIslandPilot::AnimateSpace(double Dt)
{
    const Spaceport& S=Game.space;
    const Pose& Me=Game.Player();
    const double High=Camera?Camera->GetComponentLocation().Z*.01:Me.z;
    SpaceSky=FMath::SmoothStep(2500.,7500.,FMath::Max(High,S.trip==Spaceport::Floating?Spaceport::StationZ:0.));
    const bool Up=SpaceSky>0. || S.trip==Spaceport::Floating;
    if(SpaceHull && SpaceHull->IsVisible()!=Up) SpaceHull->SetVisibility(Up,true);
    // The big wall of mission control counts down, then shows how high the rocket is; only while he is near.
    if(SpaceBoard[0] && SpaceBoard[1] && FVector2D::Distance(FVector2D(Me.x,Me.y),FVector2D(RocketX,RocketY+146.))<160.) {
        const bool Counting=S.stage==Spaceport::Counting;
        const FString Say[2]={Counting?FString::FromInt(FMath::CeilToInt(FMath::Max(.01,S.clock))):S.stage==Spaceport::Waiting?FString(TEXT("--")):FString(TEXT("START!")),
                              FString::Printf(TEXT("%d m"),FMath::RoundToInt(FMath::Max(0.,S.height)))};
        for(int k=0;k<2;k++) if(Say[k]!=SpaceBoardSays[k]) {
            SpaceBoardSays[k]=Say[k];
            SpaceBoard[k]->SetText(FText::FromString(taal::Zeg(Say[k])));
            if(k==0) {
                SpaceBoard[0]->SetWorldSize(Say[0].Len()>3?110.f:190.f);
                SpaceBoard[0]->SetTextRenderColor(Counting && S.clock<3.5?FColor(255,70,40):FColor(255,210,58));
            }
        }
    }
    // His own name on the station by his house, as he wrote it in the dressing room.
    if(HomeBoard && Saga.look.name!=HomeBoardSays) {
        HomeBoardSays=Saga.look.name;
        const FString Name=FString(UTF8_TO_TCHAR(HomeBoardSays.c_str())).ToUpper();
        const FString Say=Name.IsEmpty()?FString(TEXT("MIJN HUIS")):Name;
        HomeBoard->SetText(FText::FromString(taal::Zeg(Say)));
        HomeBoard->SetWorldSize(float(FMath::Min(80.,1000./FMath::Max(1,Say.Len()))));
    }
    if(SpaceSuit) {
        const bool Suited=S.suit && !S.Hidden() && Game.active==Foot && Cast2.bMissing;   // otherwise he wears it himself
        if(SpaceSuit->IsVisible()!=Suited) SpaceSuit->SetVisibility(Suited,true);
        if(Suited) {
            // A little waddle while he walks in it; floating, he tumbles the way he swims.
            const double Step=FMath::Min(1.,FMath::Abs(Me.speed)/2.)*(S.trip==Spaceport::Floating?0.:1.);
            const double Roll=FMath::RadiansToDegrees(Me.bank)+Step*6.*FMath::Sin(Game.time*9.);
            SpaceSuit->SetRelativeLocationAndRotation(FVector(Me.x,Me.y,Me.z+Step*.04*FMath::Abs(FMath::Sin(Game.time*9.)))*100.,
                FRotator(FMath::RadiansToDegrees(Me.pitch),FMath::RadiansToDegrees(Me.yaw),Roll));
        }
    }
}

bool AIslandPilot::InMissionControl() const
{
    const Pose& P=Game.Player();
    return Game.active==Foot && FMath::Abs(P.x-RocketX)<30. && P.y-RocketY>130. && P.y-RocketY<162. && P.z<Ground+14.;
}

// The launch he started with the big red button while he stood in mission control: at ignition the picture goes
// outside, low on the ground beside the pad, and then rises with the rocket, a little below and beside it, up
// through the clouds. About twenty seconds; any button (ReadInput) or the end brings him back where he stood,
// and the wall inside goes on showing the height. Never when he is aboard himself.
void AIslandPilot::LaunchCamera(double Dt)
{
    const Spaceport& S=Game.space;
    const auto Cut=[&] {
        if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    };
    if(S.presses!=LaunchPresses) { bLaunchArmed=S.presses>LaunchPresses && InMissionControl(); LaunchPresses=S.presses; }
    if(bLaunchArmed && S.stage==Spaceport::Counting && S.clock<Spaceport::Ignition) {
        bLaunchArmed=false;
        if(InMissionControl() && !S.Busy()) { LaunchCam=0.; Cut(); }
    }
    // Pressed while it was still being put together: it counts as soon as it is whole, and that launch is his too.
    if(S.stage!=Spaceport::Counting && !(S.stage==Spaceport::Waiting && S.pressed)) bLaunchArmed=false;
    if(LaunchCam>=0. && (S.Busy() || Game.active!=Foot || LaunchCam>LaunchLength || S.stage==Spaceport::Waiting || S.stage==Spaceport::Away)) { LaunchCam=-1.; bLaunchBack=true; }
    if(bLaunchBack) { bLaunchBack=false; Cut(); }
    if(LaunchCam<0.) return;
    LaunchCam+=Dt;
    const double T=LaunchCam;
    const FVector Body(RocketX,RocketY,Spaceport::Table+S.height+38.);       // the middle of the rocket
    // First on the ground south-south-east of the pad: the steam rolls out every way but south (IslandLive above), the
    // tower stands just clear to the right of the rocket and the pad's water tank further right (from the east the
    // tank is in front of it, from due south the tower is behind it). Then a crane shot from the same side that rises
    // with it, below it and looking up, so that at the end it goes into the clouds (their floor is at 2.1 km,
    // IslandWorld.cpp) right over the picture. Far enough out that the whole rocket (76 m) and its flame fit; closing
    // in on it, like a long lens, as it climbs away.
    FVector Low(RocketX+55.,RocketY+90.,0.);
    Low.Z=FMath::Max(0.,Terrain(Low.X,Low.Y))+1.7;
    const double Round=1.02+.02*T, Wide=112.+.02*S.height;
    const double Rise=-30.-40.*FMath::SmoothStep(300.,2000.,S.height);
    const FVector Beside=Body+FVector(FMath::Cos(Round)*Wide,FMath::Sin(Round)*Wide,Rise);
    const double Follow=FMath::SmoothStep(4.5,9.,T);
    FVector Eye=FMath::Lerp(Low,Beside,Follow);
    // It stays under the floor of the clouds (2.1 km), so that at the end the rocket goes up into them over the picture.
    Eye.Z=FMath::Clamp(Eye.Z,FMath::Max(0.,Terrain(Eye.X,Eye.Y))+1.5,1960.);
    const FVector Aim=Body-FVector(0.,0.,4.+8.*Follow);      // a little under the middle: the flame belongs in it
    Camera->SetWorldLocationAndRotation(Eye*100.,(Aim-Eye).Rotation());
    Camera->SetFieldOfView(float(FMath::Lerp(80.,70.,Follow)-26.*FMath::SmoothStep(1200.,2300.,S.height)));
    // The ground shakes while it lets go.
    if(const double Shake=(1.-Follow)*S.Thrust()*9.; Shake>.1)
        Camera->AddRelativeLocation(FVector(FMath::Sin(Game.time*67.)+FMath::Sin(Game.time*101.),FMath::Sin(Game.time*79.),FMath::Sin(Game.time*89.)+FMath::Sin(Game.time*113.))*Shake);
}
