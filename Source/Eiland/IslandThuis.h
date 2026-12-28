#pragma once

// The living parts of his own house and of the ship: what IslandThuis.inl builds and IslandThuis.cpp moves. The rules are in
// IslandThuisRules.h, the models in Tools/house (kamer.py, bakken.py, film.py, plein.py). Places are metres from the middle of the house.
#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Misc/CoreDelegates.h"
#include "IslandKoor.h"
#include "IslandHinkel.h"
#include "IslandKoffer.h"
#include "IslandBak.h"
#include "IslandPaddo.h"
#include "IslandMeet.h"
#include "IslandWereld.h"
#include "IslandKwal.h"
#include "IslandSounds.h"

class UStaticMeshComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class USpotLightComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;

// The engine keeps the last movement of a row until it is told otherwise. Whoever was moved in one picture and not in the next (he walks away, the game pauses) is
// laid still here, at the end of the picture; else it would stay a smear for as long as it stands.
struct FRolled { TWeakObjectPtr<UInstancedStaticMeshComponent> Row; bool bNow=true; };
inline void KeepRolled(UInstancedStaticMeshComponent* Row)
{
    static TArray<FRolled> All;
    static const FDelegateHandle End=FCoreDelegates::OnEndFrame.AddLambda([] {
        for(int i=All.Num()-1;i>=0;i--) {
            auto* Still=All[i].Row.Get();
            if(Still && All[i].bNow) { All[i].bNow=false; continue; }
            if(Still && Still->IsRegistered()) {
                TArray<FTransform> Now; Now.SetNum(Still->GetInstanceCount());
                for(int k=0;k<Now.Num();k++) Still->GetInstanceTransform(k,Now[k],false);
                Still->BatchUpdateInstancesTransforms(0,Now,Now,false,false,true); Still->MarkRenderInstancesDirty();
            }
            All.RemoveAtSwap(i);
        }
    });
    for(auto& Each:All) if(Each.Row==Row) { Each.bNow=true; return; }
    All.Add({Row,true});
}
// A row whose things move or turn: it tells the engine where each of them stood a picture ago. A row that is only told "dirty" is made anew every picture,
// and a new row counts as something that never moves: then a thrown pillow is a smear (found by wonder, 24 December). What jumps further than Jump cm in one
// picture, or suddenly appears, starts afresh; Jump 0: these things stand still, only the list changes.
inline void RollRow(UInstancedStaticMeshComponent* Row,const TArray<FTransform>& Now,bool bWorld,double Jump=250.)
{
    if(!Row || Now.IsEmpty() || Now.Num()>Row->GetInstanceCount()) return;
    FTransform Old; const bool bFirst=!Row->GetInstancePrevTransform(0,Old,false);
    if(bFirst) Row->SetHasPerInstancePrevTransforms(true);
    TArray<FTransform> Was; Was.Reserve(Now.Num());
    for(int i=0;i<Now.Num();i++) {
        const double Size=Now[i].GetScale3D().GetAbsMax();
        const bool bKeep=!bFirst && Row->GetInstanceTransform(i,Old,bWorld) && FVector::DistSquared(Old.GetLocation(),Now[i].GetLocation())<Jump*Jump && Old.GetScale3D().GetAbsMax()>.5*Size && Size>.01;
        Was.Add(bKeep?Old:Now[i]);
    }
    Row->BatchUpdateInstancesTransforms(0,Now,Was,bWorld,bFirst,true);
    if(!bFirst) Row->MarkRenderInstancesDirty();
    KeepRolled(Row);
}

struct FThuis
{
    FVector Base=FVector::ZeroVector;
    bool bShown=true;
    // The keys before the front door, and the light that jumps from one to the next.
    TArray<UStaticMeshComponent*> Keys; TArray<double> Lit;
    TStrongObjectPtr<UMaterialInterface> Dull, Bright;
    UPointLightComponent* KeyGlow=nullptr; double Glow=0.; int Under=-1, DogUnder=-1; TArray<int> OtherUnder;
    double Flush=0., Meal=0.; FVector Pot=FVector::ZeroVector;      // a toilet that flushes, and food in the bowl of his dog
    // His room.
    UStaticMeshComponent* Train[4]{}; double NextPuff=0., LastToot=-99.; bool bInRoom=false;
    TArray<UStaticMeshComponent*> Photos; uint32 Hung=0; double NextPhoto=0.;
    UPointLightComponent* Rocket=nullptr; int Lamplight=0; double LampSince=0., NextBeat2=0.; int Beat=0;     // the rocket between the beds: 0 the lamps burn, 1 dark with stars, 2 a party
    UInstancedStaticMeshComponent* Stars=nullptr; TArray<FTransform> StarAt; int StarsUp=0; double NextStar=0.;
    // The game room (IslandTafel.cpp): the hockey table, the robot Bliep, the football table and the drums.
    UStaticMeshComponent *Bats[2]{},*Puck=nullptr,*Robot[6]{},*Arms[2]{},*Palms[2]{}; UInstancedStaticMeshComponent* Goals=nullptr; int GoalsUp=-1;
    FVector BliepAt=FVector::ZeroVector; double BliepYaw=0., BliepHead=0., BliepNod=0., BliepWave=0., BliepGlad=0., BliepOh=0., BliepJig=0., BliepBlink=2., NextBeep=0.; bool bBliepMet=false; FVector BliepHands[2]{};
    double NextBat=0., NextTell=0.;
    TArray<UStaticMeshComponent*> Rods; UStaticMeshComponent* Football=nullptr; double Kick=0.; double KickFrom=0., KickTo=0.; int KickTurn=0, KickWas=-1;
    UStaticMeshComponent *Cymbals[2]{},*Sticks[2]{}; double Drum=9., Clang[2]{};
    // The kitchen.
    UStaticMeshComponent* Cold[2]{}; UPointLightComponent* ColdLight=nullptr; double Fridge=0., Ajar=0.; int Snack=0;
    UStaticMeshComponent *Bowl=nullptr,*Whisk=nullptr,*Tin=nullptr,*Dough=nullptr,*Door=nullptr; TArray<UStaticMeshComponent*> Cakes, Stands;
    UPointLightComponent* Fire=nullptr; double OvenOpen=0., NextFlour=0., LastSecond=-1.;
    // The zip line from his tree house: its grip, and those of the friends who hang on it as well.
    UStaticMeshComponent* Grips[3]{}; bool bZips=false; double Whirr=0.;
    // The puffer fish in the aquarium (IslandKogelvis.cpp).
    struct FBol {
        struct FFlake { double X,Z,Turn; };
        UStaticMeshComponent *Body=nullptr,*Spines=nullptr,*Mouth=nullptr,*Tail=nullptr,*Eyes[2]{},*Fins[2]{}; UInstancedStaticMeshComponent* Food=nullptr; TArray<FFlake> Flakes; bool bFood=true;
        FVector At=FVector(7.4,0.,2.),Vel=FVector::ZeroVector; int Meals=0,Eaten=0,Laps=0;
        double Yaw=-90.,Way=1.,Beat=0.,Puff=0.,Swell=0.,Full=0.,Bite=0.,Round=0.,Zoom=0.,Heading=0.,Dizzy=0.,Hic=0.,Fright=0.,NextFright=0.,NextHiccup=0.,Rush=0.;
    } Bol;
    // The blow-up animals in both pools (IslandDrijfShow.cpp).
    struct FToys { UStaticMeshComponent* Body[9]{}; double Load[9]{}; bool bMine[9]{}; bool bSeen[2]{true,true},bKnown[2]{}; int Was[2][6]{}; double NextBump=0.,NextCry=0.,NextTell[2]{}; int Beat=0; } Toys;
    // The pillow fight (IslandKussenShow.cpp).
    struct FFight {
        static constexpr int Room=8; struct FMate { int Who=-1; double Heard=-99.,Swing=-99.; bool bHolds=false; }; FMate Mates[7];
        UStaticMeshComponent* Pops[2]{}; UInstancedStaticMeshComponent* Pillows=nullptr; double Since[2]{9.,9.},Swell=1.,NextTell=0.,NextCry=0.; bool bSeen[2]{true,true},bKnown=false,bHeld=false,bGave=false;
        int Knocks[2]{},Floors[2]{},Bounces[2]{},Mine[2]{},Swings=0,Blows=0,Hits=0,Bursts=0,Struck=0,Friends=0;
    } Fight;
    // Asleep in one of his beds (IslandSlaapShow.cpp): four blankets, the cloud of his dream, the photograph in it and the light that falls out of it.
    struct FNight {
        struct FMate { int Who=-1,Bed=-1; double Heard=-99.; } Mates[7];
        UStaticMeshComponent *Sheets[4]{},*Cloud=nullptr,*Image=nullptr,*Bears[2]{}; UInstancedStaticMeshComponent* Puffs=nullptr; UMaterialInstanceDynamic* Skin=nullptr; UPointLightComponent* Glow=nullptr;
        double Cover[4]{},NextNote=0.,NextTell=0.,NextSnore=0.,NextStar=0.,Pop=9.,Shimmy=9.,Shape=1.78; int Lies=0,Mornings=0,Ups=0,Wriggles=0,Woken=0,Note=-1,Shown=-1,Told=-1; bool bKnown=false,bLamp=false,bDark=false,bDream=false,bGave=false,bRung=false;
        int Slept=-1,Early=-1,Earlies=0; double SleptAt=0.;                  // the bed he slept in last (saved as bed=), and the one this game begins in
    } Night;
    // Pancakes (IslandPanShow.cpp).
    struct FCook {
        static constexpr int CakeRoom=56,PanRoom=8; struct FMate { int Who=-1,Load=0,Sides=0; double Heard=-99.,Threw=-99.,OnHead=-99.,Up=0.; bool bHolds=false; }; FMate Mates[7];
        UInstancedStaticMeshComponent *Cakes=nullptr,*Pans=nullptr; UStaticMeshComponent *Dish=nullptr,*Top=nullptr,*Hat=nullptr; double Worn=0.; FVector Slip=FVector::ZeroVector; double Sway=9.,NextSteam=0.,NextSizzle=0.,NextTell=0.; bool bSeen=true,bKnown=false,bHeld=false,bGave=false;
        int Load=0,Tosses=0,Catches=0,Stuck=0,Peels=0,Splats=0,Heads=0,Plates=0,Feasts=0,Gifts=0,Eaten=0,Pours=0,Served=0,Thanks=0;
    } Cook;
    // The painted sea on the quay (IslandStoepShow.cpp): water, what lights up in the paving, and the fishes that leap.
    struct FSea { UInstancedStaticMeshComponent *Drops=nullptr,*Arms=nullptr,*Rings=nullptr,*Fish[3]{}; TArray<UInstancedStaticMeshComponent*> All; bool bSeen=true,bKnown=false; int Was[10]{}; double NextSpit=0.,Ring=0.,Pump=0.,Party[6]{9.,9.,9.,9.,9.,9.}; FVector PartyAt=FVector::ZeroVector; } Sea;
    // The case that is a door.
    USceneComponent* Case=nullptr;
    // The cinema.
    UStaticMeshComponent *Cloth[2]{},*Canvas=nullptr,*Bag=nullptr; UMaterialInstanceDynamic* Picture=nullptr; USceneCaptureComponent2D* Lens=nullptr;
    TArray<int> Bulbs; double Film=-1., Apart=0., Dim=1., NextShot=0., Popping=0., NextPop=0.; int Scene=-1; bool bPopcorn=false; TStrongObjectPtr<UTextureRenderTarget2D> Reel; int ReelShows=-1;
    // The ball pits (IslandBallen.cpp): the balls that fly.
    struct FPit {
        struct FWas { FVector At=FVector::ZeroVector; double Down=0.; bool bIn=false,bKnown=false; };
        FVector At=FVector::ZeroVector; bool bShip=false,bSeen=true; UInstancedStaticMeshComponent* Balls[6]{};
        TArray<FVector> Pos,Vel; TArray<FTransform> Draw; FWas Was[10]; double Calm=0.,NextRattle=0.;
    };
    TArray<FPit> Pits;
    // The ship: everybody at the rails, her wheel, her funnels, and the dolphins that play before her bow (IslandCast.cpp draws those).
    UMaterialInstanceDynamic* Guests=nullptr; TArray<UInstancedStaticMeshComponent*> Rails; UStaticMeshComponent* Wheel=nullptr;
    int Bounced=0; int HornsLeft=0; double NextHorn=0., AtSea=0., Answer=0.; int Answers=0;       // the voyage (IslandVaren.cpp); Answer: until the sea answers his horn
    double Joy=0., Blast=99., HornWas=0., Spin=0., Turned=0., NextSteam=0., NextPaper=0., NextCheer=0.; int Way=1; bool bGreeted=false;
    // Mini golf, on his roof and on her deck (IslandGolfShow.cpp).
    UInstancedStaticMeshComponent *Golfballs=nullptr,*Dots=nullptr; UStaticMeshComponent* Club=nullptr; bool bGolf=false; int GolfHeard[5]{},GolfTick=0;
    // Her pool deck (IslandDekShow.cpp): chessmen, balls for the basket, surfboards, and the party out of her funnels.
    TArray<UInstancedStaticMeshComponent*> Men; UInstancedStaticMeshComponent* Hoops=nullptr; TArray<UStaticMeshComponent*> Boards;
    bool bDekSeen=true,bMenPlaced=false; FVector DekWas[10]{}; int DekSounds[9]{},Parties=0,Grip=0,FeestNote=0;
    double Feest=0.,NextRainbow=0.,NextClack=0.,NextHop=0.,AllBells=0.,Wake=0.;
    // On stage (IslandToneelShow.cpp): what stands and moves there, the people who come running, and what the magic is doing.
    struct FShow {
        struct FSeat { FVector Hall,Stern; int Kind; double Turn,Size,Lag,Aside=0.; };
        struct FLater { double At; ESound Which; double Gain,Rate; };
        UStaticMeshComponent *Doek[2]{},*Golf[2]{},*Boot=nullptr,*Hare=nullptr;
        UInstancedStaticMeshComponent *Birds=nullptr,*Wings=nullptr,*Stars=nullptr,*Dark=nullptr,*People[3]{};
        UMaterialInstanceDynamic* Cheerers=nullptr; USpotLightComponent* Spot=nullptr; UPointLightComponent* Wash=nullptr;
        TArray<FVector> StarAt; TArray<FSeat> Seats; TArray<FLater> Later;
        bool bBuilt=false,bSeen=true,bTrick=false; int Count[4]{},Tune=0,Lit=-1,Crowd=0,LitPlace=0,Trick=0,TrickPlace=0,Together=0,Finales=0;
        double Busy[2]{},Open=0.,Come=0.,Joy=0.,Beam=0.,StarPop=0.,Throw=0.,ThrowAt=0.,Flowers=0.,TrickAt=-1.,TrickX=0.,Drops=0.,Rabbit=-1.,Doves=-1.,Gold=0.,NextBang=0.,MateX=0.;
        FVector Aim=FVector::ZeroVector; FLinearColor Tint=FLinearColor::White;
    } Show;
    // In his hand (IslandLekkerShow.cpp): scoops in six tastes, balloons in seven colours, and what his friends hold.
    struct FLekker {
        static constexpr int PerTaste=16,PerShade=8;
        struct FMate { int Who=-1,Scoops=0,Balloons=0,Shade=0,Burp=0; bool bCone=false; double Heard=0.; } Mates[4];
        UInstancedStaticMeshComponent *Balls[6]{},*Balloons[7]{}; FVector HeldWas=FVector::ZeroVector;
        int Was[10]{},Gulp=3; uint32 Told=0; bool bKnown=false,bGave=false,bJust=false; double Grown=9.,Blown=9.,Later=0.,NextTell=0.;
    } Lekker;
    // The arcade (IslandSpeelShow.cpp): tiles and animals of light, the tower, two claws, the toys there and at home, the booth and its strip.
    struct FSpeel {
        UInstancedStaticMeshComponent *Tiles[7]{},*Beasts[5]{},*Pals[8]{},*Car=nullptr,*Cable=nullptr,*Head=nullptr,*Finger=nullptr; TArray<UInstancedStaticMeshComponent*> All;
        UStaticMeshComponent *Tower[8]{},*Home[8]{},*Berth[8]{},*Print[4]{}; UPointLightComponent *Glow=nullptr,*Bulb=nullptr;
        TStrongObjectPtr<USceneCaptureComponent2D> Kiek; TStrongObjectPtr<UTextureRenderTarget2D> Film[4]; int Printed=0; double Strip=99.,Flash=0.;
        bool bBuilt=false,bSeen=true,bKnown=false; int Was[14]{},Towered=-1,Tune=0; double NextTune=0.,NextTell=0.,NextHum=0.,Glowed=0.; FVector GlowAt=FVector::ZeroVector; FLinearColor Tint=FLinearColor::White;
        // The hungry penguins: the waste bins of her promenade. They look at whoever comes by, open wide, swallow and burp.
        struct FHap { UStaticMeshComponent *Body=nullptr,*Head=nullptr; double X=0.,Y=0.,Yaw=0.,Open=0.,Pace=0.,Turn=0.,Since=99.; bool bReady=true; int Step=0,Meals=0; } Hap[3];
    } Speel;
    // The choir in the shop windows on the promenade (IslandKoorShow.cpp): two figures of every kind.
    struct FKoor { island::Koor K; UInstancedStaticMeshComponent* Rows[12]{}; double Wake[12][5]{},Hop[12][5]{},Long[12][5]{},Turn[12][5]{},Wait[12][5]{}; bool bUp[12]{},bSeen=false,bAir=false,bBuilt=false; int Parties=0,Set=0; } Koortje;
    // The hopscotch on the roof (IslandHinkelShow.cpp).
    struct FHink { island::Hinkel H; UStaticMeshComponent* Plates[10]{}; int Slot[10]{}; bool bOn[10]{}; double Big[10]{},Bounce=9.; } Hink;
    // The jellyfish and the dragon on the roof of the terminal (IslandKwalShow.cpp).
    struct FKwal { island::Kwal K; double Tall[5]{},Tickle=0.,Puff=0.,Next=0.; int Step=0,Hopped=0; bool bTongue=false; } Kwal;
    // The belt of the suitcases in the hall of the terminal (IslandKofferShow.cpp).
    struct FKofferband { island::Koffer K; UInstancedStaticMeshComponent* Rows[6]{}; UStaticMeshComponent *Screens[2]{},*Stamp=nullptr; UPointLightComponent* Light=nullptr; TStrongObjectPtr<UStaticMesh> Pictures[7]; int Used[6]{},Shown=-1,Belled=0; double Beam=0.,Laugh=0.,NextTick=0.,Wide=1.,StampAt=0.; bool bBuilt=false,bSeen=true,bRode=false; } Koffers;
    // The great aquarium in the corner of the terminal (IslandBakShow.cpp).
    struct FZeeraam { island::Bak B; UInstancedStaticMeshComponent *Fish[island::Bak::Sorts]{},*Beast[4]{}; TArray<UInstancedStaticMeshComponent*> Coral; TArray<FTransform> Now[island::Bak::Sorts],Was[island::Bak::Sorts]; FTransform Last[4]; double Size[island::Bak::Sorts]{},NextBubble=0.,NextNote=0.; int Note=0; bool bBuilt=false,bSeen=false,bMoved=false,bAsked=false; } Zeeraam;
    // The singing toadstools in the garden (IslandPaddoShow.cpp).
    struct FPadden { island::Paddo R; UStaticMeshComponent* Body[island::Paddo::Many]{}; double Ground=-.08,NextSpark=0.,NextFly=0.,Fireflies=0.; int Bounced=0; bool bBuilt=false,bSeen=true,bAsked=false; } Padden;
    // The measuring giraffe by the stairs (IslandMeetShow.cpp).
    struct FGiraf { island::Meetlat M; UStaticMeshComponent* Birds[2]{}; bool bSeen=true; } Giraf;
    // The little world in the terminal (IslandWereldShow.cpp).
    struct FKleineWereld { island::Wereld W; UStaticMeshComponent *Cars[2][island::Wereld::Cars]{},*Ships[2]{},*Wakes[2]{}; double NextPuff=0.,NextSteam=0.,NextClick=0.; bool bBuilt=false,bSeen=true; } Wereldje;
    // The prize room (IslandPrijsShow.cpp): what he has won and, in glass, what he has not.
    struct FPrijs { uint32 Won=0,Shown=~0u,Near=0; bool bKnown=false; double Hop[24]{}; FVector At[24]; TArray<TStrongObjectPtr<UMaterialInterface>> Own[24]; TStrongObjectPtr<UMaterialInterface> Glass; } Prijs;
    // The two game boxes in it (IslandKastShow.cpp): one picture on both screens.
    struct FKast { UStaticMeshComponent* Glass[2]{}; TStrongObjectPtr<UTexture2D> Film; int Was[6]{}; bool bKnown=false; int Set=0; double NextDraw=0.,NextTell=0.; } Kast;
    // Her engine room (Tools/ship/machine.py): two engines of eight pistons, a fly wheel each, the lever and the hands of the dials.
    UInstancedStaticMeshComponent *Pistons=nullptr,*Wheels=nullptr,*Hands=nullptr; UStaticMeshComponent* Lever=nullptr;
    double Power=0., Pace=.5, Crank=0., Wheeled=0., NextHiss=0., NextBeat=0.;
};
