// Whoever rides along has something to do, and whoever drives too: the water cannon of a fire engine that points where he looks, and in every
// other ride what he throws out of the window (IslandMaat.h). Here is what is seen and heard of it, and which keys it has.
#include "IslandGame.h"
#include "IslandBlokShow.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;
using MaatPoint=Helper::Point;
using MaatToy=Helper::Toy;

// F in a ride. Whoever rides along has his hands free, so for him it is also W, the left mouse button or the trigger: what makes a car go.
void AIslandPilot::MaatPress(Control& C,bool bHeld,double Dt)
{
    auto& M=MaatShown;
    M.bWorks=false;
    const bool bAlong=OwnSeat.rides, bRides=Game.active!=Foot || bAlong;
    if(!bRides || Game.toybox.open || Contest.stage==Contest::Grid || LaunchCam>=0. || bPhoto) { MaatAsk={}; return; }
    const Model& Type=ModelAt(bAlong?OwnSeat.mate.model:Game.model[Game.active]);
    if(!bAlong && !FCStringAnsi::Strcmp(Type.id,blok::Rit::Robot)) { C.blok.doe|=bHeld; MaatAsk={}; return; }      // the block robot has hands of its own
    if(bAlong) { bHeld|=C.go>.3; }
    // From where his picture is taken to what he looks at, and then from the nozzle or his window to there.
    const FVector Eye=Camera->GetComponentLocation()*.01; const FRotator Way=Camera->GetComponentRotation();
    const bool bInside=OwnSeat.in>.5;
    const double Out=bInside?1.6:FMath::Max(2.,FVector::Dist2D(Eye,FVector(OwnSeat.Now(Game).x,OwnSeat.Now(Game).y,Eye.Z))+Type.length*.5+1.);
    // Seen from behind he looks down on his roof: there he points a good step further and higher.
    const MaatPoint Goal=Helper::Target(Game,{Eye.X,Eye.Y,Eye.Z},FMath::DegreesToRadians(Way.Yaw),FMath::DegreesToRadians(Way.Pitch)+(bInside?0.:.15),Out,Out+52.);
    M.Goal=FVector(Goal.x,Goal.y,Goal.z);
    const FSeatRide Now=SeatNow();
    double Yaw=FMath::DegreesToRadians(Way.Yaw), Pitch=0.;
    if(Now.Root) {
        const auto N=Helper::Nozzle(Type);
        const FVector From=Now.Root->GetComponentTransform().TransformPosition(FVector(N.x,N.y,N.z)*100.)*.01;
        Helper::Toward({From.X,From.Y,From.Z},Goal,Yaw,Pitch);
    }
    if(bAlong) {
        MaatAsk=Game.helper.Press(C,Yaw,Pitch,Dt);
        if(bHeld) MaatAsk.bits=uint8(MaatAsk.bits|Helper::Work);
        if(C.horn) SeatHorn();
        C.horn=C.jump=false; C.go=C.brake=C.steer=0.;           // they are his friend's now
    } else MaatAsk={uint8(bHeld?Helper::Work:0),Yaw,Pitch};
    M.bWorks=bHeld && !Game.Submerged() && !(bAlong && OwnSeat.mate.airborne && Helper::ToyOf(Type)==MaatToy::Jet);
    if(!M.bWorks || !Now.Root) return;
    if(Helper::ToyOf(Type)==MaatToy::Jet) return;                // the water starts when the ride has its place: MaatShow
    // His arm out of the window at his own side, in front of the mirror.
    const auto Eyes=OwnSeat.eyes; const double Side=Eyes.y<0.?-1.:1.;
    const FVector Hand=Now.Root->GetComponentTransform().TransformPosition(FVector(Eyes.x+.35,Side*FMath::Max(FMath::Abs(Eyes.y)+.25,Type.width*.5+.12),Eyes.z+.02)*100.)*.01;
    const FVector Goes=Now.Root->GetForwardVector()*Now.Speed;
    if(Game.helper.Throw(Game,{Hand.X,Hand.Y,Hand.Z},Goal,Goes.X*.85,Goes.Y*.85,0.)) { M.Swing=1.; Sounds.Play(ESound::whoosh,.38,.35*Side,1.35+.1*(Game.helper.thrown%3)); }
}

void AIslandPilot::MaatWater(int Who,int Which,const FTransform& Ride,const FVector& Speed,double Yaw,double Pitch)
{
    const Model& Type=ModelAt(Which);
    if(Helper::ToyOf(Type)!=MaatToy::Jet) return;
    const auto N=Helper::Nozzle(Type);
    const FVector From=Ride.TransformPosition(FVector(N.x,N.y,N.z)*100.)*.01;
    Game.helper.Aim(Who,{From.X,From.Y,From.Z},Yaw,Pitch,Speed.X,Speed.Y);
}

// After all the rides have their places.
void AIslandPilot::MaatShow(double Dt)
{
    using S=ESound; using Mask=EIslandMask;
    auto& M=MaatShown; auto& Fx=Effects;
    const FSeatRide Now=SeatNow();
    M.Swing=FMath::Max(0.,M.Swing-Dt*3.);
    const bool bCannon=Now.Root && Now.Slot>=0 && Helper::ToyOf(ModelAt(Now.Model))==MaatToy::Jet;
    if(bCannon && M.bWorks) MaatWater(-1,Now.Model,Now.Root->GetComponentTransform(),Now.Root->GetForwardVector()*Now.Speed,MaatAsk.yaw,MaatAsk.pitch);
    Game.helper.Step(Game,Dt);

    // ---- The cannon itself, on the roof of the ride he is in: whoever works it, it turns.
    if(bCannon && (!M.Foot.IsValid() || M.On!=Now.Slot*1000+Now.Model)) {
        for(auto& Each:M.Parts) if(auto* Part=Each.Get()) Part->DestroyComponent();
        for(auto* Each:{M.Barrel.Get(),M.Foot.Get()}) if(Each) Each->DestroyComponent();
        M.Parts.Reset(); M.On=Now.Slot*1000+Now.Model;
        auto* Stem=NewObject<USceneComponent>(this);
        const auto N=Helper::Nozzle(ModelAt(Now.Model));
        Stem->SetupAttachment(Now.Root); Stem->SetMobility(EComponentMobility::Movable); Stem->SetRelativeLocation(FVector(N.x,N.y,N.z-.10)*100.); Stem->RegisterComponent();
        auto* Barrel=NewObject<USceneComponent>(this);
        Barrel->SetupAttachment(Stem); Barrel->SetMobility(EComponentMobility::Movable); Barrel->SetRelativeLocation(FVector(0.,0.,10.)); Barrel->RegisterComponent();
        M.Foot=Stem; M.Barrel=Barrel;
        auto* Tube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
        const auto Piece=[&](USceneComponent* To,FLinearColor Tint,double Rough,const FVector& At,const FVector& Size,const FRotator& Lie) {
            auto* C=SeatPiece(To,Tube,FTransform(Lie,At,Size));
            if(!C) return;
            C->SetHiddenInGame(false);
            if(auto* Lacquer=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Island/M_Paint.M_Paint"))) {
                auto* Coat=UMaterialInstanceDynamic::Create(Lacquer,this);
                Coat->SetVectorParameterValue(TEXT("Tint"),Tint); Coat->SetScalarParameterValue(TEXT("Roughness"),float(Rough));
                C->SetMaterial(0,Coat);
            }
            M.Parts.Add(C);
        };
        const FLinearColor Steel(.42f,.44f,.47f), Red(.55f,.02f,.015f), Brass(.72f,.45f,.12f);
        Piece(Stem,Steel,.35,FVector(0.,0.,-17.),FVector(.26,.26,.30),FRotator::ZeroRotator);
        Piece(Stem,Red,.3,FVector(0.,0.,0.),FVector(.20,.20,.10),FRotator::ZeroRotator);
        Piece(Barrel,Red,.3,FVector(16.,0.,0.),FVector(.13,.13,.52),FRotator(90.,0.,0.));
        Piece(Barrel,Brass,.25,FVector(50.,0.,0.),FVector(.10,.10,.22),FRotator(90.,0.,0.));
        Piece(Barrel,Brass,.25,FVector(62.,0.,0.),FVector(.15,.15,.05),FRotator(90.,0.,0.));
        M.Yaw=M.Lift=0.;
    } else if(!bCannon && M.Foot.IsValid()) {
        for(auto& Each:M.Parts) if(auto* Part=Each.Get()) Part->DestroyComponent();
        if(auto* Barrel=M.Barrel.Get()) Barrel->DestroyComponent();
        M.Foot->DestroyComponent(); M.Parts.Reset(); M.Foot=nullptr; M.Barrel=nullptr; M.On=-1;
    }
    const auto Any=[&](double A,double B) { return double(Fx.Random.FRandRange(float(A),float(B))); };
    const FLinearColor Water(.78f,.94f,1.f,.77f);
    double Loud=0.;
    const FVector Eye=Camera->GetComponentLocation()*.01;
    for(int i=0;i<int(Game.helper.jets.size());i++) {
        const auto& J=Game.helper.jets[size_t(i)];
        const FVector From(J.from.x,J.from.y,J.from.z), Goes(J.go.x,J.go.y,J.go.z), To(J.to.x,J.to.y,J.to.z);
        const bool bMine=bCannon && M.Foot.IsValid() && FVector::DistSquared(From*100.,M.Foot->GetComponentLocation())<FMath::Square(80.);
        if(bMine && J.on) { M.Yaw=J.yaw; M.Lift=J.lift; M.Awake=2.; }
        if(!J.on || Dt<=0.) continue;
        const double Off=FMath::Min(FVector::Dist(From,Eye),FVector::Dist(To,Eye));
        if(Off>260.) continue;
        Loud=FMath::Max(Loud,FMath::Clamp(1.2-Off/70.,0.,1.));
        const FVector Mouth=From+Goes.GetSafeNormal()*.7;
        // A rope of water (IslandEffects.cpp), and round it loose drops: every few inches one, wherever the picture falls, for they all left at another moment.
        if(Fx.Ropes.Num()<12) Fx.Ropes.Add({Mouth,Goes,Helper::Falls,FMath::Max(.08,J.flight-.02)});
        const int Count=FMath::Clamp(FMath::CeilToInt(Dt*150.),1,6);
        for(int k=0;k<Count;k++) {
            const double Late=Dt*(k+Any(0.,1.))/Count;
            const FVector Flow=Goes+FVector(Any(-.55,.55),Any(-.55,.55),Any(-.45,.45));
            const FVector At=Mouth+Flow*Late-FVector(0.,0.,.5*Helper::Falls*Late*Late);
            const double Life=FMath::Max(.08,J.flight-.02);
            Fx.Emit(At,Flow-FVector(0.,0.,Helper::Falls*Late),Water,k%3?Mask::Drop:Mask::Spray,Life,k%3?Any(.018,.05):.17,k%3?0.:.75/FMath::Max(.5,Life),Helper::Falls);
        }
        // Where it comes down it splashes, more on something that notices.
        for(int k=0;k<(J.wets?3:2);k++) Fx.Emit(To+FVector(Any(-.3,.3),Any(-.3,.3),.1),FVector(Any(-2.6,2.6),Any(-2.6,2.6),Any(1.4,J.wets?5.:3.6)),Water,k?Mask::Drop:Mask::Foam,Any(.3,.6),k?Any(.03,.07):.22,k?0.:1.2,11.);
        if(Fx.Random.FRand()<Dt*14.) Fx.Emit(To,FVector(Any(-1.,1.),Any(-1.,1.),Any(.8,2.)),FLinearColor(.93f,.97f,1.f,.30f),Mask::Smoke,Any(.6,1.1),.4,2.,-.1,Any(-1.,1.));
    }
    M.Loud+=(Loud-M.Loud)*FMath::Min(1.,Dt*(Loud>M.Loud?18.:7.));
    // Nobody works it: it lies down along the roof again.
    if(auto* Stem=M.Foot.Get()) if(auto* Barrel=M.Barrel.Get()) {
        M.Awake=FMath::Max(0.,M.Awake-Dt);
        const double Own=FMath::DegreesToRadians(Now.Root->GetComponentRotation().Yaw), Turn=M.Awake>0.?FMath::FindDeltaAngleRadians(Own,M.Yaw):0., Up=M.Awake>0.?M.Lift:.06;
        const double Part=FMath::Min(1.,Dt*(M.Awake>0.?20.:3.));
        M.Shown.X+=FMath::FindDeltaAngleRadians(M.Shown.X,Turn)*Part; M.Shown.Y+=(Up-M.Shown.Y)*Part;
        Stem->SetRelativeRotation(FRotator(0.,FMath::RadiansToDegrees(M.Shown.X),0.));
        const double Shakes=M.Awake>1.95?.35*FMath::Sin(GetWorld()->GetTimeSeconds()*71.):0.;
        Barrel->SetRelativeRotation(FRotator(FMath::RadiansToDegrees(M.Shown.Y)+Shakes,0.,0.));
    }
    // Somebody sprayed him: he laughs, and it runs down his glass (SeatDress).
    if(Game.helper.soaked>.5 && M.Soaked<=.5) { Cast2.Cheer=FMath::Max(Cast2.Cheer,.8); Sounds.Play(S::splash_big,.22,0.,1.5); }
    M.Soaked=Game.helper.soaked;
}
