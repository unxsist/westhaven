// What lies on the card, for whoever looks for room for two halves. Nothing of this runs in a game that he plays: only with -BankMeet=<seconds>.
//   GEHEUGEN 31.0 s own 7120 MB (most 7655) ...    every two seconds: what Windows says that this program holds there, and the engine's own sums
//   after so many seconds the whole list (rhi.DumpResourceMemory; Tools/samen/kaart.py adds it up by kind), and GEHEUGEN_MODEL lines: what the points of the
//   models take, apart for those that Nanite draws, whose copy here is only a spare one.
#include "CoreMinimal.h"
#include "IslandSpelersSpel.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Parse.h"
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
double Born=0., Next=0., Whole=0., Most=0.;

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
    UE_LOG(LogTemp,Display,TEXT("GEHEUGEN %.1f s own %.0f MB (most %.0f)%s"),Age,Has,Most,*Text);
}

void Models()
{
    struct FRow { FString Name; double MB=0.; uint32 Points=0, Sheets=0; int Lods=0; bool bNanite=false, bFull=false; };
    TArray<FRow> Rows; double Sum[2]{}; int Count[2]{};
    for(TObjectIterator<UStaticMesh> It;It;++It) {
        const FStaticMeshRenderData* Data=It->GetRenderData(); if(!Data) continue;
        FRow R; R.Name=It->GetName(); R.bNanite=Data->HasValidNaniteData(); R.Lods=Data->LODResources.Num();
        for(const FStaticMeshLODResources& Lod:Data->LODResources) {
            const auto& V=Lod.VertexBuffers; const uint32 N=V.PositionVertexBuffer.GetNumVertices(); if(!R.Points) { R.Points=N; R.Sheets=V.StaticMeshVertexBuffer.GetNumTexCoords(); R.bFull=V.StaticMeshVertexBuffer.GetUseFullPrecisionUVs(); }
            R.MB+=(12.*N+double(V.StaticMeshVertexBuffer.GetResourceSize())+4.*V.ColorVertexBuffer.GetNumVertices()+double(Lod.IndexBuffer.GetNumIndices())*(Lod.IndexBuffer.Is32Bit()?4.:2.))/1048576.;
        }
        Sum[R.bNanite?1:0]+=R.MB; Count[R.bNanite?1:0]++; Rows.Add(MoveTemp(R));
    }
    Rows.Sort([](const FRow& A,const FRow& B) { return A.MB>B.MB; });
    UE_LOG(LogTemp,Display,TEXT("GEHEUGEN_MODELS %d without Nanite %.0f MB, %d spare copies beside Nanite %.0f MB"),Count[0],Sum[0],Count[1],Sum[1]);
    for(int i=0;i<Rows.Num() && i<240;i++) { const FRow& R=Rows[i]; UE_LOG(LogTemp,Display,TEXT("GEHEUGEN_MODEL %.2f %s %s points %u sheets %u%s lods %d"),R.MB,*R.Name,R.bNanite?TEXT("spare"):TEXT("drawn"),R.Points,R.Sheets,R.bFull?TEXT(" full"):TEXT(""),R.Lods); }
}

void Tik()
{
    const double Now=FPlatformTime::Seconds(); if(Now<Next) return;
    Next=Now+2.; Sums(Now-Born);
    if(Whole>0. && Now-Born>Whole && GEngine) { Whole=0.; Models(); GEngine->Exec(nullptr,TEXT("rhi.DumpMemory")); GEngine->Exec(nullptr,TEXT("rhi.DumpResourceMemory All")); Next=FPlatformTime::Seconds()+2.; }
}
}

void wie::GeheugenBegin()
{
    if(!FParse::Value(FCommandLine::Get(),TEXT("BankMeet="),Whole) || Whole<=0.) return;
    Born=FPlatformTime::Seconds(); FCoreDelegates::OnBeginFrame.AddStatic(&Tik);
}
