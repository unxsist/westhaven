#pragma once
#include "IslandEffects.h"

class UInstancedStaticMeshComponent;
class UPointLightComponent;
class USceneComponent;

// What crashes look like: scenery that falls over, debris, damage, fire and smoke.
// IslandCrash decides what happens, this only draws it. The instances and the lights
// are made in IslandBreak.inl, the drawing is in IslandWreck.cpp and IslandBoom.cpp.
struct FIslandWreck
{
    // One instance of something breakable. While it lies about a stand-in is drawn in a
    // small group of its own, so the big groups are only touched twice.
    struct FPiece {
        UInstancedStaticMeshComponent* Mesh=nullptr;
        int32 Instance=-1;
        FTransform Home;
        UInstancedStaticMeshComponent* Twin=nullptr;
        int32 Slot=-1, Next=-1;
        FTransform Was;            // one picture ago, or a falling lamp post would smear
        bool bFresh=true;
    };
    TArray<FPiece> Pieces;
    TArray<int32> First;       // by breakable: its first piece
    TArray<int32> Fallen;      // breakables that are down now
    TArray<bool> Dark;         // by lamp post: its light is out
    TArray<int32> LampOf;      // by breakable: the lamp post it carries, or -1
    struct FStandIn { UInstancedStaticMeshComponent* Mesh=nullptr; TArray<int32> Free; };
    TMap<UInstancedStaticMeshComponent*,FStandIn> StandIns;
    UInstancedStaticMeshComponent* Clump=nullptr; TSet<int32> Rooted;      // the clump of earth under a tree that is knocked over, and who has one already
    bool Lies(int Id) const { return Id>=0 && Fallen.Contains(Id); }
    bool Unlit(int Post) const { return Dark.IsValidIndex(Post) && Dark[Post]; }

    // Debris: one group of blocks for each colour, and one of wheels.
    struct FHeap { UInstancedStaticMeshComponent* Mesh=nullptr; FLinearColor Tint; int Used=0, Shown=0; TArray<FTransform> Now,Before; int Of=0; };     // Of: 0 bars and planks, 1 bent sheet metal, 2 broken stone
    static UStaticMesh* Splinter(bool bStone);           // one of the last two, in a cube of a metre (IslandVuurwerk.cpp, beside the other sheet)
    TArray<FHeap> Heaps;
    int Wheels=-1;
    FTransform BitWas[island::Crash::MostBits];
    double BitLife[island::Crash::MostBits]{};     // a piece that has more of it than a moment ago is a new one

    bool bNews=false;          // the events of this step have not been drawn yet
    double OldTime=-1., Jolt=0., Clock=0.;
    FVector JoltFrom=FVector::ZeroVector;
    // Damage on the ride he is in, and cars a monster truck flattened.
    int SootSlot=-1;
    double Soot=0., NextSoot=0., NextTrail=0.;
    TArray<USceneComponent*> Flat;
    double LastConvoy=-1., Hop=0.;
    // When his own ride goes up the camera steps back for a moment to see all of it.
    double Show=0.;
    FVector ShowEye=FVector::ZeroVector, ShowAt=FVector::ZeroVector;

    // Fire and smoke. Positions in metres.
    struct FPuff {
        FVector P,V;
        double Age=0., Life=1., Radius=1., Grow=1., Burn=0., Alpha=1., Drag=2., Rise=0., Turn=0., Spin=0., Wind=1.;
        double Floor=-1.e9, Tall=1.;             // the ground under it, and how far it is drawn out along its way
        FLinearColor Tint;                       // once it has cooled down
        EIslandMask Shape=EIslandMask::Smoke;
        bool bFade=true;                         // smoke lit by the sky, not a bright chip
        // A mushroom: it rolls round a ring that climbs and widens. Heart: where it began; Way: its place along the ring; Curl: its place round the roll; Big: how large.
        double Way=0., Curl=0., Big=0.; FVector Heart=FVector::ZeroVector;
    };
    struct FSpark { FVector P,V; double Age=0., Life=1., Wide=.04, Pull=14.; FLinearColor Tint; };
    struct FBlast { FVector P; double Age=0., Size=1., Burn=0., Next=0.; bool bWater=false, bGround=true, bRing=true, bFresh=true; };
    struct FArm { FVector P,V; double Age=0., Life=1., Next=0., Size=1.; };      // a burning lump that flies off and draws a trail of smoke
    TArray<FArm> Arms;
    struct FMark { FVector P,X,Y; double Age=1.e9, Size=1.; };
    TArray<FPuff> Puffs;
    TArray<FSpark> Sparks;
    TArray<FBlast> Blasts;
    FMark Marks[18];
    int NextMark=0;
    UPointLightComponent* Flare[3]{};
    FEffectBatch Smoke, Fire;
    FRandomStream Dice{60413};
    void Clear();
    double Pick(double A,double B) { return A+(B-A)*Dice.FRand(); }
    FVector Around(double Low=-1.,double High=1.);
    void Puff(const FPuff& New);
    void Spark(const FVector& P,const FVector& V,double Life,double Wide,FLinearColor Tint,double Pull=14.)
    { if(Sparks.Num()<700) Sparks.Add({P,V,0.,Life,Wide,Pull,Tint}); }
    void Shower(const FVector& P,const FVector& Way,double Power,int Count);
    void Explode(const FVector& P,double Size,bool bWater);
    void Pop(const FVector& P,double Size);      // a new ride appears
    void Smoulder(const FVector& P,double Hot,double Size,const FVector& Along);   // fire and smoke at one spot, this frame
};
