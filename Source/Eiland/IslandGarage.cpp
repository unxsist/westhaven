#include "IslandGame.h"
#include "IslandVerhuis.h"
#include "IslandBlokShow.h"
#include "IslandThuis.h"
#include "IslandFittings.h"
#include "IslandPotloodShow.h"
#include "IslandLock.h"
#include "IslandWay.h"
#include "IslandSamenBank.h"
#include "IslandSpelersSpel.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Tasks/Pipe.h"
#include "IslandTochtKern.h"

using namespace island;

namespace
{
FLinearColor Shade(int C) { return FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)); }
UE::Tasks::FPipe SavePipe{TEXT("WesthavenSave")};

// The catalogue knows one track and one wheel for each model. These were built with more: half the track in front
// and behind, and the height of the hubs where one wheel mesh serves two sizes. From Art/Mods/<Id>/manifest.json, metres.
struct FWheelPlan { const char* Id; double Front,Rear,FrontHub,RearHub; };
constexpr FWheelPlan WheelPlans[]={{"Tractor",.796,.9265,.5127,.7031},{"Schoolbus",1.0379,.8864,0.,0.},{"Scania",1.0875,1.1811,0.,0.},{"Vuilniswagen",1.0875,1.1811,0.,0.}};

void PlaceWheels(USceneComponent* const (&Hubs)[6],const Model& Type)
{
    for(const FWheelPlan& Plan:WheelPlans) {
        if(FCStringAnsi::Strcmp(Plan.Id,Type.id)) continue;
        for(int j=0;j<4;j++) if(Hubs[j]) {
            const double Tall=j<2?Plan.FrontHub:Plan.RearHub;
            FVector At=Hubs[j]->GetRelativeLocation();
            At.Y=(j%2?100.:-100.)*(j<2?Plan.Front:Plan.Rear);
            // A wheel as tall as its hub is high touches the ground, whatever its size.
            if(Tall>0.) { At.Z=Tall*100.; Hubs[j]->SetRelativeScale3D(FVector(Tall/Type.wheel)); }
            Hubs[j]->SetRelativeLocation(At);
        }
    }
}
// The same for a set that may have been standing on a kerb just now: first back to where it hung, and then remembered again.
template<typename Set> void SetWheels(Set& Wheel,USceneComponent* const (&Hubs)[6],const Model& Type)
{
    if(Wheel.bKnown) for(int j=0;j<6;j++) if(Hubs[j]) Hubs[j]->SetRelativeLocation(Wheel.Rest[j]);
    PlaceWheels(Hubs,Type);
    Wheel.bKnown=false;
}
}

// The body of a car on its springs: down on landing, nose down when it brakes, over in a bend. A low car has little room
// under its nose, so it moves less: the bodywork stays above the ground its wheels stand on. No motion puts it at rest.
// UpdateWorld in IslandGame.cpp uses it as well, for the cars of the first story.
void AIslandPilot::SettleBody(USceneComponent* Frame,const FVector& Rest,const island::Motion* Springs,double Dt)
{
    if(!Springs) { Frame->SetRelativeLocationAndRotation(Rest,FRotator::ZeroRotator); return; }
    const double Soft=1.-.82*OwnSeat.in;              // round his own eyes it rocks a little, and no more
    FBox Shell(ForceInit);
    const auto Measure=[&Shell](const USceneComponent* Panel,const FTransform& At) {
        const auto* Solid=Cast<UStaticMeshComponent>(Panel);
        if(Solid && Solid->GetStaticMesh()) Shell+=Solid->GetStaticMesh()->GetBoundingBox().TransformBy(At);
    };
    Measure(Frame,FTransform::Identity);
    for(const USceneComponent* Panel:Frame->GetAttachChildren()) if(Panel) Measure(Panel,Panel->GetRelativeTransform());
    double Give=1., Up=0.;
    if(Shell.IsValid) {
        const double Reach=Springs->squat<0.?Shell.Max.X:-Shell.Min.X, Side=FMath::Max(Shell.Max.Y,-Shell.Min.Y);
        const double Room=FMath::Max(0.,Rest.Z+Shell.Min.Z-1.);
        const double Need=Springs->compression*100.+FMath::Max(0.,Reach)*FMath::Sin(FMath::Abs(Springs->squat))+FMath::Max(0.,Side)*FMath::Sin(FMath::Abs(Springs->lean));
        // The lip would go through the road: there the car sits on its stops, and it tips over that edge instead.
        Up=FMath::Clamp(Need-Room,0.,7.);
        if(Need>Room+Up) Give=(Room+Up)/Need;
    }
    const FVector True(-Springs->compression*100.,FMath::RadiansToDegrees(Springs->squat),FMath::RadiansToDegrees(Springs->lean));
    FVector Shy(Up-True.X*(1.-Give),True.Y*(Give-1.),True.Z*(Give-1.));
    if(Springs==&Game.motion) {
        // In the air there is no road to spare: it lets go of that in a moment, and not in one frame.
        if(ShyOf==Frame && Dt>0.) Shy=ShellShy+(Shy-ShellShy)*(1.-FMath::Exp(-Dt*(Game.airborne?10.:26.)));
        ShellShy=Shy; ShyOf=Frame;
    }
    Frame->SetRelativeLocationAndRotation(Rest+FVector(0.,0.,(True.X+Shy.X)*Soft),FRotator((True.Y+Shy.Y)*Soft,0.,(True.Z+Shy.Z)*Soft));
}

// Every wheel turns as fast as it really does: spinning, locked or rolling along. It stands on the ground that the
// simulation found under it, whatever the body above it does. A car without a driver rolls when it is pushed or towed.
void AIslandPilot::TurnWheels(FWheelset& Set,USceneComponent* const* Hubs,int Count,int Slot,double Front,double Rear,double Dt)
{
    const Pose& V=Game.fleet[Slot];
    const Motion& M=Game.motion;
    const bool Active=Game.active==Slot, Steers=Active && Game.Driving();
    if(!Set.bKnown) {
        Set.bKnown=true; Set.Was=FVector2D(V.x,V.y);
        for(int j=0;j<Count;j++) { Set.Up[j]=0.; if(Hubs[j]) Set.Rest[j]=Hubs[j]->GetRelativeLocation(); }
    }
    const FVector2D Went=FVector2D(V.x,V.y)-Set.Was;
    Set.Was=FVector2D(V.x,V.y);
    const double Along=Went.SizeSquared()<16.?Went.X*FMath::Cos(V.yaw)+Went.Y*FMath::Sin(V.yaw):0.;
    const double Pace=FMath::Abs(V.speed);
    // Parking he sees his own steering. On the move the front wheels point where the tyres need them, also against a slide.
    double Steer=0.;
    if(Active) Steer=M.steering*29.*LockOf(ModelAt(Game.model[Slot]).id)/(1.+Pace*.03);
    if(Steers) Steer+=(FMath::Clamp(FMath::RadiansToDegrees(M.chassis.steer),-40.,40.)-Steer)*FMath::SmoothStep(1.5,7.,Pace);
    Set.Steer+=(Steer-Set.Steer)*(Dt>0.?1.-FMath::Exp(-Dt*22.):1.);
    for(int j=0;j<Count;j++) if(Hubs[j]) {
        const double Radius=FMath::Max(.2,j<2?Front:Rear);
        Set.Rolled[j]=Wrap(Set.Rolled[j]-(Steers?M.chassis.speed[j]*Dt:Along)/Radius);
        if(Steers) Set.Up[j]=FMath::Clamp(M.hub[j]+DeckLeft[j],-.5,.6);
        else Set.Up[j]*=FMath::Exp(-Dt*9.);
        Hubs[j]->SetRelativeLocationAndRotation(Set.Rest[j]+FVector(0.,0.,Set.Up[j]*100.),
            FRotator(FMath::RadiansToDegrees(Set.Rolled[j]),j<2?Set.Steer:0.,0.));
    }
}

// Built-in sets include the old pavement allowance in the hub positions.
// Imported models have their origin exactly at the tyre contact patch.
double AIslandPilot::WheelOrigin(const island::Model& Type)
{
    if(Type.kind!=Kind::Car || !FCStringAnsi::Strcmp(Type.look,"Mod")) return 0.;
    if(!FCStringAnsi::Strcmp(Type.look,"Rio") || !FCStringAnsi::Strcmp(Type.look,"Taxi")) return .05;
    if(!FCStringAnsi::Strcmp(Type.look,"Bus")) return .09;
    if(!FCStringAnsi::Strcmp(Type.id,"Dinojeep") || Type.wagen) return 0.;          // stands on its tyres in its own frame
    return .06;
}

int AIslandPilot::PaintAt(int Index)
{
    static constexpr int Paints[PaintCount]={0xe82118,0xff7a12,0xffd21f,0x21c063,0x1e88ff,
                                             0x1d2fa8,0x8e44d6,0xff5fa2,0xf4f4f0,0x15171c};
    return Paints[((Index%PaintCount)+PaintCount)%PaintCount];
}

const AIslandPilot::FRig* AIslandPilot::RigOf(int Slot) const { return const_cast<AIslandPilot*>(this)->RigOf(Slot); }

AIslandPilot::FRig* AIslandPilot::RigOf(int Slot)
{
    if(Slot==Garage) return Game.present[Garage] && Stock.IsValidIndex(Game.model[Garage])?&Stock[Game.model[Garage]]:nullptr;
    return Slot>=Parked && Slot<VehicleCount?&Lots[Slot-Parked]:nullptr;
}

// The wheels of a ride that somebody else drives (IslandSamenShow.cpp), where that model has them.
void AIslandPilot::HangWheels(FRig& Rig,int Model) { SetWheels(Rig.Wheel,Rig.Axle,ModelAt(Model)); }

// Only the model he chose is visible on the garage slot.
void AIslandPilot::ShowGarageRide()
{
    const int Want=Game.present[Garage]?Game.model[Garage]:0;
    for(int i=1;i<Stock.Num();i++) {
        FRig& R=Stock[i];
        if(!R.Root) continue;
        SetWheels(R.Wheel,R.Axle,ModelAt(i));
        R.Root->SetVisibility(i==Want,true);
        if(i!=Want) continue;
        if(R.Seat) R.Seat->SetVisibility(Game.active==Garage && Cast2.bMissing,true);
        for(auto* Lamp:R.Beacon) if(Lamp) Lamp->SetVisibility(false);
        R.Paint=-1;
    }
    GarageShown=Want;
}

void AIslandPilot::UpdateRigs(double Dt)
{
    const auto& M=Game.motion;
    const double T=Game.time;
    if((Game.present[Garage]?Game.model[Garage]:0)!=GarageShown) ShowGarageRide();
    for(int Slot=Garage;Slot<VehicleCount;Slot++) {
        FRig* R=RigOf(Slot);
        if(!R || !R->Root) continue;
        const bool Active=Game.active==Slot;
        const Pose& V=Game.fleet[Slot];
        const Model& Type=Game.Ride(Vehicle(Slot));
        if(R->Paint!=Game.paint[Slot]) {
            if(R->Paint<0) SetWheels(R->Wheel,R->Axle,Type);     // new here
            R->Paint=Game.paint[Slot];
            for(auto* Coat:R->Coat) if(Coat) Coat->SetVectorParameterValue(R->CoatParam,Shade(R->Paint));
        }
        if(const bool Old=Active && Cast2.bMissing; R->Seat && R->Seat->IsVisible()!=Old) R->Seat->SetVisibility(Old,true);
        const double Range=Distance(V,Game.Player());
        if(Slot>=Parked) {
            // A bobbing arrow marks every ride he has not taken out yet.
            auto* Arrow=Markers[Slot-Parked];
            const bool Waiting=!Active && Range<230. && Distance(V,Game.base[Slot])<3.;
            if(Arrow->IsVisible()!=Waiting) Arrow->SetVisibility(Waiting);
            if(Waiting) {
                // Under a roof it stays under that roof, smaller and lower: over his garage it came up through the floor of the secret cave.
                // The rooms of a house are only there when he is near, so it is measured again now and then.
                static float Roof[VehicleCount]{}; static double Next[VehicleCount]{};
                if(T>=Next[Slot] || Next[Slot]>T+9.) { Roof[Slot]=float(Headroom(Game,V,.9,14.)); Next[Slot]=T+(Range<60.?2.:6.)+.03*(Slot%30); }
                const double Top=Type.beacon[2]>0.?Type.beacon[2]:1.5, Room=Roof[Slot], Tall=1.7;
                const bool In=Room<13.9;
                const double Size=In?FMath::Clamp((Room-Top-.75)/Tall,.35,.8):FMath::Clamp(Range/55.,.92,2.1);
                double Lift=FMath::Max(3.4,Type.kind==Kind::Plane?5.5:Type.length*.42);
                if(In) Lift=FMath::Min(Lift,FMath::Max(Top+.25,Room-Tall*Size-.45));
                Lift+=(In?.15:.45)*FMath::Sin(T*3.+Slot);
                Arrow->SetRelativeLocationAndRotation(WorldPoint(V)+FVector(0,0,Lift*100.),FRotator(0.,T*90.+Slot*40.,0.));
                Arrow->SetRelativeScale3D(FVector(Size*(1.-FMath::SmoothStep(190.,229.,Range))));
            }
        }
        // Far away nothing moves. Lights that still burned when he travelled off go out first.
        const bool Burning=R->bBraking || (R->Beacon[0] && R->Beacon[0]->IsVisible()) || (R->Beacon[1] && R->Beacon[1]->IsVisible());
        if(!Active && Range>280. && !Burning) continue;
        double Front=Type.wheel>0.?Type.wheel:.393;
        double Rear=Type.rearWheel>0.?Type.rearWheel:Front;
        if(const Fitting* Place=Type.body && !Type.shifts && !R->Kind?FittingOf(Type.body):nullptr; Place && Place->Rolls()) { Front=Place->round[0]; Rear=Place->round[1]; }
        if(!FCStringAnsi::Strcmp(Type.id,"Tractor")) { Front=WheelPlans[0].FrontHub; Rear=WheelPlans[0].RearHub; }
        TurnWheels(R->Wheel,R->Axle,6,Slot,Front,Rear,Dt);
        if(Type.kind==Kind::Car) {
            SettleBody(R->Body,R->Rest,Active?&M:nullptr,Dt);
            if(R->Kind) PoseMachine(*R,Slot,Dt);
            const bool Brake=Active && M.braking>.34;
            if(R->bBraking!=Brake && R->Tail) {
                R->bBraking=Brake;
                if(R->bTailPower) R->Tail->SetScalarParameterValue(TEXT("EmissivePower"),Brake?6.f:0.f);
                else R->Tail->SetVectorParameterValue(TEXT("Tint"),Brake?FLinearColor(3.2f,.032f,.012f):FLinearColor(.24f,.003f,.003f));
            }
        }
        if(Type.shifts && Type.trick!=Trick::Gift) {
            // Wings out in the air, floats out on the water, and the wheels turned flat like four little engines.
            const Kind Now=Game.KindOf(Vehicle(Slot));
            R->Spread=Approach(R->Spread,Now==Kind::Heli?1.:0.,Dt*2.1);
            R->Wet=Approach(R->Wet,Now==Kind::Boat?1.:0.,Dt*2.4);
            const double Out=FMath::SmoothStep(0.,1.,R->Spread), Swim=FMath::SmoothStep(0.,1.,R->Wet);
            R->Fly=FMath::Fmod(R->Fly+Dt*Out*1900.,360.);
            for(int k=0;k<2;k++) if(R->Wing[k]) {
                const double D=k?1.:-1.;
                const bool Open=R->Spread>.02, Float=R->Wet>.02;
                if(Open!=R->Wing[k]->IsVisible()) R->Wing[k]->SetVisibility(Open,true);
                const double Flutter=Active?.7*FMath::Sin(T*9.+k)*FMath::Min(1.,FMath::Abs(V.speed)/60.):0.;
                R->Wing[k]->SetRelativeRotation(FRotator(0.,0.,-D*(78.*(1.-Out)-2.-Flutter-5.*FMath::Clamp(V.vz/20.,-1.,1.))));
                R->Wing[k]->SetRelativeScale3D(FVector(.35+.65*Out,.12+.88*Out,.5+.5*Out));
                R->Fan[k]->SetRelativeRotation(FRotator(0.,D*R->Fly,0.));
                if(Float!=R->Float[k]->IsVisible()) R->Float[k]->SetVisibility(Float,true);
                R->Float[k]->SetRelativeLocation(FVector(5.,D*(62.+72.*Swim),26.-20.*Swim));
                R->Float[k]->SetRelativeScale3D(FVector(.45+.55*Swim,.3+.7*Swim,.3+.7*Swim));
            }
            const double Flat=FMath::Max(Out,.55*Swim);
            for(int j=0;j<4;j++) if(R->Axle[j]) {
                const double D=j%2?1.:-1.;
                const FVector At=R->Hub[j]+FVector(0.,-D*9.*Flat,8.*Flat+100.*R->Wheel.Up[j]*(1.-Flat));
                R->Axle[j]->SetRelativeLocation(At);
                if(Flat>.01) R->Axle[j]->SetRelativeRotation((FRotator(0.,0.,D*84.*Flat).Quaternion()*FRotator(FMath::RadiansToDegrees(R->Wheel.Rolled[j]),0.,0.).Quaternion()).Rotator());
                const bool Lit=Out>.35;
                if(Lit!=R->Glow[j]->IsVisible()) R->Glow[j]->SetVisibility(Lit,true);
                if(Lit) { R->Glow[j]->SetRelativeLocation(At-FVector(0.,0.,17.+1.5*FMath::Sin(T*23.+j))); R->Glow[j]->SetRelativeScale3D(FVector(.9+.12*FMath::Sin(T*17.+j*2.))); }
            }
        }
        // Rotors and propellers spin up when he climbs in and wind down afterwards.
        R->Whirl=Approach(R->Whirl,Active?1.:0.,Dt*(Active?.9:.3));
        R->Turn=FMath::Fmod(R->Turn+Dt*R->Whirl*(Type.kind==Kind::Heli?1150.:1700.),360.);
        for(int k=0;k<2;k++) if(R->Spin[k]) {
            const double A=R->Turn*(k?1.9:1.);
            R->Spin[k]->SetRelativeRotation(R->SpinAxis[k]==1?FRotator(0.,A,0.):R->SpinAxis[k]==2?FRotator(0.,0.,A):FRotator(A,0.,0.));
        }
        const bool Flashing=Active && Game.siren;
        for(int k=0;k<2;k++) if(R->Beacon[k]) {
            const bool Lit=Flashing && (FMath::Fmod(T*2.6,1.)<.5)==(k==0);
            if(R->Beacon[k]->IsVisible()!=Lit) R->Beacon[k]->SetVisibility(Lit);
        }
    }
    ShowWagens(Dt);
}

// A toy turns about its centre of mass. The models stand on the ground; the blocks and the ball have their middle in the middle.
FTransform AIslandPilot::ToyPlace(const island::Prop& Thing)
{
    const FQuat Turn(Thing.q.x,Thing.q.y,Thing.q.z,Thing.q.w);
    const double Up=ToyMiddle(Thing.kind)*Thing.size;
    const FVector Centre=FVector(Thing.x,Thing.y,Thing.z+Up)*100.;
    if(Thing.kind==Toy::Domino) return FTransform(Turn,Centre,FVector(.34,1.2,2.4)*Thing.size);
    if(Thing.gone) return FTransform(Turn,Centre,FVector(.0001));            // a spare one of the toy box
    if(Thing.kind==Toy::Wrecker) return FTransform(Turn,Centre,FVector(2.*Thing.size));
    return FTransform(Turn,Centre-Turn.RotateVector(FVector(0.,0.,Up*100.)),FVector(Thing.size));
}

void AIslandPilot::UpdateToys(double Dt)
{
    const double T=Game.time;
    // Whatever was put down after the playground was built.
    while(ToySlot.Num()<int(Game.props.size())) {
        const FTransform Where=ToyPlace(Game.props[size_t(ToySlot.Num())]);
        ToyShown.AddDefaulted_GetRef().Was=Where;
        ToySlot.Add(ToyMesh[int(Game.props[size_t(ToySlot.Num())].kind)]->AddInstance(Where));
    }
    static TArray<FTransform> Here,Before;
    Here.SetNum(1); Before.SetNum(1);
    for(int i=0;i<int(Game.props.size()) && i<ToySlot.Num();i++) {
        const island::Prop& Thing=Game.props[size_t(i)];
        auto& Shown=ToyShown[i];
        const FVector At(Thing.x,Thing.y,Thing.z-(Thing.gone?1000.:0.));
        const bool bDeck=(bVaart || bToysSailed) && OfShip(Thing.x,Thing.y,Thing.z);          // on board of the ship that sails
        if(!Thing.awake && !Shown.bMoving && At==Shown.At && !bDeck) continue;
        Shown.At=At;
        const FTransform Now=Aan(ToyPlace(Thing),bDeck);
        const bool Same=Now.Equals(Shown.Was,1.e-4);
        if(Same && !Shown.bMoving) continue;
        // Out of the picture because the lens looks through it (IslandVeil.cpp): only its shadow goes along.
        if(Shroud.Toys.IsValidIndex(i) && Shroud.Toys[i].bGone) {
            const auto& Veiled=Shroud.Toys[i];
            if(Veiled.Slot>=0) VeilShade(ToyMesh[int(Thing.kind)]).Row->UpdateInstanceTransform(Veiled.Slot,Now,false,false,true);
            Shown.Was=Now; Shown.bMoving=!Same;
            continue;
        }
        // Put back or brought here: that is no movement.
        const bool Jumped=FVector::DistSquared(Now.GetLocation(),Shown.Was.GetLocation())>90000.;
        Here[0]=Now; Before[0]=Jumped?Now:Shown.Was;
        ToyMesh[int(Thing.kind)]->BatchUpdateInstancesTransforms(ToySlot[i],Here,Before,false,false,false);
        Shown.Was=Now; Shown.bMoving=!Same;
    }
    bToysSailed=bVaart;
    for(int i=0,k=0;i<int(Game.hooks.size());i++) if(const auto& H=Game.hooks[size_t(i)];H.length>0. && Chains.IsValidIndex(k)) {
        const island::Prop& Ball=Game.props[size_t(H.prop)];
        const FVector Top=FVector(H.x,H.y,H.z)*100.,Low=ToyPlace(Ball).TransformPosition(FVector(0.,0.,50.)),Way=Low-Top;
        Chains[k]->SetRelativeLocationAndRotation((Top+Low)*.5,FRotationMatrix::MakeFromZ(Way.GetSafeNormal()).ToQuat());
        Chains[k++]->SetRelativeScale3D(FVector(.11,.11,FMath::Max(.1,Way.Size()*.01)));
    }

    bool Changed[3]{};
    const FVector Eye=Camera->GetComponentLocation()*.01;
    for(int i=0;i<int(Game.pickups.size()) && i<PickupSlot.Num();i++) {
        const Pickup& Token=Game.pickups[i];
        const bool Show=!Token.taken && Token.gone<=0.;
        const bool Star=Token.kind==Item::Star;
        const bool Near=FMath::Abs(Token.x-Eye.X)+FMath::Abs(Token.y-Eye.Y)<520.;
        if(Show==bool(PickupShown[i]) && !(Star && Show && Near)) continue;
        PickupShown[i]=Show;
        FTransform Place(FRotator(0.,FMath::RadiansToDegrees(Token.yaw),0.),
            FVector(Token.x,Token.y,Token.z+(Token.kind==Item::Pad?.06:0.))*100.,FVector(PickupSize[i]));
        if(!Show) Place=FTransform(FRotator::ZeroRotator,FVector(Token.x,Token.y,-90.)*100.,FVector(.01));
        // It looks at him and swings to and fro, so that it is a star at every moment; now and then it turns right round, quickly.
        // Not when he stands before it: from three metres a big star seen from the side is a yellow lump.
        else if(Star) {
            const double Away=FVector2D(Eye.X-Token.x,Eye.Y-Token.y).Size(),Swing=12.+20.*FMath::SmoothStep(6.,14.,Away),Round=Away>10.?360.*FMath::SmoothStep(0.,.9,FMath::Fmod(T+i*.73,5.5)):0.;
            Place=FTransform(FRotator(0.,FMath::RadiansToDegrees(FMath::Atan2(Eye.Y-Token.y,Eye.X-Token.x))+Swing*FMath::Sin(T*1.9+i)+Round,0.),
                FVector(Token.x,Token.y,Token.z+.22*FMath::Sin(T*2.6+i))*100.,FVector(1.45));
        }
        PickupMesh[int(Token.kind)]->UpdateInstanceTransform(PickupSlot[i],Place,false,false,true);
        Changed[int(Token.kind)]=true;
    }
    for(int k=0;k<3;k++) if(Changed[k]) PickupMesh[k]->MarkRenderStateDirty();

    // The canopy snaps open above him and collapses on landing.
    CanopyOpen=Approach(CanopyOpen,Game.chute?1.:0.,Dt*(Game.chute?3.4:6.));
    const bool Flying=CanopyOpen>.02;
    if(Canopy->IsVisible()!=Flying) Canopy->SetVisibility(Flying);
    if(Flying) {
        const double Pop=CanopyOpen*(1.+.18*FMath::Sin(PI*CanopyOpen));
        Canopy->SetRelativeScale3D(FVector(.25+.75*Pop,.25+.75*Pop,.5+.5*CanopyOpen));
        Canopy->SetRelativeRotation(FRotator(4.*FMath::Sin(T*1.7),0.,FMath::RadiansToDegrees(-Game.motion.lean)*.6+3.*FMath::Sin(T*1.3)));
    }
}

void AIslandPilot::OpenGarage()
{
    if(!Shelf.Num() || !Hall.Root) return;
    LiftVeil();
    bGarage=true; bHelp=false;
    ButtonAge=0.; ShelfSwap=0.; ShelfAge=0.;
    bMenuStick=true;
    // Start on what he is sitting in, otherwise where he left off.
    const int Found=Game.active==Foot?INDEX_NONE:Shelf.Find(Game.model[Game.active]);
    if(Found!=INDEX_NONE) ShelfIndex=Found;
    ShelfIndex=FMath::Clamp(ShelfIndex,0,Shelf.Num()-1);
    ShelfPaint=-1;
    if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager)
        PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    Hall.Shown=-1; Hall.Where=-1;
    PoseShowroom(0.);
}

void AIslandPilot::BrowseGarage(double Dt,int Move,int Jump,bool Colour,bool Confirm,bool Cancel)
{
    const int N=Shelf.Num();
    ShelfAge+=Dt; Confirm=Confirm && ShelfAge>.25;        // the press that opened it never chooses
    if(Move) {
        ShelfIndex=(ShelfIndex+Move+N)%N;
        ShelfSwap=0.; ButtonAge=0.; ShelfPaint=-1;
    }
    if(Jump) {
        // Skip to the first ride of the next or previous family.
        // The strange ones of round six (IslandWagens.h) are a family of their own within each kind.
        const auto Tribe=[&](int k) { const Model& Each=ModelAt(Shelf[k]); return int(Each.kind)*2+(Each.wagen?1:0); };
        const int Now=Tribe(ShelfIndex);
        int i=ShelfIndex;
        for(int n=0;n<N && Tribe(i)==Now;n++) i=(i+Jump+N)%N;
        const int Family=Tribe(i);
        for(int n=0;n<N && Tribe((i-1+N)%N)==Family;n++) i=(i-1+N)%N;
        ShelfIndex=i;
        ShelfSwap=0.; ButtonAge=0.; ShelfPaint=-1;
    }
    if(Colour) { ShelfPaint=ShelfPaint+1>=PaintCount?-1:ShelfPaint+1; ButtonAge=0.; }
    if(Confirm || Cancel) {
        bGarage=false;
        if(Dt>0.) UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_SCREEN garage: %s, ride %d, open for %.1f s"),Confirm?TEXT("chosen"):TEXT("back"),Shelf[ShelfIndex],ShelfAge);
        for(auto* Lamp:Heavens.Show) if(Lamp) Lamp->SetVisibility(false);
        CloseHall();
        if(Confirm) {
            Game.Summon(Shelf[ShelfIndex]);
            if(ShelfPaint>=0) Game.paint[Garage]=PaintAt(ShelfPaint); else if(const int His=CadeauVerf(Shelf[ShelfIndex]); His>=0) Game.paint[Garage]=His;      // the colour his brother gave him
            ViewYaw=Game.Player().yaw;
            ViewPitch=-.15;
            ChimeAge=0.;
        }
        GarageShown=-1;
        if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager)
            PC->PlayerCameraManager->SetGameCameraCutThisFrame();
        UpdateWorld(0.);
        return;
    }
    PoseShowroom(Dt);
}

void AIslandPilot::LoadProgress()
{
    SavedStars=Game.stars; SavedBest=0.; SavedPet=Game.pet.Pack();
    for(double Best:Game.records) SavedBest+=Best;
    if(!bTest) Game.wens.hulp=speler::Gewoon;      // a save from before the helping hand, or none at all: a light hand
    FString Text;
    if(bTest || !wie::Read(Text)) return;
    ReadProgress(Text);
    SavePipe.Launch(TEXT("WesthavenKopie"),[] { wie::Keep(); },UE::Tasks::ETaskPriority::BackgroundNormal);          // the copy of this evening, once
}

// The text of a save (see SaveProgress) back into the game. Lists only ever grow at their end, so an older,
// shorter list of stars fills the first ones and leaves the stars that came later untouched.
void AIslandPilot::ReadProgress(const FString& Text)
{
    TArray<FString> Lines;
    FString(UTF8_TO_TCHAR(island::verhuis::Along(TCHAR_TO_UTF8(*Text)).c_str())).ParseIntoArrayLines(Lines);      // what stood on a place that has moved since, moves along (IslandVerhuis.h)
    SavedSpeech=1;   // saves from before the voice switch open in quiet mode
    int Land=1;      // which island it was written on: 2 since 23 December 2026
    for(const FString& Line:Lines) {
        FString Key,Value;
        if(!Line.Split(TEXT("="),&Key,&Value)) continue;
        if(Key==TEXT("land")) Land=FCString::Atoi(*Value);
        else if(Key==TEXT("stars")) {
            int Index=0;
            for(auto& Item:Game.pickups) {
                if(Item.kind!=Item::Star) continue;
                if(Index<Value.Len() && Value[Index]=='1' && !Item.taken) { Item.taken=true; ++Game.stars; }
                ++Index;
            }
        } else if(Key==TEXT("work")) {
            Game.yards.Unpack(TCHAR_TO_UTF8(*Value.Left(400)));
        } else if(Key==TEXT("calls")) {
            TArray<FString> Parts;
            Value.ParseIntoArray(Parts,TEXT(","));
            for(int i=0;i<Parts.Num() && i<3;i++) Game.rescues[i+1]=FMath::Max(0,FCString::Atoi(*Parts[i]));
        } else if(Key==TEXT("records")) {
            TArray<FString> Parts;
            Value.ParseIntoArray(Parts,TEXT(","));
            for(int i=0;i<Parts.Num() && i<RunCount;i++) Game.records[i]=FCString::Atod(*Parts[i]);
        } else if(Key==TEXT("music")) {
            SavedVolume=Voice.Volume=FMath::Clamp(FCString::Atoi(*Value),0,2);
        } else if(Key==TEXT("voice")) {
            if(Value==TEXT("0") || Value==TEXT("1") || Value==TEXT("2")) SavedSpeech=FCString::Atoi(*Value);
        } else if(Key==TEXT("mouse")) {
            SavedPace=MousePace=FMath::Clamp(FCString::Atoi(*Value),0,2);
        } else if(Key==TEXT("cadeau")) { CadeauLees(Value);
        } else if(Key==TEXT("story")) {
            Saga.Unpack(TCHAR_TO_UTF8(*Value));
            Lore.Shown=Saga.xp; Lore.Saved=Value;
        } else if(Key==TEXT("bouw")) {
            const int Before=Game.toybox.edits;
            Game.toybox.Read(Game,TCHAR_TO_UTF8(*Value),Land<2);      // built on the old island: it comes to stand on the new land, and is written down again
            Making.Saved=Before; Making.bKnown=!Value.IsEmpty();
        } else if(Key==TEXT("kermis")) {
            Game.fair.treats.bears=FMath::Clamp(FCString::Atoi(*Value),0,Treats::BearsAll);       // teddy bears from the fair
        } else if(Key==TEXT("dino")) {
            Game.dinos.Unpack(TCHAR_TO_UTF8(*Value.Left(32))); SavedDino=Game.dinos.Pack();           // which eggs are out
        } else if(Key==TEXT("dieren")) {
            Game.dieren.Unpack(TCHAR_TO_UTF8(*Value.Left(96)));       // who knows him, and the egg
        } else if(Key==TEXT("kerst")) {
            Game.kerst.Load(TCHAR_TO_UTF8(*Value.Left(64))); SavedKerst=Game.kerst.Save(); Kerst.NextDate=0.;
        } else if(Key==TEXT("thuis")) {
            Huis.Load(TCHAR_TO_UTF8(*Value.Left(64)));                      // the photographs in his room, the cakes on the stands
        } else if(Key==TEXT("bed")) {
            if(Thuiswerk) Thuiswerk->Night.Slept=Thuiswerk->Night.Early=FMath::Clamp(FCString::Atoi(*Value),0,Slaap::Beds)-1;      // he went to sleep there: he wakes up there
        } else if(Key==TEXT("meet")) {
            FString A,B; if(Value.Split(TEXT(","),&A,&B)) { Game.meetBest[0]=FMath::Clamp(FCString::Atod(*A),0.,3.9); Game.meetBest[1]=FMath::Clamp(FCString::Atod(*B),0.,3.9); }
        } else if(Key==TEXT("klein")) {
            FString Knop,Rond; if(Value.Split(TEXT(","),&Knop,&Rond)) { Game.klein.knopen=unsigned(FMath::Clamp(FCString::Atoi(*Knop),0,4095)); Game.klein.rondje=FMath::Clamp(FCString::Atod(*Rond),0.,9999.); }      // golden buttons and his best race as small as a mouse
        } else if(Key==TEXT("knuffels")) {
            Game.speel.have=uint32(FMath::Clamp(FCString::Atoi(*Value),0,255));      // won from the claw on his ship
        } else if(Key==TEXT("lijn")) {
            Game.pencil.Read(Game,TCHAR_TO_UTF8(*Value));           // what he drew with the magic pencil
        } else if(Key==TEXT("dorp")) {
            TArray<FString> Part; Value.Left(48).ParseIntoArray(Part,TEXT(",")); auto& D=Game.dorp;       // what he did between the villages, and how high the heap of gold is
            if(Part.Num()>=4) { D.stars=FMath::Max(0,FCString::Atoi(*Part[0]))&0x0fffffff; D.runs=FMath::Clamp(FCString::Atoi(*Part[1]),0,1000000); D.best=FMath::Clamp(FCString::Atoi(*Part[2]),0,64); D.berg=FMath::Clamp(FCString::Atoi(*Part[3])/200.,0.,1.); }
        } else if(Key==TEXT("tocht")) {
            FString Done,Gold; if(!Value.Split(TEXT(","),&Done,&Gold)) Done=Value; Game.tocht->gedaan=uint32(FMath::Clamp(FCString::Atoi(*Done),0,0xffff)); Game.tocht->diep.schat=FMath::Clamp(FCString::Atoi(*Gold),0,1000000);      // which parts of the long adventure he did
        } else if(Key==TEXT("regie")) {
            Game.regie.Load(TCHAR_TO_UTF8(*Value.Left(4096)));       // which stories he has seen, and what he made in the sky
        } else if(Key==TEXT("binnen")) {
            ReadSeat(Value.Left(8));       // from which rides he looks out of his own seat
        } else if(Key==TEXT("samen")) {
            SamenDeeds.Unpack(TCHAR_TO_UTF8(*Value));       // the book of what they did with two
        } else if(Key==TEXT("plekken")) {
            FString A,B; if(Value.Split(TEXT(","),&A,&B)) { Saga.far[0]=FCString::Strtoui64(*A,nullptr,10); Saga.far[1]=FCString::Strtoui64(*B,nullptr,10); }
        } else if(Key==TEXT("groot")) {
            Saga.look.grown=FMath::Clamp(FCString::Atoi(*Value),0,1);                                 // as big as his father
        } else if(Key==TEXT("zeilen")) {
            FString Up,Wash; if(!Value.Split(TEXT(","),&Up,&Wash)) Up=Value;
            Game.werf.jachten.Hang(unsigned(FMath::Clamp(FCString::Atoi(*Up),0,4095))); Game.werf.jachten.washed=FMath::Clamp(FCString::Atoi(*Wash),0,1000000);
        } else if(Key==TEXT("zoefbouw")) {
            Game.werf.zwaai.Build(FMath::Clamp(FCString::Atoi(*Value),0,1295));                       // the parts he put on the little plane
        } else if(Key==TEXT("raket")) {
            FString Coat,Smoke,Hat; if(Value.Split(TEXT(","),&Coat,&Smoke)) { if(Smoke.Split(TEXT(","),&Smoke,&Hat)) Game.space.hat=FMath::Clamp(FCString::Atoi(*Hat),-1,island::Spaceport::Hats-1); Game.space.coat=FMath::Clamp(FCString::Atoi(*Coat),0,4); Game.space.smoke=FMath::Clamp(FCString::Atoi(*Smoke),0,5); }     // the colours he gave the rocket and its smoke
        } else if(Key==TEXT("hond")) {
            Game.pet.Unpack(TCHAR_TO_UTF8(*Value.Left(64)));
        } else if(Key==TEXT("stadion")) {
            Game.stadion.Read(TCHAR_TO_UTF8(*Value.Left(64)));                                        // cups, goals, matches, his number and his team
        } else if(Key==TEXT("speler")) {
            Game.wens.Read(TCHAR_TO_UTF8(*Value.Left(64)));                                          // how he likes it: the helping hand, the feel of the rides
        } else if(Key==TEXT("wiel")) {
            wiel::Read(TCHAR_TO_UTF8(*Value.Left(400)),Wiel.Kept,Wiel.Knows); Wiel.Today=Wiel.Kept;       // which buttons he knows, and how long he has played today (IslandWiel.h)
        } else if(Key==TEXT("held")) {
            HeldRead(Value.Left(48));       // his suit and its colours (IslandHeldKast.cpp)
        } else if(Key==TEXT("ride")) {
            for(int i=0;i<Shelf.Num();i++) if(Value==ModelAt(Shelf[i]).id) ShelfIndex=i;
        }
    }
    SavedStars=Game.stars; SavedBest=0.; SavedBears=Game.fair.treats.bears; SavedDino=Game.dinos.Pack(); SavedMore=SaveMore();
    for(double Best:Game.records) SavedBest+=Best;
    Voice.SetMode(SavedSpeech);
    SavedCalls=Game.rescues[1]+Game.rescues[2]+Game.rescues[3];
    int Total=0;
    for(const auto& Item:Game.pickups) if(Item.kind==Item::Star) ++Total;
    UE_LOG(LogTemp,Display,TEXT("ISLAND_SAVE stars %d of %d, xp %d, done %u, calls %d, story %d chars"),Game.stars,Total,Saga.xp,unsigned(Saga.done),SavedCalls,Lore.Saved.Len());
}

void AIslandPilot::SaveDone() { if(BlokShow) BlokShow->Keep(true); SavePipe.WaitUntilEmpty(); if(!bTest) wie::Note(); }

void AIslandPilot::SaveProgress()
{
    double Best=0.;
    for(double Time:Game.records) Best+=Time;
    const int Calls=Game.rescues[1]+Game.rescues[2]+Game.rescues[3];
    // The story changes a little all the time, so it is looked at every two seconds.
    FString Tale=Lore.Saved;
    if(!bTest && Lore.SaveAge>2.) { Lore.SaveAge=0.; Tale=UTF8_TO_TCHAR(Saga.Pack().c_str()); }
    const bool Built=!bTest && Game.toybox.edits!=Making.Saved && Making.SaveAge>1.5;      // not for every stone of a row
    const FString Labour=UTF8_TO_TCHAR(Game.yards.Pack().c_str());
    if(bTest || bWaking || wie::Id()==spelers::Nobody || (!Built && SaveMore()==SavedMore && Tale==Lore.Saved && Labour==Workshop.Saved && Game.stars==SavedStars && Best==SavedBest && Calls==SavedCalls && Voice.Volume==SavedVolume && Voice.Mode()==SavedSpeech && MousePace==SavedPace && Game.pet.Pack()==SavedPet && Game.fair.treats.bears==SavedBears && Game.dinos.Pack()==SavedDino && Game.kerst.Save()==SavedKerst)) return;
    Lore.Saved=Tale; Workshop.Saved=Labour; SavedMore=SaveMore();
    Making.Saved=Game.toybox.edits; Making.SaveAge=0.;
    SavedStars=Game.stars; SavedBest=Best; SavedCalls=Calls; SavedVolume=Voice.Volume; SavedSpeech=Voice.Mode(); SavedPace=MousePace; SavedPet=Game.pet.Pack(); SavedBears=Game.fair.treats.bears; SavedDino=Game.dinos.Pack(); SavedKerst=Game.kerst.Save();
    // On the side, because a disk that wakes up can take a tenth of a second. First beside the old one, so that there is
    // always a whole one even if the power goes; one after the other, so that the last one stays.
    SavePipe.Launch(TEXT("WesthavenSave"),[Text=ProgressText(Tale)] { wie::Write(Text); },UE::Tasks::ETaskPriority::BackgroundNormal);
}

// Whoever has something to keep writes one line here and reads it above under the same key: nothing else has to change for it.
FString AIslandPilot::SaveMore() const
{
    FString S;
    S+=FString::Printf(TEXT("stadion=%s\n"),UTF8_TO_TCHAR(Game.stadion.Tell().c_str()));       // cups, goals, matches, his number and his team
    S+=FString::Printf(TEXT("binnen=%s\n"),*SeatText());                                   // from which rides he looks out of his own seat
    S+=FString::Printf(TEXT("samen=%s\n"),UTF8_TO_TCHAR(SamenDeeds.Pack().c_str()));         // the book of what they did with two
    S+=FString::Printf(TEXT("zeilen=%u,%d\n"),Game.werf.jachten.Which(),Game.werf.jachten.washed);           // which sails of the marina stand, and the coat of the duck
    if(const int All=Game.werf.zwaai.Built()) S+=FString::Printf(TEXT("zoefbouw=%d\n"),All);                  // the parts he put on the little plane
    S+=FString::Printf(TEXT("thuis=%s\nknuffels=%u\n"),UTF8_TO_TCHAR(Huis.Save().c_str()),Game.speel.have);      // his house: photographs and cakes; what he won on his ship
    if(Game.meetBest[0]>1. || Game.meetBest[1]>1.) S+=FString::Printf(TEXT("meet=%.2f,%.2f\n"),Game.meetBest[0],Game.meetBest[1]);      // how high they reached at the giraffe
    if(Thuiswerk) S+=FString::Printf(TEXT("bed=%d\n"),Thuiswerk->Night.Slept+1);                // the bed he went to sleep in just now, or 0
    S+=FString::Printf(TEXT("raket=%d,%d,%d\n"),Game.space.coat,Game.space.smoke,Game.space.hat);                 // the colours he gave the rocket and its smoke, and its hat
    S+=FString::Printf(TEXT("dorp=%d,%d,%d,%d\n"),Game.dorp.stars,Game.dorp.runs,Game.dorp.best,int(Game.dorp.berg*200.+.5));     // sledge, cable car, mine train; the heap of gold
    S+=FString::Printf(TEXT("tocht=%u,%d\n"),Game.tocht->gedaan,Game.tocht->diep.schat);                           // the long adventure: which parts he did, how often he opened the chest
    if(const std::string Told=Game.regie.Save(); Told.size()) S+=FString::Printf(TEXT("regie=%s\n"),UTF8_TO_TCHAR(Told.c_str()));      // the stories of the hidden director
    S+=FString::Printf(TEXT("groot=%d\n"),Saga.look.grown);                                // as big as his father
    S+=FString::Printf(TEXT("dieren=%s\n"),UTF8_TO_TCHAR(Game.dieren.Pack().c_str()));          // who knows him, and the egg
    S+=FString::Printf(TEXT("lijn=%s\n"),*PenShow->Saved());                                // what he drew with the magic pencil
    if(Game.klein.knopen || Game.klein.rondje>0.) S+=FString::Printf(TEXT("klein=%u,%.2f\n"),Game.klein.knopen,Game.klein.rondje);      // golden buttons and his best race as small as a mouse
    if(Saga.far[0] || Saga.far[1]) S+=FString::Printf(TEXT("plekken=%llu,%llu\n"),Saga.far[0],Saga.far[1]);       // the places of the archipelago that he found
    if(wie::Id()!=spelers::Nobody) S+=FString::Printf(TEXT("wie=%s\n"),UTF8_TO_TCHAR(spelers::Wie(wie::Kleur(),wie::Zelf()).c_str()));      // the colour of his card, and a name if he has one (IslandSpelers.h)
    if(const FString Kado=CadeauText(); !Kado.IsEmpty()) S+=TEXT("cadeau=")+Kado+TEXT("\n");      // the rides his brother gave him, with their colour (IslandSpelersPost.h)
    S+=FString::Printf(TEXT("speler=%s\n"),UTF8_TO_TCHAR(Game.wens.Pack().c_str()));          // how he likes it (IslandSpeler.h)
    if(Wiel.Kept.day) S+=FString::Printf(TEXT("wiel=%s\n"),UTF8_TO_TCHAR(wiel::Pack(Wiel.Kept,Wiel.Knows).c_str()));     // which buttons he knows, and how long he has played today
    S+=HeldTell();                                                                          // his suit, and the colours he gave each
    return S;
}

FString AIslandPilot::ProgressText(const FString& Tale) const
{
    FString Stars,Records;
    for(const auto& Item:Game.pickups) if(Item.kind==Item::Star) Stars+=Item.taken?TEXT("1"):TEXT("0");
    for(double Time:Game.records) Records+=FString::Printf(TEXT("%.3f,"),Time);
    const FString Ride=Shelf.IsValidIndex(ShelfIndex)?FString(ModelAt(Shelf[ShelfIndex]).id):FString();
    return FString::Printf(TEXT("land=3\nstars=%s\nrecords=%s\nride=%s\ncalls=%d,%d,%d\nmusic=%d\nvoice=%d\nmouse=%d\nwork=%s\nhond=%s\nkermis=%d\ndino=%s\nkerst=%s\n%sstory=%s\nbouw=%s\n"),*Stars,*Records,*Ride,
        Game.rescues[1],Game.rescues[2],Game.rescues[3],Voice.Volume,Voice.Mode(),MousePace,UTF8_TO_TCHAR(Game.yards.Pack().c_str()),UTF8_TO_TCHAR(Game.pet.Pack().c_str()),Game.fair.treats.bears,UTF8_TO_TCHAR(Game.dinos.Pack().c_str()),UTF8_TO_TCHAR(Game.kerst.Save().c_str()),*SaveMore(),*Tale,UTF8_TO_TCHAR(Game.toybox.Text().c_str()));
}

// Free-play checks for the packaged smoke test: every ride from the garage, the
// showroom, hovering, a skydive, the stunt park, the football, a boat jump and the hose.
bool AIslandPilot::TestPlay(Control& Input,bool First,double Frame)
{
    const int Step=TestStage-PlayBase;
    if(Step<0 || Step>=PlayStages) return false;
    if(Step>=PlayStages-CrashStages) { TestCrash(Step-(PlayStages-CrashStages),Input,First,Frame); return true; }
    const Pose& P=Game.Player();
    auto Next=[&](const FString& Name) {
        UE_LOG(LogTemp,Display,TEXT("ISLAND_STEP %d %s / %.1fm, %.1fm, %.1fm"),TestStage,*Name,P.x,P.y,P.z);
        Capture(Name);
        TestTimer=0.; TestStage++;
        PlayStage=PlayIndex=0;
    };
    auto Fail=[&](const TCHAR* What) {
        UE_LOG(LogTemp,Error,TEXT("ISLAND_PLAY_FAIL %s stage %d ride %d at %.1f %.1f %.1f"),What,TestStage,int(Game.active),P.x,P.y,P.z);
    };
    auto Once=[&](double At) { return TestTimer>At && TestTimer<=At+Frame; };
    auto Seat=[&](Vehicle Ride,Pose Start) {
        Game.active=Ride;
        Game.Recover();
        Game.fleet[Ride]=Start;
        ViewYaw=Start.yaw;
        UpdateWorld(0.);
    };
    // One emergency call from the siren to the medals. The ride is set down beside
    // whatever the call points at: finding the way is the player's part, not the test's.
    auto Duty=[&](std::initializer_list<const char*> Wanted,const TCHAR* Shot) {
        const Call& Job=Game.call;
        if(First) {
            // Nothing left over from the call before this one.
            Game.EndCall();
            Game.toast=Toast::None;
            Game.Travel(0);
            Game.Summon(PickModel(Wanted));
            UpdateWorld(0.);
            Input.horn=true;
            return;
        }
        const double Since=TestTimer-PlayIndex*.01;
        const auto Mark=[&](int Stage) { PlayStage=Stage; PlayIndex=int(TestTimer*100.); };
        const auto Beside=[&](const Pose& Goal,double Back,double Up) {
            Pose& Ride=Game.fleet[Game.active];
            double X=Goal.x-Back;
            if(Back>0. && Game.Obstructed(X,Goal.y,Goal.z+.4,2.4)) X=Goal.x;
            Ride={X,Goal.y,Up>0.?Goal.z+Up:Game.Floor(X,Goal.y,Goal.z+3.),0.};
            if(Up>0.) Game.airborne=true;
            ViewYaw=0.;
        };
        const bool Heli=Game.Hovering();
        if(PlayStage==0) {
            if(Job.stage==0 && TestTimer>.5) { Fail(TEXT("no call")); Next(FString(Shot)+TEXT("-none")); return; }
            if(TestTimer>1.5 && Job.stage>0) {
                Capture(FString(Shot)+TEXT("-melding"));
                const Task Work=StoryAt(Job.story).task;
                Beside(Job.guest,Work==Task::Douse?16.:Work==Task::Catch?13.:6.,Heli?17.:0.);
                Mark(1);
            }
        } else if(PlayStage==1) {
            if(Heli && Job.stage<3) Input.up=P.z-Job.guest.z<15.?.4:0.;
            if(Since>1.3 && Since<=1.3+Frame) Capture(FString(Shot)+TEXT("-ter-plaatse"));
            if(Since>1.6 && StoryAt(Job.story).task==Task::Catch && Job.stage<4) Beside(Job.guest,0.,0.);
            if(Job.stage==3) Mark(2);
        } else if(PlayStage==2) {
            if(Since>1.1) { Capture(FString(Shot)+TEXT("-aan-boord")); Beside(Job.goal,0.,Heli?9.:0.); Mark(3); }
        } else if(PlayStage==3 && Heli) Input.up=-.5;
        if(Job.stage==4 && PlayStage<4) Mark(4);
        if((PlayStage==4 && Since>.9) || TestTimer>32.) {
            if(PlayStage<4 || Game.toast!=Toast::Rescue) {
                Fail(TEXT("call"));
                UE_LOG(LogTemp,Display,TEXT("ISLAND_NOTE call: story %d stage %d step %d busy %.2f after %.1f s"),
                    Job.story,Job.stage,PlayStage,Job.busy,TestTimer);
            }
            Next(FString(Shot)+TEXT("-klaar"));
        }
    };
    switch(Step) {
    case 0: {
        // Every ride on the shelf, summoned beside the runway and driven off.
        if(PlayIndex>=Shelf.Num()) { Next(TEXT("46-garage")); break; }
        const int Chosen=Shelf[PlayIndex];
        const Model& M=ModelAt(Chosen);
        if(PlayStage==0) {
            Game.Travel(1);
            Game.fleet[Foot]={at::VX(-262.),at::VY(-34.),Ground,.5};
            Game.Summon(Chosen);
            Game.paint[Garage]=PlayIndex%3==2?PaintAt(PlayIndex):M.paint;
            ViewYaw=Game.Player().yaw+.9; ViewPitch=-.2; CameraWait=3.;
            UpdateWorld(0.);
            PlayStage=1; TestTimer=0.;
        }
        Input.go=TestTimer>.7?1.:0.;
        if(Once(.62)) Capture(FString::Printf(TEXT("Ride-%02d-%s"),PlayIndex,ANSI_TO_TCHAR(M.id)));
        if(TestTimer>2.4) {
            if(Game.active!=Garage || Game.model[Garage]!=Chosen || Game.splash>0. || FMath::Abs(P.speed)<2.) Fail(ANSI_TO_TCHAR(M.id));
            ++PlayIndex; PlayStage=0; TestTimer=0.;
        }
        break;
    }
    case 1: {
        // The showroom itself, one picture per family.
        if(First) { Game.Travel(1); UpdateWorld(0.); OpenGarage(); ShelfIndex=0; }
        const double Slot=FMath::Fmod(TestTimer,1.2);
        if(Slot>1.2-Frame && PlayIndex<4) { BrowseGarage(Frame,0,1,PlayIndex%2==1,false,false); ++PlayIndex; }
        else if(bGarage && PlayIndex<4) BrowseGarage(Frame,0,0,false,false,false);
        if(Slot>.9 && Slot<=.9+Frame && PlayIndex<4) Capture(FString::Printf(TEXT("Showroom-%d"),PlayIndex));
        if(PlayIndex>=4) {
            const int Chosen=Shelf[ShelfIndex];
            BrowseGarage(Frame,0,0,false,true,false);
            if(bGarage || Game.active!=Garage || Game.model[Garage]!=Chosen) Fail(TEXT("showroom"));
            Next(TEXT("47-summoned"));
        }
        break;
    }
    case 2: {
        if(First) { Game.Travel(1); Game.fleet[Foot]={at::VX(-262.),at::VY(-34.),Ground,0.}; Game.Summon(PickModel({"Ecureuil","Chopper"})); UpdateWorld(0.); }
        if(TestTimer<4.) Input.up=1.;
        else if(TestTimer<5.5) { if(Once(5.4) && (!Game.airborne || P.z<30. || FMath::Abs(P.vz)>1.5)) Fail(TEXT("hover")); }
        else if(TestTimer<9.5) { Input.go=1.; Input.steer=TestTimer>7.5?.5:0.; if(Once(8.6)) Capture(TEXT("48-heli")); }
        else if(PlayStage==0) {
            // Below parachute height the same button sets it down by itself.
            if(P.z-Game.Floor(P.x,P.y,P.z)>36.) Input.up=-1.;
            else { Input.use=true; PlayStage=1; }
        } else if(!Game.airborne || TestTimer>40.) {
            if(Game.airborne || Game.active!=Garage) Fail(TEXT("heli landing"));
            Next(TEXT("48-landed"));
        }
        break;
    }
    case 3: {
        if(First) {
            Game.Travel(1); Game.fleet[Foot]={at::VX(-262.),at::VY(-34.),Ground,0.};
            Game.Summon(FindModel("Plane"));
            Game.fleet[Garage]={at::VX(-60.),at::VY(40.),340.,.3,0.,0.,52.,0.};
            Game.airborne=true;
            UpdateWorld(0.);
        }
        Input.go=Game.active==Garage?1.:.6;
        if(Once(.5)) Input.use=true;
        if(Once(1.9)) { if(!Game.skydive || Game.active!=Foot) Fail(TEXT("skydive")); Capture(TEXT("49-skydive")); }
        if(Game.chute && PlayStage==0) { PlayStage=1; PlayIndex=int(TestTimer*100.); }
        if(PlayStage==1 && TestTimer>PlayIndex*.01+2.2) { Capture(TEXT("50-parachute")); PlayStage=2; }
        if(TestTimer>3. && (!Game.airborne || TestTimer>90.)) {
            if(Game.airborne || Game.splash>0. || PlayStage<2) Fail(TEXT("parachute"));
            Next(TEXT("50-landed"));
        }
        break;
    }
    case 4: {
        if(First) { Game.Travel(0); Game.fleet[Foot]={at::PX(-1412.),at::PY(88.),Ground,0.}; Game.Summon(PickModel({"Aventador","SportGT"})); UpdateWorld(0.); }
        Input.go=1.; Input.boost=true;
        if(Game.airTime>.3 && Game.flips<2 && !Game.flip) Input.jump=true;
        if(Game.airTime>1.25 && Game.airTime<=1.25+Frame && PlayStage==0) { Capture(TEXT("51-stunt")); PlayStage=1; }
        if(P.x>at::PX(-1095.) && PlayStage==1) { Capture(TEXT("52-pins")); PlayStage=2; }
        if(TestTimer>9. || P.x>at::PX(-900.)) {
            if(Game.smashed<4 || PlayStage<1) Fail(TEXT("stunt park"));
            Next(TEXT("52-park"));
        }
        break;
    }
    case 5: {
        if(First) Seat(Striker,{PitchX-34.,PitchY});
        Input.go=Game.goals?0.:.8;
        Input.brake=Game.goals?1.:0.;
        // Frames since the goal. The timer stays: a reset would seat the car at the start again.
        if(Game.goals) ++PlayIndex;
        if(PlayIndex>20 || TestTimer>12.) {
            if(!Game.goals) Fail(TEXT("football"));
            Next(TEXT("53-goal"));
        }
        break;
    }
    case 6: {
        const Ramp& R=Ramps[LandRamps];
        if(First) Seat(Launch,{R.y,R.start-55.,Afloat,PI*.5});
        Input.go=1.;
        if(Game.airborne && PlayStage==0 && Game.airTime>.35) { Capture(TEXT("54-boatjump")); PlayStage=1; }
        if((PlayStage==1 && !Game.airborne) || TestTimer>12.) {
            if(PlayStage<1 || Game.active!=Launch) Fail(TEXT("boat ramp"));
            Next(TEXT("54-splash"));
        }
        break;
    }
    case 7: {
        if(!Game.fires.size()) { Next(TEXT("55-nofire")); break; }
        if(First) {
            auto& Fire=Game.fires[0];
            Fire.heat=1.;
            Game.Travel(0);
            Game.fleet[Foot]={Fire.x-17.,Fire.y+3.,Ground,0.};
            Game.Summon(PickModel({"Brandweer","FireVan"}));
            UpdateWorld(0.);
            Input.horn=true;
        }
        if(Once(1.6)) { if(!Game.siren || Game.hose<0) Fail(TEXT("hose")); Capture(TEXT("55-hose")); }
        if(Game.toast==Toast::Fire || TestTimer>9.) {
            if(Game.toast!=Toast::Fire) Fail(TEXT("fire"));
            Next(TEXT("55-fire-out"));
        }
        break;
    }
    case 8: Duty({"Politie","PoliceSuv"},TEXT("57-politie")); break;
    case 9: Duty({"Brandweer","FireVan"},TEXT("58-brandweer")); break;
    case 10: Duty({"Ambulance","Van"},TEXT("59-ambulance")); break;
    case 11: Duty({"AW139","Ecureuil","Chopper"},TEXT("60-redding")); break;
    default: {
        if(First) {
            // The route has already picked up the stars along the first road.
            for(auto& Token:Game.pickups) Token.taken=false;
            Game.stars=0;
            Game.Travel(0); Input.use=true; break;
        }
        Input.go=1.;
        // Count the frames the star pop-up is up. The timer stays: a reset would run the setup again.
        if(Game.stars>0 && Game.toast==Toast::Star) ++PlayStage;
        if(PlayStage>=10 || TestTimer>9.) {
            if(PlayStage<10) {
                Fail(TEXT("star"));
                UE_LOG(LogTemp,Display,TEXT("ISLAND_NOTE star: %d found, toast %d, after %.2f s at %.1f m/s"),
                    Game.stars,int(Game.toast),TestTimer,P.speed);
            }
            Next(TEXT("61-star"));
        }
    }
    }
    return true;
}
