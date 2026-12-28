// The garage: the ride he looks at drives in, stops on the turntable and turns round there. Cars stand in the hall,
// planes and helicopters in the hangar, boats lie at the quay. IslandHall.inl builds the three.
#include "IslandGame.h"
#include "IslandBlokRitShow.h"
#include "IslandFittings.h"
#include "IslandShine.h"
#include "Camera/CameraComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;

namespace hall
{
constexpr double Turned=188.;          // the way it faces when it arrives: to him, and a little to the side
constexpr double Pace=15.;             // degrees a second of the turntable
constexpr float Whole=-1.e6f;          // where the sweep of a new colour is when there is none

FLinearColor Tone(int C) { return FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)); }
double Out(double u) { const double Left=1.-FMath::Clamp(u,0.,1.); return Left*Left*Left; }
}

void AIslandPilot::CloseHall()
{
    if(Hall.Root) Hall.Root->SetVisibility(false,true);
    for(auto& R:Stock) for(auto* Coat:R.Coat) if(Coat) Coat->SetScalarParameterValue(TEXT("Sweep"),hall::Whole);
    for(int Slot=1;Slot<VehicleCount;Slot++) Shine[Slot].Model=-1;     // the lamps are told again what to do
    Hall.Shown=Hall.Where=-1; Hall.Sweep=1.;
}

void AIslandPilot::PoseShowroom(double Dt)
{
    auto& H=Hall;
    ShelfSwap+=Dt; H.Hum+=Dt;
    const int Chosen=Shelf[ShelfIndex];
    const Model& M=ModelAt(Chosen);
    const bool Fresh=H.Shown!=Chosen;
    for(int i=1;i<Stock.Num();i++) if(Stock[i].Root && (Stock[i].Root->IsVisible()!=(i==Chosen) || (Fresh && i==Chosen))) {
        Stock[i].Root->SetVisibility(i==Chosen,true);
        if(i==Chosen) {
            if(Stock[i].Seat) Stock[i].Seat->SetVisibility(false,true);
            for(auto* Lamp:Stock[i].Beacon) if(Lamp) Lamp->SetVisibility(false);
        }
    }
    GarageShown=-1;
    FRig& R=Stock[Chosen];
    const bool Works=R.Kind!=0, Balloon=!FCStringAnsi::Strcmp(M.id,"Balloon");
    // Our own boats turn on their whole length, and the mast of the yacht wants a step back.
    const bool Sub=!FCStringAnsi::Strcmp(M.id,"Duikboot"),Sails=!FCStringAnsi::Strcmp(M.id,"Sail"),Ferries=!FCStringAnsi::Strcmp(M.id,"Ferry");
    const double Size=Ferries?32.:Sails?14.:M.wagen?wagen::Reach(M):FMath::Max(M.length,M.width);
    const int Where=M.kind==Kind::Boat?2:M.kind==Kind::Car?0:1;
    using S=ESound;

    // ---- Another ride: it comes in from the back, and what stood here makes room for it.
    if(Fresh) {
        H.Shown=Chosen; H.Hum=0.; H.Sweep=1.; H.Blink=9.;
        ShelfSwap=0.; ShelfTime=0.;
        for(auto* Coat:R.Coat) if(Coat) Coat->SetScalarParameterValue(TEXT("Sweep"),hall::Whole);
        if(Where!=H.Where) {
            H.Where=Where;
            H.Root->SetVisibility(true,false);
            for(int k=0;k<3;k++) H.Place[k]->SetVisibility(k==Where,true);
            if(Where==0) Sounds.Play(S::door_slide,.22,0.,1.15);
        }
        Sounds.Play(S::whoosh,.2,.2,Where==2?.8:1.05);
        // A jumbo needs a bigger hangar, and a balloon none.
        if(Where==1) {
            const bool Giant=Size>30.;
            H.Place[1]->SetRelativeScale3D(FVector(Giant?1.75:1.));
            H.Roof->SetVisibility(!Balloon,true);
            for(int k=2;k<FHall::Visitors;k++) if(H.Stand[k]) H.Stand[k]->SetVisibility(Size<21. && !Balloon,true);
        }
        if(Where==2) H.Pier->SetRelativeLocation(FVector(0.,Size*52.+110.,0.));
    }

    // Showing a parent recursively also reveals the hidden transformation
    // parts. Restore a clean display pose even when revisiting the same ride.
    if(M.kind==Kind::Car) SettleBody(R.Body,R.Rest,nullptr);
    if(R.Wagen.Tilt && UIslandBlokRitShow::Van(M.id)) { wagen::Show Toont; Toont.open=1.; const double Beurt=FMath::Fmod(ShelfSwap,11.); Toont.boom=Beurt>2.6 && Beurt<5.4?.5:Beurt>6.5?.25:0.; PoseWagen(R,{},Dt,&Toont); }      // the block robot folds out, waves and dances a little
    if(M.shifts && M.trick!=Trick::Gift) {
        for(int k=0;k<2;k++) if(R.Wing[k]) {
            R.Wing[k]->SetVisibility(true,true);
            R.Wing[k]->SetRelativeScale3D(FVector(1.));
            R.Wing[k]->SetRelativeRotation(FRotator(0.,0.,k?2.:-2.));
            R.Float[k]->SetVisibility(false,true);
        }
        for(int j=0;j<4;j++) if(R.Axle[j]) {
            R.Axle[j]->SetRelativeLocation(R.Hub[j]);
            R.Glow[j]->SetVisibility(false,true);
        }
    }

    // ---- The colour: a new one runs over it from nose to tail behind a line of light.
    const int His=ShelfPaint>=0 || !Shelf.IsValidIndex(ShelfIndex)?-1:CadeauVerf(Shelf[ShelfIndex]), Tint=ShelfPaint>=0?PaintAt(ShelfPaint):His>=0?His:M.paint;
    if(R.Paint!=Tint) {
        const int Old=R.Paint;
        R.Paint=Tint;
        const bool Sweeps=!Fresh && Old>=0 && ShelfSwap>.2;
        for(auto* Coat:R.Coat) if(Coat) {
            Coat->SetVectorParameterValue(TEXT("From"),hall::Tone(Sweeps?Old:Tint));
            Coat->SetVectorParameterValue(R.CoatParam,hall::Tone(Tint));
        }
        if(Sweeps) { H.Sweep=0.; Sounds.Play(S::magic_sparkle,.26,0.,1.2); Sounds.Play(S::whoosh,.12,0.,1.5); }
    }
    if(H.Sweep<1. || Fresh) {
        H.Sweep=Fresh?1.:FMath::Min(1.,H.Sweep+Dt*1.7);
        const float At=H.Sweep>=1.?hall::Whole:float((.62-1.24*FMath::SmoothStep(0.,1.,H.Sweep))*Size*100.);
        for(auto* Coat:R.Coat) if(Coat) Coat->SetScalarParameterValue(TEXT("Sweep"),At);
    }

    R.Turn=FMath::Fmod(R.Turn+Dt*(420.+900.*FMath::Exp(-ShelfSwap*1.5)),360.);
    for(int k=0;k<2;k++) if(R.Spin[k]) {
        const double A=R.Turn*(k?1.9:1.);
        R.Spin[k]->SetRelativeRotation(R.SpinAxis[k]==1?FRotator(0.,A,0.):R.SpinAxis[k]==2?FRotator(0.,0.,A):FRotator(A,0.,0.));
    }

    // ---- Where it is. It comes from the back, brakes, and only then the turntable starts.
    if(R.Kind) { R.bPosed=false; PoseMachine(R,-1,0.); }
    // Far enough away for its length, and in the hall for its height as well: the names and icons are above and below it.
    const Fitting* Fits=Where==0 && !Works?FittingOf(M.body?M.body:M.id):nullptr;
    const double Height=Fits?Fits->high[2]+(R.Toy?1.1:0.):Sub?3.1:Sails?8.:Ferries?9.8:M.wagen?wagen::Tall(M.id):0.;
    const double Range=Works?(R.Kind==Work::Digger?17.5:R.Kind==Work::Crane?18.5:R.Kind==Work::Garbage?16.5:14.5):FMath::Clamp(FMath::Max(Size*1.28+(M.wagen?2.9:4.5),Height*(M.wagen?3.4:4.5)),M.wagen?4.6:9.5,52.);          // a skateboard is small: he comes nearer
    const double Takes=Where==2?1.25:M.kind==Kind::Heli?1.15:M.kind==Kind::Plane?1.05:.82;
    const double Come=ShelfSwap/Takes, Left=hall::Out(Come);
    ShelfTime+=Dt*FMath::SmoothStep(Takes*.9,Takes+1.1,ShelfSwap);
    const double Heading=hall::Turned+ShelfTime*hall::Pace;
    const FTransform Frame(FRotator(0.,HallYaw,0.),FVector(HallX,HallY,Where==2?.05:HallFloor+(Where==0?.05:0.))*100.);
    const FVector Ahead=FRotator(0.,Heading,0.).Vector();
    FVector At=-Ahead*Left*(Where==0?13.:Where==1?Range*.8:Range*1.05)*100.;
    double Nose=0., Roll=0.;
    const double Since=FMath::Max(0.,ShelfSwap-Takes);
    if(M.kind==Kind::Car) At.Z-=WheelOrigin(M)*100.;                 // the older bodies stand a little higher in their own frame
    if(Where==0) Nose=-1.9*FMath::Sin(PI*FMath::Clamp((Come-.45)/.55,0.,1.))+.9*FMath::Exp(-Since*5.)*FMath::Sin(Since*15.);
    else if(M.kind==Kind::Heli) { At=FVector(0.,0.,Left*Range*62.); Roll=5.*Left; }
    if(Where==2) {
        const double T=Game.time;
        At.Z+=5.*FMath::Sin(T*1.1)+3.*FMath::Sin(T*1.83+1.);
        Nose=6.5*Left+1.1*FMath::Sin(T*.93); Roll=1.6*FMath::Sin(T*.71+.4)/(1.+Size*.06);
    }
    if(R.Axle[0]) for(int j=0;j<6;j++) if(R.Axle[j] && M.kind==Kind::Car)
        R.Axle[j]->SetRelativeRotation(FRotator(FMath::RadiansToDegrees(Left*13./FMath::Max(.2,M.wheel))*(M.shifts?0.:1.),0.,0.));
    Rides[Garage]->SetRelativeTransform(FTransform(FRotator(Nose,Heading,Roll),At)*Frame);
    if(M.wagen) WagenHall(R,Left*13.,Since,Dt);
    if(H.Table) H.Table->SetRelativeRotation(FRotator(0.,ShelfTime*hall::Pace,0.));

    // Its lamps burn. It brakes as it comes in, and winks twice when it stands still.
    H.Blink+=Dt;
    if(Where==0 && ShelfSwap>Takes+.15 && ShelfSwap-Dt<=Takes+.15) { H.Blink=0.; Sounds.Play(S::ding,.10,0.,1.9); }
    const float Wink=H.Blink<.62 && FMath::Frac(H.Blink/.31)<.5?1.f:0.f;
    const float Say[shine::Count]={.55f,Where==0 && Come>.3 && Come<1.25?1.f:0.f,.7f,0.f,Wink,Wink,0.f,1.f};
    shine::Tell(Rides[Garage],Say);

    // ---- The picture: low, with the ride above the row of buttons and the bay behind it.
    const bool Tall=Works || Balloon;
    const double Lift=Tall?7.5:FMath::Clamp(50.*Height/Range-3.7,1.6,7.5);
    const FVector Aim=Frame.TransformPosition(FVector(0.,-Range*9.,Range*Lift));
    const FVector Eye=Frame.TransformPosition(FVector(-Range*100.,-Range*9.,Range*(Tall?17.5:12.8+(Lift-1.6)*.6)));
    Camera->SetWorldLocationAndRotation(Eye,(Aim-Eye).Rotation());
    Camera->SetFieldOfView(52.f);
    Camera->PostProcessSettings.MotionBlurAmount=0.f;
    // By day the sun does most of the work. After dark the camera opens up, so the lamps step back as much.
    static const FVector From[]={{-.75,-.85,.95},{-.9,.95,.4},{.85,.55,.9}};
    static const double Power[]={9.,3.2,8.};
    const double Level=(.62-.47*Game.weather.Daylight())*FMath::Pow(2.,-double(Camera->PostProcessSettings.AutoExposureBias));
    for(int k=0;k<3;k++) if(auto* Lamp=Heavens.Show[k]) {
        const FVector Place=Frame.TransformPosition(From[k]*Range*100.), Mid=Frame.TransformPosition(FVector(0.,0.,Range*7.));
        Lamp->SetWorldLocationAndRotation(Place,(Mid-Place).Rotation());
        Lamp->SetIntensity(float(Power[k]*Level*FMath::Square(FVector::Dist(Place,Mid)*.01)));
        Lamp->SetVisibility(true);
    }
}

// The motor of what drives in, as long as it moves and a little after. PlaySounds has made everything quiet before this.
void AIslandPilot::HearHall()
{
    if(Hall.Shown<1) return;
    using S=ESound;
    const Model& M=ModelAt(Hall.Shown);
    const double T=Hall.Hum, Fade=FMath::Clamp(1.6-T,0.,1.)*FMath::Clamp(T*9.,0.,1.);
    if(Fade<=0.) return;
    // Up when it comes, and one short burst of gas when it stands.
    const double Revs=.75*FMath::Exp(-T*2.2)+.5*FMath::Exp(-FMath::Square((T-1.05)*6.));
    if(WagenVoice(M,6.*Revs,Revs,.3+Revs,Fade)) { if(M.kind==Kind::Boat) Sounds.Hold(S::sea_waves,.16,1.); return; }
    switch(M.kind) {
    case Kind::Car: {
        const bool Formula=!FCStringAnsi::Strcmp(M.id,"RedBullF1"), Small=M.length<3.3, Heavy=M.length>6.5 || M.drive.top<44., Super=M.drive.top>=68. || M.trick==Trick::Hop;
        Sounds.Hold(Formula?S::engine_f1:Small?S::engine_small:Heavy?S::engine_truck:Super?S::engine_super:S::engine_sport,.34*Fade,.7+.75*Revs);
        break;
    }
    case Kind::Plane: Sounds.Hold(M.length>12.?S::jet_engine:S::plane_prop,.3*Fade,.8+.4*Revs); break;
    case Kind::Heli: if(M.drive.top>20.) Sounds.Hold(S::heli_rotor,.3*Fade,.9+.2*Revs); break;
    case Kind::Boat: Sounds.Hold(S::boat_motor,.26*Fade,.75+.5*Revs); Sounds.Hold(S::sea_waves,.16,1.); break;
    default: break;
    }
}
