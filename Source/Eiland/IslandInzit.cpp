// Who sits in the traffic: somebody at the wheel of every car that drives near him, and passengers on the real seats of the buses, also of
// the bus he drives himself. They are the people of the town (Tools/hero/town.py), sitting (seatdrive and seatride in Tools/hero/more.py).
// Whatever is knocked out of its lane is empty from that very moment, before it rolls: nobody is ever seen in a car that tumbles.
#include "IslandGame.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "IslandFittings.h"
#include "IslandTownsfolk.inl"

using namespace island;

namespace inzit
{
using IslandTown::EDo;
constexpr int Room=6, Wide=9;            // of each of them there may be so many at once; numbers for one figure, as M_Hero reads them
struct FPlace { double X,Y,Z; bool bBack; };          // metres in the bus: ahead, right, the top of the cushion; bBack: he looks back
// Measured in the models (rit/bus.py of round six). Behind each cushion's middle, where the hips are.
static const FPlace City[]={{2.94,.87,.99,false},{2.94,-.87,.99,false},{2.05,.87,.63,true},{2.05,-.87,.63,true},{2.05,-.47,.63,true},{1.05,.87,.63,false},{1.05,.47,.63,false},{1.05,-.87,.63,false},
    {-1.04,.87,.61,false},{-1.04,-.87,.61,false},{-1.04,-.47,.61,false},{-1.71,.87,.89,false},{-1.71,-.87,.89,false},{-2.38,.87,.98,false},{-2.38,-.87,.98,false},{-2.90,-.87,.98,true},{-5.22,.80,1.12,false},{-5.22,.30,1.12,false},{-5.22,-.80,1.12,false}};
static const FPlace School[]={{.77,.88,1.27,false},{.77,-.88,1.27,false},{.77,.46,1.27,false},{.08,.88,1.27,false},{.08,-.88,1.27,false},{.08,-.46,1.27,false},{-.65,.88,1.27,false},{-.65,-.88,1.27,false},{-1.38,.88,1.27,false},{-1.38,-.88,1.27,false},{-1.38,.46,1.27,false},
    {-2.09,.88,1.27,false},{-2.09,-.88,1.27,false},{-2.82,.88,1.27,false},{-2.82,-.88,1.27,false},{-2.82,-.46,1.27,false},{-3.53,.88,1.27,false},{-3.53,-.88,1.27,false},{-4.24,.88,1.27,false},{-4.24,-.88,1.27,false},{-4.95,.88,1.27,false},{-4.95,-.88,1.27,false}};
static const FPlace Boris[]={{4.18,.93,2.75,false},{4.18,-.90,2.75,false},{4.18,.52,2.75,false},{3.44,.95,2.75,false},{2.69,.95,2.75,false},{1.96,.95,2.75,false},{1.24,.95,2.75,false},{1.24,-.90,2.75,false},{.52,.95,2.75,false},{.52,-.90,2.75,false},{-.14,.95,2.75,false},{-.14,-.90,2.75,false},
    {-.84,-.90,2.75,false},{-1.56,.95,2.75,false},{-1.56,-.90,2.75,false},{-2.35,.95,2.75,false},{-3.19,-.90,2.75,false},{-.19,.95,.74,false},{-.19,-.90,.74,false},{-1.04,.95,.74,false},{-1.04,-.90,.74,false},{-1.46,.95,1.16,true},{-2.60,.95,1.16,false},{-2.60,-.90,1.16,false},{-3.04,-.90,1.16,true}};
TConstArrayView<FPlace> Places(const Model& Type)
{
    const char* Body=Type.body?Type.body:Type.id;
    if(!FCStringAnsi::Strcmp(Body,"LionsCity")) return City;
    if(!FCStringAnsi::Strcmp(Body,"Schoolbus")) return School;
    if(!FCStringAnsi::Strcmp(Body,"Borismaster")) return Boris;
    return {};
}
// Who may drive, and who goes along; children only go along.
static const TCHAR* const Names[]={TEXT("sofie"),TEXT("tom"),TEXT("amira"),TEXT("karim"),TEXT("oma"),TEXT("henk"),TEXT("yara"),TEXT("opa"),TEXT("eva"),TEXT("jay"),TEXT("luuk"),
    TEXT("lotte"),TEXT("sem"),TEXT("emma"),TEXT("daan"),TEXT("mila"),TEXT("zoey")};
constexpr int All=int(UE_ARRAY_COUNT(Names)), Grown=11;
uint32 Dice(uint32 X) { X^=X>>16; X*=0x7feb352dU; X^=X>>15; X*=0x846ca68bU; return X^(X>>16); }
}

void AIslandPilot::AnimateRiders(double Dt)
{
    using namespace inzit;
    auto& R=Riders;
    if(!Camera || !TownFits()) return;
    if(!R.bMade) {
        R.bMade=true;
        for(int i=0;i<All;i++) {
            int Who=-1; for(int k=0;k<TownCount();k++) if(TownMesh(k).EndsWith(FString(TEXT("SM_town_"))+Names[i])) Who=k;
            R.Person.Add(Who);
            auto* Mesh=Who<0?nullptr:LoadObject<UStaticMesh>(nullptr,*TownMesh(Who));
            if(!Mesh) { R.Body.Add(nullptr); continue; }
            auto* One=NewObject<UInstancedStaticMeshComponent>(this);
            One->SetupAttachment(GetRootComponent());
            One->SetMobility(EComponentMobility::Movable);
            One->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            One->SetStaticMesh(Mesh);
            One->SetHasPerInstancePrevTransforms(true);
            One->SetNumCustomDataFloats(Wide);
            One->SetCastShadow(false); One->bAffectDistanceFieldLighting=false; One->SetAffectDynamicIndirectLighting(false);
            TArray<FTransform> None; None.Init(FTransform(FQuat::Identity,FVector(0.,0.,-9000.),FVector(.0001)),Room);
            One->AddInstances(None,false,true,false);
            One->SetVisibility(false);
            One->RegisterComponent();
            R.Body.Add(One);
        }
    }
    // ---- Who should be there now.
    const FVector Eye=R.Eye.IsZero()?Camera->GetComponentLocation():R.Eye;
    for(auto& Each:R.Here) Each.Value.bWanted=false;
    const Model* Roofed=nullptr;                          // the car they sit in: nobody goes through its roof
    const auto Wants=[&](int Key,uint32 Luck,const FTransform& Frame,const FVector& Seat,double Back,bool bDrives,bool bTurned,bool bKid) {
        FRiders::FOne* One=R.Here.Find(Key);
        if(One && One->Luck!=Luck) { R.Here.Remove(Key); One=nullptr; }
        if(!One) {
            // The first of his kind who has a place left.
            const int From=bKid?Grown:0, Of=bKid?All-Grown:Grown;
            for(int n=0;n<Of && !One;n++) {
                const int Who=From+int((Luck%uint32(Of)+uint32(n))%uint32(Of)); if(!R.Body[Who]) continue;
                uint32 Full=0; for(const auto& Each:R.Here) if(Each.Value.Who==Who) Full|=1u<<Each.Value.Slot;
                for(int s=0;s<Room;s++) if(!(Full>>s&1)) { FRiders::FOne New; New.Who=Who; New.Slot=s; New.Luck=Luck; One=&R.Here.Add(Key,New); break; }
            }
            if(!One) return;
        }
        const auto& P=IslandTown::People[R.Person[One->Who]];
        const bool Low=bDrives && Seat.Z<.5;
        const double Deep=bDrives?(Low?.05:.10):0.;
        const double Size=RiderFits(Roofed?Roofed->id:nullptr,Roofed?Roofed->body:nullptr,int(P.Rig),Deep,(bKid?1.:Low?.84:.92)*(1.+.03*FMath::Sin(double(Luck%628u)*.01)));
        // The hips are over the cushion: he sits on it, whatever his size.
        const double Bench=(P.Rig==2?.40:double(IslandTown::Bench))*Size, Down=Deep;
        const FRotator Lean(Back,0.,0.);
        const FTransform At(Lean,(Seat-FVector(0.,0.,Down))*100.-Lean.RotateVector(FVector(0.,0.,Bench*100.)));
        One->At=FTransform(FRotator(0.,bTurned?90.:-90.,0.).Quaternion(),FVector::ZeroVector,FVector(Size))*At*Frame;
        One->bWanted=true; One->bDrives=bDrives;
        // Close by he looks at who goes past there.
        const FVector To=One->At.InverseTransformPosition(FVector(Game.Player().x,Game.Player().y,Game.Player().z+1.2)*100.)-FVector(0.,0.,115.);
        const double Aside=FMath::RadiansToDegrees(FMath::Atan2(-To.X,To.Y)), Far=To.Size();
        double Want=0.,Lift=0.;
        if(Key<1000000 && Far<1800. && FMath::Abs(Aside)<100. && FMath::Frac(Game.time/(5.+Luck%5u)+(Luck%97u)*.01)<(bDrives?.35:.75)) { Want=FMath::Clamp(Aside,-62.,62.); Lift=FMath::Clamp(FMath::Atan2(To.Z,FMath::Sqrt(To.X*To.X+To.Y*To.Y)),-.4,.4); }
        const double Slow=1.-FMath::Exp(-Dt*4.);
        One->Look+=(FMath::DegreesToRadians(Want)-One->Look)*Slow; One->Nod+=(Lift*.8-One->Nod)*Slow;
        return;
    };
    for(int i=0;i<Cars.Num();i++) {
        const FAuto& Rig=Cars[i];
        if(Rig.Driver<0 || Rig.Model<0 || !Rig.Root || !Rig.Root->IsVisible()) continue;
        const Driver& Agent=Roads.Cars()[Rig.Driver];
        const FTransform& Frame=(Rig.Cabin?Rig.Cabin:Rig.Root)->GetComponentTransform();
        const double Far=FVector::Dist(Frame.GetLocation(),Eye);
        auto& Shy=R.Empty.FindOrAdd(Rig.Driver);
        // Out of its lane, or on its side: empty, and for a while after it.
        if((Agent.loose && !Game.klein.Draagt(Rig.Driver)) || FMath::Abs(Agent.p.bank)>.5 || FMath::Abs(Agent.p.pitch)>.6) {
            if(Shy<=0. && Far<9000.) RidersGone(i);
            Shy=6.; continue;
        }
        if(Shy>0.) { Shy-=Dt; if(Shy>0. || Far<3500.) { Shy=FMath::Max(Shy,.01); continue; } }
        if(Far>9500.) continue;
        const Model& Type=ModelAt(Rig.Model);
        Roofed=&Type;
        const uint32 Luck=Dice(uint32(Rig.Driver)*7919u+17u);
        double Saddle[4]={}; bool bWheel=false,bStands=false;
        if(SeatIn(Type,Saddle,bWheel,bStands) && !bStands) Wants(i*64,Luck,Frame,FVector(Saddle[0],Saddle[1],Saddle[2]),FMath::Clamp(Saddle[3],0.,10.),true,false,false);
        if(Far>6500.) continue;
        const auto Seats=Places(Type);
        for(int s=0;s<Seats.Num();s++) {
            const uint32 His=Dice(Luck+uint32(s)*104729u); if(His%100u>=42u) continue;
            Wants(i*64+1+s,His/100u,Frame,FVector(Seats[s].X,Seats[s].Y,Seats[s].Z),0.,false,Seats[s].bBack,Seats.GetData()==School || His%5u==0u);
        }
        // Somebody in the seat beside the driver, now and then.
        if(!Seats.Num() && bWheel && Luck%5u<2u && FMath::Abs(Saddle[1])>.2 && Saddle[2]>.36) Wants(i*64+1,Dice(Luck+5u),Frame,FVector(Saddle[0]-.04,-Saddle[1],Saddle[2]-.10),FMath::Clamp(Saddle[3],0.,10.),false,false,Luck%3u==0u);
    }
    // ---- And in the bus he drives himself.
    Roofed=nullptr;
    if(Game.active!=Foot && Game.crash.lost<0 && !Game.Hauled() && !bGarage) {
        const auto Seats=Places(Game.Ride()); const Pose& P=Game.Player();
        const bool Upright=FMath::Abs(P.bank)<.55 && FMath::Abs(P.pitch)<.7;
        if(!Upright) R.Tipped=4.; else R.Tipped=FMath::Max(0.,R.Tipped-Dt);
        if(Seats.Num() && R.Tipped<=0.) {
            const FTransform Frame=RideBody();
            for(int s=0;s<Seats.Num();s++) {
                // The first three are for whoever plays along (IslandGuests.inl).
                FGuestSpot Mine; bool bKept=false;
                for(int n=1;n<4 && !bKept;n++) bKept=GuestOf(Game.Ride(),n,Mine) && FMath::Abs(Mine.At.X-Seats[s].X)<.1 && FMath::Abs(Mine.At.Y-Seats[s].Y)<.1 && FMath::Abs(Mine.At.Z-Seats[s].Z)<.3;
                if(bKept) continue;
                const uint32 His=Dice(uint32(Game.model[Game.active])*31u+uint32(s)*104729u+7u); if(His%100u>=55u) continue;
                Wants(1000000+s,His/100u,Frame,FVector(Seats[s].X,Seats[s].Y,Seats[s].Z),0.,false,Seats[s].bBack,Seats.GetData()==School || His%4u==0u);
            }
        }
    }
    // ---- To the pictures.
    for(auto It=R.Here.CreateIterator();It;++It) if(!It.Value().bWanted) { if(It.Value().bShown) R.Dirty|=1u<<It.Value().Who; It.RemoveCurrent(); }
    uint32 Busy=0; for(const auto& Each:R.Here) Busy|=1u<<Each.Value.Who;
    for(int Who=0;Who<R.Body.Num();Who++) {
        auto* Body=R.Body[Who]; if(!Body) continue;
        const bool bAny=(Busy>>Who&1)!=0;
        if(Body->IsVisible()!=bAny) Body->SetVisibility(bAny);
        if(!bAny && !(R.Dirty>>Who&1)) continue;
        TArray<FTransform> Now,Was; TArray<float> Rows; const FTransform Away(FQuat::Identity,FVector(0.,0.,-9000.),FVector(.0001));
        Now.Init(Away,Room); Was.Init(Away,Room); Rows.SetNumZeroed(Room*Wide);
        for(auto& Each:R.Here) if(Each.Value.Who==Who) {
            auto& One=Each.Value; const auto& Film=IslandTown::Rows[IslandTown::People[R.Person[Who]].Rig][int(One.bDrives?EDo::Seatdrive:EDo::Seatride)];
            const float Row=float(Film.First+FMath::Fmod(Game.time*30.+double(One.Luck%997u),double(Film.Frames)));
            const bool Goes=One.bShown && FVector::DistSquared(One.Was.GetLocation(),One.At.GetLocation())<FMath::Square(1000.);
            Now[One.Slot]=One.At; Was[One.Slot]=Goes?One.Was:One.At;
            float* C=&Rows[One.Slot*Wide];
            C[0]=float(One.Luck%1000u)*.001f; C[1]=1.f; C[2]=C[4]=Row; C[3]=C[5]=Goes && FMath::Abs(Row-One.Row)<4.f?One.Row:Row; C[6]=0.f; C[7]=float(One.Look); C[8]=float(One.Nod);
            One.Was=One.At; One.Row=Row; One.bShown=true;
        }
        Body->BatchUpdateInstancesTransforms(0,Now,Was,true,false,false);
        Body->SetCustomData(0,Room-1,Rows,false);
    }
    R.Dirty=0;
}

// They are out of it before anything happens: a plop and some stars.
void AIslandPilot::RidersGone(int Car)
{
    bool bAny=false; FVector At=FVector::ZeroVector;
    for(const auto& Each:Riders.Here) if(Each.Key/64==Car && Each.Key<1000000) { bAny=true; At=Each.Value.At.GetLocation()*.01+FVector(0.,0.,.9); }
    if(!bAny) return;
    Sounds.Play(ESound::pop,.16,0.,1.35);
    for(int i=0;i<7;i++) { const double A=i*.8976; Effects.Emit(At+FVector(FMath::Cos(A),FMath::Sin(A),.2)*.5,FVector(FMath::Cos(A)*1.6,FMath::Sin(A)*1.6,1.7),FLinearColor(1.f,.86f,.35f,.8f),EIslandMask::Smoke,.5,.16,.5,2.5); }
}
