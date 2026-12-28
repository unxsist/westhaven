// What lies on the card, for whoever looks for room for two halves. Nothing of this runs in a game that he plays: only with -BankMeet=<seconds>.
// The first ten seconds are higher in the workshop than in a package: there the engine still finishes shaders and pictures, and has every sheet of our own (roads, meadows)
// made three or four times for it, 700 MB for a moment (looked up on 28 December 2026).
//   GEHEUGEN 31.0 s own 7120 MB (most 7655) ...    every two seconds: what Windows says that this program holds there, and the engine's own sums
//   so many seconds after the first picture the whole list (rhi.DumpResourceMemory; Tools/samen/kaart.py adds it up by kind), and GEHEUGEN_MODEL lines: what the points of the
//   models take, apart for those that Nanite draws, whose copy here is only a spare one.
#include "CoreMinimal.h"
#include "IslandSpelersSpel.h"
#include "Components/StaticMeshComponent.h"
#include "ContentStreaming.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Parse.h"
#include "PrimitiveSceneProxy.h"
#include "ProceduralMeshComponent.h"
#include "Rendering/NaniteResources.h"
#include "Rendering/NaniteStreamingManager.h"
#include "StaticMeshResources.h"
#include "Stats/StatsData.h"
#include "UObject/UObjectIterator.h"
#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <dxgi1_4.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

namespace
{
double Born=0., First=0., Next=0., Whole=0., Most=0.; float Coarse=1.f;

// What this program holds in the memory of the card, in MB. Nothing the engine knows: heaps that stand half empty count as well.
double Own()
{
#if PLATFORM_WINDOWS
    static IDXGIAdapter3* Card=nullptr; static bool bAsked=false;
    if(!bAsked) {
        bAsked=true; using FMake=HRESULT(WINAPI*)(REFIID,void**); IDXGIFactory1* Makes=nullptr;
        const HMODULE Lib=::LoadLibraryW(L"dxgi.dll"); const auto Make=Lib?reinterpret_cast<FMake>(reinterpret_cast<void*>(::GetProcAddress(Lib,"CreateDXGIFactory1"))):nullptr;
        if(Make && SUCCEEDED(Make(__uuidof(IDXGIFactory1),reinterpret_cast<void**>(&Makes)))) {
            SIZE_T Best=0; IDXGIAdapter1* One=nullptr;
            for(UINT i=0;Makes->EnumAdapters1(i,&One)==S_OK;i++) {
                DXGI_ADAPTER_DESC1 Is{}; One->GetDesc1(&Is); IDXGIAdapter3* Three=nullptr;
                if(Is.DedicatedVideoMemory>Best && SUCCEEDED(One->QueryInterface(__uuidof(IDXGIAdapter3),reinterpret_cast<void**>(&Three)))) { if(Card) Card->Release(); Card=Three; Best=Is.DedicatedVideoMemory; }
                One->Release();
            }
            Makes->Release();
        }
    }
    DXGI_QUERY_VIDEO_MEMORY_INFO Now{};
    if(Card && SUCCEEDED(Card->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&Now))) return double(Now.CurrentUsage)/1048576.;
#endif
    return 0.;
}

void Sums(double Age)
{
    const double Has=Own(); Most=FMath::Max(Most,Has); FString Text;
#if STATS
    TArray<FStatMessage> All; GetPermanentStats(All); TArray<TPair<double,FString>> Big;
    for(const FStatMessage& Each:All) {
        if(!Each.NameAndInfo.GetFlag(EStatMetaFlags::IsMemory)) continue;
        const FString Group=Each.NameAndInfo.GetGroupName().ToString(); const bool bCard=Group==TEXT("STATGROUP_D3D12Resources"), bHeaps=Group==TEXT("STATGROUP_D3D12MemoryDetails");
        if(!bCard && !bHeaps && Group!=TEXT("STATGROUP_RHITransientMemory")) continue;
        if(const double MB=double(Each.GetValue_int64())/1048576.; MB>=24.) Big.Emplace(MB,FString(bCard?TEXT(""):bHeaps?TEXT("- "):TEXT("~ "))+Each.NameAndInfo.GetDescription());
    }
    Big.Sort([](const auto& A,const auto& B) { return A.Key>B.Key; });
    for(const auto& Each:Big) Text+=FString::Printf(TEXT(" | %s %.0f"),*Each.Value,Each.Key);
#endif
    // The textures that come and go: how much room they have, and how much they would like (the most so far): below that the farthest ones get softer.
    if(!IStreamingManager::HasShutdown() && IStreamingManager::Get().IsRenderAssetStreamingEnabled(EStreamableRenderAssetType::Texture)) {
        const auto& Flow=IStreamingManager::Get().GetRenderAssetStreamingManager(); constexpr double MB=1048576.;
        Text=FString::Printf(TEXT(" | textures: room %.0f, wants %.0f, most wanted %.0f, too much %.0f"),double(Flow.GetPoolSize())/MB,double(Flow.GetRequiredPoolSize())/MB,double(Flow.GetMaxEverRequired())/MB,double(Flow.GetMemoryOverBudget())/MB)+Text;
    }
    // How fine Nanite may draw: below 1 as soon as its pool is more than 70 per cent full, .3 at the least. The lowest since the line before this one.
    Text=FString::Printf(TEXT(" | fine %.2f"),Coarse)+Text; Coarse=1.f;
    UE_LOG(LogTemp,Display,TEXT("GEHEUGEN %.1f s own %.0f MB (most %.0f) asked %.1f GB here %.1f GB%s"),Age,Has,Most,double(FPlatformMemory::GetStats().UsedVirtual)/1073741824.,double(FPlatformMemory::GetStats().UsedPhysical)/1073741824.,*Text);
}

void Models()
{
    struct FRow { FString Name, Way; double MB=0.; uint32 Points=0, Sheets=0; int Lods=0; bool bNanite=false, bFull=false; };
    TArray<FRow> Rows; double Sum[2]{}, After=0., Roots=0., Whole2=0.; int Count[2]{}, Many2=0; TArray<TPair<double,FString>> Held; TMap<const UStaticMesh*,int> Drawn;            // Drawn: somebody draws the spare copy after all (glass, a ghost)
    for(TObjectIterator<UStaticMeshComponent> It;It;++It) if(const UStaticMesh* Mesh=It->GetStaticMesh(); Mesh && It->GetSceneProxy() && Mesh->GetRenderData() && Mesh->GetRenderData()->HasValidNaniteData() && !It->GetSceneProxy()->IsNaniteMesh()) Drawn.FindOrAdd(Mesh)++;
    TMap<FString,TPair<int,double>> Ways;
    for(TObjectIterator<UStaticMesh> It;It;++It) {
        const FStaticMeshRenderData* Data=It->GetRenderData(); if(!Data) continue;
        FRow R; R.Name=It->GetPathName(); R.bNanite=Data->HasValidNaniteData(); R.Lods=Data->LODResources.Num();
        for(const FStaticMeshLODResources& Lod:Data->LODResources) {
            const auto& V=Lod.VertexBuffers; const uint32 N=V.PositionVertexBuffer.GetNumVertices(); if(!R.Points) { R.Points=N; R.Sheets=V.StaticMeshVertexBuffer.GetNumTexCoords(); R.bFull=V.StaticMeshVertexBuffer.GetUseFullPrecisionUVs(); }
            R.MB+=(12.*N+double(V.StaticMeshVertexBuffer.GetResourceSize())+4.*V.ColorVertexBuffer.GetNumVertices()+double(Lod.IndexBuffer.GetNumIndices())*(Lod.IndexBuffer.Is32Bit()?4.:2.))/1048576.;
        }
        if(R.bNanite) {
            const int* D=Drawn.Find(*It);
#if WITH_EDITORONLY_DATA
            const FMeshNaniteSettings& N=It->GetNaniteSettings(); R.Way=N.FallbackTarget==ENaniteFallbackTarget::Auto?FString(TEXT("auto")):N.FallbackTarget==ENaniteFallbackTarget::PercentTriangles?FString::Printf(TEXT("%.0f%%"),100.*N.FallbackPercentTriangles):FString::Printf(TEXT("error %.2f"),N.FallbackRelativeError);
#endif
            if(Data->NaniteResourcesPtr.IsValid()) { const double Fast=double(Data->NaniteResourcesPtr->NumRootPages)*NANITE_ROOT_PAGE_GPU_SIZE/1048576.; Roots+=Fast; if(Fast>.5) { Whole2+=Fast; Many2++; } Held.Emplace(Fast,It->GetName()); }
            if(D) { After+=R.MB; R.Way+=FString::Printf(TEXT(" DRAWN by %d"),*D); }
            auto& W=Ways.FindOrAdd(D?FString(TEXT("drawn after all")):R.Way); W.Key++; W.Value+=R.MB;
        }
        Sum[R.bNanite?1:0]+=R.MB; Count[R.bNanite?1:0]++; Rows.Add(MoveTemp(R));
    }
    Rows.Sort([](const FRow& A,const FRow& B) { return A.MB>B.MB; });
    UE_LOG(LogTemp,Display,TEXT("GEHEUGEN_MODELS %d without Nanite %.0f MB, %d spare copies beside Nanite %.0f MB, of those %.0f MB drawn after all"),Count[0],Sum[0],Count[1],Sum[1],After);
    for(const auto& W:Ways) UE_LOG(LogTemp,Display,TEXT("GEHEUGEN_WAY %s: %d models %.0f MB"),*W.Key,W.Value.Key,W.Value.Value);
    // What Nanite keeps of them for good, whatever its pool is (a car: all of it).
    Held.Sort([](const auto& A,const auto& B) { return A.Key>B.Key; }); FString Top; for(int i=0;i<Held.Num() && i<30;i++) Top+=FString::Printf(TEXT(" %s %.1f"),*Held[i].Value,Held[i].Key);
    UE_LOG(LogTemp,Display,TEXT("GEHEUGEN_NANITE always there %.0f MB, of that %.0f MB in %d models of more than half a MB:%s"),Roots,Whole2,Many2,*Top);
    // What the game draws by itself: roads, water, meadows.
    TArray<TPair<double,FString>> Made; double Sheets=0.;
    for(TObjectIterator<UProceduralMeshComponent> It;It;++It) {
        double MB=0., Points=0.; if(!It->GetSceneProxy()) continue;
        for(int i=0;i<It->GetNumSections();i++) if(const FProcMeshSection* One=It->GetProcMeshSection(i)) { Points+=One->ProcVertexBuffer.Num(); MB+=(40.*One->ProcVertexBuffer.Num()+4.*One->ProcIndexBuffer.Num())/1048576.; }
        const auto* Skin=It->GetMaterial(0); Sheets+=MB; Made.Emplace(MB,FString::Printf(TEXT("%s in %s, %d parts, %.0f points, %.0f m across"),*It->GetName(),Skin?*Skin->GetName():TEXT("nothing"),It->GetNumSections(),Points,It->Bounds.SphereRadius*.02));
    }
    Made.Sort([](const auto& A,const auto& B) { return A.Key>B.Key; });
    UE_LOG(LogTemp,Display,TEXT("GEHEUGEN_MADE %d sheets of our own %.0f MB"),Made.Num(),Sheets); for(int i=0;i<Made.Num() && i<45;i++) UE_LOG(LogTemp,Display,TEXT("GEHEUGEN_MADE %.1f %s"),Made[i].Key,*Made[i].Value);
    for(int i=0;i<Rows.Num() && i<2600;i++) { const FRow& R=Rows[i]; UE_LOG(LogTemp,Display,TEXT("GEHEUGEN_MODEL %.2f %s %s %s points %u sheets %u%s lods %d"),R.MB,*R.Name,R.bNanite?TEXT("spare"):TEXT("drawn"),*R.Way,R.Points,R.Sheets,R.bFull?TEXT(" full"):TEXT(""),R.Lods); }
}

void Tik()
{
    Coarse=FMath::Min(Coarse,Nanite::GStreamingManager.GetQualityScaleFactor());
    const double Now=FPlatformTime::Seconds(); if(Now<Next) return;
    if(First<=0.) First=Now;
    Next=Now+2.; Sums(Now-Born);
    if(Whole>0. && Now-First>Whole && GEngine) { Whole=0.; Models(); GEngine->Exec(nullptr,TEXT("rhi.DumpMemory")); GEngine->Exec(nullptr,TEXT("rhi.DumpResourceMemory All")); Next=FPlatformTime::Seconds()+2.; }
}
}

void wie::GeheugenBegin()
{
    if(!FParse::Value(FCommandLine::Get(),TEXT("BankMeet="),Whole) || Whole<=0.) return;
    Born=FPlatformTime::Seconds(); FCoreDelegates::OnBeginFrame.AddStatic(&Tik);
}
