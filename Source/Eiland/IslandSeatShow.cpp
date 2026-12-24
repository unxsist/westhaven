// What he sees from his own seat (IslandSeat.h says where that is and how it moves): the real inside of his ride with a
// steering wheel that turns, his own hands on it, dials that glow, wipers, and something that dangles from the mirror.
// Everything here only exists for the ride he is in, and is only drawn while he looks out of it.
#include "IslandGame.h"
#include "IslandFittings.h"
#include "IslandRail.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/UObjectGlobals.h"

using namespace island;

namespace seatshow
{
using seat::Room;
using seat::Point;
FVector Cm(const Point& P) { return FVector(P.x,P.y,P.z)*100.; }
FVector Way(const Point& P) { return FVector(P.x,P.y,P.z).GetSafeNormal(); }
double Slack(double Rate,double Dt) { return Dt<=0.?1.:1.-FMath::Exp(-Dt*Rate); }
const TCHAR* Shared=TEXT("/Game/Island/Cabin/");
FString MeshPath(const FString& Id,const TCHAR* Suffix) { return FString::Printf(TEXT("%s%s/SM_%s%s"),Shared,*Id,*Id,Suffix); }
// The numbers of the dial glass (Tools/ImportCabin.py has the same order).
constexpr int DialFirst=12, DialCount=11;        // speed, revs, left, right, siren, turbo, lamps, night, song, clock, waking up; the first places belong to the lamps (IslandShine.h)
// A sound by its name: the new ones may not be on the list yet, and then the old one plays, or nothing.
ESound Called(const TCHAR* Name,ESound Else)
{
    static const TCHAR* const Names[]={
#define X(Name_) TEXT(#Name_),
        ISLAND_SOUNDS(X)
#undef X
        TEXT("")};
    for(int i=0;i<int(ESound::Count);i++) if(!FCString::Strcmp(Names[i],Name)) return ESound(i);
    return Else;
}
// Its axis points at who looks at it, up is up: the way the plane of the engine has to be turned for that.
FQuat Facing(const FVector& Normal)
{
    const FVector N=Normal.GetSafeNormal();
    const FVector R=(FVector::YAxisVector-N*(N|FVector::YAxisVector)).GetSafeNormal();
    return FMatrix(R,N^R,N,FVector::ZeroVector).ToQuat();
}
// How far each hand has let go of the wheel because he looks that way, 0 the left one. One player, one seat: here and not in the header, that everybody reads.
double Aside[2]={0.,0.};
}
using namespace seatshow;

// ---------------------------------------------------------------- which ride it is
AIslandPilot::FSeatRide AIslandPilot::SeatNow() const
{
    FSeatRide R;
    if(!OwnSeat.Seated(Game)) return R;
    const seat::Mover M=OwnSeat.Now(Game);
    R.Slot=M.who; R.Model=M.model; R.Sort=M.kind; R.Steer=M.steering; R.Speed=M.speed; R.Haste=M.acceleration; R.Bank=M.bank; R.Pitch=M.pitch; R.At=FVector(M.x,M.y,M.z); R.Boost=M.rush;
    if(OwnSeat.rides) {
        R.Root=SeatMate.Root.Get(); R.Body=SeatMate.Body.Get(); R.Lifted=SeatMate.Lifted; R.Wheel=SeatMate.Wheel;
        R.Revs=SeatMate.Told.Revs; R.Go=SeatMate.Told.Gas; R.bSiren=SeatMate.Told.bSiren;
        return R;
    }
    const int Story=Game.active==Trail?0:Game.active==Striker?1:Game.active==Rally?2:Game.active==Rio?3:-1;
    const FRig* Rig=RigOf(Game.active);
    R.Root=Rides[Game.active]; R.Body=Rig && Rig->Body?Rig->Body:Story>=0 && Bodies[Story]?Bodies[Story]:R.Root;
    R.Lifted=Rig && Rig->Body?Rig->Rest.Z:0.; R.Wheel=Story>=0?StoryWheel[Story].Steer:Rig?Rig->Wheel.Steer:0.;
    R.Revs=Game.motion.revs; R.Go=Chase.given.go; R.bSiren=Game.siren;
    return R;
}

void AIslandPilot::SeatAboard(const FRig& Rig,int Which,Kind Sort,FTransform& Ride,const FSeatTold& Told,double Dt)
{
    seat::Mover& M=OwnSeat.mate;
    const int Who=seat::Mover::Friends+Told.Host;
    const FVector Place=Ride.GetLocation(), Nose=Ride.GetUnitAxis(EAxis::X);
    const FRotator Is=Ride.Rotator();
    const double Goes=FVector::DotProduct(Told.Speed,Nose);
    if(!OwnSeat.rides || M.who!=Who || M.model!=Which) { M=seat::Mover(); M.speed=Goes; }
    if(Dt>0.) M.acceleration+=(FMath::Clamp((Goes-M.speed)/Dt,-20.,20.)-M.acceleration)*Slack(6.,Dt);
    M.who=Who; M.model=Which; M.kind=Sort; M.x=Place.X*.01; M.y=Place.Y*.01; M.z=Place.Z*.01;
    M.yaw=FMath::DegreesToRadians(Is.Yaw); M.pitch=FMath::DegreesToRadians(Is.Pitch); M.bank=FMath::DegreesToRadians(Is.Roll);
    M.speed=Goes; M.vz=Told.Speed.Z; M.steering=Told.Steer; M.airborne=Told.bAloft; M.place=FMath::Max(1,Told.Place);
    OwnSeat.rides=true;
    auto& Mate=SeatMate;
    if(Told.bHorn && !Mate.Told.bHorn) SeatShow.Horn=.42;
    Mate.bNow=true; Mate.Told=Told; Mate.Root=Rig.Root; Mate.Body=Rig.Body?Rig.Body:Rig.Root; Mate.Lifted=Rig.Body?Rig.Rest.Z:0.; Mate.Wheel=Rig.Wheel.Steer;
    FVector At=Place; FRotator Turn=Is;
    SeatStep(Dt,Sort==Kind::Plane || Sort==Kind::Heli?1.44:0.,At,Turn);
    if(OwnSeat.in>0.) { Ride.SetLocation(At); Ride.SetRotation(Turn.Quaternion()); }
}

void AIslandPilot::SeatLook(double& Yaw,double& Pitch) const
{
    if(OwnSeat.in>.5) { Yaw=OwnSeat.lead+OwnSeat.headYaw; Pitch=OwnSeat.headPitch; return; }
    const seat::Mover M=OwnSeat.Now(Game);
    Yaw=FMath::Clamp(Wrap(Chase.yaw-M.yaw),-1.3,1.3); Pitch=FMath::Clamp(Chase.pitch*.5,-.5,.5);
    if(FMath::Abs(Wrap(Chase.yaw-M.yaw))>2.2) Yaw=Pitch=0.;               // he looks at himself from the front
}

// ---------------------------------------------------------------- carried by something else
void AIslandPilot::PerchCamera(const seat::Carrier& Where,int Sort,double Dt)
{
    sight::Lens Outside;
    const FVector At=Camera->GetComponentLocation()*.01; const FRotator Turn=Camera->GetComponentRotation();
    Outside.eye={At.X,At.Y,At.Z}; Outside.yaw=FMath::DegreesToRadians(Turn.Yaw); Outside.pitch=FMath::DegreesToRadians(Turn.Pitch); Outside.roll=FMath::DegreesToRadians(Turn.Roll);
    Outside.fov=Camera->FieldOfView; Outside.clip=.1;
    if(PerchSort<0) { PerchHandX=Chase.handX; PerchHandY=Chase.handY; }
    PerchSort=Sort; bPerched=true;
    OwnPerch.Look(Chase.handX-PerchHandX,Chase.handY-PerchHandY,Dt);
    PerchHandX=Chase.handX; PerchHandY=Chase.handY;
    if(bPhoto || LaunchCam>=0.) { OwnPerch.Leave(); return; }
    const sight::Lens Own=OwnPerch.View(Where,Sort,Outside,VeilAspect,Dt);
    if(Own.cut) if(auto* Player=::Cast<APlayerController>(GetController()); Player && Player->PlayerCameraManager) Player->PlayerCameraManager->SetGameCameraCutThisFrame();
    if(OwnPerch.in<=0.) return;
    Camera->SetWorldLocationAndRotation(FVector(Own.eye.x,Own.eye.y,Own.eye.z)*100.,FRotator(FMath::RadiansToDegrees(Own.pitch),FMath::RadiansToDegrees(Own.yaw),FMath::RadiansToDegrees(Own.roll)));
    Camera->SetFieldOfView(float(Own.fov));
    ViewYaw=Own.yaw; ViewPitch=FMath::Clamp(Own.pitch,-.5,.2); ViewClip=Own.clip;
}

// ---------------------------------------------------------------- the button
bool AIslandPilot::SeatKey(bool bPressed,bool bHeld,double Dt)
{
    auto& Mate=SeatMate;
    if(bPressed) {
        if(!OwnSeat.rides && Mate.Taken>.5) return true;                  // alone it answers at once
        Mate.Held=0.; return false;
    }
    if(Mate.Held<0.) return false;
    if(bHeld) { Mate.Held+=Dt; return false; }
    const bool bShort=Mate.Held<.8;
    Mate.Held=-1.;
    return bShort;
}

bool AIslandPilot::SeatToggle()
{
    if(PerchSort>=0) {
        OwnPerch.Toggle(PerchSort);
        SeatShow.Pressed=0.; ButtonAge=0.; Sounds.Play(ESound::whoosh,.14,0.,1.5); SaveProgress();
        return true;
    }
    if(Game.rail.aboard>=0 || Game.space.Busy() || !(OwnSeat.Seated(Game)?OwnSeat.Toggle(Game):OwnEyes.Toggle(Game))) return false;
    SeatShow.Pressed=0.; ButtonAge=0.;
    Sounds.Play(ESound::door_slide,.10,0.,2.1);
    SaveProgress();
    return true;
}

// One figure for each kind of ride: car, boat, plane, helicopter.
FString AIslandPilot::SeatText() const
{
    FString Text;
    for(const bool b:OwnSeat.wish) Text+=b?TEXT("1"):TEXT("0");
    Text+=OwnEyes.wish?TEXT("1"):TEXT("0");                       // on foot, and where something carries him
    for(const bool b:OwnPerch.wish) Text+=b?TEXT("1"):TEXT("0");
    return Text;
}
void AIslandPilot::ReadSeat(const FString& Text)
{
    for(int i=0;i<seat::Seat::Kinds && i<Text.Len();i++) OwnSeat.wish[i]=Text[i]==TEXT('1');
    OwnEyes.wish=Text.Len()>seat::Seat::Kinds && Text[seat::Seat::Kinds]==TEXT('1');
    for(int i=0;i<seat::Perch::Kinds;i++) if(Text.Len()>seat::Seat::Kinds+1+i) OwnPerch.wish[i]=Text[seat::Seat::Kinds+1+i]==TEXT('1');
}

// ---------------------------------------------------------------- the ride, a little calmer than it moves
void AIslandPilot::SeatStep(double Dt,double Pivot,FVector& At,FRotator& Turn)
{
    sight::Scene Around;
    Around.cut=Dt==0. || Game.sound==Cue::Reset;
    OwnSeat.shape=VeilAspect;
    if(bPhoto || LaunchCam>=0. || Wreck.Show>0. || Contest.stage==island::Contest::Grid || (Contest.stage==island::Contest::Finished && Contest.arena!=island::Arena::Sky)) OwnSeat.Leave();
    const seat::Stand Real{At.X*.01,At.Y*.01,At.Z*.01,FMath::DegreesToRadians(Turn.Yaw),FMath::DegreesToRadians(Turn.Pitch),FMath::DegreesToRadians(Turn.Roll)};
    const seat::Stand Drawn=OwnSeat.Step(Game,Real,Pivot,Around,Dt);
    if(OwnSeat.in<=0.) return;
    At=FVector(Drawn.x,Drawn.y,Drawn.z)*100.;
    Turn=FRotator(FMath::RadiansToDegrees(Drawn.pitch),FMath::RadiansToDegrees(Drawn.yaw),FMath::RadiansToDegrees(Drawn.roll));
}

// ---------------------------------------------------------------- the inside
UStaticMeshComponent* AIslandPilot::SeatPiece(USceneComponent* To,UStaticMesh* Shape,const FTransform& At)
{
    if(!To || !Shape) return nullptr;
    auto* C=NewObject<UStaticMeshComponent>(this);
    C->SetupAttachment(To);
    C->SetMobility(EComponentMobility::Movable);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetStaticMesh(Shape);
    C->SetRelativeTransform(At);
    C->bAffectDistanceFieldLighting=false;
    C->SetHiddenInGame(true);
    C->RegisterComponent();
    return C;
}

void AIslandPilot::SeatClear()
{
    auto& S=SeatShow;
    SeatOutside();
    if(auto* Old=S.Frame.Get()) { TArray<USceneComponent*> Under; Old->GetChildrenComponents(true,Under); for(auto* Each:Under) if(IsValid(Each)) Each->DestroyComponent(); Old->DestroyComponent(); }
    const double Pressed=S.Pressed;
    S=FSeatShow(); S.Pressed=Pressed;
    SeatKeep.Reset();
}

// What it wears from the outside comes back.
void AIslandPilot::SeatOutside()
{
    auto& S=SeatShow;
    if(!S.bShown) return;
    S.bShown=false;
    const FRig* R=S.Slot>=seat::Mover::Friends?nullptr:RigOf(FMath::Max(0,S.Slot));
    for(auto& Each:S.Hid) if(auto* C=Each.Get()) C->SetHiddenInGame(R && R->bAjar && (C==R->Shut[0] || C==R->Shut[1]));
    S.Hid.Reset();
    if(auto* Pane=S.Pane.Get()) for(int i=0;i<Pane->GetNumMaterials();i++) Pane->SetMaterial(i,S.Glass.IsValidIndex(i)?S.Glass[i].Get():nullptr);
    if(auto* Frame=S.Frame.Get()) { TArray<USceneComponent*> Under; Frame->GetChildrenComponents(true,Under); for(auto* Each:Under) Each->SetHiddenInGame(true); }
    if(auto* Lamp=S.Lamp.Get()) Lamp->SetVisibility(false);
}

// The shapes of this ride are fetched as soon as he sits in it, on the side: when he asks for the picture they are there.
void AIslandPilot::SeatFetch()
{
    auto& S=SeatShow;
    const seat::Cabin& C=OwnSeat.cabin;
    TArray<FString> Wanted;
    for(const TCHAR* Each:{TEXT("M_CabinGlass"),TEXT("M_CabinDials"),TEXT("M_CabinPlain"),TEXT("M_CabinSpiegel"),TEXT("SM_Spiegel"),TEXT("SM_Poppetje"),TEXT("SM_Klokhuis"),TEXT("SM_Botskussen")}) Wanted.Add(FString(Shared)+Each);
    if(C.own) { Wanted.Add(MeshPath(S.Id,TEXT("_In"))); if(C.rim>0. || C.hands>0) Wanted.Add(MeshPath(S.Id,TEXT("_Helm"))); }
    for(const FString& Each:Wanted) {
        if(!FPackageName::DoesPackageExist(Each)) continue;
        const FString Whole=Each+TEXT(".")+FPackageName::GetShortName(Each);
        if(bTest || StaticFindObject(UObject::StaticClass(),nullptr,*Whole)) { if(UObject* Thing=LoadObject<UObject>(nullptr,*Whole,nullptr,LOAD_NoWarn|LOAD_Quiet)) SeatKeep.Add(Thing); continue; }
        S.Waits++;
        LoadPackageAsync(Each,FLoadPackageAsyncDelegate::CreateWeakLambda(this,[this,Id=S.Id,Name=FName(*FPackageName::GetShortName(Each))](const FName&,UPackage* Pack,EAsyncLoadingResult::Type) {
            if(Id!=SeatShow.Id) return;                       // he is in another one by now
            SeatShow.Waits--;
            if(UObject* Thing=Pack?FindObject<UObject>(Pack,*Name.ToString()):nullptr) SeatKeep.Add(Thing);
        }));
    }
}

void AIslandPilot::SeatBuild()
{
    auto& S=SeatShow;
    const seat::Cabin& C=OwnSeat.cabin;
    const FSeatRide Now=SeatNow();
    USceneComponent* Body=Now.Body;
    if(!Body || !Now.Root) return;
    S.bBuilt=true;
    const auto Find=[&](const FString& Name) -> UObject* { for(const auto& Each:SeatKeep) if(Each && Each->GetName()==Name) return Each.Get(); return nullptr; };
    const auto Shape=[&](const TCHAR* Suffix) { return ::Cast<UStaticMesh>(Find(FString(TEXT("SM_"))+S.Id+Suffix)); };
    const auto Skin=[&](const TCHAR* Name) { return ::Cast<UMaterialInterface>(Find(Name)); };
    auto* Frame=NewObject<USceneComponent>(this);
    Frame->SetupAttachment(Body); Frame->SetMobility(EComponentMobility::Movable); Frame->RegisterComponent();
    S.Frame=Frame;
    // The body and the glass it wears now, wherever they hang.
    TArray<USceneComponent*> Under; Now.Root->GetChildrenComponents(true,Under);
    for(auto* Each:Under) if(auto* Part=::Cast<UStaticMeshComponent>(Each); Part && Part->GetStaticMesh()) {
        const FString Name=Part->GetStaticMesh()->GetName();
        if(Name==FString(TEXT("SM_"))+S.Id && !S.Shell.IsValid()) S.Shell=Part;
        else if(Name==FString(TEXT("SM_"))+S.Id+TEXT("_Glass") && !S.Pane.IsValid()) S.Pane=Part;
    }
    const auto Dress=[&](UStaticMeshComponent* Part) {
        // In the colour of today, and with what the lamps were told.
        auto* Shell=S.Shell.Get();
        if(!Part || !Shell) return;
        const auto Mine=Part->GetMaterialSlotNames(), Theirs=Shell->GetMaterialSlotNames();
        for(int i=0;i<Mine.Num();i++) for(int k=0;k<Theirs.Num();k++) if(Mine[i]==Theirs[k]) if(auto* Coat=::Cast<UMaterialInstanceDynamic>(Shell->GetMaterial(k))) Part->SetMaterial(i,Coat);
        const auto& Told=Shell->GetCustomPrimitiveData().Data;
        for(int k=0;k<Told.Num();k++) Part->SetCustomPrimitiveDataFloat(k,Told[k]);
    };
    if(C.own && S.Shell.IsValid()) if(auto* Inside=Shape(TEXT("_In"))) { S.In=SeatPiece(Frame,Inside,FTransform::Identity); Dress(S.In.Get()); }
    if(C.own) if(auto* Wheel=Shape(TEXT("_Helm"))) {
        auto* Hub=NewObject<USceneComponent>(this);
        Hub->SetupAttachment(Frame); Hub->SetMobility(EComponentMobility::Movable); Hub->SetRelativeLocation(Cm(C.hub)); Hub->RegisterComponent();
        S.Hub=Hub;
        S.Helm=SeatPiece(Hub,Wheel,FTransform::Identity); Dress(S.Helm.Get());
        // After a hard bump a pillow with a face comes out of the middle of it.
        if(auto* Soft=::Cast<UStaticMesh>(Find(TEXT("SM_Botskussen"))); Soft && C.hands==0 && C.rim>.1 && (C.room==Room::Car || C.room==Room::Truck)) {
            S.Pillow=SeatPiece(Hub,Soft,FTransform(Facing(Way(C.axis)),Way(C.axis)*(C.plane*100.+1.5),FVector(.01)));
            if(auto* Pillow=S.Pillow.Get()) Pillow->SetVisibility(false);
        }
    }
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Sheet=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"));
    if(auto* Glow=Skin(TEXT("M_CabinDials")); Glow && C.dials.wide>.02 && Sheet) {
        const FVector N=Way(C.dials.normal);
        // A panel of its own, a finger before the one that is modelled.
        // Without a dashboard they have a housing of their own, that goes round with his handlebars or his wheel.
        const bool bTurns=C.pod==2 && S.Hub.IsValid();
        USceneComponent* Holds=bTurns?S.Hub.Get():Frame;
        const FVector Face=Cm(C.dials.mid)-(bTurns?Cm(C.hub):FVector::ZeroVector);
        if(auto* Pod=::Cast<UStaticMesh>(Find(TEXT("SM_Klokhuis"))); Pod && C.pod>0) SeatPiece(Holds,Pod,FTransform(Facing(N),Face,FVector(C.dials.wide/.2)));
        auto* Panel=SeatPiece(Holds,Sheet,FTransform(Facing(N),Face+N*(C.pod>0?.35:1.2),FVector(C.dials.wide,C.dials.wide*.42,1.)));
        if(Panel) { Panel->SetMaterial(0,Glow); Panel->SetCastShadow(false); S.Dials=Panel; }
        // In the dark they light his hands, his knees and the wheel a little.
        auto* Lamp=NewObject<UPointLightComponent>(this);
        Lamp->SetupAttachment(Frame); Lamp->SetMobility(EComponentMobility::Movable); Lamp->SetRelativeLocation(Cm(C.dials.mid)+N*13.+FVector(0.,0.,4.));
        Lamp->SetIntensityUnits(ELightUnits::Candelas); Lamp->SetIntensity(0.f); Lamp->SetAttenuationRadius(120.f); Lamp->SetSourceRadius(7.f); Lamp->SetCastShadows(false); Lamp->SetSpecularScale(.25f);
        Lamp->SetLightColor(FLinearColor(.45f,.68f,1.f)); Lamp->SetVisibility(false); Lamp->RegisterComponent(); S.Lamp=Lamp;
    }
    if(auto* Clear=Skin(TEXT("M_CabinGlass"))) {
        const bool bScreen=C.screen.high-C.screen.low>.05;
        auto* Wet=UMaterialInstanceDynamic::Create(Clear,this); SeatKeep.Add(Wet); S.Wet=Wet;
        const FVector Mid=Cm(C.screen.mid),N=Way(C.screen.normal),U=Way(C.screen.up),R=(N^U)*((N^U).Y<0.?-1.:1.);
        const double Wide=(C.screen.right-C.screen.left)*100.,Tall=(C.screen.high-C.screen.low)*100.;
        S.Blade=bScreen?FMath::Min(Wide*.46,Tall*.96):0.;
        if(bScreen) {
            Wet->SetVectorParameterValue(TEXT("Mid"),FLinearColor(Mid.X,Mid.Y,Mid.Z)); Wet->SetVectorParameterValue(TEXT("Out"),FLinearColor(N.X,N.Y,N.Z));
            Wet->SetVectorParameterValue(TEXT("Up"),FLinearColor(U.X,U.Y,U.Z)); Wet->SetVectorParameterValue(TEXT("Side"),FLinearColor(R.X,R.Y,R.Z));
            const double Low=C.screen.low*100.+1.;
            Wet->SetScalarParameterValue(TEXT("Low"),float(C.screen.low*100.));
            Wet->SetScalarParameterValue(TEXT("Slant"),float(FMath::Clamp(FMath::Abs(N|(Mid-Cm(C.eye)).GetSafeNormal())*1.1,.22,1.)));      // how flat a round drop looks from his seat
            for(int k=0;k<2;k++) S.Pivot[k]=FVector2D(C.screen.left*100.+Wide*(k?.50:.07),Low);
            Wet->SetVectorParameterValue(TEXT("Pivots"),FLinearColor(S.Pivot[0].X,S.Pivot[0].Y,S.Pivot[1].X,S.Pivot[1].Y));
            Wet->SetScalarParameterValue(TEXT("Blade"),float(S.Blade));
            auto* Plain=Skin(TEXT("M_CabinPlain"));
            for(int k=0;k<2 && Cube && Plain;k++) {
                auto* Arm=NewObject<USceneComponent>(this);
                Arm->SetupAttachment(Frame); Arm->SetMobility(EComponentMobility::Movable); Arm->RegisterComponent();
                Arm->SetRelativeTransform(FTransform(FMatrix(R,U,R^U,FVector::ZeroVector).ToQuat(),Mid+R*S.Pivot[k].X+U*S.Pivot[k].Y-N*2.2));
                S.Arm[k]=Arm; S.ArmRest[k]=Arm->GetRelativeRotation().Quaternion();
                if(auto* Rubber=SeatPiece(Arm,Cube,FTransform(FQuat::Identity,FVector(S.Blade*.58,0.,0.),FVector(S.Blade*.0084,.005,.010)))) { Rubber->SetMaterial(0,Plain); Rubber->SetCastShadow(false); }
                if(auto* Bar=SeatPiece(Arm,Cube,FTransform(FQuat::Identity,FVector(S.Blade*.28,0.,0.),FVector(S.Blade*.0056,.010,.006)))) { Bar->SetMaterial(0,Plain); Bar->SetCastShadow(false); }
            }
        }
    }
    if(auto* Doll=::Cast<UStaticMesh>(Find(TEXT("SM_Poppetje"))); Doll && C.hang.z>.01) {
        auto* Nail=NewObject<USceneComponent>(this);
        Nail->SetupAttachment(Frame); Nail->SetMobility(EComponentMobility::Movable); Nail->SetRelativeLocation(Cm(C.hang)); Nail->RegisterComponent();
        S.Nail=Nail; SeatPiece(Nail,Doll,FTransform(FQuat::Identity,FVector::ZeroVector,FVector(.62)));
    }
    MirrorBuild(Frame,Now.Root);
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_SEAT %s inside %d helm %d dials %d glass %d wipers %d doll %d"),*S.Id,int(S.In.IsValid()),int(S.Helm.IsValid()),int(S.Dials.IsValid()),int(S.Pane.IsValid()),int(S.Arm[0].IsValid()),int(S.Nail.IsValid()));
}

// How far his wheel is turned, in degrees to the right.
double AIslandPilot::SeatWheel() const
{
    const FSeatRide R=SeatNow();
    return R.Sort==Kind::Car?FMath::Clamp(R.Wheel*(OwnSeat.cabin.room==Room::Bars?.9:2.7),-82.,82.):SeatShow.Stick.X;
}

void AIslandPilot::SeatDress(double Dt)
{
    auto& S=SeatShow;
    S.Pressed+=Dt;
    // Nobody said that he still sits with a friend: he is out.
    if(!SeatMate.bNow) OwnSeat.rides=false;
    SeatMate.bNow=false; SeatMate.Taken+=Dt;
    const FSeatRide Now=SeatNow();
    if(Now.Slot<0 || !Now.Root) { if(S.Slot>=0) SeatClear(); return; }
    const Model& Type=ModelAt(Now.Model);
    if(S.Slot!=Now.Slot || S.Model!=Now.Model || (S.bBuilt && !S.Frame.IsValid())) {
        SeatClear();
        S.Slot=Now.Slot; S.Model=Now.Model; S.Id=ANSI_TO_TCHAR(OwnSeat.cabin.id?OwnSeat.cabin.id:Type.id);
        SeatFetch();
    }
    if(!S.bBuilt && S.Waits<=0 && OwnSeat.in>0.) SeatBuild();
    // What it hangs on may stand higher than its place in the table: a plane on floats, a boat that lies deep.
    const FRig* R=OwnSeat.rides?nullptr:RigOf(Game.active);
    FVector Rise(0.,0.,Now.Lifted*.01);
    // Where he already sat in the open, his eyes are where his own eyes are.
    if(!OwnSeat.cabin.own) {
        FTransform Where=Cast2.Hero.Was; bool bHolds=false,bUp=false; double Saddle[4]={0.,0.,0.,0.};
        if(OwnSeat.rides?Cast2.Hero.bSeen:SeatOf(Where,bHolds,bUp,Saddle) && !bUp) {
            FVector Eyes,Shoulder; double Reach=0.;
            DriverSize(Eyes,Shoulder,Reach);
            // From a seat that lies as far back as in the land yacht he bends forward to his wheel: with the eyes of somebody who stays lying he looked at his own back.
            // There his eyes are where the table has them (measured on his drawn head), and they go along with the body as well.
            const bool bBends=!OwnSeat.rides && Saddle[3]>=28.; const auto& Own=OwnSeat.cabin.eye;
            const FVector Seen=bBends?RideBody().TransformPosition(FVector(Own.x,Own.y,Own.z)*100.):Where.TransformPosition(Eyes);
            const FVector Rise1=Now.Root->GetComponentTransform().InverseTransformPosition(Seen)*.01-FVector(OwnSeat.eyes.x,OwnSeat.eyes.y,OwnSeat.eyes.z);
            if(Rise1.Size()<4.) Rise=Rise1;
        }
    }
    const double Soon=OwnSeat.in<=0. || S.Clock<.12?1.:Slack(4.,Dt);      // at once in a ride that was only just dressed, or he looks at the back of his own head
    OwnSeat.lift.x+=(Rise.X-OwnSeat.lift.x)*Soon; OwnSeat.lift.y+=(Rise.Y-OwnSeat.lift.y)*Soon; OwnSeat.lift.z+=(Rise.Z-OwnSeat.lift.z)*Soon;

    // ---- What his hands do.
    const Kind Sort=Now.Sort;
    const FVector2D Wish(FMath::Clamp(FMath::Abs(Now.Steer)>.02?Now.Steer:FMath::RadiansToDegrees(Now.Bank)/35.,-1.,1.),FMath::Clamp(FMath::RadiansToDegrees(Now.Pitch)/22.,-1.,1.));
    const double Far=Sort==Kind::Boat?64.:34.;
    S.Stick+=(Wish*FVector2D(Far,9.)-S.Stick)*Slack(6.,Dt);
    S.Horn=FMath::Max(0.,S.Horn-Dt);
    const double Presses=S.Horn>0.?1.:0.;
    S.Press+=(Presses-S.Press)*Slack(Presses>0.?22.:9.,Dt);
    // He turns his head to who sits beside him: the hand on that side lets go and lies on his knee, or his own arm stands right across the picture.
    for(int e=0;e<2;e++) Aside[e]+=((OwnSeat.rides || OwnSeat.cabin.room==Room::Bars?0.:FMath::SmoothStep(.28,.6,(e?1.:-1.)*OwnSeat.headYaw))-Aside[e])*Slack(8.,Dt);
    if(!S.bBuilt) return;

    const bool bInside=OwnSeat.in>0.;
    if(bInside!=S.bShown) {
        if(!bInside) SeatOutside();
        else {
            S.bShown=true; S.Hid.Reset(); S.Heap=Game.weather.white*Game.weather.snow;
            if(S.In.IsValid()) if(auto* Shell=S.Shell.Get()) { S.Hid.Add(Shell); Shell->SetHiddenInGame(true); }
            // A wheel of its own that was already there (the jeep), and the picture of a wheel that spins: those stay.
            if(auto* Pane=S.Pane.Get(); Pane && S.Wet.IsValid()) {
                S.Glass.Reset();
                for(int i=0;i<Pane->GetNumMaterials();i++) { S.Glass.Add(Pane->OverrideMaterials.IsValidIndex(i)?Pane->OverrideMaterials[i].Get():nullptr); Pane->SetMaterial(i,S.Wet.Get()); }
            }
            TArray<USceneComponent*> Under; if(auto* Frame=S.Frame.Get()) Frame->GetChildrenComponents(true,Under);
            for(auto* Each:Under) Each->SetHiddenInGame(false);
        }
    }
    if(!bInside) return;
    if(R && R->bAjar && S.In.IsValid()) for(int k=0;k<2;k++) if(R->Ajar[k]) R->Ajar[k]->SetHiddenInGame(true);

    // ---- The steering wheel, about its own column; a stick leans over.
    if(auto* Hub=S.Hub.Get()) {
        const double Turn=SeatWheel();
        if(OwnSeat.cabin.hands==1 || (OwnSeat.cabin.hands==2 && OwnSeat.cabin.rim>.33 && Sort!=Kind::Car && Sort!=Kind::Boat)) Hub->SetRelativeRotation(FQuat(FVector::YAxisVector,FMath::DegreesToRadians(-S.Stick.Y))*FQuat(FVector::XAxisVector,FMath::DegreesToRadians(-S.Stick.X*.35)));
        else Hub->SetRelativeRotation(FQuat(Way(OwnSeat.cabin.axis),FMath::DegreesToRadians(Turn)));
    }
    // ---- The dials.
    const double Dark=FMath::Clamp(1.25-1.6*Game.weather.Daylight(),0.,1.);
    const double Top=FMath::Max(8.,Type.drive.top), Goes=FMath::Clamp(FMath::Abs(Now.Speed)/Top,0.,1.2);
    S.Clock+=Dt;
    if(auto* Lamp=S.Lamp.Get()) {
        const float Glow=float(.32*Dark*FMath::SmoothStep(.4,1.,OwnSeat.in)*FMath::SmoothStep(.2,1.4,S.Awake)); const bool Lit=Glow>.004f;
        if(Lamp->IsVisible()!=Lit) Lamp->SetVisibility(Lit);
        if(Lit) Lamp->SetIntensity(Glow);
    }
    if(auto* Panel=S.Dials.Get()) {
        // In the air the second one is how high he is: it fills up as he climbs.
        const bool bAir=Sort==Kind::Plane || Sort==Kind::Heli;
        const double Turns=Sort==Kind::Car?.10+.90*FMath::Clamp(Now.Revs,0.,1.):bAir?FMath::Sqrt(FMath::Clamp((Now.At.Z-Game.Floor(Now.At.X,Now.At.Y,Now.At.Z))/260.,0.,1.)):.2+.75*FMath::Max(Goes,Now.Go*.6);
        S.Needle[0]+=(Goes-S.Needle[0])*Slack(9.,Dt); S.Needle[1]+=(FMath::Min(1.,Turns)-S.Needle[1])*Slack(14.,Dt);
        const double Turning=FMath::Abs(Now.Speed)>.5 && FMath::Abs(Now.Speed)<17.?Now.Steer:0.;
        S.Winks=FMath::Abs(Turning)>.55?(Turning>0.?1:-1):FMath::Abs(Turning)<.15?0:S.Winks;
        const float Wink=FMath::Frac(S.Clock*1.45)<.55?1.f:0.f;
        const float Says[DialCount]={float(S.Needle[0]),float(S.Needle[1]),S.Winks<0?Wink:0.f,S.Winks>0?Wink:0.f,Now.bSiren?float(FMath::Frac(S.Clock*2.2)<.5?1.:-1.):0.f,
            float(Now.Boost),float(Dark),float(Dark),Voice.Volume>0?1.f:0.f,float(FMath::Fmod(S.Clock,1000.)),float(FMath::SmoothStep(.2,1.4,S.Awake))};
        S.Awake+=Dt;
        if(Says[2]+Says[3]!=S.Blinks) {                          // tick, tock
            S.Blinks=Says[2]+Says[3];
            if(static const ESound Tock=Called(TEXT("zit_klik"),ESound::Count); Tock!=ESound::Count) Sounds.Play(Tock,.30,-.15);
        }
        for(int k=0;k<DialCount;k++) if(const auto& Told=Panel->GetCustomPrimitiveData().Data; !Told.IsValidIndex(DialFirst+k) || Told[DialFirst+k]!=Says[k]) Panel->SetCustomPrimitiveDataFloat(DialFirst+k,Says[k]);
    }
    // ---- Rain on the glass, and the wipers that take it away: slowly in a drizzle, fast in a storm.
    if(auto* Wet=S.Wet.Get()) {
        // Flakes on the glass; standing still or in the high mountains a rim of snow grows along the foot of it.
        const double Snow=Covered()?0.:FMath::Clamp(double(Game.weather.snow),0.,1.), Rain=FMath::Clamp(FMath::Max3(double(Game.weather.rain),.45*Snow,Game.helper.soaked),0.,1.);      // or the water of a friend
        S.Heap+=(Snow>.05?Snow-S.Heap:-S.Heap)*Slack(Snow>.05?.05:.25,Dt);
        if(S.Heap<.002) S.Heap=0.;
        Wet->SetScalarParameterValue(TEXT("Flakes"),float(Snow)); Wet->SetScalarParameterValue(TEXT("Heap"),float(FMath::Min(1.,S.Heap*1.3)));
        const bool bWipes=S.Blade>0. && Rain>.06 && (!Covered() || Game.helper.soaked>.06);
        constexpr double Lies=4., Stands=99.;
        const double Lasts=FMath::Lerp(1.05,.62,Rain), Waits=FMath::Lerp(1.7,.05,FMath::Min(1.,Rain*1.6));
        const int Stroke=S.Wipe<=0.?0:S.Wipe<1.?1:S.Wipe<2.?2:3;
        if(bWipes || S.Wipe>0.) S.Wipe+=Dt/Lasts;                         // 0..1 up, 1..2 back, then a rest
        if(const int Next=S.Wipe<=0.?0:S.Wipe<1.?1:S.Wipe<2.?2:3; Next!=Stroke && (Next==1 || Next==2) && OwnSeat.in>=1.)
            if(static const ESound Rubber=Called(TEXT("zit_wisser"),ESound::Count); Rubber!=ESound::Count) Sounds.Play(Rubber,.42,0.,.85/Lasts);
        if(S.Wipe>=2.) { S.Rest-=Dt; if(S.Rest<=0.) { S.Wipe=bWipes?1.e-3:0.; S.Rest=Waits; } }
        const double Part=FMath::Clamp(S.Wipe,0.,2.), Angle=Lies+(Stands-Lies)*(.5-.5*FMath::Cos(PI*Part));
        // Lying still they are the ones of the car itself: ours only show while they wipe.
        if(const bool bMoves=S.Wipe>0. && S.Wipe<2.; bMoves!=S.bMoves) { S.bMoves=bMoves; for(auto& Each:S.Arm) if(auto* Arm=Each.Get()) Arm->SetVisibility(bMoves,true); }
        for(int k=0;k<2;k++) if(auto* Arm=S.Arm[k].Get()) Arm->SetRelativeRotation(S.ArmRest[k]*FQuat(FVector::ZAxisVector,FMath::DegreesToRadians(Angle)));
        Wet->SetScalarParameterValue(TEXT("Wiper"),float(Angle)); Wet->SetScalarParameterValue(TEXT("Back"),Part>1.?1.f:0.f);
        Wet->SetScalarParameterValue(TEXT("Lasts"),float(Lasts)); Wet->SetScalarParameterValue(TEXT("Dry"),float(S.Wipe>=2.?Waits-S.Rest:0.));
        Wet->SetScalarParameterValue(TEXT("Wipes"),float(S.Wiping+=((bWipes?1.:0.)-S.Wiping)*Slack(1.2,Dt)));
        Wet->SetScalarParameterValue(TEXT("Fast"),float(FMath::Min(1.,FMath::Abs(Now.Speed)/30.))); Wet->SetScalarParameterValue(TEXT("In"),float(FMath::SmoothStep(0.,.6,OwnSeat.in)));
    }
    // ---- The pillow: out in a tenth of a second, a wobble, and then the air runs out of it. The horn makes it squeak meanwhile.
    if(auto* Pillow=S.Pillow.Get(); Pillow && S.Puff>=0.) {
        S.Puff+=Dt;
        const double T=S.Puff, Out=FMath::SmoothStep(0.,.10,T)*(1.+.16*FMath::Exp(-7.*T)*FMath::Sin(T*34.)), Left=1.-FMath::SmoothStep(1.7,4.4,T);
        const double Flat=FMath::Max(.04,Out*(.12+.88*Left))*(1.-.18*FMath::Sin(PI*FMath::Clamp(S.Horn/.42,0.,1.))), Wide=Out*(.35+.65*FMath::Pow(Left,.45))*(1.+.02*FMath::Sin(T*9.)*(1.-Left));
        const double Round=OwnSeat.cabin.rim*1.04;
        const bool bOver=T>4.4;
        Pillow->SetVisibility(!bOver);
        Pillow->SetRelativeScale3D(FVector(FMath::Max(.004,Round*Wide),FMath::Max(.004,Round*Wide*(1.-.10*(1.-Left))),FMath::Max(.004,Round*Flat)));
        if(T-Dt<1.75 && T>=1.75 && OwnSeat.in>=1.) { static const ESound Runs=Called(TEXT("zit_kussen"),ESound::poof_new); Sounds.Play(Runs,.30,0.,.8); }
        if(bOver) S.Puff=-1.;
    }
    // ---- The radio: the music as he knows it, with the knob in his own dashboard.
    if(const int On=Voice.Volume>0?1:0; On!=S.Radio) {
        if(S.Radio>=0 && OwnSeat.in>=1.) { static const ESound Knob=Called(TEXT("zit_radio_aan"),ESound::radio_beep); Sounds.Play(Knob,.30); }
        S.Radio=On;
    }
    MirrorShow(Dt);
    // Never his own face from the inside (23 December: buggy, dino jeep and every ride without a model of its inside). The tests read this line.
    if(!S.bTold && OwnSeat.in>=1. && S.Clock>.5 && !HeadOff() && Camera && Cast2.Hero.bSeen && OwnSeat.cabin.room!=Room::Nose && !OwnSeat.away) {
        FVector Eyes,Shoulder; double Reach=0.; DriverSize(Eyes,Shoulder,Reach);
        if(FVector::DistSquared(Cast2.Hero.Was.TransformPosition(Eyes),Camera->GetComponentLocation())<900.) { S.bTold=true; UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_SEAT_FAIL his own face is before the lens in %s"),*S.Id); }
    }
    // ---- What hangs from the mirror swings with everything the ride does.
    if(auto* Nail=S.Nail.Get()) {
        const FVector2D Pull(FMath::Clamp(Now.Haste*.045,-.5,.5),FMath::Clamp(OwnSeat.Turning()*Now.Speed*.040,-.75,.75));
        for(int n=0;n<2;n++) {
            const double h=Dt*.5;
            S.SwingRate+=(FVector2D(-Pull.X,-Pull.Y)*62.-S.Swing*62.-S.SwingRate*2.1)*h; S.Swing+=S.SwingRate*h;
        }
        S.Swing=S.Swing.ClampAxes(-1.1,1.1);
        const seat::Stand& B=OwnSeat.body;
        Nail->SetRelativeRotation(FQuat(FVector::YAxisVector,-S.Swing.X-B.pitch*0.)*FQuat(FVector::XAxisVector,S.Swing.Y)*FQuat(FVector::ZAxisVector,.5*FMath::Sin(S.Clock*.7)+S.SwingRate.Y*.12));
        if(S.Horn>.32) S.SwingRate+=FVector2D(.9,.5)*Dt*20.;
        // Bumped about, or honked at: it squeaks.
        S.Squeak=FMath::Max(0.,S.Squeak-Dt);
        if(S.Squeak<=0. && OwnSeat.in>=1. && (S.Horn>.32 || S.SwingRate.Size()>4.6)) {
            S.Squeak=3.5;
            if(static const ESound Dino=Called(TEXT("zit_poppetje"),ESound::Count); Dino!=ESound::Count) Sounds.Play(Dino,.34,0.,.94+.03*(int(S.Clock)%5));
        }
    }
}

bool AIslandPilot::Covered() const
{
    const seat::Mover P=OwnSeat.Now(Game);
    return InTunnel(P.x,P.y,P.z+1.5);
}

// He sounds his horn: one hand goes to the middle of the wheel. Is the pillow out, then it squeaks.
void AIslandPilot::SeatHorn()
{
    SeatShow.Horn=.42;
    if(SeatShow.Puff>.15 && SeatShow.Puff<3.6 && OwnSeat.in>=1.) Sounds.Play(ESound::boing,.30,0.,1.5);
}

// He bumped into something, this hard (metres a second, as the crash knows it).
void AIslandPilot::SeatBang(double Power)
{
    auto& S=SeatShow;
    if(OwnSeat.in<.9 || !S.Pillow.IsValid() || OwnSeat.away) return;
    S.SwingRate+=FVector2D(FMath::Min(9.,Power*.6),FMath::Min(4.,Power*.22));      // and what hangs from the mirror goes wild
    if(Power<11. || S.Puff>=0.) return;
    S.Puff=0.;
    static const ESound Out=Called(TEXT("zit_kussen_poef"),ESound::parachute_open);
    Sounds.Play(Out,.42,0.,1.7);
}

// ---------------------------------------------------------------- the picture
sight::Lens AIslandPilot::SeatView(const sight::Lens& Outside) { return OwnSeat.View(Game,Outside); }

bool AIslandPilot::HeadOff() const
{
    if(OwnSeat.Seated(Game)) return SeatShow.bHead && OwnSeat.in>.5;
    if(PerchSort>=0) return OwnPerch.in>.45 && !bPhoto;
    // Somebody talks to him, or a photograph: another camera, and that one sees him whole.
    if(OwnEyes.in<=.4 || Game.active!=Foot || bPhoto) return false;
    const seat::Point& E=OwnEyes.Last().eye;
    return FVector::DistSquared(Camera->GetComponentLocation(),FVector(E.x,E.y,E.z)*100.)<900. && FVector::DistSquared(Camera->GetComponentLocation(),WorldPoint(Game.Player())+FVector(0.,0.,110.))<12100.;
}

// ---------------------------------------------------------------- his own hands
// The middle of the steering wheel as it stands now: X out of it, at who drives; Y to his left; Z to the top of the rim, which turns along.
bool AIslandPilot::HelmOf(FTransform& Hub,double& Radius) const
{
    const seat::Cabin& C=OwnSeat.cabin;
    const USceneComponent* Frame=SeatShow.Frame.Get();
    if(!OwnSeat.Seated(Game) || C.rim<=0. || C.rim>.33) return false;
    if(!Frame) Frame=SeatNow().Body;
    if(!Frame) return false;
    const FVector A=Way(C.axis);
    const FVector Up=(FVector::ZAxisVector-A*(A|FVector::ZAxisVector)).GetSafeNormal();
    const FQuat Straight=FMatrix(A,Up^A,Up,FVector::ZeroVector).ToQuat();
    Hub=FTransform(FQuat(A,FMath::DegreesToRadians(SeatWheel()))*Straight,Cm(C.hub)+A*C.plane*100.)*Frame->GetComponentTransform();
    Radius=C.rim*100.*Frame->GetComponentScale().X;
    return true;
}

// Where each hand goes, 0 the left one: a place on the rim, which way the fingers point and which way the thumb.
bool AIslandPilot::SeatHands(FVector (&At)[2],FVector (&Into)[2],FVector (&Thumb)[2]) const
{
    const auto& S=SeatShow; const seat::Cabin& C=OwnSeat.cabin;
    const USceneComponent* Frame=S.Frame.Get();
    if(!Frame || OwnSeat.in<=0. || OwnSeat.rides) return false;            // beside a friend there is nothing to hold on to
    const FTransform Ride=Frame->GetComponentTransform();
    const auto Rests=[&] {
        const FVector X=Ride.GetUnitAxis(EAxis::X),Y=Ride.GetUnitAxis(EAxis::Y),Z=Ride.GetUnitAxis(EAxis::Z);
        for(int e=0;e<2;e++) if(const double W=Aside[e]; W>.002) {
            const double Side=e?1.:-1., Big=FMath::Max(1.,S.Big);
            At[e]=FMath::Lerp(At[e],Ride.TransformPosition(Cm(C.eye)+FVector(22.,Side*13.,-43.)*Big),W);
            Into[e]=FMath::Lerp(Into[e],X*.92-Z*.36-Y*Side*.12,W).GetSafeNormal(); Thumb[e]=FMath::Lerp(Thumb[e],Z*.3-Y*Side*.9,W).GetSafeNormal();
        }
        return true;
    };
    FTransform Hub; double Radius=0.;
    if(C.hands==0 && HelmOf(Hub,Radius) && C.room!=Room::Bars) {
        const FVector X=Hub.GetUnitAxis(EAxis::X),Y=-Hub.GetUnitAxis(EAxis::Y),Z=Hub.GetUnitAxis(EAxis::Z);      // out at him, to his right, up
        for(int e=0;e<2;e++) {
            const double Side=e?1.:-1.;
            const FVector Off=Y*Side*.84+Z*.54;                 // ten to two: he can see them
            At[e]=Hub.GetLocation()+Off*Radius*(C.hold>0.?C.hold/C.rim:.91)+X*(C.hold>0.?(C.deep-C.plane)*Radius/C.rim:0.); Into[e]=(-X*.86-Off*.40+Z*.16).GetSafeNormal(); Thumb[e]=(Z*.94-Y*Side*.34).GetSafeNormal();
        }
        if(const double Press=S.Press*(1.-Aside[1]); Press>.01) {
            // The middle of the wheel, with the flat of his right hand.
            const FTransform Level(Hub);
            const FVector Up=Ride.GetUnitAxis(EAxis::Z), Middle=Hub.GetLocation()+X*(3.2-1.6*Press);
            At[1]=FMath::Lerp(At[1],Middle,Press); Into[1]=FMath::Lerp(Into[1],(Up*.72-X*.62).GetSafeNormal(),Press).GetSafeNormal();
            Thumb[1]=FMath::Lerp(Thumb[1],-Ride.GetUnitAxis(EAxis::Y),Press).GetSafeNormal();
        }
        return Rests();
    }
    const USceneComponent* Turns=S.Hub.Get();
    if(C.hands<=0) return false;
    const auto Put=[&](const Point& G) { const FVector L=Cm(G); return Turns?Turns->GetComponentTransform().TransformPosition(L-Cm(C.hub)):Ride.TransformPosition(L); };
    const FVector X=Ride.GetUnitAxis(EAxis::X),Y=Ride.GetUnitAxis(EAxis::Y),Z=Ride.GetUnitAxis(EAxis::Z);
    if(C.hands==2) {
        for(int e=0;e<2;e++) {
            const double Side=e?1.:-1.;
            At[e]=Put(C.grip[e]);
            if(C.room==Room::Bars) { Into[e]=(X*.80-Z*.55).GetSafeNormal(); Thumb[e]=(-Y*Side-X*.15).GetSafeNormal(); At[e]-=Y*Side*4.; }
            else { Into[e]=(X*.9-Y*Side*.35).GetSafeNormal(); Thumb[e]=(Z-Y*Side*.2).GetSafeNormal(); }
        }
        return Rests();
    }
    // A stick: his right hand holds it, the other one lies on the lever beside him.
    At[1]=Put(C.grip[0])-Z*3.; Into[1]=(X*.88-Y*.38-Z*.12).GetSafeNormal(); Thumb[1]=(Z*.9-X*.2-Y*.2).GetSafeNormal();
    At[0]=Ride.TransformPosition(Cm(C.eye)+FVector(30.+4.*FMath::Clamp(Chase.given.up+Chase.given.go,-1.,1.),-27.,-56.)); Into[0]=(X*.9-Z*.42).GetSafeNormal(); Thumb[0]=(Y*.9+Z*.3).GetSafeNormal();
    return Rests();
}

// He sits behind his own eyes, as big as the seat is made for: then his arms reach the wheel of a grown-up.
bool AIslandPilot::SeatHero(FTransform& Place,bool& bWheel,bool& bStands,bool bOpen)
{
    auto& S=SeatShow;
    const double In=FMath::SmoothStep(.25,.62,OwnSeat.in);
    const USceneComponent* Frame=S.Frame.Get();
    if(In<=0. || !Frame || OwnSeat.cabin.room==Room::Nose || OwnSeat.away) { S.Big=0.; S.bHead=false; return bOpen; }
    if(!OwnSeat.cabin.own) { S.Big=0.; S.bHead=true; return bOpen; }  // he sits there as he always did, and holds what he held; but the lens is in his head
    FVector Eyes,Shoulder; double Reach=0.;
    DriverSize(Eyes,Shoulder,Reach);
    const double Back=OwnSeat.cabin.room==Room::Bars?-9.:OwnSeat.cabin.room==Room::Open?10.:5.;
    const FQuat Sits=FQuat(FRotator(Back,0.,0.))*FQuat(FRotator(0.,-90.,0.));
    const FVector Eye=Cm(OwnSeat.cabin.eye)+FVector(-2.5,0.,0.);
    if(S.Big<=0.) {
        // As big as he has to be to hold it with bent elbows, and no smaller than fits the seat.
        FVector At[2],Into[2],Thumb[2]; double Big=1.32;
        Aside[0]=Aside[1]=0.;                                    // measured with both hands on it
        if(SeatHands(At,Into,Thumb)) {
            const FTransform Ride=Frame->GetComponentTransform();
            for(Big=.62;Big<1.75;Big+=.02) {
                double Far=0.;
                for(int e=0;e<2;e++) { const FVector Sh=Eye+Sits.RotateVector((FVector(e?-Shoulder.X:Shoulder.X,Shoulder.Y,Shoulder.Z)-Eyes)*Big); Far=FMath::Max(Far,(Ride.InverseTransformPosition(At[e])-Sh).Size()-6.5*Big); }
                if(Far<Reach*.86*Big) break;
            }
            Big=FMath::Clamp(Big,OwnSeat.cabin.hub.z>4.?.62:1.12,1.62);
        }
        S.Big=Big;
    }
    S.bHead=true;
    const FTransform Mine=FTransform(Sits,Eye-Sits.RotateVector(Eyes*S.Big),FVector(S.Big))*Frame->GetComponentTransform();
    if(bOpen && In<1.) { FTransform Both; Both.Blend(Place,Mine,float(In)); Place=Both; } else Place=Mine;
    bWheel=true; bStands=false;
    return true;
}

// The others in it. Their eyes are where the camera would be on their place.
bool AIslandPilot::SeatOther(int Which,FTransform& Where)
{
    auto& S=SeatShow;
    const double In=FMath::SmoothStep(.25,.62,OwnSeat.in);
    const USceneComponent* Frame=S.Frame.Get();
    if(Which>0) SeatMate.Taken=0.;
    const bool bHimself=OwnSeat.rides && Which==OwnSeat.mate.place;
    if(In<=0. || !Frame || OwnSeat.cabin.room==Room::Nose || OwnSeat.away) { if(bHimself) { S.Big=0.; S.bHead=false; } return false; }
    if(!OwnSeat.cabin.own) { if(bHimself) { S.Big=0.; S.bHead=true; } return false; }
    FVector Eyes,Shoulder; double Reach=0.;
    DriverSize(Eyes,Shoulder,Reach);
    const double Back=Which==0?(OwnSeat.cabin.room==Room::Bars?-9.:OwnSeat.cabin.room==Room::Open?10.:5.):7.,Big=1.26;
    const FQuat Sits=FQuat(FRotator(Back,0.,0.))*FQuat(FRotator(0.,-90.,0.));
    const FVector Eye=Cm(seat::EyeOf(OwnSeat.cabin,ModelAt(S.Model),Which))+FVector(-2.5,0.,0.);
    const FTransform Mine=FTransform(Sits,Eye-Sits.RotateVector(Eyes*Big),FVector(Big))*Frame->GetComponentTransform();
    if(In<1.) { FTransform Both; Both.Blend(Where,Mine,float(In)); Where=Both; } else Where=Mine;
    if(bHimself) { S.Big=Big; S.bHead=true; }
    return true;
}

// ---------------------------------------------------------------- his dog beside him
bool AIslandPilot::SeatDog(double& X,double& Y,double& Z,double& Yaw) const
{
    const seat::Cabin& C=OwnSeat.cabin;
    if(OwnSeat.in<.5 || C.beside.z<=.01 || !SeatShow.Frame.IsValid() || OwnSeat.rides || SeatMate.Taken<.5) return false;      // unless a friend sits there
    X=C.beside.x-.02; Y=C.beside.y; Z=C.beside.z+OwnSeat.lift.z+.13; Yaw=-.22*FMath::Sign(C.beside.y);
    return true;
}
