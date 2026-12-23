#pragma once
// The room where the map is made (IslandChartRoom.cpp). IslandChart.h paints; here is what the game has to do with it: hand the
// painter what stands in the world, let it work on other threads, and bring what is ready to the card, a little every picture.
// There are three kinds of paper: one sheet with the whole island, two scrolls that go round with him for the little map
// (half a metre and a metre a point: a piece that he leaves behind is painted over with the one that comes), and tiles for the
// big map, made for what he looks at. Every sheet has a second one that says what shines in the dark.
#include "CoreMinimal.h"
#include "Async/Future.h"
#include "Containers/Queue.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "IslandChart.h"
#include "UObject/GCObject.h"
#include <atomic>

class UTexture2D;
class UMaterialInstanceDynamic;
class UMaterialInterface;
struct FTexturePlatformData;

// What stands in the world, copied out of it on the game's own thread. Everything else is done with it on the side.
struct FChartHarvest
{
    struct FRow { std::string Mesh,Skin; FBox Box=FBox(ForceInit); FTransform At; TArray<FInstancedStaticMeshInstanceData> Each; bool bMany=false; };
    struct FCloth { std::string Skin; TArray<FVector3f> Points; TArray<int32> Corners; };
    TArray<FRow> Rows;
    TArray<FCloth> Cloths;
    std::vector<island::chart::Glow> Lamps;
    std::vector<island::Basin> Pools;
    std::vector<island::chart::Course> Roads,Ways;
    std::vector<island::chart::Corner> Corners;
    std::vector<std::vector<island::Waypoint>> Turns;
    std::vector<island::chart::Course> Runs;             // the sledge runs, the small trains and the cable car
    std::function<bool(double,double)> Paved;
};

// A sheet as the card has it: the picture, what shines, and the material that puts night, snow and waves over it.
struct FChartPaper { TObjectPtr<UTexture2D> Look,Lit; TObjectPtr<UMaterialInstanceDynamic> Skin; float Told[3]={-1.f,-1.f,-1.f}; };

void FindSeaFolk(const island::chart::Plan& Plan);            // who lives in the water of the map (IslandMapLife.cpp)

class FChartRoom : public FGCObject
{
public:
    // The whole island on one sheet.
    static constexpr int W=3328,H=2560;
    static constexpr double Cell=3.85;
    static FVector2D WholeUV(double X,double Y) { return {.5+(X-island::chart::MiddleX)/(W*Cell),.5+(Y-island::chart::MiddleY)/(H*Cell)}; }

    using FPaper=FChartPaper;

    FChartRoom();
    virtual ~FChartRoom() override;
    void Begin(TSharedRef<FChartHarvest> All);
    void Stop();                                              // waits until nobody is working any more
    bool Ready() const { return bool(Whole.Look); }
    bool Working() const { return bWorking; }
    void Step();                                              // once a picture: hands over what became ready
    void Weather(double Night,double Snow,double Wet);        // what it looks like outside, for every sheet that is drawn after this
    UMaterialInterface* Dress(FPaper& Paper);                 // nullptr: draw the picture by itself
    FPaper Whole;
    TObjectPtr<UTexture2D> Art;                               // the sea monster and its friends (ChartArt.inl)
    float Night() const { return Now[0]; }

    // The two scrolls. Reach: how far round the middle the little map looks now.
    static constexpr int Scrolls=2,Slots=8,Block=128;
    struct FScroll {
        double Cell=.5;
        FPaper Paper;
        FIntPoint Has[Slots*Slots]; uint8 State[Slots*Slots]{};       // 0 nothing, 1 being painted, 2 there
        double Span() const { return Cell*Block; }
        double Range() const { return Span()*(Slots*.5-1.); }         // the farthest it can look
        FVector2D UV(double X,double Y) const { return FVector2D(X,Y)/(Span()*Slots); }
        bool bGood=false;                                             // everything he can see now is on it
    } Rolls[Scrolls];
    void Follow(const FVector2D& Middle,const FVector2D& Speed,double Reach);

    // The tiles of the big map: all that lie in this part of the world, the coarse ones first. Metres: how much one point of the screen is.
    static constexpr int TileSide=512,Levels=3;
    static constexpr double Fine[Levels]={1.5,.75,.4};
    struct FTile { int Level=0; FIntPoint At; FPaper Paper; double Age=0.; uint64 Used=0; bool bThere=false; FBox2D Area=FBox2D(ForceInit); };
    TArray<FTile*> Look(const FBox2D& Part,double Metres,double Dt);

    TSharedPtr<island::chart::Plan> Plan;                     // when it is settled
    bool Settled() const { return bSettled; }
    int Painted=0; double Took[5]{};                          // for the log: gathering, settling, the whole sheet, one block; and the longest step on the game's own thread

    virtual void AddReferencedObjects(FReferenceCollector& Collector) override;
    virtual FString GetReferencerName() const override { return TEXT("FChartRoom"); }
private:
    struct FPatch { int Scroll=-1,Level=-1,Size=0; FIntPoint At; TArray<uint8> Look,Lit; };
    void Order(int Scroll,int Level,const FIntPoint& At,int Size,double Metres);
    void Lay(FPatch& Patch);
    UTexture2D* Sheet(FTexturePlatformData* Data,bool bLook,bool bRound) const;
    void Clothe(FPaper& Paper);
    TObjectPtr<UMaterialInterface> Base;
    float Now[3]={0.f,0.f,0.f};
    TFuture<void> Work;
    std::atomic<bool> bWorking{false},bSettled{false},bStop{false};
    std::atomic<int> Busy{0};
    FTexturePlatformData *NewLook=nullptr,*NewLit=nullptr;
    // The sheet of last time, half as fine: it lies on the table while the new one is being painted, so he never finds the map empty.
    FTexturePlatformData *OldLook=nullptr,*OldLit=nullptr;
    std::atomic<bool> bOld{false};
    void Recall(); void Remember(const TArray<uint8>& Look1,const TArray<uint8>& Lit1) const;
    FPaper Coming; int Stage=0;                               // the new one comes to the card in five pictures, not in one
    uint64 LastLook=0;
    TQueue<TUniquePtr<FPatch>,EQueueMode::Mpsc> Done;
    TMap<uint32,TUniquePtr<FTile>> Tiles;
    uint64 Count=0;
};
