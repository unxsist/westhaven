#pragma once

// What is drawn and heard of the villages (IslandDorpShow.cpp): Game.dorp moves it, IslandDorpPlek.inl puts down what stands still.
#include "CoreMinimal.h"
#include "IslandDorp.h"
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;

struct FDorpShow
{
    // What moves, one batch for every model.
    enum EKind : uint8 { Cabin, Sledge, Cart, Head, Bell, Lump, Door, Mill, Swing, Pig, Egg, Basket, Milk, WheelNew, WheelOld, LampRed, LampGreen, Flag, Chips, Dome, Hoisted, FlagLet, LampOn, LampOff, LiftFloor, Bucket, Parade0, Parade1, Crank, BigHand, SmallHand,
        Tongue, Barrel, Hoist, Grip, ChestLid, Cross, Pit, Find0, Find1, Find2, Find3, Find4, Find5, Find6, Find7, SkullFlag, FireCab, FireGlass, FireBogie, Board, Needle, Drop, SignPost, Face0, Face1, Face2, Face3, KindCount };
    struct FRow { UInstancedStaticMeshComponent* Body=nullptr; TArray<FTransform> Now,Was; bool bStill=false; };
    FRow Rows[KindCount];
    UStaticMeshComponent *Clock=nullptr,*Wheel[2]{},*Vane=nullptr,*Sails=nullptr,*Heap=nullptr;
    bool bTried=false,bNew=true,bWinter=false,bGold=false,bFarm=false,bRace=false,bSea=false,bZon=false,bSchat=false,bVuur=false,bTank=false,bBord=false;
    int Heard=0; double Turn=0.,Blow=0.,Aim=0.,Grown=-1.,NextGlint=0.,Roll=0.;
    float Rang[32]{},Took[32]{}; double Pail=0.,Straw=0.,Joy=0.,LiftZ=0.,Gush=0.,BarrelZ=0.,GripU=0.,Whirr=0.,Soft=0.,SoftV=0.,Shed[2]{},Glans=0.; struct { double Turn=0.,V=0.,Up=0.; } Drops[4]; bool bAtStop[2]{};                      // seconds since that bell rang, that lump was grabbed; below zero: it hangs there
    // The sunflowers: stalks that stand still, heads that look round; the last one is the giant.
    UInstancedStaticMeshComponent *Stalks=nullptr,*Heads=nullptr; TArray<FVector> HeadAt; TArray<float> HeadYaw,HeadNod,HeadSize; TArray<FTransform> HeadWas;
    // The chimneys, stoves and fires: where, and what comes out.
    struct FSmoke { FVector At; int Kind; double Far; }; TArray<FSmoke> Smokes; double NextSort=0.;
    // His own picture while something carries him.
    island::DorpView View; int Seated=-1; double HandX=0.,HandY=0.,In=0.,FromFov=76.,Arms=0.; bool bRiding=false;
    FVector From=FVector::ZeroVector; FQuat FromTurn=FQuat::Identity;
};
