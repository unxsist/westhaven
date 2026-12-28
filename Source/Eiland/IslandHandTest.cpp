// -IslandHand (with -IslandTest): the garage, the wardrobe and every other screen through the real controls, and whether he always gets out of them.
// Keys go in where those of the keyboard and the controller would (as RailTest does). A step that does not end as it should says HAND_FAIL and the
// next one begins from a clean start; at the end HAND_PASS <good> of <all>. -HandDeel=garage|knoppen|potlood plays one part.
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandPotloodShow.h"
#include "IslandBlokShow.h"
#include "IslandBlokWereld.h"
#include "IslandSamenBank.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"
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
    const auto Clean=[this,Hold] {
        for(const FKey& Key:TArray<FKey>(Down.Array())) Hold(Key,false);
        for(auto& Each:Sticks) Each.Value=0.f;
        Game.used=-1; if(bDress) CloseWardrobe(); if(bGarage) BrowseGarage(0.,0,0,false,false,true);
        bHelp=bMap=bSamen=bBrowse=bGarage=bDress=false; Game.toybox.open=false; Game.pencil.open=false;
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
    const auto Is=[this,Drawn] { return FString::Printf(TEXT("garage %d map %d pause %d clothes %d together %d toys %d pencil %d, ride %d model %d shelf %d used %d"),
        int(bGarage),int(bMap),int(bHelp),int(bDress),int(bSamen),int(Game.toybox.open),int(Game.pencil.open),int(Game.active),Game.model[Game.active],ShelfIndex,Game.used)+Drawn(); };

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
        Then(TEXT("touchpad: kaart, rondje: weg"),1.4,[=,this](double T,bool F) { if(F) { Foot1(); Gaze=0.; } if(At(T,.2)) Tap(Touch); if(At(T,.7)) Gaze=bMap; if(At(T,.8)) Tap(K::Gamepad_FaceButton_Right); },[this] { return Gaze>0. && !InMenu(); });
        Then(TEXT("touchpad: kaart, touchpad: weg"),1.4,[=,this](double T,bool F) { if(F) { Foot1(); Gaze=0.; } if(At(T,.2)) Tap(Touch); if(At(T,.7)) Gaze=bMap; if(At(T,.8)) Tap(Touch); },[this] { return Gaze>0. && !InMenu(); });
        Then(TEXT("options: pauze, kruisje: verder"),1.4,[=,this](double T,bool F) { if(F) { Foot1(); Gaze=0.; } if(At(T,.2)) Tap(K::Gamepad_Special_Right); if(At(T,.7)) Gaze=bHelp && Focus.Act==EAct::Resume; if(At(T,.8)) Tap(K::Gamepad_FaceButton_Bottom); },[this] { return Gaze>0. && !InMenu(); });
        // Every picture of the pause can be walked to, and does what it says.
        struct FTo { const TCHAR* Name; EAct Act; TFunction<bool()> Good; };
        const TArray<FTo> To={{TEXT("kaart"),EAct::Places,[this] { return bMap; }},{TEXT("garage"),EAct::Shop,[this] { return bGarage; }},{TEXT("kleren"),EAct::Dress,[this] { return bDress; }},{TEXT("bouwen"),EAct::Toys,[this] { return Game.toybox.open && !bHelp; }},
            {TEXT("potlood"),EAct::Draw,[this] { return Game.pencil.open && !bHelp; }},{TEXT("weer"),EAct::Weather,[this] { return !bHelp && int(Game.weather.now)!=Sky; }},{TEXT("later"),EAct::Clock,[this] { return !bHelp && (Game.weather.warp>=0. || FMath::Abs(Game.weather.hour-Hour)>.5); }}};
        for(const FTo& Each:To) {
            const EAct Act=Each.Act;
            Then(FString(TEXT("pauze, lopen naar "))+Each.Name,4.6,[=,this](double T,bool F) {
                static bool bThere=false; if(F) { Foot1(); bThere=false; Sky=int(Game.weather.now); Hour=Game.weather.hour; }
                if(At(T,.2)) Tap(K::Gamepad_Special_Right);
                if(!bHelp || bThere || T<.6 || int(T*30.)%5) return;
                if(Focus.Act==Act) { bThere=true; Tap(K::Gamepad_FaceButton_Bottom); return; }
                // Down to the row, then left or right, as he would.
                const FZone* Goal=Zones.FindByPredicate([&](const FZone& Z) { return Z.Act==Act; }); if(!Goal) return;
                const FVector2D D=Goal->Area.GetCenter()-Focus.Area.GetCenter();
                Tap(FMath::Abs(D.Y)>40.?(D.Y>0.?K::Gamepad_DPad_Down:K::Gamepad_DPad_Up):D.X>0.?K::Gamepad_DPad_Right:K::Gamepad_DPad_Left);
            },Each.Good);
        }
        Then(TEXT("rondje sluit de speelgoedkist"),1.2,[=,this](double T,bool F) { if(F) Foot1(); if(At(T,.2)) Tap(K::Gamepad_DPad_Right); if(At(T,.8)) Tap(K::Gamepad_FaceButton_Right); if(At(T,.7)) Gaze=Game.toybox.open; },[this] { return Gaze>0. && !Game.toybox.open && !InMenu(); });
        Then(TEXT("rondje bergt het potlood op"),1.2,[=,this](double T,bool F) { if(F) Foot1(); if(At(T,.2)) Tap(K::Gamepad_DPad_Up); if(At(T,.8)) Tap(K::Gamepad_FaceButton_Right); if(At(T,.7)) Gaze=Game.pencil.open; },[this] { return Gaze>0. && !Game.pencil.open && !InMenu(); });
        Then(TEXT("rondje vasthouden sluit alles"),2.2,[=,this](double T,bool F) { if(F) Foot1(); if(At(T,.2)) { bBrowse=true; bHelp=true; } if(At(T,.6)) Hold(K::Gamepad_FaceButton_Right,true); if(At(T,2.)) Hold(K::Gamepad_FaceButton_Right,false); },[this] { return !InMenu(); });
        Then(TEXT("vliegtuig: stick naar je toe stijgt"),7.,[=,this](double T,bool F) { if(F) { Beside(Aircraft); Tap(K::Gamepad_FaceButton_Top); } if(At(T,.6)) { Gaze=Game.Player().z; Push(K::Gamepad_RightTriggerAxis,1.); } if(At(T,3.)) Push(K::Gamepad_LeftY,-1.); },[this] { return Game.active==Aircraft && Game.airborne && Game.Player().z>Gaze+4.; });
    };
    // ---------------------------------------------------------------- the magic pencil, as a child holds the mouse, and with the controller
    const auto Pencil1=[&] {
        using K=EKeys; using pen::Sort; static double Kept1=0.;
        const auto Photo=[](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/TEXT("hand")/(FString(Name)+TEXT(".png")),true,false); };
        const auto Field=[=,this] { Clean(); Game.pencil.Read(Game,""); Pose P; P.x=-1000.; P.y=62.; P.z=Surface(P.x,P.y); P.yaw=0.; Game.fleet[Foot]=P; ViewYaw=0.; ViewPitch=-.28; UpdateWorld(0.); Tap(K::P); };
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
        Then(TEXT("instappen in de skilift, en eromheen kijken"),16.,[=,this](double T,bool F) { if(F) Kept1=0.; if(At(T,.4)) Tap(K::E); if(At(T,7.)) Photo(TEXT("skilift-rit")); if(At(T,7.3)) Push(K::Gamepad_RightX,1.); if(At(T,8.2)) Push(K::Gamepad_RightX,0.); if(At(T,8.6)) Photo(TEXT("skilift-opzij"));
            if(Game.pencil.on>=0) Kept1=1.; if(At(T,10.)) Tap(K::E); if(At(T,14.)) Push(K::Gamepad_RightX,0.); },[=,this] { return Kept1>0. && Game.active==Foot && Lines()==1; });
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
    if(Part.IsEmpty() || Part==TEXT("garage")) Garage1();
    if(Part.IsEmpty() || Part==TEXT("knoppen")) Buttons();

    if(Part.IsEmpty() || Part==TEXT("potlood")) Pencil1();
#include "IslandHandBlok.inl"

    // What stands in the picture for whoever holds the keyboard, and for whoever holds a controller of the PlayStation 5: nobody presses anything wrong here, it is to look at.
    const auto Pictures=[&] {
        using K=EKeys;
        struct FScene { const TCHAR* Name; FKey Keys,Pad; int Ride; };
        static const TArray<FScene> Scenes={{TEXT("naast-auto"),EKeys::Invalid,EKeys::Invalid,0},{TEXT("in-auto"),EKeys::E,EKeys::Gamepad_FaceButton_Top,1},{TEXT("pauze"),EKeys::Escape,EKeys::Gamepad_Special_Right,0},{TEXT("kaart"),EKeys::M,bank::Touch(),0},
            {TEXT("garage"),EKeys::G,EKeys::Invalid,0},{TEXT("speelgoed"),EKeys::B,EKeys::Gamepad_DPad_Right,0},{TEXT("potlood"),EKeys::P,EKeys::Gamepad_DPad_Up,0}};
        for(const int Sort:{0,3}) for(const FScene& Each:Scenes) {
            const FKey Do=Sort?Each.Pad:Each.Keys; const FString Name=FString(Each.Name)+(Sort?TEXT("-ps5"):TEXT("-toetsen")); const bool bShop=!FCString::Strcmp(Each.Name,TEXT("garage"));
            Then(TEXT("foto ")+Name,2.6,[=,this](double T,bool F) {
                if(Sort) bank::Pretend(Sort);
                if(F) { Clean(); Pose P=Game.fleet[Rally]; const double Off=Game.Ride(Rally).width*.5+1.; P.x-=FMath::Sin(P.yaw)*Off; P.y+=FMath::Cos(P.yaw)*Off; P.speed=0.; Game.fleet[Foot]=P; ViewYaw=P.yaw; UpdateWorld(0.); }
                if(At(T,.6)) { if(Do.IsValid()) Tap(Do); else if(bShop) Tap(K::G); }
                if(At(T,1.)) bPad=Sort>0;
                if(At(T,2.2)) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/TEXT("hand")/(Name+TEXT(".png")),true,false);
            },[] { return true; });
        }
    };
    if(Part==TEXT("beelden")) Pictures();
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
