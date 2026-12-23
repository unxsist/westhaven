#pragma once

// What is drawn of the launch centre and of the flight (IslandRaketShow.cpp): Game.space says where every part is, IslandLanceer.inl puts it down.
#include "CoreMinimal.h"
class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USpotLightComponent;

struct FRaketShow
{
    // The rocket, in the parts that come apart.
    UStaticMeshComponent *Body=nullptr,*Side[2]{},*Leg[2][4]{},*Nose=nullptr,*Capsule=nullptr,*Chute[3]{};
    UStaticMeshComponent *Hats[6]{},*HatFan=nullptr,*Toy=nullptr,*ToyHats[6]{},*ToyFan=nullptr,*Pegs[6]{},*PegFan=nullptr;       // what it wears on its nose; and the stand where he chooses it
    int Hat=-2; double Grown=0.,GrownV=0.,Fan=0.; bool bNose=false;
    // The tower: the arm with the hatch, the two arms that catch, the crane with its hook, the lid of the shaft.
    UStaticMeshComponent *Bridge=nullptr,*Grab[2]{},*Sled=nullptr,*Crane=nullptr,*Hook=nullptr,*Rope=nullptr,*Lid[2]{};
    // Round about: the cushion, the dish, the crane in the hall.
    UStaticMeshComponent *Pillow=nullptr,*Dish=nullptr,*Rail=nullptr;
    // From the inside: the cabin, the little dog on the board, the whale on its cord.
    UStaticMeshComponent *Cabin=nullptr,*Dog=nullptr,*Head=nullptr,*Plush=nullptr;
    UPointLightComponent* Glim=nullptr;
    UInstancedStaticMeshComponent* Fire=nullptr;
    TArray<FTransform> Flames,FlamesWas;
    TArray<UMaterialInstanceDynamic*> Coats;                              // everything that wears the colour he chose; the components hold them
    int Coat=-1,Smoke=0;
    bool bCabin=false,bShown=true,bNoseUp=true,bCapsule=false;
    // His picture on the way.
    bool Within() const { return bInside || bOwn; }                   // he sees the cabin: beside his head, or out of his own eyes
    bool bOwn=false,bInside=false,bRiding=false; double LookX=0.,LookY=0.,Still=9.,HandX=0.,HandY=0.,Since=0.,Round=0.;
    // What swings, sags and follows.
    double Nod=0.,NodV=0.,Swing=0.,SwingV=0.,Free=0.,Sag=0.,SagV=0.,DishWay=0.,DishLean=.6,RailAt=0.,Fold=0.,Arms=0.;
    FVector2D SagAt=FVector2D::ZeroVector;
    double NextPuff=0.,NextSide=0.,NextSpout=0.,Spout=0.,NextGlow=0.; int Spouts=0;
    // Seen and heard from every island: the column that stays in the sky, and the thunder that comes after the light.
    struct FPuff { FVector P; double Time; }; TArray<FPuff> Column; bool bColumn=false;
    struct FRoar { double Time,Thrust; }; TArray<FRoar> Roars; double Heard=0.;
    int MateCabin=-1; double FallWas=0.;                             // of friends in the rocket or in a capsule of their own; and whose capsule is drawn
    // Six searchlights round the platform: the drum, its fork, the beam; and two real lights on the rocket.
    static constexpr int Rays=6; static constexpr double RayAt[Rays][2]={{-62.,-58.},{24.,-66.},{72.,-14.},{66.,38.},{28.,68.},{-24.,66.}};
    UStaticMeshComponent *Drum[Rays]{},*Fork[Rays]{},*Ray[Rays]{}; UMaterialInstanceDynamic* RaySkin[Rays]{}; USpotLightComponent* Flood[2]{};
    FVector RayWay[Rays]; double RayLong=170.,RayPower=0.,RayTurn=0.; bool bRays=false,bRayFresh=true;
    // What it was a moment ago, for the sounds and the sparks.
    uint8 Stage=0; double Apart=-1.,Made=99.,Clock=0.,HeightWas=0.; int Trip=0;
};
