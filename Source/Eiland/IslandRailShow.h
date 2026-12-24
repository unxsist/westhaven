#pragma once
// What lives along the railway, as he sees it: wheels and rods that turn, doors, signals, clocks, people who get in and out, the
// smoke over the train and the view from his own seat. The railway itself is IslandRail.h, what stands still is built in
// IslandRailway.inl, and everything here is moved in IslandRailShow.cpp.
#include "CoreMinimal.h"
#include "IslandSim.h"

class UInstancedStaticMeshComponent;
class UStaticMeshComponent;
class USceneComponent;

struct FRailShow
{
    // Many of the same that move: one batch for the card.
    struct FMany {
        UInstancedStaticMeshComponent* Body=nullptr;
        TArray<FTransform> Now,Was;
        int Train=-1;                       // whose it is; -1: it belongs to the line
        bool bSeen=true, bFresh=true, bStill=false;
        void Send(double Dt);               // where they are now, and where they were in the picture before
        void Show(bool On);
    };
    enum EPart : uint8 { DriveWheel, LoopWheel, Coupling, Rod, Crosshead, Bell, FastWheel, SunWheel, LoadWheel, FastDoor, SunDoor, WireUp, WireDown, CowHead, DinoNeck, PartCount };
    FMany Parts[PartCount];
    UStaticMesh* DoorOf[2][2]={};             // the doors of the express and the sun train, for the first and the second train (kept alive by AIslandPilot::Cupboard)

    // The bodies: what each needs to know about its own lamps, fire and glass.
    struct FShell { UStaticMeshComponent *Body=nullptr, *Glass=nullptr; double Half=8.; float Lit=-1.f, Told=-1.f, Burns=-1.f; int Beat=0; bool bBored=false; };
    TArray<FShell> Shells;                  // as AIslandPilot::RailCars
    TArray<UPrimitiveComponent*> Halls,HallGlass; int Bare=16;       // the station buildings; Bare: what is left out of a picture to measure what it costs (railkaal= in a list)

    struct FRun { double S=0., Rolled=0., Bell=0., Swing=0., Whistle=0., Coal=0., NextPuff=0., NextJet=0., NextStroke=0., Doors=0., Joint=0., Stroke=0., Side=1.; int Beat=0, Bells=0, Whistles=0, Horns=0, Coals=0, Stop=-1; bool bNear=false, bKnown=false; };
    FRun Runs[island::TrainCount];

    // Lamps along the ceiling of the two carriages nearest to him, so that one sees by day who sits in there.
    struct FCeiling { class UPointLightComponent* Light[2]{}; int Body=-1; double Lit=0.; };
    FCeiling Ceiling[2];

    // Signals: an arm that rises, or lamps of which one burns.
    struct FSignal { FTransform Place; int Arm=-1, Lamp=-1, Shows=-1; double Up=0.; };
    TArray<FSignal> Signals;
    FMany Arms, Lamps[3];
    double NextLook=0.; int Settle=0;       // pictures that the lamps still have to be sent

    // Clocks: a face somewhere with a small and a big hand. Sort 0 stands on the platform, 1 hangs on a building.
    struct FClock { FTransform Face; int Sort=0, Slot=0; };
    TArray<FClock> Clocks;
    FMany Hands[2][2];                      // by sort: the small one, the big one
    int Minute=-1, Ticking=0;

    // Cases on the platform that tumble when he runs into them, and lie as they were a while later.
    struct FCase { FTransform Home; FVector P,V; double Yaw=0., Tilt=0., Spin=0., Rest=0., Lift=0.; int Sort=0, Slot=0, Station=0; bool bLoose=false; };
    TArray<FCase> Cases;
    FMany Loose[4]; int CaseWait=0;
    // The bell of the village station.
    FMany Chime; double ChimeSwing=0.; int ChimeRest=0;
    TArray<FTransform> ChimeAt;
    // The gold of Goudstad: the spout under the chute, the wheel on the platform, the heaps on the two goods trains and the lumps that fall.
    FMany Spout,Crank,Heaps,Lumps; struct FLump { FVector P,V; double Rest=-1., Spin=0.; bool bOut=false; }; TArray<FLump> Falling;
    double Down=0.,Wound=0.,NextLump=0.,Rattle=0.; int Cranks=-1; bool bLumps=false;
    FMany Balloons; TArray<FTransform> BalloonAt;
    // The forklift of Containerhaven: the truck, the inner mast, the forks, its four wheels, the three crates and who sits on it.
    FMany Hef[3],HefWheels,HefCrates[3]; double HefRolled=0.,HefSteer=0.,HefTurn=0.,HefFork=0.,NextPiep=0.,HefBig=1.; int HefHoots=-1,HefThuds=-1,HefMan=-1;

    // The lever on every platform, and beside it on a turntable a small model of the train that comes next.
    TArray<FTransform> LeverFoot,ModelFoot;
    FMany Levers; double LeverSwing=9.; int LeverRest=3,Pulls=0;
    FMany Models[8]; int ModelAt=-1,ModelShows=-1; double ModelPop=0.,ModelTurn=0.;

    // People. All of them are in AIslandPilot::Folk; here is what they are doing.
    struct FRider { int Who=-1; int64 Seat=-1; bool bNew=false; double Big=1.; };
    TArray<FRider> Riders; double NextSeats=0.;
    TArray<int> Drivers; TArray<double> DriverBig;     // one to a train
    TArray<int> Masters;                    // one to a station
    double MasterAt[island::StationCount]={}, MasterBig=1.;  // how far the station master has come forward to the train
    struct FGuest { int Who=-1; uint8 Does=0; int Slot=0, Train=-1; double Along=0., Out=0., Goal=0., Wait=0., Aim=0., Big=1.; bool bNew=false, bPast=false; };
    TArray<FGuest> Guests;                  // who come and go at the station he is at
    int Unloads=-1, OutLeft=0; double NextOut=0.;
    int GuestsAt=-1, GotIn=0, GotOut=0;

    // Every row of the railway that moves: nobody may build a wall round where it happens to stand at the start.
    template<class F> void Moving(F&& Each) const
    {
        const auto Go=[&](const FMany& Many) { if(Many.Body) Each(Many.Body); };
        for(const FMany& Many:Parts) Go(Many);
        for(const FMany& Many:Lamps) Go(Many);
        for(const auto& Sort:Hands) for(const FMany& Many:Sort) Go(Many);
        for(const FMany& Many:Loose) Go(Many);
        for(const FMany& Many:Models) Go(Many);
        Go(Arms); Go(Chime); Go(Balloons); Go(Levers);
    }

    // His own view from inside: 0 over the roof, 1 through the window.
    bool bInside=false, bWasAboard=false;
    double Inside=0., Sits=0.;              // how far the lens is inside, and how far he has sat down
    int SeatCar=-1, SeatNo=-1;
    int Looks=0, Blows=0, Coals=0;          // how often he did it himself: the buttons hop until then (IslandRailHud.cpp)
    double Standing=0., Shovel=0., LastSeat=0., Lean=0.;   // Lean: how far he hangs out of the window of the steam engine
    double CowLook[6]={}, DinoLook=0., Duck=0.;
    bool bCut=true;

    // Sounds: what was heard last (IslandRailSound.cpp).
    struct FHeard { int Horns=0, Whistles=0, Bells=0, Coals=0, Stop=-1; bool bOpen=false, bGong=false, bPulls=false; double Joint=0., Stroke=0.; } Heard[island::TrainCount];
    int HeardPulls=0; bool bGates[island::CrossingCount]={}, bSiding=false, bFirst=true, bOut=false;
    double Whistled[12]={}, Answer=0., NextMoo=0., Last=0.; int AnswerAt=-1;
};
