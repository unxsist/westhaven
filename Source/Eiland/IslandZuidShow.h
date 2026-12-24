#pragma once
// The warm half in the picture (IslandZuid.cpp): what rolls, whirls, blows and flies there. What it does is decided without the engine (IslandZuidHart.h).
#include "CoreMinimal.h"
#include "Async/Future.h"
#include "IslandZuidHart.h"
#include "IslandZuidVis.h"

class UInstancedStaticMeshComponent;
class UProceduralMeshComponent;
// A dozen squares of the reef, and what grows in them: thought of beside the game.
struct FReefJob { TArray<FIntPoint> At; std::vector<std::vector<island::zuid::Sprout>> Got; };

struct FZuidShow
{
    island::zuid::Warm Warm;
    // One drawn row: as many places as there can be at once; what is not there lies deep under the land.
    struct FRow { UInstancedStaticMeshComponent* Part=nullptr; TArray<FTransform> Now,Was; int Live=0; };
    static constexpr int Kinds=int(island::zuid::Round::Sorts), Feathers=5, PerSort=28;
    FRow Balls[Kinds], Bodies[Feathers], Left[Feathers], Right[Feathers];
    bool bTried=false;
    // Crowns that birds sit in and palms that let go of a nut, in squares of 32 m. Filled when the world is built.
    struct FCrown { FVector Top; bool bPalm; };
    TMap<FIntPoint,TArray<FCrown>> Crowns;
    // The garden of the reef that travels with him: per sort of coral a row that keeps its empty places, and per square what stands in it.
    struct FBed { UInstancedStaticMeshComponent* Part=nullptr; TArray<int32> Free; TArray<FTransform> At; bool bDirty=false; };
    TArray<FBed> Reef; TMap<FIntPoint,TArray<FIntPoint>> Gardens; bool bReef=false, bReefTried=false; TFuture<TSharedPtr<FReefJob>> Thinks;
    // Giant clams: two halves on a hinge. They shut softly when he comes close, and open again when he has gone.
    struct FClam { FIntPoint Cell; int32 Left=0,Right=0; FTransform At; double Shut=0.,Wait=0.; bool bShy=false; int Row=-1; double Shown=0.; }; TArray<FClam> Clams,Anemones; TArray<int> Soft; int Clam=-1,Twin=-1; double NextSis=0.;      // Anemones (rows in Soft), they pull themselves in when he touches them
    // The lianas he can swing on: where each hangs, and how it swings by itself when he is not on it.
    struct FVine { FVector Top; double Rope=9.; int Chute=-1; double Angle=0.,Rate=0.,Way=0.; };
    TArray<FVine> Vines; FRow Ropes;
    // The beach: crabs, and the turtle with her young (a body and two flippers).
    island::zuid::Beach Beach; FRow Goby,Crab, Shell, Paddle[2]; int Popped=0, Dug=0;
    island::zuid::Swarm Swarm; FRow Wings[2], Thorax;
    // Bubbles in the mud pots: they swell, tremble and burst.
    struct FBlob { FVector At; double T=-1.,Life=1.,Size=.4; }; FBlob Blobs[18]; FRow Mud; double NextBlob=0.;
    // Flying fish beside his bow.
    struct FLeap { FVector At,Way; bool on=false; double T=0.; }; FLeap Leaps[16]; FRow Fish; double NextLeap=5.;
    // The shoals of the reef: a row for each kind.
    island::zuid::Shoals Shoals; FRow Fins[int(island::zuid::Fin::Sorts)]; uint32 FinMark[int(island::zuid::Fin::Sorts)]={}; FVector FinEye=FVector(1.e9);
    // Trays of the giant water lily: they give way under whoever stands on them, and rock after him.
    struct FPad { FVector At; double Yaw=0.,Size=1.,Dip=0.,Rate=0.; FVector2D Tip=FVector2D::ZeroVector; bool bOn=false; }; TArray<FPad> Pads; FRow Trays;
    // The sleds on the crests of the great dunes: each waits under its flags, carries whoever slides down, lies at the foot for a while and is back on top when nobody looks at it any more.
    struct FSled { int Lane=0,Chute=-1; double Along=.7,Held=0.,Lies=0.,Big=1.; FVector At; FRotator Turn; bool bDown=false; }; TArray<FSled> Sleds; FRow Boards[2];
    // The desert after a shower: a ring of flowers that runs out from him, and comes up before his feet as he walks on.
    struct FBlade { int Row=0; int32 Slot=0; FTransform At; double Born=0.,Gone=1.e12; float Drawn=0.f; }; TMap<FIntPoint,TArray<FBlade>> Flowers; FBed Field[island::zuid::BloomRows];
    double Rained=0., BloomAt=0., WiltAt=0.; bool bBloom=false, bWilts=false; FVector BloomFrom=FVector::ZeroVector;
    // The sun that falls through the roof of the hall in the sea: a tube of light that turns with the sun.
    UProceduralMeshComponent* Beam=nullptr; FVector BeamAt=FVector::ZeroVector, BeamTo=FVector::ZeroVector;
    // Beams between the trees of the jungle: a fixed number, set down in the squares round him where the roof has a hole.
    static constexpr int Beams=26; UProceduralMeshComponent* Shafts[Beams]={}; bool bTaken[Beams]={}; TMap<FIntPoint,int> Lit; FVector ShaftTo=FVector::ZeroVector;
    double Throw=0.;                 // sparks out of the chimneys
    double Quiet=0., NutAt=20., Steam=0., Whirl=0., Sand=0., Glow=0., SandHeard=-9., OldTime=-1.;
    double NextFlash=0.,Flit=0.; bool bFlies=false; int Flash=-1; FVector2D From=FVector2D::ZeroVector;
    FRandomStream Dice{77431};
};
