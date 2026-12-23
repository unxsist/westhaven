// The warm half, moving (natuur-zuid): tumbleweeds and coconuts that he kicks away, whirls of dust, geysers that wait for him, birds that burst out of a crown,
// sand that runs off a dune under his feet. What happens is decided in IslandZuidRol.cpp, without the engine; here it is drawn and heard.
// Nothing here costs anything while none of it is near.
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "IslandShape.h"
#include "Async/Async.h"

using namespace island;

namespace zuidshow
{
using zuid::Round; using shape::Biome;
const TCHAR* const BallNames[FZuidShow::Kinds]={TEXT("rol_tumble"),TEXT("rol_noot"),TEXT("rol_puim"),TEXT("rol_sneeuwbal"),TEXT("rol_dennenappel"),TEXT("rol_kiezel")};
const TCHAR* const Feathers[FZuidShow::Feathers]={TEXT("ara"),TEXT("wever"),TEXT("reiger"),TEXT("duif"),TEXT("stern")};      // jungle, savanna, mangrove, desert, beach
const FTransform Gone(FQuat::Identity,FVector(0.,0.,-90000.),FVector(.001));
// The luck of one flower, always the same: from where it stands.
double Dice01(const FTransform& T) { return FMath::Frac(FMath::Abs(T.GetLocation().X)*.0731+FMath::Abs(T.GetLocation().Y)*.0517); }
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
}

// Under water: the squares of the reef round the eye, a few new ones every turn, the nearest first. Far away from any reef this asks two questions and stops.
// A row whose pieces are carried about every frame. It has to know that before the first piece is in it: the engine keeps the places of the frame before (for the blur) and stops the game when they are not there. Its shadows go along.
static void Stirs(UInstancedStaticMeshComponent* Row) { Row->SetHasPerInstancePrevTransforms(true); Row->ShadowCacheInvalidationBehavior=EShadowCacheInvalidationBehavior::Auto; Row->MarkRenderStateDirty(); }

void AIslandPilot::GrowReef(const FVector& Eye)
{
    using namespace zuidshow; auto& S=ZuidShow; constexpr double Cell=zuid::GardenCell; constexpr int Out=7;           // 7 squares of 12 m to all sides
    const bool Near=Eye.Z<34. && (Terrain(Eye.X,Eye.Y)<1.5 || zuid::PoolNear(Eye.X,Eye.Y,70.));      // from the rocks over the pools he looks down into them
    if(!S.bReefTried) {
        if(!Near && !bGarage) { if(GetWorld()->GetTimeSeconds()<4.) return; }
        S.bReefTried=true; const auto Rows=zuid::Corals(); S.Reef.SetNum(int(Rows.size()));
        for(int K=0;K<int(Rows.size());K++) { const FString Name(ANSI_TO_TCHAR(Rows[size_t(K)].model)); if(!LandModel(Name)) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING zuid %s"),*Name); continue; }
            S.Reef[K].Part=LandRow(Name,Rows[size_t(K)].shadow,float(Rows[size_t(K)].far)); S.Reef[K].Part->SetVisibility(false); if(Name==TEXT("schelp_links")) S.Clam=K; else if(Name==TEXT("schelp_rechts")) S.Twin=K; if(Name.Contains(TEXT("anemoon"))) S.Soft.Add(K); }
        if(S.Twin<0) S.Clam=-1;
    }
    if(Near!=S.bReef) { S.bReef=Near; for(auto& B:S.Reef) if(B.Part) B.Part->SetVisibility(Near); }
    if(!Near) return;
    const FIntPoint Mid(FMath::FloorToInt(Eye.X/Cell),FMath::FloorToInt(Eye.Y/Cell));
    // What lies too far behind him makes room.
    for(auto It=S.Gardens.CreateIterator();It;++It) if(FMath::Max(FMath::Abs(It->Key.X-Mid.X),FMath::Abs(It->Key.Y-Mid.Y))>Out+1) {
        for(const FIntPoint& Q:It->Value) { auto& B=S.Reef[Q.X]; B.Free.Add(Q.Y); B.At[Q.Y]=Gone; B.Part->UpdateInstanceTransform(Q.Y,Gone,false,false,true); B.bDirty=true; }
        for(auto* L:{&S.Clams,&S.Anemones}) L->RemoveAllSwap([&](const FZuidShow::FClam& C) { return C.Cell==It->Key; }); It.RemoveCurrent(); }
    // What grows in a square is thought of beside the game, a dozen squares at a time and the nearest first: he dives into it, and nothing stands still for it. A photo waits for all of them.
    const auto Plant=[&](const FReefJob& Job) {
        for(int K=0;K<Job.At.Num();K++) {
            if(S.Gardens.Contains(Job.At[K])) continue; auto& Mine=S.Gardens.Add(Job.At[K]);
            for(const auto& P:Job.Got[size_t(K)]) {
                auto& B=S.Reef[P.row]; if(!B.Part) continue;
                const FQuat Lean=FQuat::FindBetweenNormals(FVector::UpVector,FVector(P.nx,P.ny,1.).GetSafeNormal()); const FTransform T(Lean*FQuat(FVector::UpVector,P.yaw),FVector(P.x,P.y,P.z)*100.,FVector(P.size));
                const auto Put=[&](int Row) { auto& Q=S.Reef[Row]; int32 Slot; if(Q.Free.Num()) { Slot=Q.Free.Pop(EAllowShrinking::No); Q.At[Slot]=T; Q.Part->UpdateInstanceTransform(Slot,T,false,false,true); } else { Slot=Q.At.Add(T); Q.Part->AddInstance(T); } Mine.Add({Row,Slot}); Q.bDirty=true; return Slot; };
                const int32 One=Put(P.row); if(P.row==S.Clam) { FZuidShow::FClam C; C.Cell=Job.At[K]; C.Left=One; C.Right=Put(S.Twin); C.At=T; S.Clams.Add(C); }
                else if(S.Soft.Contains(int(P.row))) { FZuidShow::FClam C; C.Cell=Job.At[K]; C.Row=P.row; C.Left=One; C.At=T; S.Anemones.Add(C); }
            }
        } };
    for(int Turn=0;Turn<(bPhoto?40:1);Turn++) {
        if(S.Thinks.IsValid()) { if(!bPhoto && !S.Thinks.IsReady()) break; Plant(*S.Thinks.Get()); S.Thinks.Reset(); }
        const TSharedPtr<FReefJob> Job=MakeShared<FReefJob>();
        for(int Ring=0;Ring<=Out && Job->At.Num()<12;Ring++) for(int J=-Ring;J<=Ring && Job->At.Num()<12;J++) for(int I=-Ring;I<=Ring && Job->At.Num()<12;I++) if(FMath::Max(FMath::Abs(I),FMath::Abs(J))==Ring && !S.Gardens.Contains(Mid+FIntPoint(I,J))) Job->At.Add(Mid+FIntPoint(I,J));
        if(!Job->At.Num()) break;
        S.Thinks=Async(EAsyncExecution::ThreadPool,[Job] { Job->Got.resize(size_t(Job->At.Num())); for(int K=0;K<Job->At.Num();K++) zuid::Garden(Job->At[K].X,Job->At[K].Y,Job->Got[size_t(K)]); return Job; });
    }
    for(auto& B:S.Reef) if(B.bDirty) { B.bDirty=false; B.Part->MarkRenderStateDirty(); }
}

// A giant clam has little eyes along its lips: whoever swims over it, it shuts, softly and well before he is there. Three breaths later it opens again.
void AIslandPilot::ShyClams(const FVector& Me,double Dt,TFunctionRef<void(const FVector&,double)> Clop)
{
    using namespace zuidshow; auto& S=ZuidShow; if(!S.bReef) return;
    // An anemone he brushes against pulls its fingers in at once, and dares again after a while. In eight steps: every step costs its row a visit.
    uint64 Stirred=0; for(auto& C:S.Anemones) {
        const FVector At=C.At.GetLocation()*.01; const double Size=C.At.GetScale3D().X; const bool bTouch=FVector::DistSquared2D(At,Me)<FMath::Square(.42+.34*Size) && Me.Z<At.Z+1.3 && Me.Z>At.Z-1.6;
        if(bTouch) { C.Wait=2.5+.8*Size; if(!C.bShy) { C.bShy=true; Toon(EToon::Bubbels,At+FVector(0.,0.,.2*Size),.16*Size); } } else if(C.bShy && (C.Wait-=Dt)<0.) C.bShy=false;
        if(!C.bShy && C.Shut<=0. && C.Shown<=0.) continue;
        C.Shut=C.bShy?FMath::Min(1.,C.Shut+Dt*4.5):FMath::Max(0.,C.Shut-Dt*.32); const double Step=FMath::RoundToDouble(C.Shut*8.)/8.; if(Step==C.Shown) continue;
        C.Shown=Step; auto& B=S.Reef[C.Row]; const FTransform T=FTransform(FQuat::Identity,FVector::ZeroVector,FVector(1.-.38*Step,1.-.38*Step,1.-.42*Step))*C.At; B.At[C.Left]=T; B.Part->UpdateInstanceTransform(C.Left,T,false,false,true); Stirred|=1ull<<C.Row; }
    if(Stirred) for(int Row:S.Soft) if(Stirred>>Row&1) S.Reef[Row].Part->MarkRenderStateDirty();
    if(S.Clam<0 || !S.Reef[S.Clam].Part || !S.Reef[S.Twin].Part || Me.Z>.5) return; bool bMoved=false;
    for(auto& C:S.Clams) {
        const FVector At=C.At.GetLocation()*.01; const double Size=C.At.GetScale3D().X,Far=FVector::Dist(At,Me+FVector(0.,0.,.4)); const bool bNear=Far<1.6+1.3*Size;
        if(bNear) { C.Wait=2.4+Size; if(!C.bShy) { C.bShy=true; Clop(At,Size); Toon(EToon::Bubbels,At+FVector(0.,0.,.5*Size),.5*Size); } }
        else if(C.bShy && (C.Wait-=Dt)<0.) C.bShy=false;
        const double Was=C.Shut; C.Shut=C.bShy?FMath::Min(1.,C.Shut+Dt*2.6):FMath::Max(0.,C.Shut-Dt*.55); if(C.Shut==Was) continue;
        const double Turn=.50*FMath::SmoothStep(0.,1.,C.Shut); const FVector Hinge(0.,0.,-6.);
        for(int K=0;K<2;K++) { const FQuat Q(FVector::ForwardVector,K?-Turn:Turn); auto& B=S.Reef[K?S.Twin:S.Clam]; const FTransform T=FTransform(Q,Hinge-Q.RotateVector(Hinge))*C.At; const int32 Slot=K?C.Right:C.Left; B.At[Slot]=T; B.Part->UpdateInstanceTransform(Slot,T,false,false,true); }
        bMoved=true;
    }
    if(bMoved) for(int Row:{S.Clam,S.Twin}) S.Reef[Row].Part->MarkRenderStateDirty();
}

// Light through the leaves: beams as wide as an arm or as a door, in companies, all leaning the way the sun stands. They are gone at night and in the rain (M_Bundel).
void AIslandPilot::LightJungle(const FVector& Me)
{
    using namespace zuidshow; auto& S=ZuidShow; if(!S.Shafts[0]) return; constexpr int Out=6; constexpr double Cell=zuid::ShaftCell; const FVector To=Heavens.SunHeld;
    const bool bHere=To.Z>.2 && shape::Part(Biome::Jungle,Me.X,Me.Y)+shape::Part(Biome::Swamp,Me.X,Me.Y)>.05; if(!bHere && S.Lit.IsEmpty()) return;
    const FVector Steep=(To.Z>.42?To:FVector(To.X,To.Y,.42)).GetSafeNormal(); const FQuat Lean=FRotationMatrix::MakeFromZ(Steep).ToQuat();
    const FIntPoint Mid(FMath::FloorToInt(Me.X/Cell),FMath::FloorToInt(Me.Y/Cell)); const auto Away=[&](const FIntPoint& C) { return FVector2D(C.X-Mid.X,C.Y-Mid.Y).Size(); };
    for(auto It=S.Lit.CreateIterator();It;++It) if(!bHere || Away(It->Key)>Out+1.2) { if(It->Value>=0) { S.bTaken[It->Value]=false; S.Shafts[It->Value]->SetVisibility(false); } It.RemoveCurrent(); }
    if(!bHere) return;
    if(FVector::DistSquared(To,S.ShaftTo)>1.e-6) {
        S.ShaftTo=To; for(int K=0;K<FZuidShow::Beams;K++) if(S.bTaken[K]) S.Shafts[K]->SetWorldRotation(Lean);
        if(auto* Light=Cast<UMaterialInstanceDynamic>(S.Shafts[0]->GetMaterial(0))) { Light->SetVectorParameterValue(TEXT("Axis"),FLinearColor(Steep)); Light->SetScalarParameterValue(TEXT("Sun"),float(FMath::SmoothStep(.2,.5,To.Z))); }
    }
    // Nearest squares first, a few at a time: asking the land costs something.
    int Asked=0;
    for(int R=0;R<=Out;R++) for(int J=-R;J<=R;J++) for(int I=-R;I<=R;I++) {
        if(FMath::Max(FMath::Abs(I),FMath::Abs(J))!=R || (Asked>=8 && !bPhoto)) continue; const FIntPoint C=Mid+FIntPoint(I,J); if(Away(C)>Out+.3 || S.Lit.Contains(C)) continue;
        int Free=-1; for(int K=0;K<FZuidShow::Beams && Free<0;K++) if(!S.bTaken[K]) Free=K; if(Free<0) return;
        zuid::Shaft W; Asked++; const bool bSun=zuid::Shafted(C.X,C.Y,W); const FLinearColor Under=bSun?LandAt(W.x,W.y):FLinearColor::Black; if(Under.G<.34f || Under.R<.42f) { S.Lit.Add(C,-1); continue; }       // a sunbeam needs a crown to fall through, and stays off the road
        S.Lit.Add(C,Free); S.bTaken[Free]=true; auto* Tube=S.Shafts[Free]; Tube->SetWorldTransform(FTransform(Lean,FVector(W.x,W.y,W.z)*100.,FVector(W.r,W.r,1.))); Tube->SetVisibility(true);
    }
}

// It rained in the desert. Everything that waited under the sand comes up at once: a ring of colour runs out from his feet, and wherever he goes there are flowers, until it has been dry for a good while.
void AIslandPilot::GrowBloom(const FVector& Me,double Dt)
{
    using namespace zuidshow; auto& S=ZuidShow; const auto& Wx=Game.weather; constexpr double Cell=zuid::BloomCell; constexpr int Out=6; const double Now=Game.time;
    S.Rained=FMath::Clamp(S.Rained+(Wx.rain>.2?Dt/9.:-Dt/1100.),0.,1.);
    if(bPhoto && Wx.rain>.2) S.Rained=1.;
    if(!S.bBloom) { if(S.Rained<.8 || !S.Field[0].Part || shape::Part(Biome::Desert,Me.X,Me.Y)<.35) return; S.bBloom=true; S.bWilts=false; S.BloomAt=bPhoto?Now-60.:Now; S.BloomFrom=Me; for(auto& B:S.Field) if(B.Part) B.Part->SetVisibility(true); }
    if(!S.bWilts && S.Rained<.2) { S.bWilts=true; S.WiltAt=Now; for(auto& Pair:S.Flowers) for(auto& F:Pair.Value) { F.Gone=Now+Dice01(F.At)*30.; F.Drawn=-1.f; } }
    if(S.bWilts && S.Rained>.8) { S.bWilts=false; for(auto& Pair:S.Flowers) for(auto& F:Pair.Value) { F.Born=Now+Dice01(F.At)*2.; F.Gone=1.e12; F.Drawn=-1.f; } }
    const auto Drop=[&S](const FZuidShow::FBlade& F) { auto& B=S.Field[F.Row]; B.Free.Add(F.Slot); B.Part->UpdateInstanceTransform(F.Slot,Gone,false,false,true); B.bDirty=true; };
    const FIntPoint Mid(FMath::FloorToInt(Me.X/Cell),FMath::FloorToInt(Me.Y/Cell)); const auto Away=[&](const FIntPoint& C) { return FVector2D(C.X-Mid.X,C.Y-Mid.Y).Size(); };
    for(auto It=S.Flowers.CreateIterator();It;++It) if(Away(It->Key)>Out+1.5) { for(const auto& F:It->Value) Drop(F); It.RemoveCurrent(); }
    if(!S.bWilts) {
        static std::vector<zuid::Sprout> New; int Made=0;
        for(int J=-Out;J<=Out && Made<4;J++) for(int I=-Out;I<=Out && Made<4;I++) {
            const FIntPoint C=Mid+FIntPoint(I,J); if(Away(C)>Out+.3 || S.Flowers.Contains(C)) continue; auto& Mine=S.Flowers.Add(C); zuid::Bloom(C.X,C.Y,New); if(!New.empty()) Made++;
            for(const auto& P:New) {
                auto& B=S.Field[P.row]; if(!B.Part) continue; FZuidShow::FBlade F; F.Row=P.row; const FQuat Lean=FQuat::FindBetweenNormals(FVector::UpVector,FVector(P.nx,P.ny,1.).GetSafeNormal());
                F.At=FTransform(Lean*FQuat(FVector::UpVector,P.yaw),FVector(P.x,P.y,P.z)*100.,FVector(P.size)); F.Born=FMath::Max(Now+Dice01(F.At)*1.3,S.BloomAt+FVector::Dist2D(S.BloomFrom,F.At.GetLocation()*.01)/4.2+Dice01(F.At)*1.6);
                if(B.Free.Num()) F.Slot=B.Free.Pop(EAllowShrinking::No); else { F.Slot=B.At.Add(Gone); B.Part->AddInstance(Gone); }
                Mine.Add(F); B.bDirty=true;
            }
        }
    }
    int Left=0;
    for(auto& Pair:S.Flowers) for(auto& F:Pair.Value) {
        const double In=Now-F.Born,Off=Now-F.Gone; const float Big=Off>0.?float(FMath::Max(.001,1.-Off/3.)):In<=0.?.001f:In>=1.3?1.f:float(1.-FMath::Exp(-4.6*In)*FMath::Cos(7.*In)); if(Off<3.) Left++; if(Big==F.Drawn) continue;
        F.Drawn=Big; FTransform T=F.At; T.SetScale3D(F.At.GetScale3D()*FVector(.4+.6*Big,.4+.6*Big,1.)*FMath::Max(.001f,Big)); auto& B=S.Field[F.Row]; B.Part->UpdateInstanceTransform(F.Slot,T,false,false,true); B.bDirty=true;
    }
    for(auto& B:S.Field) if(B.bDirty) { B.bDirty=false; B.Part->MarkRenderStateDirty(); }
    if(S.bWilts && !Left) { for(auto& Pair:S.Flowers) for(const auto& F:Pair.Value) S.Field[F.Row].Free.Add(F.Slot); S.Flowers.Empty(); S.bBloom=S.bWilts=false; for(auto& B:S.Field) if(B.Part) B.Part->SetVisibility(false); }
}

void AIslandPilot::AnimateZuid(double Dt)
{
    using namespace zuidshow; using Mask=EIslandMask;
    auto& S=ZuidShow; auto& W=S.Warm; auto& Fx=Effects; auto& Luck=S.Dice;
    if(bGarage || Dt<=0.) return;
    // The first of the two sounds that there is, from its place: softer with the distance, on the side where it is.
    const auto Hear=[this](const TCHAR* Own,const TCHAR* Else,double Gain,const FVector& At,double Near,double Rate=1.) {
        int Which=Find(Own); if(Which<0 || !Sounds.Waves[Which].Num()) Which=Find(Else); if(Which<0) return;
        const FVector D=At-Camera->GetComponentLocation()*.01; const double Far=D.Size(),Loud=Gain/(1.+FMath::Square(Far/Near)); if(Loud<.015) return;
        Sounds.Play(ESound(Which),Loud,FMath::Clamp(FVector::DotProduct(D/FMath::Max(1.,Far),Camera->GetRightVector())*.7,-1.,1.),Rate); };
    if(!S.bTried) {
        S.bTried=true;
        const auto Row=[&](FZuidShow::FRow& R,const TCHAR* Name,int Many) {
            if(!LandModel(Name)) return;
            R.Part=LandRow(Name,true,260.f); if(!R.Part) return;
            R.Now.Init(Gone,Many); R.Was=R.Now; Stirs(R.Part); R.Part->AddInstances(R.Now,false,false); R.Part->SetVisibility(false); };
        for(int K=0;K<FZuidShow::Kinds;K++) Row(S.Balls[K],BallNames[K],FZuidShow::PerSort);
        Row(S.Thorax,TEXT("vlinder_lijf"),zuid::Swarm::Many); Row(S.Wings[0],TEXT("vlinder_links"),zuid::Swarm::Many); Row(S.Wings[1],TEXT("vlinder_rechts"),zuid::Swarm::Many);
        Row(S.Mud,TEXT("rol_bel"),int(UE_ARRAY_COUNT(S.Blobs)));
        static const TCHAR* const Blooms[]={TEXT("flowers_woestijn_goud"),TEXT("flowers_woestijn_paars"),TEXT("flowers_woestijn_roze")};
        for(int K=0;K<zuid::BloomRows;K++) if(LandModel(Blooms[K])) if(auto* Part=LandRow(Blooms[K],false,70.f)) { S.Field[K].Part=Part; S.Field[K].At.Init(Gone,500); Part->AddInstances(S.Field[K].At,false,false); Part->SetVisibility(false); for(int I=0;I<500;I++) S.Field[K].Free.Add(I); }
        Row(S.Fish,TEXT("dier_vliegvis"),int(UE_ARRAY_COUNT(S.Leaps)));
        // Small fish move all the time: their shadows would have the whole reef drawn again.
        { static const TCHAR* const Names[]={TEXT("vis_goud"),TEXT("vis_blauw"),TEXT("vis_geel"),TEXT("vis_zilver"),TEXT("vis_streep"),TEXT("vis_papegaai")}; static const int Rooms[]={240,152,40,174,35,24};
          for(int K=0;K<int(zuid::Fin::Sorts);K++) if(LandModel(Names[K])) if(auto* Part=LandRow(Names[K],false,75.f)) { auto& R=S.Fins[K]; R.Part=Part; R.Now.Init(Gone,Rooms[K]); R.Was=R.Now; Stirs(Part); Part->AddInstances(R.Now,false,false); Part->SetVisibility(false); } }
        if(LandModel(TEXT("vis_geel"))) if(auto* Part=LandRow(TEXT("vis_geel"),false,30.f)) { auto& R=S.Goby; R.Part=Part; R.Now.Init(Gone,zuid::Beach::Gobies); R.Was=R.Now; Stirs(Part); Part->AddInstances(R.Now,false,false); Part->SetVisibility(false); }
        Row(S.Crab,TEXT("dier_krab"),zuid::Beach::Crabs); Row(S.Shell,TEXT("dier_schildpad_lijf"),zuid::Beach::Young+1); Row(S.Paddle[0],TEXT("dier_schildpad_links"),zuid::Beach::Young+1); Row(S.Paddle[1],TEXT("dier_schildpad_rechts"),zuid::Beach::Young+1);
        for(int K=0;K<FZuidShow::Feathers;K++) { const FString N=FString(TEXT("vogel_"))+Feathers[K]; Row(S.Bodies[K],*(N+TEXT("_lijf")),32); Row(S.Left[K],*(N+TEXT("_links")),32); Row(S.Right[K],*(N+TEXT("_rechts")),32); }
    }
    const Pose& P=Game.Player(); const auto& Wx=Game.weather; const bool Foot=Game.active==island::Foot; const double Speed=FMath::Abs(P.speed);
    const FVector Eye=Camera->GetComponentLocation()*.01, Me(P.x,P.y,P.z), Nose(FMath::Cos(P.yaw),FMath::Sin(P.yaw),0.);
    const Biome Here=shape::CountryAt(P.x,P.y).first;

    GrowReef(Eye); if(!bPhoto) ShyClams(Me,FMath::Min(Dt,.1),[&](const FVector& At,double Size) { Hear(TEXT("zuid_schelp"),TEXT("bubbles"),.55,At,9.,FMath::Clamp(1.25-.25*Size,.8,1.15)); });
    GrowBloom(bPhoto?Eye:Me,FMath::Min(Dt,.1)); LightJungle(bPhoto?Eye:Me);

    // ---- Everybody who can push something
    zuid::Hand Hands[2+island::Company::Most]; int Many=0;
    Hands[Many++]={P.x,P.y,P.z,Nose.X*P.speed,Nose.Y*P.speed,P.vz,Foot?.38:FMath::Max(.5,Game.Ride().width*.5),Foot?1.5:1.7,!Foot};
    if(Game.pet.on && Game.pet.ride<0) Hands[Many++]={Game.pet.x,Game.pet.y,Game.pet.z,FMath::Cos(Game.pet.yaw)*Game.pet.speed,FMath::Sin(Game.pet.yaw)*Game.pet.speed,Game.pet.vz,.3,.7,false};
    // His father plays along in a game of his own: whatever wakes, rolls or flies up for him does so here as well, at the same moment.
    for(const auto& F:Game.company.all) if(F.here && !F.guest && FMath::Square(F.x-P.x)+FMath::Square(F.y-P.y)<FMath::Square(260.)) Hands[Many++]={F.x,F.y,F.z,F.vx,F.vy,F.vz,F.rides?FMath::Max(.5,F.width*.5):.38,F.rides?1.7:1.5,F.rides};
    zuid::Sky Sky; Sky.time=Game.time; Sky.hour=Wx.hour; Sky.night=Wx.Night(); Sky.wet=FMath::Max(Wx.wet,Wx.rain); Sky.snow=Wx.white; Sky.wind=Wx.wind;
    const auto Solid=[&](double X,double Y,double Z,double R,double& Nx,double& Ny) {
        if(!Game.Obstructed(X,Y,Z-R*.6,R*.8,R)) return false;
        Nx=Ny=0.; for(int K=0;K<8;K++) { const double A=K*.7853982,Cx=FMath::Cos(A),Cy=FMath::Sin(A); if(!Game.Obstructed(X+Cx*(R+.35),Y+Cy*(R+.35),Z-R*.6,.1,R)) { Nx+=Cx; Ny+=Cy; } }
        const double L=FMath::Sqrt(Nx*Nx+Ny*Ny); if(L<.05) return false; Nx/=L; Ny/=L; return true; };
    W.Step(FMath::Min(Dt,.1),Sky,std::span<const zuid::Hand>(Hands,size_t(Many)),Solid);
    if(bPhoto) for(auto& G:W.geysers) if(FVector::Dist2D(Eye,FVector(G.x,G.y,0.))<220.) { G.state=zuid::Geyser::Blows; G.t=G.sea?.6:2.6; G.high=G.size*(G.sea?10.:16.); }      // a photograph never comes at the wrong moment

    // ---- A geyser that blows lifts him: up he goes, and down again on his own feet
    if(const double Up=W.Lift(P.x,P.y,P.z); Up>0. && Foot && !Game.Swimming()) { auto& Him=Game.fleet[island::Foot]; Him.vz=FMath::Max(Him.vz,Up); if(!Game.airborne) { Game.airborne=true; Him.z+=.1; } }

    // ---- What happened: sounds and dust
    for(const auto& E:W.signs) {
        const FVector At(E.x,E.y,E.z); using G=zuid::Sign;
        switch(E.what) {
        case G::Bounce: if(E.sort==int(Round::Tumble)) { if(E.much>.3) Hear(TEXT("zuid_tumble"),TEXT("crop_rustle"),.12*E.much,At,9.,1.5); } else Hear(TEXT("zuid_kokos"),TEXT("kokosnoot"),.5*E.much,At,8.,1.+Luck.FRandRange(-.1f,.1f)); break;
        case G::Splash: Hear(TEXT("zuid_kokos_plons"),TEXT("splash_small"),.4*E.much+.1,At,9.,1.3); for(int K=0;K<9;K++) Fx.Emit(At,FVector(Luck.FRandRange(-1.5f,1.5f),Luck.FRandRange(-1.5f,1.5f),Luck.FRandRange(1.5f,3.4f)),FLinearColor(.85f,.95f,1.f,.6f),Mask::Drop,.7,.05,0.,9.8); break;
        case G::Kick: Hear(TEXT("zuid_kokos"),TEXT("ball_kick"),.45*E.much,At,8.); break;
        case G::Birds: Hear(TEXT("zuid_vogels_op"),TEXT("leaf_burst"),.55*E.much+.2,At,20.,1.2); if(E.sort==0) Hear(TEXT("papegaai"),TEXT("parrot"),.4,At,22.,1.1); break;
        case G::Rumble: if(E.sort==1) { Hear(TEXT("zuid_spuitgat_zuigt"),TEXT("bubbles"),.45,At,14.,.55); break; } Hear(TEXT("zuid_geiser_borrel"),TEXT("bubbles"),.8,At,22.,.7); break;
        case G::Blow: if(E.sort==1) { Hear(TEXT("zuid_spuitgat"),TEXT("splash_big"),.85,At,26.,.75); break; } Hear(TEXT("zuid_geiser_spuit"),TEXT("spoor_stoom_sis"),.9,At,30.,.8); Hear(TEXT("zuid_geiser_spuit2"),TEXT("splash_big"),.4,At,24.,.9); break;
        default: break;
        }
    }

    // ---- The rows: what rolls
    const auto Show=[&](FZuidShow::FRow& R,int Live) {
        if(!R.Part) return;
        if(!Live && !R.Live) return;
        if(Live && !R.Live) { R.Part->SetVisibility(true); R.Was=R.Now; }
        R.Part->BatchUpdateInstancesTransforms(0,R.Now,R.Was,true,true,true); R.Was=R.Now; if(!Live) R.Part->SetVisibility(false); R.Live=Live; };
    for(int K=0;K<FZuidShow::Kinds;K++) {
        auto& R=S.Balls[K]; if(!R.Part) continue; int Live=0; const double Model=zuid::Size(Round(K));
        for(const auto& B:W.balls) if(B.on && int(B.sort)==K && Live<R.Now.Num()) { const FTransform T(FQuat(B.q[0],B.q[1],B.q[2],B.q[3]),FVector(B.x,B.y,B.z)*100.,FVector(B.r/Model*FMath::Max(.01,1.-B.gone))); if(Live>=R.Live) R.Was[Live]=T; R.Now[Live++]=T; }
        for(int I=Live;I<FMath::Max(Live,R.Live);I++) R.Now[I]=R.Was[I]=Gone;
        Show(R,Live);
    }
    // ---- The shoals of the reef: they open before him and before the eye that looks, and close behind him
    if(S.Fins[0].Part) {
        zuid::Hand Near[3+island::Company::Most]; int All=0; for(int K=0;K<Many;K++) Near[All++]=Hands[K]; Near[All++]={Eye.X,Eye.Y,Eye.Z-.1,0.,0.,0.,.34,.2,false}; const FVector Mid=bPhoto?Eye:Me; const std::span<const zuid::Hand> Who(Near,size_t(All));
        // A photograph finds them where they would have been all along.
        if(bPhoto && FVector::Dist(Eye,S.FinEye)>15.) { S.FinEye=Eye; if(S.bReef) for(int K=0;K<420;K++) S.Shoals.Step(1./30.,Sky,Who,Mid.X,Mid.Y,Mid.Z,true); }
        S.Shoals.Step(FMath::Min(Dt,.1),Sky,Who,Mid.X,Mid.Y,Mid.Z,S.bReef);
        int Live[int(zuid::Fin::Sorts)]={}; uint32 Mark[int(zuid::Fin::Sorts)]={};
        for(const auto& Shoal:S.Shoals.all) if(Shoal.on && Shoal.grow>0.) {
            const int K=int(Shoal.home.sort); auto& R=S.Fins[K]; if(!R.Part || Live[K]+Shoal.n>R.Now.Num()) continue; Mark[K]=Mark[K]*31u+Shoal.home.seed; const FVector Ahead(K==int(zuid::Fin::Parrot)?14.:5.,0.,0.);
            for(int I=0;I<Shoal.n;I++) {      // a fish swims with its tail: it turns about a spot behind its head
                const auto& F=Shoal.fish[size_t(I)]; const double Pace=FMath::Sqrt(F.vx*F.vx+F.vy*F.vy+F.vz*F.vz),Tail=FMath::Sin(F.beat)*(.09+.06*FMath::Min(Pace,2.5)),Big=F.size*FMath::Max(.02,Shoal.grow);
                const FQuat Lie(FRotator(FMath::RadiansToDegrees(F.pitch),FMath::RadiansToDegrees(F.yaw),0.)),All2=Lie*FQuat(FVector::UpVector,Tail);
                R.Now[Live[K]++]=FTransform(All2,FVector(F.x,F.y,F.z)*100.+(Lie.RotateVector(Ahead)-All2.RotateVector(Ahead))*Big,FVector(Big));
            }
        }
        for(int K=0;K<int(zuid::Fin::Sorts);K++) { auto& R=S.Fins[K]; if(!R.Part) continue; for(int I=Live[K];I<R.Live;I++) R.Now[I]=Gone; if(Mark[K]!=S.FinMark[K]) { S.FinMark[K]=Mark[K]; R.Was=R.Now; } Show(R,Live[K]); }      // another shoal in the row: nobody streaks from one place to the other
        if(P.z<.2 && !bPhoto) for(const auto& B:S.Shoals.bursts) { const FVector At(B.x,B.y,B.z); if(!B.nibble) Hear(TEXT("zuid_visjes"),TEXT("bubbles"),.12+.22*B.much,At,7.,1.5); else if(Find(TEXT("zuid_knabbel"))>=0) Hear(TEXT("zuid_knabbel"),TEXT("zuid_knabbel"),.3,At,5.); }
    }
    // ---- and what flies: a body and two wings
    for(int K=0;K<FZuidShow::Feathers;K++) {
        auto &B=S.Bodies[K],&L=S.Left[K],&R=S.Right[K]; if(!B.Part || !L.Part || !R.Part) continue; int Live=0;
        for(const auto& C:W.coveys) if(C.t>=0. && C.sort==K) for(int I=0;I<C.n && Live<B.Now.Num();I++) {
            const zuid::Bird Q=zuid::Warm::At(C,I); const FVector At(Q.x*100.,Q.y*100.,Q.z*100.); const double Beat=FMath::Sin(Q.beat)*46.+9.;
            const FQuat Lie(FRotator(0.,FMath::RadiansToDegrees(Q.yaw),FMath::RadiansToDegrees(Q.bank)*.8)); const FVector Big(1.+.18*(I%3));
            const FTransform T[3]={FTransform(Lie,At,Big),FTransform(Lie*FQuat(FRotator(0.,0.,Beat)),At,Big),FTransform(Lie*FQuat(FRotator(0.,0.,-Beat)),At,Big)};
            FZuidShow::FRow* const Row[3]={&B,&L,&R}; for(int M=0;M<3;M++) { if(Live>=Row[M]->Live) Row[M]->Was[Live]=T[M]; Row[M]->Now[Live]=T[M]; }
            Live++;
        }
        for(auto* Row:{&B,&L,&R}) { for(int I=Live;I<FMath::Max(Live,Row->Live);I++) Row->Now[I]=Row->Was[I]=Gone; Show(*Row,Live); }
    }

    // ---- The lianas: they stir in the wind; he hangs on one, and the one he let go of swings on alone
    if(S.Vines.Num()) {
        auto& R=S.Ropes; const bool bNew=!R.Part;
        if(bNew && LandModel(TEXT("rol_liaan"))) { R.Part=LandRow(TEXT("rol_liaan"),true,0.f); if(R.Part) { R.Now.Init(Gone,S.Vines.Num()); R.Was=R.Now; Stirs(R.Part); R.Part->AddInstances(R.Now,false,false); } }
        bool bStirs=bNew; const int On=Game.OnVine()?Game.riding:-1;
        if(R.Part) for(int K=0;K<S.Vines.Num();K++) {
            auto& V=S.Vines[K]; const double Far=FVector::Dist2D(Eye,V.Top); if(Far>160. && !bNew) continue; bStirs=true;
            FVector End;
            if(V.Chute==On) {
                if(V.Rate*Game.rideSpeed<0. && FMath::Abs(Game.ridden)>.3) { Hear(TEXT("zuid_liaan"),TEXT("whoosh"),.32,Me,12.,.7); for(int N=0;N<4;N++) Fx.Emit(V.Top+FVector(Luck.FRandRange(-2.f,2.f),Luck.FRandRange(-2.f,2.f),-.5),FVector(Luck.FRandRange(-.5f,.5f),Luck.FRandRange(-.5f,.5f),-.6),FLinearColor(.24f,.38f,.08f,.95f),Mask::Leaf,5.,.12,0.,.25,3.); }
                V.Angle=Game.ridden; V.Rate=Game.rideSpeed; V.Way=P.yaw; End=Me+FVector(FMath::Cos(P.yaw)*.20,FMath::Sin(P.yaw)*.20,1.35);
            } else {
                for(double Left=FMath::Min(Dt,.1);Left>0.;Left-=1./90.) { const double H=FMath::Min(Left,1./90.); V.Rate-=(9.81/V.Rope*FMath::Sin(V.Angle)+V.Rate*.22)*H; V.Angle=FMath::Clamp(V.Angle+V.Rate*H,-1.1,1.1); }
                const FVector Low=V.Top-FVector(0.,0.,V.Rope); if(FVector::Dist2D(Low,Me)<(Foot?1.:2.2) && P.z>Low.Z-2.5 && P.z<Low.Z+4. && Speed>.6 && FMath::Abs(V.Angle)<.12) { V.Way=P.yaw; V.Angle=0.; V.Rate=FMath::Min(4.,Speed*.7)/V.Rope; }
                const double Sway=.012+.05*Wx.wind,A=V.Angle+Sway*FMath::Sin(Game.time*.9+K*1.7),B=Sway*.7*FMath::Sin(Game.time*.7+K*2.9);
                End=V.Top+FVector(FMath::Cos(V.Way)*FMath::Sin(A)-FMath::Sin(V.Way)*B,FMath::Sin(V.Way)*FMath::Sin(A)+FMath::Cos(V.Way)*B,-FMath::Cos(A))*V.Rope;
            }
            const FTransform T(FQuat::FindBetweenNormals(FVector(0.,0.,-1.),(End-V.Top).GetSafeNormal())*FQuat(FVector::UpVector,K*2.4),V.Top*100.,FVector(1.,1.,V.Rope/10.25)); if(bNew) R.Was[K]=T; R.Now[K]=T;
        }
        if(R.Part && bStirs) { R.Part->BatchUpdateInstancesTransforms(0,R.Now,R.Was,true,true,true); R.Was=R.Now; }
    }

    // ---- The beach: crabs that dive into their hole, a turtle at night, her young in the morning
    {
        auto& B=S.Beach; const FVector See=Camera->GetForwardVector(); B.Step(FMath::Min(Dt,.1),Sky,Hands[0],See.X,See.Y);
        int Live=0; for(const auto& C:B.crabs) if(C.on && C.up>.01 && Live<S.Crab.Now.Num()) {
            const double Waves=C.wave>.8 && FMath::Fmod(C.wave,3.4)<1.2?FMath::Sin(C.wave*13.)*9.:0.; const FTransform T(FQuat(FRotator(0.,FMath::RadiansToDegrees(C.yaw),Waves)),FVector(C.x,C.y,C.z-.20*(1.-C.up)+(C.flees?.012*FMath::Sin(Game.time*46.):0.))*100.,FVector(1.)); if(Live>=S.Crab.Live) S.Crab.Was[Live]=T; S.Crab.Now[Live++]=T; }
        for(int I=Live;I<FMath::Max(Live,S.Crab.Live);I++) S.Crab.Now[I]=S.Crab.Was[I]=Gone;
        Show(S.Crab,Live);
        Live=0; for(const auto& Q:B.gobies) if(Q.on && Live<S.Goby.Now.Num()) { const FTransform T(FQuat(FRotator(0.,FMath::RadiansToDegrees(Q.yaw)+FMath::Sin(Q.beat)*(5.+9.*Q.fast),0.)),FVector(Q.x,Q.y,Q.z)*100.,FVector(.42+.2*((Q.cx*7+Q.cy*13)&3)/3.)); if(Live>=S.Goby.Live) S.Goby.Was[Live]=T; S.Goby.Now[Live++]=T; }
        for(int I=Live;I<FMath::Max(Live,S.Goby.Live);I++) S.Goby.Now[I]=S.Goby.Was[I]=Gone;
        Show(S.Goby,Live);
        if(B.popped!=S.Popped) { S.Popped=B.popped; Hear(TEXT("zuid_krab"),TEXT("crop_rustle"),.16,Me,8.,1.9); }
        Live=0; const bool bThere=S.Shell.Part && S.Paddle[0].Part && S.Paddle[1].Part;
        if(bThere) for(const auto& T:B.turtles) if(T.on && Live<S.Shell.Now.Num()) {
            const FTransform Body(FQuat(FRotator(FMath::RadiansToDegrees(T.pitch),FMath::RadiansToDegrees(T.yaw),FMath::RadiansToDegrees(T.roll))),FVector(T.x,T.y,T.z)*100.,FVector(T.size));
            const double Stroke=FMath::Sin(T.beat)*34.,Lift=FMath::Cos(T.beat)*13.; const bool bMother=T.size>.5; const double Other=bMother?1.:-1.;        // she pulls with both at once, the young one after the other
            const FTransform Wing[2]={FTransform(FQuat(FRotator(0.,Stroke,Lift)),FVector(30.,-30.,13.)),FTransform(FQuat(FRotator(0.,-Stroke*Other,-Lift*Other)),FVector(30.,30.,13.))};
            FZuidShow::FRow* const Rows[3]={&S.Shell,&S.Paddle[0],&S.Paddle[1]}; const FTransform All[3]={Body,Wing[0]*Body,Wing[1]*Body}; for(int M=0;M<3;M++) { if(Live>=Rows[M]->Live) Rows[M]->Was[Live]=All[M]; Rows[M]->Now[Live]=All[M]; }
            Live++;
        }
        for(auto* One:{&S.Shell,&S.Paddle[0],&S.Paddle[1]}) { for(int I=Live;I<FMath::Max(Live,One->Live);I++) One->Now[I]=One->Was[I]=Gone; Show(*One,Live); }
        if(B.dug!=S.Dug) { S.Dug=B.dug; const auto& T=B.turtles.back(); const FVector At(T.x-FMath::Cos(T.yaw)*.5,T.y-FMath::Sin(T.yaw)*.5,T.z+.1); Hear(TEXT("zuid_zand"),TEXT("crop_rustle"),.3,At,9.,.8);
            for(int N=0;N<10;N++) Fx.Emit(At,FVector(-FMath::Cos(T.yaw)*Luck.FRandRange(.6f,2.4f)+Luck.FRandRange(-.6f,.6f),-FMath::Sin(T.yaw)*Luck.FRandRange(.6f,2.4f)+Luck.FRandRange(-.6f,.6f),Luck.FRandRange(.8f,2.f)),FLinearColor(.72f,.60f,.42f,.55f)*float(.25+.75*Wx.Daylight()),Mask::Smoke,.8,.06,.15,6.); }
    }

    const double Bright2=.30+.70*Wx.Daylight();
    // ---- The mud pots: a bubble swells, trembles and bursts with a sound that makes him laugh. When he stands close they do their best for him
    if(S.Mud.Part) {
        S.NextBlob-=Dt;
        if(S.NextBlob<=0.) {
            S.NextBlob=.5; const zuid::Wonder* Pot=nullptr; double Least=70.;
            for(const auto& Q:zuid::Wonders()) if(Q.what==zuid::Find::Pool && !FCStringAnsi::Strcmp(Q.name,"modder")) { const double Far=FVector::Dist2D(Eye,FVector(Q.x,Q.y,0.)); if(Far<Least) { Least=Far; Pot=&Q; } }
            if(Pot) { S.NextBlob=Least<9.?Luck.FRandRange(.10f,.38f):Luck.FRandRange(.3f,1.1f);
                for(auto& B:S.Blobs) if(B.T<0.) { const double A=Luck.FRand()*6.2832,R=Pot->size*.78*FMath::Sqrt(Luck.FRand()); B.At=FVector(Pot->x+FMath::Cos(A)*R,Pot->y+FMath::Sin(A)*R,Pot->z-Pot->b); B.T=0.; B.Size=Luck.FRand()<.16f?Luck.FRandRange(.9f,1.35f):Luck.FRandRange(.22f,.6f); B.Life=.7+1.5*B.Size; break; } }
        }
        int Live=0;
        for(auto& B:S.Blobs) if(B.T>=0.) {
            B.T+=Dt; const double U=B.T/B.Life;
            if(U>=1.) {
                B.T=-1.; Hear(TEXT("zuid_modder"),TEXT("bubbles"),.35+.35*B.Size,B.At,7.,1.5-.75*FMath::Min(1.,B.Size)+Luck.FRandRange(-.08f,.08f));
                for(int N=0;N<6+int(12*B.Size);N++) { const double A=Luck.FRand()*6.2832,V=Luck.FRandRange(.6f,1.9f)*(.6+B.Size); Fx.Emit(B.At+FVector(FMath::Cos(A),FMath::Sin(A),.6)*B.Size*.4,FVector(FMath::Cos(A)*V,FMath::Sin(A)*V,Luck.FRandRange(1.2f,3.4f)*(.6+.5*B.Size)),FLinearColor(.12f,.10f,.085f,1.f)*float(Bright2),Mask::Drop,.8,.03+.035*B.Size,0.,9.8); }
                Fx.Emit(B.At+FVector(0.,0.,.2),FVector(0.,0.,.7),FLinearColor(.85f,.86f,.84f,.16f)*float(Bright2),Mask::Smoke,1.6,.25+.3*B.Size,.6,-.1,.3); continue;
            }
            const double Grow=B.Size*(1.-FMath::Pow(1.-U,2.4)),Wobble=.05*FMath::Sin(B.T*17.); const FTransform T(FQuat(FRotator(0.,B.At.X*57.,0.)),B.At*100.,FVector(Grow*(1.+Wobble),Grow*(1.-Wobble),Grow*(.85+.35*U-Wobble)));
            if(Live>=S.Mud.Live) S.Mud.Was[Live]=T; S.Mud.Now[Live++]=T;
        }
        for(int I=Live;I<S.Mud.Live;I++) S.Mud.Now[I]=S.Mud.Was[I]=Gone;
        Show(S.Mud,Live);
    }

    const auto Any2=[&](double A,double B) { return double(Luck.FRandRange(float(A),float(B))); };
    // ---- Flying fish: whoever sails fast over warm deep water has a handful of them beside his bow now and then
    if(S.Fish.Part) {
        const bool bSails=!Foot && Speed>6. && P.z<1.5 && Game.KindOf(Game.active)==Kind::Boat; int Live=0;
        const auto Plop=[&](const FVector& At) { for(int N=0;N<7;N++) Fx.Emit(FVector(At.X,At.Y,.05),FVector(Any2(-.9,.9),Any2(-.9,.9),Any2(.8,2.4)),FLinearColor(.88f,.95f,1.f,.6f)*float(.30+.70*Wx.Daylight()),Mask::Drop,.55,.035,0.,9.8); };
        if(bSails && (S.NextLeap-=Dt)<=0.) {
            S.NextLeap=6.+Luck.FRand()*16.; const double Side=Luck.FRand()<.5f?-1.:1.; const FVector Right(-Nose.Y,Nose.X,0.); const FVector From=Me+Nose*(Game.Ride().length*.5+4.+Speed*.35)+Right*Side*(Game.Ride().width*.5+1.6);
            const bool bWarm=P.y>1000. || shape::SeabedAt(P.x,P.y)==shape::Seabed::Reef || shape::SeabedAt(P.x,P.y)==shape::Seabed::White; int Left=bWarm && Terrain(From.X,From.Y)<-1.6?Luck.RandRange(3,8):0;
            for(auto& F:S.Leaps) if(!F.on && Left>0) { Left--; F.on=true; F.T=-.16*Left; F.At=From+Nose*Any2(-1.5,3.5)+Right*Side*Any2(0.,2.6); F.At.Z=-.1; F.Way=Nose*(Speed+Any2(.5,2.6))+Right*Side*Any2(.6,2.2)+FVector(0.,0.,Any2(2.5,3.7)); }
        }
        for(auto& F:S.Leaps) if(F.on) {
            const double Was=F.T; F.T+=Dt; if(F.T<0.) continue; if(Was<0.) Plop(F.At);
            F.Way.Z-=(F.Way.Z>0.?6.2:3.4)*Dt; F.At+=F.Way*Dt;                     // it glides on its wings: down more slowly than up
            if(F.At.Z<-.15 || Terrain(F.At.X,F.At.Y)>F.At.Z) { F.on=false; Plop(F.At); Hear(TEXT("zuid_kokos_plons"),TEXT("splash_small"),.2,F.At,8.,1.7); continue; }
            const FTransform T(FQuat(FRotator(FMath::RadiansToDegrees(FMath::Atan2(F.Way.Z,F.Way.Size2D())),FMath::RadiansToDegrees(FMath::Atan2(F.Way.Y,F.Way.X)),14.*FMath::Sin(F.T*21.))),F.At*100.,FVector(1.5)); if(Live>=S.Fish.Live) S.Fish.Was[Live]=T; S.Fish.Now[Live++]=T;
        }
        for(int I=Live;I<S.Fish.Live;I++) S.Fish.Now[I]=S.Fish.Was[I]=Gone;
        Show(S.Fish,Live);
    }

    // ---- The trays of the giant lily: he steps on one, it dips and rocks, and rings run out from under it
    if(S.Pads.Num()) {
        auto& R=S.Trays; const bool bNew=!R.Part;
        if(bNew && LandModel(TEXT("lelie_reus_a"))) { R.Part=LandRow(TEXT("lelie_reus_a"),false,0.f); if(R.Part) { R.Now.Init(Gone,S.Pads.Num()); R.Was=R.Now; Stirs(R.Part); R.Part->AddInstances(R.Now,false,false); } }
        bool bStirs=bNew;
        if(R.Part) for(int K=0;K<S.Pads.Num();K++) {
            auto& Q=S.Pads[K]; const double Far=FVector::Dist2D(Eye,Q.At); if(Far>70. && !bNew) continue; bStirs=true; const FVector2D Off(P.x-Q.At.X,P.y-Q.At.Y); const bool bOn=Foot && Off.Size()<zuid::Tray*Q.Size && P.z<Q.At.Z+.45 && P.z>Q.At.Z-.2 && !Game.airborne;
            if(bOn!=Q.bOn) { Q.bOn=bOn; Q.Rate+=bOn?-.34:.22; if(bOn) { Hear(TEXT("zuid_blad"),TEXT("splash_small"),.22,Me,8.,.8); for(int N=0;N<8;N++) { const double A=N*.785; Fx.Emit(Q.At+FVector(FMath::Cos(A),FMath::Sin(A),.02)*zuid::Tray*Q.Size,FVector(FMath::Cos(A)*.5,FMath::Sin(A)*.5,.7),FLinearColor(.85f,.93f,.9f,.45f)*float(Bright2),Mask::Drop,.5,.025,0.,9.8); } } }
            const double Goal=bOn?-.055:0.; for(double Left=FMath::Min(Dt,.1);Left>0.;Left-=1./90.) { const double H=FMath::Min(Left,1./90.); Q.Rate+=((Goal-Q.Dip)*46.-Q.Rate*3.1)*H; Q.Dip+=Q.Rate*H; } Q.Dip=FMath::Clamp(Q.Dip,-.12,.05);
            Q.Tip+=((bOn?Off/FMath::Max(.5,zuid::Tray*Q.Size)*7.:FVector2D::ZeroVector)-Q.Tip)*FMath::Min(1.,Dt*5.); const double Sway=.35*FMath::Sin(Game.time*.8+K*1.7)*(1.+2.*Wx.wind);
            const FTransform T(FQuat(FRotator(-Q.Tip.X+Sway,0.,Q.Tip.Y))*FQuat(FVector::UpVector,Q.Yaw),(Q.At+FVector(0.,0.,Q.Dip+.004))*100.,FVector(Q.Size)); if(bNew) R.Was[K]=T; R.Now[K]=T;
        }
        if(R.Part && bStirs) { R.Part->BatchUpdateInstancesTransforms(0,R.Now,R.Was,true,true,true); R.Was=R.Now; }
    }

    // ---- The sleds of the great dunes
    if(S.Sleds.Num()) {
        const bool bNew=!S.Boards[0].Part; const TCHAR* const Names[2]={TEXT("duin_slee_a"),TEXT("duin_slee_b")}; const auto& All=zuid::SandLanes();
        if(bNew) for(int K=0;K<2;K++) if(LandModel(Names[K])) if(auto* Part=LandRow(Names[K],true,260.f)) { auto& R=S.Boards[K]; R.Part=Part; R.Now.Init(Gone,(S.Sleds.Num()+1)/2); R.Was=R.Now; Stirs(Part); Part->ComponentTags.AddUnique(TEXT("Zacht")); Part->AddInstances(R.Now,false,false); }
        const auto Spot=[&](const zuid::SandLane& L,double Along,FRotator& Turn) {      // a sled lies over two spots of the lane, and its nose follows the slope
            const auto High=[&](double A) { size_t N=1; A=FMath::Clamp(A,0.,L.far.back()); while(N+1<L.far.size() && L.far[N]<A) N++; const auto &F=L.line[N-1],&T=L.line[N]; const double U=(A-L.far[N-1])/FMath::Max(1.e-6,L.far[N]-L.far[N-1]); return FVector(F.x+(T.x-F.x)*U,F.y+(T.y-F.y)*U,F.z+(T.z-F.z)*U); };
            const FVector A=High(Along-.45),B=High(Along+.45); Turn=(B-A).Rotation(); FVector M=High(Along); M.Z=FMath::Max(M.Z,(A.Z+B.Z)*.5)-.02; return M; };
        bool bStirs=bNew;
        for(auto& Q:S.Sleds) {
            const zuid::SandLane& L=All[size_t(Q.Lane)]; const auto& Top=L.line.front(); if(FMath::Square(Eye.X-Top.x)+FMath::Square(Eye.Y-Top.y)>FMath::Square(330.) && !bNew) continue; bStirs=true;
            const double C1=FMath::Cos(L.yaw),S1=FMath::Sin(L.yaw),Reach=L.line.size()>1?FVector2D(L.line.back().x-Top.x,L.line.back().y-Top.y).Size():1.;
            // Who sits on it: he himself, or somebody who plays along and comes down this lane.
            double To=-1.; const auto Rides=[&](double X,double Y,double Z) { const double U=(X-Top.x)*C1+(Y-Top.y)*S1,V=(Y-Top.y)*C1-(X-Top.x)*S1; if(FMath::Abs(V)>.8 || U<.35 || U>Reach) return -1.; size_t N=1; while(N+1<L.line.size() && FVector2D(L.line[N].x-Top.x,L.line[N].y-Top.y).Size()<U) N++; const auto &F=L.line[N-1],&T=L.line[N]; const double F0=FVector2D(F.x-Top.x,F.y-Top.y).Size(),F1=FVector2D(T.x-Top.x,T.y-Top.y).Size(),W1=(U-F0)/FMath::Max(1.e-6,F1-F0); if(FMath::Abs(F.z+(T.z-F.z)*W1-Z)>.7) return -1.; return L.far[N-1]+(L.far[N]-L.far[N-1])*W1; };
            if(Game.riding==Q.Chute) To=FMath::Max(.3,Rides(P.x,P.y,P.z)); else for(const auto& F:Game.company.all) if(F.here && !F.guest && !F.rides && F.vx*C1+F.vy*S1>2.8) To=FMath::Max(To,Rides(F.x,F.y,F.z));
            if(To>=0.) { Q.Held=FMath::Min(1.,Q.Held+Dt*5.); Q.Along=FMath::Lerp(Q.Along,To,Q.Held); Q.bDown=true; Q.Lies=0.; Q.Big=1.; }
            else { Q.Held=0.;
                if(Q.bDown) { Q.Lies+=Dt; const double Near=FVector2D(P.x-Q.At.X,P.y-Q.At.Y).Size(); if(Q.Lies>3.5 && (Near>7. || Q.Lies>12.)) Q.bDown=false; }      // it runs on by itself for a moment, and lies still
                if(Q.bDown && Q.Lies<1.1) Q.Along=FMath::Min(L.far.back(),Q.Along+Dt*3.4*FMath::Square(1.-Q.Lies/1.1));
                const bool bHome=FMath::Abs(Q.Along-.75)<.01; if(!Q.bDown && !bHome) { if((Q.Big-=Dt*3.)<=0.) { Q.Big=.01; Q.Along=.75; } } else if(!Q.bDown) Q.Big=FMath::Min(1.,Q.Big+Dt*3.); }
            FRotator Turn; Q.At=Spot(L,Q.Along,Turn); if(To>=0.) Turn.Roll=2.5*FMath::Sin(Game.time*7.3+Q.Lane); Q.Turn=Turn;
            auto& R=S.Boards[Q.Lane&1]; if(!R.Part) continue; const int K=Q.Lane/2; const FTransform T(Turn,Q.At*100.,FVector(1.12*Q.Big)); if(bNew || FVector::DistSquared(T.GetLocation(),R.Now[K].GetLocation())>FMath::Square(400.)) R.Was[K]=T; R.Now[K]=T;
        }
        if(bStirs) for(auto& R:S.Boards) if(R.Part) { R.Part->BatchUpdateInstancesTransforms(0,R.Now,R.Was,true,true,true); R.Was=R.Now; }
    }

    // ---- The beam in the hall of light turns with the sun
    if(S.Beam && FVector::Dist2D(Eye,S.BeamAt)<420.) if(const FVector To=Heavens.SunHeld; FVector::DistSquared(To,S.BeamTo)>1.e-6) {
        S.BeamTo=To; const FVector Steep=(To.Z>.35?To:FVector(To.X,To.Y,.35)).GetSafeNormal(); S.Beam->SetWorldRotation(FRotationMatrix::MakeFromZ(Steep).Rotator());      // lower than twenty degrees it would run into the wall: then it fades instead
        if(auto* Light=Cast<UMaterialInstanceDynamic>(S.Beam->GetMaterial(0))) { Light->SetVectorParameterValue(TEXT("Axis"),FLinearColor(Steep)); Light->SetScalarParameterValue(TEXT("Sun"),float(FMath::SmoothStep(.25,.6,To.Z))); }
    }
    // ---- Butterflies, a whole cloud, on the wind
    if(S.Thorax.Part && S.Wings[0].Part && S.Wings[1].Part) {
        auto& B=S.Swarm; B.Step(FMath::Min(Dt,.1),Sky,Hands[0],Here==Biome::Jungle || Here==Biome::Savanna || Here==Biome::Palms || Here==Biome::Swamp); const int Live=B.on?zuid::Swarm::Many:0;
        for(int I=0;I<Live;I++) {
            const auto& Q=B.all[size_t(I)]; const double Beat=Q.sits?52.+16.*FMath::Sin(Q.beat):14.+58.*FMath::Sin(Q.beat); const FQuat Lie(FRotator(Q.sits?0.:14.,FMath::RadiansToDegrees(Q.yaw),0.)); const FVector At(Q.x*100.,Q.y*100.,Q.z*100.+(Q.sits?0.:2.2*FMath::Sin(Q.beat+1.6))),Big(1.15+.75*FMath::Frac(I*.618));
            const FTransform T[3]={FTransform(Lie,At,Big),FTransform(Lie*FQuat(FRotator(0.,0.,Beat)),At,Big),FTransform(Lie*FQuat(FRotator(0.,0.,-Beat)),At,Big)}; FZuidShow::FRow* const Three[3]={&S.Thorax,&S.Wings[0],&S.Wings[1]};
            for(int M=0;M<3;M++) { if(I>=Three[M]->Live) Three[M]->Was[I]=T[M]; Three[M]->Now[I]=T[M]; }
        }
        for(auto* One:{&S.Thorax,&S.Wings[0],&S.Wings[1]}) { for(int I=Live;I<One->Live;I++) One->Now[I]=One->Was[I]=Gone; Show(*One,Live); }
    }

    // ---- He comes past a tree with birds in it; and a palm lets go of a nut, beside him, never on him
    S.Quiet-=Dt; S.NutAt-=Dt;
    if(S.Quiet<=0.) {
        S.Quiet=.4; const FIntPoint C(FMath::FloorToInt(P.x/32.),FMath::FloorToInt(P.y/32.)); const double Reach=Foot?9.:14.;
        const FZuidShow::FCrown* Near=nullptr; double Least=1.e9; const FZuidShow::FCrown* Palm=nullptr; int Seen=0,Palms=0;
        for(int J=-1;J<=1;J++) for(int I=-1;I<=1;I++) if(const auto* Few=S.Crowns.Find(C+FIntPoint(I,J))) for(const auto& T:*Few) {
            const double D=FVector::Dist2D(T.Top,Me); if(D<Least && T.Top.Z>P.z-2.) { Least=D; Near=&T; }
            if(T.bPalm && D>3.5 && D<19. && (T.Top-Eye).GetSafeNormal2D().Dot(Camera->GetForwardVector())>.45 && Luck.RandRange(0,Palms++)==0) Palm=&T; Seen++; }
        if(Near && Least<Reach && (Speed>2.2 || (Foot && Speed>.5)) && P.z<Near->Top.Z+4. && Luck.FRand()<(Wx.Night()>.6?.10:.5)) {
            const int Sort=Here==Biome::Jungle?0:Here==Biome::Savanna?1:Here==Biome::Swamp?2:Here==Biome::Desert?3:4;
            W.Flush(Near->Top.X,Near->Top.Y,Near->Top.Z,Sort,Luck.RandRange(6,12),Luck.FRand()<.45f); S.Quiet=16.+Luck.FRand()*22.;
        }
        if(Palm && S.NutAt<=0. && Speed<9.) { const double A=Luck.FRand()*6.283; W.Roll(Round::Nut,Palm->Top.X+FMath::Cos(A)*.7,Palm->Top.Y+FMath::Sin(A)*.7,Palm->Top.Z-.8,FMath::Cos(A)*.6,FMath::Sin(A)*.6,0.); S.NutAt=22.+Luck.FRand()*40.; }
    }

    const double Day=Wx.Daylight(), Bright=.30+.70*Day; const FVector Blow(Wx.wind*2.2,Wx.wind*4.6,0.);
    const auto Due=[&](double PerSecond,double& Left) { Left+=PerSecond*FMath::Min(Dt,.1); const int N=FMath::Min(14,int(Left)); Left=FMath::Min(Left-N,1.); return N; };
    const auto Any=[&](double A,double B) { return double(Luck.FRandRange(float(A),float(B))); };

    // ---- Whirls of dust
    for(const auto& D:W.whirls) if(D.on && FVector::Dist2D(Eye,FVector(D.x,D.y,0.))<330.) {
        const bool Red=shape::Part(Biome::Desert,D.x,D.y)>.5; const FLinearColor Tint=(Red?FLinearColor(.66f,.33f,.17f):FLinearColor(.74f,.57f,.36f))*float(Bright);
        for(int N=Due(34.*D.much+.01,S.Whirl);N>0;N--) {
            const double U=FMath::Pow(Any(0.,1.),1.5),R=D.r*(.35+1.7*U),A=Any(0.,6.283),Spin=9.-3.*U;
            Fx.Emit(FVector(D.x+FMath::Cos(A)*R,D.y+FMath::Sin(A)*R,D.z+.2+U*D.high),FVector(-FMath::Sin(A)*Spin,FMath::Cos(A)*Spin,2.2+3.*U),Tint.CopyWithNewOpacity(float((.30-.22*U)*D.much)),Mask::Smoke,.75+.5*U,.45+1.5*U,1.2+1.4*U,0.,2.4);
        }
        if(Luck.FRand()<Dt*5.) { const double A=Any(0.,6.283),R=D.r*1.4; Fx.Emit(FVector(D.x+FMath::Cos(A)*R,D.y+FMath::Sin(A)*R,D.z+Any(.4,5.)),FVector(-FMath::Sin(A)*6.,FMath::Cos(A)*6.,3.),FLinearColor(.45f,.36f,.16f,.95f),Mask::Paper,1.2,.05,0.,0.,8.); }
        if(const int Which=Find(TEXT("zuid_stofhoos")); Which>=0 || Find(TEXT("wind_gusts"))>=0) { const double Far=FVector::Dist2D(Eye,FVector(D.x,D.y,0.)); if(Far<60.) Sounds.Hold(ESound(Which>=0?Which:Find(TEXT("wind_gusts"))),.55*D.much/(1.+FMath::Square(Far/12.)),1.25); }
    }

    // ---- Water and steam out of the ground
    for(const auto& G:W.geysers) {
        const FVector Foot2(G.x,G.y,G.z+.1); const double Far=FVector::Dist2D(Eye,Foot2); if(Far>420.) continue;
        using St=zuid::Geyser;
        if(G.sea && G.state!=St::Blows) continue;
        if(G.state==St::Stirs) { for(int N=Due(26.,S.Steam);N>0;N--) Fx.Emit(Foot2+FVector(Any(-.5,.5),Any(-.5,.5),0.)*G.size,FVector(Any(-.7,.7),Any(-.7,.7),1.6+G.high*2.2),FLinearColor(.86f,.95f,1.f,.7f)*float(Bright),Mask::Spray,.6,.22,.5,9.8); }
        else if(G.state==St::Blows && G.high>.5) {
            const double V=FMath::Sqrt(19.6*G.high);
            if(G.sea) {      // white water that is thrown up, stands still a moment in the light and rains down with the wind; a fan of mist drifts on
                for(int N=Due(150.,S.Steam);N>0;N--) { const double K=Any(.35,1.); Fx.Emit(Foot2+FVector(Any(-.35,.35),Any(-.35,.35),0.),FVector(Any(-1.4,1.4),Any(-1.4,1.4),V*K)+Blow*.35,FLinearColor(.93f,.97f,1.f,.7f)*float(Bright),N%3==0?Mask::Smoke:N%3==1?Mask::Spray:Mask::Drop,2.*V*K/9.8*.95,N%3==2?.07:.24*G.size,N%3==2?0.:.42*G.size,9.8,Any(-2.,2.)); }
                if(Luck.FRand()<Dt*9.) Fx.Emit(Foot2+FVector(0.,0.,G.high*Any(.4,.9)),Blow*.6+FVector(Any(-.6,.6),Any(-.6,.6),.2),FLinearColor(.95f,.97f,1.f,.15f)*float(Bright),Mask::Smoke,Any(2.,3.4),1.2*G.size,1.4,.25,.4);
                continue;
            }
            for(int N=Due(74.,S.Steam);N>0;N--) {
                const double K=Any(.45,1.); const FVector Up(Any(-1.,1.)*G.size*.9,Any(-1.,1.)*G.size*.9,V*K);
                if(N%4==0) Fx.Emit(Foot2+FVector(0.,0.,G.high*Any(.2,.9)),Blow*.5+FVector(Any(-1.,1.),Any(-1.,1.),1.2),FLinearColor(.93f,.95f,.97f,.20f)*float(Bright),Mask::Smoke,Any(2.6,4.6),1.1*G.size,1.5,-.15,.5);
                else if(N%4==2) Fx.Emit(Foot2,Up,FLinearColor(.90f,.96f,1.f,.30f)*float(Bright),Mask::Smoke,2.*V*K/9.8*.92,.40*G.size,.80*G.size,9.8,Any(-1.,1.));      // steam round the water: soft, a foam picture this large is a net with holes in it
                else Fx.Emit(Foot2,Up,FLinearColor(.88f,.95f,1.f,.62f)*float(Bright),N%8==3?Mask::Drop:Mask::Spray,2.*V*K/9.8*.92,N%8==3?.08:.26*G.size,N%8==3?0.:.36*G.size,9.8,Any(-2.,2.));
            }
        } else if(Far<150. && Luck.FRand()<Dt*1.6) Fx.Emit(Foot2,Blow*.25+FVector(0.,0.,.8),FLinearColor(.93f,.95f,.97f,.13f)*float(Bright),Mask::Smoke,Any(2.,3.6),.5,1.,-.1,.4);
    }
    for(const auto& Q:zuid::Wonders()) {
        const bool Chimney=Q.what==zuid::Find::Model && FCStringAnsi::Strstr(Q.name,"hornito"),Bath=Q.what==zuid::Find::Pool && FCStringAnsi::Strstr(Q.name,"warm"); if(!Chimney && !Bath) continue;
        const double Far=FVector::Dist2D(Eye,FVector(Q.x,Q.y,0.)); if(Far>170.) continue;
        // Close by one hears a chimney breathe out: a sigh and a thick puff, now this one, now that one.
        if(Chimney && Far<24. && Game.time>S.NextSis) { S.NextSis=Game.time+Any(2.2,5.5); const FVector Lip(Q.x,Q.y,Q.z+3.8*Q.size); Hear(TEXT("zuid_sis"),TEXT("spoor_stoom_sis"),.5,Lip,10.,Any(.88,1.1)); for(int N=0;N<16;N++) Fx.Emit(Lip+FVector(Any(-.15,.15),Any(-.15,.15),N*.05),Blow*.25+FVector(Any(-.5,.5),Any(-.5,.5),Any(2.2,4.2)),FLinearColor(.93f,.95f,.97f,.24f)*float(Bright),Mask::Smoke,Any(1.4,2.8),.35*Q.size,1.6,-.2,.7); }
        if(Luck.FRand()<Dt*(Chimney?3.2:2.+Q.size*.25)) {
            const double A=Any(0.,6.283),R=Chimney?.15:Q.size*FMath::Sqrt(Any(0.,.8)); const FVector At(Q.x+FMath::Cos(A)*R,Q.y+FMath::Sin(A)*R,Q.z+(Chimney?3.8*Q.size:.2));
            Fx.Emit(At,Blow*.3+FVector(0.,0.,Chimney?1.5:.5),FLinearColor(.93f,.95f,.97f,Chimney?.22f:.13f)*float(Bright),Mask::Smoke,Any(2.4,4.4),Chimney?.35:.9,Chimney?.9:.8,-.12,.4);
        }
        // In the dusk and at night it is a little mountain of fire of its own: a red mouth that breathes, a light on the rock round it, and every few seconds a throw of sparks in arcs that die out on its flanks.
        if(Chimney && Far<150. && Wx.Night()>.1) {
            const double Dark=Wx.Night(),Beat=Game.time*.21+Q.x*.37,Since=FMath::Frac(Beat)/.21,Force=.45+.55*FMath::Abs(FMath::Sin(FMath::FloorToDouble(Beat)*2.4+Q.y)),Burst=FMath::Exp(-Since*1.5)*Force,Glow=.55+.12*FMath::Sin(Game.time*1.7+Q.x)+.9*Burst; const FVector Lip(Q.x,Q.y,Q.z+3.75*Q.size);
            Vuur.Hot.Add({Lip+FVector(0.,0.,.6),FLinearColor(1.f,.30f,.05f),1.5*Dark*Glow*Q.size,5.*Q.size});
            if(Luck.FRand()<Dt*30.) Fx.Emit(Lip+FVector(Any(-.12,.12),Any(-.12,.12),.05),FVector(0.,0.,.25),FLinearColor(1.f,.26f,.035f,float(FMath::Min(1.,.5*Dark*Glow))),Mask::Halo,.22,.85*Q.size*(.7+.5*Glow),.3,0.);
            if(Since<.55) for(int N=Due(130.*Force,S.Throw);N>0;N--) { const double A2=Any(0.,6.283),Out=Any(.2,1.5),Up=Any(2.6,7.2)*FMath::Sqrt(Force); Fx.Emit(Lip,FVector(FMath::Cos(A2)*Out,FMath::Sin(A2)*Out,Up)+Blow*.1,FLinearColor(1.f,float(Any(.36,.66)),.09f,float(.35+.65*Dark)),Mask::Core,Any(.9,1.7),FMath::Max(.05,Far*.0012),0.,7.5); }
        }
    }

    // ---- Sand that runs off a dune under his feet or wheels, and the great one hums
    if(Game.active!=island::Foot?Game.Driving():true) if(const double Heap=zuid::Dunes(P.x,P.y); Heap>1.2 && !Game.airborne && P.z<Terrain(P.x,P.y)+1.) {
        const FVector Down=FVector(Terrain(P.x-1.,P.y)-Terrain(P.x+1.,P.y),Terrain(P.x,P.y-1.)-Terrain(P.x,P.y+1.),0.)*.5; const double Steep=Down.Size(); const double Flow=FMath::SmoothStep(.22,.5,Steep)*FMath::Min(1.,Speed*(Foot?.35:.12));
        if(Flow>.05) {
            for(int N=Due(26.*Flow,S.Sand);N>0;N--) { const FVector Way=Down/FMath::Max(.01,Steep); const FVector At=Me+Way*Any(0.,2.2)+FVector(Any(-1.,1.),Any(-1.,1.),0.); Fx.Emit(FVector(At.X,At.Y,Terrain(At.X,At.Y)+.06),Way*Any(1.,3.4)-FVector(0.,0.,Steep*2.),FLinearColor(.78f,.42f,.22f,.34f)*float(Bright),Mask::Smoke,Any(.6,1.3),.16,.5,.3,Any(-1.,1.)); }
            if(const int Which=Find(TEXT("zuid_zand")); Which>=0) Sounds.Hold(ESound(Which),.5*Flow);
            if(const int Which=Find(TEXT("zuid_duin")); Which>=0 && Heap>5.) Sounds.Hold(ESound(Which),.6*Flow*FMath::SmoothStep(5.,14.,Heap));
        }
    }
    // ---- Warm sea at night: whatever moves the water lights it up
    if(const double Dark=Wx.Night(); Dark>.55 && Speed>.5 && P.z<1.2 && Terrain(P.x,P.y)<-.35 && (Game.Swimming() || Game.KindOf(Game.active)==Kind::Boat)) {
        const bool bWarm=P.y>1400. || Here==Biome::Palms || Here==Biome::Swamp || Here==Biome::Jungle || Here==Biome::Lava || Here==Biome::Desert;
        if(bWarm) for(int N=Due(Foot?26.:FMath::Min(90.,16.*Speed),S.Glow);N>0;N--) {
            const double Wide=Foot?.7:FMath::Max(1.,Game.Ride().width*.6),Back=Foot?Any(-.3,1.4):Game.Ride().length*.5+Any(0.,3.),Aside=(Luck.FRand()<.5f?-1.:1.)*Wide*Any(.4,1.3); const FVector At=Me-Nose*Back+FVector(-Nose.Y,Nose.X,0.)*Aside;
            Fx.Emit(FVector(At.X,At.Y,.05),FVector(-Nose.Y,Nose.X,0.)*(Aside>0.?1.:-1.)*Any(.1,.7)+FVector(0.,0.,Any(0.,.3)),FLinearColor(.03f,Any(.35,.75),1.f,.85f)*float(.6*Dark),Mask::Core,Any(1.,3.2),Any(.025,.07),.02,.05,0.);
        }
    }
    // ---- The firefly trees of the mangrove: some crowns are full of them, and they all flash together, as they really do in Borneo
    if(Wx.Night()>.45 && Wx.rain<.2 && (S.NextFlash-=Dt)<=0.) {
        S.NextFlash=1.15; if(Here==Biome::Swamp || shape::Part(Biome::Swamp,P.x,P.y)>.05 || S.bFlies) {
            S.bFlies=false; const FIntPoint C(FMath::FloorToInt(Eye.X/32.),FMath::FloorToInt(Eye.Y/32.)); int Trees=0;
            for(int J=-3;J<=3;J++) for(int I=-3;I<=3;I++) if(const auto* Few=S.Crowns.Find(C+FIntPoint(I,J))) for(const auto& T:*Few) {
                const uint32 Seed=uint32(FMath::FloorToInt(T.Top.X*3.))*73856093u^uint32(FMath::FloorToInt(T.Top.Y*3.))*19349663u; if((Seed>>7)%4 || Trees>=6 || shape::Part(Biome::Swamp,T.Top.X,T.Top.Y)<.4) continue; const double Far=FVector::Dist(T.Top,Eye); if(Far>95.) continue;
                S.bFlies=true; Trees++; FRandomStream Own{int32(Seed)}; const int Flies=Far<45.?70:44;
                for(int N=0;N<Flies;N++) { const FVector D=FVector(Own.FRandRange(-1.f,1.f),Own.FRandRange(-1.f,1.f),Own.FRandRange(-1.f,1.f)).GetSafeNormal()*FMath::Pow(double(Own.FRand()),.4); const FVector At=T.Top+FVector(D.X*3.4,D.Y*3.4,D.Z*2.2); Fx.Emit(At,FVector::ZeroVector,FLinearColor(.72f,1.f,.16f,.95f)*float(.8*Wx.Night()),Mask::Core,.34+.08*Own.FRand(),Far<30.?.030:.045,.02,0.); }
            }
        }
    }
    // And everywhere loose ones, low over the reeds and between the trunks: each for itself, a breath long
    if(Wx.Night()>.45 && Wx.rain<.2) if(const double Warm=FMath::Min(1.,shape::Part(Biome::Swamp,Eye.X,Eye.Y)*1.2+shape::Part(Biome::Jungle,Eye.X,Eye.Y)*.6); Warm>.1) for(int N=Due(26.*Warm,S.Flit);N>0;N--) {
        const double A=Any(0.,6.2832),R=3.+30.*FMath::Sqrt(double(Luck.FRand())); const FVector At(Eye.X+FMath::Cos(A)*R,Eye.Y+FMath::Sin(A)*R,FMath::Max(0.,Terrain(Eye.X+FMath::Cos(A)*R,Eye.Y+FMath::Sin(A)*R))+Any(.35,2.6));
        Fx.Emit(At,FVector(Any(-.5,.5),Any(-.5,.5),Any(-.05,.35)),FLinearColor(.74f,1.f,.18f,.95f)*float(.9*Wx.Night()),Mask::Core,Any(.7,1.5),R<14.?.022:.036,.012,0.);
    }
    // ---- The green flash: as the last edge of the sun goes into a clear sea, for one breath it is green. Whoever happens to look sees it
    {
        const FVector Sun=Heavens.SunHeld; const int Evening=int(Game.time/60.);
        if(Wx.hour>18. && Wx.hour<19.6 && Sun.Z<.010 && Sun.Z>-.012 && Wx.cover<.45 && Evening>S.Flash && FVector::DotProduct(Camera->GetForwardVector(),Sun)>.86) {
            bool bSea=true; for(const double R:{300.,700.,1400.,2600.}) if(Terrain(Eye.X+Sun.X*R,Eye.Y+Sun.Y*R)>-.5) { bSea=false; break; }
            if(bSea) { S.Flash=Evening+6; const FVector At=Eye+Sun*1100.+FVector(0.,0.,3.); Fx.Emit(At,FVector::ZeroVector,FLinearColor(.02f,1.f,.22f,.95f),Mask::Halo,1.9,30.,6.,0.); Fx.Emit(At,FVector::ZeroVector,FLinearColor(.3f,1.f,.55f,.95f),Mask::Core,1.3,14.,2.,0.); Hear(TEXT("zuid_flits"),TEXT("chime"),.5,Eye+Sun*3.,30.,1.3); }
        }
    }
    // ---- After a warm shower the woods steam
    if((Here==Biome::Jungle || Here==Biome::Swamp) && Wx.wet>.35 && Wx.rain<.12 && Day>.3 && Luck.FRand()<Dt*5.) {
        const double A=Any(0.,6.283),R=Any(5.,30.); const FVector At(Eye.X+FMath::Cos(A)*R,Eye.Y+FMath::Sin(A)*R,0.);
        Fx.Emit(FVector(At.X,At.Y,FMath::Max(0.,Terrain(At.X,At.Y))+Any(.1,2.5)),Blow*.12+FVector(0.,0.,.35),FLinearColor(.90f,.95f,.92f,.075f)*float(Wx.wet),Mask::Smoke,Any(4.,7.),1.4,.5,-.05,.2);
    }
}
