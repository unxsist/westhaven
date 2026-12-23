// The chest for two, as it is seen and heard (what it does: IslandSamenSchat.h). It hangs under a parachute, it stands there and cannot
// keep still, a lock jumps off for each of them in his own colour, and then the lid flies open on every screen at the same moment.
#include "IslandSamenGame.h"
#include "IslandSamenBank.h"
#include "IslandSamenBrug.h"
#include "IslandPaint.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;

namespace samenkist
{
using Phase1=Schat::Phase; using Gift1=Schat::Gift; using What1=Schat::What;
constexpr double Big=1.25, Top=.74*Big, Back=-.49*Big;        // how much bigger than its model; the hinge of the lid
FLinearColor Coat(uint32 C) { return FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255)); }
FLinearColor Tint1(int Who) { return Coat(samen::Colours[Who&7]); }
Dash::Part Picture(Gift1 What)
{
    switch(What) {
    case Gift1::Swap: return Dash::Play::Height; case Gift1::Duck: return Dash::Play::Toys; case Gift1::Spring: return Dash::Play::Jump;
    case Gift1::Party: return Dash::Play::Fireworks; case Gift1::Quick: return Dash::Play::Quick; case Gift1::Trail: return Dash::Play::Rainbow; default: return Dash::Play::Gift;
    }
}
const TCHAR* Name(Gift1 What)
{
    switch(What) {
    case Gift1::Swap: return TEXT("Reus en dwerg!"); case Gift1::Duck: return TEXT("Badeendjes!"); case Gift1::Spring: return TEXT("Superspringen!");
    case Gift1::Party: return TEXT("Feest!"); case Gift1::Quick: return TEXT("Raketschoenen!"); case Gift1::Trail: return TEXT("Regenboog!"); default: return TEXT("");
    }
}
// Out of the model come the colours: C_rrggbb is paint, G_ is metal, L_ gives light, P_ is of whoever opens it.
UStaticMeshComponent* Bring(AActor* Owner,const TCHAR* Path,UMaterialInstanceDynamic** Own=nullptr)
{
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,Path,nullptr,LOAD_NoWarn|LOAD_Quiet); if(!Mesh) return nullptr;
    auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Island/M_Paint.M_Paint")); auto* Matt=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Island/M_Coat.M_Coat"));
    auto* One=NewObject<UStaticMeshComponent>(Owner); One->SetupAttachment(Owner->GetRootComponent()); One->SetMobility(EComponentMobility::Movable); One->SetCollisionEnabled(ECollisionEnabled::NoCollision); One->SetStaticMesh(Mesh);
    for(int i=0;i<Mesh->GetStaticMaterials().Num();i++) {
        const FString Slot=Mesh->GetStaticMaterials()[i].MaterialSlotName.ToString(); if(Slot.Len()<3 || Slot[1]!=TEXT('_')) continue;
        const TCHAR Sort1=Slot[0]; auto* Skin=UMaterialInstanceDynamic::Create(Sort1==TEXT('C')?Matt:Paint,Owner); if(!Skin) continue;
        const FLinearColor Tint=Sort1==TEXT('P')?FLinearColor(.86f,.89f,.95f):Coat(uint32(FCString::Strtoi(*Slot.Mid(2,6),nullptr,16)));
        Skin->SetVectorParameterValue(TEXT("Tint"),Sort1==TEXT('L')?Tint*1.7f:Tint); Skin->SetScalarParameterValue(TEXT("Roughness"),Sort1==TEXT('C')?.72f:Sort1==TEXT('G')?.24f:.34f); Skin->SetScalarParameterValue(TEXT("Metallic"),Sort1==TEXT('G')?.85f:0.f);
        One->SetMaterial(i,Skin); if(Sort1==TEXT('P') && Own) *Own=Skin;
    }
    One->SetUsingAbsoluteLocation(true); One->SetUsingAbsoluteRotation(true); One->SetUsingAbsoluteScale(true); One->SetVisibility(false); One->RegisterComponent();
    return One;
}
// How far a giant's step is, and how it sounds.
constexpr double Step1=1.25;
void Seen(UStaticMeshComponent* One,bool bSeen) { if(One && One->IsVisible()!=bSeen) One->SetVisibility(bSeen); }
}
using namespace samenkist;

// How tall somebody is just now. In a ride, in the fair and on an animal he fits as always.
double AIslandPilot::SamenTall(int Who,double Usual) const
{
    if(!Samen || Who<0) return Usual;
    const bool bMine=Who==Samen->Link.slot; const auto& M=Samen->Buddies[Who&7].Now;
    const bool bWalks=bMine?Game.active==Foot && !Game.company.Busy() && !Game.fair.Busy() && !Game.dinos.Busy() && !Game.dorp.Busy() && !Game.tocht.Busy() && !Game.werf.Busy() && Game.rail.aboard<0 && !Game.space.Busy():M.mode==samen::Mode::Foot;
    return bWalks?FMath::Min(Game.schat.Tall(Game,Who,Usual),FMath::Max(Usual,Samen->Kist.Room[Who&7])):Usual;
}

// A new game of friends (the films): what stood there goes away with the old one.
void AIslandPilot::SamenChestAway()
{
    if(!Samen) return;
    auto& K=Samen->Kist; for(UStaticMeshComponent** Each:{&K.Body,&K.Lid,&K.Chute,&K.Locks[0],&K.Locks[1]}) if(*Each) { (*Each)->DestroyComponent(); *Each=nullptr; }
    for(auto& Each:Samen->Guises) { for(auto* One:Each.Parts) if(One) One->DestroyComponent(); Each.Parts.Reset(); Each.What=0; }
    // And the friends themselves, or one of them would go on standing there in the next film.
    for(auto& One:Samen->Buddies) {
        for(auto*& Part:One.Body.Body) if(Part) { Part->DestroyComponent(); Part=nullptr; }
        SamenGarage(One.Rig,-1);
        if(One.Dog.Body) { One.Dog.Body->DestroyComponent(); One.Dog.Body=nullptr; }
        if(One.Ray.Mesh) { One.Ray.Mesh->DestroyComponent(); One.Ray.Mesh=nullptr; }
    }
    Game.schat=Schat();
}

void AIslandPilot::SamenChest(double Dt)
{
    FSamen& S=*Samen; auto& K=S.Kist; Schat& C=Game.schat;
    C.busy=InMenu() || Contest.Active() || S.Duet.On() || Game.romp.Busy() || Game.toybox.open || Game.space.Busy() || Game.rail.aboard>=0 || Game.fair.Busy();
    C.grown.fill(false); for(int i=0;i<samen::Most;i++) C.grown[size_t(i)]=i==S.Link.slot?Saga.look.grown!=0:S.Buddies[i].bHere && S.Buddies[i].Face.tall>12;
    auto& R=Effects.Random; const FVector At(C.x,C.y,C.z); const double Age=C.Age(Game);
    // Where everybody stands who is seen here.
    TArray<TPair<int,FVector>,TInlineAllocator<8>> All; { const Pose& P=Game.Player(); if(S.Link.slot>=0) All.Add({S.Link.slot,FVector(P.x,P.y,P.z)}); }
    for(int i=0;i<samen::Most;i++) if(const auto& B=S.Buddies[i]; B.bHere && B.bKnown && i!=S.Link.slot) All.Add({i,B.Real});
    double Pan=0.; const bool bEars=!bank::Right(); const auto Hear=[&](ESound Which,double Loud,double Tone1=1.,double Reach=170.) { if(!bEars) return; if(const double L=SamenNear(At,Reach,Pan); L>.02) Sounds.Play(Which,Loud*L,Pan,Tone1); };
    const auto Burst=[&](const FVector& From,int Count,const FLinearColor& Tint,double Fast,double Up) {
        for(int i=0;i<Count;i++) { const double A=R.FRandRange(0.f,6.283f); Effects.Emit(From,FVector(FMath::Cos(A)*Fast*R.FRandRange(.3f,1.f),FMath::Sin(A)*Fast*R.FRandRange(.3f,1.f),Up*R.FRandRange(.4f,1.f)),i%4?Tint:FLinearColor(1.f,1.f,.9f,1.f),i%2?EIslandMask::Core:EIslandMask::Halo,R.FRandRange(.6f,1.4f),R.FRandRange(.03f,.10f),0.,3.2); }
    };
    const auto Cloud=[&](const FVector& From,double Wide,int Count) { for(int i=0;i<Count;i++) { const double A=R.FRandRange(0.f,6.283f), V=R.FRandRange(.5f,1.6f)*Wide; Effects.Emit(From+FVector(FMath::Cos(A),FMath::Sin(A),R.FRandRange(0.f,1.f))*Wide*.4,FVector(FMath::Cos(A)*V,FMath::Sin(A)*V,R.FRandRange(.1f,.7f)*Wide),FLinearColor(1.f,1.f,1.f,.5f),EIslandMask::Smoke,R.FRandRange(.5f,1.1f),.28*Wide,.5*Wide,0.,R.FRandRange(-1.f,1.f)); } };
    // Around somebody who grows or shrinks, or stops being a duck.
    const auto Plop=[&] { for(const auto& One:All) Cloud(One.Value+FVector(0.,0.,.5),1.1,14); };

    // ---- What happened.
    for(const auto& M:C.moments) switch(M.what) {
    case What1::Comes:
        Hear(ESound::parachute_open,.8,1.,400.); Hear(ESound::magic_sparkle,.5,1.,400.); break;
    case What1::Lands:
        Hear(ESound::landing_thud,.9); Hear(ESound::wood_smash,.22,1.5); K.Fold=0.; K.Knock=1.; Cloud(At+FVector(0.,0.,.1),1.7,22); break;
    case What1::Lock: {
        const int Which=K.Off[0]<0.?0:1; if(K.Off[Which]>=0.) break;
        K.Off[Which]=0.; K.By[Which]=M.who; K.Knock=1.; if(K.Tints[Which]) K.Tints[Which]->SetVectorParameterValue(TEXT("Tint"),Tint1(M.who));
        const FVector Here=At+FRotator(0.,FMath::RadiansToDegrees(K.Yaw),0.).RotateVector(FVector(.55,Which?.4:-.4,.5)*Big); Burst(Here,34,Tint1(M.who),2.6,3.4);
        if(bEars || M.who==S.Link.slot) { const double L=FMath::Max(M.who==S.Link.slot?.8:.35,SamenNear(At,170.,Pan)); Sounds.Play(ESound::metal_clank,.55*L,Pan,1.25); Sounds.Play(ESound::ding,.6*L,Pan,Which?1.5:1.12); Sounds.Play(ESound::pop,.5*L,Pan,.8); }
        break; }
    case What1::Open:
        Hear(ESound::drum_fill,.7); Hear(ESound::magic_sparkle,.6,.8); break;
    case What1::Turn:
        Plop(); Sounds.Play(ESound::boing,.5,0.,.8); Sounds.Play(ESound::poof_new,.5); break;
    case What1::Over:
        if(K.Gift==int(Gift1::Swap) || K.Gift==int(Gift1::Duck)) { Plop(); Sounds.Play(ESound::poof_new,.45,0.,1.15); }
        break;
    case What1::Poof:
        if(FVector::Dist2D(At,FVector(Game.Player().x,Game.Player().y,0.))<200.) { Hear(ESound::poof_new,.6); Cloud(At+FVector(0.,0.,.5),1.6,24); }
        break;
    }
    C.moments.clear();
    if(C.phase!=Phase1::None && C.id!=K.Id) {
        // A new one. It looks towards where they are.
        FVector Mid=FVector::ZeroVector; for(const auto& One:All) Mid+=One.Value; if(All.Num()) Mid/=All.Num();
        K.Id=C.id; K.Yaw=FMath::Atan2(Mid.Y-At.Y,Mid.X-At.X); K.Off[0]=K.Off[1]=-1.; K.By[0]=K.By[1]=-1; K.Shot=-1; K.Boom=99.; K.Fold=9.; K.Gift=0;
        for(auto* Each:K.Tints) if(Each) Each->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.86f,.89f,.95f));
    }
    if(C.phase==Phase1::Gift && K.Gift!=int(C.gift)) {
        // Open!
        K.Gift=int(C.gift); K.Boom=0.;
        const FVector Out=At+FVector(0.,0.,Top+.1); Burst(Out,90,FLinearColor(1.f,.84f,.25f,1.f),2.8,8.); for(const auto& One:All) Burst(Out,30,Tint1(One.Key),3.6,7.);
        Hear(ESound::chest_open,.9); Sounds.Play(ESound::fanfare_hero,bank::Right()?.18:.5); Hear(ESound::kids_yay,.6); Lore.Confetti=FMath::Max(Lore.Confetti,2.6); Cast2.Cheer=1.8;
        if(C.gift==Gift1::Swap || C.gift==Gift1::Duck) { Plop(); Sounds.Play(C.gift==Gift1::Duck?ESound::duck_quack:ESound::boing,.6); }
    }

    // A giant only as high as the ceiling lets him. His steps are heard from afar, and those of the little one squeak.
    if(C.phase==Phase1::Gift && C.gift==Gift1::Swap && Dt>0.) for(const auto& One:All) {
        const int Who=One.Key&7; const FVector& P=One.Value; double& Room1=K.Room[Who];
        const double Up=(Game.Roof(P.X,P.Y,P.Z+1.)-P.Z-.15)/1.42, Goal=FMath::Clamp(Up,.8,4.); Room1=Goal<Room1?FMath::Max(Goal,Room1-Dt*9.):FMath::Min(Goal,Room1+Dt*3.);
        const double Size1=SamenTall(Who,1.), Moved=FVector::Dist2D(P,K.Feet[Who]); K.Feet[Who]=P; if(Moved>3. || P.Z-Game.Floor(P.X,P.Y,P.Z+.5)>.25) continue;
        K.Strides[Who]+=Moved; if(K.Strides[Who]<Step1*FMath::Sqrt(Size1)) continue; K.Strides[Who]=0.;
        const double L=SamenNear(P,Size1>1.6?120.:30.,Pan); const bool bMine=Who==S.Link.slot;
        if(Size1>1.6) { if(bEars && L>.02) Sounds.Play(ESound::landing_thud,.42*L,Pan,.62); Cloud(P+FVector(0.,0.,.05),.8,5); if(!bTest && L>.05) Wreck.Jolt=FMath::Max(Wreck.Jolt,(bMine?.16:.40*L)*FMath::Min(1.,Size1-1.6)); }
        else if(Size1<.75 && bEars && L>.02) Sounds.Play(ESound::pop,.16*L,Pan,2.1);
    }
    // ---- The chest itself. After it opened it stands there for a moment, and is gone with a plop.
    K.Boom+=Dt; K.Fold+=Dt; K.Knock=FMath::Max(0.,K.Knock-Dt*2.2);
    const bool bFalls=C.phase==Phase1::Falls && Age>=0., bStands=C.phase==Phase1::Stands || C.phase==Phase1::Opens, bAfter=C.phase==Phase1::Gift && K.Boom<Schat::Shows;
    const FVector Eye=Camera->GetComponentLocation()*.01; const bool bSeen=(bFalls || bStands || bAfter) && FVector::Dist2D(Eye,At)<700.;
    if(bSeen && !K.Body) {
        K.Body=Bring(this,TEXT("/Game/Samen/SM_SchatKist.SM_SchatKist")); K.Lid=Bring(this,TEXT("/Game/Samen/SM_SchatDeksel.SM_SchatDeksel")); for(int i=0;i<2;i++) K.Locks[i]=Bring(this,TEXT("/Game/Samen/SM_SchatSlot.SM_SchatSlot"),&K.Tints[i]);
        if(auto* Like=Cast<UStaticMeshComponent>(Canopy); Like && Like->GetStaticMesh()) { K.Chute=Bring(this,*Like->GetStaticMesh()->GetPathName()); if(K.Chute) for(int i=0;i<Like->GetNumMaterials();i++) K.Chute->SetMaterial(i,Like->GetMaterial(i)); }      // his own parachute
        for(int i=0;i<2;i++) if(K.Tints[i] && K.By[i]>=0) K.Tints[i]->SetVectorParameterValue(TEXT("Tint"),Tint1(K.By[i]));
    }
    Seen(K.Body,bSeen); Seen(K.Lid,bSeen); K.bUp=bSeen;
    if(!bSeen) { Seen(K.Chute,false); for(auto* Each:K.Locks) Seen(Each,false); }
    else {
        const double T=S.Clock, U=FMath::Clamp(Age/Schat::Drop,0.,1.);
        double High=0., Lean=0., Roll1=0., Tall=1., Lid1=0.;
        if(bFalls) { High=46.*FMath::Pow(1.-U,1.12); const double Out=FMath::Min(1.,(1.-U)*5.); Lean=7.*Out*FMath::Sin(T*1.7); Roll1=5.*Out*FMath::Sin(T*1.25+.8); }
        else if(C.phase==Phase1::Stands) {
            // It can hardly wait: every few seconds it hops.
            const double Beat1=FMath::Fmod(Age,2.6), Hop=Beat1<.42?FMath::Sin(Beat1/.42*UE_DOUBLE_PI):0.; High=.16*Hop; Roll1=6.*Hop*(int(Age/2.6)%2?1.:-1.); Lid1=9.*Hop;
            Tall=1.+.10*FMath::Sin(FMath::Clamp((Beat1-.42)*5.,0.,1.)*UE_DOUBLE_PI)*-1.;
            if(K.Fold<.5) Tall*=1.-.22*FMath::Sin(K.Fold*2.*UE_DOUBLE_PI);
        } else if(C.phase==Phase1::Opens) {
            const double P1=FMath::Clamp(Age/Schat::Lid,0.,1.), Wild=2.+8.*P1*P1; Roll1=Wild*FMath::Sin(T*37.); Lean=.6*Wild*FMath::Sin(T*29.+1.); High=.10*P1*FMath::Abs(FMath::Sin(T*17.)); Tall=1.+.13*P1+.05*FMath::Sin(T*23.)*P1; Lid1=8.*P1*FMath::Abs(FMath::Sin(T*31.));
        } else { const double Q=FMath::Min(1.,K.Boom*4.5); Lid1=112.*FMath::Sin(Q*UE_DOUBLE_PI*.5)*(1.+.16*FMath::Sin(Q*UE_DOUBLE_PI)); Tall=1.+.18*FMath::Exp(-K.Boom*5.)*FMath::Cos(K.Boom*21.); }
        // Somebody comes driving: it leaps over him.
        if(!bFalls) {
            bool bComes=false; const auto Nears=[&](const FVector& P,const FVector& V) { const FVector Off1=P-At; const double Near1=FVector::Dist2D(P+V*.35,At); bComes|=FMath::Abs(Off1.Z)<3. && (Near1<4.5 || Off1.Size2D()<4.5); };
            if(Game.active!=Foot && !Game.airborne) { const Pose& P=Game.Player(); Nears(FVector(P.x,P.y,P.z),FVector(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.)*P.speed); }
            for(int i=0;i<samen::Most;i++) if(const auto& B=S.Buddies[i]; B.bHere && B.bKnown && B.Now.mode!=samen::Mode::Foot) Nears(B.Real,FVector(B.Now.vx,B.Now.vy,0.));
            if(bComes && K.Dodge<.05) Hear(ESound::boing,.5,1.2);
            K.Dodge=bComes?FMath::Min(1.,K.Dodge+Dt*4.5):FMath::Max(0.,K.Dodge-Dt*2.6); const double Leap=FMath::Sin(K.Dodge*UE_DOUBLE_PI*.5); High+=4.2*Leap; Lean+=14.*Leap*FMath::Sin(T*9.);
        }
        Roll1+=9.*K.Knock*FMath::Sin(T*33.);
        const double Gone1=bAfter?FMath::Clamp((Schat::Shows-K.Boom)*3.,0.,1.):1., Whole=Big*FMath::Max(.01,FMath::Sin(Gone1*UE_DOUBLE_PI*.5));
        const FTransform Is(FRotator(Lean,FMath::RadiansToDegrees(K.Yaw),Roll1),(At+FVector(0.,0.,High))*100.,FVector(Whole*(2.-Tall),Whole*(2.-Tall),Whole*Tall));
        if(K.Body) K.Body->SetWorldTransform(Is);
        if(K.Lid) K.Lid->SetWorldTransform(FTransform(FRotator(Lid1,0.,0.),FVector(-49.,0.,74.))*Is);
        // The locks hang and swing; the one that is opened jumps off.
        for(int i=0;i<2;i++) if(auto* One=K.Locks[i]) {
            double& Off=K.Off[i]; if(Off>=0.) Off+=Dt;
            const FVector Hangs(55.5,i?40.:-40.,70.);
            if(Off<0.) { Seen(One,!bAfter); One->SetWorldTransform(FTransform(FRotator(0.,0.,(bFalls?14.:3.)*FMath::Sin(T*2.3+i*1.7)+Roll1*.6),Hangs)*Is); }
            else {
                const double Way=Off; const FVector Flies=Hangs+FVector(210.*Way,(i?120.:-120.)*Way,430.*Way-490.*Way*Way); const double Size1=FMath::Clamp((1.25-Way)*5.,0.,1.)*(1.+.7*FMath::Sin(FMath::Min(1.,Way*4.)*UE_DOUBLE_PI*.5));
                Seen(One,Size1>.01); if(Size1>.01) One->SetWorldTransform(FTransform(FRotator(Way*520.,Way*260.,0.),Flies,FVector(Size1))*Is);
            }
        }
        // The parachute: over it, and when it has landed it sinks down beside it.
        const bool bChute=bFalls || (C.phase==Phase1::Stands && K.Fold<1.1); Seen(K.Chute,bChute);
        if(K.Chute && bChute) {
            const double Open1=bFalls?FMath::Min(1.,.25+Age*1.6):1., Down=bFalls?0.:FMath::Clamp(K.Fold/1.1,0.,1.);
            K.Chute->SetWorldTransform(FTransform(FRotator(-72.*Down,0.,0.),FVector(-40.*Down,0.,-10.),FVector(Open1/Big*(1.-.35*Down),Open1/Big*(1.-.35*Down),(1.-.75*Down*Down)/Big))*Is);
        }
        // Light comes out of it, more and more.
        if(Dt>0. && S.Clock>K.Next) {
            K.Next=S.Clock+.04; const double P1=C.phase==Phase1::Opens?FMath::Clamp(Age/Schat::Lid,0.,1.):0.;
            const FVector Rim=Is.TransformPosition(FVector(R.FRandRange(-50.f,50.f),R.FRandRange(-80.f,80.f),76.))*.01;
            if(bAfter) { for(int k=0;k<3;k++) Effects.Emit(At+FVector(R.FRandRange(-.4f,.4f),R.FRandRange(-.6f,.6f),Top),FVector(R.FRandRange(-.5f,.5f),R.FRandRange(-.5f,.5f),R.FRandRange(2.5f,5.f)),FLinearColor(1.f,.85f,.3f,1.f),EIslandMask::Core,R.FRandRange(.7f,1.3f),.05,0.,3.2); }
            else if(R.FRand()<.25f+.75f*float(P1)) Effects.Emit(Rim,FVector(0.,0.,.4+2.6*P1),FLinearColor(1.f,.88f,.4f,1.f),EIslandMask::Halo,.7,.06+.12*P1,.02,0.);
            if(bFalls && R.FRand()<.5f) Effects.Emit(At+FVector(0.,0.,High),FVector(R.FRandRange(-.4f,.4f),R.FRandRange(-.4f,.4f),.6),FLinearColor(1.f,.85f,.3f,1.f),EIslandMask::Halo,1.6,.10,.02,0.);
        }
    }

    // ---- What is in it, for as long as it lasts.
    if(C.phase!=Phase1::Gift || Dt<=0.) return;
    const double Left=Schat::Lasts(C.gift)-Age;
    if(C.gift==Gift1::Party && Left>3.) {
        // The same rockets on every screen: they follow from the clock and the number of the chest.
        if(const int Shot=int(Age/.62); Shot!=K.Shot) {
            K.Shot=Shot; FRandomStream Luck(C.id*977+Shot*31+5); const double A=Luck.FRandRange(0.f,6.283f), Far=Luck.FRandRange(6.f,17.f);
            FHeavens::FShell Shell; Shell.From=At+FVector(FMath::Cos(A)*Far,FMath::Sin(A)*Far,0.); Shell.From.Z=FMath::Max(Shell.From.Z,Surface(Shell.From.X,Shell.From.Y)); Shell.Born=Game.time; Shell.Height=Luck.FRandRange(26.f,52.f); Shell.Seed=uint32(Luck.GetUnsignedInt())|1u; Shell.Size=.9;
            samenbrug::Whose(Shell,All.Num()?All[Shot%All.Num()].Key:0); if(Heavens.Shells.Num()<16) { Heavens.Shells.Add(Shell); Hear(ESound::firework_launch,.45,1.,240.); }
        }
    } else if(C.gift==Gift1::Trail && S.Clock>K.Quack) {
        // A rainbow behind everybody.
        K.Quack=S.Clock+.035; static constexpr uint32 Bow[]={0xff3b3b,0xff9a1f,0xffe02e,0x36d64a,0x2f8bff,0xa24bff};
        for(const auto& One:All) {
            // As close together when he runs or flies as when he walks.
            FVector& Last=K.Trace[One.Key&7]; const FVector Way=One.Value-Last; const int Many=Way.SizeSquared()<9.?FMath::Clamp(int(Way.Size()/.16),1,5):1; Last=One.Value;
            for(int n=0;n<Many;n++) for(int k=0;k<6;k++) Effects.Emit(One.Value-Way*(Many>1?double(n)/Many:0.)+FVector(0.,0.,1.35-.2*k),FVector::ZeroVector,Coat(Bow[k]).CopyWithNewOpacity(.85f),EIslandMask::Halo,1.7,.17,.03,0.);
        }
    } else if(C.gift==Gift1::Duck && S.Clock>K.Quack) {
        K.Quack=S.Clock+R.FRandRange(1.6f,3.4f); if(bEars && All.Num()) { const auto& One=All[R.RandRange(0,All.Num()-1)]; if(const double L=SamenNear(One.Value,60.,Pan); L>.02) Sounds.Play(ESound::duck_quack,.4*L,Pan,One.Key==S.Link.slot?1.:1.25); }
    } else if((C.gift==Gift1::Quick || C.gift==Gift1::Spring) && S.Clock>K.Quack) {
        // Stars from under their shoes.
        K.Quack=S.Clock+.05; for(const auto& One:All) { const bool bMine=One.Key==S.Link.slot; const auto& N=S.Buddies[One.Key&7].Now; const double Fast=bMine?FMath::Abs(Game.Player().speed):FMath::Sqrt(N.vx*N.vx+N.vy*N.vy); if(Fast>2. || (C.gift==Gift1::Spring && One.Value.Z-Game.Floor(One.Value.X,One.Value.Y,One.Value.Z+.5)>.5)) for(int k=0;k<2;k++) Effects.Emit(One.Value+FVector(0.,0.,.12),FVector(R.FRandRange(-.7f,.7f),R.FRandRange(-.7f,.7f),R.FRandRange(.2f,1.1f)),k?FLinearColor(1.f,.78f,.2f,1.f):Tint1(One.Key),EIslandMask::Core,.7,.07,0.,1.); }
    }
}

// Where it is, who already opened his lock, and what was in it.
void FSketch::SamenChest() const
{
    if(!Pawn->Samen || !Pawn->Samen->Link.In()) return;
    const FSamen& M=*Pawn->Samen; const auto& C=Pawn->Game.schat; const auto& K=M.Kist; const double Age=C.Age(Pawn->Game);
    const auto FaceOf=[&](int Who)->const samen::Face& { return Who==M.Link.slot?M.Link.face:M.Buddies[Who&7].Face; };
    if((C.phase==Phase1::Falls && Age>=0.) || C.phase==Phase1::Stands) {
        const Pose& P=Pawn->Game.Player(); const FVector Eye=Pawn->Camera->GetComponentLocation(), Ahead=Pawn->Camera->GetForwardVector();
        const double High=C.phase==Phase1::Falls?46.*FMath::Pow(1.-FMath::Clamp(Age/Schat::Drop,0.,1.),1.12):0., Away=FMath::Sqrt(FMath::Square(P.x-C.x)+FMath::Square(P.y-C.y));
        const FVector At=FVector(C.x,C.y,C.z+High+2.5)*100.; const bool bFront=FVector::DotProduct(At-Eye,Ahead)>50.; const FVector Flat=bFront?Canvas->Project(At):FVector::ZeroVector;
        double X=Flat.X/S,Y=Flat.Y/S; const bool bThere=bFront && X>90. && X<W-90. && Y>120. && Y<H-120.; const double In=glass::Slide(glass::Id(880,C.id),1.,7.,0.), Jump1=5.*Beat;
        if(!bThere) { const double Side1=FMath::Atan2(C.y-Eye.Y*.01,C.x-Eye.X*.01)-Pawn->ViewYaw; const bool bRight=FMath::Sin(Side1)>=0.; X=bRight?W-84.:84.; Y=H*.42; }
        const bool bClose=Away<9. && bThere; const double D=(bClose?62.:78.)*In;
        Stamp(Dash::Glow,X,Y,D*2.2,D*2.2,Ink(0xffc21a,float(.55+.2*Beat))); Disc(X,Y-Jump1*.5,D,White); Disc(X,Y-Jump1*.5,D-7.,Ink(0xffd23a)); Mark(Dash::Play::Chest,X,Y-2.-Jump1*.5,D*.70,D*.68);
        if(!bThere) Stamp(Dash::Nav,X+(X>X0?56.:-56.),Y-Jump1*.5,28.,28.,White,X>X0?90.:-90.);
        if(Away>25.) { Card(X,Y+D*.5+16.,84.,26.,White,12.); Label(FString::Printf(TEXT("%d M"),FMath::RoundToInt(Away/5.)*5),X,Y+D*.5+16.,16.,Navy,true,78.); }
        // The two locks: a face for each that is open, and an empty place that beats.
        if(C.phase==Phase1::Stands && (C.Locks() || bClose)) for(int i=0;i<2;i++) {
            const double Lx=X+(i?34.:-34.), Ly=Y-D*.5-34.; const int By=K.By[i];
            if(K.Off[i]>=0. && By>=0) { const double Pop=1.+.4*FMath::Exp(-K.Off[i]*7.); Kid(FaceOf(By),By,Lx,Ly,50.*Pop); }
            else { const double T1=FMath::Frac(Now*.9); Disc(Lx,Ly,48.,Ink(0x14213f,.85f)); Stamp(Dash::Ring,Lx,Ly,48.*(1.+.5*T1),48.*(1.+.5*T1),Faded(Lemon,1.-T1)); Mark(Dash::Play::Lock,Lx,Ly-1.,30.,32.); }
        }
    }
    if(C.phase==Phase1::Gift && Age>=0.) {
        // What it is: big for a moment, and then small with the time round it.
        const double Whole=Schat::Lasts(C.gift), Part=FMath::Clamp(1.-Age/Whole,0.,1.), Big1=1.-FMath::SmoothStep(2.2,2.9,Age), In=FMath::Min(1.,Age*4.), Pop=FMath::Sin(In*UE_DOUBLE_PI*.5)*(1.+.3*FMath::Sin(In*UE_DOUBLE_PI));
        const double X=X0, Y=FMath::Lerp(70.,H*.27,Big1), D=FMath::Lerp(62.,150.,Big1)*Pop;
        if(Big1>0.) { Stamp(Dash::Glow,X,Y,D*2.4,D*2.4,Ink(0xffd23a,float(.7*Big1))); }
        Disc(X,Y,D+12.,White); Disc(X,Y,D,Ink(0x2468d6)); Mark(Picture(C.gift),X,Y-2.,D*.74,D*.72,Beat*4.);
        if(Big1<.5) for(int i=0;i<24;i++) if(i<Part*24.) { const double A=-UE_DOUBLE_PI*.5+(i+.5)*UE_DOUBLE_PI/12.; Disc(X+FMath::Cos(A)*(D*.5+13.),Y+FMath::Sin(A)*(D*.5+13.),6.,Lemon); }
        if(Big1>.02) { Shout(Name(C.gift),X,Y+D*.5+44.,46.*Pop,Faded(Lemon,Big1),760.); }
    }
}
