#pragma once
// What is drawn and heard of the journey round the volcano (IslandTochtReisShow.cpp): the snowball, the raft, wings and geese, cannons, climbing trees, the sunken city,
// the jellyfish and the great bird; and the big arrows over every beginning. Only that file knows it.
#include "CoreMinimal.h"
#include "IslandTochtKern.h"
class UInstancedStaticMeshComponent;
class UPointLightComponent;

struct FTochtReisShow
{
    enum ESoort : uint8 { Vlot, Peddel, OtterLijf, OtterKop, OtterArm, Bal, Pop, Hoed, VleugelR, VleugelL, Tuig, Scherm, GansLijf, GansR, GansL, VogelLijf, VogelR, VogelL, VogelR2, VogelL2, KanonLoop,
        Zitje, Schommel, Lichtvis, Bel, Kwal, KwalArm0, KwalArm1, KistDeksel, Pijl, Bril, SoortCount };
    struct FRow { UInstancedStaticMeshComponent* Body=nullptr; TArray<FTransform> Now,Was; bool bNew=true; int Vol=0; } Rows[SoortCount];
    UPointLightComponent *Vislamp=nullptr,*Zaallamp[3]{};
    double Slag[9]{},Kant[9]{},Kin=0.,Klap=0.,Nat=0.,Deksel=0.,Terugslag[2]{9.,9.},Wuift=0.; int Heard=0;
    TArray<FVector> HoedPlek; TArray<int> HoedKleur; int Hoeden=0;      // the hats that stick on his ball, in its own axes
    bool bTried=false,bShown=false;
};
