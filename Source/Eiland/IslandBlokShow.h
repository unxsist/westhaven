#pragma once
// The island of blocks on the screen: its pieces, the crumbs, the two gates, the clouds, the lens behind him, his hands on the keys, the row with nine blocks and the wall with all of
// them, the sounds, and his own file on the disk. What everything does is in IslandBlokWereld.cpp and IslandBlokSpel.cpp. All of it hangs on this one component: the pilot only calls it.
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "IslandSim.h"
#include "IslandBlokOog.h"
#include "IslandBlokRitShow.h"
#include "IslandBlokShow.generated.h"

class AIslandPilot;
class APlayerController;
class UIslandBlokVel;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UProceduralMeshComponent;
class UStaticMeshComponent;
class UTexture2D;
struct FSketch;
struct FBlokWever;

UCLASS()
class UIslandBlokShow : public UActorComponent
{
    GENERATED_BODY()
public:
    void Ready(AIslandPilot* Owner);
    virtual void EndPlay(const EEndPlayReason::Type Why) override;
    bool Open() const;                                                         // the wall with all the blocks: the mouse is a hand now
    bool Op() const;                                                           // he walks among the blocks
    void Read(island::Control& C,APlayerController* PC,double Dt);             // his hands
    void Update(double Dt);
    bool Lens(bool bMay);                                                      // is the picture ours now
    bool Sprong();                                                             // he came through a gate: the picture jumps with him. Once
    void Kijk(double Dt,const FTransform& Before);                             // the picture behind him
    bool Verlaat();                                                            // it was ours, and is not any more. Once
    void Draw(FSketch& Sketch);                                                // the row
    double Ruimte() const { return Rij*84.; }                                  // so much room his row takes at the bottom: what else stands there goes above it
    void Wand(FSketch& Sketch);                                                // the wall
    void Kompas(const FSketch& Sketch,const TArray<FVector2D>& Desk,const TArray<FVector2D>& World,int Rings,int Spokes,double Night) const;      // the island on the round map, with what he built
    void OpKaart(const FSketch& Sketch,TFunctionRef<FVector2D(double,double)> On,double Left,double Right,double Night) const;                     // and on the big one
    bool Embleem(FSketch& Sketch,const FString& Name,double X,double Y,double Size,FLinearColor Tone) const;                                       // its own sign on the map: a block. False: it is another place
    int Greep(FVector& Heen) const { Heen=SlagAt; return Groef+Bouwde; }       // how many blocks he took or put, and where the last one was: his arm goes there
    void InZijnHand(const FVector& At,const FQuat& Turn);                      // his right hand, as it is in the end: the block he chose is in it
    const TCHAR* Woord() const;                                                // what E does here, or nullptr
    void Keep(bool bNow);                                                      // what he built, to the disk
    int Nog() const;                                                           // so many pieces are still to be drawn, for the tests
    FString Tel() const;                                                       // and what it costs
    // The robot of the films (IslandFilmTest.cpp): blokweg, blokzet, blokterug 1 or 0, blokvak n, blokkies kind, blokmuur, blokhoog pitch, blokdraai heading.
    bool FilmStep(const FString& Channel,double Value,double Second,island::Control& Input);
    void FilmDraw(island::Control& Input,double Dt);
    void Spat(const FVector& At,int Hoeveel,double Hard,double Maat,int Tegel,double Glim,double Licht=1.);       // crumbs of a block fly about
    UPROPERTY() TObjectPtr<UIslandBlokRitShow> Rit;                             // the block car and the block robot
    double DichtBij=9.;                                                        // how far the lens is from his head
private:
    UPROPERTY() TArray<TObjectPtr<UIslandBlokVel>> Stukken;                     // a skin for every 16 x 16 x 16
    UPROPERTY() TArray<TObjectPtr<UIslandBlokVel>> Vaste;                       // what never changes: under the island, the gate in his garden
    UPROPERTY() TObjectPtr<UIslandBlokVel> Spook;                               // where the block in his hand would come
    UPROPERTY() TObjectPtr<UIslandBlokVel> InHand;                              // and the block in his hand
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> Verf;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Kruimels;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Wolken;
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> Lijn;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Schijn;                // the shimmer in the gates
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> SchijnVerf;
    UPROPERTY() TObjectPtr<UTexture2D> Kaart;
    UPROPERTY() TObjectPtr<UTexture2D> Boven;                                   // the island from above
    AIslandPilot* Pawn=nullptr;
    TSharedPtr<FBlokWever> Wever;
    UIslandBlokVel* Nieuw(const FVector& At,bool bSchaduw=true);
    void Weef();
    void Hoor(double Dt);                                                      // what just happened: crumbs and sound
    void Kruim(double Dt);
    void Wijs(double Dt);
    void Lucht(double Dt);
    void Poorten(double Dt);
    double Achter=0.; bool bBoogTe=true;                                        // how long the arch in his garden still hides him, and whether it is drawn
    struct FKruim { FVector P=FVector::ZeroVector,V=FVector::ZeroVector; FRotator R=FRotator::ZeroRotator,W=FRotator::ZeroRotator; double Maat=0.,Oud=0.,Leeft=0.; };
    TArray<FKruim> Bits; int Volgend=0; bool bStil=true;
    struct FDoos { FVector At,Maat; }; TArray<FDoos> Dozen; double Drift=0.,WolkOud=9.;
    double PlaatOud=9.; bool bPlaat=true;                                      // the picture from above is behind, and since when it stands
    size_t Gehoord=0; int Deur=0; bool bGeteld=false;
    int SpookVan=-1,HandVan=-1; uint64 HandBeeld=0;
    // The picture.
    island::blok::Oog Oog; bool bOns=false,bKnip=false; double Meng=1.; FVector Van=FVector::ZeroVector; FQuat VanDraai=FQuat::Identity;
    // The keys.
    bool bGraaf=false,bZet=false,bVierkant=false; int Cursor=1; double Loop=0.,StokX=0.,StokY=0.,Kon[2]={-9.,-9.}; FVector SlagAt=FVector::ZeroVector; int Groef=0,Bouwde=0,Groep=12;
    double Rij=0.,Muur=0.,Schud=9.,Stapje=.5,Rust=0.; int Vak=-1;
    struct FRobot { bool weg=false,zet=false,terug=false,hoog=false,draai=false; double Hoog=0.,Draai=0.; }; FRobot Robot;
    // The disk.
    unsigned Bewaard=0; double Wacht=0.; FString Map; TSharedPtr<struct FBlokKluis,ESPMode::ThreadSafe> Kluis;
    double Kost=0.,Meest=0.; int32 Beelden=0;
};
