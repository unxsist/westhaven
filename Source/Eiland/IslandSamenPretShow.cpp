// The games that they play together (tag, hide and seek, who is there first), in the picture and in the ears. The rules are in
// IslandSamenPret.cpp and the referee is the server; here he is brought to where it begins, hears the count, sees who is it, is a
// crate with two eyes when he hides, and gets paper in all colours at the end.
#include "IslandSamenGame.h"
#include "IslandSamenBank.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"

using namespace island;

namespace samenpret
{
using samen::Fun; using samen::Phase; using samen::Say;
samen::Event Letter(Say What1,int K=0,int M=0) { samen::Event E; E.say=What1; E.k=uint8(K); E.m=uint8(M); return E; }
FLinearColor Coloured(int Who) { const uint32 C=samen::Colours[Who&7]; return FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)); }
// The sounds that were asked for (notes/klank-vraag-samen.md), or the nearest there was before.
#define SAMEN_VOICE(Name) template<class E,class T> E Name(T& Set,E Else) { if constexpr(requires { Set.Or(E::samen_##Name,Else); }) return Set.Or(E::samen_##Name,Else); else { (void)Set; return Else; } }
SAMEN_VOICE(tel) SAMEN_VOICE(start) SAMEN_VOICE(tik) SAMEN_VOICE(giechel) SAMEN_VOICE(gevonden) SAMEN_VOICE(verkleed) SAMEN_VOICE(feest)
#undef SAMEN_VOICE
}
using namespace samenpret;

// He asks for a game. The others see its picture and press once.
void AIslandPilot::SamenFun(int Sort1)
{
    if(!Samen || !Samen->Link.In() || Sort1<=0 || Sort1>=int(Fun::Count)) return;
    const Pose& P=Game.Player();
    samen::Event E=Letter(Say::Play,Sort1); E.x=P.x; E.y=P.y; E.z=P.z;
    if(Fun(Sort1)==Fun::Dash) {
        // Somewhere worth going to, not round the corner and not on the other side of the sea: a different one every time.
        const FVector To=SamenFar(P);
        E.x=To.X; E.y=To.Y; E.z=To.Z;
    }
    Samen->Link.Tell(E); bSamen=bHelp=bMap=false;
    Sounds.Play(ESound::ding,.4,0.,1.2);
}

FVector AIslandPilot::SamenFar(const Pose& From) const
{
    // The places of his map that he can walk or drive to from here.
    TArray<FVector> All, Near;
    for(const island::Spot& One:Atlas->Spots()) {
        const double Far=FMath::Sqrt(FMath::Square(One.x-From.x)+FMath::Square(One.y-From.y)), High=Surface(One.x,One.y);
        if(High<.4 || One.sort==Sort::Boat || One.sort==Sort::Swim) continue;
        const FVector At(One.x,One.y,High);
        if(Far>160. && Far<420.) Near.Add(At); else if(Far>120. && Far<1100.) All.Add(At);
    }
    const TArray<FVector>& Set=Near.Num()?Near:All;
    if(Set.Num()) return Set[FMath::RandRange(0,Set.Num()-1)];
    const double A=FMath::FRandRange(0.,2.*UE_DOUBLE_PI);
    return FVector(From.x+220.*FMath::Cos(A),From.y+220.*FMath::Sin(A),From.z);
}

// On his feet or in his ride, close to where it begins, with the others beside him.
bool AIslandPilot::SamenGathered() const
{
    if(Samen) for(const auto& B:Samen->Buddies) if(B.bKnown) return true;
    return false;
}
void AIslandPilot::HeroGrows(double Dt)
{
    const double Goal=SamenTall(Game.words.me,Saga.look.grown?1.28:1.);      // out of the chest for two: a giant, or as small as his dog
    if(Game.klein.on) { HeroTall=KleinTall(); HeroGrow=0.; return; }             // a mouse or a tower: IslandKlein.h
    if(Dt<=0. || !bDress) { HeroTall=Goal; HeroGrow=0.; return; }
    const double Step=FMath::Min(Dt,.05); HeroGrow+=((Goal-HeroTall)*170.-HeroGrow*13.)*Step; HeroTall=FMath::Clamp(HeroTall+HeroGrow*Step,.35,2.4);     // in the dressing room he shoots up before his eyes
}
void AIslandPilot::SamenGather(const FVector& Middle,double Yaw,bool bOnFoot)
{
    const Pose& Now=Game.Player();
    const double Far=FMath::Sqrt(FMath::Square(Now.x-Middle.X)+FMath::Square(Now.y-Middle.Y));
    if(Game.company.Busy()) Game.company.Out(Game);
    if(Contest.Active()) Contest.Quit(Game);
    if(Game.toybox.open) Game.toybox.Shut(Game);
    if(bOnFoot && Game.active!=Foot) { const Pose Was=Game.Player(); Game.SetActiveForTest(Foot); Game.fleet[Foot].yaw=Was.yaw; }
    if(Far<26. && (Game.active!=Foot || !bOnFoot || Far<14.) && !Game.space.Busy() && !Game.Hauled()) return;
    const int Slot=FMath::Max(0,Samen->Link.slot);
    const double Off=Game.active==Foot?2.2:4.5+Game.Ride().width*.5;
    for(int i=0;i<8;i++) {
        const double A=Yaw+UE_DOUBLE_PI*.5+(Slot*.7+i)*UE_DOUBLE_PI*.25, X=Middle.X+Off*FMath::Cos(A), Y=Middle.Y+Off*FMath::Sin(A), Z=Game.Floor(X,Y,Middle.Z+.8);
        if(i<7 && (FMath::Abs(Z-Middle.Z)>1.2 || Game.Obstructed(X,Y,Z,Game.active==Foot?.45:1.4))) continue;
        Game.Teleport(X,Y,Yaw);
        if(Game.active==Foot && FMath::Abs(Z-Middle.Z)<=1.2) { Pose& Me=Game.fleet[Foot]; Me.x=X; Me.y=Y; Me.z=Z; Me.yaw=Yaw; }
        break;
    }
    ViewYaw=Yaw; ViewPitch=-.17; Globe.Veil.Fall(.4,.8);
    if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
}

// Hide and seek: nobody's map or arrow tells where somebody is that he looks for.
bool AIslandPilot::SamenSecret(int Who) const
{
    const Romp& R=Game.romp;
    return R.Is(Fun::Hide) && (R.round.phase==Phase::Ready || R.round.phase==Phase::Plays) && Who!=R.round.lead && R.round.Has(Who) && !(R.round.done>>Who&1) && !R.Hiding() && R.hint[size_t(Who)&7]<3;
}

// Before his own step: what the server says about the game, and what came of it.
void AIslandPilot::SamenRomp(double Dt)
{
    FSamen& S=*Samen; auto& L=S.Link; Romp& R=Game.romp;
    R.round=L.In()?L.round:samen::Round(); R.slot=L.slot; R.clock=L.Clock(S.Clock);
    for(int i=0;i<samen::Most;i++) R.grown[size_t(i)]=(i==L.slot?L.face.tall:S.Buddies[i].Face.tall)>12;
    const samen::Round& Now=R.round;
    // Somebody asks: one press and he joins.
    if(Now.id && Now.phase==Phase::Asks && L.In() && !(Now.said>>L.slot&1)) {
        if(S.Invite.What!=2+int(Now.sort) || S.Invite.Who!=int(Now.lead)) { S.Invite={int(Now.lead),0.,2+int(Now.sort)}; if(!bank::Right()) Sounds.Play(ESound::chime_win,.4,0.,1.1); }
    } else if(S.Invite.What>=2) S.Invite.Who=-1, S.Invite.What=0;
    const bool bEars=!bank::Right();               // out of one pair of speakers it sounds once
    const auto Hear=[&](ESound Which,double Loud,double Tone1=1.) { if(bEars) Sounds.Play(Which,Loud,0.,Tone1); };
    const auto Wherever=[&](int Who) { const auto& M=S.Buddies[Who&7].Now; const Pose& P=Game.Player(); return Who==L.slot?FVector(P.x,P.y,P.z):FVector(M.x,M.y,M.z); };
    const auto Burst=[&](const FVector& At,FLinearColor Tint,int Many,double Fast) {
        auto& D=Effects.Random;
        for(int i=0;i<Many;i++) { const double A=D.FRandRange(0.f,6.283f); Effects.Emit(At,FVector(FMath::Cos(A),FMath::Sin(A),D.FRandRange(.2f,1.3f))*D.FRandRange(.5f,1.f)*Fast,i%3?Tint.CopyWithNewOpacity(.95f):FLinearColor(1.f,.95f,.6f,1.f),i%2?EIslandMask::Paper:EIslandMask::Halo,D.FRandRange(.6f,1.3f),.07,.02,2.6,D.FRandRange(-8.f,8.f)); }
    };
    for(const Romp::Moment& M:R.moments) switch(M.what) {
    case Romp::What::Begins: case Romp::What::Turn: {
        S.Fun={0.,int(M.what),-1}; bSamen=bHelp=bMap=false;
        const bool bRace1=Now.sort==Fun::Dash;
        const FVector To=bRace1?Wherever(Now.lead):FVector(Now.x,Now.y,Now.z);
        if(M.what==Romp::What::Begins && !InMenu()) SamenGather(To,bRace1?FMath::Atan2(Now.y-To.Y,Now.x-To.X):ViewYaw,Now.sort==Fun::Hide || Now.sort==Fun::Tag || Now.sort==Fun::Fight);
        if(M.what==Romp::What::Turn && R.Counts() && !InMenu()) SamenGather(To,ViewYaw,true);
        Hear(ESound::whoosh,.4); break; }
    case Romp::What::Count: S.Fun.Count=M.who; S.Fun.Age=0.; Hear(tel(Sounds,ESound::start_lamp),.42,M.who==1?1.18:1.); break;
    case Romp::What::Go: S.Fun.Count=0; S.Fun.Age=0.; Hear(start(Sounds,ESound::chime_win),.55,1.2); break;
    case Romp::What::Tagged:
        S.Fun.Age=0.; S.Fun.Who=M.who; Burst(Wherever(M.who)+FVector(0.,0.,1.1),Coloured(M.by),30,3.4);
        Hear(tik(Sounds,ESound::boing),.5,1.25); if(M.by==L.slot) { Hear(ESound::kids_yay,.35); Lore.Cheered++; } break;
    case Romp::What::Found:
        S.Fun.Age=0.; S.Fun.Who=M.who; Burst(Wherever(M.who)+FVector(0.,0.,.9),Coloured(M.who),46,4.2);
        Hear(gevonden(Sounds,ESound::pop),.6); Hear(ESound::kids_yay,.45); if(M.by==L.slot) { Lore.Cheered++; Lore.Confetti=1.6; } break;
    case Romp::What::Arrives: S.Fun.Age=0.; S.Fun.Who=M.who; Burst(Wherever(M.who)+FVector(0.,0.,1.4),Coloured(M.who),60,5.); Hear(ESound::kids_yay,.5); if(M.who==L.slot) { Lore.Cheered++; Lore.Confetti=2.4; } break;
    case Romp::What::Hit: {
        // Snow in his face or a wet head: a laugh, and on with it. Whoever threw it feels it as well.
        const FVector At=Wherever(M.who)+FVector(0.,0.,1.); const bool bWet=Yule::Wet(Game,At.X,At.Y,At.Z); auto& D1=Effects.Random;
        for(int i=0;i<34;i++) { const double A=D1.FRandRange(0.f,6.283f); Effects.Emit(At,FVector(FMath::Cos(A),FMath::Sin(A),D1.FRandRange(-.1f,1.2f))*D1.FRandRange(1.2f,3.6f),bWet?FLinearColor(.75f,.92f,1.f,.75f):FLinearColor(1.f,1.f,1.f,.95f),bWet?(i%3?EIslandMask::Drop:EIslandMask::Spray):EIslandMask::Halo,D1.FRandRange(.35f,.8f),bWet?.05:.10,.04,bWet?9.:5.); }
        Hear(bWet?ESound::splash_small:ESound::poof_new,.5,bWet?1.25:1.4);
        if(M.who==L.slot) { S.Fun.Age=0.; S.Fun.Who=M.by; S.Splat=0.; S.bWet=bWet; if(bEars) Sounds.Play(giechel(Sounds,ESound::kids_yay),.35,0.,1.15); }
        if(M.by==L.slot) { Lore.Cheered++; Hear(ESound::ding,.35,1.+.04*FMath::Min(12,int(Now.points[size_t(L.slot)]))); }
        break; }
    case Romp::What::Dresses: { const FVector At=Wherever(L.slot); Burst(At+FVector(0.,0.,.6),FLinearColor(1.f,1.f,1.f),14,1.9); Sounds.Play(verkleed(Sounds,ESound::poof_new),.35,0.,1.3); break; }
    case Romp::What::Over: S.Fun={0.,int(M.what),-1}; Lore.Confetti=4.; Lore.Cheered++; Hear(feest(Sounds,ESound::level_up),.5); Hear(ESound::kids_yay,.4); break;
    default: break;
    }
    R.moments.clear();
    for(const Romp::Say& W:R.says) { samen::Event E=Letter(Say::Point,Now.id,W.what); E.n=uint32(FMath::Max(0,W.who)); L.Tell(E); }
    R.says.clear();
    S.Fun.Age+=Dt; S.Splat+=Dt;
    // A fight: everybody behind his own bales, as soon as those stand there.
    if(Now.sort==Fun::Fight && R.In() && Now.phase==Phase::Ready && Now.id!=S.Fort && R.Built() && !InMenu()) {
        S.Fort=Now.id; const auto At=R.Stand(L.slot); if(Game.active!=Foot) Game.SetActiveForTest(Foot);
        Game.Teleport(At.x,At.y,At.yaw); Pose& Me=Game.fleet[Foot]; Me.x=At.x; Me.y=At.y; Me.z=Game.Floor(At.x,At.y,At.z+1.); Me.yaw=At.yaw;
        ViewYaw=At.yaw; ViewPitch=-.12; Globe.Veil.Fall(.35,.7); if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    }
    if(!R.Busy() || Dt<=0. || InMenu()) return;
    auto& D=Effects.Random;
    // Nobody of the town walks through their snowballs: whoever comes in there trots out of it, and stands and looks from the side.
    if(Now.sort==Fun::Fight && Now.phase!=Phase::Over && R.Built() && S.Clock>S.Fun.Next) {
        S.Fun.Next=S.Clock+.3; constexpr double Field=13.;
        for(FFolk& One:Folk) {
            if(One.bHeld || One.bAway || One.bStays || One.Beast>=0 || One.RunLeft>0. || One.Set==uint8(EFigure::Washing) || One.Set==uint8(EFigure::Seated) || (One.Person>=0 && TownSits(One)) || FMath::Abs(One.Height-Now.z)>2.) continue;
            const FVector2D Off(One.Spot.X-Now.x,One.Spot.Y-Now.y); const double D=Off.Size(); if(D>Field || D<.01) continue;
            One.Run=Off/D; One.RunLeft=Field+1.5-D; One.RunSpeed=2.2+1.2*One.Luck; One.Calm=5.+4.*One.Luck; One.bFaces=true;
        }
    }
    // Who is it: light round his feet. And stars round the head of somebody who was tagged just now.
    if(Now.sort==Fun::Tag && Now.phase!=Phase::Over) {
        const FVector At=Wherever(Now.lead); const FLinearColor Tint=Coloured(Now.lead);
        const double Turn1=S.Clock*5.;
        if(S.Clock>S.Fun.Next) {
            S.Fun.Next=S.Clock+.035;
            for(int i=0;i<2;i++) { const double A=Turn1+i*UE_DOUBLE_PI; Effects.Emit(At+FVector(FMath::Cos(A)*.75,FMath::Sin(A)*.75,.10),FVector(0.,0.,.25),Tint.CopyWithNewOpacity(.9f),EIslandMask::Halo,.55,.16,.03,0.); }
            if(Now.phase==Phase::Plays && S.Fun.Who==Now.lead && S.Fun.Age<samen::Breath*.001) for(int i=0;i<2;i++) { const double A=-Turn1*1.3+i*UE_DOUBLE_PI; Effects.Emit(At+FVector(FMath::Cos(A)*.42,FMath::Sin(A)*.42,1.62),FVector::ZeroVector,FLinearColor(1.f,.85f,.2f,1.f),EIslandMask::Core,.3,.10,.02,0.); }
        }
    }
    if(Now.sort==Fun::Hide && Now.phase==Phase::Plays && (R.It() || R.Out())) for(int i=0;i<samen::Most;i++) if(R.hint[size_t(i)]>0) {
        const FVector At=Wherever(i); double Pan=0.;
        // It giggles, and something twinkles above it.
        const FVector Way=At-Camera->GetComponentLocation()*.01; Pan=FMath::Clamp(FVector::DotProduct(Way.GetSafeNormal(),Camera->GetRightVector()),-1.,1.)*.85;
        if(S.Clock>S.Fun.Giggle) {
            S.Fun.Giggle=S.Clock+(R.hint[size_t(i)]>2?2.6:R.hint[size_t(i)]>1?3.6:5.2);
            if(bEars || R.It()) Sounds.Play(giechel(Sounds,ESound::kids_yay),.22+.3*FMath::Clamp(1.-Way.Size()/70.,0.,1.),Pan,1.35);
            for(int k=0;k<7;k++) Effects.Emit(At+FVector(D.FRandRange(-.4f,.4f),D.FRandRange(-.4f,.4f),D.FRandRange(1.f,1.7f)),FVector(0.,0.,D.FRandRange(.4f,1.1f)),FLinearColor(1.f,.86f,.3f,1.f),EIslandMask::Core,D.FRandRange(.6f,1.2f),.09,.02,-.1);
        }
        // Prints of light that walk ahead of him, towards it.
        if(R.hint[size_t(i)]>1 && S.Clock>S.Fun.Print) {
            S.Fun.Print=S.Clock+.16; const Pose& P=Game.Player(); const FVector From(P.x,P.y,P.z); const FVector Aim=FVector(At.X-From.X,At.Y-From.Y,0.).GetSafeNormal();
            const double Far=FVector::Dist2D(From,At), Ahead=1.2+FMath::Fmod(S.Clock*4.6,FMath::Clamp(Far,2.,9.)); const FVector Side(-Aim.Y,Aim.X,0.);
            S.Fun.bLeft=!S.Fun.bLeft; const FVector Foot1=From+Aim*Ahead+Side*(S.Fun.bLeft?.16:-.16);
            Effects.Emit(FVector(Foot1.X,Foot1.Y,Game.Floor(Foot1.X,Foot1.Y,From.Z+1.)+.06),FVector::ZeroVector,FLinearColor(1.f,.8f,.25f,.95f),EIslandMask::Halo,1.1,.17,.02,0.);
        }
    }
}

// ---------------------------------------------------------------- a crate with two eyes
// True: he looks like something else, and his own figure stays inside it.
bool AIslandPilot::SamenGuise(int Which,int What1,const FVector& At,double Yaw,double Pace,double Dt)
{
    if(!Samen) return false;
    auto& G=Samen->Guises[Which&7];
    if(What1!=G.What) {
        for(auto* Each:G.Parts) if(Each) Each->DestroyComponent();
        G.Parts.Reset(); G.What=What1; G.Pop=0.; G.Hop=0.;
        const auto Add=[&](UStaticMesh* Mesh,UMaterialInterface* Skin1=nullptr) {
            if(!Mesh) return;
            auto* One=NewObject<UStaticMeshComponent>(this); One->SetupAttachment(GetRootComponent()); One->SetMobility(EComponentMobility::Movable); One->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            One->SetStaticMesh(Mesh); if(Skin1) One->SetMaterial(0,Skin1); One->SetUsingAbsoluteLocation(true); One->SetUsingAbsoluteRotation(true); One->SetUsingAbsoluteScale(true); One->RegisterComponent(); G.Parts.Add(One);
        };
        const auto Toy1=[&](Toy K) { return ToyMesh[int(K)]?ToyMesh[int(K)]->GetStaticMesh().Get():nullptr; };
        const auto Whole=[&](Toy K) { if(!Toy1(K)) return; Add(Toy1(K)); for(int i=0;i<ToyMesh[int(K)]->GetNumMaterials();i++) G.Parts.Last()->SetMaterial(i,ToyMesh[int(K)]->GetMaterial(i)); };      // with the paint of the toy, that is not in its model
        const auto Load=[](const TCHAR* Path) { return LoadObject<UStaticMesh>(nullptr,Path,nullptr,LOAD_NoWarn|LOAD_Quiet); };
        G.Bodies=1;
        switch(Guise(What1)) {
        case Guise::Crate: Whole(Toy::Box); break;
        case Guise::Barrel: Whole(Toy::Barrel); break;
        case Guise::Hay: Whole(Toy::Bale); break;
        case Guise::Cone: Whole(Toy::Cone); break;
        case Guise::Duck: Whole(Toy::Duck); break;
        case Guise::Snowman: Add(Load(TEXT("/Game/Kerst/SM_KerstSneeuwpop.SM_KerstSneeuwpop"))); break;
        case Guise::Present: Add(Load(TEXT("/Game/Kerst/SM_KerstPakje2.SM_KerstPakje2"))); break;
        case Guise::Bush: Add(Load(TEXT("/Game/Land/Plants/SM_bush_a_foliage.SM_bush_a_foliage"))); Add(Load(TEXT("/Game/Land/Plants/SM_bush_a_wood.SM_bush_a_wood"))); G.Bodies=G.Parts.Num(); break;
        default: break;
        }
        if(What1 && !G.Parts.Num()) Whole(Toy::Box);
        if(What1 && GuiseWhite && ToyMesh[int(Toy::Wrecker)]) { for(int i=0;i<2;i++) Add(Toy1(Toy::Wrecker),GuiseWhite); for(int i=0;i<2;i++) Add(Toy1(Toy::Wrecker),ToyMesh[int(Toy::Wrecker)]->GetMaterial(0)); }
    }
    if(!What1 || !G.Parts.Num()) return false;
    G.Pop=FMath::Min(1.,G.Pop+Dt*4.);
    static constexpr double High[int(Guise::Count)]={1.,1.2,1.5,1.3,1.15,1.75,1.2,1.25,1.4}, Eyes[int(Guise::Count)]={0.,.62,.62,.66,.60,0.,.58,0.,.52};
    const FBox Size1=G.Parts[0]->GetStaticMesh()->GetBoundingBox();
    const double Tall=High[What1], Scale=Tall*100./FMath::Max(1.,Size1.GetSize().Z);
    // It hops along when he moves, and now and then it cannot keep still.
    G.Hop+=Dt*(Pace>.15?7.5:0.);
    const double Rock=Pace>.15?FMath::Sin(G.Hop)*7.:FMath::Max(0.,FMath::Sin(Samen->Clock*.9+Which*2.)-.94)*60.*FMath::Sin(Samen->Clock*31.), Up=Pace>.15?.10*FMath::Abs(FMath::Sin(G.Hop)):0.;
    const double Plop=FMath::Max(.05,FMath::Sin(G.Pop*UE_DOUBLE_PI*.5)*(1.+.28*FMath::Sin(G.Pop*UE_DOUBLE_PI)));
    const FRotator Turn1(0.,FMath::RadiansToDegrees(Yaw),Rock);
    const FVector Mid=Size1.GetCenter(), Foot1=(At+FVector(0.,0.,Up))*100.;
    for(int i=0;i<G.Bodies;i++) G.Parts[i]->SetWorldTransform(FTransform(Turn1,Foot1-Turn1.RotateVector(FVector(Mid.X,Mid.Y,Size1.Min.Z)*Scale*Plop),FVector(Scale*Plop)));
    // Two eyes that look out of it. They blink, and they follow whoever seeks.
    const bool bEyes=Eyes[What1]>0. && G.Parts.Num()>=G.Bodies+4;
    if(bEyes) {
        const double Front=Size1.GetExtent().X*Scale*.01, Shut=FMath::Frac(Samen->Clock*.27+Which*.31)<.05?.12:1.;
        const int Lead=Game.romp.round.lead; const auto& Seeker=Samen->Buddies[Lead&7].Now; const Pose& Me=Game.Player();
        const FVector Other=Lead==Samen->Link.slot?FVector(Me.x,Me.y,Me.z):FVector(Seeker.x,Seeker.y,Seeker.z);
        const double Aside=FMath::Clamp(Wrap(FMath::Atan2(Other.Y-At.Y,Other.X-At.X)-Yaw),-1.,1.);
        for(int i=0;i<2;i++) {
            const FVector Eye1(Front*(Guise(What1)==Guise::Bush?.62:1.)-.02,(i?.13:-.13),Tall*Eyes[What1]);
            const FBox Ball=G.Parts[G.Bodies]->GetStaticMesh()->GetBoundingBox(); const double Unit=100./FMath::Max(1.,Ball.GetSize().Z);
            G.Parts[G.Bodies+i]->SetWorldTransform(FTransform(Turn1,Foot1+Turn1.RotateVector(Eye1*100.*Plop),FVector(.10,.17,.21*Shut)*Unit*Plop));
            G.Parts[G.Bodies+2+i]->SetWorldTransform(FTransform(Turn1,Foot1+Turn1.RotateVector((Eye1+FVector(.045,.045*Aside,0.))*100.*Plop),FVector(.05,.085,.115*Shut)*Unit*Plop));
        }
    }
    return true;
}
