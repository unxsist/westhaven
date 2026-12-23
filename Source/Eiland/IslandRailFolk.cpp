// The people of the railway: who sits in the trains and looks out, who waits on the platform, gets in and gets out, the drivers, and the
// station master who comes forward for every train, whistles it away and whistles back when he sounds his horn. They are ordinary people
// of the town (IslandTownsfolk.cpp) whom somebody else holds: here is where they are and what they do.
#include "IslandGame.h"
#include "IslandRailShow.h"
#include "Camera/CameraComponent.h"
#include "IslandTownsfolk.inl"
#include <vector>

using namespace island;
using IslandTown::EDo;
using IslandTown::EHold;

namespace railfolk
{
#include "IslandRailPlan.inl"
constexpr double Lane=5.7;                               // where they walk along the platform, metres from the middle of the track
enum : uint8 { Gone, Waits, ToDoor, GetsOut, Leaves, Comes };
double FolkDeg(double A) { return FMath::RadiansToDegrees(A); }
FTransform FolkFrame(const Pose& C) { return FTransform(FRotator(FolkDeg(C.pitch),FolkDeg(C.yaw),0.),FVector(C.x,C.y,C.z)*100.); }
double Dice(int64 A,int B=0) { return FMath::Frac(FMath::Abs(FMath::Sin(double(A)*12.9898+B*78.233))*43758.5453); }
FVector Aside(double Along,double Out,double Up) { const RailPoint P=RailAt(Along); return FVector(P.x-FMath::Sin(P.yaw)*Out,P.y+FMath::Cos(P.yaw)*Out,P.z+Up); }
// Where they stand to wait, metres from the middle of the platform: clear of lamps, name boards, benches and the kiosk.
constexpr double Slots[]={-42.5,-37.5,-36.,-33.,-31.,-19.5,23.5,26.,30.5,33.,36.5,43.,47.};
// The people who get out and in: how far along a train its doors are, from the middle of each carriage.
int DoorsOf(int Look,int Car,double* Out)
{
    if(Look==Train::Express) { if(!Car) { Out[0]=2.6; return 1; } Out[0]=-6.35; Out[1]=6.35; return 2; }
    if(Look==Train::Panorama) { if(!Car) return 0; if(Car==3) { Out[0]=9.75; return 1; } Out[0]=-9.75; Out[1]=9.75; return 2; }
    if(Look==Train::Steam && Car) { Out[0]=-7.35; Out[1]=7.35; return 2; }
    return 0;
}
}
using namespace railfolk;

// The seats of a carriage: x, y, height of the cushion, the way one looks.
const float* AIslandPilot::RailSeats(int Look,int Car,int& Count)
{
    using namespace railfolk;
    const auto List=[&](const auto& All) { Count=int(UE_ARRAY_COUNT(All)); static_assert(sizeof(Zit)==16); return &All[0].x; };
    Count=0;
    switch(Look) {
    case Train::Express: return Car?List(ZitExpress):List(ZitExpressEngine);
    case Train::Steam: return Car?List(ZitSteam):nullptr;
    case Train::Panorama: return Car==1?List(ZitPanoramaTuin):Car==2?List(ZitPanoramaIJs):Car==3?List(ZitPanoramaSpeel):nullptr;
    default: return nullptr;
    }
}

// They are added to the people of the island after everybody else: whoever has a number keeps it.
void AIslandPilot::CrewRail()
{
    if(!RailShow) RailShow=MakeShared<FRailShow>();
    auto& S=*RailShow;
    const auto Somebody=[&](EFigure Set,int Nth) {
        const Station& Home=Stations()[0]; const FVector At=Aside(Home.at,Home.side*30.,0.);
        const int Id=AddFolk(Set,Nth,At.X,At.Y,At.Z,0.,0.,false);
        FFolk& F=Folk[Id]; F.bHeld=F.bDeck=true; F.bFaces=false; F.Rolls=255; F.Z=F.ZEnd=At.Z;
        return Id;
    };
    const auto Size=[&](int Id) { const double Big=Folk[Id].Size; Folk[Id].Size=.001; return Big; };
    for(int t=0;t<TrainCount;t++) { const bool bStokes=Game.rail.trains[size_t(t)].look==Train::Steam; const int Id=Somebody(bStokes?EFigure::Station:EFigure::Town,4100+t*7); if(!bStokes) Busy(Id,int(EDo::Sit)).Rest=uint8(EDo::Sit); S.DriverBig.Add(Size(Id)); S.Drivers.Add(Id); }
    for(int k=0;k<StationCount;k++) { const int Id=Somebody(EFigure::Station,k); S.MasterBig=Size(Id); S.Masters.Add(Id); }
    // Those who sit: grown-ups and children, talking, with a cup, or just looking out.
    for(int i=0;i<36;i++) {
        const bool bChild=i%3==1;
        const int Id=Somebody(bChild?EFigure::Kids:EFigure::Town,4200+i*13);
        FFolk& F=Busy(Id,int(i%5<2?EDo::Sittalk:EDo::Sit),!bChild && i%4==0?int(EHold::Cup):-1); F.Rest=uint8(EDo::Sit); F.bAct=true;
        FRailShow::FRider One; One.Who=Id; One.Big=Size(Id); S.Riders.Add(One);
    }
    // Those who come and go.
    for(int i=0;i<13;i++) {
        const bool bChild=i%4==3;
        const int Id=Somebody(bChild?EFigure::Kids:i%3==0?EFigure::Travel:EFigure::Town,4600+i*17);
        FRailShow::FGuest One; One.Who=Id; One.Big=Size(Id); S.Guests.Add(One);
    }
    // Who drives the forklift of Containerhaven: somebody in the clothes of a builder, both hands on the wheel.
    {
        const int Id=Somebody(EFigure::Crew,4950); FFolk& F=Folk[Id];
        if(F.Person>=0) { CastTown(F,4950,int(IslandTown::ERole::Build)); Recast(Id); Busy(Id,int(EDo::Seatdrive)).Rest=uint8(EDo::Seatdrive); }
        S.HefBig=Size(Id); S.HefMan=Id;
    }
}

void AIslandPilot::RailPeople(double Dt,const FVector& Eye)
{
    auto& S=*RailShow;
    if(!S.Masters.Num() || Folk.Num()<=S.Guests.Last().Who) return;
    const Railway& Line=Game.rail;
    const Pose& Me=Game.Player();
    const auto Hide=[&](int Who) { Folk[Who].Size=.001; };
    const auto Place=[&](FFolk& F,const FVector& At,double Face,double Size) { F.Spot=FVector2D(At.X,At.Y); F.Height=At.Z; F.Face=Face; F.Heading=Face; F.Size=Size; };

    // ---- The drivers. Whoever drives himself sends his driver to the other side of the footplate, or to the seat behind.
    double Nearest=1.e9; int Close=-1;
    for(int t=0;t<TrainCount;t++) {
        const Train& Ride=Line.trains[t];
        const FTransform Front=FolkFrame(Line.CarPose(t,0));
        const double Far=FVector::Dist(Front.GetLocation()*.01,Eye);
        for(int k=0;k<=Ride.cars && Ride.Passengers();k++) { const double Away=FVector::Dist(FolkFrame(Line.CarPose(t,k)).GetLocation()*.01,Eye); if(Away<Nearest) { Nearest=Away; Close=t; } }
        FFolk& F=Folk[S.Drivers[t]];
        // Somebody drives it himself, he or a friend; and with a third one beside them there is no room for the stoker.
        const bool bHis=(Line.aboard==t && Line.cab) || Line.Driver(t)>=0;
        bool bFull=Line.aboard==t && Line.mate; for(const auto& Friend:Line.friends) bFull|=Friend.train==t && Friend.mate;
        if(Far>120. || (bHis && (bFull || Ride.look!=Train::Steam))) { Hide(S.Drivers[t]); continue; }
        double X=0.,Y=0.,Z=0.;
        switch(Ride.look) {
        case Train::Steam: X=bHis?-1.95:-1.35; Y=bHis?-.72:.74; Z=1.34; break;
        // On the chair at the desk (Tools/rail: desk and chair): its cushion, less the height a seated figure has under it.
        case Train::Express: X=8.45; Z=1.555-IslandTown::Bench*S.DriverBig[t]; break;
        case Train::Panorama: X=7.09; Z=2.03-IslandTown::Bench*S.DriverBig[t]; break;
        default: X=5.18; Z=1.595-IslandTown::Bench*S.DriverBig[t]; break;
        }
        const FVector At=Front.TransformPosition(FVector(X,Y,Z)*100.)*.01;
        // On the footplate he looks out: to the platform, or to him when he waves or whistles.
        double Face=Front.Rotator().Yaw;
        if(Ride.look==Train::Steam) {
            const FVector To=Front.InverseTransformPosition(FVector(Me.x,Me.y,Me.z)*100.)*.01-FVector(X,Y,Z);
            if(!bHis && To.Size()<34.) Face+=FMath::Clamp(FolkDeg(FMath::Atan2(To.Y,To.X)),-120.,120.); else if(bHis) Face+=24.;
            const double Was=F.Face; Face=Was+FMath::Clamp(FMath::FindDeltaAngleDegrees(Was,Face),-Dt*160.,Dt*160.);
        }
        F.bCoach=Ride.look!=Train::Steam && !(S.Bare&128);
        Place(F,At,Face,S.DriverBig[t]);
    }

    // ---- Who drives the forklift.
    if(S.HefMan>=0) {
        const FTransform Truck=FolkFrame(Line.hef.At()); const FVector At=Truck.TransformPosition(FVector(-.36,0.,1.02-IslandTown::Bench*S.HefBig)*100.)*.01;
        if(FVector::Dist(At,Eye)>110.) Hide(S.HefMan); else Place(Folk[S.HefMan],At,Truck.Rotator().Yaw,S.HefBig);
    }

    // ---- The passengers of the nearest train: they sit where the seats are, the same ones as long as he is near.
    if(Line.aboard>=0 && Line.trains[size_t(Line.aboard)].Passengers()) { Close=Line.aboard; Nearest=0.; }
    if(Close<0 || Nearest>110.) { for(auto& R:S.Riders) if(R.Seat>=0) { R.Seat=-1; Hide(R.Who); } }
    else if(Dt<=0. || Game.time>=S.NextSeats || Game.time<S.NextSeats-1.) {
        S.NextSeats=Game.time+.4;
        const Train& Ride=Line.trains[size_t(Close)];
        struct FWant { int64 Key; double Cost; };
        TArray<FWant,TInlineAllocator<128>> Want;
        // Everybody who got out at the last station made room, and others came in: the trip number shuffles them.
        for(int k=0;k<=Ride.cars;k++) {
            int Count=0; const float* List=RailSeats(int(Ride.look),k,Count);
            if(!List) continue;
            const double Far=FVector::Dist(FolkFrame(Line.CarPose(Close,k)).GetLocation()*.01,Eye);
            if(Far>95.) continue;
            for(int i=0;i<Count;i++) {
                const int64 Key=Close*100000+k*1000+i;
                if(Line.aboard==Close && !Line.cab && k==S.SeatCar && S.SeatNo>=0) {
                    // His own seat, the one beside it and the one across stay free: he looks out, not into a face.
                    const float *Z=List+i*4,*Own=List+FMath::Clamp(S.SeatNo,0,Count-1)*4;
                    if(FMath::Abs(Z[0]-Own[0])<1.45 && Z[1]*Own[1]>0.) continue;
                }
                // Nor on the lap of a friend.
                bool bTaken=false; for(const auto& Friend:Line.friends) bTaken|=Friend.train==Close && Friend.car==k && !Friend.cab && !Friend.mate && FMath::Square(List[i*4]-Friend.x)+FMath::Square(List[i*4+1]-Friend.y)<.5;
                if(bTaken) continue;
                if(Dice(Key,3)<.40) Want.Add({Key,Far+6.*Dice(Key,5)});
            }
        }
        Want.Sort([](const FWant& A,const FWant& B) { return A.Cost<B.Cost; });
        if(Want.Num()>S.Riders.Num()) Want.SetNum(S.Riders.Num());
        TSet<int64> Has;
        for(const FWant& W:Want) Has.Add(W.Key);
        for(auto& R:S.Riders) if(R.Seat>=0) { if(Has.Contains(R.Seat)) Has.Remove(R.Seat); else { R.Seat=-1; Hide(R.Who); } }
        for(const FWant& W:Want) if(Has.Contains(W.Key)) {
            for(auto& R:S.Riders) if(R.Seat<0) { R.Seat=W.Key; R.bNew=true; break; }
        }
    }
    for(auto& R:S.Riders) {
        if(R.Seat<0) continue;
        const int t=int(R.Seat/100000), k=int(R.Seat/1000%100), i=int(R.Seat%1000);
        int Count=0; const float* List=RailSeats(int(Line.trains[size_t(t)].look),k,Count);
        if(!List || i>=Count) { R.Seat=-1; Hide(R.Who); continue; }
        const FTransform Car=FolkFrame(Line.CarPose(t,k));
        const float* Z=List+i*4;
        const FVector At=Car.TransformPosition(FVector(Z[0],Z[1],Z[2]-IslandTown::Bench*R.Big)*100.)*.01;
        FFolk& F=Folk[R.Who];
        // A train that was put elsewhere takes nobody along: far people are not drawn anew, so his body would stay behind in the air. He vanishes where he sat.
        if(FVector::Dist(At,Eye)>140.) { R.Seat=-1; Hide(R.Who); continue; }
        // Whoever sits under a roof needs no shadow of his own: every lamp of the station would draw it again each picture. In the open carriages only those close by have one.
        F.bCoach=!(S.Bare&128) && (Line.trains[size_t(t)].look!=Train::Panorama || FVector::Dist(At,Eye)>16.);
        Place(F,At,Car.Rotator().Yaw+Z[3],R.bNew?.001:R.Big);
        R.bNew=false;
    }

    // ---- The station master: at every station one, near the building, and at the edge when a train stands there.
    int Here=-1; double Least=150.;
    for(int k=0;k<StationCount;k++) {
        const Station& Stop=Stations()[size_t(k)];
        const RailPoint Mid=RailAt(Stop.at);
        const double Far=FMath::Max(0.,FVector::Dist2D(FVector(Mid.x,Mid.y,0.),Eye)-30.);
        FFolk& F=Folk[S.Masters[k]];
        if(Far<Least) { Least=Far; Here=k; }
        if(Far>125.) { if(F.Size>.01) Hide(S.Masters[k]); continue; }
        int Stands=-1; for(int t=0;t<TrainCount;t++) if(Line.trains[t].stop==k) Stands=t;
        const double Aim=Stands>=0?1.:0., Old=S.MasterAt[k];
        S.MasterAt[k]=Dt<=0.?Aim:Old+FMath::Clamp(Aim-Old,-Dt*.26,Dt*.26);
        const bool bWalks=FMath::Abs(Aim-S.MasterAt[k])>.002;
        const double Out=FMath::Lerp(7.0,3.1,S.MasterAt[k]);
        const FVector At=Aside(Stop.at-14.2,Stop.side*Out,Rail::Floor);
        const FVector To=FVector(Me.x,Me.y,Me.z)-At;
        double Face=FolkDeg(Mid.yaw)-Stop.side*90.;                       // to the rails
        if(bWalks) Face+=Aim>0.?0.:180.;
        else if(To.Size()<13. && Line.aboard<0) Face=FolkDeg(FMath::Atan2(To.Y,To.X));
        else if(Stands>=0) Face+=Stop.side*46.;                        // along the train
        F.Reach=bWalks?1.e9:0.; F.Pause=0.; F.bBack=false; F.Along=1.;
        const double Was=F.Size<.01?Face:F.Face;
        Place(F,At,Was+FMath::Clamp(FMath::FindDeltaAngleDegrees(Was,Face),-Dt*190.,Dt*190.),S.MasterBig);
    }

    // ---- The travellers of the station he is at.
    if(Here!=S.GuestsAt) {
        S.GuestsAt=Here;
        for(int i=0;i<S.Guests.Num();i++) {
            auto& G=S.Guests[i]; G.Does=Gone; G.Train=-1; G.Wait=4.+9.*Dice(i,Here+3); Hide(G.Who);
            if(Here<0 || i>=8) continue;
            const Station& Stop=Stations()[size_t(Here)];
            G.Does=Waits; G.Slot=(i*5+Here*3)%int(UE_ARRAY_COUNT(Slots)); G.Along=Stop.at+Slots[G.Slot]; G.Out=3.5+1.5*Dice(i,Here); G.bNew=true;
        }
    }
    if(Here<0) return;
    const Station& Stop=Stations()[size_t(Here)];
    int Stands=-1; for(int t=0;t<TrainCount;t++) if(Line.trains[t].stop==Here && Line.trains[t].Passengers()) Stands=t;
    const bool bOpen=Stands>=0 && Line.Doors(Stands)>.9 && (Line.trains[size_t(Stands)].dwell>3.6 || Dt<=0.);
    if(Stands!=S.Unloads && Stands>=0 && Stands==Line.aboard && Dt>0.) News.Horn=0.;       // there he is: they wave, the children cheer
    if(Stands!=S.Unloads) { S.Unloads=Stands; S.OutLeft=Stands>=0?5:0; S.NextOut=0.; }
    // The nearest door of the train that stands there, on the line.
    const auto Door=[&](double Along,double Shift) {
        double Best=1.e9,Where=Along;
        const Train& Ride=Line.trains[size_t(Stands)];
        for(int k=0;k<=Ride.cars;k++) { double D[2]; const int N=DoorsOf(int(Ride.look),k,D); for(int d=0;d<N;d++) { const double S2=Ride.Middle(k)+D[d]; if(FMath::Abs(S2-Along+Shift)<Best && FMath::Abs(S2-Stop.at)<53.) { Best=FMath::Abs(S2-Along+Shift); Where=S2; } } }
        return Where;
    };
    S.NextOut-=Dt;
    for(int i=0;i<S.Guests.Num();i++) {
        auto& G=S.Guests[i];
        FFolk& F=Folk[G.Who];
        const double Pace=FMath::Max(.8,double(TownReady() && F.Person>=0?TownCast(F).Walk.Speed:1.1f));
        const auto Walk=[&](double ToAlong,double ToOut) {
            const double Da=ToAlong-G.Along, Do=ToOut-G.Out, Far=FMath::Sqrt(Da*Da+Do*Do), Step=FMath::Min(Far,Pace*Dt);
            if(Far<.03) return true;
            G.Along+=Da/Far*Step; G.Out+=Do/Far*Step;
            const RailPoint P=RailAt(G.Along);
            // Along the line, and away from it on the side of the platform.
            G.Aim=FolkDeg(P.yaw+FMath::Atan2(Do*Stop.side,Da));
            return false;
        };
        // By the lane along the platform: first to it, then along, then across.
        const auto March=[&](double ToAlong,double ToOut) {
            if(FMath::Abs(ToAlong-G.Along)<.05) return Walk(ToAlong,ToOut);
            // Between the building and the platform straight across: there stand the posts of the canopy.
            const double Near=ToOut>7.?.15:1.2;
            if(FMath::Abs(ToAlong-G.Along)>Near && FMath::Abs(G.Out-Lane)>.05) { Walk(G.Along+(G.Out>7.?0.:FMath::Sign(ToAlong-G.Along)*.5*FMath::Abs(G.Out-Lane)),Lane); return false; }
            Walk(ToAlong,FMath::Abs(ToAlong-G.Along)>Near?Lane:ToOut); return false;
        };
        bool bWalks=true; double Low=0.;
        const double Exit=Stop.at+Stop.side*DoorAt(Here), Beside=Exit+Stop.side*.85;       // in and out of the building past the post before its door
        switch(G.Does) {
        case Waits: {
            bWalks=false;
            const RailPoint P=RailAt(G.Along);
            G.Aim=FolkDeg(P.yaw)-Stop.side*90.+(Stands<0?-Stop.side*34.*(Dice(i,9)<.6):0.);                  // he looks where the train will come from
            if(bOpen && Dice(i,Stands+Here*5)<.8 && Line.trains[size_t(Stands)].stood>2.2+1.6*Dice(i,2)) { G.Does=ToDoor; G.Goal=Door(G.Along,0.); }
            break;
        }
        case ToDoor:
            if(!bOpen && G.Out>2.6) { G.Does=Waits; bWalks=false; break; }
            if(March(G.Goal,1.45)) { S.GotIn++; G.Does=Gone; G.Wait=9.+16.*Dice(i,int(Game.time)); }
            break;
        case GetsOut: if(Walk(G.Goal,4.4)) { G.Does=Leaves; G.bPast=false; } break;
        case Leaves:
            if(!G.bPast) G.bPast=March(Beside,9.6);
            else if(Walk(Exit,10.3)) { G.Does=Gone; G.Wait=8.+14.*Dice(i,int(Game.time)); }
            break;
        case Comes: if(!G.bPast) G.bPast=Walk(Beside,9.6); else if(March(Stop.at+Slots[G.Slot],G.Goal)) G.Does=Waits; break;
        default:
            bWalks=false; G.Wait-=Dt;
            if(bOpen && S.OutLeft>0 && S.NextOut<=0. && Dt>0.) {
                // Out of a door, the nearest to him first: there he sees it.
                const double Span=RailNearest(Eye); S.OutLeft--; S.GotOut++; S.NextOut=.75;
                G.Does=GetsOut; G.Goal=G.Along=Door(Span,(S.OutLeft-2)*9.); G.Out=1.35; G.bNew=true;
            } else if(G.Wait<=0. && Dt>0.) {
                bool bFull=false; const int Slot=int(Dice(i,int(Game.time*3.))*UE_ARRAY_COUNT(Slots))%int(UE_ARRAY_COUNT(Slots));
                int Many=0; for(const auto& O:S.Guests) { bFull|=O.Does!=Gone && O.Slot==Slot; Many+=O.Does==Waits || O.Does==Comes; }
                if(!bFull && Many<8) { G.Does=Comes; G.bPast=false; G.Slot=Slot; G.Along=Exit; G.Out=10.3; G.Goal=3.5+1.5*Dice(i,int(Game.time)); G.bNew=true; } else G.Wait=2.;
            }
            break;
        }
        if(G.Does==Gone) { if(F.Size>.01) Hide(G.Who); continue; }
        // From the platform down to the square, and in at the door.
        if(G.Out>8.25) Low=.45*FMath::SmoothStep(8.25,9.4,G.Out);
        F.Reach=bWalks?1.e9:0.; F.Pause=0.; F.bBack=false; F.Along=1.; F.bAct=!bWalks && i%2==0;
        FVector At=Aside(G.Along,Stop.side*G.Out,Rail::Floor-Low+(G.Out<1.75?.02:0.));
        // Whoever steps aside for him stays on the platform.
        FVector2D Off=F.Off;
        { const RailPoint P=RailAt(G.Along); const FVector2D Side2(-FMath::Sin(P.yaw)*Stop.side,FMath::Cos(P.yaw)*Stop.side); const double In=Off|Side2; if(G.Out+In<2.2 && In<0.) Off+=Side2*FMath::Min(-In,2.2-G.Out-In); }
        const double Was=G.bNew?G.Aim:F.Face;
        const double Turn=Was+FMath::Clamp(FMath::FindDeltaAngleDegrees(Was,G.Aim),-Dt*260.,Dt*260.);
        if(F.RunLeft<=0.) Place(F,At+FVector(Off.X,Off.Y,0.),Turn,G.bNew?.001:G.Big); else { F.Spot=FVector2D(At.X+Off.X,At.Y+Off.Y); F.Height=At.Z; }
        G.bNew=false;
    }
}

// How far along the line somebody stands who is beside it.
double AIslandPilot::RailNearest(const FVector& Who)
{
    double Along=0.,Side=0.,Rails=0.;
    return RailNear(Who.X,Who.Y,90.,Along,Side,Rails)?Along:0.;
}
// The door of each station, metres from the middle of its building.
double AIslandPilot::DoorAt(int Station)
{
    static const double X[13]={-3.6,0.,0.,-1.6,0.,0.,.75,1.15,0.,1.25,-1.65,0.,2.2};
    return X[FMath::Clamp(Station,0,12)];
}
