// Two on one sofa: see IslandSamenBank.h. The engine only listens to a controller while its window is in front, and only one
// window can be that. So a half never lets the engine decide: whatever is not for this half is stopped at the door (FDoorman),
// and the controller is read here, straight from Windows, which gives it to whoever asks.
#include "IslandSamenBank.h"
#include "IslandSamenHelft.h"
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
int Holding=0;                                     // the sort of controller in his hands

struct FGrip { int Sort=0; uint16 Buttons=0; double Axis[6]{}; };      // left x, y, right x, y: -1 to 1; triggers 0 to 1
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
using FAskPad=DWORD(WINAPI*)(DWORD,XINPUT_STATE*);
FAskPad AskPad=nullptr;
double PadAgain[4]{}; bool PadHere[4]{};

bool XboxGrip(int Index,double Now,FGrip& Out)
{
    if(!AskPad || (!PadHere[Index] && Now<PadAgain[Index])) return false;
    XINPUT_STATE Is{};
    PadHere[Index]=AskPad(DWORD(Index),&Is)==ERROR_SUCCESS;
    // To ask for one that is not there takes Windows a long time: only now and then, and never two at once.
    if(!PadHere[Index]) { PadAgain[Index]=Now+2.+Index*.37; return false; }
    const auto& G=Is.Gamepad;
    Out.Sort=1; Out.Buttons=G.wButtons;
    const SHORT Sticks[]={G.sThumbLX,G.sThumbLY,G.sThumbRX,G.sThumbRY};
    for(int i=0;i<4;i++) Out.Axis[i]=FMath::Max(-1.,Sticks[i]/32767.);
    Out.Axis[4]=G.bLeftTrigger/255.; Out.Axis[5]=G.bRightTrigger/255.;
    return true;
}

// ---------------------------------------------------------------- and of the PlayStation sort (4 and 5), by cable and without
struct FSony
{
    FString Path; HANDLE File=INVALID_HANDLE_VALUE; OVERLAPPED Over{}; uint8 Box[256]{}; bool bWaits=false, bFive=false, bGone=false;
    FGrip Now; double Heard=-9.;
    ~FSony()
    {
        if(File!=INVALID_HANDLE_VALUE) { if(bWaits) { DWORD Got=0; CancelIoEx(File,&Over); GetOverlappedResult(File,&Over,&Got,1); } CloseHandle(File); }
        if(Over.hEvent) CloseHandle(Over.hEvent);
    }
    void Read(int Size)
    {
        const uint8* R=Box; const uint8 *Lever=nullptr,*Face=nullptr,*Trigger=nullptr;
        if(R[0]==0x01 && bFive && Size>=40) { Lever=R+1; Trigger=R+5; Face=R+8; }
        else if(R[0]==0x01 && Size>=10) { Lever=R+1; Face=R+5; Trigger=R+8; }
        else if(R[0]==0x31 && bFive && Size>=12) { Lever=R+2; Trigger=R+6; Face=R+9; }
        else if(R[0]==0x11 && !bFive && Size>=12) { Lever=R+3; Face=R+7; Trigger=R+10; }
        else return;
        FGrip G; G.Sort=2;
        for(int i=0;i<4;i++) { const double V=(Lever[i]-127.5)/127.5; G.Axis[i]=i%2?-V:V; }
        G.Axis[4]=Trigger[0]/255.; G.Axis[5]=Trigger[1]/255.;
        static const uint16 Hat[]={XINPUT_GAMEPAD_DPAD_UP,XINPUT_GAMEPAD_DPAD_UP|XINPUT_GAMEPAD_DPAD_RIGHT,XINPUT_GAMEPAD_DPAD_RIGHT,XINPUT_GAMEPAD_DPAD_RIGHT|XINPUT_GAMEPAD_DPAD_DOWN,
            XINPUT_GAMEPAD_DPAD_DOWN,XINPUT_GAMEPAD_DPAD_DOWN|XINPUT_GAMEPAD_DPAD_LEFT,XINPUT_GAMEPAD_DPAD_LEFT,XINPUT_GAMEPAD_DPAD_LEFT|XINPUT_GAMEPAD_DPAD_UP};
        if((Face[0]&15)<8) G.Buttons|=Hat[Face[0]&15];
        static const struct { int Byte; uint8 Bit; uint16 Is; } Map[]={{0,0x20,XINPUT_GAMEPAD_A},{0,0x40,XINPUT_GAMEPAD_B},{0,0x10,XINPUT_GAMEPAD_X},{0,0x80,XINPUT_GAMEPAD_Y},
            {1,0x01,XINPUT_GAMEPAD_LEFT_SHOULDER},{1,0x02,XINPUT_GAMEPAD_RIGHT_SHOULDER},{1,0x10,XINPUT_GAMEPAD_BACK},{1,0x20,XINPUT_GAMEPAD_START},{1,0x40,XINPUT_GAMEPAD_LEFT_THUMB},{1,0x80,XINPUT_GAMEPAD_RIGHT_THUMB}};
        for(const auto& Each:Map) if(Face[Each.Byte]&Each.Bit) G.Buttons|=Each.Is;
        Now=G;
    }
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
            bWaits=false; Read(int(Got)); Heard=Time;
        }
    }
};
TArray<TUniquePtr<FSony>> Sony; double SonyAgain=0.;

void FindSony(double Now)
{
    if(Now<SonyAgain) return;
    SonyAgain=Now+3.;
    Sony.RemoveAll([](const TUniquePtr<FSony>& Each) { return Each->bGone; });
    UINT Count=0;
    if(GetRawInputDeviceList(nullptr,&Count,sizeof(RAWINPUTDEVICELIST)) || !Count) return;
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
        const FString Path(Name);
        if(Sony.ContainsByPredicate([&](const TUniquePtr<FSony>& Each) { return Each->Path==Path; })) continue;
        auto One=MakeUnique<FSony>(); One->Path=Path; One->bFive=Five;
        One->File=CreateFileW(Name,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,FILE_FLAG_OVERLAPPED,nullptr);
        One->Over.hEvent=CreateEventW(nullptr,1,0,nullptr);
        if(One->File==INVALID_HANDLE_VALUE) continue;
        Sony.Add(MoveTemp(One));
        UE_LOG(LogTemp,Display,TEXT("SAMEN_BANK a controller of the PlayStation sort"));
    }
    Sony.Sort([](const TUniquePtr<FSony>& A,const TUniquePtr<FSony>& B) { return A->Path<B->Path; });
}

// The controller of this half. One: for whoever does not have the keyboard. Two: each his own.
FGrip Grip(double Now)
{
    FGrip Out;
    if(Both && Both->robot.load()) {
        // A robot plays with one controller.
        if(!bank::Keys()) { Out.Sort=1; Out.Buttons=uint16(Both->buttons.load()); for(int i=0;i<6;i++) Out.Axis[i]=Both->stick[i].load()/(i<4?32767.:255.); }
        return Out;
    }
    FindSony(Now);
    int Nth=bank::Keys()?1:0;
    for(int i=0;i<4;i++) { FGrip One; if(XboxGrip(i,Now,One) && Nth--==0) Out=One; }
    for(const auto& Each:Sony) { Each->Listen(Now); if(!Each->bGone && Now-Each->Heard<4. && Nth--==0) Out=Each->Now; }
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
        {XINPUT_GAMEPAD_BACK,EKeys::Gamepad_Special_Left},{XINPUT_GAMEPAD_START,EKeys::Gamepad_Special_Right}};
    for(const auto& Each:Buttons) if((Now.Buttons^Before.Buttons)&Each.Bit) Button(Each.Key,(Now.Buttons&Each.Bit)!=0);
    static const FKey Axes[]={EKeys::Gamepad_LeftX,EKeys::Gamepad_LeftY,EKeys::Gamepad_RightX,EKeys::Gamepad_RightY,EKeys::Gamepad_LeftTriggerAxis,EKeys::Gamepad_RightTriggerAxis};
    for(int i=0;i<6;i++) if(Now.Axis[i]!=Before.Axis[i] || Now.Axis[i]!=0.) PC->InputKey(FInputKeyEventArgs(Viewport,Device,Axes[i],float(Now.Axis[i]),float(FApp::GetDeltaTime()),1,FPlatformTime::Cycles64()));
    static const FKey Pulls[]={EKeys::Gamepad_LeftTrigger,EKeys::Gamepad_RightTrigger};
    for(int i=0;i<2;i++) if(const bool bNow=Now.Axis[4+i]>.12; bNow!=(Before.Axis[4+i]>.12)) Button(Pulls[i],bNow);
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
    // -BankMeet=60: after so many seconds the log says what lies in the memory of the card (rhi.DumpResourceMemory), for whoever looks for room.
    static double Look=0.; static const double Born=Now; if(Look==0. && !FParse::Value(FCommandLine::Get(),TEXT("BankMeet="),Look)) Look=-1.;
    if(Look>0. && Now-Born>Look && GEngine) { Look=-1.; GEngine->Exec(nullptr,TEXT("rhi.DumpMemory")); GEngine->Exec(nullptr,TEXT("rhi.DumpResourceMemory All")); }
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

bool bank::On() { return Side>=0; }
bool bank::Right() { return Side==1; }
bool bank::Keys() { return Side<0 || (Both?int(Both->keys.load())==Side:Side==0); }
bool bank::Pads() { return Holding>0; }
FString bank::Folder() { return Side==1?FPaths::ProjectSavedDir()/TEXT("Papa"):FPaths::ProjectSavedDir(); }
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
static void Dials(const TArray<TPair<const TCHAR*,float>>& All)
{
    for(const auto& Each:All) if(auto* Var=IConsoleManager::Get().FindConsoleVariable(Each.Key)) Var->Set(Each.Value,ECVF_SetByCode);
}
void bank::Begin()
{
    FString Which;
    if(!FParse::Value(FCommandLine::Get(),TEXT("Bank="),Which)) return;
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
    for(const TCHAR* Name:{TEXT("xinput1_4.dll"),TEXT("xinput1_3.dll"),TEXT("xinput9_1_0.dll")}) if(HMODULE Lib=LoadLibraryW(Name)) { AskPad=reinterpret_cast<FAskPad>(reinterpret_cast<void*>(GetProcAddress(Lib,"XInputGetState"))); if(AskPad) break; }
#endif
    // Half of the memory of the card, before anything takes its place in it.
    Dials({{TEXT("r.Streaming.PoolSize"),2600.f},{TEXT("r.Nanite.Streaming.StreamingPoolSize"),Side?384.f:512.f},{TEXT("r.Shadow.Virtual.MaxPhysicalPages"),2048.f}});      // counted on 23 December: the last two alone lay on the card twice, 2 x 1.5 GB
    FCoreDelegates::OnBeginFrame.AddStatic(&Frame);
    UE_LOG(LogTemp,Display,TEXT("SAMEN_BANK the %s half"),Side?TEXT("right"):TEXT("left"));
}

void bank::Picture()
{
    // Measured with two copies of the package of 22 December, 1720 x 1440 each (Tools/samen/meet2.ps1): the card needs 6 ms a picture for
    // each of them like this, and 12 to 16 as one game alone has it.
    Dials({{TEXT("r.VSync"),1.f},{TEXT("r.DynamicRes.MinScreenPercentage"),45.f},{TEXT("r.DynamicRes.MaxScreenPercentage"),80.f},{TEXT("r.DynamicRes.OperationMode"),2.f},
        {TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"),32.f},{TEXT("r.Lumen.Reflections.DownsampleFactor"),2.f},{TEXT("r.LumenScene.DirectLighting.UpdateFactor"),64.f},{TEXT("r.LumenScene.Radiosity.UpdateFactor"),128.f},
        {TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),4.f},{TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"),3.f},{TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"),.5f},
        {TEXT("r.VolumetricFog.GridPixelSize"),20.f},{TEXT("r.VolumetricFog.GridSizeZ"),64.f},{TEXT("r.VolumetricCloud.ViewRaySampleMaxCount"),64.f},{TEXT("r.Nanite.MaxPixelsPerEdge"),1.6f}});
}

void bank::Loaded(double Part) { if(Both && Side>=0) { Both->half[Side].loaded=uint32(FMath::Clamp(Part,0.,1.)*1000.); Both->half[Side].beat++; } }
void bank::Ready() { if(Both && Side>=0) { Both->half[Side].loaded=1000u; Both->half[Side].ready=1u; } }
void bank::Told(int Slot) { if(Both && Side>=0) Both->half[Side].slot=uint32(Slot+1); }
void bank::Where(double X,double Y,double Look,bool bMenu) { if(Both && Side>=0) { auto& He=Both->seen[Side]; He.x=int32(X*100.); He.y=int32(Y*100.); He.look=int32(Look*1000.); He.menu=bMenu?1:0; } }
int bank::Beside() { return Both && Side>=0 && Both->half[1-Side].pid.load()?int(Both->half[1-Side].slot.load())-1:-1; }
void bank::Swap() { if(Both && Side>=0) { Both->keys=1u-FMath::Min(1u,Both->keys.load()); Both->swaps++; } }
void bank::Stop() { if(Both && Side>=0) Both->stop=Both->stop.load()+1u; }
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

bool bank::StartTogether()
{
    FString Program;
    if(Side>=0 || !Starter(Program)) return false;
    FProcHandle Is=FPlatformProcess::CreateProc(*Program,*FString::Printf(TEXT("--na %u"),FPlatformProcess::GetCurrentProcessId()),true,false,false,nullptr,0,*FPaths::GetPath(Program),nullptr);
    return Is.IsValid();
}
