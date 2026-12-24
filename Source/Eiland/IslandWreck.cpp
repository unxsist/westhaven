#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Paths.h"
#include "IslandSolid.h"

using namespace island;

// Draws what IslandCrash did this step: things that fell over, debris, cars on their
// roof, damage on his own ride, and people who hop aside and cheer.
namespace
{
const FTransform Nowhere(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.001));
FRotator Attitude(const Pose& V)
{
    return FRotator(FMath::RadiansToDegrees(V.pitch),FMath::RadiansToDegrees(V.yaw),FMath::RadiansToDegrees(V.bank));
}
void ShowAll(USceneComponent* Obj,bool bShow) { if(Obj && Obj->IsVisible()!=bShow) Obj->SetVisibility(bShow,true); }
}

int AIslandPilot::Breakable(UInstancedStaticMeshComponent* Mesh,int32 Instance,Brittle Kind,int Wall,int LampPost,int With)
{
    FTransform Home;
    if(!Mesh || !Mesh->GetStaticMesh() || !Mesh->GetInstanceTransform(Instance,Home,false)) return With;
    const FBox Box=Mesh->GetStaticMesh()->GetBoundingBox().TransformBy(Home);
    const FVector Low=Box.Min*.01,High=Box.Max*.01,Middle=(Low+High)*.5,Half=(High-Low)*.5;
    auto& G=Game.crash;
    int Id=With;
    const bool Pole=Kind==Brittle::Lamp || Kind==Brittle::Flag || Kind==Brittle::Parasol || Kind==Brittle::Tree || Kind==Brittle::Oak;
    if(!Wreck.First.IsValidIndex(Id)) {
        // Poles stand on their own foot, whatever hangs off them higher up.
        const FVector Foot=Pole?Home.GetLocation()*.01:Middle;
        const double Reach=Pole?.3:1.e9;
        const double Thick=Kind==Brittle::Tree || Kind==Brittle::Oak?.55:FMath::Clamp(FMath::Min(Half.X,Half.Y),.07,.6);
        Id=G.AddFrail(Kind,Foot.X,Foot.Y,Low.Z,High.Z-Low.Z,Thick,FMath::Min(Half.X,Reach),FMath::Min(Half.Y,Reach),Wall);
        Wreck.First.SetNum(Id+1);
        Wreck.First[Id]=-1;
        Wreck.LampOf.SetNum(Id+1);
        Wreck.LampOf[Id]=-1;
    } else {
        // It grows with every part that joins. Only what reaches the ground widens its foot.
        const Frail F=G.frails[Id];
        double X0=F.x-F.halfX,X1=F.x+F.halfX,Y0=F.y-F.halfY,Y1=F.y+F.halfY;
        const double Foot=FMath::Min(F.z,Low.Z),Head=FMath::Max(F.z+F.high,High.Z);
        if(!Pole && Low.Z<F.z-.9) { X0=Low.X; X1=High.X; Y0=Low.Y; Y1=High.Y; }
        else if(!Pole && Low.Z<F.z+.9) {
            X0=FMath::Min(X0,Low.X); X1=FMath::Max(X1,High.X); Y0=FMath::Min(Y0,Low.Y); Y1=FMath::Max(Y1,High.Y);
        }
        G.Reshape(Id,(X0+X1)*.5,(Y0+Y1)*.5,Foot,Head-Foot,(X1-X0)*.5,(Y1-Y0)*.5);
        if(Wall>=0) G.frails[Id].wall=Wall;
    }
    // He bumps into the trunk of a tree: how thick that is comes from its model, and it may stand beside its foot.
    if(Kind==Brittle::Tree || Kind==Brittle::Oak) {
        const std::string Name(TCHAR_TO_ANSI(*FPaths::GetBaseFilename(Mesh->GetStaticMesh()->GetOutermost()->GetName())));
        double X=0.,Y=0.; const double Trunk=TrunkOf(Name,X,Y);
        if(Trunk>0.) { const FVector To=Home.TransformVector(FVector(X,Y,0.)); G.Core(Id,Trunk*Home.GetScale3D().X,To.X,To.Y); }
        // A giant has walls as it is drawn (IslandSolids.inl). Its post stands in the wood, not in the middle of what is hollow.
        else if(GiantTree(Name)) { const Cut& In=CutsOf(Name)->front(); const FVector To=Home.TransformVector(FVector(In.x,In.y,0.)); G.Core(Id,.05,To.X,To.Y); }
    }
    if(LampPost>=0) Wreck.LampOf[Id]=LampPost;
    FIslandWreck::FPiece Part;
    Part.Mesh=Mesh; Part.Instance=Instance; Part.Home=Home; Part.Next=Wreck.First[Id];
    Wreck.First[Id]=Wreck.Pieces.Add(Part);
    return Id;
}

// What the simulation needs to know before a step: where he looks, and the scripted cars.
void AIslandPilot::StageCrash()
{
    auto& C=Game.crash;
    const FVector Eye=Camera->GetComponentLocation()*.01;
    C.roads=bAlone?nullptr:&Roads;
    C.eye={Eye.X,Eye.Y,Eye.Z,FMath::DegreesToRadians(Camera->GetComponentRotation().Yaw)};
    C.watched=true;
    if(Game.convoyTime<Wreck.LastConvoy) C.extras[0].gone=C.extras[1].gone=false;
    Wreck.LastConvoy=Game.convoyTime;
    const bool Sprint=Race.course==CrossingRun;
    if(!Sprint) C.extras[2].gone=false;
    for(int i=0;i<3;i++) {
        C.extras[i].on=i<2 || Sprint;
        if(C.extras[i].on) C.extras[i].p=i<2?JumpPartner(i,Game.convoyTime):Race.racers[0];
    }
    Wreck.bNews=true;
}

void AIslandPilot::AnimateWreck(double Dt)
{
    auto& W=Wreck;
    auto& C=Game.crash;
    const Pose& P=Game.Player();
    const double T=Game.time;
    const FVector Me=WorldPoint(P)*.01;
    const FVector Eye=Camera->GetComponentLocation()*.01;
    const bool Reset=T<W.OldTime || Game.sound==Cue::Reset;
    if(Reset) W.Clear();
    W.OldTime=T;
    W.Jolt*=FMath::Exp(-3.4*Dt);
    const auto Shake=[&](double X,double Y,double Z,double Power,double Reach) {
        W.Jolt=FMath::Max(W.Jolt,FMath::Min(1.8,Power/(1.+FMath::Square(FVector::Dist(FVector(X,Y,Z),Eye)/Reach))));
    };

    if(W.bNews) for(const Happening& E:C.events) {
        const FVector At(E.x,E.y,E.z),Way(E.nx,E.ny,.12);
        switch(E.type) {
        case Happening::Crunch:
            W.Shower(At,Way,FMath::Min(26.,6.+E.power*.8),int(FMath::Clamp(E.power*1.6,6.,46.)));
            for(int i=0;i<int(FMath::Clamp(E.power*.3,1.,8.));i++) {
                FIslandWreck::FPuff N;
                N.P=At; N.V=W.Around(0.,1.)*W.Pick(1.,4.)+Way*E.power*.2; N.Radius=.3; N.Grow=W.Pick(.8,1.7); N.Life=W.Pick(.5,1.1);
                N.Alpha=.26; N.Turn=W.Pick(0.,6.28); N.Tint=FLinearColor(.15f,.145f,.14f);
                W.Puff(N);
            }
            if(E.mine) Shake(E.x,E.y,E.z,FMath::Clamp((E.power-5.)/24.,0.,.85),40.);
            if(E.power>12.) Scare(FVector2D(At),14.);
            break;
        case Happening::Wall:
            W.Shower(At,FVector(-E.nx,-E.ny,.3),FMath::Min(24.,5.+E.power*.7),int(FMath::Clamp(E.power*1.8,5.,50.)));
            Shake(E.x,E.y,E.z,FMath::Clamp((E.power-4.)/24.,0.,.85),40.);
            break;
        case Happening::Scrape:
            W.Shower(At,FVector(-E.nx,-E.ny,.16),FMath::Min(20.,E.power*.6),E.mine?4:3);
            break;
        case Happening::Break: {
            if(!W.First.IsValidIndex(E.id)) break;
            W.Fallen.AddUnique(E.id);
            const Brittle Kind=C.frails[E.id].kind;
            const bool Leafy=Kind==Brittle::Tree || Kind==Brittle::Oak || Kind==Brittle::Hay,Electric=Kind==Brittle::Lamp || Kind==Brittle::Signal;
            if(!Leafy && Kind!=Brittle::Parasol) W.Shower(At,Way,14.,Kind==Brittle::Stall || Kind==Brittle::Bench || Kind==Brittle::Glass?0:12);
            // In the snow a tree drops what lies on its branches, all at once.
            if((Kind==Brittle::Tree || Kind==Brittle::Oak) && FMath::Max(Game.weather.white,Snowfield(E.x,E.y,C.frails[E.id].z))>.4) for(double Up:{.35,.62,.85})
                Toon(EToon::Sneeuw,FVector(E.x,E.y,C.frails[E.id].z+C.frails[E.id].high*Up),FMath::Clamp(C.frails[E.id].high*.42*(1.2-Up),.8,4.),Way*1.5);
            if(Electric) {
                // The bulb goes out with a shower of its own.
                const FVector Bulb(E.x,E.y,C.frails[E.id].z+C.frails[E.id].high-.4);
                for(int i=0;i<26;i++) W.Spark(Bulb,W.Around(-.8,.7)*W.Pick(2.,9.),W.Pick(.4,1.1),.03,FLinearColor(.75f,.88f,1.f,1.f));
            }
            for(int i=0;i<7;i++) {
                FIslandWreck::FPuff N;
                N.P=At+W.Around()*.4; N.V=W.Around(0.,1.)*W.Pick(.6,3.)+Way*3.; N.Radius=.3; N.Grow=W.Pick(.9,1.9); N.Life=W.Pick(.5,1.2);
                N.Alpha=.36; N.Turn=W.Pick(0.,6.28); N.Tint=Leafy?FLinearColor(.06f,.085f,.035f):FLinearColor(.17f,.155f,.13f);
                W.Puff(N);
            }
            if(E.mine || FVector::Dist(At,Me)<9.) Shake(E.x,E.y,E.z,.16,30.);
            break;
        }
        case Happening::Blast:
            W.Explode(At,E.power,E.id==1);
            Shake(E.x,E.y,E.z,1.1+.5*E.power,55.);
            W.Hop=3.4;
            Scare(FVector2D(At),26.+22.*E.power);
            break;
        case Happening::Eject:
            StepBack(At,E.power);
            ViewYaw=P.yaw;     // whoever keeps the throttle down glides away from the wall, not into it
            break;
        case Happening::Splash:
            if(E.id<0) for(int i=0;i<34;i++) {
                FIslandWreck::FPuff N;
                N.P=At+W.Around(0.,0.)*W.Pick(0.,1.6); N.V=W.Around(0.,0.)*W.Pick(1.,5.)+FVector(0.,0.,W.Pick(3.,11.));
                N.Radius=W.Pick(.25,.5); N.Grow=W.Pick(.5,1.4); N.Life=W.Pick(.6,1.2); N.Drag=.4; N.Rise=-17.; N.Alpha=.75;
                N.Shape=i%2?EIslandMask::Spray:EIslandMask::Foam; N.Turn=W.Pick(0.,6.28); N.Tint=FLinearColor(.36f,.46f,.52f);
                W.Puff(N);
            }
            break;
        case Happening::Poof: W.Pop(At,E.mine?2.6:1.8); break;
        case Happening::Fresh:
            // Only when it stands where he cannot see it.
            if(const double Toward=FMath::Atan2(E.y-Me.Y,E.x-Me.X); Game.active==Foot && FMath::Abs(FMath::FindDeltaAngleRadians(ViewYaw,Toward))>.7) Chase.Wish(Toward,1.5);
            break;
        case Happening::Thump:
            if(FVector::Dist(At,Eye)<120.) for(int i=0;i<int(FMath::Clamp(E.power*.8,2.,9.));i++) {
                const FVector Out=W.Around(0.,0.);
                FIslandWreck::FPuff N;
                N.P=At+Out*.6+FVector(0.,0.,.25); N.V=Out*W.Pick(1.5,5.); N.Radius=.35; N.Grow=W.Pick(.8,1.7); N.Life=W.Pick(.5,1.);
                N.Alpha=.26; N.Turn=W.Pick(0.,6.28); N.Tint=FLinearColor(.17f,.15f,.12f);
                W.Puff(N);
            }
            break;
        default: break;
        }
    }

    // Scenery that is down. A stand-in falls while the real one is out of sight.
    const auto Place=[&](FIslandWreck::FPiece& Part,const Frail& F) {
        const FVector Middle=FVector(F.x,F.y,F.z+F.high*.5)*100.;
        const FQuat Q(F.q.x,F.q.y,F.q.z,F.q.w);
        const FTransform Now(Q*Part.Home.GetRotation(),Middle+FVector(F.dx,F.dy,F.dz)*100.+Q.RotateVector(Part.Home.GetLocation()-Middle),
                             Part.Home.GetScale3D());
        // A pole or a palm that comes down over the camera would only hide the road.
        const FVector Centre=Now.TransformPosition(Part.Mesh->GetStaticMesh()->GetBounds().Origin)*.01;
        const double Round=Part.Mesh->GetStaticMesh()->GetBounds().SphereRadius*Now.GetScale3D().GetAbsMax()*.01;
        // A crown or a parasol is as wide as it is high: that one goes sooner, and what is gone comes back a little later, so that nothing blinks.
        const bool Broad=F.kind==Brittle::Tree || F.kind==Brittle::Oak || F.kind==Brittle::Parasol, Out=!Part.bFresh && Part.Was.GetLocation().Z<-80000.;
        const double Margin=(Broad?.6:.35)*(Out?1.2:1.);
        const bool Blocks=FVector::Dist(Centre,Eye)<Round*(Out?.85:.75)+1.2 || FMath::PointDistToSegment(Centre,Eye,Me+FVector(0.,0.,1.))<Round*Margin+(Broad?.3:0.);
        const FTransform Show=Blocks && !bPhoto?Nowhere:Now;
        const bool Jumped=Part.bFresh || FVector::DistSquared(Show.GetLocation(),Part.Was.GetLocation())>250000.;
        Part.Twin->BatchUpdateInstancesTransforms(Part.Slot,TArray<FTransform>{Show},TArray<FTransform>{Jumped?Show:Part.Was},false,false,false);
        Part.Was=Show; Part.bFresh=false;
    };
    for(int k=W.Fallen.Num()-1;k>=0;k--) {
        const int Id=W.Fallen[k];
        const Frail& F=C.frails[Id];
        const int Post=W.LampOf[Id];
        if(!F.down) {
            for(int i=W.First[Id];i>=0;i=W.Pieces[i].Next) {
                auto& Part=W.Pieces[i];
                if(Part.Slot<0) continue;
                Part.Twin->UpdateInstanceTransform(Part.Slot,Nowhere,false,false,true);
                W.StandIns[Part.Mesh].Free.Add(Part.Slot);
                Part.Slot=-1;
                Part.Mesh->UpdateInstanceTransform(Part.Instance,Part.Home,false,false,true);
            }
            if(W.Dark.IsValidIndex(Post)) W.Dark[Post]=false;
            W.Fallen.RemoveAtSwap(k);
            continue;
        }
        if(Post>=0) {
            if(W.Dark.Num()<=Post) W.Dark.SetNumZeroed(Lanterns.Num());
            W.Dark[Post]=true;
        }
        // A tree comes out of the ground with its roots and a clump of earth (Tools/stad/boerderij.py): one piece more, that falls along with it.
        if(W.Clump && (F.kind==Brittle::Tree || F.kind==Brittle::Oak) && W.First[Id]>=0 && !W.Rooted.Contains(Id)) {
            W.Rooted.Add(Id);
            const FTransform Stem=W.Pieces[W.First[Id]].Home;
            FIslandWreck::FPiece Ball;
            Ball.Mesh=W.Clump; Ball.Home=FTransform(FRotator(0.,Id*67.,0.),Stem.GetLocation(),FVector(FMath::Clamp(F.high*.065,.35,1.05)));
            Ball.Instance=W.Clump->AddInstance(Ball.Home); Ball.Next=W.First[Id];
            W.First[Id]=W.Pieces.Add(Ball);
        }
        bool bNew=false;
        for(int i=W.First[Id];i>=0;i=W.Pieces[i].Next) {
            auto& Part=W.Pieces[i];
            if(Part.Slot<0) {
                bNew=true;
                auto& Stand=W.StandIns.FindOrAdd(Part.Mesh);
                if(!Stand.Mesh) {
                    auto* Twin=NewObject<UInstancedStaticMeshComponent>(this);
                    Twin->SetupAttachment(GetRootComponent());
                    Twin->SetMobility(EComponentMobility::Movable);
                    Twin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Twin->SetStaticMesh(Part.Mesh->GetStaticMesh());
                    Twin->SetHasPerInstancePrevTransforms(true);
                    for(int m=0;m<Part.Mesh->GetNumMaterials();m++) {
                        UMaterialInterface* Finish=Part.Mesh->GetMaterial(m);
                        // Lamp glass stops shining when it is broken.
                        if(auto* Glow=Cast<UMaterialInstanceDynamic>(Finish); Glow && Glow->Parent && (Glow->Parent->GetName()==TEXT("M_Light") || Glow->Parent->GetName()==TEXT("M_Bulb")))
                            if(auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Island/M_Paint.M_Paint"))) {
                                auto* Dull=UMaterialInstanceDynamic::Create(Paint,this);
                                Dull->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.16f,.17f,.18f));
                                Finish=Dull;
                            }
                        Twin->SetMaterial(m,Finish);
                    }
                    Twin->SetCastShadow(Part.Mesh->CastShadow);
                    Twin->RegisterComponent();
                    Stand.Mesh=Twin;
                }
                Part.Twin=Stand.Mesh;
                Part.bFresh=true;
                Part.Slot=Stand.Free.Num()?Stand.Free.Pop():Stand.Mesh->AddInstance(Part.Home);
                Part.Mesh->UpdateInstanceTransform(Part.Instance,Nowhere,false,false,true);
            }
        }
        if(!F.still || bNew || Dt==0. || FMath::Abs(F.x+F.dx-Eye.X)+FMath::Abs(F.y+F.dy-Eye.Y)<40.) for(int i=W.First[Id];i>=0;i=W.Pieces[i].Next) Place(W.Pieces[i],F);
    }

    // Debris. Each colour has its own group; what is not in use hides below the map.
    for(auto& H:W.Heaps) { H.Used=0; H.Now.Reset(); H.Before.Reset(); }
    const bool Trail=T>=W.NextTrail;
    if(Trail) W.NextTrail=T+.035;
    for(int Nth=0;Nth<Crash::MostBits;Nth++) {
        const Bit& B=C.bits[size_t(Nth)];
        const bool Newer=B.life>W.BitLife[Nth];
        W.BitLife[Nth]=B.life;
        if(B.life<=0.) continue;
        int Heap=W.Wheels;
        if(B.kind!=Scrap::Wheel || Heap<0) {
            FLinearColor Want=FLinearColor::FromSRGBColor(FColor((B.tint>>16)&255,(B.tint>>8)&255,B.tint&255));
            if(B.tint<0) {
                // A piece of that car, in its own paint.
                Want=FLinearColor(.3f,.31f,.33f);
                for(const FAuto& Car:Cars) if(Car.Driver==-1-B.tint) Want=Car.Colour;
            }
            double Least=1.e9;
            const int Of=B.kind==Scrap::Panel?1:B.kind==Scrap::Stone?2:0;
            for(int i=0;i<W.Heaps.Num();i++) {
                if(i==W.Wheels || W.Heaps[i].Of!=Of) continue;
                const FLinearColor D=W.Heaps[i].Tint-Want;
                const double Off=D.R*D.R+D.G*D.G+D.B*D.B;
                if(Off<Least) { Least=Off; Heap=i; }
            }
        }
        if(Heap<0) continue;
        auto& H=W.Heaps[Heap];
        const FVector At(B.x,B.y,B.z);
        // A door that tumbles past the lens would fill the picture: it dwindles on the way there.
        const double Near=(At-Camera->GetComponentLocation()*.01).Size()-FMath::Max(B.size[0],B.size[1])*.5;
        const double Fade=FMath::Min(1.,B.life*1.4)*FMath::Clamp((Near-1.6)/3.2,.001,1.);
        const FTransform Now(FQuat(B.q.x,B.q.y,B.q.z,B.q.w),At*100.,FVector(B.size[0],B.size[1],B.size[2])*Fade);
        H.Now.Add(Now); H.Before.Add(Newer?Now:W.BitWas[Nth]);
        W.BitWas[Nth]=Now;
        ++H.Used;
        if(B.hot>0. && Trail && Dt>0.) W.Smoulder(At,FMath::Min(1.,.64+B.hot*.3),.62,FVector(B.vx,B.vy,B.vz)*.25);
    }
    for(auto& H:W.Heaps) {
        while(H.Mesh->GetInstanceCount()<H.Used) H.Mesh->AddInstance(Nowhere);
        if(H.Used) H.Mesh->BatchUpdateInstancesTransforms(0,H.Now,H.Before,false,false,false);
        for(int i=H.Used;i<H.Shown;i++) H.Mesh->UpdateInstanceTransform(i,Nowhere,false,false,true);
        H.Shown=H.Used;
    }

    // Cars that are loose: traffic and parked rides already stand where the simulation put
    // them. Here come the scripted ones, and the flat roofs after a monster truck.
    for(auto* Obj:W.Flat) if(Obj) Obj->SetRelativeScale3D(FVector(1.));
    W.Flat.Reset();
    bool Out[3]{};
    for(const Loose& L:C.loose) {
        USceneComponent* Obj=nullptr;
        if(L.owner==Owner::Extra && L.id<3) {
            Obj=L.id<2?JumpCars[L.id].Root:SprintCar.Root;
            Out[L.id]=true;
            const Pose V=L.Shown();
            Obj->SetRelativeLocationAndRotation(WorldPoint(V),Attitude(V));
            ShowAll(Obj,true);
        } else if(L.owner==Owner::Driver) {
            for(const FAuto& Car:Cars) if(Car.Driver==L.id) Obj=Car.Root;
        } else if(L.owner==Owner::Ride && L.id>0 && L.id<VehicleCount) Obj=Rides[L.id];
        if(!Obj) continue;
        if(L.flat>.01) {
            Obj->SetRelativeScale3D(FVector(1.+.05*L.flat,1.+.1*L.flat,1.-.42*L.flat));
            W.Flat.Add(Obj);
        }
        if(L.smoke>0. && Trail && Dt>0. && FVector::Dist(FVector(L.x,L.y,L.z),Eye)<220.)
            W.Smoulder(FVector(L.x,L.y,L.z+L.halfH*.6)+FVector(FMath::Cos(L.yaw),FMath::Sin(L.yaw),0.)*L.halfL*.6,
                FMath::Min(.6,L.smoke*.1),.9,FVector::ZeroVector);
    }
    for(int i=0;i<3;i++) if(!Out[i]) {
        if(C.extras[i].gone) ShowAll(i<2?JumpCars[i].Root:SprintCar.Root,false);
        else if(i<2) ShowAll(JumpCars[i].Root,true);
    }
    // The ride that blew up stays away until the new one is there.
    if(C.lost>0 && Rides[C.lost]) Rides[C.lost]->SetRelativeLocation(FVector(0.,0.,-90000.));

    // Damage on his own ride: the paint turns sooty, then smoke, then flames.
    const double Wear=Game.active==Foot?0.:C.Wear();
    const int Slot=Game.active;
    if(W.SootSlot!=Slot || FMath::Abs(W.Soot-Wear)>.025 || (Wear==0. && W.Soot>0.)) {
        if(W.SootSlot!=Slot) if(FRig* Old=RigOf(W.SootSlot)) Old->Paint=-1;
        W.SootSlot=Slot;
        W.Soot=Wear;
        if(FRig* Rig=RigOf(Slot)) {
            const int Tint=Game.paint[Slot];
            const FLinearColor Clean=FLinearColor::FromSRGBColor(FColor((Tint>>16)&255,(Tint>>8)&255,Tint&255));
            const FLinearColor Sooty=FMath::Lerp(Clean,FLinearColor(.011f,.01f,.009f),float(FMath::Clamp(Wear*1.05-.12,0.,.86)));
            for(auto* Coat:Rig->Coat) if(Coat) Coat->SetVectorParameterValue(Rig->CoatParam,Sooty);
        }
    }
    if(Slot!=Foot && Wear>.2) {
        const Model& Type=Game.Ride();
        const bool Boat=Type.kind==Kind::Boat,Car=Type.kind==Kind::Car;
        const FTransform Frame=Rides[Slot]->GetComponentTransform();
        if(FRig* Rig=RigOf(Slot); Rig && Car && Wear>.45 && Rig->Axle[0]) {
            // A wheel that no longer runs true.
            const double Turn=double(Rig->Wheel.Rolled[0]),Loose1=(Wear-.45)*22.;
            Rig->Axle[0]->AddRelativeRotation(FRotator(0.,Loose1*FMath::Sin(Turn),Loose1*FMath::Cos(Turn)));
        }
        if(T>=W.NextSoot && Dt>0.) {
            W.NextSoot=T+.04;
            const double Size=FMath::Clamp(Type.length/4.6,.7,2.2);
            const FVector Nose=Frame.TransformPosition(FVector(Type.length*(Boat?-.4:.34),0.,Car?FMath::Max(.8,Type.wheel*2.):1.3)*100.)*.01;
            const FVector Along=FVector(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.)*P.speed;
            W.Smoulder(Nose+W.Around()*.25*Size,C.fuse>0.?1.:FMath::Clamp((Wear-.2)*1.05,0.,.95),Size*(.55+.6*Wear),Along);
        }
    }
    // About to go: a red light that blinks faster and faster.
    if(C.fuse>0. && C.fused>0 && Rides[C.fused]) {
        W.Clock+=Dt*(3.+9.*(1.-C.fuse/Crash::Fuse));
        if(FMath::Frac(W.Clock)<.5) {
            const Model& Type=Game.Ride(Vehicle(C.fused));
            const FVector At=Rides[C.fused]->GetComponentLocation()*.01+FVector(0.,0.,Type.kind==Kind::Car?1.2:1.9);
            const FVector Right=Camera->GetRightVector(),Top=Camera->GetUpVector();
            const double Size=.9*FMath::Max(3.4,Type.length*.62);
            const FLinearColor Red(1.f,.07f,.02f,.3f);
            W.Fire.Quad(At-Right*Size-Top*Size,At-Right*Size+Top*Size,At+Right*Size+Top*Size,At+Right*Size-Top*Size,Red,Red,EIslandMask::Halo);
        }
    } else W.Clock=0.;

    // Whoever stands around runs from a car that comes flying. Cheering after a bang is in AnimateFolk.
    W.Hop=FMath::Max(0.,W.Hop-Dt);
    if(Trail && Dt>0.) for(const Loose& L:C.loose) if(L.vx*L.vx+L.vy*L.vy>49.) Scare(FVector2D(L.x+L.vx*.4,L.y+L.vy*.4),6.5);
    // The one who waits for help steps back too.
    if(Callout.Person && Callout.Person->IsVisible() && Game.active!=Foot && FMath::Abs(P.speed)>4.) {
        const FVector At=Callout.Person->GetRelativeLocation()*.01,Off(At.X-P.x,At.Y-P.y,0.);
        const double Far=Off.Size(),Keep=Game.Ride().length*.5+1.6;
        if(Far<Keep && Far>.01 && FMath::Abs(At.Z-P.z)<3.)
            Callout.Person->SetRelativeLocation((At+Off/Far*(Keep-Far))*100.);
    }
    W.bNews=false;
}

// Finds a place to see his own bang from: far enough for all of it, with nothing in between.
void AIslandPilot::StepBack(const FVector& At,double Size)
{
    auto& W=Wreck;
    const double Want=19.*FMath::Sqrt(Size);
    const FVector From=At+FVector(0.,0.,1.5);
    double Best=-1.e9;
    for(double Off:{0.,.45,-.45,.95,-.95,1.5,-1.5,2.1,-2.1,3.1416}) {
        const double A=ViewYaw+PI+Off;
        const FVector Way=FVector(FMath::Cos(A),FMath::Sin(A),.3).GetSafeNormal();
        double Clear=0.;
        for(double D=1.;D<=Want+1.5;D+=1.) {
            const FVector Q=From+Way*D;
            if(Game.Obstructed(Q.X,Q.Y,Q.Z,.5) || Surface(Q.X,Q.Y)>Q.Z-.6) break;
            Clear=D;
        }
        const double Score=FMath::Min(Clear,Want)-FMath::Abs(Off)*2.;
        if(Score>Best) { Best=Score; W.ShowEye=From+Way*FMath::Max(5.,FMath::Min(Want,Clear-1.)); }
    }
    W.ShowAt=At;
    W.Show=2.2;
}

void AIslandPilot::WatchBang(double Dt)
{
    auto& W=Wreck;
    if(W.Show<=0.) return;
    W.Show-=Dt;
    if(Dt<=0. || Game.active!=Foot || !Game.airborne) W.Show=0.;
    const FVector Him=WorldPoint(Game.Player())*.01+FVector(0.,0.,1.);
    const double Age=2.2-W.Show;
    const FVector Aim=FMath::Lerp(W.ShowAt,Him,.3+.2*FMath::Min(1.,Age));
    const FVector Shake=FVector(FMath::Sin(Game.time*43.),FMath::Sin(Game.time*57.+1.),FMath::Sin(Game.time*51.+2.))*W.Jolt*.03;
    const FVector Eye=W.ShowEye+Shake;
    Camera->SetWorldLocationAndRotation(Eye*100.,(Aim-Eye).Rotation());
    Camera->SetFieldOfView(float(74.+6.*FMath::Min(1.,Age)));
    Camera->PostProcessSettings.MotionBlurAmount=.1f;
    if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager && Age<=Dt*1.5)
        PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    if(W.Show<=0.) {
        // And back behind him, in the same flowing move as after changing rides.
        Handover();
    }
}

// Loud and soft, near and far. The events are those of the step that was just drawn.
void AIslandPilot::CrashSounds()
{
    auto& C=Game.crash;
    using S=ESound;
    const FVector Eye=Camera->GetComponentLocation()*.01;
    const auto& W=Wreck;
    FRandomStream Luck(int32(Game.time*811.)+C.hits*5+C.blasts*31);
    // What keeps burning nearby.
    double Burning=0.;
    for(const auto& B:W.Blasts) if(!B.bWater)
        Burning=FMath::Max(Burning,(1.-B.Age/FMath::Max(1.,B.Burn))*FMath::Clamp(1.1-FVector::Dist(B.P,Eye)/90.,0.,1.));
    if(Game.active!=Foot && C.Wear()>.6) Burning=FMath::Max(Burning,(C.Wear()-.6)*1.6);
    Sounds.Hold(S::fire_burn,.55*Burning);
    if(Game.time==CrashStamp) return;
    CrashStamp=Game.time;
    int Crunches=0,Smalls=0,Knocks=0;
    for(const Happening& E:C.events) {
        const FVector Off(E.x-Eye.X,E.y-Eye.Y,E.z-Eye.Z);
        const double Far=Off.Size();
        const double Near=1./(1.+FMath::Square(Far/38.));
        const double Pan=FMath::Clamp((Off.Y*FMath::Cos(ViewYaw)-Off.X*FMath::Sin(ViewYaw))/FMath::Max(12.,Far),-.8,.8)*.7;
        const double Tune=Luck.FRandRange(.9f,1.12f);
        switch(E.type) {
        case Happening::Blast: {
            // A row of barrels together is hardly louder than one: small ears.
            int Together=0;
            for(const auto& B:W.Blasts) Together+=B.Age<.4;
            const double Loud=FMath::Clamp(.55+.35*E.power,.6,1.15)/FMath::Sqrt(double(FMath::Max(1,Together)));
            if(Far<170.) {
                const double Close=1./(1.+FMath::Square(Far/75.));
                // The flash first, then the bang: sound takes its time.
                Sounds.Play(E.id==1?S::boom_water:E.power>1.15?S::boom_big:S::boom_near,Loud*Close,Pan*.6,Tune,Far/340.);
                if(E.id!=1 && Sounds.Has(S::vuur_woesj)) Sounds.Play(S::vuur_woesj,.5*Loud*Close,Pan,Tune,Far/340.+.02);
                if(E.id!=1) Sounds.Play(S::debris_patter,.42*Close,Pan,Tune,Far/340.+.35);
            }
            if(Far>80.) Sounds.Play(S::boom_far,FMath::Clamp(1.1-Far/1500.,.12,.8)*FMath::Min(1.,(Far-60.)/70.),Pan,Tune,Far/340.);
            break;
        }
        case Happening::Crunch:
        case Happening::Wall:
            if(E.mine) SeatBang(E.power);                        // the pillow in his wheel (IslandSeatShow.cpp)
            if(++Crunches>3) break;
            Sounds.Play(E.power>18.?S::crunch_big:E.power>9.5?S::crunch_mid:S::crunch_small,
                FMath::Clamp(.2+E.power*.022,.24,.72)*(E.mine?1.:Near),Pan,Tune);
            if(E.power>13.) Sounds.Play(S::glass_smash,.3*(E.mine?1.:Near),Pan,Tune);
            if(E.mine && E.type==Happening::Crunch && E.power>8.) Sounds.Play(S::skid_hit,.26,Pan,Tune);
            break;
        case Happening::Tap: Sounds.Play(S::crunch_small,.22,Pan,Tune*1.15); break;
        case Happening::Scrape:
            if(Game.time>=NextScrape) { NextScrape=Game.time+.34; if(Sounds.Has(S::schraap)) Sounds.Linger(S::schraap,.3*(E.mine?1.:Near),.42,.85+.012*FMath::Min(30.,E.power)); else Sounds.Play(S::crunch_roll,.2*(E.mine?1.:Near),Pan,Tune); }
            break;
        case Happening::Break: {
            if(++Smalls>4) break;
            const Brittle Kind=E.id>=0 && E.id<int(C.frails.size())?C.frails[E.id].kind:Brittle::Sign;
            const bool Wooden=Kind==Brittle::Stall || Kind==Brittle::Bench || Kind==Brittle::Parasol;
            const bool Leafy=Kind==Brittle::Tree || Kind==Brittle::Oak || Kind==Brittle::Hay;
            // Hay and sand rustle softly, as soon as that sound is there (sounds-new.json).
            Sounds.Play(Kind==Brittle::Hay && Sounds.Has(S::straw_burst)?S::straw_burst:Leafy?S::palm_fall:Wooden?S::wood_smash:Kind==Brittle::Glass?S::glass_smash:
                Kind==Brittle::Scrapped || Kind==Brittle::Chimney?S::crunch_big:Kind==Brittle::Barrier?S::crunch_mid:S::post_clang,
                .5*FMath::Max(.25,Near),Pan,Tune);
            if(Kind==Brittle::Lamp || Kind==Brittle::Signal) Sounds.Play(S::glass_smash,.26*Near,Pan,Tune);
            break;
        }
        case Happening::Splash: if(E.id<0) Sounds.Play(S::splash_big,.5*Near,Pan,Tune); break;
        case Happening::Thump:
            if(++Smalls<4) Sounds.Play(S::landing_thud,FMath::Clamp(E.power*.04,.08,.4)*Near,Pan,Tune);
            break;
        case Happening::Scatter:
            // One splinter or bolt is not a whole window or a whole clang; and a dozen in a second is a patter, no more than nine.
            if(++Smalls<3 && Game.time>=NextScrap) {
                const bool bGlass=E.id==int(Scrap::Glass); const S Bit=bGlass?S::glas_tik:S::blik_tik; NextScrap=Game.time+Luck.FRandRange(.08f,.15f);
                if(Sounds.Has(Bit)) Sounds.Play(Bit,.34*Near,Pan,Luck.FRandRange(.86f,1.22f)); else Sounds.Play(bGlass?S::glass_smash:S::metal_clank,.12*Near,Pan,Luck.FRandRange(1.f,1.5f));
            }
            break;
        case Happening::Knock: {
            // Loose things: what they are made of, and how hard. Two at a time is a clatter, more is a racket.
            if(++Knocks>2) break;
            const double Hard=FMath::Clamp(.06+E.power*.028,.07,.36)*(E.mine?FMath::Max(.6,Near):Near);
            switch(E.id) {
            case 0: Sounds.Play(E.power>6.?S::crash_boxes:S::landing_thud,Hard*(E.power>6.?.9:.7),Pan,Tune*(E.power>6.?1.05:1.5)); break;
            case 1: Sounds.Play(Sounds.Or(S::ton,S::metal_clank),Hard,Pan,Tune*Luck.FRandRange(.85f,1.1f)); break;
            case 3: Sounds.Play(S::ball_kick,Hard*1.1,Pan,Tune); break;
            case 4: Sounds.Play(S::pins_strike,Hard*.8,Pan,Tune*1.1); break;
            case 5: Sounds.Play(S::crunch_mid,Hard,Pan,Tune*.7); break;
            default: Sounds.Play(S::landing_thud,Hard*.6,Pan,Tune*1.25); break;
            }
            break;
        }
        case Happening::Honk: Sounds.Play(E.power>1.5?S::horn_boat:S::horn_car,.26*FMath::Max(.3,Near),Pan,Tune); break;
        case Happening::Beep: Sounds.Play(S::warn_beep,.42,0.,.9+.5*E.power); break;
        case Happening::Poof: if(!E.mine) Sounds.Play(S::pop,.3*Near,Pan,.8*Tune); break;
        case Happening::Fresh: Sounds.Play(S::poof_new,.6,Pan); break;
        default: break;
        }
    }
}
