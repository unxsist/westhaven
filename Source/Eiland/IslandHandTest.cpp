// -IslandHand (with -IslandTest): the garage, the wardrobe and every other screen through the real controls, and whether he always gets out of them.
// Keys go in where those of the keyboard and the controller would (as RailTest does). A step that does not end as it should says HAND_FAIL and the
// next one begins from a clean start; at the end HAND_PASS <good> of <all>. -HandDeel=garage|knoppen|potlood|wiel|weer|pauze|papa|wild|beeld plays one part (wild: -HandZaad=<n>; beeld: with -IslandDoos, -HandHalf on half a screen).
#include "IslandGame.h"
#include "IslandDoos.h"
#include "IslandGrafiek.h"
#include "IslandInside.h"
#include "IslandPotloodShow.h"
#include "IslandBlokShow.h"
#include "IslandBlokWereld.h"
#include "IslandSamenBank.h"
#include "IslandSpelersSpel.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"
#include "UnrealEngine.h"
#include "Misc/Parse.h"

using namespace island;

namespace
{
struct FHandStep { FString Name; double Life; TFunction<void(double,bool)> Do; TFunction<bool()> Good; };
TArray<FHandStep> Plan;
int Now=0, Fine=0; double Timer=0.;
TSet<FKey> Down; TArray<FKey> Taps,TapsOld; TMap<FKey,float> Sticks;
}

bool AIslandPilot::HandTest()
{
    static const bool bOn=FParse::Param(FCommandLine::Get(),TEXT("IslandHand"));
    if(!bOn) return false;
    static const FString Part=[] { FString P; FParse::Value(FCommandLine::Get(),TEXT("HandDeel="),P); return P; }();
    APlayerController* PC=CastChecked<APlayerController>(GetController());
    FViewport* Viewport=GetWorld()->GetGameViewport()->Viewport;
    const auto Send=[PC,Viewport](const FKey& Key,bool bDown) { PC->InputKey(FInputKeyEventArgs(Viewport,FInputDeviceId::CreateFromInternalId(0),Key,bDown?IE_Pressed:IE_Released,bDown?1.f:0.f,false,FPlatformTime::Cycles64())); };
    const auto Hold=[Send](const FKey& Key,bool bDown) { if(bDown==Down.Contains(Key)) return; Send(Key,bDown); if(bDown) Down.Add(Key); else Down.Remove(Key); };
    const auto Tap=[Send](const FKey& Key) { Send(Key,true); Taps.Add(Key); };
    // A stick or a trigger stays where it is put, and says so in every picture, as the real one does.
    const auto Push=[](const FKey& Key,double Much) { Sticks.Add(Key,float(Much)); };
    for(auto It=Sticks.CreateIterator();It;++It) { PC->InputKey(FInputKeyEventArgs(Viewport,FInputDeviceId::CreateFromInternalId(0),It.Key(),It.Value(),1.f/30.f,1,FPlatformTime::Cycles64())); if(It.Value()==0.f) It.RemoveCurrent(); }
    for(const FKey& Key:TapsOld) Send(Key,false);
    TapsOld=Taps; Taps.Reset();
    const double Frame=1./30.; const bool First=Timer==0.;

    Plan.Reset();
    const auto Then=[](const FString& Name,double Life,TFunction<void(double,bool)> Do,TFunction<bool()> Good) { Plan.Add({Name,Life,MoveTemp(Do),MoveTemp(Good)}); };
    const auto At=[](double T,double When) { return T>=When-1.e-6 && T<When+1./30.-1.e-6; };
    // Everything shut and he on foot, whatever the step before it left behind.
    // The screen with the players only opens in a test that asks for it: these steps do, and Clean takes it back.
    static const FString Words=FCommandLine::Get(); const auto Players=[](bool bOn) { FCommandLine::Set(*(bOn?Words+TEXT(" -IslandWieHand"):Words)); };
    // The wild steps press the button for his own eyes and turn the wheel of the mouse, and the game keeps that choice, as it should: here every step gets the view of the start again.
    static const FString Views=SeatText();                        // once: this whole plan is made anew for every picture
    const auto Clean=[this,Hold,Players] {
        Players(false); bWie=false; ReadSeat(Views); Zoom=1.;
        for(const FKey& Key:TArray<FKey>(Down.Array())) Hold(Key,false);
        for(auto& Each:Sticks) Each.Value=0.f;
        Game.used=-1; if(bDress) CloseWardrobe(); if(bGarage) BrowseGarage(0.,0,0,false,false,true);
        bHelp=bMap=bSamen=bBrowse=bGarage=bDress=bPapa=false; WielShut(); Wiel.Last=wiel::Laatst(); Game.toybox.open=false; Game.pencil.open=false; if(Contest.Active()) Contest.Quit(Game);
        Game.Restart(); Game.Recover(); UpdateWorld(0.);
    };
    const auto Stand=[this](const char* Id) {
        for(const Spot3& S:Game.spots) if(!FCStringAnsi::Strcmp(S.id,Id)) {
            Pose P; P.x=S.x; P.y=S.y; P.z=S.z; P.yaw=S.yaw; Game.fleet[Foot]=P; Game.airborne=false; ViewYaw=S.yaw; UpdateWorld(0.); return;
        }
        UE_LOG(LogTemp,Error,TEXT("HAND_FAIL no spot %s"),ANSI_TO_TCHAR(Id));
    };
    // What lies there of the magic pencil, and what is in his hand.
    const auto Drawn=[this] {
        if(!Game.pencil.open && Game.pencil.lines.empty()) return FString();
        const auto W=PenShow->Tally(); FString T=FString::Printf(TEXT(" | picture %d gum %d rubs %d draws %d, chairs %d, rmb %d l2 %.2f, lines %d:"),int(Game.pencil.sort),int(PenShow->Gums()),int(PenShow->Rubs()),int(Game.pencil.draws),W.Carriages,int(CastChecked<APlayerController>(GetController())->IsInputKeyDown(EKeys::RightMouseButton)),CastChecked<APlayerController>(GetController())->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis),int(Game.pencil.lines.size()));
        for(size_t i=0;i<Game.pencil.lines.size() && i<4;i++) { const auto& L=Game.pencil.lines[i]; T+=FString::Printf(TEXT(" %s %.0f m%s"),ANSI_TO_TCHAR(pen::Of(L.sort).id),L.Long(),L.closed?TEXT(" round"):TEXT("")); }
        return T;
    };
    const auto Is=[this,Drawn] { return FString::Printf(TEXT("garage %d map %d pause %d clothes %d together %d toys %d pencil %d, wheel %d on %d, weather %d, papa %d, ride %d model %d shelf %d used %d"),
        int(bGarage),int(bMap),int(bHelp),int(bDress),int(bSamen),int(Game.toybox.open),int(Game.pencil.open),int(Wiel.Ring.open),Wiel.Ring.pick,int(Wiel.bSky),int(bPapa),int(Game.active),Game.model[Game.active],ShelfIndex,Game.used)+Drawn(); };

    // ---------------------------------------------------------------- the garage and the wardrobe
    const auto Garage1=[&] {
        Then(TEXT("huis: E bij de garage, Esc"),2.2,[=](double T,bool F) { if(F) { Clean(); Stand("garage"); } if(At(T,.6)) Tap(EKeys::E); if(At(T,1.4)) Tap(EKeys::Escape); },[this] { return !InMenu(); });
        Then(TEXT("huis: E bij de garage, kiezen met E"),2.8,[=](double T,bool F) { if(F) { Clean(); Stand("garage"); } if(At(T,.6)) Tap(EKeys::E); if(At(T,1.4)) Tap(EKeys::D); if(At(T,2.)) Tap(EKeys::E); },[this] { return !InMenu() && Game.active==Garage; });
        Then(TEXT("huis: kleerkast, Esc"),2.2,[=](double T,bool F) { if(F) { Clean(); Stand("kleedkast"); } if(At(T,.6)) Tap(EKeys::E); if(At(T,1.4)) Tap(EKeys::Escape); },[this] { return !InMenu(); });
        Then(TEXT("huis: rond, dan Esc"),2.2,[=](double T,bool F) { if(F) { Clean(); Stand("garage"); } if(At(T,.6)) Tap(EKeys::E); if(At(T,1.4)) Tap(EKeys::Gamepad_FaceButton_Right); },[this] { return !InMenu(); });
        Then(TEXT("huis: E blijft ingedrukt, Esc"),2.6,[=](double T,bool F) { if(F) { Clean(); Stand("garage"); } if(At(T,.6)) Hold(EKeys::E,true); if(At(T,1.8)) Tap(EKeys::Escape); },[this] { return !InMenu(); });
        static int Was=0;
        Then(TEXT("G, D komt nooit omhoog"),21.,[=,this](double T,bool F) { if(F) Clean(); if(At(T,.2)) Tap(EKeys::G); if(At(T,.8)) Hold(EKeys::D,true); if(At(T,19.)) Was=ShelfIndex; },[this] { return bGarage && ShelfIndex==Was; });
        Then(TEXT("en Esc werkt dan nog"),.8,[=](double T,bool) { if(At(T,.1)) Tap(EKeys::Escape); },[this] { return !InMenu(); });
        Then(TEXT("G, D ingedrukt, venster kwijt"),2.6,[=,this](double T,bool F) { if(F) Clean(); if(At(T,.2)) Tap(EKeys::G); if(At(T,.8)) Hold(EKeys::D,true); if(At(T,1.4)) GetWorld()->GetGameViewport()->LostFocus(Viewport); if(At(T,1.6)) Was=ShelfIndex; },[this] { return bGarage && ShelfIndex==Was; });
        Then(TEXT("G en Esc in een beeld"),.8,[=](double T,bool F) { if(F) Clean(); if(At(T,.2)) { Tap(EKeys::G); Tap(EKeys::Escape); } if(At(T,.5)) Tap(EKeys::Escape); },[this] { return !InMenu(); });
        Then(TEXT("G, Esc, G, Esc achter elkaar"),1.,[=](double T,bool F) { if(F) Clean(); for(int i=0;i<4;i++) if(At(T,.2+i/15.)) Tap(i%2?EKeys::Escape:EKeys::G); },[this] { return !InMenu(); });
        Then(TEXT("scherm over scherm"),1.6,[=,this](double T,bool F) { if(F) Clean(); if(At(T,.2)) Tap(EKeys::G); if(At(T,.6)) { bMap=true; bDress=false; bHelp=true; } for(int i=0;i<3;i++) if(At(T,.8+i*.2)) Tap(EKeys::Escape); },[this] { return !InMenu(); });
        Then(TEXT("een kapot scherm"),2.2,[=,this](double T,bool F) { if(F) Clean(); if(At(T,.2)) bBrowse=true; for(int i=0;i<3;i++) if(At(T,.8+i*.3)) Tap(EKeys::Escape); },[this] { return !InMenu(); });
    };
    // ---------------------------------------------------------------- the controller (TOETSEN.md)
    const auto Buttons=[&] {
        using K=EKeys; static double X=0.,Y=0.,Gaze=0.,Fast=0.,Hour=0.; static int Sky=0, Mine=0;
        const FKey Touch=bank::Touch();
        const auto Foot1=[=,this] { Clean(); Pose P=Game.fleet[Foot]; P.speed=0.; Game.fleet[Foot]=P; ViewPitch=-.146; };
        const auto Beside=[=,this](Vehicle V) { Clean(); Pose P=Game.fleet[V]; const double Off=Game.Ride(V).width*.5+1.; P.x-=FMath::Sin(P.yaw)*Off; P.y+=FMath::Cos(P.yaw)*Off; P.speed=0.; Game.fleet[Foot]=P; ViewYaw=P.yaw; UpdateWorld(0.); };
        const auto Went=[this] { const Pose& P=Game.Player(); return std::hypot(P.x-X,P.y-Y); };
        const auto Mark=[this] { const Pose& P=Game.Player(); X=P.x; Y=P.y; };
        Then(TEXT("linker stick loopt"),1.8,[=,this](double T,bool F) { if(F) { Foot1(); Mark(); } if(At(T,.3)) Push(K::Gamepad_LeftY,1.); if(At(T,1.7)) Fast=Game.Player().speed; },[=] { return Went()>1.5 && Fast>1.; });
        Then(TEXT("linker stick ingedrukt: rennen"),1.6,[=,this](double T,bool F) { if(F) Tap(K::Gamepad_LeftThumbstick); if(At(T,1.5)) Gaze=Game.Player().speed; },[this] { return Gaze>Fast*1.25 && Fingers.Run.on; });
        Then(TEXT("los: hij rent niet meer"),.8,[=](double,bool F) { if(F) Push(K::Gamepad_LeftY,0.); },[this] { return !Fingers.Run.on && Game.Player().speed<1.; });
        Then(TEXT("rechter stick omhoog: hij kijkt omhoog"),.7,[=,this](double T,bool F) { if(F) { Foot1(); Gaze=ViewPitch; } if(At(T,.1)) Push(K::Gamepad_RightY,1.); },[=,this] { return ViewPitch>Gaze+.05; });
        Then(TEXT("rechter stick opzij: hij kijkt rond"),.9,[=,this](double T,bool F) { if(F) { Foot1(); Gaze=ViewYaw; } if(At(T,.1)) Push(K::Gamepad_RightX,.8); },[=,this] { return FMath::Abs(Wrap(ViewYaw-Gaze))>.5; });
        Then(TEXT("kruisje springt"),.6,[=,this](double T,bool F) { if(F) { Foot1(); Gaze=0.; } if(At(T,.2)) Tap(K::Gamepad_FaceButton_Bottom); Gaze=FMath::Max(Gaze,double(Game.airborne)); },[] { return Gaze>0.; });
        Then(TEXT("vierkantje stapt nooit in"),.8,[=](double T,bool F) { if(F) Beside(Rally); if(At(T,.4)) Tap(K::Gamepad_FaceButton_Left); },[this] { return Game.active==Foot && !InMenu(); });
        Then(TEXT("driehoekje stapt in"),.6,[=](double T,bool F) { if(F) Tap(K::Gamepad_FaceButton_Top); },[this] { return Game.active==Rally; });
        Then(TEXT("R2 geeft gas"),2.2,[=](double T,bool F) { if(F) { Mark(); Push(K::Gamepad_RightTriggerAxis,1.); } },[=,this] { return Went()>4. && Game.Player().speed>4.; });
        Then(TEXT("L2 remt en rijdt achteruit"),4.5,[=](double T,bool F) { if(F) { Push(K::Gamepad_RightTriggerAxis,0.); Push(K::Gamepad_LeftTriggerAxis,1.); } },[this] { return Game.Player().speed<-.5; });
        Then(TEXT("vierkantje, rondje, L1, R3, L3 in de auto: hij blijft zitten"),2.4,[=,this](double T,bool F) { if(F) { Push(K::Gamepad_LeftTriggerAxis,0.); Mark(); } const FKey Some[]={K::Gamepad_FaceButton_Left,K::Gamepad_FaceButton_Right,K::Gamepad_LeftShoulder,K::Gamepad_LeftThumbstick,K::Gamepad_DPad_Down}; for(int i=0;i<5;i++) if(At(T,1.+i*.25)) Tap(Some[i]); },[=,this] { return Game.active==Rally && !InMenu() && Went()<8.; });
        Then(TEXT("driehoekje stapt uit"),1.4,[=](double T,bool F) { if(F) Tap(K::Gamepad_FaceButton_Top); },[this] { return Game.active==Foot; });
        Then(TEXT("een tik op elke knop verandert de wereld niet"),4.6,[=,this](double T,bool F) {
            if(F) { Foot1(); Mark(); Sky=int(Game.weather.now); Hour=Game.weather.hour; Mine=Game.model[Garage]; }
            const FKey Some[]={K::Gamepad_FaceButton_Bottom,K::Gamepad_FaceButton_Right,K::Gamepad_FaceButton_Left,K::Gamepad_LeftShoulder,K::Gamepad_RightShoulder,K::Gamepad_LeftTrigger,K::Gamepad_RightTrigger,K::Gamepad_LeftThumbstick,K::Gamepad_DPad_Down,K::Gamepad_DPad_Left};
            for(int i=0;i<10;i++) if(At(T,.4+i*.4)) Tap(Some[i]);
        },[=,this] { return !InMenu() && Went()<6. && int(Game.weather.now)==Sky && FMath::Abs(Game.weather.hour-Hour)<.6 && Game.model[Garage]==Mine && !Game.toybox.open && !Game.pencil.open; });
        Then(TEXT("terugzetten: even tikken doet niets"),.9,[=,this](double T,bool F) { if(F) { Beside(Rally); Tap(K::Gamepad_FaceButton_Top); Game.fleet[Rally].bank=0.; } if(At(T,.5)) { Mark(); Tap(K::Gamepad_DPad_Down); } },[=] { return Went()<1.; });
        Then(TEXT("terugzetten: vasthouden wel"),1.4,[=,this](double T,bool F) { Gaze=F?0.:FMath::Max(Gaze,Fingers.Back.part); if(F) Hold(K::Gamepad_DPad_Down,true); },[this] { return Gaze>.8 && Fingers.Back.gone; });
        // Once each way; all eight pictures are in the part `wiel`.
        Then(TEXT("touchpad: het wiel, rondje: weg"),1.4,[=,this](double T,bool F) { if(F) { Foot1(); Gaze=0.; } if(At(T,.2)) Tap(Touch); if(At(T,.7)) Gaze=Wiel.Ring.open; if(At(T,.8)) Tap(K::Gamepad_FaceButton_Right); },[this] { return Gaze>0. && !InMenu() && !Wiel.Busy(); });
        Then(TEXT("touchpad: het wiel, touchpad: weg"),1.4,[=,this](double T,bool F) { if(F) { Foot1(); Gaze=0.; } if(At(T,.2)) Tap(Touch); if(At(T,.7)) Gaze=Wiel.Ring.open; if(At(T,.8)) Tap(Touch); },[this] { return Gaze>0. && !InMenu() && !Wiel.Busy(); });
        Then(TEXT("pijl omhoog: garage, touchpad: weg"),1.8,[=,this](double T,bool F) { if(F) { Foot1(); Gaze=0.; } if(At(T,.2)) Tap(K::Gamepad_DPad_Up); if(At(T,.9)) Gaze=bGarage; if(At(T,1.)) Tap(Touch); },[this] { return Gaze>0. && !InMenu() && !Wiel.Busy(); });
        Then(TEXT("pijl omhoog in de auto: garage, rondje: weg"),2.4,[=,this](double T,bool F) { if(F) { Beside(Rally); Tap(K::Gamepad_FaceButton_Top); Gaze=0.; } if(At(T,.6)) Tap(K::Gamepad_DPad_Up); if(At(T,1.3)) Gaze=bGarage; if(At(T,1.4)) Tap(K::Gamepad_FaceButton_Right); },[this] { return Gaze>0. && !InMenu() && Game.active==Rally; });
        Then(TEXT("pijl naar rechts zonder iets te onthouden: niets"),1.,[=,this](double T,bool F) { if(F) Foot1(); if(At(T,.3)) Tap(K::Gamepad_DPad_Right); },[this] { return !InMenu() && !Wiel.Busy() && !Game.toybox.open && !Game.pencil.open; });
        Then(TEXT("options: pauze, kruisje: verder"),1.4,[=,this](double T,bool F) { if(F) { Foot1(); Gaze=0.; } if(At(T,.2)) Tap(K::Gamepad_Special_Right); if(At(T,.7)) Gaze=bHelp && Focus.Act==EAct::Resume; if(At(T,.8)) Tap(K::Gamepad_FaceButton_Bottom); },[this] { return Gaze>0. && !InMenu(); });
        Then(TEXT("rondje sluit de speelgoedkist"),1.2,[=,this](double T,bool F) { if(F) Foot1(); if(At(T,.2)) Tap(K::B); if(At(T,.8)) Tap(K::Gamepad_FaceButton_Right); if(At(T,.7)) Gaze=Game.toybox.open; },[this] { return Gaze>0. && !Game.toybox.open && !InMenu(); });
        Then(TEXT("rondje bergt het potlood op"),1.2,[=,this](double T,bool F) { if(F) Foot1(); if(At(T,.2)) Tap(K::P); if(At(T,.8)) Tap(K::Gamepad_FaceButton_Right); if(At(T,.7)) Gaze=Game.pencil.open; },[this] { return Gaze>0. && !Game.pencil.open && !InMenu(); });
        Then(TEXT("rondje vasthouden sluit alles"),2.2,[=,this](double T,bool F) { if(F) Foot1(); if(At(T,.2)) { bBrowse=true; bHelp=true; } if(At(T,.6)) Hold(K::Gamepad_FaceButton_Right,true); if(At(T,2.)) Hold(K::Gamepad_FaceButton_Right,false); },[this] { return !InMenu(); });
        Then(TEXT("vliegtuig: stick naar je toe stijgt"),7.,[=,this](double T,bool F) { if(F) { Beside(Aircraft); Tap(K::Gamepad_FaceButton_Top); } if(At(T,.6)) { Gaze=Game.Player().z; Push(K::Gamepad_RightTriggerAxis,1.); } if(At(T,3.)) Push(K::Gamepad_LeftY,-1.); },[this] { return Game.active==Aircraft && Game.airborne && Game.Player().z>Gaze+4.; });
    };
    // ---------------------------------------------------------------- the magic pencil, as a child holds the mouse, and with the controller
    const auto Pencil1=[&] {
        using K=EKeys; using pen::Sort; static double Kept1=0.;
        const auto Photo=[](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/TEXT("hand")/(FString(Name)+TEXT(".png")),true,false); };
        const auto Field=[=,this] { Clean(); Game.pencil.Read(Game,""); Game.pencil.sort=Sort::Coaster; Pose P; P.x=at::VX(-250.); P.y=at::VY(0.); P.z=Surface(P.x,P.y); P.yaw=0.; Game.fleet[Foot]=P; ViewYaw=0.; ViewPitch=-.28; UpdateWorld(0.); Tap(K::P); };
        const auto Tile=[this](int Value) { for(const FZone& Z:Zones) if(Z.Act==EAct::Pencil && Z.Value==Value) Pointer=Z.Area.GetCenter(); };
        const auto Lines=[this] { return Game.pencil.lines.size(); };
        // The mouse goes to a place in the picture, in parts of it.
        const auto Go=[this](double X,double Y) { Pointer=FVector2D(Desk.X*X,Desk.Y*Y); };
        const auto Aim1=[this](const pen::Node& Q) { FVector2D At1; int32 W=0,H=0; APlayerController* C=CastChecked<APlayerController>(GetController()); C->GetViewportSize(W,H); if(C->ProjectWorldLocationToScreen(FVector(Q.x,Q.y,Q.z)*100.,At1)) Pointer=At1/FMath::Min(W/1280.,H/720.); };
        Then(TEXT("potlood: P en een foto van de plaatjes"),1.8,[=](double T,bool F) { if(F) Field(); if(At(T,1.2)) Photo(TEXT("rij-toetsen")); },[this] { return Game.pencil.open && Game.pencil.sort==Sort::Coaster; });
        Then(TEXT("krabbelen met de muis: rondjes op een plek"),8.,[=,this](double T,bool F) {
            if(F) Field(); Go(.5+.13*FMath::Sin(T*3.1)+.012*FMath::Sin(T*17.),.52+.10*FMath::Cos(T*3.1)+.01*FMath::Sin(T*23.));
            if(At(T,1.)) Hold(K::LeftMouseButton,true); if(At(T,5.8)) Hold(K::LeftMouseButton,false); if(At(T,7.6)) Photo(TEXT("krabbel-rondjes")); },
            [=,this] { return Lines()==1 && (Game.pencil.lines[0].closed || Game.pencil.lines[0].loops>0) && Game.pencil.lines[0].Long()<260.; });
        Then(TEXT("krabbelen: heen en weer, lang ingedrukt"),11.,[=,this](double T,bool F) {
            if(F) Field(); if(At(T,.6)) Tap(K::Five); Go(.5+.33*FMath::Sin(T*4.3),.56+.09*FMath::Sin(T*1.1));
            if(At(T,1.)) Hold(K::LeftMouseButton,true); if(At(T,9.)) Hold(K::LeftMouseButton,false); if(At(T,10.7)) Photo(TEXT("krabbel-rivier")); },
            [=,this] { return Lines()==1 && Game.pencil.lines[0].sort==Sort::River && Game.pencil.lines[0].Long()<440.; });
        Then(TEXT("een skilift: aanklikken, trekken, loslaten"),9.,[=,this](double T,bool F) {
            if(F) { Field(); ViewYaw=.5; } if(T>.5 && T<.9) Tile(3); if(At(T,.8)) Tap(K::LeftMouseButton);
            if(T>=1.) { const double Q=FMath::Clamp((T-1.4)/1.6,0.,1.); Go(.30+.36*Q+.05*FMath::Sin(Q*9.)*(1.-Q),.68-.20*Q); }
            if(At(T,1.3)) Hold(K::LeftMouseButton,true); if(At(T,2.2)) Photo(TEXT("skilift-tekenen")); if(At(T,3.2)) Hold(K::LeftMouseButton,false); if(At(T,8.6)) Photo(TEXT("skilift")); },
            [=,this] { const auto W=PenShow->Tally(); return Lines()==1 && Game.pencil.lines[0].sort==Sort::Zip && W.Shown==1 && W.Carriages>=3 && Game.pencil.lines[0].Long()>38.; });
        // He looked around a lot before this, as after an hour of play; once he is off, the view does not turn by itself.
        static double Spun=0.,Spot1=0.;
        Then(TEXT("instappen in de skilift, en eromheen kijken"),16.,[=,this](double T,bool F) { if(F) { Kept1=Spun=0.; Chase.handX+=12.; } if(T>10.15 && T<13.8 && Game.pencil.on<0) Spun+=FMath::Abs(Wrap(ViewYaw-Spot1)); Spot1=ViewYaw; if(At(T,.4)) Tap(K::E); if(At(T,7.)) Photo(TEXT("skilift-rit")); if(At(T,7.3)) Push(K::Gamepad_RightX,1.); if(At(T,8.2)) Push(K::Gamepad_RightX,0.); if(At(T,8.6)) Photo(TEXT("skilift-opzij"));
            if(Game.pencil.on>=0) Kept1=1.; if(At(T,10.)) Tap(K::E); if(At(T,14.)) { Push(K::Gamepad_RightX,0.); UE_LOG(LogTemp,Display,TEXT("HAND off the lift the view turned %.3f by itself"),Spun); } },[=,this] { return Kept1>0. && Spun<.05 && Game.active==Foot && Lines()==1; });
        Then(TEXT("Z haalt hem weg, Z brengt hem terug"),2.6,[=,this](double T,bool) { if(At(T,.1)) Tap(K::Z); if(At(T,.8)) Kept1=double(Lines()); if(At(T,1.)) Tap(K::Z); },[=,this] { return Kept1==0. && Lines()==1; });
        Then(TEXT("rechter knop gumt wat hij aanwijst"),2.,[=,this](double T,bool) { if(Lines() && T<1.1) { const auto& L=Game.pencil.lines[0]; Aim1(L.nodes[L.nodes.size()/3]); } if(At(T,.8)) Photo(TEXT("gum")); if(At(T,1.)) Hold(K::RightMouseButton,true); if(At(T,1.3)) Hold(K::RightMouseButton,false); },[=] { return Lines()==0; });
        Then(TEXT("een ander plaatje laat de oude lijn met rust"),6.,[=,this](double T,bool F) {
            if(F) Field(); if(At(T,.6)) Tap(K::One); Go(.35+.3*FMath::Clamp((T-1.)/1.5,0.,1.),.58); if(At(T,1.)) Hold(K::LeftMouseButton,true); if(At(T,2.6)) Hold(K::LeftMouseButton,false); if(At(T,2.3)) Photo(TEXT("baan-tekenen")); if(At(T,3.9)) Photo(TEXT("baan")); if(At(T,4.)) Tap(K::Five); if(At(T,4.4)) Tap(K::MouseScrollDown); },
            [=,this] { return Lines()==1 && Game.pencil.lines[0].sort==Sort::Coaster && Game.pencil.sort==Sort::Rainbow; });
        // The father, with the controller: the stick turns the picture, the point is in its middle.
        Then(TEXT("controller: R2 tekent, stick stuurt"),7.5,[=,this](double T,bool F) {
            if(F) Field(); if(At(T,.3)) Tap(K::One); if(At(T,.5)) Tap(K::Gamepad_RightShoulder); if(At(T,.75)) Tap(K::Gamepad_LeftShoulder); if(At(T,1.)) Push(K::Gamepad_RightTriggerAxis,1.); if(At(T,1.2)) Push(K::Gamepad_RightX,.7); if(At(T,1.1)) Photo(TEXT("rij-controller"));
            if(At(T,2.8)) Push(K::Gamepad_RightX,0.); if(At(T,3.)) Push(K::Gamepad_RightTriggerAxis,0.); if(At(T,6.8)) Photo(TEXT("controller-lijn")); },
            [=,this] { return Lines()==1 && !Game.pencil.draws && Game.pencil.lines[0].Long()<430.; });
        Then(TEXT("controller: vierkant weg, vierkant terug"),2.6,[=,this](double T,bool) { if(At(T,.1)) Tap(K::Gamepad_FaceButton_Left); if(At(T,.8)) Kept1=double(Lines()); if(At(T,1.)) Tap(K::Gamepad_FaceButton_Left); },[=,this] { return Kept1==0. && Lines()==1; });
        Then(TEXT("controller: rondje, en het potlood is weg"),1.,[=](double T,bool) { if(At(T,.2)) Tap(K::Gamepad_FaceButton_Right); },[this] { return !Game.pencil.open && !InMenu(); });
        // All that he drew himself (a copy of his save): every line that something rides on has its carriages.
        FString Save; if(FParse::Value(FCommandLine::Get(),TEXT("HandSave="),Save)) {
            Then(TEXT("zijn eigen tekeningen"),24.,[=,this](double T,bool F) {
                if(F) {
                    Clean(); TArray<uint8> Raw; FFileHelper::LoadFileToArray(Raw,*Save); FString Text; for(uint8 B:Raw) if(B) Text.AppendChar(TCHAR(B));
                    const int32 A=Text.Find(TEXT("lijn="),ESearchCase::CaseSensitive); int32 E=A; while(E>=0 && E<Text.Len() && Text[E]>=32) E++;
                    if(A>=0) Game.pencil.Read(Game,TCHAR_TO_UTF8(*Text.Mid(A+5,E-A-5))); Game.pencil.Finish(Game);
                    Pose P; P.x=-640.; P.y=250.; P.z=Surface(P.x,P.y); P.yaw=2.4; Game.fleet[Foot]=P; ViewYaw=2.4; ViewPitch=-.05; UpdateWorld(0.);
                }
                // Turn about: a second with seventy, as it was, and a second with all of them; what a picture takes on the clock, the slowest tenth left out.
                static TArray<double> Took[2]; static double Last=0.; const double Now1=FPlatformTime::Seconds(); if(F) { Took[0].Reset(); Took[1].Reset(); }
                if(T>9. && T<21.) { const int Which=int(T)%2; PenShow->Most=Which?70:0; if(FMath::Frac(T)>.35) Took[Which].Add(Now1-Last); } else PenShow->Most=0; Last=Now1;
                if(At(T,21.5)) { const auto Mean=[](TArray<double>& V) { V.Sort(); const int N=V.Num()*9/10; double S=0.; for(int i=0;i<N;i++) S+=V[i]; return N?1000.*S/N:0.; }; UE_LOG(LogTemp,Display,TEXT("HAND_GOOD kosten: alle karretjes %.2f ms per beeld, hoogstens 70 %.2f ms (%d en %d beelden)"),Mean(Took[0]),Mean(Took[1]),Took[0].Num(),Took[1].Num()); }
                if(At(T,21.6)) { PenShow->Spent=0.; PenShow->Spends=0; } if(At(T,8.1)) Photo(TEXT("zijn-lijnen"));
                if(At(T,23.)) { const auto W=PenShow->Tally(); UE_LOG(LogTemp,Display,TEXT("HAND_GOOD tekeningen: %d lijnen waar iets op rijdt (en %d verder dan 900 m), %d in beeld, %d karretjes, %d onderdelen, %.3f ms per beeld"),W.Lines,W.Distant,W.Shown,W.Carriages,W.Rooms,W.Cost*1000.); }
            },[this] { const auto W=PenShow->Tally(); return W.Lines>30 && W.Shown==W.Lines; });
        }
    };
    // ---------------------------------------------------------------- the wheel, the weather, the pause and what is behind its gear
    // The mouse goes there in one sweep, as a hand does it: raw movement, so that everything that listens to it hears it.
    const auto MouseTo=[this,PC,Viewport](FVector2D Goal) {
        const FVector2D D=(Goal-Pointer)/.8;
        for(int i=0;i<2;i++) PC->InputKey(FInputKeyEventArgs(Viewport,FInputDeviceId::CreateFromInternalId(0),i?EKeys::MouseY:EKeys::MouseX,float(i?-D.Y:D.X),1.f/30.f,1,FPlatformTime::Cycles64()));
    };
    const auto Afoot=[=,this] { Clean(); Pose P=Game.fleet[Foot]; P.speed=0.; Game.fleet[Foot]=P; ViewPitch=-.146; };
    // One step nearer to that picture over the ones that lie there, with the arrows of the controller or of the keyboard. True: he is on it.
    const auto Nearer=[=,this](EAct Act,int32 Value,bool bArrows) {
        if(Focus.Act==Act && Focus.Value==Value) return true;
        const FZone* Goal=Zones.FindByPredicate([&](const FZone& Z) { return Z.Act==Act && Z.Value==Value; }); if(!Goal) return false;
        const FVector2D D=Focus.Act==EAct::None?FVector2D(0.,1.):Goal->Area.GetCenter()-Focus.Area.GetCenter(); const bool bDown=FMath::Abs(D.Y)>34.;
        Tap(bDown?D.Y>0.?bArrows?EKeys::Down:EKeys::Gamepad_DPad_Down:bArrows?EKeys::Up:EKeys::Gamepad_DPad_Up:D.X>0.?bArrows?EKeys::Right:EKeys::Gamepad_DPad_Right:bArrows?EKeys::Left:EKeys::Gamepad_DPad_Left); return false;
    };
    const auto Wheel1=[&] {
        using K=EKeys; static bool bOpened=false,bPicked=false; static double X=0.,Y=0.,Z=0.,Fast=0.,Slowest=1.,Began=0.; static double Last=0.,Worst=0.; const FKey Touch=bank::Touch();
        static const TCHAR* Names[]={TEXT("garage"),TEXT("kaart"),TEXT("speelgoedkist"),TEXT("potlood"),TEXT("kleren"),TEXT("weer"),TEXT("hond"),TEXT("naar huis")};
        const auto Did=[this](int i) {
            switch(i) {
            case wiel::Garage: return bGarage; case wiel::Kaart: return bMap; case wiel::Speelgoed: return Game.toybox.open; case wiel::Potlood: return Game.pencil.open; case wiel::Kleren: return Wiel.bKast || (bDress && Wardrobe.Tab!=4);
            case wiel::Weer: return Wiel.bSky; case wiel::Hond: return bDress && Wardrobe.Tab==4;
            default: for(const Spot& S:Atlas->Spots()) if(!FCStringAnsi::Strcmp(S.name,"Mijn huis")) return std::hypot(Game.Player().x-S.x,Game.Player().y-S.y)<25. && Game.active==Foot; return false;
            }
        };
        static const TCHAR* Ways[]={TEXT("Tab, muis, klik"),TEXT("Tab, pijltjes, Enter"),TEXT("tikken, linker stick, kruisje"),TEXT("vasthouden, linker stick, loslaten"),TEXT("tikken, kruistoets, kruisje"),TEXT("Tab vasthouden, muis, loslaten"),TEXT("vasthouden, rechter stick, loslaten")};
        // The very first time that it opens, with the world at rest round him: ten seconds without it, then five times open and shut. The longest picture of each, on the real clock.
        Then(TEXT("wiel, het openen zelf"),21.,[=,this](double T,bool F) {
            static double Rest1=0.; static TArray<double> Took; if(F) { Afoot(); Worst=Rest1=0.; Last=0.; Took.Reset(); } const double Now1=FPlatformTime::Seconds(), Long=Last>0.?Now1-Last:0.; Last=Now1;
            if(T>4. && T<11.) Rest1=FMath::Max(Rest1,Long);
            for(int k=0;k<5;k++) { const double S1=11.+k*2.; if(At(T,S1)) { Worst=0.; Tap(Touch); } if(T>S1 && T<S1+.8) Worst=FMath::Max(Worst,Long); if(At(T,S1+.8)) Took.Add(Worst*1000.); if(At(T,S1+1.)) Tap(K::Gamepad_FaceButton_Right); }
            if(At(T,20.9) && Took.Num()==5) UE_LOG(LogTemp,Display,TEXT("HAND_GOOD   langste beeld: in rust %.0f ms; bij het openen %.0f (de eerste keer), %.0f, %.0f, %.0f, %.0f ms"),Rest1*1000.,Took[0],Took[1],Took[2],Took[3],Took[4]);
        },[this] { return !Wiel.Busy() && !InMenu(); });
        for(int Way=0;Way<7;Way++) for(int i=0;i<wiel::Aantal;i++) Then(FString::Printf(TEXT("wiel %s: %s"),Ways[Way],Names[i]),2.1,[=,this](double T,bool F) {
            if(F) { Afoot(); if(i==wiel::Huis) { Game.fleet[Foot].x+=60.; UpdateWorld(0.); } bOpened=bPicked=false; }
            const FKey Opens=Way==0 || Way==1 || Way==5?K::Tab:Touch; const bool bHeld=Way==3 || Way==5 || Way==6;
            if(At(T,.3)) { if(bHeld) Hold(Opens,true); else Tap(Opens); }
            if(At(T,.4)) bOpened=Wiel.Ring.open;                          // there within a tenth of a second
            if(Way==0 || Way==5) { if(At(T,.6) || At(T,.7)) MouseTo(Wiel.Middle+FVector2D(wiel::PlaceX(i)*Wiel.Reach.X,wiel::PlaceY(i)*Wiel.Reach.Y)); }
            else if(Way==1 || Way==4) {
                if(T>.55 && T<1.4 && int(FMath::RoundToInt(T*30.))%4==0 && Wiel.Ring.open && Wiel.Ring.pick!=i) {
                    const int P=Wiel.Ring.pick; const double Dx=wiel::PlaceX(i)-(P<0?0.:wiel::PlaceX(P)), Dy=wiel::PlaceY(i)-(P<0?0.:wiel::PlaceY(P));
                    Tap(FMath::Abs(Dx)>FMath::Abs(Dy)?Dx>0.?Way==1?K::Right:K::Gamepad_DPad_Right:Way==1?K::Left:K::Gamepad_DPad_Left:Dy>0.?Way==1?K::Down:K::Gamepad_DPad_Down:Way==1?K::Up:K::Gamepad_DPad_Up);
                }
            } else {
                const FKey Sx=Way==6?K::Gamepad_RightX:K::Gamepad_LeftX, Sy=Way==6?K::Gamepad_RightY:K::Gamepad_LeftY;
                if(At(T,.6)) { Push(Sx,wiel::PlaceX(i)); Push(Sy,-wiel::PlaceY(i)); } if(At(T,1.75)) { Push(Sx,0.); Push(Sy,0.); }
            }
            if(At(T,1.45)) bPicked=Wiel.Ring.pick==i;
            if(At(T,1.5)) { if(bHeld) Hold(Opens,false); else Tap(Way==0?K::LeftMouseButton:Way==1?K::Enter:K::Gamepad_FaceButton_Bottom); }
        },[=,this] { return bOpened && bPicked && !Wiel.Ring.open && Did(i); });
        // Nothing after all: every way out of it, and nothing has happened.
        struct FOut { const TCHAR* Name; TFunction<void(double)> Do; };
        const TArray<FOut> Outs={
            {TEXT("Tab, Tab"),[=](double T) { if(At(T,.3)) Tap(K::Tab); if(At(T,1.)) Tap(K::Tab); }},{TEXT("Tab, Esc"),[=](double T) { if(At(T,.3)) Tap(K::Tab); if(At(T,1.)) Tap(K::Escape); }},
            {TEXT("Tab, rechter muisknop"),[=](double T) { if(At(T,.3)) Tap(K::Tab); if(At(T,1.)) Tap(K::RightMouseButton); }},{TEXT("Tab, klik in het midden"),[=](double T) { if(At(T,.3)) Tap(K::Tab); if(At(T,1.)) Tap(K::LeftMouseButton); }},
            {TEXT("touchpad, rondje"),[=](double T) { if(At(T,.3)) Tap(Touch); if(At(T,1.)) Tap(K::Gamepad_FaceButton_Right); }},{TEXT("touchpad, options"),[=](double T) { if(At(T,.3)) Tap(Touch); if(At(T,1.)) Tap(K::Gamepad_Special_Right); }},
            {TEXT("lang vasthouden zonder te kiezen"),[=](double T) { if(At(T,.3)) Hold(Touch,true); if(At(T,1.3)) Hold(Touch,false); }},
            {TEXT("kiezen, terug naar het midden, loslaten"),[=](double T) { if(At(T,.3)) Hold(Touch,true); if(At(T,.5)) Push(K::Gamepad_LeftX,1.); if(At(T,.8)) Push(K::Gamepad_LeftX,0.); if(At(T,1.3)) Hold(Touch,false); }}};
        for(const FOut& Each:Outs) { const auto Do=Each.Do; Then(FString(TEXT("wiel, toch niets: "))+Each.Name,1.8,[=,this](double T,bool F) { if(F) { Afoot(); bOpened=false; X=Game.Player().x; Y=Game.Player().y; } if(At(T,.6)) bOpened=Wiel.Ring.open; Do(T); },
            [=,this] { return bOpened && !Wiel.Busy() && !InMenu() && !Game.toybox.open && !Game.pencil.open && std::hypot(Game.Player().x-X,Game.Player().y-Y)<.5; }); }
        // From wherever he is. He looks at it for two seconds, the world goes slowly on; then the map, and back again: he still sits, flies, swims or falls.
        struct FFrom { const TCHAR* Name; TFunction<void()> Sets; TFunction<bool()> Still; bool bGas; };
        const auto In=[=,this](Vehicle V,double Up,double Speed) { Clean(); Game.SetActiveForTest(V); Pose& P=Game.fleet[V]; if(Up>0.) { P.z+=Up; Game.airborne=true; } P.speed=Speed; ViewYaw=P.yaw; UpdateWorld(0.); };
        const TArray<FFrom> Froms={
            {TEXT("lopend"),[=] { Afoot(); },[this] { return Game.active==Foot; },false},{TEXT("auto"),[=] { In(Rally,0.,0.); },[this] { return Game.active==Rally; },true},{TEXT("boot"),[=] { In(Launch,0.,0.); },[this] { return Game.active==Launch; },true},
            {TEXT("vliegtuig in de lucht"),[=] { In(Aircraft,140.,60.); },[this] { return Game.active==Aircraft && Game.airborne; },true},{TEXT("helikopter in de lucht"),[=,this] { Clean(); int32 Which=1; while(Which<ModelCount()-1 && ModelAt(Which).kind!=Kind::Heli) ++Which; Game.Summon(Which); Pose& P=Game.fleet[Game.active]; P.z+=60.; Game.airborne=true; ViewYaw=P.yaw; UpdateWorld(0.); },[this] { return Game.Is(Kind::Heli) && Game.airborne; },false},
            {TEXT("dier"),[=,this] { Afoot(); const Pose He=Game.Player(); Game.dieren.PutForTest(0,He.x+1.6*FMath::Cos(He.yaw+1.57),He.y+1.6*FMath::Sin(He.yaw+1.57),He.yaw,Game); UpdateWorld(0.); Tap(K::E); },[this] { return Game.dieren.Rides(); },false},
            {TEXT("zwemmend"),[=,this] { Afoot(); const Pose B=Game.fleet[Launch]; Pose& P=Game.fleet[Foot]; P=Pose(); P.x=B.x+16.*FMath::Cos(B.yaw); P.y=B.y+16.*FMath::Sin(B.yaw); P.z=-1.3; Game.swim=true; UpdateWorld(0.); },[this] { return Game.Swimming(); },false},
            {TEXT("vallend"),[=,this] { Afoot(); Pose& P=Game.fleet[Foot]; P.z+=260.; P.vz=-20.; Game.airborne=Game.skydive=true; Game.chute=false; },[this] { return Game.airborne; },false},
            {TEXT("speelgoedkist open"),[=] { Afoot(); Tap(K::B); },[this] { return Game.active==Foot; },false},{TEXT("potlood open"),[=] { Afoot(); Tap(K::P); },[this] { return Game.active==Foot; },false}};
        for(const FFrom& Each:Froms) { const auto Sets=Each.Sets; const bool bGas=Each.bGas; const FString Name=Each.Name; Then(FString(TEXT("wiel vanuit: "))+Each.Name,8.5,[=,this](double T,bool F) {
                if(F) { Sets(); bOpened=bPicked=false; Slowest=1.; if(bGas) Push(K::Gamepad_RightTriggerAxis,1.); }
                if(At(T,2.4)) { Fast=Game.Player().speed; Z=Game.Player().z; Began=Game.time; Hold(Touch,true); }
                if(At(T,2.55)) bOpened=Wiel.Ring.open; if(T>2.5 && T<4.8) Slowest=FMath::Min(Slowest,Wiel.Ring.pace);
                if(At(T,4.8)) UE_LOG(LogTemp,Display,TEXT("HAND_GOOD   %s: %.1f m/s werd %.1f, hoogte %.1f werd %.1f, de wereld ging %.2f s verder in 2.4 s, traagste %.2f"),*Name,Fast,Game.Player().speed,Z,Game.Player().z,Game.time-Began,Slowest);
                if(At(T,4.8)) { Push(K::Gamepad_LeftX,.7); Push(K::Gamepad_LeftY,.7); } if(At(T,5.1)) Hold(Touch,false); if(At(T,5.3)) { Push(K::Gamepad_LeftX,0.); Push(K::Gamepad_LeftY,0.); }
                if(At(T,5.9)) { bPicked=bMap; Tap(K::Gamepad_FaceButton_Right); } if(At(T,8.4)) Push(K::Gamepad_RightTriggerAxis,0.);
            },[=,this,Still=Each.Still] { return bOpened && bPicked && Slowest<.2 && Wiel.Ring.pace>.98 && !InMenu() && Still(); }); }
        // Where it cannot be the button does what it does there: it closes that screen, or nothing.
        struct FNot { const TCHAR* Name; TFunction<void()> Opens; TFunction<bool()> There; };
        const TArray<FNot> Nots={{TEXT("kaart"),[=] { Tap(K::M); },[this] { return bMap; }},{TEXT("garage"),[=] { Tap(K::G); },[this] { return bGarage; }},{TEXT("kleren"),[=] { Tap(K::V); },[this] { return bDress; }},
            {TEXT("pauze"),[=] { Tap(K::Escape); },[this] { return bHelp; }},{TEXT("voor papa"),[=,this] { PapaOpen(true); },[this] { return bPapa; }}};
        for(const FNot& Each:Nots) for(const bool bTab:{true,false}) { const auto Opens=Each.Opens; const auto There=Each.There; Then(FString(TEXT("het wiel niet over: "))+Each.Name+(bTab?TEXT(" (Tab)"):TEXT(" (touchpad)")),2.4,[=,this](double T,bool F) {
                if(F) { Afoot(); bOpened=bPicked=false; } if(At(T,.3)) Opens(); if(At(T,1.3)) bOpened=There(); if(At(T,1.4)) Tap(bTab?K::Tab:Touch); bPicked|=T>1.4 && Wiel.Ring.open;
            },[=,this] { return bOpened && !bPicked && !There() && !InMenu(); }); }
        Then(TEXT("bij de start van een race: niets, en na groen wel"),9.,[=,this](double T,bool F) {
            if(F) { Clean(); bOpened=bPicked=false; Contest.Begin(Game,Arena::Oval,2,.3); } if(At(T,.6)) { bPicked=Contest.Holding(); Tap(Touch); } bOpened|=Contest.Holding() && Wiel.Ring.open;
            if(!Contest.Holding() && T>7.4 && T<7.45) Tap(Touch); if(At(T,8.2)) { bPicked&=Wiel.Ring.open; Tap(K::Gamepad_FaceButton_Right); }
        },[=,this] { return bPicked && !bOpened && !Wiel.Busy(); });
        // The arrow to the right: the map once more, and after three things put down the toy box.
        Then(TEXT("pijl naar rechts: nog een keer de kaart"),3.2,[=,this](double T,bool F) { if(F) { Afoot(); bOpened=false; } if(At(T,.3)) Tap(Touch); if(At(T,.5)) { Push(K::Gamepad_LeftX,.7); Push(K::Gamepad_LeftY,.7); } if(At(T,.8)) Tap(K::Gamepad_FaceButton_Bottom); if(At(T,1.)) { Push(K::Gamepad_LeftX,0.); Push(K::Gamepad_LeftY,0.); }
            if(At(T,1.6)) { bOpened=bMap; Tap(K::Gamepad_FaceButton_Right); } if(At(T,2.2)) { bOpened&=!InMenu(); Tap(K::Gamepad_DPad_Right); } },[this] { return bOpened && bMap; });
        // Never the toy box or the pencil: he built and drew a moment ago, or stands beside the box of the playground, and presses the arrow ten times.
        struct FBusy { const TCHAR* Name; FKey Out; bool bBy; }; const TArray<FBusy> Busies={{TEXT("na het bouwen"),K::B,false},{TEXT("na het tekenen"),K::P,false},{TEXT("naast de speelgoedkist van de speelplek"),K::Invalid,true}};
        for(const FBusy& Each:Busies) { const FKey Out=Each.Out; const bool bBy=Each.bBy; Then(FString(TEXT("pijl naar rechts, tien keer, "))+Each.Name+TEXT(": niets"),7.,[=,this](double T,bool F) {
                if(F) { Afoot(); bOpened=bBy; bPicked=false; if(bBy) { const build::Stand& By=build::Stands[1]; Pose P; P.x=By.x+3.; P.y=By.y; P.z=Surface(P.x,P.y); P.yaw=By.yaw; Game.fleet[Foot]=P; ViewYaw=P.yaw; UpdateWorld(0.); } }
                if(Out.IsValid()) { if(At(T,.3)) Tap(Out); if(Out==K::B) { for(int k=0;k<3;k++) if(At(T,1.2+k*.4)) Tap(K::Gamepad_FaceButton_Bottom); } else { if(At(T,1.)) Push(K::Gamepad_RightTriggerAxis,1.); if(At(T,2.2)) Push(K::Gamepad_RightTriggerAxis,0.); }
                    if(At(T,2.6)) { bOpened=Out==K::B?Game.toybox.open:Game.pencil.open; Tap(K::Gamepad_FaceButton_Right); } }
                if(T>3.2) { bPicked|=Game.toybox.open||Game.pencil.open||InMenu()||Wiel.Busy(); for(int k=0;k<10;k++) if(At(T,3.4+k*.3)) Tap(K::Gamepad_DPad_Right); }
            },[=] { return bOpened && !bPicked; }); }
        // The garage: one press of the arrow up, wherever he is, and it is there in the next pictures. Then the circle, and he is where he was.
        for(const FFrom& Each:Froms) { const auto Sets=Each.Sets; const FString Name=Each.Name; Then(FString(TEXT("garage meteen onder pijltje omhoog: "))+Each.Name,4.,[=,this](double T,bool F) {
                if(F) { Sets(); bOpened=bPicked=false; Began=99.; } if(At(T,2.)) Tap(K::Gamepad_DPad_Up); if(T>=2. && bGarage && Began>90.) { Began=T-2.; bOpened=true; UE_LOG(LogTemp,Display,TEXT("HAND_GOOD   %s: garage na %.2f s"),*Name,Began); } if(At(T,3.2)) Tap(K::Gamepad_FaceButton_Right);
            },[=,this] { return bOpened && Began<.15 && !InMenu(); }); }
    };
    const auto Sky1=[&] {
        using K=EKeys; static int Good1=0,At1=0; static bool bThere=false; static double Waited=0.; const FKey Touch=bank::Touch();
        static const TCHAR* Hands1[]={TEXT("controller"),TEXT("pijltjes en Enter"),TEXT("muis")};
        for(int Hand=0;Hand<3;Hand++) Then(FString(TEXT("weer en tijd, alle elf plaatjes: "))+Hands1[Hand],24.,[=,this](double T,bool F) {
            if(F) { Afoot(); Good1=At1=0; bThere=false; Waited=0.; } if(At(T,.2)) Tap(Hand?K::Tab:Touch); if(At(T,.4)) { WielShut(); Control None; WielDo(wiel::Weer,None); bPad=Hand==0; }
            if(T<1. || At1>10 || !Wiel.bSky) return; const double Step1=1./30.;
            if(bThere) { Waited+=Step1; if(Waited<1.5) return;
                const Weather& W=Game.weather; const bool Xmas=Game.kerst.Dressed(); static bool bXmas=false; const bool Ok=At1<6?SkyNow()==At1:At1<10?W.warp<0. && int(W.Part())==At1-6:Xmas!=bXmas || Waited>1.; bXmas=Xmas;
                Good1+=Ok; if(!Ok) UE_LOG(LogTemp,Error,TEXT("HAND_FAIL   plaatje %d deed niets: weer %d, %.1f uur, onderweg naar %.1f"),At1,int(W.now),W.hour,W.warp); bThere=false; Waited=0.; ++At1; return; }
            if(int(FMath::RoundToInt(T*30.))%5) return; const FZone* Zone=Zones.FindByPredicate([](const FZone& Q) { return Q.Act==EAct::Lucht && Q.Value==At1; }); if(!Zone) return;
            if(Hand==2) { if(Zone->Area.IsInside(Pointer)) { bThere=true; Tap(K::LeftMouseButton); } else MouseTo(Zone->Area.GetCenter()); }
            else if(Nearer(EAct::Lucht,At1,Hand==1)) { bThere=true; Tap(Hand==1?K::Enter:K::Gamepad_FaceButton_Bottom); }
        },[=,this] { return Good1==11 && Wiel.bSky; });
        Then(TEXT("weer: rondje, en hij speelt verder"),1.,[=,this](double T,bool) { if(At(T,.2)) Tap(K::Gamepad_FaceButton_Right); },[this] { return !Wiel.Busy() && !InMenu(); });
        for(const bool bEsc:{true,false}) Then(bEsc?TEXT("weer: Esc"):TEXT("weer: klik ernaast"),1.6,[=,this](double T,bool F) { if(F) { Afoot(); Control None; WielDo(wiel::Weer,None); } if(!bEsc && At(T,.6)) MouseTo(Desk*FVector2D(.5,.2)); if(At(T,1.)) { bThere=Wiel.bSky; Tap(bEsc?K::Escape:K::LeftMouseButton); } },[=,this] { return bThere && !Wiel.Busy() && !InMenu(); });
        Then(TEXT("T en N doen wat ze deden, ook hier"),3.4,[=,this](double T,bool F) { if(F) { Afoot(); At1=int(Game.weather.now); Control None; WielDo(wiel::Weer,None); } if(At(T,.5)) Tap(K::T); if(At(T,1.)) bThere=int(Game.weather.now)!=At1; if(At(T,1.1)) Waited=Game.weather.hour; if(At(T,1.2)) Tap(K::N); },[=,this] { return bThere && Wiel.bSky && FMath::Abs(Game.weather.hour-Waited)>.5; });
    };
    const auto Pause1=[&] {
        using K=EKeys; static bool bThere=false,bWas=false; static double Since=0.,Most=0.;
        struct FTo { const TCHAR* Name; EAct Act; double Holds; TFunction<bool()> Good; };
        const TArray<FTo> To={{TEXT("verder"),EAct::Resume,0.,[this] { return !InMenu(); }},{TEXT("wie speelt er"),EAct::Wie,0.,[this] { return bWie && !bHelp && Wie->Page==FWieScherm::EPage::Cards; }},{TEXT("verhaal"),EAct::Story,0.,[this] { return !InMenu() && Saga.resting!=bWas; }},
            {TEXT("het tandwiel, twee tellen"),EAct::Papa,2.3,[this] { return bPapa && !bHelp; }},{TEXT("het tandwiel, een tel is te kort"),EAct::Papa,1.,[this] { return bHelp && !bPapa && Most>.4; }},{TEXT("stoppen, te kort"),EAct::Quit,.7,[this] { return bHelp && Most>.5 && Wiel.Off==0.; }}};
        static const TCHAR* Hands1[]={TEXT("controller"),TEXT("pijltjes en Enter"),TEXT("muis")};
        for(int Hand=0;Hand<3;Hand++) for(const FTo& Each:To) { const EAct Act=Each.Act; const double Holds=Each.Holds; Then(FString::Printf(TEXT("pauze, %s: %s"),Hands1[Hand],Each.Name),6.4,[=,this](double T,bool F) {
                if(F) { Afoot(); Players(Act==EAct::Wie); bThere=false; Most=0.; bWas=Saga.resting; } if(At(T,.2)) Tap(Hand?K::Escape:K::Gamepad_Special_Right); Most=FMath::Max(Most,FMath::Max(Wiel.Gear,Wiel.Off));
                const FKey Yes1=Hand==0?K::Gamepad_FaceButton_Bottom:Hand==1?K::Enter:K::LeftMouseButton;
                if(bThere) { if(Holds>0. && T>=Since+Holds) Hold(Yes1,false); return; }
                if(!bHelp || T<.6 || int(FMath::RoundToInt(T*30.))%5) return;
                const FZone* Zone=Zones.FindByPredicate([&](const FZone& Q) { return Q.Act==Act; }); if(!Zone) return; bool bOn=false;
                if(Hand==2) { bOn=Zone->Area.IsInside(Pointer); if(!bOn) MouseTo(Zone->Area.GetCenter()); } else if(Hand==1 && !Wiel.bKeys) Tap(K::Right); else bOn=Nearer(Act,0,Hand==1);
                if(bOn) { bThere=true; Since=T; if(Holds>0.) Hold(Yes1,true); else Tap(Yes1); }
            },[=,Good=Each.Good] { return bThere && Good(); }); }
        Then(TEXT("pauze: options sluit hem weer"),1.4,[=,this](double T,bool F) { if(F) { Afoot(); bThere=false; } if(At(T,.2)) Tap(K::Gamepad_Special_Right); if(At(T,.7)) bThere=bHelp; if(At(T,.8)) Tap(K::Gamepad_Special_Right); },[this] { return bThere && !InMenu(); });
        for(const FKey& Key:{K::Escape,K::RightMouseButton,K::Gamepad_FaceButton_Right}) Then(TEXT("wie speelt er: weg met ")+Key.ToString(),1.6,[=,this](double T,bool F) { if(F) { Afoot(); Players(true); WieSpeelt(); bThere=false; } if(At(T,.8)) { bThere=bWie && InMenu(); Tap(Key); } },[=,this] { return bThere && !bWie && !InMenu(); });
        // Deeper in, two pages away from the cards: held, the circle brings him back to the world and not one page back.
        Then(TEXT("wie speelt er: rondje vasthouden bij de gezichten"),3.4,[=,this](double T,bool F) { if(F) { Afoot(); Players(true); WieSpeelt(); Wie->Page=FWieScherm::EPage::Colours; Wie->PageAge=0.; bThere=false; } if(At(T,.6)) { bThere=bWie; Hold(K::Gamepad_FaceButton_Right,true); } if(At(T,2.6)) Hold(K::Gamepad_FaceButton_Right,false); },[=,this] { return bThere && !bWie && !InMenu(); });
        // The keys that the old pause had: whoever knows them finds everything where it was.
        struct FKeyed { FKey Key; const TCHAR* Name; TFunction<bool()> Good; };
        const TArray<FKeyed> Keyed={{K::G,TEXT("G"),[this] { return bGarage; }},{K::M,TEXT("M"),[this] { return bMap; }},{K::V,TEXT("V"),[this] { return bDress; }},{K::I,TEXT("I"),[this] { return !InMenu() && Game.kerst.Dressed()!=bWas; }},{K::T,TEXT("T"),[this] { return !InMenu(); }},{K::N,TEXT("N"),[this] { return !InMenu(); }}};
        for(const FKeyed& Each:Keyed) { const FKey Key=Each.Key; Then(FString(TEXT("pauze, toets "))+Each.Name,2.,[=,this](double T,bool F) { if(F) { Afoot(); bWas=Game.kerst.Dressed(); } if(At(T,.2)) Tap(K::Escape); if(At(T,.8)) Tap(Key); },Each.Good); }
    };
    const auto Papa1=[&] {
        using K=EKeys; static int Good1=0,Option=0,Was=0; static bool bThere=false; static double Waited=0.; static const int Many[]={3,3,3,2,2,3,5,2,2,2};
        static const TCHAR* Names[]={TEXT("stem"),TEXT("muziek"),TEXT("kijksnelheid"),TEXT("helpende hand"),TEXT("gevoel van het rijden"),TEXT("plaatjes van knoppen"),TEXT("beeld"),TEXT("taal"),TEXT("pijlen op de weg"),TEXT("van binnen of van buiten")};
        for(int Row1=0;Row1<int(UE_ARRAY_COUNT(Many));Row1++) Then(FString(TEXT("voor papa: "))+Names[Row1],Many[Row1]*2.6+3.4,[=,this](double T,bool F) {
            if(F) { Clean(); if(Row1==9) { Game.SetActiveForTest(Rally); UpdateWorld(0.); } if(Row1==6) grafiek::Begin(int(Desk.X),int(Desk.Y),true); PapaOpen(true); Good1=0; Option=0; bThere=false; Waited=0.; Was=PapaNow(Row1); bPad=true; Tap(K::Gamepad_DPad_Down); }
            // All of them one by one, and at last the one it was.
            if(T<.6 || Option>Many[Row1] || !bPapa) return; const int Wants1=Option==Many[Row1]?Was:Option;
            if(bThere) { Waited+=Frame; if(Waited<.35) return; const bool Ok=PapaNow(Row1)==Wants1; Good1+=Ok; if(!Ok) UE_LOG(LogTemp,Error,TEXT("HAND_FAIL   rij %d keuze %d werd %d"),Row1,Wants1,PapaNow(Row1)); bThere=false; Waited=0.; ++Option; return; }
            if(int(FMath::RoundToInt(T*30.))%4==0 && Nearer(EAct::PapaRij,Row1*16+Wants1,false)) { bThere=true; Tap(K::Gamepad_FaceButton_Bottom); }
        },[=,this] { return Good1==Many[Row1]+1 && PapaNow(Row1)==Was && bPapa; });
        Then(TEXT("voor papa: alle knoppen, rondje, rondje"),4.6,[=,this](double T,bool F) { if(F) { Clean(); PapaOpen(true); bPad=true; Good1=0; bThere=false; } if(T>.5 && T<2.6 && !bThere && int(FMath::RoundToInt(T*30.))%4==0 && Nearer(EAct::PapaDoe,0,false)) { bThere=true; Tap(K::Gamepad_FaceButton_Bottom); }
            if(At(T,3.)) { Good1+=Wiel.Page==1; Tap(K::Gamepad_FaceButton_Right); } if(At(T,3.6)) { Good1+=bPapa && Wiel.Page==0; Tap(K::Gamepad_FaceButton_Right); } },[=,this] { return bThere && Good1==2 && !InMenu(); });
        Then(TEXT("voor papa: opnieuw, een tik doet niets"),4.,[=,this](double T,bool F) { if(F) { Clean(); PapaOpen(true); bPad=true; bThere=false; Game.records[Jump]=99.; } if(T>.5 && !bThere && int(FMath::RoundToInt(T*30.))%4==0 && Nearer(EAct::PapaDoe,3,false)) { bThere=true; Tap(K::Gamepad_FaceButton_Bottom); } },[=,this] { return bThere && bPapa && Game.records[Jump]==99.; });
        Then(TEXT("voor papa: opnieuw, vasthouden wel"),2.4,[=,this](double T,bool F) { if(F) Hold(K::Gamepad_FaceButton_Bottom,true); if(At(T,2.)) Hold(K::Gamepad_FaceButton_Bottom,false); },[=,this] { return !InMenu() && Game.records[Jump]==0.; });
        Then(TEXT("voor papa: spelers, en rondje terug"),4.6,[=,this](double T,bool F) {
            if(F) { Clean(); Players(true); PapaOpen(true); bPad=true; bThere=false; Waited=0.; } if(bWie) { Waited+=Frame; bThere=Wie->Page==FWieScherm::EPage::Lijst; if(Waited>.8 && Waited<.8+Frame*1.5) Tap(K::Gamepad_FaceButton_Right); return; }
            if(T>.5 && !bThere && int(FMath::RoundToInt(T*30.))%4==0 && Nearer(EAct::PapaDoe,1,false)) Tap(K::Gamepad_FaceButton_Bottom); },[=,this] { return bThere && !bWie && bPapa; });
        Then(TEXT("voor papa: rondje vasthouden"),2.4,[=,this](double T,bool F) { if(F) { Clean(); PapaOpen(true); Wiel.Page=1; } if(At(T,.4)) Hold(K::Gamepad_FaceButton_Right,true); if(At(T,2.)) Hold(K::Gamepad_FaceButton_Right,false); },[this] { return !InMenu(); });
        for(const FKey& Key:{K::Escape,K::RightMouseButton,K::Gamepad_Special_Right,K::F1}) Then(TEXT("voor papa: weg met ")+Key.ToString(),1.4,[=,this](double T,bool F) { if(F) { Clean(); PapaOpen(true); bThere=false; } if(At(T,.6)) { bThere=bPapa; Tap(Key); } },[=,this] { return bThere && !InMenu(); });
    };
    // Three hundred buttons in a minute, whatever comes, with the stick and the mouse all over the place. Then once the circle, held: he stands in the world and everything works.
    const auto Wild1=[&] {
        using K=EKeys; static FRandomStream Dice; static FKey Kept1; static double Until=0.,X=0.,Y=0.; static int Pressed=0,Opened=0; static bool bWas=false,bOpened=false; const FKey Touch=bank::Touch();
        int Zaad=0; FParse::Value(FCommandLine::Get(),TEXT("HandZaad="),Zaad);
        static const TArray<FKey> Boards={K::A,K::B,K::C,K::D,K::E,K::F,K::G,K::H,K::I,K::J,K::K,K::L,K::M,K::N,K::O,K::P,K::Q,K::R,K::S,K::T,K::V,K::W,K::X,K::Y,K::Z,K::One,K::Two,K::Three,K::Tab,K::Tab,K::Tab,K::Escape,K::Escape,K::Enter,K::SpaceBar,K::Up,K::Down,K::Left,K::Right,K::LeftShift,K::LeftMouseButton,K::LeftMouseButton,K::RightMouseButton,K::MouseScrollUp,K::MouseScrollDown,K::F1};
        static const TArray<FKey> Pads={K::Gamepad_FaceButton_Bottom,K::Gamepad_FaceButton_Right,K::Gamepad_FaceButton_Left,K::Gamepad_FaceButton_Top,K::Gamepad_LeftShoulder,K::Gamepad_RightShoulder,K::Gamepad_LeftThumbstick,K::Gamepad_RightThumbstick,K::Gamepad_DPad_Up,K::Gamepad_DPad_Down,K::Gamepad_DPad_Left,K::Gamepad_DPad_Right,K::Gamepad_Special_Right,K::Gamepad_Special_Left};
        for(int Round=0;Round<3;Round++) {
            static const TCHAR* Which[]={TEXT("controller"),TEXT("toetsen en muis"),TEXT("alles door elkaar")};
            Then(FString(TEXT("wild: driehonderd knoppen, "))+Which[Round],61.5,[=,this](double T,bool F) {
                if(F) { Afoot(); Dice.Initialize(8101+Zaad*97+Round*13); Pressed=Opened=0; Until=0.; Kept1=K::Invalid; bWas=false; }
                Opened+=Wiel.Ring.open && !bWas; bWas=Wiel.Ring.open;
                if(T>60.) { if(Kept1.IsValid()) Hold(Kept1,false); for(auto& Each:Sticks) Each.Value=0.f; return; }
                if(Kept1.IsValid() && T>=Until) { Hold(Kept1,false); Kept1=K::Invalid; }
                if(int(FMath::RoundToInt(T*30.))%6==0 && !Kept1.IsValid()) {
                    const bool bBoard=Round==1 || (Round==2 && Dice.FRand()<.5f); FKey Key=bBoard?Boards[Dice.RandHelper(Boards.Num())]:Dice.FRand()<.2f?Touch:Pads[Dice.RandHelper(Pads.Num())]; ++Pressed;
                    // One in six he keeps down for a while; never as long as saying good night takes.
                    if(Dice.FRand()<.17f) { Kept1=Key; Until=T+Dice.FRandRange(.2f,.8f); Hold(Key,true); } else if(!Down.Contains(Key)) Tap(Key);
                }
                if(int(FMath::RoundToInt(T*30.))%9==0) {
                    if(Round!=1) { const float A=Dice.FRandRange(0.f,6.28f),Much=Dice.FRand()<.4f?0.f:1.f; const bool bLeft=Dice.FRand()<.6f; Push(bLeft?K::Gamepad_LeftX:K::Gamepad_RightX,Much*FMath::Cos(A)); Push(bLeft?K::Gamepad_LeftY:K::Gamepad_RightY,Much*FMath::Sin(A)); }
                    if(Round!=1 && Dice.FRand()<.3f) Push(Dice.FRand()<.5f?K::Gamepad_RightTriggerAxis:K::Gamepad_LeftTriggerAxis,Dice.FRand()<.5f?0.:1.);
                    if(Round!=0) MouseTo(FVector2D(Dice.FRandRange(0.f,1.f)*Desk.X,Dice.FRandRange(0.f,1.f)*Desk.Y));
                }
            },[=,this] { const Pose& P=Game.Player(); UE_LOG(LogTemp,Display,TEXT("HAND_GOOD   %d knoppen, het wiel ging %d keer open"),Pressed,Opened); return Pressed>200 && FMath::IsFinite(P.x+P.y+P.z+ViewYaw+ViewPitch); });
            Then(TEXT("wild: rondje vasthouden, en hij staat in de wereld"),3.,[=](double T,bool F) { if(F) { for(const FKey& Key:TArray<FKey>(Down.Array())) Hold(Key,false); for(auto& Each:Sticks) Each.Value=0.f; } if(At(T,.3)) Hold(K::Gamepad_FaceButton_Right,true); if(At(T,2.)) Hold(K::Gamepad_FaceButton_Right,false); },[this] { return !InMenu() && !Wiel.Busy() && LaunchCam<0.; });
            Then(TEXT("wild: daarna werkt het wiel, de pauze en de garage"),5.,[=,this](double T,bool F) {
                if(F) { bOpened=true; Contest.Quit(Game); } if(At(T,.3)) Tap(Touch); if(At(T,.8)) { bOpened&=Wiel.Ring.open; Tap(K::Gamepad_FaceButton_Right); } if(At(T,1.4)) { bOpened&=!Wiel.Busy() && !InMenu(); Tap(K::Gamepad_Special_Right); }
                if(At(T,2.)) { bOpened&=bHelp; Tap(K::Gamepad_FaceButton_Right); } if(At(T,2.6)) { bOpened&=!InMenu(); Tap(K::Gamepad_DPad_Up); } if(At(T,3.6)) { bOpened&=bGarage; Tap(K::Gamepad_FaceButton_Right); }
            },[=,this] { return bOpened && !InMenu(); });
            Then(TEXT("wild: en hij loopt"),3.,[=,this](double T,bool F) { if(F) { const Weather Kept2=Game.weather; Afoot(); Game.weather=Kept2; X=Game.Player().x; Y=Game.Player().y; } if(At(T,.3)) Push(K::Gamepad_LeftY,1.); if(At(T,2.9)) Push(K::Gamepad_LeftY,0.); },[=,this] { return std::hypot(Game.Player().x-X,Game.Player().y-Y)>2.; });
        }
    };
    if(Part.IsEmpty() || Part==TEXT("garage")) Garage1();
    if(Part.IsEmpty() || Part==TEXT("knoppen")) Buttons();
    if(Part.IsEmpty() || Part==TEXT("wiel")) Wheel1();
    if(Part.IsEmpty() || Part==TEXT("weer")) Sky1();
    if(Part.IsEmpty() || Part==TEXT("pauze")) Pause1();
    if(Part.IsEmpty() || Part==TEXT("papa")) Papa1();
    if(Part.IsEmpty() || Part==TEXT("wild")) Wild1();

    if(Part.IsEmpty() || Part==TEXT("potlood")) Pencil1();
#include "IslandHandBlok.inl"
#include "IslandHandHeld.inl"

    // What stands in the picture for whoever holds the keyboard, and for whoever holds a controller of the PlayStation 5: nobody presses anything wrong here, it is to look at.
    const auto Pictures=[&] {
        using K=EKeys;
        struct FScene { const TCHAR* Name; FKey Keys,Pad; int Ride; };
        static const TArray<FScene> Scenes={{TEXT("naast-auto"),EKeys::Invalid,EKeys::Invalid,0},{TEXT("in-auto"),EKeys::E,EKeys::Gamepad_FaceButton_Top,1},{TEXT("pauze"),EKeys::Escape,EKeys::Gamepad_Special_Right,0},{TEXT("wiel"),EKeys::Tab,bank::Touch(),0},{TEXT("kaart"),EKeys::M,EKeys::M,0},
            {TEXT("garage"),EKeys::G,EKeys::Gamepad_DPad_Up,0},{TEXT("speelgoed"),EKeys::B,EKeys::B,0},{TEXT("potlood"),EKeys::P,EKeys::P,0},
            {TEXT("naast-dier"),EKeys::Invalid,EKeys::Invalid,0},{TEXT("naast-deur"),EKeys::Invalid,EKeys::Invalid,0}};
        for(const int Sort:{0,3}) for(const FScene& Each:Scenes) {
            const FKey Do=Sort?Each.Pad:Each.Keys; const FString Name=FString(Each.Name)+(Sort?TEXT("-ps5"):TEXT("-toetsen")); const bool bWheel=!FCString::Strcmp(Each.Name,TEXT("wiel"));
            Then(TEXT("foto ")+Name,2.6,[=,this](double T,bool F) {
                if(Sort) bank::Pretend(Sort);
                if(F) { Clean(); Pose P=Game.fleet[Rally]; const double Off=Game.Ride(Rally).width*.5+1.; P.x-=FMath::Sin(P.yaw)*Off; P.y+=FMath::Cos(P.yaw)*Off; P.speed=0.; Game.fleet[Foot]=P; ViewYaw=P.yaw; UpdateWorld(0.); }
                if(F && Name.StartsWith(TEXT("naast-dier"))) { Afoot(); const Pose He=Game.Player(); Game.dieren.PutForTest(0,He.x+1.6*FMath::Cos(He.yaw+1.57),He.y+1.6*FMath::Sin(He.yaw+1.57),He.yaw,Game); UpdateWorld(0.); }
                if(F && Name.StartsWith(TEXT("naast-deur"))) Stand("garage");
                if(At(T,.6)) { if(Do.IsValid()) Tap(Do); }
                if(bWheel && At(T,1.4)) Tap(Sort?K::Gamepad_DPad_Right:K::Right);
                if(At(T,1.)) bPad=Sort>0;
                if(At(T,2.2)) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/TEXT("hand")/(Name+TEXT(".png")),true,false);
            },[] { return true; });
        }
    };
    if(Part==TEXT("beelden")) Pictures();
    // Every way into and out of the pencil, the toy box and the other screens, and the camera never jumps (-IslandDoos measures: WESTHAVEN_SPRONG says which picture).
    const auto Calm=[&] {
        using K=EKeys;
        const auto Field=[=,this](double Pitch=-.146) { Clean(); Game.pencil.Read(Game,""); Pose P; P.x=at::VX(-250.); P.y=at::VY(0.); P.z=Surface(P.x,P.y); P.yaw=0.; Game.fleet[Foot]=P; ViewYaw=0.; ViewPitch=Pitch; UpdateWorld(0.); };
        const auto Car=[=,this] { Field(); Pose P=Game.fleet[Foot]; Game.fleet[Rally]=P; const double Off=Game.Ride(Rally).width*.5+1.; P.y+=Off; Game.fleet[Foot]=P; UpdateWorld(0.); };
        struct FDo { double When; FKey Key; int How; };              // How: 0 a tap, 1 down, 2 up
        const auto Way=[&](const TCHAR* Name,double Life,int Where,TArray<FDo> Keys,TFunction<void(double)> More=nullptr) {
            Then(FString(TEXT("beeld: "))+Name,Life,[=,this](double T,bool F) {
                if(F) { if(Where==0) Field(); else if(Where==1) Car(); else if(Where==2) { Clean(); Stand("garage"); } else if(Where==3) { Clean(); Stand("kleedkast"); } }
                if(At(T,.2)) doos::Jumps=0;
                for(const FDo& D:Keys) if(At(T,D.When)) { if(D.How==0) Tap(D.Key); else Hold(D.Key,D.How==1); }
                if(More) More(T); },[this] { return doos::Jumps==0 && !InMenu(); });
        };
        if(FParse::Param(FCommandLine::Get(),TEXT("HandHalf"))) Then(TEXT("beeld: een half scherm"),2.,[](double,bool F) { if(F) FSystemResolution::RequestResolutionChange(1720,1440,EWindowMode::Windowed); },[] { return true; });
        const FKey Touch=bank::Touch();
        Way(TEXT("P, Esc"),4.5,0,{{.4,K::P,0},{2.4,K::Escape,0}});
        Way(TEXT("P, P"),4.5,0,{{.4,K::P,0},{2.4,K::P,0}});
        Way(TEXT("P, rondje"),4.5,0,{{.4,K::P,0},{2.4,K::Gamepad_FaceButton_Right,0}});
        // The wheel: the stick to a picture and the cross, as he would. Which: to the right and up.
        const auto Pick=[=](double From,double X,double Y) { return [=](double T) { if(At(T,From)) { Push(K::Gamepad_LeftX,X); Push(K::Gamepad_LeftY,Y); } if(At(T,From+.4)) Tap(K::Gamepad_FaceButton_Bottom); if(At(T,From+.6)) { Push(K::Gamepad_LeftX,0.); Push(K::Gamepad_LeftY,0.); } }; };
        Way(TEXT("het wiel, potlood, rondje"),6.,0,{{.4,Touch,0},{3.6,K::Gamepad_FaceButton_Right,0}},Pick(.7,.7,-.7));
        Way(TEXT("het wiel, speelgoed, rondje"),5.,0,{{.4,Touch,0},{3.,K::Gamepad_FaceButton_Right,0}},Pick(.7,.9,0.));
        Way(TEXT("het wiel, kaart, rondje"),4.,0,{{.4,Touch,0},{2.4,K::Gamepad_FaceButton_Right,0}},Pick(.7,.7,.7));
        Way(TEXT("het wiel over het potlood, en toch niets"),6.,0,{{.4,K::P,0},{2.,K::Tab,0},{3.2,K::Escape,0},{4.4,K::P,0}});
        Way(TEXT("het wiel terwijl het beeld omhoog gaat"),6.,0,{{.4,K::P,0},{.7,K::Tab,0},{2.4,K::Tab,0},{4.4,K::P,0}});
        Way(TEXT("pijl omhoog: garage, rondje"),3.6,0,{{.4,K::Gamepad_DPad_Up,0},{1.8,K::Gamepad_FaceButton_Right,0}});
        Way(TEXT("voor papa, Esc"),3.,0,{{1.6,K::Escape,0}},[=,this](double T) { if(At(T,.4)) PapaOpen(true); });
        Way(TEXT("P, Esc na een halve seconde, en weer P"),4.,0,{{.4,K::P,0},{.9,K::Escape,0},{1.2,K::P,0},{1.4,K::Escape,0},{1.6,K::P,0},{2.6,K::P,0}});
        Way(TEXT("P, speelgoed, potlood, speelgoed, Esc"),7.,0,{{.4,K::P,0},{2.,K::B,0},{3.2,K::P,0},{4.6,K::B,0},{5.6,K::Escape,0}});
        Way(TEXT("speelgoed, Esc, speelgoed, rondje"),4.6,0,{{.4,K::B,0},{1.4,K::Escape,0},{2.4,K::B,0},{3.4,K::Gamepad_FaceButton_Right,0}});
        Way(TEXT("P, wiel, plaatjes, Esc"),5.,0,{{.4,K::P,0},{1.6,K::MouseScrollDown,0},{1.9,K::MouseScrollDown,0},{2.2,K::MouseScrollUp,0},{2.6,K::Five,0},{3.,K::Escape,0}});
        const auto Drag=[this](double T) { Pointer=FVector2D(Desk.X*(.4+.2*FMath::Clamp((T-1.6)/1.6,0.,1.)),Desk.Y*.58); };
        Way(TEXT("een lijn half getekend, Esc"),6.,0,{{.4,K::P,0},{1.6,K::LeftMouseButton,1},{2.6,K::Escape,0},{3.4,K::LeftMouseButton,2}},Drag);
        Way(TEXT("een lijn getekend, meteen P"),7.,0,{{.4,K::P,0},{1.6,K::LeftMouseButton,1},{3.3,K::LeftMouseButton,2},{3.4,K::P,0}},Drag);
        Way(TEXT("meteen na P tekenen, en Esc"),6.,0,{{.4,K::P,0},{.6,K::LeftMouseButton,1},{2.6,K::LeftMouseButton,2},{3.6,K::Escape,0}},Drag);
        Way(TEXT("een heuvel getekend, eromheen kijken, Esc"),8.,0,{{.4,K::P,0},{1.2,K::Six,0},{1.6,K::LeftMouseButton,1},{3.3,K::LeftMouseButton,2},{6.6,K::Escape,0}},[=](double T) { Drag(T); if(At(T,3.8)) Push(K::Gamepad_RightX,.6); if(At(T,6.2)) Push(K::Gamepad_RightX,0.); });
        Way(TEXT("lopend: P, en lopend weer weg"),6.,0,{{.2,K::W,1},{.8,K::P,0},{3.,K::Escape,0},{5.4,K::W,2}});
        Way(TEXT("rennend heen en terug met het potlood"),7.,0,{{.2,K::LeftShift,1},{.2,K::W,1},{.8,K::P,0},{2.4,K::W,2},{2.4,K::S,1},{4.,K::S,2},{4.,K::A,1},{5.2,K::P,0},{6.4,K::A,2},{6.4,K::LeftShift,2}});
        Way(TEXT("P, instappen, uitstappen, Esc"),8.,1,{{.4,K::P,0},{2.2,K::E,0},{4.6,K::E,0},{6.6,K::Escape,0}});
        Way(TEXT("P, instappen terwijl het beeld omhoog gaat"),4.5,1,{{.4,K::P,0},{.8,K::E,0}});
        Way(TEXT("in de auto: P, P"),6.,1,{{.4,K::E,0},{2.,K::P,0},{4.,K::P,0}});
        Way(TEXT("in de auto: speelgoed, rondje"),6.,1,{{.4,K::E,0},{2.,K::B,0},{4.,K::Gamepad_FaceButton_Right,0}});
        Way(TEXT("eigen ogen: P, Esc, en weer van achteren"),7.5,0,{{.4,K::Q,0},{1.6,K::P,0},{3.2,K::Escape,0},{4.2,K::P,0},{5.,K::P,0},{5.2,K::Q,0}});
        Way(TEXT("P, dan meteen eigen ogen"),7.,0,{{.4,K::P,0},{2.,K::P,0},{2.1,K::Q,0},{4.,K::Q,0},{4.1,K::P,0},{5.6,K::P,0}});
        Way(TEXT("eigen ogen: speelgoed, Esc"),6.,0,{{.4,K::Q,0},{1.6,K::B,0},{3.,K::Escape,0},{4.4,K::Q,0}});
        Way(TEXT("P, kaart en terug, Esc"),6.,0,{{.4,K::P,0},{2.,K::M,0},{3.,K::M,0},{4.4,K::Escape,0},{5.4,K::Escape,0},{5.7,K::Escape,0}});
        Way(TEXT("P, options, rondje, rondje"),6.,0,{{.4,K::P,0},{2.,K::Gamepad_Special_Right,0},{3.,K::Gamepad_FaceButton_Right,0},{4.4,K::Gamepad_FaceButton_Right,0}});
        Way(TEXT("P, garage en terug, Esc"),6.6,0,{{.4,K::P,0},{2.,K::G,0},{3.4,K::Escape,0},{5.,K::Escape,0}});
        Way(TEXT("kaart, terug"),3.,0,{{.4,K::M,0},{1.6,K::M,0}});
        Way(TEXT("touchpad, rondje"),3.,0,{{.4,Touch,0},{1.6,K::Gamepad_FaceButton_Right,0}});
        Way(TEXT("pauze, Esc"),3.,0,{{.4,K::Escape,0},{1.6,K::Escape,0}});
        Way(TEXT("garage, Esc"),3.6,0,{{.4,K::G,0},{1.8,K::Escape,0}});
        Way(TEXT("garage in de auto, Esc"),5.,1,{{.4,K::E,0},{2.,K::G,0},{3.4,K::Escape,0}});
        Way(TEXT("garage, kiezen"),4.6,0,{{.4,K::G,0},{1.6,K::D,0},{2.4,K::E,0}});
        Way(TEXT("kleerkast, Esc"),4.,3,{{.6,K::E,0},{2.,K::Escape,0}});
        Way(TEXT("bij het huis: P, rondkijken langs de muren, Esc"),9.,2,{{.4,K::P,0},{7.,K::Escape,0}},[=](double T) { if(At(T,1.6)) Push(K::Gamepad_RightX,.5); if(At(T,6.4)) Push(K::Gamepad_RightX,0.); });
        Way(TEXT("bij het huis: lopen met het potlood"),8.,2,{{.4,K::P,0},{1.4,K::W,1},{3.,K::W,2},{3.,K::A,1},{4.6,K::A,2},{4.6,K::S,1},{6.2,K::S,2},{6.6,K::P,0}});
    };
    if(Part==TEXT("beeld")) Calm();
    if(Part==TEXT("oren")) Then(TEXT("luisteren op welke luidsprekers hij speelt (WESTHAVEN_EARS)"),9.,[=](double,bool F) { if(F) Clean(); },[] { return true; });

    if(Now>=Plan.Num()) {
        if(Now==Plan.Num()) { Clean(); ++Now; UE_LOG(LogTemp,Display,TEXT("%s %d of %d"),Fine==Plan.Num()?TEXT("HAND_PASS"):TEXT("HAND_FAIL"),Fine,Plan.Num()); FPlatformMisc::RequestExit(false); }
        return true;
    }
    const FHandStep Step=Plan[Now];
    Step.Do(Timer,First); Timer+=Frame;
    if(Timer>Step.Life) {
        const bool bGood=Step.Good(); Fine+=bGood;
        if(bGood) { UE_LOG(LogTemp,Display,TEXT("HAND_GOOD %d %s / %s"),Now,*Step.Name,*Is()); } else { UE_LOG(LogTemp,Error,TEXT("HAND_FAIL %d %s / %s"),Now,*Step.Name,*Is()); }
        ++Now; Timer=0.;
    }
    return true;
}
