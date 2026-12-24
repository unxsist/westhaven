// What the lens would cut open is not drawn at all, and comes back when the lens is past it: a branch, a lamp post, a stall
// disappears as a whole, never half (its shadow stays). The crown of a tree between him and the lens goes the same way.
// What drives, sails, flies or is parked does not disappear (only while the lens stands in the middle of it): it turns to glass, and only when there is no other way (sight::Hiding
// in IslandView.h, played in Tests/Beside.cpp). Walls, floors, houses and the ground are not here: the camera itself stays out
// of those (IslandView.cpp).
#include "IslandGame.h"
#include "IslandSolid.h"
#include "IslandView.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;

namespace
{
constexpr double Cell=16.;
constexpr double Arm=.75;               // metres: what is nearer to the lens than this goes
const FTransform Away(FQuat::Identity,FVector(0.,0.,-91000.),FVector(.001));
uint32 CellOf(int X,int Y) { return (uint32(X+32768)<<16)|uint32(Y+32768); }

// The part of the way along `D` (from `O`, both in the space of the box) that lies in a box or in a ball.
bool Hits(const FVector& O,const FVector& D,const FVector& Half,bool bRound,double From,double To)
{
    if(bRound) {
        const FVector A=O/Half,B=D/Half;
        const double P=B.SizeSquared(),Q=FVector::DotProduct(A,B),R=A.SizeSquared()-1.,S=Q*Q-P*R;
        if(S<=0.) return false;
        const double W=FMath::Sqrt(S);
        return (-Q-W)/P<To && (-Q+W)/P>From;
    }
    for(int k=0;k<3;k++) {
        if(FMath::Abs(D[k])<1.e-9) { if(FMath::Abs(O[k])>Half[k]) return false; continue; }
        const double U=(-Half[k]-O[k])/D[k],V=(Half[k]-O[k])/D[k];
        From=FMath::Max(From,FMath::Min(U,V)); To=FMath::Min(To,FMath::Max(U,V));
        if(From>=To) return false;
    }
    return true;
}
}

// Everything that stands loose, once: what it is made of, how big it is and in which square of the map.
void AIslandPilot::WeaveVeil()
{
    auto& V=Shroud;
    V.bReady=true;
    const double Start=FPlatformTime::Seconds();
    TMap<FIntVector,int32> Trees;
    // What falls over together is one thing.
    TMap<TPair<const void*,int32>,int32> Sets; TMap<int32,int32> Whole;
    for(int32 Id=0;Id<Wreck.First.Num();Id++) for(int i=Wreck.First[Id];i>=0;i=Wreck.Pieces[i].Next) Sets.Add({Wreck.Pieces[i].Mesh,Wreck.Pieces[i].Instance},Id);
    TInlineComponentArray<UInstancedStaticMeshComponent*> Rows; GetComponents(Rows);
    for(auto* Row:Rows) {
        const UStaticMesh* Mesh=Row->GetStaticMesh();
        if(!Mesh || Row==Hero) continue;
        // Those have a part of their own in DrawVeil: they come, go and roll about.
        bool bToy=false;
        for(const auto* Each:ToyMesh) bToy|=Each==Row;
        for(const auto* Each:Making.Row) bToy|=Each==Row;
        if(bToy) continue;
        const FString Name=Mesh->GetName(); const std::string Known(TCHAR_TO_ANSI(*Name));
        if(Name.Contains(TEXT("grass_")) || Name.Contains(TEXT("flowers_"))) continue;
        // What is low or bends away by itself (Tools/Land.py, M_Grow) needs no help.
        bool bLow=false;
        for(const TCHAR* Each:{TEXT("SM_corn_"),TEXT("SM_sunflower_"),TEXT("SM_tulips_"),TEXT("SM_tuft_"),TEXT("SM_fern_"),TEXT("SM_reeds_"),TEXT("SM_clover_"),TEXT("SM_leaves_"),TEXT("SM_needles_"),TEXT("SM_mushroom_"),TEXT("SM_lilypads_"),TEXT("SM_bush_heath"),TEXT("SM_stone_shell"),TEXT("SM_stone_stone"),TEXT("SM_crystal_")}) bLow|=Name.StartsWith(Each);
        if(bLow) continue;
        const bool bPalm=Name.StartsWith(TEXT("SM_Coconut")),bTree=Name.Contains(TEXT("SM_tree_")) || bPalm,bBush=Name.Contains(TEXT("SM_bush_")),bLeaves=Name.EndsWith(TEXT("_foliage")) || bPalm;
        const FBox Box=Mesh->GetBoundingBox();
        for(int32 i=0;i<Row->GetInstanceCount();i++) {
            FTransform Home;
            if(!Row->GetInstanceTransform(i,Home,true)) continue;
            const FVector Size=Box.GetExtent()*Home.GetScale3D().GetAbs()*.01,Middle=Home.TransformPosition(Box.GetCenter())*.01;
            const FVector Wide=Home.GetRotation().RotateVector(Size).GetAbs();
            if(Middle.Z<-400.) continue;
            int32 Id=INDEX_NONE;
            const int32* Set=bTree || bBush?nullptr:Sets.Find({Row,i});
            const FIntVector Foot(FMath::RoundToInt(Home.GetLocation().X),FMath::RoundToInt(Home.GetLocation().Y),FMath::RoundToInt(Home.GetLocation().Z));
            if(bTree || bBush) { if(const int32* Found=Trees.Find(Foot)) Id=*Found; }
            else {
                // Nothing as big as a house: by the same rule the lens knows what it has to stay in front of.
                if(Stays(Known,Size.X,Size.Y,Size.Z) || (!Set && (Wide.Z<.12 || FMath::Max3(Size.X,Size.Y,Size.Z)<.06))) continue;
                if(Set) if(const int32* Found=Whole.Find(*Set)) Id=*Found;
            }
            if(Id==INDEX_NONE) {
                Id=V.Things.AddDefaulted();
                if(bTree || bBush) Trees.Add(Foot,Id); else if(Set) Whole.Add(*Set,Id);
                V.Cells.FindOrAdd(CellOf(FMath::FloorToInt(Middle.X/Cell),FMath::FloorToInt(Middle.Y/Cell))).Add(Id);
            }
            auto& T=V.Things[Id];
            FTransform Own; Row->GetInstanceTransform(i,Own,false);
            T.Parts.Add({Row,i,-1,Own});
            if(T.Parts.Num()==1 || bLeaves) {
                T.Middle=Middle; T.Half=Size; T.Turn=Home.GetRotation(); T.bBefore=bTree || bBush || (FMath::Min(Size.X,Size.Y)>.25 && !Name.Contains(TEXT("Schommel")));   // a swing is mostly air
                // Of a tree the crown counts, not the corners of the box around it. A palm only has leaves at the top.
                if(bPalm) { T.Middle+=T.Turn.RotateVector(FVector(0.,0.,Size.Z*.72)); T.Half.Z*=.28; }
                // Branches that hang low stand out wider at eye height than the ball says: it goes on below the ground there.
                else if(bTree && bLeaves && T.Middle.Z-Size.Z-Home.GetLocation().Z*.01<2.4) T.Half.Z*=1.35;
                T.bRound=bTree || bBush;
                if(T.bRound) T.Half*=.94;
                T.Reach=T.Half.Size();
            } else if(Set) {
                const FVector A=T.Turn.RotateVector(T.Half).GetAbs(),Low=(T.Middle-A).ComponentMin(Middle-Wide),Top=(T.Middle+A).ComponentMax(Middle+Wide);
                T.Middle=(Low+Top)*.5; T.Half=(Top-Low)*.5; T.Turn=FQuat::Identity; T.Reach=T.Half.Size(); T.bBefore=FMath::Min(T.Half.X,T.Half.Y)>.25;
            }
        }
    }
    // What stands in the yards and belongs to nobody in particular: the hut, the box with toys, containers.
    const auto& W=Workshop;
    TInlineComponentArray<UStaticMeshComponent*> Alone; GetComponents(Alone);
    for(auto* Each:Alone) {
        const UStaticMesh* Mesh=Each->GetStaticMesh();
        if(!Mesh || Each->GetAttachParent()!=GetRootComponent() || Each->IsA<UInstancedStaticMeshComponent>()) continue;
        const FString Path=Mesh->GetPathName();
        if(!Path.Contains(TEXT("/Work/")) && !Path.Contains(TEXT("/Build/"))) continue;
        const FVector Half=Mesh->GetBoundingBox().GetExtent()*Each->GetComponentScale()*.01;
        if(Half.Z<.12 || FMath::Min(Half.X,Half.Y)>2.6 || FMath::Max(Half.X,Half.Y)>7. || W.Cargo.Contains(Each) || W.Bins.Contains(Each) || W.Bales.Contains(Each) || W.Bags.Contains(Each) || Each==W.Cart) continue;
        V.Kits.Add(Each);
    }
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_VEIL %d things in %d squares, %.0f ms"),V.Things.Num(),V.Cells.Num(),(FPlatformTime::Seconds()-Start)*1000.);
}

// Only the shadows of a row: what is not drawn still throws one.
AIslandPilot::FShroud::FShade& AIslandPilot::VeilShade(UInstancedStaticMeshComponent* Row)
{
    auto& Shade=Shroud.Shades.FindOrAdd(Row);
    if(!Shade.Row && Row->CastShadow) {
        auto* Twin=NewObject<UInstancedStaticMeshComponent>(this);
        Twin->SetupAttachment(GetRootComponent());
        Twin->SetMobility(EComponentMobility::Movable);
        Twin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Twin->SetStaticMesh(Row->GetStaticMesh());
        for(int m=0;m<Row->GetNumMaterials();m++) Twin->SetMaterial(m,Row->GetMaterial(m));
        Twin->bCastHiddenShadow=true;
        Twin->SetHiddenInGame(true);
        Twin->RegisterComponent();
        Shade.Row=Twin;
    }
    return Shade;
}

// One thing out of a row: out of the picture, or back in it at `Now`.
void AIslandPilot::VeilOne(UInstancedStaticMeshComponent* Row,int32 Index,int32& Slot,const FTransform& Now,bool bHide)
{
    auto& Shade=VeilShade(Row);
    if(bHide && Shade.Row) {
        if(Shade.Free.Num()) { Slot=Shade.Free.Pop(); Shade.Row->UpdateInstanceTransform(Slot,Now,false,false,true); }
        else Slot=Shade.Row->AddInstance(Now);
    } else if(!bHide && Slot>=0) {
        Shade.Row->UpdateInstanceTransform(Slot,Away,false,false,true); Shade.Free.Add(Slot); Slot=-1;
    }
    // Where it was the picture before is set too, or it would leave a smear.
    const TArray<FTransform> There{bHide?Away:Now};
    Row->BatchUpdateInstancesTransforms(Index,There,There,false,false,true);
}

void AIslandPilot::VeilPieces()
{
    auto& V=Shroud;
    for(int n=0;n<V.Pieces.Num();n++) if(V.Pieces[n].Slot>=0 && Making.Place.IsValidIndex(n)) {
        auto& Shade=VeilShade(Making.Row[Making.Place[n].X]);
        Shade.Row->UpdateInstanceTransform(V.Pieces[n].Slot,Away,false,false,true); Shade.Free.Add(V.Pieces[n].Slot);
    }
    V.Pieces.Reset(); V.Pieces.SetNum(int(Game.toybox.pieces.size()));
}

bool AIslandPilot::InLens(const FVector& Foot,double High,double Round,double Slack) const
{
    const auto& V=Shroud;
    if(!V.bOwn) return false;
    const FVector D=FVector(Foot.X,Foot.Y,FMath::Clamp(V.Eye.Z,Foot.Z,Foot.Z+High))-V.Eye;
    const double Far=D.Size();
    if(Far<Round+.75+Slack) return true;
    if(Far>3.2+Slack) return false;
    // Or between the two of them, and nearer to the lens than to him.
    const FVector To=V.Him-V.Eye;
    const double Long=To.Size2D(), Along=(D.X*To.X+D.Y*To.Y)/FMath::Max(.01,Long*Long), Aside=FMath::Abs(D.X*To.Y-D.Y*To.X)/FMath::Max(.1,Long);
    return Along>0. && Along<.6 && Aside<Round+.1+Slack && V.Eye.Z+To.Z*Along<Foot.Z+High+.15+Slack;
}

void AIslandPilot::VeilThing(int32 Id,bool bHide)
{
    auto& V=Shroud;
    auto& T=V.Things[Id];
    for(auto& Part:T.Parts) {
        FTransform Now;
        if(!Part.Row->GetInstanceTransform(Part.Index,Now,false)) continue;
        if(bHide) {
            if(Now.GetLocation().Z<-80000.) continue;       // it fell over, or somebody else has it
            auto& Shade=VeilShade(Part.Row);
            Part.Home=Now;
            if(Shade.Row) {
                if(Shade.Free.Num()) { Part.Slot=Shade.Free.Pop(); Shade.Row->UpdateInstanceTransform(Part.Slot,Now,false,false,true); }
                else Part.Slot=Shade.Row->AddInstance(Now);
            }
            Part.Row->UpdateInstanceTransform(Part.Index,Away,false,false,true);
            Part.bGone=true;
        } else if(Part.bGone) {
            Part.bGone=false;
            // Only if nobody else moved it in the meantime.
            if(FMath::IsNearlyEqual(Now.GetLocation().Z,Away.GetLocation().Z,50.)) Part.Row->UpdateInstanceTransform(Part.Index,Part.Home,false,false,true);
            if(Part.Slot>=0) { auto& Shade=V.Shades.FindOrAdd(Part.Row); Shade.Row->UpdateInstanceTransform(Part.Slot,Away,false,false,true); Shade.Free.Add(Part.Slot); Part.Slot=-1; }
        }
    }
}

void AIslandPilot::DrawVeil(double Dt,bool bOwn)
{
    auto& V=Shroud;
    auto* PC=Cast<APlayerController>(GetController());
    if(!PC) return;
    if(!V.bReady) WeaveVeil();
    const Pose& P=Game.Player();
    const FVector Eye=Camera->GetComponentLocation()*.01;
    const FQuat Way=Camera->GetComponentQuat();
    const bool bFoot=Game.active==Foot;
    // Where the picture begins, or a metre away if that is more: all of what is nearer somewhere in the picture goes.
    const double Deep=FMath::Max(Arm,ViewClip+.05);
    const double High=FMath::Tan(FMath::DegreesToRadians(Camera->FieldOfView*.5))/1.7778,Wide=High*VeilAspect;
    constexpr int Across=8,Up=4;
    FVector Rays[(Across+1)*(Up+1)]; int Count=0;
    if(bOwn) for(int i=0;i<=Across;i++) for(int j=0;j<=Up;j++) Rays[Count++]=Way.RotateVector(FVector(1.,(2.*i/Across-1.)*Wide*1.02,(2.*j/Up-1.)*High*1.02));
    // And three lines to him: nothing stands or hangs in between, but for a pole.
    const double Tall=bFoot?1.1:FMath::Max(.9,Game.Ride().length*.16),Half=bFoot?.25:FMath::Clamp(Game.Ride().width*.4,.5,3.);
    FVector Lines[3];
    const FVector Him=FVector(P.x,P.y,P.z+Tall),Aside=Way.RotateVector(FVector(0.,Half,0.));
    for(int k=0;k<3;k++) Lines[k]=Him+Aside*(k-1.)-Eye;
    V.Eye=Eye; V.Him=Him; V.bOwn=bOwn;
    const double Far=bOwn?FMath::Min(60.,Lines[1].Size()):0.,Corner=Deep*FMath::Sqrt(1.+High*High+Wide*Wide);
    const auto Caught=[&](const FVector& Middle,const FVector& Size,const FQuat& Turn,double Reach,bool bRound,bool bBefore,double Slack) {
        const double Off=(Middle-Eye).Size();
        if(Off<Corner+Slack+Reach) {
            const FVector O=Turn.UnrotateVector(Eye-Middle),Fat=Size+FVector(bRound?Slack:.06+Slack);
            for(int k=0;k<Count;k++) if(Hits(O,Turn.UnrotateVector(Rays[k]),Fat,bRound,.0,Deep+Slack)) return true;
        }
        if(bBefore && Off<Far+Reach) {
            const FVector O=Turn.UnrotateVector(Eye-Middle),Fat=Size*(Slack>0.?1.04:.94);
            for(const FVector& Line:Lines) if(Hits(O,Turn.UnrotateVector(Line),Fat,bRound,0.,.97)) return true;
        }
        return false;
    };
    // What is gone stays gone for a moment: nothing flickers.
    for(int k=V.Gone.Num()-1;k>=0;k--) {
        auto& G=V.Gone[k];
        const auto& T=V.Things[G.Id];
        if(bOwn && Caught(T.Middle,T.Half,T.Turn,T.Reach,T.bRound,T.bBefore,.35)) G.Wait=.3;
        else if((G.Wait-=Dt)<=0. || !bOwn || Dt==0.) { VeilThing(G.Id,false); V.Things[G.Id].bGone=false; V.Gone.RemoveAtSwap(k); }
    }
    if(bOwn) {
        const FVector To=Eye+Lines[1]*FMath::Min(1.,60./FMath::Max(1.,Lines[1].Size()));
        const double Room=11.;
        const int X0=FMath::FloorToInt((FMath::Min(Eye.X,To.X)-Room)/Cell),X1=FMath::FloorToInt((FMath::Max(Eye.X,To.X)+Room)/Cell);
        const int Y0=FMath::FloorToInt((FMath::Min(Eye.Y,To.Y)-Room)/Cell),Y1=FMath::FloorToInt((FMath::Max(Eye.Y,To.Y)+Room)/Cell);
        for(int X=X0;X<=X1;X++) for(int Y=Y0;Y<=Y1;Y++) if(const TArray<int32>* Square=V.Cells.Find(CellOf(X,Y))) for(int32 Id:*Square) {
            auto& T=V.Things[Id];
            if(T.bGone || !Caught(T.Middle,T.Half,T.Turn,T.Reach,T.bRound,T.bBefore,0.)) continue;
            // Unless it is somewhere else by now: a ball that rolled away, somebody who walks.
            FTransform Now;
            const auto& First=T.Parts[0];
            if(!First.Row->GetInstanceTransform(First.Index,Now,false) || !Now.GetLocation().Equals(First.Home.GetLocation(),20.)) continue;
            VeilThing(Id,true); T.bGone=true; V.Gone.Add({Id,.3});
        }
    }
    // Whatever drives, sails, flies or is parked. Never gone, at the most of glass: nothing else changes about it.
    V.Frame++;
    enum class EHull : uint8 { Whole, Car, Plane, Heli, Boat };
    const auto Spot=[](const FVector& A) { return sight::Point{A.X,A.Y,A.Z}; };
    const FVector Ahead3=Way.GetForwardVector(), Right3=Way.GetRightVector(), Up3=Way.GetUpVector();
    FVector Seen[sight::Spots]; int Sought=0;
    if(bFoot) {
        sight::Point At[sight::Spots]; sight::Whole({P.x,P.y,Game.Swimming()?P.z-.55:P.z},Spot(Right3),At);
        for(const auto& Each:At) Seen[Sought++]=FVector(Each.x,Each.y,Each.z);
    } else for(const FVector& Line:Lines) Seen[Sought++]=Eye+Line;
    const auto Moving=[&](USceneComponent* Root,EHull Hull=EHull::Whole,bool bParked=true,bool bBefore=true) {
        if(!Root) return;
        const FVector At=Root->GetComponentLocation()*.01;
        if(FMath::Abs(At.X-Eye.X)+FMath::Abs(At.Y-Eye.Y)>60. || !bOwn) return;
        auto& B=V.Bodies.FindOrAdd(Root);
        // Measured again whenever it comes near: a car in traffic may have become another one meanwhile.
        if(!B.bHidden && (!B.bKnown || B.Frame<V.Frame-1)) {
            B.bKnown=true; B.Parts.Reset(); B.Half=FVector::ZeroVector; B.Rule=sight::Hiding();
            TArray<USceneComponent*> Parts; Root->GetChildrenComponents(true,Parts); Parts.Add(Root);
            FBox Box(ForceInit);
            for(auto* Each:Parts) if(auto* Mesh=Cast<UStaticMeshComponent>(Each); Mesh && Mesh->GetStaticMesh()) {
                const FBox Own=Mesh->GetStaticMesh()->GetBoundingBox().TransformBy(Mesh->GetComponentTransform().GetRelativeTransform(FTransform(Root->GetComponentQuat(),Root->GetComponentLocation())));
                // A beam of light is no part of it.
                if(Own.GetExtent().GetMax()>3500.) continue;
                B.Parts.Add(Mesh);
                if(Mesh->IsVisible()) Box+=Own;
            }
            if(Box.IsValid) {
                // Its body. Between a wing and a tail, under a rotor or beside a mast there is only air: whoever walked up to
                // his plane used to be "in" it from the moment that he came under a wing.
                FVector Low=Box.Min*.01, Top=Box.Max*.01;
                const double Long=Top.X-Low.X, High3=Top.Z;
                const auto Slim=[&](double Side,double Tall3) { Low.Y=FMath::Max(Low.Y,-Side); Top.Y=FMath::Min(Top.Y,Side); Top.Z=FMath::Min(Top.Z,Low.Z+Tall3); };
                if(Hull==EHull::Plane) Slim(FMath::Clamp(Long*.08,.8,3.4),FMath::Clamp(Long*.2,2.4,8.));
                else if(Hull==EHull::Heli) { Slim(1.5,2.8); Low.X=FMath::Max(Low.X,-3.4); Top.X=FMath::Min(Top.X,3.4); }
                else if(Hull==EHull::Boat) Top.Z=FMath::Min(Top.Z,Low.Z+FMath::Max(2.,Long*.32));
                B.Middle=(Low+Top)*.5; B.Half=((Top-Low)*.5*FVector(.96,.95,.96)).ComponentMax(FVector(.01));
                B.Tall=(Hull==EHull::Boat?High3:Top.Z)-B.Middle.Z;
            }
        }
        if(B.Half.IsZero()) return;
        // The picture as it sees it.
        const FQuat Turn=Root->GetComponentQuat();
        const FVector Mid=At+Turn.RotateVector(B.Middle);
        const auto Own2=[&](const FVector& A) { return Spot(Turn.UnrotateVector(A)); };
        sight::Pane Glass;
        Glass.eye=Own2(Eye-Mid); Glass.way=Own2(Ahead3); Glass.right=Own2(Right3); Glass.up=Own2(Up3); Glass.wide=Wide; Glass.high=High; Glass.clip=ViewClip;
        const sight::Point Size=Spot(B.Half);
        sight::Point There[sight::Spots]; for(int k=0;k<Sought;k++) There[k]=Own2(Seen[k]-Mid);
        const bool bHide=B.Rule.Step(sight::Cuts(Glass,Size,B.bHidden?.2:0.),bBefore && sight::Behind(Glass.eye,There,Sought,Size),bParked,Dt);
        B.Frame=V.Frame;
        if(bHide!=B.bHidden) Glaze(B,bHide);
        // The lens itself stands in it or right against it, and not just for a moment (a yacht moored right behind him, a bus he got out of): glass
        // all over the picture tells him nothing, so then it is not drawn until the lens is out of it. All of it counts here, a wheelhouse too.
        const double Edge=B.bAway?.8:.5;
        const bool bIn=B.bHidden && bParked && FMath::Abs(Glass.eye.x)<Size.x+Edge && FMath::Abs(Glass.eye.y)<Size.y+Edge && Glass.eye.z>-Size.z-Edge && Glass.eye.z<B.Tall+Edge;
        B.Within=bIn?FMath::Min(.5,B.Within+Dt):FMath::Max(0.,B.Within-Dt);
        if(const bool bAway=B.bHidden && B.Within>(B.bAway?0.:.2); bAway!=B.bAway) {
            B.bAway=bAway;
            for(UStaticMeshComponent* Part:B.Parts) if(Part) Part->SetRenderInMainPass(!bAway);
        }
    };
    const auto Shape=[](Kind Sort) { return Sort==Kind::Plane?EHull::Plane:Sort==Kind::Heli?EHull::Heli:Sort==Kind::Boat?EHull::Boat:EHull::Car; };
    for(int v=1;v<VehicleCount;v++) if(v!=Game.active) Moving(Rides[v],Shape(Game.Ride(Vehicle(v)).kind));
    for(FAuto& Car:Cars) Moving(Car.Root,EHull::Car,false);
    for(FAuto& Car:JumpCars) Moving(Car.Root,EHull::Car,false);
    Moving(SprintCar.Root,EHull::Car,false);
    for(USceneComponent* Each:Wagons) Moving(Each,EHull::Whole,false);
    for(FRailCar& Each:RailCars) Moving(Each.Body,EHull::Whole,false);
    for(USceneComponent* Each:RaceCraft) Moving(Each,EHull::Boat,false);
    for(USceneComponent* Each:Flotilla) Moving(Each,EHull::Boat,false);
    Moving(Tender,EHull::Boat,false);
    // The yards: never what he works with or takes along, and while he works nothing that he put somewhere has to make way for him.
    const auto& Y=Game.yards;
    const auto& W=Workshop;
    const bool bWorks=Y.arm.kind!=Work::None && !bFoot;
    const auto Yard=[&](USceneComponent* Root,bool bBefore) { Moving(Root,EHull::Whole,true,bBefore); };
    for(const auto& Each:W.Sites) for(const FRig& Lorry:Each.Lorries) Yard(Lorry.Body,!bWorks);
    for(USceneComponent* Each:V.Kits) if(Each->IsVisible()) Yard(Each,!bWorks);
    for(int i=0;i<W.Cargo.Num();i++) if(W.Cargo[i] && W.Cargo[i]->IsVisible() && !(Y.arm.kind==Work::Crane && Y.arm.held==i)) Yard(W.Cargo[i],!bWorks);
    for(int i=0;i<W.Bins.Num();i++) if(W.Bins[i] && W.Bins[i]->IsVisible() && !(Y.arm.kind==Work::Garbage && Y.arm.held==i)) Yard(W.Bins[i],false);
    for(int i=0;i<W.Bales.Num() && i<Work::Rounds;i++) if(W.Bales[i] && W.Bales[i]->IsVisible() && Y.bales[size_t(i)].state==Work::Bale::Loose) Yard(W.Bales[i],!bWorks);
    if(W.Cart && W.Cart->IsVisible() && !Y.cart.on) Yard(W.Cart,true);
    for(auto& [Root,B]:V.Bodies) if(B.bHidden && B.Frame!=V.Frame) Glaze(B,false);       // out of reach, or his own now

    // Something taller than his chest hides him already when only his head sticks out above it.
    const FVector Belly=FVector(P.x,P.y,P.z+.7)-Eye;
    const auto Hides=[&](const FVector& Middle,const FVector& Size,const FQuat& Turn,double Slack) {
        return bFoot && Size.GetAbsMin()<Size.GetMax() && (Middle-Eye).Size()<Far+Size.Size() && Hits(Turn.UnrotateVector(Eye-Middle),Turn.UnrotateVector(Belly),Size*(Slack>0.?1.04:.94),false,0.,.97);
    };
    // His toys: stones, crates, bales, balls. A row of stones between him and the lens goes away like glass.
    const auto Near=[&](double X,double Y2,double Reach) { return FMath::Abs(X-Eye.X)+FMath::Abs(Y2-Eye.Y)<Reach; };
    if(V.Toys.Num()<int(Game.props.size())) V.Toys.SetNum(int(Game.props.size()));
    for(int i=0;i<V.Toys.Num() && i<ToySlot.Num() && i<int(Game.props.size());i++) {
        auto& T=V.Toys[i];
        const island::Prop& Thing=Game.props[size_t(i)];
        const bool bMay=bOwn && !Thing.gone && Near(Thing.x,Thing.y,45.);
        if(!T.bGone && !bMay) continue;
        auto* Row=ToyMesh[int(Thing.kind)];
        if(!Row || !Row->GetStaticMesh()) continue;
        const FTransform Now=ToyPlace(Thing);
        bool bHide=false;
        if(bMay) {
            const FBox Box=Row->GetStaticMesh()->GetBoundingBox();
            const FVector Size=Box.GetExtent()*Now.GetScale3D().GetAbs()*.01;
            const bool bBall=Thing.kind==Toy::Ball || Thing.kind==Toy::Football || Thing.kind==Toy::Wrecker;
            const double Broad=Size.X+Size.Y+Size.Z-Size.GetMax()-Size.GetMin();
            const FVector Mid=Now.TransformPosition(Box.GetCenter())*.01;
            if(Caught(Mid,Size,Now.GetRotation(),Size.Size(),bBall,Broad>.34,T.bGone?.25:0.) || (Size.GetMax()>.6 && Broad>.34 && Hides(Mid,Size,Now.GetRotation(),T.bGone?.25:0.))) T.Wait=.3; else if(T.bGone) T.Wait-=Dt;
            bHide=T.Wait>0.;
        }
        if(bHide==T.bGone) continue;
        T.bGone=bHide; if(!bHide) T.Wait=0.;
        VeilOne(Row,ToySlot[i],T.Slot,Now,bHide);
    }
    // What he built that stands fast. Not the piece he is on, and a ring that he goes round never.
    using build::Part;
    const auto& Built=Game.toybox.pieces;
    for(int n=0;n<V.Pieces.Num() && n<Making.Place.Num() && n<int(Built.size());n++) {
        const build::Piece& P2=Built[size_t(n)];
        const int k=Making.Place[n].X, Seat=Making.Place[n].Y;
        if(k<0) continue;
        auto& T=V.Pieces[n];
        const bool bMay=bOwn && P2.out<.5 && Game.toybox.round.piece!=n && !Game.framing.hold && Near(P2.x,P2.y,60.);
        if(!T.bGone && !bMay) continue;
        auto* Row=Making.Row[k];
        if(!Row || !Row->GetStaticMesh() || !Making.Shown[k].IsValidIndex(Seat)) continue;
        bool bHide=false;
        if(bMay) {
            const FQuat Turn(FVector::UpVector,P2.yaw);
            const FVector Foot(P2.x,P2.y,P2.z), Size=Row->GetStaticMesh()->GetBoundingBox().GetExtent()*.01, Mine=Turn.UnrotateVector(FVector(P.x,P.y,P.z)-Foot);
            const double Tall2=Row->GetStaticMesh()->GetBoundingBox().Max.Z*.01, Slack=T.bGone?.25:0.;
            const auto Box=[&](double U,double V2,double Rise,double Hu,double Hv,double Hz,bool bBefore) { const FVector Half2(Hu,Hv,Hz),Mid=Foot+Turn.RotateVector(FVector(U,V2,Rise)); return Caught(Mid,Half2,Turn,Half2.Size(),false,bBefore,Slack) || (bBefore && Hz>.6 && Hides(Mid,Half2,Turn,Slack)); };
            const bool bMine=FMath::Abs(Mine.X)<Size.X+.8 && FMath::Abs(Mine.Y)<Size.Y+.8 && Mine.Z>-1. && Mine.Z<Tall2+FMath::Abs(P2.rise)+2.5;
            bool bHit=false;
            if(P2.part==Part::Loop) {
                for(int a=0;a<16 && !bHit;a++) {
                    double U=0.,V2=0.,Rise=0.; build::Builder::LoopAt((a+.5)*PI/8.,U,V2,Rise);
                    const FQuat Lean=Turn*FQuat(FRotator(FMath::RadiansToDegrees((a+.5)*PI/8.),0.,0.));
                    const FVector Half2(1.6,build::LoopHalf+.2,.2);
                    bHit=Caught(Foot+Turn.RotateVector(FVector(U,V2,Rise)),Half2,Lean,Half2.Size(),false,false,Slack);
                }
            } else if(P2.part==Part::Arch) {
                bHit=Box(0.,build::ArchHalf,Tall2*.5,.35,.35,Tall2*.5,false) || Box(0.,-build::ArchHalf,Tall2*.5,.35,.35,Tall2*.5,false) || Box(0.,0.,Tall2-.6,.35,build::ArchHalf,.6,false);
            } else if(!bMine) {
                const bool bRamp=P2.part==Part::Ramp || P2.part==Part::High;
                // A ramp is a wedge: the half of its height is what stands in the way.
                if(bRamp) bHit=Box(0.,0.,Tall2*.35,Size.X,Size.Y,Tall2*.35,true);
                else bHit=Box(0.,0.,Tall2*.5+P2.rise*.5,Size.X,Size.Y,Tall2*.5,false);
            }
            if(bHit) T.Wait=.3; else if(T.bGone) T.Wait-=Dt;
            bHide=T.Wait>0.;
        }
        if(bHide==T.bGone) continue;
        T.bGone=bHide; if(!bHide) T.Wait=0.;
        const FTransform Now=PiecePlace(P2,k==int(Part::Count));
        VeilOne(Row,Seat,T.Slot,Now,bHide);
        Making.Shown[k][Seat]=bHide?Away:Now;
    }
}

// To glass and back. The paint it wears stays his: it is kept in `Sheltered`, or the clean-up would throw it away meanwhile,
// and it is put back on the very same places.
void AIslandPilot::Glaze(FShroud::FBody& B,bool bGlass)
{
    if(B.bHidden==bGlass) return;
    B.bHidden=bGlass;
    if(!bGlass) {
        B.Rule=sight::Hiding(); B.Within=0.;
        if(B.bAway) { B.bAway=false; for(UStaticMeshComponent* Part:B.Parts) if(Part) Part->SetRenderInMainPass(true); }
        for(int i=0;i<B.Parts.Num();i++) if(B.Parts[i] && B.Wore.IsValidIndex(i)) {
            const auto& Wore=B.Wore[i];
            // Nanite comes back together with the last pane, not before and not after. The engine looks at all materials of a part each time one is set,
            // and glass is not for Nanite; and whatever it asks of the card at the last one it waits for. Allowed only afterwards, it waited for a way of
            // drawing that nobody needs, and the first time a body that had been glass was not there at all for a while (a train he had just got into).
            const bool bNanite=B.Coarse.IsValidIndex(i) && B.Coarse[i];
            int Last=-1; for(int m=0;m<B.Parts[i]->GetNumMaterials();m++) if(B.Parts[i]->GetMaterial(m)==RideGlass) Last=m;
            if(bNanite && Last<0) B.Parts[i]->bDisallowNanite=false;
            for(int m=0;m<=Last;m++) if(B.Parts[i]->GetMaterial(m)==RideGlass) {
                if(bNanite && m==Last) B.Parts[i]->bDisallowNanite=false;
                B.Parts[i]->SetMaterial(m,Wore.IsValidIndex(m)?Wore[m]:nullptr);
            }
            if(bNanite) B.Parts[i]->MarkRenderStateDirty();
        }
        B.Wore.Reset(); B.Coarse.Reset();
        return;
    }
    if(!RideGlass) {
        auto* Pane=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Island/Mods/M_ModGlass.M_ModGlass"));
        if(!Pane) { B.bHidden=false; return; }
        RideGlass=UMaterialInstanceDynamic::Create(Pane,this);
        RideGlass->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.42f,.62f,.74f));
        RideGlass->SetScalarParameterValue(TEXT("Opacity"),.1f);
    }
    B.Wore.Reset(); B.Coarse.Reset();
    for(UStaticMeshComponent* Part:B.Parts) {
        auto& Wore=B.Wore.AddDefaulted_GetRef();
        // Nanite draws nothing that is see-through: in the packaged game such a part would turn grey instead of into glass.
        const bool bNanite=!Part->bDisallowNanite && Part->GetStaticMesh() && Part->GetStaticMesh()->HasValidNaniteData();
        B.Coarse.Add(bNanite);
        if(bNanite) { Part->bDisallowNanite=true; Part->MarkRenderStateDirty(); }
        for(int m=0;m<Part->GetNumMaterials();m++) {
            UMaterialInterface* Own=Part->OverrideMaterials.IsValidIndex(m)?Part->OverrideMaterials[m].Get():nullptr;       // none: what the mesh itself has
            Wore.Add(Own);
            if(Own) Sheltered.AddUnique(Own);
            Part->SetMaterial(m,RideGlass);
        }
    }
}

// The garage and the dressing room have a camera of their own, and nobody looks through anything there: whatever is of glass at
// that moment is itself again.
void AIslandPilot::LiftVeil()
{
    for(auto& [Root,B]:Shroud.Bodies) if(B.bHidden) Glaze(B,false);
}
