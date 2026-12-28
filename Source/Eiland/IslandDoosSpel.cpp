// The black box in the game: once per picture it shows the box (IslandDoos.h) where he is, what he asks and what the camera does, and which button he pressed.
// Not in the tests, unless -IslandDoos asks for it. Everything that costs time (the text, the disk) happens beside the game, once a minute and when he stops.
// Never in it: a name, or a letter that he types where names are typed.
#include "IslandGame.h"
#include "IslandDoos.h"
#include "IslandSamenBank.h"
#include "IslandSpelersSpel.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "InputCoreTypes.h"
#include "Misc/CommandLine.h"
#include "Misc/DateTime.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Tasks/Pipe.h"

using namespace island;

namespace
{
UE::Tasks::FPipe DoosPipe{TEXT("WesthavenDoos")};
struct FButton { FKey Key; std::string Name; bool bLetter=false; int Asks=0; };      // Asks: 1 it opens or shuts a screen, 2 it does something here
struct FDoos
{
    doos::Box Box; bool bBegun=false,bOn=false,bEmpty=false; double Kept=0.,HandX=0.,HandY=0.,Last=0.,Spent=0.; uint64 Frame=0; int Lost=-1,Blown=0; std::string Folder,Name; TArray<FButton> Buttons;
} Doos;

// The pictures of the pause and the other screens, in the order of EAct. What is added there later is a number here until it gets a word.
const char* const Pictures[]={"","terug","kies","kaartje","stap","soort","verf","verder","plaatsen","garage","opnieuw","weer","klok","stoppen","muziek","muis","stem","nog-eens",
    "kaart-plek","kaart-ga","kaart-loop","kaart-klus","kaart-zoom","kleren","lade","kledingstuk","tint","letter","gum","klaar","pijlen","weg","bouw","kaart-groep","winter","verhaal","kaart-prik","eigen-ogen",
    "samen","samen-ga","samen-roep","samen-uit","samen-race","bank","wissel","samen-pret","samen-hand","samen-boek","samen-plak","potlood","beeld","taal","speeldoos","tekenen","wie","wie-kaart","wie-nieuw","wie-doe","wie-weg","wie-terug","lucht","voor-papa","papa-rij","papa-doe","blokken-alles"};

void Buttons(TArray<FButton>& Out)
{
    const auto Add=[&](const FKey& K,int Asks=0,bool bLetter=false) { Out.Add({K,TCHAR_TO_UTF8(*K.ToString()),bLetter,Asks}); };
    for(const TCHAR* L=TEXT("ABCDEFGHIJKLMNOPQRSTUVWXYZ");*L;L++) {
        if(FCString::Strchr(TEXT("WASD"),*L)) continue;             // these he holds all the time
        Add(FKey(*FString::Chr(*L)),FCString::Strchr(TEXT("GMVB"),*L)?1:FCString::Strchr(TEXT("EF"),*L)?2:0,true);
    }
    for(const FKey& K:{EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine}) Add(K,0,true);
    for(const FKey& K:{EKeys::Escape,EKeys::Tab,EKeys::F1,EKeys::Gamepad_Special_Right,EKeys::Gamepad_DPad_Right,EKeys::Gamepad_DPad_Up,bank::Touch()}) Add(K,1);
    for(const FKey& K:{EKeys::Enter,EKeys::Gamepad_FaceButton_Top,EKeys::Gamepad_FaceButton_Left}) Add(K,2);
    for(const FKey& K:{EKeys::BackSpace,EKeys::SpaceBar,EKeys::RightMouseButton,EKeys::MiddleMouseButton,EKeys::F2,EKeys::F3,EKeys::F4,EKeys::F5,EKeys::F6,EKeys::F7,EKeys::F8,EKeys::F9,EKeys::F10,EKeys::F11,EKeys::F12,
        EKeys::Gamepad_FaceButton_Bottom,EKeys::Gamepad_FaceButton_Right,EKeys::Gamepad_Special_Left,EKeys::Gamepad_DPad_Down,EKeys::Gamepad_DPad_Left,
        EKeys::Gamepad_LeftShoulder,EKeys::Gamepad_RightShoulder,EKeys::Gamepad_LeftThumbstick,EKeys::Gamepad_RightThumbstick}) Add(K);
}

std::string RideName(int Id) { return Id<=0?std::string("te-voet"):std::string(ModelAt(Id-1).title); }
std::string PlaceName(double X,double Y)
{
    const Spot* Best=nullptr; double Least=700.*700.;
    for(const Spot& Each:Atlas::Spots()) if(const double D=(Each.x-X)*(Each.x-X)+(Each.y-Y)*(Each.y-Y); D<Least) { Least=D; Best=&Each; }
    return Best && Best->name?std::string(Best->name):std::string("onderweg");
}

// In the tests: every picture in which the camera moves more than half a metre, turns more than six degrees or changes its speed at once, without a cut. Also from the
// last picture before a screen to the first one behind it. What the view swings round him, because he or it turns, does not count, and neither does his own step or fall;
// the flight to his own eyes and back (half a second) is told apart, and is a jump only when its speed changes at once.
void SprongKijk(const doos::Seen& S)
{
    using doos::Screen;
    static bool bKnown=false; static doos::Seen Old; static FVector Went=FVector::ZeroVector; static FString Via;
    if(S.screen!=Screen::Play && S.screen!=Screen::Toybox && S.screen!=Screen::Pencil && S.screen!=Screen::Wheel) { if(bKnown && S.screen!=Screen::Title) Via=ANSI_TO_TCHAR(doos::ScreenName[int(S.screen)]); return; }
    const FVector Me(S.x,S.y,S.z),Me0(Old.x,Old.y,Old.z),Off=FVector(S.ex,S.ey,S.ez)-Me,Off0=FVector(Old.ex,Old.ey,Old.ez)-Me0;
    const double Turn=FMath::Atan2(FMath::Sin(S.yaw-Old.yaw),FMath::Cos(S.yaw-Old.yaw)),Nod=S.pitch-Old.pitch;
    const FVector Swung=Off0.RotateAngleAxisRad(Turn,FVector::UpVector).RotateAngleAxisRad(-Nod,FVector(-FMath::Sin(S.yaw),FMath::Cos(S.yaw),0.));
    const FVector With=Off-Swung,Free=With+Me-Me0,Least=Free.Size()<With.Size()?Free:With;           // it goes along with him, or he goes and it stays: neither is a jump
    const double Moves=Least.Size(),Kick=(Least-Went).Size(),Turns=FMath::RadiansToDegrees(FMath::Max(0.,FMath::Max(FMath::Abs(Turn),FMath::Abs(Nod))-1.5*S.hand));
    const bool bEyes=(S.own || Old.own) && Via.IsEmpty() && Kick<.45;
    if(bKnown && (Moves>.5 || Turns>6. || Kick>.35)) {
        const bool bPlace=S.cut || (Me-Me0).Size()>6.; doos::Jumps+=!bPlace && !bEyes;
        UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_SPRONG %s %.2f m, ruk %.2f m, %.1f graden, %s>%s%s, rit %d>%d, hij %.2f m, hand %.3f, arm %.2f, eigen %d, op %.0f %.0f"),bPlace?TEXT("knip"):bEyes?TEXT("ogen"):TEXT("SPRONG"),Moves,Kick,Turns,
            ANSI_TO_TCHAR(doos::ScreenName[int(Old.screen)]),ANSI_TO_TCHAR(doos::ScreenName[int(S.screen)]),Via.IsEmpty()?TEXT(""):*(TEXT(" over ")+Via),Old.ride,S.ride,(Me-Me0).Size(),S.hand,S.arm,int(S.own),S.x,S.y);
    }
    Went=bKnown && Via.IsEmpty() && !S.cut?Least:FVector::ZeroVector; bKnown=true; Old=S; Via.Empty();
}
void Put(const doos::Box& Box) { doos::Write(spelers::Real(),Doos.Folder,Doos.Name,Box.Text(RideName,PlaceName)); }
}

// Before the step: a press on the action key while there is nothing to do here. After the step the word on the screen may be another one already.
void AIslandPilot::DoosVoor(const Control& C)
{
    Doos.bEmpty=Doos.bOn && C.use && Prompt().IsEmpty();
}

void AIslandPilot::DoosKijk(double Real,const Control& C)
{
    FDoos& D=Doos;
    if(!D.bBegun) {
        if(!bTest && wie::Id()==spelers::Nobody) return;
        D.bBegun=true; D.bOn=!bTest || FParse::Param(FCommandLine::Get(),TEXT("IslandDoos")); if(!D.bOn) return;
        D.Box.player=bTest?1:wie::Id(); D.Box.side=!bank::On()?"":bank::Right()?"rechts":"links"; D.Box.begun=TCHAR_TO_UTF8(*FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M"))); D.Box.stamp=TCHAR_TO_UTF8(*IFileManager::Get().GetTimeStamp(FPlatformProcess::ExecutablePath()).ToString(TEXT("%Y-%m-%d_%H:%M")));      // which game this was: when the program was made (UTC)
        D.Box.road=[this](double X,double Y) { Pose At; return Atlas.IsValid() && Atlas->OnRoad(X,Y,9.,At); };
        D.Folder=TCHAR_TO_UTF8(*(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir())/TEXT("Doos"))); D.Name=spelers::Stamp()+"_speler"+std::to_string(D.Box.player)+(D.Box.side.empty()?"":"_"+D.Box.side)+".txt";
        Buttons(D.Buttons); D.HandX=Chase.handX; D.HandY=Chase.handY; D.Lost=Game.crash.lost;
    }
    if(!D.bOn) return;
    // The clock on the wall: the step of the engine is never longer than .4 s, and in the tests it is always the same.
    const double Wall=FPlatformTime::Seconds(); if(!bTest && D.Last>0. && D.Frame+1==GFrameCounter) Real=Wall-D.Last;
    D.Last=Wall; D.Frame=GFrameCounter;
    auto* PC=Cast<APlayerController>(GetController()); if(!PC || !PC->PlayerCameraManager) return;

    // ---- What he pressed. In a screen the picture he pointed at says more than the button.
    const bool bNames=bDress || bWie;                              // here names are typed: no letters
    const bool bClick=PC->WasInputKeyJustPressed(EKeys::LeftMouseButton) || (bPad && D.Box.Now().screen!=doos::Screen::Play && PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom));      // the picture may have shut the screen already
    const bool bPicture=bClick && Target.Act!=EAct::None && Target.Act!=EAct::Letter && Zones.Num()>0;
    for(const FButton& B:D.Buttons) if((!B.bLetter || !bNames) && PC->WasInputKeyJustPressed(B.Key)) {
        const bool bAct=C.use && B.Asks==2;
        D.Box.Press(B.Name,B.Asks==1?1:bAct && D.bEmpty?2:0);
        if(bAct && (Game.used>=0 || Game.sound!=Cue::None || Contest.Active())) D.Box.Did();
    }
    if(bPicture) { const int Act=int(Target.Act); D.Box.Press(Act<int(UE_ARRAY_COUNT(Pictures))?std::string(Pictures[Act]):"plaatje-"+std::to_string(Act)); }
    else if(bClick && (bHelp || bPapa) && !bGarage && !bDress && !bMap && !bSamen) D.Box.Missed();
    D.bEmpty=false;

    // ---- And what it looks like now
    using doos::Screen;
    doos::Seen S; const Pose P=Game.Real(); const Pose& Own=Game.Player(); const Kind Family=Game.KindOf(Game.active); const bool Walks=Game.active==Foot;
    S.real=Real;
    S.screen=bTitle || Intro.Stage<5?Screen::Title:bFilm?Screen::Film:bWie?Screen::Players:bGarage?Screen::Garage:bMap?Screen::Map:bDress?Screen::Dress:bSamen?Screen::Together:bPapa?Screen::Father:bHelp?Screen::Pause:bBrowse?Screen::Places:
        Wiel.Busy()?Screen::Wheel:Game.toybox.open?Screen::Toybox:Game.pencil.open?Screen::Pencil:Screen::Play;
    S.ride=Walks?0:int(&Game.Ride()-&ModelAt(0))+1;
    S.on=Walks?doos::On::Foot:Family==Kind::Plane || Family==Kind::Heli?doos::On::Air:Family==Kind::Boat?doos::On::Water:doos::On::Wheels;
    S.x=P.x; S.y=P.y; S.z=P.z; S.speed=P.speed;
    S.aloft=Game.airborne || Game.skydive || Game.chute;
    if(S.aloft && S.on==doos::On::Air) { S.sinks=-Own.vz; S.high=FMath::Max(0.,Own.z-FMath::Max(0.,Game.Floor(Own.x,Own.y,Own.z))); }
    S.wants=FMath::Max(C.go,C.brake); if(Walks) S.wants=FMath::Max(S.wants,FMath::Abs(C.steer));
    S.held=Game.Hauled() || Game.Playing() || Game.throne>0. || Game.riding>=0 || Game.hoist>0. || Game.Resting() || Game.Splashing() || Game.space.aboard || Game.autoLand || LaunchCam>=0. || Wreck.Show>0. ||
        Contest.stage==Contest::Grid || Contest.stage==Contest::Lights || (Walks && Game.shoving>.2) || Dusk();
    S.over=wie::Over();
    S.reset=C.reset; S.moved=Game.sound==Cue::Reset && !C.reset && FMath::Max(FMath::Abs(P.x-D.Box.Now().x),FMath::Abs(P.y-D.Box.Now().y))>3.;
    if(Game.crash.lost!=D.Lost) { if(Game.crash.lost>=0) ++D.Blown; D.Lost=Game.crash.lost; }
    S.blasts=D.Blown; S.nets=Game.nets;
    const FVector Eye=Camera->GetComponentLocation()*.01; const FRotator Way=Camera->GetComponentRotation();
    // The camera stands in the place where he is drawn; on his ship under way that is not where he is on the map.
    S.ex=Eye.X+P.x-Own.x; S.ey=Eye.Y+P.y-Own.y; S.ez=Eye.Z+P.z-Own.z; S.yaw=FMath::DegreesToRadians(Way.Yaw); S.pitch=FMath::DegreesToRadians(Way.Pitch);
    S.hand=FMath::Abs(Chase.handX-D.HandX)+FMath::Abs(Chase.handY-D.HandY); D.HandX=Chase.handX; D.HandY=Chase.handY;
    S.arm=Chase.arm; S.own=OwnSeat.in>.01 || OwnEyes.in>.01; S.cut=PC->PlayerCameraManager->bGameCameraCutThisFrame!=0 || bPhoto;
    D.Box.See(S); if(bTest) SprongKijk(S);

    D.Spent+=FPlatformTime::Seconds()-Wall;
    if((D.Kept+=FMath::Min(Real,1.))>60. && !DoosPipe.HasWork()) { D.Kept=0.; DoosPipe.Launch(TEXT("WesthavenDoos"),[Box=D.Box] { Put(Box); },UE::Tasks::ETaskPriority::BackgroundNormal); }
}

// He stops, or somebody else is going to play. A game of a few seconds is not worth a file: it would push out an evening.
void AIslandPilot::DoosDicht()
{
    if(!Doos.bOn) return;
    DoosPipe.WaitUntilEmpty(); if(Doos.Box.Played()>20.) Put(Doos.Box);
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_DOOS %lld pictures, %.2f us each"),Doos.Box.pictures,Doos.Spent*1.e6/FMath::Max(1.,double(Doos.Box.pictures)));
    Doos.bOn=false; Doos.Box.road=nullptr;
}
