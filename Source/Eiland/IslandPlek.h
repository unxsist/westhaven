#pragma once
// What moves in the great buildings of the island: the supporters, the big screen and the nets of the stadium. The builder fills this
// (IslandPlek.inl), IslandPlek.cpp keeps it going. Everything here belongs to the pilot and lives as long as he does.
class UInstancedStaticMeshComponent;
class UStaticMeshComponent;
class UMaterialInstanceDynamic;
class UTextureRenderTarget2D;
class UTexture2D;

struct FPlekShow
{
    // ---- The stadium.
    TArray<UInstancedStaticMeshComponent*> Fans;
    UMaterialInstanceDynamic *FanSkin=nullptr,*Nets[2]{},*Board=nullptr;
    UTextureRenderTarget2D* Film=nullptr;
    UTexture2D *Pages=nullptr,*Letters=nullptr,*Paintings=nullptr;
    UInstancedStaticMeshComponent* Flags=nullptr;
    TArray<FTransform> FlagRest;
    double Joy=0.,Cheer=0.,WaveOn=0.,WaveAge=99.,NextWave=6.,Away=99.;
    double Lift[2]{},Shake[2]{};
    double PageAge=99.,NextDraw=0.,HornWas=0.,OnFor=0.;
    int Page=-1,PageWas=-1,PageNext=0,Goals=0,Held=0,Kicks=0,Hits[2]{};
    bool bIn=false,bReady=false;
    // ---- The castle: the bridge, the portcullis, the flag he hoists, the dragon on the roof, the crown.
    UStaticMeshComponent *Leaf=nullptr,*Grate=nullptr,*Chain[2]{},*Flag=nullptr,*Dragon=nullptr,*Head=nullptr,*Eye[2]{},*Lid[2]{},*Ring[4]{};
    UMaterialInstanceDynamic* Smoke[4]{};
    double Down=0.,DownWas=0.,Rattle=0.,Fanfare=99.,Hoist=0.,HoistAge=-1.,ThroneWas=0.,Crowned=0.;
    double Open[2]{},Awake=0.,TurnHead=0.,NodHead=0.,LookSide=0.,LookUp=0.,NextRing=2.,NextPuff=1.,Pet=0.,Breath=0.;
    struct FRing { double Age=99.,Life=5.,Size=1.; FVector At=FVector::ZeroVector,Way=FVector::ForwardVector; bool bThrough=false; } Rings[4];
    int RingNext=0,Through=0;
    // ---- The bridges: [0] the red one in the west, [1] the rainbow in the east. A wave of light runs out from him.
    UMaterialInstanceDynamic* Bulbs[2]{};
    double RunFrom[2]{},RunAge[2]{99.,99.},HornOnBridge=0.;
    bool bOnBridge[2]{};
    // ---- The circuits: [0] the great one, [1] the oval; [2] the stunt park (IslandKleedShow.cpp). The people, the screens, the pit boxes, and a stop in one of them.
    UMaterialInstanceDynamic* RaceSkin[3]{};
    TArray<UMaterialInstanceDynamic*> RaceBoards;
    struct FBox { FVector At; FVector2D Half; };
    TArray<FBox> Boxes;
    // The boxes lie in the shade of the building: two lamps go along the row with him, so that he and his car are seen by day too.
    struct FRow { FVector At,Along,In; double Half; };
    TArray<FRow> Rows;
    class UPointLightComponent* PitLamp[2]{};
    double PitLit=0.;
    double RaceJoy=0.,RaceCheer=0.,PitAge=-1.,PitRest=0.;
    int RaceDone=0,RacePage=0;
    bool bRace=false;
    // ---- The pirate ship.
    UStaticMeshComponent *Helm=nullptr,*Bell=nullptr,*ChestLid=nullptr,*Parrot=nullptr;
    UMaterialInstanceDynamic* Sails=nullptr;
    double HelmSpin=0.,HelmAngle=0.,Gust=0.,BellSwing=0.,ChestAge=99.,ChestOpen=0.,ParrotUp=0.,ParrotRest=0.,ParrotYaw=180.;
    // ---- The lighthouse.
    UStaticMeshComponent* Lens=nullptr;
    double Flash=0.,HornAge=99.;
    // ---- The platform at sea.
    UStaticMeshComponent *DrillBlock=nullptr,*DrillPipe=nullptr;
    UMaterialInstanceDynamic* DrillLamps=nullptr;
    double DrillAge=99.,DrillTurn=0.;
    // ---- The launch centre: the planets beside the path (each has its own note), and the astronaut who waves.
    UStaticMeshComponent *Planet[8]{},*Spaceman=nullptr,*Waver=nullptr;
    FVector PlanetAt[8]{};
    double PlanetAge[8]{99.,99.,99.,99.,99.,99.,99.,99.},PlanetTurn[8]{},TourAge=0.,Wave=0.,WavePhase=0.;
    int Tour=0;
    bool bGreeted[8]{};
    // ---- The airfield.
    UStaticMeshComponent *Radar[2]{},*StuntProp=nullptr,*Guide=nullptr,*GuideLamp[2]{};
    UMaterialInstanceDynamic* Strips[3]{};
    double StripAge=99.,StripFrom=0.,MotorAge=99.,PropTurn=0.,GuideX=island::at::VX(262.),GuideSpeed=0.,GuideTurn=0.,GuideWay=1.,GuideRest=0.,GuideToot=9.,GuideLean=0.,GuideSide=0.,GuideNose=0.;
    bool bOnStrip=false,bGuided=false;
    static constexpr double GuideLane=island::at::VY(20.4);    // between the lamps of the runway and the noses of the planes
    static constexpr int Keeper=1000;          // FFolk::Mate of the goalkeeper
};
