// The railway as he sees it move: the bodies of the four trains with their light, wheels, rods, doors and pantograph, smoke, steam and
// fire, the signals, the clocks and the cases on the platforms, the lamps in the dark, and the picture from over the roof or from his
// own seat. Where a train is and what it does is all in IslandRail.cpp; the people are in IslandRailFolk.cpp, the sounds in
// IslandRailSound.cpp, what stands still in IslandRailway.inl.
#include "IslandGame.h"
#include "IslandRailShow.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "IslandHero.inl"

using namespace island;

double IslandTune(const TCHAR* Key,double Value);

namespace railshow
{
constexpr double Reach=330.;                             // nearer than this the wheels turn
double Deg(double A) { return FMath::RadiansToDegrees(A); }
FTransform Frame(const Pose& C) { return FTransform(FRotator(Deg(C.pitch),Deg(C.yaw),0.),FVector(C.x,C.y,C.z)*100.); }
FTransform At(double X,double Y,double Z,const FQuat& Q=FQuat::Identity) { return FTransform(Q,FVector(X,Y,Z)*100.); }
FQuat WheelRoll(double A) { return FQuat(FVector::YAxisVector,FMath::Fmod(A,2.*PI)); }       // forward: the top goes ahead
FTransform Away(const FTransform& Near) { return FTransform(FQuat::Identity,Near.GetLocation(),FVector(.0001)); }
double Ease(double A,double B,double X) { return FMath::SmoothStep(A,B,X); }
// Beside the line: `Out` metres to the right of the way the trains run.
FVector Beside(const RailPoint& P,double Out,double Up) { return FVector(P.x-FMath::Sin(P.yaw)*Out,P.y+FMath::Cos(P.yaw)*Out,P.z+Up); }

const float (&Cows())[6][4]
{
    static const float All[6][4]={{-4.727f,1.144f,2.58f,55.8f},{-3.027f,-1.094f,2.58f,-55.8f},{-1.427f,1.144f,2.58f,55.8f},{2.673f,-1.094f,2.58f,-55.8f},{4.373f,1.144f,2.58f,55.8f},{5.973f,-1.094f,2.58f,-55.8f}};
    return All;
}

UInstancedStaticMeshComponent* Batch(AIslandPilot* Owner,const TCHAR* Name,int Count,float Cull,bool bShadow,bool bRoof=true)
{
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Rail/SM_Rail%s.SM_Rail%s"),Name,Name),nullptr,LOAD_NoWarn|LOAD_Quiet);
    if(!Mesh || Count<1) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MISSING_MESH Rail/%s"),Name); return nullptr; }
    auto* Body=NewObject<UInstancedStaticMeshComponent>(Owner);
    Body->SetupAttachment(Owner->GetRootComponent());
    Body->SetMobility(EComponentMobility::Movable);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetStaticMesh(Mesh);
    Body->SetHasPerInstancePrevTransforms(true);
    Body->bAffectDistanceFieldLighting=false;
    Body->SetAffectDynamicIndirectLighting(false);
    Body->SetCastShadow(bShadow);
    for(int i=0;i<Count;i++) Body->AddInstance(FTransform(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.0001)),false);
    if(Cull>0.f) Body->SetCullDistances(int32(Cull*85.f),int32(Cull*100.f));
    Body->RegisterComponent();
    if(bRoof) Body->SetCustomPrimitiveDataFloat(0,1.f);
    return Body;
}
void Raise(FRailShow::FMany& Many,AIslandPilot* Owner,const TCHAR* Name,int Count,float Cull,bool bShadow,int Train=-1,bool bRoof=true)
{
    Many.Body=Batch(Owner,Name,Count,Cull,bShadow,bRoof);
    Many.Now.Init(FTransform(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.0001)),FMath::Max(0,Count));
    Many.Train=Train;
}
}
using namespace railshow;

void FRailShow::FMany::Show(bool On)
{
    if(!Body || bSeen==On) return;
    bSeen=On; if(On) bFresh=true;
    Body->SetVisibility(On);
}
void FRailShow::FMany::Send(double)
{
    if(!Body || !bSeen || !Now.Num()) return;
    if(bFresh || Was.Num()!=Now.Num()) { Was=Now; bFresh=false; bStill=false; }
    else {
        // Put somewhere else altogether: no smear. And what stands still is not sent again and again.
        bool bSame=true;
        for(int i=0;i<Now.Num();i++) {
            if(FVector::DistSquared(Now[i].GetLocation(),Was[i].GetLocation())>250000. || (Was[i].GetScale3D().X<.01)!=(Now[i].GetScale3D().X<.01)) { Was[i]=Now[i]; bSame=false; }
            else if(bSame && !Now[i].Equals(Was[i],1.e-4)) bSame=false;
        }
        if(bSame && bStill) return;
        bStill=bSame;
    }
    Body->BatchUpdateInstancesTransforms(0,Now,Was,true,false,false);
    Was=Now;
}

// What moves is made here, after everything that stands still (IslandRailway.inl calls it).
void AIslandPilot::RaiseRail()
{
    using R=FRailShow;
    if(!RailShow) RailShow=MakeShared<FRailShow>();
    auto& S=*RailShow;
    struct FKind { R::EPart Part; const TCHAR* Name; int Count; float Cull; int Train; };
    static const FKind Kinds[]={
        {R::DriveWheel,TEXT("StoomWiel"),3,420.f,1},{R::LoopWheel,TEXT("LoopWiel"),6+3*4,320.f,1},{R::Coupling,TEXT("StoomKoppel"),2,320.f,1},{R::Rod,TEXT("StoomDrijf"),2,320.f,1},{R::Crosshead,TEXT("StoomKruis"),2,260.f,1},{R::Bell,TEXT("StoomBel"),1,260.f,1},
        {R::FastWheel,TEXT("Wiel"),16,320.f,0},{R::SunWheel,TEXT("Wiel"),16,320.f,2},{R::LoadWheel,TEXT("GWiel"),40,320.f,3},
        {R::FastDoor,TEXT("SnelDeur"),28,330.f,0},{R::SunDoor,TEXT("ZonDeur"),20,330.f,2},{R::WireUp,TEXT("Stroom"),1,330.f,0},{R::WireDown,TEXT("StroomDicht"),1,330.f,0},
        {R::CowHead,TEXT("KoeKop"),6,300.f,3},{R::DinoNeck,TEXT("DinoNek"),1,330.f,3}};
    for(const FKind& K:Kinds) {
        const bool bBig=K.Part==R::DriveWheel || K.Part==R::DinoNeck || K.Part==R::CowHead;
        Raise(S.Parts[K.Part],this,K.Name,K.Count,K.Cull,bBig,K.Train);
        S.Parts[K.Part].Show(false);
    }
    // The doors of the second express and the second sun train wear its colour.
    for(int k=0;k<2;k++) if(auto* Body=S.Parts[k?R::SunDoor:R::FastDoor].Body) {
        S.DoorOf[k][0]=S.DoorOf[k][1]=Body->GetStaticMesh(); Cupboard.AddUnique(Body->GetStaticMesh());
        const FString Path=FString(TEXT("/Game/Rail/SM_Rail"))+(k?TEXT("ZonDeur2"):TEXT("SnelDeur2"));
        if(FPackageName::DoesPackageExist(Path)) if(auto* Leaf=LoadObject<UStaticMesh>(nullptr,*Path)) { S.DoorOf[k][1]=Leaf; Cupboard.AddUnique(Leaf); }
    }
    // The signals: how many arms, and how many lamps.
    int Arms=0,Lights=0;
    for(R::FSignal& G:S.Signals) { if(G.Arm>=0) G.Arm=Arms++; if(G.Lamp>=0) G.Lamp=Lights++; }
    if(Arms) Raise(S.Arms,this,TEXT("SeinArm"),Arms,700.f,false,-1,false);
    static const TCHAR* LensName[3]={TEXT("LampRood"),TEXT("LampGeel"),TEXT("LampGroen")};
    if(Lights) for(int k=0;k<3;k++) Raise(S.Lamps[k],this,LensName[k],Lights,520.f,false);
    int Count[2]={}; for(R::FClock& C:S.Clocks) C.Slot=Count[C.Sort]++;
    static const TCHAR* Hand[2][2]={{TEXT("WijzerUur"),TEXT("WijzerMin")},{TEXT("GevelUur"),TEXT("GevelMin")}};
    for(int s=0;s<2;s++) for(int h=0;h<2;h++) if(Count[s]) Raise(S.Hands[s][h],this,Hand[s][h],Count[s],s?260.f:90.f,false);
    static const TCHAR* Cased[4]={TEXT("Koffer"),TEXT("Hoedendoos"),TEXT("KofferB"),TEXT("KofferC")};
    int Boxes[4]={}; for(R::FCase& C:S.Cases) C.Slot=Boxes[C.Sort]++;
    for(int k=0;k<4;k++) if(Boxes[k]) Raise(S.Loose[k],this,Cased[k],Boxes[k],120.f,false);
    for(R::FCase& C:S.Cases) if(S.Loose[C.Sort].Now.IsValidIndex(C.Slot)) S.Loose[C.Sort].Now[C.Slot]=C.Home;
    for(R::FMany& Many:S.Loose) Many.Send(0.);
    Raise(S.Spout,this,TEXT("GoudTuit"),1,420.f,false); Raise(S.Crank,this,TEXT("GoudRad"),1,160.f,false);
    Raise(S.Heaps,this,TEXT("GoudBult"),TrainCount/TrainLooks,420.f,false); Raise(S.Lumps,this,TEXT("GoudKlomp"),32,160.f,false); S.Falling.SetNum(32);
    static const TCHAR* Truck[6]={TEXT("HefWagen"),TEXT("HefMast"),TEXT("HefVork"),TEXT("HefKist0"),TEXT("HefKist1"),TEXT("HefKist2")};
    for(int k=0;k<6;k++) Raise(k<3?S.Hef[k]:S.HefCrates[k-3],this,Truck[k],1,320.f,true,-1,false);
    Raise(S.HefWheels,this,TEXT("HefWiel"),4,220.f,true,-1,false);
    if(S.BalloonAt.Num()) { Raise(S.Balloons,this,TEXT("Ballonnen"),S.BalloonAt.Num(),260.f,false); S.Balloons.Now=S.BalloonAt; S.Balloons.Send(0.); }
    if(S.ChimeAt.Num()) { Raise(S.Chime,this,TEXT("Dorpsbel"),S.ChimeAt.Num(),160.f,false); S.Chime.Now=S.ChimeAt; S.Chime.Send(0.); }
    if(S.LeverFoot.Num()) {
        Raise(S.Levers,this,TEXT("HefboomArm"),S.LeverFoot.Num(),220.f,false); S.Levers.Now=S.LeverFoot; S.Levers.Send(0.);
        static const struct { const TCHAR* Name; int Count; } Small[8]={{TEXT("Snel"),1},{TEXT("Stoom"),1},{TEXT("Zon"),1},{TEXT("Diesel"),1},{TEXT("Wiel"),4},{TEXT("StoomWiel"),3},{TEXT("LoopWiel"),6},{TEXT("GWiel"),4}};
        for(int i=0;i<8;i++) { Raise(S.Models[i],this,Small[i].Name,Small[i].Count,70.f,false); if(S.Models[i].Body) { S.Models[i].Body->SetCustomPrimitiveDataFloat(1,.35f); S.Models[i].Body->SetCustomPrimitiveDataFloat(2,11.f); } S.Models[i].Show(false); }
    }
    for(R::FCeiling& C:S.Ceiling) for(UPointLightComponent*& Lamp:C.Light) {
        Lamp=NewObject<UPointLightComponent>(this);
        Lamp->SetupAttachment(GetRootComponent()); Lamp->SetMobility(EComponentMobility::Movable);
        Lamp->SetIntensityUnits(ELightUnits::Candelas); Lamp->SetIntensity(0.f); Lamp->SetAttenuationRadius(680.f); Lamp->SetSourceRadius(40.f);
        Lamp->SetLightColor(FLinearColor(1.f,.86f,.66f)); Lamp->SetSpecularScale(0.f); Lamp->SetCastShadows(false); Lamp->SetVisibility(false);
        Lamp->RegisterComponent();
    }
    S.Minute=-1; S.NextLook=0.;
}

// The gold of Goudstad: the wheel turns, the spout comes down, lumps rain into the wagon and the heap grows; now and then one jumps over the edge.
void AIslandPilot::RailGold(double Dt,const FVector& Eye)
{
    auto& S=*RailShow; const Railway& Line=Game.rail;
    if(!S.Spout.Now.Num() || !S.Crank.Now.Num() || !S.Lumps.Now.Num()) return;
    for(int k=0;k<S.Heaps.Now.Num();k++) {
        const int t=Train::Freight==Line.trains[3].look?3+k*TrainLooks:-1; if(t<0 || t>=TrainCount) break;
        const double Full=Line.gold[size_t(t)]; const FTransform Car=Frame(Line.CarPose(t,Railway::GoldCar));
        FTransform Lies=At(0.,0.,3.06-.75*(1.-Full)); Lies.SetScale3D(FVector(1.,1.,.35+.65*Full));
        S.Heaps.Now[k]=Full>.02?Lies*Car:Away(Car);
    }
    S.Heaps.Send(Dt);
    static const double Bin=Railway::BinAt(); static const RailPoint Rails=RailAt(Bin); static const Pose Post=Railway::WheelAt();
    const FVector Mid(Rails.x,Rails.y,Rails.z);
    const double Far=FVector::Dist(Mid,Eye);
    if(Far>450. && S.Cranks>=0) { S.Cranks=Line.cranks; return; }
    const FTransform Place(FRotator(0.,Deg(Rails.yaw),0.),Mid*100.);
    if(S.Cranks<0) S.Cranks=Line.cranks;
    if(S.Cranks!=Line.cranks) { S.Cranks=Line.cranks; S.Wound+=360.; if(Far<60.) Sounds.Play(ESound::haven_lier,.5,0.,1.1f); }
    static double Turned=0.; Turned+=FMath::Clamp(S.Wound-Turned,0.,Dt*300.); if(Turned>3600. && Turned>=S.Wound) { S.Wound-=3600.; Turned-=3600.; }
    const int Below=Line.Under(); const bool bRuns=Line.pour>0. && Below>=0;
    S.Down=FMath::Clamp(S.Down+(bRuns?Dt*1.6:-Dt*.7),0.,1.);
    const FTransform Hangs=At(0.,0.,5.37-1.05*FMath::SmoothStep(0.,1.,S.Down))*Place;
    S.Spout.Now[0]=Hangs; S.Spout.Send(Dt);
    S.Crank.Now[0]=At(0.,.27,.80,FQuat(FVector::YAxisVector,FMath::DegreesToRadians(-Turned)))*FTransform(FRotator(0.,Deg(Post.yaw),0.),FVector(Post.x,Post.y,Post.z)*100.); S.Crank.Send(Dt);
    // The lumps: out of the spout into the wagon; every ninth one jumps over the edge, onto the platform, and lies there for a while.
    const double Full=Below>=0?Line.gold[size_t(Below)]:0., Top=Rails.z+(Below>=0?2.55+.9*Full:-.1);
    const auto Luck=[&](double A,double B) { return A+(B-A)*Effects.Random.FRand(); };
    bool bAny=false;
    if((bRuns && S.Down>.5) || (Line.pour>0. && Below<0)) if(Game.time>=S.NextLump) {
        S.NextLump=Game.time+(bRuns?.045:.10);
        for(auto& L:S.Falling) if(L.Rest<0.) {
            L.P=Mid+FVector(Luck(-.25,.25),Luck(-.25,.25),0.); L.P.Z=Hangs.GetLocation().Z*.01+.05; L.Rest=0.; L.Spin=Luck(-500.,500.); L.bOut=Below<0 || Luck(0.,1.)<.11;
            const double Aside2=L.bOut?Luck(1.9,2.8):Luck(-.5,.5); const FVector Right(-FMath::Sin(Rails.yaw),FMath::Cos(Rails.yaw),0.), Way(FMath::Cos(Rails.yaw),FMath::Sin(Rails.yaw),0.);
            static const double Hand=FMath::Sign((Post.x-Rails.x)*Right.X+(Post.y-Rails.y)*Right.Y);
            L.V=Right*(L.bOut?Hand*Aside2:Aside2)+Way*Luck(-1.8,1.8)+FVector(0.,0.,L.bOut?Luck(.6,1.8):-1.5); break;
        }
    }
    if(bRuns && S.Down>.6) {
        Effects.Emit(FVector(Mid.X,Mid.Y,Hangs.GetLocation().Z*.01-.1),FVector(Luck(-.4,.4),Luck(-.4,.4),-3.2),FLinearColor(1.f,.72f,.12f,.55f),EIslandMask::Dust,.5,.24,.5,3.,0.);
        if(Luck(0.,1.)<Dt*22.) Effects.Emit(FVector(Mid.X+Luck(-1.4,1.4),Mid.Y+Luck(-1.4,1.4),Top+Luck(.1,.8)),FVector(0.,0.,.5),FLinearColor(1.f,.86f,.35f,.9f),EIslandMask::Glint,.45,.05,.16,0.,Luck(-2.,2.));
        if(Far<90. && Game.time>=S.Rattle) { S.Rattle=Game.time+.16; Sounds.Play(Sounds.Has(ESound::spoor_kolen)?ESound::spoor_kolen:ESound::crunch_small,float(.30*(1.-Far/90.)),0.,float(Luck(1.25,1.6))); }
    }
    for(int i=0;i<S.Falling.Num();i++) {
        auto& L=S.Falling[i]; if(L.Rest<0.) { S.Lumps.Now[i]=Away(Place); continue; }
        bAny=true; L.Rest+=Dt; L.V.Z-=9.8*Dt; L.P+=L.V*Dt;
        double Ground=Top; if(L.bOut) { double Along=0.,Side=0.,Rail2=0.; Ground=RailNear(L.P.X,L.P.Y,12.,Along,Side,Rail2) && FMath::Abs(Side)<Rail::Edge?(FMath::Abs(Side)<1.4 && Below>=0?Top:Rails.z-.25):Rails.z+Rail::Floor; }
        if(L.P.Z<Ground+.07) {
            if(!L.bOut) { L.Rest=-1.; S.Lumps.Now[i]=Away(Place); continue; }
            L.P.Z=Ground+.07; if(L.V.Z<-1.) { L.V.Z*=-.42; L.Spin*=.6; if(Far<30.) Sounds.Play(ESound::metal_clank,.05,0.,float(Luck(2.2,2.8))); } else { L.V=FVector::ZeroVector; L.Spin=0.; }
            L.V.X*=.7; L.V.Y*=.7;
        }
        if(L.Rest>18.) { L.Rest=-1.; S.Lumps.Now[i]=Away(Place); continue; }
        S.Lumps.Now[i]=FTransform(FRotator(L.Spin*L.Rest,i*47.,0.),L.P*100.,FVector(L.Rest>17.?FMath::Max(.01,18.-L.Rest):1.));
    }
    if(bAny || S.bLumps) S.Lumps.Send(Dt);
    S.bLumps=bAny;
}

// The forklift on the square of Containerhaven, all day from the one stack to the other (IslandRailHef.cpp).
void AIslandPilot::RailTruck(double Dt,const FVector& Eye)
{
    auto& S=*RailShow; const Heftruck& Truck=Game.rail.hef;
    const Pose Place=Truck.At(); const double Far=FVector::Dist(FVector(Place.x,Place.y,Place.z),Eye);
    if(Far>380.) { S.HefHoots=Truck.hoots; S.HefThuds=Truck.thuds; S.HefTurn=Truck.turn; S.HefFork=Truck.fork; return; }
    const FTransform Here=Frame(Place);
    const auto Put=[&](FRailShow::FMany& Many,int i,const FTransform& To) { if(Many.Now.IsValidIndex(i)) Many.Now[i]=To; };
    // Its back wheels steer: on the spot they stand nearly across.
    const double Turns=FMath::FindDeltaAngleRadians(S.HefTurn,Truck.turn); S.HefTurn=Truck.turn;
    const double Rate=Dt>1.e-4?Turns/Dt:0., Aim=FMath::Abs(Rate)>.02?-FMath::Sign(Rate)*1.25:0.;
    S.HefSteer+=FMath::Clamp(Aim-S.HefSteer,-Dt*2.6,Dt*2.6);
    S.HefRolled=FMath::Fmod(S.HefRolled+Truck.speed*Dt/.30+(2.*PI),2.*PI);
    const double Behind=FMath::Fmod(Game.rail.hef.turn*3.+S.HefRolled*1.25,2.*PI);
    Put(S.Hef[0],0,Here); Put(S.Hef[1],0,At(0.,0.,Truck.fork*.5)*Here); Put(S.Hef[2],0,At(0.,0.,Truck.fork)*Here);
    for(int k=0;k<4;k++) {
        const double Side=k%2?1.:-1.;
        FTransform Wheel=k<2?At(.62,Side*.60,.30,WheelRoll(S.HefRolled)):At(-.72,Side*.47,.24,FQuat(FVector::UpVector,S.HefSteer)*WheelRoll(Behind));
        if(k>=2) Wheel.SetScale3D(FVector(.8));
        Put(S.HefWheels,k,Wheel*Here);
    }
    for(int k=0;k<Heftruck::Crates;k++) Put(S.HefCrates[k],0,Frame(Truck.Crate(k)));
    for(auto& Many:S.Hef) Many.Send(Dt);
    for(auto& Many:S.HefCrates) Many.Send(Dt);
    S.HefWheels.Send(Dt);
    // What one hears of it.
    const bool bHoists=FMath::Abs(Truck.fork-S.HefFork)>1.e-5; S.HefFork=Truck.fork;
    const Pose& Me=Game.Player(); const double Gap=FVector::Dist(FVector(Place.x,Place.y,Place.z),FVector(Me.x,Me.y,Me.z)), Near=FMath::Clamp(1.1-Gap/45.,0.,1.);
    if(Near>0. && Game.rail.aboard<0) {
        const double Pan=FMath::Clamp((Place.y-Me.y)*FMath::Cos(ViewYaw)-(Place.x-Me.x)*FMath::Sin(ViewYaw),-40.,40.)/40.;
        if(Truck.speed<-.05 && Game.time>=S.NextPiep) { S.NextPiep=Game.time+.9; Sounds.Play(Sounds.Or(ESound::werf_piep,ESound::ding),.16*Near,Pan); }
        if(bHoists) Sounds.Hold(Sounds.Or(ESound::hydrauliek,ESound::lift_hum),.20*Near,1.12);
        if(S.HefHoots>=0 && S.HefHoots!=Truck.hoots) Sounds.Play(ESound::horn_small,.34*Near,Pan,1.25);
        if(S.HefThuds>=0 && S.HefThuds!=Truck.thuds) Sounds.Play(Sounds.Or(ESound::blok_hout,ESound::pop),.42*Near,Pan,.8);
    }
    S.HefHoots=Truck.hoots; S.HefThuds=Truck.thuds;
}

// The trains round the islands and everything along the line that moves.
void AIslandPilot::AnimateRailway(double Dt)
{
    if(!RailShow) return;
    RailSettle(Dt);
    auto& S=*RailShow;
    using R=FRailShow;
    const Railway& Line=Game.rail;
    const Pose& Me=Game.Player();
    const FVector Eye=Camera && !Camera->GetComponentLocation().IsZero()?Camera->GetComponentLocation()*.01:FVector(Me.x,Me.y,Me.z);
    const double Round=RailLength(), Dark=FMath::Max(Game.weather.Night(),.55*Ease(.55,1.,Game.weather.cover)*Ease(.3,.8,Game.weather.rain+Game.weather.mist));
    FTransform Wagon[TrainCount][12];
    // The bodies. Far away they are moved every third picture: nobody sees the difference from there.
    double Close[TrainCount]; for(double& Far:Close) Far=1.e9;
    for(int i=0;i<RailCars.Num();i++) {
        const FRailCar& Each=RailCars[i];
        const Train& Ride=Line.trains[Each.Train];
        const FTransform Here=Frame(Line.CarPose(Each.Train,Each.Car));
        if(Each.Car<12) Wagon[Each.Train][Each.Car]=Here;
        const double Far=FVector::Dist(Here.GetLocation()*.01,Eye);
        Close[Each.Train]=FMath::Min(Close[Each.Train],Far);
        if(Far<900. || Dt<=0. || (GFrameCounter+uint64(i))%3==0) Each.Body->SetRelativeLocationAndRotation(Here.GetLocation(),Here.GetRotation());
        if(!S.Shells.IsValidIndex(i)) continue;
        R::FShell& Shell=S.Shells[i];
        if(!Shell.Body || (Far>700. && Shell.Lit>=0.f)) continue;
        const FVector Mid=Here.GetLocation()*.01;
        const bool bBored=(Shell.Beat++%9==0)?InTunnel(Mid.X,Mid.Y,Mid.Z+2.):Shell.bBored; Shell.bBored=bBored;
        const float Lit=float(FMath::Max(.10+.80*Dark,bBored?.55:0.));
        const float Next=Shell.Lit<0.f || Dt<=0.?Lit:Shell.Lit+(Lit-Shell.Lit)*float(FMath::Min(1.,Dt*2.5));
        if(FMath::Abs(Next-Shell.Told)>.012f) { Shell.Told=Next; Shell.Body->SetCustomPrimitiveDataFloat(1,Next); if(Shell.Glass) Shell.Glass->SetCustomPrimitiveDataFloat(1,Next); }
        Shell.Lit=Next;
        if(Ride.look==Train::Steam && Each.Car==0) {
            const float Burns=float(Ride.fire+.35*Ease(0.,1.,S.Runs[Each.Train].Coal/6.));
            if(FMath::Abs(Burns-Shell.Burns)>.015f) { Shell.Burns=Burns; Shell.Body->SetCustomPrimitiveDataFloat(3,Burns); }
        }
    }
    // Two trains of one kind share their wheels, rods and doors: the nearest of the two has them (the other one is half the ring away).
    int Leads[TrainLooks];
    for(int k=0;k<TrainLooks;k++) { Leads[k]=k; for(int t=k;t<TrainCount;t+=TrainLooks) if(t==Line.aboard || (Leads[k]!=Line.aboard && Close[t]<Close[Leads[k]])) Leads[k]=t; }
    for(R::FMany& Many:S.Parts) if(Many.Train>=0 && Many.Train!=Leads[Many.Train%TrainLooks]) {
        Many.Train=Leads[Many.Train%TrainLooks]; Many.bFresh=true;
        for(int k=0;k<2;k++) if(&Many==&S.Parts[k?R::SunDoor:R::FastDoor] && Many.Body) if(auto* Leaf=S.DoorOf[k][Line.trains[size_t(Many.Train)].livery&1]) Many.Body->SetStaticMesh(Leaf);
    }
    for(int t=0;t<TrainCount;t++) {
        const Train& Ride=Line.trains[t];
        R::FRun& Run=S.Runs[t];
        double Step=Ride.s-Run.S; if(Step>Round*.5) Step-=Round; else if(Step<-Round*.5) Step+=Round;
        if(!Run.bKnown || FMath::Abs(Step)>40.) Step=0.;
        Run.S=Ride.s; Run.Rolled+=Step; Run.bKnown=true;
        // What he or the driver just did.
        if(Run.bKnown && Line.aboard==t) { S.Blows+=Ride.horns!=Run.Horns || Ride.whistles!=Run.Whistles; S.Coals+=Ride.coals!=Run.Coals; }
        if(Ride.bells!=Run.Bells) { Run.Bells=Ride.bells; Run.Bell=3.2; }
        if(Ride.whistles!=Run.Whistles) { Run.Whistles=Ride.whistles; Run.Whistle=1.2; Run.Bell=FMath::Max(Run.Bell,1.6); }
        if(Ride.horns!=Run.Horns) { Run.Horns=Ride.horns; Run.Whistle=1.2; }
        if(Ride.coals!=Run.Coals) { Run.Coals=Ride.coals; Run.Coal=6.; S.Shovel=1.1; }
        Run.Bell=FMath::Max(0.,Run.Bell-Dt); Run.Whistle=FMath::Max(0.,Run.Whistle-Dt); Run.Coal=FMath::Max(0.,Run.Coal-Dt);
        Run.Swing+=Dt;
        const double Open=Line.Doors(t);
        Run.Doors+=FMath::Clamp(Open-Run.Doors,-Dt*1.6,Dt*1.6); if(Dt<=0.) Run.Doors=Open;
        if(Ride.stop>=0) Run.Side=Stations()[size_t(Ride.stop)].side;
        Run.bNear=(Close[t]<Reach || Line.aboard==t) && Leads[t%TrainLooks]==t;
        for(R::FMany& Many:S.Parts) if(Many.Train==t) Many.Show(Run.bNear);
        if(!Run.bNear) continue;
        const auto Set=[&](R::EPart Which,int Slot,const FTransform& Own,int Car) { auto& Many=S.Parts[Which]; if(Many.Now.IsValidIndex(Slot)) Many.Now[Slot]=Own*Wagon[t][Car]; };
        const auto Truck=[&](R::EPart Which,int& Slot,int Car,double X,double Half,double Radius) { for(double K:{-1.,1.}) Set(Which,Slot++,At(X+K*Half,0.,Radius,WheelRoll(Run.Rolled/Radius)),Car); };
        const auto Leaves=[&](R::EPart Which,int& Slot,int Car,double Door) {
            for(double Side:{-1.,1.}) for(double K:{-1.,1.}) {
                const double Wide=Side==Run.Side?Ease(0.,1.,Run.Doors):0.;
                Set(Which,Slot++,At(Door+K*(.34+.68*Wide),Side*(1.48+.05*FMath::Min(1.,Wide*4.)),Rail::Floor,FQuat(FVector::UpVector,Side>0.?0.:PI)),Car);
            }
        };
        if(Ride.look==Train::Steam) {
            const double Turn=Run.Rolled/.90;
            for(int k=0;k<3;k++) Set(R::DriveWheel,k,At(1.1+2.*k,0.,.90,WheelRoll(Turn)),0);
            int Slot=0;
            for(double X:{6.55,8.35,-8.75,-7.15,-5.75,-4.15}) Set(R::LoopWheel,Slot++,At(X,0.,.45,WheelRoll(Run.Rolled/.45)),0);
            for(int Car=1;Car<=Ride.cars;Car++) for(double K:{-1.,1.}) Truck(R::LoopWheel,Slot,Car,K*5.35,.95,.45);
            // The pin goes round with the wheel, the rod pushes it, and the crosshead slides to and fro. The left side is a quarter turn ahead.
            for(int e=0;e<2;e++) {
                const double Hand=e?-1.:1., A=Turn+(e?-PI*.5:0.);
                const double Px=3.1+.33*FMath::Cos(A), Pz=.90-.33*FMath::Sin(A), Drop=.92-Pz, Reach2=FMath::Sqrt(2.75*2.75-Drop*Drop);
                Set(R::Coupling,e,At(Px,Hand*.98,Pz),0);
                Set(R::Rod,e,At(Px,Hand*1.10,Pz,FQuat(FVector::YAxisVector,-FMath::Atan2(Drop,Reach2))),0);
                Set(R::Crosshead,e,At(Px+Reach2,Hand*1.18,.92),0);
            }
            const double Ring=.62*FMath::Min(1.,Run.Bell)*FMath::Sin(Run.Swing*7.4)+.02*FMath::Min(1.,Ride.speed*.1)*FMath::Sin(Run.Swing*3.1);
            Set(R::Bell,0,At(4.2,0.,4.0,FQuat(FVector::YAxisVector,Ring)),0);
        } else if(Ride.look==Train::Express) {
            int Slot=0,Leaf=0;
            for(double K:{-1.,1.}) Truck(R::FastWheel,Slot,0,K*8.5,1.25,.46);
            Leaves(R::FastDoor,Leaf,0,2.6);
            for(int Car=1;Car<=Ride.cars;Car++) { for(double K:{-1.,1.}) { Truck(R::FastWheel,Slot,Car,K*8.75,1.25,.46); Leaves(R::FastDoor,Leaf,Car,K*6.35); } }
            const bool bWire=island::Wired(Ride.s-18.6);
            const FTransform Up=At(-7.6,0.,4.09);
            Set(R::WireUp,0,bWire?Up:Away(Up),0); Set(R::WireDown,0,bWire?Away(Up):Up,0);
        } else if(Ride.look==Train::Panorama) {
            int Slot=0,Leaf=0;
            for(double K:{-1.,1.}) Truck(R::SunWheel,Slot,0,K*8.5,1.25,.46);
            for(int Car=1;Car<=Ride.cars;Car++) for(double K:{-1.,1.}) { Truck(R::SunWheel,Slot,Car,K*8.75,1.25,.46); if(Car<3 || K>0.) Leaves(R::SunDoor,Leaf,Car,K*9.75); }
        } else {
            int Slot=0;
            for(double K:{-1.,1.}) Truck(R::LoadWheel,Slot,0,K*7.25,1.3,.50);
            for(int Car=1;Car<=Ride.cars;Car++) for(double K:{-1.,1.}) Truck(R::LoadWheel,Slot,Car,K*4.5,.95,.46);
            for(auto& Many=S.Parts[R::LoadWheel];Slot<Many.Now.Num();Slot++) Many.Now[Slot]=Away(Wagon[t][0]);      // the second goods train is shorter
            // The cows look out, each at something of her own, and all of them at him when he is near or sounds a horn.
            const bool bCalled=Run.Whistle>0. || HornEcho>0. || News.Whistle<3.;
            for(int k=0;k<6 && Ride.cars>=6;k++) {
                const float (&C)[4]=Cows()[k];
                const FVector To=Wagon[t][6].InverseTransformPosition(FVector(Me.x,Me.y,Me.z+1.2)*100.)*.01-FVector(C[0],C[1],C[2]);
                const double Luck=k*1.7, Own=34.*FMath::Sin(Game.time*.21+Luck*3.)*Ease(.1,.6,FMath::Abs(FMath::Sin(Game.time*.11+Luck)));
                double Aim=Own, Nod=6.*FMath::Sin(Game.time*.5+Luck);
                if(To.Size()<(bCalled?120.:42.) && Line.aboard!=t) {
                    const double Turn=FMath::FindDeltaAngleDegrees(double(C[3]),Deg(FMath::Atan2(To.Y,To.X)));
                    if(FMath::Abs(Turn)<115.) { Aim=FMath::Clamp(Turn,-52.,52.); Nod=FMath::Clamp(Deg(FMath::Atan2(To.Z,To.Size2D())),-20.,16.); }
                }
                S.CowLook[k]+=(Aim-S.CowLook[k])*FMath::Min(1.,Dt*2.2);
                // She chews.
                Set(R::CowHead,k,At(C[0],C[1],C[2]+.012*FMath::Sin(Game.time*5.+Luck),FRotator(Nod,C[3]+S.CowLook[k],3.*FMath::Sin(Game.time*2.4+Luck)).Quaternion()),6);
            }
            // The long neck ducks for tunnels, wires and roofs, and comes up again behind them.
            if(Ride.cars>=8) {
                bool bLow=false;
                for(double Ahead=-6.;Ahead<58. && !bLow;Ahead+=16.) {
                    const double Along=Ride.Middle(7)+Ahead; const RailSpan* Span=RailSpanAt(Along);
                    bLow=(Span && Span->on==Footing::Tunnel) || island::Wired(Along);
                }
                S.Duck+=((bLow?1.:0.)-S.Duck)*FMath::Min(1.,Dt*1.5); if(Dt<=0.) S.Duck=bLow;
                const FVector To=Wagon[t][7].InverseTransformPosition(FVector(Me.x,Me.y,Me.z+1.2)*100.)*.01-FVector(2.35,0.,2.7);
                const double Aim=To.Size()<(bCalled?130.:60.) && To.X>-6. && Line.aboard!=t?FMath::Clamp(Deg(FMath::Atan2(To.Y,FMath::Max(1.,To.X))),-46.,46.):20.*FMath::Sin(Game.time*.23);
                S.DinoLook+=(Aim*(1.-S.Duck)-S.DinoLook)*FMath::Min(1.,Dt*1.6);
                Set(R::DinoNeck,0,At(2.35,0.,2.73,FRotator(-60.*S.Duck+(1.-S.Duck)*(4.*FMath::Sin(Game.time*.7)-6.),S.DinoLook,0.).Quaternion()),7);
            } else if(S.Parts[R::DinoNeck].Now.Num()) S.Parts[R::DinoNeck].Now[0]=Away(Wagon[t][0]);
        }
        if(Dt>0.) RailSmoke(t,Wagon[t][0],Wagon[t][FMath::Min(11,Ride.cars)],Close[t],Dt);
    }
    for(R::FMany& Many:S.Parts) Many.Send(Dt);
    RailGold(Dt,Eye);
    RailTruck(Dt,Eye);
    // The ceiling lamps go with the two carriages that are nearest; one that moves to another carriage comes up softly there.
    {
        int Near[2]={-1,-1}; double Gap[2]={46.,46.};
        for(int i=0;i<RailCars.Num() && i<S.Shells.Num();i++) {
            const FRailCar& Each=RailCars[i];
            if(Line.trains[Each.Train].look==Train::Freight && Each.Car>0 || Each.Car>=12) continue;
            const double Far=FVector::Dist(Wagon[Each.Train][Each.Car].GetLocation()*.01,Eye);
            if(Far<Gap[0]) { Gap[1]=Gap[0]; Near[1]=Near[0]; Gap[0]=Far; Near[0]=i; } else if(Far<Gap[1]) { Gap[1]=Far; Near[1]=i; }
        }
        for(int k=0;k<2;k++) if(Near[k]>=0 && S.Ceiling[0].Body!=Near[k] && S.Ceiling[1].Body!=Near[k]) {
            R::FCeiling& Free=S.Ceiling[S.Ceiling[0].Body==Near[1-k] && Near[1-k]>=0?1:0]; Free.Body=Near[k]; Free.Lit=Dt<=0.?1.:0.;
        }
        const double Bright=IslandTune(TEXT("wagon"),13.);
        for(R::FCeiling& C:S.Ceiling) {
            const bool bOn=C.Body>=0 && (C.Body==Near[0] || C.Body==Near[1]) && C.Light[0];
            C.Lit=bOn?FMath::Min(1.,C.Lit+Dt*2.2):0.; if(!bOn) C.Body=-1;
            const FRailCar* Car=bOn?&RailCars[C.Body]:nullptr;
            for(int e=0;e<2;e++) if(auto* Lamp=C.Light[e]) {
                if(Lamp->IsVisible()!=bOn) Lamp->SetVisibility(bOn);
                if(!bOn) continue;
                const Train& Ride=Line.trains[Car->Train]; const bool bSteam=Ride.look==Train::Steam && !Car->Car;
                const FTransform& Place=Wagon[Car->Train][Car->Car];
                const double Half=S.Shells[C.Body].Half, Away2=FMath::SmoothStep(0.,1.,(46.-FVector::Dist(Place.GetLocation()*.01,Eye))/14.);
                if(const float Wide=bSteam?250.f:680.f; Lamp->AttenuationRadius!=Wide) Lamp->SetAttenuationRadius(Wide);
                Lamp->SetWorldLocation(Place.TransformPosition(FVector(bSteam?-1.5:(e?1.:-1.)*Half*.47,bSteam?(e?.6:-.6):0.,bSteam?3.5:3.25)*100.));
                Lamp->SetIntensity(float(Bright*(bSteam?.35:1.)*(1.-.72*Dark)*C.Lit*Away2));
            }
        }
    }
    // The barriers of the crossings.
    for(const FRailBoom& Each:RailBooms) {
        const double Down=Line.barrier[FMath::Clamp(Each.Gate,0,CrossingCount-1)];
        // It bounces a little when it lies down.
        const double Dip=Down>.97?1.6*FMath::Exp(-(Down-.97)*90.):0.;
        Each.Arm->SetRelativeRotation(FRotator(84.*(1.-FMath::SmoothStep(0.,1.,Down))+Dip,Each.Heading,0.));
    }
    RailThings(Dt,Eye);
    RailPeople(Dt,Eye);
    // Only to measure what it costs, in a list of pictures: railkaal=1 without the glass, 2 without the carriages, 4 without the lamps in them, 8 without the halls,
    // 16 the halls with the panes of before, that ask every lamp and mirror in the neighbourhood (now they mirror the sky and the sun and nothing else), 32 the halls without a shadow, 64 no people of the railway, 128 a shadow for everybody who sits in a train (added up).
    if(const int Bare=int(IslandTune(TEXT("railkaal"),0.));Bare || S.Bare) {
        for(R::FShell& Shell:S.Shells) { if(Shell.Glass) Shell.Glass->SetVisibility(!(Bare&3)); if(Shell.Body) Shell.Body->SetVisibility(!(Bare&2)); }
        for(auto* Each:S.HallGlass) Each->SetVisibility(!(Bare&9));
        for(auto* Each:S.Halls) Each->SetVisibility(!(Bare&8));
        if((Bare^S.Bare)&16) {
            static TArray<UMaterialInterface*> First; const bool bSky=!(Bare&16);
            auto* Sky=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Rail/MI_glasdak.MI_glasdak"),nullptr,LOAD_NoWarn|LOAD_Quiet);
            if(Sky) for(int i=0;i<S.HallGlass.Num();i++) { if(!First.IsValidIndex(i)) { Cupboard.AddUnique(S.HallGlass[i]->GetMaterial(0)); First.Add(S.HallGlass[i]->GetMaterial(0)); } S.HallGlass[i]->SetMaterial(0,bSky?Sky:First[i]); }
        }
        if((Bare^S.Bare)&32) for(auto* Each:S.Halls) Each->SetCastShadow(!(Bare&32));
        if(Bare&64) { for(int Who:S.Drivers) Folk[Who].Size=.001; for(int Who:S.Masters) Folk[Who].Size=.001; for(auto& One:S.Riders) Folk[One.Who].Size=.001; for(auto& One:S.Guests) Folk[One.Who].Size=.001; }
        if(Bare&4) for(R::FCeiling& C:S.Ceiling) for(auto* Lamp:C.Light) if(Lamp) Lamp->SetVisibility(false);
        S.Bare=Bare;
    }
}

// Smoke that hangs over the train, black for a moment after the coal goes on; steam from the cylinders when it pulls away, from the
// whistle when it blows, and a wisp from the stove of the last wagon.
void AIslandPilot::RailSmoke(int Which,const FTransform& Front,const FTransform& Last,double Far,double Dt)
{
    auto& S=*RailShow;
    auto& Run=S.Runs[Which];
    const Train& Ride=Game.rail.trains[Which];
    using Mask=EIslandMask;
    const auto Sample=[&](double A,double B) { return A+(B-A)*Effects.Random.FRand(); };
    const auto Point=[&](const FTransform& F,double X,double Y,double Z) { return F.TransformPosition(FVector(X,Y,Z)*100.)*.01; };
    const double Night=Game.weather.Night(), Speed=FMath::Abs(Ride.speed);
    const FVector Way=Front.GetUnitAxis(EAxis::X), Right=Front.GetUnitAxis(EAxis::Y);
    const bool bOwn=Game.rail.aboard==Which, bIn=bOwn && S.Inside>.5;
    const FVector2D Wind=FVector2D(.42,.907)*(.4+1.6*Game.weather.wind);
    if(Ride.look==Train::Freight) {
        if(Far>240. || Game.time<Run.NextPuff) return;
        Run.NextPuff=Game.time+.42;
        const FVector Stove=Point(Last,2.7,-.6,4.75);
        if(InTunnel(Stove.X,Stove.Y,Stove.Z)) return;
        const float Pale=float(.86-.5*Night);
        Effects.Emit(Stove,FVector(Wind.X,Wind.Y,Sample(1.1,1.6))+Way*Speed*.25,FLinearColor(Pale,Pale,Pale,.34f),Mask::Smoke,Sample(1.6,2.6),.16,Sample(.35,.6),-.05,Sample(-.6,.6));
        // And the diesel itself: a grey breath from its roof when it pulls.
        if(Speed>.3 && Speed<9.) { const FVector Pipe=Point(Front,-1.4,0.,4.0); Effects.Emit(Pipe,FVector(Wind.X,Wind.Y,Sample(2.4,3.4))+Way*Speed*.4,FLinearColor(.36f,.36f,.38f,.30f),Mask::Smoke,Sample(.9,1.5),.28,Sample(.8,1.3),-.1,Sample(-.6,.6)); }
        return;
    }
    if(Ride.look!=Train::Steam || Far>750.) return;
    const FVector Chimney=Point(Front,7.85,0.,4.98);
    const bool bBored=InTunnel(Chimney.X,Chimney.Y,Chimney.Z);
    const bool Works=Speed>.3;
    if(Game.time>=Run.NextPuff && !bBored) {
        // Four beats to a turn of the wheels, as long as he can still count them.
        Run.NextPuff=Game.time+(Works?FMath::Clamp(1.42/FMath::Max(1.,Speed),.085,.5):.45);
        const double Fire=Ride.fire, Black=Ease(0.,3.5,Run.Coal), Pull=Works?FMath::Clamp(1.25-Speed*.03,.7,1.2):.5;
        const float Pale=float(FMath::Lerp(.90-.10*Fire,.13,Black*.92)-(.42-.32*Black)*Night);
        const FLinearColor Coat(Pale*1.f,Pale*.985f,Pale*.965f,float((Works?.34+.26*Fire+.30*Black:.2+.3*Black)*(bOwn?.86:1.)));
        const double Big=(.62+.5*Fire+.25*Black)*Pull;
        const int Count=Works && (Fire>.55 || Black>.1)?2:1;
        for(int i=0;i<Count;i++) {
            // On his own train the lens rides behind the chimney: there the smoke goes up over it.
            const FVector Go=FVector(Wind.X,Wind.Y,Works?(bOwn?Sample(7.6,9.6):Sample(3.6,5.4))*(.8+.35*Fire):Sample(1.4,2.))+Way*Speed*(bOwn?Sample(.52,.62):Sample(.16,.30))+FVector(Sample(-.5,.5),Sample(-.5,.5),0.);
            Effects.Emit(Chimney+FVector(0.,0.,i*.5),Go,Coat,Mask::Smoke,bOwn?Sample(1.9,2.9):Sample(3.4,5.6),Big*Sample(.8,1.15),(bOwn?1.15:1.35)*Sample(.8,1.2)*(.8+.4*Fire),bOwn?.4:.55,Sample(-.45,.45));
        }
        // Sparks in the dark when the fire is high.
        if(Night>.4 && Fire>.6) for(int i=0;i<2;i++) Effects.Emit(Chimney,FVector(Sample(-1.4,1.4),Sample(-1.4,1.4),Sample(5.,9.))+Way*Speed*.4,FLinearColor(1.f,.45f,.08f,.9f),Mask::Core,Sample(.5,1.),.07,-.03,3.,0.);
    }
    if(Far>320.) return;
    const float White=float(.96-.46*Night);
    if(Run.Whistle>.12) {
        // The plume of the whistle.
        const FVector Pipe=Point(Front,.62,.34,4.3);
        if(!bBored) for(int i=0;i<2;i++) Effects.Emit(Pipe,FVector(Sample(-.7,.7),Sample(-.7,.7),Sample(6.,9.))+Way*Speed*.9,FLinearColor(White,White,White,.5f),Mask::Smoke,Sample(.5,.9),.12,Sample(1.1,1.7),1.,Sample(-1.,1.));
    }
    if(Game.time<Run.NextJet || bIn) return;
    if(Works && Speed<7.5) {
        // One side, the other side: the cylinders blow while it gets going.
        Run.NextJet=Game.time+FMath::Clamp(1.42/FMath::Max(1.,Speed),.18,.5); Run.Beat++;
        const double Hand=Run.Beat%2?1.:-1., Share=1.-Speed/8.5;
        for(int i=0;i<5;i++) Effects.Emit(Point(Front,Sample(7.2,7.9),Hand*1.3,Sample(.55,.75)),Right*Hand*Sample(2.6,4.6)+Way*(Speed*.8+Sample(-.6,.9))+FVector(0.,0.,Sample(.1,.9)),FLinearColor(White,White,White,float(.5*Share)),Mask::Smoke,Sample(.9,1.7),.22,Sample(.9,1.5),-.35,Sample(-.8,.8));
    } else if(!Works) {
        Run.NextJet=Game.time+Sample(.5,1.1);
        for(double Hand:{-1.,1.}) Effects.Emit(Point(Front,Sample(6.6,7.8),Hand*1.25,.6),Right*Hand*Sample(.5,1.1)+FVector(0.,0.,.4),FLinearColor(White,White,White,.26f),Mask::Smoke,Sample(1.4,2.4),.2,Sample(.5,.8),-.25,Sample(-.5,.5));
    } else Run.NextJet=Game.time+.4;
}

// Signals, clocks, cases, balloons and the bell of the village.
void AIslandPilot::RailThings(double Dt,const FVector& Eye)
{
    auto& S=*RailShow;
    using R=FRailShow;
    const bool bLook=Dt<=0. || Game.time>=S.NextLook || Game.time<S.NextLook-1.;
    if(bLook) S.NextLook=Game.time+.2;
    bool bArms=false,bLamps=false;
    for(int k=0;k<S.Signals.Num();k++) {
        R::FSignal& G=S.Signals[k];
        if(bLook && (G.Shows<0 || FVector::DistSquared(G.Place.GetLocation()*.01,Eye)<760.*760.)) {
            const int Shows=SignalShows(Game.rail,k);
            if(Shows!=G.Shows) {
                if(G.Shows<0) G.Up=Shows*.5;
                G.Shows=Shows;
                if(G.Lamp>=0) for(int L=0;L<3;L++) if(S.Lamps[L].Now.IsValidIndex(G.Lamp)) {
                    const FTransform Bulb=At(-.156,0.,3.95+.5*L)*G.Place;
                    S.Lamps[L].Now[G.Lamp]=L==Shows?Bulb:Away(Bulb); bLamps=true;
                }
            }
        }
        if(G.Arm<0) continue;
        const double Aim=FMath::Max(0,G.Shows)*.5;
        if(G.Up!=Aim) G.Up=Dt<=0.?Aim:G.Up+FMath::Clamp(Aim-G.Up,-Dt*1.1,Dt*.9);
        if(S.Arms.Now.IsValidIndex(G.Arm)) { S.Arms.Now[G.Arm]=At(-.28,0.,6.5,FQuat(FVector::XAxisVector,FMath::DegreesToRadians(46.)*FMath::SmoothStep(0.,1.,G.Up)))*G.Place; bArms=true; }
    }
    if(bArms) S.Arms.Send(Dt);
    if(bLamps) S.Settle=3;
    if(S.Settle>0) { S.Settle--; for(R::FMany& Many:S.Lamps) Many.Send(Dt); }
    // What time is it? The minutes of the game go by quickly: the big hand really moves.
    const int Minute=int(Game.weather.hour*60.);
    if(Minute!=S.Minute) { S.Minute=Minute; S.Ticking=2;
        const double Big=Game.weather.hour*2.*PI, Small=Game.weather.hour/12.*2.*PI;
        for(const R::FClock& C:S.Clocks) for(int h=0;h<2;h++) {
            auto& Many=S.Hands[C.Sort][h];
            if(!Many.Now.IsValidIndex(C.Slot)) continue;
            const double A=FMath::Fmod(h?Big:Small,2.*PI);
            Many.Now[C.Slot]=(C.Sort?At(0.,h?-.10:-.085,0.,FQuat(FVector::YAxisVector,-A)):At(h?.134:.126,0.,0.,FQuat(FVector::XAxisVector,A)))*C.Face;
        }
    }
    if(S.Ticking>0) { S.Ticking--; for(auto& Sort:S.Hands) for(R::FMany& Many:Sort) Many.Send(Dt); }
    // The cases: he runs into the pile, and it tumbles.
    const Pose& P=Game.Player();
    const bool bFoot=Game.active==Foot && Game.rail.aboard<0;
    bool bTumble=false;
    for(R::FCase& C:S.Cases) {
        const double Gap=FVector::Dist2D(C.bLoose?C.P:C.Home.GetLocation()*.01,FVector(P.x,P.y,0.));
        if(!C.bLoose) {
            if(!bFoot || Gap>.95 || FMath::Abs(P.speed)<2.2 || FMath::Abs(P.z-C.Home.GetLocation().Z*.01)>1.4 || Dt<=0.) continue;
            // The whole pile goes, each its own way.
            for(R::FCase& O:S.Cases) if(O.Station==C.Station && !O.bLoose) {
                const double Dice=FMath::Frac(FMath::Sin((O.Slot+1)*12.9898+O.Sort*78.2)*43758.5453);
                O.bLoose=true; O.P=O.Home.GetLocation()*.01; O.Rest=0.; O.Yaw=O.Home.Rotator().Yaw; O.Tilt=0.;
                O.V=FVector(FMath::Cos(P.yaw+(Dice-.5)*1.6),FMath::Sin(P.yaw+(Dice-.5)*1.6),0.)*(1.2+1.5*Dice)+FVector(0.,0.,2.2+1.6*Dice); O.Spin=(Dice>.5?1.:-1.)*(240.+300.*Dice);
            }
            Sounds.Play(ESound::crash_boxes,.32,0.,1.25); Rumble=FMath::Max(Rumble,.12);
            bTumble=true; break;
        }
        bTumble=true;
        const double Floor2=C.Home.GetLocation().Z*.01-C.Lift;
        C.Rest+=Dt;
        if(C.Rest<6.) {
            C.V.Z-=9.8*Dt; C.P+=C.V*Dt; C.Tilt+=C.Spin*Dt; C.Yaw+=C.Spin*.35*Dt;
            if(C.P.Z<Floor2+.10) {
                C.P.Z=Floor2+.10;
                if(C.V.Z<-1.1) { C.V.Z*=-.34; C.Spin*=.5; if(FVector::Dist(C.P,Eye)<30.) Sounds.Play(ESound::crunch_small,.10,0.,1.5); } else { C.V.Z=0.; const double Flat=FMath::RoundToDouble(C.Tilt/90.)*90.; C.Tilt+=(Flat-C.Tilt)*FMath::Min(1.,Dt*9.); C.Spin*=FMath::Max(0.,1.-Dt*8.); }
                C.V.X*=FMath::Max(0.,1.-Dt*4.); C.V.Y*=FMath::Max(0.,1.-Dt*4.);
            }
            // Never onto the rails.
            const Station& Stop=Stations()[size_t(C.Station)];
            double Along=0.,Side=0.,Rails=0.;
            if(RailNear(C.P.X,C.P.Y,14.,Along,Side,Rails) && FMath::Abs(Side)<Rail::Edge+.6) { const FVector In=Beside(RailAt(Along),Stop.side*(Rail::Edge+.6),0.); C.P.X=In.X; C.P.Y=In.Y; C.V.X=C.V.Y=0.; }
        }
        // Somebody has put them back when he comes by again.
        if(C.Rest>45. && FVector::Dist(C.P,Eye)>45.) C.bLoose=false;
        auto& Many=S.Loose[C.Sort];
        if(Many.Now.IsValidIndex(C.Slot)) Many.Now[C.Slot]=C.bLoose?FTransform(FRotator(0.,C.Yaw,C.Tilt).Quaternion()*FQuat::Identity,C.P*100.-FRotator(0.,C.Yaw,C.Tilt).RotateVector(FVector(0.,0.,9.5))):C.Home;
    }
    if(bTumble) S.CaseWait=3;
    if(S.CaseWait>0) { S.CaseWait--; for(R::FMany& Many:S.Loose) Many.Send(Dt); }
    // The lever he pulled goes over and comes back, and the model beside it changes to the train that comes next.
    if(Game.rail.pulls!=S.Pulls) { S.Pulls=Game.rail.pulls; S.LeverSwing=0.; S.LeverRest=3; }
    if(S.LeverRest>0 && S.Levers.Now.Num()) {
        S.LeverSwing+=Dt; if(S.LeverSwing>1.4) S.LeverRest--;
        const int k=FMath::Clamp(Game.rail.wishAt,0,S.Levers.Now.Num()-1); const double Over=FMath::SmoothStep(0.,.16,S.LeverSwing)-FMath::SmoothStep(.5,1.3,S.LeverSwing);
        S.Levers.Now[k]=FTransform(FQuat(FVector::YAxisVector,FMath::DegreesToRadians(-24.+52.*Over)))*S.LeverFoot[k];
        S.Levers.Send(Dt);
    }
    if(S.ModelFoot.Num()) {
        if(bLook) {
            int Near=-1; double Least=62.; for(int k=0;k<S.ModelFoot.Num();k++) { const double Far=FVector::Dist(S.ModelFoot[k].GetLocation()*.01,Eye); if(Far<Least) { Least=Far; Near=k; } }
            const int Shows=Near<0?-1:Game.rail.Coming(Near);
            if(Near!=S.ModelAt || Shows!=S.ModelShows) { S.ModelAt=Near; S.ModelShows=Shows; S.ModelPop=0.; for(int i=0;i<8;i++) S.Models[i].Show(Shows>=0 && (i==Shows || (i==4 && (Shows==0 || Shows==2)) || (i>=5 && i<=6 && Shows==1) || (i==7 && Shows==3))); }
        }
        if(S.ModelAt>=0 && S.ModelShows>=0) {
            S.ModelPop+=Dt; S.ModelTurn+=Dt*(26.+420.*FMath::Exp(-S.ModelPop*3.4));
            const double Big=.055*(Dt<=0.?1.:FMath::SmoothStep(0.,.3,S.ModelPop)*(1.+.22*FMath::Exp(-S.ModelPop*4.)*FMath::Sin(S.ModelPop*14.)));
            const FTransform Base=FTransform(FRotator(0.,S.ModelTurn,0.),FVector::ZeroVector,FVector(FMath::Max(.0005,Big)))*S.ModelFoot[S.ModelAt];
            S.Models[S.ModelShows].Now[0]=Base;
            const auto Axles2=[&](int Which,int& Slot,std::initializer_list<double> Along,double Radius) { for(double X:Along) if(S.Models[Which].Now.IsValidIndex(Slot)) S.Models[Which].Now[Slot++]=At(X,0.,Radius)*Base; };
            int Slot=0,Other=0;
            if(S.ModelShows==1) { Axles2(5,Slot,{1.1,3.1,5.1},.90); Axles2(6,Other,{6.55,8.35,-8.75,-7.15,-5.75,-4.15},.45); }
            else if(S.ModelShows==3) Axles2(7,Slot,{-8.55,-5.95,5.95,8.55},.50);
            else Axles2(4,Slot,{-9.75,-7.25,7.25,9.75},.46);
            for(R::FMany& Many:S.Models) Many.Send(Dt);
        }
    }
    // Balloons on their strings, a little in the wind.
    bool bSway=false;
    for(int i=0;i<S.BalloonAt.Num();i++) if(FVector::DistSquared(S.BalloonAt[i].GetLocation()*.01,Eye)<120.*120. && S.Balloons.Now.IsValidIndex(i)) {
        const double Blow=2.+5.*Game.weather.wind; bSway=true;
        S.Balloons.Now[i]=FTransform(FRotator(Blow*FMath::Sin(Game.time*.9+i),0.,Blow*FMath::Sin(Game.time*.7+i*2.)).Quaternion())*S.BalloonAt[i];
    }
    if(bSway) S.Balloons.Send(Dt);
    S.ChimeSwing=FMath::Max(0.,S.ChimeSwing-Dt);
    if(S.ChimeSwing>0. || S.ChimeRest>0) {
        S.ChimeRest=S.ChimeSwing>0.?3:S.ChimeRest-1;
        for(int i=0;i<S.ChimeAt.Num();i++) if(S.Chime.Now.IsValidIndex(i)) S.Chime.Now[i]=FTransform(FQuat(FVector::YAxisVector,.5*FMath::Min(1.,S.ChimeSwing)*FMath::Sin(Game.time*8.)))*S.ChimeAt[i];
        S.Chime.Send(Dt);
    }
}

// The lamps of the trains and the signals after dark (IslandWeather.cpp draws each as a halo).
void AIslandPilot::RailSparks(TFunctionRef<void(const FVector&,double,const FLinearColor&)> Spark,const FVector& EyeM,double Lit) const
{
    if(!RailShow) return;
    const Railway& Line=Game.rail;
    struct FEyeglass { double X,Y,Z,Size; };
    static const FEyeglass Heads[4][3]={{{10.54,.73,1.63,.34},{10.47,.78,1.52,.2},{0.,0.,0.,0.}},{{8.74,0.,3.91,.42},{9.22,1.18,1.56,.17},{0.,0.,0.,0.}},{{8.95,.62,2.05,.32},{6.7,0.,3.6,.24},{0.,0.,0.,0.}},{{10.40,.91,1.43,.34},{9.46,0.,2.76,.3},{0.,0.,0.,0.}}};
    static const FEyeglass Tails[4]={{11.25,1.05,1.35,.18},{7.72,1.16,.98,.17},{7.55,1.42,2.55,.17},{10.6,.85,1.22,.2}};       // of the last one: express, steam, goods, sun
    for(int t=0;t<int(Line.trains.size()) && Lit>.05;t++) {
        const Train& Ride=Line.trains[t];
        for(const int k:{0,Ride.cars}) {
            const FTransform F=Frame(Line.CarPose(t,k));
            const double Far=FVector::Dist(F.GetLocation()*.01,EyeM);
            if(Far>950.) continue;
            const bool bFront=k==0;
            const double Facing=(bFront?1.:-1.)*FVector::DotProduct(F.GetUnitAxis(EAxis::X),(EyeM-F.GetLocation()*.01).GetSafeNormal());
            if(Facing<-.2) continue;
            const double Share=Lit*(bFront?.85:.6)*Ease(-.2,.4,Facing);
            const auto Pair=[&](const FEyeglass& G,const FLinearColor& Tint) {
                for(const double Hand:{-1.,1.}) { if(G.Y==0. && Hand>0.) continue; Spark(F.TransformPosition(FVector(bFront?G.X:-G.X,G.Y*Hand,G.Z)*100.)*.01,G.Size+Far*.004,Tint); }
            };
            if(bFront) { for(const FEyeglass& G:Heads[int(Ride.look)]) if(G.Size>0.) Pair(G,FLinearColor(1.f,.93f,.76f,float(Share))); }
            else Pair(Tails[int(Ride.look)],FLinearColor(1.f,.06f,.03f,float(Share)));
        }
    }
    static const FLinearColor Shows[3]={FLinearColor(1.f,.07f,.04f),FLinearColor(1.f,.62f,.08f),FLinearColor(.12f,1.f,.36f)};
    for(const auto& G:RailShow->Signals) {
        const FVector Lamp=((G.Lamp>=0?At(-.17,0.,3.95+.5*FMath::Max(0,G.Shows)):At(-.42,-.28,6.5))*G.Place).GetLocation()*.01;
        const double Far=FVector::Dist(Lamp,EyeM);
        if(Far>620. || G.Shows<0) continue;
        const double Facing=-FVector::DotProduct(G.Place.GetUnitAxis(EAxis::X),(EyeM-Lamp).GetSafeNormal());
        if(Facing<-.1 || (G.Lamp<0 && Lit<.05)) continue;
        FLinearColor Tint=Shows[G.Shows]; Tint.A=float((G.Lamp>=0?.30+.5*Lit:.8*Lit)*Ease(-.1,.5,Facing));
        Spark(Lamp,(G.Lamp>=0?.16:.2)+Far*.0028,Tint);
    }
}

// Where the beam of an engine starts.
FVector AIslandPilot::RailBeam(int Which) const
{
    static const FVector Lamp[4]={{10.9,0.,1.6},{9.0,0.,3.85},{9.6,0.,2.1},{10.8,0.,1.6}};          // express, steam, goods, sun
    return Lamp[int(Game.rail.trains[size_t(FMath::Clamp(Which,0,TrainCount-1))].look)];
}

double AIslandPilot::RailInside() const { return RailShow && Game.rail.aboard>=0?FMath::SmoothStep(0.,1.,RailShow->Inside):0.; }

// Q: from over the roof to his own seat, and back.
void AIslandPilot::RailSeatKey(bool bPressed,bool bNow)
{
    if(!bPressed || !RailShow || Game.rail.aboard<0) return;
    RailShow->bInside=!RailShow->bInside; RailShow->Looks++;
    if(bNow) { RailShow->Inside=RailShow->bInside?1.:0.; RailShow->Standing=9.; RailShow->bCut=true; }
    else Sounds.Play(ESound::whoosh,.12,0.,1.5);
}

// The place where he sits (or stands, on the footplate of the steam engine): the frame of that carriage, and in it the seat. Y>0 is the right hand window.
bool AIslandPilot::RailPlace(FTransform& Car,FVector& Seat,double& Yaw,double& EyeUp,bool& bStands) const
{
    const Railway& Line=Game.rail;
    if(Line.aboard<0 || !RailShow) return false;
    const Train& Ride=Line.trains[size_t(Line.aboard)];
    bStands=false; Yaw=0.; EyeUp=.70;
    if(Line.mate) {
        // Beside the friend who drives: by the other window of the footplate, or on his feet behind the chair, where he sees over his shoulder.
        Car=Frame(Line.CarPose(Line.aboard,0)); bStands=true; EyeUp=1.40;
        switch(Ride.look) {
        case Train::Steam: Seat=FVector(-1.58,-.74,1.34); break;
        case Train::Express: Seat=FVector(6.95,.62,1.11); break;
        case Train::Panorama: Seat=FVector(5.35,.72,1.585); break;
        default: Seat=FVector(4.70,-.55,1.15); break;
        }
        return true;
    }
    if(Line.cab) {
        Car=Frame(Line.CarPose(Line.aboard,0));
        switch(Ride.look) {
        case Train::Steam: Seat=FVector(-1.58,.74,1.34); EyeUp=1.40; bStands=true; break;
        case Train::Express: Seat=FVector(7.90,0.,1.92); break;
        case Train::Panorama: Seat=FVector(5.95,0.,2.35); break;
        default: Seat=FVector(5.10,.45,1.95); break;
        }
        return true;
    }
    // Which carriage, and which seat of it: the nearest one by a window that looks ahead.
    const auto& S=*RailShow;
    const int K=FMath::Clamp(S.SeatCar,0,Ride.cars);
    Car=Frame(Line.CarPose(Line.aboard,K));
    int Count=0; const float* List=RailSeats(int(Ride.look),K,Count);
    if(!List || S.SeatNo<0 || S.SeatNo>=Count) { Seat=FVector(0.,0.,Rail::Floor); bStands=true; EyeUp=1.2; return true; }
    const float* Z=List+S.SeatNo*4;
    Seat=FVector(Z[0],Z[1],Z[2]); Yaw=Z[3];
    return true;
}

// He chooses his seat as soon as he stands still for a moment, and gets up when he walks on.
void AIslandPilot::RailSettle(double Dt)
{
    auto& S=*RailShow;
    const Railway& Line=Game.rail;
    const bool bAboard=Line.aboard>=0;
    if(!bAboard) { S.bWasAboard=false; S.Inside=0.; S.bInside=false; S.Sits=0.; S.Standing=0.; S.SeatNo=-1; return; }
    if(!S.bWasAboard) { S.bWasAboard=true; S.LastSeat=Line.seat; S.Standing=0.; S.Sits=0.; S.SeatNo=-1; }
    S.Shovel=FMath::Max(0.,S.Shovel-Dt);
    const Train& Ride=Line.trains[size_t(Line.aboard)];
    if(Line.cab || Line.mate) { S.Sits=1.; S.SeatNo=-1; S.LastSeat=Line.seat; }
    else {
        const bool bWalks=FMath::Abs(Line.seat-S.LastSeat)>.25*FMath::Max(Dt,.001);
        S.LastSeat=Line.seat;
        S.Standing=bWalks?0.:S.Standing+Dt;
        if(bWalks && S.Sits>0.) S.Sits=FMath::Max(0.,S.Sits-Dt*3.);
        if(!bWalks && S.Standing>.7 && (S.Sits<=0. || S.SeatNo<0)) {
            // Where is he in the train, and which seat is near?
            S.SeatNo=-1; double Best=1.e9;
            const RailPoint Here=RailAt(Ride.s-Line.seat);
            for(int K=0;K<=Ride.cars;K++) {
                int Count=0; const float* List=RailSeats(int(Ride.look),K,Count);
                if(!List) continue;
                const FVector In=Frame(Line.CarPose(Line.aboard,K)).InverseTransformPosition(FVector(Here.x,Here.y,Here.z)*100.)*.01;
                if(FMath::Abs(In.X)>Ride.Engine()) continue;
                for(int i=0;i<Count;i++) {
                    const float* Z=List+i*4;
                    // Where a friend sits is taken; the one beside him is the nicest.
                    double Friend=0.; for(const auto& F:Line.friends) if(F.train==Line.aboard && F.car==K && !F.cab && !F.mate) { const double Off=FMath::Sqrt(FMath::Square(Z[0]-F.x)+FMath::Square(Z[1]-F.y)); Friend+=Off<.35?50.:Off<1.1?-1.2:0.; }
                    const double Cost=Friend+FMath::Abs(Z[0]-In.X)+(FMath::Abs(Z[1])<.6?1.6:FMath::Abs(Z[1])<1.?.4:0.)+(FMath::Abs(Z[3])>90.?2.2:FMath::Abs(Z[3])>1.?.8:0.);
                    if(Cost<Best) { Best=Cost; S.SeatNo=i; S.SeatCar=K; }
                }
            }
        }
        if(!bWalks && S.Standing>.7) S.Sits=FMath::Min(1.,S.Sits+Dt*2.4);
        if(S.Standing>8.) S.Sits=1.;
        if(Dt<=0.) S.Sits=S.Standing>.7?1.:S.Sits;
    }
    // The others see him where he sits.
    if(FTransform Own; Game.words.on) {
        FVector Seat; double Yaw=0.,Up=0.; bool bStands=false; auto& Mine=Game.rail.mine;
        if(RailPlace(Own,Seat,Yaw,Up,bStands)) { Mine.car=Line.cab || Line.mate?0:FMath::Clamp(S.SeatCar,0,Ride.cars); Mine.x=Seat.X; Mine.y=Seat.Y; Mine.z=Seat.Z; Mine.yaw=FMath::DegreesToRadians(Yaw); Mine.stands=bStands || S.Sits<.5; }
    }
    S.Inside=Dt<=0.?S.Inside:FMath::Clamp(S.Inside+(S.bInside?1.:-1.)*Dt/1.05,0.,1.);
}

// A friend who rides along, on the same train or on another one: where he sits in that carriage, here.
bool AIslandPilot::RailVriend(int Friend,FTransform& Place,bool& bStands,bool& bDrives) const
{
    if(Friend<0 || Friend>=int(Game.rail.friends.size()) || !RailShow) return false;
    const auto& F=Game.rail.friends[size_t(Friend)];
    if(F.train<0 || F.train>=TrainCount) return false;
    const FTransform Car=Frame(Game.rail.CarPose(F.train,F.car));
    bStands=F.stands; bDrives=F.cab;
    const double High=bStands?0.:IslandHero::SeatHeight*.01;
    Place=FTransform(FRotator(0.,-90.,0.))*FTransform(Car.GetRotation()*FRotator(0.,Deg(F.yaw),0.).Quaternion(),Car.TransformPosition(FVector(F.x,F.y,F.z-High)*100.));
    return true;
}

// He himself in the train: in his seat, on the footplate, or in the aisle while he walks. False: as he goes otherwise.
bool AIslandPilot::SeatInTrain(double Dt)
{
    if(!RailShow || Game.rail.aboard<0) return false;
    auto& S=*RailShow; auto& C=Cast2;
    FTransform Car; FVector Seat; double Yaw=0.,Up=0.; bool bStands=false;
    if(S.Sits<=0. || !RailPlace(Car,Seat,Yaw,Up,bStands)) return S.Inside>.45?(Stand(C.Hero,C.Hero.Was,false),true):false;
    C.Time+=Dt;
    const bool bCab=Game.rail.cab || Game.rail.mate;
    using IslandHero::EClip;
    const Train& Ride=Game.rail.trains[size_t(Game.rail.aboard)];
    const EClip Which=bStands?(S.Shovel>0.?EClip::Kick:EClip::Idle):bCab?EClip::Drive:EClip::Ride;
    const double Soft=FMath::SmoothStep(0.,1.,S.Sits), High=bStands?0.:IslandHero::SeatHeight*.01;
    const RailPoint Aisle=RailAt(Ride.s-Game.rail.seat);
    FVector Where=(FTransform(FVector(Seat.X,Seat.Y,Seat.Z-High)*100.)*Car).GetLocation();
    if(!bCab) Where=FMath::Lerp(FVector(Aisle.x,Aisle.y,Aisle.z+Rail::Floor)*100.,Where,Soft);
    const FTransform Place(Car.GetRotation()*FRotator(0.,Yaw-(bStands && S.Shovel>0.?35.:0.),0.).Quaternion(),Where);
    const FTransform Body=FTransform(FRotator(0.,-90.,0.))*Place;
    Perform(C.Hero,&IslandHero::Clips[int(Which)],C.Time*30.,Dt,.25);
    Enliven(C.Hero,int(Which),C.Time*30.,-1.,Dt,.25,Body,true);
    Stand(C.Hero,Body,S.Inside<.45);
    C.bAway=true;
    return true;
}

// The picture on the train: from behind and above his carriage, over the roof, so that the train and the land are both in it; or with Q
// from his own seat, out of the window. In a tunnel the one outside keeps low and close, under the vault.
void AIslandPilot::RailCamera(double Dt,bool bCut)
{
    const Railway& Line=Game.rail;
    const bool bFront=Line.cab || Line.mate; const double Hand=Line.mate?-1.:1.;      // in the cab; beside the driver he has the left hand window
    const Train& Ride=Line.trains[size_t(Line.aboard)];
    const double Along=Ride.s-(bFront?6.:Line.seat);
    const RailPoint Here=RailAt(Along), Behind=RailAt(Along-24.);
    const bool Bored=InTunnel(Here.x,Here.y,Here.z+2.) || InTunnel(Behind.x,Behind.y,Behind.z+2.);
    const double Across=FMath::Abs(FMath::Sin(ViewYaw-Here.yaw));
    const FVector Way=FRotator(0.,Deg(ViewYaw),0.).Vector();
    const FVector Seen(Here.x,Here.y,Here.z);
    // Both pictures, and at the mouth of a tunnel it glides from the one to the other.
    FVector Open=Seen+FVector(0.,0.,9.4)-Way*(bFront?16.:21.);
    Open.Z=FMath::Max(Open.Z,Terrain(Open.X,Open.Y)+2.);
    const FVector Deep=Seen+FVector(0.,0.,4.9)-Way*FMath::Min(15.,3.2/FMath::Max(.2,Across));
    ChaseBore=bCut?double(Bored):Approach(ChaseBore,Bored?1.:0.,Dt*2.);
    const double Low=FMath::SmoothStep(0.,1.,ChaseBore);
    FVector Eye=FMath::Lerp(Open,Deep,Low), Ahead=Seen+FVector(0.,0.,3.4-.6*Low)+Way*14.;
    FQuat Look=(Ahead-Eye).Rotation().Quaternion();
    double Fov=74.+8.*Low;
    if(!RailShow) { Camera->SetWorldLocationAndRotation(Eye*100.,Look); Camera->SetFieldOfView(float(Fov)); return; }
    auto& S=*RailShow;
    FTransform Car; FVector Seat; double Yaw=0.,Up=0.; bool bStands=false;
    if(S.Inside>0. && RailPlace(Car,Seat,Yaw,Up,bStands)) {
        // In the frame of the carriage: rock steady in the picture, and the land goes by. On the steam engine he leans out of the side
        // window, as every driver does, and sees the boiler, the rods, the smoke and the line ahead; when he looks round to the fire or the
        // tender he comes in again. In the other cabs he sits up to the windscreen, and in a carriage a little away from the wall.
        FVector Bend=FVector::ZeroVector;
        if(bFront) {
            const double Turned=ViewYaw-FMath::DegreesToRadians(Car.Rotator().Yaw), Want=Ride.look==Train::Steam?FMath::SmoothStep(.05,.62,FMath::Cos(Turned-.6*Hand)):0.;
            S.Lean=bCut || Dt<=0.?Want:S.Lean+(Want-S.Lean)*FMath::Min(1.,Dt*5.);
            Bend=Line.mate && Ride.look!=Train::Steam?FVector::ZeroVector:Ride.look==Train::Steam?FVector(.12*S.Lean,1.50*S.Lean*Hand,.06*S.Lean):Ride.look==Train::Express?FVector(.45,0.,.33):Ride.look==Train::Panorama?FVector(.40,.34,.40):FVector(.10,0.,.05);
        } else if(!bStands && FMath::Abs(Seat.Y)>.95) Bend=FVector(Ride.look==Train::Express && FMath::Abs(Yaw)<1.?.28:0.,FMath::Sign(Seat.Y)*(Ride.look==Train::Express?.94:1.02)-Seat.Y,0.);
        const FVector Sat=Car.TransformPosition(FVector(Seat.X+Bend.X,Seat.Y+Bend.Y,Seat.Z+Up+Bend.Z)*100.)*.01;
        const RailPoint Aisle=RailAt(Ride.s-Line.seat);
        const FVector Stood(Aisle.x,Aisle.y,Aisle.z+Rail::Floor+1.24);
        const double Soft=bFront?1.:FMath::SmoothStep(0.,1.,S.Sits);
        const FVector Own=FMath::Lerp(Stood,Sat,Soft);
        // By himself he looks ahead and a little out of his own window; the mouse turns him as everywhere.
        const double Out=bFront?(Ride.look==Train::Steam?-.05*Hand:0.):FMath::Sign(Seat.Y)*(FMath::Abs(Seat.Y)>.3?.74:0.)*Soft;
        const FQuat Turn=FRotator(Deg(FMath::Clamp(ViewPitch+.146,-1.1,.9))+(bFront?Ride.look==Train::Steam?-3.:-8.:-1.),Deg(ViewYaw+Out),0.).Quaternion();
        const double K=FMath::SmoothStep(0.,1.,S.Inside);
        // Coming in: round the side and through his own window, not through the roof. Where there is no window beside him it is a cut, halfway.
        const double By=bFront?(Ride.look==Train::Steam?Hand:0.):FMath::Abs(Seat.Y)>.3?FMath::Sign(Seat.Y):0.;
        if(K<1. && By!=0.) {
            const FVector Past=Car.TransformPosition(FVector(Seat.X-1.2,By*(FMath::Lerp(8.5,2.9,Low)),Seat.Z+Up+FMath::Lerp(1.5,.3,Low))*100.)*.01;
            Eye=FMath::Lerp(FMath::Lerp(Eye,Past,K),FMath::Lerp(Past,Own,K),K); Look=FQuat::Slerp(Look,Turn,K);
        } else if(K<.5) {
            const double H=K*2.; const FVector Over=Car.TransformPosition(FVector(Seat.X-3.,Seat.Y,Seat.Z+Up+FMath::Lerp(3.4,1.9,Low))*100.)*.01;
            Eye=FMath::Lerp(Eye,Over,H); Look=FQuat::Slerp(Look,Turn,H);
        } else {
            const FVector Back=Car.GetUnitAxis(EAxis::X)*-.45;
            Eye=Own+Back*FMath::Square((1.-K)*2.); Look=Turn;
        }
        Fov=FMath::Lerp(Fov,bFront?Ride.look==Train::Steam?80.:88.:78.,K);
    }
    Camera->SetWorldLocationAndRotation(Eye*100.,Look);
    Camera->SetFieldOfView(float(Fov));
}
