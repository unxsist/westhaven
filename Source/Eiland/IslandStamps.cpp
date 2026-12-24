// The pictures of the models from straight above, for the painter of the map (IslandChart.h): colour and height of every quarter
// of a metre of every ship, house and stall that stands in the world. Only made here, by the editor's own programme:
//   Eiland -game -IslandTest... -IslandStempel -NoTextureStreaming     writes Saved/Kaart/Stempels.bin and leaves (some minutes); look at it, then put it in Content/Kaart
// Do it again when there are new models. Without a picture a model is drawn as a box with a roof, so nothing breaks when you forget.
#include "IslandGame.h"
#include "IslandChart.h"
#if WITH_EDITOR
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/StaticMesh.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ShaderCompiler.h"
#include "TextureResource.h"

namespace stamping
{
constexpr int Side=2048;
struct FRun
{
    TArray<TPair<UStaticMesh*,const UStaticMeshComponent*>> All;
    UStaticMeshComponent* Body=nullptr;
    USceneCaptureComponent2D *Tint=nullptr,*Deep=nullptr;
    UTextureRenderTarget2D *TintTo=nullptr,*DeepTo=nullptr;
    island::chart::Plan Plan;
    int Which=-1,Frame=0; bool bWarm=true; double Began=0.;
};
static FRun Run;
// Far out in the sea, at the height of the beach: nothing else is there, and no snow lies.
static const FVector Table(1200000.,0.,200.);

static double Cell(const FBox& Box) { const FVector S=Box.GetSize()*.01; return FMath::Max(.25,FMath::Max(S.X,S.Y)/1000.); }
static void Lay(int Which)
{
    UStaticMesh* Mesh=Run.All[Which].Key; const auto* From=Run.All[Which].Value;
    Run.Body->SetStaticMesh(Mesh); Run.Body->EmptyOverrideMaterials();
    for(int i=0;i<From->GetNumMaterials();i++) Run.Body->SetMaterial(i,From->GetMaterial(i));
    const FBox Box=Mesh->GetBoundingBox(); const FVector Mid=Box.GetCenter();
    Run.Body->SetWorldLocation(Table);
    for(auto* Eye:{Run.Tint,Run.Deep}) { Eye->SetWorldLocationAndRotation(FVector(Table.X+Mid.X,Table.Y+Mid.Y,Table.Z+Box.Max.Z+2000.),FRotator(-90.,0.,0.)); Eye->OrthoWidth=float(Cell(Box)*.5*Side*100.); }
}
static void Take(int Which)
{
    const FBox Box=Run.All[Which].Key->GetBoundingBox(); const FVector Mid=Box.GetCenter()*.01,Size=Box.GetSize()*.01; const double C=Cell(Box),Half=C*.5;
    island::chart::Stamp T; T.cell=float(C); T.w=FMath::Clamp(FMath::CeilToInt(Size.X/C)+1,1,Side/2-2); T.h=FMath::Clamp(FMath::CeilToInt(Size.Y/C)+1,1,Side/2-2);
    T.x0=float(Mid.X-T.w*C*.5); T.y0=float(Mid.Y-T.h*C*.5); T.low=float(Box.Min.Z*.01); T.high=float(Box.Max.Z*.01);
    // Up in the picture is north in the model: x; to the right is y.
    const FIntRect Part(Side/2-T.h-2,Side/2-T.w-2,Side/2+T.h+2,Side/2+T.w+2); const int Wide=Part.Width();
    TArray<FLinearColor> Tint,Deep; FReadSurfaceDataFlags Flags(RCM_MinMax);
    Run.TintTo->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(Tint,Flags,Part);
    Run.DeepTo->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(Deep,Flags,Part);
    if(Tint.Num()<Wide*Part.Height() || Deep.Num()<Tint.Num()) { UE_LOG(LogTemp,Error,TEXT("ISLAND_STAMP no picture of %s"),*Run.All[Which].Key->GetName()); return; }
    T.rgb.assign(size_t(T.w)*T.h*3,0); T.top.assign(size_t(T.w)*T.h,0); int There=0;
    for(int j=0;j<T.h;j++) for(int i=0;i<T.w;i++) {
        FLinearColor Sum(0.f,0.f,0.f,0.f); double High=-1.e9; int Count=0;
        for(int b=0;b<2;b++) for(int a=0;a<2;a++) {
            const int Col=2+j*2+b,Row=2+(T.w-1-i)*2+(1-a),k=Row*Wide+Col;
            const double Z=T.high+20.-Deep[k].R*.01;
            if(Deep[k].R<=0.f || Z<T.low-.3) continue;
            Sum+=Tint[k]; High=FMath::Max(High,Z); Count++;
        }
        if(Count<2) continue;
        const FColor Ink=(Sum/float(Count)).ToFColor(true); const size_t q=size_t(j)*T.w+i; There++;
        // Five bits a colour are enough for a drawing, and the file stays small.
        T.rgb[q*3]=uint8_t(Ink.R&0xf8|Ink.R>>5); T.rgb[q*3+1]=uint8_t(Ink.G&0xf8|Ink.G>>5); T.rgb[q*3+2]=uint8_t(Ink.B&0xf8|Ink.B>>5);
        T.top[q]=uint8_t(1+FMath::Clamp(FMath::RoundToInt((High-T.low)/FMath::Max(.01,double(T.high-T.low))*63.)*4,0,254));
    }
    if(There<8) return;                                        // glass, water and light: nothing to see
    Run.Plan.stamps.push_back(MoveTemp(T)); Run.Plan.stampNames.push_back(TCHAR_TO_UTF8(*Run.All[Which].Key->GetOutermost()->GetName()));
}
}

void AIslandPilot::MakeStamps()
{
    using namespace stamping;
    if(!Run.Body) {
        Run.Began=FPlatformTime::Seconds();
        TSet<UStaticMesh*> Had; TInlineComponentArray<UStaticMeshComponent*> Parts; GetComponents(Parts);
        for(const auto* Each:Parts) if(UStaticMesh* Mesh=Each->GetStaticMesh(); Mesh && !Had.Contains(Mesh) && Each->IsVisible() && island::chart::Plan::Stampable(TCHAR_TO_UTF8(*Mesh->GetOutermost()->GetName()))) {
            const FVector S=Mesh->GetBoundingBox().GetSize()*.01;
            if(FMath::Max(S.X,S.Y)<1.2 || FMath::Max(S.X,S.Y)>1400.) continue;
            Had.Add(Mesh); Run.All.Add({Mesh,Each});
        }
        Run.Body=NewObject<UStaticMeshComponent>(this); Run.Body->SetUsingAbsoluteLocation(true); Run.Body->SetUsingAbsoluteRotation(true); Run.Body->SetCollisionEnabled(ECollisionEnabled::NoCollision); Run.Body->SetMobility(EComponentMobility::Movable); Run.Body->RegisterComponent();
        const auto Paper=[](ETextureRenderTargetFormat Kind) { auto* T=NewObject<UTextureRenderTarget2D>(); T->RenderTargetFormat=Kind; T->ClearColor=FLinearColor::Black; T->bAutoGenerateMips=false; T->InitAutoFormat(Side,Side); T->UpdateResourceImmediate(true); return T; };
        Run.TintTo=Paper(RTF_RGBA16f); Run.DeepTo=Paper(RTF_R32f);
        const auto Eye=[&](UTextureRenderTarget2D* To,ESceneCaptureSource What) {
            auto* E=NewObject<USceneCaptureComponent2D>(this); E->SetUsingAbsoluteLocation(true); E->SetUsingAbsoluteRotation(true); E->ProjectionType=ECameraProjectionMode::Orthographic; E->CaptureSource=What; E->TextureTarget=To;
            E->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList; E->ShowOnlyComponents.Add(Run.Body); E->bCaptureEveryFrame=true; E->bAlwaysPersistRenderingState=true;
            E->ShowFlags.SetLumenGlobalIllumination(false); E->ShowFlags.SetLumenReflections(false); E->ShowFlags.SetAtmosphere(false); E->ShowFlags.SetFog(false); E->ShowFlags.SetCloud(false); E->RegisterComponent(); return E;
        };
        Run.Tint=Eye(Run.TintTo,SCS_BaseColor); Run.Deep=Eye(Run.DeepTo,SCS_SceneDepth);
        UE_LOG(LogTemp,Display,TEXT("ISLAND_STAMP %d models"),Run.All.Num());
        Run.Which=0; if(Run.All.Num()) Lay(0);
        return;
    }
    // Once past all of them, so that every material is ready, and then for the picture: a few frames each, until all of a model is there.
    if(++Run.Frame<(Run.bWarm?2:7)) return;
    Run.Frame=0;
    if(!Run.bWarm && Run.All.IsValidIndex(Run.Which)) Take(Run.Which);
    if(++Run.Which>=Run.All.Num()) {
        if(Run.bWarm) { if(GShaderCompilingManager) GShaderCompilingManager->FinishAllCompilation(); Run.bWarm=false; Run.Which=0; }
        else {
            const auto Raw=Run.Plan.WriteStamps(); const FString Path=FPaths::ProjectSavedDir()/TEXT("Kaart/Stempels.bin");
            const bool bGood=FFileHelper::SaveArrayToFile(TArrayView<const uint8>(Raw.data(),int32(Raw.size())),*Path);
            UE_LOG(LogTemp,Display,TEXT("ISLAND_STAMP_%s %d pictures, %.1f MB, %.0f s"),bGood?TEXT("PASS"):TEXT("FAIL"),int(Run.Plan.stamps.size()),Raw.size()/1048576.,FPlatformTime::Seconds()-Run.Began);
            Run.All.Reset(); FPlatformMisc::RequestExit(false); return;
        }
    }
    if(Run.All.IsValidIndex(Run.Which)) Lay(Run.Which);
}
#else
void AIslandPilot::MakeStamps() {}
#endif
