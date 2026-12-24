// The other evenings of the stadium as they are seen and heard: monster trucks with a face, a giant ball, the stage where he plays the drums, tractor pulling,
// and the two matches that are played by others than children: the dinosaurs with scarves, and the skaters of the Christmas weeks. Where everything is and
// what happens is decided in IslandAvond.cpp and IslandVoetbal.cpp. The models: Tools/stadion/avond.py; there every number has the same name.
#include "IslandStadionShow.h"
#include "IslandDinoBody.h"
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TextureResource.h"
#include "IslandStadionSpelers.inl"

using namespace island;
namespace plekshow { void Write(FCanvas& Canvas,UTexture2D* Letters,const FString& Words,double X,double Y,double Size,const FLinearColor& Tint,double Most); }      // IslandPlek.cpp

namespace avondshow
{
enum EPart { Haai, DinoT, Hond, Wiel, Onder, Wrak0, Wrak1, Wrak2, Wrak3, Auto0, Auto1, Wieltje, Trek0, Trek1, Slee, Bak, Schakel, Pion, Hill, Sand, Ice, Snow, Stage, Drumkit, Stick, Keys, Mike, Scarf0, Scarf1, IceBall, BigBall, Cone, Parts_ };
struct FPart { const TCHAR* Name; int Room; bool bShadow; };
constexpr FPart Table[Parts_]={
    {TEXT("TruckHaai"),1,true},{TEXT("TruckDino"),1,true},{TEXT("TruckHond"),1,true},{TEXT("TruckWiel"),16,true},{TEXT("TruckOnder"),3,true},
    {TEXT("Wrak0"),3,true},{TEXT("Wrak1"),3,true},{TEXT("Wrak2"),3,true},{TEXT("Wrak3"),3,true},{TEXT("BalAuto0"),2,true},{TEXT("BalAuto1"),3,true},{TEXT("BalWiel"),24,true},
    {TEXT("Trekker0"),1,true},{TEXT("Trekker1"),1,true},{TEXT("Slee"),1,true},{TEXT("SleeBak"),1,true},{TEXT("Ketting"),8,false},{TEXT("Pionnen"),1,true},{TEXT("Heuvels"),1,true},{TEXT("Zand"),1,false},{TEXT("Ijs"),1,false},{TEXT("Sneeuwrand"),1,false},
    {TEXT("Podium"),1,true},{TEXT("DrumStel"),1,true},{TEXT("DrumStok"),2,false},{TEXT("Toetsen"),1,true},{TEXT("Microfoon"),2,true},{TEXT("DinoSjaal0"),8,false},{TEXT("DinoSjaal1"),8,false},{TEXT("IjsBal"),1,true},{nullptr,1,true},{TEXT("Straal"),8,false}};
constexpr double Bottom=Ground+.16;
const FTransform Away(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.0001));
FVector At(double X,double Y,double Z) { return FVector(PitchX+X,Y,Bottom+Z)*100.; }
FQuat Turned(double Yaw,double Pitch=0.,double Roll=0.) { return FQuat(FRotator(FMath::RadiansToDegrees(Pitch),FMath::RadiansToDegrees(Yaw),-FMath::RadiansToDegrees(Roll))); }
double Ease(double K) { K=FMath::Clamp(K,0.,1.); return K*K*(3.-2.*K); }
double To(double Now,double Aim,double Dt,double Rate) { return Now+(Aim-Now)*(1.-FMath::Exp(-Dt*Rate)); }

// ---- The dinosaurs that play football: which one stands where in the team, how large, and how thick its neck is for the scarf.
struct FBeast { dino::Breed Breed; const TCHAR* Mesh; double Size; const TCHAR* Neck; const TCHAR* Head; double Thick; };
constexpr int Breeds=6;
constexpr FBeast Beasts[Breeds]={
    {dino::Breed::Rex,TEXT("rex"),.40,TEXT("neck1"),TEXT("head"),.86},{dino::Breed::Klein,TEXT("klein"),1.62,TEXT("neck1"),TEXT("head"),.095},{dino::Breed::Baby,TEXT("baby"),2.25,TEXT("neck1"),TEXT("head"),.115},
    {dino::Breed::Tric,TEXT("tric"),.42,TEXT("chest"),TEXT("head"),.66},{dino::Breed::Stego,TEXT("stego"),.40,TEXT("neck1"),TEXT("head"),.46},{dino::Breed::Lang,TEXT("lang"),.18,TEXT("neck3"),TEXT("head"),.62}};
constexpr int Plays[voetbal::Eleven]={0,1,2,3,1,4,2,5};          // the goalkeeper first
constexpr int Wide=dino::MostBones*3, Each=Wide*4, High=voetbal::Men*2;
}
using namespace avondshow;

struct FAvondShow
{
    struct FRow { UInstancedStaticMeshComponent* Body=nullptr; TArray<FTransform> Now,Was; int Used=0; bool bShown=false; };
    FRow Rows[Parts_];
    TArray<UMaterialInstanceDynamic*> Beams; TArray<USpotLightComponent*> Lamps;
    double Floor=0.,Age=99.,Jump=0.,NextDust=0.,NextSmoke=0.,Sand_=0.,Flash=0.,Spark=0.,HitL=9.,HitR=9.; int Last=-1,Fill=0,Tune=-1,Hat=-1; bool bLast=false,bSeen=false;
    FVector Hop[16]; bool bHop=false;
    voetbal::Moment Crowd;
    // The animals.
    UTexture2D* Bones=nullptr; TArray<float> Bent; UInstancedStaticMeshComponent* Beast[Breeds]{}; TArray<int> Who[Breeds]; TArray<FTransform> Was[Breeds]; dino::Body Body[voetbal::Men]; bool bNew=true; double Roar=0.,Chirp=3.;

    void Clear() { for(FRow& R:Rows) R.Used=0; }
    void Add(int Part,const FTransform& Place) { FRow& R=Rows[Part]; if(R.Body && R.Used<R.Now.Num()) R.Now[R.Used++]=Place; }
    void Flush()
    {
        for(FRow& R:Rows) {
            if(!R.Body) continue;
            const bool bShow=R.Used>0; if(R.bShown!=bShow) { R.Body->SetVisibility(bShow); R.bShown=bShow; if(!bShow) for(FTransform& T:R.Was) T=Away; }
            if(!bShow) continue;
            bool bSame=true;
            for(int i=0;i<R.Now.Num();i++) {
                if(i>=R.Used) R.Now[i]=Away;
                // What turned up somewhere else does not smear over the picture.
                if(FVector::DistSquared(R.Now[i].GetLocation(),R.Was[i].GetLocation())>160000.) R.Was[i]=R.Now[i],bSame=false;
                bSame&=R.Now[i].Equals(R.Was[i],1.e-3f);
            }
            if(bSame && R.Now.Num()==1 && bLast) continue;                      // the floor, the hills, the stage: they stand still
            R.Body->BatchUpdateInstancesTransforms(0,R.Now,R.Was,true,true,true); R.Was=R.Now;
        }
        bLast=true;
    }
};

// Everything is made while the island is built and waits out of sight: an evening that begins costs no hiccup.
void FStadionShow::RaiseAvond()
{
    Avond=MakeShared<FAvondShow>(); auto& V=*Avond; auto& S=Pawn.Game.stadion;
    const auto Row=[&](UStaticMesh* Mesh,int Room,bool bShadow,int Floats2) {
        auto* Body=NewObject<UInstancedStaticMeshComponent>(&Pawn);
        Body->SetupAttachment(Pawn.GetRootComponent()); Body->SetMobility(EComponentMobility::Movable); Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Body->SetStaticMesh(Mesh); Body->SetHasPerInstancePrevTransforms(true); Body->SetNumCustomDataFloats(Floats2); Body->bAffectDistanceFieldLighting=false; Body->SetCastShadow(bShadow); if(!bShadow) Body->SetAffectDynamicIndirectLighting(false);
        TArray<FTransform> None; None.Init(Away,Room); Body->AddInstances(None,false,true,false);
        Body->SetCullDistance(42000.f); Body->RegisterComponent(); Body->SetVisibility(false);
        return Body;
    };
    const auto Load=[](const FString& Path) { return LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn|LOAD_Quiet); };
    for(int k=0;k<Parts_;k++) {
        auto* Mesh=Load(Table[k].Name?FString::Printf(TEXT("/Game/Stadion/SM_Stadion%s.SM_Stadion%s"),Table[k].Name,Table[k].Name):FString(TEXT("/Game/Plek/SM_PlekBal.SM_PlekBal")));
        if(!Mesh) { UE_LOG(LogTemp,Warning,TEXT("WESTHAVEN_AVOND_MISSING %s"),Table[k].Name); continue; }
        auto& R=V.Rows[k]; R.Body=Row(Mesh,Table[k].Room,Table[k].bShadow,0); R.Now.Init(Away,Table[k].Room); R.Was=R.Now;
        if(k==Cone) { R.Body->SetNumCustomDataFloats(0); if(auto* Skin=R.Body->CreateDynamicMaterialInstance(0)) V.Beams.Add(Skin); }
    }
    const auto Has=[&](std::initializer_list<int> Which) { for(int k:Which) if(!V.Rows[k].Body) return false; return true; };
    const auto Can=[&](Stadion::Show What,bool bYes) { if(bYes) S.evenings|=1u<<unsigned(What); };
    Can(Stadion::Show::Monster,Has({Haai,DinoT,Hond,Wiel,Onder,Wrak0,Wrak1,Wrak2,Wrak3,Hill,Sand}));
    Can(Stadion::Show::CarBall,Has({Auto0,Auto1,Wieltje,BigBall}));
    Can(Stadion::Show::Concert,Has({Stage,Drumkit,Stick,Keys,Mike}));
    Can(Stadion::Show::Pull,Has({Trek0,Trek1,Wiel,Wieltje,Slee,Bak,Schakel,Sand}));
    // The animals of the dinosaur island, smaller, with a scarf.
    bool bBeasts=Has({Scarf0,Scarf1});
    for(int b=0;b<Breeds;b++) {
        for(int i=0;i<voetbal::Men;i++) if(Plays[i%voetbal::Eleven]==b) V.Who[b].Add(i);
        auto* Mesh=Load(FString::Printf(TEXT("/Game/Generated/Dino/Meshes/SM_dino_%s.SM_dino_%s"),Beasts[b].Mesh,Beasts[b].Mesh));
        if(!Mesh) { bBeasts=false; continue; }
        V.Beast[b]=Row(Mesh,V.Who[b].Num(),true,7); V.Was[b].Init(Away,V.Who[b].Num());
        for(int n=0;n<V.Who[b].Num();n++) {
            const int i=V.Who[b][n]; const float Data[7]={float(FMath::Frac(.21+.37*i)),1.f,float(2*i),float(2*i+1),float(2*i),float(2*i+1),0.f};
            for(int d=0;d<7;d++) V.Beast[b]->SetCustomDataValue(n,d,Data[d],false);
        }
        V.Beast[b]->MarkRenderStateDirty();
    }
    Can(Stadion::Show::Dinos,bBeasts);
    bIce=Has({Ice,Snow,IceBall});
    // At the drums, and at the mouth of the tunnel the ride of the evening. Both are only there when their evening is on (IslandStadionAvond.cpp).
    Pawn.Game.spots.push_back({"stadion_drums",PitchX+avond::DrumX+.9,avond::DrumY,Bottom+avond::StageH,UE_DOUBLE_PI,0.});
    Pawn.Game.spots.push_back({"stadion_rijden",PitchX-4.2,-39.2,Ground+.16,UE_DOUBLE_PI*.5,0.});
}

void FStadionShow::HideAvond()
{
    if(!Avond || !Avond->bSeen) return;
    auto& V=*Avond; V.Clear(); V.Flush(); V.bSeen=false; V.bLast=false; V.Floor=0.; V.bHop=false; V.bNew=true;
    for(auto* B:V.Beast) if(B) B->SetVisibility(false);
    for(auto* L:V.Lamps) L->SetVisibility(false);
    if(Volk.Grass) Volk.Grass->SetVisibility(true);
}

// The match of the dinosaurs: the same match, played by others.
void FStadionShow::DrawDinos(const voetbal::Moment& M,double Dt)
{
    auto& V=*Avond; const auto& Match=Pawn.Game.stadion.match; auto& Sounds=Pawn.Sounds;
    if(!V.Bones) {
        V.Bones=UTexture2D::CreateTransient(Wide,High,PF_A32B32G32R32F); if(!V.Bones) return;
        V.Bones->SRGB=false; V.Bones->Filter=TF_Nearest; V.Bones->NeverStream=true; V.Bones->AddressX=V.Bones->AddressY=TA_Clamp; V.Bones->UpdateResource(); V.Bones->AddToRoot();
        V.Bent.SetNumZeroed(Each*High);
        for(auto* B:V.Beast) if(B) for(int m=0;m<B->GetNumMaterials();m++) if(auto* Coat=B->CreateDynamicMaterialInstance(m)) Coat->SetTextureParameterValue(TEXT("Bones"),V.Bones);
        for(int i=0;i<voetbal::Men;i++) V.Body[i].Make(Beasts[Plays[i%voetbal::Eleven]].Breed);
    }
    if(!V.Bones->GetResource()) return;
    const bool bNew=V.bNew; V.bNew=false;
    const auto Flat=[](double,double) { return Bottom; };
    const dino::Body::Ground Floor=Flat;
    using voetbal::Do;
    const bool bFeast=Match.phase==voetbal::Phase::Goal || Match.phase==voetbal::Phase::Cup;
    for(int b=0;b<Breeds;b++) {
        const FBeast& Kind=Beasts[b]; auto* Row=V.Beast[b]; if(!Row) continue;
        TArray<FTransform> Now; Now.Init(Away,V.Who[b].Num());
        for(int n=0;n<V.Who[b].Num();n++) {
            const int i=V.Who[b][n]; const auto& S=M.who[size_t(i)]; auto& B=V.Body[i]; const Do Doing=Do(S.doing); const double Luck=FMath::Frac(.137+i*.618034), T=Pawn.Game.time+Luck*20.;
            dino::Place P; P.x=PitchX+S.x; P.y=S.y; P.z=Bottom+double(S.z); P.yaw=S.yaw; P.scale=Kind.Size*(.94+.12*Luck); P.speed=S.speed;
            P.watching=true; P.look={PitchX+M.bx,M.by,Bottom+M.bz};
            dino::Feel F; const bool bGlad=Doing==Do::Cheer || Doing==Do::Hug || Doing==Do::Clap || Doing==Do::Wave || Doing==Do::Lift || (bFeast && S.speed<1.);
            F.happy=bGlad?1.:.25; F.dance=bGlad?1.:0.; F.alert=.5; F.open=Doing==Do::Shoot || Doing==Do::Dive?.7:bGlad?.45+.45*FMath::Sin(T*5.):S.speed>4.?.3:0.; F.roar=bGlad && FMath::Fmod(T,5.)<1.3?1.:0.; F.sit=Doing==Do::Lie?1.:0.;
            if(bNew) B.Forget();
            B.Step(P,F,FMath::Min(Dt,.05),Floor);
            float* Line=V.Bent.GetData()+i*2*Each;
            FMemory::Memcpy(Line+Each,Line,Each*sizeof(float)); B.Export(Line);
            FTransform Place(FRotator(0.,-90.+FMath::RadiansToDegrees(P.yaw),0.),FVector(P.x,P.y,P.z)*100.,FVector(P.scale));
            FQuat Over=FQuat::Identity;
            if(FMath::Abs(S.tilt)>.002) { const double Side=double(S.tilt)*FMath::Cos(double(S.yaw))>0.?1.:-1.; Over=FQuat(FVector(-Side,0.,0.),.62*FMath::Abs(double(S.tilt))); Place.SetRotation(Over*Place.GetRotation()); }
            if(Pawn.InLens(FVector(P.x,P.y,P.z),1.6,.5,0.)) Place.SetScale3D(FVector(.001));
            Now[n]=Place;
            if(bNew || FVector::DistSquared(Place.GetLocation(),V.Was[b][n].GetLocation())>90000. || V.Was[b][n].GetScale3D().X<.01) { FMemory::Memcpy(Line+Each,Line,Each*sizeof(float)); V.Was[b][n]=Place; }
            // The scarf sits round the neck and goes with it.
            const auto Joint=[&](const TCHAR* Name) { const int J=B.Find(TCHAR_TO_ANSI(Name)); const auto& R=dino::Skeleton(Kind.Breed).joint[FMath::Max(0,J)]; const dino::V3 W=B.World(FMath::Max(0,J),{R.x,R.y,R.z}); return FVector(W.x,W.y,W.z); };
            const FVector A=Joint(Kind.Neck), H=Joint(Kind.Head), Foot2(P.x,P.y,P.z); const FVector Along=(H-A).GetSafeNormal();
            const FVector Where=Foot2+Over.RotateVector(FMath::Lerp(A,H,.38)-Foot2);
            if(Place.GetScale3D().X>.01) V.Add(i<voetbal::Eleven?Scarf0:Scarf1,FTransform(Over*FRotationMatrix::MakeFromXZ(Along,FVector::UpVector).ToQuat(),Where*100.,FVector(Kind.Thick*P.scale/.10)));
            // Large feet on the grass.
            if(Kind.Size<.7) for(int k=0;k<B.falls;k++) if(Dt>0. && S.speed>2.) Pawn.Effects.Emit(FVector(B.fallAt[k].x,B.fallAt[k].y,Bottom+.05),FVector(0.,0.,.5),FLinearColor(.24f,.34f,.10f,.35f),EIslandMask::Smoke,.5,.16,.5,.2);
        }
        if(!Row->IsVisible()) Row->SetVisibility(true);
        Row->BatchUpdateInstancesTransforms(0,Now,V.Was[b],true,true,true); V.Was[b]=Now;
    }
    float* Copy=new float[size_t(V.Bent.Num())]; FMemory::Memcpy(Copy,V.Bent.GetData(),V.Bent.Num()*sizeof(float));
    V.Bones->UpdateTextureRegions(0,1,new FUpdateTextureRegion2D(0,0,0,0,Wide,High),Wide*16,16,reinterpret_cast<uint8*>(Copy),[](uint8* Old,const FUpdateTextureRegion2D* Region) { delete[] reinterpret_cast<float*>(Old); delete Region; });
    // They are to be heard as well.
    V.Chirp-=Dt; V.Roar-=Dt;
    if(bFeast && V.Roar<=0.) { V.Roar=4.; Sounds.Play(ESound::dino_glad,.7); Sounds.Play(ESound::dino_roar,.35,0.,1.35); }
    else if(V.Chirp<=0.) { V.Chirp=2.5+3.*FMath::Frac(Pawn.Game.time*.71); static const ESound Calls[]={ESound::dino_chirp,ESound::dino_peep,ESound::dino_snort,ESound::dino_song}; Sounds.Play(Calls[int(Pawn.Game.time*1.7)&3],.28,.5*FMath::Sin(Pawn.Game.time),1.15); }
}

void FStadionShow::AnimateAvond(double Dt)
{
    if(!Avond) return;
    auto& Game=Pawn.Game; auto& S=Game.stadion; auto& A=S.arena; auto& V=*Avond; auto& Sounds=Pawn.Sounds; auto& Effects=Pawn.Effects; auto& Dice=Effects.Random;
    // The ice lies there in the weeks round Christmas, and whenever the father turned Christmas on.
    { const unsigned Bit=1u<<unsigned(Stadion::Show::Ice); if(bIce && Game.kerst.Dressed()) S.evenings|=Bit; else S.evenings&=~Bit; }
    const bool bIceNow=S.show==Stadion::Show::Ice, bArena=A.kind!=avond::Kind::None;
    const FVector Eye=Pawn.Camera->GetComponentLocation()*.01, Right=Pawn.Camera->GetRightVector();
    const bool bNear=FVector2D::Distance({Eye.X,Eye.Y},{PitchX,0.})<330.;
    if(!S.open || !S.here || !bNear || !(bArena || (bIceNow && S.Busy()) || S.show==Stadion::Show::Dinos)) { A.words.clear(); HideAvond(); if(!S.Busy()) { bFace=false; Hide(Live); Act(Double,voetbal::Shape(),0.,false); } return; }
    V.bSeen=true; V.Clear();
    const Pose& P=Game.Player(); const double T=Game.time, Night=1.-Game.weather.Daylight(), Wet=Game.weather.rain;
    const auto Play=[&](ESound Which,double Gain,double X,double Y,double Z,double Rate=1.) {
        const FVector To2=FVector(PitchX+X,Y,Bottom+Z)-Eye; const double Far=To2.Size(), Loud=Gain/(1.+FMath::Square(Far/30.)); if(Loud>.01) Sounds.Play(Which,Loud,.75*FVector::DotProduct(To2/FMath::Max(1.,Far),Right),Rate);
    };
    const auto Else=[&](ESound Which,ESound Other) { return Sounds.Has(Which)?Which:Other; };
    const auto World=[&](double X,double Y,double Z) { return FVector(PitchX+X,Y,Bottom+Z); };
    V.Floor=FMath::Clamp(V.Floor+Dt/1.4,0.,1.);
    const double Rise=bArena?A.rise:Ease(V.Floor);

    // ---- The ground of this evening.
    const bool bSand=A.kind==avond::Kind::Monster || A.kind==avond::Kind::Pull;
    if(bSand) V.Add(Sand,FTransform(FQuat::Identity,At(0.,0.,-.03+.042*Rise)));
    if(A.kind==avond::Kind::Monster) V.Add(Hill,FTransform(FQuat::Identity,At(0.,0.,.008),FVector(1.,1.,FMath::Max(.002,Rise))));
    if(A.kind==avond::Kind::Pull) V.Add(Pion,FTransform(FQuat::Identity,At(0.,0.,.012),FVector(1.,1.,FMath::Max(.002,Rise))));
    if(bIceNow && S.Busy()) { V.Add(Ice,FTransform(FQuat::Identity,At(0.,0.,-.03+.040*Rise))); V.Add(Snow,FTransform(FQuat::Identity,At(0.,0.,0.),FVector(1.,1.,FMath::Max(.002,Rise)))); }
    if(Volk.Grass) { const bool bBlades=!bSand && !bIceNow; if(Volk.Grass->IsVisible()!=bBlades) Volk.Grass->SetVisibility(bBlades); }

    // ---- What drives.
    const auto Dust=[&](double X,double Y,double Z,int Count,double Wild) {
        const FLinearColor Tone=Game.weather.white>.4?FLinearColor(.9f,.93f,.97f,.30f):bSand?FLinearColor(.40f,.26f,.15f,Wet>.3?.10f:.34f):FLinearColor(.30f,.40f,.14f,.20f);
        for(int i=0;i<Count;i++) { const double B=Dice.FRandRange(0.f,6.283f), Q=Dice.FRandRange(.3,1.)*Wild; Effects.Emit(World(X+.4*FMath::Cos(B),Y+.4*FMath::Sin(B),Z+.15),FVector(Q*FMath::Cos(B),Q*FMath::Sin(B),Dice.FRandRange(.3,1.3)),Tone,EIslandMask::Smoke,Dice.FRandRange(.8,1.7),Dice.FRandRange(.25,.5),1.5,.05,Dice.FRandRange(-1.,1.)); }
    };
    const auto Smoke=[&](const FVector& Where,const FVector& Up2,double Dark,double Size) { const float C=float(.38-.33*Dark); Effects.Emit(Where,Up2,FLinearColor(C,C,C,float(.20+.45*Dark)),EIslandMask::Smoke,1.1+Dark,Size,1.2+1.6*Dark,-.35,Dice.FRandRange(-1.,1.)); };
    V.NextDust-=Dt; V.NextSmoke-=Dt; const bool bDust=V.NextDust<=0. && Dt>0., bSmoke=V.NextSmoke<=0. && Dt>0.; if(bDust) V.NextDust=.055; if(bSmoke) V.NextSmoke=.07;
    double Motor=0.,MotorRate=1.;
    const auto Hear=[&](const avond::Rig& R,double Loud,double Rate) { const double Far=FVector::Dist(World(R.x,R.y,1.),Eye), G=Loud/(1.+FMath::Square(Far/24.)); if(G>Motor) { Motor=G; MotorRate=Rate; } };
    for(int i=0;i<A.rigCount;i++) {
        const avond::Rig& R=A.rigs[size_t(i)];
        const FTransform Under(Turned(R.yaw,R.pitch,R.roll),At(R.x,R.y,R.z)); const FQuat Yaw=Turned(R.yaw);
        // Four wheels on the ground, or hanging when it flies: the good side out.
        const auto Wheels=[&](int Part,const FTransform& On,double Ax,double Bx,double Half,double HalfB,double Rad,double RadB,double Made,double Turn,double Behind) {
            for(int k=0;k<4;k++) {
                const bool bFront=k<2; const double Side=k%2?-1.:1., X=bFront?Ax:Bx, Y=Side*(bFront?Half:HalfB), W=bFront?Rad:RadB;
                const FQuat Rolls(FVector(0.,1.,0.),Side*R.way/W), Out=Side>0.?FQuat::Identity:FQuat(FVector::UpVector,PI);
                FTransform One(FQuat(FVector::UpVector,bFront?Turn:Behind)*Out*Rolls,FVector(X,Y,W-(R.air?.14:0.))*100.,FVector(W/Made));
                V.Add(Part,One*On);
            }
        };
        // On its hind wheels it turns about the axle behind.
        const auto Reared=[&](double Axle,double High2) { const FVector Hub(Axle*100.,0.,High2*100.); const FQuat Q(FRotator(FMath::RadiansToDegrees(R.rear),0.,0.)); return FTransform(Q,Hub-Q.RotateVector(Hub)); };
        if(A.kind==avond::Kind::Monster) {
            const FTransform Frame=Reared(-1.75,.85)*Under;
            Wheels(Wiel,Frame,1.75,-1.75,1.20,1.20,.85,.85,.85,R.steer,-.5*R.steer);
            V.Add(Onder,Frame);
            const FQuat Lean(FRotator(FMath::RadiansToDegrees(-R.squat*.10),0.,-FMath::RadiansToDegrees(R.lean))); const FVector Mid(0.,0.,130.);
            V.Add(Haai+R.look%3,FTransform(Lean,Mid-Lean.RotateVector(Mid)+FVector(0.,0.,(R.squat*.8+(R.step<0 && !R.air?.012*FMath::Sin(T*43.+i):0.))*100.))*Frame);
            Hear(R,R.step>=0?.55:.16,.62+.05*FMath::Abs(R.speed)+(R.air?.35:0.));
            if(bDust && !R.air && FMath::Abs(R.speed)>3.) Dust(R.x-1.9*FMath::Cos(R.yaw),R.y-1.9*FMath::Sin(R.yaw),R.z,R.speed>12.?2:1,1.+.06*FMath::Abs(R.speed));
            if(bSmoke && (R.step>=0 || i==int(T*3.)%3)) for(double Side:{-1.,1.}) Smoke((Frame.TransformPosition(FVector(-170.,Side*65.,320.)))*.01,FVector(-1.*FMath::Cos(R.yaw),-1.*FMath::Sin(R.yaw),2.2),R.step>=0 && R.rear>.02?.8:.25,.16);
        } else if(A.kind==avond::Kind::CarBall) {
            const FTransform Frame=Reared(-.86,.34)*Under;
            Wheels(Wieltje,Frame,.86,-.86,.70,.70,.34,.34,.34,R.steer,0.);
            V.Add(R.team?Auto1:Auto0,FTransform(FQuat(FRotator(0.,0.,-FMath::RadiansToDegrees(R.lean*1.2))),FVector(0.,0.,R.squat*40.))*Frame);
            Hear(R,.24,.75+.06*FMath::Abs(R.speed));
        } else if(A.kind==avond::Kind::Pull) {
            const FTransform Frame=Reared(-1.45,.92)*Under;
            for(int k=0;k<4;k++) {
                const bool bFront=k<2; const double Side=k%2?-1.:1., W=bFront?.46:.918, Slip=A.sled.by==i && !bFront?1.+1.4*A.sled.box:1.;
                const FQuat Rolls(FVector(0.,1.,0.),Side*R.way*Slip/W), Out=Side>0.?FQuat::Identity:FQuat(FVector::UpVector,PI);
                V.Add(bFront?Wieltje:Wiel,FTransform(FQuat(FVector::UpVector,bFront?R.steer:0.)*Out*Rolls,FVector(bFront?1.72:-1.45,Side*(bFront?.80:.95),W)*100.,FVector(bFront?W/.34:W/.85))*Frame);
            }
            V.Add(R.look%2?Trek1:Trek0,FTransform(FQuat::Identity,FVector(0.,0.,R.squat*30.+(R.step<0?.6*FMath::Sin(T*39.+i):0.)))*Frame);
            const bool bPulls=A.sled.by==i; Hear(R,bPulls?.75:R.step>=0?.3:.12,bPulls?1.25+.35*A.sled.box:.6+.05*FMath::Abs(R.speed));
            if(bSmoke) for(int k=0;k<(bPulls?4:1);k++) Smoke(Frame.TransformPosition(FVector(-10.+100.*(k%2)-30.,(k/2?-62.:62.),206.))*.01,FVector(0.,0.,bPulls?5.5:1.5),bPulls?.55+.4*A.sled.box:.2,bPulls?.26:.13);
            if(bDust && bPulls) for(double Side:{-1.,1.}) { const FVector W=Frame.TransformPosition(FVector(-190.,Side*95.,25.))*.01; for(int k=0;k<2;k++) Effects.Emit(W,FVector(-FMath::Cos(R.yaw)*Dice.FRandRange(4.,9.),-FMath::Sin(R.yaw)*Dice.FRandRange(4.,9.)+Dice.FRandRange(-1.,1.),Dice.FRandRange(1.,4.)),FLinearColor(.24f,.14f,.07f,.9f),EIslandMask::Leaf,.8,.07,0.,9.,9.); }
        }
    }
    if(Motor>.01) Sounds.Hold(A.kind==avond::Kind::Monster?ESound::engine_v8:A.kind==avond::Kind::Pull?ESound::engine_f1:ESound::engine_small,Motor,FMath::Clamp(A.kind==avond::Kind::Pull?MotorRate*.55:MotorRate,.4,2.));

    // ---- The wrecks: they get flat, but never disappear.
    for(int i=0;i<A.wreckCount;i++) {
        const avond::Wreck& W=A.wrecks[size_t(i)]; const double Flat=Ease(W.flat), Tall=FMath::Lerp(1.,.36,Flat), Wide2=1.+.10*Flat;
        V.Add(Wrak0+W.look%4,FTransform(Turned(W.yaw,.03*FMath::Sin(i*7.)*Flat,.04*FMath::Cos(i*5.)*Flat),At(W.x,W.y,W.hop-(1.-Rise)*1.7),FVector(Wide2,Wide2,Tall)));
        if(bSmoke && W.since<2.5 && W.flat>.5 && i%3==int(T*9.)%3) Smoke(World(W.x+1.6*FMath::Cos(W.yaw),W.y+1.6*FMath::Sin(W.yaw),.7),FVector(0.,0.,1.2),.1,.2);
    }

    // ---- The giant ball.
    if(A.kind==avond::Kind::CarBall) {
        const auto& B=A.ball; const FQuat Q(B.qx,B.qy,B.qz,B.qw); FVector Size(avond::BallR);
        // It gives a little where it is hit: along whichever of its own axes stands upright now.
        if(B.squash>.01) { const FVector Up2=Q.UnrotateVector(FVector::UpVector).GetAbs(); const int Axis=Up2.X>Up2.Y && Up2.X>Up2.Z?0:Up2.Y>Up2.Z?1:2; for(int k=0;k<3;k++) Size[k]*=k==Axis?1.-.20*B.squash:1.+.10*B.squash; }
        V.Add(BigBall,FTransform(Q,At(B.x,B.y,B.z*FMath::Max(.02,Rise)-avond::BallR*.18*B.squash),Size));
        if(bDust && B.z<avond::BallR+.1 && FMath::Square(B.vx)+FMath::Square(B.vy)>60.) Dust(B.x,B.y,0.,1,1.);
    }

    // ---- The sled, its box of weights that creeps forward, and the chain to whoever pulls.
    if(A.kind==avond::Kind::Pull) {
        const auto& D=A.sled; const FTransform On(Turned(D.yaw,.012*D.box),At(D.x,D.y,-(1.-Rise)*2.8));
        V.Add(Slee,On); V.Add(Bak,FTransform(FQuat(FRotator(FMath::RadiansToDegrees(FMath::Atan2(.3,5.6)),0.,0.)),FVector(-2.2+3.9*D.box,0.,.46+.30*D.box)*100.)*On);
        FVector From=On.TransformPosition(FVector(305.,0.,62.)), To2=From+On.GetRotation().RotateVector(FVector(150.,0.,-52.));
        if(D.by>=0) {
            const bool bRig=D.by<avond::MostRigs; const int Who=D.by-avond::MostRigs;
            const double X=bRig?A.rigs[size_t(D.by)].x:A.him[size_t(Who)].x, Y=bRig?A.rigs[size_t(D.by)].y:A.him[size_t(Who)].y, Way=bRig?A.rigs[size_t(D.by)].yaw:A.him[size_t(Who)].yaw, Nose=bRig?2.4:A.him[size_t(Who)].nose;
            To2=At(X-Nose*FMath::Cos(Way),Y-Nose*FMath::Sin(Way),.62);
            if(bDust && FMath::Abs(D.x-V.Sand_)>.02) for(double Side:{-1.,1.}) { const FVector W=On.TransformPosition(FVector(-250.,Side*100.,10.))*.01; Effects.Emit(W,FVector(-1.,Side*.6,1.1),FLinearColor(.40f,.26f,.15f,Wet>.3?.1f:.36f),EIslandMask::Smoke,1.4,.4,1.8,.05); }
            if(FMath::Abs(D.x-V.Sand_)>.002) Sounds.Hold(Else(ESound::stadion_slee,ESound::road_roll),.4,.7+.5*D.box);
        }
        V.Sand_=D.x;
        const FVector Way=To2-From; const double Long=Way.Size()*.01; const int Links=FMath::Clamp(FMath::CeilToInt(Long),1,Table[Schakel].Room); const FQuat Turn=Way.Rotation().Quaternion();
        for(int k=0;k<Links;k++) { const double U=(k+.5)/Links, Sag=D.by>=0?0.:-.0; V.Add(Schakel,FTransform(Turn,From+Way*(double(k)/Links)+FVector(0.,0.,Sag*FMath::Sin(PI*U)),FVector(Long/Links,1.,1.))); }
    }

    // ---- The concert.
    if(A.kind==avond::Kind::Concert) Concert(Dt,Rise,Night); else for(auto* L:V.Lamps) if(L->IsVisible()) L->SetVisibility(false);
    if(!S.Busy() && A.kind!=avond::Kind::Concert) { Hide(Live); Act(Double,voetbal::Shape(),0.,false); }

    // ---- The two matches that others play: the animals, and the ball of the ice.
    const bool bGame=S.Busy() && S.match.phase!=voetbal::Phase::Empty;
    if(S.show==Stadion::Show::Dinos && bGame && S.change<.5) DrawDinos(S.match.Now(),Dt); else if(!V.bNew) { V.bNew=true; for(auto* B:V.Beast) if(B) B->SetVisibility(false); }
    if(bIceNow && bGame) {
        const auto M=S.match.Now(); V.Add(IceBall,FTransform(BallTurn,World(M.bx,M.by,M.bz+.012)*100.,FVector(voetbal::BallR)));
        // Powder from under the skates of whoever turns or stops, and the sound of it.
        if(bDust) for(int i=0;i<voetbal::Everyone;i++) { const auto& W=M.who[size_t(i)]; if(!W.on || W.speed<3.2 || Dice.FRand()>.22f) continue; Effects.Emit(World(W.x,W.y,.06),FVector(Dice.FRandRange(-1.,1.),Dice.FRandRange(-1.,1.),Dice.FRandRange(.5,1.6)),FLinearColor(.92f,.96f,1.f,.55f),EIslandMask::Spray,.5,.10,.3,4.); if(Dice.FRand()<.3f) Play(ESound::stadion_schaats,.35,W.x,W.y,0.,Dice.FRandRange(.9,1.1)); }
    }

    // ---- What happened: sound, dust, paper, light.
    V.Age+=Dt; const FVector Me(P.x,P.y,P.z);
    const auto Shells=[&](int Count,double Later) { for(int i=0;i<Count;i++) { const double Side=Count>3 || i%2?1.:-1.; Pawn.Heavens.Shells.Add({FVector(PitchX+Side*(88.+Dice.FRandRange(-6.,6.)),-40.+Dice.FRandRange(0.,80.),Ground+4.),T+Later+i*.33,48.+i%3*9.,uint32(1+Dice.RandRange(1,1<<28))}); ++Pawn.Heavens.Launched; } };
    const auto Cheer=[&](double Seconds) { Pawn.Plek.Cheer=FMath::Max(Pawn.Plek.Cheer,Seconds); };
    bool bStrain=false;
    for(const avond::Word& W:A.words) {
        const bool bHis=W.who>=avond::MostRigs;
        switch(W.what) {
        case avond::Says::Go: Play(ESound::boost_whoosh,.5,W.x,W.y,W.z,.7); Cheer(2.); break;
        case avond::Says::Crunch: {
            Play(Else(ESound::stadion_plet,W.hard>.8?ESound::crunch_big:ESound::crunch_mid),1.1,W.x,W.y,W.z,Dice.FRandRange(.9,1.1)); Play(ESound::glass_smash,.4,W.x,W.y,W.z); Dust(W.x,W.y,.2,5,2.6); Cheer(1.4);
            static const FLinearColor Bits[]={{.75f,.76f,.78f,1.f},{.70f,.10f,.06f,1.f},{.10f,.30f,.62f,1.f},{.9f,.62f,.06f,1.f}};
            for(int i=0;i<16;i++) { const double B=Dice.FRandRange(0.f,6.283f), Q=Dice.FRandRange(1.5,5.5); Effects.Emit(World(W.x,W.y,.9),FVector(Q*FMath::Cos(B),Q*FMath::Sin(B),Dice.FRandRange(2.,6.)),Bits[i&3],EIslandMask::Paper,1.5,Dice.FRandRange(.04,.10),0.,8.5,Dice.FRandRange(-14.,14.)); }
            break; }
        case avond::Says::Land: Play(ESound::landing_thud,FMath::Min(1.,.2+.12*W.hard),W.x,W.y,W.z,.85); Dust(W.x,W.y,W.z,6,1.5+.4*W.hard); if(W.hard>4.) Cheer(2.); break;
        case avond::Says::Big: Sounds.Play(ESound::crowd_cheer,.55); Sounds.Play(ESound::chime_star,.5); Dust(W.x,W.y,W.z,8,3.); Cheer(4.); Shells(2,.2); V.Age=0.; V.Jump=W.hard; break;
        case avond::Says::Horn: Play(ESound::horn_truck,.45,W.x,W.y,W.z,1.1); break;
        case avond::Says::Bump: Play(ESound::bumper_bonk,FMath::Min(1.,.3+.08*W.hard),W.x,W.y,W.z,Dice.FRandRange(.9,1.1)); break;
        case avond::Says::Boing: Play(ESound::boing,FMath::Min(.9,.12+.05*W.hard),W.x,W.y,W.z,FMath::Clamp(.95-.02*W.hard,.6,1.)); if(W.hard>8.) Cheer(1.2); break;
        case avond::Says::Goal: case avond::Says::Theirs:
            Sounds.Play(Else(ESound::stadion_toeter,ESound::horn_boat),W.what==avond::Says::Goal?.55:.3); Sounds.Play(ESound::crowd_cheer,W.what==avond::Says::Goal?.7:.35); Cheer(W.what==avond::Says::Goal?6.:3.); V.Age=0.;
            if(W.what==avond::Says::Goal) { Shells(5,.2); Pawn.Lore.Confetti=FMath::Max(Pawn.Lore.Confetti,3.); }
            for(int i=0;i<30;i++) { const double B=Dice.FRandRange(-1.2f,1.2f)+(W.x>0.?PI:0.), Q=Dice.FRandRange(2.,9.); Effects.Emit(World(W.x,W.y,1.2),FVector(Q*FMath::Cos(B),Q*FMath::Sin(B),Dice.FRandRange(2.,8.)),Colour(W.x>0.?0:1,0,i%2),EIslandMask::Paper,2.2,.07,0.,4.,Dice.FRandRange(-10.,10.)); }
            break;
        case avond::Says::Cup: Sounds.Play(ESound::fanfare_hero,.6); Sounds.Play(Else(ESound::stadium_roar,ESound::crowd_cheer),.9); Sounds.Play(ESound::chime_win,.6); Cheer(12.); Pawn.Lore.Confetti=FMath::Max(Pawn.Lore.Confetti,7.); FeastFire(); break;
        case avond::Says::Hook: Play(ESound::metal_clank,.8,W.x,W.y,W.z,.8); Cheer(1.5); V.Age=99.; break;
        case avond::Says::Strain: bStrain=true; break;
        case avond::Says::Off: Play(ESound::landing_thud,.5,W.x,W.y,W.z,.8); if(bHis) { Sounds.Play(ESound::crowd_cheer,.5); Sounds.Play(ESound::chime_star,.45); Shells(2,.2); } Cheer(4.); V.Age=0.; V.Jump=W.hard; break;
        case avond::Says::Full: Sounds.Play(ESound::crowd_cheer,.6); Sounds.Play(ESound::kids_yay,.5); Shells(4,.1); Cheer(6.); if(A.kind==avond::Kind::Concert) V.Spark=2.6; V.Age=0.; V.Jump=W.hard; break;
        case avond::Says::Beep: Play(ESound::radio_beep,.12,W.x,W.y,W.z,1.3); break;
        default: break;
        }
    }
    A.words.clear();
    // His own big wheels throw smoke and earth as well while he pulls.
    if(bStrain && A.sled.by>=avond::MostRigs && bSmoke) { const double C=FMath::Cos(P.yaw), D=FMath::Sin(P.yaw); Smoke(FVector(P.x+.6*C,P.y+.6*D,P.z+2.3),FVector(0.,0.,4.5),.45+.5*A.sled.box,.24); for(double Side:{-1.,1.}) Effects.Emit(FVector(P.x-1.7*C-Side*.9*D,P.y-1.7*D+Side*.9*C,P.z+.2),FVector(-C*6.,-D*6.,Dice.FRandRange(1.,3.5)),FLinearColor(.24f,.14f,.07f,.9f),EIslandMask::Leaf,.8,.08,0.,9.,9.); }
    // After a cup his own face on the big screen.
    if(!S.Busy()) {
        bFace=A.feast>0. && A.cups>0 && bNear; bReplay=false;
        if(bFace && (NextFrame-=Dt)<=0.) { NextFrame=FMath::Max(NextFrame+1./24.,0.); const double B=P.yaw+.35*FMath::Sin(T*.7); const FVector Head=Me+FVector(0.,0.,Game.active==Foot?1.12:1.6); const double Far=Game.active==Foot?2.1:5.5; Shoot(Head+FVector(FMath::Cos(B)*Far,FMath::Sin(B)*Far,.02+(Game.active==Foot?0.:.5)),Head+FVector(0.,0.,.03),44.); }
    }
    V.Flush();
}

// The stage: he sits at the drums or stands where he likes, two children sing, one plays the keys, the others dance in front of it. On the beat
// of the clock everybody hears the same.
void FStadionShow::Concert(double Dt,double Rise,double Night)
{
    auto& Game=Pawn.Game; auto& S=Game.stadion; auto& A=S.arena; auto& V=*Avond; auto& Sounds=Pawn.Sounds; auto& Effects=Pawn.Effects; auto& Dice=Effects.Random;
    const double Beat=A.Beat(), Tact=FMath::Frac(Beat), Deck=avond::StageH*Rise, T=Game.time; const Pose& P=Game.Player();
    V.Add(Stage,FTransform(FQuat::Identity,At(0.,0.,0.),FVector(1.,1.,FMath::Max(.002,Rise))));
    if(Rise>.6) {
        const double Kick=V.Flash*.006;
        V.Add(Drumkit,FTransform(Turned(UE_DOUBLE_PI),At(avond::DrumX,avond::DrumY,Deck+.028+Kick)));
        V.Add(Keys,FTransform(Turned(UE_DOUBLE_PI),At(35.4,-5.2,Deck+.006),FVector(1.,1.,1.045))); V.Add(Mike,FTransform(Turned(0.),At(32.15,-1.9,Deck+.006))); V.Add(Mike,FTransform(Turned(0.),At(32.15,2.3,Deck+.006)));
    }
    const FVector Eye=Pawn.Camera->GetComponentLocation()*.01; const double Far=FVector::Dist(Eye,FVector(PitchX+avond::DrumX,0.,Bottom+2.)), Loud=1./(1.+FMath::Square(Far/70.));
    const auto Else=[&](ESound Which,ESound Other) { return Sounds.Has(Which)?Which:Other; };
    // ---- The band: sixteen bars in eight pieces of two (Tools/stadion/geluid.py), each begun on the beat, so that his drums always fit. Without them five bells play it.
    if(Sounds.Has(ESound::stadion_band)) {
        static const ESound Parts[8]={ESound::stadion_band,ESound::stadion_band_b,ESound::stadion_band_c,ESound::stadion_band_d,ESound::stadion_band_e,ESound::stadion_band_f,ESound::stadion_band_g,ESound::stadion_band_h};
        const int Part=int(Beat/8.); const auto Once=[&](auto& From) { if constexpr(requires { From.Shared(Parts[0],1.); }) From.Shared(Parts[Part&7],.75*Loud); else From.Play(Parts[Part&7],.75*Loud); };
        if(Part!=V.Tune) { V.Tune=Part; if(Beat-Part*8.<.16) Once(Sounds); }          // he came in halfway: with the next piece it joins in
    } else if(int(Beat*2.)!=V.Tune) {
        V.Tune=int(Beat*2.); static const int Tune[32]={0,-1,2,-1,4,4,2,-1,5,-1,4,-1,2,-1,-1,-1,0,-1,2,-1,4,4,7,-1,5,4,2,-1,0,-1,-1,-1}, Low[4]={0,-3,-7,-5};
        static const int Steps[8]={0,2,4,5,7,9,11,12}; const int N=Tune[V.Tune&31]; if(N>=0) Sounds.Play(ESound::piano_note,.5*Loud,.2,FMath::Pow(2.,Steps[N&7]/12.));
        if(V.Tune%4==0) Sounds.Play(ESound::piano_note,.5*Loud,-.2,FMath::Pow(2.,(Low[V.Tune/16&3]-12)/12.));
    }
    // ---- His drums, each at the moment that is right (IslandAvond.cpp: Drum).
    V.HitL+=Dt; V.HitR+=Dt; V.Flash=FMath::Max(0.,V.Flash-Dt*6.);
    // His foot keeps time on the hi-hat by itself as long as he plays: whatever he hits, it is music.
    if(const int Half=int(Beat*2.); Half!=V.Hat) { if(V.Hat>=0 && Half==V.Hat+1 && A.hits>.12 && Sounds.Has(ESound::stadion_d_hihat)) Sounds.Play(ESound::stadion_d_hihat,(Half%2?.42:.26)*Loud,.18); V.Hat=Half; }
    int Which=0;
    while(A.Strike(Which)) {
        struct FHit { ESound Real,Old; double Rate; }; static const FHit Hits[]={{ESound::stadion_d_bas,ESound::ball_kick,.55},{ESound::stadion_d_snaar,ESound::crunch_small,1.5},{ESound::stadion_d_tom1,ESound::ball_kick,1.05},{ESound::stadion_d_tom2,ESound::ball_kick,.8},{ESound::stadion_d_bekken,ESound::metal_clank,1.7}};
        const FHit& H=Hits[FMath::Clamp(Which,0,4)]; const bool bReal=Sounds.Has(H.Real); Sounds.Play(bReal?H.Real:H.Old,(Which==4?.6:.9)*Loud,Which==2?-.2:Which==3?.25:0.,bReal?1.:H.Rate);
        if(Which) { if(Which==1 || Which==3) V.HitL=0.; else V.HitR=0.; }
        V.Flash=1.; V.Last=Which;
        for(int i=0;i<(Which==4?9:4);i++) { const double B=Dice.FRandRange(0.f,6.283f); Effects.Emit(FVector(PitchX+avond::DrumX-.5,Dice.FRandRange(-.4,.4),Bottom+Deck+.9),FVector(1.6*FMath::Cos(B)-1.,1.6*FMath::Sin(B),Dice.FRandRange(1.5,4.)),i%2?FLinearColor(1.f,.62f,.08f,1.f):FLinearColor(1.f,1.f,.95f,1.f),EIslandMask::Halo,.55,.05,0.,4.5); }
    }
    // Fountains of sparks along the front in the big moments.
    V.Spark=FMath::Max(0.,V.Spark-Dt);
    if(V.Spark>0. && Dt>0.) for(int k=0;k<6;k++) for(int i=0;i<2;i++) Effects.Emit(FVector(PitchX+avond::StageX0+.4,-9.+k*3.6,Bottom+Deck+.1),FVector(Dice.FRandRange(-.7,.7),Dice.FRandRange(-.7,.7),Dice.FRandRange(5.,8.5)),FLinearColor(1.f,Dice.FRandRange(.55,.9),.2f,1.f),EIslandMask::Core,Dice.FRandRange(.6,1.1),.045,0.,8.);

    // ---- He himself at the drums: his double plays, with two sticks in its hands.
    using IslandSpelers::EPas; using voetbal::Do;
    if(S.drums) {
        Dress(Double,false);
        const auto& L=IslandSpelers::Rows[int(EPas::Druml)]; const auto& R=IslandSpelers::Rows[int(EPas::Drumr)];
        const double Long=FMath::Min(L.Frames,R.Frames)/30.; const bool bLeft=V.HitL<V.HitR; const double Since2=FMath::Min(V.HitL,V.HitR);
        // The sound is already there: the stick starts a moment before it lands.
        Double.Act.Force=Since2<Long-.12?int(bLeft?EPas::Druml:EPas::Drumr):int(EPas::Drumrust); Double.Act.ForceAt=Since2<Long-.12?(Since2+.05)*30.:T*30.;
        voetbal::Shape Me; Me.x=float(avond::DrumX); Me.y=float(avond::DrumY); Me.z=float(Deck+.02); Me.yaw=float(UE_DOUBLE_PI); Me.doing=uint8(Do::Stand); Me.on=true; Me.speed=0.f;
        Act(Double,Me,Dt,Double.Body[1]!=nullptr);
        for(int k=0;k<2;k++) {
            // Where the hands of those movements are (Tools/stadion/passen.py: RUST, SLAG): to the side, forward, up.
            const double H=k?V.HitR:V.HitL, Down=H<.05?1.:FMath::Clamp(1.-(H-.05)/.18,0.,1.), Side=k?-1.:1.;
            const double Fx=FMath::Lerp(.215,.255,Down), Fz=FMath::Lerp(.735,.615,Down)+.02+Deck;
            // He looks to -x: his left hand is on the side of +y.
            const FVector Hand=At(avond::DrumX-Fx,avond::DrumY+Side*.170,Fz); const FQuat Aim=Turned(UE_DOUBLE_PI+Side*-.35,FMath::Lerp(.75,-.12,Down));
            V.Add(Stick,FTransform(Aim,Hand));
        }
    } else { Double.Act.Force=-1; Act(Double,voetbal::Shape(),0.,false); }

    // ---- The others. Nobody stands in his way: who is close to him steps aside.
    auto& M=V.Crowd; int Seat=0;
    for(int i=0;i<voetbal::Men;i++) {
        auto& W=M.who[size_t(i)]; FActor& Who=Live.Actors[i]; double X=0.,Y=0.,Z=0.,Yaw=0.; Who.Force=-1; W=voetbal::Shape(); W.on=true;
        if(i==1) { X=36.0; Y=-5.2; Z=Deck; Yaw=UE_DOUBLE_PI; Who.Force=int(EPas::Toets); }
        else if(i==4) { X=32.45; Y=-1.9; Z=Deck; Yaw=UE_DOUBLE_PI; Who.Force=int(EPas::Zing); }
        else if(i==12) { X=32.45; Y=2.3; Z=Deck; Yaw=UE_DOUBLE_PI; Who.Force=int(EPas::Zing); }
        else {
            const int Row=Seat/5, In=Seat%5; ++Seat; X=26.4-Row*2.5+.5*FMath::Sin(i*3.7); Y=(In-2)*3.1+(Row%2?1.5:0.)+.5*FMath::Cos(i*5.1); Yaw=.25*FMath::Sin(i*2.3);
            const int Bar=int(Beat/8.)+i; Who.Force=A.hits>.35 || A.feast>0.?(Bar%3?int(EPas::Juich):int(EPas::Dans)):(Bar%4==0?int(EPas::Zwaai):Bar%4==1?int(EPas::Klap):int(EPas::Dans));
        }
        if(Who.Force>=0) { const auto& R=IslandSpelers::Rows[Who.Force]; const double Bars=FMath::Max(1.,FMath::RoundToDouble(R.Frames/30.*avond::Bpm/60.)); Who.ForceAt=FMath::Frac(Beat/Bars+(i%2)*.5)*R.Frames; }
        // He is wide in a ride.
        FVector& Hop=V.Hop[i]; if(!V.bHop) Hop=FVector::ZeroVector;
        const double Dx=PitchX+X+Hop.X-P.x, Dy=Y+Hop.Y-P.y, Room=Z>.1?.75:Game.active==Foot?.95:Game.Ride().length*.5+1.5, Close=FMath::Sqrt(Dx*Dx+Dy*Dy); const bool bFar=P.z>Bottom+Z+1.9 || P.z<Bottom+Z-1.5;
        if(!bFar && Close<Room) Hop+=FVector(Dx,Dy,0.)/FMath::Max(.05,Close)*FMath::Min(Room-Close,Dt*(Game.active==Foot?3.2:9.));
        else { const FVector Home=Hop*FMath::Exp(-Dt*.8); if(bFar || FMath::Sqrt(FMath::Square(PitchX+X+Home.X-P.x)+FMath::Square(Y+Home.Y-P.y))>Room+.1) Hop=Home; }
        W.x=float(X+Hop.X); W.y=float(Y+Hop.Y); W.z=float(Z); W.yaw=float(Yaw); W.doing=uint8(Do::Cheer);
    }
    V.bHop=true;
    M.bx=float(S.drums || P.x-PitchX>28.?P.x-PitchX:32.4); M.by=float(S.drums?0.:P.y); M.bz=float(Deck+1.2);
    Draw(Live,M,Dt,Rise>.6);

    // ---- Beams of light over the stage that go with the beat, and two real lamps.
    const FLinearColor Hues[]={{1.f,.42f,.05f},{.10f,.45f,1.f},{1.f,.08f,.35f},{.15f,1.f,.45f}};
    const int Bar=int(Beat/4.); const double Dark=FMath::Clamp((Night-.15)*2.,0.,1.);
    if(Rise>.95) for(int k=0;k<Table[Cone].Room;k++) {
        const double Swing=.42*FMath::Sin(Beat*PI*.25+k*.8), Tip=.30+.22*FMath::Sin(Beat*PI*.125+k*1.9);
        V.Add(Cone,FTransform(FQuat(FRotator(180.-FMath::RadiansToDegrees(Tip)*(k%2?1.:-1.),0.,FMath::RadiansToDegrees(Swing))),At(avond::StageX0+.7,-8.8+k*2.51,8.7),FVector(2.6,2.6,11.)));
    }
    for(auto* Skin:V.Beams) if(Skin) { Skin->SetVectorParameterValue(TEXT("Tint"),FMath::Lerp(Hues[Bar&3],Hues[(Bar+1)&3],float(Ease(FMath::Frac(Beat/4.)*4.-3.)))); Skin->SetScalarParameterValue(TEXT("Power"),float((.05+.16*Dark)*(.55+.45*FMath::Exp(-Tact*3.)+.6*V.Flash))); }
    if(!V.Lamps.Num()) for(int k=0;k<2;k++) {
        auto* L=NewObject<USpotLightComponent>(&Pawn); L->SetupAttachment(Pawn.GetRootComponent()); L->SetMobility(EComponentMobility::Movable);
        L->SetWorldLocationAndRotation(At(28.5,k?7.5:-7.5,8.4),(At(37.,0.,1.8)-At(28.5,k?7.5:-7.5,8.4)).Rotation());
        L->SetIntensityUnits(ELightUnits::Candelas); L->SetAttenuationRadius(2600.f); L->SetInnerConeAngle(14.f); L->SetOuterConeAngle(38.f); L->SetCastShadows(false); L->SetVisibility(false); L->RegisterComponent(); V.Lamps.Add(L);
    }
    const bool bLamps=Dark>.05 && Rise>.9;
    for(int k=0;k<V.Lamps.Num();k++) { auto* L=V.Lamps[k]; if(L->IsVisible()!=bLamps) L->SetVisibility(bLamps); if(bLamps) { L->SetLightColor(FMath::Lerp(FLinearColor(1.f,.95f,.88f),Hues[(Bar+k*2)&3],.45f)); L->SetIntensity(float(Dark*(900.+700.*FMath::Exp(-Tact*3.)+900.*V.Flash))); } }
}

// The big screen on these evenings. Only pictures, stripes and figures: he cannot read, but he can count.
bool FStadionShow::ScreenAvond(FCanvas& Canvas,int Wide_,int High_,double Age)
{
    if(!Avond) return false;
    const auto& A=Pawn.Game.stadion.arena; const auto& V=*Avond;
    if(A.kind==avond::Kind::None || !Pawn.Game.stadion.here) return false;
    if(!Letters) PaintBack();
    const auto Fill=[&](double X,double Y,double W,double H,const FLinearColor& C) { FCanvasTileItem Item({X,Y},GWhiteTexture,{W,H},C); Item.BlendMode=SE_BLEND_Translucent; Canvas.DrawItem(Item); };
    if(bFace && Roll && Roll->GetResource()) { FCanvasTileItem Item({0.,0.},Roll->GetResource(),{double(Wide_),double(High_)},FLinearColor::White); Item.BlendMode=SE_BLEND_Opaque; Canvas.DrawItem(Item); return true; }
    Canvas.Clear(FLinearColor(.006f,.007f,.010f));
    const FLinearColor Gold(1.f,.52f,.012f,1.f), Dim(.10f,.11f,.13f,1.f), White(1.f,1.f,1.f,1.f);
    const auto Row=[&](int Have,int Of,double Y) { const double R=17.; for(int i=0;i<Of;i++) Fill(Wide_*.5+(i-(Of-1)*.5)*54.-R,Y-R,2.*R,2.*R,i<Have?Gold:Dim); };
    const double Beat=1.+.06*FMath::Abs(FMath::Sin(Age*6.));
    if(A.kind==avond::Kind::CarBall) {
        const double Half=Wide_*.5;
        for(int t=0;t<2;t++) {
            const FLinearColor One=Colour(t,0,0), Two=Colour(t,0,1); const double X=t?Half+22.:18., W=Half-40.;
            Fill(X,18.,W,High_-92.,One); for(int i=0;i<3;i++) Fill(t?X+W-28.-i*46.:X+8.+i*46.,18.,20.,High_-92.,Two);
            plekshow::Write(Canvas,Letters,FString::FromInt(A.score[t]),t?X+W*.36:X+W*.64,High_*.40,250.*(V.Age<4.?Beat:1.),t==0?White:Two,220.);
            for(int i=0;i<5;i++) Fill((t?X+W-20.-i*46.:X+20.+i*46.)-15.,High_-53.,30.,30.,i<A.score[t]?Gold:Dim);
        }
        return true;
    }
    if(A.kind==avond::Kind::Concert) {
        // Pillars that dance with the music, higher when he drums.
        const int N=28; const double W=double(Wide_)/N;
        for(int i=0;i<N;i++) {
            const double B=A.Beat()*PI, H=(.16+.20*FMath::Abs(FMath::Sin(B*.5+i*.9))+.16*FMath::Abs(FMath::Sin(B+i*2.3))+.44*A.hits*FMath::Exp(-2.2*FMath::Frac(A.Beat()))*(.6+.4*FMath::Sin(i*1.7)))*High_;
            const FLinearColor C=FLinearColor::LerpUsingHSV(FLinearColor(1.f,.35f,.02f),FLinearColor(1.f,.02f,.5f),float(i)/N);
            for(double Y=0.;Y<H;Y+=20.) Fill(i*W+4.,High_-Y-16.,W-8.,15.,Y>High_*.66?White:C);
        }
        Row(A.stars,4,34.);
        return true;
    }
    if(A.kind==avond::Kind::Pull) {
        // How far: a road of eight pieces that fills up, with the metres above it.
        const double Far2=A.sled.by>=0?A.sled.gone:V.Age<9.?A.last:0., U=FMath::Clamp(Far2/avond::FullPull,0.,1.), X0=40., W=Wide_-80.;
        for(int i=0;i<8;i++) { const FLinearColor C=FLinearColor::LerpUsingHSV(FLinearColor(.10f,.62f,.10f),FLinearColor(1.f,.04f,.02f),i/7.f); const double K=FMath::Clamp(U*8.-i,0.,1.); Fill(X0+i*W/8.+4.,High_-84.,W/8.-8.,58.,Dim); if(K>0.) Fill(X0+i*W/8.+4.,High_-84.,(W/8.-8.)*K,58.,C); }
        plekshow::Write(Canvas,Letters,FString::FromInt(FMath::RoundToInt(Far2)),Wide_*.5,High_*.36,(U>=1.?Beat:1.)*230.,U>=1.?Gold:White,Wide_*.7);
        return true;
    }
    // Monster trucks: how far his jump was; between jumps five lamps on the way to the cup.
    if(V.Age<6.) plekshow::Write(Canvas,Letters,FString::Printf(TEXT("%d M"),FMath::RoundToInt(V.Jump)),Wide_*.5,High_*.42,240.*Beat,Gold,Wide_*.8);
    else {
        // Tracks of big wheels that roll by.
        for(int k=0;k<2;k++) for(int i=-1;i<14;i++) { const double X=FMath::Fmod(Age*90.,72.)+i*72., Y=k?High_*.30:High_*.62; for(int j=0;j<4;j++) Fill(X+j*9.*(k?1.:-1.),Y-34.+j*17.,34.,13.,FLinearColor(1.f,.42f,.02f,1.f)); }
    }
    Row(A.stars,5,High_-34.);
    return true;
}

bool FStadionShow::Moving() const { return bReplay || bFace || (Avond && Pawn.Game.stadion.here && Pawn.Game.stadion.arena.kind!=avond::Kind::None); }

// For the films: a child that joins in with whatever goes on here. Gives the direction it wants to go (IslandFilmTest.cpp holds the keys).
namespace stadionfilm
{
// The ball at his feet, for a film of a goal.
void Ball(Game& G)
{
    Stadion& S=G.stadion; auto& M=S.match; const Pose& P=G.Player(); M.ball.holder=voetbal::Men+S.me; M.ball.x=P.x-PitchX+.6; M.ball.y=P.y; M.ball.z=voetbal::BallR; M.ball.vx=M.ball.vy=M.ball.vz=0.; M.ball.to=-1; M.ball.net=M.ball.shot=false; M.ball.last=voetbal::Men+S.me;
}
double Play(Game& G,Control& Input,double Pace,double Dt)
{
    static double Late=0.; Late-=Dt; Input.go=Pace; Input.brake=0.; Input.jump=false;
    const Stadion& S=G.stadion; const Pose& P=G.Player(); const double X=P.x-PitchX; double Tx=0.,Ty=0.;
    if(S.arena.kind==avond::Kind::None) {
        const auto& M=S.match; const double Dir=S.team?-1.:1.; Tx=M.ball.x; Ty=M.ball.y;
        if(M.phase==voetbal::Phase::Cup) { Tx=M.cupX; Ty=M.cupY; if(M.bearer>=0) Input.go=0.; }
        else if(S.Has()) { Tx=Dir*52.; Ty=0.; if(Late<=0. && FVector2D::Distance({Tx,Ty},{X,P.y})<24.) { Input.jump=true; Late=1.5; } }
        else if(M.phase==voetbal::Phase::Penalties) { Tx=41.5; Ty=0.; if(FVector2D::Distance({Tx,Ty},{X,P.y})<1.3) { Input.go=0.; if(Late<=0.) { Input.jump=true; Late=1.4; } } }
    } else if(S.arena.kind==avond::Kind::CarBall) {
        const auto& B=S.arena.ball; Tx=B.x; Ty=B.y; if(X>B.x-1.) { Tx=B.x-9.; Ty=B.y+(P.y>B.y?5.:-5.); }
        if(P.speed>14.) { Input.go=0.; Input.brake=.3; }
    } else if(S.arena.kind==avond::Kind::Concert) {
        if(S.drums) { static double Beat=0.; Beat+=Dt; const int Eighth=int(Beat/.268); Input.go=Eighth%16==0?1.:0.; Input.brake=Eighth%4==0?1.:0.; Input.jump=Eighth%4==2; Input.steer=Eighth%8==5?-1.:Eighth%8==7?1.:0.; return 1.e9; }
        Tx=P.y<-11.?40.:avond::DrumX+1.; Ty=P.y<-11.?-9.:0.; if(G.nook>=0) Input.use=true;
    } else { Tx=X+14.; Ty=FMath::Abs(P.y)<8.?0.:P.y<0.?-19.:19.; if(X>44.) { Input.go=0.; Input.brake=1.; } }          // straight along his lane
    return FMath::Atan2(Ty-P.y,Tx-X);
}
}
