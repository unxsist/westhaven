// How the open country answers him: what hangs and falls in the air (IslandDrift.h), branches that spring back when he pushes through them, a load of snow or of petals out of
// a tree he bumps into, leaves that whirl up behind his car. The wave of wind in all of it is the one of ROLL in Tools/Land.py.
#include "IslandGame.h"
#include "IslandDrift.h"
#include "IslandBiomes.h"
#include "IslandNoordSpel.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Misc/App.h"
using namespace island;

struct FNoordAir
{
    drift::Air Air;
    struct FRow { UInstancedStaticMeshComponent* Body=nullptr; int Had=0; TArray<FTransform> Now,Was; };
    TArray<FRow> Rows; TArray<int> RowOf;                                        // a row for each model, and which one belongs to each sort
    struct FOld { uint32 Id=0; FTransform At; }; TArray<FOld> Old;               // where every piece was a picture ago
    struct FTremble { double X=0.,Y=0.,Way=0.,Power=0.,Age=99.; } Trembles[2]; int Turn=0;
    // What grows within reach of him: bushes and trees, in squares of 32 metres.
    struct FNear { float X,Y,Z,Size; uint16 Row; }; TArray<FNear> Grown; TArray<int32> From; bool bSorted=false;
    TArray<int32,TInlineAllocator<12>> Inside; double Still=0.,Whirl=0.,Rustle=-9.; FVector2D Before=FVector2D::ZeroVector; bool bReady=false;
    // What the wonders do (IslandNoordSpel.h) and the rows that move with it.
    noord::Play Play; struct FMoving { UInstancedStaticMeshComponent* Body=nullptr; TArray<FTransform> Now,Was; bool bShown=true; }; FMoving Heads,Moles,Heaps,Lumps[3]; bool bPlay=false; double Horn=0.,Spin=0.; TArray<int> Afloat;      // Afloat: the floes that are not at rest
    static constexpr double Cell=32.; static constexpr int W=int(2*world::HalfX/Cell)+2,H=int(2*world::HalfY/Cell)+2;
    static int CellOf(double X,double Y) { return FMath::Clamp(FMath::FloorToInt((Y+world::HalfY)/Cell),0,H-1)*W+FMath::Clamp(FMath::FloorToInt((X+world::HalfX)/Cell),0,W-1); }
};

// Told by whoever plants (FIslandBuilder::Nature): this stands here now.
void AIslandPilot::GrownAt(int Row,double X,double Y,double Z,double Size)
{
    if(!NoordAir) NoordAir=MakeShared<FNoordAir>();
    NoordAir->Grown.Add({float(X),float(Y),float(Z),float(Size),uint16(Row)}); NoordAir->bSorted=false;
}

// Something was pushed here: the leaves within three metres tremble and spring back.
void AIslandPilot::Tremble(double X,double Y,double Way,double Power)
{
    if(!NoordAir) return;
    auto& N=*NoordAir; int Slot=N.Turn; for(int k=0;k<2;k++) if(N.Trembles[k].Age>2.2) Slot=k;
    N.Turn=1-Slot; N.Trembles[Slot]={X,Y,Way,Power,0.};
}

void AIslandPilot::UpdateNoord(double Dt)
{
    if(Dt<=0. || !FApp::CanEverRender()) return;
    if(!NoordAir) NoordAir=MakeShared<FNoordAir>();
    FNoordAir& N=*NoordAir; const auto Sorts=drift::Sorts();
    if(!N.bReady) {
        N.bReady=true; N.Old.SetNum(4096); TMap<FString,int> Seen;
        for(const drift::Sort& S:Sorts) {
            const FString Name(ANSI_TO_TCHAR(S.model)); if(const int* K=Seen.Find(Name)) { N.RowOf.Add(*K); continue; }
            auto* Mesh=LandModel(Name); FNoordAir::FRow Row;
            if(!Mesh) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING land/%s"),*Name); }
            else {
                auto* Body=NewObject<UInstancedStaticMeshComponent>(this); Row.Body=Body;
                Body->SetupAttachment(GetRootComponent()); Body->SetMobility(EComponentMobility::Movable); Body->SetCollisionEnabled(ECollisionEnabled::NoCollision); Body->SetStaticMesh(Mesh);
                Body->SetCastShadow(false); Body->bAffectDistanceFieldLighting=false; Body->SetAffectDynamicIndirectLighting(false); Body->bReceivesDecals=false; Body->SetHasPerInstancePrevTransforms(true);
                Body->RegisterComponent();
            }
            Seen.Add(Name,N.Rows.Num()); N.RowOf.Add(N.Rows.Num()); N.Rows.Add(MoveTemp(Row));
        }
    }
    if(!N.bSorted) {
        N.bSorted=true; N.Grown.StableSort([](const FNoordAir::FNear& A,const FNoordAir::FNear& B) { return FNoordAir::CellOf(A.X,A.Y)<FNoordAir::CellOf(B.X,B.Y); });
        N.From.Init(0,FNoordAir::W*FNoordAir::H+1); for(const auto& G:N.Grown) N.From[FNoordAir::CellOf(G.X,G.Y)+1]++; for(int k=1;k<N.From.Num();k++) N.From[k]+=N.From[k-1];
    }
    const Pose& P=Game.Player(); const bool bFoot=Game.active==Foot; const Weather& Sky=Game.weather; const double Now=GetWorld()->GetTimeSeconds();
    const FVector Eye=Camera->GetComponentLocation()*.01,Fore=Camera->GetForwardVector(); const double Speed=FMath::Abs(P.speed),Reach=bFoot?.35:FMath::Max(.7,Game.Ride().width*.5);
    N.Still=FVector2D::Distance(N.Before,{P.x,P.y})<Dt*.15?N.Still+Dt:0.; N.Before={P.x,P.y};
    const double Floor=FMath::Max(0.,Terrain(P.x,P.y)); const bool bLow=P.z<Floor+(bFoot?1.2:2.),bRoof=Game.Roof(P.x,P.y,P.z)<P.z+9.;

    drift::Look V; V.x=Eye.X; V.y=Eye.Y; V.z=Eye.Z; V.fx=Fore.X; V.fy=Fore.Y; V.hx=P.x; V.hy=P.y; V.hz=P.z; V.yaw=P.yaw; V.speed=P.speed; V.foot=bFoot;
    if(!bFoot) { const Model& Ride=Game.Ride(); V.half=Ride.length*.5; V.wide=Ride.width*.5; V.high=1.25; }
    V.hour=Sky.hour; V.rain=Sky.rain; V.wind=Sky.wind; V.snow=FMath::Max(Sky.white,Snowfield(P.x,P.y,P.z)); V.shade=LandAt(Eye.X,Eye.Y).G; V.still=N.Still; V.time=Now;
    const auto Under=[](double X,double Y) { return FMath::Max(0.,Terrain(X,Y)); };
    // High up or under a roof there is nothing of all this.
    if(bRoof || P.z>Floor+45.) { if(N.Air.bits.size()) N.Air.Clear(); } else N.Air.Step(Dt,V,Under);

    // What he pushes through. Only what he touches for the first time answers.
    if(bLow && N.Grown.Num()) {
        const auto Kinds=flora::Plants(); TArray<int32,TInlineAllocator<12>> Touched; const double Gone=Speed;
        for(int J=-1;J<=1;J++) for(int I=-1;I<=1;I++) {
            const double Cx=P.x+I*6.,Cy=P.y+J*6.; const int C=FNoordAir::CellOf(Cx,Cy); if((I || J) && (C==FNoordAir::CellOf(P.x,P.y) || (I && J && (C==FNoordAir::CellOf(Cx,P.y) || C==FNoordAir::CellOf(P.x,Cy))))) continue;
            for(int k=N.From[C];k<N.From[C+1];k++) {
                const auto& G=N.Grown[k]; if(G.Row>=Kinds.size()) continue; const flora::Plant& Kind=Kinds[G.Row]; if(Kind.rock) continue;
                const double Round=Kind.trunk>0.?Kind.trunk*G.Size+.35:FMath::Clamp(Kind.apart*.4*G.Size,.45,1.4),Away=FMath::Sqrt(FMath::Square(G.X-P.x)+FMath::Square(G.Y-P.y)); if(Away>Round+Reach || Touched.Num()>=12) continue;
                Touched.Add(k); if(N.Inside.Contains(k) || Gone<.5) continue;
                const double Push=FMath::Clamp(.10+Gone*.022,.10,.42),Way=P.yaw+(P.speed<0.?PI:0.); const bool bTree=Kind.trunk>0. && Kind.crown>0.; const double High=bTree?FMath::Clamp(Kind.tall*G.Size*.5,2.,6.):.9*G.Size; auto& Luck=Effects.Random;
                Tremble(G.X,G.Y,Way,bTree?Push*.7:Push); N.Air.Shake(G.X,G.Y,G.Z,High,bTree?14+int(Gone):3+int(Gone*.5));
                // Snow comes down with a soft thump.
                if(V.snow>.35) for(int s=0;s<(bTree?34:9);s++) { const double A=Luck.FRand()*TWO_PI,R=FMath::Sqrt(Luck.FRand())*(bTree?1.8:.7); Effects.Emit(FVector(G.X+FMath::Cos(A)*R,G.Y+FMath::Sin(A)*R,G.Z+High*(.5+.5*Luck.FRand())),FVector(FMath::Cos(A)*.5,FMath::Sin(A)*.5,-.3-Luck.FRand()),FLinearColor(.93f,.96f,1.f,.75f),s%3?EIslandMask::Drop:EIslandMask::Spray,.8+.7*Luck.FRand(),s%3?.035:.16,s%3?0.:.5,s%3?7.:3.); }
                if(Now-N.Rustle>.18) { N.Rustle=Now; const double Loud=FMath::Clamp(.07+Gone*.018,.07,.30); Sounds.Play(ESound::leaf_burst,Loud*(bTree?1.2:.8),0.,1.25-.25*Luck.FRand()-(bTree?.2:0.)); }
            }
        }
        N.Inside=Touched;
    }
    // Behind a fast car the leaves whirl up.
    if(!bFoot && bLow && Speed>7. && V.shade>.25 && Now>N.Whirl) { N.Whirl=Now+FMath::Clamp(1.1/Speed,.035,.12); const double C=FMath::Cos(P.yaw),S=FMath::Sin(P.yaw),Back=P.speed>0.?-1.:1.; N.Air.Toss(P.x+C*V.half*Back,P.y+S*V.half*Back,Under(P.x,P.y),C*P.speed*.25,S*P.speed*.25,1.6+FMath::Min(2.4,Speed*.08),2); }

    // The dials of the leaves.
    if(auto* Dial=Growth.Dials?GetWorld()->GetParameterCollectionInstance(Growth.Dials):nullptr) for(int k=0;k<2;k++) {
        auto& T=N.Trembles[k]; if(T.Age>60.) continue;
        T.Age+=Dt; const bool bDone=T.Age>2.4; const double Much=bDone?0.:T.Power*FMath::Exp(-2.5*T.Age)*FMath::Sin(11.5*T.Age)*1.3; if(bDone) T.Age=99.;
        Dial->SetVectorParameterValue(k?TEXT("ShakeB"):TEXT("ShakeA"),FLinearColor(float(T.X),float(T.Y),float(T.Way),float(Much)));
    }

    // Drawing: a row a model, everything in one go.
    for(auto& Row:N.Rows) { Row.Now.Reset(); Row.Was.Reset(); }
    const FVector Me(P.x,P.y,P.z+1.);
    for(const drift::Bit& B:N.Air.bits) {
        FNoordAir::FRow& Row=N.Rows[N.RowOf[B.sort]]; if(!Row.Body) continue;
        const FVector At(B.x,B.y,B.z); double Size=B.Shown(); if(Size<.02) continue;
        // Not in front of the lens, and not on the line from the lens to him.
        const double Gap=FVector::Distance(At,Eye); if(Gap<2.4 || (B.state!=2 && Gap<5. && FMath::PointDistToSegment(At,Eye,Me)<.35)) continue;
        const FTransform Here(FRotator(FMath::RadiansToDegrees(B.pitch),FMath::RadiansToDegrees(B.yaw),FMath::RadiansToDegrees(B.roll)),At*100.,FVector(Size));
        auto& Past=N.Old[B.id%4096]; Row.Now.Add(Here); Row.Was.Add(Past.Id==B.id?Past.At:Here); Past={B.id,Here};
    }
    for(auto& Row:N.Rows) if(Row.Body) {
        const int Many=Row.Now.Num(); if(!Many && !Row.Had) continue;
        const FTransform Nowhere(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.001));
        while(Row.Body->GetInstanceCount()<Many) Row.Body->AddInstance(Nowhere,true);
        for(int k=Many;k<Row.Had;k++) { Row.Now.Add(Nowhere); Row.Was.Add(Nowhere); }
        Row.Body->BatchUpdateInstancesTransforms(0,Row.Now,Row.Was,true,true,false); Row.Had=Many;
    }
    PlayNoord(Dt);
}

namespace noordshow
{
// A sound by its name: one that has not been made yet gives way to one that exists.
int Find(const TCHAR* Name)
{
    static const TMap<FString,int> All=[] {
        static const TCHAR* const Names[]={
#define X(N) TEXT(#N),
            ISLAND_SOUNDS(X)
#undef X
        };
        TMap<FString,int> M; for(int I=0;I<int(UE_ARRAY_COUNT(Names));I++) M.Add(Names[I],I); return M; }();
    const int* I=All.Find(Name); return I?*I:-1;
}
// Five tones that always go together, and their octaves.
double Tone(int K) { static const int Steps[5]={0,2,4,7,9}; return FMath::Pow(2.,(Steps[((K%5)+5)%5]+12*(K/5))/12.); }
const FTransform Gone(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.001));
}

// What the wonders do when he is there. Decided in IslandNoordSpel.cpp, without the engine; here it is drawn and heard. Costs nothing while none of it is near.
void AIslandPilot::PlayNoord(double Dt)
{
    using namespace noordshow; using noord::What; using Mask=EIslandMask;
    FNoordAir& N=*NoordAir; auto& Play=N.Play; auto& Fx=Effects; auto& Luck=Fx.Random; const auto& All=noord::Wonders(); if(bGarage || All.empty()) return;
    const Pose& P=Game.Player(); const auto& Sky=Game.weather; const bool bFoot=Game.active==Foot;
    noord::Hand Hands[6]; int Many=0; const auto Hand=[&](double X,double Y,double Z,double Yaw,double Speed,double Vz,double Half,bool bWalks) { if(Many<6) Hands[Many++]={X,Y,Z,FMath::Cos(Yaw)*Speed,FMath::Sin(Yaw)*Speed,Vz,Half,bWalks}; };
    Hand(P.x,P.y,P.z,P.yaw,P.speed,P.vz,bFoot?.35:FMath::Max(.6,Game.Ride().width*.5),bFoot);
    if(Game.pet.on && Game.pet.ride<0) Hand(Game.pet.x,Game.pet.y,Game.pet.z,Game.pet.yaw,Game.pet.speed,Game.pet.vz,.3,true);
    noord::Air Air; Air.time=Game.time; Air.hour=Sky.hour; Air.night=Sky.Night(); Air.wind=Sky.wind; Air.rain=Sky.rain; Air.horn=HornEcho>N.Horn+.5; N.Horn=HornEcho;
    Play.Step(FMath::Min(Dt,.1),Air,std::span<const noord::Hand>(Hands,size_t(Many)));

    if(!N.bPlay) {
        N.bPlay=true;
        const auto Row=[&](FNoordAir::FMoving& R,const TCHAR* Name,int Count,bool bShadow,float Cull) {
            if(!LandModel(Name)) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING noord %s"),Name); return; }
            R.Body=LandRow(Name,bShadow,Cull); if(!R.Body) return;
            R.Body->ShadowCacheInvalidationBehavior=EShadowCacheInvalidationBehavior::Auto; R.Body->SetHasPerInstancePrevTransforms(true); R.Now.Init(Gone,Count); R.Was=R.Now; R.Body->AddInstances(R.Now,false,false); };
        Row(N.Heads,TEXT("stone_wiebel_kop"),int(Play.rockers.size()),true,0.f); Row(N.Moles,TEXT("dier_mol"),int(Play.moles.size()),true,90.f); Row(N.Heaps,TEXT("leaves_petals_hoop"),int(Play.heaps.size()),true,260.f);
        Row(N.Lumps[0],TEXT("ijs_blok_a"),noord::Play::Lumps,true,0.f); Row(N.Lumps[1],TEXT("ijs_blok_b"),noord::Play::Lumps,true,500.f); Row(N.Lumps[2],TEXT("ijs_blok_c"),noord::Play::Lumps,true,400.f);
    }

    // ---- What happened
    const FVector Ear=Camera->GetComponentLocation()*.01,Side=Camera->GetRightVector();
    const auto Hear=[&](const TCHAR* Own,const TCHAR* Else,double Gain,const FVector& At,double Near,double Rate=1.) {
        int Which=Find(Own); if(Which<0 || !Sounds.Waves[Which].Num()) Which=Find(Else); if(Which<0) return;
        const FVector D=At-Ear; const double Far=D.Size(),Loud=Gain/(1.+FMath::Square(Far/Near)); if(Loud<.012) return;
        Sounds.Play(ESound(Which),Loud,FMath::Clamp(FVector::DotProduct(D/FMath::Max(1.,Far),Side)*.7,-1.,1.),Rate); };
    const auto Dust=[&](const FVector& At,int Count,double Wide,double Up,FLinearColor Tint,Mask Shape,double Life,double Size,double Grow,double Fall) {
        for(int K=0;K<Count;K++) { const double A=Luck.FRand()*TWO_PI,R=FMath::Sqrt(Luck.FRand()),C=FMath::Cos(A),S=FMath::Sin(A); Fx.Emit(At+FVector(C*R*Wide*.4,S*R*Wide*.4,Luck.FRand()*.2),FVector(C*R*Wide,S*R*Wide,Up*(.4+.6*Luck.FRand())),Tint,Shape,Life*(.6+.6*Luck.FRand()),Size*(.6+.8*Luck.FRand()),Grow,Fall); } };
    for(const noord::Sign& E:Play.signs) {
        const FVector At(E.x,E.y,E.z); using G=noord::Sign;
        switch(E.what) {
        case G::Tok: Hear(TEXT("noord_steen_wiebel"),TEXT("landing_thud"),.55*E.much+.1,At,14.,E.tone?.8:1.+Luck.FRandRange(-.06f,.06f)); if(E.tone) Dust(At,8,1.4,.5,FLinearColor(.55f,.52f,.46f,.22f),Mask::Smoke,1.1,.22,.5,.1); break;
        case G::Peek: Hear(TEXT("noord_mol"),TEXT("pop"),.35,At,9.,.95+.1*E.tone); Dust(At+FVector(0.,0.,.25),7,.7,1.5,FLinearColor(.17f,.105f,.055f,.95f),Mask::Drop,.6,.022,0.,9.8); break;
        case G::Hide: Hear(TEXT("noord_mol"),TEXT("pop"),.18+.12*E.much,At,8.,1.35); Dust(At+FVector(0.,0.,.25),4,.5,.9,FLinearColor(.17f,.105f,.055f,.95f),Mask::Drop,.5,.02,0.,9.8); break;
        case G::Note: Hear(TEXT("noord_rib"),TEXT("chime_star"),.30+.35*E.much,At,16.,.5*Tone(E.tone%10)); break;
        case G::Glow: Hear(TEXT("noord_paddo"),TEXT("pop"),.30,At,12.,.75*Tone(E.tone%10)); Fx.Emit(At,FVector(0.,0.,.25),FLinearColor(.35f,1.f,.90f,.85f),Mask::Halo,1.6,.34,.25,0.); Dust(At,4,.4,.9,FLinearColor(.55f,1.f,.92f,.9f),Mask::Core,1.4,.018,0.,-.25); break;
        case G::Tune: Hear(TEXT("noord_licht"),TEXT("chime_win"),.35,At,14.,1.2); Dust(At,46,2.6,1.6,FLinearColor(.60f,1.f,.88f,.9f),Mask::Core,3.4,.020,0.,-.15); break;
        case G::Chime: Hear(TEXT("noord_pegels"),TEXT("chime_star"),.10+.22*E.much,At,10.,1.1*Tone(E.tone%8)); if(E.much>.3) Dust(At,3,.3,.1,FLinearColor(.85f,.95f,1.f,.8f),Mask::Core,.9,.010,0.,4.); break;
        case G::Heap: Hear(TEXT("noord_blaadjes"),TEXT("leaf_burst"),.35+.4*E.much,At,14.,1.2); N.Air.Toss(At.X,At.Y,At.Z+.2,P.speed*FMath::Cos(P.yaw)*.35,P.speed*FMath::Sin(P.yaw)*.35,2.6+2.*E.much,70);
            for(int K=0;K<60;K++) { const double A=Luck.FRand()*TWO_PI,R=Luck.FRand(); Fx.Emit(At+FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,.2+.4*Luck.FRand()),FVector(FMath::Cos(A)*2.2*R+FMath::Cos(P.yaw)*P.speed*.25,FMath::Sin(A)*2.2*R+FMath::Sin(P.yaw)*P.speed*.25,1.5+3.*Luck.FRand()),FLinearColor(1.f,.80f+.15f*Luck.FRand(),.88f,.95f),Mask::Leaf,2.2+Luck.FRand(),.045,0.,2.2,3.); } break;
        case G::Crack: Hear(TEXT("noord_ijs_krak"),TEXT("landing_thud"),.8,At,90.,.8); break;
        case G::Break: Hear(TEXT("noord_ijs_val"),TEXT("thunder_1"),1.,At,110.,1.05); Dust(At,34,3.6,1.2,FLinearColor(.92f,.96f,1.f,.5f),Mask::Smoke,2.6,.9,1.2,1.4); break;
        case G::Plunge: Hear(E.tone==3?TEXT("landing_thud"):TEXT("splash_big"),TEXT("splash_big"),.35+.65*E.much,At,60.,1.-.25*E.much);
            Dust(At,int(20+60*E.much),2.2+4.5*E.much,3.+9.*E.much,FLinearColor(.88f,.96f,1.f,.7f),Mask::Spray,1.4+E.much,.35+.5*E.much,.9,9.8); Dust(At,int(14+20*E.much),4.+5.*E.much,.2,FLinearColor(.95f,.98f,1.f,.55f),Mask::Foam,3.4,.9,1.4,0.); break;
        case G::Whirl: Hear(TEXT("noord_windgolf"),TEXT("leaf_burst"),.6,At,18.,.8); Hear(TEXT("noord_licht"),TEXT("chime_win"),.22,At,14.,1.5); N.Air.Toss(At.X,At.Y,At.Z+.2,0.,0.,3.4,24); break;
        case G::Dip: Hear(TEXT("noord_schots"),TEXT("splash_small"),.18+.25*E.much,At,10.,.85+.2*E.tone); if(Luck.FRand()<.4) Hear(TEXT("noord_ijs_krak"),TEXT("snow_step"),.22,At,12.,1.1+.2*Luck.FRand()); break;
        }
    }

    // ---- What moves
    const auto Show=[](FNoordAir::FMoving& R) { if(!R.Body) return; bool bNew=false; for(int K=0;K<R.Now.Num() && !bNew;K++) bNew=!R.Now[K].Equals(R.Was[K],1.e-4); if(!bNew && !R.bShown) return; R.Body->BatchUpdateInstancesTransforms(0,R.Now,R.Was,true,true,false); R.Was=R.Now; R.bShown=bNew; };      // once more after it stands still, so that nothing smears
    const auto Turn=[](double Yaw) { return FQuat(FVector::UpVector,Yaw); };
    if(N.Heads.Body) { for(int K=0;K<int(Play.rockers.size());K++) { const auto& R=Play.rockers[size_t(K)]; const auto& W=All[size_t(R.id)]; const double Lean=FMath::Sqrt(R.tx*R.tx+R.ty*R.ty); const FQuat Tilt=Lean>1.e-5?FQuat(FVector(-R.ty/Lean,R.tx/Lean,0.),Lean):FQuat::Identity; N.Heads.Now[K]=FTransform(Tilt*Turn(W.yaw),FVector(W.x,W.y,W.z+noord::RockOn*W.size)*100.,FVector(W.size)); } Show(N.Heads); }
    if(N.Moles.Body) { for(int K=0;K<int(Play.moles.size());K++) { const auto& M=Play.moles[size_t(K)]; if(M.at<0 || M.up<=0.) { N.Moles.Now[K]=Gone; continue; } const auto& W=All[size_t(M.at)]; const double Up=M.up*M.up*(3.-2.*M.up); if(N.Moles.Was[K].GetLocation().Z<-80000.) N.Moles.Was[K]=FTransform(Turn(M.look),FVector(W.x,W.y,W.z-.4)*100.,FVector(1.55*W.size)); N.Moles.Now[K]=FTransform(Turn(M.look+.10*FMath::Sin(Game.time*7.))*FQuat(FVector::RightVector,.10*FMath::Sin(Game.time*3.1)),FVector(W.x,W.y,W.z+(.20-.52*(1.-Up))*W.size)*100.,FVector(1.55*W.size)); } Show(N.Moles); }
    if(N.Heaps.Body) { for(int K=0;K<int(Play.heaps.size());K++) { const auto& H=Play.heaps[size_t(K)]; const auto& W=All[size_t(H.id)]; N.Heaps.Now[K]=FTransform(Turn(W.yaw),FVector(W.x,W.y,W.z)*100.,FVector(W.size*(1.+.35*H.flat),W.size*(1.+.35*H.flat),W.size*(1.-.82*H.flat))); } Show(N.Heaps); }
    for(int K=0;K<3;K++) if(N.Lumps[K].Body) { for(int I=0;I<noord::Play::Lumps;I++) { const auto& L=Play.lumps[size_t(I)]; if(!L.on || L.age<0. || L.kind!=K) { N.Lumps[K].Now[I]=Gone; continue; } const double Size=FMath::Max(.01,L.Shown()); const FTransform T(FQuat(FRotator(FMath::RadiansToDegrees(L.pitch),FMath::RadiansToDegrees(L.yaw),FMath::RadiansToDegrees(L.roll))),FVector(L.x,L.y,L.z)*100.,FVector(Size)); if(N.Lumps[K].Was[I].GetLocation().Z<-80000.) N.Lumps[K].Was[I]=T; N.Lumps[K].Now[I]=T; if(!L.wet && Luck.FRand()<Dt*24.) Fx.Emit(FVector(L.x,L.y,L.z),FVector(0.,0.,1.),FLinearColor(.93f,.97f,1.f,.35f),Mask::Smoke,1.2,.5*L.size,.9,.6); } Show(N.Lumps[K]); }
    // The tide on the mud flats: as slow as the clock of the game, so a hand's breadth a minute.
    if(NoordTide) { const double High=noord::Tide(Sky.hour); const bool bLow=High<.012; if(NoordTide->IsVisible()==bLow) NoordTide->SetVisibility(!bLow); if(!bLow && FMath::Abs(NoordTide->GetRelativeScale3D().Z-High)>.0015) NoordTide->SetRelativeScale3D(FVector(1.,1.,High)); }      // at the lowest ebb the sea itself is enough
    // Snow devils: a spiral of loose snow, narrow at its foot, wide at the top.
    N.Spin+=Dt; const int Puffs=int(N.Spin*62.); if(Puffs>0) { N.Spin-=Puffs/62.; for(const auto& D:Play.devils) if(D.on) {
        const double Much=D.Shown(); const FVector At(D.x,D.y,D.z); if(Much<.05 || FVector::DistSquared(At,Ear)>FMath::Square(120.)) continue;
        for(int K=0;K<FMath::Min(Puffs,6);K++) {
            const double U=FMath::Square(Luck.FRand()),High=U*D.high*Much,R=.28+.20*High+.10*Luck.FRand(),A=Luck.FRand()*TWO_PI,V=5.2+1.2*Luck.FRand(),C=FMath::Cos(A),S=FMath::Sin(A); const FVector Spot=At+FVector(C*R,S*R,.05+High);
            if(FVector::DistSquared(Spot,Ear)<9.) continue;                 // never in front of the lens
            const FLinearColor Tint=D.dust?FLinearColor(.62f,.50f,.34f,float(.30*Much)):FLinearColor(.94f,.97f,1.f,float(.42*Much));
            Fx.Emit(Spot,FVector(-S*V+C*.6,C*V+S*.6,1.4+1.5*Luck.FRand()),Tint,K%3?Mask::Spray:Mask::Smoke,.55+.35*Luck.FRand(),K%3?.16+.05*High:.34+.10*High,.5,-.4);
        }
    } }
    // The floe under his feet gives way, the ones round it ride the swell; the floor goes with them.
    if(NoordFloes.Num()==int(noord::Floes().size())) {
        const auto Set=[&](int F,double Down,double Lx,double Ly) {
            const auto& Ice=noord::Floes()[size_t(F)]; const auto& Mine=NoordFloes[F]; const double Lean=FMath::Sqrt(Lx*Lx+Ly*Ly); const FQuat Tilt=Lean>1.e-5?FQuat(FVector(-Ly/Lean,Lx/Lean,0.),Lean):FQuat::Identity;
            if(Mine.Row) Mine.Row->UpdateInstanceTransform(Mine.At,FTransform(Tilt*Turn(Ice.yaw),FVector(Ice.x,Ice.y,-Down)*100.,FVector(Ice.size,Ice.size,Ice.tall)),false,true,false);
            const int Two=noord::FloeWide[Ice.kind]*Ice.size>4.?2:1; const double Under=FMath::Clamp(Lx*(P.x-Ice.x)+Ly*(P.y-Ice.y),-.25,.25);
            if(NoordFloors.IsValidIndex(F)) for(int B=0;B<Two;B++) if(size_t(NoordFloors[F]+B)<Game.walls.size()) Game.walls[size_t(NoordFloors[F]+B)].top=noord::FloeHigh*Ice.tall-Down-Under; };
        TArray<int> Now; Now.Append(Play.bobs.data(),int(Play.bobs.size())); for(const auto& D:Play.dips) if(D.floe>=0) Now.AddUnique(D.floe);
        for(int F:N.Afloat) if(!Now.Contains(F)) Set(F,0.,0.,0.);
        for(int F:Now) { double Down=0.,Lx=0.,Ly=0.; noord::Play::Bob(F,Air.time,Down,Lx,Ly); for(const auto& D:Play.dips) if(D.floe==F) { Down+=D.down; Lx+=D.lx; Ly+=D.ly; } Set(F,Down,Lx,Ly); }
        N.Afloat=MoveTemp(Now);
    }
}
