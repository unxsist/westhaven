#pragma once

// What is drawn and heard of the villages (IslandDorpShow.cpp): Game.dorp moves it, IslandDorpPlek.inl puts down what stands still.
#include "CoreMinimal.h"
#include "IslandDorp.h"
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;

struct FDorpShow
{
    // What moves, one batch for every model.
    enum EKind : uint8 { Cabin, Sledge, Cart, Head, Bell, Lump, Door, Mill, Swing, Pig, Egg, Basket, Milk, WheelNew, WheelOld, LampRed, LampGreen, Flag, Chips, Dome, Hoisted, FlagLet, LampOn, LampOff, LiftFloor, KindCount };
    struct FRow { UInstancedStaticMeshComponent* Body=nullptr; TArray<FTransform> Now,Was; };
    FRow Rows[KindCount];
    UStaticMeshComponent *Clock=nullptr,*Wheel[2]{},*Vane=nullptr,*Sails=nullptr,*Heap=nullptr;
    bool bTried=false,bNew=true,bWinter=false,bGold=false,bFarm=false,bRace=false;
    int Heard=0; double Turn=0.,Blow=0.,Aim=0.,Grown=-1.,NextGlint=0.,Roll=0.;
    float Rang[32]{},Took[32]{}; double Pail=0.,Straw=0.,Joy=0.,LiftZ=0.;                      // seconds since that bell rang, that lump was grabbed; below zero: it hangs there
    // The chimneys, stoves and fires: where, and what comes out.
    struct FSmoke { FVector At; int Kind; double Far; }; TArray<FSmoke> Smokes; double NextSort=0.;
    // His own picture while something carries him.
    island::DorpView View; int Seated=-1; double HandX=0.,HandY=0.,In=0.,FromFov=76.,Arms=0.; bool bRiding=false;
    FVector From=FVector::ZeroVector; FQuat FromTurn=FQuat::Identity;
};
