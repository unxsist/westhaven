#pragma once
// What is drawn and heard of the three suits (IslandHeldShow.cpp): the thread and the rope, the sail between his hands, the nets, the wind of the iron suit; and what he wears
// (IslandHeldKleed.cpp): his clothes in it, the pieces that follow one bone, and how it comes on. For himself and just as well for a friend from another island (IslandHeldVriend.cpp).
// His own movements and his cape are in IslandAlive.cpp (IslandHeldPose.inl).
#include "CoreMinimal.h"
#include "IslandHeldSamen.h"
class UInstancedStaticMeshComponent; class UPointLightComponent; class UTexture2D;

struct FHeldShow
{
    enum ESoort : uint8 { Draad, Knoop, Klauw, Zeil, Net, Mat, Blad, SoortCount };
    struct FRow { UInstancedStaticMeshComponent* Body=nullptr; TArray<FTransform> Now,Was; TArray<FLinearColor> Verf,VerfWas; int Vol=0; } Rows[SoortCount];
    // A thread that he let go: it stays on its hook, falls and swings out.
    static constexpr int Punten=9;
    struct FLos { FVector P[Punten],V[Punten]; double Age=9.,Long=1.; FLinearColor Verf; } Los[3]; int Beurt=0;
    FVector Haak=FVector::ZeroVector,Hand=FVector::ZeroVector; double Gooi=9.,Strak=0.,Tril=9.,Open=0.,Haalt=9.; bool bHad=false,bRope=false; int Heard=0,Turns=-1;
    bool bTried=false,bShown=false;
    // ---- What he wears of it that does not bend: every piece follows one bone (the order of heldshow::Stukken in IslandHeldKleed.cpp).
    enum EBot : uint8 { Bekken, Borst, Hoofd, ArmL, ArmR, OnderL, OnderR, HandL, HandR, ScheenL, ScheenR, VoetL, VoetR, BotCount };
    static constexpr int StukCount=20;
    struct FStuk { UInstancedStaticMeshComponent* Body=nullptr; FVector Mid=FVector::ZeroVector; TArray<FTransform> Was; int Verf=-1; bool bTried=false,bThere=false; } Stuk[StukCount];
    double Klep=0.,KlepV=0.,Rust=0.,Wiek=0.,WiekV=0.; int Klikt=0;                             // the mask, goggles or window: 1 is up; how long he has been calm; the wheels on his back; pieces that have shut
    int Uit=0,Had=0,Set=0; double UitAge=9.; bool bWarm=false;                                        // the suit that just went off, and its colours
    UPointLightComponent *Lamp=nullptr,*Gloed=nullptr; double Licht=0.;                          // the lantern of the owl, and how far it reaches
    int Deed=0; double Klapte=9.;                                                                // of a friend: what he did in the picture before, for what is heard of him
};

// Whose suit is drawn in this picture, and how it is with him. Metres.
struct FHeldWie
{
    int Wie=-1,Pak=0,Mark=0,Set=0;                             // -1 himself, else the number of the friend; which suit; which of them is to be seen on him by now (0: his own clothes yet)
    double Aan=9.; bool bBusy=false,bZit=false,bDoet=false,bSpiegel=false,bGarage=false;      // seconds since he put it on; the suit moves him; he sits in something; he is busy, so his mask is down; before the mirror; not to be drawn now
    island::held::Houding H; FVector At=FVector::ZeroVector,V=FVector::ZeroVector;
    bool bNet=false; FVector Net=FVector::ZeroVector; double NetT=0.;                           // his net on its way
    UInstancedStaticMeshComponent* const* Lijf=nullptr; FTransform Was;                         // his head and his clothes, and where the figure stands (centimetres)
};
struct FHeldVrienden
{
    island::held::Samen Praat; struct FEen { TSharedPtr<FHeldShow> Show; int Kleren=0; FVector V=FVector::ZeroVector; double NetT=0.; } Al[island::Words::Friends];
    struct FToen { double When; island::held::Maat M; }; TArray<FToen> Film; double FilmNext=0.; const void* Met=nullptr;      // the friends of a film do what he did a moment ago; Met: the round of playing together that all this is from
};
