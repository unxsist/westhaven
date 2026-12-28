#pragma once

// Playing together: what the game itself keeps about it (see IslandSamen.h for the line and the rules of it).
//   IslandSamenGame.cpp    the socket, what he tells about himself, and the friends of the film tests
//   IslandSamenShow.cpp    how the friends are drawn
//   IslandSamenDog.cpp     and their dogs
//   IslandSamenPlay.cpp    what they do together: weather, fireworks, riding along, racing, building
//   IslandSamenKijk.cpp    look over there: he points, and everybody sees where
//   IslandSamenPodium.cpp  after a race: a stage, and a cup for each of them
//   IslandSamenSchatShow.cpp  the chest with two locks
//   IslandSamenMuur.cpp    the board with all their stickers in his trophy room
//   IslandSamenStraal.cpp  the light over a friend who is far away or calls
//   IslandSamenScreen.cpp  the button, their faces on the map and over their heads
#include "IslandGame.h"
#include "IslandSamen.h"
#include "IslandSamenVerhaal.h"
#include "IslandSamenBeest.h"
#include "IslandSamenRommel.h"
#include "IslandSamenVerkeer.h"
#include "IslandShine.h"
#include "Containers/Deque.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "UObject/StrongObjectPtr.h"

class FSocket;
class UProceduralMeshComponent;
class UMaterialInstanceDynamic;

struct FSamen
{
    using FState=island::samen::State;
    island::samen::Link Link;
    FSocket* Socket=nullptr;
    TArray<uint32> Nets;                                      // where to call: the last address of every home network this PC is in
    TFuture<TArray<uint32>> Looking;
    double Born=0., Clock=0., NextNets=0.;                    // Clock: seconds, as even as the pictures

    // What he tells about himself: as he is drawn.
    FState Mine;
    int Key=-1; bool bMine=false;
    FVector At=FVector::ZeroVector;
    int Horns=0;

    struct FBuddy {
        bool bHere=false, bKnown=false, bLeapt=false;         // somebody has this number; it is known where he is
        FState Now;                                           // where he is as he himself counts here: aboard the cruise ship that sails everything is as if she lay at the quay (IslandReis.h)
        FState Raw; bool bDeck=false;                         // as he told it, and: that is a place aboard her, so whatever is drawn there goes along with her (Aan)
        FVector Real=FVector::ZeroVector;                     // and in the world, in metres
        double Since=0., Gone=9., Size=0.;                    // Gone: seconds since he left. Size: 0 to 1, he comes and goes with a plop
        AIslandPilot::FPuppet Body;
        island::samen::Face Face, Worn; bool bDressed=false,bBlok=false;
        AIslandPilot::FRig Rig; int Model=-1; uint32 Paint=0xffffffffu;
        float Said[shine::Count]{}; bool bFresh=false; double Free=1.;      // of snow (IslandShine.h)
        FTransform Place=FTransform::Identity, Ride=FTransform::Identity;      // of his figure, and of what he sits in
        FVector Was=FVector::ZeroVector;
        double Phase=0., Pace=0., Yaw=0., Beat=0., Shine=0., Emitted=0., Soot=0., Climb=0., Up[6]{};
        bool bRides=false, bDrawn=false;
        double Far=1.e9;                                      // from the lens, in metres
        struct { double Power=0.,Until=0.,Next=0.; bool bLeft=false; UProceduralMeshComponent* Mesh=nullptr; UMaterialInstanceDynamic* Skin=nullptr; } Ray;      // the light over him when he is far away or calls (IslandSamenStraal.cpp)
        double Waves=0.;                                      // and waves to him
        double Claps=0.;                                      // seconds that he still claps
        struct {
            island::paws::Dog Paws; UInstancedStaticMeshComponent* Body=nullptr; TStrongObjectPtr<UTexture2D> Bones;
            int Breed=-1, Collar=-1; bool bSeen=false, bIn=false, bBlok=false; double Sole=0.;
            TArray<float> Rows; FTransform Was=FTransform::Identity; FVector Stood=FVector::ZeroVector;
        } Dog;                                                // and his dog
    } Buddies[island::samen::Most];
    // What there is to say, as a picture: his face and what is the matter.
    enum { Came, Left, Together, Trouble, Asked1, Comes, Rides, Races, Wheel };
    static constexpr int Mission=-2;                          // of an invitation: to do a mission together
    struct FNote { int Who=-1, Sort=0; double Age=0., Life=4.; }; TArray<FNote> Notes;
    struct { int Who=-1; double Age=0.; int What=0; } Invite;      // a friend asks him to come (0), to race (1), to play a game (2 and its number: samen::Fun), or he wants to drive (-1)
    struct { double Age=0.; int Last=0,Who=-1,Count=0; double Next=0.,Giggle=0.,Print=0.; bool bLeft=false; } Fun;      // the game that they play together
    struct FGuise { int What=0,Bodies=0; double Pop=0.,Hop=0.; TArray<UStaticMeshComponent*> Parts; } Guises[island::samen::Most];      // somebody who hides, as a crate or a bush
    int Meeting=0, Placed=0, Raced=0; bool bGrid=false, bDone=false;     // the race that is on: its number, how many stand on the grid as he knows it
    struct { double Held=-1.,Next=0.,Arm=0.; struct { FVector At; double Age=0.,Next=0.; bool bOn=false; } Spots[island::samen::Most]; } Kijk;      // look over there! (IslandSamenKijk.cpp)
    struct { bool bUp=false; int Many=0,Rung=0; double Next=0.,CupSize=1.; TArray<UStaticMeshComponent*> Parts,Cups; int Watch=-1; double Free=1.; } Stage;      // after a race (IslandSamenPodium.cpp)
    int Pick=-1;                                              // on the screen with the faces
    struct {
        UStaticMeshComponent *Body=nullptr,*Lid=nullptr,*Chute=nullptr,*Locks[2]{}; UMaterialInstanceDynamic* Tints[2]{};
        double Off[2]{-1.,-1.}, Next=0., Boom=99., Fold=9., Yaw=0., Quack=0., Knock=0., Dodge=0., Room[8]{4.,4.,4.,4.,4.,4.,4.,4.}, Strides[8]{}; FVector Feet[8]{}, Trace[8]{}; int By[2]{-1,-1}, Id=0, Shot=-1, Gift=0; bool bUp=false;
    } Kist;                                                   // the chest with two locks (IslandSamenSchatShow.cpp)
    struct { TArray<UStaticMeshComponent*> Parts; UMaterialInstanceDynamic* Skin=nullptr; TStrongObjectPtr<UTextureRenderTarget2D> Cloth; int Shows=-1; double Pop=9.,Wait=0.; bool bUp=false,bWet=true; } Muur;      // the board in his trophy room (IslandSamenMuur.cpp)
    int Went[3]{}, NetError=0; bool bToldNet=false;             // packets out, not out, in: for the log
    bool bIn=false, Told[island::samen::Most]{}; double Asked=-9., Boards=-9., HoldSky=0., Fired=0.; int Turn=-1, Knocks=0, Leaps=0;
    TSet<uint32> Seeds;
    TMap<uint32,uint32> SentPieces; int Edits=-1; double NextPieces=0.;               // what he built, as the others know it
    double Still[island::samen::Most+1]{};                    // until then nobody has to be told that stones of that builder fall
    island::samen::Duet Duet; island::samen::Alarm Alarm; int Done2=0;      // a mission for two (IslandSamenVerhaal.h), and one call for both
    int Hit=0;                                                // snowballs of friends that reached him
    TArray<island::samen::Event> Waiting;                     // what they built and is not in his world yet: a few at a time
    // Something with two on foot (IslandSamenHand.h): the row of pictures to choose from, the ball, the flash of the camera.
    struct { bool bRow=false; int Pick=1, With=-1, Seen=0, Note=-1; double Age=0., Flash=9., Off=0.; UStaticMeshComponent* Ball=nullptr; } Hand;
    struct FPair { uint8 What=0, With=0, By=0; bool bFirst=false, bThrows=false; uint32 Began=0, Thrown=0; } Pairs[island::samen::Most];      // what the others do with each other
    struct { TArray<int> Queue; int Shown=-1, Missions=0; double Age=9., Next=0., Rode=0., Built=0., Fires[2]{}, Stays[14]{}, Too[island::Gedaan::Many-island::Gedaan::Cable]{}, Turned=-9.; int Cups=-1, Cakes=-1, Leaf=0, Way=1, Wish=-1, WishWho=-1; double WishAge=0.; bool bOpen=false; } Book;      // what they do for the first time (IslandSamenBoekShow.cpp)
    island::Verkeer Road; island::Rommel Rommel; island::Beesten Beesten;      // the same cars on both screens, the same cones and crates that fly, the same dinosaurs and herds
    double NextAnimal=0., Splat=9.; bool bWet=false; double Waving=0.; int Fort=0, Thrown=-1, Hearts=0;                       // snow or water on his glass, and the fight of which he already stands behind his bales
    // Two halves of one screen.
    bool bBeside=false; double Waited=0., Swapped=99.; int Swaps=-1; double Pressed=-1.;
    double Turns=0., Swaying=0.;                              // how long he holds the button that asks for the wheel; and a moment after they changed places
    double Loud=0., Tone=1.; island::Kind Voice=island::Kind::Car;                     // the engine that is heard best

    // Friends for the film tests: they do what he did a moment ago, beside him. With a server and a line of their own, all in this one game.
    struct FBot { island::samen::Link Link; int Did=0; double Gone=0.; TDeque<FState> Past; double Behind=1.; FVector Off=FVector::ZeroVector; int Slot=0; explicit FBot(uint32 Luck) : Link(Luck) {} };
    struct FMail { double When; int To; island::samen::Where From; TArray<uint8> Bytes; };
    TUniquePtr<island::samen::Hub> Hub;
    TArray<TUniquePtr<FBot>> Bots;
    TArray<FMail> Mail;
    double Late=0., Shake=0., Lost=0.; FRandomStream Dice{7};
    bool bFilm=false;
    double Skip=0.;                                           // samenbijna: the film begins just before the finish
    TMap<FString,double> Wish; double Heading=0.; FVector Began=FVector::ZeroVector;      // what the line of the film asks, and where it began

    explicit FSamen(uint32 Luck) : Link(Luck) {}
    ~FSamen();
    double Now() const;
    void Open();
    void Call(const island::samen::Where& To,const uint8* Data,int Size);
    void Fetch();
    void Post(int To,const island::samen::Where& From,const uint8* Data,int Size);
    void Deliver();
};
