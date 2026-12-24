#pragma once

// What is drawn and heard of the great lamps (IslandSchijnShow.cpp): Game.werf.schijn says where each of them points and what it shows, IslandSchijn.inl puts them down.
#include "CoreMinimal.h"
#include "IslandSchijn.h"
class UStaticMeshComponent;
class UMaterialInstanceDynamic;

struct FSchijnShow
{
    static constexpr int Lamps=island::Schijn::Lamps,Pictures=island::Schijn::Pictures;
    struct FLamp
    {
        UStaticMeshComponent *Fork=nullptr,*Head=nullptr,*Glass=nullptr,*Wheel=nullptr,*Beam=nullptr,*Sky=nullptr; UMaterialInstanceDynamic *BeamSkin=nullptr,*SkySkin=nullptr;
        double Turn=0.,TurnV=0.,Big=0.,BigV=0.; int Holds=-1; bool bSky=false,bUp=false; FVector Place=FVector::ZeroVector;
    } Of[Lamps];
    // The nearest picture that he who stands here can look up at.
    bool Shows(const FVector2D& From,FVector& At) const
    {
        if(!Lit) return false; double Best=520.; bool Found=false;
        for(const FLamp& L:Of) if(L.bSky) if(const double D=FVector2D::Distance(From,FVector2D(L.Place));D<Best) { Best=D; At=L.Place; Found=true; }
        return Found;
    }
    int Lit=0;                                                            // how many pictures there are now
    UStaticMeshComponent* Drawing[Pictures]{};                            // never seen: they keep the eight pictures
    bool bReady=false,bAim=false; int Heard=0; double NextBang=0.,NextGlint=0.,Dance=0.; int Bangs=0;
};
