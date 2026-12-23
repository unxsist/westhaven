#include "IslandPace.h"
#include "ContentStreaming.h"
#include "DynamicResolutionState.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "HAL/PlatformMemory.h"
#include "Misc/CoreDelegates.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "PipelineStateCache.h"
#include "RenderTimer.h"
#include "RHIStats.h"
#include "UObject/UObjectGlobals.h"

namespace pace
{
bool bOn=false;
namespace
{
struct FPart { const TCHAR* Name; double Ms; };
struct FFrame
{
    double At=0.; float Ms=0.f, Game=0.f, Render=0.f, RHI=0.f, Card=0.f, Rubbish=0.f; int Scene=0, Made=0, Hitch=0, Queue=0, Textures=0; int Dark=0; float Sharp=0.f, X=0.f, Y=0.f;
    TArray<FPart,TInlineAllocator<4>> Parts; FString Loaded;
};
TArray<FFrame> Frames;
TArray<FString> Scenes;
TArray<FPart> Now;
double FrameAt=0., RubbishAt=0., RubbishMs=0., Began=0.;
int Skipped=0, SceneNow=0;
int DarkNow=0;
double XNow=0., YNow=0.;
FPSORuntimeCreationStats Before;
FString LoadedNow;
double Ms(uint32 Cycles) { return FPlatformTime::ToMilliseconds(Cycles); }

// How much of the screen's own sharpness is worked out, in percent of its width.
float Sharpness()
{
    FDynamicResolutionStateInfos Infos;
    if(!GEngine) return 0.f;
    GEngine->GetDynamicResolutionCurrentStateInfos(Infos);
    const float F=Infos.ResolutionFractionApproximations[GDynamicPrimaryResolutionFraction];
    return F>0.f?F*100.f:0.f;
}

// The globals of the engine's timers belong to the frame before: called at the start of a frame, they belong to the one that just ended.
void Beat()
{
    if(!bOn) return;
    const double T=FPlatformTime::Seconds();
    if(FrameAt>0.) {
        const FPSORuntimeCreationStats Made=PipelineStateCache::GetPSORuntimeCreationStats();
        if(Skipped>0) --Skipped;
        else {
            FFrame& F=Frames.AddDefaulted_GetRef();
            F.At=FrameAt-Began; F.Ms=float((T-FrameAt)*1000.); F.Scene=SceneNow; F.Dark=DarkNow; F.Sharp=Sharpness(); F.X=float(XNow); F.Y=float(YNow);
            F.Game=float(Ms(GGameThreadTime)); F.Render=float(Ms(GRenderThreadTime)); F.RHI=float(Ms(GRHIThreadTime)); F.Card=float(Ms(RHIGetGPUFrameCycles()));
            F.Rubbish=float(RubbishMs);
            F.Made=int(Made.TotalPSOCreations-Before.TotalPSOCreations);
            F.Hitch=int(Made.ComputePSOHitches+Made.GraphicsPSOHitches-Before.ComputePSOHitches-Before.GraphicsPSOHitches);
            F.Queue=int(PipelineStateCache::NumActivePrecacheRequests());
            F.Textures=int(IStreamingManager::Get().GetNumWantingResources());
            F.Loaded=LoadedNow;
            if(F.Ms>14.f) { Now.Sort([](const FPart& A,const FPart& B) { return A.Ms>B.Ms; }); for(const FPart& P:Now) if(P.Ms>.7) F.Parts.Add(P); }
        }
        Before=Made;
    } else Before=PipelineStateCache::GetPSORuntimeCreationStats();
    for(FPart& P:Now) P.Ms=0.;
    Now.Reset(); RubbishMs=0.; LoadedNow.Reset();
    FrameAt=T;
}
FString Told(const FFrame& F)
{
    FString Parts;
    for(const FPart& P:F.Parts) Parts+=FString::Printf(TEXT(" %s %.1f"),P.Name,P.Ms);
    return FString::Printf(TEXT("%7.2f ms at %6.1f %-22s game %5.1f render %5.1f rhi %5.1f card %5.1f gc %4.1f pso %d/%d queue %d tex %d |%s%s%s"),F.Ms,F.At,*Scenes[F.Scene],F.Game,F.Render,F.RHI,F.Card,F.Rubbish,
        F.Made,F.Hitch,F.Queue,F.Textures,*Parts,F.Loaded.IsEmpty()?TEXT(""):TEXT(" LOAD "),*F.Loaded.Left(300));
}
}

struct FTotal { double Sum=0.,Most=0.; int Count=0; };
static TMap<FString,FTotal> Totals;             // what each part costs over the whole run
void Add(const TCHAR* Name,double Took)
{
    if(!IsInGameThread()) return;
    auto& All=Totals.FindOrAdd(Name); All.Sum+=Took; All.Most=FMath::Max(All.Most,Took); ++All.Count;
    for(FPart& P:Now) if(P.Name==Name) { P.Ms+=Took; return; }
    Now.Add({Name,Took});
}

void Start()
{
    if(bOn) return;
    bOn=true;
    Frames.Reserve(60000);
    Scenes.Add(TEXT("start")); SceneNow=0;
    Began=FPlatformTime::Seconds();
    FCoreDelegates::OnBeginFrame.AddStatic(&Beat);
    FCoreUObjectDelegates::GetPreGarbageCollectDelegate().AddLambda([] { RubbishAt=FPlatformTime::Seconds(); });
    FCoreUObjectDelegates::GetPostGarbageCollect().AddLambda([] { RubbishMs+=(FPlatformTime::Seconds()-RubbishAt)*1000.; });
    FCoreDelegates::OnSyncLoadPackage.AddLambda([](const FString& Name) { LoadedNow+=Name+TEXT(" "); });
}

void Scene(const TCHAR* Name)
{
    if(!bOn) return;
    int At=Scenes.IndexOfByKey(FString(Name));
    if(At==INDEX_NONE) At=Scenes.Add(Name);
    SceneNow=At;
    const FPlatformMemoryStats Mem=FPlatformMemory::GetStats();
    FTextureMemoryStats Tex; RHIGetTextureMemoryStats(Tex);
    UE_LOG(LogTemp,Display,TEXT("PACE_SCENE %.1f %s / memory %.0f MB, card %.0f MB streaming %.0f MB other"),FPlatformTime::Seconds()-Began,Name,Mem.UsedPhysical/1048576.,Tex.StreamingMemorySize/1048576.,Tex.NonStreamingMemorySize/1048576.);
}

void Dark(int How) { DarkNow=How; }
void Where(double X,double Y) { XNow=X; YNow=Y; }
void Skip(int Count) { Skipped=FMath::Max(Skipped,Count); }

void Finish()
{
    if(!bOn) return;
    bOn=false;
    FString Text=TEXT("at,ms,game,render,rhi,card,gc,made,hitch,queue,textures,dark,sharp,x,y,scene\n");
    for(const FFrame& F:Frames) Text+=FString::Printf(TEXT("%.3f,%.3f,%.2f,%.2f,%.2f,%.2f,%.2f,%d,%d,%d,%d,%d,%.1f,%.2f,%.2f,%s\n"),F.At,F.Ms,F.Game,F.Render,F.RHI,F.Card,F.Rubbish,F.Made,F.Hitch,F.Queue,F.Textures,F.Dark,F.Sharp,F.X,F.Y,*Scenes[F.Scene]);
    FFileHelper::SaveStringToFile(Text,*(FPaths::ProjectSavedDir()/TEXT("Pace.csv")));
    const auto Table=[](const TCHAR* Name,TArray<float>& Times) {
        if(!Times.Num()) return;
        Times.Sort();
        int Over[4]={}; double Sum=0., Worst=0.;
        const int N=Times.Num(), Tail=FMath::Max(1,N/100);
        for(int i=0;i<N;i++) { const float V=Times[i]; Sum+=V; Over[0]+=V>16.9f; Over[1]+=V>20.f; Over[2]+=V>33.f; Over[3]+=V>100.f; if(i>=N-Tail) Worst+=V; }
        UE_LOG(LogTemp,Display,TEXT("PACE_TABLE %-22s frames %5d mean %6.2f p50 %6.2f p99 %6.2f low1 %6.2f max %7.2f over16 %4d over20 %4d over33 %4d over100 %3d"),Name,N,Sum/N,Times[N/2],Times[FMath::Min(N-1,N*99/100)],Worst/Tail,Times.Last(),Over[0],Over[1],Over[2],Over[3]);
    };
    TArray<float> All;
    for(int s=0;s<Scenes.Num();s++) {
        TArray<float> Times;
        for(const FFrame& F:Frames) if(F.Scene==s && !F.Dark) Times.Add(F.Ms);
        All.Append(Times);
        Table(*Scenes[s],Times);
    }
    Table(TEXT("ALL"),All);
    for(const auto& Each:Totals) UE_LOG(LogTemp,Display,TEXT("PACE_PART %-16s times %6d mean %.3f ms max %.2f ms"),*Each.Key,Each.Value.Count,Each.Value.Sum/FMath::Max(1,Each.Value.Count),Each.Value.Most);
    for(int How=1;How<3;How++) { TArray<float> Apart; for(const FFrame& F:Frames) if(F.Dark==How) Apart.Add(F.Ms); Table(How==1?TEXT("(in the dark)"):TEXT("(set down by script)"),Apart); }
    for(const FFrame& F:Frames) if(F.Ms>20.f) UE_LOG(LogTemp,Display,TEXT("PACE_SLOW %s%s"),F.Dark==1?TEXT("[dark] "):F.Dark==2?TEXT("[script] "):TEXT(""),*Told(F));
}
}
