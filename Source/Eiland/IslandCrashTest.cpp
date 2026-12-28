#include "IslandGame.h"
#include "Camera/CameraComponent.h"

using namespace island;

// The crash stages of the smoke test: ram a car, topple a lamp, set off the barrels by day
// and by night, fly a plane into a tower, let a wreck of a car go bang and run a boat
// aground. Each one checks that he walks away from it and that a new ride is waiting.
void AIslandPilot::TestCrash(int Step,Control& Input,bool First,double Frame)
{
    auto& C=Game.crash;
    const Pose& P=Game.Player();
    static double FrameSum=0.,FrameMost=0.,FrameLast=0.;
    static int FrameCount=0,FrameSkip=0,Prey=0;
    const double Now=FPlatformTime::Seconds();
    // Writing a picture takes a fifth of a second: those frames do not count.
    if(First) FrameSkip=3;
    if(FrameSkip>0) --FrameSkip;
    else if(!First) { FrameSum+=Now-FrameLast; FrameMost=FMath::Max(FrameMost,Now-FrameLast); ++FrameCount; }
    FrameLast=Now;
    const auto Shoot=[&](const FString& Name) { Capture(Name); FrameSkip=4; };
    const auto Next=[&](const TCHAR* Name) {
        UE_LOG(LogTemp,Display,TEXT("ISLAND_STEP %d %s / %.1fm, %.1fm, %.1fm, %d hits %d broken %d bangs"),TestStage,Name,P.x,P.y,P.z,
            C.hits,C.broken,C.blasts);
        Shoot(Name);
        // How long a frame really took, now that the game does not wait for the clock.
        UE_LOG(LogTemp,Display,TEXT("ISLAND_NOTE frames: %.1f ms on average, %.1f ms the longest"),FrameSum*1000./FMath::Max(1,FrameCount),FrameMost*1000.);
        FrameSum=FrameMost=0.; FrameCount=0;
        TestTimer=0.; TestStage++;
        PlayStage=PlayIndex=0;
        bPhoto=false;
    };
    const auto Fail=[&](const TCHAR* What) {
        UE_LOG(LogTemp,Error,TEXT("ISLAND_CRASH_FAIL %s: ride %d at %.1f %.1f %.1f, %.1f m/s, %d hits %d broken %d bangs"),What,int(Game.active),
            P.x,P.y,P.z,P.speed,C.hits,C.broken,C.blasts);
    };
    // Seconds since the thing this stage waits for, or -1.
    const double Since=PlayStage?(PlayIndex+=1)*Frame:-1.;
    const auto Once=[&](double At) { return Since>At && Since<=At+Frame; };
    const auto Take=[&](std::initializer_list<const char*> Names,Pose Start) {
        Game.EndCall();
        Game.Travel(0);
        C.Clear(Game);
        C.Renew(Game);
        Game.fleet[Foot]={Start.x,Start.y,Start.z,Start.yaw};
        Game.Summon(PickModel(Names));
        Start.z=Start.z>0.?Start.z:Game.Floor(Start.x,Start.y,10.);
        Game.fleet[Garage]=Start;
        Game.airborne=Game.Flying() && Start.z>Game.Floor(Start.x,Start.y,Start.z)+3.;
        Game.hold=Start.z;
        ViewYaw=Start.yaw; ViewPitch=-.15;
        UpdateWorld(0.);
    };
    const auto Film=[&](FVector Eye,FVector Aim) { bPhoto=true; PhotoEye=Eye*100.; PhotoAim=Aim*100.; };
    // He lands on his feet and the new ride is there.
    const auto Safe=[&](const TCHAR* Name,const TCHAR* Shot) {
        const bool Landed=Game.active==Foot && !Game.airborne && C.lost<0 && Game.present[Garage];
        if(Since<1.5 || (!Landed && Since<24.)) return;
        if(!Landed) Fail(Name);
        else if(Distance(Game.fleet[Garage],P)>40.) Fail(TEXT("new ride too far away"));
        Next(Shot);
    };
    switch(Step) {
    case 0: {
        if(First) {
            // Behind any car that has a straight piece of city street to itself.
            Game.weather.Set(Climate::Sunny,13.);
            int Best=0;
            double Least=1.e9;
            for(int i=0;i<int(Roads.Cars().size());i++) {
                const Driver& D=Roads.Cars()[i];
                if(D.loose || D.type==Body::Bus || D.p.speed<7.) continue;
                const double Off=FMath::Abs(D.p.x+2070.)+3.*FMath::Abs(D.p.y+90.);
                if(Off<Least && !Game.Obstructed(D.p.x-18.*FMath::Cos(D.p.yaw),D.p.y-18.*FMath::Sin(D.p.yaw),D.p.z+.5,2.)) { Least=Off; Best=i; }
            }
            Pose At=Roads.Cars()[Best].p;
            // So close that it has no time to move over.
            At.x-=8.5*FMath::Cos(At.yaw); At.y-=8.5*FMath::Sin(At.yaw);
            At.speed=34.;
            Take({"Aventador","SportGT"},At);
            PlayIndex=C.hits;
            Prey=Best;
        }
        Input.go=1.;
        if(PlayStage==0) {
            // It moves out of his way, so he has to aim.
            const Pose& Car=Roads.Cars()[Prey].p;
            Input.steer=FMath::Clamp(Wrap(FMath::Atan2(Car.y-P.y,Car.x-P.x)-P.yaw)*5.,-1.,1.);
        }
        if(PlayStage==0 && !C.loose.empty()) { PlayStage=1; PlayIndex=0; }
        if(Once(.12)) Shoot(TEXT("62-botsing"));
        if(Once(.5)) Shoot(TEXT("62-vlucht"));
        if(Since>1.6 || TestTimer>7.) {
            if(PlayStage==0 || Game.active!=Garage) Fail(TEXT("ram"));
            Next(TEXT("62-daarna"));
        }
        break;
    }
    case 1: {
        if(First) {
            // Along a flat piece of pavement of the new city, straight at a lamp.
            int Best=-1;
            double Least=1.e9;
            const auto Gate=wijk::Place("nieuw/poort-west");
            for(int i=0;i<int(C.frails.size());i++) {
                const Frail& F=C.frails[i];
                const double Off=FMath::Abs(F.x-Gate.x-150.)+FMath::Abs(F.y-Gate.y);
                if(F.kind!=Brittle::Lamp || Off>Least || Off>900.) continue;
                const double Floor=Surface(F.x,F.y);
                // With nothing in the way, and nothing that would fall first.
                bool Alone=true;
                for(double D=0.;D<20.;D+=2.) Alone=Alone && FMath::Abs(Surface(F.x-D,F.y)-Floor)<.35;
                for(const Frail& G:C.frails) Alone=Alone && (&G==&F || G.x>F.x-.5 || G.x<F.x-17. || FMath::Abs(G.y-F.y)>1.2);
                for(double D=2.;D<17. && Alone;D+=1.5) Alone=!Game.Obstructed(F.x-D,F.y,Floor+.5,1.1);
                if(Alone) { Least=Off; Best=i; }
            }
            if(Best<0) { Fail(TEXT("no lamp")); Next(TEXT("63-geen")); break; }
            const Frail& F=C.frails[Best];
            const double Floor=Surface(F.x,F.y);
            Take({"Raptor","GKlasse","Suv"},{F.x-14.,F.y,Surface(F.x-14.,F.y),0.,0.,0.,24.});
            PlayIndex=C.broken;
            Film({F.x+13.,F.y-15.,Floor+1.6},{F.x+3.,F.y,Floor+1.5});
        }
        Input.go=1.;
        if(PlayStage==0 && C.broken>PlayIndex) { PlayStage=1; PlayIndex=0; }
        if(Once(.3)) Shoot(TEXT("63-lantaarn"));
        if(Since>1.2 || TestTimer>6.) {
            if(PlayStage==0) Fail(TEXT("lamp"));
            Next(TEXT("63-om"));
        }
        break;
    }
    case 2:
    case 3: {
        const bool Night=Step==3;
        if(First) {
            Game.weather.Set(Climate::Sunny,Night?23.:10.);
            for(auto& Toy1:Game.props) if(Toy1.kind==Toy::Fuel) {
                Toy1.x=Toy1.hx; Toy1.y=Toy1.hy; Toy1.z=Toy1.hz; Toy1.yaw=Toy1.hyaw;
                Toy1.awake=Toy1.moved=false;
            }
            Take({"Aventador","SportGT"},{at::PX(-846.),at::PY(37.1),Ground,0.,0.,0.,27.});
            PlayIndex=C.blasts;
        }
        if(Night) Film({at::PX(-828.),at::PY(64.),7.},{at::PX(-799.),at::PY(37.),5.5});
        Input.go=PlayStage?0.:1.;
        if(PlayStage==0 && C.blasts>PlayIndex) { PlayStage=1; PlayIndex=0; }
        const auto Shot=[&](const TCHAR* Part) { Shoot(FString(Night?TEXT("65-nacht"):TEXT("64-vaten"))+Part); };
        if(Once(.04)) Shot(TEXT("-a"));
        if(Once(.2)) Shot(TEXT("-b"));
        if(Once(.5)) Shot(TEXT("-c"));
        if(Once(1.)) Shot(TEXT("-d"));
        if(Once(2.2)) Shot(TEXT("-e"));
        if(Since>4.5 || TestTimer>9.) {
            if(C.blasts<6) Fail(TEXT("barrels"));
            Next(Night?TEXT("65-nacht-rook"):TEXT("64-vaten-rook"));
        }
        break;
    }
    case 4: {
        // Into the tower at the waterfront, high above the ground.
        static double X=0.,Y=0.,Up=0.;
        if(First) {
            Game.weather.Set(Climate::Sunny,16.);
            // The tallest building of the new city that has nothing beside it on the west.
            Up=0.;
            for(const Block& B:Game.walls) {
                if(B.halfX<6. || B.halfY<6. || B.top<=Up || B.top<60. || !wijk::Planned(B.x,B.y)) continue;
                bool Free=true;
                for(double D=B.halfX+14.;D<130.;D+=8.) Free=Free && !Game.Obstructed(B.x-D,B.y,B.top-12.,5.);
                if(Free) { Up=B.top; X=B.x-B.halfX+9.; Y=B.y; }
            }
            if(Up<=0.) { Fail(TEXT("no tower")); Next(TEXT("66-mis")); break; }
            Take({"Plane"},{X-52.,Y,Up-10.,0.,0.,0.,66.});
            PlayIndex=C.blasts;
        }
        Input.go=1.;
        if(PlayStage==0 && C.blasts>PlayIndex) { PlayStage=1; PlayIndex=0; }
        if(PlayStage) { Input.go=.6; Input.viewYaw=ViewYaw; }
        if(Once(.08)) Shoot(TEXT("66-vliegtuig-a"));
        if(Once(.45)) Shoot(TEXT("66-vliegtuig-b"));
        if(Once(1.1)) Shoot(TEXT("66-vliegtuig-c"));
        // From this high he sails down freely first and opens the parachute lower.
        if(Once(7.)) { if(Game.active!=Foot || !Game.chute) Fail(TEXT("parachute")); Shoot(TEXT("66-parachute")); }
        if(PlayStage==0 && TestTimer>8.) { Fail(TEXT("tower")); Next(TEXT("66-mis")); }
        else if(PlayStage) Safe(TEXT("after the plane"),TEXT("66-nieuw"));
        break;
    }
    case 5: {
        // A car that has had enough, in the city at night.
        if(First) {
            Game.weather.Set(Climate::Sunny,22.5);
            { constexpr wijk::Stek K=wijk::Place("slippen"); Take({"Aventador","SportGT"},{K.x,K.y,K.z,K.yaw,0.,0.,4.}); }
            C.condition[Garage]=.32;
            PlayIndex=C.blasts;
        }
        Input.go=TestTimer<1.6?.3:0.;
        if(TestTimer>1. && TestTimer<=1.+Frame) Shoot(TEXT("67-schade"));
        if(TestTimer>1.6 && TestTimer<=1.6+Frame) { C.condition[Garage]=0.; C.fuse=Crash::Fuse; C.fused=Garage; }
        if(TestTimer>2.6 && TestTimer<=2.6+Frame) Shoot(TEXT("67-piept"));
        if(PlayStage==0 && C.blasts>PlayIndex) { PlayStage=1; PlayIndex=0; }
        if(Once(.04)) Shoot(TEXT("67-knal-a"));
        if(Once(.22)) Shoot(TEXT("67-knal-b"));
        if(Once(.6)) Shoot(TEXT("67-knal-c"));
        if(PlayStage==0 && TestTimer>8.) { Fail(TEXT("fuse")); Next(TEXT("67-niets")); }
        else if(PlayStage) Safe(TEXT("after the car"),TEXT("67-nieuw"));
        break;
    }
    case 6: {
        // The demolition yard from end to end: crates, glass, old cars, barrels and chimneys.
        if(First) {
            Game.weather.Set(Climate::Sunny,15.);
            Take({"MonsterTruck","Raptor"},{BoomX,BoomY-97.,Ground,UE_TWO_PI*.25});
            // He would get into the one that stands ready there. This is another one, and two in one place push each other out of the way.
            for(int V=1;V<VehicleCount;V++) if(V!=Garage && Game.present[V] && Distance(Game.fleet[V],Game.fleet[Garage])<9.) Game.present[V]=false;
            PlayIndex=0;
        }
        static int Broken=0,Bangs=0,Shown=0;
        if(First) { Broken=C.broken; Bangs=C.blasts; Shown=0; }
        Input.go=1.; Input.boost=true;
        const double Marks[]={-59.,-40.,-20.};
        const TCHAR* Shots[]={TEXT("69-kisten"),TEXT("69-glas"),TEXT("69-autos")};
        if(Shown<3 && Game.active==Garage && P.y>BoomY+Marks[Shown]) Shoot(Shots[Shown++]);
        if(PlayStage==0 && C.blasts>Bangs) { PlayStage=1; PlayIndex=0; }
        if(PlayStage) { Input.go=0.; Film({BoomX-46.,BoomY-22.,13.},{BoomX,BoomY+20.,7.}); }
        if(Once(.12)) Shoot(TEXT("69-sloop-a"));
        if(Once(.6)) Shoot(TEXT("69-sloop-b"));
        if(Once(1.3)) Shoot(TEXT("69-sloop-c"));
        if(Once(2.6)) Shoot(TEXT("69-sloop-d"));
        if(Since>6. || TestTimer>14.) {
            if(C.broken-Broken<4 || C.blasts-Bangs<10) Fail(TEXT("yard"));
            UE_LOG(LogTemp,Display,TEXT("ISLAND_NOTE yard: %d things broke, %d bangs"),C.broken-Broken,C.blasts-Bangs);
            Next(TEXT("69-stof"));
        }
        break;
    }
    default: {
        // A speedboat flat out into the beach wall of the harbour.
        if(First) {
            Game.weather.Set(Climate::Sunny,11.);
            Game.Travel(2);
            Game.active=Launch;
            Game.Recover();
            // Out on open water, where the whole column shows.
            const Pose Berth=Game.fleet[Launch];
            for(int k=0;k<96;k++) {
                const double A=k*PI/8.,Reach=90.+30.*(k/16);
                const FVector2D At(Berth.x+FMath::Cos(A)*Reach,Berth.y+FMath::Sin(A)*Reach);
                bool Free=true;
                for(int j=0;j<24 && Free;j++) {
                    const double B=j*PI/8.,R=j<16?42.:18.,X=At.X+FMath::Cos(B)*R,Y=At.Y+FMath::Sin(B)*R;
                    Free=Surface(X,Y)<-1.5 && !Game.Obstructed(X,Y,.6,8.);
                }
                if(Free) { Game.fleet[Launch].x=At.X; Game.fleet[Launch].y=At.Y; break; }
            }
            UpdateWorld(0.);
            C.condition[Launch]=0.; C.fuse=1.; C.fused=Launch;
            PlayIndex=C.blasts;
        }
        Input.go=PlayStage?0.:1.;
        if(PlayStage==0 && C.blasts>PlayIndex) { PlayStage=1; PlayIndex=0; }
        if(Once(.1)) Shoot(TEXT("68-water-a"));
        if(Once(.5)) Shoot(TEXT("68-water-b"));
        if(Once(1.1)) Shoot(TEXT("68-water-c"));
        if(PlayStage==0 && TestTimer>8.) { Fail(TEXT("boat")); Next(TEXT("68-niets")); }
        else if(PlayStage && Since>1.5 && ((C.lost<0 && Game.present[Launch] && !Game.airborne) || Since>26.)) {
            if(C.lost>=0 || Game.splash>0.) Fail(TEXT("after the boat"));
            Game.weather.Set(Climate::Sunny,10.);
            Next(TEXT("68-nieuw"));
        }
    }
    }
}
