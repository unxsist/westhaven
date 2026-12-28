#pragma once

// Two parts of the game may use the same short name (a class member of one, a local of the other): no reason to stop a build. Clang still tells about it in the tests.
#ifdef _MSC_VER
#pragma warning(disable: 4456 4457 4458 4459)
#endif

#include "CoreMinimal.h"
#include "Async/Future.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "ProceduralMeshComponent.h"
#include "IslandTraffic.h"
#include "IslandArtiest.h"
#include "IslandDierenView.h"
#include "IslandBurgers.h"
#include "IslandStory.h"
#include "IslandThuisRules.h"
#include "IslandSamenBoek.h"
#include "IslandEffects.h"
#include "IslandVuurwerk.h"
#include "IslandSporen.h"
#include "IslandPlek.h"
#include "IslandBruggenShow.h"
#include "IslandWerfShow.h"
#include "IslandRaketShow.h"
#include "IslandRuimteShow.h"
#include "IslandSounds.h"
#include "IslandVoice.h"
#include "IslandWreck.h"
#include "IslandRoadDeck.h"
#include "IslandRhythm.h"
#include "IslandView.h"
#include "IslandGuests.h"
#include "IslandDuo.h"
#include "IslandSeat.h"
#include "IslandHamletSpel.h"
#include "IslandLagune.h"
#include "IslandRegenboog.h"
#include "IslandKoepel.h"
#include "IslandHof.h"
#include "IslandKabel.h"
#include "IslandLines.h"
#include "IslandZuidShow.h"
#include "IslandDorpShow.h"
#include "IslandHandig.h"
#include "IslandWiel.h"
#include "IslandGame.generated.h"

class UCameraComponent;
class UProceduralMeshComponent;
class UStaticMeshComponent;
class UTexture2D;
struct FTexturePlatformData;
class UMaterialInstanceDynamic;
class UIslandSpeaker;
class UTextRenderComponent;
class UAnimationAsset;
class USkeletalMeshComponent;
class UInstancedStaticMeshComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
class USkyAtmosphereComponent;
class UVolumetricCloudComponent;
class UExponentialHeightFogComponent;
class UMaterialParameterCollection;
class USpotLightComponent;
class UPointLightComponent;
class FIslandBuilder;

UCLASS()
class AIslandGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AIslandGameMode();
};

// The sets of figures, in the order of Tools/Folk.py.
// How one of the people or beasts moves: {first row in the texture of its movements, frames, metres a second}.
struct FGait { int16 Row,Frames; float Speed; };
struct FCast { const TCHAR* Id; FGait Idle,Walk,Fast,Act; FGait Lie{},Dive{}; };      // the last two: lying down (a duck: swimming), and head under water
enum class EFigure : uint8 { Town,Kids,West,Travel,Seated,Crew,Guard,Station,Farmer,Angler,Cow,LyingCow,Sheep,LyingSheep,Horse,Dog,Duck,Hen,Washing };

UCLASS()
class AIslandPilot : public APawn
{
    GENERATED_BODY()
public:
    AIslandPilot();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Why) override;
    virtual void Tick(float DeltaSeconds) override;
    // What the engine keeps alive comes first: it can only find these near the start of the class.
    UPROPERTY() TObjectPtr<UCameraComponent> Camera;
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> Walker;
    UPROPERTY() TArray<TObjectPtr<UAnimationAsset>> Gaits;
    UPROPERTY() TObjectPtr<UIslandSpeaker> Speaker;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Hero;
    UPROPERTY() TArray<TObjectPtr<UObject>> Cupboard;         // everybody's heads and clothes (IslandReady.cpp)
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Lens;    // the glass he looks through
    UPROPERTY() TObjectPtr<UMaterialInterface> WingSkin;      // butterflies
    UPROPERTY() TObjectPtr<UMaterialInterface> Caustic;       // sunlight that dances on the bottom
    UPROPERTY() TObjectPtr<UTexture2D> PetBones;              // the bones of his dog, now and a moment ago (IslandPetShow.cpp)
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> RideGlass;                        // what a ride is made of while the lens has to look through it (IslandVeil.cpp)
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> Sheltered;                      // and the paint that it wore before
    UPROPERTY() TObjectPtr<UTexture2D> HeroBones;             // and his own (IslandAlive.cpp)
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> MateBones;     // and those of whoever plays along
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> VolkBones;     // of the people close to him (IslandVolkShow.inl)
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> FriendBones;   // and of his friends from the story
    UPROPERTY() TObjectPtr<UTexture2D> GullBones;             // the same for thirteen gulls (IslandGullShow.cpp)
    UPROPERTY() TObjectPtr<UTexture2D> DinoBones;             // and for the dinosaurs (IslandDinoShow.cpp)
    UPROPERTY() TObjectPtr<UTexture2D> DierenBones;           // and for the animals he rides on (IslandDierenShow.cpp)
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Mirrors;      // the dressing room (IslandAlive.cpp)
    UPROPERTY() TObjectPtr<class UPointLightComponent> MirrorLamp;
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> PetFaces;      // the six dogs, for the dressing room
    UPROPERTY() TObjectPtr<UTexture2D> HeldHondBones;         // the little cape of his dog (IslandHeldHond.cpp)
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> HeldFotos;     // his face in each of the three suits (IslandHeldKast.cpp)
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> GrowthSheets;  // the land as the plants see it, and where something went by (IslandGrowth.cpp)
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> GrowthSkins; // the ground and every plant that listens to those two
    UPROPERTY(Transient) TObjectPtr<UProceduralMeshComponent> Band;      // the rubber ring in which he goes down a river (IslandRivers.inl)
    UPROPERTY(Transient) TArray<TObjectPtr<UProceduralMeshComponent>> MateBands;      // and those of who plays along
    double BandTime=0.; void RingUp(double Dt);
    UPROPERTY() TArray<TObjectPtr<UObject>> VuurKeep;         // sheets and materials of the fireworks (IslandVuurwerk.cpp)
    UPROPERTY() TArray<TObjectPtr<UObject>> LightKeep;        // maps and materials of the weather that nothing else holds (IslandPuddles.cpp)
    UPROPERTY() TArray<TObjectPtr<UObject>> SeatKeep;         // what the inside of his ride is made of (IslandSeatShow.cpp)
    UPROPERTY() TObjectPtr<class UMaterialInterface> GuiseWhite;     // of the eyes of a crate
    UPROPERTY() TObjectPtr<class UIslandPenShow> PenShow;     // his magic pencil (IslandPotloodShow.cpp)
    UPROPERTY() TObjectPtr<class UIslandBlokShow> BlokShow;   // his island of blocks (IslandBlokShow.cpp)
    UPROPERTY() TObjectPtr<UProceduralMeshComponent> NoordTide;      // the water that comes and goes over the mud flats of the north (before Game: what comes behind it is out of reach of the header tool)
    island::Game Game;
    bool bPad = false;
    bool bHelp = false, bBrowse = false, bGarage = false;
    bool bMap = false, bDress = false, bFilm = false, bTitle = false, bSamen = false, bPapa = false;      // bSamen: the screen with his friends; bPapa: what is behind the gear
    bool InMenu() const { return bHelp || bBrowse || bGarage || bMap || bDress || bFilm || bTitle || bSamen || bPapa || bWie; }
    static constexpr int ChartW=3072, ChartH=2560;
    static constexpr double ChartScale=2.9;                   // metres per pixel
    int32 TripIndex=0;
    // The garage: every ride he may summon, in menu order, and the one on show.
    TArray<int32> Shelf;
    int32 ShelfIndex=0, ShelfPaint=0;
    double ShelfTime=0., ShelfSwap=0.;
    static constexpr int PaintCount=10;
    static int PaintAt(int Index);
    // The camera behind him: all of it is in IslandView.h, without the engine. These four are the same numbers under
    // the names the rest of the game knows: which way he looks, and how long a look of his own still counts.
    island::sight::Chase Chase;
    double &ViewYaw=Chase.yaw, &ViewPitch=Chase.pitch, &CameraWait=Chase.looks, &Zoom=Chase.zoom;
    bool bScripted=false;             // a film test holds the keys and the mouse
    virtual void CalcCamera(float DeltaTime,struct FMinimalViewInfo& OutResult) override;
    FVector ClipEye=FVector::ZeroVector; double ViewClip=.1;    // what is nearer than this (m) is looked through, from that place only
    // The mouse. In play it looks around, and with a button held his ride goes where he points.
    // In a menu it moves a pointer, and the dashboard tells what lies under it.
    enum class EAct : uint8 { None, Back, Go, Card, Step, Family, Paint, Resume, Places, Shop, Again, Weather, Clock, Quit, Music, Pace, Speech, Repeat,
                                MapPick, MapGo, MapWalk, MapJob, MapZoom, Dress, Tab, Wear, Tone, Letter, Rub, Ready, Arrows, Leave, Build, MapBunch, Winter, Story, MapPoke, Seat,
                                Samen, SamenGo, SamenCall, SamenOff, SamenRace, Sofa, Swap, SamenFun, SamenHand, SamenBook, SamenPlak, Pencil, Beeld, Taal, Toys, Draw, Wie, WieKaart, WieNieuw, WieDoe, WieWeg, WieTerug, Lucht, Papa, PapaRij, PapaDoe, Blok, ErbijKies, Cadeau };
    struct FZone { EAct Act=EAct::None; int32 Value=0; FBox2D Area=FBox2D(ForceInit); };
    TArray<FZone> Zones;              // what can be clicked in the last picture, the top one last
    FZone Target;                     // what he points at
    FVector2D Pointer=FVector2D(640.,300.), Desk=FVector2D(1280.,720.);
    double PointerAge=99., MouseStir=0., Walked=0.;
    int32 MousePace=1, SavedPace=1;   // calm, normal, quick
    std::string SavedDino;            // which dinosaur eggs are out, as it was saved last

    int SavedBears=0;                 // teddy bears from the fair, as they were saved last
    std::string SavedPet;             // his dog, as it was saved last
    bool bMouseGo=false, bMouseStop=false, bMoused=false;
    void FitScreen(bool bHad);
    void QuietKeys(bool bQuiet);      // Windows' own Shift shortcuts (IslandKeys.cpp)
    FVector WorldPoint(const island::Pose& P) const;
    FString Prompt() const;
    const TCHAR* NookWords(int Index) const;                  // what the button does where he stands, or nullptr
    // One instance of scenery that gives way when something drives into it. See IslandCrash.h.
    int Breakable(UInstancedStaticMeshComponent* Mesh,int32 Instance,island::Brittle Kind,int Wall=-1,int LampPost=-1,int With=-1);
private:
    friend class FIslandBuilder;
    friend class AIslandHUD;
    friend struct FStrideProxy;
    friend struct FStadionShow; friend struct FRegieShow;
    friend struct FSketch;
    friend struct FWeideShow; friend struct FKleedShow;
    friend class UIslandPenShow; friend class UIslandBlokShow; friend class UIslandBlokRitShow;
    friend struct FSamen;
    friend struct samenbrug;
    void BuildWorld();
    void DumpWorld() const;       // -IslandDump: everything that was placed, for Tests/Placed.cpp
    // What moves away from where it was built takes the wall with it that was made for it there (IslandSolidMoves.cpp).
    struct FMoving {
        struct FAlone { TWeakObjectPtr<UStaticMeshComponent> Body; FTransform Home; TArray<int32> Walls; TArray<FVector2D> High; bool bOff=false; };
        struct FRow { TWeakObjectPtr<UInstancedStaticMeshComponent> Row; int32 Instance=0; FVector Home; };
        TArray<FAlone> Alone; TArray<FRow> Rows;              // Rows: only in the tests, which report the ones that moved
        TSet<FString> Told; int32 At=0,RowAt=0;
    } Moving;
    void SolidMoves();

    // One assembled vehicle: any model in the table can be built into one.
    // ---- Places he can walk around in: his house and the cruise ship (IslandHome.cpp).
    struct FHome {
        const island::Inside* Plan=nullptr;
        TArray<UPrimitiveComponent*> Rooms;                   // only drawn when he is near
        struct FLeaf { USceneComponent* Body; FVector At,Middle; double Yaw,Width,Open; int Sort; double Side,High,Low; };
        TArray<FLeaf> Doors;
        struct FBulb { UPointLightComponent* Light; FVector At; float Power; double Reach,Lit; bool bRoof,bOn; };
        TArray<FBulb> Lamps;
        struct FTurn { USceneComponent* Body; int Sort; FVector Hub; double Angle,Radius; };   // 0 a carousel, 1 a wheel, 2 a gondola of it
        TArray<FTurn> Turning;
        struct FCar { USceneComponent* Body; FName Lift; double Low,Rest,Up,At; };             // the car of a lift
        TArray<FCar> Cars;
        double Turned[2]{};
        FBox2D Plot;
        bool bNear=true;
    };
    TArray<FHome> Homes;
    struct FHomeLife {
        TArray<UTextRenderComponent*> Names;                  // the boards with his name
        TArray<UStaticMeshComponent*> Trophies, Cups;
        UMaterialInstanceDynamic* Screen=nullptr;
        class USceneCaptureComponent2D* Lens=nullptr;          // the camera of Westhaven TV
        UTexture* Still=nullptr;
        FVector ScreenAt{0.,0.,-900.};
        double NextShot=0.;
        bool bDeep=false; FVector ScopeAt=FVector::ZeroVector; bool bScope=false; double NextLamps=0., Scope=0., Boing=0., LastBoing=-9., NextNote=0., NextHorn=0., Helm=0., Organ=0., ChannelAge=0.;
        double Anchor[2]{1.e9,1.e9};                          // where the carousel and the wheel stood when he got on
        int Channel=0, Last=-1, Shown=-1, Song=1, Note=-1, Captain=0, Ridden=-1, Skipper=-1;
        FString Name;
        TArray<TWeakObjectPtr<UStaticMeshComponent>> Kwallen;  // the jellyfish on the roof of the terminal, in the order of the plan (IslandKwalShow.cpp)
    } HomeLife;
    void AnimateHomes(double Dt);
    // ---- What reacts to him in the towns (IslandTown.cpp): spouts, a piano, trampolines, swings, car wash, shop bells. Not saved.
    struct FTown {
        struct FMill { UStaticMeshComponent* Sails=nullptr; double Yaw=0.,Turned=0.,Pace=20.; }; TArray<FMill> Mills;      // a component of this actor: held by the actor itself
        struct FCage { USceneComponent* Body=nullptr; FName Lift; FVector At; double Up=0.,Now=0.; }; TArray<FCage> Cages;         // glass lifts in the open
        struct FBell { USceneComponent* Pin=nullptr; double Yaw=0.,Late=0.; }; TArray<FBell> Bells; FVector Porch{0.,0.,-1.e6}; double Tolled=-99.,Toll=0.,Toot=0.; int Strokes=9;
        struct FHour { USceneComponent* Root=nullptr; double From=0.,To=0.; int Shown=-1; }; TArray<FHour> Hours; FVector Market{0.,0.,-1.e6};      // what lies on the stalls at this time of the day
        struct FDial { FVector At; double Yaw=0.; USceneComponent* Hand[2]{}; }; TArray<FDial> Dials;                 // the clocks of the church
        struct FSpout { FVector At; TArray<UStaticMeshComponent*> Jets; TArray<FVector> Feet; double Up=0.,Next=0.,Wet=0.,Reach=13.,Tall=1.; bool bSeen=false; };   // Reach: how near he wakes it
        struct FPiano { FVector At; double Yaw=0.; TArray<UStaticMeshComponent*> Lit; TArray<double> Till; int Last=-1; };
        struct FBounce { FVector At; double Boing=0.,Last=-9.; };
        struct FSwing { UStaticMeshComponent* Seat=nullptr; FVector At; double Yaw=0.,Angle=0.,Speed=0.; };
        struct FWash { FVector At,RollAt; double Yaw=0.; TArray<UStaticMeshComponent*> Brushes; TArray<FVector> Home; TArray<double> Side; UStaticMeshComponent* Roll=nullptr; double Spin=0.,Turn=0.,Foam=0.,Clean=0.; bool bIn=false; };
        struct FBand { FVector At; int Tune=0,Note=0; double Next=0.; bool bPlays=false; }; TArray<FBand> Bands;                    // somebody who plays in the street
        struct FGiant { UStaticMeshComponent* Mesh=nullptr; FVector At; double Yaw=0.,Next=0.,Nod=0.; bool bSaw=false; }; TArray<FGiant> Giants;      // a duck as big as a house
        struct FStair { TArray<FVector> Treads; FVector Mid; double Round=0.,Half=3.6,Next=0.; int Last=-1; }; TArray<FStair> Stairs;           // steps that sing
        struct FVane { USceneComponent* Pin=nullptr; FVector At; double Yaw=0.,Turned=0.,Pace=30.; }; TArray<FVane> Vanes; double Whirr=0.; struct FDen { FVector At; bool bIn=false; double Next=0.; }; TArray<FDen> Dens;      // pinwheels taller than he is
        struct FGlow { TArray<FVector> At; TArray<double> Till; TArray<UStaticMeshComponent*> Lit; FVector Mid; double Round=0.,Next=0.; }; TArray<FGlow> Glows;      // a street with lights that wake up under him
        struct FDoor { FVector At; double Yaw=0.; int Sells=0; double Next=0.; }; TArray<FDoor> Doors; double Rang=0.;
        struct FDuck { UStaticMeshComponent* Mesh=nullptr; FVector At; double Yaw=0.,Quack=0.; bool bBent=false; FVector2D Tip=FVector2D::ZeroVector,Rate=FVector2D::ZeroVector; }; TArray<FDuck> Ducks; TArray<FSpout> Spouts; TArray<FPiano> Pianos; TArray<FBounce> Bounces; TArray<FSwing> Swings; TArray<FWash> Washes;
        double Shine=0.;                                      // seconds that his ride still twinkles after the wash
    } Town;
    void AnimateTown(double Dt);
    // ---- The buildings with a face (IslandGevel.inl puts them down, IslandGevel.cpp moves them): doors, a window cleaner, the dinosaur of
    // the museum, the figures of the town hall. Not saved.
    struct FGevel {
        struct FLeaf { USceneComponent* Leaf[2]{}; FName House; FVector At; double Yaw=0.,Half=0.,Reach=6.,Open=0.,Goal=0.,Want=-1.,Top=0.; int Nth=0,Block=-1; bool bUp=false; }; TArray<FLeaf> Leaves;      // Want: somebody else decides how far it is open
        struct FCleaner { USceneComponent *Cradle=nullptr,*Arm=nullptr; FVector At; double Yaw=0.,Low=0.,High=0.,Now=0.,Way=1.,Rest=0.,Hail=0.,Next=0.; }; TArray<FCleaner> Cleaners;
        struct FRex { USceneComponent *Head=nullptr,*Jaw=nullptr; FVector At; double Yaw=0.,Turn=0.,Nod=0.,Open=0.,Said=-99.,Long=1.; int Word=0; }; TArray<FRex> Rexes;
        struct FChime { USceneComponent* Board=nullptr; FVector At,Stand; double Yaw=0.,Turned=0.,Since=-99.; int Note=99; }; TArray<FChime> Chimes;
        struct FPop { FVector At; FVector2D Out; double Since=-99.,Next=0.; }; TArray<FPop> Pops;
        struct FSchool { FVector At,Stand; double Since=-99.; int Stroke=99; }; TArray<FSchool> Schools;
        // Front doors he can ring at (IslandGevelBel.cpp): the leaves hang in one batch per kind, whoever lives there is one figure of each.
        struct FBell { FVector At=FVector::ZeroVector; double Yaw=0.,Wide=1.,High=2.2,Open=0.,Shut=-99.; class UInstancedStaticMeshComponent* Body=nullptr; int32 Index[2]={-1,-1}; FTransform Hung[2]; int Leaves=1,Count=0; uint32 Seed=0; bool bStood=false; }; TArray<FBell> Bells;
        struct FVisit { int Bell=-1,What=0,Leg=0; uint32 Luck=0; double T=0.,Next=0.,Z=0.,Mx=0.,My=0.; double Zs[16]{}; bool bSet=false,bMine=true; } Visits[3];
        struct FPersonDrawn { class UInstancedStaticMeshComponent* Body=nullptr; int Who=-1; FTransform Was; float Row=-1.f; } Persons[6];
        struct FBall { FVector At=FVector::ZeroVector,Go=FVector::ZeroVector; FQuat Turn=FQuat::Identity; double R=.2,Left=0.; int Door=0; } Ball[40];
        TMap<FName,UStaticMeshComponent*> Cast; UPointLightComponent* Lamps[3]{}; class UInstancedStaticMeshComponent* Balls=nullptr; bool BallsLive=false; int Last=-1;
        TArray<FVector> Others;                                // his friends in this world: doors and figures notice them as well
        TArray<FVector4> Told;                                 // he rang here (x, y, z of the door, and who came out): for his friends, notes/samen.md
        TMap<FName,FVector4> Roofs;                            // flat roofs by the name of their building: the middle and half the room there
        // Halls he can walk into (IslandGevelHal.cpp). Kind 0: a tower (a floor that plays, a machine with balls, a sofa that bounces), 2: the library, 3: the toy shop, 4: the church.
        struct FHall { FVector At=FVector::ZeroVector; double Yaw=0.,Wide=0.,Deep=3.5,High=4.,BoxX=0.,SofaX=0.,Next=0.,Sat=-99.,Boing=0.; int Kind=0,Key=0,Turns=0,Run=0; int Last[4]={-1,-1,-1,-1}; double Rang[8]={-99.,-99.,-99.,-99.,-99.,-99.,-99.,-99.}; double Look=0.,Hail=0.,Puff=0.; bool bIn=false; TArray<USceneComponent*> Parts; }; TArray<FHall> Halls;
        TArray<UStaticMeshComponent*> Tiles; TArray<double> TileTill;
        UPointLightComponent* Room[2]{};                       // the lamps of the hall he is at: the street's burn only after dark (Lanterns), and by day a hall was a dark hole
        int Lifts=0;
        // The radio as big as a block of flats plays and its loudspeakers jump; the steamer that ran ashore blows its horn. Both answer his own horn.
        struct FRadio { USceneComponent* Cone[2]{}; FVector At=FVector::ZeroVector,Stand=FVector::ZeroVector,Rest[2]; double Yaw=0.,Next=0.,Quiet=0.,Punch=0.; int Song=0,Step=-1; }; TArray<FRadio> Radios;
        struct FRobot { UStaticMeshComponent* Arm=nullptr; FVector At=FVector::ZeroVector,Stand=FVector::ZeroVector; double Yaw=0.,Up=0.,Beat=0.,Since=-99.; int Said=9; bool bThere=false; }; TArray<FRobot> Robots;      // the robot of flats: he waves
        struct FCake { FVector At=FVector::ZeroVector,Stand=FVector::ZeroVector; double Yaw=0.,Since=-99.; int Note=99; }; TArray<FCake> Cakes;      // the birthday cake: it plays and rains paper
        struct FLively { FVector At=FVector::ZeroVector; double Yaw=0.,Since=-99.,Next=0.; int What=0,Left=0,Zone[10]={-1,-1,-1,-1,-1,-1,-1,-1,-1,-1}; bool bThere=false; }; TArray<FLively> Lively;      // 0 the aquarium, 1 the cheese, 2 the toy blocks: a row of tones before its front
        struct FSteam { FVector At=FVector::ZeroVector,Stand=FVector::ZeroVector; double Since=-99.,Next=0.; int Turn=0,Toot=99; bool bWas=false; }; TArray<FSteam> Steams;
        // The paintings on the side walls (IslandFlank): the whale really blows, leaves fall where the giraffe eats. For who comes and stands before one, and for his horn.
        struct FPaint { FVector At,Stand; FVector2D Out; double Yaw=0.,Size=1.,Since=-99.,Next=0.; int What=0,Turn=-1; bool bWas=true; }; TArray<FPaint> Paints;
        double HornWas=0.;
    } Gevel;
    void AnimateGevel(double Dt);
    // What stands on the squares of the hamlets and answers him (IslandHamletSpel.h, IslandHamletShow.cpp).
    struct FHamlets {
        struct FToy { class UInstancedStaticMeshComponent* Body=nullptr; int32 Index=-1; FTransform Rest; double Tilt=0.,Open=0.; bool bMoved=false; }; TArray<FToy> Toys;
        island::hamlet::Playground Play; std::vector<island::hamlet::Event> Out; TArray<FVector> Was;
        UStaticMeshComponent* Melon=nullptr; FVector DropOn=FVector::ZeroVector; double Drop=-99.; bool bMelon=false,bSquashed=true;
        double Toss=0.,Trail=0.,NextGlint=0.; FVector2D Aside=FVector2D::ZeroVector; int Fests=0,Glint=0,GlintIn=-1; bool bPress=false;
    } Hamlets;
    void AnimateHamlets(double Dt);
    // The diving tower in the lagoon and its jury of pelicans (IslandLagune.h, IslandLaguneShow.cpp).
    struct FLagune { UStaticMeshComponent* Bird[3]{}; UStaticMeshComponent* Card[3][5]{}; double Turn[3]{}; bool bWet[3]{}; int Best=0; island::lagune::Jury Jury; std::vector<island::lagune::Event> Out; } Lagune;
    void AnimateLagune(double Dt);
    // The bell, the boats and the whale of Regenboogbaai (IslandRegenboog.h, IslandRegenboogShow.cpp).
    struct FRegenboog { UStaticMeshComponent* Bell=nullptr; UStaticMeshComponent* Tail=nullptr; UStaticMeshComponent* Back=nullptr; UStaticMeshComponent* Boats[8]{}; double Next=0.; island::regenboog::Whale Life; std::vector<island::regenboog::Event> Out; } Regenboog;
    void AnimateRegenboog(double Dt);
    // The domes, bells, sails and the cabin of Koepeldorp (IslandKoepel.h, IslandKoepelShow.cpp).
    struct FKoepel { UStaticMeshComponent* Domes[16]{}; UStaticMeshComponent* Bells[5]{}; UStaticMeshComponent* Sails[2]{}; UStaticMeshComponent* Boats[5]{}; UStaticMeshComponent* Cabin=nullptr; double Shown[16]{},Hit[5]{},At=0.,Was=0.,Wave=-1.,NextGlint=0.,NextBell=0.,NextClick=0.; int Beat=0,Run=5; bool bUnder=false; island::koepel::Choir Life; std::vector<island::koepel::Event> Out; } Koepel;
    void AnimateKoepel(double Dt);
    // The play gardens answer whoever comes down their slide (IslandHof.h, IslandHofShow.cpp).
    struct FHof { island::hof::Wonders Wonder; std::vector<island::hof::Reply> Said; double Beat=0.,NextBell=0.; int Bells=0; FVector BellAt=FVector::ZeroVector; } Hof;
    // The zip lines over both cities (IslandKabel.h; IslandKabel.inl hangs them up, IslandKabelShow.cpp lets them ride).
    struct FKabel { struct FGrip { UStaticMeshComponent* Body=nullptr; double S=0.,Wait=0.; int By=-1; bool bBear=false,bLate=false; }; struct FHead { UStaticMeshComponent* Body=nullptr; FVector At=FVector::ZeroVector; double Rest=0.,Yaw=0.,Pitch=0.,Nod=9.,Still=0.; bool bKissed=false; }; TArray<FHead> Heads; island::kabel::Flights Fly; std::vector<island::kabel::News> Said; TArray<FGrip> Grips; TArray<UStaticMeshComponent*> Bears; double Clack=0.,Swing=0.,NextTone=0.; int Tones=0,Tone=0; FVector ToneAt=FVector::ZeroVector; } Kabel;
    void AnimateKabel(double Dt,std::span<const island::hamlet::Hand> Hands);
    void AnimateHof(double Dt,std::span<const island::hamlet::Hand> Hands);
    // What hangs over the narrow streets, and the wash that flies away with him (IslandLines.h, IslandLineShow.cpp).
    struct FLines {
        struct FDrawn { class UInstancedStaticMeshComponent *Body=nullptr,*Rope=nullptr; int32 Index=-1,RopeIndex=-1; FTransform Rest; bool bMoved=false,bBare=false; }; TArray<FDrawn> Drawn;
        struct FBit { UStaticMeshComponent* Body=nullptr; FVector At=FVector::ZeroVector,Go=FVector::ZeroVector; double Left=0.,Phase=0.,Turn=0.; bool bLies=false; }; TArray<FBit> Bits;
        island::lines::Ropes Ropes; std::vector<island::lines::Event> Out; UStaticMeshComponent* Pants=nullptr; TArray<FVector> Friends; FVector Was=FVector::ZeroVector; double Wears=-99.; int Next=0;
    } Lines;
    void AnimateLines(double Dt);
    int HamletToy() const; const TCHAR* HamletWords() const; bool HamletKey(); void HamletHeard(const FVector& At,int Which);
    void AnimateBells(double Dt);
    void AnimateHalls(double Dt);
    bool GevelOpen(int Which,int What,bool bTell);
    void GevelRing(const FVector& At,int What);             // a friend rang at this door
    void GevelPerson(int Slot,int Who,int Do,double Frame,const FTransform* At);
    void UseNook(int Index);
    void BroadcastTV(double Dt,bool bWatched);
    void StartAtHome();

    // The wheels of one ride: where they hang at rest, how far each of them has rolled and how high it stands now.
    struct FWheelset {
        FVector Rest[6];
        double Rolled[6]{}, Up[6]{}, Steer=0.;
        FVector2D Was=FVector2D::ZeroVector;
        bool bKnown=false;
    };
    struct FRig {
        FWheelset Wheel;
        island::Sway Springs;                       // the body of an opponent in a race
        island::Pose Last{};
        USceneComponent* Root=nullptr;
        USceneComponent* Body=nullptr;
        USceneComponent* Axle[6]{};
        USceneComponent* Spin[2]{};
        int SpinAxis[2]{};
        TArray<UMaterialInstanceDynamic*> Coat;
        FName CoatParam;
        UMaterialInstanceDynamic* Tail=nullptr;
        bool bTailPower=false, bBraking=false;
        USceneComponent* Beacon[2]{};
        USceneComponent* Seat=nullptr;
        FVector Rest=FVector::ZeroVector;
        double Turn=0., Whirl=0.;
        int Model=-1, Paint=-1;
        // The flying car: wings with a fan in them, floats, and a light under each folded wheel.
        USceneComponent* Wing[2]{};
        USceneComponent* Fan[2]{};
        USceneComponent* Float[2]{};
        USceneComponent* Glow[4]{};
        FVector Hub[4];
        double Spread=0., Wet=0., Fly=0.;
        // The work machines: the parts of their arms (IslandWorkshop.h) and the links of their tracks.
        uint8 Kind=0; bool bPosed=false, bWorked=false;
        USceneComponent* Limb[22]{};
        UInstancedStaticMeshComponent* Chain[2]{};
        double Crawl[2]{}, CrawlYaw=0.; FVector2D CrawlAt=FVector2D::ZeroVector;
        // What makes a ride come alive (IslandPerks.cpp): doors that open, a toy on the roof, the fork and the lean of a motorbike,
        // the haze of a propeller. What is only there now and then is hidden in the game, so that showing the whole ride leaves it alone.
        UStaticMeshComponent* Deer[5]{};                                    // before the sleigh of the Kerstman
        UStaticMeshComponent *Shut[2]{}, *Ajar[2]{}, *Haze[2]{}, *Smear[4]{};
        USceneComponent *Door[2]{}, *Toy=nullptr, *Fork=nullptr, *Helm=nullptr;      // Helm: a steering wheel that turns
        double DoorAge=9., Lean=0., Sunk=0., Heading=0.; int DoorSide=0, DoorWay=1; bool bAjar=false;
        // The rides of round six (IslandWagensRig.inl, IslandWagensShow.cpp).
        struct FWagen {
            const island::wagen::Row* Row=nullptr;                      // nullptr: not one of those
            const island::Model* Type=nullptr;
            USceneComponent* Tilt=nullptr;
            struct FBit { USceneComponent* At; const island::wagen::Piece* What; FVector Home; double Spun,Turn,Shift; int Car; double Size=-1.; };
            TArray<FBit> Bits; TArray<USceneComponent*> Train; TArray<UStaticMeshComponent*> Cloth;
            double Stand=0., Squash=0., Squeeze=0., Fall=0., Flap=0., Roll=0., Steer=0., Lit=0., Fold=0., Push=0.; int Cars=-1, Told=-1, Pressed=-1, Laid=0; float Said[8]{}; bool bStill=false; FVector Was=FVector::ZeroVector;
        } Wagen;
    };
    static int ShelfGroup(const island::Model& Type) { return Type.wagen?1:!FCStringAnsi::Strcmp(Type.look,"Mod") || !FCStringAnsi::Strcmp(Type.look,"Kit")?0:2; }
    void ShowWagens(double Dt);                                         // IslandWagensShow.cpp
    void PoseWagen(FRig& R,const island::wagen::Does& Does,double Dt,const island::wagen::Show* Told=nullptr);   // every piece of one ride
    void WagenAbroad(FRig& R,double Speed,double Turn,double Dt,double Act=-1.,const island::wagen::Show* Told=nullptr);  // the ride of somebody else (a friend, one in the hall): from what one sees of it
    void StretchWagen(FRig& R);                                         // the bellows of the long bus
    void SettleWagen(FRig& R,const island::wagen::Show::Tilted& T,double Stand);  // how it leans, rears and turns over
    void WagenHall(FRig& R,double Speed,double Since,double Dt);          // on the turntable of the garage: it shows what it can do
    bool WagenVoice(const island::Model& Type,double Speed,double Gas,double Revs,double Gain,double Tone=1.);   // its motor, or what it has instead
    void WagenTricks(double Dt);                                        // foam, feathers, smoke: what the button of the horn shows
    bool WagenHorn(const island::Model& Type);
    struct FWagenFx { int Ride=-1,Model=-1,Count=0,Colour=-1,Notes=0; double Owed=0.,Next=0.,Landed=0.,Puff=0.,Pairs=0.,Trail=0.; } WagenFx;
    void WagenStage(FRig& Rig,int Model1,const island::wagen::Row& Row1,const island::wagen::Show& Show,const island::Pose& P,FWagenFx& Mine,double Gas,bool bFlies,bool bSwims,double Loud,double Dt);   // of his own ride or of a friend's
    // A friend on another island (or on the sofa): his ride does here what it does there. IslandWagensSamen.h says what goes over the line.
    void WagenFriend(FRig& Rig,int Who,int Model1,const island::Pose& At,double Turn,double Gas,bool bFlies,bool bSwims,double Far,double Dt);
    void WagenTell();
    FWagenFx WagenFriends[8];
    // ---- His own seat: the picture from inside, and what he sees there (IslandSeat.h, IslandSeatShow.cpp).
    island::seat::Seat OwnSeat;
    island::seat::Eyes OwnEyes;                                   // and the same on his own feet
    island::seat::Perch OwnPerch;                                 // and on whatever carries him: a coaster, a dinosaur, an animal, a raft
    // For everybody who carries him: call it every picture right after your own camera has made its picture. Kind 0: rails, ropes, water;
    // 1: something that lives. The button (Q) works there by itself then.
    void PerchCamera(const island::seat::Carrier& On,int Sort,double Dt);
    // The inside of the rocket and of the capsule (IslandCapsule.cpp).
    struct FCapsuleShow {
        int State=0, Waits=0; bool bInside=false, bFloats=false;       // 0 nothing, 1 on its way, 2 there, 3 not in this build
        TArray<TWeakObjectPtr<USceneComponent>> Made; TWeakObjectPtr<USceneComponent> Root, Knot; TWeakObjectPtr<UStaticMeshComponent> Hands, Screen;
        TWeakObjectPtr<class UPointLightComponent> Top, Fire;
        FVector Hangs=FVector(0.,0.,-1.), Rate=FVector::ZeroVector; double Clock=0., Spin=0.;
    } CapsuleShow;
    void CapsuleInside(double Dt);
    void CapsuleHide(bool bHide);
    void CapsuleClear();
    int MateTest=0;                                               // only in the tests: he sits beside whoever drives his ride
    int PerchSort=-1; bool bPerched=false; double PerchHandX=0., PerchHandY=0.;
    bool HeadOff() const;                                         // the lens is in his own head: nobody sees that
    struct FSeatShow {
        int Slot=-1, Model=-1, Waits=0; bool bBuilt=false, bShown=false;
        FString Id;                                               // of the body
        TWeakObjectPtr<UStaticMeshComponent> Shell, Pane, In, Helm, Dials, Pillow;       // the first two are what it wears from outside
        TWeakObjectPtr<USceneComponent> Frame, Hub, Nail, Arm[2];
        TWeakObjectPtr<UMaterialInstanceDynamic> Wet;
        TWeakObjectPtr<class UPointLightComponent> Lamp;
        TArray<TWeakObjectPtr<UStaticMeshComponent>> Hid;
        TArray<TWeakObjectPtr<UMaterialInterface>> Glass;
        FQuat ArmRest[2]{FQuat::Identity,FQuat::Identity};
        FVector2D Pivot[2]{FVector2D::ZeroVector,FVector2D::ZeroVector}, Stick=FVector2D::ZeroVector, Swing=FVector2D::ZeroVector, SwingRate=FVector2D::ZeroVector;
        double Blade=0., Wipe=0., Rest=.6, Wiping=0., Clock=0., Awake=0., Needle[2]{}, Horn=0., Press=0., Big=0., Pressed=99., Squeak=0., Heap=0., Puff=-1.;
        float Blinks=0.f;
        int Winks=0, Radio=-1; bool bMoves=true;                  // the wipers
        struct { TWeakObjectPtr<UStaticMeshComponent> Glass; double Since=9.; } Mirror[3];
        bool bFace=false;                                         // his own face can be seen in one of them
        bool bHead=false, bTold=false;                            // the lens is where his head is; the log has already said that it was in the picture
    } SeatShow;
    // The mirrors (IslandSpiegel.cpp): a small picture of what is behind him, a few times a second and only while he can see the glass.
    void MirrorBuild(USceneComponent* Frame,USceneComponent* Root);
    void MirrorShow(double Dt);
    TWeakObjectPtr<class USceneCaptureComponent2D> MirrorEye[3];
    double MirrorCost=0.; int MirrorShots=0;                      // for the log
    // What there is to know about the ride he looks out of: his own, or that of a friend with whom he rides along.
    struct FSeatRide {
        int Slot=-1, Model=0; island::Kind Sort=island::Kind::Car;
        USceneComponent *Root=nullptr, *Body=nullptr;
        double Lifted=0., Wheel=0., Steer=0., Speed=0., Haste=0., Revs=0., Go=0., Bank=0., Pitch=0., Boost=0.; FVector At=FVector::ZeroVector; bool bSiren=false;
    };
    FSeatRide SeatNow() const;
    // For playing together (IslandSamen): before the ride of a friend is drawn in which he himself sits. Once a picture, for as long as
    // that lasts; it makes `Ride` a little calmer while he looks out of it.
    struct FSeatTold { int Host=0, Place=1; FVector Speed=FVector::ZeroVector; double Steer=0., Gas=0., Revs=.4; bool bAloft=false, bSiren=false, bHorn=false; };
    void SeatAboard(const FRig& Rig,int Model,island::Kind Sort,FTransform& Ride,const FSeatTold& Told,double Dt);
    // Whoever else sits in the ride that he looks out of (0 at the wheel, 1 and on the guests): as big as he himself is there, so that they look
    // each other in the eyes. Where: as for Stand. False: nothing changed.
    bool SeatOther(int Which,FTransform& Where);
    // Which way he looks, against his ride or his own body, in radians: for his head as the others see it.
    void SeatLook(double& Yaw,double& Pitch) const;
    struct { bool bNow=false; FSeatTold Told; TWeakObjectPtr<USceneComponent> Root, Body; double Lifted=0., Wheel=0., Taken=9., Held=-1.; } SeatMate;
    // The one who rides along has something to do, and he himself too (IslandMaat.h, IslandMaatShow.cpp).
    // For playing together: `MaatAsk` is what he asks for, to be told in every picture (as a guest, and with `Work` also from his own ride);
    // MaatHeard for every guest who sits with him; MaatWater for everybody else who has `Work` down in a ride with a cannon.
    island::Helper::Ask MaatAsk;
    void MaatHeard(int Who,const island::Helper::Ask& Ask) { Game.helper.Hear(Who,Ask); }
    void MaatWater(int Who,int Model,const FTransform& Ride,const FVector& Speed,double Yaw,double Pitch);
    void MaatPress(island::Control& C,bool bHeld,double Dt);
    void MaatShow(double Dt);
    struct {
        bool bWorks=false; int On=-1; FVector Goal=FVector::ZeroVector;
        TWeakObjectPtr<USceneComponent> Foot, Barrel; TArray<TWeakObjectPtr<UStaticMeshComponent>> Parts;
        double Yaw=0., Lift=0., Awake=0., Loud=0., Soaked=0., Swing=0.; FVector2D Shown=FVector2D::ZeroVector;
    } MaatShown;
    bool SeatToggle();
    bool SeatKey(bool bPressed,bool bHeld,double Dt);             // two in one ride: only a short press is mine, a long one asks for the wheel (samen)
    FString SeatText() const;
    void ReadSeat(const FString& Text);
    void SeatStep(double Dt,double Pivot,FVector& At,FRotator& Turn);
    UStaticMeshComponent* SeatPiece(USceneComponent* To,UStaticMesh* Shape,const FTransform& At);
    void SeatClear();
    void SeatOutside();
    void SeatFetch();
    void SeatBuild();
    void SeatDress(double Dt);
    double SeatWheel() const;
    bool Covered() const;
    void SeatHorn();
    void SeatBang(double Power);
    island::sight::Lens SeatView(const island::sight::Lens& Outside);
    bool HelmOf(FTransform& Hub,double& Radius) const;
    bool SeatHands(FVector (&At)[2],FVector (&Into)[2],FVector (&Thumb)[2]) const;
    bool SeatHero(FTransform& Place,bool& bWheel,bool& bStands,bool bOpen);
    void DriverSize(FVector& Eyes,FVector& Shoulder,double& Reach) const;         // of him who sits at the wheel, in his own space (IslandAlive.cpp)
    bool SeatDog(double& X,double& Y,double& Z,double& Yaw) const;

    // The sand yards, the bins and the field (IslandWorkshop.cpp).
    struct FWorkshop {
        struct FSite {
            UProceduralMeshComponent* Sand=nullptr;
            TArray<FVector> P,N; TArray<FLinearColor> C; TArray<FVector2D> UV,Country; TArray<int32> I; TArray<float> Base;
            int Stamp=-1; double Wait=0., Tilt=0.; bool bPool=false;
            USceneComponent *Pool=nullptr, *Stakes=nullptr; UStaticMeshComponent *Water=nullptr, *Ring=nullptr;
            FRig Lorries[2];
        } Sites[2];
        TArray<UStaticMeshComponent*> Cargo,Bins,Caps,Bags,Bales;
        UStaticMeshComponent *Cart=nullptr, *CartWheels[2]{};
        TArray<FTransform> Homes; FTransform Grip; int Held=-1, Wobbled=-1;
        UInstancedStaticMeshComponent *Furrows=nullptr, *Straw=nullptr; TArray<uint8> Soil; int SoilStamp=0;
        double Crunch=0., Motor=0., Rain=0., JobAge=99.; int Beat=-1; FName Line;
        struct FAsker { FVector Head; int Sign=0; }; TArray<FAsker> Askers;      // who can use a hand, and the picture over his head
        bool bFull=false;
        double Gulls=0., Landed=0.; FVector Gull=FVector::ZeroVector;
        FString Saved;
    } Workshop;
    static constexpr int ShoeCount=46;
    static FTransform ShoePlace(double Part);
    void PoseMachine(FRig& Rig,int Slot,double Dt);
    void UpdateWork(double Dt);
    void WorkEffects(double Dt);
    void WorkHum();

    // ---- The story (IslandTale.cpp): friends, quests, races, the way there and what it looks like.
    TUniquePtr<island::Atlas> Atlas;
    island::Guide Scout;
    island::Contest Contest;
    island::Saga Saga;
    bool bStory=false;                       // off in the tests of everything older
    USceneComponent* StartLamps[5]{};
    USceneComponent* GoLamps[5]{};
    TArray<UProceduralMeshComponent*> Waters;
    struct FTale {
        // The way there: arrows over the road, a pillar of light over the goal, and an arrow over his head.
        UProceduralMeshComponent* Way=nullptr;
        UMaterialInstanceDynamic* WaySkin=nullptr;
        UStaticMeshComponent* Pointer=nullptr;
        USceneComponent* Pillar=nullptr;
        UMaterialInstanceDynamic* PillarSkin=nullptr;
        double Turn=0., Seen=0., Pillars=0., Open=1.;
        // Things a goal asks for.
        TArray<UStaticMeshComponent*> Gates,Coins,Chests,Parts,Ducks;
        UStaticMeshComponent* Pizza=nullptr;
        UStaticMeshComponent* StarPiece=nullptr;         // the glittering piece on the mountain
        UStaticMeshComponent* Crown[6]{};                // the Golden Star on the lighthouse, piece by piece
        UStaticMeshComponent* Signs[int(island::Who::Count)]{};    // an exclamation mark over whoever has something for him
        TArray<USceneComponent*> Circles;                // glowing rings on the ground where a job begins
        TArray<int32> CircleJob;
        UMaterialInstanceDynamic* CircleSkin=nullptr;
        double Dwell=0.; int Dwelling=-1;                // how long he has stood in one
        // Who is speaking, and what is on the screen.
        island::Who Speaker=island::Who::None;
        FString Words; FName Line;
        double WordsTime=0., WordsLife=0.;
        struct FBanner { int Kind=0; FString Title,Under; int Value=0; double Age=0., Life=4.; };
        TArray<FBanner> Banners;                         // one after the other
        double CardAge=99., GotAge=99., EarnAge=99., LevelAge=99.; int Earned=0;
        double Shown=0.;                                 // the bar of his level runs after the points
        double Talk=0., TalkSide=1.; FVector TalkAt=FVector::ZeroVector;   // the camera turns to who speaks
        bool bPin=false; FVector Pin=FVector::ZeroVector; FString PinName;    // where he wants to go himself
        int Cheered=0; double Confetti=0.;
        FString Saved;
        double SaveAge=0.;
        FVector Flip=FVector::ZeroVector; double FlipYaw=0., FlipLeap=0.;
    } Lore;
    void BeginTale();
    void StepTale(double Dt);
    void ReadNews();
    void AnimateTale(double Dt);
    void DrawWay(double Dt);
    double WayHeading() const;      // where the arrows go from here, for the card and the big arrow alike
    void ShowGoal(double Dt);
    void SpeakUp(island::Who Who,const FString& Words,const FString& Key);
    void Banner(int Kind,const FString& Title,const FString& Under,int Value=0,double Life=4.);
    bool LedTo(FVector& At,double& Reach) const;        // where he is led now
    double NextShout=0.;
    // The races.
    struct FRaceLook { FRig Rigs[island::Contest::Rivals]; int Models[island::Contest::Rivals]{}; double Roll[island::Contest::Rivals]{}; double LastBump=-9.; int Lamps=-1; bool bGreen=false; double Shout=-9.; FString Cry;
        int Tints[island::Contest::Rivals]{};
        std::vector<island::Racer> Practice;             // the cars that train when there is no race
        bool bTrain=false, bRikkie=true; double Tease=-99., Flyby=-9., Loud=0., Tone=1.;
    } Field;
    void AnimateRace(double Dt);
    // The first evening: how the Golden Star broke.
    struct FFilm { int Shot=-1; double Time=0., Hour=10.; bool bSkip=false; int Sky=0; double Hold=0.; } Cinema;
    void BeginFilm();
    void PlayFilm(double Dt,bool bSkip);
    // The map (IslandMap.cpp). Everything on it: places, friends, jobs, and his own red pin.
    struct FPlace { FString Name; double X=0., Y=0.; island::Sort Sort=island::Sort::Home; int Trip=-1, Job=-1, Seen=-1, Rank=0; double Yaw=9.; island::Who Who=island::Who::None; };      // Seen: Spot::mark
    struct FMap {
        FVector2D Middle=FVector2D::ZeroVector, Aim=FVector2D::ZeroVector;    // the world under the middle of the screen
        double Zoom=1., ZoomAim=1., Open=0.;
        TArray<FPlace> Places;
        int Pick=-1;                          // the place he looks at: an index, -1 nothing, -2 his own pin
        FVector2D Pin=FVector2D::ZeroVector;
        double PickAge=9.;
        int Fan=-1; double Spread=0.;         // the heap of places that lies open like a fan, and how far
        bool bDrag=false, bStick=false; double Moved=0.;
        int Guest=-1, Caught=-1;              // the train, ship or plane the map goes along with, and the one he wants to go to (IslandMapLife.cpp)
        island::Curtain Veil;                 // dark while a new place is being set up (IslandReady.cpp)
        double Metres() const { return 11.6/Zoom; }                           // in one step of the desk
        FVector2D On(double X,double Y,const FVector2D& Desk) const { return Desk*.5+(FVector2D(X,Y)-Middle)/Metres(); }
        FVector2D Under(const FVector2D& At,const FVector2D& Desk) const { return Middle+(At-Desk*.5)*Metres(); }
    } Globe;
    TSharedPtr<class FChartRoom> MapRoom;     // where the map is painted (IslandChartRoom.h)
    void PaintChart();
    void FinishChart();
    void StopChart();
    void MakeStamps();                    // IslandStamps.cpp: -IslandStempel photographs every model from above for the painter
    void OpenMap();
    void PickPlace(int Index,bool bGlide);
    void MapGoesOn(const island::Control& Input,double Dt);      // the world, while he looks at the map (IslandMapLife.cpp)
    void BrowseMap(double Dt,FVector2D Pan,double Zooming,bool bGo,bool bLead,bool bBack,bool bClick,bool bHeld,FVector2D Drag,FVector2D Step);
    void JumpTo(const FPlace& To);
    void Arrive();                        // he stands somewhere else: dark for a moment, and the camera behind him
    void CatchGuest(int Which);
    void LeadTo(const FPlace& To);
    // The wardrobe (IslandDress.cpp): what he looks like and what he is called.
    struct FWardrobe {
        int Tab=0, Row=0, Key=0;              // face, clothes, hat, name, dog; the row he is in; the letter he is on
        int Pak=0, Kast=0;                    // the suit he tries on, and which of the twelve pictures that is
        bool bFirst=false, bStick=false;
        double Turn=0., Time=0., Swap=9., Cheer=9., Denied=9.;
        island::Look Was;
        FString Name;
        FTransform Stand=FTransform::Identity;    // where he poses
    } Wardrobe;
    enum class EDye : uint8 { Skin, Hair, Top, Lower, Shoes, Hat, Collar };
    static int DyeCount(EDye List);
    static uint32 Dye(EDye List,int Index);
    static constexpr int LetterCount=30;      // the alphabet, a space, a dash, rub out and ready
    static FString LetterAt(int Index);
    // The rows under a tab: which number of his looks they change, and how many choices there are.
    struct FRow { int* Value=nullptr; int Count=0; bool bColour=false; EDye Dye=EDye::Skin; int Sort=-1; };
    TArray<FRow> WardrobeRows();
    void HeroGrows(double Dt);                             // boy or father: he gets there with a little spring
    void OpenWardrobe(bool bFirst);
    void CloseWardrobe();
    void BrowseWardrobe(double Dt,class APlayerController* PC,FVector2D Step,bool bGo,bool bBack,int TabStep,double Spin,bool bClick);
    void PoseWardrobe(double Dt);
    void PressLetter(int Index);
    // The sea (IslandSea.cpp).
    struct FSea {
        bool bUnder=false, bPuff=false; double Under=0., Wet=0., Bubble=0., Stroke=0., Breath=0., Deep=0.;
        UStaticMeshComponent* Roof=nullptr;
        TArray<UPrimitiveComponent*> Above;        // spray and rainbow of the waterfall: a diver would see them through the surface, as white sheets
        static constexpr int Kinds=8, Side=15;
        UInstancedStaticMeshComponent* Bed[Kinds]{};
        FIntPoint At[Side*Side]; bool bBed=false, bReady=false;
        // The water that moves: a sheet round him whose points stand still in the world while the waves go through them.
        // The still sheets of the far sea go down under it there. `Depth` and `Shore` belong to every corner of those.
        UProceduralMeshComponent* Moving=nullptr;
        struct FStill { UProceduralMeshComponent* Sheet=nullptr; TArray<FVector> P; TArray<FVector2D> Grid; FBox2D Box; double Cell=0.; };
        TArray<FStill> Still;
        TArray<float> Depth,Shore; int Across=0,Down=0;
        TArray<FVector> P,N; TArray<float> Lace; TArray<FVector2D> UV,Know; TArray<FProcMeshTangent> Lean; TArray<int32> Faces;
        FVector2D Middle=FVector2D(1.e9,0.), Low=FVector2D(1.e9,0.), Was=FVector2D(1.e9,0.); double Rise=0., Clock=0.; bool bMoving=false;
        struct FTrail { USceneComponent* Foam; double X,Y,Yaw,Along,Aside; }; TArray<FTrail> Trails;
        double WakeX=0.,WakeY=0.,WakeYaw=0.,WakeSize=0.,WakeGone=9.;
    } Ocean;
    void UpdateSea(double Dt);
    void UpdateSwell(const FVector& Eye);
    double LaceTop(double X,double Y) const;         // where foam lies on the sheet: over the hollow round a hull, not in the boat
    // The foam behind a boat, laid over the waves once they have moved. Along and Aside stretch it.
    void DrapeFoam();
    static constexpr int FoamLong=40,FoamWide=22;
    void LayFoam(USceneComponent* Foam,double X,double Y,double Yaw,double Along,double Aside);
    double WaterTop(const FVector& At) const { return Game.Surf(At.X,At.Y).z; }      // in metres, as drawn near him
    // The small life in the air (IslandAir.cpp).
    struct FAir {
        USceneComponent* Ship[2]{}; UTextRenderComponent* Words[2]{}; std::string Name="?";
        UProceduralMeshComponent* Wings=nullptr; TArray<FVector> Homes; bool bWings=false;
        struct FFlyer { UInstancedStaticMeshComponent* Part=nullptr; TArray<FTransform> Now,Was; } Flyers[9]; bool bFlyers=false;      // four real kinds, left and right wing, and the bodies (natuur-noord)
        island::Squares Trees; bool bTrees=false; TArray<int32> Tops;
        double Leaf=0., Whirl=0., Fluff=0., Flake=0., Dust=0., Kicked=-9., Hummed=-9.; bool bAloft=false;
        // Somebody in the street who says hello: who, what, and how long the balloon stays.
        struct FChat { int Who=-1; FString Words; double Age=0., Life=0.; bool bHappy=false; } Chat;
        double NextChat=6.; TArray<int> Met; int Said=0;
    } SmallLife;
    void UpdateAir(double Dt);
    void ChatStreet(double Dt);
    void PlantBed(const FVector& Eye);

    island::Control ReadInput(double Dt);
    void UpdateWorld(double Dt);
    void Photograph();
    USceneComponent* Sweep=nullptr;
    void UpdateSound();
    void ChaseCamera(double Dt);
    void Handover();
    // What the lens would cut open disappears as a whole, and so does a crown of leaves between him and the lens (IslandVeil.cpp).
    struct FShroud {
        struct FPart { UInstancedStaticMeshComponent* Row=nullptr; int32 Index=0, Slot=-1; FTransform Home; bool bGone=false; };
        struct FThing { TArray<FPart,TInlineAllocator<2>> Parts; FVector Middle=FVector::ZeroVector, Half=FVector::ZeroVector; FQuat Turn=FQuat::Identity; double Reach=0.; bool bRound=false, bBefore=false, bGone=false; };
        struct FGone { int32 Id=0; double Wait=0.; };
        struct FShade { UInstancedStaticMeshComponent* Row=nullptr; TArray<int32> Free; };         // only their shadows
        struct FBody { TArray<UStaticMeshComponent*> Parts; TArray<TArray<UMaterialInterface*>> Wore; TArray<bool> Coarse; FVector Middle=FVector::ZeroVector, Half=FVector::ZeroVector; island::sight::Hiding Rule; int Frame=0; double Within=0., Tall=0.; bool bAway=false, bKnown=false, bHidden=false; };     // bHidden: it is of glass
        TArray<FThing> Things; TMap<uint32,TArray<int32>> Cells; TArray<FGone> Gone;
        TMap<UInstancedStaticMeshComponent*,FShade> Shades; TMap<USceneComponent*,FBody> Bodies;
        // And what moves about by itself: his toys and what he built (by their place in Game.props and in Game.toybox.pieces), and what stands in the yards.
        struct FLoose { double Wait=0.; int32 Slot=-1; bool bGone=false; };
        TArray<FLoose> Toys,Pieces; TArray<USceneComponent*> Kits;
        FVector Eye=FVector::ZeroVector, Him=FVector::ZeroVector; bool bOwn=false;                  // of the last picture
        int Frame=0; bool bReady=false;
    } Shroud;
    FShroud::FShade& VeilShade(UInstancedStaticMeshComponent* Row);
    void VeilOne(UInstancedStaticMeshComponent* Row,int32 Index,int32& Slot,const FTransform& Now,bool bHide);
    void Glaze(FShroud::FBody& Body,bool bGlass);
    void VeilPieces();                                      // he built something, or took it away: everything back, the next picture looks again
    bool InLens(const FVector& Foot,double High,double Round,double Slack) const;       // somebody stands so close that he fills the picture
    double VeilAspect=1.7778;
    void WeaveVeil();
    void VeilThing(int32 Id,bool bHide);
    void DrawVeil(double Dt,bool bOwn);
    void StoryCamera(double Dt,bool Cut);
    double Plunge=0.;                        // the camera on its way under water, 0 to 1
    void TrackTyres(double Dt);
    void PreviewTrip();
    void AnimateIsland(double Dt);
    void BindTraffic(const island::Pose& Listener);
    void AnimateEffects(double Dt);
    FIslandEffects Effects;
    // Fireworks (IslandVuurwerk.cpp): shows with a beginning and an end, the rack on his beach, and whatever Heavens.Shells is given.
    FVuurwerk Vuur;
    void InitVuurwerk();
    void AnimateVuurwerk(double Dt,double Dark);
    void ProgrammeVuurwerk(double Dt,double T,double Dark);
    void TakeShells(double T);
    void LightShell(const island::vuur::Shell& S,double T,bool bAll=false);
    void SendUp(const FVector& From,const FVector& Top,island::vuur::Shell S,double Born,double Climb,bool bHis);
    void StartShow(island::vuur::Stage Which,const FVector& At,const FVector2D& Public,bool bHis=false,bool bBrief=false,double Delay=0.,double Spread=1.,uint32 Seed=0,bool bNamed=true);
    double SkyFree(const FVector& At,double Spread,const FVector* From=nullptr) const;                // how much of the sky over there he can see from here: 0..1
    void LightRack(const FVector& Rack);
    // For two (samen): what he set off is written in VuurTold; whoever sends it empties the list and calls VuurHeard on the other side with the number of who did it.
    struct FVuurWord { int Sort=0; uint32 Seed=1; FVector At=FVector::ZeroVector; };      // Sort 0: lights the show at this rack, 1: one big one on top of it, 16 and more: a whole show at At (16 or 32 for a short one, plus its number)
    TArray<FVuurWord> VuurTold;
    void VuurHeard(int Who,const FVuurWord& What);
    void VuurPressed(int Who,uint32 Seed,const FVector& At);              // somebody set something off here: together with another one it becomes more
    void RackDoes(int Who,const FVuurWord& What);
    void WatchVuurwerk();
    void Sprinkle(const FVector& At,island::vuur::Soort Kind,double Size,int One,int Two);      // only sparks, close by
    void Toon(EToon What,const FVector& At,double Size=1.,const FVector& Along=FVector::ZeroVector);      // once: a puff, sparks, confetti, hearts ... (IslandToon.cpp)
    void Blijf(EBlijf What,const FVector& At,double Size=1.,const FVector& Along=FVector::ZeroVector);    // every frame: a camp fire, steam, a geyser, magic dust ...
    double EffectTick=0.;                                                                                 // seconds of this picture, 0 in the pause
    void MakeSplash(const FVector& At,double Size,const FVector& Along);                         // something falls into the water (IslandEffects.cpp)
    void WarmVuurwerk(const FVector& At);
    void DouseVuurwerk();
    void VuurwerkSounds();
    // Tracks, wet feet, breath in the cold, drips and train sparks (IslandSporen.cpp).
    FSporen Sporen;
    void InitSporen();
    void UpdateSporen(double Dt);
    void FlushSporen();
    FSporen::EGround SpoorGround(double X,double Y,double Z,double& Drawn,double& Soggy) const;
    void SpoorPiece(int Strip,const FVector& A,const FVector& B,const FVector& C,const FVector& D,double V0,double V1,const FLinearColor& Tint,double P0,double P1,double Gloss,double Life,bool bMirror=false);
    void SpoorPrint(int Shape,const FVector& At,double Yaw,double Size,bool bLeft,const FLinearColor& Tint,double Power,double Gloss,double Life);
    void SpoorWalk(FSporen::FFoot& F,const FVector& Here,bool bAir,double Pace,double Apart,int Shape,double Size,bool bSoaked,double Heading,double Speed);
    void OthersEffects(double Dt);                                      // what everybody else raises, splashes and breathes (IslandAnderen.cpp)
    // Crashes: what breaks, burns and flies about.
    FIslandWreck Wreck;
    void StageCrash();
    void AnimateWreck(double Dt);
    void DrawBlasts(double Dt);
    void CrashSounds();
    void StepBack(const FVector& At,double Size);
    void WatchBang(double Dt);
    double CrashStamp=-1., NextScrape=0., NextScrap=0.;
    void TestDrive(island::Control& Input);
    bool TestPlay(island::Control& Input,bool First,double Frame);
    void TestCrash(int Step,island::Control& Input,bool First,double Frame);
    void Capture(const FString& Name);

    void AssembleRig(FRig& Rig,int Model);
    TArray<FRig> Stock;
    FRig Lots[island::ParkedCount];
    FRig* RigOf(int Slot);
    const FRig* RigOf(int Slot) const;
    void UpdateRigs(double Dt);
    // What each ride tells its lamps and its paint (IslandShine.cpp): head, brake, tail, reverse, left, right, dirt, free of snow.
    struct FShine {
        int Model=-1, Side=0;
        double Lit=0., Mud=0., Clock=0., Free=1.;
        float Said[8]{};
    };
    FShine Shine[island::VehicleCount];
    void UpdateShine(double Dt);
    void ShowGarageRide();
    void OpenGarage();
    void BrowseGarage(double Dt,int Move,int Jump,bool Colour,bool Confirm,bool Cancel);
    void PoseShowroom(double Dt);
    int SweepShelf(const class APlayerController* PC,double Dt);      // IslandShop.cpp: the keys go on while he holds them
    USceneComponent* Stage=nullptr;
    // ---- The garage (IslandHall.cpp, IslandHall.inl): a hall, a hangar and a quay that stand in the bay, hidden while he plays.
    static constexpr double HallX=-500., HallY=770., HallYaw=-78., HallFloor=2.;
    struct FHall {
        static constexpr int Visitors=4;
        USceneComponent* Root=nullptr;
        USceneComponent* Place[3]{};                  // for the cars, for whatever flies, for the boats
        USceneComponent *Table=nullptr, *Roof=nullptr, *Pier=nullptr;
        USceneComponent* Stand[Visitors]{};
        FRig Guest[Visitors];
        int Shown=-1, Where=-1, Tint=0, Motor=0;
        double Sweep=1., Hum=9., Blink=9.;
    } Hall;
    void CloseHall();
    void HearHall();
    // ---- Fun with the rides (IslandPerks.cpp): a horn of its own for each, cars that hoot back, doors, flames, water from a plane.
    struct FPerks {
        struct FNote { double In; ESound Which; double Gain, Pan, Rate; };
        TArray<FNote> Notes;                          // sounds that come a little later
        struct FWink { USceneComponent* Who; double In, Long, Wide; };
        TArray<FWink> Winks;                          // cars that answer with their lamps
        int Was=0; double Tune=99., Pops=9., NextPop=0., Revs=0., Pour=0., Blow=0., Fizz=0., Burn=0., NextBurn=0.; bool bDrops=false, bDown=false;
    } Perks;
    void UpdatePerks(double Dt);
    bool HornOf(const island::Model& Type);           // true when this ride has a horn of its own
    void Answer(int Count);
    TArray<USceneComponent*> Markers;

    // Loose toys and things to collect are instanced. Only the ones that moved are touched.
    // Each keeps where it was one picture ago, or whatever tumbles would smear.
    struct FToyState { FTransform Was; FVector At=FVector(1.e9); bool bMoving=false; };
    static FTransform ToyPlace(const island::Prop& Thing);
    TArray<UStaticMeshComponent*> Chains;      // of the balls that hang
    UInstancedStaticMeshComponent* ToyMesh[int(island::Toy::Count)]{};
    TArray<int32> ToySlot;
    TArray<FToyState> ToyShown;
    // ---- The toy box (IslandMaking.cpp): what he builds that stands fast, the see-through example, and its buttons.
    struct FMaking {
        static constexpr int Kinds=int(island::build::Part::Count)+1;         // the last one is the foot of the seesaw
        UInstancedStaticMeshComponent* Row[Kinds]{};
        TArray<FTransform> Shown[Kinds];
        TArray<FIntPoint> Place;                    // of each piece: which row, and where in it
        UStaticMeshComponent* Shade[island::build::Builder::MostBits+1]{};
        UMaterialInstanceDynamic* Veil=nullptr;
        int Dressed=-1, Used=0;                     // what the example looks like now
        double Swell[island::build::Offered]{};       // how far each picture in the row has grown
        double Up=0., Fits=1., Jolt=9., Held=0., SaveAge=0., Laps=0., Wait=0.;
        int Saved=0, Notes=0, Loops=0;
        bool bKnown=false;                          // he has opened the box before
        bool bOnRow=false;                          // this press of the mouse began on a picture
        FVector2D Stands[2]{};                      // where the examples are
    } Making;
    static FTransform PiecePlace(const island::build::Piece& P,bool bFoot);
    void ReadMaking(island::Control& C,class APlayerController* PC,double MX,double Dt);
    void UpdateMaking(double Dt);
    void HearMaking();
    void KeepClear(double Dt);                      // what he is doing now stays free of what he built
    UInstancedStaticMeshComponent* PickupMesh[3]{};
    TArray<int32> PickupSlot;
    TArray<int8> PickupShown;
    TArray<float> PickupSize;
    int32 GarageShown=-1;
    static constexpr int CrashStages=8, PlayStages=13+CrashStages;
    // Test stages: 0-26 the first route, one stage per travel card, eight handling
    // checks, then the free-play checks. Adding a card moves the later ones along.
    static constexpr int AfterTrips=27+island::TripCount, PlayBase=AfterTrips+8;
    TArray<USceneComponent*> Hearths;
    // Emergency calls: whoever or whatever waits at the scene, and the marker over where to go.
    struct FCallout {
        USceneComponent* Person=nullptr;              // only the place where he stands: he himself is one of Helped
        TArray<int> Helped;                           // in Folk: who waits, one for each story with a person in it (CrewCalls)
        struct FHelm { USceneComponent* Seat; int Who; }; TArray<FHelm> Helms;      // who stands at the wheel of the motorboats, also in Folk
        USceneComponent* Duck=nullptr;
        USceneComponent* Toycar=nullptr;
        USceneComponent* Football=nullptr;
        USceneComponent* BeachBall=nullptr;
        USceneComponent* TreeTop=nullptr;
        USceneComponent* Bin=nullptr;
        USceneComponent* Camp=nullptr;
        USceneComponent* Bales=nullptr;
        USceneComponent* Balloon=nullptr;
        USceneComponent* Raft=nullptr;
        USceneComponent* Line=nullptr;
        USceneComponent* Beam[4]{};
        USceneComponent* Arrow=nullptr;
        double Wheel=0.;
    } Callout;
    void UpdateCalls(double Dt);
    void CrewCalls();
    void AnimateHelms();
    int32 SavedCalls=0;
    // The sky: sun and moon, the air and the clouds between them, the stars behind,
    // and what the weather adds: rain, lightning, a rainbow, and lights after dark.
    struct FHeavens {
        UDirectionalLightComponent* Sun=nullptr;
        UDirectionalLightComponent* Moonlight=nullptr;
        USkyLightComponent* Ambient=nullptr;
        USkyAtmosphereComponent* Air=nullptr;
        UVolumetricCloudComponent* Clouds=nullptr;
        UExponentialHeightFogComponent* Haze=nullptr;
        UMaterialInstanceDynamic* Vapour=nullptr;
        UMaterialInstanceDynamic* Dome=nullptr;      // held by the dome itself
        FVector2D Sail=FVector2D::ZeroVector;        // how far the clouds have drifted, in kilometres
        double Glory=0.;                             // the northern lights: 1 up in the snow
        UMaterialParameterCollection* Dials=nullptr;
        UMaterialParameterCollection* Library=nullptr;
        UMaterialParameterCollection* Seasons=nullptr;
        FVector SunHeld=FVector::ZeroVector, MoonHeld=FVector::ZeroVector;
        double Frost=0., Bore=0.;                    // Bore: 1 in a railway tunnel
        USceneComponent* Moon=nullptr;
        UProceduralMeshComponent* Bow=nullptr;
        UMaterialInstanceDynamic* BowGlow=nullptr;
        // Real lights after dark, shared out to whatever is nearest: street lamps, the
        // headlights of traffic, sirens, the fair, and everything that bursts or burns.
        static constexpr int StreetLights=60, Shadowed=4, CarLights=16, Sparks=6, Party=8;
        USpotLightComponent* Headlight[2]{};
        USpotLightComponent* Street[StreetLights]{};
        USpotLightComponent* CarBeam[CarLights]{};
        double Dipped=1., Eve=0.;                    // his own headlights, turned down for people in front of the car
        UPointLightComponent* Burst[Sparks]{};
        UPointLightComponent* Blue[2]{};
        UPointLightComponent* Festive[Party]{};
        UPointLightComponent* Lava=nullptr;
        USpotLightComponent* Show[3]{};          // the lamps of the garage
        struct FFlare { FVector At; FLinearColor Tint; double Born, Life, Power, Reach; };
        TArray<FFlare> Flares;
        FEffectBatch Rain, Shine;
        FEffectBatch Flakes; FVector Fallen=FVector::ZeroVector; double SnowClock=0.;      // snow, and how far it has come down
        TArray<FVector> Bolt;          // pairs of points, in metres
        FVector LastEye=FVector::ZeroVector;
        int Bolts=0, Booms=0;
        bool bSunShadow=true, bMoonShadow=false;
        double Thunder=9., Distance=0.;   // seconds since the last clap, and how far away it was
        double RainSound=0., WindSound=0., NightSound=0., Hiss=0., RumbleA=0., RumbleB=0.;
        // Fireworks in the air: where each rocket left the ground, when, and how high it bursts.
        // The small ones out of his toy box (`Size` below 1) fly slanting to where he can see them burst.
        struct FShell { FVector From; double Born, Height; uint32 Seed; double Size=1.; FVector Lean=FVector::ZeroVector; bool bTaken=false; int Who=-1; };     // Who: the number of the friend who set it off, -1: he himself, or the game
        TArray<FShell> Shells;
        double NextShell=0., Pop=9., PopGain=0., Whistle=9.;
        int Launched=0, PopKind=0, Bursts=0;
    } Heavens;
    // Every lamp in the world: the nearest ones are lit for real, all of them glow.
    struct FLantern { FVector At; FLinearColor Tint; float Power, Size; bool bDay=false; FVector Way=FVector::ZeroVector; };        // bDay: burns by day too, in a road tunnel; Way: where it shines, zero: straight down (IslandBruggen.inl)
    TArray<FLantern> Lanterns;
    // What lies on the ground, per two metres: 1 keeps trees away, 2 keeps grass away.
    static constexpr int CoverW=6784, CoverH=5248;
    static constexpr double CoverCell=2.;
    TArray<uint8> Cover;
    uint8 GroundAt(double X,double Y) const;
    void RaketBeams(double Dt); bool Tended(double X,double Y) const;       // a mown lawn between the paths of a place (bit 8 of the cover): for whoever plants it is built on, but short grass and flowers do grow there
    // The land and what grows on it (IslandGrowth.cpp): the grass travels with him, and lies down where something went.
    struct FGrowth {
        static constexpr int MapW=3392, MapH=2624, TrailSpan=512, Side=55;
        static constexpr double MapCell=4., PatchCell=2.3;
        TArray<FColor> Map, Trail;
        TArray<FBox2D> Fields;                    // corn, sunflowers, tulips: what is trodden down there stays down for minutes
        TArray<double> Z; TArray<float> Fine; TArray<uint8> Cut; int NX=0, NY=0, Row=0;     // the ground as it is drawn
        struct FSort { UInstancedStaticMeshComponent* Row=nullptr; TArray<int32> Free; };
        TArray<FSort> Sorts; TArray<uint8> Kinds;      // for every row of flora::Lows() which of the sorts it is
        struct FPatch { FIntPoint At; TArray<TPair<uint8,int32>,TInlineAllocator<4>> Plants; };
        TArray<FPatch> Patches;
        FIntPoint Mid=FIntPoint(MAX_int32/2,0);
        bool Dirty[TrailSpan]{};
        double Clock[8]{}, Parked=0.; int Turn=0;
        class UMaterialParameterCollection* Dials=nullptr;
        // Heaps of leaves that fly up, puddles of mud that splash.
        struct FHeap { FVector At; double Size=1., Yaw=0., Gone=-1.; };
        struct FMud { FVector At; double Size=1., Next=0.; bool bClear=false; };
        TArray<FHeap> Heaps; TArray<FMud> Muds; UInstancedStaticMeshComponent* HeapRow=nullptr;
        double Petal=0.; bool bHigh=false;
        FVector Cave=FVector::ZeroVector; double Awake=0.; TArray<UMaterialInstanceDynamic*> Crystals;      // behind the waterfall
        bool bUp=true, bReady=false;
    } Growth;
    double DrawnLand(double X,double Y) const;
    void MapLand(const TArray<FVector>& Trees);
    FLinearColor LandAt(double X,double Y) const;             // of that map, 0 to 1
    UMaterialInterface* Living(UMaterialInterface* From);
    static UStaticMesh* LandModel(const FString& Name);
    UInstancedStaticMeshComponent* LandRow(const FString& Name,bool bShadow,float Cull);
    void StartGrowth();
    void Sow(const FIntPoint& At,TArray<TPair<uint8,FTransform>,TInlineAllocator<6>>& Out) const;
    void Tread(double X,double Y,double Radius,double Dx,double Dy,double Flat,double Dent);
    void UpdateGrowth(double Dt,bool bOwn);
    void PlayGrowth(double Dt);
    // The cold half (natuur-noord, IslandNoord.cpp): what drifts in the air, branches that spring back, the wonders.
    TSharedPtr<struct FNoordAir> NoordAir;
    void UpdateNoord(double Dt); void PlayNoord(double Dt); void Tremble(double X,double Y,double Way,double Power);
    void GrownAt(int Row,double X,double Y,double Z,double Size);
    struct FNoordFloe { UInstancedStaticMeshComponent* Row=nullptr; int At=0; }; TArray<FNoordFloe> NoordFloes; TArray<int> NoordFloors;      // the pack ice: which piece it is, and which wall is its floor
    void UpdateLawn(const FVector& Eye);
    USceneComponent* BigWheel=nullptr;
    void UpdateWeather(double Dt);
    // Rain that stays lying: puddles to drive and to jump through (IslandPuddles.cpp).
    struct FPuddles {
        static constexpr int Grid=96, Fine=512;                         // the map of the ground round him, and of where water gathers
        static constexpr double Cell=1.5, Span=160., Much=.24;          // metres a square, metres before it repeats, the share under water in the rain
        class UDecalComponent* Sheet=nullptr;
        UMaterialInstanceDynamic* Look=nullptr;
        UTexture2D* Floors=nullptr;
        TArray<float> Level, High, Open, Give;
        TArray<FIntPoint> Of;
        TMap<int,FVector> Seen;
        struct FRing { FVector2D At=FVector2D::ZeroVector; double Born=-9., Power=0.; } Rings[8];
        FVector2D Was=FVector2D::ZeroVector;
        double Storey=-1.e6, Clock=0., Splash=-9., Trail=-9., Cheer=-99., Road=0., Fall=0., Surge=0., Keel=0., Climb=0., Slam=-9.;
        int Next=0;
        bool bShown=false, bUp=false, bLeft=false, bIn[4]{}, bRing[8]{};
    } Puddles;
    // Glow-worms that come to him, and the big falling star (IslandLight.cpp).
    struct FWonder {
        static constexpr int Many=44;
        struct FWorm { FVector At=FVector::ZeroVector,Go=FVector::ZeroVector; double Beat=0.; } Worms[Many];
        FLinearColor Dye[Many]{};
        FVector From=FVector::ZeroVector,Way=FVector::ZeroVector;
        double Quiet=0.,Since=0.,Gone=0.,Star=-2.,Next=25.,Gold=0.,Rain=0.;
        int Figure=0;
        bool bHere=false,bWished=true;
    } Wonder;
    void NightWonders(double Dt,double Starry);
    void VulkaanLeeft(double Dt,double Dark);                                     // IslandVulkaan.cpp
    void SnowFall(double T,const FVector& EyeM,const FVector& Drift,double Day);      // IslandKerst.cpp
    void LayPuddles();
    void UpdatePuddles(double Dt);
    void Ripple(double X,double Y,double Power);
    double PuddleAt(double X,double Y,double Z) const;
    // The distance (IslandVerte.cpp): the air between him and what is far away, mist in the valleys, and the dials of living materials for a list of pictures.
    struct FVerte { TArray<class UStaticMeshComponent*> Banks; TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Skeins; double Deep=-1.,Shade=-1.,Most=-1.,Mist=0.; float Dim=0.f; TArray<FLantern> Kust; int KustUit=-1; bool bMistless=false; TArray<TWeakObjectPtr<UMaterialInstanceDynamic>> Seas; int Skins=-1; FLinearColor Rose=FLinearColor(-1.f,0.f,0.f); } Verte;      // the components are held by the pilot itself
    void VerteLucht(double Dt,double Day,double Dark,double Low);
    void VerteKnoppen(const TMap<FString,double>& Keys);
    void VerteLichten(const FVector& EyeM,double Lit);
    void Firmament(double Dt,const FVector& ToSun,const FVector& ToMoon,double Day,double Dark,double Low);
    static double SunLift(double Height);
    static const TArray<FRay>& TunnelLamps();
    void UpdateLights(double Dt,double Lit);
    void Grade(double Dt,double Day,double Dark,double Low,double Dusk);
    // A burst of light that fades: fireworks, an explosion, a spark. Metres and candela.
    void Flare(const FVector& At,const FLinearColor& Tint,double Power,double Reach,double Life);
    // Coloured lamps at the places that celebrate at night: the fair, the squares, the port.
    struct FGala { FVector At; FLinearColor Tint; float Power, Reach; int Beat; };
    TArray<FGala> Galas;
    // ---- Winter and Christmas (IslandKerst.cpp, built by IslandKerst.inl; the rules are in IslandKerst.h).
    struct FKerst {
        struct FRow { FName Name; UInstancedStaticMeshComponent* Mesh; bool bDress; };
        TArray<FRow> Rows;                                   // everything that hangs and stands there; dress only at Christmas
        struct FBlock { int Index; double Top; };
        TArray<FBlock> Blocks, Nooks;                        // the colliders of the dress, and what he can do there (Top: how near)
        TArray<FGala> Glow; int Galas=0;
        TArray<int> Guests; TArray<double> Sizes;            // who is only there at Christmas
        struct FMan { int Index; double Tall; }; TArray<FMan> Men;
        struct FTree { FVector At; double High; bool bDress; double Next=0.; bool bNear=false; }; TArray<FTree> Trees;
        USceneComponent* Bell=nullptr; double Swing=0.,Ring=9.;
        FVector BellAt=FVector::ZeroVector, Belt=FVector::ZeroVector, Rack=FVector::ZeroVector, Sleigh=FVector::ZeroVector;
        int Santa=-1, Elf[3]{-1,-1,-1};
        struct FTrim { USceneComponent* Part; FVector Scale; }; TArray<FTrim> Trims;      // lights on the trains, trees on the roofs of cars: only at Christmas
        bool bBelt=false, bShown=true, bReady=false;
        // What moves: presents, their parachutes, snowballs, snowmen and their hats, the lights of the houses that got one.
        struct FFlock { UInstancedStaticMeshComponent* Mesh=nullptr; TArray<FTransform> Was; };
        FFlock Packs[4], Cloth, Balls, Bags, Snowmen, Hats, Stars, Riding[4];
        UInstancedStaticMeshComponent* Ropes=nullptr;
        // Prints in the snow: his shoes, the paws of his dog and the wheels of his ride. The oldest make room.
        struct FPrints { UInstancedStaticMeshComponent* Mesh=nullptr; int Next=0; bool bMissing=false; };
        FPrints Shoes, Paws, Tyres;
        FVector LastShoe=FVector::ZeroVector, LastPaw=FVector::ZeroVector, LastTyre[6]{}; double TyreYaw[6]{}; bool bTyre[6]{}; int Step=0, Paw=0;
        int Balloon=-1, Houses=0, Roofs=0, Dropped=0, Landed=0, Thrown=0, Burst=0, Laughs=0, HatsOff=0, Happened=0;
        int Unwrapped=0;
        // Under the tree in his room: six presents, and in each of them one of his own cars, as small as a toy, that drives round the tree.
        struct FToy { FRig Rig; UInstancedStaticMeshComponent* Paper=nullptr; int Index=-1; FTransform Lies; double Size=.1, Since=-1.; };
        FToy Toys[6]; int Open=0; double ToyWay=0., ToyRush=0.; FVector RoomTree=FVector::ZeroVector;
        double NextDate=0., NextJingle=0., NextStar=0., NextPuff=0., Trot=0., NextBreath=0., Show=0., NextRocket=0., Letter=0., Sip=0., Melt=0.;
        int Rockets=0, Mode=0, Greeted=0;
        UStaticMeshComponent* Paper=nullptr;
        FVector PaperFrom=FVector::ZeroVector;
    } Kerst;
    std::string SavedKerst;
    // ---- His own house: what it remembers (IslandThuisRules.h), and what moves in it (IslandThuis.cpp, built by IslandThuis.inl).
    island::Thuis Huis;
    TSharedPtr<struct FThuis> Thuiswerk;
    void AnimateThuis(double Dt);
    // Real photographs of what they did (IslandAlbum.cpp). Why: highfive race samenrit selfie vuurwerk bouwen reis; With: which of HomeOthers stands beside him, or -1.
    void AlbumSnap(FName Why,int With);
    TSharedPtr<struct FAlbum> Album;
    void AlbumOpen(); void AlbumAsk(FName Why,int With,int Place,double Wait); bool AlbumStand(int With,int Place,FVector& From,FVector& To) const; void AlbumShoot(); void AlbumDevelop(double Dt);
    UTexture2D* AlbumPicture(int Which); void AnimateAlbum(double Dt); void DrawAlbum(class UCanvas* Canvas);
    void AnimateTafel(double Dt,const FVector& Eye); void ShowTafel(bool bSeen); void AnimateBol(double Dt,const FVector& Eye); void FeedBol(const FVector& At,double Loud); ESound Klank(const TCHAR* Name,ESound Else) const;      // IslandTafel.cpp
    bool TodayFilm(int Part,double Since,double Long); void AnimateLiner(double Dt); void AnimateBallen(double Dt); void AnimateDek(double Dt); void AnimateGolf(double Dt); bool DekDo(const FName& Id,const FVector& At,double Yaw,int Who);
    bool ThuisNook(const FName& Id,const island::Spot3& Where);
    void ThuisDo(const FName& Id,const FVector& At,double Yaw,int Who);          // what happens then; Who: -1 he himself, else the friend who pressed
    // Playing together (notes/samen.md). The samen part fills HomeOthers every frame, sends HomeTold and empties it, and calls HomeTouched for
    // what a friend did. Without it these stay empty, and nothing is different.
    struct FOther { int Who=0; FVector At=FVector::ZeroVector; double Yaw=0.; bool bFoot=true; };
    TArray<FOther> HomeOthers;
    struct FTouch { FName Nook; uint32 Seed=0; FVector At=FVector::ZeroVector; float A=0.f,B=0.f,C=0.f,D=0.f; };
    TArray<FTouch> HomeTold;
    void HomeTouched(int Who,const FTouch& What);
    void BakKnock(int Who,const FVector& At); void BuildBak(); void AnimateBak(double Dt);      // the great aquarium in the terminal (IslandBakShow.cpp)
    void PaddoHeard(int Who,const FTouch& What); void AnimatePadden(double Dt);                // the singing toadstools in his garden (IslandPaddoShow.cpp)
    void MeetPress(); void AnimateMeet(double Dt);                // the measuring giraffe (IslandMeetShow.cpp)
    void WereldPress(int Who,const FVector& At); void AnimateWereld(double Dt);      // the little world behind glass (IslandWereldShow.cpp)
    // The arcade of his ship (IslandSpeelShow.cpp).
    void AnimateSpeel(double Dt); void HapShow(double Dt,const std::vector<std::array<double,4>>& Others); void AnimateKast(double Dt); void AnimatePrijs(double Dt); void AnimateKoor(double Dt); void AnimateHinkel(double Dt); void AnimateKwal(double Dt); void AnimateKoffer(double Dt); void KofferPress(bool bDesk); void KofferHeard(const FTouch& What); void KoorPress(); void KastHeard(const FTouch& What); void SpeelHeard(int Who,const FTouch& What); void BoothShoot(int Which); void BoothPrint(); void DrawBooth(class UCanvas* Canvas);
    void AnimateDrijf(double Dt,bool bShip); void DrijfHeard(int Who,const FTouch& What);      // blow-up animals (IslandDrijfShow.cpp)
    void AnimateSlaap(double Dt); void SlaapHeard(int Who,const FTouch& What);                      // asleep, and what he dreams (IslandSlaapShow.cpp)
    void AnimateStoep(double Dt);                                                                  // the painted sea on the quay (IslandStoepShow.cpp)
    void AnimatePan(double Dt); void PanHeard(int Who,const FTouch& What);                          // pancakes (IslandPanShow.cpp)
    void AnimateKussen(double Dt); void KussenHeard(int Who,const FTouch& What); void KussenPoof(const FVector& At,double Yaw,double Big,double Loud);      // the pillow fight (IslandKussenShow.cpp)
    bool HeroBoth(FVector& At,double& Since) const;                                       // between his two hands while he heaves something over his head (IslandAlive.cpp)
    // Ice, balloons and juice (IslandLekkerShow.cpp).
    void AnimateLekker(double Dt); void LekkerBurp(const FVector& Feet,double Yaw,int Big,double Loud); void LekkerHeard(int Who,const FTouch& What);
    // On stage in the theatre of his ship (IslandToneelShow.cpp).
    void AnimateToneel(double Dt); void ToneelDo(int Act,int Sort,int Place,const FVector& World,int Who); void ToneelHeard(int Who,const FTouch& What);
    static uint32 HomeNook(const FName& Id); static FName HomeNook(uint32 Number);
    // ---- The voyage of the cruise ship (IslandReis.h, IslandVaren.cpp). While she is away from the quay everything on board keeps counting in the places it
    // has when she lies there ("berth" places), and is drawn moved along with her. The parts of the ship hang on Dek; whoever draws somebody on board
    // draws him at Aan(place,true). HimIn and EyeIn: where he and the lens are, for a thing on board (true) or in the world (false).
    USceneComponent* Dek=nullptr;
    FTransform Vaart=FTransform::Identity;       // from a berth place to the world, now
    FVector VaartWas=FVector::ZeroVector; double VaartTurnWas=0.;
    bool bVaart=false, bFolkSailed=false, bToysSailed=false;
    FTransform Aan(const FTransform& Place,bool bOnBoard) const { return bVaart && bOnBoard?Place*Vaart:Place; }
    FVector AanM(const FVector& Metres,bool bOnBoard) const { return bVaart && bOnBoard?Vaart.TransformPosition(Metres*100.)*.01:Metres; }
    island::Pose HimIn(bool bOnBoard) const;
    FVector EyeIn(bool bOnBoard) const;          // metres
public: static bool OfShip(double X,double Y,double Z); private:          // is this berth place on board, and not on the quay
    FVector OnDeck(const FVector& World) const;  // a place in the world as the berth place it has on board, when it lies on the sailing ship; else itself
    void SailOut(double Dt); void SailOn(); void AnimateVaart(double Dt);
    int VaartCrossed=0; double NextReis=0., NextBow=0., NextGull=0., LastGang=1.; int HeardHorns2=0, VaartStage=0; bool bCaptain=false;
    TArray<USceneComponent*> Loopplank; USceneComponent* Luik=nullptr;          // the gangway rolls back, the hatch in her side shuts
    class UProceduralMeshComponent *BowFoam=nullptr, *PortFoam=nullptr, *SternFoam=nullptr;
    // For the time of one call: everything as if she still lay at the quay (FDekView), or the world as it is, him too (FZeeView). Nothing at all when she lies there.
    struct FDekView { AIslandPilot& A; bool bOn, bAboard=false; island::Pose Was; explicit FDekView(AIslandPilot& Pilot,bool bWanted=true); ~FDekView(); };
    struct FZeeView { AIslandPilot& A; bool bOn; double Look=0.; island::Pose Was; explicit FZeeView(AIslandPilot& Pilot); ~FZeeView(); };
    // ---- What happens by itself now and then: whales, planes, balloons, the fire brigade, the circus (IslandWonders.cpp).
    struct FPuff { FVector At; double T; uint8 Dye; bool bEnd=false; };
    struct FBurn { FVector At; double Size; };
    struct FWonders {
        USceneComponent *Plane[5]{}, *Prop[5]{}, *Gate=nullptr;
        TArray<USceneComponent*> Balloon;
        FRig Engine, Santa; int Rider=-1; class UPointLightComponent* Lamp=nullptr; double Hose=0.,HoseSwing=0.; FVector HoseAt=FVector::ZeroVector;
        TArray<FPuff> Trail[5]; TArray<FBurn> Fires;
        TArray<int> Parade, Clowns; TArray<double> Sizes; double Trunk=8.6;
        FKerst::FFlock Elephant, Ball[3];
        UMaterialInstanceDynamic* Stride=nullptr;           // worn by the elephant, which holds it
        int Seen=0, Asked=0, Wait=0; double Next=0., Drive=0., Blow=-9., Spill=0.;
        bool bPlanes=false, bBalloons=false, bEngine=false, bCircus=false, bToot=false, bSanta=false, bHoHo=false;
    } Wonders;
    void AnimateWonders(double Dt);
    void WonderSky(const FVector& EyeM,double Day);
    bool Drowned(const FVector& AtM) const;                  // under water: nothing falls or blows about there
    // Is there a roof over this point, close to the camera? Then no flake and no drop falls there. Remembered per square metre and a half.
    struct FEaves { int X=MAX_int32,Y=0; float Low=0.f; double When=-9.; }; TArray<FEaves> Eaves;
    bool Covered(const FVector& AtM,double EyeZ);
    FVector2D ParadeSpot(double Behind,double Flank,double& Yaw) const;
    void AnimateKerst(double Dt);
    void KerstCalendar();
    void KerstShow(bool bShow);
    void PullWinter();                                       // the button in the pause: snow and Christmas on or off
    void PullStory();                                        // and the one for the story: just playing, or on with it
    bool KerstNook(const FName& Id,const island::Spot3& Where);
    void KerstFlock(FKerst::FFlock& Herd,const TCHAR* Name,const TArray<FTransform>& Now,int Room,float Cull,bool bShadow);
    bool KerstTune(double X,double Y) const;                 // close to a Christmas tree of a square: the music of Christmas
    void KerstPrints(double Dt);                              // what he leaves behind in the snow
    void KerstStamp(FKerst::FPrints& Row,const TCHAR* Name,int Room,const FVector& AtM,double Yaw,const FVector& Size);
    void KerstRide(double Dt);                                // the sleigh: reindeer, bells, a trail of stars
    void KerstToys(double Dt);                                // the presents under his own tree
    FIslandSounds Sounds;
    // What his ears are told of the place he is in (IslandHearing.cpp), and how many trees stand in every 32 metres.
    gehoor::Scene EarScene;
    TMap<FIntPoint,int32> Groves;
    void HearWoods(const TArray<FVector>& Trunks);
    void Listen(double Dt);
    void HearPasser(double Dt,const FVector& Offset,double Away,double Speed,gehoor::Voice Sort,bool bPlane);
    double HeardLoud=-1., HeardGame=-1., HeardAt=0.;
    void PlaySounds();
    // The guide and the music: what was said already, and what was going on a moment ago.
    FIslandVoice Voice;
    void Narrate(double Dt);
    struct FGuide {
        island::Vehicle Ride=island::Foot;
        int Model=-1, CallStage=0, CallStory=-1, Launched=0, Place=-1;
        island::Toast Toast=island::Toast::None;
        island::Climate Sky=island::Climate::Sunny;
        island::Daypart Part=island::Daypart::Morning;
        double ToastTime=0., Show=0., Delivered=0., Splash=0., Party=0., Air=0.;
        double Fuse=0., Bang=0.;
        int Bangs=0;
        double Played=0., Driven=0., Flown=0., Stuck=0., Idle=0., Steady=0.;
        bool bRode=false, bBoarded=false;
        int Count=11;          // the last number of the rocket's countdown she called
        FName Track, Next;
    } Narrator;
    int32 SavedVolume=2, SavedSpeech=1;
    double NextBell=20., NextToot=6.;
    double CueStamp=-1., NextAnimal=9.;
    int32 HeardLaunches=0, HeardBursts=0;
    bool TestSkies(island::Control& Input,bool First,double Frame);
    void StageShot(island::Control& Input,bool First,TFunctionRef<double(const TCHAR*,double)> Tune);
    bool bSkies=false, bPhoto=false;
    FVector PhotoEye=FVector::ZeroVector, PhotoAim=FVector::ZeroVector;
    USceneComponent* Canopy=nullptr;
    double CanopyOpen=0., DivePose=0., SlidePose=0.;
    void UpdateToys(double Dt);
    void LoadProgress();
    void SaveProgress();
    void SaveDone();                                     // the last one is on the disk
    // Who plays (IslandSpelers*.cpp). WieSpeelt: the pause asks for another player. SpelersPapa: behind the gear, putting players away and bringing them back.
    void WieSpeelt(); void SpelersPapa();
    TSharedPtr<struct FWieScherm> Wie; bool bWie=false;       // the screen itself, while it is there
    bool WieEerst(); void WieWacht(double Real); void WieLees(class APlayerController* PC,double Dt); void WieKiest(int Id); void WieGaat(double Dt); void WieSluit(); void WieRobot(double Real);
    TSharedPtr<struct FErbijScherm> Erbij; void ErbijTik(double Dt); void ErbijKies(int Step,bool bYes,bool bNo); void ErbijVertrek(); void ErbijRoep();
    TSharedPtr<struct FCadeau> Cadeau; void CadeauTik(double Dt); bool CadeauWinkel(bool bKnop,int Step,bool bYes,bool bNo,int Face=-1); int CadeauVerf(int Model) const; void CadeauLees(const FString& Line); FString CadeauText() const;      // presents between the players (IslandSpelersCadeau.cpp)       // his brother wants to join (IslandSpelersErbij.cpp)
    void DoosVoor(const island::Control& C); void DoosKijk(double Real,const island::Control& C); void DoosDicht();        // the black box (IslandDoosSpel.cpp)
    void Bouwen();                                       // the island, once it is known whose it is
    void Listen(); bool Heard(bool bWait);               // the sounds: read on the side, and taken over
    void QualityChecks();
    TArray<double> TestTimes;
    double LastTestFrame=0.;
    int SkipTimings=90;
    void QualityTiming(bool Done);
    void ReadProgress(const FString& Text);
    FString ProgressText(const FString& Tale) const;
    FString SaveMore() const; FString SavedMore;                 // the lines of the parts, one each (IslandGarage.cpp)
    int32 SavedStars=-1;
    double SavedBest=0.;
    double SirenPhase=0., RotorPhase=0., ToastSound=9.;
    island::Toast LastToast=island::Toast::None;
    int32 PlayStage=0, PlayIndex=0;

    USceneComponent* Rides[island::VehicleCount]{};
    FIslandRoadDeck RoadDeck;
    double FloorDrawn(double X,double Y,double Z) const { const double F=Game.Floor(X,Y,Z); return F+RoadDeck.Rise(X,Y,F); }      // the tiles as they are drawn: in the towns up to sixteen centimetres above the ground that Game knows
    double TyreLift[island::VehicleCount]{};
    double DeckTilt[2]{};                    // how the asphalt under his wheels leans more than the ground below it
    double DeckLeft[6]{};                    // and what is left of that for each wheel
    double SoleLift=0.;                      // and how far it is above that ground where he walks
    void SettleBody(USceneComponent* Frame,const FVector& Rest,const island::Motion* Springs,double Dt=0.);
    static double WheelOrigin(const island::Model& Model);
    USceneComponent* Wheels[4][4]{};
    USceneComponent* Bodies[4]{};
    UMaterialInstanceDynamic* Lamps[4][2]{};
    bool BrakeLit[4]{};
    struct FMist {
        USceneComponent* Quad=nullptr;
        UMaterialInstanceDynamic* Shader=nullptr;
        FVector Origin;
        double Age=1.,Power=0.;
    };
    FMist Mist[48];
    int Puff=0;
    bool bMenuStick=false;
    // The controller: IslandHandig.h, IslandKnoppen.cpp. And the way out of every screen: IslandUitweg.cpp.
    struct { island::hand::Look Look; island::hand::Run Run; island::hand::Held Back; bool Hush=false; } Fingers;
    FZone Focus;                                      // the picture of the pause that the d-pad stands on
    void WalkFocus(FVector2D Way); bool Boarding() const; const TCHAR* UseSign() const;
    int ScreensOpen() const; void ShutAll(const TCHAR* Why); bool WayOut(bool bBack,bool bHeld,double Dt); void WatchFocus(class APlayerController* PC,double Dt);
    // One button, eight pictures (IslandWiel.h): IslandWielGame.cpp reads his hands and does what he chose, IslandWielShow.cpp draws it, IslandWielPapa.cpp is
    // what is behind the gear of the pause. bSky: the weather and the hour as a row of pictures. bKeys: he walks over the pictures of a screen with the arrows.
    struct FWiel {
        island::wiel::Ring Ring; island::wiel::Laatst Last; island::wiel::Lessen Knows[2]; island::wiel::Vandaag Today, Kept;
        bool bSky=false, bKast=false, bKeys=false, bTell=false, bPen=false, bInRide=false, bMuted=false; int Page=0, Cuts=0; double Haste=0., Went=0., Gear=0., Off=0., No=9., Again=9., Late=0., SkyAge=9.;
        island::Control Goes; island::Vehicle Was=island::Foot; int NoWhich=-1; double DeedAge=9.; int Asks=-1;      // what he was doing when it opened, and in what he sat a moment ago
        double Drawn=9.; FVector2D Middle=FVector2D(640.,340.), Reach=FVector2D(300.,230.);                          // how it lies on the desk, for the mouse
        bool Busy() const { return Ring.open || bSky; }
    } Wiel;
    // 0: nothing of his; 1: the wheel or the weather has his hands, and C says how he goes on meanwhile; 2: something else happened, this picture is done.
    int WielRead(island::Control& C,class APlayerController* PC,double Lx,double Ly,double Rx,double Ry,double Dt);
    bool WielMay() const; bool WielCan(int Which) const; void WielDo(int Which,island::Control& C); void WielShut(); bool ByKeys() const; void WielSounds();
    bool SkyRead(island::Control& C,class APlayerController* PC,double Lx,double Ly,double Dt); void SkyPick(int Which); int SkyNow() const;
    bool PapaSees() const; int PapaNow(int Row1) const;
    void PapaRead(class APlayerController* PC,double Lx,double Ly,double Dt); void PapaOpen(bool bOpen); void PapaPick(int Row1,int Value);
    void WielAfter(const island::Control& C,double Dt);          // which buttons he used by himself, what he is busy with, and how long he has played
    bool Knoppen() const { return Game.wens.invoer==1 || (Game.wens.invoer!=2 && bPad); }      // the pictures of buttons are those of a controller
    void WatchEars();                                 // which loudspeakers the game plays on (IslandOren.cpp)
    double ButtonAge=1.,ChimeAge=1.,RestartProgress=0.,ShelfAge=9.;
    FVector RestOffsets[4]{};
    USceneComponent* StoryHelm=nullptr;      // the steering wheel of the buggy of the first story
    FWheelset StoryWheel[4];
    void TurnWheels(FWheelset& Set,USceneComponent* const* Hubs,int Count,int Slot,double Front,double Rear,double Dt);
    TArray<USceneComponent*> Skids,Ruts;      // rubber on the road, and the tracks in grass and sand
    FVector LastTracks[6]{};
    int TrackIndex=0,RutIndex=0;
    int TripTries=0;                          // how often the route test has tried this trip
    bool bTracing[6]{};
    FVector ShellShy=FVector::ZeroVector;      // how far his bodywork is drawn from where it really is: cm, pitch, roll
    const USceneComponent* ShyOf=nullptr;
    double ChaseBore=0., ChaseClear=1.;                  // in a tunnel with the train, and room for a staged picture
    int ChaseShot=0;                                     // which picture it was: 0 behind him, or one of the special rides
    bool bChaseStaged=false;                             // the last picture was the one of the finish
    bool bWalking=false;
    USceneComponent* Prop = nullptr;
    USceneComponent* Wake = nullptr;
    USceneComponent* Operators[island::VehicleCount]{};
    island::RoadNetwork Roads;
    island::TrafficView RoadView;
    island::PaceGroup Race;
    double NextBind=-1.;
    struct FAuto {
        USceneComponent* Root=nullptr;
        UStaticMeshComponent* Shell=nullptr;
        USceneComponent* Axle[4]{};
        USceneComponent* Indicator[2]{};
        USceneComponent* Cabin=nullptr;       // all but the wheels: it leans in a bend and dives when braking
        USceneComponent* Beam[2]{};           // the headlights, when the driver flashes them
        bool bBeam=false, bTold=false;
        float Said[8]{};                      // what its lamps were told last (IslandShine.h)
        double Honk=0.;
        UMaterialInstanceDynamic* Finish=nullptr;
        UMaterialInstanceDynamic* Lights[2]{};
        // An imported model in traffic: its paint surfaces, kept alive by the mesh,
        // and how it is coloured (0 street colours, 1 bright colours, 2 its own livery).
        TArray<UMaterialInstanceDynamic*> Coats;
        int Tints=0;
        int Driver=-1, Model=-1;              // Model: which of the imported ones it is, for whoever sits in it
        FLinearColor Colour=FLinearColor::Gray;   // of the car it shows now
        int Blink=0;
        bool Braking=false;
        double Rotation=0.;
    };
    TArray<FAuto> Cars;
    // Who sits in them, and in the bus he drives himself (IslandInzit.cpp).
    struct FRiders {
        struct FOne { int Who=0, Slot=0; uint32 Luck=0; FTransform At, Was; float Row=0.f; double Look=0., Nod=0.; bool bWanted=false, bShown=false, bDrives=false; };
        TArray<UInstancedStaticMeshComponent*> Body; TArray<int> Person; TMap<int,FOne> Here; TMap<int,double> Empty; uint32 Dirty=0; double Tipped=0.; bool bMade=false;
        FVector Eye=FVector::ZeroVector;       // only for a film from beside somebody else's car: from there they are chosen
    } Riders;
    void AnimateRiders(double Dt);
    void RidersGone(int Car);
    double NextHonk=0.;
    bool bAlone=false;                        // a test of his own driving, without the others
    FAuto JumpCars[2], SprintCar;
    struct FIntersection {
        double X=0., Y=0.;
        USceneComponent* Lamp[3]{};
        int Last=-1;
        int Weak=-1;       // its breakable: no light while it lies on the road
    };
    TArray<FIntersection> Intersections;
    static constexpr int Companions=2;
    static constexpr int RacingBoats=2;
    USceneComponent* RaceCraft[RacingBoats]{};
    double LastClock=0.;
    double PassSide=0., PassRush=0.;
    TArray<USceneComponent*> Flock, Blades, Windmills, Flotilla, BoatWash, AirShow, Rotors;
    // The rocket, its countdown board, and cranes that keep working.
    USceneComponent* Rocket=nullptr;
    USceneComponent* RocketFire=nullptr;
    void AnimatePlaces(double Dt);
    FString BoardLine;
    double NextPlume=0., Rumble=0.;   // the rumble of its engines where he stands, 0 to 1
    UTextRenderComponent* Countdown=nullptr;
    FVector RocketRest=FVector::ZeroVector;
    struct FTrolley { USceneComponent* Body; FVector Foot; double Phase; };
    TArray<FTrolley> Trolleys;
    TArray<USceneComponent*> Jibs;
    // Everything that turns and swings at the fair, and the pumps in the desert (IslandRides.cpp).
    struct FPump { USceneComponent *Beam=nullptr,*Crank=nullptr,*Link=nullptr; FVector Hub=FVector::ZeroVector, Pin=FVector::ZeroVector; double Period=5.5, Phase=0.; };
    TArray<FPump> Pumps;
    TArray<FVector> Torches;          // gas flares that burn all day
    double NextTorch=0.;
    void AnimateRides(double Dt);
    // ---- The fair (IslandPark.h, IslandPark.inl, IslandParkShow.cpp, IslandParkGuests.inl): what moves there, who sits in it and his picture.
    struct FFairKind { UInstancedStaticMeshComponent* Body[2]{}; TMap<int,FTransform> Was; TMap<int,FVector3f> Rows; };
    struct FFairShow {
        UStaticMeshComponent *Turn=nullptr,*Crown=nullptr,*Lift=nullptr,*Hull=nullptr,*Rim=nullptr;
        TArray<UStaticMeshComponent*> Horses,Chairs,Cabins,Bumpers,Train[2],Bars[2],Balloons;
        float BarWas[2]={-1.f,-1.f};
        double Arms[4]={};                   // up: the two trains, the tower, everybody round him
        TArray<UStaticMeshComponent*> Logs; int Dives=0; bool Dive[island::Flume::Logs]={}; double Wave[island::Flume::Logs]={};
        TMap<int,float> Grows;               // everybody on a place: how far he is there
        FFairKind Kinds[6]; bool bGuests=false; float HisRow=-1.f;
        island::ParkView View;
        bool bRiding=false; int Seated=-1; double In=0.,HandX=0.,HandY=0.,FromFov=76.;
        FVector From=FVector::ZeroVector; FQuat FromTurn=FQuat::Identity;
        int Splashes=0,Flashes=0,Boards=0,Stops=0;
        // The counters (IslandTreats.h): what he holds, the cans and the ball, and the bears in his room.
        UStaticMeshComponent *Held[island::Treats::Kinds]{},*Thrown=nullptr; UInstancedStaticMeshComponent* Cans=nullptr;
        TArray<UStaticMeshComponent*> Bears; TArray<UStaticMesh*> Colours,Plush;
        FVector2D Lean=FVector2D::ZeroVector; double Bob=0.,Bite=9.,Won=9.; int Nibbles=0,CansSeen=-1,BearsSeen=-1; bool bCansMove=false;
        int Given[6]={-1};
        UMaterialInstanceDynamic* Album=nullptr; class USceneCaptureComponent2D* Camera=nullptr; class UTextureRenderTarget2D* Usual=nullptr; FVector AlbumAt=FVector::ZeroVector; double Snap=0.,Fresh=9.,Been=0.; int Rolls=0; bool bHis=false;      // his photograph
        double Stage=0.,Encore=0.;           // how long he stands on the stage, and until they clap again
        int Heard[12]={-1}; double HeardAt=0.,Clack[2]={}; island::Dragon::On Was[2]={};
    } Fair;
    void AnimateFair(double Dt);
    double FairBeam(int Which,FVector& At,FVector& Aim) const;
    void DrawGuests(double Dt,double Far);
    void AnimateTreats(double Dt,double Far);
    void CarryTreats(double Dt);              // after he himself is drawn: what he bought is in his hand
    void TakePhoto(const FVector& From,const FVector& To,double Wide,class UTextureRenderTarget2D* Film=nullptr);
    bool SeatAtFair(double Dt);
    void FairCamera(double Dt,const FTransform& Before,double Angle);
    void FairSounds(const island::Pose& P);
    FTransform FairSeat(int Ride,int Which) const;
    TArray<USceneComponent*> Wagons;   // the village train, engine first
    struct FAxle { USceneComponent* Wheel; double Radius; };
    struct FRods { USceneComponent *Coupling,*Crosshead,*Connecting; double Phase,Side; };
    TArray<FAxle> Axles;
    TArray<FRods> Rods;
    double NextChuff=0.,PuffWas=0.;
    void AnimateTrain(double Dt);
    // The railway round the island (IslandRailway.inl builds it, IslandLive.cpp moves it): every carriage
    // of the four trains, and the two barriers of each level crossing in the order of Crossings().
    // Nose: where the wreath of Christmas hangs on an engine; Gutter: how far out and how high its rope of lights runs along a carriage.
    struct FRailCar { USceneComponent* Body=nullptr; int Train=0, Car=0; FVector Nose=FVector::ZeroVector; FVector2D Gutter=FVector2D::ZeroVector; };
    struct FRailBoom { USceneComponent* Arm=nullptr; int Gate=0; double Heading=0.; };
    TArray<FRailCar> RailCars;
    TArray<FRailBoom> RailBooms;
    // The red lamps of the crossings, two to a post, flashing in turn with the bell while the gate is shut.
    struct FRailLamp { int Gate=0, Side=0; FVector At=FVector::ZeroVector, Facing=FVector::ForwardVector; };
    TArray<FRailLamp> RailLamps;
    static constexpr double BellBeat=.62;      // seconds from one lamp to the other, one stroke of the bell each
    int HeardBell=-1;                          // the last stroke of the crossing bell
    double RailHeardAt=0.;
    double ChuffAim=0., ChuffLevel=0., ChuffRate=1., ChuffPhase=0.;   // the puffs of the steam engine
    uint8 HeardStage=0;                        // the stage of the rocket the sounds last saw
    void RailSounds(const island::Pose& P);
    void AnimateRailway(double Dt);
    // Everything of the railway that turns, burns, shows, waits or gets in (IslandRailShow.h): wheels and rods, signals, clocks and
    // cases (IslandRailShow.cpp), the people of trains and platforms (IslandRailFolk.cpp), its sounds (IslandRailSound.cpp).
    TSharedPtr<struct FRailShow> RailShow;
    void RaiseRail();
    void CrewRail();
    void RailSmoke(int Which,const FTransform& Front,const FTransform& Last,double Far,double Dt);
    void RailThings(double Dt,const FVector& Eye);
    void RailPeople(double Dt,const FVector& Eye);
    void RailSparks(TFunctionRef<void(const FVector&,double,const FLinearColor&)> Spark,const FVector& EyeM,double Lit) const;
    FVector RailBeam(int Which) const;
    // The view from his own seat: 0 outside, 1 inside; the key that changes it; where he sits; and the camera of the train.
    double RailInside() const;
    void RailSeatKey(bool bPressed,bool bNow=false);
    bool RailPlace(FTransform& Car,FVector& Seat,double& Yaw,double& EyeUp,bool& bStands) const;
    void RailGold(double Dt,const FVector& Eye);
    void RailTruck(double Dt,const FVector& Eye);                                        // the forklift of Containerhaven
    bool RailVriend(int Friend,FTransform& Place,bool& bStands,bool& bDrives) const;      // a friend in a train: where he is to be drawn here
    void RailSettle(double Dt);
    bool SeatInTrain(double Dt);
    void RailCamera(double Dt,bool bCut);
    static const float* RailSeats(int Look,int Car,int& Count);
    static double RailNearest(const FVector& Who);
    static double DoorAt(int Station);
    static int StationNearest(const FVector& Who,double Within);
    // The trip to space: the station high above the pad, the capsule that brings him home with its
    // parachutes, and the astronaut who stands in for him while he wears the suit.
    USceneComponent* SpaceHull=nullptr;
    USceneComponent* SpaceCapsule=nullptr;
    USceneComponent* SpaceChutes=nullptr;
    USceneComponent* SpaceSuit=nullptr;       // only when his own figure is missing
    USceneComponent* SpaceDolls[2]{};         // the astronauts at the station, until the real ones are there
    UTextRenderComponent* SpaceBoard[2]{};    // the countdown and the height on the big wall of mission control
    UInstancedStaticMeshComponent* SuitRack[2]{};   // the empty suits and helmets on their hooks in the suit room
    UTextRenderComponent* HomeBoard=nullptr;  // his own name on the station by his house
    std::string HomeBoardSays="-";
    // The launch he started himself, watched from outside: seconds since ignition, below zero when not.
    double LaunchCam=-1.;
    int LaunchPresses=0;
    bool bLaunchArmed=false, bLaunchBack=false;
    static constexpr double LaunchLength=21.;
    bool InMissionControl() const;
    void LaunchCamera(double Dt);
    FString SpaceBoardSays[2];
    double SpaceSky=0.;               // 0 on the island, 1 up among the stars
    void AnimateSpace(double Dt);
    // The people and animals (IslandFolk.cpp). Each belongs to a batch that shares one figure.
    struct FFolk {
        uint8 Kind=0, Set=0, Clip=0, Last=0;
        bool bAct=false, bBack=false, bDeck=false, bHeld=false;      // held: somebody else says where he is and how he stands (IslandWonders.cpp)
        bool bStays=false;                        // waits for the ambulance or stands at a wheel: does not run from what comes driving (CrewCalls)
        FVector2D Home, Spot=FVector2D::ZeroVector, Off=FVector2D::ZeroVector, Run=FVector2D::ZeroVector;
        double Z=0., ZEnd=0., Height=0., Heading=0., Face=0., Reach=0., Along=0., Pause=0., Luck=0., Size=1.;
        double Shy=0.;                            // too close to the lens: not drawn for a moment
        double RunLeft=0., RunSpeed=0., Calm=0., Hop=0., Frame=0., LastFrame=0., Blend=1.;
        double Pace=0., Swivel=0.;                // how fast he walks and turns at this moment: nobody starts or stops at once
        double Lift=0., LiftTo=0.;                // stands on something flat that is drawn a hand higher than the ground he knows
        double Beat=1., LastBeat=1.; bool bMood=false;     // how fast his clip runs and how fast the one before it still goes on; bMood: he only shifts from one leg to the other
        // The people of the town (IslandTownsfolk.cpp): who it is, the clip he stands in, walks in and does, what he holds and what he rolls with.
        int16 Person=-1; uint8 Rest=0, Goes=0, Does=0, Holds=255, Rolls=255, Say=0; bool bFaces=true;
        int Slot=0;                               // his place in the batch
        uint8 Lives=255; bool bLived=false;       // close to him: his place in Nearby, where he has a body of his own (IslandVolkShow.inl)
        double SayLeft=0., Greeted=99., Look=0., Nod=0.;
        double Round=0.;                          // goes round his home at this distance, instead of to and fro
        double Parade=-1., Flank=0.;              // walks in the circus parade: so far behind the first, and so far beside the middle (IslandWonders.cpp)
        int Mate=-1;                              // plays football: in Game.mates
        int Leash=-1;                             // a dog that walks beside this one
        FVector2D Guest=FVector2D::ZeroVector; double GuestLeft=0.;   // comes to dance with him: where he stands in the ring
        int Beast=-1;                             // in Game.herds
        bool bCoach=false;                        // sits in a carriage: that one throws the shadow for him
        int Burger=-1; bool bAway=false, bSat=false, bHandFull=true, bBrolly=false;     // lives in a town: in Burg.Live.plan (-2: a figure nobody uses yet); indoors; sits; has it in his hand now
    };
    // Who is close by has a shadow, drawn by a twin that is nothing but shadow. Everybody's own shadow, all over the island, made the card draw the shadows of half the town again every picture.
    struct FShade { UInstancedStaticMeshComponent* Body=nullptr; TArray<FTransform> Now; TArray<float> Rows; int Count=0; };
    void MakeShade(FShade& Shade,UInstancedStaticMeshComponent* Of,int Room);
    FPlekShow Plek;                           // the great buildings (IslandPlek.cpp)
    void AnimatePlek(double Dt);
    TSharedPtr<struct FStadionShow> Grounds;    // the teams, the ball, the cup and his shirt (IslandStadionShow.cpp)
    FBrugShow Brug;                           // the crossings of the country roads (IslandBruggenShow.cpp)
    void AnimateBruggen(double Dt);
    void AnimateStadium(double Dt);
    void AnimateShip(double Dt);
    void AnimatePlanets(double Dt);                    // IslandPlekRuimte.cpp
    void AnimateRig(double Dt);                      // IslandPlekRig.cpp
    void AnimateField(double Dt);                    // IslandPlekLucht.cpp
    struct FLowFast { double Next=0.,Mote=0.,Lit=0.; struct FWake { FVector P; double Time; float Much,Rise; }; TArray<FWake> Sea[2]; } LowFast; void AnimateLowFlight(double Dt);      // speed seen low down, and the lamps along the strip he comes down on (IslandVaart.cpp)
    // The airfield, the ports and what drives there (IslandWerfShow.cpp): Game.werf moves it.
    FWerfShow WerfShow;
    bool DressWerf();
    void AnimateWerf(double Dt);
    void DrawPort(double Dt);
    void WerfNooks();
    void WerfSounds(double Dt);
    bool DressSloop();                               // the Boemterrein (IslandSloopShow.cpp)
    void AnimateSloop(double Dt);
    void AnimateRedding(double Dt); void RigFlame(const FVector& Fire,double Far); void ReddingCamera(double Dt,bool bFresh,FVector& Eye,FQuat& Turn,double& Fov);      // the oil rig (IslandReddingShow.cpp)
    void AnimateToren(double Dt);                                       // IslandTorenShow.cpp
    void AnimateZwaai(double Dt); void ZwaaiCamera(double Dt,bool bFresh,FVector& Eye,FQuat& Turn,double& Fov); bool HeroWand(int Hand,FVector& At,FVector& Axis) const;      // the little plane and his wands (IslandZwaaiShow.cpp, IslandAlive.cpp)
    void AnimateJacht(double Dt); void JachtCamera(double Dt,bool bFresh,FVector& Eye,FQuat& Turn,double& Fov);      // the marina (IslandJachtShow.cpp)
    void AnimateVisser(double Dt);                   // the net at the end of the pier (IslandVisserShow.cpp)
    void SloopSounds();
    const TCHAR* WerfWords() const;                  // what E does here, empty while it carries him, nullptr elsewhere
    bool WerfSeat(FTransform& At) const;
    bool SeatAtWerf(double Dt);                      // IslandWerfZit.inl
    void WerfCamera(double Dt,const FTransform& Before,double Angle);
    // The rocket and its launch centre (IslandRaketShow.cpp): Game.space says where every part is.
    FRaketShow Raket;
    bool DressRaket();
    FTransform RaketCabin() const;
    FTransform RaketCabinOf(bool bCapsule,double At,double Aside,double Along) const;
    bool RaketZit(int Friend,FTransform& Seat) const;                    // where a friend sits who is in the rocket or on his way home
    void RaketColumn(double Dt);                     // the smoke that stands in the sky, seen from every island
    double RaketHeard(const FVector& Ear);           // how loud it is there now: the sound comes after the light
    bool RaketRises(double Late=0.) const;           // it goes up, and has been seen by somebody who needs so long to look up
    FTransform RaketSeat(int Which) const;           // 0 his own, 1 beside him: for a friend, or for the dog
    void AnimateRaket(double Dt);
    void RaketYard(double Dt);
    void RaketSounds(double Dt);
    void RaketCamera(double Dt);
    // The space station and the moon (IslandRuimteShow.cpp): Game.ruimte says where everything is.
    FRuimteShow Ster;
    const TCHAR* RuimteWords() const;                // what E does up there, nullptr elsewhere
    FTransform RuimteSled() const;
    void DressNose(bool bNose,double Dt);            // the hat of the rocket
    void AnimateSchijn(double Dt); void SchijnCamera(double Dt,bool bFresh,FVector& Eye,FQuat& Turn,double& Fov);                                   // the great lamps: IslandSchijnShow.cpp
    void AnimateWindhal(double Dt); void WindhalCamera(double Dt,bool bFresh,FVector& Eye,FQuat& Turn,double& Fov); bool SeatInWind(double Dt);      // the hangar where he lies on the wind: IslandWindhalShow.cpp, IslandWerfZit.inl
    void AnimateAarde(double Dt); void AardeCamera(double Dt,bool bFresh,FVector& Eye,FQuat& Turn,double& Fov); bool SeatInEarth(double Dt);           // right through the earth: IslandAardeShow.cpp, IslandWerfZit.inl
    void AnimateRoei(double Dt); void RoeiCamera(double Dt,bool bFresh,FVector& Eye,FQuat& Turn,double& Fov); FTransform DraakSeat(int Which) const; bool RoeiHands(FVector Grip[2],FVector Axis[2]) const;      // the dragon boat (IslandRoeiShow.cpp)
    FTransform ZoefSeat(int Which) const;            // in the little plane: 0 in front, 1 behind
    FTransform RuimteSeat(int Which) const;          // on the sledge: 0 at the handlebar, 1 behind him
    void AnimateRuimte(double Dt);
    void RuimteEvents(double Dt);
    void RuimteCamera(double Dt);
    void AnimateRaces(double Dt);
    void AnimateBridges(double Dt);
    void AnimateLight(double Dt);
    void AnimateCastle(double Dt);
    void DrawPlekScreen();
    void DropShade(FShade& Shade,const TArray<FTransform>& Now,const TArray<float>& Rows,int Among,const TArray<int>* Whose=nullptr);
    struct FTroupe { UInstancedStaticMeshComponent* Body=nullptr; TArray<int> Who; TArray<FTransform> Now,Before; TArray<float> Rows; TArray<uint8> Live; bool bFresh=true; FShade Shade; };
    TArray<FFolk> Folk;
    TArray<FTroupe> Troupes;
    int AddFolk(EFigure Set,int Nth,double X,double Y,double Z,double Heading,double Reach=0.,bool Act=false);
    void AnimateFolk(double Dt);
    void InviteTown();
    // ---- The people of the town (IslandTownsfolk.cpp).
    struct FStall { uint8 Gear=0; FVector At=FVector::ZeroVector; double Heading=0.; };
    struct FHeld { UInstancedStaticMeshComponent* Body=nullptr; TArray<int> Who; TArray<FStall> Fixed; TArray<FTransform> Now,Before; TArray<float> Rows; bool bRigid=false, bSwings=false, bBrolly=false, bWarm=false; FShade Shade; };
    TArray<FStall> Stalls;
    TArray<FHeld> Carried;
    struct FNews { double Over=0., Oops=99., OopsWas=0., WetWas=0., Jump=99., Whistle=99., Horn=99., Bravo=99., HornWas=0., ToastWas=0., NextWave=0., Party=0., Beat=0.; int Note=0, Passes=0; FVector2D At=FVector2D::ZeroVector; bool bUp=false; } News;
    static bool TownReady();
    static bool TownFits();                   // do the pictures with their movements belong to this code? (an import folder left behind = everybody stands with arms wide)
    static FString TownMesh(int Person);
    static int TownCount();
    static bool TownChild(const FFolk& F);
    static bool TownWoman(const FFolk& F);
    void CastTown(FFolk& One,int Nth,int Part=-1);
    void Recast(int Which);
    FFolk& Busy(int Which,int Do,int Hold=-1,int Vehicle=-1);
    FCast TownCast(const FFolk& F) const;
    FGait TownGait(const FFolk& F,uint8 Do) const;
    static bool TownSits(const FFolk& F);
    static bool TownBusy(const FFolk& F);         // does not turn round for him: pushes a swing, takes a picture
    void TownBeat(FFolk& F) const;
    void TownRides(const FFolk& F,FTransform& Place) const;
    void TownNews(double Dt);
    void TownCall();                              // he whistled: whoever is near looks up, and with enough of them it becomes a party
    bool TownPlays(FFolk& F,uint8& Clip,double& Rate) const;
    uint8 TownMood(const FFolk& F,uint8 Clip,double& Nods) const;
    bool TownAnswers(FFolk& F,double Dt,double Dist,bool bFree,uint8& Do);
    void FurnishTown();
    void CarryTown(double Dt);
    // Warm clothes when the land is white: a knitted hat and a scarf, sort by sort of person (IslandTownsfolk.cpp).
    struct FWarm { TArray<uint8> Puts, On; TArray<float> Waits; TArray<TArray<int>> Whose; double Next=0., Was=-1.; int Turn=0, Many=0; } Warm;
    void DressWarm(double Dt); void HideHair(UInstancedStaticMeshComponent* Body,bool bHide); static int WarmFor(int Person); bool WarmNow(int Person) const { return Warm.On.IsValidIndex(Person) && Warm.On[Person]; }
    void GatherBeasts();
    int HeardCries=0;
    // Himself on foot: a boy in a red hoodie, played from the same kind of baked film.
    FTransform HeroWas;
    double HeroIdle=0.; float HeroRows[7]{0.f,1.f};
    void AnimateHero(double Dt,bool Seen);
    // ---- The new hero, the friends of the story and the sea animals (IslandCast.cpp).
    struct FPuppet {
        UInstancedStaticMeshComponent* Body[3]{};     // head, clothes and hat; everybody else is one piece
        UInstancedStaticMeshComponent* Phone=nullptr; double Out=0.; bool bPhone=false;      // in his hand, for a selfie (InHand)
        FTransform Was=FTransform::Identity;
        const void *Clip=nullptr, *Old=nullptr;       // the movement he is in, and the one before
        double At=0., Rate=0., OldAt=0., OldRate=0., Mix=1.;
        float Rows[7]={.3f,1.f,-1.f,-1.f,-1.f,-1.f,0.f};
        bool bSeen=false;
    };
    struct FHerd { UInstancedStaticMeshComponent* Mesh=nullptr; TArray<FTransform> Was; TArray<float> Old; };
    enum class EAnimal2 : uint8 { Dolphin, Whale, Turtle, Clown, Tang, Butterfly, Manta, Crab, Seal, Shark, Whaleshark, Hammerhead, Count };
    struct FEnsemble {
        FPuppet Hero, Friends[7], Spacemen[2];
        island::Look Worn;
        bool bDressed=false, bMissing=false, bSea=false, bAway=false;   // bAway: he was out of sight, and comes back without a blend
        uint32 Tried=0;
        int Cheers=0;
        double Time=0., Step=0., Stroke=0., Cheer=0., Dance=0., Pose=0., Tilt=0., Behind=0., Pod=0., NextSong=0., PoseV=0., TiltV=0., Beside=0.; FTransform BesideAt=FTransform::Identity;
        double Face[7]{}, Greet[7]{}, Clock[7]{0.,1.3,2.1,.6,3.4,.9,1.8};
        struct FNeck { double Spin=0., Aside=0., Up=0.; bool bTurns=false; } Necks[7];         // how his friends look at him, and turn round to him
        FHerd Herds[int(EAnimal2::Count)];
    } Cast2;
    // ---- Playing together (IslandSamenGame.h): the line, the friends as they are drawn, what they do with each other, and the screens.
    TSharedPtr<struct FSamen> Samen;
    island::Gedaan SamenDeeds;          // the picture book of what they did with two (IslandSamenBoekShow.cpp)
    void SamenDeed(int Which,int Who);
    void SamenBook(double Dt); void SamenWall(double Dt); bool SamenPats(FVector& Head) const; bool SamenLift(FName Lift,double& Above) const;      // a friend is in this lift, so much higher than he is himself
    void SamenPlak(int Which); void SamenWishes(double Dt);      // out of the picture book: one press and the two of them go and do it
    void SamenFilm(int Count,double X,double Y,double Behind,double Late,double Shake,double Lost);
    void SamenStill(TFunctionRef<double(const TCHAR*,double)> Tune);
    void SamenHear(double Dt);
    void SamenSend(double Dt);
    void SamenDress(FPuppet& One,const island::samen::Face& L,int Held=0);      // Held: in which of the three suits (HeldVan)
    void SamenGarage(FRig& Rig,int Model);
    bool SamenWalk(FSamen& S,int Which,double Dt);
    void SamenShow(double Dt);
    void SamenRide(FSamen& S,int Which,const FVector& Went,double Dt);
    void BrowseSamen(int Step,bool bYes,bool bBack,bool bClick);
    void SamenLoud();                                            // the engine of the friend who is heard best
    void SamenPress();
    void SamenOff();
    int SamenView(class APlayerController* PC,double Dt);        // the small button on the left of a pad: 1 tapped (his clothes), 2 held (Samen)
    void SamenBank(double Dt);                                 // two halves of one screen (IslandSamenBank.h)
    void SamenYes();
    void SamenWheel(double Dt);                                // changing places with whoever sits beside him
    void SamenGives(int Who);
    void SamenSwaps(const island::samen::Event& E);
    void SamenGo(int Who);
    void SamenCall(int Who);
    void SamenRace(int Arena1);                                // he wants to race with them, there
    void SamenMeets();                                         // the race that is on
    void SamenNote(int Who,int Sort,double Life);
    // The games for all of them together (IslandSamenPretShow.cpp): he asks for one, and what the server says about it.
    double HeroTall=1.;                                    // how many times as big as the boy he is drawn: his father is 1.28, with the head of a grown-up
    double HeroGrow=0.;
    void SamenFun(int Sort1);
    FVector SamenFar(const island::Pose& From) const;
    void SamenGather(const FVector& Middle,double Yaw,bool bOnFoot);
    void SamenStory(double Dt);                            // the mission that they do together, and the call that both of them have
    bool SamenLed(FVector& At,double& Reach) const;        // where the story leads him when he is not alone
    uint8 SamenNear2() const;                              // who sits with him
    bool SamenGathered() const;                            // there is somebody else
    bool SamenSecret(int Who) const;                           // he hides from him: no arrow and no map tells where
    void SamenRomp(double Dt);
    // Something with two on foot (IslandSamenHandShow.cpp): a hug, dancing, a piggyback, a ball. U beside a friend opens the row of pictures.
    void SamenHands(double Dt);
    void SamenWords(double Dt);                                     // what everybody's own things tell each other
    bool SamenRow(int Step,bool bYes,bool bBack,bool bClick);
    void SamenBall();
    void SamenGreets();
    // IslandSamenKijk.cpp: "look over there!"
    bool SamenTap(APlayerController* PC,double Dt); void SamenPoint(); void SamenSpot(int Who,const FVector& At); void SamenPoints(double Dt); bool SamenShows() const;
    bool SamenRowOpen() const;
    void SamenBeams(double Dt);
    void SamenChest(double Dt);
    void SamenChestAway(); double SamenTall(int Who,double Usual) const;      // the chest with two locks (IslandSamenSchatShow.cpp)
    bool SamenGuise(int Which,int What1,const FVector& At,double Yaw,double Pace,double Dt);
    double SamenNear(const FVector& At,double Reach,double& Pan) const;
    void SamenPlop(const FVector& At,int Who);
    void SamenFeet(FSamen& S,int Which,double Dt);
    void SamenDog(FSamen& S,int Which,double Dt);
    void SamenWalkies(island::samen::State& M) const;
    void SamenNews(double Dt);
    void SamenClap(int From,int To);
    void SamenTells(double Dt);
    void SamenPieces();
    void SamenBuild(const island::samen::Event& E);
    void SamenUnbuild(int Who);
    bool SamenSeat(int Host,int Place,FTransform& Where) const;
    FTransform SamenBody(int Who) const;                       // the ride of one of them, or of himself, as it hangs in its springs
    FVector SamenLooks(const island::samen::State& M,const FVector& From,double Yaw) const;      // what somebody looks at, centimetres
    bool SeatAtFriend(double Dt);
    // IslandSamenPodium.cpp: after a race with friends
    FTransform SamenStage() const; bool SamenOnStage(int Who,FTransform& Place,int& Nth,int& Many) const; bool SamenAgain() const;
    bool SamenCheers(double Dt); void SamenCheer(FPuppet& One,int Nth,int Many,const FTransform& Place,double Dt,int Friend=-1); void SamenPodium(double Dt);
    void SamenBot(int Slot,island::samen::State& M,double Dt);
    int HeroClip() const;                                      // which of the clips of his figure is playing (IslandCast.cpp)
    void HangWheels(FRig& Rig,int Model);                      // the wheels of its own that a body has (IslandGarage.cpp)
    TSharedPtr<struct FSharkShow> SharkShow;          // the sharks: IslandSharks.h thinks, AnimateSealife draws
    UInstancedStaticMeshComponent* CastMesh(const TCHAR* Path,int Count,float Cull);
    // ---- His dog (IslandPetShow.cpp): Game.pet thinks, Paws moves the legs, this is what is drawn and heard.
    island::paws::Dog Paws;
    struct FPetShow {
        UInstancedStaticMeshComponent *Body=nullptr, *Chute=nullptr, *Heart=nullptr;
        FTransform Was=FTransform::Identity, ChuteWas=FTransform::Identity;
        FVector Stood=FVector::ZeroVector;
        TArray<float> Rows;                           // the bones of the picture before
        int Breed=-1, Collar=-1, Space=-1, Barks=0, Splashes=0, Shakes=0, Coins=0, Hearts=0, Next=0;
        double Sole=0., Soak=0., Wet=-1., NextRing=0., Fresh=0.;
        bool bMissing=false, bSeen=false, bHome=false, bNew=false;      // bNew: they met for the first time just now
        double Ready=0., Quiet=0., Near=0.; uint32 Told=0;
        static constexpr int Most=8;
        static constexpr double Lasts=1.5;           // seconds that a heart is there
        struct FHeart { FVector At=FVector::ZeroVector; FTransform Was=FTransform::Identity; double Age=99., Lean=0.; } Rising[Most];
    } PetShow;
    UInstancedStaticMeshComponent* PetThing(const char* Id,int Count,float Cull);
    bool DressPet();
    void FurnishPet();
    void PetSound(ESound Which,double Gain,double Rate);
    void AnimatePet(double Dt);
    void PetHearts(double Dt);
    void PetTalk(double Dt);
    // The gulls on the beach and the quays (IslandGullShow.cpp): Game.gulls flies them.
    struct FGullShow { UInstancedStaticMeshComponent* Body=nullptr; TArray<float> Bent; TArray<FTransform> Now, Was; int Rose=0, Place=-1; double Cry=0.; bool bTried=false, bSeen=false; } GullShow;
    void AnimateGulls(double Dt);
    // The dinosaurs (IslandDinoShow.cpp): Game.dinos moves them. Things: melon, egg, egg with cracks, shell, its lid, the doors.
    struct FDinoShow {
        UInstancedStaticMeshComponent *Body[island::dino::BreedCount]{},*Thing[6]{};
        TArray<float> Bent; TArray<FTransform> Now[island::dino::BreedCount],Was[island::dino::BreedCount],ThingWas[6]; int Rest[6]{};
        bool bTried=false,bSeen=false,bNew=true,bRiding=false; int Heard=0,Seated=-1; uint32 Told=0; double Quiet=0.,Glow=0.,Arms=0.,NextFlame=0.,NextMist=0.,NextAsh=0.,NextFord=0.,Crackle=0.,Love=0.; bool bFord=false; float HisRow=-1.f;
        island::DinoView View; FVector From=FVector::ZeroVector; FQuat FromTurn=FQuat::Identity; double FromFov=76.,HandX=0.,HandY=0.,In=0.;
    } DinoShow;
    UInstancedStaticMeshComponent* DinoThing(const TCHAR* Id,int Count,float Cull);
    bool DressDinos();
    void AnimateDinos(double Dt);
    FZuidShow ZuidShow; void AnimateZuid(double Dt); void GrowReef(const FVector& Eye); void ShyClams(const FVector& Me,double Dt,TFunctionRef<void(const FVector&,double)> Clop); void GrowBloom(const FVector& Me,double Dt); void LightJungle(const FVector& Me);          // the warm half: IslandZuid.cpp
    TArray<FVector> DinoFires; FVector DinoSpray=FVector::ZeroVector;      // torches, and where the falls come down (IslandDino.inl)
    void DinoFire(double Dt);
    void DinoThings(double Dt,bool bNew);
    void DinoSounds(double Dt);
    void DinoTalk(double Dt);
    bool DinoSeat(FTransform& At) const; bool DinoZit(int Friend,FTransform& Seat) const;      // and a friend up there, as his figure stands (IslandSamenShow.cpp)
    bool SeatAtDino(double Dt);
    // The animals he rides on (IslandDierenShow.cpp, IslandDierenGast.inl): Game.dieren moves them.
    struct FDierShow {
        UInstancedStaticMeshComponent *Body[island::Dieren::Count]{},*Egg[4]{}; TArray<float> Bent; FTransform Was[island::Dieren::Count],EggWas[4]; bool bWas[island::Dieren::Count]{};
        bool bTried=false,bAny=false,bSeen=false,bNew=true,bStil=false; int Heard=0,Bent0=0,Beats=0,Breath=0,Snuffelt=-1; double Love=0.,Arms=0.,NextWake=0.,HandX=0.,HandY=0.,Groet=0.,Wei=0.,Vlinder[2]={0.,0.},VlinderBij[2]={0.,0.},VlinderRust[2]={25.,70.},VlinderKijk[2]={0.,0.},VlinderDaar[2]={9.,9.}; float HisRow=-1.f; uint32 Told=0; TArray<FVector4> Flits; int Nep=-1; double NepOpzij=7.;
        island::DierenView View;
    } DierShow;
    bool DressDieren();
    void AnimateDieren(double Dt);
    void DierenEgg(bool bNew);
    FVector DierOpDak() const; void DierDaken() const;
    void DierenSounds(double Dt);
    bool DierZee(int Who,FTransform& At,double& Stroke) const;
    bool DierenSeat(FTransform& At) const;
    bool SeatAtDier(double Dt);
    void DierenCamera(double Dt,const FTransform& Before,double Angle);
    // Foxes, deer, otters, birds and whoever walks along with him (IslandDierenWild.cpp moves them, IslandDierenWildShow.cpp draws them),
    // and the animals of whoever plays along. The part "samen" fills DierVrienden for every picture and sends what DierVerteld says.
    TSharedPtr<struct FWildShow> WildShow;
    void AnimateWild(double Dt);
    void WildStem(int Which,bool bSoft,const FVector& At);
    void DierVlinder(int Nth,double Time,FVector& At,FVector& Ahead,double& Flap);      // whoever stands still gets a butterfly on his hand, and the next one on the nose of his dog (IslandAir.cpp)
    TSharedPtr<struct FDierSpoor> DierSpoor; void DierenSpoor(double Dt);        // their footprints (IslandDierenSpoor.cpp)
    TSharedPtr<struct FDierAppel> DierAppel; void DierenAppel(double Dt);        // the crate, and the apple in his hand and in the air (IslandDierenVoerShow.cpp)
    bool VlinderKomt() const;                                   // it is on its way: he holds up his hand (IslandCast.cpp)
    void VlinderTijd(double Dt); bool VlinderPlek() const;      // a rare present: when it comes, how long it stays, and only in the grass by day
    int DierGroet(const FFolk& F,double Dist,bool bChild);      // he rides past on an animal: what somebody in the street does (IslandTownsfolk.cpp): 0 nothing, 1 cheers, 2 takes a picture, 3 jumps, 4 waves
    class UInstancedStaticMeshComponent* DierDing(const TCHAR* Id,float Cull);
    struct FDierVriend { int Who=0,Soort=0; uint32 Vlag=0; FVector At=FVector::ZeroVector; double Yaw=0.,Speed=0.,Pitch=0.,Size=1.,Age=0.; };
    TArray<FDierVriend> DierVrienden;
    bool DierVerteld(int Nth,FDierVriend& Mine) const;
    bool DierZit(int Who,FTransform& Seat) const;
    bool DierAchterop(int Who) const;
    bool SeatOnLine(double Dt);                               // on what he drew himself (IslandPotloodShow.cpp says where)
    void DinoCamera(double Dt,const FTransform& Before,double Angle);
    // The winter village, the gold town and what goes between them (IslandDorpShow.cpp): Game.dorp moves it.
    FDorpShow DorpShow;
    bool DressDorp(); void AnimateDorp(double Dt); void DorpFires(double Dt); void DorpSounds(double Dt);
    const TCHAR* DorpWords() const;                  // what E does here, empty while it carries him, nullptr elsewhere
    bool SeatAtDorp(double Dt); void DorpCamera(double Dt,const FTransform& Before,double Angle);
    // The long adventure: the volcano from inside and what follows it (IslandTochtShow.cpp): Game.tocht moves it.
    TSharedPtr<struct FTochtShow> TochtShow;
    bool DressTocht(); void AnimateTocht(double Dt); void TochtLicht(bool Binnen,bool Zaal,double Dt); void TochtVuur(double Dt,bool Binnen,bool Zaal); void TochtGeluid(double Dt,bool Binnen,bool Zaal);
    const TCHAR* TochtWords() const;
    TSharedPtr<struct FHeldShow> HeldShow; bool DressHeld(struct FHeldShow& S); void AnimateHeld(double Dt); void HeldGeluid(double Dt,const FVector* Fist); bool HeldStands(FTransform& Place,double Dt); bool HeldFists(FVector* Out,int Who=-1) const; int HeldSide(int Who=-1) const; int HeldWorn=0;      // his three suits: IslandHeldShow.cpp
    // The suits of his friends (IslandHeldVriend.cpp): what is told of them, which clothes that gives, and how they are drawn. Who: -1 himself.
    bool MateHeldFists(int Who,FVector* Out) const; int MateHeldSide(int Who) const; bool MateHeldBot(int Who,int Which,FTransform& Out) const;
    TSharedPtr<struct FHeldVrienden> HeldMaat; void HeldSamen(double Dt); int HeldVan(int Friend) const; bool HeldAnders(int Friend,int Staat); void HeldAnderen(double Dt); void HeldHoort(const struct FHeldWie& W,struct FHeldShow& S,double Dt); void HeldKlinkt(ESound Which,const FVector& At,double Gain,double Reach,double Rate=1.,double Late=0.); struct FHeldWie HeldIk() const; void HeldTeken(const struct FHeldWie& W,struct FHeldShow& S,double Dt,bool bShown);
    // What he wears of them and how they come on (IslandHeldKleed.cpp), and where he chooses them: on the wheel under Kleren, and in the dressing room (IslandHeldKast.cpp).
    static constexpr int HeldKleuren=6; struct { int Kleur[3]{}; int Laatst=1; bool bSnel=false; } HeldKeus;      // his colours for each; the one he had on last; and that is what the arrow to the right puts on
    static FLinearColor HeldVerf(int Which,int Set,int Part); int HeldMark() const; int HeldStaat() const; bool HeldKleed(island::Look& L) const; const void* HeldPart(int Piece) const; float HeldHaar(float Else) const; void HeldTint(int Piece,FLinearColor* Tint) const; static const void* HeldPart(int Staat,int Piece); static float HeldHaarVan(int Staat); static void HeldTint(int Staat,int Piece,FLinearColor* Tint);
    bool HeldBot(int Which,FTransform& Out,int Who=-1) const; void HeldStukken(const struct FHeldWie& W,struct FHeldShow& S,double Dt); void HeldLantaarn(const struct FHeldWie& W,struct FHeldShow& S,double Dt,bool bOp); void HeldVertoon(const struct FHeldWie& W,struct FHeldShow& S,double Dt,TFunctionRef<void(int,const FTransform&,const FLinearColor&)> Zet,TFunctionRef<void(const FVector*,int,double,const FLinearColor&)> Lijn);
    void HeldTrek(int Which); void KastPick(int Which); bool HeldOwns(int Sort,int Index) const; FString HeldTell() const; void HeldRead(const FString& Text); UTexture2D* HeldFoto(int Which); void HeldProef(int Which,int Set,double Aan); TSharedPtr<struct FHeldPoppen> Poppen; void HeldPoppen(); void HeldPopStand(TArray<FTransform>& Bot) const; void KastOpen(); TSharedPtr<struct FHeldHond> HondKaap; void HeldHond(double Dt,const island::paws::Stance& At,const FTransform& Now,const FTransform& Was,bool bSeen);
    TSharedPtr<struct FTochtReisShow> ReisShow; bool DressReis(); void AnimateReis(double Dt); void ReisSpat(double Dt); void ReisGeluid(double Dt); bool TochtZit(int Friend,FTransform& Seat) const; void TochtProef(int Kind,double S);      // the journey after it (IslandTochtReisShow.cpp)
    bool SeatInTocht(double Dt); void TochtCamera(double Dt,const FTransform& Before,double Angle); void TochtUit();
    // Tiny and gigantic (IslandKleinShow.cpp): Game.klein moves it.
    TSharedPtr<struct FKleinShow> KleinShow; FKleinShow& KleinShow1();
    void AnimateKlein(double Dt); void KleinBaan(double Dt); void KleinDieren(double Dt); bool KleinFilm(const FString& Word,double Value,double Second); const TCHAR* KleinWords() const; double KleinTall() const;
    void KleinHuis(double Dt); void KleinTuin(double Dt); void KleinTrein(); void KleinInHand(int Friend,FTransform& Place) const; void KleinReus(double Dt); void KleinWijk(FTransform& Who); void KleinDuwt(bool& bGoes,FTransform& Ship);
    bool KleinHoudt(int Who) const; void KleinPalm(double Dt);
    bool SeatAtKlein(double Dt); void KleinCamera(double Dt,const FTransform& Before,double Angle);
    TSharedPtr<struct FRegieShow> RegieShow; void CrewRegie(); bool DressRegie(); void AnimateRegie(double Dt); void RegieSounds(double Dt); void RegieMurals(bool bShown); bool RegieStand(FVector& From,FVector& To) const; const TCHAR* RegieWords() const;      // the hidden director (IslandRegieShow.cpp)
    bool SeatAtRegie(double Dt); void RegieCamera(double Dt,const FTransform& Before,double Angle);
    bool Goodnight(bool bPressed); bool Dusk(); bool Goodbye() const; void Evening(double Dt); int EveningCuts=0,Trips=0;      // "tot morgen" (IslandMorgen.h): true while he does not go yet
    void Perform(FPuppet& One,const void* Which,double Frame,double Dt,double Fade);
    // ---- He comes alive (IslandAlive.cpp): his clips put together anew every picture, and what he does by himself.
    TSharedPtr<struct FHeroAlive> Alive;
    void Enliven(FPuppet& One,int Clip,double Frame,double Speed,double Dt,double Fade,const FTransform& Body,bool bRides);
    bool Whimsy(double Dt,double Speed,bool bStanding,int& Clip,double& Frame,double& Fade);
    template<class TStance,class TBody> void HandsBusy(int Doing,const FTransform& Body,double Real,double Dt,bool bRides,bool bUpright,TStance& S,TBody& Bones);
    // Two at once (IslandDuo.h): a high five, a hug, dancing, hand in hand, a piggyback, a ball, a swing, a picture together. Fill it every picture.
    struct FTwo {
        island::EDuo What=island::EDuo::None; double T=0.;     // seconds since it began
        bool bFirst=true;                                      // he asked, he carries, he throws, he pushes
        FTransform Other=FTransform::Identity;                 // the figure of the other one, as given to Stand; its scale is how big they are
        bool bPlaced=false; FTransform Own=FTransform::Identity;      // for himself: where he is drawn (DuoAt of what duo::Places said)
        FVector Ball=FVector::ZeroVector; bool bBall=false;    // where the ball really is, centimetres, when it is not where duo::BallAt has it
    } HeroDuo;
    static island::duo::Spot DuoSpot(const FTransform& Figure);      // from a figure to a place, and back
    static FTransform DuoAt(const island::duo::Spot& Where);
    static FVector DuoLooks(const FTwo& Two,const FTransform& Body);       // what they look at
    bool BackOf(int Who,const FTransform& Figure,double Big,FTransform& At) const;      // hanging on the back of that figure as it was drawn last (-1 = himself); Big: how big who hangs there is
    bool HeroTogether(int& Clip,double& Frame) const;
    // Somebody else with his body made as alive as he is (for IslandSamenShow.cpp): call it instead of Perform, before Stand. Who: 0 to 7.
    struct FMateDoes {
        int Clip=0; double Frame=0., Fade=.2;                  // an EClip, 30 a second
        double Speed=-1.;                                      // over the ground, metres a second; below zero: his feet have nothing to do with it
        bool bGround=true;                                     // he stands on something
        const double* Saddle=nullptr;                          // he sits: ahead, right, up in metres and degrees back, as SeatOf gives them
        bool bStands=false;                                    // or stands there at the helm: as SeatOf says
        const char *Ride=nullptr, *RideBody=nullptr; double Steers=0.;      // and has the wheel of this model in his hands: Model::id and Model::body
        double Rolled=0.;                                      // how many metres that has rolled (FRig::Wagen.Roll), for his feet on its pedals
        double Front=0.; bool bFront=false;                    // how far its front wheels are drawn turned, degrees: his hands go along with the bars
        const FGuestSpot* Guest=nullptr;                       // or he sits beside, behind or with whoever drives: GuestOf. Saddle and Ride are then not needed
        const FVector* Looks=nullptr;                          // at what, centimetres
        FTwo Duo;                                              // with somebody else
        double Tall=1.;                                        // how big: give Body the same scale
        double Arms=0., Joy=0.;                                // his arms in the air while he sits, and how wide he laughs (0 to 1)
        const island::duo::Hold* Grips=nullptr;                // what he has in his hands, standing: where his palms are, in the world
    };
    // ---- The people close to him have a body of their own as he has (IslandVolkShow.inl). Picked once a picture, before AnimateFolk moves them; drawn after it.
    struct FNearby { int Who=-1, Person=-1, Holds=-1, Warm=-1; FPuppet Body; FTransform At=FTransform::Identity; TSharedPtr<struct FVolkShown> Life; };
    TArray<FNearby> Nearby; int VolkMost=8;                    // so many at once; fewer when two play on one PC
    TArray<TSharedPtr<struct FVolkShown>> FriendLife;
    struct FWithTown { island::EDuo What=island::EDuo::None; double T=0.,Off=-1.; int Who=-1, Times=0; island::duo::Spot Him,Them; FTransform Theirs=FTransform::Identity; FTwo Does; } WithTown;      // what he does with one of them
    void PickVolk();
    // The people who live in the towns: IslandBurgers.h, shown by IslandBurgersShow.inl.
    struct FBurgLeaf { TObjectPtr<UStaticMeshComponent> Hole, Wing, Panel; int Spot=-1; bool bShown=false; };
    struct FBurg { island::Burgers Live; TFuture<std::shared_ptr<island::Burgers::Plan>> Coming; TArray<int> Pool[7], Who, Dog; TArray<double> Till; TArray<int> Ajar; TArray<FBurgLeaf> Leaves; int Without=0, Brollies=0; bool bAsked=false;
        struct FSeen { int Id; double Big,Went,Waits,Aside=0.,Goes=0.; }; TArray<FSeen> Hall; int HallPlace=0; bool bHall=false; } Burg;      // Hall: the public of the ship's stages (IslandToneelVolk.inl)
    // The artists on the squares: IslandArtiest.h, put down by IslandArtiestPlek.inl, shown by IslandArtiestShow.inl.
    struct FArtiest {
        enum class EWhat : uint8 { Juggles, Plays, Golden, Soaps }; EWhat What=EWhat::Juggles;
        FVector At=FVector::ZeroVector, Hat=FVector::ZeroVector; double Yaw=0.; int Who=-1, Person=-1; TArray<int> Crowd;      // metres; Who: in Folk; Person: of the statue
        UStaticMeshComponent* Brim[3]{}; UInstancedStaticMeshComponent* Body=nullptr; bool bTried=false, bOut=true, bLay=false;
        enum class EStage : uint8 { Rests, Plays, Bows, Oops }; EStage Stage=EStage::Rests; double T=0., Tipped=99., Clap=0.;
        FVector Ball[5]{}, Goes[5]{}; bool bBall[5]{};                      // the balls when he has dropped them
        uint8 Do=0, Was=0; double Frame=0., Froze=0., Blend=1., Face=0., Near=0., Unseen=0., Alive=0., Woke=99., Hop=0.; float Rows[4]{}; int Pose=0; FTransform Stood; bool bStood=false;      // the statue
    };
    struct FArtiesten { TArray<FArtiest> All; UStaticMeshComponent* Ball[5]{}; UStaticMeshComponent* Coin=nullptr; int Tips=-1; UStaticMeshComponent* Soap[island::artiest::Bubbles]{}; island::artiest::Bubble Bubble[island::artiest::Bubbles]; int Row=0, Popped=0; double RowLeft=0.; } Artiesten;
    // On rugs in the grass, and with kites (IslandBuiten.inl, IslandBuitenShow.inl).
    struct FKite { int Who=-1; double Luck=0.,Out=1.; UProceduralMeshComponent* Sail=nullptr; UProceduralMeshComponent* Line=nullptr; bool bMade[2]{}; };
    struct FBuiten { TArray<int> Folk; TArray<FKite> Kites; TArray<FVector> Tags; double Laugh=3.; } Buiten;
    void StepBuiten(double Dt); static bool OnRug(const FFolk& F);
    void StepArtiesten(double Dt); void StepGolden(FArtiest& One,double Dt,double Dist,bool bSeen); static bool OnStage(const FFolk& F); void StepBubbles(double Dt); void PopBubble(int Nth,bool bHis);
    void HouseBurgers(); void Another(int Id,const TArray<int>& Others); void HouseHall(); bool HallFolk(double Dt,int Place,bool bCome,double Joy,double StageX); void AskBurgers(); void TakeBurgers(); void StepBurgers(double Dt); static float TuneBurgers(); int DressBurger(int Kind,uint32 Luck); void UndressBurger(int Id);
    void LiveVolk(double Dt); bool VolkWears(int Slot,int Part,const TCHAR* Path); static const TCHAR* VolkHolds(int Person,int What); void InHand(FPuppet& One,const FTransform& Now,bool bSeen); bool Selfies() const;
    bool LiveFriend(int Which,FPuppet& One,int Clip,double Frame,const FTransform& At,double Aside,double Up,double Away,bool bSpeaks,double Dt);
    int TownFriend(island::EDuo& What) const;                  // who would join in with him now, and in what
    const TCHAR* TownWords() const;
    void TownJoins(island::Control& Input);
    void StepWithTown(double Dt);
    void EnlivenMate(int Who,FPuppet& One,const FMateDoes& Does,double Dt,const FTransform& Body);
    // ---- The fair and the games for two (IslandSpel.h, IslandSpelShow.cpp).
    TSharedPtr<struct FSpelen> Spelen;
    bool SpelRides(int Who) const;                              // that friend sits in a ride of the fair: he is drawn there
    bool SpelSits(int Who,FPuppet& Body,double Grown,double Dt,FTransform& Place);
    void SpelLooks(double Dt); const FVector* HeroLooks=nullptr; double HeroJoy=0.;      // whom he looks at, centimetres, and how wide he laughs
    void SpelShow(double Dt);
    void SpelPhoto(double Dt);
    void SamenHopSound(const FVector& At,int Who);
    // ---- The play meadow opposite the fair (IslandSpelWeide.h; built by IslandSpelWeide.inl, moved by IslandSpelWeideShow.cpp).
    struct FWeideParts {
        UStaticMeshComponent *Ball=nullptr,*Handle=nullptr,*Rubber[2]={},*Board=nullptr,*Plank=nullptr,*Disc=nullptr,*Thrown=nullptr,*Squirt=nullptr,*Water=nullptr,*Knot=nullptr,*Pails[2]={},*Small[2]={};
        TArray<UStaticMeshComponent*> Pins[3],Hats; TStrongObjectPtr<UStaticMesh> Faces[3]; UStaticMeshComponent *Swing=nullptr,*Cushion=nullptr,*Suit[6]={}; UInstancedStaticMeshComponent* Rope=nullptr; int BallWall=-1,PinWalls=-1;
    } WeideParts;
    TSharedPtr<struct FWeideShow> Wei;
    // ---- The kart track (IslandSpelKart.h, drawn by IslandSpelKartShow.cpp).
    TSharedPtr<struct FKartShow> KartLook; void KartLoads(); void KartShow(double Dt); void KartTips(int Who,FVector& Stands,FRotator& Turned) const;
    void WeideShow(double Dt); void WeideSounds(double Dt); bool SeatAtWeide(double Dt); bool WeideSits(int Who,FPuppet& Body,double Grown,double Dt,FTransform& Place);
    void WeideCamera(double Dt,const FTransform& Before,double Angle); bool WeideLeft(); bool SpelBot(int Slot,island::samen::State& M,double Dt); void SpelRobotPlays(island::Control& C,int What,int Side,double Dt); bool WeideGuest(int Nth,FTransform& At,float& RowA,float& RowB,float& Blend) const;
    const island::duo::Hold* HeroGrips=nullptr; bool HeroLoose=false;       // what he has in his hands on such a toy; and his feet go where the toy has them
    // One picture of two at once, for whoever decides who, what and when (IslandSamen*): it sets HeroDuo, fills Does.Duo of the other one and gives
    // the place of their figure (for EnlivenMate and Stand). bFirst: he himself asked (carries, throws, pushes). HeThen, OtherThen: where both
    // stood when it began; OtherNow: where they are now by themselves; Which: their number for EnlivenMate. Off: seconds since they let go, below zero = not yet.
    void DuoStep(island::EDuo What,double T,bool bFirst,int Which,const island::duo::Spot& HeThen,const island::duo::Spot& OtherThen,const island::duo::Spot& OtherNow,FMateDoes& Does,FTransform& Theirs,double Off=-1.);
    island::duo::Spot DuoHere() const;                         // where he himself stands now
    TArray<TSharedPtr<struct FMateAlive>> Mates;
    bool HeroGrip(FVector& At,FVector& Axis) const;            // where he holds something, centimetres, and which way that stands
    bool MateGrip(int Who,FVector& At) const;                  // the open hand of a friend who carries somebody, as it is drawn, centimetres
    bool HeroCrown(FVector& At,FQuat& Turn) const;             // his head as it is drawn: where it turns on his neck, centimetres, and how it is turned (x to his left, y ahead)
    void HeroPuts();                                           // both hands down before him: out of the toy box
    FVector HeroBall(const FVector& True) const;               // the ball he throws: in his hand at first
    bool Curious(double Dt,FVector& At);
    double HeroSpin(double Dt);
    void HeroWeighs(double Dt,double Speed,bool bFeet,double Lift,double& Yaw,double& Z,double& Pitch,double& Roll);
    template<class FBones,class FGround> void HeroTell(const FBones& Bones,const FTransform& Body,const FGround& Ground,bool bFree,double Dt);     // films only: how far a foot slides
    void HeroForgets();
    FString FilmName() const; double FilmKey(const TCHAR* Key,double Else) const;
    void TogetherOnFilm(FPuppet& One,island::EDuo What,double Big,double Dt); void Understudy(double Dt); FPuppet Extras[3];          // films only: somebody who goes along (IslandMaatTest.cpp)
    void MeetOnFilm();
    int MirrorPose(double Dt,double& Frame,double& Fade);
    void MirrorRoom(bool bShow);                 // the dressing room round him: walls, a curtain, clothes on a rail
    static constexpr double MirrorFloor=8.;      // it stands this much above the stage of the showroom, centimetres
    bool HeroSheet();                                      // the sheet with his bones: made when somebody needs it
    bool Wired(const UInstancedStaticMeshComponent* Piece,const UTexture2D* Card) const;
    void Wire(UInstancedStaticMeshComponent* Piece);
    void HeroCalls();
    void Stand(FPuppet& One,const FTransform& Now,bool bSeen);
    void DressHero();
    void AnimateSpacemen(double Dt);
    void HangSuits();
    bool AnimateCast(double Dt,bool Seen);
    bool SeatOf(FTransform& Place,bool& bWheel,bool& bStands,double* Saddle=nullptr) const;       // Saddle: ahead, right, up in metres and how far he leans back
    static FTransform SeatAt(const char* Id,const double* Saddle,bool bStands,double Tall,const FTransform& Ride);      // the figure of whoever sits there, Tall times as big as the boy
    static bool SeatIn(const island::Model& Type,double* Saddle,bool& bWheel,bool& bStands);      // the same for any model: ahead, right, up in metres and degrees back
    bool SaddleOf(double* Saddle) const;
    FTransform HeroHops(const FTransform& Place,bool bSits,double Dt);         // from the ground into his seat and back, instead of all at once
    bool HeroHopping() const;
    // Somebody else in a ride: who sits beside, behind or with whoever drives (IslandGuests.h). Place: 1 beside or behind, 2 and 3 the back seat.
    static bool GuestOf(const island::Model& Type,int Place,FGuestSpot& Spot);        // false: no room
    static FTransform GuestAt(const FGuestSpot& Spot,const FTransform& Ride);         // where his figure stands (for Stand), Ride: the body of the ride, as RideBody gives it
    void GuestHero(const FGuestSpot& Spot,const FTransform& Ride,double Dt,bool bSeen=true);      // he himself goes along: call it instead of his own ride
    const FGuestSpot* HeroGuest=nullptr;
    void SitHero(const FTransform& At,bool bWheel,double Arms,double Dt,bool bSeen=true);      // on something that is no ride of his own (IslandParkGuests.inl)
    double HeroArms=0.;                                    // how far his arms are up while he sits there
    void HeroFloats(int Clip,const FTransform& At,double Fade,double Dt);      // and without a seat: on the wind, through the earth (IslandWerfZit.inl)
    FTransform RideBody() const;                           // what he sits on, as it hangs in its springs and leans
    void PoseRides(double Dt);                             // what leans, sinks and turns with him, before he is put on it (IslandPerks.cpp)
    void AnimateFriends(double Dt);
    void AnimateSealife(double Dt);
    void DrawHerd(EAnimal2 Kind,const TArray<FTransform>& Now,const TArray<FVector2f>& Lines,float Shade=1.f);
    void Scare(const FVector2D& At,double Reach);
    USceneComponent* Tender=nullptr;
    USceneComponent* Rope=nullptr;
    USceneComponent* Strobe=nullptr;
    double HornEcho=0.;
    double NearbyCar=0., NearbyPlane=0., Passing=0., Birds=0., Boats=0.;

    island::Vehicle LastRide = island::Foot;
    bool bTest = false, bReel = false;
    // The test can keep everything that was heard: stereo, 48 kHz, 16 bit, in Saved/Screenshots/Tape.raw.
    bool bTape = false;
    TArray<uint8> Tape;
    // With the tape, three more tracks for measuring: her voice, and everything else left and right, before the soft knee.
    TArray<uint8> Stems;
    int64 TapeSamples=0;                      // 48000 a second (klank::Rate)
    int32 ReelFrame=0,ResumeFrame=0;
    TArray<uint8> ReelAudio;
    FString ReelDir;
    bool Recording() const;
    int32 TestStage = 0, InputFrame = 0;
    int32 InputTestLength() const { return bReel?60:756; }
    void CheckInput(island::Control& Input);
    // The toy box through the same real keys, mouse and pad (IslandMaking.cpp).
    void CheckMaking(int32 Step,const island::Control& Input,TFunctionRef<void(FKey,bool)> Button,TFunctionRef<void(FKey,float)> Axis,TFunctionRef<void(bool)> Expect,TFunctionRef<void(int32)> Point);
    // -IslandRail (IslandRailTest.cpp): the railway and the launch centre through the real controls.
    void RailTest();
    // -IslandHand (IslandHandTest.cpp): every screen opened and shut through the real controls.
    bool HandTest(); bool BroersTest();          // BroersTest: IslandSpelersBroers.cpp
    // -IslandPlay (IslandSession.cpp): an ordinary game, played by the machine, to measure how even the frames are.
    void PlaySession(double Dt);
    // IslandReady.cpp: the clock of the picture, and a dark curtain until what he is about to see is there.
    island::Metronome Rhythm;
    void KeepTime();                                     // the beat of this screen, and the limits that go with it
    bool PlaceReady(double Real) const;
    void WatchCurtain(double Real);
    bool bWaking=false; double Waking=0.;                // the very first pictures are for the card alone
    void Rouse(double Real);
    void FetchCast();                                    // everybody's clothes and heads, before anybody asks for them
    // IslandTitle.cpp: the painted island while everything is built, then the name of the game over the real one.
    // Stage: 0 the painting, 1 the title, 2 the star closes, 3 behind it he is brought home, 4 it opens, 5 all over.
    struct FTitle { int Stage=5; double Age=0., Load=0., Life=7.5; bool bGo=false, bFilm=false; island::Weather Outside; double Yaw=0., Pitch=0.; } Intro;
    void ShowLoading(double Part);                       // how far the building is, on the screen at once
    void HideLoading();
    void OpenTitle(bool bThenFilm);
    void TitleView();
    void PlayTitle(double Dt);
    void DropTitle();                                    // everybody is awake: from the painting to the title
    static int32 Unmade();                               // finishes textures and materials that are still being made, before a picture that stays
    bool TakePortraits();                                // -IslandPortraits: pictures of every ride for the garage (IslandPortraits.cpp)
    void LiftVeil();                                     // IslandVeil.cpp: whatever the lens left out is drawn again, for a room with a camera of its own
    int Fetching=0;
    bool bSession=false;
    bool bRailTest=false, RailShot=false;
    int RailStep=0, RailTrain=0, RailCount=0;
    double RailTimer=0., RailClock=0.;
    TSet<FKey> RailHeld;
    TArray<FKey> RailTaps, RailTapsOld;
    double TestTimer = 0., TestClock = 0.;
    // A line of -IslandShots with `act=`: a scripted manoeuvre as a strip of pictures (IslandFilmTest.cpp).
    bool FilmInput(island::Control& Input,bool First,const TArray<FString>& Cells);
    void FilmFrame(); void Glide(); bool FilmQuiet() const; bool FilmWave() const;
    double TestStep=1./30.;
};

UCLASS()
class AIslandHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    // The sheets with pictures that are only fetched when a screen asks for them: the photographs of the places, the
    // rides, the logo and the picture behind it.
    UTexture2D* Album(int Which);
    UTexture2D* OwnRide(int Model);                          // the picture of a ride that somebody imported (Tools/Importer), or none
    UPROPERTY() TObjectPtr<UTexture2D> Sheet;
    UPROPERTY() TObjectPtr<UTexture2D> PlaySheet;
    UPROPERTY() TObjectPtr<UTexture2D> WorkSheet;
    UPROPERTY() TObjectPtr<UTexture2D> PenSheet;            // the magic pencil as a sticker (Tools/ImportWiel.py)
    UPROPERTY() TObjectPtr<UTexture2D> HomeSheet;           // cake, pancakes, a suitcase ... (Dash::Hapje)
    bool bHomeAsked=false;
    UPROPERTY() TArray<TObjectPtr<UTexture2D>> Albums;
    UPROPERTY() TMap<int32,TObjectPtr<UTexture2D>> OwnRides;
    int LastCard=-1;
    double CardTime=0.;
};
