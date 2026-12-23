// The dinosaurs, drawn and heard. Where they are, what they do and how every bone lies is in IslandDino.cpp and IslandDinoBody.cpp;
// here that goes to the card, the way his dog and the gulls go there: one small texture, two rows for every animal, this picture
// and the one before. Also here: the eggs, the melon, the doors of the gate, the dust and the sounds, his seat and his picture.
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;

namespace dinoshow
{
constexpr int Wide=dino::MostBones*3, Each=Wide*4, High=Dinos::Count*2;
struct FKind { const TCHAR* Mesh; int First,Count; float Cull; };
constexpr FKind Kinds[]={
    {TEXT("rex"),Dinos::Rex,1,0.f},{TEXT("tric"),Dinos::Tric,2,0.f},{TEXT("stego"),Dinos::Stego,2,0.f},{TEXT("lang"),Dinos::Lang,2,0.f},
    {TEXT("klein"),Dinos::Klein,Dinos::Kleins,42000.f},{TEXT("ptero"),Dinos::Ptero,Dinos::Pteros,0.f},{TEXT("baby"),Dinos::Baby,Dinos::Babies,30000.f}};
FString MeshOf(const TCHAR* Id) { return FString::Printf(TEXT("/Game/Generated/Dino/Meshes/SM_dino_%s.SM_dino_%s"),Id,Id); }
const FTransform Away(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.0001));
FTransform Set(double X,double Y,double Z,double Yaw,double Size=1.) { return FTransform(FRotator(0.,-90.+FMath::RadiansToDegrees(Yaw),0.),FVector(X,Y,Z)*100.,FVector(Size)); }
double Ease(double K) { K=FMath::Clamp(K,0.,1.); return K*K*(3.-2.*K); }
}

// Things without bones: the melon, the eggs, the doors.
UInstancedStaticMeshComponent* AIslandPilot::DinoThing(const TCHAR* Id,int Count,float Cull)
{
    auto* Body=CastMesh(*dinoshow::MeshOf(Id),Count,Cull);
    if(!Body) return nullptr;
    for(int i=0;i<Count;i++) { const float Row[7]={.3f,1.f,-1.f,-1.f,-1.f,-1.f,0.f}; for(int d=0;d<7;d++) Body->SetCustomDataValue(i,d,Row[d],false); }
    Body->MarkRenderStateDirty();
    return Body;
}

bool AIslandPilot::DressDinos()
{
    auto& S=DinoShow;
    if(S.bTried) return S.Body[0]!=nullptr;
    S.bTried=true;
    DinoBones=UTexture2D::CreateTransient(dinoshow::Wide,dinoshow::High,PF_A32B32G32R32F);
    if(!DinoBones) return false;
    DinoBones->SRGB=false; DinoBones->Filter=TF_Nearest; DinoBones->NeverStream=true; DinoBones->AddressX=DinoBones->AddressY=TA_Clamp;
    DinoBones->UpdateResource();
    for(int k=0;k<UE_ARRAY_COUNT(dinoshow::Kinds);k++) {
        const auto& Kind=dinoshow::Kinds[k];
        auto* Body=S.Body[k]=CastMesh(*dinoshow::MeshOf(Kind.Mesh),Kind.Count,Kind.Cull);
        if(!Body) { UE_LOG(LogTemp,Warning,TEXT("WESTHAVEN_DINO_MISSING %s"),Kind.Mesh); continue; }
        for(int i=0;i<Kind.Count;i++) {
            const int Row=2*(Kind.First+i);
            const float Luck=float(FMath::Frac(.37*(Kind.First+i)));
            const float Data[7]={Luck,Kind.Count>2?.86f+.28f*Luck:1.f,float(Row),float(Row+1),float(Row),float(Row+1),0.f};
            for(int d=0;d<7;d++) Body->SetCustomDataValue(i,d,Data[d],false);
        }
        Body->MarkRenderStateDirty();
        for(int m=0;m<Body->GetNumMaterials();m++) if(auto* Coat=Body->CreateDynamicMaterialInstance(m)) Coat->SetTextureParameterValue(TEXT("Bones"),DinoBones);
    }
    const TCHAR* Things[]={TEXT("melon"),TEXT("egg"),TEXT("crack"),TEXT("shell"),TEXT("cap"),TEXT("door")};
    const int Many[]={1,Dinos::Babies,1,Dinos::Babies,1,2};
    for(int k=0;k<UE_ARRAY_COUNT(Things);k++) S.Thing[k]=DinoThing(Things[k],Many[k],k==5?90000.f:14000.f);
    S.Bent.SetNumZeroed(dinoshow::Each*dinoshow::High);
    return S.Body[0]!=nullptr;
}

void AIslandPilot::AnimateDinos(double Dt)
{
    auto& S=DinoShow; auto& All=Game.dinos;
    if(!DressDinos()) return;
    const Pose& P=Game.Player();
    const double Out=FMath::Sqrt(FMath::Square(P.x-dino::X)+FMath::Square(P.y-dino::Y));
    const FVector Lens2=Camera->GetComponentLocation()*.01;
    const double Seen=FMath::Min(Out,FVector::Dist2D(Lens2,FVector(dino::X,dino::Y,0.)));
    const bool Show=All.awake && !bGarage && !bDress && Seen<1500.;
    if(!Show) {
        if(S.bSeen) { for(auto* B:S.Body) if(B) B->SetVisibility(false); for(auto* B:S.Thing) if(B) B->SetVisibility(false); S.bSeen=false; }
        S.Heard=All.events; S.bNew=true;
        return;
    }
    if(!DinoBones || !DinoBones->GetResource()) return;
    const bool New=S.bNew || !S.bSeen; S.bNew=false;
    const bool Moves=Dt>0. || New;
    if(Moves) for(int k=0;k<UE_ARRAY_COUNT(dinoshow::Kinds);k++) {
        const auto& Kind=dinoshow::Kinds[k]; auto* Body=S.Body[k];
        if(!Body) continue;
        auto& Now=S.Now[k]; auto& Was=S.Was[k];
        Now.SetNum(Kind.Count);
        for(int i=0;i<Kind.Count;i++) {
            const int Who=Kind.First+i; const auto& B=All.all[size_t(Who)];
            float* Row=S.Bent.GetData()+Who*2*dinoshow::Each;
            FMemory::Memcpy(Row+dinoshow::Each,Row,dinoshow::Each*sizeof(float));
            B.body.Export(Row);
            const bool Here=B.breed!=dino::Breed::Baby || B.what==Dinos::Do::Crack || (All.hatched>>i&1)!=0;
            const auto& W=B.body.Where();
            Now[i]=Here?dinoshow::Set(W.x,W.y,W.z,W.yaw,B.scale):dinoshow::Away;
            // One that turned up somewhere else does not smear over the picture.
            if(New || Was.Num()!=Kind.Count || FVector::DistSquared(Now[i].GetLocation(),Was[i].GetLocation())>90000.) { FMemory::Memcpy(Row+dinoshow::Each,Row,dinoshow::Each*sizeof(float)); if(Was.Num()==Kind.Count) Was[i]=Now[i]; }
        }
        if(Was.Num()!=Kind.Count) Was=Now;
        Body->BatchUpdateInstancesTransforms(0,Now,Was,true,true,true);
        Was=Now;
    }
    if(Moves) {
        const int Size=S.Bent.Num();
        float* Copy=new float[size_t(Size)];
        FMemory::Memcpy(Copy,S.Bent.GetData(),Size*sizeof(float));
        auto* Part=new FUpdateTextureRegion2D(0,0,0,0,dinoshow::Wide,dinoshow::High);
        DinoBones->UpdateTextureRegions(0,1,Part,dinoshow::Wide*16,16,reinterpret_cast<uint8*>(Copy),[](uint8* Old,const FUpdateTextureRegion2D* Region) { delete[] reinterpret_cast<float*>(Old); delete Region; });
    }
    DinoThings(Dt,New);
    if(!S.bSeen) { for(auto* B:S.Body) if(B) B->SetVisibility(true); for(auto* B:S.Thing) if(B) B->SetVisibility(true); S.bSeen=true; }
    if(Dt>0.) { DinoFire(Dt); DinoSounds(Dt); DinoTalk(Dt); }
}

// The melon in the air, the eggs that wobble, crack and open, and the two doors.
void AIslandPilot::DinoThings(double Dt,bool bNew)
{
    using dinoshow::Set; using dinoshow::Ease;
    auto& S=DinoShow; auto& All=Game.dinos; const double T=Game.time;
    TArray<FTransform> Now[6];
    const auto& M=All.melon;
    Now[0].Add(M.flies?FTransform(FRotator(FMath::RadiansToDegrees(M.spin),20.,FMath::RadiansToDegrees(M.spin*.6)),FVector(M.x,M.y,M.z)*100.):dinoshow::Away);
    FTransform Cracked=dinoshow::Away,Cap=dinoshow::Away;
    const int Next=All.due;
    for(int i=0;i<Dinos::Babies;i++) {
        const dino::At E=All.Nest(i); const double X=E.X(),Y=E.Y(),Z=Terrain(X,Y)+.10,Way=.7+2.1*i;
        const bool Out=(All.hatched>>i&1)!=0, Busy=All.hatching==i, Open=Out || (Busy && All.crack>=1.7);
        // The one that is next rocks harder the warmer it is.
        const double Shake=(i==Next || Busy)?All.shake:0.;
        const FRotator Rock(4.+9.*Shake*FMath::Sin(T*17.),Way*57.3,(i-1)*5.+11.*Shake*FMath::Sin(T*21.+1.));
        const FTransform At(Rock,FVector(X,Y,Z+.02*Shake*FMath::Abs(FMath::Sin(T*19.)))*100.);
        const bool Lines=Busy && All.crack>=.8 && !Open;
        Now[1].Add(Open || Lines?dinoshow::Away:At);
        if(Lines) Cracked=At;
        Now[3].Add(Open?FTransform(FRotator(0.,Way*57.3,0.),FVector(X,Y,Z)*100.):dinoshow::Away);
        if(Busy && Open) {          // the lid flies off in an arch and falls beside the nest
            const double U=All.crack-1.7,Far=FMath::Min(U,1.05)*1.5,Up=FMath::Max(-.32,.42+3.6*U-4.9*U*U),A=Way+1.2;
            const double Lx=X+Far*FMath::Cos(A),Ly=Y+Far*FMath::Sin(A);
            Cap=FTransform(FRotator(FMath::Min(U,1.05)*330.,Way*57.3,40.*U),FVector(Lx,Ly,FMath::Max(Terrain(Lx,Ly)+.12,Z+Up))*100.);
        }
    }
    Now[2].Add(Cracked); Now[4].Add(Cap);
    // Heavy doors: slow to begin, and a little spring back at the end.
    {
        const double K=All.gate, Turn=100.*Ease(K)+(K>.8 && K<1.?3.*FMath::Sin((K-.8)/.2*PI):0.);
        const double Z=Terrain(dino::Gate.X(),dino::Gate.Y());
        for(double E:{-1.,1.}) Now[5].Add(FTransform(FRotator(0.,E<0.?Turn:180.-Turn,0.),FVector(dino::Gate.X()+E*Dinos::GateHalf,dino::Gate.Y(),Z)*100.));
    }
    for(int k=0;k<6;k++) if(auto* Body=S.Thing[k]) {
        auto& Was=S.ThingWas[k];
        if(bNew || Was.Num()!=Now[k].Num()) Was=Now[k];
        for(int i=0;i<Was.Num();i++) if(FVector::DistSquared(Was[i].GetLocation(),Now[k][i].GetLocation())>90000.) Was[i]=Now[k][i];
        bool Same=!bNew;
        for(int i=0;Same && i<Was.Num();i++) Same=Was[i].Equals(Now[k][i],1.e-4) && S.Rest[k]>1;
        S.Rest[k]=Same?S.Rest[k]:(Was.Num() && Was[0].Equals(Now[k][0],1.e-4) && Was.Last().Equals(Now[k].Last(),1.e-4)?S.Rest[k]+1:0);
        if(Same) continue;
        Body->BatchUpdateInstancesTransforms(0,Now[k],Was,true,true,true);
        Was=Now[k];
    }
}

// The torches, the spray under the falls and the mountain that smokes.
void AIslandPilot::DinoFire(double Dt)
{
    using Mask=EIslandMask;
    auto& S=DinoShow; auto& R=Effects.Random; const double T=Game.time;
    const auto Any=[&](double A,double B) { return double(R.FRandRange(float(A),float(B))); };
    const FVector Eye=Camera->GetComponentLocation()*.01;
    if(T>=S.NextFlame) {
        S.NextFlame=T+.055; double Crackle=0.;
        for(const FVector& Fire:DinoFires) {
            const double Far=FVector::Dist(Eye,Fire);
            if(Far>260. || (Far>90. && R.FRand()<.6f)) continue;
            Effects.Emit(Fire+FVector(Any(-.10,.10),Any(-.10,.10),Any(-.05,.05)),FVector(Any(-.12,.12),Any(-.12,.12),Any(.7,1.5)),FLinearColor(1.f,float(Any(.34,.62)),.08f,.85f),Mask::Core,Any(.28,.55),Any(.16,.28),-.24,0.,Any(-2.,2.));
            if(Far<60. && R.FRand()<.10f) Effects.Emit(Fire+FVector(0.,0.,.3),FVector(Any(-.4,.4),Any(-.4,.4),Any(1.2,2.4)),FLinearColor(1.f,.72f,.25f,1.f),Mask::Halo,Any(.7,1.4),Any(.012,.03),0.,-.3);
            Crackle=FMath::Max(Crackle,FMath::Square(FMath::Clamp(1.-Far/22.,0.,1.)));
        }
        S.Crackle=Crackle;
    }
    if(S.Crackle>.02) Sounds.Hold(ESound::fire_crackle,.30*S.Crackle);
    if(DinoSpray.X!=0. && T>=S.NextMist && FVector::Dist(Eye,DinoSpray)<320.) {
        S.NextMist=T+.05;
        const double Side=Any(-4.6,4.6);
        Effects.Emit(DinoSpray+FVector(Side,Any(-1.,1.),0.),FVector(Side*.35+Any(-.4,.4),Any(-2.6,-.4),Any(1.1,3.2)),FLinearColor(.94f,.98f,1.f,.17f),Mask::Spray,Any(1.2,2.4),Any(.7,1.4),Any(.7,1.3),1.1);
    }
    if(T>=S.NextAsh) {
        S.NextAsh=T+.55;
        const FVector Crater(dino::Volcano.X(),dino::Volcano.Y(),dino::Lava+14.);
        const float Ash=float(.26+.44*(1.-Game.weather.Night()));
        Effects.Emit(Crater+FVector(Any(-7.,7.),Any(-7.,7.),0.),FVector(Any(1.2,2.6),Any(.2,1.2),Any(5.,7.5)),FLinearColor(Ash,Ash*.97f,Ash*.95f,.34f),Mask::Smoke,Any(12.,17.),Any(7.,10.),Any(2.0,3.0),0.,Any(-.08,.08));
        if(FVector::Dist(Eye,Crater)<700.) for(int i=0;i<2;i++) Effects.Emit(Crater+FVector(Any(-9.,9.),Any(-9.,9.),-8.),FVector(Any(-3.,3.),Any(-3.,3.),Any(9.,17.)),FLinearColor(1.f,.42f,.08f,1.f),Mask::Core,Any(1.6,2.8),Any(.22,.5),0.,7.);
    }
    // Through the ford on wheels: a great splash where it goes in, and wings of water beside it as long as it drives there.
    const Pose& P=Game.Player(); const Model& Ride=Game.Ride(); const double Speed=FMath::Abs(P.speed);
    const bool In=Game.KindOf(Game.active)==Kind::Car && !Game.airborne && P.z<-.03 && (dino::Fords(P.x,P.y) || shape::Fords(P.x,P.y));
    if(In && Speed>1.5 && (!S.bFord || T>=S.NextFord)) {
        const bool Fresh=!S.bFord && Speed>4.; const double Power=FMath::Clamp(Speed/11.,.25,1.25);
        if(Fresh) Sounds.Play(ESound::splash_big,.22+.16*Power);
        S.NextFord=T+.033;
        const FVector Ahead(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.),Across(-Ahead.Y,Ahead.X,0.),Here(P.x,P.y,.06); const FLinearColor Tint(.78f,.92f,.96f,.62f);
        for(double Axle:{.5,-.5}) for(double D:{-1.,1.}) for(int i=0;i<(Fresh?9:1);i++) {
            const FVector From=Here+Ahead*(Axle*Ride.wheelbase+Any(-.3,.3))+Across*(D*Ride.width*.52),Flow=Ahead*Speed*.52+Across*(D*Power*Any(1.6,4.4))+FVector(0.,0.,Power*Any(1.5,3.6));
            Effects.Emit(From,Flow,Tint.CopyWithNewOpacity(.34f),Mask::Spray,Any(.4,.65),.24,.95,15.);
            for(int k=0;k<2;k++) Effects.Emit(From,Flow*Any(.8,1.2)+FVector(0.,0.,Any(.2,1.4)),Tint,Mask::Drop,Any(.45,.75),Any(.020,.048),.02,17.);
            if(Axle<0.) Effects.Emit(From-FVector(0.,0.,.03),Ahead*Speed*.12+Across*(D*Any(.3,.9)),Tint.CopyWithNewOpacity(.30f),Mask::Foam,Any(.8,1.4),.30,.9,0.);
        }
    }
    S.bFord=In;
    (void)Dt;
}

// Everything they tell: a sound from where it is, and what flies up there. A sound that is not there yet has a stand-in at another pitch.
void AIslandPilot::DinoSounds(double Dt)
{
    using Say=Dinos::Say; using N=ESound; using Mask=EIslandMask;
    auto& S=DinoShow; auto& All=Game.dinos; auto& R=Effects.Random;
    const FVector Eye=Camera->GetComponentLocation()*.01,Side=Camera->GetRightVector();
    const Pose& P=Game.Player();
    const auto Any=[&](double A,double B) { return double(R.FRandRange(float(A),float(B))); };
    const auto Sound=[&](N Which,N Else,const FVector& At,double Gain,double Reach,double Rate,double Instead) {
        const FVector To=At-Eye; const double Far=To.Size(), K=Gain*FMath::Square(FMath::Clamp(1.06-Far/Reach,0.,1.));
        if(K<.012) return;
        const bool Own=Sounds.Has(Which);
        Sounds.Play(Own?Which:Else,K,.75*FVector::DotProduct(To/FMath::Max(1.,Far),Side),Own?Rate:Instead);
    };
    const auto Dusts=[&](const FVector& At,double Size,int Count,FLinearColor Tint,double Lift) {
        for(int i=0;i<Count;i++) {
            const double A=(i+Any(0.,.8))*2.*PI/FMath::Max(1,Count);
            const FVector Go(FMath::Cos(A),FMath::Sin(A),0.);
            Effects.Emit(At+Go*Size*.45+FVector(0.,0.,.08),Go*Size*Any(1.1,1.9)+FVector(0.,0.,Lift*Any(.6,1.2)),Tint,Mask::Smoke,Any(.6,1.05),Size*Any(.26,.42),Size*Any(.5,.9),.25);
        }
    };
    if(All.events-S.Heard>32 || All.events<S.Heard) S.Heard=All.events-32<0?0:All.events-32;
    int Steps=0;
    for(;S.Heard<All.events;++S.Heard) {
        const auto& E=All.ring[size_t(S.Heard&31)];
        const FVector At(E.x,E.y,E.z);
        const double Far=FVector::Dist(At,Eye), Var=Any(-.05,.05);
        const bool Near=Far<90.;
        const double Small=E.who>=0?FMath::Clamp(All.all[size_t(E.who)].scale,.3,1.2):1., High=1.+(1.-Small)*.7;
        switch(E.what) {
        case Say::Roar: {
            // Measured: at 1.05 this was 3 dB louder than the biggest explosion. Small ears: now just below it.
            Sound(N::dino_roar,N::jet_engine,At,.72,260.,1.+Var*.4,.55);
            if(!Sounds.Has(N::dino_roar)) Sound(N::dino_roar,N::whale_song,At,.8,260.,1.,1.6);
            Sound(N::dino_step,N::volcano_rumble,At,.5,120.,.8,1.3);
            // Its breath blows leaves and dust away in front of it.
            const double Yaw=All.all[Dinos::Rex].yaw;
            for(int i=0;i<26 && Near;i++) Effects.Emit(At+FVector(FMath::Cos(Yaw),FMath::Sin(Yaw),-.35)*1.4+FVector(Any(-.6,.6),Any(-.6,.6),Any(-.7,.0)),FVector(FMath::Cos(Yaw+Any(-.32,.32)),FMath::Sin(Yaw+Any(-.32,.32)),Any(-.34,-.10))*Any(6.,15.),i%3?FLinearColor(.95f,.95f,.9f,.07f):FLinearColor(.36f,.62f,.16f,.95f),i%3?Mask::Smoke:Mask::Leaf,Any(.5,1.1),i%3?Any(.2,.5):Any(.05,.10),i%3?1.5:0.,i%3?.3:3.,Any(-6.,6.));
            break; }
        case Say::Glad: Sound(N::dino_glad,N::cow_moo,At,.75,200.,1.+Var,.62); for(int i=0;i<8 && Near;i++) Effects.Emit(At+FVector(Any(-.7,.7),Any(-.7,.7),Any(.6,1.4)),FVector(Any(-.6,.6),Any(-.6,.6),Any(1.,2.)),FLinearColor(1.f,.84f,.25f,1.f),Mask::Halo,Any(.6,1.1),Any(.06,.13),-.02,-.4); break;
        case Say::Hic: Sound(N::dino_hiccup,N::boing,At,.85,130.,1.+Var,.7); for(int i=0;i<5 && Near;i++) Effects.Emit(At+FVector(Any(-.2,.2),Any(-.2,.2),.1),FVector(Any(-.4,.4),Any(-.4,.4),Any(.9,1.6)),FLinearColor(.95f,.98f,1.f,.5f),Mask::Foam,Any(.9,1.5),Any(.08,.17),.05,-.5); break;
        case Say::Burp: Sound(N::dino_burp,N::duck_quack,At,.9,130.,1.,.45); if(Near) Dusts(At,.7,6,FLinearColor(.75f,.9f,.45f,.34f),.6); break;
        case Say::Snort: Sound(N::dino_snort,N::poof_new,At,.55*FMath::Lerp(.6,1.,Small),90.,High+Var,.62*High); if(Far<40.) Dusts(At,.45*Small,5,FLinearColor(.93f,.93f,.9f,.22f),.3); break;
        case Say::Bellow: Sound(N::dino_bellow,N::horn_boat,At,.95,220.,High+Var*.5,1.25*High); break;
        case Say::Song: Sound(N::dino_song,N::whale_song,At,.95,300.,High+Var*.4,.95*High); break;
        case Say::Chirp: Sound(N::dino_chirp,N::dolphin,At,.40,75.,1.+Var*2.,1.12+Var*2.); break;
        case Say::Screech: Sound(N::dino_screech,N::seagull,At,.60,190.,1.+Var*2.,.60+Var); break;
        case Say::Snap: {
            Sound(N::dino_crunch,N::crunch_small,At,1.,130.,1.,.8); Sound(N::splash_small,N::splash_small,At,.6,80.,.9,.9);
            for(int i=0;i<46;i++) Effects.Emit(At+FVector(Any(-.4,.4),Any(-.4,.4),Any(-.2,.2)),FVector(Any(-3.4,3.4),Any(-3.4,3.4),Any(-.4,4.2)),i%5==0?FLinearColor(.12f,.42f,.10f,1.f):FLinearColor(.95f,.12f,.14f,.95f),i%5==0?Mask::Paper:Mask::Core,Any(.7,1.3),Any(.05,.13),0.,9.8,Any(-9.,9.));
            break; }
        case Say::Chew: Sound(N::dino_crunch,N::crop_rustle,At,.42,60.,.85+Var,1.); if(E.who==Dinos::Rex && Far<45.) for(int i=0;i<5;i++) Effects.Emit(At+FVector(Any(-.3,.3),Any(-.3,.3),0.),FVector(Any(-.8,.8),Any(-.8,.8),Any(-.3,.8)),FLinearColor(.95f,.14f,.16f,.9f),Mask::Core,Any(.5,.9),Any(.04,.08),0.,9.8); break;
        case Say::Peep: Sound(N::dino_peep,N::dolphin,At,.62,55.,1.+Var*2.,1.65+Var*3.); break;
        case Say::Crack: Sound(N::egg_crack,N::crunch_small,At,.8,45.,1.,1.7); for(int i=0;i<int(6+22*E.size*E.size);i++) Effects.Emit(At+FVector(Any(-.15,.15),Any(-.15,.15),Any(0.,.3)),FVector(Any(-1.4,1.4),Any(-1.4,1.4),Any(.8,2.8)),i%4==0?FLinearColor(1.f,.86f,.35f,1.f):FLinearColor(.97f,.93f,.80f,1.f),i%4==0?Mask::Halo:Mask::Paper,Any(.6,1.2),Any(.025,.06),0.,i%4==0?1.5:9.,Any(-9.,9.)); break;
        case Say::Shake: Sound(N::egg_crack,N::wood_smash,At,.24+.2*E.size,30.,1.5,2.1); for(int i=0;i<4;i++) Effects.Emit(At+FVector(Any(-.25,.25),Any(-.25,.25),Any(.1,.5)),FVector(Any(-.2,.2),Any(-.2,.2),Any(.3,.8)),FLinearColor(1.f,.80f,.30f,.9f),Mask::Halo,Any(.8,1.4),Any(.05,.10),-.02,-.2); break;
        case Say::Step: {
            // Soft thunder underfoot, softer the further away; and the ground that comes up a little.
            if(Far>130. || ++Steps>5) break;
            const double Hard=FMath::Clamp(E.size,.1,2.6);
            Sound(N::dino_step,N::landing_thud,At,.16+.30*FMath::Min(1.5,Hard),36.+46.*Hard,FMath::Clamp(1.25-.2*Hard,.75,1.3)+Var,FMath::Clamp(.85-.15*Hard,.45,.9));
            const bool Wet=Terrain(E.x,E.y)<.25;
            if(Far<85. && Hard>.25) {
                if(Wet) for(int i=0;i<10;i++) { const double A=i*.63; Effects.Emit(At+FVector(FMath::Cos(A)*.4,FMath::Sin(A)*.4,.1),FVector(FMath::Cos(A)*Any(1.,2.4),FMath::Sin(A)*Any(1.,2.4),Any(1.2,3.)),FLinearColor(.9f,.97f,1.f,.6f),Mask::Spray,Any(.4,.8),Any(.12,.26),.4,9.5); }
                else Dusts(At,.55+.42*Hard,4+int(4*FMath::Min(1.5,Hard)),FLinearColor(.66f,.55f,.40f,float(.16+.07*Hard)),.35);
            }
            break; }
        case Say::Leaves: Sound(N::crop_rustle,N::crop_rustle,At,.4,60.,.9+Var,.9+Var); for(int i=0;i<7 && Far<110.;i++) Effects.Emit(At+FVector(Any(-.9,.9),Any(-.9,.9),Any(-.4,.4)),FVector(Any(-.6,.6),Any(-.6,.6),Any(-.6,.2)),FLinearColor(float(Any(.22,.42)),float(Any(.50,.68)),.14f,1.f),Mask::Leaf,Any(2.6,4.4),Any(.07,.14),0.,.9,Any(-4.,4.)); break;
        case Say::Throw: Sound(N::whoosh,N::whoosh,At,.5,40.,1.3,1.3); break;
        case Say::Gate: Sound(N::gate_creak,N::wood_smash,At,.85,95.,1.,.42); break;
        case Say::Whee: Sound(N::kids_yay,N::kids_yay,At,.6,60.,1.12,1.12); break;
        case Say::Thud: Sound(N::landing_thud,N::landing_thud,At,.5*FMath::Min(1.2,E.size+.3),60.,.95,.95); Dusts(At,.7,8,FLinearColor(.70f,.60f,.44f,.26f),.5); break;
        case Say::Mount: Sound(N::boing,N::boing,At,.35,40.,.8,.8); break;
        case Say::Splash: Sound(N::splash_big,N::splash_big,At,.6,80.,1.,1.); break;
        default: break;
        }
    }
    // He strokes one of them: hearts, the same as from his dog.
    if(All.petting>0. && All.pats>=0) {
        const auto& B=All.all[size_t(All.pats)]; const double L=FMath::Max(.1,FMath::Sqrt(FMath::Square(B.x-P.x)+FMath::Square(B.y-P.y))); const bool Little=B.scale*B.body.high<1.6;
        if((S.Love-=Dt)<0.) {
            S.Love=.42;
            auto& One=PetShow.Rising[PetShow.Next++%FPetShow::Most];
            One.At=FVector(P.x+(B.x-P.x)/L*.75+Any(-.3,.3),P.y+(B.y-P.y)/L*.75+Any(-.3,.3),P.z+(Little?.85:1.75)+Any(-.1,.15)); One.Age=0.; One.Lean=Any(-14.,14.);
        }
    } else S.Love=.25;
    // While he sits by the egg: warm light that comes up round it.
    if(All.warm>.04 && All.hatching<0) {
        S.Glow+=Dt*(5.+16.*All.warm);
        const dino::At E=All.Nest(All.due);
        for(;S.Glow>1.;S.Glow-=1.) { const double A=Any(0.,2.*PI); Effects.Emit(FVector(E.X()+.34*FMath::Cos(A),E.Y()+.34*FMath::Sin(A),Terrain(E.X(),E.Y())+Any(.05,.5)),FVector(0.,0.,Any(.25,.6)),FLinearColor(1.f,.78f,.30f,float(.35+.6*All.warm)),Mask::Halo,Any(.7,1.3),Any(.03,.07),-.01,-.15); }
    }
    // Down the back: wind, and a slide that sings.
    if(All.Sliding()) { Sounds.Hold(N::wind_fast,.10+.028*All.slideV,.85+.02*All.slideV); Sounds.Hold(N::slide_water,.10,1.15); }
    else if(All.on==Dinos::Horns && All.Pace()>2.) Sounds.Hold(N::wind_fast,.018*All.Pace(),.8);
    // The island itself: birds and insects of the jungle, the falls, the mountain that hums.
    const double Out=FMath::Sqrt(FMath::Square(P.x-dino::X)+FMath::Square(P.y-dino::Y));
    if(Out<420.) {
        const double K=FMath::Clamp((420.-Out)/140.,0.,1.);
        if(!Sounds.Ears.Has(gehoor::bed_oerwoud)) Sounds.Hold(N::jungle_ambience,.26*K*(1.-.45*Game.weather.Night()));
        const double Drop=FVector2D::Distance(FVector2D(P.x,P.y),FVector2D(dino::Falls.X(),dino::Falls.Y()));
        if(Drop<95.) Sounds.Hold(N::waterfall,.55*FMath::Square(1.-Drop/95.));
    }
}

// Few words, each of them once.
void AIslandPilot::DinoTalk(double Dt)
{
    auto& S=DinoShow; const auto& All=Game.dinos;
    if(!bStory || InMenu()) return;
    const auto Tell=[&](int Nth,const TCHAR* Key,const TCHAR* Words) {
        if(S.Told>>Nth&1u || S.Quiet>0. || Lore.WordsTime>0. || Lore.Banners.Num() || Contest.Active() || Game.call.stage>0 || Game.space.Busy() || Game.fair.Busy() || Game.rail.aboard>=0) return;
        S.Told|=1u<<Nth; S.Quiet=8.;
        SpeakUp(Who::None,Words,Key);
    };
    S.Quiet=FMath::Max(0.,S.Quiet-Dt);
    const Pose& P=Game.Player();
    const double Gate=FVector2D::Distance(FVector2D(P.x,P.y),FVector2D(dino::Gate.X(),dino::Gate.Y()));
    if(All.gate>.3 && Gate<26.) Tell(0,TEXT("dino_welkom"),TEXT("Welkom op Dino-eiland!"));
    const auto& Rex=All.all[Dinos::Rex];
    if(Rex.what==Dinos::Do::Hic || Rex.what==Dinos::Do::Sit) Tell(1,TEXT("dino_rex"),TEXT("Hij heeft gewoon honger! Gooi maar een meloen."));
    if(All.warm>.10 && All.hatching<0) Tell(2,TEXT("dino_ei"),TEXT("Blijf maar zitten. Het ei wordt lekker warm."));
    if(All.hatching>=0 && All.crack>2.6) Tell(3,TEXT("dino_baby"),TEXT("Kijk! Een baby-dino! Hij wil met je mee."));
}

// Where he sits: on the neck shield, on the head, or on the way down.
bool AIslandPilot::DinoSeat(FTransform& At) const
{
    if(!Game.dinos.Busy()) return false;
    const Dinos::Seat Q=Game.dinos.Sits();
    At=FTransform(FRotationMatrix::MakeFromXZ(FVector(Q.fx,Q.fy,Q.fz),FVector(Q.ux,Q.uy,Q.uz)).ToQuat(),FVector(Q.x,Q.y,Q.z)*100.);
    return true;
}

// The picture while one of them carries him. It flows in from where the last one stood; afterwards the camera behind him takes over.
void AIslandPilot::DinoCamera(double Dt,const FTransform& Before,double Angle)
{
    auto& S=DinoShow;
    const bool Fresh=!S.bRiding || S.Seated!=Game.dinos.rides;
    if(Fresh) {
        S.bRiding=true; S.Seated=Game.dinos.rides; S.In=0.;
        S.From=Before.GetLocation(); S.FromTurn=Before.GetRotation(); S.FromFov=Angle;
        S.HandX=Chase.handX; S.HandY=Chase.handY;
    }
    S.View.Step(Game,Game.dinos,Chase.handX-S.HandX,Chase.handY-S.HandY,Dt,Fresh);
    S.HandX=Chase.handX; S.HandY=Chase.handY;
    S.In=FMath::Min(1.,S.In+Dt/1.3);
    const double K=S.In*S.In*S.In*(S.In*(S.In*6.-15.)+10.);
    const FQuat Turn=FRotator(FMath::RadiansToDegrees(S.View.pitch),FMath::RadiansToDegrees(S.View.yaw),0.).Quaternion();
    Camera->SetWorldLocationAndRotation(FMath::Lerp(S.From,FVector(S.View.x,S.View.y,S.View.z)*100.,K),FQuat::Slerp(S.FromTurn,Turn,K));
    Camera->SetFieldOfView(float(FMath::Lerp(S.FromFov,S.View.fov,K)));
    Camera->PostProcessSettings.MotionBlurAmount=float(.08+.10*FMath::SmoothStep(5.,14.,Game.dinos.Pace()));
    ViewYaw=S.View.yaw; ViewPitch=FMath::Clamp(S.View.pitch,-.5,.2);
}
