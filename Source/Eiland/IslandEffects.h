#pragma once
#include "CoreMinimal.h"

class AIslandPilot;
class UProceduralMeshComponent;

// The picture they share has sixteen cells (Tools/vuur/damp.py): soft smoke, a seamless trail, droplets, a halo, cut paper, turbulent foam, a hot core, a cluster of
// fine spray; and three more clouds, fire that turns into soot (red says how hot it still is, green how black the soot), a flame out of a pipe, water that is thrown up, a twinkle.
enum class EIslandMask : uint8 { Smoke, Trail, Drop, Halo, Paper, Foam, Core, Spray, Leaf, Smoke2, Fire, Jet, Splash, Glint, Dust, Smoke3 };     // Leaf: a piece of paper cut to a point at both ends
// Ready effects (IslandToon.cpp), for everybody who makes something: Toon(...) happens once, Blijf(...) is called every frame as long as it lasts.
enum class EToon : uint8 { Pof, Plons, Vonken, Confetti, Glitter, Stofring, Bladeren, Sneeuw, Veren, Bubbels, Hartjes, Steentjes, Count };
enum class EBlijf : uint8 { Kampvuur, Fakkel, Rook, Stoom, Nevel, Geiser, Sterrenspoor, Stofhoos, Lava, Count };
struct FEffectBatch
{
    UProceduralMeshComponent* Panel=nullptr;
    TArray<FVector> Pts;
    TArray<FVector2D> UV;
    TArray<FLinearColor> Colours;
    int Count=0, Previous=0, Rows=4;           // Rows: of the picture; only the snow still has one of two
    void Init(AIslandPilot* Pawn,int Capacity,bool Hot);
    void Quad(const FVector& A,const FVector& B,const FVector& C,const FVector& D,
              FLinearColor Front,FLinearColor Back,EIslandMask Shape);
    void Flush();
};

struct FIslandEffects
{
    FEffectBatch Cloud,Light;
    struct FPoint { FVector P; double Time; };
    struct FStream {
        TArray<FPoint> Nodes;
        double Last=-10.;
    };
    struct FMote {
        FVector P,Velocity;
        FLinearColor Colour;
        EIslandMask Shape;
        double Age,Life,Radius,Growth,Gravity,Rotation,Spin;      // a negative age: it is still to come
        double Drag=0.,Wind=0.;                                   // how soon the air stops it, and how much the wind takes it along
        enum EPose : uint8 { Facing, Standing, Lying, Flying, Streamer } Pose=Facing;     // Standing: water that shoots up (Radius wide, Growth high); Flying: drawn out along its way
        bool bHot=false, bGlint=false;
        bool bDek=false;                                          // on board of the cruise ship: it sails along with her
    };
    FStream Planes[40],Wings[2],Foam[2];
    TArray<FMote> Motes;
    bool bDek=false;                     // what is made now belongs to the cruise ship (AIslandPilot::FDekView)
    struct FRope { FVector From,Go; double Falls,Time; };
    TArray<FRope> Ropes;                 // jets of water in this picture: each a rope that swells and tears on its way
    FRandomStream Random{249753};
    double OldTime=-1.,NextSpray=0.,NextBurst=0.,NextDust=0.,LastShow=0.,LastCheer=0.;
    double NextFlame=0.,NextHose=0.,NextLine=0.,NextSoak=0.,NextCloud=0.,NextTrack=0.,NextChurn=0.,NextLamp=0.;
    bool InAir=false,Chute=false;
    double Thrift=1.;                         // 1: this PC draws one game; .5: two of them (split screen). Then fewer clouds, of the same shapes
    void Init(AIslandPilot* Pawn);
    FMote& Emit(const FVector& P,const FVector& Velocity,FLinearColor Colour,EIslandMask Shape,
              double Life,double Radius,double Growth,double Gravity,double Spin=0.);
};
