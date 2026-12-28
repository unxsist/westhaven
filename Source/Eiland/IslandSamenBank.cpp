// Two on one sofa: see IslandSamenBank.h. The engine only listens to a controller while its window is in front, and only one
// window can be that. So a half never lets the engine decide: whatever is not for this half is stopped at the door (FDoorman),
// and the controller is read here, straight from Windows, which gives it to whoever asks.
#include "IslandSamenBank.h"
#include "IslandSamenErbij.h"
#include "IslandSamenHelft.h"
#include "IslandSamenGreep.h"
#include "Async/Async.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformProcess.h"
#include "InputCoreTypes.h"
#include "InputKeyEventArgs.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Widgets/SWindow.h"

#include <atomic>
#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#include <xinput.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

using island::samen::Halves;

namespace
{
int Side=-1;                                       // 0 left, 1 right
Halves* Both=nullptr;
bool bUnseen=false;                                // without a screen: tests
int Holding=0;                                     // the sort of controller in his hands: 1 Xbox, 2 PlayStation 4, 3 PlayStation 5
std::atomic<int> Helps{0};                         // a program that does something with controllers as well: 1 Steam, 2 DS4Windows

struct FGrip : island::samen::Greep { int Sort=0; };
FGrip Before;

class FDoorman : public IInputProcessor
{
    static bool Refuse(const FKey& Key) { return Key.IsGamepadKey() || !bank::Keys(); }
public:
    virtual void Tick(const float,FSlateApplication&,TSharedRef<ICursor>) override {}
    virtual bool HandleKeyDownEvent(FSlateApplication&,const FKeyEvent& E) override { return Refuse(E.GetKey()); }
    virtual bool HandleKeyUpEvent(FSlateApplication&,const FKeyEvent& E) override { return Refuse(E.GetKey()); }
    virtual bool HandleAnalogInputEvent(FSlateApplication&,const FAnalogInputEvent&) override { return true; }
    virtual bool HandleMouseMoveEvent(FSlateApplication&,const FPointerEvent&) override { return !bank::Keys(); }
    virtual bool HandleMouseButtonDownEvent(FSlateApplication&,const FPointerEvent&) override { return !bank::Keys(); }
    virtual bool HandleMouseButtonUpEvent(FSlateApplication&,const FPointerEvent&) override { return !bank::Keys(); }
    virtual bool HandleMouseButtonDoubleClickEvent(FSlateApplication&,const FPointerEvent&) override { return !bank::Keys(); }
    virtual bool HandleMouseWheelOrGestureEvent(FSlateApplication&,const FPointerEvent&,const FPointerEvent*) override { return !bank::Keys(); }
    virtual const TCHAR* GetDebugName() const override { return TEXT("Westhaven bank"); }
};

#if PLATFORM_WINDOWS
// ---------------------------------------------------------------- controllers of the Xbox sort
bool Sonys();                                      // is there one of the PlayStation sort?
using FAskPad=DWORD(WINAPI*)(DWORD,XINPUT_STATE*);
FAskPad AskPad=nullptr;
double PadAgain[4]{}; bool PadHere[4]{};

bool XboxGrip(int Index,double Now,FGrip& Out)
{
    if(!AskPad || (!PadHere[Index] && Now<PadAgain[Index])) return false;
    XINPUT_STATE Is{};
    PadHere[Index]=AskPad(DWORD(Index),&Is)==ERROR_SUCCESS;
    // To ask for one that is not there takes Windows a long time: only now and then, and never two at once.
    if(!PadHere[Index]) { PadAgain[Index]=Now+(Side<0 && !Sonys()?15.:2.)+Index*.37; return false; }
    const auto& G=Is.Gamepad;
    Out.Sort=1; Out.buttons=G.wButtons;
    const SHORT Sticks[]={G.sThumbLX,G.sThumbLY,G.sThumbRX,G.sThumbRY};
    for(int i=0;i<4;i++) Out.axis[i]=FMath::Max(-1.,Sticks[i]/32767.);
    Out.axis[4]=G.bLeftTrigger/255.; Out.axis[5]=G.bRightTrigger/255.;
    return true;
}

// ---------------------------------------------------------------- and of the PlayStation sort (4 and 5), by cable and without
struct FSony
{
    FString Path; HANDLE File=INVALID_HANDLE_VALUE; OVERLAPPED Over{}; uint8 Box[1024]{}; bool bWaits=false, bFive=false, bGone=false, bHeard=false, bSteady=false;
    FGrip Now; double Last=0.;
    ~FSony()
    {
        if(File!=INVALID_HANDLE_VALUE) { if(bWaits) { DWORD Got=0; CancelIoEx(File,&Over); GetOverlappedResult(File,&Over,&Got,1); } CloseHandle(File); }
        if(Over.hEvent) CloseHandle(Over.hEvent);
    }
    // By cable it never stops speaking: half a second of silence, and he lets go of everything; three, and it has gone. Without a cable it only
    // speaks when something changes: then silence says nothing, and it has gone when Windows says so (Listen, FindSony).
    double Silent(double Time) const { return Time-Last; }
    bool Here(double Time) const { return !bGone && bHeard && !(bSteady && Silent(Time)>3.); }
    FGrip Hand(double Time) const { FGrip Out; if(!bSteady || Silent(Time)<.5) Out=Now; Out.Sort=Now.Sort; return Out; }
    void Listen(double Time)
    {
        // Whatever lies ready: it sends a few hundred times a second, and only the last one counts.
        for(int i=0;i<64 && !bGone;i++) {
            DWORD Got=0;
            if(!bWaits) {
                ResetEvent(Over.hEvent);
                if(ReadFile(File,Box,sizeof(Box),nullptr,&Over) || GetLastError()==ERROR_IO_PENDING) bWaits=true; else { bGone=true; break; }
            }
            if(!GetOverlappedResult(File,&Over,&Got,0)) { if(GetLastError()!=ERROR_IO_INCOMPLETE) { bGone=true; bWaits=false; } break; }
            bWaits=false; if(Now.Read(Box,int(Got),bFive)) { Now.Sort=bFive?3:2; bHeard=true; bSteady=Now.Steady(Box,int(Got)); Last=Time; }
        }
    }
};
TArray<TUniquePtr<FSony>> Sony; double SonyAgain=0.;
bool Sonys() { return Sony.Num()>0; }
int Shut=0;                                        // the sort of one that is there, but that another program keeps to itself: then that program gives us a copy

// For the tests, where nobody has one: -SonyPijp=<name> is a pipe that says what a PlayStation 5 controller would say (Tools/samen/invoer.ps1).
const FString& Pipe() { static const FString Name=[] { FString N; return FParse::Value(FCommandLine::Get(),TEXT("SonyPijp="),N)?TEXT("\\\\.\\pipe\\")+N:FString(); }(); return Name; }
void AddSony(const TCHAR* Name,bool bFive)
{
    const FString Path(Name); const bool bPipe=Path==Pipe();
    Sony.RemoveAll([&](const TUniquePtr<FSony>& Each) { return Each->bGone && Each->Path==Path; });      // it was away for a moment
    if(Sony.ContainsByPredicate([&](const TUniquePtr<FSony>& Each) { return Each->Path==Path; })) return;
    auto One=MakeUnique<FSony>(); One->Path=Path; One->bFive=bFive;
    One->File=CreateFileW(Name,GENERIC_READ|(bPipe?FILE_WRITE_ATTRIBUTES:0),FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,FILE_FLAG_OVERLAPPED,nullptr);
    if(One->File==INVALID_HANDLE_VALUE) {
        static bool bTold=false; if(!bPipe) Shut=bFive?3:2;
        if(!bPipe && !bTold) { bTold=true; UE_LOG(LogTemp,Display,TEXT("SAMEN_BANK a controller of the PlayStation sort, but another program keeps it to itself (%u)"),GetLastError()); }
        return;
    }
    if(bPipe) { DWORD Mode=PIPE_READMODE_MESSAGE; SetNamedPipeHandleState(One->File,&Mode,nullptr,nullptr); }
    One->Over.hEvent=CreateEventW(nullptr,1,0,nullptr); Sony.Add(MoveTemp(One));
    UE_LOG(LogTemp,Display,TEXT("SAMEN_BANK a controller of the PlayStation sort (%d)"),bFive?5:4);
}
// Steam makes a mouse of a controller while its own window is not in front, and opens itself at the PS button. Nothing in here can stop that:
// it is said to whoever holds the controller. Asked beside the game, for it takes a few milliseconds.
void FindHelpers(double Now)
{
    static double Again=0.; if(Now<Again) return;
    Again=Now+20.;
    Async(EAsyncExecution::ThreadPool,[] { Helps=FPlatformProcess::IsApplicationRunning(TEXT("steam.exe"))?1:FPlatformProcess::IsApplicationRunning(TEXT("DS4Windows.exe"))?2:0; });
}

void FindSony(double Now)
{
    if(Now<SonyAgain) return;
    SonyAgain=Now+1.5; TSet<FString> There; Shut=0;
    if(!Pipe().IsEmpty()) { There.Add(Pipe()); AddSony(*Pipe(),true); }
    UINT Count=0;
    if(!GetRawInputDeviceList(nullptr,&Count,sizeof(RAWINPUTDEVICELIST))) {
        TArray<RAWINPUTDEVICELIST> List; List.SetNumZeroed(int(Count)+4); Count=UINT(List.Num());
        const UINT Found=GetRawInputDeviceList(List.GetData(),&Count,sizeof(RAWINPUTDEVICELIST));
        if(Found==UINT(-1)) return;
        for(UINT i=0;i<Found;i++) {
            if(List[int(i)].dwType!=RIM_TYPEHID) continue;
            RID_DEVICE_INFO What{}; What.cbSize=sizeof(What); UINT Size=sizeof(What);
            if(GetRawInputDeviceInfoW(List[int(i)].hDevice,RIDI_DEVICEINFO,&What,&Size)==UINT(-1) || What.hid.dwVendorId!=0x054c || What.hid.usUsagePage!=1 || What.hid.usUsage!=5) continue;
            const DWORD Is=What.hid.dwProductId; const bool Five=Is==0x0ce6 || Is==0x0df2, Four=Is==0x05c4 || Is==0x09cc || Is==0x0ba0;
            if(!Five && !Four) continue;
            TCHAR Name[512]{}; Size=510;
            if(GetRawInputDeviceInfoW(List[int(i)].hDevice,RIDI_DEVICENAME,Name,&Size)==UINT(-1)) continue;
            There.Add(FString(Name)); AddSony(Name,Five);
        }
    }
    Sony.RemoveAll([&](const TUniquePtr<FSony>& Each) { return Each->bGone || !There.Contains(Each->Path); });       // the cable is out, or it fell asleep
    Sony.Sort([](const TUniquePtr<FSony>& A,const TUniquePtr<FSony>& B) { return A->Path<B->Path; });
    if(Sony.Num() || Shut) FindHelpers(Now); else Helps=0;
}

// Which device that is, so that another program finds the same one: the PlayStation sort by its place in Windows, the Xbox sort by its number. As in the lists below: four of each.
FString Device(int i)
{
    if(i<0) return TEXT("-");
    return i<4?(i<Sony.Num()?FString::Printf(TEXT("s%08x"),FCrc::StrCrc32(*Sony[i]->Path)):TEXT("-")):FString::Printf(TEXT("x%d"),i-4);
}

// The controller of this half (IslandSamenGreep.h, Verdeler): one is for whoever does not have the keyboard, two: each his own.
FGrip Grip(double Now)
{
    FGrip Out; const uint32 Robot=Both?Both->robot.load():0u;
    const auto Written=[](FGrip& G) { G.buttons=uint16(Both->buttons.load()); for(int i=0;i<6;i++) G.axis[i]=Both->stick[i].load()/(i<4?32767.:255.); };
    if(Robot==1 || Robot==2) {
        // A robot plays with one controller.
        if(!bank::Keys()) { Out.Sort=Robot==2?3:1; Written(Out); }
        return Out;
    }
    FindSony(Now);
    constexpr int Most=8; static island::samen::Verdeler Deals; island::samen::Greep All[Most]; bool Here[Most]{}; double Silent[Most]{}; int Sort[Most]{};
    for(int i=0;i<Sony.Num() && i<4;i++) { auto& Each=*Sony[i]; Each.Listen(Now); if(Each.Here(Now)) { All[i]=Each.Hand(Now); Here[i]=true; Silent[i]=Each.Silent(Now); Sort[i]=Each.Now.Sort; } }
    for(int i=0;i<4;i++) { FGrip One; if(XboxGrip(i,Now,One)) { All[4+i]=One; Here[4+i]=true; Sort[4+i]=Shut?Shut:1; } }
    if(Robot==3 && Both->buttons.load()>>16) { FGrip One; Written(One); All[7]=One; Here[7]=true; Sort[7]=1; }        // and beside the pipe a copy of the Xbox sort, as DS4Windows makes
    // They came out of a game in which each of them held his own already (-Handen=<left>,<right>): then it stays so, as soon as both of them are there.
    static FString Left,Right; static bool bAsked=false; if(!bAsked) { bAsked=true; FString Text; if(FParse::Value(FCommandLine::Get(),TEXT("Handen="),Text,false)) Text.Split(TEXT(","),&Left,&Right); }
    if(!Left.IsEmpty() || !Right.IsEmpty()) {
        int L=-1,R=-1,Many=0; for(int i=0;i<Most;i++) if(Here[i]) { Many++; const FString Is=Device(i); if(Is==Left) L=i; if(Is==Right) R=i; }
        if(L!=R && Many>1 && (L>=0 || Left==TEXT("-")) && (R>=0 || Right==TEXT("-"))) { Deals.mate=L; Deals.lead=R; Left=Right=FString(); }
    }
    const int Which=Deals.Of(All,Here,Silent,Most,bank::Keys(),FApp::GetDeltaTime());
    if(Which>=0) { static_cast<island::samen::Greep&>(Out)=All[Which]; Out.Sort=Sort[Which]; }
    return Out;
}

// ---------------------------------------------------------------- the window
HWND MyWindow()
{
    if(!GEngine || !GEngine->GameViewport) return nullptr;
    const TSharedPtr<SWindow> Frame=GEngine->GameViewport->GetWindow();
    return Frame.IsValid() && Frame->GetNativeWindow().IsValid()?static_cast<HWND>(Frame->GetNativeWindow()->GetOSWindowHandle()):nullptr;
}

void Stand()
{
    HWND Me=MyWindow();
    if(!Me || !Both) return;
    Both->half[Side].window=uint64(UPTRINT(Me));
    const FIntRect Want=bank::Place(); RECT Is{};
    GetWindowRect(Me,&Is);
    if(Is.left!=Want.Min.X || Is.top!=Want.Min.Y || Is.right!=Want.Max.X || Is.bottom!=Want.Max.Y) SetWindowPos(Me,nullptr,Want.Min.X,Want.Min.Y,Want.Width(),Want.Height(),SWP_NOZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED);
    // Whoever has no keyboard cannot be clicked into the front.
    const LONG_PTR Style=GetWindowLongPtrW(Me,GWL_EXSTYLE), Better=bank::Keys()?Style&~LONG_PTR(WS_EX_NOACTIVATE):Style|WS_EX_NOACTIVATE;
    if(Better!=Style) SetWindowLongPtrW(Me,GWL_EXSTYLE,Better);
    DWORD Whose=0; HWND Front=GetForegroundWindow(); if(Front) GetWindowThreadProcessId(Front,&Whose);
    const bool bOurs=Whose && (Whose==Both->half[0].pid.load() || Whose==Both->half[1].pid.load());
    // Over the bar of Windows as long as one of the two is in front; behind another program when somebody goes there.
    if(!Both->cover.load() && bOurs!=((Style&WS_EX_TOPMOST)!=0)) SetWindowPos(Me,bOurs?HWND_TOPMOST:HWND_NOTOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
    // Only the program in front may put another one there: so the half that should not be there hands it on.
    if(!bank::Keys() && Whose==GetCurrentProcessId()) if(HWND Other=reinterpret_cast<HWND>(UPTRINT(Both->half[1-Side].window.load())); Other && IsWindow(Other)) SetForegroundWindow(Other);
}
#endif

APlayerController* Player()
{
    if(!GEngine || !GEngine->GameViewport) return nullptr;
    UWorld* World=GEngine->GameViewport->GetWorld();
    return World?World->GetFirstPlayerController():nullptr;
}

// What the hands do since the last picture, told to the game as if the engine had read it itself.
void Tell(APlayerController* PC,const FGrip& Now)
{
#if PLATFORM_WINDOWS
    UWorld* World=PC->GetWorld();
    if(!World || !World->GetGameViewport()) return;
    FViewport* Viewport=World->GetGameViewport()->Viewport;
    const auto Device=FInputDeviceId::CreateFromInternalId(0);
    const auto Button=[&](const FKey& Key,bool bDown) { PC->InputKey(FInputKeyEventArgs(Viewport,Device,Key,bDown?IE_Pressed:IE_Released,bDown?1.f:0.f,false,FPlatformTime::Cycles64())); };
    static const struct { uint16 Bit; FKey Key; } Buttons[]={
        {XINPUT_GAMEPAD_A,EKeys::Gamepad_FaceButton_Bottom},{XINPUT_GAMEPAD_B,EKeys::Gamepad_FaceButton_Right},{XINPUT_GAMEPAD_X,EKeys::Gamepad_FaceButton_Left},{XINPUT_GAMEPAD_Y,EKeys::Gamepad_FaceButton_Top},
        {XINPUT_GAMEPAD_DPAD_UP,EKeys::Gamepad_DPad_Up},{XINPUT_GAMEPAD_DPAD_DOWN,EKeys::Gamepad_DPad_Down},{XINPUT_GAMEPAD_DPAD_LEFT,EKeys::Gamepad_DPad_Left},{XINPUT_GAMEPAD_DPAD_RIGHT,EKeys::Gamepad_DPad_Right},
        {XINPUT_GAMEPAD_LEFT_SHOULDER,EKeys::Gamepad_LeftShoulder},{XINPUT_GAMEPAD_RIGHT_SHOULDER,EKeys::Gamepad_RightShoulder},{XINPUT_GAMEPAD_LEFT_THUMB,EKeys::Gamepad_LeftThumbstick},{XINPUT_GAMEPAD_RIGHT_THUMB,EKeys::Gamepad_RightThumbstick},
        {XINPUT_GAMEPAD_BACK,EKeys::Gamepad_Special_Left},{XINPUT_GAMEPAD_START,EKeys::Gamepad_Special_Right},{uint16(FGrip::Touch),bank::Touch()}};
    for(const auto& Each:Buttons) if((Now.buttons^Before.buttons)&Each.Bit) Button(Each.Key,(Now.buttons&Each.Bit)!=0);
    static const FKey Axes[]={EKeys::Gamepad_LeftX,EKeys::Gamepad_LeftY,EKeys::Gamepad_RightX,EKeys::Gamepad_RightY,EKeys::Gamepad_LeftTriggerAxis,EKeys::Gamepad_RightTriggerAxis};
    for(int i=0;i<6;i++) if(Now.axis[i]!=Before.axis[i] || Now.axis[i]!=0.) PC->InputKey(FInputKeyEventArgs(Viewport,Device,Axes[i],float(Now.axis[i]),float(FApp::GetDeltaTime()),1,FPlatformTime::Cycles64()));
    static const FKey Pulls[]={EKeys::Gamepad_LeftTrigger,EKeys::Gamepad_RightTrigger};
    for(int i=0;i<2;i++) if(const bool bNow=Now.axis[4+i]>.12; bNow!=(Before.axis[4+i]>.12)) Button(Pulls[i],bNow);
#endif
    Before=Now;
}

// At the start of every picture, before anything looks at a button.
void Frame()
{
    static bool bDoor=false; static uint32 Had=99u; static double Again=0.;
    if(!bDoor && FSlateApplication::IsInitialized()) {
        bDoor=true;
        FSlateApplication::Get().RegisterInputPreProcessor(MakeShared<FDoorman>(),0);
        FApp::SetUnfocusedVolumeMultiplier(1.f);             // the half that is not in front is heard as well
    }
    const double Now=FPlatformTime::Seconds();
    if(Both) { Both->half[Side].pid=FPlatformProcess::GetCurrentProcessId(); Both->half[Side].beat++; }
    // The robot of the test types a key: here it comes in where Windows would put it, and in both halves at once.
    if(Both && Both->robot.load() && FSlateApplication::IsInitialized()) {
        static uint32 Down=0; const uint32 Now1=Both->key.load();
        const auto Types=[](uint32 Code,bool bDown) {
            const FKey Key=FInputKeyManager::Get().GetKeyFromCodes(Code,Code); const FKeyEvent E(Key,FModifierKeysState(),0,false,Code,Code);
            if(bDown) FSlateApplication::Get().ProcessKeyDownEvent(E); else FSlateApplication::Get().ProcessKeyUpEvent(E);
        };
        if(Now1!=Down) { if(Down) Types(Down,false); if(Now1) Types(Now1,true); Down=Now1; }
    }
    APlayerController* PC=Player();
    if(PC && Both && Had!=Both->keys.load()) { if(Had!=99u) PC->FlushPressedKeys(); Had=Both->keys.load(); }
#if PLATFORM_WINDOWS
    if(!bUnseen && Now>=Again) { Again=Now+.2; Stand(); }
    if(PC) { const FGrip Hand=Grip(Now); Holding=Hand.Sort; if(Both) Both->half[Side].pad=uint32(Hand.Sort); Tell(PC,Hand); }
#endif
}
}

#if PLATFORM_WINDOWS
// One game by itself: the engine knows the first controller of the Xbox sort, and all others are read here (Kopie, when there is one of each). When his brother takes
// another one and presses, that one no longer plays this game: it chooses a face in the row at the top (IslandSamenErbij.h, IslandSpelersErbij.cpp).
static island::samen::Erbij Joins; static bool bMay=false; static TSet<FKey> Board;
class FOren : public IInputProcessor
{
    static bool Refuse(const FKey& Key) { return Key.IsGamepadKey() && !Joins.Speelt(4); }
public:
    virtual void Tick(const float,FSlateApplication&,TSharedRef<ICursor>) override {}
    virtual bool HandleKeyDownEvent(FSlateApplication&,const FKeyEvent& E) override { if(!E.GetKey().IsGamepadKey()) Board.Add(E.GetKey()); return Refuse(E.GetKey()); }
    virtual bool HandleKeyUpEvent(FSlateApplication&,const FKeyEvent& E) override { Board.Remove(E.GetKey()); return false; }
    virtual bool HandleAnalogInputEvent(FSlateApplication&,const FAnalogInputEvent& E) override { return Refuse(E.GetKey()); }
    virtual bool HandleMouseButtonDownEvent(FSlateApplication&,const FPointerEvent& E) override { Board.Add(E.GetEffectingButton()); return false; }
    virtual bool HandleMouseButtonUpEvent(FSlateApplication&,const FPointerEvent& E) override { Board.Remove(E.GetEffectingButton()); return false; }
    virtual const TCHAR* GetDebugName() const override { return TEXT("Westhaven erbij"); }
};
static void OneGame()
{
    static bool bEars=false; if(!bEars && FSlateApplication::IsInitialized()) { bEars=true; FSlateApplication::Get().RegisterInputPreProcessor(MakeShared<FOren>(),0); }
    if(!FApp::HasFocus()) Board.Reset();
    const double Now=FPlatformTime::Seconds();
    FindSony(Now);
    constexpr int Most=island::samen::Erbij::Most; FGrip All[Most]; island::samen::Greep Plain[Most]; bool Here[Most]{};
    for(int i=0;i<Sony.Num() && i<4;i++) { Sony[i]->Listen(Now); if(Sony[i]->Here(Now)) { Here[i]=true; All[i]=Sony[i]->Hand(Now); } }
    for(int i=0;i<4;i++) if(XboxGrip(i,Now,All[4+i])) Here[4+i]=true;
    for(int i=0;i<Most;i++) Plain[i]=All[i];
    Joins.Look(Plain,Here,Most,Board.Num()>0,FApp::GetDeltaTime()); if(!bMay && Joins.his>=0) Joins.Dicht();
    // By cable and without at the same time it may stand in the list twice: the one that he moves. While the game is played another pair of hands is not his.
    using island::samen::Verdeler; double Quiet=0.; FGrip Out; const auto His=[](int i) { return Joins.Speelt(i) && !(bMay && Joins.lead>=0 && i!=Joins.lead && !Joins.Paar(i,Joins.lead)); };
    for(int i=0;i<4;i++) {
        if(!Here[i] || !His(i)) continue;
        const FGrip& One=All[i]; const double Since=Sony[i]->Silent(Now);
        if(!Out.Sort || (Verdeler::Busy(One) && Since<4. && (!Verdeler::Busy(Out) || Quiet>4.))) { Out=One; Quiet=Since; }
    }
    const bool bSony=Out.Sort!=0; for(int i=5;i<Most && !Out.Sort;i++) if(Here[i] && i==Joins.lead) Out=All[i];         // the engine only hears number one of that sort
    if(!Out.Sort && !Before.Sort) { Holding=Shut; return; }
    APlayerController* PC=Player(); if(!PC) return;
    static island::samen::Kopie Twin; Holding=Out.Sort;
    if(bSony && !Twin.Look(Out,Plain+4,Here+4,4,FApp::GetDeltaTime())) { const int Is=Out.Sort; Out=FGrip(); Out.Sort=Is; }      // the engine hands on the copy
    Tell(PC,Out);
}
#endif

bool bank::On() { return Side>=0; }
bool bank::Right() { return Side==1; }
bool bank::Keys() { return Side<0 || (Both?int(Both->keys.load())==Side:Side==0); }
bool bank::Pads() { return Holding>0; }
bool bank::Erbij(FErbijHand& Out)
{
#if PLATFORM_WINDOWS
    Out.bSony=Joins.his>=0 && Joins.his<4; Out.Press=Joins.press; Out.X=Joins.hand.axis[0]; Out.Open=Joins.open; return Joins.his>=0;
#else
    return false;
#endif
}
void bank::ErbijMag(bool bOn)
{
#if PLATFORM_WINDOWS
    bMay=bOn;
#endif
}
void bank::ErbijDicht(bool bIk)
{
#if PLATFORM_WINDOWS
    if(bIk) Joins.Ik(); else Joins.Dicht();
#endif
}
FString bank::Handen()
{
#if PLATFORM_WINDOWS
    return Device(Joins.lead)+TEXT(",")+Device(Joins.his);
#else
    return TEXT("-,-");
#endif
}
void bank::Pretend(int Sort) { if(Side<0) { Holding=Sort%10; Helps=Sort/10; } }
bool bank::Sony() { return Holding>=2; }

// Pressing the large pad in the middle of a PlayStation controller: the engine has no key for that.
const FKey& bank::Touch()
{
    static const FKey Key=[] { const FKey K(TEXT("Westhaven_Touch")); EKeys::AddKey(FKeyDetails(K,FText::FromString(TEXT("Touchpad")),FKeyDetails::GamepadKey)); return K; }();
    return Key;
}
bool bank::Five() { return Holding==3; }
int bank::Helper() { return Helps.load(); }
bool bank::Piped()
{
#if PLATFORM_WINDOWS
    return !Pipe().IsEmpty();
#else
    return false;
#endif
}
static FString PlaysIn; static bool bAgain=false;
FString bank::Folder() { return !PlaysIn.IsEmpty()?PlaysIn:Side==1?FPaths::ProjectSavedDir()/TEXT("Papa"):FPaths::ProjectSavedDir(); }
void bank::Plays(const FString& Folder) { PlaysIn=Folder; }
void bank::Again()
{
    if(bAgain) return;
    bAgain=true;
#if PLATFORM_WINDOWS
    // An engine that stops in the ordinary way always says 0, whatever it was asked to say (27 Dec 2026), and for "Samen spelen" that is the end of both
    // halves. So the number is said here, at the very end: everything has been put away by then.
    FCoreDelegates::OnExit.AddLambda([] { if(GLog) GLog->Flush(); TerminateProcess(GetCurrentProcess(),Halves::Again); });
#endif
    FPlatformMisc::RequestExitWithStatus(false,uint8(Halves::Again));
}
Halves* bank::Shared() { return Both; }

FIntRect bank::Place()
{
    static FIntRect At(0,0,0,0);
    if(At.Width()>0) return At;
    int W=3440,H=1440;
#if PLATFORM_WINDOWS
    W=GetSystemMetrics(SM_CXSCREEN); H=GetSystemMetrics(SM_CYSCREEN);
#endif
    const int Half1=W/2;
    At=Side==1?FIntRect(Half1,0,W,H):FIntRect(0,0,Half1,H);
    int X=At.Min.X,Y=At.Min.Y,A=At.Width(),B=At.Height();
    FParse::Value(FCommandLine::Get(),TEXT("WinX="),X); FParse::Value(FCommandLine::Get(),TEXT("WinY="),Y); FParse::Value(FCommandLine::Get(),TEXT("ResX="),A); FParse::Value(FCommandLine::Get(),TEXT("ResY="),B);
    return At=FIntRect(X,Y,X+A,Y+B);
}

// Two pictures out of one card: they take turns, so each of them has half of the time and half of the memory. What costs the
// most and shows the least in half a screen gives way first; the sharpness does the rest by itself.
//
// Whole numbers go in as whole numbers: the engine writes a float down with "%g" before the dial reads it, so 1048576 became "1.04858e+06" and the
// dial took the 1 of it. Every house and tree was gone from both halves. That is why each of them is read back as well, and says so when it differs.
static TArray<TPair<const TCHAR*,float>> Asked;
// -BankDials=r.One=1+r.Two=2.5: a workshop tries other numbers than ours without a build (they win from every list below). Only in a run without a player.
static const TArray<TPair<FString,float>>& Tried()
{
    static TArray<TPair<FString,float>> Own; static bool bRead=false;
    if(!bRead) {
        bRead=true; FString Text; TArray<FString> Each;
        if(FParse::Param(FCommandLine::Get(),TEXT("unattended")) && FParse::Value(FCommandLine::Get(),TEXT("BankDials="),Text,false)) Text.ParseIntoArray(Each,TEXT("+"));
        for(const FString& One:Each) { FString Name,Value; if(One.Split(TEXT("="),&Name,&Value)) Own.Emplace(Name,FCString::Atof(*Value)); }
    }
    return Own;
}
static void Dials(TArray<TPair<const TCHAR*,float>> All)
{
    for(const auto& Own:Tried()) if(auto* Ours=All.FindByPredicate([&](const auto& Had) { return FCString::Stricmp(Had.Key,*Own.Key)==0; })) Ours->Value=Own.Value;
    for(const auto& Each:All) {
        if(auto* Var=IConsoleManager::Get().FindConsoleVariable(Each.Key)) {
            if(const int32 Whole=FMath::RoundToInt32(Each.Value); float(Whole)==Each.Value) Var->Set(Whole,ECVF_SetByCode); else Var->Set(Each.Value,ECVF_SetByCode);
        }
        Asked.RemoveAll([&](const auto& Had) { return FCString::Stricmp(Had.Key,Each.Key)==0; }); Asked.Add(Each);
    }
    // Also what was set before: nothing between the first dials and these may have turned them back.
    FString Off;
    for(const auto& Each:Asked) {
        const auto* Var=IConsoleManager::Get().FindConsoleVariable(Each.Key); const float Got=Var?Var->GetFloat():0.f;
        if(!Var) Off+=FString::Printf(TEXT(" %s=%g/unknown"),Each.Key,double(Each.Value));
        else if(FMath::Abs(Got-Each.Value)>.001f*FMath::Max(1.f,FMath::Abs(Each.Value))) Off+=FString::Printf(TEXT(" %s=%.8g/%.8g"),Each.Key,double(Each.Value),double(Got));
    }
    if(Off.IsEmpty()) { UE_LOG(LogTemp,Display,TEXT("SAMEN_DIALS all %d as asked"),Asked.Num()); }
    else { UE_LOG(LogTemp,Error,TEXT("SAMEN_DIALS NOT GOOD%s"),*Off); }
}
void bank::Begin()
{
    FString Which; const bool bHalf=FParse::Value(FCommandLine::Get(),TEXT("Bank="),Which);
#if PLATFORM_WINDOWS
    for(const TCHAR* Name:{TEXT("xinput1_4.dll"),TEXT("xinput1_3.dll"),TEXT("xinput9_1_0.dll")}) if(HMODULE Lib=LoadLibraryW(Name)) { AskPad=reinterpret_cast<FAskPad>(reinterpret_cast<void*>(GetProcAddress(Lib,"XInputGetState"))); if(AskPad) break; }
    // Nobody holds a controller in a test, but for the test of the controller.
    if(!bHalf && (!Pipe().IsEmpty() || !FParse::Param(FCommandLine::Get(),TEXT("unattended"))) && !IsRunningCommandlet()) FCoreDelegates::OnBeginFrame.AddStatic(&OneGame);
#endif
    if(!bHalf) {
#if PLATFORM_WINDOWS && !WITH_EDITOR
        // Two of them play here already ("Samen spelen" is on), and he pressed the other picture on the desktop as well: a third one does
        // not fit. It goes before there is anything to see, and theirs come to the front.
        if(HANDLE Two=FParse::Param(FCommandLine::Get(),TEXT("unattended"))?nullptr:OpenMutexW(SYNCHRONIZE,0,L"Local\\WesthavenSamenSpelen")) {
            CloseHandle(Two);
            if(HANDLE Room=OpenFileMappingW(FILE_MAP_READ,0,island::samen::HalvesName)) if(const auto* They=static_cast<const Halves*>(MapViewOfFile(Room,FILE_MAP_READ,0,0,sizeof(Halves))))
                if(HWND W=reinterpret_cast<HWND>(UPTRINT(They->half[FMath::Min(1u,They->keys.load())].window.load())); W && IsWindow(W)) SetForegroundWindow(W);
            FPlatformMisc::RequestExit(true);
        }
#endif
        return;
    }
    Side=Which==TEXT("rechts")?1:0;
    bUnseen=FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"));
    // The engine looks these up when it makes the window, a moment from now. Nothing of it is written down.
    const TCHAR* Settings=TEXT("/Script/EngineSettings.GeneralProjectSettings");
    GConfig->SetBool(Settings,TEXT("bUseBorderlessWindow"),true,GGameIni);
    GConfig->SetBool(Settings,TEXT("bAllowWindowResize"),false,GGameIni);
    GConfig->SetBool(Settings,TEXT("bShouldWindowPreserveAspectRatio"),false,GGameIni);
#if PLATFORM_WINDOWS
    if(HANDLE Room=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,DWORD(sizeof(Halves)),island::samen::HalvesName)) {
        Both=static_cast<Halves*>(MapViewOfFile(Room,FILE_MAP_ALL_ACCESS,0,0,sizeof(Halves)));
        if(Both && Both->known.load()!=Halves::Known) Both->known=Halves::Known;      // started by hand: new memory is all zeros
        if(Both) Both->half[Side].pid=GetCurrentProcessId();
    }
#endif
    // Half of the memory of the card, before anything takes its place in it. Counted in the package with Tools/samen/kaart.ps1 (its list: kaart.py), with
    // photographs of the same places beside each other: together the halves hold 13 GB while they play.
    // Nanite's room stays at 384: with 256 it drew coarser at his own front door ("fine" .6 to .7 in the GEHEUGEN lines; with 384 it is 1 in all 42 places).
    Dials({{TEXT("r.Nanite.MaxCandidateClusters"),4194304.f},{TEXT("r.Nanite.MaxVisibleClusters"),2097152.f},{TEXT("r.Nanite.MaxNodes"),1048576.f},{TEXT("r.Nanite.MaxCandidatePatches"),262144.f},{TEXT("r.Nanite.MaxVisiblePatches"),262144.f},
        {TEXT("r.Nanite.Streaming.StreamingPoolSize"),384.f},{TEXT("r.Shadow.Virtual.MaxPhysicalPages"),1536.f},{TEXT("r.LumenScene.SurfaceCache.AtlasSize"),2048.f},{TEXT("r.LumenScene.GlobalSDF.Resolution"),144.f},
        {TEXT("r.Lumen.ScreenProbeGather.RadianceCache.ProbeAtlasResolutionInProbes"),96.f},{TEXT("r.Lumen.TranslucencyVolume.RadianceCache.ProbeAtlasResolutionInProbes"),96.f},
        {TEXT("RHI.TransientAllocator.GarbageCollectLatency"),600.f},        // what only the first pictures needed is given back after ten seconds, not after thirty-three
        {TEXT("r.Streaming.PoolSize"),1800.f},{TEXT("r.Streaming.MaxEffectiveScreenSize"),950.f}});      // the picture is drawn at 45 to 80 % of its height: 650 to 1150 lines
    if(Tried().Num()) { TArray<TPair<const TCHAR*,float>> Own; for(const auto& Each:Tried()) Own.Emplace(*Each.Key,Each.Value); Dials(Own); }
    FCoreDelegates::OnBeginFrame.AddStatic(&Frame);
    // Whoever closes his half in the ordinary way says so: the starter then never takes it for one that fell over.
    FCoreDelegates::OnEnginePreExit.AddLambda([] { if(Both && !bAgain && !Both->stop.load()) Both->stop=1u; });
    UE_LOG(LogTemp,Display,TEXT("SAMEN_BANK the %s half"),Side?TEXT("right"):TEXT("left"));
}

// Behind the curtain: the round over the island may not fill the card, and what a picture needed once goes back after two seconds instead of after half a minute.
void bank::Calm(bool bOn) { Dials({{TEXT("r.Streaming.PoolSize"),1800.f},{TEXT("RHI.TransientAllocator.GarbageCollectLatency"),bOn?30.f:600.f}}); }

void bank::Picture()
{
    // Measured with two copies of the package of 22 December, 1720 x 1440 each (Tools/samen/meet2.ps1): the card needs 6 ms a picture for
    // each of them like this, and 12 to 16 as one game alone has it.
    Dials({{TEXT("r.VSync"),1.f},{TEXT("r.DynamicRes.MinScreenPercentage"),45.f},{TEXT("r.DynamicRes.MaxScreenPercentage"),80.f},{TEXT("r.DynamicRes.OperationMode"),2.f},
        {TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"),32.f},{TEXT("r.Lumen.Reflections.DownsampleFactor"),2.f},{TEXT("r.LumenScene.DirectLighting.UpdateFactor"),64.f},{TEXT("r.LumenScene.Radiosity.UpdateFactor"),128.f},
        {TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),4.f},{TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"),3.f},{TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"),.5f},
        {TEXT("r.VolumetricFog.GridPixelSize"),20.f},{TEXT("r.VolumetricFog.GridSizeZ"),64.f},{TEXT("r.VolumetricCloud.ViewRaySampleMaxCount"),64.f},{TEXT("r.Nanite.MaxPixelsPerEdge"),1.6f}});
}

void bank::Loaded(double Part) { if(Both && Side>=0) { Both->half[Side].loaded=FMath::Max(1u,uint32(FMath::Clamp(Part,0.,1.)*1000.)); Both->half[Side].beat++; } }
static constexpr int32 Beurt=0;                      // nobody waits, until the package has shown what it costs and what it saves
// Two islands that are built in the same second ask the PC for 33 GB between them and the card for all it has (package 10, 28 December); a while later that is 15.
// -IslandBeurt=<0 to 1000>: whoever comes second waits with his building until the first one is that far. 0: nobody waits. Who only shows the cards has 0 or 1000.
bool bank::Wacht(double Waited)
{
    static const uint32 Till=[] { int32 N=Beurt; FParse::Value(FCommandLine::Get(),TEXT("IslandBeurt="),N); return uint32(FMath::Clamp(N,0,1000)); }();
    if(!Till || !Both || Side<0 || Waited>40.) return false;
    const auto& Other=Both->half[1-Side]; const uint32 His=Other.loaded.load();
    // In the same picture both only say that they want to: then the left one goes first.
    const bool bBusy=Other.pid.load() && His>0 && His<Till && !(Side==0 && His==1);
    if(!bBusy) Both->half[Side].loaded=1u;
    return bBusy;
}
void bank::Ready() { if(Both && Side>=0) { Both->half[Side].loaded=1000u; Both->half[Side].ready=1u; } }
void bank::Told(int Slot) { if(Both && Side>=0) Both->half[Side].slot=uint32(Slot+1); }
void bank::Where(double X,double Y,double Look,bool bMenu) { if(Both && Side>=0) { auto& He=Both->seen[Side]; He.x=int32(X*100.); He.y=int32(Y*100.); He.look=int32(Look*1000.); He.menu=bMenu?1:0; } }
int bank::Beside() { return Both && Side>=0 && Both->half[1-Side].pid.load()?int(Both->half[1-Side].slot.load())-1:-1; }
void bank::Swap() { if(Both && Side>=0) { Both->keys=1u-FMath::Min(1u,Both->keys.load()); Both->swaps++; } }
void bank::Stop() { if(Both && Side>=0) Both->stop=Both->stop.load()+1u; }
// The pause button and the button beside it are neighbours: on a controller he has to mean it, or the child's evening is over by one slip.
static double Sure=0.;
bool bank::Leave(bool bPress,bool bDown,double Dt)
{
    if(Side<0) return bPress;
    if(!bDown) { Sure=0.; return false; }
    if(!bPress && Sure<=0.) return false;
    const bool bBefore=Sure>=1.; Sure+=FMath::Max(Dt,.001)/.8; return Sure>=1. && !bBefore;
}
double bank::Leaving() { return Side<0?0.:FMath::Min(1.,Sure); }
int bank::Stopped() { return Both && Side>=0?int(Both->stop.load()):0; }

bool bank::Starter(FString& Program)
{
#if PLATFORM_WINDOWS
    static const FString There=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("../Samen spelen.exe"));
    static const bool bThere=FPaths::FileExists(There);
    Program=There;
    return bThere;
#else
    return false;
#endif
}

bool bank::StartTogether(const FString& Links,const FString& Rechts)
{
    FString Program,Words=FString::Printf(TEXT("--na %u"),FPlatformProcess::GetCurrentProcessId());
    if(!Links.IsEmpty()) Words+=FString::Printf(TEXT(" --links \"%s\""),*Links);
    if(!Rechts.IsEmpty()) Words+=FString::Printf(TEXT(" --rechts \"%s\""),*Rechts);
    if(Side>=0 || !Starter(Program)) return false;
    FProcHandle Is=FPlatformProcess::CreateProc(*Program,*Words,true,false,false,nullptr,0,*FPaths::GetPath(Program),nullptr);
    return Is.IsValid();
}
