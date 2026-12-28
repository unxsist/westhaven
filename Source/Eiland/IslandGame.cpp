#include "IslandGame.h"
#include "IslandBlokShow.h"
#include "IslandStir.h"
#include "IslandNaamklank.h"
#include "IslandCityPlan.h"
#include "IslandFittings.h"
#include "IslandGrounding.h"
#include "IslandPotloodShow.h"
#include "IslandPace.h"
#include "IslandSamenBank.h"
#include "IslandSpelersSpel.h"
#include "IslandSpelSport.h"
#include "IslandStadionShow.h"
#include "Animation/AnimationAsset.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/GameViewportClient.h"
#include "Async/Async.h"
#include "InputKeyEventArgs.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "GameFramework/GameUserSettings.h"
#include "IslandGrafiek.h"
#include "IslandTaal.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "Misc/App.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"
#include "IslandSpeaker.h"

using namespace island;
FString SolidPlan(const island::Game& G);     // IslandWorld.cpp
double IslandTune(const TCHAR* Key,double Value);                  // the numbers behind a line of the photo list (IslandTale.cpp)

AIslandGameMode::AIslandGameMode()
{
    DefaultPawnClass=AIslandPilot::StaticClass();
    HUDClass=AIslandHUD::StaticClass();
}

AIslandPilot::AIslandPilot()
{
    PrimaryActorTick.bCanEverTick=true;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Origin"));
    Camera=CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
    Camera->SetupAttachment(RootComponent);
    Camera->SetFieldOfView(83.f);
    Camera->PostProcessSettings.bOverride_MotionBlurAmount=true;
    Camera->PostProcessSettings.MotionBlurAmount=.08f;
    Camera->PostProcessSettings.bOverride_MotionBlurTargetFPS=true;
    Camera->PostProcessSettings.MotionBlurTargetFPS=60;
    Speaker=CreateDefaultSubobject<UIslandSpeaker>(TEXT("Sounds"));
    Speaker->SetupAttachment(RootComponent);
}

FVector AIslandPilot::WorldPoint(const Pose& P) const { return FVector(P.x,P.y,P.z)*100.; }

void AIslandPilot::BeginPlay()
{
    Super::BeginPlay();
    SetActorTransform(FTransform::Identity);
    bTest=FParse::Param(FCommandLine::Get(),TEXT("IslandTest"));
    bSession=!bTest && FParse::Param(FCommandLine::Get(),TEXT("IslandPlay"));
    bReel=bTest && FParse::Param(FCommandLine::Get(),TEXT("IslandReel"));
    bSkies=bTest && FParse::Param(FCommandLine::Get(),TEXT("IslandSkies"));
    bRailTest=bTest && FParse::Param(FCommandLine::Get(),TEXT("IslandRail"));
    // -IslandCrash skips the route and only plays the crashes at its end.
    if(bTest && FParse::Param(FCommandLine::Get(),TEXT("IslandCrash"))) TestStage=PlayBase+PlayStages-CrashStages;
    bTape=bTest && !bReel && FParse::Param(FCommandLine::Get(),TEXT("IslandTape"));
    if(bTape) IFileManager::Get().Delete(*(FPaths::ProjectSavedDir()/TEXT("Screenshots")/TEXT("Tape.raw")));
    if(bTape) IFileManager::Get().Delete(*(FPaths::ProjectSavedDir()/TEXT("Screenshots")/TEXT("Stems.raw")));
    if(bTest) {
        FApp::SetFixedDeltaTime(bReel?1./60.:1./30.);
        FApp::SetUseFixedTimeStep(true);
    }
    if(bReel) {
        FParse::Value(FCommandLine::Get(),TEXT("IslandResumeAt="),ResumeFrame);
        ReelDir=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots")/TEXT("Replay"));
        IFileManager::Get().MakeDirectory(*ReelDir,true);
    }
    const bool bHad=bTest?FPaths::FileExists(bank::Folder()/TEXT("Westhaven.sav")):wie::Open();       // somebody played here before
    FitScreen(bHad);
    taal::Begin(bTest || bHad);
    if(!WieEerst()) Bouwen();                            // first of all: who plays (IslandSpelersStart.cpp)
}

// The island of whoever plays, from the first stone to the first picture.
void AIslandPilot::Bouwen()
{
    // What he waits for, in the log: how long each part of the start took (WESTHAVEN_CLOCK, see also Build).
    FString Took; double Mark_=FPlatformTime::Seconds();
    const auto Part_=[&](const TCHAR* Name) { const double Now=FPlatformTime::Seconds(); Took+=FString::Printf(TEXT(" %s %.2f"),Name,Now-Mark_); Mark_=Now; };
    ShowLoading(0.);
    wie::Here();                                         // the game that this one takes over from may go now
    FetchCast();
    Part_(TEXT("cast"));
    Listen();                                            // half a thousand sounds and spoken lines are read while the island is built
    {
        // The road over the quay to the cruise ship. The drive to his own house stays quiet.
        RoadPlan Quay; Quay.line=Drive(1); 
        // It begins as the road to the lighthouse, with the same bend.
        const Waypoint Bend[]={{-141.1,240.9,Ground},{-140.9,254.9,Ground},{-140.8,272.5,Ground},{-141.5,291.2,Ground},{-143.1,304.5,Ground}};
        Quay.line.insert(Quay.line.begin(),std::begin(Bend),std::end(Bend));
        Quay.speed=11.; Quay.gap=110.; Quay.offset=2.5; Quay.half=5.;
        Roads.AddRoad(Quay);
    }
    // Cars wait at the barriers of the level crossings: a gate across every road the railway crosses.
    for(const LevelCrossing& Gate:Crossings()) { const RailPoint Mid=RailAt(Gate.at); Roads.gates.push_back({Mid.x,Mid.y,Mid.yaw,Gate.half,false}); }
    for(const auto& Gate:brug::Overgangen().poort) Roads.gates.push_back({Gate.x,Gate.y,Gate.yaw,Gate.half,false});      // and at the drawbridge
    { const auto Gate=Pendel::Road(); Roads.gates.push_back({Gate.x,Gate.y,PI*.5,Gate.reach+1.,false}); }      // and where the little train of the airport comes by
    Roads.Build();
    Part_(TEXT("roads"));
    ShowLoading(.12);
    BuildWorld();
    Part_(TEXT("world"));
    ShowLoading(.62);
    // Beside the asphalt, the stone and everything that is built, he drives on grass or sand: that holds his tyres less.
    Game.paved=[this](double X,double Y,double Z) { if(Z>Surface(X,Y)+.04) return true; const double Up=RoadDeck.Rise(X,Y,Z); return Up>0. && Up>dorp::Voet(X,Y,Z,true)+.003; };      // the trodden snow, dust and clay of the villages stay soft: prints, dust, the sound of a step
    BeginTale();
    PenShow=NewObject<UIslandPenShow>(this); PenShow->RegisterComponent(); PenShow->Ready(this);
    BlokShow=NewObject<UIslandBlokShow>(this); BlokShow->RegisterComponent(); BlokShow->Ready(this);
    LoadProgress();
    StartAtHome();
    Part_(TEXT("tale"));
    if(bTest) {
        // A plan of everything solid, for laying out new things to find.
        FString Plan;
        for(const auto& B:Game.walls) Plan+=FString::Printf(TEXT("%.1f,%.1f,%.1f,%.1f,%.1f,%.4f\n"),B.x,B.y,B.halfX,B.halfY,B.top,B.turn.angle);
        FFileHelper::SaveStringToFile(Plan,*(FPaths::ProjectSavedDir()/TEXT("Screenshots")/TEXT("Walls.csv")));
        FString Dress;                                         // which of those walls are only there at Christmas (Tests/Kerst.cpp)
        for(const auto& B:Kerst.Blocks) { const auto& Of=Game.walls[size_t(B.Index)]; Dress+=FString::Printf(TEXT("D %.3f %.3f %.3f %.3f\n"),Of.x,Of.y,Of.halfX,Of.halfY); }
        const bool bDumps=FParse::Param(FCommandLine::Get(),TEXT("IslandDump"));       // the dump writes a World.txt of its own: then the plan stands beside it, and one short run gives both
        FFileHelper::SaveStringToFile(SolidPlan(Game)+Dress,*(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(bDumps?TEXT("Plan.txt"):TEXT("World.txt"))));
    }
    Part_(TEXT("plan"));
    Effects.Init(this);
    InitVuurwerk(); InitSporen();
    Wreck.Smoke.Init(this,3400,false);
    Wreck.Fire.Init(this,2600,true);
    Heard(true);
    Voice.Taal(taal::Nu()==taal::Engels);
    Voice.Volume=SavedVolume;
    Voice.SetMode(SavedSpeech);
    Part_(TEXT("sound"));
    if(bTest) QualityChecks();
    Part_(TEXT("checks"));
    if(bTest && FParse::Param(FCommandLine::Get(),TEXT("IslandDump"))) { DumpWorld(); FPlatformMisc::RequestExit(false); }
    if(!bTest && !bReel) Sounds.Shuffle(FPlatformTime::Cycles());
    if(!bTest && !FParse::Param(FCommandLine::Get(),TEXT("IslandNoWake"))) { bWaking=true; Globe.Veil.Fall(99.,99.); }
    UpdateWorld(0.);
    UpdateSound();
    if(!bTape && !bReel && !Speaker->IsPlaying()) Speaker->Start();       // the tape and the film ask the mixer themselves, a picture at a time
    if(!bTest && !bank::Right()) QuietKeys(true);          // once is enough for two games side by side
    Part_(TEXT("first")); UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_CLOCK start:%s"),*Took);
    // The first time, or the first time since there is a story: how the Golden Star broke.
    const bool bNew=bStory && !Saga.started && !Saga.resting && Saga.done==0 && Saga.quest<0;
    if(bNew && !bTest && wie::Id()==spelers::Papa) {                              // the story is the child's, until he asks for it himself; and he is a grown-up in clothes of his own
        Saga.Rest(true,Game);
        if(Saga.look==Look()) { Saga.look.grown=1; Saga.look.head=7; Saga.look.top=6; Saga.look.lower=2; Saga.look.shoes=7; }
    }
    else if(bNew && !bank::On()) BeginFilm();
    taal::Borden(this);
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_READY   %d obstacles, auto-test %d"),int(Game.walls.size()),int(bTest));
}

// The whole screen at its own sharpness, wide screens included. Without this the engine starts
// in a small picture and stretches it.
void AIslandPilot::FitScreen(bool bHad)
{
    const auto Dial=[](const TCHAR* Name,float Value) {
        if(auto* Each=IConsoleManager::Get().FindConsoleVariable(Name)) Each->Set(Value,ECVF_SetByCode);
    };
    // Keep fine receiver shadows. Fog and translucency need only the coarse
    // Nanite pages, not another pass over every moving conventional mesh.
    Dial(TEXT("r.Shadow.Virtual.NonNanite.IncludeInCoarsePages"),0.f);
    if(bTest) {
        // Tests and recordings keep one size, so that pictures can be compared.
        int32 W=1280,H=720;
        FParse::Value(FCommandLine::Get(),TEXT("ResX="),W); FParse::Value(FCommandLine::Get(),TEXT("ResY="),H);
        if(W*H>2600000) Dial(TEXT("r.ScreenPercentage"),float(100.*FMath::Sqrt(2600000./(double(W)*H))));
        if(int Step=0; FParse::Value(FCommandLine::Get(),TEXT("IslandGrafiek="),Step)) grafiek::Begin(W,H);      // the same picture in each of the four steps
        return;
    }
    if(bank::On()) { bank::Picture(); KeepTime(); return; }       // half a screen, and half a card
    auto* Screen=GEngine?GEngine->GetGameUserSettings():nullptr;
    if(!Screen) return;
    FIntPoint Whole=Screen->GetDesktopResolution();
    // A measured game plays in the size it was given, also without a screen (IslandSession.cpp).
    if(bSession) { FParse::Value(FCommandLine::Get(),TEXT("ResX="),Whole.X); FParse::Value(FCommandLine::Get(),TEXT("ResY="),Whole.Y); }
    if(Whole.X<1024 || Whole.Y<600) return;
    const bool Windowed=bSession || FParse::Param(FCommandLine::Get(),TEXT("windowed"));
    if(!Windowed && (Screen->GetScreenResolution()!=Whole || Screen->GetFullscreenMode()!=EWindowMode::WindowedFullscreen || !Screen->IsVSyncEnabled())) {
        Screen->SetScreenResolution(Whole);
        Screen->SetFullscreenMode(EWindowMode::WindowedFullscreen);
        Screen->SetVSyncEnabled(true);
        Screen->ApplyResolutionSettings(false);
        Screen->ApplyNonResolutionSettings();
        Screen->SaveSettings();
    }
    // The picture is worked out a little smaller and sharpened up, as much as the card can carry at sixty a second. Above
    // 88 percent nobody sees the difference side by side, so the rest of the card stays free for the next busy street.
    Dial(TEXT("r.DynamicRes.MinScreenPercentage"),56.f);
    Dial(TEXT("r.DynamicRes.MaxScreenPercentage"),88.f);
    Dial(TEXT("r.DynamicRes.OperationMode"),2.f);
    KeepTime();
    grafiek::Begin(Whole.X,Whole.Y,bHad);
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_SCREEN %d x %d"),Whole.X,Whole.Y);
}

void AIslandPilot::EndPlay(const EEndPlayReason::Type Why)
{
    if(bTest) QualityTiming(true);
    QuietKeys(false);
    StopChart();                                     // the painter uses what is about to go
    DoosDicht(); wie::HoorDicht();
    if(!bTest && wie::Id()==spelers::Nobody) { Sounds.Close(); if(Speaker) Speaker->Stop(); Super::EndPlay(Why); return; }      // he never chose: there is no game to put away
    Sounds.Close(); if(Speaker) Speaker->Stop();     // the sound card does not read our recordings any more
    Samen.Reset();                                   // his friends are told that he goes
    SaveDone();
    Super::EndPlay(Why);
}

Control AIslandPilot::ReadInput(double Dt)
{
    Control C;
    APlayerController* PC=Cast<APlayerController>(GetController());
    if (!PC) return C;
    const auto Key=[&](FKey K){ return PC->IsInputKeyDown(K); };
    const auto Press=[&](FKey K){ return PC->WasInputKeyJustPressed(K); };
    // The raw movement: GetInputMouseDelta hands over a few percent of it, too little to look around with.
    constexpr double Paces[]={.55,1.,1.7};
    const auto Roll=[&](FKey K) { return PC->PlayerInput?double(PC->PlayerInput->GetRawKeyValue(K))*Paces[FMath::Clamp(MousePace,0,2)]:0.; };
    const double MX=Roll(EKeys::MouseX),MY=Roll(EKeys::MouseY);
    MouseStir=MouseStir*FMath::Exp(-Dt*7.)+FMath::Abs(MX)+FMath::Abs(MY);
    const bool Stirred=(MX!=0. || MY!=0.) && MouseStir>6.;       // more than a table that trembles
    // In the pause the cross is a click on the picture he has walked to.
    const bool Tiles=(bHelp || bPapa) && !bGarage && !bDress && !bMap && !bSamen;      // the pause, and what is behind its gear
    const bool Click=Press(EKeys::LeftMouseButton)||(Tiles && (Press(EKeys::Gamepad_FaceButton_Bottom) || (Wiel.bKeys && Press(EKeys::Enter)))), RightClick=Press(EKeys::RightMouseButton);
    const int Wheel=int(Press(EKeys::MouseScrollUp))-int(Press(EKeys::MouseScrollDown));
    // The sticks as the controller gives them, with the dead zone and the feel of IslandHandig.h: the engine's own takes a quarter off first.
    // A stick that has just chosen a picture on the wheel does nothing in the world before it has been let go.
    const bool LMute=Wiel.Ring.Mutes(0), RMute=Wiel.Ring.Mutes(1);
    const auto Bare=[&](FKey K) { return PC->PlayerInput?double(PC->PlayerInput->GetRawKeyValue(K)):0.; };
    const auto Raw=[&](FKey K) { return (LMute && (K==EKeys::Gamepad_LeftX || K==EKeys::Gamepad_LeftY)) || (RMute && (K==EKeys::Gamepad_RightX || K==EKeys::Gamepad_RightY))?0.:Bare(K); };
    const hand::Two Walk=hand::Move(Raw(EKeys::Gamepad_LeftX),Raw(EKeys::Gamepad_LeftY)), Turns=hand::Round(Raw(EKeys::Gamepad_RightX),Raw(EKeys::Gamepad_RightY),hand::RightDead,hand::RightFull,1.5);
    const double Lx=Walk.x,Ly=Walk.y,Rx=Turns.x,Ry=Turns.y;
    const double RT=hand::Pull(Raw(EKeys::Gamepad_RightTriggerAxis)),LT=hand::Pull(Raw(EKeys::Gamepad_LeftTriggerAxis));
    WatchFocus(PC,Dt); Fingers.Hush|=InMenu();
    if (Key(EKeys::W)||Key(EKeys::S)||Key(EKeys::A)||Key(EKeys::D)||Key(EKeys::E)||Key(EKeys::G)||
        Key(EKeys::SpaceBar)||Key(EKeys::R)||Key(EKeys::F)||Click||RightClick||Wheel||Press(EKeys::MiddleMouseButton)||(Stirred && MouseStir>25.)) bPad=false;
    if (Lx||Ly||Rx||Ry||RT||LT||Key(EKeys::Gamepad_FaceButton_Top)||Key(EKeys::Gamepad_FaceButton_Bottom)||
        Key(EKeys::Gamepad_FaceButton_Left)||Key(EKeys::Gamepad_Special_Right)||Key(EKeys::Gamepad_Special_Left)||Key(bank::Touch())) bPad=true;
    if(Press(EKeys::J)||Press(EKeys::K)||Press(EKeys::L)||Press(EKeys::P)||Press(EKeys::C)||Press(EKeys::M)||Press(EKeys::Tab)||Press(EKeys::LeftShift)||Press(EKeys::RightShift)||Press(EKeys::H)||
       Press(EKeys::Escape)||Press(EKeys::F1)||Press(EKeys::Enter)||Press(EKeys::Left)||
       Press(EKeys::Right)||Press(EKeys::Up)||Press(EKeys::Down)) bPad=false;
    if(Press(EKeys::Gamepad_FaceButton_Right)||Press(EKeys::Gamepad_DPad_Up)||Press(EKeys::Gamepad_DPad_Down)||Press(EKeys::Gamepad_DPad_Left)||Press(EKeys::Gamepad_DPad_Right)||
        Press(EKeys::Gamepad_RightShoulder)||Press(EKeys::Gamepad_LeftShoulder)||Press(EKeys::Gamepad_LeftThumbstick)||Press(EKeys::Gamepad_RightThumbstick)) bPad=true;
    const bool Wide=Contest.stage==Contest::Finished && Contest.since>2. && (!Contest.Shared() || Contest.racers.empty() || Contest.Podium()>1.8);
    const bool Building=Game.toybox.open || PenShow->Points() || BlokShow->Open();       // or the magic pencil; the toy box: the mouse points at the pictures and at the ground
    if(InMenu() || Wide || Building || Wiel.Busy()) {
        bMouseGo=bMouseStop=false;
        Pointer.X=FMath::Clamp(Pointer.X+MX*.8,0.,Desk.X);
        Pointer.Y=FMath::Clamp(Pointer.Y-MY*.8,0.,Desk.Y);
        PointerAge=MX!=0. || MY!=0. || Click?0.:PointerAge+Dt;
        Target=FZone();
        // The last one drawn lies on top. Of pins on the map that overlap, the nearest one is meant.
        for(const FZone& Each:Zones) if(Each.Area.IsInside(Pointer)) {
            if(Each.Act==EAct::MapPick && Target.Act==EAct::MapPick && (Each.Area.GetCenter()-Pointer).SizeSquared()>=(Target.Area.GetCenter()-Pointer).SizeSquared()) continue;
            Target=Each;
        }
    } else {
        Zones.Reset(); Target=FZone(); PointerAge=99.;
    }
    const auto Hit=[&](EAct Act) { return Click && Target.Act==Act; };
    // The menus are walked through with the arrows, the four letters, the cross or the stick: one step at a time.
    const auto Steps=[&](bool Letters) {
        if(FMath::Abs(Lx)<.31 && FMath::Abs(Ly)<.31) bMenuStick=false;
        FVector2D Way(int(Press(EKeys::Right)||Press(EKeys::Gamepad_DPad_Right)||(Letters && Press(EKeys::D)))-int(Press(EKeys::Left)||Press(EKeys::Gamepad_DPad_Left)||(Letters && Press(EKeys::A))),
                      int(Press(EKeys::Down)||Press(EKeys::Gamepad_DPad_Down)||(Letters && Press(EKeys::S)))-int(Press(EKeys::Up)||Press(EKeys::Gamepad_DPad_Up)||(Letters && Press(EKeys::W))));
        return Way;
    };
    const auto StickStep=[&] {
        FVector2D Way(0.,0.);
        if(!bMenuStick && FMath::Max(FMath::Abs(Lx),FMath::Abs(Ly))>.62) {
            bMenuStick=true;
            if(FMath::Abs(Lx)>FMath::Abs(Ly)) Way.X=FMath::Sign(Lx); else Way.Y=-FMath::Sign(Ly);
        }
        return Way;
    };
    // Over the pictures of the pause, of what is behind the gear and of the weather he walks with the cross or the stick, and as well with the arrows of the keyboard.
    if(Tiles || Wiel.bSky) {
        FVector2D Way=Steps(true); if(Way.IsNearlyZero()) Way=StickStep();
        if(PointerAge<=0. && Stirred) Wiel.bKeys=false; else if(!bPad && !Way.IsNearlyZero()) Wiel.bKeys=true;
        if(bPad || Wiel.bKeys) WalkFocus(Way);
    } else { Focus=FZone(); Wiel.bKeys=false; }
    const bool Yes=Press(EKeys::Enter)||Press(EKeys::Gamepad_FaceButton_Bottom), No=Press(EKeys::Escape)||Press(EKeys::Gamepad_FaceButton_Right)||RightClick;
    if(bTitle) {
        // Whatever he presses, on goes the game.
        TArray<FKey> All; EKeys::GetAllKeys(All);
        if(Press(EKeys::U) || Hit(EAct::Samen)) SamenPress();
        for(const FKey& Each:All) if(!Each.IsAxis1D() && !Each.IsAxis2D() && !Each.IsAxis3D() && !Each.IsTouch() && Press(Each)) { Intro.bGo=true; break; }
        return C;
    }
    if(bWie) {
        // The way out counts along, but for the moment in which one player goes and the other comes.
        const bool bGoes=Wie->Page==FWieScherm::EPage::Going;
        if(bGoes || !WayOut(Press(EKeys::Escape)||Press(EKeys::Gamepad_FaceButton_Right)||Hit(EAct::Back),Key(EKeys::Escape)||Key(EKeys::Gamepad_FaceButton_Right),Dt)) WieLees(PC,Dt);
        return C;
    }               // who plays (IslandSpelersScherm.cpp)
    if(bFilm) {
        Cinema.bSkip=Yes||No||Click||Press(EKeys::SpaceBar)||Press(EKeys::E)||Press(EKeys::Gamepad_Special_Right);
        return C;
    }
    if(LaunchCam>=0.) {
        // He watches the launch he started from outside, and stands still meanwhile: any button brings him back.
        if(Yes||No||Click||RightClick||Press(EKeys::SpaceBar)||Press(EKeys::E)||Press(EKeys::W)||Press(EKeys::A)||Press(EKeys::S)||Press(EKeys::D)||
           Press(EKeys::F)||Press(EKeys::G)||Press(EKeys::R)||Press(EKeys::Q)||Press(EKeys::Tab)||Press(EKeys::M)||Press(EKeys::Up)||Press(EKeys::Down)||Press(EKeys::Left)||Press(EKeys::Right)||
           Press(EKeys::Gamepad_FaceButton_Left)||Press(EKeys::Gamepad_FaceButton_Top)||Press(EKeys::Gamepad_Special_Right)||Press(EKeys::Gamepad_Special_Left)||
           Press(EKeys::Gamepad_LeftShoulder)||Press(EKeys::Gamepad_RightShoulder)||FMath::Abs(Lx)>.5||FMath::Abs(Ly)>.5||RT>.5||LT>.5) {
            LaunchCam=-1.; bLaunchBack=true;
        }
        return C;
    }
    if(WayOut(Press(EKeys::Escape)||Press(EKeys::Gamepad_FaceButton_Right)||Hit(EAct::Back),Key(EKeys::Escape)||Key(EKeys::Gamepad_FaceButton_Right),Dt)) return C;
    // The touchpad, Tab, and the small button on the left of the other sort of controller: the wheel, and out of every screen. On a PlayStation controller that small button is "Samen".
    if(const int His=WielRead(C,PC,Bare(EKeys::Gamepad_LeftX),Bare(EKeys::Gamepad_LeftY),Bare(EKeys::Gamepad_RightX),Bare(EKeys::Gamepad_RightY),Dt)) {
        if(His==2 && Wiel.bPen) { Wiel.bPen=false; C.pen.take=true; }
        return C;
    }
    const bool bSony=bank::Sony(); const int View=bSony?SamenView(PC,Dt):0;
    const bool Out=(Press(EKeys::Tab) && !Key(EKeys::LeftAlt))||Press(bank::Touch())||(!bSony && !(bHelp && bank::On()) && Press(EKeys::Gamepad_Special_Left));
    if(bMap) {
        const FVector2D Way=Steps(true);
        // The sun and the weather at the top of the map: the same two buttons as in the game.
        C.weather=Press(EKeys::T)||Hit(EAct::Weather);
        C.clock=Press(EKeys::N)||Hit(EAct::Clock);
        // The stick and the triggers for the pad, dragging and the wheel for the mouse.
        BrowseMap(Dt,FVector2D(Lx,-Ly),Wheel*.22+(RT-LT+Ry*.8)*Dt*1.9+(Hit(EAct::MapZoom)?Target.Value*.45:0.)+.3*(int(Press(EKeys::Equals)||Press(EKeys::Add))-int(Press(EKeys::Hyphen)||Press(EKeys::Subtract))),
            Yes||Press(EKeys::E)||Hit(EAct::MapGo),Press(EKeys::SpaceBar)||Press(EKeys::F)||Press(EKeys::Gamepad_FaceButton_Left)||Hit(EAct::MapWalk),
            No||Press(EKeys::M)||Out||Press(EKeys::Gamepad_Special_Right)||Hit(EAct::Back),Click,Key(EKeys::LeftMouseButton),FVector2D(MX,-MY)*.8,Way);
        if(Hit(EAct::SamenGo)) SamenGo(Target.Value);
        return C;
    }
    if(bDress) {
        const bool Naming=Wardrobe.Tab==3;
        FVector2D Way=Steps(!Naming);
        if(Way.IsNearlyZero()) Way=StickStep();
        const int Drawer=int(Press(EKeys::Gamepad_RightShoulder)||(!Naming && Press(EKeys::E)))-int(Press(EKeys::Gamepad_LeftShoulder)||(!Naming && Press(EKeys::Q)));
        const bool Turning=Key(EKeys::LeftMouseButton) && Target.Act==EAct::None;
        const bool Start=Press(EKeys::Gamepad_Special_Right), Goes=Start && (Naming || Wardrobe.bFirst); if(Goes && Naming) Wardrobe.Key=LetterCount-1;      // ready, whatever letter his hand is on
        BrowseWardrobe(Dt,PC,Way,Yes||Goes,No||(!Naming && Press(EKeys::V))||(Out && !Wardrobe.bFirst)||(Start && !Goes),Drawer,(Turning?-MX*.012:0.)-Rx*Dt*2.6,Click);
        return C;
    }
    if(bSamen) { BrowseSamen(int(Steps(true).X)+int(StickStep().X),Yes||Press(EKeys::E),No||Press(EKeys::U)||Press(EKeys::M)||View==2||Out||Press(EKeys::Gamepad_Special_Right)||Hit(EAct::Back),Click); return C; }
    if(bPapa) { PapaRead(PC,Lx,Ly,Dt); if(Out) PapaOpen(false); return C; }
    if(!bGarage && SamenRowOpen()) if(SamenRow(int(Steps(true).X)+int(StickStep().X),Yes||Press(EKeys::E)||Press(EKeys::SpaceBar),No||Hit(EAct::Back),Click)) return C;
    if(!bGarage && (SamenTap(PC,Dt) || Hit(EAct::Samen) || (View==2 && !bHelp))) { SamenPress(); return C; }
    if(Wide && (Yes||Click||Press(EKeys::E)||Press(EKeys::SpaceBar))) { Contest.since=99.; return C; }
    // L or a click on the right stick: music normal, soft or off.
    // Q or a click on the right stick: the picture from his own seat, or through his own eyes, and back again.
    if(const bool bAsks=!InMenu() && !Building && !Wide && (Press(EKeys::Q)||Press(EKeys::Gamepad_RightThumbstick));
       Hit(EAct::Seat) || SeatKey(bAsks,PC->IsInputKeyDown(EKeys::Q)||PC->IsInputKeyDown(EKeys::Gamepad_RightThumbstick),Dt)) SeatToggle();
    if(Hit(EAct::Music)||Press(EKeys::L)) {
        Voice.Volume=(Voice.Volume+2)%3;
        ButtonAge=0.;
        SaveProgress();
    }
    const bool Shop=Press(EKeys::G)||Hit(EAct::Shop)||(!InMenu() && Press(EKeys::Gamepad_DPad_Up));      // the arrow up: a car, on foot and in every ride, with the toy box and the pencil as well
    if(bGarage) {
        // Left and right pick a ride, up and down change family, X paints it.
        if(FMath::Abs(Lx)<.31 && FMath::Abs(Ly)<.31) bMenuStick=false;
        const int Move=int(Press(EKeys::D)||Press(EKeys::Right)||Press(EKeys::Gamepad_DPad_Right)||(!bMenuStick && Lx>.62))-
                       int(Press(EKeys::A)||Press(EKeys::Left)||Press(EKeys::Gamepad_DPad_Left)||(!bMenuStick && Lx<-.62));
        const int Jump=int(Press(EKeys::S)||Press(EKeys::Down)||Press(EKeys::Gamepad_RightShoulder)||Press(EKeys::Gamepad_DPad_Down)||(!bMenuStick && Ly<-.62))-
                       int(Press(EKeys::W)||Press(EKeys::Up)||Press(EKeys::Gamepad_LeftShoulder)||Press(EKeys::Gamepad_DPad_Up)||(!bMenuStick && Ly>.62));
        bMenuStick|=FMath::Abs(Lx)>.62 || FMath::Abs(Ly)>.62;
        const int Along=SweepShelf(PC,Dt);
        // The mouse: arrows and wheel step along, a family or a colour is picked directly, and
        // dragging the ride itself turns it round.
        if(Hit(EAct::Family)) {
            for(int i=0;i<Shelf.Num();i++) if(ModelAt(Shelf[i]).kind==Kind(Target.Value)) { ShelfIndex=i; break; }
            ShelfSwap=0.; ButtonAge=0.; ShelfPaint=-1;
        }
        if(Hit(EAct::Paint)) { ShelfPaint=ShelfPaint==Target.Value?-1:Target.Value; ButtonAge=0.; }
        if(Key(EKeys::LeftMouseButton) && Target.Act==EAct::None) ShelfTime-=MX*.014;
        // A picture in the row: a click chooses it, and a click on the chosen one takes it out.
        const bool Again=Hit(EAct::Card) && Target.Value==ShelfIndex;
        if(Hit(EAct::Card) && !Again && Shelf.IsValidIndex(Target.Value)) { ShelfIndex=Target.Value; ShelfSwap=0.; ButtonAge=0.; ShelfPaint=-1; }
        if(CadeauWinkel(Press(EKeys::K)||Press(EKeys::Gamepad_FaceButton_Top)||Hit(EAct::Cadeau),Move,Press(EKeys::Enter)||Press(EKeys::E)||Press(EKeys::SpaceBar)||Press(EKeys::Gamepad_FaceButton_Bottom),
            Out||Press(EKeys::Escape)||Press(EKeys::Gamepad_FaceButton_Right)||RightClick||Hit(EAct::Back),Hit(EAct::ErbijKies)?Target.Value:-1)) return C;
        BrowseGarage(Dt,Move?Move:Along?Along:Hit(EAct::Step)?Target.Value:-Wheel,Jump,
            Press(EKeys::C)||Press(EKeys::SpaceBar)||Press(EKeys::Gamepad_FaceButton_Left),
            Press(EKeys::Enter)||Press(EKeys::E)||Press(EKeys::F)||Press(EKeys::Gamepad_FaceButton_Bottom)||Hit(EAct::Go)||Again,
            Shop||Out||Press(EKeys::Escape)||Press(EKeys::Gamepad_FaceButton_Right)||Press(EKeys::Gamepad_Special_Right)||RightClick||Hit(EAct::Back));
        return C;
    }
    if(Shop && !Contest.Active() && Game.splash<=0.) {
        OpenGarage();
        return C;
    }
    const bool Browse=Press(EKeys::M)||Hit(EAct::Places);
    if(!bHelp || Browse) RestartProgress=0.;
    if(Browse && !Game.space.aboard) {
        OpenMap();
        return C;
    }
    if((Press(EKeys::V)||Hit(EAct::Dress)) && !Contest.Active() && !Game.space.Busy() && !Game.Hauled()) {
        OpenWardrobe(false);
        return C;
    }
    if ((Press(EKeys::Escape) && !Building)||Press(EKeys::Gamepad_Special_Right)||Press(EKeys::F1)) {      // out of the toy box first
        bHelp=!bHelp;
        RestartProgress=0.;
        return C;
    }
    // The sky buttons: T for other weather, N for another time of day. On the wheel they are pictures.
    C.weather=Press(EKeys::T);
    C.clock=Press(EKeys::N);
    if (bHelp) {
        const auto Shut=[&] { bHelp=false; RestartProgress=Wiel.Off=Wiel.Gear=0.; };
        if(Press(EKeys::H) && !Saga.resting && Voice.Repeat()) {
            if(Lore.Line==Voice.Latest()) Lore.WordsTime=Lore.WordsLife;
            Shut(); return C;
        }
        if(Hit(EAct::Wie)) { Shut(); WieSpeelt(); return C; }
        // The story waits, or goes on; I: snow and Christmas. Then straight back to the game, so that he sees it happen.
        if(Press(EKeys::I)) { PullWinter(); Shut(); return C; }
        if(Press(EKeys::O)||Hit(EAct::Story)) { PullStory(); Shut(); return C; }
        if(C.weather || C.clock || RightClick || Out || Hit(EAct::Resume) || (Press(EKeys::Enter) && !Wiel.bKeys)||Press(EKeys::Gamepad_FaceButton_Right)) { Shut(); return C; }
        // Stopping has to be held, and so has the gear, by whatever he holds: one press too many in this menu is easily made.
        const bool Presses=Key(EKeys::LeftMouseButton)||(bPad && Key(EKeys::Gamepad_FaceButton_Bottom))||(Wiel.bKeys && Key(EKeys::Enter));
        const auto Holds=[&](EAct Act,double& Part,double Long) { Part=Presses && Target.Act==Act && (Click || Part>0.)?Part+Dt/Long:0.; if(Part<1.) return false; Part=0.; return true; };
        const bool Off=Holds(EAct::Quit,Wiel.Off,1.);
        if(Holds(EAct::Papa,Wiel.Gear,2.)) { Shut(); PapaOpen(true); return C; }
        if(Press(EKeys::F10)||(bank::On() && bank::Leave(Press(EKeys::Gamepad_Special_Left),Key(EKeys::Gamepad_Special_Left),Dt))||Off)
        {
            if(bank::On()) bank::Stop(); else if(!Goodnight(true)) UKismetSystemLibrary::QuitGame(this,PC,EQuitPreference::Quit,false);
        }
        if(Hit(EAct::Swap)||Press(EKeys::Z)) bank::Swap();
        return C;
    }
    const bool Walking=Game.active==Foot, Swims=Game.Swimming();
    // The left button goes, the right one brakes, jumps when he is on foot, or takes him under water. Only a press that
    // began in play counts, so a click in a menu never sets anything in motion.
    bMouseGo=!Building && (bMouseGo || Click) && Key(EKeys::LeftMouseButton);
    bMouseStop=!Building && (bMouseStop || RightClick) && Key(EKeys::RightMouseButton);
    // On a controller: the left stick walks and steers, the triggers are gas and brake, also where he sits in something that he does not own (a train,
    // a kart, his own chairlift). A helicopter hangs on its triggers and goes where the stick is pushed; a plane climbs when the stick is pulled back.
    const bool Along=!Walking || OwnSeat.rides;              // in a ride F is for the water, and for what he throws (IslandMaatShow.cpp)
    const bool Hangs=Game.active!=Foot && Game.Is(Kind::Heli) && !Game.Ride().shifts, Wings=Game.active!=Foot && Game.Aloft() && !Hangs;
    const double Gas=Hangs?FMath::Max(0.,Ly):Walking?FMath::Max(FMath::Max(0.,Ly),Along?RT:0.):RT, Rem=Hangs?FMath::Max(0.,-Ly):Walking?FMath::Max(FMath::Max(0.,-Ly),Along?LT:0.):LT;
    C.go=(Key(EKeys::W)||Key(EKeys::Up)||bMouseGo)?1.:Gas;
    C.brake=(Key(EKeys::S)||Key(EKeys::Down)||(bMouseStop && !Walking))?1.:Rem;
    C.steer=FMath::Clamp((Walking?Lx:hand::Steer(Raw(EKeys::Gamepad_LeftX)))+double(Key(EKeys::D)||Key(EKeys::Right))-double(Key(EKeys::A)||Key(EKeys::Left)),-1.,1.);
    C.by=Key(EKeys::D)||Key(EKeys::Right)||Key(EKeys::A)||Key(EKeys::Left)?handje::Keys:C.steer!=0.?handje::Thumb:handje::Number;       // a tap on a key is a small correction (IslandHulp.h)
    // The button that shut a menu does nothing in the world before he has let it go.
    Fingers.Hush=Fingers.Hush && (Key(EKeys::Gamepad_FaceButton_Bottom)||Key(EKeys::Gamepad_FaceButton_Right));
    C.up=FMath::Clamp(double(Key(EKeys::SpaceBar)||(!Fingers.Hush && Key(EKeys::Gamepad_FaceButton_Bottom)))-
        double(Key(EKeys::LeftControl)||Key(EKeys::RightControl)||Key(EKeys::C)||(!Fingers.Hush && Key(EKeys::Gamepad_FaceButton_Right))||(Swims && bMouseStop))+(Hangs?RT-LT:Wings && FMath::Abs(Ly)>.15?-Ly:0.),-1.,1.);
    // Triangle gets in and out, and the ride goes before what stands beside it; the square is for his hands: use, talk, pick up. It never takes him away.
    const bool Rides=Press(EKeys::Gamepad_FaceButton_Top), Hands=Press(EKeys::Gamepad_FaceButton_Left) && Walking && !Building, Boards=(Rides || Hands) && Boarding();
    C.use=Press(EKeys::E)||(!Along && Press(EKeys::F))||Press(EKeys::Enter)||Press(EKeys::ThumbMouseButton)||Rides||(Hands && (!Boards || (Game.nook>=0 && !Along)))||
        (RightClick && Walking && Game.skydive);
    C.grip=Rides?1:Hands && Boards?2:0;
    C.reset=Press(EKeys::R)||Press(EKeys::BackSpace)||Fingers.Back.Step(Key(EKeys::Gamepad_DPad_Down) && !Building,Contest.Active()?.35:.75,Dt);
    C.jump=Press(EKeys::SpaceBar)||Press(EKeys::Gamepad_FaceButton_Bottom)||(RightClick && Walking && !Swims);
    if(C.use && Walking && HamletKey()) C.use=false;                     // a gong, a horn, a seesaw (IslandHamletShow.cpp)
    // On a toy of the meadow the left button is the same as the space bar: he plays with his hand on the mouse.
    if(Game.spel.busy && Walking) { if(bMouseGo) { C.go=0.; C.up=1.; } C.jump|=Click && !Building; }
    if(C.use && Walking) SamenGreets();                                  // nothing here to do, and a friend over there: he waves
    C.build=Press(EKeys::B) && !Contest.Active();
    C.whistle=Press(EKeys::X)||(Press(EKeys::Gamepad_DPad_Left) && !Building);
    C.horn=Press(EKeys::H)||Press(EKeys::MiddleMouseButton)||(!Building && (Press(EKeys::Gamepad_LeftShoulder)||(!Along && Press(EKeys::Gamepad_RightTrigger))));      // on foot the trigger throws, or calls
    if(Game.spel.busy && Walking && !Building) { C.jump|=Press(EKeys::Gamepad_RightTrigger); if(Key(EKeys::Gamepad_RightTrigger)) C.up=1.; }
    C.boost=Key(EKeys::LeftShift)||Key(EKeys::RightShift)||Key(EKeys::ThumbMouseButton2)||Key(EKeys::Gamepad_RightShoulder)||
        Fingers.Run.Step(!Along && !Building && Press(EKeys::Gamepad_LeftThumbstick),Along?0.:Walk.Long(),Dt);
    if(Game.rail.aboard>=0 && Press(EKeys::Q)) RailSeatKey(true);                 // in the train: looking out of the window from his own seat, and back (IslandRailShow.cpp)
    // What the mouse, the right stick and the keys do to the view, and the view to the ride: IslandView.cpp.
    PenShow->Read(C,PC,Rx,Dt); BlokShow->Read(C,PC,Dt);
    const hand::Two Round=Fingers.Look.Step(Building?0.:Raw(EKeys::Gamepad_RightX),Building?0.:Raw(EKeys::Gamepad_RightY),MousePace,Dt);
    if(Building) { if(Game.toybox.open) ReadMaking(C,PC,Rx,Dt); Chase.Look(Game,C,{},Dt); return C; }
    if(bScripted) return C;
    const double WasX=Chase.handX,WasY=Chase.handY;
    Chase.Look(Game,C,{MX*.0022,MY*.0018,Round.x,Round.y,!Walking && (bMouseGo || bMouseStop),BlokShow->Op()?0:Wheel},Dt);
    OwnSeat.Look(Game,Chase.handX-WasX,Chase.handY-WasY,Chase.Aiming(),Chase.yaw,Dt);
    OwnEyes.Look(Game,Chase.handX-WasX,Chase.handY-WasY,Dt);
    if(Game.fair.on==Park::Bumpers) C.steer*=seat::BumperSteer(OwnPerch.in);           // round his own eyes the bumper car turns more calmly
    bMoused|=Chase.Aiming();
    if(C.horn && !OwnSeat.rides) SeatHorn();
    MaatPress(C,Along && (Key(EKeys::F) || (Key(EKeys::Gamepad_FaceButton_Left) && !(Hands && C.use))),Dt);
    return C;
}

// Use the live world as a picture menu, so each stop is recognisable without reading.
void AIslandPilot::PreviewTrip()
{
    const auto TripInfo=Trip(TripIndex);
    const Pose P=TripInfo.start;
    BindTraffic(P);
    const double Range=TripIndex==3?175.:TripIndex==1?33.:Game.KindOf(TripInfo.ride)==Kind::Boat?39.:TripIndex==5?98.:19.;
    const double Side=TripIndex==3?-.3:TripIndex==5?.28:-.34;
    const double Heading=P.yaw+Side;
    const FVector Eye=WorldPoint(P)+FVector(-FMath::Cos(Heading),-FMath::Sin(Heading),.41)*Range*100.;
    const double Lead=TripIndex==3?330.:TripIndex==5?150.:Range*.64;
    const FVector Aim=WorldPoint(P)+FVector(FMath::Cos(P.yaw),FMath::Sin(P.yaw),.035)*Lead*100.;
    Camera->SetWorldLocationAndRotation(Eye,(Aim-Eye).Rotation());
    Camera->SetFieldOfView(76.);
    if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager)
        PC->PlayerCameraManager->SetGameCameraCutThisFrame();
}

void AIslandPilot::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(bTest && !bReel) QualityTiming(false);
    WieRobot(DeltaSeconds); if(!bWie && !Erbij && !(Cadeau && (Cadeau->Row || Cadeau->bDown || Cadeau->Got<8. || Cadeau->Thanked<8. || Cadeau->Sent<8.)) && !bWaking && Intro.Stage>=5) wie::KoppenWeg(); if(!bWaking && !(bWie && Wie->bFirst)) wie::KalmTik(false,false);                              // -IslandWie: the test of the screen with the players
    if(bWie && Wie->bFirst) { WieWacht(DeltaSeconds); return; }       // there is no island yet
    ErbijTik(FMath::Min(DeltaSeconds,.1f)); CadeauTik(FMath::Min(DeltaSeconds,.1f));
    WatchEars();
    if(bank::Stopped() && !Goodnight(false)) {     // one of the two is done: both keep what they have and go
        static bool bGone=false;
        if(!bGone) { bGone=true; Lore.SaveAge=9.; if(!bWaking) SaveProgress(); FPlatformMisc::RequestExit(false); }
        return;
    }
    if(Sweep) {Photograph(); return;}
    if(TakePortraits()) return;
    double Dt=bTest ? (bReel?1./60.:TestStep) : FMath::Min(Rhythm.Tick(DeltaSeconds),.1);
    WatchCurtain(bTest?Dt:double(DeltaSeconds));
    if(bWaking) { Rouse(DeltaSeconds); return; }
    if(bSession) PlaySession(Dt);
    Control Input; const double Real=Dt;
    if(bFilm || bTitle || LaunchCam>=0. || InMenu()) WielShut();
    { PACE(Input); if(!Dusk()) Input=ReadInput(Dt); else WielShut(); }                // good night: his hands do nothing any more
    if (bTest) {
        if (HandTest() || BroersTest()) {}
        else if (bRailTest) RailTest();
        else if (InputFrame<InputTestLength() && !bSkies) CheckInput(Input);
        else TestDrive(Input);
    }
    { PACE(Chart); FinishChart(); }
    if(Intro.Stage<5) PlayTitle(Dt);
    { PACE(Samen); SamenHear(Dt); }
    if(bFilm) { PACE(Film); PlayFilm(Dt,Cinema.bSkip); }
    if (!InMenu()) {
        const double OldShow=Game.show,OldRescue=Game.delivered;
        { PACE(StageCrash); StageCrash(); }
        Dt=Game.crash.Pace(Dt)*Wiel.Ring.pace;       // a big bang is seen in slow motion for a moment, and so is everything while he looks at the wheel
        if(Wiel.bSky && Wiel.Haste>0.) { Wiel.Haste-=Real; Game.SkyOn(Real*4.); }      // the weather he chose comes at once
        if(Input.use && Game.active==Foot && !Boarding() && !Prompt().IsEmpty()) Wiel.DeedAge=0.;
        Contest.Before(Game,Input,Dt);
        Game.spel.Play().kart.Step(Game,Contest,Input,Dt);           // bananas and balloons on the kart track
        Chase.given=Input;
        Game.helper.Mix(Game,Input,Dt);                              // the hands of whoever rides along
        TownJoins(Input); DoosVoor(Input);
        { PACE(Sim); Game.Step(Input,Dt); }
        Evening(Dt);
        if(Input.whistle && Game.active==Foot) HeroCalls();
        { PACE(Tale); StepTale(Dt); }
        if((Game.show>OldShow && Game.personalBest) || Game.delivered>OldRescue) ChimeAge=0.;
        { PACE(Save); SaveProgress(); }
        if(Game.active==Foot && Game.motion.gait>1.) Walked+=Dt;
        { PACE(World); UpdateWorld(Dt); SolidMoves(); }
    } else {
        if(bMap) MapGoesOn(Input,Dt);
        else if(!bFilm) DrawWay(0.);     // no arrow hangs still behind a menu
        if(bWie) { Wie->Age+=Dt; Wie->PageAge+=Dt; Wie->NopeAge+=Dt; if(Wie->Page==FWieScherm::EPage::Going) WieGaat(DeltaSeconds); }
        Game.spel.Pause(Game); SamenShow(Dt);                   // his friends go on meanwhile
    }
    WielAfter(Input,Real);
    { PACE(Samen); SamenSend(Dt); }
    { PACE(Doos); DoosKijk(DeltaSeconds,Input); }                    // the black box remembers where something went wrong (IslandDoos.h)
    stir::Settle(bTest && IslandTune(TEXT("vegen"),0.)>0.);          // whatever moved and is left alone now stands still, also in the pause
    if(bTest) FilmFrame();
    { PACE(Narrate); Narrate(Dt); }
    { PACE(Sound); FZeeView Zee(*this); UpdateSound(); }
    Game.used=-1;         // seen by everybody now: a screen that this opened must not find it again when it shuts, and open once more
    // A resumed capture still simulates and mixes every frame, only skipping PNG readback.
    if(Recording() && ReelFrame++>=ResumeFrame) {
        const FString Frame=ReelDir/FString::Printf(TEXT("View%05d.png"),ReelFrame-1);
        FScreenshotRequest::RequestScreenshot(Frame,false,false);
    }
}

// Capture real gameplay with the simulation tick as the time base, independently
// of GPU readback time. Each recorded frame has exactly 400 stereo sample pairs at 60 fps.
bool AIslandPilot::Recording() const
{
    if(!bReel || InputFrame<InputTestLength()) return false;
    if(bBrowse) return TestStage==30 || TestStage==37;
    if(TestStage>PlayBase && TestStage<PlayBase+PlayStages) return true;
    if(TestStage==0) return TestTimer>.44;
    if(TestStage>=1 && TestStage<=5) return true;
    if(TestStage==6) return TestTimer<5.;
    if(TestStage==15) return TestTimer>2.2;
    if(TestStage==30) return TestTimer>6.05 && TestTimer<11.8;
    if(TestStage==37) return TestTimer>1.;
    if(TestStage>=AfterTrips+3 && TestStage<=AfterTrips+7) return true;
    // A few seconds at each of the newer places, from the moment the ride sets off.
    if(TestStage>=38 && TestStage<AfterTrips) return TestTimer>.7;
    return false;
}

FString AIslandPilot::Prompt() const
{
    if (Game.active==Foot) {
        if(Game.dieren.Busy()) return Game.dieren.Rides() && Game.dieren.Pace()<=2.6?TEXT("Afstappen"):TEXT("");       // on the back of an animal nothing beside the road goes before that
        const Spaceport& Port=Game.space;
        if(Port.aboard) return Port.stage==Spaceport::Rising?(Port.height>Spaceport::Low?TEXT("Springen!"):TEXT("")):TEXT("Uitstappen");
        if(const TCHAR* There=RuimteWords()) return There;
        if(Port.trip==Spaceport::Returning) return TEXT("");
        if(Port.AtLift(Game)) return TEXT("Naar de ruimte!");
        if(Port.AtButton(Game)) return Port.stage==Spaceport::Counting?TEXT("Aftellen!"):TEXT("Lanceren!");
        if(Port.AtSuit(Game)) return Port.suit?TEXT("Pak uit"):TEXT("Pak aan");
        // The train: out of it, or into one that stands at his platform; at the front he drives it.
        if(Game.rail.aboard>=0) return Game.rail.leaving?TEXT("De trein stopt voor jou"):TEXT("Uitstappen");
        bool Front=false;
        if(const int Train=Game.rail.Boardable(Game,Front); Train>=0) return !Front?TEXT("Instappen"):Game.rail.Driver(Train)<0?TEXT("Machinist!"):Game.rail.trains[size_t(Train)].look==Train::Steam?TEXT("Stoker!"):TEXT("Meerijden");
        if(Game.slaap.On()) return TEXT("Opstaan");
        if(Game.Playing() || HomeLife.Scope>0.) return TEXT("Klaar");
        if(Game.Hail()) return TEXT("Aan boord!");
        if(Game.rail.AtLever(Game)>=0) return TEXT("Andere trein!");
        if(Game.rail.AtWheel(Game)) return TEXT("Goud laden!");
        if(Game.fair.Busy()) return Game.fair.Asks()?TEXT("Uitstappen"):TEXT("");
        if(Game.spel.busy) return TEXT("");                          // the picture is full enough: his key is in it, and E is the way out as everywhere
        if(Game.company.Busy()) { const auto& With=Game.company.all[size_t(Game.company.host)]; return Game.company.aboard>5. && std::hypot(With.vx,With.vy)>6.?TEXT(""):TEXT("Uitstappen"); }      // on the way it leaves the picture alone
        if(Game.schat.Near(Game)) return TEXT("Openmaken!");
        if(const TCHAR* Blok=BlokShow->Woord()) return Blok;
        if(Game.company.lift>=0) return TEXT("Meerijden");
        if(Game.company.paw>=0) return TEXT("Aaien");
        if(const TCHAR* Village=DorpWords()) return Village;
        if(const TCHAR* Trek=TochtWords()) return Trek;
        if(const TCHAR* Story=RegieWords()) return Story;
        if(const TCHAR* Sip=KleinWords()) return Sip;
        if(Game.company.hand>=0) return TEXT("High five!");
        if(Game.pencil.Busy()) return Game.pencil.Asks()?TEXT("Uitstappen"):TEXT("");
        switch(Game.dinos.Near(Game)) {
        case Dinos::Offer::Mount: return TEXT("Opstappen");
        case Dinos::Offer::Climb: return TEXT("Klimmen");
        case Dinos::Offer::Melon: return TEXT("Gooien!");
        case Dinos::Offer::Stroke: return TEXT("Aaien");
        case Dinos::Offer::Off: return Game.dinos.mount>=0 && Game.dinos.all[size_t(Game.dinos.mount)].speed>2.?TEXT(""):TEXT("Afstappen");      // as in a car: while it goes, nothing in the picture
        case Dinos::Offer::Down: return TEXT("Glijden!");
        default: if(Game.dinos.Busy()) return TEXT(""); break;
        }
        switch(Game.dieren.Near(Game)) {
        case Dieren::Offer::Mount: case Dieren::Offer::Achter: return TEXT("Opstappen");
        case Dieren::Offer::Stroke: return TEXT("Aaien");
        case Dieren::Offer::Rub: return TEXT("Aaien");
        case Dieren::Offer::Pick: case Dieren::Offer::Appel: return TEXT("Oppakken");
        case Dieren::Offer::Gooi: return TEXT("Gooien!");
        case Dieren::Offer::Off: return Game.dieren.Pace()>2.6?TEXT(""):TEXT("Afstappen");
        default: if(Game.dieren.Busy()) return TEXT(""); break;
        }
        if(const TCHAR* Yard=WerfWords()) return Yard;
        if(Game.fair.Near(Game)!=island::Park::None) return TEXT("Instappen");
        if(Weide::Toy Toy=Weide::None; true) { int Side=0; if(Game.spel.Play().weide.Near(Game,Toy,Side)) return TEXT("Meedoen!"); }
        if(Game.pencil.Near(Game)>=0) return TEXT("Instappen");
        if(const int Counter=Game.fair.treats.Near(Game); Counter>=0) return Counter==island::Treats::Throwing?TEXT("Gooien!"):TEXT("Pakken");
        if(Game.skydive) return TEXT("Parachute");
        if(Game.riding>=0) return TEXT("");
        if(const TCHAR* Toy=HamletWords()) return Toy;
        const Vehicle Near=Game.Nearby();
        if(Game.pet.strokable && (Near==Foot || Distance(Game.fleet[Foot],Game.fleet[Near])>Game.Ride(Near).length*.5+1.6)) return TEXT("Aaien");
        // Something to do here goes before a ride a few steps away.
        if(Near==Foot || (Game.nook>=0 && Distance(Game.fleet[Foot],Game.fleet[Near])>Game.Ride(Near).length*.5+1.6)) {
            const TCHAR* Words=NookWords(Game.nook);
            if(!Words) Words=TownWords();
            return Words?Words:TEXT("");
        }
        switch (Game.KindOf(Near)) {
        case Kind::Plane: case Kind::Heli: return TEXT("Vliegen");
        case Kind::Boat: return TEXT("Varen");
        default: return TEXT("Instappen");
        }
    }
    if(Game.Sailing()) {
        if(Game.towing) return TEXT("");
        if(!Game.CanExit()) return Game.notice>0.?TEXT("Vaar naar de kant"):TEXT("");
    } else if (!Game.CanExit()) {
        const Pose& P=Game.Player();
        return P.z-Game.Floor(P.x,P.y,P.z)>45.?TEXT("Springen!"):TEXT("Landen");
    }
    if (Game.airborne) return TEXT("Salto");
    if (Game.Sailing() && Game.notice>0.) return TEXT("Vaar naar de kant");
    return TEXT("Uitstappen");
}

void AIslandPilot::UpdateWorld(double Dt)
{
    const Pose& P=Game.Player();
    const double T=Game.time;
    const bool Walking=Game.active==Foot, Flying=Game.active==Aircraft;
    SailOut(Dt);                                   // the cruise ship may be under way, with him on board (IslandVaren.cpp)
    for (int i=0;i<VehicleCount;i++) {
        const Pose& V=Game.fleet[i];
        if(Operators[i] && i<Garage && (Dt==0. || LastRide!=Game.active))
            Operators[i]->SetVisibility(Game.active==i && Cast2.bMissing,true);
        const Kind Family=Game.KindOf(Vehicle(i));
        const Model& Type=Game.Ride(Vehicle(i));
        const bool Aloft=Family==Kind::Plane || Family==Kind::Heli;
        double Nose=V.pitch, Wings=V.bank;
        if(Aloft && Game.active==i && (Nose!=0. || Wings!=0.)) {
            // The lower it flies, the more level: nose, tail and wing tips stay out of the runway, and nothing snaps
            // straight when it touches down. .13 is how high Game::Move keeps it until then.
            const Model& Craft=Game.Ride(Vehicle(i));
            double Below=Game.Floor(V.x,V.y,V.z);
            if(Below>V.z+.5) Below=Terrain(V.x,V.y);      // a bridge overhead
            const double High=FMath::Max(0.,V.z-FMath::Max(0.,Below)-.13);
            const double Nod=FMath::Asin(FMath::Min(1.,High/FMath::Max(10.,Craft.length*.6)));
            const double Dip=FMath::Asin(FMath::Min(1.,High/FMath::Max(10.,Craft.width*.5)));
            Nose=FMath::Clamp(Nose,-Nod,Nod);
            if(Game.roll<=0.) Wings=FMath::Clamp(Wings,-Dip,Dip);
            if(!Type.wagen && Game.wagens.loop>=0.) Nose+=Game.wagens.loop;       // a looping; the others turn it themselves (IslandWagensShow.cpp)
        }
        double Lift=0.;
        if(Family==Kind::Car) {
            const bool Mine=i==Game.active;
            const bool Air=Mine && Game.airborne;
            double DeckNod[2]={0.,0.}, Deck[6]={0.,0.,0.,0.,0.,0.};
            double Desired=0.;
            const Undercart& Under=UndercartOf(Type);
            if(!Mine) Desired=RoadDeck.Rise(V.x,V.y,V.z);
            else {
                // Both axles share the transition onto a ramp. The centre point is still on the flat while the front wheels
                // climb. The asphalt is drawn a little above that ground, and not everywhere as much: every wheel stands on it.
                const Chassis& Now=Game.motion.chassis;
                const double C=FMath::Cos(V.yaw), S=FMath::Sin(V.yaw);
                int Feet=0; double Sum=0., Level=0.;
                for(int k=0;k<Under.wheels;k++) if(Now.live && Now.held[k]) {
                    Deck[k]=RoadDeck.Rise(V.x+Under.a[k]*C-Under.b[k]*S,V.y+Under.a[k]*S+Under.b[k]*C,Now.ground[k]);
                    if(k<4) { ++Feet; Sum+=Deck[k]; Level+=Now.ground[k]*.25; }
                }
                // Flying, the asphalt only counts when the wheels are nearly there.
                const double Near=Air?1.-FMath::SmoothStep(.3,1.6,V.z-Level):1.;
                if(Feet==4) {
                    Desired=Sum*.25*Near;
                    DeckNod[0]=FMath::Atan((Deck[0]+Deck[1]-Deck[2]-Deck[3])*.25/Under.front)*Near;
                    DeckNod[1]=-FMath::Atan((Deck[1]+Deck[3]-Deck[0]-Deck[2])*.25/Under.half)*Near;
                } else if(!Air) Desired=RoadDeck.Rise(V.x,V.y,V.z);
                for(double& D:Deck) D*=Near;
            }
            const double Blend=Mine && Dt>0. && LastRide==Game.active?1.-FMath::Exp(-Dt*32.):1.;
            TyreLift[i]+=(Desired-TyreLift[i])*Blend;
            if(Mine) {
                for(int k=0;k<2;k++) DeckTilt[k]+=(DeckNod[k]-DeckTilt[k])*Blend;
                Nose+=DeckTilt[0]; Wings+=DeckTilt[1];
                // The body eases over the edge of the asphalt, and each wheel stands on it at once.
                for(int k=0;k<Under.wheels;k++) DeckLeft[k]=Game.motion.chassis.held[k]?Deck[k]-TyreLift[i]-Under.a[k]*FMath::Tan(DeckTilt[0])+Under.b[k]*FMath::Tan(DeckTilt[1]):0.;
            }
            Lift=TyreLift[i]-WheelOrigin(Type);
        }
        const FRotator Rotation(FMath::RadiansToDegrees(Nose),FMath::RadiansToDegrees(V.yaw),FMath::RadiansToDegrees(Wings));
        // Planes and helicopters turn about their middle. A car or a boat tilts about the spot it stands on, or its wheels
        // would sink into the slope. Only a somersault goes about its middle.
        const double Over=Family==Kind::Car && i==Game.active && Game.flip?FMath::Clamp(Game.flipClock/.84,0.,1.):0.;
        const double Axle=Family==Kind::Car?82.*FMath::SmoothStep(0.,.2,Over)*FMath::SmoothStep(0.,.2,1.-Over):82.*FMath::SmoothStep(.47,1.25,FMath::Abs(Wrap(V.bank)));
        const FVector Middle(0.,0.,i==Foot?0.:Aloft?144.:Axle);
        const FRotator Slope(Aloft?0.:Rotation.Pitch,Rotation.Yaw,0.);
        const FVector Correction=Slope.RotateVector(Middle)-Rotation.RotateVector(Middle);
        FVector Stands=WorldPoint(V)+Correction+FVector(0,0,Lift*100.);
        FRotator Turned=Rotation;
        if(i==Game.active && MateTest>0 && RigOf(i)) {
            FTransform Ride1(Turned,Stands); FSeatTold Told; Told.Place=MateTest; Told.Speed=FVector(FMath::Cos(V.yaw),FMath::Sin(V.yaw),0.)*V.speed+FVector(0.,0.,V.vz);
            Told.Steer=Game.motion.steering; Told.Gas=Chase.given.go; Told.Revs=Game.motion.revs; Told.bAloft=Game.airborne; Told.bSiren=Game.siren;
            SeatAboard(*RigOf(i),Game.model[i],Family,Ride1,Told,Dt); Stands=Ride1.GetLocation(); Turned=Ride1.Rotator();
        } else if(i==Game.active && !OwnSeat.rides) SeatStep(Dt,Middle.Z*.01,Stands,Turned);          // from his own seat it is drawn a little calmer (IslandSeat.h)
        if(i==Game.active) KartTips(Karts::Self,Stands,Turned);                                       // round like a top over a peel, or up on three balloons
        Rides[i]->SetRelativeLocationAndRotation(Stands,Turned);
    }
    const auto& M=Game.motion;
    for (int i=0;i<4;i++) {
        const auto Car=i==0?Trail:i==1?Striker:i==2?Rally:Rio;
        const bool Active=Game.active==Car;
        // A wheel turns as fast as its own size asks for: the bodies of the fast cars bring their own wheels.
        const Fitting* Place=i>0?FittingOf(Game.Ride(Car).body):nullptr;
        const double Front=Place && Place->Rolls()?Place->round[0]:i==3?.312:i?.393:.511, Rear=Place && Place->Rolls()?Place->round[1]:Front;
        TurnWheels(StoryWheel[i],Wheels[i],4,Car,Front,Rear,Dt);
        SettleBody(Bodies[i],RestOffsets[i],Active?&M:nullptr,Dt);
        const bool Brake=Active && M.braking>.34;
        if(BrakeLit[i]!=Brake) {
            BrakeLit[i]=Brake;
            for(auto* Light:Lamps[i]) if(Light) {
                if(i==3) Light->SetVectorParameterValue(TEXT("Tint"),Brake?FLinearColor(3.2f,.032f,.012f):FLinearColor(.24f,.003f,.003f));
                else Light->SetScalarParameterValue(TEXT("EmissivePower"),Brake?6.f:0.f);
            }
        }
    }
    TrackTyres(Dt);
    if(bWalking!=Walking || Dt==0.) {
        bWalking=Walking;
        if(!Hero && !Cast2.bDressed) Walker->SetVisibility(Walking,true);
    }
    // Nobody to see while he sits in the nose of the rocket or in the capsule; in the space suit the astronaut stands in for him.
    const bool Gone=(Game.space.Hidden() && !Raket.Within()) || (Game.space.suit && Cast2.bMissing);
    if(!Hero && !Cast2.bDressed && Walking && Walker->IsVisible()==Gone) Walker->SetVisibility(!Gone,true);
    if(Walking) {
        // Belly down in free fall, hanging upright under the canopy.
        DivePose=Approach(DivePose,Game.skydive?1.:0.,Dt*3.);
        // On a water slide he lies back, feet first.
        SlidePose=Approach(SlidePose,Game.Sliding() && !Game.chutes[Game.riding].called?1.:0.,Dt*4.);
        Walker->SetRelativeRotation(FRotator(-FMath::RadiansToDegrees(M.squat)-74.*DivePose+62.*SlidePose,0.,FMath::RadiansToDegrees(M.lean)).Quaternion()*
                                    FRotator(0,-90,0).Quaternion());
        Walker->SetRelativeLocation(FVector(0,0,6.+90.*DivePose));
    }
    { PACE(UpdateRigs); UpdateRigs(Dt); PoseRides(Dt); }
    UpdateShine(Dt);
    { PACE(UpdateToys); FZeeView Zee(*this); UpdateToys(Dt); UpdateMaking(Dt); }
    { PACE(Pencil); PenShow->Update(Dt); }
    { PACE(Blokken); BlokShow->Update(Dt); }
    { PACE(UpdateCalls); FZeeView Zee(*this); UpdateCalls(Dt); }
    Prop->SetRelativeRotation(FRotator(0.,0.,Flying?T*1600.:24.));
    { PACE(AnimateIsland); FZeeView Zee(*this); AnimateIsland(Dt); }
    { PACE(UpdateWork); FZeeView Zee(*this); UpdateWork(Dt); }                              // after the birds: some of them come to the plough
    { PACE(AnimatePlaces); FZeeView Zee(*this); AnimatePlaces(Dt); }
    { PACE(AnimatePlek); FZeeView Zee(*this); AnimatePlek(Dt); }
    { PACE(AnimateArena); FZeeView Zee(*this); if(!Grounds) Grounds=MakeShared<FStadionShow>(*this); Grounds->Animate(Dt); }
    { PACE(AnimateRailway); FZeeView Zee(*this); AnimateRailway(Dt); }
    { PACE(AnimateSpace); FZeeView Zee(*this); AnimateSpace(Dt); }
    { PACE(AnimateSpacemen); FZeeView Zee(*this); AnimateSpacemen(Dt); }
    { PACE(AnimateTrain); FZeeView Zee(*this); AnimateTrain(Dt); }
    { PACE(AnimateRides); FZeeView Zee(*this); AnimateRides(Dt); }
    { PACE(AnimateHomes); AnimateHomes(Dt); FZeeView Zee(*this); AnimateTown(Dt); }
    { PACE(AnimateGevel); FZeeView Zee(*this); AnimateGevel(Dt); }
    { PACE(AnimateHamlets); FZeeView Zee(*this); AnimateHamlets(Dt); AnimateLagune(Dt); AnimateRegenboog(Dt); AnimateKoepel(Dt); }
    { PACE(AnimateLines); FZeeView Zee(*this); AnimateLines(Dt); }
    { PACE(AnimateBruggen); FZeeView Zee(*this); AnimateBruggen(Dt); }
    { PACE(AnimateWerf); FZeeView Zee(*this); AnimateWerf(Dt); AnimateRuimte(Dt); }
    { PACE(AnimateFolk); AnimateHelms(); AnimateFolk(Dt); }
    { PACE(Samen); SamenShow(Dt); }                                          // friends aboard are drawn as he is: at the quay, and then along with her
    { PACE(SeatDress); FZeeView Zee(*this); SeatDress(Dt); MaatShow(Dt); }
    { PACE(AnimateHero); FDekView Aan1(*this,Game.aboard); AnimateHero(Dt,Walking && !Gone && !(BlokShow->Op() && BlokShow->DichtBij<.75) && !(Game.space.trip==Spaceport::Floating && Ster.bRiding && Ster.Reach<.95)); }
    { PACE(AnimateHeld); FZeeView Zee(*this); AnimateHeld(Dt); }
    CarryTreats(Dt); AnimateLekker(Dt); AnimateKussen(Dt); AnimatePan(Dt); AnimateSlaap(Dt); AnimateStoep(Dt);
    { PACE(Spel); FZeeView Zee(*this); SpelShow(Dt); }
    { PACE(AnimatePet); FDekView Aan1(*this,Game.aboard); AnimatePet(Dt); }
    { PACE(AnimateGulls); FZeeView Zee(*this); AnimateGulls(Dt); }
    { PACE(AnimateDinos); FZeeView Zee(*this); AnimateDinos(Dt); }
    { PACE(AnimateZuid); FZeeView Zee(*this); AnimateZuid(Dt); }
    { PACE(AnimateWild); FZeeView Zee(*this); AnimateWild(Dt); DierenSpoor(Dt); DierenAppel(Dt); }
    { PACE(AnimateDieren); FZeeView Zee(*this); AnimateDieren(Dt); }
    { PACE(AnimateFriends); FZeeView Zee(*this); AnimateFriends(Dt); }
    { PACE(AnimateSealife); FZeeView Zee(*this); AnimateSealife(Dt); }
    { PACE(AnimateKerst); FZeeView Zee(*this); AnimateKerst(Dt); AnimateWonders(Dt); }
    { PACE(AnimateWreck); FZeeView Zee(*this); AnimateWreck(Dt); }
    { PACE(AnimateRiders); FZeeView Zee(*this); AnimateRiders(Dt); }
    { PACE(AnimateDorp); FZeeView Zee(*this); AnimateDorp(Dt); }
    { PACE(AnimateTocht); FZeeView Zee(*this); AnimateTocht(Dt); AnimateReis(Dt); }
    { PACE(AnimateRegie); FZeeView Zee(*this); AnimateRegie(Dt); }
    { PACE(AnimateKlein); AnimateKlein(Dt); }
    // His wake. When he leaves the water it stays where it was, until he comes down again.
    auto& Wet=Ocean;
    if(!Game.Sailing() || Game.Submerged() || P.speed<=1.) Wet.WakeGone=9.;
    else if(Game.airborne) Wet.WakeGone+=Dt;
    else {
        Wet.WakeGone=0.; Wet.WakeX=P.x; Wet.WakeY=P.y; Wet.WakeYaw=P.yaw;
        Wet.WakeSize=FMath::Clamp(P.speed/23.,.09,1.)*FMath::Clamp(Game.Ride().length/7.2,.7,3.2);
    }
    Wake->SetVisibility(Wet.WakeGone<.9);
    // It closes while he is in the air, instead of being there and then not.
    const double Open=1.-FMath::Square(FMath::Min(1.,Wet.WakeGone/.9));
    if(Wet.WakeGone<.9) LayFoam(Wake,Wet.WakeX,Wet.WakeY,Wet.WakeYaw,.32+.68*Wet.WakeSize,(.25+.75*Wet.WakeSize)*FMath::Max(.02,Open));
    { FZeeView Zee(*this); WatchVuurwerk(); }
    { PACE(ChaseCamera); FDekView Aan1(*this,Game.aboard); ChaseCamera(Dt); }
    { PACE(UpdateWeather); FZeeView Zee(*this); UpdateWeather(Wiel.bSky && Wiel.Ring.pace>.01?Dt/Wiel.Ring.pace:Dt); }      // the row with the weather is open: that does not go slowly
    { PACE(UpdateSea); FZeeView Zee(*this); UpdateSea(Dt); }
    { FZeeView Zee(*this); UpdatePuddles(Dt); }
    { PACE(AnimateTale); FDekView Aan1(*this,Game.aboard); AnimateTale(Dt); }
    { PACE(UpdateAir); FZeeView Zee(*this); UpdateAir(Dt); }
    { PACE(ChatStreet); FDekView Aan1(*this,Game.aboard); ChatStreet(Dt); }
    { PACE(UpdatePerks); FZeeView Zee(*this); UpdatePerks(Dt); }
    if(!(bVaart && Game.aboard)) { PACE(UpdateSporen); UpdateSporen(Dt); }          // no prints on a deck that sails
    { PACE(OthersEffects); FZeeView Zee(*this); OthersEffects(Dt); }
    { PACE(AnimateEffects); FZeeView Zee(*this); AnimateEffects(Dt); }
    { PACE(DrawBlasts); FZeeView Zee(*this); DrawBlasts(Dt); }
    SailOn();
}

// The recorded sounds: which loops play this frame and how loud, and the one-off
// sounds for whatever just happened. Nothing here is heard while a menu is open.
void AIslandPilot::PlaySounds()
{
    Sounds.Temper();                                          // what UpdateWorld asked for; Quiet() comes after Flush (IslandHearing.cpp)
    if(InMenu() && !bFilm) { Sounds.Quiet(); if(bGarage) HearHall(); return; }      // behind the map the world goes on, without a sound
    if(bGarage) HearHall();
    WorkHum();
    const Pose& P=Game.Player();
    const Model& Type=Game.Ride();
    const auto& M=Game.motion;
    const Weather& Wx=Game.weather;
    const double Speed=FMath::Abs(P.speed);
    const Kind Family=Game.KindOf(Game.active);
    const bool Riding=Game.active!=Foot, Car=Riding && Family==Kind::Car;
    // How near a place is that has a sound of its own, wherever it lies now.
    const auto Off=[&](double X,double Y) { const gehoor::Point At=gehoor::Moved(X,Y); return FMath::Sqrt(FMath::Square(P.x-At.x)+FMath::Square(P.y-At.y)); };
    const double Stand=FMath::Max(0.,1.-Off(PitchX,PitchY)/143.);
    const double Day=Wx.Daylight(), Dry=1.-FMath::Min(1.,Wx.rain*3.);
    FRandomStream Luck(int32(Game.time*613.)+HeardBursts*7);
    using S=ESound;

    // The rocket: a deep roar that carries for kilometres. Behind the walls of mission control it is
    // duller, and the people there cheer when it lets go.
    const Spaceport& Port=Game.space;
    const bool InControl=InMissionControl();
    {
        // While the picture is outside with the launch he started, he hears it from where the picture is.
        const bool Outside=LaunchCam>=0.;
        const FVector Ear=Outside?Camera->GetComponentLocation()*.01:FVector(P.x,P.y,P.z);
        const bool Walls=InControl && !Outside;
        // It is heard on every island, but later than it is seen (IslandRaketShow.cpp).
        if(const double Near=RaketHeard(Ear)*(Walls?.6:1.); Near>.012) {
            Sounds.Hold(KlankOf(TEXT("raket_vuur"),S::rocket_roar),1.15*Near,(.90+.14*Near)*(Walls?.82:1.));
            Sounds.Hold(S::volcano_rumble,.55*FMath::Pow(Near,.85)*FMath::Min(1.,Near*4.),1.15);     // from the other side of the world a far rolling, not a blanket over the country he is in
        }
    }
    if(Port.stage!=HeardStage) {
        if(Port.stage==Spaceport::Rising && HeardStage==Spaceport::Counting && Off(RocketX,RocketY+146.)<60.) {
            Sounds.Play(S::crowd_cheer,InControl?.55:.3);
            Sounds.Play(S::applause_short,InControl?.4:.2);
        }
        HeardStage=Port.stage;
    }

    // Engines, tyres, wind, his steps and the place round him: IslandGehoor.cpp, asked by Listen().
    if(Game.siren && Riding) Sounds.Hold(S::siren_nl,.3);
    if(const double Hose=FMath::Max(Game.hose>=0?.4:0.,.46*MaatShown.Loud); Hose>.004) Sounds.Hold(S::water_hose,Hose);
    if(Game.pour>0.) Sounds.Hold(S::waterfall,.32,1.1);
    double Blaze2=0.;
    for(const auto& Fire:Game.fires) if(Fire.heat>0.)
        Blaze2=FMath::Max(Blaze2,1.-FMath::Sqrt(FMath::Square(Fire.x-P.x)+FMath::Square(Fire.y-P.y))/70.);
    Sounds.Hold(S::fire_crackle,1.6*Blaze2);

    // The weather and the place he is in.
    const double Indoors=Game.werf.aarde.Inside()?.12:Riding && Family!=Kind::Boat?.7:1.;
    Sounds.Hold(S::rain_light,.5*Indoors*FMath::Clamp(Wx.rain/.5,0.,1.)*FMath::Clamp(1.6-Wx.rain*1.4,.25,1.));
    Sounds.Hold(S::rain_heavy,.62*Indoors*FMath::Clamp((Wx.rain-.4)/.5,0.,1.));
    Sounds.Hold(S::wind_gusts,.5*FMath::Square(Wx.wind));
    const double Calm=FMath::Clamp(1.5-Speed*.06,0.,1.);
    Sounds.Hold(S::crowd_murmur,.5*Stand);
    // The racetrack: the stand, and whoever drives past.
    {
        const double Gate=FMath::Clamp(1.25-Off(TrackStartX,TrackStartY)/230.,0.,1.)*FMath::Clamp(1.5-P.z/80.,0.,1.);
        Sounds.Hold(S::crowd_stadium,Gate*(Contest.Active()?.6:.3));
        if(Field.Loud>.01) {
            const bool OnSea=Contest.Active() && Contest.Line().kind==Kind::Boat, InSky=Contest.Active() && Contest.Line().kind==Kind::Plane;
            const S Voice1=OnSea?S::boat_motor:InSky?S::plane_prop:Riding && Game.Ride().length>5.2?S::engine_super:S::engine_f1;
            Sounds.Hold(Voice1,Field.Loud,Field.Tone);
        }
    }
    SamenLoud();
    const bool Playground=Game.riding>=0 && (FCStringAnsi::Strcmp(Game.chutes[Game.riding].id,"speeltuin")==0 || FCStringAnsi::Strcmp(Game.chutes[Game.riding].id,"kabelbaan")==0 || FCStringAnsi::Strcmp(Game.chutes[Game.riding].id,"stadskabel")==0 || FCStringAnsi::Strcmp(Game.chutes[Game.riding].id,"schatkabel")==0 || FCStringAnsi::Strcmp(Game.chutes[Game.riding].id,"duinglijbaan")==0);      // a slide in a playground: air, no water, and its ladder is no lift
    if(Game.Sliding() && !Game.chutes[Game.riding].called) Sounds.Hold(Playground?S::wind_fast:S::slide_water,Playground?.4:.7,.85+.03*Speed);
    if(Game.Lifting() && !Game.chutes[Game.riding].called && !Playground) Sounds.Hold(S::lift_hum,.5);
    // Places with a sound of their own.
    const auto Close=[&](double X,double Y,double Reach) { return FMath::Clamp(1.2-Off(X,Y)/Reach,0.,1.); };
    const double Low=FMath::Clamp(1.5-P.z/80.,0.,1.);
    Sounds.Hold(S::fair_crowd,.4*Close(at::KX(-602.),at::KY(104.),150.)*Low);
    if(!gehoor::Archipelago) Sounds.Hold(S::harbour_bells,.34*FMath::Max(Close(PierX,150.,150.),Close(1300.,218.,120.))*Low);
    if(!gehoor::Archipelago) Sounds.Hold(S::jungle_ambience,.36*FMath::Max(Close(TreasureX,TreasureY,190.),Close(VolcanoX-120.,VolcanoY-120.,230.))*Dry);
    // The volcano, the waterfall, rivers and surf: IslandGehoor.cpp finds them in the land itself.
    // The church bell in the village, and the whistle of the little train when it comes by.
    // (The clock tower of the village strikes the hours itself: IslandDorpShow.cpp.)
    if(Game.time<NextToot-200.) NextToot=Game.time+5.;
    if(Wagons.Num() && Game.time>=NextToot) {
        const FVector Engine=Wagons[0]->GetRelativeLocation()*.01;
        const double Rail=Close(Engine.X,Engine.Y,150.);
        NextToot=Game.time+(Rail>0.?Luck.FRandRange(24.,45.):2.);
        if(Rail>0.) Sounds.Play(Sounds.Or(S::spoor_stoomfluit,S::train_horn),.1+.26*Rail,FMath::Clamp((Engine.Y-P.y)*FMath::Cos(ViewYaw)-(Engine.X-P.x)*FMath::Sin(ViewYaw),-60.,60.)/60.,1.45);
    }
    RailSounds(P);
    FairSounds(P);

    // Thunder follows the flash, fireworks whistle up and bang, and now and then an
    // animal says something, depending on where he is.
    auto& H=Heavens;
    if(Wx.booms!=H.Booms) {
        H.Booms=Wx.booms; H.Thunder=0.;
        const S Claps[]={S::thunder_2,S::thunder_3,S::thunder_1};
        Sounds.Play(Claps[Wx.booms%3],FMath::Clamp(1.2-H.Distance/1100.,.35,.9),Luck.FRandRange(-.5f,.5f),Luck.FRandRange(.9f,1.08f));
    }
    VuurwerkSounds();
    if(Game.time<NextAnimal-60.) NextAnimal=Game.time+5.;
    if(Game.time>=NextAnimal) {
        NextAnimal=Game.time+Luck.FRandRange(9.,22.);
        const float Side=Luck.FRandRange(-.8f,.8f), Tune=Luck.FRandRange(.92f,1.1f);
        const double Soft=(.1+.14*Calm)*Dry*(.25+.75*Day);
        if(Game.Sailing() && Speed<6. && Luck.FRand()<.3) Sounds.Play(S::whale_song,Soft*.9,Side,1.);
        else if(Game.Sailing() && Speed>8. && Luck.FRand()<.4) Sounds.Play(S::dolphin,Soft*.8,Side,Tune);
        else if(Sounds.Has(S::rooster_crow) && Game.weather.hour>5.5 && Game.weather.hour<10. && Off(FarmX,FarmY)<420.) Sounds.Play(S::rooster_crow,Soft*1.1,Side,Tune);
    }

    // Up among the stars there is no air to carry a sound: everything round him fades, the music plays on.
    if(SpaceSky>0.) Sounds.Hush(1.-SpaceSky);
    if(Wiel.Ring.pace<1. && !Wiel.bSky) Sounds.Hush(.30+.70*Wiel.Ring.pace);      // the world goes slowly behind the wheel, and softly
    CrashSounds();
    // What just happened in the game. A cue with a recording no longer needs its beep.
    if(Game.sound==Cue::None || Game.time==CueStamp) return;
    CueStamp=Game.time;
    switch(Game.sound) {
    case Cue::Horn: {
        // A siren ride answers the horn button with its siren, not with a horn.
        if(Riding && (Type.trick==Trick::Siren || Type.trick==Trick::Hose)) break;
        if(Riding && HornOf(Type)) break;
        const bool Heavy=Type.length>6.5;
        Sounds.Play(Family==Kind::Boat?(Type.length>10.?S::horn_boat:S::horn_small):Heavy?S::horn_truck:Type.length<3.9?S::horn_small:S::horn_car,
            Family==Kind::Boat && Type.length>10.?.34:.3);
        break;
    }
    case Cue::Splash: Sounds.Play(S::splash_big,.42); break;
    case Cue::Thud: if(!Car && Riding && Family!=Kind::Plane) Sounds.Play(S::landing_thud,.5); break;      // his feet and his springs: IslandGehoor.cpp
    case Cue::Star: Sounds.Play(S::chime_star,.34); Sounds.Play(S::magic_sparkle,.2); break;
    case Cue::Cheer:
        Sounds.Play(Game.toast==Toast::Rescue?S::fanfare_hero:S::chime_win,.32);
        Sounds.Play(Game.toast==Toast::Rescue?S::applause_short:S::kids_yay,.26);
        break;
    case Cue::Ring: Sounds.Play(S::pop,.3,0.,FMath::Pow(1.06,double(FMath::Min(9,Game.combo)))); Sounds.Play(S::ding,.16,0.,1.+.06*FMath::Min(9,Game.combo)); break;
    case Cue::Pad: Sounds.Play(S::boost_whoosh,.36); break;
    case Cue::Smash:
        if(Game.toast==Toast::Strike) Sounds.Play(S::pins_strike,.45);
        else Sounds.Play(Luck.FRand()<.3?S::metal_clank:S::crash_boxes,.26,Luck.FRandRange(-.3f,.3f),Luck.FRandRange(.9f,1.25f));
        break;
    case Cue::Goal: Sounds.Play(S::ball_kick,.4); Sounds.Play(S::crowd_cheer,.42); break;
    case Cue::Chute: Sounds.Play(S::parachute_open,.4); break;
    case Cue::Radio: Sounds.Play(S::radio_beep,.3); break;
    case Cue::Aboard: Sounds.Play(S::ding,.3); break;
    case Cue::Chime: Sounds.Play(S::ding,.24,0.,1.26); break;
    case Cue::Lift: Sounds.Play(S::whoosh,.2,0.,1.1); break;
    case Cue::Reset: Sounds.Play(S::landing_thud,.12,0.,1.3); break;
    default: break;
    }
}

// UpdateSound() and what his ears are told: IslandHearing.cpp.

void AIslandPilot::Capture(const FString& Name)
{
    if(bReel) return;
    SkipTimings=3;  // synchronous PNG readback
    const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(Name+TEXT(".png")));
    FScreenshotRequest::RequestScreenshot(Path,false,false);
}

// Inject inputs upstream of ReadInput so changes to the mappings are exercised too.
void AIslandPilot::CheckInput(Control& Input)
{
    APlayerController* PC=CastChecked<APlayerController>(GetController());
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    FViewport* Viewport=GetWorld()->GetGameViewport()->Viewport;
    auto Button=[&](FKey Key,bool Down) {
        PC->InputKey(FInputKeyEventArgs(Viewport,Device,Key,Down?IE_Pressed:IE_Released,
            Down?1.f:0.f,false,FPlatformTime::Cycles64()));
    };
    auto Axis=[&](FKey Key,float Value) {
        PC->InputKey(FInputKeyEventArgs(Viewport,Device,Key,Value,1.f/30.f,1,FPlatformTime::Cycles64()));
    };
    auto Expect=[&](bool Ok) {
        if (!Ok) UE_LOG(LogTemp,Error,TEXT("ISLAND_INPUT_FAIL frame %d   ride=%d   use=%d go=%.3f turn=%.3f reset=%d"),
            InputFrame,int(Game.active),int(Input.use),Input.go,Input.steer,int(Input.reset));
    };
    // Move the pointer onto something in the menu, the way a hand would.
    auto Aim=[&](EAct Act,int32 Value=0) {
        for(const FZone& Each:Zones) if(Each.Act==Act && Each.Value==Value) {
            const FVector2D Way=(Each.Area.GetCenter()-Pointer)/.8;
            Axis(EKeys::MouseX,float(Way.X)); Axis(EKeys::MouseY,float(-Way.Y));
            return;
        }
        UE_LOG(LogTemp,Error,TEXT("ISLAND_INPUT_FAIL frame %d   nothing to click for %d/%d"),InputFrame,int(Act),Value);
    };
    static Weather Kept; static double Mark=0.;
    switch(InputFrame) {
    case 3: Button(EKeys::E,true); break;
    case 4: Expect(Input.use && !bPad); Button(EKeys::E,false); break;
    case 5: Expect(Game.active==Rally); Button(EKeys::W,true); break;
    case 6: Expect(Input.go==1.); Button(EKeys::W,false); break;
    case 8: Button(EKeys::R,true); break;
    case 9: Expect(Input.reset); Button(EKeys::R,false); break;
    case 10: Button(EKeys::Gamepad_FaceButton_Top,true); break;
    case 11: Expect(Input.use && bPad); Button(EKeys::Gamepad_FaceButton_Top,false); break;
    case 12: Expect(Game.active==Foot); Axis(EKeys::Gamepad_LeftY,1.f); break;
    case 13: Expect(Input.go>.7); Axis(EKeys::Gamepad_LeftY,0.f); break;
    case 14: Button(EKeys::Gamepad_FaceButton_Top,true); break;
    case 15: Button(EKeys::Gamepad_FaceButton_Top,false); break;
    case 16: Expect(Game.active==Rally); Axis(EKeys::Gamepad_RightTriggerAxis,1.f); Axis(EKeys::Gamepad_LeftX,.9f); break;
    case 17: Expect(Input.go>.8 && Input.steer>.5); Axis(EKeys::Gamepad_RightTriggerAxis,0.f); Axis(EKeys::Gamepad_LeftX,0.f); break;
    case 18: Button(EKeys::Gamepad_FaceButton_Left,true); break;
    case 19: Expect(!Input.reset && Game.active==Rally); Button(EKeys::Gamepad_FaceButton_Left,false); break;       // his hands: nothing goes back to where it was by one press
    case 20: Button(EKeys::Gamepad_Special_Right,true); break;
    case 21: Expect(bHelp); Button(EKeys::Gamepad_Special_Right,false); break;
    case 23: Capture(TEXT("00-controls")); break;
    case 25: Button(EKeys::Gamepad_FaceButton_Bottom,true); break;
    case 26: Expect(!bHelp); Button(EKeys::Gamepad_FaceButton_Bottom,false); break;
    case 27: Button(EKeys::E,true); break;
    case 28: Button(EKeys::E,false); break;
    case 30: Button(EKeys::R,true); break;
    case 31: Button(EKeys::R,false); break;
    case 32: Expect(Game.active==Foot); Button(bank::Touch(),true); break;
    case 33: Expect(Wiel.Ring.open && !bMap && bPad); Button(bank::Touch(),false); break;       // the wheel; the map is one of its pictures (all eight: IslandHandTest.cpp)
    case 34: WielShut(); OpenMap(); break;
    case 36: Button(EKeys::Gamepad_DPad_Right,true); break;
    case 37: Expect(bMap && Globe.Pick>=0); Button(EKeys::Gamepad_DPad_Right,false); PickPlace(3,true); break;       // the airfield
    case 39: Button(EKeys::Gamepad_FaceButton_Bottom,true); break;
    case 40: Expect(!bMap && Game.Nearby()==Aircraft); Button(EKeys::Gamepad_FaceButton_Bottom,false); break;
    case 41: Button(EKeys::Gamepad_RightShoulder,true); break;
    case 42: Expect(Input.boost); Button(EKeys::Gamepad_RightShoulder,false); break;
    case 43: Button(EKeys::M,true); break;
    case 44: Expect(!bPad && bMap); Button(EKeys::M,false); break;
    case 45: Button(EKeys::A,true); break;
    case 46: Expect(Globe.Pick>=0); Button(EKeys::A,false); PickPlace(2,true); break;       // the big jump
    case 48: Button(EKeys::Enter,true); break;
    case 49: Expect(!bMap && Game.Nearby()==Rally); Button(EKeys::Enter,false); break;
    case 51: Button(EKeys::LeftShift,true); break;
    case 52: Expect(Input.boost); Button(EKeys::LeftShift,false); break;
    case 53: Button(EKeys::Gamepad_FaceButton_Right,true); break;
    case 54: Expect(Input.up<-.9 && bPad); Button(EKeys::Gamepad_FaceButton_Right,false); break;
    case 55: Button(EKeys::C,true); break;
    case 56: Expect(Input.up<-.9 && !bPad); Button(EKeys::C,false); break;
    case 59:
        if(!bReel) {
            Game.records[Jump]=173.;
            Button(EKeys::Escape,true);
        }
        break;
    case 60: Expect(bHelp && !bPad); Button(EKeys::Escape,false); break;
    case 61: PapaOpen(true); break;                       // beginning again is behind the gear, and has to be held
    case 62: Capture(TEXT("00-foot")); Button(EKeys::R,true); break;
    case 66: Expect(RestartProgress>0. && bPapa && !bHelp); Button(EKeys::R,false); break;
    case 68:
        Expect(RestartProgress==0. && Game.records[Jump]==173. && bPapa);
        bPad=true; Focus={EAct::PapaDoe,3}; Button(EKeys::Gamepad_FaceButton_Bottom,true);
        break;
    case 90: Expect(bPad && bPapa && RestartProgress>.45); Capture(TEXT("00-hold")); break;
    case 111:
        Expect(!bPapa && !bHelp && Game.records[Jump]==0. && Game.active==Foot && RestartProgress==0.);
        Button(EKeys::Gamepad_FaceButton_Bottom,false);
        break;

    // The mouse on foot: look, walk where he looks, jump.
    case 113: Kept=Game.weather; Mark=ViewYaw; Axis(EKeys::MouseX,300.f); break;
    case 114: Expect(FMath::Abs(Wrap(ViewYaw-Mark)-.66)<.03 && !bPad); break;
    case 116: Button(EKeys::LeftMouseButton,true); break;
    case 117: Expect(Input.go==1.); break;
    case 126: Expect(Game.Player().speed>1. && FMath::Abs(Wrap(Game.Player().yaw-ViewYaw))<.1); Button(EKeys::LeftMouseButton,false); break;
    case 127: Expect(Input.go==0.); Button(EKeys::RightMouseButton,true); break;
    case 128: Expect(Input.jump && Input.brake==0.); Button(EKeys::RightMouseButton,false); break;
    // And in a car on the runway: it turns until it goes where he points.
    case 150:
        Game.fleet[Rally]={at::VX(-110.),JumpY,Ground,PI}; Game.fleet[Foot]={at::VX(-110.),JumpY-3.,Ground,PI};
        Button(EKeys::F,true);
        break;
    case 151: Expect(Input.use); Button(EKeys::F,false); break;
    case 154: Expect(Game.active==Rally); Button(EKeys::LeftMouseButton,true); break;
    case 155: Expect(Input.go==1. && FMath::Abs(Input.steer)<.1); Axis(EKeys::MouseX,-364.f); break;
    case 156: Expect(Input.steer<-.9); break;
    case 225:
        Expect(FMath::Abs(Wrap(Game.Player().yaw-PI+.8))<.15 && FMath::Abs(Wrap(Game.Player().yaw-ViewYaw))<.12 && Game.Player().speed>15.);
        Capture(TEXT("00-muis-rijden"));
        Button(EKeys::LeftMouseButton,false); Button(EKeys::RightMouseButton,true);
        break;
    case 226: Expect(Input.go==0. && Input.brake==1.); break;
    case 236: Button(EKeys::RightMouseButton,false); Button(EKeys::MouseScrollDown,true); Button(EKeys::MouseScrollDown,false); break;
    case 237: Expect(Input.brake==0. && Zoom>1.1); break;
    // The menus with the pointer: pause, the map and the garage.
    case 240: Button(EKeys::Escape,true); break;
    case 241: Expect(bHelp); Button(EKeys::Escape,false); break;
    case 242: PapaOpen(true); break;                      // music and how fast he looks round: behind the gear
    case 244: Aim(EAct::PapaRij,1*16+1); break;
    case 245: Button(EKeys::LeftMouseButton,true); break;
    case 246: Expect(Voice.Volume==1 && bPapa); Button(EKeys::LeftMouseButton,false); Voice.Volume=2; break;
    case 247: Aim(EAct::PapaRij,2*16+2); break;
    case 248: Button(EKeys::LeftMouseButton,true); break;
    case 249: Expect(MousePace==2); Button(EKeys::LeftMouseButton,false); MousePace=1; break;
    case 250: Capture(TEXT("00-muis-papa")); Button(EKeys::Escape,true); break;
    case 251: Expect(!bPapa && !bHelp); Button(EKeys::Escape,false); break;
    case 252: Button(EKeys::M,true); break;
    case 253: Expect(bMap && !bHelp); Button(EKeys::M,false); Globe.Aim=Globe.Middle=FVector2D(Globe.Places[4].X,Globe.Places[4].Y); Globe.Zoom=Globe.ZoomAim=8.; break;      // near enough for the places to have stepped out of their bunch
    case 257: Aim(EAct::MapPick,4); break;
    case 258: Button(EKeys::LeftMouseButton,true); break;
    case 259: Button(EKeys::LeftMouseButton,false); break;
    case 260: Expect(bMap && Globe.Pick==4); Mark=Globe.ZoomAim; Button(EKeys::MouseScrollUp,true); Button(EKeys::MouseScrollUp,false); break;
    case 261: Expect(Globe.ZoomAim>Mark); break;
    case 264: Capture(TEXT("00-muis-kaart")); Aim(EAct::MapGo); break;
    case 265: Button(EKeys::LeftMouseButton,true); break;
    case 266: Expect(!bMap && Game.active==Foot && Game.Nearby()==Launch && Input.go==0.); break;
    case 267: Expect(Input.go==0.); Button(EKeys::LeftMouseButton,false); break;
    case 270: Button(EKeys::G,true); break;
    case 271: Expect(bGarage); Button(EKeys::G,false); break;
    case 274: Aim(EAct::Family,int(Kind::Boat)); break;
    case 275: Button(EKeys::LeftMouseButton,true); break;
    case 276: Expect(bGarage && ModelAt(Shelf[ShelfIndex]).kind==Kind::Boat); Button(EKeys::LeftMouseButton,false); break;
    case 280: Aim(EAct::Paint,2); break;
    case 281: Button(EKeys::LeftMouseButton,true); break;
    case 282: Expect(ShelfPaint==2); Button(EKeys::LeftMouseButton,false); break;
    case 288: Aim(EAct::Go); break;
    case 290: Capture(TEXT("00-muis-garage")); Button(EKeys::LeftMouseButton,true); break;
    case 291: Expect(!bGarage && Game.active==Garage && Game.paint[Garage]==PaintAt(2)); Button(EKeys::LeftMouseButton,false); break;
    // In the pause: I for the snow, O for the story. Both go straight back to the game, and both go back again.
    case 292: Mark=Game.kerst.rung; Button(EKeys::Escape,true); break;
    case 293: Expect(bHelp); Button(EKeys::Escape,false); Button(EKeys::I,true); break;
    case 294: Expect(!bHelp && Game.kerst.rung==int(Mark)+1); Button(EKeys::I,false); Button(EKeys::Escape,true); break;
    case 295: Expect(bHelp && !Saga.resting); Button(EKeys::Escape,false); Button(EKeys::O,true); break;
    case 296: Expect(!bHelp && Saga.resting); Button(EKeys::O,false); Saga.Rest(false,Game); Game.kerst.Pull(Game); Button(EKeys::Escape,true); break;
    case 297: Expect(bHelp); Button(EKeys::Escape,false); break;
    case 300: Button(EKeys::T,true); break;
    case 301: Expect(!bHelp && Input.weather); Button(EKeys::T,false); break;
    case 306: Button(EKeys::Tab,true); break;
    case 307: Expect(Wiel.Ring.open && !bPad); Button(EKeys::Tab,false); break;
    case 309: Button(EKeys::RightMouseButton,true); break;
    case 310: Expect(!Wiel.Ring.open && !bMap && Wiel.Ring.chosen<0); Button(EKeys::RightMouseButton,false); break;
    // The dressing room: another face, and out again.
    case 311: Button(EKeys::V,true); break;
    case 312: Expect(bDress); Button(EKeys::V,false); break;
    case 313: Button(EKeys::D,true); break;
    case 314: Expect(Saga.look.head==1); Button(EKeys::D,false); break;
    case 315: Button(EKeys::Escape,true); break;
    case 316: Expect(!bDress && !bHelp); Button(EKeys::Escape,false); Saga.look=Look(); break;
    // A plane: the button takes it off by itself, then it climbs, turns and sinks where he points.
    case 320:
        Game.Restart(); Game.weather=Kept; Zoom=1.; TripIndex=0;
        Game.fleet[Aircraft]={at::VX(-60.),JumpY,Ground,PI}; Game.fleet[Foot]={at::VX(-60.),JumpY-6.,Ground,PI};
        Button(EKeys::Enter,true);
        break;
    case 321: Expect(Input.use); Button(EKeys::Enter,false); break;
    case 324: Expect(Game.active==Aircraft); Button(EKeys::LeftMouseButton,true); break;
    // Meanwhile into his own seat with Q, and back out of it.
    case 340: Expect(OwnSeat.in==0.); Button(EKeys::Q,true); break;
    case 341: Expect(OwnSeat.Wants(Game)); Button(EKeys::Q,false); break;
    case 374: Expect(OwnSeat.in>=1. && Game.active==Aircraft); Capture(TEXT("00-van-binnen")); break;
    case 378: Button(EKeys::Q,true); break;
    case 379: Expect(!OwnSeat.Wants(Game)); Button(EKeys::Q,false); break;
    case 416: Expect(OwnSeat.in<=0.); break;
    case 440: Expect(Game.airborne && Game.Player().vz>-1.); Mark=Game.Player().z; Axis(EKeys::MouseX,-364.f); Axis(EKeys::MouseY,200.f); break;
    case 441: Expect(Input.up>.5 && Input.steer<-.9); break;
    case 520: Capture(TEXT("00-muis-vliegen")); break;
    case 530: Expect(Game.Player().z>Mark+25. && FMath::Abs(Wrap(Game.Player().yaw-ViewYaw))<.15); Axis(EKeys::MouseY,-500.f); break;
    case 531: Expect(Input.up<-.7 && Input.up>-.8); break;
    case 560: Expect(Game.active==Aircraft && Game.Player().vz>-20.); Button(EKeys::LeftMouseButton,false); break;
    // Check mute, guidance and the old save default using real input dispatch.
    case 561: Button(EKeys::Escape,true); break;
    case 562: Expect(bHelp && Voice.Mode()==1); Button(EKeys::Escape,false); PapaOpen(true); break;
    case 563: Aim(EAct::PapaRij,0); break;
    case 564: Button(EKeys::LeftMouseButton,true); break;
    case 565:
        Expect(bPapa && Voice.Mode()==0 && Voice.Volume==2);
        Expect(!Voice.Say(TEXT("q_welkom_0"),0.,30.) && !Voice.Repeat());
        Button(EKeys::LeftMouseButton,false);
        break;
    case 566: Button(EKeys::J,true); break;
    case 567: Expect(bPapa && Voice.Mode()==1); Button(EKeys::J,false); break;
    case 568: bPad=true; Focus={EAct::PapaRij,2}; Button(EKeys::Gamepad_FaceButton_Bottom,true); break;
    case 569:
        Expect(bPapa && bPad && Voice.Mode()==2 && !Input.boost); Voice.SetMode(1);
        Button(EKeys::Gamepad_FaceButton_Bottom,false);
        Capture(TEXT("00-voice-pad"));
        break;
    case 570: Focus={EAct::PapaDoe,2}; Button(EKeys::Gamepad_FaceButton_Bottom,true); break;
    case 571: Expect(!bPapa && !bHelp && Voice.Talking()); Button(EKeys::Gamepad_FaceButton_Bottom,false); break;
    case 573: Game.Restart(); Game.weather=Kept; bMoused=false; Walked=0.; break;
    default: if(InputFrame>=576 && InputFrame<InputTestLength()-1) CheckMaking(InputFrame-576,Input,Button,Axis,Expect,[&](int32 Value) { Aim(EAct::Build,Value); }); break;
    }
    if(InputFrame==InputTestLength()-1) {
        Expect(Game.active==Foot);
        bPad=bHelp=bBrowse=bMap=bDress=bPapa=false; WielShut();
        Game.Restart();
        GarageShown=-1;
        Game.Recover();
        ViewYaw=0.;
        Input={};
        UE_LOG(LogTemp,Display,TEXT("ISLAND_INPUT_CHECKED"));
    }
    InputFrame++;
}

// Opt-in input replay for a packaged smoke test. No test hooks are active in normal play.
void AIslandPilot::TestDrive(Control& Input)
{
    Input={};
    const double Frame=bReel?1./60.:TestStep;
    TestClock+=Frame; TestTimer+=Frame;
    const bool First=TestTimer<Frame*1.5;
    if(bSkies) { TestSkies(Input,First,Frame); return; }
    auto Next=[&](const TCHAR* Name) {
        UE_LOG(LogTemp,Display,TEXT("ISLAND_STEP %d %s / %.1fm, %.1fm, %.1fm"),TestStage,Name,
            Game.Player().x,Game.Player().y,Game.Player().z);
        Capture(Name);
        TestTimer=0.; TestStage++;
    };
    // A place in the towns, by its name (IslandCityPlaces.inl); and in the air beside such a place, turned towards it.
    const auto Spot=[](const wijk::Stek& K) { return Pose{K.x,K.y,K.z,K.yaw}; };
    const auto Above=[](const wijk::Stek& K,double Dx,double Dy,double High) { return Pose{K.x+Dx,K.y+Dy,K.z+High,FMath::Atan2(-Dy,-Dx)}; };
    // Independent viewpoints cover the open world outside the assisted introductory route.
    auto Visit=[&](Vehicle Ride,Pose Start,const TCHAR* Name,double Seconds=1.3) {
        if (First) {
            Game.active=Ride;
            Game.Recover();
            Game.fleet[Ride]=Start;
            Game.airborne=Ride==Aircraft;
        }
        Input.go=Ride==Aircraft?0.:Game.KindOf(Ride)==Kind::Boat?1.:.65;
        if (TestTimer>Seconds) {
            if (Game.active!=Ride || Distance(Start,Game.Player())<5. || Game.splash>0.)
                UE_LOG(LogTemp,Error,TEXT("ISLAND_REGION_FAIL %s"),Name);
            Next(Name);
        }
    };
    // Towing home it steers blind too: a ship that crosses just then may bump him out of his lane (4 of 80 moments, before and after
    // round five). Then it starts the tow again, three times at most, as with the trips.
    const auto TowAgain=[&] {
        if(++TripTries>=3) { UE_LOG(LogTemp,Error,TEXT("ISLAND_TOW_FAIL at %.1f, %.1f"),Game.Player().x,Game.Player().y); TripTries=-1000; return; }
        UE_LOG(LogTemp,Display,TEXT("ISLAND_ACTIVITY_AGAIN tow home at %.1f, %.1f speed %.1f towing %d"),Game.Player().x,Game.Player().y,Game.Player().speed,int(Game.towing));
        TestStage=AfterTrips; TestTimer=0.; Input={};
    };
    if (TestStage>=27 && TestStage<27+TripCount) {
        const int Destination=TestStage-27;
        if(First) {
            bBrowse=true;
            TripIndex=Destination;
            PreviewTrip();
        }
        if(TestTimer>.63 && bBrowse) {
            bBrowse=false;
            Game.Travel(Destination);
            if(Game.Nearby()!=Trip(Destination).ride || Game.Obstructed(Game.Player().x,Game.Player().y,Game.Player().z,.4))
                UE_LOG(LogTemp,Error,TEXT("ISLAND_TRAVEL_FAIL %d"),Destination);
            Input.use=true;
            return;
        }
        if(TestTimer>.56 && TestTimer<.59 && bBrowse) {
            Capture(FString::Printf(TEXT("Trip%02d"),Destination));
            return;
        }
    }
    if (TestClock>1100.) {
        UE_LOG(LogTemp,Error,TEXT("ISLAND_ROUTE_TIMEOUT at %d"),TestStage);
        FPlatformMisc::RequestExitWithStatus(false,2); return;
    }
    if(TestStage>=27 && TestStage<27+TripCount) {
        if(bBrowse) return;
        const int Destination=TestStage-27;
        Input.go=1.;
        Input.boost=true;
        const bool JumpTrip=Destination==4 || Destination==8 || Destination==0;
        const bool Timed=Destination==2 || Destination==3 || Destination==6 || Destination==7;
        if(JumpTrip && Game.airTime>.24 && Game.flips==0 && !Game.flip) Input.jump=true;
        if(Destination==21 && TestTimer>3.) Input.go=0.;      // the basin under the waterfall is a hundred and sixty metres long: at full speed to the end of it he runs up the beach
        if(Destination==1 && Game.airTime>4. && Game.airTime<4.05) Input.horn=true;
        // The dash through the city goes among other cars. It keeps halfway between the lanes, as anybody would, and steers back after a bump:
        // measured in 140 starts that gets there at once in 98 of 100. Straight on, half a metre from the queue at the lights, it left the course.
        if(Destination==3 && Game.active!=Foot) { const Pose& P=Game.Player(); Input.steer=FMath::Clamp(3.*FMath::FindDeltaAngleRadians(P.yaw,FMath::Atan2(-88.7-P.y,40.)),-1.,1.); }
        if(Destination==4 && Game.airTime>.54 && Game.airTime<.58) Capture(TEXT("27-cityflip"));
        if(Destination==3 && Game.Player().x>1200. && Game.Player().x<1202.3) Capture(TEXT("28-dash"));
        if(Destination==2 && Game.Player().y>415. && Game.Player().y<416.4) Capture(TEXT("29-bay"));
        if(Destination==1 && Game.airTime>4.47 && Game.airTime<4.51) Capture(TEXT("30-barrel"));
        if((JumpTrip||Timed) && Game.show<=0. && TestTimer<33.) return;
        if(!Timed && !JumpTrip && TestTimer<5.5) return;
        if((Timed && (Game.show<=0. || Game.result==Jump)) || (JumpTrip && (Game.show<=0. || Game.result!=Jump || Game.flips==0)) ||
            Game.active!=Trip(Destination).ride || Distance(Game.Player(),Trip(Destination).start)<30.) {
            // It drives blind at full throttle, and now and then another car or boat crosses just then (one time in fifteen).
            if(++TripTries<3) {
                UE_LOG(LogTemp,Display,TEXT("ISLAND_ACTIVITY_AGAIN %d at %.1f, %.1f score %.2f"),Destination,Game.Player().x,Game.Player().y,Game.score);
                Game.Travel(Destination); Input={}; Input.use=true; TestTimer=.64;
                return;
            }
            UE_LOG(LogTemp,Error,TEXT("ISLAND_ACTIVITY_FAIL %d at %.1f, %.1f score %.2f"),Destination,Game.Player().x,Game.Player().y,Game.score);
        }
        TripTries=0;
        const FString Name=FString::Printf(TEXT("Run%02d"),Destination);
        Next(*Name);
        return;
    }
    switch(TestStage) {
    case 0:
        if (TestTimer>1.5) Next(TEXT("01-start")); break;
    case 1:
        if(TestTimer<.65) { Input.go=.87; Input.steer=.35; }
        if(TestTimer>.84 && Game.active==Foot) Input.use=true;
        if(TestTimer>1.49) Next(TEXT("02-sport"));
        break;
    case 2:
        Input.go=1.;
        if(Game.Player().x>at::VX(-530.) && Game.Player().x<at::VX(-528.95)) Capture(TEXT("02-drive"));
        if (Game.didJump && Game.airTime>.53) Next(TEXT("03-jump")); break;
    case 3:
        Input.go=1.;
        if (Game.Player().speed==0.) { Input.go=0.; Next(TEXT("04-airfield")); } break;
    case 4:
        if (TestTimer>.6) { Input.use=true; Next(TEXT("05-walk")); } break;
    case 5:
        Input.go=1.;
        if (Game.Nearby()==Aircraft && TestTimer>.8) { Input.use=true; Input.go=0.; Next(TEXT("06-plane")); } break;
    case 6:
        Input.go=1.;
        if (Game.Player().x>at::VX(65.)) Next(TEXT("07-view")); break;
    case 7:
        Input.go=1.;
        if (Game.touchedDown) { Input.go=0.; Next(TEXT("08-strip")); } break;
    case 8:
        if (TestTimer>.5 && Game.Player().speed<.5) { Input.use=true; Next(TEXT("09-stadium")); } break;
    case 9:
        if(Distance(Game.fleet[Foot],Game::Home(Striker))>90. && Game.active==Foot) Game.fleet[Foot]={at::SX(640.),at::SY(0.),Surface(at::SX(640.),at::SY(0.)),0.};      // the stadium lies on an island of its own, with a slope before its square
        Input.go=1.;
        if (Game.Nearby()==Striker) { Input.use=true; Input.go=0.; Next(TEXT("10-car")); } break;
    case 10:
        Input.go=1.;
        if (Game.Player().x>at::SX(659.)) Next(TEXT("11-gate")); break;
    case 11:
        Input.go=1.;
        if (Game.Player().x>PitchX-10.) { Input.go=0.; Next(TEXT("12-pitch")); } break;
    case 12:
        if (TestTimer>.86) Next(TEXT("13-field")); break;
    case 13:
        if (TestTimer>.75) { Input.use=true; TestTimer=0.; TestStage++; } break;
    case 14:
        // The pier check is a separate scenario, with a known starting point.
        Game.fleet[Foot]={PierX,172.}; Input.use=true;
        Next(TEXT("14-boat")); break;
    case 15:
        Input.go=1.;
        if (Game.Sailing() && Game.Player().y>285.) Next(TEXT("15-arch")); break;
    case 16: Visit(Rally,{1090.,-87.,Crossing(1090.)},TEXT("16-crossing")); break;
    case 17: Visit(Rally,Spot(wijk::Place("rijden/nieuw")),TEXT("17-city")); break;
    case 18: Visit(Aircraft,Above(wijk::Place("nieuw/hart"),-900.,520.,240.),TEXT("18-skyline")); break;
    case 19: {
        double Turn=0.; const Waypoint At=RoadAt(RoadOf("pas"),RoadLength(RoadOf("pas"))*.5,&Turn);
        Visit(Trail,{At.x,At.y,At.z,Turn},
              TEXT("19-pass")); break;
    }
    case 20: Visit(Aircraft,{-1830.,-794.,264.,-1.92},TEXT("20-lake")); break;
    case 21: Visit(WestLakeBoat,Game::Home(WestLakeBoat),TEXT("21-boat"),2.8); break;
    case 22: Visit(EastLakeBoat,Game::Home(EastLakeBoat),TEXT("22-water"),2.8); break;
    case 23: Visit(Rally,Spot(wijk::Place("rijden/oud")),TEXT("23-west")); break;
    case 24: Visit(Aircraft,Above(wijk::Place("oud/kerk"),560.,-620.,170.),TEXT("24-oldtown")); break;
    case 25: Visit(Aircraft,{1590.,1775.,254.,-1.13},TEXT("25-marina")); break;
    case 26: Visit(Aircraft,{-1540.,-1294.,374.,-.13},TEXT("26-mountains")); break;
    case AfterTrips:
        if(First) {Game.Travel(2); Input.use=true;}
        Input.go=1.; Input.boost=true;
        if(Game.CanTow() && Game.Player().y>820.) { Input.horn=true; Next(TEXT("31-hook")); }
        else if(TestTimer>25. && ++TripTries<3) { UE_LOG(LogTemp,Display,TEXT("ISLAND_ACTIVITY_AGAIN tow")); TestTimer=0.; }
        break;
    case AfterTrips+1:
        Input.go=1.;
        if(Game.towing && Game.Player().y<565.) {
            ViewYaw=PI*.5; ViewPitch=-.48; CameraWait=1.75;
            Next(TEXT("32-return"));
        }
        else if(TestTimer>45.) TowAgain();
        break;
    case AfterTrips+2:
        Input.go=1.;
        if(TestTimer>.75 && TestTimer<.784) Capture(TEXT("32-cable"));
        if(Game.delivered>0.) {
            Input.go=0.;
            if(!Game.CanExit()) UE_LOG(LogTemp,Error,TEXT("ISLAND_PIER_FAIL"));
            TripTries=0;
            Next(TEXT("33-rescue"));
        }
        else if(TestTimer>45.) TowAgain();
        break;
    case AfterTrips+3:
        if(First) {
            Game.Travel(10);
            // Eighteen metres behind the parked sedan and a step to the side of the street: the walk ends beside it.
            const Pose Car=Game::Home(Rio);
            const double At[]={Car.x-FMath::Cos(Car.yaw)*18.+FMath::Sin(Car.yaw)*2.,Car.y-FMath::Sin(Car.yaw)*18.-FMath::Cos(Car.yaw)*2.};
            Game.fleet[Foot]={At[0],At[1],Terrain(At[0],At[1]),Car.yaw};
            ViewYaw=Car.yaw;
            UpdateWorld(0.);
        }
        Input.go=.43; Input.viewYaw=Game::Home(Rio).yaw;          // along the street: without it he always goes east, and since the new land that is no longer where the car stands
        if(TestTimer>1.37) {
            if(Game.Player().speed<1. || Game.Player().speed>2.) UE_LOG(LogTemp,Error,TEXT("ISLAND_WALK_FAIL"));
            Next(TEXT("34-walk"));
        }
        break;
    case AfterTrips+4:
        Input.go=1.; Input.viewYaw=Game::Home(Rio).yaw;
        Input.boost=TestTimer>.43;
        if(TestTimer>1.18) {
            if(Game.Player().speed<7.) UE_LOG(LogTemp,Error,TEXT("ISLAND_SPRINT_FAIL"));
            Next(TEXT("35-sprint"));
        }
        break;
    case AfterTrips+5:
        Input.jump=First; Input.go=TestTimer<1.?1.:0.; Input.viewYaw=Game::Home(Rio).yaw;
        if(TestTimer>.35 && TestTimer<=.35+Frame) Capture(TEXT("36-leap"));
        if(TestTimer>1.64) {
            if(Game.airborne || Game.Player().speed>0. || Game.Nearby()!=Rio)
                UE_LOG(LogTemp,Error,TEXT("ISLAND_STRIDE_FAIL"));
            Next(TEXT("37-sedan"));
        }
        break;
    case AfterTrips+6:
        if(First) {
            // This is about his tyres: nobody else gets in the way.
            Game.crash.Clear(Game); bAlone=true;
            Game.active=Striker; Game.Recover();
            Game.fleet[Striker]=Spot(wijk::Place("slippen"));
            ViewYaw=wijk::Place("slippen").yaw;
            UpdateWorld(0.);
        }
        Input.go=1.;
        if(TestTimer>=2.) { Input.steer=1.; Input.up=-1.; }
        if(TestTimer>2.83) {
            if(Game.motion.skid<.7 || FMath::Abs(Game.motion.slip)<.47)
                UE_LOG(LogTemp,Error,TEXT("ISLAND_SLIDE_FAIL"));
            Next(TEXT("38-drift"));
        }
        break;
    case AfterTrips+7:
        Input.go=1.;
        if(TestTimer<.03) {Input.steer=1.; Input.up=-1.;}
        if(TestTimer>.57 && TestTimer<=.57+Frame) Capture(TEXT("39-grip"));
        if(TestTimer>1.97) {
            if(FMath::Abs(Game.motion.slip)>.04 || Game.Player().y< -60. || Game.Player().speed<22.)
                UE_LOG(LogTemp,Error,TEXT("ISLAND_GRIP_FAIL x=%.1f y=%.1f yaw=%.2f"),Game.Player().x,Game.Player().y,Game.Player().yaw);
            bAlone=false;
            Next(TEXT("40-exit"));
        }
        break;
    default:
        if (TestPlay(Input,First,Frame)) break;
        if (TestTimer>1.) {
            if(bReel) {
                if(!FFileHelper::SaveArrayToFile(ReelAudio,*(ReelDir/TEXT("Audio.raw"))) || ReelAudio.Num()!=3200*ReelFrame)
                    UE_LOG(LogTemp,Error,TEXT("ISLAND_AUDIO_FAIL"));
                UE_LOG(LogTemp,Display,TEXT("ISLAND_REEL %d"),ReelFrame);
            }
            UE_LOG(LogTemp,Display,TEXT("ISLAND_ROUTE_PASS %d after %.0f s"),TestStage,TestClock);
            FPlatformMisc::RequestExit(false);
        }
    }
}

// Isolated three-quarter views from the actual game meshes for travel cards.
// Only active when the art preparation script starts the game with -IslandStudio.
void AIslandPilot::Photograph()
{
    const Vehicle Models[]={Rally,Aircraft,Launch,Striker,Trail,Rio};
    const int Index=InputFrame/36;
    if(Index>=6) {
        UE_LOG(LogTemp,Display,TEXT("STUDIO_OK"));
        FPlatformMisc::RequestExit(false);
        return;
    }
    const auto Ride=Models[Index];
    if(InputFrame%36==0) {
        for(int i=1;i<VehicleCount;i++) Rides[i]->SetRelativeLocation(WorldPoint(Game.fleet[i]));
        const double Range=Ride==Aircraft?21.:Ride==Launch?15.:Ride==Trail?10.9:9.65;
        Rides[Ride]->SetRelativeLocationAndRotation(FVector(0,0,106000.),FRotator::ZeroRotator);
        const FVector Centre(0.,0.,106000.+(Ride==Aircraft?121.:Ride==Trail?98.:Ride==Launch?84.:64.));
        const FVector Eye=Centre+FVector(.625,-.78,.278)*Range*100.;
        const FRotator Look=(Centre-Eye).Rotation();
        Sweep->SetRelativeLocationAndRotation(Centre+Look.Vector()*2900.,Look);
        Camera->SetWorldLocationAndRotation(Eye,Look);
        Camera->SetFieldOfView(37.f);
        Camera->PostProcessSettings.MotionBlurAmount=0.f;
        if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager)
            PC->PlayerCameraManager->SetGameCameraCutThisFrame();
    }
    if(InputFrame%36==32) Capture(FString::Printf(TEXT("Vehicle%d"),Index));
    ++InputFrame;
}
