#include "IslandGame.h"
#include "IslandShine.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;

namespace
{
double EaseOut(double X) { return 1.-FMath::Square(1.-FMath::Clamp(X,0.,1.)); }
void PositionVehicle(USceneComponent* Obj,const Pose& V)
{
    Obj->SetRelativeLocationAndRotation(FVector(V.x,V.y,V.z)*100.,
        FRotator(FMath::RadiansToDegrees(V.pitch),FMath::RadiansToDegrees(V.yaw),FMath::RadiansToDegrees(V.bank)));
}
void VisibleWhen(USceneComponent* Obj,bool Visible)
{
    if(Obj->IsVisible()!=Visible) Obj->SetVisibility(Visible,true);
}
// For a model that turns up somewhere else. The renderer would take the jump for speed, and smear it
// across the screen for one frame. Clearing that alone does not help when it moves in the same frame:
// then it has to be handed to the renderer anew.
void ForgetMotion(USceneComponent* Root,bool Again)
{
    TArray<USceneComponent*> Parts;
    Root->GetChildrenComponents(true,Parts);
    for(auto* Part:Parts) if(Part->IsVisible()) if(auto* Mesh=Cast<UPrimitiveComponent>(Part)) {
        Mesh->ResetSceneVelocity();
        if(Again) Mesh->MarkRenderStateDirty();
    }
}
}

void AIslandPilot::BindTraffic(const Pose& Listener)
{
    RoadView.Focus(Roads.Cars(),Listener);
    constexpr int Paints[]={0x6a727b,0x353942,0xb9b5b1,0x183559,0x871924,0x222326,0xced0d4,
        0x346d89,0xe2ddd1,0x1d3232,0xa9bbc0,0x973120,0xd66a21,0x344c6c,0x171719,
        0xb8a797,0x408f85,0xc0c7ca,0x2d3f60,0xe7e5df};
    constexpr int Buses[]={0x1d76ad,0xb82e1c,0xec921d,0x1d6b69};
    for(int i=0;i<Cars.Num();i++) {
        FAuto& Rig=Cars[i];
        const int D=RoadView.Slots()[i].driver;
        if(D<0) {
            if(Rig.Driver>=0) { ForgetMotion(Rig.Root,false); VisibleWhen(Rig.Root,false); }
            Rig.Driver=-1;
            continue;
        }
        if(D==Rig.Driver) continue;
        const Driver& Agent=Roads.Cars()[D];
        if(Rig.Driver>=0 && Game.sound!=Cue::Reset) ForgetMotion(Rig.Root,true);      // after a cut in the picture nothing smears
        PositionVehicle(Rig.Root,Agent.p);
        VisibleWhen(Rig.Root,true);
        const int C=Agent.type==Body::Cab?0xf9b020:Agent.type==Body::Bus?Buses[Agent.paint%4]:
                Agent.type==Body::Van && D%3==0?0xe7e6dc:Paints[Agent.paint];
        // Imported sports cars and small cars wear the bright colours he knows them in.
        constexpr int Vivid[]={0xffd21f,0xff6a13,0xd40000,0x1e7bff,0x7ed321,0xf4f4f4,0x8e2de2,0x00c2a8,
            0x16181c,0xff3d7f,0xc0c4c8,0x0b3d91};
        const int Shade=Rig.Tints==1?Vivid[(Agent.paint*5+D)%12]:C;
        const auto Tint=FLinearColor::FromSRGBColor(FColor((Shade>>16)&255,(Shade>>8)&255,Shade&255));
        if(Rig.Coats.Num()) { if(Rig.Tints!=2) for(auto* Coat:Rig.Coats) Coat->SetVectorParameterValue(TEXT("Tint"),Tint); }
        else if(Rig.Finish) Rig.Finish->SetVectorParameterValue(
            Agent.type==Body::Coupe?TEXT("Paint Tint"):TEXT("Tint"),Tint);
        Rig.Driver=D;
        Rig.Colour=Tint;
        Rig.Blink=0;
        for(auto* Blinker:Rig.Indicator) Blinker->SetVisibility(false);
        for(auto* Beam:Rig.Beam) if(Beam) Beam->SetVisibility(false);
        Rig.bBeam=false; Rig.Honk=Agent.honk;
    }
    NextBind=Game.time+.158;
}

void AIslandPilot::AnimateIsland(double Dt)
{
    const double T=Game.time;
    const Pose& P=Game.Player();
    const auto Move=PositionVehicle;
    const auto Distance3D=[&](USceneComponent* Obj) {
        return FVector::Distance(Obj->GetRelativeLocation(),WorldPoint(P))*.01;
    };
    const auto Wash=[&](USceneComponent* Foam,USceneComponent* Boat,double Width,double Length) {
        const auto Loc=Boat->GetRelativeLocation();
        LayFoam(Foam,Loc.X*.01,Loc.Y*.01,FMath::DegreesToRadians(Boat->GetRelativeRotation().Yaw),Length,Width);
    };
    if(T<LastClock) { Roads.Build(); NextBind=-1.; NextHonk=0.; }
    LastClock=T;
    // Traffic makes room for a horn, and for the lights of an emergency ride.
    Roads.lookout=Game.run!=Free;
    const bool Foots=Game.active==Foot;
    Roads.rideLength=Foots?.6:FMath::Max(2.,Game.Ride().length); Roads.rideWidth=Foots?.6:FMath::Max(1.,Game.Ride().width);
    Dieren::Schim Beast; const bool Mount=Game.dieren.Schaduw(Beast) && !Beast.flies;          // on the back of an animal: they wait for all of that
    Pose Q=P; if(Mount) { Roads.rideLength=Beast.length; Roads.rideWidth=Beast.width; Q.x=Beast.x; Q.y=Beast.y; Q.z=Beast.z; Q.yaw=Beast.yaw; Q.speed=Beast.speed; }
    for(int i=0;i<int(Roads.gates.size()) && i<int(Crossings().size());i++) Roads.gates[i].shut=Game.rail.shut[i] || Game.rail.barrier[i]>.05;
    WerfShow.Kleed.Traffic(*this);
    if(Dt>0.) Roads.Step(Dt,Q,Game.active==Foot && !Mount,Game.sound==Cue::Horn || Game.siren);
    if(T>=NextBind || Dt<=0. || Game.sound==Cue::Reset) BindTraffic(P);
    for(auto& Junction:Intersections) {
        const int Lamp=Wreck.Lies(Junction.Weak)?3:int(TrafficLight(Junction.X,Junction.Y,true,Roads.Clock()+Roads.lamps));
        if(Lamp!=Junction.Last) {
            for(int i=0;i<3;i++) Junction.Lamp[i]->SetVisibility(i==Lamp);
            Junction.Last=Lamp;
        }
    }
    auto Spin=[](FAuto& Rig,double Angle,double Steer) {
        const double Roll=FMath::RadiansToDegrees(Angle);
        for(int i=0;i<4;i++) Rig.Axle[i]->SetRelativeRotation(FRotator(Roll,
            i<2?FMath::RadiansToDegrees(Steer):0.,0.));
    };
    USceneComponent* Nearest=JumpCars[0].Root;
    double Closest=1.e7;
    const auto Hear=[&](USceneComponent* Root) {
        const double Range=Distance3D(Root);
        if(Range<Closest) { Closest=Range; Nearest=Root; }
        return Range;
    };
    Race.Step(Game,Dt);
    if(Race.course!=Free && Game.Sailing()) for(int i=0;i<2;i++) if(Race.speed[i]>1.) Game.Furrow(3000+i,Race.racers[i],7.2,2.4);
    const bool Sprint=Race.course==CrossingRun;
    VisibleWhen(SprintCar.Root,Sprint);
    for(int i=0;i<2+int(Sprint);i++) {
        auto& Partner=i<2?JumpCars[i]:SprintCar;
        const Pose DriverPose=i<2?JumpPartner(i,Game.convoyTime):Race.racers[0];
        Move(Partner.Root,DriverPose);
        Partner.Rotation=Wrap(Partner.Rotation-Dt*DriverPose.speed/.393);
        if(Hear(Partner.Root)<150.) Spin(Partner,Partner.Rotation,0.);
    }
    const double Dusk=FMath::RoundToDouble(FMath::Clamp(1.25-1.6*Game.weather.Daylight(),0.,1.)*12.)/12.;
    for(auto& Rig:Cars) {
        if(Rig.Driver<0) continue;
        const Driver& D=Roads.Cars()[Rig.Driver];
        const FVector Was=Rig.Root->GetRelativeLocation();
        Pose On=D.p; if(!D.loose) Game.klein.Wijk(Game,On.x,On.y,On.z,1.3,22.);          // round the feet of a giant
        if(FVector::DistSquared(Was,WorldPoint(P))<FMath::Square(12000.)) On.z+=FMath::Max(0.,RoadDeck.Rise(On.x,On.y,On.z)-.05);      // on the asphalt; the models stand five centimetres up
        Move(Rig.Root,On);
        // After a crash it comes back on the road somewhere else.
        if(Game.sound!=Cue::Reset && FVector::DistSquared(Was,Rig.Root->GetRelativeLocation())>FMath::Square(2000.)) ForgetMotion(Rig.Root,true);
        const double Range=Hear(Rig.Root);
        // The brake lights of a queue show from afar.
        const bool Braking=D.brake>.28;
        if(Braking!=Rig.Braking) {
            Rig.Braking=Braking;
            for(auto* Lamp:Rig.Lights) if(Lamp) {
                if(D.type==Body::Coupe && !Rig.Coats.Num()) Lamp->SetScalarParameterValue(TEXT("EmissivePower"),Braking?6.f:0.f);
                else Lamp->SetVectorParameterValue(TEXT("Tint"),
                    Braking?FLinearColor(3.9f,.041f,.005f):FLinearColor(.29f,.007f,.005f));
            }
        }
        if(Rig.Cabin) {
            // Further away the body comes upright, so that nobody drives on with the tilt of a bend.
            const double Soft=FMath::Clamp((130.-Range)/24.,0.,1.);
            if(Soft>0. || !Rig.Cabin->GetRelativeRotation().IsZero())
                Rig.Cabin->SetRelativeLocationAndRotation(FVector(0.,0.,D.heave*Soft*100.),
                    FRotator(FMath::RadiansToDegrees(D.dive*Soft),0.,FMath::RadiansToDegrees(D.lean*Soft)));
        }
        // Real lamps in the imported bodies: headlights after dark, brake lights and, close by, the indicators.
        if(Rig.Coats.Num() || Rig.Tints==2) {
            const bool Near=Range<165., Winks=Near && FMath::Abs(D.indicate)>.08 && FMath::Fmod(T+Rig.Driver*.37,.85)<.41;
            const float Say[shine::Count]={Near && D.flash>.3 && FMath::Fmod(T,.3)<.17?1.4f:float(.06+.94*Dusk),Braking?1.f:0.f,float(.12+.88*Dusk),0.f,Winks && D.indicate<0.?1.f:0.f,Winks && D.indicate>0.?1.f:0.f,0.f,0.f};
            shine::Tell(Rig.Root,Say,Rig.Said,!Rig.bTold); Rig.bTold=true;
        }
        if(Range>165.) { Rig.Honk=D.honk; continue; }
        if(Range<106.) Spin(Rig,D.wheels,D.steer);
        // Somebody wants to pass: a toot, and a flash of the headlights.
        if(D.honk>0. && Rig.Honk<=0. && Range<95. && T>NextHonk) {
            const FVector Off=(Rig.Root->GetRelativeLocation()-WorldPoint(P))*.01;
            const double Aside=(Off.Y*FMath::Cos(ViewYaw)-Off.X*FMath::Sin(ViewYaw))/FMath::Max(6.,Range);
            Sounds.Play(D.type==Body::Bus?ESound::horn_truck:D.type==Body::Coupe?ESound::horn_car:ESound::horn_small,.34/(1.+FMath::Square(Range/30.)),
                FMath::Clamp(Aside,-1.,1.)*.8,.92+.16*FMath::Frac(Rig.Driver*.618));
            NextHonk=T+.7;
        }
        Rig.Honk=D.honk;
        const bool Beams=D.flash>.3 && FMath::Fmod(T,.3)<.17;
        if(Beams!=Rig.bBeam) { Rig.bBeam=Beams; for(auto* Beam:Rig.Beam) if(Beam) Beam->SetVisibility(Beams); }
        const int Flash=FMath::Abs(D.indicate)>.08 && FMath::Fmod(T+Rig.Driver*.37,.85)<.41?(D.indicate<0.?-1:1):0;
        if(Rig.Blink!=Flash) {
            Rig.Indicator[0]->SetVisibility(Flash<0);
            Rig.Indicator[1]->SetVisibility(Flash>0);
            Rig.Blink=Flash;
        }
    }
    const auto Offset=(Nearest->GetRelativeLocation()-WorldPoint(P))*.01;
    const double Side=Offset.Y*FMath::Cos(ViewYaw)-Offset.X*FMath::Sin(ViewYaw);
    PassSide=Approach(PassSide,FMath::Clamp(Side/FMath::Max(4.,Closest*.77),-1.,1.),Dt*9.);
    const double Rush=FMath::Clamp(FMath::Abs(P.speed)/54.,.19,1.);
    PassRush=Approach(PassRush,Rush/(1.+FMath::Square(Closest/10.)),Dt*6.);
    const double Loud=1./(1.+FMath::Square(Closest/17.));
    Passing=Approach(Passing,Dt>0.?FMath::Clamp((Loud-NearbyCar)*.25/Dt,-.45,.45):0.,Dt*2.7);
    NearbyCar=Approach(NearbyCar,Loud,Dt*3.1);
    {   // Its engine, higher as it comes and lower as it goes.
        double Pace_=14.; gehoor::Voice Sort=gehoor::sport;
        for(const auto& Rig:Cars) if(Rig.Root==Nearest && Rig.Driver>=0) { const Driver& D=Roads.Cars()[Rig.Driver]; Pace_=FMath::Abs(D.p.speed); Sort=D.type==Body::Bus?gehoor::vracht:D.type==Body::Coupe?gehoor::sport:gehoor::klein; }
        HearPasser(Dt,Offset,Closest,Pace_,Sort,false);
    }

    double PlaneDistance=5000.; const USceneComponent* NearPlane=nullptr; bool bPlaneJet=false;
    for(int j=0;j<AirShow.Num();j++) {
        Pose V;
        if(j<AirCount) V=AirTraffic(j,T).pose;
        else {
            const double F=Game.flightTime,S=j==AirCount?-1.:1.;
            const bool Flying=F>=0. && F<28.;
            VisibleWhen(AirShow[j],Flying);
            if(!Flying) continue;
            const double Split=FMath::Max(0.,F-7.9);
            const double A=FMath::Min(Split*.21,1.24);
            V.x=-417.+77.*FMath::Min(F,7.9)+366.67*FMath::Sin(A)+FMath::Max(0.,Split-5.905)*25.;
            V.y=S*(20.+6.*FMath::Cos(F*.73)+366.67*(1.-FMath::Cos(A))+FMath::Max(0.,Split-5.905)*73.);
            V.z=32.+43.*EaseOut((F-2.2)/5.7)+Split*19.+S*2.6;
            V.yaw=S*A; V.pitch=Split>0.?.24:.105;
            V.bank=S*(A*.68+2.*PI*EaseOut((F-6.1)/2.05));
            V.z=FMath::Max(V.z,Terrain(V.x,V.y)+23.);
        }
        Move(AirShow[j],V);
        const double D=Distance3D(AirShow[j]);
        if(Rotors[j] && D<750.) Rotors[j]->SetRelativeRotation(FRotator(0,0,T*1740.));
        if(j>=AirCount || AirTraffic(j,T).model!=Airframe::Balloon)
            if(D<PlaneDistance) { PlaneDistance=D; NearPlane=AirShow[j]; bPlaneJet=j>=AirCount || AirTraffic(j,T).model==Airframe::Jet; }
    }
    NearbyPlane=Approach(NearbyPlane,1./(1.+FMath::Square(PlaneDistance/75.)),Dt*2.8);
    if(NearPlane) HearPasser(Dt,(NearPlane->GetRelativeLocation()-WorldPoint(P))*.01,PlaneDistance,0.,bPlaneJet?gehoor::straal:gehoor::prop,true); else EarScene.plane.on=false;
    Pose Tow=Game.tender;
    Tow=Game.Riding(Tow,7.2,2.4);
    Move(Tender,Tow);
    Strobe->SetVisibility(Game.delivered<=0. && (Game.towing || FMath::Fmod(T,.93)<.45));
    Rope->SetVisibility(Game.towing);
    if(Game.towing) {
        const FVector A=WorldPoint(P)+FVector(-FMath::Cos(P.yaw)*333.,-FMath::Sin(P.yaw)*333.,86.);
        const FVector B=WorldPoint(Tow)+FVector(FMath::Cos(Tow.yaw)*327.,FMath::Sin(Tow.yaw)*327.,106.);
        Rope->SetRelativeLocationAndRotation((A+B)*.5,(B-A).Rotation());
        Rope->SetRelativeScale3D(FVector((B-A).Size()*.01,.092,.092));
    }
    double BoatDistance=500.;
    for(int j=0;j<Flotilla.Num();j++) {
        const auto Boat=SeaTraffic(j,T);
        // It steers clear of a speedboat, exactly as the simulation reckons.
        const double Long=Boat.model==Vessel::Ferry?24.:Boat.model==Vessel::Yacht?14.:Boat.model==Vessel::Sailing?9.:7.2;
        Pose Afloat1=Game.crash.GiveWay(Game,Boat.pose,Long*Boat.size);
        if(FMath::Abs(Afloat1.x-P.x)<420. && FMath::Abs(Afloat1.y-P.y)<420.) Afloat1=Game.Riding(Afloat1,Long*Boat.size,Long*.31*Boat.size);
        // The wind leans on a sail, and it lies over further in every gust.
        if(Boat.model==Vessel::Sailing) {
            const auto Gust=Game.Wind(5.);
            Afloat1.bank+=FMath::Clamp((Gust.y*FMath::Cos(Afloat1.yaw)-Gust.x*FMath::Sin(Afloat1.yaw))*.035,-.26,.26);
        }
        Move(Flotilla[j],Afloat1);
        const double D=Distance3D(Flotilla[j]);
        const bool Sail=Boat.model==Vessel::Sailing;
        const double Size=Boat.size*(Boat.model==Vessel::Ferry?2.16:Boat.model==Vessel::Yacht?1.46:Sail?.52:.9);
        Wash(BoatWash[j],Flotilla[j],Size,Size*(.63+Boat.pose.speed*.019));
        BoatDistance=FMath::Min(BoatDistance,Sail?D*1.6:D);
    }
    const bool Regatta=Race.course>=HarbourRun;
    for(int j=0;j<RacingBoats;j++) {
        auto* Foam=BoatWash[SeaCount+j];
        VisibleWhen(RaceCraft[j],Regatta);
        const bool OnPlane=Regatta && Race.speed[j]>1.;
        VisibleWhen(Foam,OnPlane);
        if(!Regatta) continue;
        Move(RaceCraft[j],Race.racers[j]);
        if(OnPlane) Wash(Foam,RaceCraft[j],.96,.21+.027*Race.speed[j]);
        BoatDistance=FMath::Min(BoatDistance,Distance3D(RaceCraft[j]));
    }
    Boats=1./(1.+FMath::Square(BoatDistance/81.));
    // Birds follow a moving leader. The flock gains height and veers away if approached.
    constexpr double Areas[][3]={{at::VX(-431.),at::VY(22.),20.},{-401.,319.,12.},{Lakes[0].x-13.,Lakes[0].y+176.,9.},
        {Lakes[1].x,Lakes[1].y-165.,10.},{1200.,86.,21.},{at::SX(726.),at::SY(-41.),43.}};
    double BirdDistance=500.;
    for(int i=0;i<Flock.Num();i++) {
        const auto& Area=Areas[i/9];
        const double A=T*.163+(i%9)*.113, R=81.+14.*FMath::Sin(i*4.4);
        Pose V{Area[0]+R*FMath::Cos(A),Area[1]+R*FMath::Sin(A),Area[2]+3.*FMath::Sin(A*3.+i),
               A+PI*.5,.04,.18};
        V.z+=14.*FMath::Clamp(1.-Distance(P,V)/29.,0.,1.); Game.dieren.Ruimt(V.x,V.y,V.z);        // never between the lens and him (IslandDieren.h)
        const double Flap=FMath::Sin(T*12.+i)*26.*FMath::Max(0.,FMath::Cos(T*1.37+i*.72));
        for(int k=0;k<2;k++)
            Blades[i*2+k]->SetRelativeRotation(FRotator(0.,0.,(k?1.:-1.)*(Flap-4.)));
        Move(Flock[i],V);
        BirdDistance=FMath::Min(BirdDistance,Distance3D(Flock[i]));
    }
    Birds=1./(1.+FMath::Square(BirdDistance/72.));
    if(Game.sound==Cue::Horn) HornEcho=3.;
    HornEcho=FMath::Max(0.,HornEcho-Dt);
    for (int i=0;i<Windmills.Num();i++)
        Windmills[i]->SetRelativeRotation(FRotator(0,0,T*(35.+i*.65)));
}
