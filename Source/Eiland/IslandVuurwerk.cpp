// Fireworks: shows at the places that have one, what he lights himself, and everything that anybody in the game sends up with Heavens.Shells.Add(...).
// A shell is one sheet of up to six thousand sparks that the graphics card moves by itself; the processor only says when it bursts, where, and of what kind.
#include "IslandGame.h"
#include "IslandVuurwerk.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "StaticMeshAttributes.h"
#include "UObject/Package.h"

using namespace island;
double IslandTune(const TCHAR* Key,double Value);

namespace vuurwerk
{
using vuur::Shell; using vuur::Soort; using vuur::Stage;
constexpr int SheetSize[4]={512,2048,3840,6144};
constexpr double Mirror=.42;                      // how high it stands upside down in the water: lower than for real, so that he sees it from the beach

// ---- Places. Everything that has a place goes by its name (CastleX, WinterX, RocketX ...): those move along with the land by themselves. Only the hearts of the two cities stand here.
#if __has_include("IslandSites.h")
const FVector2D EastCity(2250.,350.), WestCity(-2050.,1000.);      // the hearts of the two cities
const FVector2D BayRaft(-1985.,640.), LagoonRaft(2320.,900.);       // open water before their quays: the old town with the volcano far behind it, and the harbour of the new city
#else
const FVector2D EastCity(2140.,-150.), WestCity(-2140.,-150.);
const FVector2D BayRaft(-404.,500.), LagoonRaft(-404.,500.);
#endif

// ---- Sounds. klank's own are found by name; as long as one is missing, an older one does its work.
ESound Key(const TCHAR* Name)
{
    static const TCHAR* const Names[]={
#define X(N) TEXT(#N),
        ISLAND_SOUNDS(X)
#undef X
    };
    for(int i=0;i<int(ESound::Count);i++) if(!FCString::Strcmp(Names[i],Name)) return ESound(i);
    return ESound::Count;
}
struct FVoice { const TCHAR* Own; ESound Else; double Gain, ElseGain, Rate, ElseRate; };
// All loudness of the fireworks stands here.
const FVoice Loud[]={
    {TEXT("vuur_knal_1"),ESound::firework_burst_1,.62,.60,1.,.92},{TEXT("vuur_knal_2"),ESound::firework_burst_2,.62,.60,1.,.92},{TEXT("vuur_knal_klein"),ESound::firework_burst_2,.42,.34,1.,1.5},
    {TEXT("vuur_knal_ver"),ESound::boom_far,.55,.34,1.,1.25},{TEXT("vuur_knetter"),ESound::firework_crackle,.34,.30,1.,1.},{TEXT("vuur_ritsel"),ESound::firework_crackle,.30,.10,1.,.72},
    {TEXT("vuur_fluit"),ESound::firework_launch,.24,.20,1.,1.},{TEXT("vuur_fontein"),ESound::fire_burn,.34,.16,1.,1.7},{TEXT("vuur_wiel"),ESound::fire_burn,.30,.12,1.,2.1},
    {TEXT("vuur_lont"),ESound::fire_crackle,.5,.4,1.,1.3},{TEXT("publiek_oooh"),ESound::stadium_ooh,.34,.16,1.,1.}};
enum EVoice { Bang1, Bang2, BangSmall, BangFar, Crackling, Rustle, Whistle, Fountain, Wheel, Fuse, Oooh };

FLinearColor TintOf(int D) { const float* C=vuur::Colours[D%vuur::Dyes]; return FLinearColor(C[0],C[1],C[2]); }
double Rise(double A,double B,double X) { return FMath::SmoothStep(A,B,X); }
double Scatter(uint32 N) { N^=N>>16; N*=0x7feb352du; N^=N>>15; N*=0x846ca68bu; N^=N>>16; return double(N>>8)/16777216.; }

UStaticMesh* MakeSheet(int Quads)
{
    FMeshDescription Desc; FStaticMeshAttributes Of(Desc); Of.Register();
    const auto Spots=Of.GetVertexPositions(); const auto UVs=Of.GetVertexInstanceUVs(); const auto Up=Of.GetVertexInstanceNormals();
    const FName Slot(TEXT("Vonk")); const FPolygonGroupID Group=Desc.CreatePolygonGroup(); Of.GetPolygonGroupMaterialSlotNames()[Group]=Slot;
    Desc.ReserveNewVertices(Quads*4); Desc.ReserveNewVertexInstances(Quads*4); Desc.ReserveNewTriangles(Quads*2);
    for(int q=0;q<Quads;q++) {
        FVertexInstanceID Corner[4];
        for(int c=0;c<4;c++) {
            const FVector2f UV(float(2*(q%64)+(c&1)),float(2*(q/64)+(c>>1)));
            const FVertexID V=Desc.CreateVertex(); Spots[V]=FVector3f(UV.X*.5f,FMath::Frac(UV.Y*.0078125f)*64.f,UV.X*.5f);      // the material takes this off again (VuurArt.py OWN)
            Corner[c]=Desc.CreateVertexInstance(V); UVs.Set(Corner[c],0,UV); Up[Corner[c]]=FVector3f(0.f,0.f,1.f);
        }
        Desc.CreateTriangle(Group,{Corner[0],Corner[1],Corner[2]}); Desc.CreateTriangle(Group,{Corner[1],Corner[3],Corner[2]});
    }
    auto* Mesh=NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient);
    Mesh->NeverStream=true;
    Mesh->GetStaticMaterials().Add(FStaticMaterial(nullptr,Slot));
    Mesh->GetStaticMaterials().Last().UVChannelData=FMeshUVChannelInfo(1.f);      // else the texture streaming stops over it at the first picture: 1.3 s
    UStaticMesh::FBuildMeshDescriptionsParams How;
    How.bFastBuild=true; How.bMarkPackageDirty=false; How.bBuildSimpleCollision=false; How.bCommitMeshDescription=false;
    How.PerLODOverrides.SetNum(1); How.PerLODOverrides[0].bUseFullPrecisionUVs=true;
    Mesh->BuildFromMeshDescriptions({&Desc},How);
    // The sparks fly far outside of it.
    Mesh->SetExtendedBounds(FBoxSphereBounds(FVector::ZeroVector,FVector(34000.),34000.));
    return Mesh;
}

// Which one goes up when somebody sends one up without saying what it should be.
Soort Any(uint32 Seed,bool bSmall)
{
    static const Soort Big[]={Soort::Peony,Soort::Chrysanthemum,Soort::Willow,Soort::Palm,Soort::Figure,Soort::Crossette,Soort::Rings,Soort::Strobe,Soort::Double,Soort::Saturn,Soort::Crackle,Soort::Leaves,Soort::Chrysanthemum,Soort::Figure};
    static const Soort Small[]={Soort::Figure,Soort::Double,Soort::Crackle,Soort::Figure,Soort::Chrysanthemum,Soort::Strobe,Soort::Figure,Soort::Rings,Soort::Palm,Soort::Peony};
    return bSmall?Small[(Seed>>5)%10]:Big[(Seed>>5)%14];
}
}
using namespace vuurwerk;

// What flies off when something breaks: a plate of bodywork with a fold in it and a rim that is bent over, or a lump with broken sides.
UStaticMesh* FIslandWreck::Splinter(bool bStone)
{
    FMeshDescription Desc; FStaticMeshAttributes Of(Desc); Of.Register();
    const auto Spots=Of.GetVertexPositions(); const auto UVs=Of.GetVertexInstanceUVs(); const auto Up=Of.GetVertexInstanceNormals(); const auto Along=Of.GetVertexInstanceTangents(); const auto Hand=Of.GetVertexInstanceBinormalSigns();
    const FName Slot(TEXT("Stuk")); const FPolygonGroupID Group=Desc.CreatePolygonGroup(); Of.GetPolygonGroupMaterialSlotNames()[Group]=Slot;
    // Three corners, seen from outside, each with the way it faces.
    const auto Face=[&](const FVector (&P)[3],const FVector (&N)[3]) {
        FVertexInstanceID Corner[3];
        for(int c=0;c<3;c++) {
            const FVertexID V=Desc.CreateVertex(); Spots[V]=FVector3f(P[c]*100.); Corner[c]=Desc.CreateVertexInstance(V);
            const FVector Side=FVector::CrossProduct(N[c],FVector(.2,1.,.1)).GetSafeNormal();
            UVs.Set(Corner[c],0,FVector2f(float(P[c].X+.5),float(P[c].Y+.5))); Up[Corner[c]]=FVector3f(N[c]); Along[Corner[c]]=FVector3f(Side); Hand[Corner[c]]=1.f;
        }
        Desc.CreateTriangle(Group,{Corner[0],Corner[1],Corner[2]});
    };
    if(bStone) {
        // A ball of twelve by six, pushed out to a block and broken off in planes; every plane its own light.
        static const FVector Cut[]={{1.,.15,.2},{-1.,.25,-.1},{.2,1.,.1},{-.15,-1.,.25},{.1,.2,1.},{.2,-.1,-1.},{.8,.7,.6},{-.7,.6,.7},{.6,-.8,-.5},{-.8,-.5,-.6},{-.5,.8,-.7},{.5,-.6,.8}};
        static const double Reach[]={.46,.44,.45,.47,.42,.45,.52,.55,.50,.56,.53,.50};
        const auto Spot=[&](int a,int b) {
            const double T=PI*b/8., F=2.*PI*(a%14)/14.; const FVector Way(FMath::Sin(T)*FMath::Cos(F),FMath::Sin(T)*FMath::Sin(F),FMath::Cos(T)); double R=.62;
            for(int c=0;c<12;c++) { const FVector N=Cut[c].GetSafeNormal(); const double On=FVector::DotProduct(Way,N); if(On>.05) R=FMath::Min(R,Reach[c]/On); }
            return Way*R;
        };
        for(int b=0;b<8;b++) for(int a=0;a<14;a++) {
            const FVector P[4]={Spot(a,b),Spot(a+1,b),Spot(a,b+1),Spot(a+1,b+1)};
            for(int k=0;k<2;k++) {
                const FVector T[3]={P[k?1:0],P[2],P[k?3:1]}; FVector N=FVector::CrossProduct(T[1]-T[0],T[2]-T[0]); if(N.SizeSquared()<1.e-9) continue;
                N.Normalize(); Face({T[0],T[2],T[1]},{N,N,N});
            }
        }
    } else {
        constexpr int Nx=8, Ny=6;
        // How high it lies: an arch over its length, a fold across it, one corner that is bent down.
        const auto High=[](double X,double Y) { const double Fold=FMath::Abs(X*.8+Y*.6-.12); return .40-1.9*X*X-.75*Y*Y-.28*FMath::Exp(-Fold*14.)+.10*FMath::Sin(X*9.+Y*7.)-.5*FMath::Square(FMath::Max(0.,X-Y-.45)); };
        const auto Spot=[&](int a,int b,bool bUnder) {
            const double U=double(a)/Nx, V=double(b)/Ny; double X=U-.5+.05*FMath::Sin(V*11.)*FMath::Abs(2.*U-1.), Y=V-.5+.06*FMath::Sin(U*9.+1.)*FMath::Abs(2.*V-1.);
            X=FMath::Clamp(X,-.5,.5); Y=FMath::Clamp(Y,-.5,.5); return FVector(X,Y,FMath::Clamp(High(X,Y),-.36,.5)-(bUnder?.12:0.));
        };
        const auto Way=[&](int a,int b,double S) { const FVector X=Spot(FMath::Min(a+1,Nx),b,false)-Spot(FMath::Max(a-1,0),b,false), Y=Spot(a,FMath::Min(b+1,Ny),false)-Spot(a,FMath::Max(b-1,0),false); return FVector::CrossProduct(X,Y).GetSafeNormal()*S; };
        for(int s=0;s<2;s++) for(int b=0;b<Ny;b++) for(int a=0;a<Nx;a++) {
            const bool bUnder=s==1; const double S=bUnder?-1.:1.; const int A[4]={a,a+1,a,a+1}, B[4]={b,b,b+1,b+1};
            for(int k=0;k<2;k++) {
                int I[3]={k?1:0,k?3:1,2}; if(!bUnder) Swap(I[1],I[2]);
                Face({Spot(A[I[0]],B[I[0]],bUnder),Spot(A[I[1]],B[I[1]],bUnder),Spot(A[I[2]],B[I[2]],bUnder)},{Way(A[I[0]],B[I[0]],S),Way(A[I[1]],B[I[1]],S),Way(A[I[2]],B[I[2]],S)});
            }
        }
        // Its rim, all the way round.
        const auto Rim=[&](int a,int b,int c,int d,const FVector& Out) { const FVector P=Spot(a,b,false),Q=Spot(c,d,false),R=Spot(a,b,true),T=Spot(c,d,true); Face({P,Q,R},{Out,Out,Out}); Face({Q,T,R},{Out,Out,Out}); };
        for(int a=0;a<Nx;a++) { Rim(a,0,a+1,0,FVector(0.,-1.,0.)); Rim(a+1,Ny,a,Ny,FVector(0.,1.,0.)); }
        for(int b=0;b<Ny;b++) { Rim(0,b+1,0,b,FVector(-1.,0.,0.)); Rim(Nx,b,Nx,b+1,FVector(1.,0.,0.)); }
    }
    auto* Mesh=NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient);
    Mesh->NeverStream=true;
    Mesh->GetStaticMaterials().Add(FStaticMaterial(nullptr,Slot));
    Mesh->GetStaticMaterials().Last().UVChannelData=FMeshUVChannelInfo(1.f);      // else the texture streaming stops over it at the first picture: 1.3 s
    UStaticMesh::FBuildMeshDescriptionsParams How;
    How.bFastBuild=true; How.bMarkPackageDirty=false; How.bBuildSimpleCollision=false; How.bCommitMeshDescription=false;
    Mesh->BuildFromMeshDescriptions({&Desc},How);
    return Mesh;
}

void AIslandPilot::InitVuurwerk()
{
    auto& V=Vuur;
    V.Spark=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Vuur/M_Vonk.M_Vonk"));
    V.Smoke=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Vuur/M_Rook.M_Rook"));
    V.Dials=LoadObject<UMaterialParameterCollection>(nullptr,TEXT("/Game/Vuur/MPC_Vuur.MPC_Vuur"));
    if(!V.Spark || !V.Smoke || !V.Dials) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_VUUR_MISSING: run Tools/VuurArt.py")); return; }
    VuurKeep.Add(V.Spark); VuurKeep.Add(V.Smoke); VuurKeep.Add(V.Dials);
    for(int k=0;k<4;k++) { V.Sheets[k]=MakeSheet(SheetSize[k]); VuurKeep.Add(V.Sheets[k]); }
    const auto Fill=[&](TArray<FVuurwerk::FFire>& Pool,int Sheet,int Count,UMaterialInterface* Skin,int Order) {
        for(int i=0;i<Count;i++) {
            auto* Part=NewObject<UStaticMeshComponent>(this);
            Part->SetupAttachment(GetRootComponent());
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCastShadow(false);
            Part->bAffectDynamicIndirectLighting=false; Part->bAffectDistanceFieldLighting=false; Part->SetVisibleInRayTracing(false);
            Part->SetTranslucentSortPriority(Order);
            Part->SetStaticMesh(V.Sheets[Sheet]); Part->SetMaterial(0,Skin);
            Part->SetVisibility(false);
            Part->RegisterComponent();
            Pool.Add({Part,-1.,Sheet});
        }
    };
    Fill(V.Sparks,3,18,V.Spark,6); Fill(V.Sparks,2,14,V.Spark,6); Fill(V.Sparks,1,14,V.Spark,6); Fill(V.Sparks,0,14,V.Spark,6);
    Fill(V.Mirrors,2,6,V.Spark,5); Fill(V.Mirrors,1,10,V.Spark,5); Fill(V.Mirrors,0,8,V.Spark,5);
    Fill(V.Clouds,0,34,V.Smoke,1);
    for(auto** Bulb:{&V.Sky,&V.Low}) {
        auto* L=*Bulb=NewObject<UPointLightComponent>(this);
        L->SetupAttachment(GetRootComponent()); L->SetMobility(EComponentMobility::Movable); L->IntensityUnits=ELightUnits::Candelas; L->Intensity=0.f; L->AttenuationRadius=Bulb==&V.Sky?52000.f:6500.f;
        L->CastShadows=false; L->VolumetricScatteringIntensity=Bulb==&V.Sky?.06f:.25f; L->bAffectTranslucentLighting=false; L->SetSourceRadius(Bulb==&V.Sky?900.f:40.f); L->RegisterComponent(); L->SetVisibility(false);
    }
    V.bReady=true;
}

// Everything out at once: another world, another time, or the curtain that opens.
void AIslandPilot::DouseVuurwerk()
{
    auto& V=Vuur;
    for(auto* Pool:{&V.Sparks,&V.Mirrors,&V.Clouds}) for(auto& F:*Pool) if(F.Until>=0.) { F.Until=-1.; F.Part->SetVisibility(false); }
    V.Runs.Reset(); V.Waiting.Reset(); V.Gleams.Reset(); V.Bangs.Reset(); V.Ground.Reset(); V.SkyPower=V.LowPower=0.;
    if(V.Sky) { V.Sky->SetVisibility(false); V.Low->SetVisibility(false); }
}

// One of each kind of shader for the card, behind the curtain, so that the first real one does not make the picture wait.
void AIslandPilot::WarmVuurwerk(const FVector& At)
{
    if(!Vuur.bReady) return;
    Shell S; S.x=At.X; S.y=At.Y; S.z=At.Z; S.born=Game.time-.3; S.size=.05; S.flash=.1;
    LightShell(S,Game.time,true);
    Vuur.Sky->SetWorldLocation(At*100.); Vuur.Sky->SetIntensity(1.f); Vuur.Sky->SetVisibility(true); Vuur.Low->SetWorldLocation(At*100.); Vuur.Low->SetIntensity(1.f); Vuur.Low->SetVisibility(true);
    SpoorPrint(FSporen::Shoe,FVector(At.X,At.Y,Surface(At.X,At.Y)+.03),0.,.3,true,FLinearColor(.1f,.1f,.1f),.05,.5,1.); FlushSporen();
}

// A piece of the pool that is free, with the right sheet if there is one.
static FVuurwerk::FFire* Spare(FVuurwerk& V,TArray<FVuurwerk::FFire>& Pool,int Sheet,double T)
{
    FVuurwerk::FFire* Best=nullptr;
    for(auto& F:Pool) if(F.Until<T) { if(F.Sheet==Sheet) { Best=&F; break; } if(!Best || FMath::Abs(F.Sheet-Sheet)<FMath::Abs(Best->Sheet-Sheet)) Best=&F; }
    if(Best && Best->Sheet!=Sheet) { Best->Sheet=Sheet; Best->Part->SetStaticMesh(V.Sheets[Sheet]); Best->Part->SetMaterial(0,&Pool==&V.Clouds?V.Smoke:V.Spark); }
    return Best;
}

// This one burns from now on. S.born says since when; what is far away gets fewer sparks.
void AIslandPilot::LightShell(const Shell& S,double T,bool bAll)
{
    auto& V=Vuur;
    const FVector At(S.x,S.y,S.z), Eye=Camera->GetComponentLocation()*.01;
    const double Far=FVector::Dist(At,Eye), Dark=Game.weather.Night(), Day=1.-Rise(.2,.75,Dark), Wind=Game.weather.wind;
    if(Far>4200.) return;
    const bool bUp=S.kind==Soort::Comet, bGround=S.kind>=Soort::Mine && S.kind<=Soort::Curtain, bBurst=!bUp && !bGround;
    const double WindX=.6+4.2*Wind, WindY=.35+2.6*Wind;
    int Busy=0; for(const auto& F:V.Sparks) Busy+=F.Until>=T;
    const double Share=(bUp?(Far<420. && Busy<30?1.:.3):Far<(S.size>1.25?950.:420.) && Busy<40?1.:Far<900.?.5:.3)*(S.kind==Soort::Figure || S.kind==Soort::Letter?1.:V.Thrift);
    // By day a burst needs more light to be seen against the sky; what stands on the ground has the land behind it, and became a row of white blocks along the beach.
    const double Bright=IslandTune(TEXT("vuurlicht"),1.)*FMath::Lerp(1.,bGround?IslandTune(TEXT("vuurgrond"),1.8):IslandTune(TEXT("vuurdag"),7.),Day);
    const double Under=bGround?(S.kind==Soort::Curtain?0.:FMath::Max(0.,Surface(S.x,S.y)))-S.z:-S.z;
    vuur::Row Row=vuur::Dress(S,WindX,WindY,Under,Share,Bright);
    const auto Put=[&](TArray<FVuurwerk::FFire>& Pool,const vuur::Row& R,const FVector& Spot,double Lasts) {
        int Sheet=0; while(Sheet<3 && SheetSize[Sheet]<R.quads) Sheet++;
        FVuurwerk::FFire* F=Spare(V,Pool,Sheet,T);
        if(!F) { V.Dropped++; return; }
        F->Until=S.born+Lasts;
        F->Part->SetRelativeLocation(Spot*100.);
        F->Part->SetCustomPrimitiveDataFloatArray(0,TConstArrayView<float>(R.d,36));
        F->Part->SetVisibility(true);
    };
    if(!bBurst || Day<.98 || S.kind==Soort::Figure || S.kind==Soort::Letter || S.kind==Soort::Silver) { Put(V.Sparks,Row,At,Row.lasts); V.Shown++; }
    // Upside down in the water, when there is water between him and the show.
    if((!bUp || (Busy<24 && V.Thrift>.7)) && Dark>.4 && Eye.Z<90. && Far<1500.) {
        bool bWater=bAll; const FVector2D To=FVector2D(At.X-Eye.X,At.Y-Eye.Y).GetSafeNormal();
        for(double D:{8.,22.,50.,110.,210.}) if(D<Far+60. && Terrain(Eye.X+To.X*D,Eye.Y+To.Y*D)<-.3) bWater=true;
        if(bWater) {
            vuur::Row Low=vuur::Dress(S,WindX,WindY,Under,FMath::Min(Share,.5),Bright); Low.d[33]=float(Mirror);
            Put(V.Mirrors,Low,FVector(At.X,At.Y,-At.Z*Mirror),Low.lasts);
        }
    }
    // Smoke. By day the big ones are made of it: long arms in colour.
    const auto Haze=[&](vuur::Haze How,double Thick) { const vuur::Row R=vuur::Smoke(S,How,WindX*.8,WindY*.8,Thick,S.seed+uint32(How)*7u); Put(V.Clouds,R,At,R.lasts); };
    if(bAll) { Haze(vuur::Haze::Cloud,.1); return; }
    if(bBurst) {
        if(Day>.5 && S.size>.5 && S.kind!=Soort::Figure && S.kind!=Soort::Letter) Haze(vuur::Haze::Arms,.9);
        else if(Far<1100. && S.kind!=Soort::Letter && S.kind!=Soort::Glitter) Haze(vuur::Haze::Cloud,.30*FMath::Min(1.,.4+.6*S.size));
    } else if(bUp && Far<520. && S.life>.8) Haze(vuur::Haze::Trail,.26);
    else if(S.kind==Soort::Fountain && Far<220. && (S.seed&1u)) Haze(vuur::Haze::Bank,.26);
    // Light on everything round it, and the bang, that needs its time to reach him.
    FLinearColor Tint=TintOf(S.one)*.75f+TintOf(S.two)*.25f; Tint.A=1.f;
    if(bBurst) {
        const double Slow=S.kind==Soort::Willow || S.kind==Soort::Horsetail || S.kind==Soort::Leaves?.55:S.kind==Soort::Strobe?.8:1.5;
        // A golden willow hangs burning in the sky for seconds, and all that time its light lies on the grass, the houses and the faces.
        const double Glow=S.kind==Soort::Willow || S.kind==Soort::Horsetail?.20:S.kind==Soort::Palm || S.kind==Soort::Leaves?.12:S.kind==Soort::Letter || S.kind==Soort::Figure || S.kind==Soort::Strobe?0.:.07;
        V.Gleams.Add({At,Tint,S.born,S.size*S.size*(S.kind==Soort::Letter?.05:.30+.70*FMath::Min(1.,S.flash)),Slow,FMath::Max(1.,double(Row.d[3])),Glow*S.size*S.size});
        if(S.kind!=Soort::Letter) V.Bangs.Add({S.born+FMath::Min(2.4,Far/340.),At,S.size,0});
        if(S.kind==Soort::Crackle) V.Bangs.Add({S.born+1.1+FMath::Min(2.4,Far/340.),At,S.size,1});
        else if(S.kind==Soort::Willow || S.kind==Soort::Horsetail) V.Bangs.Add({S.born+1.2+FMath::Min(2.4,Far/340.),At,S.size,2});
    } else if(bUp) V.Bangs.Add({S.born+FMath::Min(1.5,Far/340.),At,S.size,3});
    else {
        const int Sort=S.kind==Soort::Fountain || S.kind==Soort::Curtain?0:S.kind==Soort::Wheel?1:2;
        if(Sort<2) V.Ground.Add({At+FVector(0.,0.,1.6),Tint,S.born,S.born+FMath::Max(1.,S.life),Sort});
        else V.Bangs.Add({S.born+FMath::Min(2.4,Far/340.),At,S.kind==Soort::Mine?.34:.2,0});
    }
}

// Only the sparks, close by: for a star he finds, a present, an explosion. No bang, no smoke, no lamp.
void AIslandPilot::Sprinkle(const FVector& At,Soort Kind,double Size,int One,int Two)
{
    auto& V=Vuur; const double T=Game.time;
    if(!V.bReady || FVector::Dist(At,Camera->GetComponentLocation()*.01)>1100.) return;
    Shell S; S.kind=Kind; S.size=Size; S.one=One; S.two=Two; S.flash=0.; S.born=T; S.x=At.X; S.y=At.Y; S.z=At.Z; S.seed=uint32(Effects.Random.RandRange(1,900000));
    const double Bright=IslandTune(TEXT("vuurlicht"),1.)*FMath::Lerp(IslandTune(TEXT("vuurstrooi"),4.),1.,Rise(.2,.75,Game.weather.Night()));
    const vuur::Row R=vuur::Dress(S,.6,.35,FMath::Max(0.,Surface(At.X,At.Y))-At.Z,1.,Bright);
    int Sheet=0; while(Sheet<3 && SheetSize[Sheet]<R.quads) Sheet++;
    FVuurwerk::FFire* F=Spare(V,V.Sparks,Sheet,T);
    if(!F) { V.Dropped++; return; }
    F->Until=T+R.lasts; F->Part->SetRelativeLocation(At*100.); F->Part->SetCustomPrimitiveDataFloatArray(0,TConstArrayView<float>(R.d,36)); F->Part->SetVisibility(true);
}

// How much of a show over there he would see: five points of its sky, looked at from his camera past the houses and the towers.
double AIslandPilot::SkyFree(const FVector& At,double Spread,const FVector* From) const
{
    const FVector Eye=From?*From:Camera->GetComponentLocation()*.01; const FVector2D Off(At.X-Eye.X,At.Y-Eye.Y); const double Far=Off.Size();
    if(Far<20.) return 1.;
    const FVector2D Way=Off/Far, Side(-Way.Y,Way.X); const double High=FMath::Clamp(Far/340.,.55,1.);
    static constexpr double Points[][2]={{0.,72.},{0.,112.},{-62.,92.},{62.,92.},{0.,48.}};
    int Seen=0;
    for(const auto& Point:Points) {
        const FVector To(At.X+Side.X*Point[0]*Spread,At.Y+Side.Y*Point[0]*Spread,At.Z+Point[1]*High), Run=To-Eye; const double Long=Run.Size(); bool bFree=true;
        for(double D=6.;D<Long && bFree;D+=FMath::Max(4.,D*.035)) {
            const FVector On=Eye+Run*(D/Long); if(On.Z>150.) break;
            Game.crash.Walls(Game.walls).Near(On.X,On.Y,.5,[&](int I) { const auto& B=Game.walls[size_t(I)]; if(B.At(On.Z,.1) && FMath::Abs(On.X-B.x)<B.halfX && FMath::Abs(On.Y-B.y)<B.halfY) bFree=false; });
        }
        Seen+=bFree;
    }
    return Seen/double(UE_ARRAY_COUNT(Points));
}

// A show begins. At: from where it is fired, in metres; Public: who it is for.
void AIslandPilot::StartShow(vuur::Stage Which,const FVector& At,const FVector2D& Public,bool bHis,bool bBrief,double Delay,double Spread,uint32 Seed,bool bNamed)
{
    auto& V=Vuur;
    if(!V.bReady) return;
    vuur::Place P; P.stage=Which; P.x=At.X; P.y=At.Y; P.z=At.Z; P.toX=Public.X; P.toY=Public.Y; P.brief=bBrief; P.spread=Spread;
    // His name in light, when he fired it himself. On New Year's Eve the new year.
    std::string Words;
    if(Which==Stage::Beach && bHis && bNamed) Words=Saga.look.name;
    else if(Which==Stage::Eve && Game.kerst.eve) Words=TCHAR_TO_UTF8(*FString::FromInt((FDateTime::Now()+FTimespan::FromDays(20)).GetYear()));
    // Along with the music, when there is any: the first bang falls on a beat.
    double Beat=0., First=0., Lead=0.;
    FName Track; double Heard=0.;
    if(Delay>=0. && Voice.Playing(Track,Heard) && vuur::Tempo(TCHAR_TO_UTF8(*Track.ToString().ToLower()),Beat,First)) Lead=Beat-FMath::Fmod(Heard+Delay-First+Beat*64.,Beat);
    else Beat=0.;
    V.Turn++;
    uint32 Own=Seed?Seed:uint32(V.Turn*7919+int(Game.time*13.));
    // Whoever plays along sees the same show at the same moment: "did you see that one?" The one at the rack and the one for two tell it themselves.
    if(Game.words.on && !V.bHeard && Which!=Stage::Beach && Which!=Stage::Together) {
        Own=Own<<2|(Spread>.9?0u:Spread>.65?1u:2u);
        VuurTold.Add({(bBrief?32:16)+int(Which),Own,At}); if(VuurTold.Num()>8) VuurTold.RemoveAt(0);
    }
    V.Runs.Add({vuur::Plan(P,Own,Words,Beat),Which,At,Public,Game.time+Delay+Lead,0,bHis});
    Heavens.Launched+=3;                          // somebody says "look, fireworks!" (IslandGuide.cpp)
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_SHOW %d at %.0f %.0f, %d shells, %.0f s%s"),int(Which),At.X,At.Y,int(V.Runs.Last().Show.cues.size()),V.Runs.Last().Show.length,Beat>0.?TEXT(", with the music"):TEXT(""));
}

// The rack on his beach. The first time the whole show; while that is busy every press adds a big one of its own.
void AIslandPilot::LightRack(const FVector& Rack)
{
    auto& V=Vuur;
    if(!V.bReady) return;
    FVuurWord Word; Word.Sort=V.Running(Stage::Beach) || V.Running(Stage::Together)?1:0; Word.At=Rack; Word.Seed=(uint32(V.Shown+V.Turn*131+1)*2654435761u^uint32(Game.time*1000.))|1u;
    VuurTold.Add(Word); if(VuurTold.Num()>8) VuurTold.RemoveAt(0);
    RackDoes(-1,Word);
}

// What was told by the other game. Nothing in it is trusted: a number that is not known or a place far from the rack does nothing.
void AIslandPilot::VuurHeard(int Who,const FVuurWord& What)
{
    if(!Vuur.bReady || Who<0 || What.Sort<0 || What.At.ContainsNaN()) return;
    if(FMath::Abs(What.At.X)>9000. || FMath::Abs(What.At.Y)>9000. || FMath::Abs(What.At.Z)>700.) return;
    if(What.Sort>=16) {
        // A show that began over there. Seen from where the friend stands, so that every shell hangs in the same place for both.
        const int Which=What.Sort%16; const bool bBrief=What.Sort>=32; auto& V=Vuur;
        if(What.Sort>=48 || Which>=int(Stage::Count) || Which==int(Stage::Beach) || Which==int(Stage::Together) || Who>=int(Game.company.all.size()) || V.Runs.Num()>=4) return;
        const FVector2D Me(Game.Player().x,Game.Player().y), Spot(What.At.X,What.At.Y);
        if(FVector2D::Distance(Me,Spot)>3200. || V.Runs.ContainsByPredicate([&](const FVuurwerk::FRun& R) { return FVector2D::Distance({R.At.X,R.At.Y},Spot)<140. && Game.time<R.Start+R.Show.length-3.; })) return;
        const auto& F=Game.company.all[size_t(Who)]; static constexpr double Tight[]={1.,.75,.5,1.};
        FVector2D From=F.here?FVector2D(F.x,F.y):Me;
        if(Which==int(Stage::Ship)) From=FVector2D(What.At.X+(From.X>What.At.X?400.:-400.),What.At.Y); else if(Which==int(Stage::Bridge)) From=FVector2D(What.At.X,What.At.Y+(From.Y>What.At.Y?400.:-400.));      // as in ProgrammeVuurwerk
        V.bHeard=true; StartShow(vuur::Stage(Which),What.At,From,false,bBrief,Which==int(Stage::Launch)?9.:0.,Tight[What.Seed&3u],What.Seed); V.bHeard=false;
        V.NextShow=FMath::Max(V.NextShow,Game.time+V.Runs.Last().Show.length+Effects.Random.FRandRange(26.f,60.f));
        return;
    }
    if(What.Sort>1 || FMath::Abs(What.At.Z)>400.) return;
    RackDoes(Who,What);
}

// The same on both sides: the seed says which one goes up.
void AIslandPilot::RackDoes(int Who,const FVuurWord& What)
{
    auto& V=Vuur; const FVector& Rack=What.At; const FVector2D Me(Game.Player().x,Game.Player().y);
    const bool bMine=Who<0;
    if(What.Sort==0 && !V.Running(Stage::Beach) && !V.Running(Stage::Together)) {
        StartShow(Stage::Beach,Rack+FVector(0.,0.,.4),FVector2D(Rack.X-40.,Rack.Y),bMine || FVector2D::Distance(Me,{Rack.X,Rack.Y})<120.,false,0.,1.,What.Seed,bMine);
        if(bMine && !Chase.Aiming()) Chase.Wish(0.,1.6);      // he turns towards the sea
    } else {
        Shell S; const uint32 Dice=What.Seed^(What.Seed>>15); S.kind=Dice%3u?Soort::Figure:Soort::Double; S.picture=int((Dice>>4)%uint32(vuur::Pictures)); S.one=int((Dice>>9)%uint32(vuur::Dyes)); S.two=int((Dice>>14)%uint32(vuur::Dyes));
        S.seed=Dice%90000u+1u; S.size=1.2; S.flash=.6;
        // His own on the left of the middle, that of a friend on the right: both see whose it is.
        const double Side=double(int(Dice>>20)%60)*(Who<0?-1.:1.);
        SendUp(Rack+FVector(0.,0.,1.9),Rack+FVector(170.,Side,84.+double(int(Dice>>12)%30)),S,Game.time+.05,1.5,bMine);
    }
    VuurPressed(Who,What.Seed,Rack);
}

// Somebody set something off. Did another one do so just now, close by? Then they go up together: two rockets that cross each other and become one enormous one
// in both colours. The third time in a row is the finale. Both games see the same two presses, so both do the same without having to agree on it.
void AIslandPilot::VuurPressed(int Who,uint32 Seed,const FVector& At)
{
    auto& V=Vuur; const double T=Game.time;
    if(!V.bReady) return;
    V.Presses.RemoveAll([&](const FVuurwerk::FPress& P) { return P.bUsed || T-P.T>4.5; });
    FVuurwerk::FPress* With=nullptr;
    for(auto& P:V.Presses) if(P.Who!=Who && FVector::Dist(P.At,At)<140. && (!With || P.T>With->T)) With=&P;
    if(!With) { V.Presses.Add({Who,Seed,At,T,false}); return; }
    With->bUsed=true;
    const uint32 Both=(Seed^With->Seed)|1u; const FVector Mid=(At+With->At)*.5;
    V.Pairs=T-V.PairWas<75.?V.Pairs+1:1; V.PairWas=T;
    // Which way the sky is open: first out over the sea, or where there are no houses. Seen from the middle, so that both choose the same.
    const FVector From=Mid+FVector(0.,0.,2.); double Best=-1., Tight=1.; FVector There=Mid;
    for(int i=0;i<12;i++) {
        const double A=2.*PI*((Both>>8)%12u+i)/12.; const FVector2D On=FVector2D(Mid.X,Mid.Y)+FVector2D(FMath::Cos(A),FMath::Sin(A))*230.; const double High=FMath::Max(0.,Surface(On.X,On.Y));
        const FVector Spot(On.X,On.Y,High); const bool bWater=Terrain(On.X,On.Y)<-1.; const double Good=SkyFree(Spot,1.,&From)+(bWater?.6:0.)-FMath::Max(0.,High-Mid.Z-12.)*.02;
        if(Good>Best+1.e-6) { Best=Good; There=Spot; Tight=SkyFree(Spot,1.,&From)>.7?1.:.6; }
    }
    const bool bNear=FVector2D::Distance(FVector2D(Game.Player().x,Game.Player().y),FVector2D(Mid.X,Mid.Y))<160.;
    Cast2.Cheer=FMath::Max(Cast2.Cheer,bNear?2.6:0.);
    if(V.Pairs>=3 && !V.Running(Stage::Together)) {
        V.Pairs=0;
        for(auto& R:V.Runs) if(R.Stage==Stage::Beach || R.Stage==Stage::Party) { R.Next=int(R.Show.cues.size()); R.Show.length=FMath::Min(R.Show.length,T-R.Start+4.); }      // what is left of the other show makes room
        StartShow(Stage::Together,There,FVector2D(Mid.X,Mid.Y),bNear,false,.5,Tight,Both);
        if(bNear && !Chase.Aiming()) { const double Off=FMath::FindDeltaAngleRadians(ViewYaw,FMath::Atan2(There.Y-Mid.Y,There.X-Mid.X)); if(FMath::Abs(Off)>.6) Chase.Wish(Off,1.6); }
        return;
    }
    const FVector2D Way=FVector2D(There.X-Mid.X,There.Y-Mid.Y).GetSafeNormal(), Side(-Way.Y,Way.X);
    Shell S; S.kind=V.Pairs==2?Soort::Double:Soort::Figure; S.picture=vuur::Heart; S.seed=Both%900000u+1u; S.size=1.45; S.flash=.8; S.one=vuur::Red; S.two=V.Pairs==2?int(vuur::Blue):int(vuur::Pink);
    const FVector Top(Mid.X+Way.X*180.,Mid.Y+Way.Y*180.,FMath::Max(0.,Mid.Z)+104.);
    for(int k=-1;k<=1;k+=2) {
        const FVector Start=(k<0?At:With->At)+FVector(Side.X*k*3.,Side.Y*k*3.,1.9);
        if(k>0) { SendUp(Start,Top,S,T+.35,1.7,bNear); break; }
        Shell Up; Up.kind=Soort::Comet; Up.born=T+.35; Up.x=Start.X; Up.y=Start.Y; Up.z=Start.Z; Up.ax=Top.X-Start.X; Up.ay=Top.Y-Start.Y; Up.az=Top.Z-Start.Z; Up.life=1.7; Up.one=vuur::Blue; Up.two=vuur::Cyan; Up.seed=S.seed+7u; Up.size=1.; LightShell(Up,T);
    }
}

// Whoever stands still with a show before him tilts his head back a little: then the whole of it is in the picture. As soon as he walks on, or looks round with the
// mouse, it is as it was (Framing asks, the camera decides).
void AIslandPilot::WatchVuurwerk()
{
    const auto& V=Vuur; const Pose& P=Game.Player();
    if(!V.Runs.Num() || Game.active!=Foot || Game.swim || Game.framing.hold || Game.framing.share>.01 || FMath::Abs(P.speed)>1.6 || Game.weather.Night()<.3) return;
    for(const auto& R:V.Runs) {
        const double T=Game.time-R.Start; if(T<(R.Stage==Stage::Beach?8.:1.) || T>R.Show.length-1.) continue;
        FVector2D At(R.At.X,R.At.Y); if(R.Stage==Stage::Beach) At+=(At-R.Public).GetSafeNormal()*vuur::Out;
        const FVector2D Off=At-FVector2D(P.x,P.y); const double Far=Off.Size();
        if(Far<60. || Far>800. || FMath::Abs(FMath::FindDeltaAngleRadians(ViewYaw,FMath::Atan2(Off.Y,Off.X)))>.95) continue;
        Game.framing.pitch=FMath::Min(Game.framing.pitch,-.2*FMath::Clamp((950.-Far)/500.,0.,1.));
    }
}

// A rocket leaves the ground and bursts `Climb` seconds later.
void AIslandPilot::SendUp(const FVector& From,const FVector& Top,Shell S,double Born,double Climb,bool bHis)
{
    S.x=Top.X; S.y=Top.Y; S.z=Top.Z; S.born=Born+Climb;
    Vuur.Waiting.Add({S.born,S,bHis});
    Shell Up; Up.kind=Soort::Comet; Up.born=Born; Up.x=From.X; Up.y=From.Y; Up.z=From.Z; Up.ax=Top.X-From.X; Up.ay=Top.Y-From.Y; Up.az=Top.Z-From.Z; Up.life=Climb; Up.one=vuur::Gold; Up.two=vuur::Amber; Up.seed=S.seed; Up.size=FMath::Clamp(S.size,.3,1.);
    LightShell(Up,Game.time);
}

// What other parts of the game send up with Heavens.Shells.Add(...). Four or more at once are a small show of their own.
void AIslandPilot::TakeShells(double T)
{
    auto& H=Heavens; auto& V=Vuur;
    const Pose& P=Game.Player(); const FVector2D Me(P.x,P.y);
    int Fresh=0; FVector Middle=FVector::ZeroVector; double First=1.e18;
    for(const auto& S:H.Shells) if(!S.bTaken && S.Size>=1.) { Fresh++; Middle+=S.From; First=FMath::Min(First,S.Born); }
    if(Fresh>=4) {
        Middle/=Fresh;
        const struct { vuur::Stage Which; double X,Y,Reach; } Known[]={{Stage::Stadium,PitchX,0.,150.},{Stage::Castle,CastleX,CastleY,240.},{Stage::Ship,LinerX,LinerY,260.},{Stage::Bell,WinterX,WinterY,220.},{Stage::Launch,RocketX,RocketY,220.},{Stage::Light,LightX,LightY,280.}};
        vuur::Stage Which=Stage::Party;
        for(const auto& K:Known) if(FVector2D::Distance({K.X,K.Y},{Middle.X,Middle.Y})<K.Reach) { Which=K.Which; break; }
        FVector At=Middle; FVector2D Public=Me;
        if(Which==Stage::Ship) { At=FVector(LinerX,LinerY,40.); Public=FVector2D(At.X+(Me.X>At.X?400.:-400.),At.Y); }
        else if(Which==Stage::Stadium) Public=FVector2D(PitchX,0.);
        else {
            // Not over his head but before him: from a little further than he stands.
            const FVector2D Off=FVector2D(At.X,At.Y)-Me; const double Away=Off.Size(), Want=Which==Stage::Party?190.:260.;
            const FVector2D Look=Away>25.?Off/Away:FVector2D(FMath::Cos(ViewYaw),FMath::Sin(ViewYaw));
            if(Away<Want) { At.X=Me.X+Look.X*Want; At.Y=Me.Y+Look.Y*Want; }
            At.Z=FMath::Max(Which==Stage::Light?1.:At.Z-6.,FMath::Max(0.,Surface(At.X,At.Y)));
        }
        const bool bBusy=V.Running(Which);
        if(!bBusy) StartShow(Which,At,Public,true,true,FMath::Max(0.,First-T));
        for(auto& S:H.Shells) if(!S.bTaken && S.Size>=1.) S.bTaken=!bBusy || (S.Seed&1u);      // it is burning already: then a few more on top of it
    }
    for(int n=H.Shells.Num()-1;n>=0;n--) {
        auto& S=H.Shells[n];
        if(T-S.Born>3.75 || S.Born-T>30.) { H.Shells.RemoveAtSwap(n,1,EAllowShrinking::No); continue; }
        if(S.bTaken || T<S.Born) continue;
        S.bTaken=true;
        const bool bSmall=S.Size<1.;
        Shell Out; Out.kind=Any(S.Seed,bSmall); Out.size=bSmall?S.Size*1.25:S.Size*.95; Out.seed=S.Seed%900000u+1u; Out.one=int((S.Seed>>3)%uint32(vuur::Dyes)); Out.two=int((S.Seed>>9)%uint32(vuur::Dyes)); if(Out.two==Out.one) Out.two=vuur::White;
        Out.picture=int((S.Seed>>14)%uint32(vuur::Pictures)); Out.ax=Scatter(S.Seed)-.5; Out.ay=Scatter(S.Seed+1)-.5; Out.az=.6; Out.flash=bSmall?.4:.8;
        if(Out.kind==Soort::Willow || Out.kind==Soort::Palm) { Out.one=vuur::Gold; Out.two=vuur::Amber; }
        SendUp(S.From,S.From+S.Lean+FVector(0.,0.,S.Height),Out,S.Born,1.25,bSmall);
        if(S.Size<.6) VuurPressed(S.Who,S.Seed,S.From);
    }
}

// When there is something to see: at night by turns at the places that have a show, and whenever there is something to celebrate.
void AIslandPilot::ProgrammeVuurwerk(double Dt,double T,double Dark)
{
    auto& V=Vuur; const auto& W=Game.weather;
    const Pose& P=Game.Player(); const FVector2D Me(P.x,P.y), Look(FMath::Cos(ViewYaw),FMath::Sin(ViewYaw));
    const auto Ahead=[&](double Far) { const FVector2D At=Me+Look*Far; return FVector(At.X,At.Y,FMath::Max3(0.,Surface(At.X,At.Y),P.z-40.)); };
    // A party show stands before him where the sky is open: between towers nearer by, and narrower.
    const auto Cheer=[&](vuur::Stage Which,double Far,double Delay) {
        double Best=-1., Tight=1.; FVector At=Ahead(Far);
        static constexpr double Tries[][2]={{1.,1.},{.72,.75},{.5,.5}};
        for(const auto& Try:Tries) for(double Turn:{0.,.3,-.3}) {
            const double C=FMath::Cos(Turn), S=FMath::Sin(Turn); const FVector2D On=Me+FVector2D(Look.X*C-Look.Y*S,Look.X*S+Look.Y*C)*(Far*Try[0]);
            const FVector There(On.X,On.Y,FMath::Max3(0.,Surface(On.X,On.Y),P.z-40.)); const double Good=SkyFree(There,Try[1])-(1.-Try[0])*.25-FMath::Abs(Turn)*.3;
            if(Good>Best) { Best=Good; At=There; Tight=Try[1]; }
            if(Best>.99) break;
        }
        StartShow(Which,At,Me,true,true,Delay,Tight);
    };
    // A race that is won, everybody rescued, all the stars.
    if(Game.show>V.ShowWas+.5 && Game.result!=Jump && Game.result!=Free && !V.Running(Stage::Finish)) Cheer(Stage::Finish,215.,.25);
    V.ShowWas=Game.show;
    const double Party=Game.toast==Toast::AllStars?2.:Game.toast==Toast::Rescue && Game.toastValue>=3?1.:0.;
    if(Party>V.PartyWas) Cheer(Party>1.?Stage::Eve:Stage::Party,Party>1.?340.:215.,.4);
    V.PartyWas=Party;
    if(Game.celebration>V.CheerWas+2. && FVector2D::Distance(Me,{PitchX,PitchY})>200. && !V.Runs.Num()) Cheer(Stage::Party,215.,.2);
    V.CheerWas=Game.celebration;
    // The rocket has left: they send it off.
    const int Now=int(Game.space.stage);
    if(Now==int(Spaceport::Rising) && V.StageWas!=Now && FVector2D::Distance(Me,{RocketX,RocketY})<900.) StartShow(Stage::Launch,FVector(RocketX-30.,RocketY-120.,Ground),Me,true,false,9.);
    V.StageWas=Now;
    // Every clear night.
    const bool bNight=Dark>.8 && W.rain<.25, Eve=bNight && Game.kerst.eve;
    if(bNight!=V.bDark) { V.bDark=bNight; if(bNight) V.NextShow=T+(bTest?0.:Eve?2.:7.); }
    if(!bNight || Dt<=0. || T<V.NextShow || V.Runs.Num()>=(Eve?3:1) || V.His()) return;
    struct FStand { vuur::Stage Which; double X,Y,Z; bool bOften; };
    static const TArray<FStand> Stands=[] {
        TArray<FStand> All;
        const auto Put=[&](vuur::Stage Which,double X,double Y,double Z,bool bOften) { All.Add({Which,X,Y,Z,bOften}); };
        All.Add({Stage::Town,EastCity.X,EastCity.Y,Ground,true}); All.Add({Stage::Town,WestCity.X,WestCity.Y,Ground,true});
        Put(Stage::Stadium,PitchX+96.,0.,Ground,true); Put(Stage::Harbour,PierX-20.,330.,.5,true); Put(Stage::Harbour,-430.,700.,.5,true); Put(Stage::Harbour,BayRaft.X,BayRaft.Y,.5,true); Put(Stage::Harbour,LagoonRaft.X,LagoonRaft.Y,.5,true); Put(Stage::Castle,CastleX,CastleY+90.,CastleZ,true); Put(Stage::Ship,LinerX,LinerY,40.,true);
        All.Add({Stage::Bridge,1207.,-90.,34.,true}); Put(Stage::Bell,WinterX,WinterY,WinterHigh,true); Put(Stage::Light,LightX-20.,LightY+165.,1.,true);
        Put(Stage::Launch,RocketX-30.,RocketY-120.,Ground,false); Put(Stage::Town,VillageX,VillageY+180.,Ground,false); Put(Stage::Party,-1060.,560.,Ground,false);
        return All;
    }();
    // The nearest ones that he can see from here have the best chance; what he looks at a little more.
    double Total=0.; TArray<double,TInlineAllocator<20>> Chance; Chance.SetNumZeroed(Stands.Num());
    for(int i=0;i<Stands.Num();i++) {
        const auto& S=Stands[i]; const FVector2D Off=FVector2D(S.X,S.Y)-Me; const double Far=Off.Size();
        if(Far>(Eve?2600.:1900.) || (!S.bOften && !Eve) || V.Runs.ContainsByPredicate([&](const FVuurwerk::FRun& R) { return FVector2D::Distance({R.At.X,R.At.Y},{S.X,S.Y})<320.; })) continue;
        Chance[i]=FMath::Square(1.-Far/2700.)*(FMath::Square(FMath::Square(1.-Far/2700.))+.02)*(1.+.8*FMath::Max(0.,FVector2D::DotProduct(Off/FMath::Max(1.,Far),Look))); Total+=Chance[i];
    }
    // Far from every place that has one, or now and then for a change: from a raft on the water, wherever there is open water within sight.
    if(Total<=0. || Effects.Random.FRand()<.22f) {
        double Best=.55; FVector Raft=FVector::ZeroVector; const double Turn=Effects.Random.FRandRange(0.f,6.28f);
        for(int i=0;i<16;i++) {
            const double A=Turn+i*2.*PI/16., Far=340.+(i%4)*110.; const FVector2D On=Me+FVector2D(FMath::Cos(A),FMath::Sin(A))*Far;
            bool bOpen=true; for(const double* Q:{&On.X,&On.Y}) bOpen&=FMath::Abs(*Q)<9000.;
            for(double Side:{-70.,0.,70.}) bOpen=bOpen && Terrain(On.X-FMath::Sin(A)*Side,On.Y+FMath::Cos(A)*Side)<-2.;
            if(!bOpen) continue;
            const FVector There(On.X,On.Y,.5); const double Good=SkyFree(There,1.)+.35*FVector2D::DotProduct(FVector2D(FMath::Cos(A),FMath::Sin(A)),Look)-Far*.0004;
            if(Good>Best) { Best=Good; Raft=There; }
        }
        if(Best>.55) { StartShow(Eve?Stage::Eve:Stage::Harbour,Raft,Me,false,!Eve,0.); V.NextShow=T+V.Runs.Last().Show.length+Effects.Random.FRandRange(26.,60.); return; }
        if(Total<=0.) { V.NextShow=T+12.; return; }
    }
    // Three draws at most: what stands behind a tower for him is no use.
    int Which=0;
    for(int Draw=0;Draw<3;Draw++) {
        double Pick=Effects.Random.FRand()*Total; Which=0; while(Which<Stands.Num()-1 && (Pick-=Chance[Which])>0.) Which++;
        if(SkyFree(FVector(Stands[Which].X,Stands[Which].Y,Stands[Which].Z),1.)>.5) break;
    }
    const FStand& S=Stands[Which]; FVector At(S.X,S.Y,S.Z); FVector2D Public=Me; vuur::Stage What=Eve && S.Which==Stage::Town?Stage::Eve:S.Which;
    if(What==Stage::Ship) Public=FVector2D(At.X+(Me.X>At.X?400.:-400.),At.Y);
    else if(What==Stage::Bridge) Public=FVector2D(1207.,-90.+(Me.Y>-90.?400.:-400.));
    else {
        // It keeps some distance: over his head he would not see it.
        const FVector2D Off=FVector2D(At.X,At.Y)-Me; const double Far=Off.Size();
        if(Far<330.) {
            const FVector2D Way=Far>60.?Off/Far:Look; At.X=Me.X+Way.X*330.; At.Y=Me.Y+Way.Y*330.;
            // A raft stays on the water, also when it is a little nearer to him then.
            if(What==Stage::Harbour && Terrain(At.X,At.Y)>-1.5 && Far>150.) { At.X=S.X; At.Y=S.Y; }
        }
        if(What!=Stage::Bell) At.Z=FMath::Max(S.Z,Surface(At.X,At.Y));
    }
    StartShow(What,At,Public,false,false,0.);
    V.NextShow=T+(Eve?6.+Effects.Random.FRandRange(0.,9.):V.Runs.Last().Show.length+Effects.Random.FRandRange(26.,60.));
}

void AIslandPilot::AnimateVuurwerk(double Dt,double Dark)
{
    auto& V=Vuur;
    if(!V.bReady) return;
    const double T=Game.time;
    if(T<V.Was-1.) { DouseVuurwerk(); V.NextShow=0.; V.ShowWas=V.PartyWas=V.CheerWas=0.; Heavens.Shells.Reset(); }
    V.Was=T;
    // A line of -IslandShots: vuur=k plays show k-1 from vuurx, vuury (else in front of the camera), and the picture shows how it is vuurt seconds later.
    const double Photo=bTest?IslandTune(TEXT("vuur"),0.):0.;
    if(Photo>0.) {
        const double Mark=Photo*1.e5+IslandTune(TEXT("vuurt"),0.)*100.+IslandTune(TEXT("vuurseed"),0.)*7.+Camera->GetComponentLocation().X*.0;
        if(Mark!=V.PhotoWas) {
            V.PhotoWas=Mark; DouseVuurwerk(); Heavens.Shells.Reset();
            const FVector Eye=Camera->GetComponentLocation()*.01; const FVector2D Look(FMath::Cos(ViewYaw),FMath::Sin(ViewYaw));
            const FVector2D At(IslandTune(TEXT("vuurx"),Eye.X+240.*Look.X),IslandTune(TEXT("vuury"),Eye.Y+240.*Look.Y));
            const double Zone=IslandTune(TEXT("vuurz"),-1.e9), Z=Zone>-1.e8?Zone:FMath::Max(0.,Surface(At.X,At.Y)); V.Turn=int(IslandTune(TEXT("vuurseed"),0.));
            StartShow(vuur::Stage(FMath::Clamp(int(Photo)-1,0,int(Stage::Count)-1)),FVector(At.X,At.Y,Z),FVector2D(IslandTune(TEXT("vuurpx"),Eye.X),IslandTune(TEXT("vuurpy"),Eye.Y)),true,IslandTune(TEXT("vuurkort"),0.)>.5,-IslandTune(TEXT("vuurt"),0.));
        }
        V.NextShow=T+99.;
    } else V.PhotoWas=-1.;
    TakeShells(T);
    if(Photo<=0.) ProgrammeVuurwerk(Dt,T,Dark);
    // ---- What leaves the ground now, and what bursts now.
    for(int r=V.Runs.Num()-1;r>=0;r--) {
        auto& R=V.Runs[r];
        // A show of the town belongs to the night. When he makes it day while it is on, it stops: torn patches of coloured smoke hung over the beach, and nobody knew what they were.
        if(Photo<=0. && !R.bHis && Dark<.35 && R.Next<int(R.Show.cues.size())) { R.Next=int(R.Show.cues.size()); R.Show.length=FMath::Min(R.Show.length,T-R.Start+4.); }
        while(R.Next<int(R.Show.cues.size()) && T>=R.Start+R.Show.cues[size_t(R.Next)].at) {
            const vuur::Cue& C=R.Show.cues[size_t(R.Next++)]; const double Born=R.Start+C.at;
            if(T-Born>24.) continue;
            if(C.climb<=0.) { Shell S=C.shell; S.born=Born; LightShell(S,T); }
            else {
                SendUp(FVector(C.fromX,C.fromY,C.fromZ),FVector(C.shell.x,C.shell.y,C.shell.z),C.shell,Born,C.climb,R.bHis);
                // Where there are people, a giant is answered from over there.
                const bool bPeople=R.Stage!=Stage::Beach && R.Stage!=Stage::Together && R.Stage!=Stage::Light && R.Stage!=Stage::Launch;
                if(bPeople && C.giant) V.Bangs.Add({Born+C.climb+.55+FMath::Min(2.4,FVector::Dist(R.At,Camera->GetComponentLocation()*.01)/340.),R.At,1.,4});
            }
        }
        if(T>R.Start+R.Show.length+1.) { if(R.bHis) Cast2.Cheer=FMath::Max(Cast2.Cheer,2.4); V.Runs.RemoveAt(r); }
    }
    for(int n=V.Waiting.Num()-1;n>=0;n--) if(T>=V.Waiting[n].At) { const Shell S=V.Waiting[n].Shell; V.Waiting.RemoveAtSwap(n,1,EAllowShrinking::No); LightShell(S,T); Heavens.Bursts++; }
    // ---- What is burnt out.
    int Live=0;
    for(auto* Pool:{&V.Sparks,&V.Mirrors,&V.Clouds}) for(auto& F:*Pool) if(F.Until>=0.) { if(F.Until<T) { F.Until=-1.; F.Part->SetVisibility(false); } else Live++; }
    const bool bIdle=!Live && !V.Hot.Num() && !V.Gleams.Num() && !V.Ground.Num() && V.SkyPower<1. && V.LowPower<1.;
    if(bIdle && V.bIdle) return;
    V.bIdle=bIdle;
    // ---- The light of the bursts, gathered in one lamp: it swells and sinks, it does not blink.
    const FVector Eye=Camera->GetComponentLocation()*.01;
    double Power=0.; FVector At=FVector::ZeroVector; FLinearColor Tint(0.f,0.f,0.f);
    V.Gleams.RemoveAll([&](const FVuurwerk::FGleam& G) { return T-G.Born>FMath::Max(5.,G.Life); });
    struct FLit { double Now; FVector At; FLinearColor Tint; double Reach; }; TArray<FLit,TInlineAllocator<48>> Lit;
    for(const auto& G:V.Gleams) {
        const double Age=T-G.Born; if(Age<0.) continue;
        const double Flash=G.Power*FMath::Min(1.,Age/.06)*(.62*FMath::Exp(-Age*G.Slow*2.6)+.38*FMath::Exp(-Age*G.Slow)), Now=FMath::Max(Flash,G.Glow*Rise(0.,.3,Age)*(1.-Rise(.6,1.,Age/G.Life))); Lit.Add({Now,G.At,G.Tint,46.});
        const double Weight=Now/(1.+FVector::DistSquared(G.At,Eye)/(420.*420.)); Power+=Weight; At+=G.At*Weight; Tint+=G.Tint*float(Weight);
    }
    const double Soft=1.-FMath::Exp(-Dt*(Power>V.SkyPower?22.:7.));
    if(Power>1.e-4) { V.SkyAt=V.SkyPower<.02?At/Power:FMath::Lerp(V.SkyAt,At/Power,Soft); V.SkyTint=FMath::Lerp(V.SkyTint,Tint*float(1./Power),float(Soft)); }
    V.SkyPower+=(FMath::Min(Power,2.6)-V.SkyPower)*Soft;
    const bool bSky=V.SkyPower>.004 && Dark>.15; V.Sky->SetVisibility(bSky);
    if(bSky) { V.Sky->SetWorldLocation(V.SkyAt*100.); V.Sky->SetLightColor(V.SkyTint); V.Sky->SetIntensity(float(V.SkyPower*Dark*IslandTune(TEXT("vuurlamp"),180000.))); }
    // ---- And of what burns on the ground, with the hiss that belongs to it.
    V.Ground.RemoveAll([&](const FVuurwerk::FBurn& G) { return T>G.Until; });
    double Low=0.; At=FVector::ZeroVector; Tint=FLinearColor(0.f,0.f,0.f);
    for(const auto& G:V.Ground) { const double Near=1./(1.+FVector::DistSquared(G.At,Eye)/2500.), Now=Near*FMath::Min(1.,(T-G.Born)*1.6)*FMath::Min(1.,(G.Until-T)*1.2); Low+=Now; At+=G.At*Now; Tint+=G.Tint*float(Now); }
    if(Low>1.e-3) { V.LowAt=At/Low; V.LowTint=Tint*float(1./Low); }
    V.LowPower+=(FMath::Min(Low,2.)-V.LowPower)*(1.-FMath::Exp(-Dt*8.));
    const bool bLow=V.LowPower>.02 && Dark>.1; V.Low->SetVisibility(bLow);
    if(bLow) { V.Low->SetWorldLocation((V.LowAt+FVector(0.,0.,2.6))*100.); V.Low->SetLightColor(V.LowTint); V.Low->SetIntensity(float(V.LowPower*Dark*IslandTune(TEXT("vuurlaag"),110.)*(.86+.1*FMath::Sin(T*23.)+.07*FMath::Sin(T*41.)))); }
    // ---- For the materials: the clock, and the four strongest bursts for the smoke.
    if(auto* Dial=GetWorld()->GetParameterCollectionInstance(V.Dials)) {
        static const FName Clock(TEXT("Klok")), Places[]={TEXT("L0"),TEXT("L1"),TEXT("L2"),TEXT("L3")}, Colours[]={TEXT("K0"),TEXT("K1"),TEXT("K2"),TEXT("K3")};
        Dial->SetScalarParameterValue(Clock,float(FMath::Fmod(T,4096.)));
        for(const auto& G:V.Hot) if(const double Far=FVector::Dist(G.At,Eye); Far<900.) Lit.Add({G.Power*(1.-Far/900.),G.At,G.Tint,G.Reach});
        V.Hot.Reset();
        Lit.Sort([](const FLit& A,const FLit& B) { return A.Now>B.Now; });
        const float Glare=float(IslandTune(TEXT("vuurrook"),1.6)*FMath::Lerp(1.,.25,1.-Dark));
        int k=0;
        for(;k<4 && k<Lit.Num();k++) { const auto& G=Lit[k]; Dial->SetVectorParameterValue(Places[k],FLinearColor(float(G.At.X),float(G.At.Y),float(G.At.Z),float(G.Reach))); Dial->SetVectorParameterValue(Colours[k],G.Tint*float(G.Now)*Glare); }
        for(;k<4;k++) Dial->SetVectorParameterValue(Places[k],FLinearColor(0.f,0.f,0.f,0.f));
    }
}

// The bang comes later when it is further away, and duller. Called with the other sounds of the world.
void AIslandPilot::VuurwerkSounds()
{
    auto& V=Vuur;
    HeardLaunches=Heavens.Launched; HeardBursts=Heavens.Bursts;
    if(!V.bReady) return;
    const double T=Game.time; const FVector Eye=Camera->GetComponentLocation()*.01;
    static ESound Own[UE_ARRAY_COUNT(Loud)]; static bool bFound=false;
    if(!bFound) { bFound=true; for(int i=0;i<int(UE_ARRAY_COUNT(Loud));i++) Own[i]=Key(Loud[i].Own); }
    const auto Has=[&](int Which) { return Own[Which]!=ESound::Count && Sounds.Has(Own[Which]); };
    const auto Hear=[&](int Which,double Gain,double Pan,double Rate) { const FVoice& L=Loud[Which]; if(Gain<.012) return; if(Has(Which)) Sounds.Play(Own[Which],L.Gain*Gain,Pan,L.Rate*Rate); else Sounds.Play(L.Else,L.ElseGain*Gain,Pan,L.ElseRate*Rate); };
    int Room=6;                                     // no more than this at once: the rest is drowned in it anyway
    for(int n=V.Bangs.Num()-1;n>=0;n--) {
        const FVuurwerk::FBang B=V.Bangs[n];
        if(T<B.At) continue;
        V.Bangs.RemoveAtSwap(n,1,EAllowShrinking::No);
        if(T-B.At>.4 || Room--<=0) continue;
        const FVector Off=B.From-Eye; const double Far=Off.Size();
        const double Pan=FMath::Clamp((Off.Y*FMath::Cos(ViewYaw)-Off.X*FMath::Sin(ViewYaw))/FMath::Max(40.,Far),-1.,1.)*.8, Vary=.92+.16*Scatter(uint32(B.At*977.)), Air=FMath::Clamp(1.22-Far/900.,.10,1.)*(.35+.65*FMath::Min(1.,B.Size));
        switch(B.Sort) {
        case 0: if(B.Size<.5) Hear(BangSmall,FMath::Clamp(1.3-Far/420.,.05,1.),Pan,Vary); else if(Far>460.) Hear(BangFar,Air*1.5,Pan*.6,Vary); else { Hear(V.Shown%2?Bang1:Bang2,Air*(B.Size>1.3?1.2:1.),Pan,Vary*(1.12-.12*FMath::Min(2.,B.Size))); if(B.Size>1.3) Hear(BangFar,Air,Pan*.5,.82); } break;
        case 1: Hear(Crackling,Air,Pan,Vary); break;
        case 2: Hear(Rustle,Air,Pan,Vary); break;
        case 3: Hear(Whistle,FMath::Clamp(1.1-Far/420.,0.,1.)*(.4+.6*FMath::Min(1.,B.Size)),Pan,Vary*1.05); break;
        default: Hear(Oooh,Air,Pan,Vary); break;
        }
    }
    double Hiss=0., Whirl=0.;
    for(const auto& G:V.Ground) { const double Near=FMath::Clamp(1.1-FVector::Dist(G.At,Eye)/70.,0.,1.)*FMath::Min(1.,(T-G.Born)*2.); if(G.Sort==1) Whirl=FMath::Max(Whirl,Near); else Hiss=FMath::Max(Hiss,Near); }
    const auto Keep=[&](int Which,double Gain) { if(Gain<.02) return; const FVoice& L=Loud[Which]; if(Has(Which)) Sounds.Hold(Own[Which],L.Gain*Gain,L.Rate); else Sounds.Hold(L.Else,L.ElseGain*Gain,L.ElseRate); };
    Keep(Fountain,Hiss); Keep(Wheel,Whirl);
}
