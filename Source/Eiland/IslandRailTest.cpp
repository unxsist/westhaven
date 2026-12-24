// -IslandRail: the railway and the launch centre played through the real controls, the way a child would,
// with a photograph at every step. Keys and the mouse go in where the keyboard's would (as CheckInput does);
// the test only puts him and the trains where a step begins, so it never waits minutes for a train.
// Every step that does not get where it should within its time says ISLAND_RAIL_FAIL and ends the run.
// At the end: ISLAND_RAIL_PASS <steps>. Tools/Test.ps1 -Rail starts it; with -Tape it also keeps what was heard,
// and ISLAND_TAPE <moment> <seconds> marks where in the tape the train, the horn, the launch and a crossing are,
// each with a line of the guide over it, so the mix can be measured (work/rail/tape.py).
#include "IslandGame.h"
#include "IslandRailShow.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

using namespace island;

namespace
{
double Wrap2(double A) { return FMath::UnwindRadians(A); }
// A point beside the line, out to the right of the way the trains run, on the platform floor.
Pose Aside(double Along,double Out)
{
    const RailPoint R=RailAt(Along);
    Pose P;
    P.x=R.x-FMath::Sin(R.yaw)*Out; P.y=R.y+FMath::Cos(R.yaw)*Out; P.z=R.z+Rail::Floor;
    P.yaw=R.yaw;
    return P;
}
int StationCalled(const char* Id) { for(int k=0;k<StationCount;k++) if(!FCStringAnsi::Strcmp(Stations()[k].id,Id)) return k; return -1; }
}

void AIslandPilot::RailTest()
{
    APlayerController* PC=CastChecked<APlayerController>(GetController());
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    FViewport* Viewport=GetWorld()->GetGameViewport()->Viewport;
    const auto Send=[&](const FKey& Key,bool Down) {
        PC->InputKey(FInputKeyEventArgs(Viewport,Device,Key,Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    // Keys held down from one frame to the next; a tap goes down now and up in the next frame.
    const auto Hold=[&](const FKey& Key,bool Down) {
        const bool Was=RailHeld.Contains(Key);
        if(Down==Was) return;
        Send(Key,Down);
        if(Down) RailHeld.Add(Key); else RailHeld.Remove(Key);
    };
    const auto Tap=[&](const FKey& Key) { Send(Key,true); RailTaps.Add(Key); };
    for(const FKey& Key:RailTapsOld) Send(Key,false);
    RailTapsOld=RailTaps; RailTaps.Reset();
    const auto Release=[&]() { for(const FKey& Key:TArray<FKey>(RailHeld.Array())) Hold(Key,false); };
    // The mouse turns the view, as far as it takes to look that way.
    const auto LookTo=[&](double Yaw) {
        const double Turn=Wrap2(Yaw-ViewYaw);
        if(FMath::Abs(Turn)>.02) PC->InputKey(FInputKeyEventArgs(Viewport,Device,EKeys::MouseX,float(FMath::Clamp(Turn,-.6,.6)/.0022),1.f/30.f,1,FPlatformTime::Cycles64()));
    };
    const double Frame=1./30.;
    RailTimer+=Frame; RailClock+=Frame;
    const bool First=RailTimer<Frame*1.5;
    Railway& Line=Game.rail;
    Spaceport& Port=Game.space;
    const Pose& P=Game.Player();
    const auto Next=[&](const TCHAR* Name) {
        UE_LOG(LogTemp,Display,TEXT("ISLAND_RAIL_STEP %d %s / %.1f %.1f %.1f"),RailStep,Name,P.x,P.y,P.z);
        Capture(FString::Printf(TEXT("rail-%02d-%s"),RailStep,Name));
        Release();
        RailTimer=0.; RailStep++;
    };
    const auto Fail=[&](const TCHAR* What) {
        UE_LOG(LogTemp,Error,TEXT("ISLAND_RAIL_FAIL step %d %s / he %.1f %.1f %.1f, train %d aboard %d cab %d, rocket %d trip %d suit %d"),
            RailStep,What,P.x,P.y,P.z,RailTrain,Line.aboard,int(Line.cab),int(Port.stage),int(Port.trip),int(Port.suit));
        Capture(FString::Printf(TEXT("rail-%02d-FAIL"),RailStep));
        RailStep=1000; RailTimer=0.;
    };
    const auto Late=[&](double Seconds,const TCHAR* What) { if(RailTimer>Seconds) { Fail(What); return true; } return false; };
    const auto TapeMark=[&](const TCHAR* What) { UE_LOG(LogTemp,Display,TEXT("ISLAND_TAPE %s %.2f"),What,TapeSamples/double(klank::Rate)); };
    // The mouse up and down: how high he looks.
    const auto PitchTo=[&](double Pitch) {
        const double Tilt=Pitch-ViewPitch;
        if(FMath::Abs(Tilt)>.02) PC->InputKey(FInputKeyEventArgs(Viewport,Device,EKeys::MouseY,float(FMath::Clamp(Tilt,-.5,.5)/.0018),1.f/30.f,1,FPlatformTime::Cycles64()));
    };
    // Walk towards a point on the floor: look there and hold the key, until he is close.
    const auto WalkTo=[&](double X,double Y,double Within) {
        const double Far=FMath::Sqrt(FMath::Square(X-P.x)+FMath::Square(Y-P.y));
        LookTo(FMath::Atan2(Y-P.y,X-P.x));
        Hold(EKeys::W,Far>Within);
        return Far<=Within;
    };
    const auto Put=[&](const Pose& Where) {
        Game.fleet[Foot]=Where; Game.airborne=false; Game.fleet[Foot].speed=0.;
        ViewYaw=Where.yaw;
        UpdateWorld(0.);
    };
    // Three stations in a row, not far from each other: the village and the two after it as long as they lie like that, else the three that lie nearest
    // (on the line round the archipelago: Cruiseschip, Mijn huis, Oude stad). Called Dorp, Base and Mere here, whatever they are.
    static const int Dorp=[] {
        const auto Far=[](int k) { const int Two=StationNext(StationNext(k)); return RailAhead(Stations()[size_t(k)].at,Stations()[size_t(Two)].at); };
        int Best=StationCalled("dorp"); if(Best>=0 && Far(Best)<3000.) return Best;
        Best=0; for(int k=1;k<StationCount;k++) if(Far(k)<Far(Best)) Best=k;
        return Best;
    }();
    const int Base=StationNext(Dorp), Mere=StationNext(Base);
    const auto Named=[](int k) { return FString(UTF8_TO_TCHAR(Stations()[size_t(k)].name)); };
    // Train 0 there, at that speed, and the seven others spread over the far side of the line.
    const auto Trains=[&](double At,double Speed) {
        const double L=RailLength();
        for(Train& Each:Line.trains) { Each.stop=-1; Each.dwell=Each.rest=0.; Each.off=Each.down=-1.; Each.speed=0.; Each.driven=false; }
        RailTrain=0; Line.trains[0].s=FMath::Fmod(At+L,L); Line.trains[0].speed=Speed;
        for(int t=1;t<TrainCount;t++) Line.trains[size_t(t)].s=FMath::Fmod(Line.trains[0].s+L*(.35+.5*t/TrainCount),L);
    };
    if(RailStep>=1000 && RailStep<2000) {
        Release();
        if(RailTimer>1.) FPlatformMisc::RequestExitWithStatus(false,3);
        return;
    }
    if(RailClock>1500.) { Fail(TEXT("too long")); return; }
    switch(RailStep) {
    // ---------------------------------------------------------------- the train
    case 0:
        if(First) {
            Game.Restart(); Game.Recover();
            // The express a little before Dorp, the others well out of its way.
            Trains(Stations()[Dorp].at-420.,16.);
            UE_LOG(LogTemp,Display,TEXT("ISLAND_RAIL_LINE %s, %s, %s"),*Named(Dorp),*Named(Base),*Named(Mere));
            // On the square side of the platform at Dorp, facing the rails.
            const Station& St=Stations()[Dorp];
            Pose Start=Aside(St.at-26.,St.side*(Rail::Edge+Rail::Width-.8));
            Start.yaw=Wrap2(Start.yaw-St.side*PI*.5);
            Put(Start);
        }
        if(RailTimer>1.) {
            const Station& St=Stations()[Dorp];
            const Pose Edge=Aside(St.at-26.,St.side*(Rail::Edge+2.));
            if(WalkTo(Edge.x,Edge.y,.8)) {
                if(StationNear(P.x,P.y,P.z,1.5)!=Dorp) Fail(TEXT("not on the platform"));
                else Next(TEXT("perron"));
            }
        }
        if(RailStep==0) Late(12.,TEXT("walk to the platform"));
        break;
    case 1: {
        const Train& T=Line.trains[RailTrain];
        const double Away=RailAhead(T.s,Stations()[Dorp].at);
        if(Away<140. && Away>90. && RailTimer>.5 && !RailShot) { Capture(TEXT("rail-01b-trein-komt")); RailShot=true; }
        if(T.stop==Dorp) { RailShot=false; Next(TEXT("trein-staat")); }
        else Late(70.,TEXT("no train stopped at Dorp"));
        break;
    }
    case 2:
        if(First) Tap(EKeys::E);
        if(RailTimer>.3) {
            if(Line.aboard==RailTrain && !Line.cab) Next(TEXT("ingestapt"));
            else Fail(TEXT("the key did not take him aboard"));
        }
        break;
    case 3:
        // From his own seat, and back: the lens sits inside the carriage, under the roof and between the walls.
        if(RailTimer>=2. && RailTimer-Frame<2.) Tap(EKeys::Q);
        if(RailTimer>=5. && RailTimer-Frame<5.) {
            const FVector Eye=Camera->GetComponentLocation()*.01; double Along=0.,Out=0.,Rails=0.;
            const bool bOn=RailNear(Eye.X,Eye.Y,30.,Along,Out,Rails);
            UE_LOG(LogTemp,Display,TEXT("ISLAND_RAIL_SEAT inside %.2f, %.2f m beside the middle, %.2f above the rails, carriage %d seat %d"),RailInside(),Out,Eye.Z-Rails,RailShow?RailShow->SeatCar:-1,RailShow?RailShow->SeatNo:-1);
            if(!bOn || RailInside()<.99 || FMath::Abs(Out)>1.45 || Eye.Z-Rails<1.6 || Eye.Z-Rails>3.4) { Fail(TEXT("not in his own seat")); break; }
            Capture(TEXT("rail-03b-raam"));
            Tap(EKeys::Q);
        }
        if(RailTimer>=7.5 && RailTimer-Frame<7.5 && RailInside()>.01) { Fail(TEXT("the lens stayed inside")); break; }
        // Riding along: the guide speaks over the wheels.
        if(RailTimer>8. && !RailShot) { TapeMark(TEXT("rijden")); Voice.Say(FName(*(FString(TEXT("rail_st_"))+UTF8_TO_TCHAR(Stations()[size_t(Base)].id))),0.,10.); RailShot=true; }
        {
            // He stays seated until the next station is so near that the train lets him out there and not beside the line (Railway::Halt): asked
            // sooner, it halts at the first place where he can stand. That is step 30.
            const Train& T=Line.trains[RailTrain];
            const double Ahead=RailAhead(T.s,StopMark(Base));
            if(T.speed>5. && RailTimer>12. && Ahead<T.speed*T.speed/3.6+4.+FMath::Max(120.,T.speed*12.)-8.) {
                UE_LOG(LogTemp,Display,TEXT("ISLAND_RAIL_ASKS %.0f m before %s at %.1f m/s"),Ahead,*Named(Base),T.speed);
                RailShot=false; Next(TEXT("rijden"));
            } else Late(120.,T.speed>5.?TEXT("the next station never came near"):TEXT("the train did not leave"));
        }
        break;
    case 4:
        if(First) Tap(EKeys::E);
        if(RailTimer>.3) {
            if(Line.leaving && Line.aboard==RailTrain) Next(TEXT("uitstappen-gevraagd"));
            else Fail(TEXT("asking to get off did nothing"));
        }
        break;
    case 5:
        if(Line.aboard<0) {
            if(StationNear(P.x,P.y,P.z,1.5)!=Base) { Fail(*FString::Printf(TEXT("let out away from %s"),*Named(Base))); break; }
            if(RailShow) UE_LOG(LogTemp,Display,TEXT("ISLAND_RAIL_FOLK %d got in, %d got out, %d riders seated"),RailShow->GotIn,RailShow->GotOut,RailShow->Riders.FilterByPredicate([](const FRailShow::FRider& R) { return R.Seat>=0; }).Num());
            Next(TEXT("uitgestapt"));
            // At once to the front of the engine, before it leaves again.
            const Train& T=Line.trains[RailTrain];
            const Station& St=Stations()[Base];
            Pose Front=Aside(T.s-5.,St.side*(Rail::Edge+1.8));
            Front.yaw=Wrap2(Front.yaw+St.side*PI*.5);
            Put(Front);
        } else Late(120.,TEXT("never let out"));
        break;
    case 6:
        if(First) Tap(EKeys::E);
        if(RailTimer>.3) {
            if(Line.aboard==RailTrain && Line.cab) Next(TEXT("cabine"));
            else Fail(TEXT("no cab from the front of the engine"));
        }
        break;
    case 7:
        Hold(EKeys::W,true);
        if(RailTimer>9.) {
            if(Line.trains[RailTrain].speed>5.) {
                Next(TEXT("gas")); RailCount=Line.trains[RailTrain].horns; Tap(EKeys::H);
                TapeMark(TEXT("toeter")); Voice.Say(TEXT("rail_cab"),0.,8.);
            }
            else Fail(TEXT("the gas did not move the train"));
        }
        break;
    case 8:
        if(RailTimer>.3) {
            if(Line.trains[RailTrain].horns>RailCount) Next(TEXT("toeter"));
            else Fail(TEXT("no horn"));
        }
        break;
    case 9: {
        // Drive on and brake for the next station: the front of the engine a little before the end of the platform.
        const Train& T=Line.trains[RailTrain];
        if(First) RailCount=Line.good;
        const double Want=RailAhead(T.s,Stations()[Mere].at+44.);
        const double Need=T.speed*T.speed/(2.*1.42)+T.speed*.25+1.5;
        const bool Brake=Want<Need || Want>RailLength()-200.;
        Hold(EKeys::W,!Brake && T.stop<0);
        Hold(EKeys::S,Brake && T.speed>.05);
        if(T.stop==Mere && T.speed<=.05) {
            if(Line.good>RailCount) Next(TEXT("netjes-gestopt"));
            else { UE_LOG(LogTemp,Display,TEXT("ISLAND_RAIL_NOTE stopped at %s, not nicely (%.1f m)"),*Named(Mere),Want); Next(TEXT("gestopt")); }
        } else Late(150.,*FString::Printf(TEXT("did not stop at %s"),*Named(Mere)));
        break;
    }
    case 10:
        if(First) Tap(EKeys::E);
        if(RailTimer>.3) {
            if(Line.aboard<0 && StationNear(P.x,P.y,P.z,1.5)==Mere) Next(TEXT("uit-de-cabine"));
            else Fail(TEXT("could not get out of the cab"));
        }
        break;
    // ---------------------------------------------------------------- mission control
    case 11:
        if(First) {
            Put(Pose{RocketX+20.,RocketY+138.2,3.06,PI});
            Capture(TEXT("rail-11a-vluchtleiding-binnen"));
        }
        if(RailTimer<1.) break;
        // It stands on its pad, whole, and does not go by itself while he walks to the button.
        if(Port.stage!=Spaceport::Waiting || Port.made<Spaceport::Building) { Late(170.,TEXT("the rocket never waited")); break; }
        Port.clock=FMath::Max(Port.clock,9.);
        if(WalkTo(RocketX+9.,RocketY+137.1,.9)) { Hold(EKeys::W,false); Next(TEXT("bij-de-knop")); }
        else Late(170.,TEXT("could not walk to the red button"));
        break;
    case 12:
        if(First) { RailCount=Port.presses; LookTo(-PI*.5); Tap(EKeys::E); }
        if(RailTimer>.4) {
            if(Port.presses>RailCount && Port.stage==Spaceport::Counting) Next(TEXT("knop-ingedrukt"));
            else Fail(TEXT("the red button did nothing"));
        }
        break;
    case 13:
        // He counts along at the window; at ignition the picture goes outside and follows the rocket up
        // (LaunchCamera). Pictures low by the pad, on the way up and at the clouds; then any button brings him back.
        if(First) RailCount=0;
        LookTo(-PI*.5); PitchTo(.26);
        if(Port.stage==Spaceport::Counting && Port.clock<5. && Port.clock>Spaceport::Ignition && !RailShot) { Capture(TEXT("rail-13a-aftellen")); RailShot=true; }
        if(LaunchCam>=0. && RailCount==0) { TapeMark(TEXT("lancering")); RailCount=1; }
        if(LaunchCam>4.6 && RailCount==1) { Capture(TEXT("rail-13b-lanceercamera-laag")); RailCount=2; }
        if(LaunchCam>6. && RailCount==2) { Voice.Say(TEXT("space_wait"),0.,8.); RailCount=3; }
        if(LaunchCam>10. && RailCount==3) { Capture(TEXT("rail-13c-lanceercamera-omhoog")); RailCount=4; }
        if(LaunchCam>19. && RailCount==4) { Capture(TEXT("rail-13d-lanceercamera-wolken")); RailCount=5; }
        if(LaunchCam>19.6 && RailCount==5) { Tap(EKeys::SpaceBar); RailCount=6; RailTimer=.1; }    // not 0: that would count as a first frame
        if(RailCount==6 && RailTimer>.5) {
            const double Back=Camera?FVector::Dist(Camera->GetComponentLocation()*.01,FVector(P.x,P.y,P.z)):999.;
            if(LaunchCam<0. && Back<25. && InMissionControl()) { TapeMark(TEXT("lancering-einde")); RailShot=false; Next(TEXT("terug-in-vluchtleiding")); }
            else Fail(TEXT("a button did not bring him back from the launch camera"));
            break;
        }
        if(RailCount==0) Late(45.,TEXT("no launch camera at ignition"));
        else Late(60.,TEXT("the launch camera did not run its course"));
        break;
    case 14:
        PitchTo(-.15);
        if(First) Put(Pose{RocketX-21.,RocketY+139.,3.06,-PI*.5});
        if(WalkTo(RocketX-21.,RocketY+133.6,.7)) {
            if(RailTimer>3. && !Port.suit) { Tap(EKeys::E); RailTimer=1.5; }
            if(Port.suit) Next(TEXT("ruimtepak"));
        }
        Late(20.,TEXT("no suit"));
        break;
    // ---------------------------------------------------------------- the tower, the arm, the hatch
    case 15:
        if(First) Put(Pose{RocketX-9.,RocketY-24.,Spaceport::Deck+.06,0.});
        if(Game.Lifting()) { Hold(EKeys::W,false); if(RailTimer>5. && !RailShot) { Capture(TEXT("rail-15a-lift")); RailShot=true; } }
        else if(P.z<20.) WalkTo(RocketX+1.,RocketY-24.,.3);
        if(!Game.Lifting() && P.z>70.) { RailShot=false; Next(TEXT("boven-in-de-toren")); }
        else Late(60.,TEXT("the lift did not take him up"));
        break;
    case 16:
        // The arm is drawn back until the rocket of his own launch is home and whole again: over a minute.
        if(Port.bridge<.98) { Hold(EKeys::W,false); LookTo(PI*.5); Late(150.,TEXT("the arm never came back")); break; }
        if(WalkTo(Spaceport::HatchX,Spaceport::HatchY-1.2,.8)) Next(TEXT("over-de-arm"));
        else Late(160.,TEXT("could not walk the arm"));
        break;
    case 17:
        LookTo(PI*.5);
        if(Port.AtLift(Game) && RailTimer>.5) { Tap(EKeys::E); RailStep=18; RailTimer=0.; }
        else Late(140.,TEXT("the hatch never opened for him"));
        break;
    case 18:
        if(RailTimer>.4) {
            if(Port.aboard && Port.hatch) Next(TEXT("door-het-luik"));
            else Fail(TEXT("not aboard through the hatch"));
        }
        break;
    case 19:
        if(Port.stage==Spaceport::Rising && Port.height>600. && !RailShot) { Capture(TEXT("rail-19a-vlucht")); RailShot=true; }
        if(Port.trip==Spaceport::Floating && Port.tripClock>2.) { RailShot=false; Next(TEXT("bij-het-ruimtestation")); }
        else Late(150.,TEXT("never reached the station"));
        break;
    case 20: {
        // Float to the nearest star and take it.
        if(First) RailCount=Game.stars;
        const Pickup* Near=nullptr; double Best=1e9;
        for(const Pickup& Thing:Game.pickups) if(Thing.kind==Item::Star && !Thing.taken && Thing.z>Spaceport::StationZ-200.) {
            const double D=FVector::Dist(FVector(Thing.x,Thing.y,Thing.z),FVector(P.x,P.y,P.z));
            if(D<Best) { Best=D; Near=&Thing; }
        }
        if(Game.stars>RailCount) { RailShot=false; Next(TEXT("ster-gepakt")); break; }
        if(!Near) { Fail(TEXT("no star left up there")); break; }
        // The station has rooms and walls now: from the open side of that star, with nothing between them.
        if(First) for(int K=0;K<48;K++) {
            const double Way=K*PI/12.,Up=K<24?0.:-1.6,X=Near->x+3.2*FMath::Cos(Way),Y=Near->y+3.2*FMath::Sin(Way),Z=Near->z-.8+Up; bool Open=true;
            for(double U=0.;U<=1.;U+=.1) Open&=Ruimte::Hull(FMath::Lerp(X,Near->x,U)-Spaceport::StationX,FMath::Lerp(Y,Near->y,U)-Spaceport::StationY,FMath::Lerp(Z,Near->z-.8,U)+.6-Spaceport::StationZ)>.55;
            if(Open) { Put(Pose{X,Y,Z,Way+PI}); break; }
        }
        LookTo(FMath::Atan2(Near->y-P.y,Near->x-P.x));
        const double Dz=Near->z-(P.z+.8);
        Hold(EKeys::W,FMath::Sqrt(FMath::Square(Near->x-P.x)+FMath::Square(Near->y-P.y))>.6);
        Hold(EKeys::SpaceBar,Dz>.6); Hold(EKeys::C,Dz<-.6);
        if(RailTimer>1.5 && !RailShot) { Capture(TEXT("rail-20a-zweven")); RailShot=true; }
        Late(60.,TEXT("could not reach a star"));
        break;
    }
    case 21: {
        // His progress written to the test's own file, read back and compared: never his own save.
        TArray<bool> Before; for(const Pickup& Thing:Game.pickups) if(Thing.kind==Item::Star) Before.Add(Thing.taken);
        const int Stars=Game.stars;
        const FString File=FPaths::ProjectSavedDir()/TEXT("WesthavenRailTest.sav");
        // His story as it would be written now, with the suit on: the suit must not be in it.
        const FString Tale=UTF8_TO_TCHAR(Saga.Pack().c_str());
        const FString Text=ProgressText(Tale);
        if(!FFileHelper::SaveStringToFile(Text,*File)) { Fail(TEXT("could not write the test save")); break; }
        for(Pickup& Thing:Game.pickups) if(Thing.kind==Item::Star) Thing.taken=false;
        Game.stars=0;
        FString Back;
        FFileHelper::LoadFileToString(Back,*File);
        ReadProgress(Back);
        TArray<bool> After; for(const Pickup& Thing:Game.pickups) if(Thing.kind==Item::Star) After.Add(Thing.taken);
        const int Ones=[&]{ int N=0; for(bool B:Before) N+=B?1:0; return N; }();
        FString Flags; Text.Split(TEXT("stars="),nullptr,&Flags); Flags.Split(TEXT("\n"),&Flags,nullptr);
        // Everything read back is written out again the same, character for character.
        const bool Same=ProgressText(Lore.Saved)==Text;
        UE_LOG(LogTemp,Display,TEXT("ISLAND_RAIL_SAVE stars %d before, %d after, %d flags (%d in the file, %d of them set), outfit %d suit %d, text the same %d"),
            Stars,Game.stars,Before.Num(),Flags.Len(),Ones,Saga.look.outfit,int(Port.suit),int(Same));
        if(Before!=After || Stars!=Game.stars || Flags.Len()!=Before.Num() || !Same || Saga.look.outfit==7) { Fail(TEXT("the save did not come back the same")); break; }
        Next(TEXT("opgeslagen-en-gelezen"));
        break;
    }
    case 22:
        // The way home is the door above the capsule, where he came in; anywhere else up there the same key is a puff of his jet pack.
        if(First) { RailCount=0; Port.vx=Port.vy=Port.vz=0.; Put(Pose{Spaceport::StationX,Spaceport::StationY,Spaceport::StationZ-6.4,PI}); }
        if(RailCount==0) {
            if(RailTimer>.5 && Game.ruimte.Near(Game)==Ruimte::Offer::Home) { Capture(TEXT("rail-22a-deur-naar-huis")); Tap(EKeys::E); RailCount=1; RailTimer=.1; }
            else Late(15.,TEXT("no way home at the door of the station"));
        } else if(RailTimer>.5) {
            if(Port.trip==Spaceport::Returning) Next(TEXT("naar-huis"));
            else Fail(TEXT("going home did nothing"));
        }
        break;
    case 23:
        if(First) RailCount=0;
        if(Port.trip==Spaceport::Returning && Port.tripClock>6. && RailCount==0) { Capture(TEXT("rail-23a-capsule-gloeit")); RailCount=1; }
        if(Port.trip==Spaceport::Returning && Port.tripClock>22. && RailCount==1) { Capture(TEXT("rail-23b-parachutes")); RailCount=2; }
        if(Port.trip==Spaceport::Grounded) {
            if(Port.suit) Fail(TEXT("still in the suit after landing"));
            else Next(TEXT("geland-pak-uit"));
        } else Late(Spaceport::Homeward+30.,TEXT("the capsule never landed"));
        break;
    // ---------------------------------------------------------------- once more, and out on the way up
    case 24:
        // On the far side of the gate: nearer the rocket the steam of a launch lifts him up and puts him down further away.
        if(First) Put(Pose{Spaceport::LiftX-2.5,Spaceport::LiftY,Game.Floor(Spaceport::LiftX-2.5,Spaceport::LiftY,Ground+2.),0.});
        if(Port.AtLift(Game) && RailTimer>.5) { Tap(EKeys::E); RailStep=25; RailTimer=0.; }
        else Late(150.,TEXT("the rocket never came back for him"));
        break;
    case 25:
        if(RailTimer>.4) {
            if(Port.aboard && Port.suit) Next(TEXT("weer-in-de-raket"));
            else Fail(TEXT("not aboard at the foot of the pad"));
        }
        break;
    case 26:
        if(Port.stage==Spaceport::Rising && Port.height>Spaceport::Low+120.) { Tap(EKeys::E); RailStep=27; RailTimer=0.; }
        else Late(60.,TEXT("never high enough to jump"));
        break;
    case 27:
        if(RailTimer>.5) {
            if(!Port.aboard && Game.skydive) Next(TEXT("gesprongen"));
            else Fail(TEXT("could not jump out"));
        }
        break;
    case 28:
        if(First) RailCount=0;
        if(Game.skydive && P.z-Game.Floor(P.x,P.y,P.z)<260.) Tap(EKeys::E);
        if(Game.chute && !RailShot) { Capture(TEXT("rail-28a-parachute")); RailShot=true; }
        if(!Game.airborne && RailTimer>2.) {
            // He lands at the end of a step, and the next one changes his clothes.
            RailShot=false;
            if(Port.suit) { if(++RailCount>6) Fail(TEXT("still in the suit after the jump")); }
            else Next(TEXT("geland-na-de-sprong"));
        } else Late(120.,TEXT("never landed after the jump"));
        break;
    // ---------------------------------------------------------------- a train over a level crossing, for the ears
    case 29: {
        // Beside the road, 14 m from the rails and off the road: the express comes from half a kilometre away,
        // the horn, the bell with the lamps, the barriers, the train going by. The guide speaks over the bell.
        if(Crossings().empty()) { Next(TEXT("geen-overweg")); break; }
        const int Gate=FMath::Min(2,int(Crossings().size())-1);
        const LevelCrossing& Cross=Crossings()[Gate];
        const RailPoint Mid=RailAt(Cross.at);
        const Train& T=Line.trains[0];
        if(First) {
            const FVector2D Road(FMath::Cos(Cross.yaw),FMath::Sin(Cross.yaw)), Along(FMath::Cos(Mid.yaw),FMath::Sin(Mid.yaw));
            Pose Stand; Stand.x=Mid.x+Road.X*14.+Along.X*10.; Stand.y=Mid.y+Road.Y*14.+Along.Y*10.;
            Stand.z=Game.Floor(Stand.x,Stand.y,Mid.z+3.); Stand.yaw=FMath::Atan2(Mid.y-Stand.y,Mid.x-Stand.x);
            Put(Stand);
            Trains(Cross.at-520.,22.);
            TapeMark(TEXT("overweg"));
        }
        if(Line.shut[Gate] && RailAhead(T.s,Cross.at)<160. && !RailShot) { Voice.Say(TEXT("rail_wait"),0.,8.); Capture(TEXT("rail-29a-overweg-bel")); RailShot=true; }
        const double Past=RailAhead(Cross.at,T.s);
        if(RailShot && Past>T.Length()+20. && Past<1000. && !Line.shut[Gate]) { TapeMark(TEXT("overweg-einde")); RailShot=false; Next(TEXT("overweg")); }
        else Late(90.,TEXT("no train over the crossing"));
        break;
    }
    // ---------------------------------------------------------------- off the train on the way
    case 30: {
        // Between two stations, a quarter of a kilometre after the first: he asks, and the train halts at the first place where he can stand, on the
        // land beside the rails.
        if(First) {
            Trains(Stations()[size_t(Dorp)].at+250.,12.);
            Line.cab=Line.mate=Line.leaving=false; Line.seat=30.; Line.aboard=RailTrain;
        }
        if(RailTimer>=1. && RailTimer-Frame<1.) Tap(EKeys::E);
        if(RailTimer>1.5 && Line.aboard>=0 && !Line.leaving) { Fail(TEXT("asking to get off on the way did nothing")); break; }
        if(Line.aboard>=0) { Late(90.,TEXT("never let out on the way")); break; }
        double Along=0.,Out=0.,Rails=0.;
        const bool bNear=RailNear(P.x,P.y,8.,Along,Out,Rails);
        UE_LOG(LogTemp,Display,TEXT("ISLAND_RAIL_WAY out %.1f m beside the rails, %.2f above them, floor %.2f, swims %d, after %.0f s"),Out,P.z-Rails,Game.Floor(P.x,P.y,P.z+.3),int(Game.Swimming()),RailTimer);
        if(!bNear || StationNear(P.x,P.y,P.z,1.5)>=0) Fail(TEXT("not beside the rails"));
        else if(FMath::Abs(Out)<Rail::Body+.5) Fail(TEXT("let out on the track"));
        else if(Game.Swimming() || P.z<.3 || FMath::Abs(P.z-Game.Floor(P.x,P.y,P.z+.3))>.4) Fail(TEXT("let out where he cannot stand"));
        else Next(TEXT("onderweg-uitgestapt"));
        break;
    }
    case 31:
        Release();
        UE_LOG(LogTemp,Display,TEXT("ISLAND_RAIL_PASS %d after %.0f s"),RailStep,RailClock);
        RailStep=2000;
        break;
    default:
        // With the tape, long enough for the last of it to be written.
        if(RailStep>=2000 && RailTimer>(bTape?5.5:1.5)) FPlatformMisc::RequestExitWithStatus(false,0);
        break;
    }
}
