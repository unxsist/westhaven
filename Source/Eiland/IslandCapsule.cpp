// The inside of the rocket, and of the capsule that brings him home (Tools/Mods/capsule.py): the big window with the island that falls away, the
// screen that counts down, his gloves on the handles and the little dinosaur on its cord, that starts to float as soon as the engines are out.
// It only exists while he is in there. The picture itself is that of everything that carries him (IslandSeat.h, Perch).
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"

using namespace island;

namespace capsuleshow
{
const TCHAR* const Parts[]={TEXT("SM_Capsule"),TEXT("SM_CapsuleHanden"),TEXT("SM_Poppetje"),TEXT("M_CabinRaket")};
const FVector ScreenAt(108.5,0.,72.), ScreenOut(-.788,0.,.616), ScreenUp(.616,0.,.788);        // as in capsule.py
const FVector Saddle(0.,-42.,50.), Nail(104.,-14.,172.);
constexpr int First=12;                         // of the numbers of the screen, as in Tools/ImportCabin.py
double Part(double Rate,double Dt) { return Dt<=0.?1.:1.-FMath::Exp(-Dt*Rate); }
}
using namespace capsuleshow;

void AIslandPilot::CapsuleClear()
{
    auto& S=CapsuleShow;
    if(S.State==0) return;
    if(S.bInside) CapsuleHide(false);
    for(auto& Each:S.Made) if(auto* Thing=Each.Get()) Thing->DestroyComponent();
    S=FCapsuleShow();
}

// What hangs around it from outside makes way for the picture from within, and comes back after it.
void AIslandPilot::CapsuleHide(bool bHide)
{
    auto& S=CapsuleShow;
    S.bInside=bHide;
    if(auto* Root=S.Root.Get()) Root->SetVisibility(bHide,true);
    for(USceneComponent* Shell:{Rocket,static_cast<USceneComponent*>(SpaceCapsule)}) if(Shell) {
        Shell->SetHiddenInGame(bHide,false);
        TArray<USceneComponent*> Under; Shell->GetChildrenComponents(true,Under);
        for(auto* Each:Under) if(Each!=RocketFire && Each!=SpaceChutes) Each->SetHiddenInGame(bHide);
    }
}

void AIslandPilot::CapsuleInside(double Dt)
{
    auto& S=CapsuleShow;
    const Spaceport& Port=Game.space;
    const bool bHome=Port.trip==Spaceport::Returning;
    if((!Port.aboard && !bHome) || bPhoto) { CapsuleClear(); return; }
    if(S.State==0) {                                             // on the side, while he sits down
        S.State=1; S.Waits=0;
        for(const TCHAR* Name:Parts) {
            const FString Path=FString(TEXT("/Game/Island/Cabin/"))+Name;
            if(!FPackageName::DoesPackageExist(Path)) { S.State=3; return; }
            const FString Whole=Path+TEXT(".")+Name;
            if(bTest || StaticFindObject(UObject::StaticClass(),nullptr,*Whole)) { if(UObject* Thing=LoadObject<UObject>(nullptr,*Whole)) SeatKeep.AddUnique(Thing); continue; }
            S.Waits++;
            LoadPackageAsync(Path,FLoadPackageAsyncDelegate::CreateWeakLambda(this,[this,Id=FString(Name)](const FName&,UPackage* Pack,EAsyncLoadingResult::Type) {
                if(UObject* Thing=Pack?FindObject<UObject>(Pack,*Id):nullptr) SeatKeep.AddUnique(Thing);
                if(CapsuleShow.State==1) CapsuleShow.Waits--;
            }));
        }
    }
    if(S.State==3) return;                                       // not imported here: the picture from outside, as always
    const auto Find=[&](const TCHAR* Name) -> UObject* { for(const auto& Each:SeatKeep) if(Each && Each->GetName()==Name) return Each.Get(); return nullptr; };
    if(S.State==1) {
        if(S.Waits>0) return;
        auto* Hull=::Cast<UStaticMesh>(Find(Parts[0]));
        if(!Hull) { S.State=3; return; }
        S.State=2;
        auto* Root=NewObject<USceneComponent>(this);
        Root->SetMobility(EComponentMobility::Movable); Root->RegisterComponent();
        S.Root=Root; S.Made.Add(Root);
        const auto Hang=[&](USceneComponent* To,UStaticMesh* Shape,const FTransform& At) {
            auto* C=SeatPiece(To,Shape,At);
            if(C) { C->SetHiddenInGame(false); C->SetVisibility(false); S.Made.Add(C); }
            return C;
        };
        Hang(Root,Hull,FTransform::Identity);
        S.Hands=Hang(Root,::Cast<UStaticMesh>(Find(Parts[1])),FTransform::Identity);
        if(auto* Glow=::Cast<UMaterialInterface>(Find(Parts[3]))) {
            const FQuat Lies=FMatrix(FVector(0.,1.,0.),-ScreenUp,ScreenOut,FVector::ZeroVector).ToQuat();
            if(auto* Screen=Hang(Root,LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")),FTransform(Lies,ScreenAt+ScreenOut*2.8,FVector(1.02,.34,1.)))) {
                Screen->SetMaterial(0,Glow); Screen->SetCastShadow(false); S.Screen=Screen;
            }
        }
        auto* Knot=NewObject<USceneComponent>(this);
        Knot->SetupAttachment(Root); Knot->SetMobility(EComponentMobility::Movable); Knot->SetRelativeLocation(Nail); Knot->SetRelativeScale3D(FVector(1.7)); Knot->RegisterComponent();
        S.Knot=Knot; S.Made.Add(Knot);
        Hang(Knot,::Cast<UStaticMesh>(Find(Parts[2])),FTransform::Identity);
        // The lamp in the top, and the fire on the way home that shines in through the windows.
        const auto Bulb=[&](const FVector& At,FLinearColor Tint,double Reach) {
            auto* Lamp=NewObject<UPointLightComponent>(this);
            Lamp->SetupAttachment(Root); Lamp->SetMobility(EComponentMobility::Movable); Lamp->SetRelativeLocation(At); Lamp->SetIntensityUnits(ELightUnits::Candelas); Lamp->SetIntensity(0.f);
            Lamp->SetAttenuationRadius(float(Reach)); Lamp->SetSourceRadius(18.f); Lamp->SetCastShadows(false); Lamp->SetSpecularScale(.4f); Lamp->SetLightColor(Tint); Lamp->SetVisibility(false); Lamp->RegisterComponent();
            S.Made.Add(Lamp); return Lamp;
        };
        S.Top=Bulb(FVector(0.,0.,205.),FLinearColor(1.f,.88f,.72f),420.);
        S.Fire=Bulb(FVector(175.,0.,95.),FLinearColor(1.f,.42f,.10f),380.);
    }
    auto* Root=S.Root.Get();
    if(!Root) { S=FCapsuleShow(); return; }

    // ---- Where it is. The cabin shakes with the engines, his eyes hardly do.
    S.Clock+=Dt;
    const double Thrust=Port.aboard?Port.Thrust()*(1.-FMath::SmoothStep(5400.,6600.,Port.height)):0., T=S.Clock;
    const Pose Craft=Port.Capsule();
    const FVector Base=bHome?FVector(Craft.x,Craft.y,Craft.z-.6):RocketRest+FVector(0.,0.,Port.height+60.);
    const double Swings=bHome?FMath::SmoothStep(Spaceport::Glow,Spaceport::Glow+4.,Port.tripClock):0.;
    const double Heat=bHome?FMath::Min(1.,FMath::Max(0.,Port.tripClock-1.)/2.)*FMath::Clamp((Spaceport::Glow-Port.tripClock)/2.,0.,1.):0.;
    const double Shake=.32*Thrust+.38*Heat;                      // centimetres
    const FRotator Turn(1.6*Swings*FMath::Sin(T*.83)-1.5*Thrust,180.,2.2*Swings*FMath::Sin(T*.61+1.));
    const FTransform Still(FRotator(0.,180.,0.),Base*100.);
    Root->SetWorldLocationAndRotation(Base*100.+FVector(FMath::Sin(T*61.),FMath::Sin(T*73.+1.),FMath::Sin(T*67.+2.))*Shake,Turn);

    const FVector Sits=Still.TransformPosition(Saddle)*.01, Ahead=Still.GetUnitAxis(EAxis::X);
    PerchCamera({400+int(bHome),{Sits.X,Sits.Y,Sits.Z},{Ahead.X,Ahead.Y,-.12},{0.,0.,1.}},2,Dt);
    const bool bIn=OwnPerch.in>.55;
    if(bIn!=S.bInside) CapsuleHide(bIn);
    if(!bIn) return;

    // ---- The screen: the way, the numbers that everybody says aloud, the fire, how high.
    if(auto* Screen=S.Screen.Get()) {
        const double Whole=Spaceport::StationZ-Spaceport::Seat, High=FMath::Clamp((bHome?Craft.z:Port.height)/Whole,0.,1.);
        const float Says[]={float(High),Port.stage==Spaceport::Counting && Port.aboard?float(FMath::Max(.01,Port.clock)):0.f,float(FMath::Max(Thrust,.55*Heat)),float(FMath::Sqrt(High)),float(FMath::Fmod(T,1000.)),float(FMath::SmoothStep(.1,1.,T))};
        for(int k=0;k<int(UE_ARRAY_COUNT(Says));k++) if(const auto& Told=Screen->GetCustomPrimitiveData().Data; !Told.IsValidIndex(First+k) || Told[First+k]!=Says[k]) Screen->SetCustomPrimitiveDataFloat(First+k,Says[k]);
    }
    const double Dark=FMath::Clamp(1.2-1.3*Game.weather.Daylight()+.8*SpaceSky,.25,1.);
    if(auto* Lamp=S.Top.Get()) { Lamp->SetVisibility(true); Lamp->SetIntensity(float(1.5*Dark)); }
    if(auto* Lamp=S.Fire.Get()) { const double Burns=Heat*(.8+.2*FMath::Sin(T*23.)*FMath::Sin(T*37.)); Lamp->SetVisibility(Burns>.01); Lamp->SetIntensity(float(9.*Burns)); }

    // ---- The little dinosaur: pressed down by the engines, and without them it floats wherever it likes.
    if(auto* Knot=S.Knot.Get()) {
        const double Weight=Port.aboard?1.-FMath::SmoothStep(5600.,6800.,Port.height):FMath::SmoothStep(3.,6.,Port.tripClock);
        const FVector Down=(FVector(-.10*Thrust+.05*FMath::Sin(T*1.3),.05*FMath::Sin(T*1.1+.6)+.10*Swings*FMath::Sin(T*.61),-1.)).GetSafeNormal();
        const FVector Loose=FVector(-.55+.35*FMath::Sin(T*.37),.75*FMath::Sin(T*.29+1.),.55+.5*FMath::Sin(T*.23+2.)).GetSafeNormal();
        const FVector Goal=FMath::Lerp(Loose,Down,Weight).GetSafeNormal();
        S.Rate+=((Goal-S.Hangs)*(Weight>.5?46.:1.6)-S.Rate*(Weight>.5?2.2:1.3))*FMath::Min(Dt,.05);
        S.Hangs=(S.Hangs+S.Rate*FMath::Min(Dt,.05)).GetSafeNormal(UE_SMALL_NUMBER,FVector(0.,0.,-1.));
        S.Spin+=Dt*FMath::Lerp(.55,.12,Weight);
        Knot->SetRelativeRotation(FQuat::FindBetweenNormals(FVector(0.,0.,-1.),S.Hangs)*FQuat(FVector::ZAxisVector,FMath::Lerp(S.Spin,.35*FMath::Sin(S.Spin*4.),Weight)));
        // The first moment without weight: it squeaks for joy.
        if(Weight<.3 && !S.bFloats) { S.bFloats=true; Sounds.Play(ESound::magic_sparkle,.28,.1,1.2); Cast2.Cheer=FMath::Max(Cast2.Cheer,.6); }
        else if(Weight>.8) S.bFloats=false;
    }
}
