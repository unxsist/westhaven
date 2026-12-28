#pragma once

// What moves of the dressing of the three islands in the middle (IslandKleedShow.cpp): the little train of the airport and its barriers, propellers that turn
// for show, the star of lamps in the gate of the fair. IslandKleed.inl puts down what stands still and tells here where the turning things sit.
#include "CoreMinimal.h"
#include "IslandSites.h"
class UInstancedStaticMeshComponent;
class AIslandPilot;

struct FKleedShow
{
    enum EKind : uint8 { Kop, Wagen, Staart, Schroef, Boom, Lamp, Vlieger, Rad, Bal, Flits, Groen, Rood, Plank, Fiets, BootBal, BootRad, SpookKar, Geest, Spin, Klap, Reus, PopLijf, PopArm, PopKop, KindCount };
    struct FRow { UInstancedStaticMeshComponent* Body=nullptr; TArray<FTransform> Now,Was; };
    FRow Rows[KindCount];
    struct FTurns { FVector At; FRotator Rot; double Size=1.,Pace=0.; int On=-1; };      // a propeller: where, how large, degrees a second; On: it sits on that sign, which rocks
    struct FBlink { FVector At; int Tint=0; double Size=1.,Every=0.,Phase=0.,Share=.5; };      // a light: 0 white, 1 green, 2 red; how large, burns this share of every so many seconds (0: always)
    TArray<FBlink> Blinks;
    TArray<FTurns> Props,Signs,Stars,Balls;                         // propellers that stay where they are, aeroplanes on a pole, stars of lamps, balls that turn
    static constexpr int Skaters=3; double Skate[Skaters]{},SkatePace[Skaters]{};      // the children in the bowl (skate::On): how far along, how fast
    static constexpr int Ghosts=14; double Pop[Ghosts]{},Drop=0.,Leaf[2]{},Rise=0.; bool Said[Ghosts]{},bDropped=false,bHouse=false;      // the ghost house: how far each has come out, the spider, the two doors, the large one on the roof
    struct FDancer { FVector At; double Yaw=0.,Size=1.; };                  // a tube full of air: where its foot is, where it looks
    TArray<FDancer> Dancers; static constexpr int PopParts=8,PopArms=6; double Flown=0.,Joy=0.,Quiet=0.; bool bStunt=false;      // the stunt park: how high he was in this jump, how glad they are
    static constexpr double StuntX=island::at::PX(-1190.),StuntY=island::at::PY(62.);         // the people on the stands there are counted from here
    double BoatWas[8]{},TrainWas[16]{};                                     // how fast each boat went: it calls when it leaves
    bool bTried=false,bOld=false,bNew=true,bNear=false,bBowl=false; double Time=0.; int Rode=0,Aboard=-1;
    void Step(AIslandPilot& P,double Dt);
    void Traffic(AIslandPilot& P);                           // the crossing of the little train and the cars: who waits for whom
private:
    bool Dress(AIslandPilot& P);
    void Boats(AIslandPilot& P,const FVector& Eye,double Dt);
    void House(AIslandPilot& P,const FVector& Eye,double Dt);
    void Stunt(AIslandPilot& P,const FVector& Eye,double Dt);
};
