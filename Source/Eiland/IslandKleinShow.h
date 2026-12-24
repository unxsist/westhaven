#pragma once

// What is drawn and heard of tiny and gigantic (IslandKleinShow.cpp). Game.klein (IslandKlein.h) moves it all.
#include "CoreMinimal.h"
#include "IslandKleinIn.h"
class UInstancedStaticMeshComponent;
class UStaticMeshComponent;

struct FKleinShow
{
    enum EKind : uint8 { FlesBlauw, FlesRood, FlesGroen, Paraplu,
        AutoRood, AutoBlauw, AutoGeel, AutoGroen, Wiel, Sleutel, Suiker, Toets, Beer, Eend, Robot, Poort, LampRood, LampGroen,
        BaanSlaapkamer, BaanOverloop, BaanLichter, BaanWoonkamer, BaanPiano, BaanTafel, BaanKeuken, BaanHal, BaanTrap, BaanTerug, BaanLus,
        Lieveheer, DekL, DekR, Neushoorn, Poot, VleugelL, VleugelR, VlagRood, VlagGeel,
        AutoGoud, Knoop, DradenBoven, DradenHal, Jojo, Pan, Notendop, Strohoed,
        Paddo, PaddoGeel, Paddohuis, Pluis, Pluisbol, Dauw, Halm, Slak, Mier, Muisje, MuisPoot, KindCount };
    struct FRow { UInstancedStaticMeshComponent* Body=nullptr; TArray<FTransform> Now,Was; int Used=0; bool bSeen=false; };
    FRow Rows[KindCount];
    bool bTried=false,bFine=false;                          // bFine: the shadows are drawn for a mouse now
    island::klein::Kijker1 View; double HandX=0.,HandY=0.,In=0.,FromFov=76.; bool bRiding=false; FVector From=FVector::ZeroVector; FQuat FromTurn=FQuat::Identity;
    int Wissels=-1,Slok=0,Stappen=0,Klappen=0; double Tik=0.,Draai=0.,Klim=0.,Open=0.,Pose=0.,Lean=0.,Zwem=0.,Flits=0.;
    // the great course: how far it stands up, and what of the race was heard already
    double Op=0.,Wielen=0.,Draaien=0.,Gelopen=0.; int Soort=0,Gered=0,Botst=0,Landt=0,Zoet=0,Snoep=0,Toetsen=0,Ronde=0,Tel=0,Stand=0,Plek1=0; bool bLus=false,bLeeg=true; int Snuffels=0,Gevlogen=0,Op1=0,Raak=0,Toet=0,Gespeeld=0,Goed=0; double Kielzog=0.; int Druppels=0,Pluis1=0,Veert=0,Klopt=0,Piept=0,Danst=0,Springt=0; double Tuin=0.,Muisweg=0.;
    // the giant: what was heard of him already, when he looks round for who sits near him, and how close to his feet anybody ever was drawn
    int Getild=0,Gezet=0,Klapt=0,Bots=0,Zitten1=0,Schop=0; double Omkijk=0.,Kraak=0.,Schuim=0.,Krap=99.,KrapWas=99.;
};
