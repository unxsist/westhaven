#pragma once

// What is drawn of the working places (IslandWerfShow.cpp): Game.werf moves it, IslandWerfVeld.inl and IslandWerfKade.inl put it down.
#include "CoreMinimal.h"
#include "IslandWerf.h"
#include "IslandSloopShow.h"
#include "IslandVisserShow.h"
#include "IslandReddingShow.h"
#include "IslandJachtShow.h"
#include "IslandZwaaiShow.h"
#include "IslandTorenShow.h"
#include "IslandRoeiShow.h"
#include "IslandSchijnShow.h"
#include "IslandAardeShow.h"
#include "IslandWindhalShow.h"
#include "IslandKleedShow.h"
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class USpotLightComponent;

struct FWerfShow
{
    // What is there several times and moves: one batch for every model.
    enum EKind : uint8 { Tug, CartFull, CartHalf, CartEmpty, Tanker, Pusher, Loader, CaseA, CaseB, CaseC, Lorry, Box, BoxB, BoxC, BoxD, Straddle, Fork, Trolley, Grip, Cable, KindCount };
    struct FRow { UInstancedStaticMeshComponent* Body=nullptr; TArray<FTransform> Now,Was; };
    FRow Rows[KindCount];
    bool bTried=false,bNew=true,bField=false,bPort=false;
    // The airfield.
    UStaticMeshComponent *Jet=nullptr,*JetGlass=nullptr,*JetRoom=nullptr,*JetDoor=nullptr,*JetGear=nullptr,*JetFan[2]{},*Bridge=nullptr,*Pointer=nullptr,*Sock[2]{},*Bones=nullptr,*BonesOf[4]{};
    UMaterialInstanceDynamic *Belt=nullptr,*LoadBelt=nullptr;
    USpotLightComponent* Beam=nullptr;
    bool bJet=false,bRoom=false,bBones=false;
    double FanTurn=0.,BeltRun=0.,Sway=0.;
    int Heard=0;
    // A case that he laid on the belt himself: how far it is (m), and which one.
    double Mine=-1.; int MineKind=0,Laid=0;
    // The port.
    UStaticMeshComponent *Crane[3]{},*Seen[6]{},*Arm[2]{};               // Seen: the pictures on the great screen: what is in the box (4), he himself, his ride
    int Ink[4][16]{}; double Open=0.; TArray<int> Ducks; int Horns=0,Spilt=0;
    // His own picture while something carries him.
    double LookX=0.,LookY=0.,Still=9.,In=0.,Fov=76.,Arms=0.,Ease=0.; int Seat=-1; float HisRow=0.f;
    FVector From=FVector::ZeroVector,Eye=FVector::ZeroVector; FQuat FromTurn=FQuat::Identity; double FromFov=76.; bool bRiding=false;
    FKleedShow Kleed;                                                     // the little train of the airport, propellers and gates of the new islands (IslandKleedShow.cpp)
    FTorenShow Tower;                                                     // the control tower and its gate of water (IslandTorenShow.cpp)
    FRoeiShow Draak;                                                      // the dragon boat and the bells (IslandRoeiShow.cpp)
    FSchijnShow Lampen;                                                   // the great lamps and their pictures on the clouds (IslandSchijnShow.cpp)
    FWindhalShow Waait;                                                   // the hangar where he lies on the wind (IslandWindhalShow.cpp)
    FAardeShow Diep;                                                      // the drill and what lies under the ground (IslandAardeShow.cpp)
    FZwaaiShow Zoef;                                                      // the little plane that does what his arms say (IslandZwaaiShow.cpp)
    FJachtShow Jacht;                                                     // the marina (IslandJachtShow.cpp)
    FReddingShow Plons;                                                   // the lifeboat of the oil rig (IslandReddingShow.cpp)
    FVisserShow Visser;                                                   // the net at the end of the pier (IslandVisserShow.cpp)
    FSloopShow Boem;                                                      // the Boemterrein (IslandSloopShow.cpp)
};
