// -IslandPlay: an ordinary start, an ordinary clock and his own controls, played by the machine for some minutes the way he
// plays: the film, the wardrobe, round the house, the garage, off in a car, over the map, the train, the ship, a launch,
// bangs, under water and through the air. IslandPace writes down how evenly the frames came.
// -IslandShow=1 photographs consecutive frames in town, at night, at sea and in the air, where every frame is a sixtieth of
// a second however long the photograph takes; -IslandShow=2 photographs what there is to see in the seconds after a jump.
// -IslandRounds=N plays everything after the house N times over, to see whether anything keeps growing.
// -IslandLapse=30 gives every picture a thirtieth of a second, however fast it was made: half an hour passes in minutes.
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandKleinIn.h"
#include "IslandPace.h"
#include "IslandRegieSpeler.h"
#include "IslandSamenGame.h"
#include "IslandSpelSport.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

using namespace island;

namespace
{
struct FAct { FString Name; double Life; TFunction<void(double T,bool First)> Do; };
TArray<FAct> Acts;
struct FPeek { FString Scene; double At; int Count, Nth=0; };
TArray<FPeek> Peeks;
int Show=0;
TArray<FKey> Taps,TapsOld; TSet<FKey> Held;
int ActNow=-1, Round=0, Rounds=1;
double ActTime=0., ActWas=-1., Placed=0., Until=1.e9, Played=0.;
bool ActFirst=true;
}

void AIslandPilot::PlaySession(double Dt)
{
    APlayerController* PC=Cast<APlayerController>(GetController());
    if(!PC || !GetWorld()->GetGameViewport()) return;
    // Where his ride stood in the last picture, to see whether it trembles.
    if(Game.active!=Foot && Rides[Game.active]) {
        const FVector Local=Camera->GetComponentTransform().InverseTransformPositionNoScale(Rides[Game.active]->GetComponentLocation());
        const double Points=1720./FMath::Tan(FMath::DegreesToRadians(Camera->FieldOfView*.5));
        if(Local.X>1.) pace::Where(Local.Y/Local.X*Points,Local.Z/Local.X*Points);
    }
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    FViewport* Viewport=GetWorld()->GetGameViewport()->Viewport;
    const auto Send=[PC,Viewport,Device](const FKey& Key,bool Down) { PC->InputKey(FInputKeyEventArgs(Viewport,Device,Key,Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64())); };
    const auto Hold=[Send](const FKey& Key,bool Down) { if(Down==Held.Contains(Key)) return; Send(Key,Down); if(Down) Held.Add(Key); else Held.Remove(Key); };
    for(const FKey& Key:TapsOld) Send(Key,false);
    TapsOld=Taps; Taps.Reset();
    const auto Tap=[Send](const FKey& Key) { Send(Key,true); Taps.Add(Key); };
    // The mouse: so far round and so far up in a second.
    const double Frame=Dt;
    // How far the act went on since the picture before this one: not the time of this one, or a moment is missed whenever a short picture follows a long one.
    const double Since1=ActWas<0.?1.e-6:ActTime-ActWas;
    const auto Look=[PC,Viewport,Device,Frame](double Yaw,double Pitch) {
        if(Yaw!=0.) PC->InputKey(FInputKeyEventArgs(Viewport,Device,EKeys::MouseX,float(Yaw*Frame/.0022),float(Frame),1,FPlatformTime::Cycles64()));
        if(Pitch!=0.) PC->InputKey(FInputKeyEventArgs(Viewport,Device,EKeys::MouseY,float(Pitch*Frame/.0018),float(Frame),1,FPlatformTime::Cycles64()));
    };
    if(ActNow<0) {
        pace::Start();
        FParse::Value(FCommandLine::Get(),TEXT("IslandRounds="),Rounds);
        FParse::Value(FCommandLine::Get(),TEXT("IslandUntil="),Until);
        ActNow=0;
        FParse::Value(FCommandLine::Get(),TEXT("IslandShow="),Show);
        // Half an hour of play in a few minutes: every picture is that part of a second, however fast it was made. The clock
        // is set between two pictures: what is set during a Tick is forgotten when that Tick ends (the engine gives it a copy).
        static float Lapse=0.f;
        FParse::Value(FCommandLine::Get(),TEXT("IslandLapse="),Lapse);
        if(Show==1) Lapse=60.f;
        if(Lapse>1.f) FCoreDelegates::OnEndFrame.AddLambda([] { if(!FApp::UseFixedTimeStep()) { FApp::SetFixedDeltaTime(1./Lapse); FApp::SetUseFixedTimeStep(true); } });
        if(Show) {
            const auto Dial=[](const TCHAR* Name,float Value) { if(auto* Var=IConsoleManager::Get().FindConsoleVariable(Name)) Var->Set(Value,ECVF_SetByCode); };
            float Sharp=72.f; FParse::Value(FCommandLine::Get(),TEXT("IslandSharp="),Sharp);
            Dial(TEXT("r.DynamicRes.OperationMode"),0.f); Dial(TEXT("r.ScreenPercentage"),Sharp);
        }
    }
    // The acts are laid out again every frame, because the helpers above belong to this frame.
    Acts.Reset();
    const auto Then=[](const FString& Name,double Life,TFunction<void(double,bool)> Do) { Acts.Add({Name,Life,MoveTemp(Do)}); };
    const auto At=[Since1](double T,double When) { return T>=When && T-Since1<When; };
    const auto Put=[this](double X,double Y,double Z,double Yaw) {
        if(Game.active!=Foot) Game.SetActiveForTest(Foot);
        Pose P; P.x=X; P.y=Y; P.z=Z; P.yaw=Yaw;
        Game.fleet[Foot]=P; Game.airborne=false; ViewYaw=Yaw; ViewPitch=-.12;
        UpdateWorld(0.);
        Placed=.3;                      // he never does that himself, so what it costs is counted apart
    };
    const auto Rooms=[&](const TCHAR* Scene,const char* Where,std::initializer_list<const char*> Ids,double Life) {
        const Inside* Found=nullptr; for(const FHome& Home:Homes) if(Home.Plan && !FCStringAnsi::Strcmp(Home.Plan->id,Where)) Found=Home.Plan;
        if(!Found) return;
        const Inside& Plan=*Found;
        for(const char* Id:Ids) for(int i=0;i<Plan.nookCount;i++) if(!FCStringAnsi::Strcmp(Plan.nooks[i].id,Id)) {
            const Nook N=Plan.nooks[i]; const double Px=Plan.x, Py=Plan.y, Pz=Plan.z;
            Then(Scene,Life,[=,this](double T,bool First) {
                if(First) Put(Px+N.x,Py+N.y,Pz+N.z,N.yaw);
                Look(T<Life-.6?2.6:0.,0.); Hold(EKeys::W,T>Life*.45 && T<Life*.8);
            });
        }
    };
    const auto Jump=[&](int Card,const TCHAR* Name,double Life,double Turbo=1.) {
        Then(TEXT("kaart"),1.5,[=,this](double T,bool First) {
            if(First) Tap(EKeys::M);
            if(T>.75 && T<.75+Frame*1.01) for(int i=0;i<Globe.Places.Num();i++) if(Globe.Places[i].Trip==Card) PickPlace(i,true);
            if(T>1.3 && bMap && !Taps.Num() && !TapsOld.Num()) Tap(EKeys::Enter);
        });
        Then(FString(TEXT("sprong "))+Name,1.2,[=](double,bool) {});
        Then(FString(TEXT("daar "))+Name,Life,[=](double T,bool) { Hold(EKeys::W,T<Life-.4); Hold(EKeys::LeftShift,Turbo>0. && T>2.); Look(T>1. && T<3.4?1.1:T>3.4 && T<5.?-1.6:0.,0.); Hold(EKeys::A,T>3.6 && T<4.1); });
    };
    const auto Call=[&](int Family,int Further,double Life) {
        Then(TEXT("garage open"),2.4,[=](double T,bool First) {
            if(First) Tap(EKeys::G);
            for(int i=0;i<Family;i++) if(At(T,.5+i*.2)) Tap(EKeys::S);
            for(int i=0;i<Further;i++) if(At(T,1.3+i*.2)) Tap(EKeys::D);
        });
        Then(TEXT("garage kies"),.5,[=,this](double T,bool) { if(T>.1 && bGarage && !Taps.Num() && !TapsOld.Num()) Tap(EKeys::Enter); });
        Then(TEXT("nieuwe rit"),Life,[=,this](double T,bool F) {
            if(F) UE_LOG(LogTemp,Display,TEXT("PACE_RIDE %s at %.0f,%.0f,%.0f, weather %d, hour %.1f"),UTF8_TO_TCHAR(ModelAt(Shelf[ShelfIndex]).id),Game.Player().x,Game.Player().y,Game.Player().z,int(Game.weather.now),Game.weather.hour);
            Hold(EKeys::W,T<Life-.4); Look(T<2.?1.4:0.,0.); Hold(EKeys::SpaceBar,T>2. && T<3.); });
    };
    const bool First=ActFirst; ActFirst=false;
    const auto Peek=[](const TCHAR* Scene,double When,int Count) { for(const FPeek& P:Peeks) if(P.Scene==Scene && P.At==When) return; FPeek New; New.Scene=Scene; New.At=When; New.Count=Count; Peeks.Add(New); };
    if(Show) {
        Then(TEXT("film"),.6,[](double,bool) {});
        Then(TEXT("film weg"),.7,[=,this](double T,bool) { if(T>.1 && bFilm && !Taps.Num() && !TapsOld.Num()) Tap(EKeys::SpaceBar); });
        Then(TEXT("kleedkamer"),.8,[=,this](double T,bool) { if(T>.1 && bDress && !Taps.Num() && !TapsOld.Num()) CloseWardrobe(); });
        Call(0,3,2.);
    }
    const auto Sky=[&](Climate Sort,double Hour) { Then(TEXT("weer"),.05,[=,this](double,bool F) { if(F) Game.weather.Set(Sort,Hour); }); };
    const auto Still=[&](const TCHAR* Name,double Life) { Then(Name,Life,[](double,bool) {}); Peek(Name,Life-.4,6); };
    const auto Drive=[&](const TCHAR* Name,double Life,FKey Also) { Then(Name,Life,[=](double T,bool) { Hold(EKeys::W,true); Hold(Also,T>1.); Hold(EKeys::A,T>Life-1.4 && T<Life-1.); }); Peek(Name,Life-.5,6); };
    const auto Enter=[&] { Then(TEXT("instappen"),1.4,[=,this](double T,bool) { if(T>.3 && Game.active==Foot && !Taps.Num() && !TapsOld.Num() && int(T*3.)!=int((T-Frame)*3.)) Tap(EKeys::E); }); };
    if(Show) { Peek(TEXT("kaart"),1.2,1); if(PC->MyHUD) PC->MyHUD->bShowHUD=bMap; }
    if(Show==1) {
        Sky(Climate::Sunny,11.); Jump(4,TEXT("hoogbouw"),.1); Enter(); Still(TEXT("stil stad"),4.); Drive(TEXT("rijden stad"),6.,EKeys::LeftShift);
        Sky(Climate::Rain,22.5); Still(TEXT("stil nacht"),4.); Drive(TEXT("rijden nacht"),5.,EKeys::LeftShift);
        Sky(Climate::Sunny,17.5); Then(TEXT("pijlen"),.1,[=,this](double,bool F) { if(F) { FPlace To; To.Name=TEXT("strand"); To.X=BeachX; To.Y=BeachY; LeadTo(To); } });
        Drive(TEXT("rijden pijlen"),5.,EKeys::ScrollLock); Sky(Climate::Sunny,12.);
        Jump(13,TEXT("strand"),.1); Still(TEXT("stil strand"),4.); Jump(2,TEXT("boot"),.1); Enter(); Drive(TEXT("varen"),8.,EKeys::LeftShift);
        Jump(1,TEXT("vliegen"),.1); Enter(); Then(TEXT("vliegen"),11.,[=](double T,bool) { Hold(EKeys::W,true); Hold(EKeys::SpaceBar,T>1. && T<8.); Hold(EKeys::A,T>9.); }); Peek(TEXT("vliegen"),10.5,6);
        Jump(27,TEXT("boemterrein"),.1); Enter(); Then(TEXT("aanloop"),2.5,[=](double,bool) { Hold(EKeys::W,true); });
        Then(TEXT("knal"),2.,[=,this](double,bool F) { if(F) Game.crash.Boom(Game); }); Peek(TEXT("knal"),.4,4);
    } else if(Show==3) {
        // Going on with a save (Play.ps1 -From): the dashboard shows what he had. The mouse gets another pace, so that it is saved.
        if(PC->MyHUD) PC->MyHUD->bShowHUD=true;
        Peek(TEXT("film"),.4,1); Then(TEXT("verder"),12.,[=](double T,bool) { if(At(T,3.)) Tap(EKeys::K); }); Peek(TEXT("verder"),6.,1);
    } else if(Show==6) {
        // Two games at once, each played by the machine, with a server between them (Tools/samen/twee.ps1): this one is the first child, or the second (-SamenRol=2).
        if(PC->MyHUD) PC->MyHUD->bShowHUD=true;
        static int Part=1; FParse::Value(FCommandLine::Get(),TEXT("SamenRol="),Part);
        const double Beside=Part==1?0.:2.2;
        const auto Together=[&](const TCHAR* Name) {
            // They go on at the same moment: when the clock of the server passes the next whole five seconds.
            Then(Name,12.,[=,this](double T,bool) { static double Old=0.; const double Is=Samen?FMath::Fmod(Samen->Link.Clock(Samen->Clock)*.001,5.):0.; if(T>.2 && Is<Old) ActTime=1.e6; Old=Is; });
        };
        Sky(Climate::Sunny,11.);
        Then(TEXT("zoeken"),60.,[=,this](double T,bool F) {
            if(F) Put(at::VX(-300.)+Beside,at::VY(-30.)-Beside,Ground,0.);
            if(!Samen) return;
            const auto& Line=Samen->Link;
            if(T>2.5 && !Line.In() && Line.found.here && !Line.Wants() && !Taps.Num() && !TapsOld.Num()) { UE_LOG(LogTemp,Display,TEXT("SAMEN_BUTTON after %.1f s"),T); Tap(EKeys::U); }
            if(Line.In() && Line.Company()>0) { UE_LOG(LogTemp,Display,TEXT("SAMEN_TOGETHER after %.1f s, slot %d"),T,Line.slot); ActTime=1.e6; }
        });
        Peek(TEXT("zoeken"),2.2,1);
        Together(TEXT("tel een")); Then(TEXT("zien"),4.,[](double,bool) {}); Peek(TEXT("zien"),3.,1);
        Together(TEXT("tel twee")); Then(TEXT("lopen"),6.,[=](double T,bool) { Hold(EKeys::W,T<5.4); Hold(EKeys::LeftShift,T>3.); Hold(EKeys::A,T>4. && T<4.6); });
        for(const double When:{1.2,2.4,3.6,4.8}) Peek(TEXT("lopen"),When,1);
        Then(TEXT("auto"),1.,[=,this](double,bool F) { if(F) { Put(at::VX(-300.)-(Part-1)*9.,at::VY(Part==1?-2.:-6.),Ground,0.); Game.Summon(Part==1?21:8); Pose At1=Game.Player(); At1.x=at::VX(-300.)-(Part-1)*9.; At1.y=at::VY(Part==1?-2.:-6.); At1.yaw=0.; Game.fleet[Game.active]=At1; UpdateWorld(0.); } });
        Together(TEXT("tel drie")); Then(TEXT("rijden"),8.,[=](double T,bool) { Hold(EKeys::W,T<6.); Hold(EKeys::S,T>6.4); });
        for(const double When:{1.5,3.,4.5,6.}) Peek(TEXT("rijden"),When,1);
        // The second one gets out and rides along with the first.
        Then(TEXT("naast"),6.,[=,this](double T,bool) { if(Part==1) Hold(EKeys::S,T<4.5 && Game.Player().speed>.4); if(At(T,5.) && Part==2 && Samen) { const auto& B=Samen->Buddies[Samen->Link.slot==0?1:0].Now; const double Yaw=2.*FMath::Atan2(B.q.z,B.q.w); Put(B.x-2.6*FMath::Sin(Yaw),B.y+2.6*FMath::Cos(Yaw),B.z+.3,Yaw); } });
        Together(TEXT("tel vier")); Then(TEXT("mee"),12.,[=,this](double T,bool) {
            if(Part==2 && T<4. && !Game.company.Busy() && !Taps.Num() && !TapsOld.Num() && int(T*2.)!=int((T-Since1)*2.)) Tap(EKeys::E);
            if(Part==2 && At(T,10.5)) Tap(EKeys::E);
            if(Part==1) { Hold(EKeys::W,T>3. && T<8.); Hold(EKeys::A,T>5. && T<5.5); Hold(EKeys::S,T>8.4 && Game.Player().speed>.5); }
        });
        for(const double When:{2.4,4.5,6.5,11.6}) Peek(TEXT("mee"),When,1);
        // On foot beside each other: a hug from the row of pictures, and then a fight with snowballs or water, each from behind his own bales.
        Then(TEXT("samen te voet"),1.6,[=,this](double,bool F) { if(F) { Put(at::VX(-300.)+(Part-1)*1.5,at::VY(-60.),Ground,Part==1?0.:PI); } });
        Together(TEXT("tel vijf")); Then(TEXT("knuffel"),8.,[=](double T,bool) { if(Part==1) { if(At(T,.6)) Tap(EKeys::U); if(At(T,1.8)) Tap(EKeys::E); } });
        for(const double When:{1.4,2.6,3.4,4.6}) Peek(TEXT("knuffel"),When,1);
        Then(TEXT("gevecht"),34.,[=,this](double T,bool F) {
            if(!Samen) return;
            if(F && Part==1) SamenFun(int(samen::Fun::Fight));
            if(Part==2 && Samen->Invite.Who>=0 && T>1.2 && !Taps.Num() && !TapsOld.Num()) Tap(EKeys::U);
            if(Game.romp.round.phase==samen::Phase::Plays) { const auto& He=Samen->Buddies[Samen->Link.slot==0?1:0].Now; const Pose& Me=Game.Player(); ViewYaw=FMath::Atan2(He.y-Me.y,He.x-Me.x); if(int(T*1.1)!=int((T-Since1)*1.1)) Tap(EKeys::E); Hold(EKeys::A,int(T*.7)%4==1); Hold(EKeys::D,int(T*.7)%4==3); }
            if(At(T,33.8)) UE_LOG(LogTemp,Display,TEXT("SAMEN_FIGHT %d and %d hits, %d pieces"),int(Game.romp.round.points[0]),int(Game.romp.round.points[1]),int(Game.toybox.pieces.size()));
        });
        for(const double When:{2.,6.,14.,20.,26.,32.}) Peek(TEXT("gevecht"),When,1);
        // And then the cable goes out (the script stops the server): he plays on.
        Then(TEXT("weg"),16.,[=](double T,bool F) { if(F) UE_LOG(LogTemp,Display,TEXT("SAMEN_CABLE")); Hold(EKeys::W,int(T)%4<2); });
        for(const double When:{1.,7.,9.,15.}) Peek(TEXT("weg"),When,1);
    } else if(Show==8) {
#include "IslandSamenSpelen.inl"
    } else if(Show==9) {
#include "IslandKnalTwee.inl"
    } else if(Show==10) {
#include "IslandSpelTwee.inl"
    } else if(Show==11) {
#include "IslandRegieTwee.inl"
    } else if(Show==14) {                                    // tiny and gigantic together (IslandKlein.h)
#include "IslandKleinTwee.inl"
    } else if(Show==12) {
        // For the first time through his own eyes, and from his own seat: in the street by day, in a wet night, and high up in a bus. PACE_TABLE says for
        // each of them how long the longest picture stayed; what the waking (IslandReady.cpp) forgot to make beforehand shows up here.
        Then(TEXT("zet neer"),2.,[=,this](double,bool F) { if(F) { Put(at::VX(-300.),at::VY(-6.),Ground,0.); Game.weather.Set(Climate::Sunny,13.); } });
        Then(TEXT("eigen ogen"),4.,[=,this](double T,bool) { if(At(T,.5) && !OwnEyes.wish) Tap(EKeys::Q); Look(T>1.5 && T<3.?1.4:0.,0.); if(At(T,3.6) && OwnEyes.wish) Tap(EKeys::Q); }); Peek(TEXT("eigen ogen"),1.4,1);
        const auto Seat=[&](const TCHAR* Name,int Model,Climate Sort,double Hour) {
            Then(TEXT("zet neer"),2.5,[=,this](double,bool F) {
                if(!F) return;
                Put(at::VX(-300.),JumpY,Ground,0.); Game.weather.Set(Sort,Hour); Game.Summon(Model);
                Pose Me=Game.Player(); Me.x=at::VX(-300.); Me.y=JumpY; Me.yaw=0.; Game.fleet[Game.active]=Me; UpdateWorld(0.);
            });
            Then(Name,6.,[=,this](double T,bool) { if(At(T,.5) && !OwnSeat.Wants(Game)) Tap(EKeys::Q); Hold(EKeys::W,T>2.5 && T<4.5); Hold(EKeys::S,T>4.6 && Game.Player().speed>.5); }); Peek(Name,2.4,1);
        };
        Seat(TEXT("stoel dag"),2,Climate::Sunny,13.); Seat(TEXT("stoel natte nacht"),20,Climate::Storm,22.5); Seat(TEXT("stoel sneeuw"),6,Climate::Snow,16.5); Seat(TEXT("stoel vliegtuig"),22,Climate::Sunny,13.);
    } else if(Show==5) {
        // The work machines, each with its own keys: he walks up, gets in, follows the arrow and taps the space bar.
        if(PC->MyHUD) PC->MyHUD->bShowHUD=true;
        Sky(Climate::Sunny,11.);
        const auto Job=[&](const TCHAR* Name,int Lot,int Turn,double Most) {
            Then(FString(TEXT("naar "))+Name,3.,[=,this](double T,bool F) {
                if(F) { Game.yards.turn.fill(Turn); const Pose V=Game.base[Lot]; Game.fleet[Lot]=V; Put(V.x-4.4*FMath::Sin(V.yaw),V.y+4.4*FMath::Cos(V.yaw),V.z,V.yaw-PI*.5); }
                Hold(EKeys::W,T>.4 && T<.9);
                if(T>1. && Game.active==Foot && !Taps.Num() && !TapsOld.Num() && int(T*3.)!=int((T-Frame)*3.)) Tap(EKeys::E);
            });
            Then(Name,Most,[=,this](double T,bool F) {
                static int Had=0; static double Done=0.;
                Work& Y=Game.yards; int Ever=0; for(int Each:Y.finished) Ever+=Each;
                if(F) { Had=Ever; Done=0.; UE_LOG(LogTemp,Display,TEXT("WERK_BEGIN %s: in ride %d, job %d"),Name,int(Game.active),int(Y.task.job)); }
                if(Ever>Had && Done<=0.) { Done=T; UE_LOG(LogTemp,Display,TEXT("WERK_DONE %s after %.1f s, %d stars"),Name,T,Y.task.medals); }
                if(Done>0. && T>Done+7.) { ActTime=1.e6; return; }
                if(!Done && T>Most-.2) UE_LOG(LogTemp,Display,TEXT("WERK_NOT_DONE %s: %d of %d"),Name,Y.task.done,Y.task.need);
                Waypoint To{}; double Reach=0.;
                const Pose& P=Game.Player();
                if(Done<=0. && Y.Goal(Game,To,Reach)) {
                    const double Far=FMath::Sqrt(FMath::Square(To.x-P.x)+FMath::Square(To.y-P.y)), Off=Wrap(FMath::Atan2(To.y-P.y,To.x-P.x)-P.yaw);
                    const double Want=FMath::Min(Far*.9+1.5,FMath::Abs(Off)>.7?3.6:11.);
                    Hold(EKeys::W,P.speed<Want); Hold(EKeys::S,P.speed>Want+2.5); Hold(EKeys::D,Off>.07); Hold(EKeys::A,Off<-.07);
                } else {
                    Hold(EKeys::W,false); Hold(EKeys::A,false); Hold(EKeys::D,false); Hold(EKeys::S,P.speed>.8);
                    if(int(T*.9)!=int((T-Frame)*.9)) Tap(EKeys::SpaceBar);
                }
            });
        };
        Then(TEXT("stil werf"),8.,[=,this](double,bool F) { if(F) { const auto& S=Game.yards.sites[0]; Put(S.pit.x+4.,S.pit.y+3.,Ground,.6); } });
        Job(TEXT("zand"),81,0,70.);
        Job(TEXT("zwembad"),81,1,110.); Job(TEXT("laden"),82,0,70.); Job(TEXT("toren"),82,1,110.); Job(TEXT("bakken"),83,0,200.);
        Then(TEXT("stil boerderij"),8.,[=,this](double,bool F) { if(F) Put(Work::FarmLeft-6.,Work::FarmTop+20.,Ground,0.); });
        Job(TEXT("ploegen"),45,0,260.); Job(TEXT("balen"),45,1,150.);
    } else if(Show==4) {
        // Only the calls of two rounds, one after the other, at one sharpness: which ride asks a lot of the card?
        for(int Again=0;Again<2;Again++) {
            Then(TEXT("garage open"),7.,[=](double T,bool F) { if(F) Tap(EKeys::G); for(int i=0;i<16;i++) if(At(T,.7+i*.35)) Tap(i%5==4?EKeys::S:EKeys::D); if(At(T,6.5)) Tap(EKeys::C); });
            Then(TEXT("garage kies"),.6,[=,this](double T,bool) { if(T>.1 && bGarage && !Taps.Num() && !TapsOld.Num()) Tap(EKeys::Enter); });
            Jump(8,TEXT("westerstad"),3.); Call(0,3,6.); Call(1,1,6.); Jump(4,TEXT("hoogbouw"),3.); Call(2,1,6.); Call(3,0,6.);
        }
    } else if(Show==2) {
        static const struct { int Card; const TCHAR* Name; } Stops[]={{4,TEXT("hoogbouw")},{17,TEXT("kasteel")},{25,TEXT("goudstad")},{13,TEXT("strand")},{24,TEXT("oude stad")}};
        Sky(Climate::Sunny,11.);
        for(const auto& Stop:Stops) {
            Jump(Stop.Card,TEXT("x"),.01);
            Acts.Pop(); Acts.Pop();
            Then(Stop.Name,5.,[](double,bool) {});
            for(const double When:{.05,.3,.6,.9,1.3,4.5}) Peek(Stop.Name,When,1);
        }
    }
    if(Show) {
    } else if(Round==0) {
        Then(TEXT("film"),7.,[](double,bool) {});
        Then(TEXT("film weg"),.7,[=,this](double T,bool) { if(T>.1 && bFilm && !Taps.Num() && !TapsOld.Num()) Tap(EKeys::SpaceBar); });
        Then(TEXT("kleedkamer"),5.,[=](double T,bool) { for(int i=0;i<7;i++) if(At(T,.6+i*.35)) Tap(EKeys::Right); if(At(T,3.2)) Tap(EKeys::E); });
        Then(TEXT("kleedkamer"),.8,[=,this](double T,bool) { if(T>.1 && bDress && !Taps.Num() && !TapsOld.Num()) CloseWardrobe(); });
        Then(TEXT("eerste stappen"),7.,[=](double T,bool) { Hold(EKeys::W,T<6.5); Look(T>2. && T<5.?1.2:0.,0.); });
    }
    if(!Show) {
    Rooms(TEXT("huis"),"house",{"oprit","voordeur","hal","tv","piano","koelkast","arcade","drumstel","bed","kleedkast","telescoop","prijzenkast","bubbelbad","zwembad"},2.4);
    Rooms(TEXT("huis garage"),"house",{"garage","garageplek_2"},2.4);
    Then(TEXT("garage open"),7.,[=](double T,bool F) { if(F) Tap(EKeys::G); for(int i=0;i<16;i++) if(At(T,.7+i*.35)) Tap(i%5==4?EKeys::S:EKeys::D); if(At(T,6.5)) Tap(EKeys::C); });
    Then(TEXT("garage kies"),.6,[=,this](double T,bool) { if(T>.1 && bGarage && !Taps.Num() && !TapsOld.Num()) Tap(EKeys::Enter); });
    Then(TEXT("wegrijden"),12.,[=](double T,bool) { Hold(EKeys::W,T<11.5); Hold(EKeys::D,T>3. && T<3.5); Hold(EKeys::A,T>5. && T<5.4); Hold(EKeys::LeftShift,T>6.); Look(T>7. && T<9.?1.5:0.,0.); });
    Jump(8,TEXT("westerstad"),9.); Call(0,3,6.); Call(1,1,6.);
    Jump(4,TEXT("hoogbouw"),9.); Call(2,1,6.); Call(3,0,6.);
    Jump(11,TEXT("kermis"),7.); Jump(15,TEXT("vulkaan"),9.); Jump(17,TEXT("kasteel"),7.); Jump(26,TEXT("winterdorp"),7.);
    Jump(25,TEXT("goudstad"),7.); Jump(24,TEXT("oude stad"),7.); Jump(21,TEXT("waterval"),7.); Jump(23,TEXT("containerhaven"),7.);
    Jump(13,TEXT("strand"),7.); Jump(20,TEXT("dorp"),7.);
    Then(TEXT("weer"),10.,[=](double T,bool) { for(int i=0;i<4;i++) if(At(T,.5+i*2.2)) Tap(i%2?EKeys::N:EKeys::T); Hold(EKeys::W,true); });
    Then(TEXT("pauze"),2.,[=](double T,bool F) { if(F || At(T,1.6)) Tap(EKeys::Escape); Hold(EKeys::W,false); });
    // The train: it stands at the platform, he gets in and rides along.
    Then(TEXT("trein"),24.,[=,this](double T,bool F) {
        Railway& Line=Game.rail;
        const int Dorp=[] { for(int k=0;k<StationCount;k++) if(!FCStringAnsi::Strcmp(Stations()[k].id,"dorp")) return k; return 0; }();
        if(F) {
            Game.Recover();
            for(int t=0;t<4;t++) { Train& Each=Line.trains[t]; Each.speed=0.; Each.stop=-1; Each.dwell=0.; Each.driven=false; }
            Line.trains[0].s=Stations()[Dorp].at-60.; Line.trains[0].speed=9.; for(int t=1;t<TrainCount;t++) Line.trains[size_t(t)].s=FMath::Fmod(Line.trains[0].s+RailLength()*(.35+.5*t/TrainCount),RailLength());
            const RailPoint R=RailAt(Stations()[Dorp].at-15.); const double Out=Stations()[Dorp].side*(Rail::Edge+1.6);
            Put(R.x-FMath::Sin(R.yaw)*Out,R.y+FMath::Cos(R.yaw)*Out,R.z+Rail::Floor,R.yaw);
        }
        if(T>2. && Line.aboard<0 && T<14. && int(T*2.)!=int((T-Frame)*2.)) Tap(EKeys::E);
        Look(T>9. && T<14.?.7:0.,0.);
    });
    Then(TEXT("schip aan"),.1,[=,this](double,bool F) { if(F) { Game.Travel(0); Game.Recover(); } });
    Rooms(TEXT("schip"),"schip",{"kade","loopplank","entree","promenade","draaimolen","theater","park","topdek","zwembad","reuzenrad","brug","helidek"},2.6);
    // Mission control and the launch he starts himself.
    Then(TEXT("lancering"),36.,[=,this](double T,bool F) {
        Spaceport& Port=Game.space;
        if(F) { Port.stage=Spaceport::Waiting; Port.clock=60.; Port.height=Port.speed=0.; Put(RocketX+9.,RocketY+137.1,3.06,-PI*.5); }
        if(T>1.5 && Port.stage==Spaceport::Waiting && T<8. && int(T*2.)!=int((T-Frame)*2.)) Tap(EKeys::E);
        Look(0.,T>3. && T<4.?.4:0.);
    });
    Then(TEXT("lancering"),.5,[=](double,bool F) { if(F) Tap(EKeys::SpaceBar); });
    // Bangs: straight through the yard where everything may break, and then his own ride.
    Jump(27,TEXT("boemterrein"),8.);
    Then(TEXT("knal"),2.5,[=,this](double,bool F) { if(F) { auto& C=Game.crash; int Left=3; for(int i=0;i<int(Game.props.size()) && Left;i++) if(FVector2D::Distance(FVector2D(Game.props[i].x,Game.props[i].y),FVector2D(Game.Player().x,Game.Player().y))<70.) { C.Light(Game,i,.1*Left); Left--; } } Hold(EKeys::W,true); });
    Then(TEXT("knal"),9.,[=,this](double,bool F) { Hold(EKeys::W,false); if(F && Game.active!=Foot) Game.crash.Boom(Game); });
    Then(TEXT("zwemmen"),12.,[=,this](double T,bool F) {
        if(F) { Game.crash.Renew(Game); Game.Recover(); Put(BeachX,BeachY,0.,0.); for(double D=10.;D<500.;D+=10.) if(Terrain(BeachX+D,BeachY)<-5.) { Put(BeachX+D,BeachY,0.,0.); break; } else if(Terrain(BeachX-D,BeachY)<-5.) { Put(BeachX-D,BeachY,0.,PI); break; } }
        Hold(EKeys::W,T>.5 && T<11.); Hold(EKeys::C,T>2. && T<6.); Hold(EKeys::SpaceBar,T>7. && T<9.5); Look(T>3. && T<7.?.9:0.,0.);
    });
    Jump(2,TEXT("boot"),12.);
    Jump(1,TEXT("vliegen"),4.);
    Then(TEXT("vliegen"),30.,[=](double T,bool) { Hold(EKeys::W,true); Hold(EKeys::SpaceBar,T>1. && T<9.); Hold(EKeys::A,T>10. && T<13.); Hold(EKeys::C,T>16. && T<19.); Look(T>20. && T<24.?1.5:0.,0.); });
    }

    Played+=Dt;
    if(Played>Until) { ActNow=Acts.Num(); Round=Rounds; }
    if(ActNow>=Acts.Num()) {
        for(const FKey& Key:TArray<FKey>(Held.Array())) Hold(Key,false);
        if(++Round<Rounds) { ActNow=0; ActFirst=true; ActTime=0.; ActWas=-1.; pace::Scene(*FString::Printf(TEXT("ronde %d"),Round+1)); return; }
        pace::Finish();
        UE_LOG(LogTemp,Display,TEXT("ISLAND_PLAY_DONE %d acts, %d rounds"),Acts.Num(),Rounds);
        FPlatformMisc::RequestExit(false);
        return;
    }
    FAct& Act=Acts[ActNow];
    if(First) pace::Scene(*Act.Name.TrimEnd());
    Act.Do(ActTime,First);
    for(FPeek& P:Peeks) if(P.Count>0 && P.Scene==Act.Name && ActTime>=P.At) {
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("%s_%04d.png"),*P.Scene.Replace(TEXT(" "),TEXT("_")),int(P.At*100.)+P.Nth++),false,false);
        P.Count--; break;
    }
    if(Placed>0.) { Placed-=Dt; if(!Globe.Veil.shut) pace::Dark(2); }
    ActWas=ActTime; ActTime+=Dt;
    if(ActTime>=Act.Life) {
        for(const FKey& Key:TArray<FKey>(Held.Array())) Hold(Key,false);
        ActNow++; ActTime=0.; ActWas=-1.; ActFirst=true;
    }
}
