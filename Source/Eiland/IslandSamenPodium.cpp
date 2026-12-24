// After a race with friends: a stage with a step for everybody and a cup for each of them, at the same moment on every screen (the
// moment is worked out in IslandRace.cpp, Contest::Podium). First is highest, and nobody goes home without a cup. On the water the
// stage is a raft, and in the air it is a cloud.
#include "IslandSamenGame.h"
#include "IslandSamenBank.h"
#include "IslandPaint.h"
#include "IslandView.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "IslandHero.inl"

using namespace island;

namespace samenpodium
{
using IslandHero::EClip; using IslandHero::Clips;
struct FStep { double Aside, High; };
// Two of them stand side by side; with three the first is in the middle, and whoever comes after that stands beside it on the ground.
FStep StepOf(int Nth,int Many)
{
    if(Many<=2) return {Nth?.92:-.92,Nth?.62:.95};
    static constexpr FStep Three[]={{0.,1.05},{-1.75,.75},{1.75,.5}};
    if(Nth<3) return Three[Nth];
    return {(Nth%2?-1.:1.)*(3.2+1.05*((Nth-3)/2)),.12};
}
double CupAt(int Nth,int Many) { return .7+.55*(Many-1-Nth); }       // the last one gets his first
double Open(const Game& G,const FVector& From,const FVector& To) { const sight::Point A{From.X,From.Y,From.Z},B{To.X,To.Y,To.Z}; return FMath::Min(sight::Walls(G,A,B,.25),sight::Trains(G,A,B,.25)); }
double Pop(double Age) { const double U=FMath::Clamp(Age*3.2,0.,1.); return FMath::Sin(U*UE_DOUBLE_PI*.5)*(1.+.35*FMath::Sin(U*UE_DOUBLE_PI)); }
}
using namespace samenpodium;

// Where it stands, how high the floor is there, and which way they look: back along the track, with the arch of the finish behind them.
FTransform AIslandPilot::SamenStage() const
{
    const Loop& Line=Contest.Line(); const Loop::Point At=Line.At(9.);
    double High=At.z;
    if(Line.kind==Kind::Car) High=Game.Floor(At.x,At.y,FMath::Max(At.z,Surface(At.x,At.y))+1.);
    if(Line.kind==Kind::Boat) High=.55+.05*FMath::Sin(1.7*Contest.Podium());
    return FTransform(FRotator(0.,FMath::RadiansToDegrees(At.yaw),0.),FVector(At.x,At.y,High));
}

// On which step somebody stands: the number of a friend, or his own. False: he is not on the stage.
bool AIslandPilot::SamenOnStage(int Who,FTransform& Place,int& Nth,int& Many) const
{
    if(!Samen || Contest.Podium()<0.) return false;
    Nth=-1; Many=0;
    for(const int Each:Contest.Order()) {
        const int Is=Each<0?Samen->Link.slot:Contest.racers[size_t(Each)].guest;
        if(Each>=0 && (Is<0 || Is>=samen::Most || Contest.racers[size_t(Each)].finish<0. || !Samen->Buddies[Is].bHere)) continue;
        if(Is==Who) Nth=Many;
        Many++;
    }
    if(Nth<0) return false;
    const FStep Step=StepOf(Nth,Many); const FTransform Deck=SamenStage();
    // A little hop when he gets his cup.
    const double Age=Contest.Podium()-CupAt(Nth,Many), Hop=Age>0. && Age<.5?.28*FMath::Sin(Age*2.*UE_DOUBLE_PI):0.;
    const FVector Foot=Deck.TransformPositionNoScale(FVector(0.,Step.Aside,Step.High+Hop));
    Place=FTransform(FRotator(0.,-90.,0.))*FTransform(Deck.GetRotation(),Foot*100.);
    return true;
}

// He himself on it. A friend: SamenShow.
bool AIslandPilot::SamenCheers(double Dt)
{
    FTransform Place; int Nth=0,Many=0;
    if(!Samen || !SamenOnStage(Samen->Link.slot,Place,Nth,Many)) return false;
    auto& C=Cast2; C.Time+=Dt; Place.SetScale3D(FVector(HeroTall));
    SamenCheer(C.Hero,Nth,Many,Place,Dt);
    Stand(C.Hero,Place,true); C.bAway=false;
    return true;
}
void AIslandPilot::SamenCheer(FPuppet& One,int Nth,int Many,const FTransform& Place,double Dt,int Friend)
{
    // He claps for the others until it is his turn; from then on his arms are up.
    const double T=Contest.Podium(), Mine=T-CupAt(Nth,Many);
    const EClip Which=Mine>=-.12?EClip::Cheer:EClip::Clap;
    const double Frame=(Mine>=-.12?Mine+.12:T+Nth*.21)*30.;
    Perform(One,&Clips[int(Which)],Frame,Dt,.14);
    // Each from his own bones: a friend who plays from those of the hero does what the hero does, and the hero what he does.
    if(Friend<0) { Enliven(One,int(Which),Frame,-1.,Dt,.14,Place,false); return; }
    FMateDoes Does; Does.Clip=int(Which); Does.Frame=Frame; Does.Fade=.14; Does.bGround=false; Does.Tall=Place.GetScale3D().X; EnlivenMate(Friend,One,Does,Dt,Place);
}

bool AIslandPilot::SamenAgain() const { return Samen && Samen->Link.In() && !Samen->Duet.On() && Contest.Podium()>1.8; }

// The wooden steps, the cups, the paper and the camera. Called when the camera of the story has its turn.
void AIslandPilot::SamenPodium(double Dt)
{
    if(!Samen) return;
    auto& D=Samen->Stage; const double T=Contest.Podium();
    if(T<0.) {
        // He is in and somebody else is not: after a moment he sees how his friend comes in, from just before the nose of that ride.
        int Look=-1; double Best=-1.e9;
        if(Contest.Shared() && Contest.stage==Contest::Finished && Contest.since>2.6) for(const Racer& R:Contest.racers)
            if(R.guest>=0 && R.finish<0. && R.along>Best && Samen->Buddies[R.guest&7].bDrawn && Samen->Buddies[R.guest&7].bRides) { Best=R.along; Look=R.guest&7; }
        if(Look!=D.Watch && Dt>0.) { D.Watch=Look; D.Free=1.; if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame(); }
        if(Look>=0) {
            const auto& B=Samen->Buddies[Look]; const double Long=FMath::Clamp(ModelAt(B.Model).length,3.,12.); const FVector Nose=B.Ride.GetUnitAxis(EAxis::X).GetSafeNormal2D(), Side1(-Nose.Y,Nose.X,0.);
            const FVector He=B.Ride.GetLocation()*.01+FVector(0.,0.,1.), Want=He+Nose*Long*2.1+Side1*Long*.8*FMath::Sin(Contest.since*.35+1.2)+FVector(0.,0.,.5+Long*.18);
            const double Way=FMath::Max(.35,Open(Game,He,Want)); D.Free+=(Way-D.Free)*(1.-FMath::Exp(-Dt*(Way<D.Free?14.:2.5)));
            FVector Eye=FMath::Lerp(He,Want,D.Free); Eye.Z=FMath::Max(Eye.Z,Surface(Eye.X,Eye.Y)+.6);
            Camera->SetWorldLocationAndRotation(Eye*100.,(He-Eye).Rotation()); Camera->SetFieldOfView(58.f); ViewClip=.1; bChaseStaged=true;
        }
        if(!D.bUp) return;
        D.bUp=false; for(auto* Each:D.Parts) if(Each) Each->DestroyComponent();
        D.Parts.Reset(); D.Cups.Reset();
        Globe.Veil.Fall(.3,.7); if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
        return;
    }
    TArray<int,TInlineAllocator<8>> Who;
    for(const int Each:Contest.Order()) {
        const int Is=Each<0?Samen->Link.slot:Contest.racers[size_t(Each)].guest; FTransform P; int N=0,M=0;
        if(SamenOnStage(Is,P,N,M)) Who.Add(Is);
    }
    const int Many=Who.Num(); if(!Many) return;
    const FTransform Deck=SamenStage(); const Kind Sort1=Contest.Line().kind;
    const auto World=[&](double X,double Y,double Z) { return Deck.TransformPositionNoScale(FVector(X,Y,Z)); };
    if(!D.bUp || D.Many!=Many) {
        const bool bNew=!D.bUp;
        for(auto* Each:D.Parts) if(Each) Each->DestroyComponent();
        D.Parts.Reset(); D.Cups.Reset(); D.bUp=true; D.Many=Many;
        if(bNew) { D.Rung=0; D.Next=0.; Globe.Veil.Fall(.25,.6); if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame(); }
        auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Island/M_Paint.M_Paint")); auto* Matt=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Island/M_Coat.M_Coat"));
        const auto Skin=[&](UMaterialInterface* Of,uint32 C,double Rough,double Metal) {
            auto* M=UMaterialInstanceDynamic::Create(Of,this); M->SetVectorParameterValue(TEXT("Tint"),FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)));
            M->SetScalarParameterValue(TEXT("Roughness"),float(Rough)); M->SetScalarParameterValue(TEXT("Metallic"),float(Metal)); return M;
        };
        const auto Add=[&](const TCHAR* Path,UMaterialInterface* Wears,const FVector& Middle,const FVector& Size) -> UStaticMeshComponent* {
            auto* Mesh=LoadObject<UStaticMesh>(nullptr,Path,nullptr,LOAD_NoWarn|LOAD_Quiet); if(!Mesh) return nullptr;
            auto* One=NewObject<UStaticMeshComponent>(this); One->SetupAttachment(GetRootComponent()); One->SetMobility(EComponentMobility::Movable); One->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            One->SetStaticMesh(Mesh); if(Wears) for(int i=0;i<One->GetNumMaterials();i++) One->SetMaterial(i,Wears);
            One->SetUsingAbsoluteLocation(true); One->SetUsingAbsoluteRotation(true); One->SetUsingAbsoluteScale(true); One->RegisterComponent();
            const FVector Is=Mesh->GetBoundingBox().GetSize(); const FVector Scale(Size.X*100./FMath::Max(1.,Is.X),Size.Y*100./FMath::Max(1.,Is.Y),Size.Z*100./FMath::Max(1.,Is.Z));
            One->SetWorldTransform(FTransform(Deck.GetRotation(),World(Middle.X,Middle.Y,Middle.Z)*100.-Deck.GetRotation().RotateVector(Mesh->GetBoundingBox().GetCenter()*Scale),Scale));
            D.Parts.Add(One); return One;
        };
        const TCHAR *Box=TEXT("/Engine/BasicShapes/Cube.Cube"),*Round=TEXT("/Engine/BasicShapes/Cylinder.Cylinder"),*Ball=TEXT("/Engine/BasicShapes/Sphere.Sphere"),*Cup=TEXT("/Game/Island/Scenery/SM_Trophy.SM_Trophy");
        const double Broad=Many<=2?5.4:Many==3?7.4:7.4+2.1*((Many-2)/2);
        auto* White=Skin(Matt,0xf7f8fb,.75,0.); auto* Blue=Skin(Paint,0x2468d6,.35,0.); auto* Red=Skin(Paint,0xe23b2e,.35,0.);
        if(Sort1==Kind::Plane) {
            // A cloud to stand on.
            static constexpr double Puffs[][4]={{0.,0.,-1.1,4.8},{-.6,2.9,-1.2,3.8},{-.5,-2.9,-1.2,3.9},{-1.6,1.5,-.9,3.4},{-1.7,-1.4,-1.,3.6},{.9,1.7,-1.5,3.2},{.9,-1.8,-1.5,3.3},{-.4,4.9,-1.5,2.7},{-.4,-5.,-1.6,2.8}};
            for(const auto& P:Puffs) Add(Ball,White,FVector(P[0],P[1]*Broad/7.4,P[2]),FVector(P[3],P[3]*1.25,P[3]*.62));
        } else {
            Add(Round,White,FVector(0.,0.,.03),FVector(Broad*.72,Broad*1.04,.06)); Add(Round,Blue,FVector(0.,0.,.06),FVector(Broad*.70,Broad*1.01,.10));
            if(Sort1==Kind::Boat) for(int i=0;i<4;i++) Add(Round,Red,FVector(i&1?1.3:-1.3,i&2?Broad*.34:-Broad*.34,-.3),FVector(1.,1.,.6));
        }
        constexpr uint32 Metals[]={0xffc81e,0xc9d3e6,0xe0924e};
        for(int i=0;i<FMath::Min(Many,3);i++) {
            const FStep P=StepOf(i,Many);
            Add(Box,Skin(Paint,Metals[i],.28,.35),FVector(0.,P.Aside,P.High*.5),FVector(1.5,1.72,P.High)); Add(Box,White,FVector(0.,P.Aside,P.High-.035),FVector(1.58,1.80,.07));
        }
        // Balloons in the colours of everybody who raced.
        for(int i=0;i<Many;i++) for(int k=0;k<3;k++) {
            const double Side1=(i%2?1.:-1.)*(Broad*.5-.1+.16*k); auto* Tint=Skin(Paint,samen::Colours[Who[i]&7],.22,0.);
            Add(Ball,Tint,FVector(-.9-.5*(i/2)+.2*k,Side1,1.9+.42*k-.2*(i/2)),FVector(.42,.42,.5)); Add(Round,White,FVector(-.9-.5*(i/2)+.1*k,Side1*.995,.95+.2*k),FVector(.012,.012,1.6+.4*k));
        }
        auto* Gold=Skin(Paint,0xffc02a,.18,.9);
        for(int i=0;i<Many;i++) D.Cups.Add(Add(Cup,Gold,FVector::ZeroVector,FVector(.34,.34,.44)));
        for(auto* Each:D.Cups) if(Each) { D.CupSize=Each->GetComponentScale().X; Each->SetVisibility(false); }
    }
    // The cups: with a plop, and then up above their heads.
    for(int i=0;i<Many;i++) {
        const double Age=T-CupAt(i,Many); FTransform P; int N=0,M=0;
        if(D.Cups.IsValidIndex(i) && D.Cups[i] && SamenOnStage(Who[i],P,N,M)) {
            const double Tall=Who[i]==Samen->Link.slot?HeroTall:1.+.005*Samen->Buddies[Who[i]].Face.tall, Up=FMath::SmoothStep(.05,.45,Age);
            const FVector Head=P.GetLocation()*.01, Front=Deck.GetUnitAxis(EAxis::X);
            const double Size=.8*Pop(Age)*D.CupSize*Tall*1.15;
            D.Cups[i]->SetVisibility(Age>0.);
            if(Age>0.) D.Cups[i]->SetWorldTransform(FTransform(FRotator(0.,Age*70.,5.*FMath::Sin(Age*7.)),(Head+Front*(.42-.36*Up)+FVector(0.,0.,(1.0+.52*Up)*Tall))*100.,FVector(FMath::Max(.001,Size))));
        }
        if(Age>0. && D.Rung<=Many-1-i) {
            D.Rung=Many-i; auto& R=Effects.Random; const FVector At=World(.2,StepOf(i,Many).Aside,StepOf(i,Many).High+1.6);
            if(!bank::Right()) { Sounds.Play(ESound::chime_win,.5,0.,.9+.18*(Many-1-i)); Sounds.Play(ESound::kids_yay,.45); if(!i) { Sounds.Play(ESound::fanfare_hero,.6); Sounds.Play(ESound::crowd_cheer,.8); } }
            for(int k=0;k<46;k++) { const double A=R.FRandRange(0.f,6.283f); Effects.Emit(At,FVector(FMath::Cos(A),FMath::Sin(A),R.FRandRange(.1f,1.5f))*R.FRandRange(1.f,3.2f),k%3?FLinearColor(1.f,.82f,.25f,1.f):FLinearColor(1.f,1.f,.9f,1.f),k%2?EIslandMask::Core:EIslandMask::Halo,R.FRandRange(.6f,1.3f),R.FRandRange(.03f,.09f),0.,.8); }
            if(Who[i]==Samen->Link.slot) Lore.Confetti=FMath::Max(Lore.Confetti,3.);
        }
    }
    // Two fountains of sparks beside it, all the time.
    if(Dt>0. && Samen->Clock>D.Next) {
        D.Next=Samen->Clock+.03; auto& R=Effects.Random; const double Broad=Many<=2?2.9:Many==3?3.9:3.9+1.05*((Many-2)/2);
        for(const double Side1:{-1.,1.}) for(int k=0;k<3;k++) Effects.Emit(World(-.2,Side1*Broad,.15),FVector(R.FRandRange(-.7f,.7f),R.FRandRange(-.7f,.7f),R.FRandRange(4.4f,6.6f)),FLinearColor(1.f,float(R.FRandRange(.6f,.9f)),.25f,1.f),EIslandMask::Core,R.FRandRange(.6f,1.1f),R.FRandRange(.025f,.06f),0.,7.5);
    }
    // From before them: it comes closer, and drifts from one side to the other.
    const double In=1.-FMath::Pow(1.-FMath::Min(1.,T/2.4),3.), Wide=Many<=2?0.:Many==3?1.4:1.4+1.6*((Many-2)/2);
    const FVector Eye=World(FMath::Lerp(11.5,6.6+Wide,In),FMath::Lerp(3.2,-.9+.24*T,In),FMath::Lerp(3.6,1.75,In)), Aim=World(0.,0.,Many<=2?1.55:1.5);
    Camera->SetWorldLocationAndRotation(Eye*100.,(Aim-Eye).Rotation()); Camera->SetFieldOfView(52.f);
    ViewClip=.1; bChaseStaged=true;
}

// What the glass says meanwhile: his place and who is still on the way, and on the stage the number and the time of each.
void FSketch::SamenCups()
{
    const auto& R=Pawn->Contest; const auto Order=R.Order(); const double T=R.Podium();
    if(!Pawn->Samen) return;
    const auto Time=[](double Secs) { const int Minutes=int(Secs/60.); return Minutes>0?FString::Printf(TEXT("%d:%04.1f"),Minutes,Secs-Minutes*60.):FString::Printf(TEXT("%.1f"),Secs); };
    if(T<0.) {
        const double In=1.-FMath::Pow(1.-FMath::Min(1.,R.since*2.),3.), Y=96.-140.*(1.-In);
        Card(X0,Y,420.,132.,Ink(0x173780,.94f),40.); Mark(Dash::Play::Trophy,X0-140.,Y-6.,132.,128.,Beat*6.);
        Label(FString::FromInt(R.result),X0-30.,Y-2.,84.,Lemon,true); Label(Time(R.finishTime),X0+92.,Y,34.,White,true,170.);
        // Whoever is still on his way, and how far he has come.
        int Row=0; const double Whole=FMath::Max(1.,R.Line().length*R.laps);
        for(const auto& Each:R.racers) if(Each.finish<0. && Each.guest>=0) {
            const double Down=Y+104.+Row*62.; Row++;
            Card(X0,Down,420.,54.,Glass,26.); Bar(X0+16.,Down,290.,16.,FMath::Clamp(Each.along/Whole,0.,1.),Mint);
            Kid(Pawn->Samen->Buddies[Each.guest&7].Face,Each.guest,X0-176.,Down,46.); Mark(Dash::Play::Flag,X0+184.,Down-5.,54.,50.,Beat*4.);
        }
        return;
    }
    const FVector Eye=Pawn->Camera->GetComponentLocation(), Ahead=Pawn->Camera->GetForwardVector(); const FTransform Stage=Pawn->SamenStage();
    int Many=0; for(const int Each:Order) { const int Is=Each<0?Pawn->Samen->Link.slot:R.racers[size_t(Each)].guest; FTransform P; int N=0,M=0; if(Pawn->SamenOnStage(Is,P,N,M)) Many=M; }
    for(const int Each:Order) {
        const int Is=Each<0?Pawn->Samen->Link.slot:R.racers[size_t(Each)].guest; FTransform P; int Nth=0,M=0;
        if(!Pawn->SamenOnStage(Is,P,Nth,M)) continue;
        const auto Step=samenpodium::StepOf(Nth,Many); const FVector At=Stage.TransformPositionNoScale(FVector(.8,Step.Aside,Nth<3?Step.High*.5:.1))*100.;
        if(FVector::DotProduct(At-Eye,Ahead)<30.) continue;
        const FVector Flat=Canvas->Project(At); const double X=Flat.X/S,Y=Flat.Y/S, K=FMath::Clamp(700./FMath::Max(1.,FVector::Dist(At,Eye)),.5,1.3);
        if(Nth<3) Label(FString::FromInt(Nth+1),X,Y,62.*K*FMath::Min(1.,Step.High+.25),Navy,true);
        const double Under=FMath::Min(Y+66.*K,H-112.-19.*K);      // never behind the buttons
        Card(X,Under,132.*K,38.*K,Is==Pawn->Samen->Link.slot?Coral:Ink(0x173780,.92f),17.*K); Label(Time(Each<0?R.finishTime:R.racers[size_t(Each)].finish),X,Under,22.*K,White,true,120.*K);
    }
    Shout(TEXT("HOERA!"),X0,92.,84.*(1.+.06*Beat)*samenpodium::Pop(T),Lemon,W-120.);
    static bool bThrown=false; if(T<.3) bThrown=false;
    if(!bThrown && T>.7) { bThrown=true; glass::Burst(X0-W*.3,H*.3,70,860.,0); glass::Burst(X0+W*.3,H*.3,70,860.,0); }
    if(T>1.8) {
        const bool bAgain=Pawn->SamenAgain();
        if(bAgain) Action(Pad?TEXT("Samen"):TEXT("U"),TEXT("Nog een keer!"),X0-(W>1000.?170.:150.),H-70.,300.,Mint,EAct::Samen);
        Action(Pad?TEXT("A"):TEXT("Enter"),TEXT("Verder"),bAgain?X0+(W>1000.?170.:150.):X0,H-70.,230.,Lemon,EAct::Leave);
        Finger();
    }
}
