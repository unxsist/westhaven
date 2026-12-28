// The spare copies. Beside every model that Nanite draws lies a coarser one, for when it cannot: 4,000 of them, half a GB of the card in every game, so a whole
// one when two of them play on one sofa. Nobody draws them, but for what turns to glass (a ride, a boat, a block in front of him: IslandVeil.cpp,
// IslandMaking.cpp), and glass is never drawn by Nanite.
//   OFF as long as no whole package was looked at with it. Tools/Build.ps1 -Thrifty asks the cook for it (bGenerateNaniteFallbackMeshes=False beside the cook;
//   set from here it comes too late); without that word nothing in this file does anything while a package is made, and all copies are there.
//   With it the engine leaves them out. Only of the large models that stand still for good. All others keep theirs: they are named here as an exception the moment they
//   are read. The game that he plays has none of this in it, and neither has a game in the workshop: there they all are.
//   -IslandMetKopie beside the cook: every model keeps its copy, as before.
//   -IslandSpaar in the workshop: says so when a model that will miss its copy is drawn without Nanite after all (WESTHAVEN_SPAAR ... NOT GOOD).
// A model without a copy has another key in the shared cache: the first package with it makes those models anew, once.
#include "CoreMinimal.h"
#include "IslandSpelersSpel.h"
#if WITH_EDITOR
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Parse.h"
#include "PrimitiveSceneProxy.h"
#include "StaticMeshResources.h"
#include "UObject/ObjectSaveContext.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UObjectIterator.h"

namespace
{
// The land and what is built on it. Nothing that drives, sails, flies, is worked with or can be put somewhere.
const TCHAR* const Still[]={TEXT("/Game/Land/Plants/"),TEXT("/Game/Generated/Assets/nature/"),TEXT("/Game/Generated/Assets/building/"),TEXT("/Game/Island/Gevel/"),TEXT("/Game/Island/Dorp/"),TEXT("/Game/Island/Stad/"),
    TEXT("/Game/Island/Tocht/"),TEXT("/Game/House/"),TEXT("/Game/Ship/"),TEXT("/Game/Plek/"),TEXT("/Game/Bruggen/"),TEXT("/Game/Stadion/"),TEXT("/Game/Rail/SM_RailTrack"),TEXT("/Game/Rail/SM_RailGoud"),TEXT("/Game/Rail/SM_RailHall")};
constexpr uint32 Heavy=3000;                         // points: a tenth of a MB. Below that it is not worth making the model again
int Without=0, With=0; bool bAll=false;

bool Goes(const UStaticMesh* Mesh)
{
    const FString Path=Mesh->GetPathName(); bool bStill=false; for(const TCHAR* Each:Still) bStill|=Path.StartsWith(Each);
    if(!bStill) return false;
    const auto* Data=Mesh->GetRenderData();
    return Data && Data->HasValidNaniteData() && Data->LODResources.Num() && Data->LODResources[0].VertexBuffers.PositionVertexBuffer.GetNumVertices()>=Heavy;
}
void Look(UObject* One)
{
    auto* Mesh=Cast<UStaticMesh>(One); if(!Mesh || !Mesh->IsNaniteEnabled()) return;
    if(!bAll && Goes(Mesh)) { Without++; UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_SPAAR %s goes without"),*Mesh->GetName()); }
    else { With++; Mesh->GetNaniteSettings().GenerateFallback=ENaniteGenerateFallback::Enabled; }
}

// In the workshop: whatever is drawn by hand of what will have nothing to be drawn with.
void Watch()
{
    static double Next=0.; static TSet<FName> Told; const double Now=FPlatformTime::Seconds(); if(Now<Next) return;
    Next=Now+1.;
    for(TObjectIterator<UStaticMeshComponent> It;It;++It) {
        const UStaticMesh* Mesh=It->GetStaticMesh(); const auto* Seen=It->GetSceneProxy();
        if(!Mesh || !Seen || Seen->IsNaniteMesh() || Told.Contains(Mesh->GetFName()) || !Goes(Mesh)) continue;
        Told.Add(Mesh->GetFName()); UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_SPAAR %s NOT GOOD: %s draws it without Nanite, and a package has no copy for that"),*Mesh->GetPathName(),*It->GetName());
    }
}
}

void wie::SpaarBegin()
{
    if(IsRunningCookCommandlet()) {
        bool bCopies=true; GConfig->GetBool(TEXT("/Script/WindowsTargetPlatform.WindowsTargetSettings"),TEXT("bGenerateNaniteFallbackMeshes"),bCopies,GEngineIni);
        if(bCopies) { UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_SPAAR this cook leaves nothing out")); return; }
        bAll=FParse::Param(FCommandLine::Get(),TEXT("IslandMetKopie"));             // as it was, to compare
        for(TObjectIterator<UStaticMesh> It;It;++It) Look(*It);              // those of the engine are there already
        FCoreUObjectDelegates::OnAssetLoaded.AddStatic(&Look);
        FCoreDelegates::OnEnginePreExit.AddLambda([] { UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_SPAAR %d large models that stand still go without their spare copy, %d keep it"),Without,With); });
    }
    else if(FParse::Param(FCommandLine::Get(),TEXT("IslandSpaar"))) { UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_SPAAR looks")); FCoreDelegates::OnEndFrame.AddStatic(&Watch); }
}
#else
void wie::SpaarBegin() {}
#endif
