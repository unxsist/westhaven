#pragma once
// The magic pencil on the screen: the line while it grows, what it becomes, the trains, his hands, the picture and the sound.
// What it all does is in IslandPotlood.cpp. Everything of it hangs on this one component, so that the pilot only has to call it.
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IslandSim.h"
#include "IslandPotloodLijn.h"
#include "IslandView.h"
#include "IslandPotloodShow.generated.h"

class AIslandPilot;
namespace penshow { struct FSheet; }
class APlayerController;
class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UProceduralMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;
struct FSketch;

UCLASS()
class UIslandPenShow : public UActorComponent
{
    GENERATED_BODY()
public:
    void Ready(AIslandPilot* Owner);
    bool Points() const;                                                       // the mouse is a pencil now, not a head
    void Read(island::Control& C,APlayerController* PC,double Rx,double Dt);   // his hands; also for a robot
    void Update(double Dt);
    void Above(double Dt,bool bMay,double Much,bool bCut);                                           // with the pencil in his hand the picture hangs higher: there is room to draw in
    void Ride(double Dt,const FTransform& Before,double Angle);                // the picture on his own line
    void Hear();
    bool Seat(FTransform& At) const;                                           // under his hips
    double Beam(int Which,FVector& At,FVector& Aim) const;                     // the lamps of his train
    void Draw(FSketch& Sketch);                                                // the row with pictures
    static void Sign(const FSketch& Sketch,double X,double Y,double D,double Spin);     // the pencil itself
    void Offer(FSketch& Sketch,double X,double Y);                             // the big button for it in the toy box
    void Chart(const FSketch& Sketch,TFunctionRef<bool(double,double,FVector2D&)> On,double Least,double Night) const;       // what he drew, on both maps
    // Townspeople on his lines: where their hips are (or, if they stand and wait, their feet), how high their arms, and who it is.
    void Guests(TFunctionRef<void(const FTransform& At,double Arms,int Key,bool bStands)> See) const;
    bool Crowd();                                                              // is there anybody on or beside a line, or was there just now
    bool Gaze(const FVector2D& Spot,double& Face) const;                       // people look up when a train comes by
    // The film tests (IslandPotloodFilm.cpp).
    void FilmStart();
    bool FilmStep(const FString& Channel,double Value,double Second,island::Control& Input,const FVector& Here,double Heading);
    void FilmDraw(island::Control& Input,const FVector& Here,double Heading,double Dt);
    bool bRiding=false;
    double Arms=0.;
    const FString& Saved();                                                     // all of it in one line of the save; made anew only when something changed
    // For the test: how many finished lines something rides on, how many of those have it in the picture, how many carriages that are, and what it costs (seconds a picture).
    struct FTally { int Lines=0,Distant=0,Shown=0,Carriages=0,Rooms=0; double Cost=0.; }; FTally Tally() const; bool Gums() const { return bGum; } bool Rubs() const { return bRubs; }
    double Spent=0.; int32 Spends=0; int32 Most=0;                              // Most: no more carriages than this, to measure what they cost (0: all)
private:
    enum { Gloss, Steel, Wood, Glow, Fall, Asphalt, Shine, Stone, Glass, Skins };
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> Skin;
    UPROPERTY() TArray<TObjectPtr<UStaticMesh>> Shapes;
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Spare;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Cars;
    UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Stands;        // what stands beside the lines, one row for each thing
    UPROPERTY() TArray<TObjectPtr<UProceduralMeshComponent>> Sticks;             // his pencil, and those of whoever draws along
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Comet;                      // the last metres under the point still glow
    AIslandPilot* Pawn=nullptr;
    struct FSlab { UProceduralMeshComponent* Mesh=nullptr; int From=0,To=0,Stamp=-1; bool bFirm=false,bFar=false; };
    struct FStrand { int Id=-1,Stamp=-1; TArray<FSlab> Slabs; bool bSeen=false; UProceduralMeshComponent* Dock=nullptr; int DockStamp=-1; TArray<int32> Aside; int AsideStamp=-1,AsideNext=0; };
    struct FYoung { int Kind,Index; FTransform Last; double Born; };
    struct FDuck { TArray<FTransform,TInlineAllocator<2>> Homes; double T=0.; int Holds=0; bool bStarted=false; };    // a tree that stands in the way ducks into the ground
    TMap<int32,FDuck> Ducks;
    // The land he lifted, a piece of mesh for every 32 metres, and what stands on it (IslandPotloodGrond.cpp).
    struct FEarth { int64 Name=0; int I=0,J=0,Stamp=-1,Shown=0; UProceduralMeshComponent* Mesh=nullptr; TArray<double> Land; TArray<float> Shade; bool bGrown=true; };
    struct FRaised { TArray<FTransform,TInlineAllocator<2>> Homes; double Lift=0.; };
    TArray<FEarth> Earths; TMap<int32,FRaised> Raised;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> RollOut;                    // the road in front of his wheels
    double Ahead=0.,RollTurn=0.,Spray=0.;
    FVector RollTop=FVector::ZeroVector,RollSide=FVector::RightVector; bool bRolls=false;      // on that roll his pencil dances
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> Turf;                // the ground of his hills: the land's own, but grass wherever he draws it
    UPROPERTY() TObjectPtr<class UTexture2D> Lawn;
    TArray<int32> Bulbs;                                                         // which of the island's lanterns are his
    TArray<FStrand> Strands;
    int RobotFigure=-1; double RobotTime=0.,RobotLasts=1.,RobotLookX=0.,RobotLookY=0.; bool bRobotTrail=false,bRobotEasy=false;
    int Held=-1;                                                               // the sum of all stamps: the posts were made for that
    double Staked=-9.;                                                         // when they were set up last
    struct FCarKey { uint32 Key=0; int32 Turn=0; }; TArray<FCarKey> CarKeys; TMap<uint32,int32> CarOf; TSet<int32> Ridden; int32 CarTurn=0; bool bCrowd=false;
    TArray<FTransform> Cloths;                                                    // his flags, as they hang without wind
    TArray<FYoung> Young; TMap<uint32,double> Births; double Clock=0.,Heard=0.;
    TArray<FVector2D> Heads;                                                     // where a train is running now
    island::pen::View View;
    double Fulls=9.;
    double Over=0.,Free1=-1.,Slip=0.,SlipV=0.; island::sight::Swivel Rise,Yield; island::sight::Track Hill; FVector Mid=FVector::ZeroVector,Aside=FVector::ZeroVector;      // how high the picture hangs (Above)
    double Veer=0.;                                                               // how fast the pointer near the side turns the view (never HandX: that is all his hand ever turned, and he got it as a speed when he stepped off)
    double In=0.,HandX=0.,HandY=0.,FromFov=76.,Clear=0.,Turn=0.,Up=0.,Jolt=9.,Spark=0.,Clack=0.,Tune=0.;
    float Swell[16]={};
    FString Kept; int KeptOf=-1;
    int Seated=-1; bool bOnRow=false,bScream=false,bGum=false,bRubs=false;                       // bGum: the rubber is in his hand instead of a line; bRubs: and it rubs
    FVector From=FVector::ZeroVector; FQuat FromTurn=FQuat::Identity;
    void Weave(FStrand& Strand,const island::pen::Line& Line);
    void Knit();                                                               // the finished lines, a few pieces for each picture, the nearest first
    void Slab(UProceduralMeshComponent* Mesh,const island::pen::Line& Line,int First,int Last,bool bFar);
    void Pipe(struct penshow::FSheet* Sheets,const island::pen::Line& Line,int First,int Last) const;       // the glass tunnel under water
    void Bore(struct penshow::FSheet* Sheets,const island::pen::Line& Line,int First,int Last) const;       // the inside of a tunnel, and its mouths
    void Stakes();
    void Bow(double Dt);                                                        // trees, posts and signs in the line: down, and up again when it is gone
    void Grow();                                                                 // whatever has just been put up jumps out of the ground
    void Quay(FStrand& Strand,const island::pen::Line& Line);                    // the planks beside the train
    void Sharpen(UProceduralMeshComponent* Mesh,uint32 Tone,uint32 Dark);
    void Trail(double Dt);
    void Earth(double Dt);
    void Hoist(int I,int J,bool bStill);
    void Resow(int I,int J);
    void Unrolled(double Dt);
    void Trains(double Dt);
    bool Twin(const island::pen::Line& Line);                                  // a lift has room beside it for the cable that comes back
    TMap<int32,TPair<int32,bool>> Twins;
    void Point(double Dt);
    UProceduralMeshComponent* Fresh();
    void Free(UProceduralMeshComponent* Mesh);
};
