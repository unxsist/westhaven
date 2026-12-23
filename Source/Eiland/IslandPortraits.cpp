// The game photographs its own rides for the garage: -IslandPortraits puts every one of them alone on the stage, in the
// same light and from the same side, and writes two pictures each to Saved/Portraits: as it looks, and where it is.
// Tools/RideCards.py cuts them out and makes the sheet. A ride that is new is on it the next time, without a list anywhere.
#include "IslandGame.h"
#include "AssetCompilingManager.h"
#include "Camera/CameraComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/SpotLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "HAL/FileManager.h"
#include "ImageUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PipelineStateCache.h"
#include "TextureResource.h"
#if WITH_EDITOR
#include "ShaderCompiler.h"
#endif

using namespace island;

// Straight from the project, textures and materials are still being made while the game already runs, and until then a thing is
// grey. Whoever takes a picture that stays, finishes them first. Returns how much is left. In a packaged game there is nothing to do.
int32 AIslandPilot::Unmade()
{
    auto& Makers=FAssetCompilingManager::Get();
    Makers.FinishAllCompilation();
    int32 Left=Makers.GetNumRemainingAssets();
#if WITH_EDITOR
    if(GShaderCompilingManager) { GShaderCompilingManager->FinishAllCompilation(); Left+=GShaderCompilingManager->GetNumRemainingJobs(); }
#endif
    return Left+int32(PipelineStateCache::NumActivePrecacheRequests());
}

bool AIslandPilot::TakePortraits()
{
    static const bool bAsked=FParse::Param(FCommandLine::Get(),TEXT("IslandPortraits"));
    if(!bAsked) return false;
    constexpr int Wide=2048, High=1280, Settle=26;
    static USceneCaptureComponent2D *Film=nullptr,*Far=nullptr;
    static int Which=-1, Frame=0, Warm=0;
    static const FString Folder=FPaths::ProjectSavedDir()/TEXT("Portraits");
    if(!Film) {
        IFileManager::Get().DeleteDirectory(*Folder,false,true); IFileManager::Get().MakeDirectory(*Folder,true);
        const auto Make=[&](ESceneCaptureSource Source,ETextureRenderTargetFormat Format) {
            auto* Paper=NewObject<UTextureRenderTarget2D>(this);
            Paper->RenderTargetFormat=Format; Paper->ClearColor=FLinearColor::Black; Paper->InitAutoFormat(Wide,High); Paper->UpdateResourceImmediate(true);
            auto* Each=NewObject<USceneCaptureComponent2D>(this);
            Each->bCaptureEveryFrame=false; Each->bCaptureOnMovement=false; Each->bAlwaysPersistRenderingState=true;
            Each->CaptureSource=Source; Each->TextureTarget=Paper; Each->LODDistanceFactor=.2f;
            Each->PrimitiveRenderMode=ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
            Each->ShowFlags.SetLumenGlobalIllumination(false); Each->ShowFlags.SetLumenReflections(false); Each->ShowFlags.SetMotionBlur(false);
            Each->ShowFlags.SetVolumetricFog(false); Each->ShowFlags.SetFog(false); Each->ShowFlags.SetDepthOfField(false); Each->ShowFlags.SetBloom(false); Each->ShowFlags.SetVignette(false);
            Each->ShowFlags.SetAtmosphere(false); Each->ShowFlags.SetCloud(false); Each->ShowFlags.SetScreenSpaceReflections(false);
            Each->RegisterComponent();
            Each->AddToRoot(); Paper->AddToRoot();
            return Each;
        };
        Film=Make(SCS_FinalColorLDR,RTF_RGBA8_SRGB); Far=Make(SCS_SceneDepth,RTF_R32f);
        Game.weather.Set(Climate::Sunny,12.);
        UpdateWorld(0.);
        OpenGarage();
    }
    // The first minute belongs to the machine: everything is read and every shader is made.
    if(Which<0) {
        if(++Warm>40 && (PipelineStateCache::NumActivePrecacheRequests()==0 || Warm>1500)) { Which=0; Frame=0; }
        ShelfIndex=Warm%Shelf.Num();
    } else ShelfIndex=Which;
    ShelfPaint=-1; ShelfSwap=9.; ShelfTime=0.;
    PoseShowroom(0.);
    FRig& Rig=Stock[Shelf[ShelfIndex]];
    const Model& M=ModelAt(Shelf[ShelfIndex]);
    const FVector Base=Stage->GetRelativeLocation()+FVector(0.,0.,6000.);
    Rides[Garage]->SetRelativeLocationAndRotation(Base,FRotator::ZeroRotator);
    TArray<UPrimitiveComponent*> Parts;
    if(auto* Self=Cast<UPrimitiveComponent>(Rig.Root)) Parts.Add(Self);
    TArray<USceneComponent*> Below; Rig.Root->GetChildrenComponents(true,Below);
    for(auto* Each:Below) if(auto* Part=Cast<UPrimitiveComponent>(Each); Part && Part->IsVisible()) Parts.Add(Part);
    FBox Whole(ForceInit);
    for(auto* Part:Parts) Whole+=Part->Bounds.GetBox();
    if(!Whole.IsValid) { if(Which>=0 && ++Which>=Shelf.Num()) FPlatformMisc::RequestExit(false); return true; }
    // From the front and a little above, with the nose to the left; whatever flies from a little higher.
    const bool bFlies=M.kind==Kind::Plane || M.kind==Kind::Heli;
    const double Side=FMath::DegreesToRadians(-38.), Up=FMath::DegreesToRadians(bFlies?17.:12.), Fov=20.;
    const FVector To(FMath::Cos(Side)*FMath::Cos(Up),FMath::Sin(Side)*FMath::Cos(Up),FMath::Sin(Up));
    const FRotator Look=(-To).Rotation(); const FVector Right=FRotationMatrix(Look).GetUnitAxis(EAxis::Y), Top=FRotationMatrix(Look).GetUnitAxis(EAxis::Z);
    double A=0.,B=0.; const FVector Mid=Whole.GetCenter(), Half=Whole.GetExtent();
    for(int i=0;i<8;i++) { const FVector C(i&1?Half.X:-Half.X,i&2?Half.Y:-Half.Y,i&4?Half.Z:-Half.Z); A=FMath::Max(A,FMath::Abs(FVector::DotProduct(C,Right))); B=FMath::Max(B,FMath::Abs(FVector::DotProduct(C,Top))); }
    const double Tan=FMath::Tan(FMath::DegreesToRadians(Fov*.5)), Range=FMath::Max(A,B*Wide/High)/Tan*1.06+Half.Size();
    // One large light from the camera's left, a cool one that fills the other side, and one behind for the edge.
    if(Heavens.Sun) Heavens.Sun->SetVisibility(false);
    static const FVector From[]={{.55,-1.,.9},{1.,.75,.35},{-.9,-.3,1.}};
    static const double Power[]={13.,5.5,12.};
    const double Bias=FMath::Pow(2.,-double(Camera->PostProcessSettings.AutoExposureBias)), Reach=Half.Size()*2.6;
    for(int k=0;k<3;k++) if(auto* Lamp=Heavens.Show[k]) {
        const FVector At=Mid+From[k].GetSafeNormal()*Reach;
        Lamp->SetWorldLocationAndRotation(At,(Mid-At).Rotation()); Lamp->SetAttenuationRadius(float(Reach*4.)); Lamp->SetOuterConeAngle(50.f); Lamp->SetInnerConeAngle(35.f);
        Lamp->SetIntensity(float(Power[k]*Bias*.15*FMath::Square(Reach*.01))); Lamp->SetVisibility(true);
    }
    for(auto* Each:{Film,Far}) {
        Each->PostProcessSettings=Camera->PostProcessSettings; Each->PostProcessBlendWeight=1.f; Each->FOVAngle=float(Fov);
        Each->ShowOnlyComponents.Reset(); for(auto* Part:Parts) Each->ShowOnlyComponents.Add(Part);
        Each->SetWorldLocationAndRotation(Mid+To*Range,Look);
        Each->CaptureScene();
    }
    static int Held=0;
    const int32 Left=Unmade();
    if(Which<0) return true;
    if(Left>0 && Held<900) { Held++; return true; }
    if(++Frame<Settle) return true;
    if(Held>=900) UE_LOG(LogTemp,Display,TEXT("ISLAND_PORTRAIT_FAIL %s was not ready, %d things still to be made"),UTF8_TO_TCHAR(M.id),Left);
    Frame=0; Held=0;
    TArray<FColor> Seen; Film->TextureTarget->GameThread_GetRenderTargetResource()->ReadPixels(Seen);
    TArray<FLinearColor> Deep; Far->TextureTarget->GameThread_GetRenderTargetResource()->ReadLinearColorPixels(Deep);
    TArray<FColor> There; There.SetNum(Deep.Num());
    for(int i=0;i<Deep.Num();i++) { const uint8 On=Deep[i].R>1.f && Deep[i].R<Range*2.?255:0; There[i]=FColor(On,On,On,255); }
    for(FColor& C:Seen) C.A=255;
    const auto Keep=[&](const TArray<FColor>& Picture,const TCHAR* Kind2) {
        TArray64<uint8> File; FImageUtils::PNGCompressImageArray(Wide,High,Picture,File);
        FFileHelper::SaveArrayToFile(File,*(Folder/FString::Printf(TEXT("%s-%s.png"),UTF8_TO_TCHAR(M.id),Kind2)));
    };
    if(Seen.Num()==Wide*High && Deep.Num()==Seen.Num()) { Keep(Seen,TEXT("look")); Keep(There,TEXT("mask")); }
    UE_LOG(LogTemp,Display,TEXT("ISLAND_PORTRAIT %s %d of %d, %d parts, %.1f m wide"),UTF8_TO_TCHAR(M.id),Which+1,Shelf.Num(),Parts.Num(),2.*Half.X*.01);
    if(++Which>=Shelf.Num()) { UE_LOG(LogTemp,Display,TEXT("ISLAND_PORTRAITS_PASS %d rides"),Shelf.Num()); FPlatformMisc::RequestExit(false); }
    return true;
}
