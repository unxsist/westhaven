#pragma once
// The block car and the block robot on the screen: the pieces of the robot, the blocks of the road that comes up before the wheels and melts away behind them, his two extra buttons, the
// sounds, the crumbs and the dust. What they do is in IslandBlokRit.cpp, how the robot stands in IslandBlokRobot.cpp, the models are Tools/wagens/acht.py. It hangs on UIslandBlokShow.
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IslandBlokRobot.h"
#include "IslandSim.h"
#include "IslandBlokRitShow.generated.h"

class AIslandPilot;
class APlayerController;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USceneComponent;

UCLASS()
class UIslandBlokRitShow : public UActorComponent
{
    GENERATED_BODY()
public:
    void Ready(AIslandPilot* Owner);
    void Read(island::Control& C,APlayerController* PC,double Dt);             // looking up and down; the button of his fists is MaatPress
    void Update(double Dt);
    static bool Van(const char* Id);                                           // is it one of the two
    // Where the eighteen pieces of this one are now. Root: which of all that stand and drive here. nullptr: it is not one of ours.
    const island::blok::robot::Plaats* Staat(const USceneComponent* Root,const char* Id,bool bMine,double Speed,double Dt,const island::wagen::Show* Told=nullptr);
    bool Hoofd(const USceneComponent* Root,const char* Id,bool bMine,FTransform& Uit) const;      // what sits in its head goes along with that: from there where it was drawn to where it is now
    bool Wakker(const char* Id,const FVector& Here) const;                     // it breathes and waves: it may not be left alone
    static UMaterialInterface* Lak(const char* Id);                            // its coat, with the little squares in it; also before this component is there. nullptr: that of all the others
    // The robot of the films: blokop -1 to 1 and blokdoe.
    bool FilmStep(const FString& C,double Value);
    void FilmDraw(island::Control& Input);
    int Wenk() const;                                                          // which of its buttons is told now, until he found it: 1 become a robot, 2 the road, 3 become a car, 4 dig, 5 pick up, 6 dance; 0: nothing
    int Getekend() const { return Zichtbaar; }                                 // so many blocks of the road, for the tests
private:
    UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Rijen;       // the blocks of the road, a drawer full at a time
    UPROPERTY() TObjectPtr<UMaterialInterface> Los;
    AIslandPilot* Pawn=nullptr;
    void Weg(double Dt);
    void Hoor(double Dt);
    struct FSteen { bool bIs=false; FVector P=FVector::ZeroVector; double Maat=0.; int Soort=-1; }; TArray<FSteen> Stond; int Zichtbaar=0;
    struct FAnder { double Gezien=0.,V=0.,Wacht=0.; bool bRobot=false; island::blok::robot::Stand S; island::blok::robot::Plaats D[island::blok::robot::Delen]; }; TMap<TObjectKey<USceneComponent>,FAnder> Anderen;
    size_t Gehoord=0; bool bGeteld=false; double Tegel=9.,Film=0.,Op=0.; bool bFilm=false,bFilmDoe=false; int Stappen=0;
};
