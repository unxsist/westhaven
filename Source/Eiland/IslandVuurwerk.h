#pragma once
#include "CoreMinimal.h"
#include "IslandVuurshow.h"

class UStaticMesh; class UStaticMeshComponent; class UPointLightComponent; class UMaterialInterface; class UMaterialParameterCollection;

// Fireworks (IslandVuurwerk.cpp). What a shell looks like and when it goes up is worked out without the engine (IslandVuurshow.cpp); the graphics card flies
// every spark (Tools/vuur/vonk.hlsl). Here is only what stands in between: which shell burns in which piece of the pool, the smoke, the light, the bang that comes later.
struct FVuurwerk
{
    // One piece of the pool: a sheet of small squares that the material throws about.
    struct FFire { UStaticMeshComponent* Part=nullptr; double Until=-1.; int Sheet=-1; };
    TArray<FFire> Sparks, Mirrors, Clouds;
    UStaticMesh* Sheets[4]{};
    UMaterialInterface* Spark=nullptr; UMaterialInterface* Smoke=nullptr;
    UMaterialParameterCollection* Dials=nullptr;
    struct FWait { double At; island::vuur::Shell Shell; bool bHis; };      // on their way up
    TArray<FWait> Waiting;
    struct FRun { island::vuur::Show Show; island::vuur::Stage Stage; FVector At; FVector2D Public; double Start; int Next; bool bHis; };
    TArray<FRun> Runs;
    struct FGleam { FVector At; FLinearColor Tint; double Born, Power, Slow, Life, Glow; };      // Glow: what its stars go on giving as long as they burn (Life)
    TArray<FGleam> Gleams;                                                   // the light of the last bursts
    struct FHot { FVector At; FLinearColor Tint; double Power, Reach; };
    TArray<FHot> Hot;                                                        // what burns this frame besides: explosions, fires, the rocket. It lights the smoke round it
    struct FBang { double At; FVector From; double Size; int Sort; };        // Sort: 0 a bang, 1 one that crackles, 2 one that rustles down, 3 a rocket that leaves, 4 "oooh"
    TArray<FBang> Bangs;
    struct FBurn { FVector At; FLinearColor Tint; double Born, Until; int Sort; };      // what burns on the ground: 0 a fountain, 1 a wheel, 2 something else
    TArray<FBurn> Ground;
    UPointLightComponent* Sky=nullptr; UPointLightComponent* Low=nullptr;
    double SkyPower=0., LowPower=0.; FVector SkyAt=FVector::ZeroVector, LowAt=FVector::ZeroVector; FLinearColor SkyTint=FLinearColor::White, LowTint=FLinearColor::White;
    double NextShow=0., Was=0., ShowWas=0., PartyWas=0., CheerWas=0.; int StageWas=0, Turn=0;
    double PhotoWas=-1.;
    bool bReady=false, bIdle=true, bDark=false;
    int Shown=0, Dropped=0;
    // Fireworks of two together. Who: -1 himself, else the number of a friend. Two that press within a few seconds send up one together; the third time is the finale.
    struct FPress { int Who; uint32 Seed; FVector At; double T; bool bUsed; };
    TArray<FPress> Presses;
    int Pairs=0; double PairWas=-99.; bool bHeard=false;                     // bHeard: this show comes from a friend, so it is not told on
    // The volcano (IslandVulkaan.cpp): the stones of its last eruption, the way its lava goes (w: how wide), where that ends in the sea,
    // and the crack below the road where it wells up. Hop, Hiss: when he last jumped off it, when the sea last hissed.
    struct FStone { FVector Way; double Late, Down; FVector Spot; double Size; };
    struct FBerg { uint32 Number=0; TArray<FStone> Stones; TArray<FVector4> Stream; TArray<FVector> Seas; FVector Vent=FVector::ZeroVector; double Glow=0., Hop=0., Hiss=0.; };
    FBerg Berg;
    double Thrift=1.;                                                        // 1: this PC draws one game; .5: two at a time (split screen), so half the sparks
    bool Running(island::vuur::Stage Which) const { return Runs.ContainsByPredicate([&](const FRun& R) { return R.Stage==Which; }); }
    bool His() const { return Runs.ContainsByPredicate([](const FRun& R) { return R.bHis; }); }
};
