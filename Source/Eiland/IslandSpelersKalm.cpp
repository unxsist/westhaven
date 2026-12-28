// What a game leaves to the other half of the screen, and to nobody's eyes.
// Changing to another player starts that half again (IslandSpelersStart.cpp). While it wakes behind its curtain it takes more of the card than it ever does again:
// measured on 23 December one half has 7.7 GB there in its first ten seconds and 6.4 afterwards, and with the other half (6.4) and Windows (0.9) that does not fit in
// 16: on 28 December the card was 134 MB short and the other half fell to 6 pictures a second. -IslandKalm=<sum>, to be measured both ways with
// Tools/spelers/pakspelers.sh:  1 it fills the card more slowly while it wakes (smaller pools, no haste)   2 the processor and the card serve the other half first.
// That cost him who comes back fifteen seconds, also while the other one had pictures to spare. 4 (with 2): it looks how many pictures the other half makes; as long
// as that is smooth it goes at full speed, and the moment it is not it steps back, longer every time.
#include "CoreMinimal.h"
#include "IslandSpelersSpel.h"
#include "IslandSamenBank.h"
#include "IslandSamenHelft.h"
#include "Async/Async.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Misc/CommandLine.h"
#include "Misc/CoreDelegates.h"
#include "Misc/Parse.h"
#include "RHIGlobals.h"
#include "RenderingThread.h"
#include <atomic>
#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

namespace
{
constexpr int Usual=2;                               // won in package 10 (28 December): the other half never under 27 pictures instead of 20, its longest one 329 ms instead of 594. 6 still has to be measured
std::atomic<int> How{0};                             // what is still on of it
TFuture<void> Valve;                                 // it lives until the curtain opens

void First(bool bOther)
{
#if PLATFORM_WINDOWS
    // Windows keeps this for the whole program. A lower place in the row needs no permission; the card's (from gdi32) is not in every Windows, and then it stays as it is.
    ::SetPriorityClass(::GetCurrentProcess(),bOther?BELOW_NORMAL_PRIORITY_CLASS:NORMAL_PRIORITY_CLASS);
    using FCard=LONG(WINAPI*)(HANDLE,int); LONG Said=-1;
    if(const HMODULE Gdi=::GetModuleHandleW(L"gdi32.dll")) if(const auto Card=reinterpret_cast<FCard>(reinterpret_cast<void*>(::GetProcAddress(Gdi,"D3DKMTSetProcessSchedulingPriorityClass")))) Said=Card(::GetCurrentProcess(),bOther?1:2);
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_KALM the other half goes first: %s, processor %u, the card says %d"),bOther?TEXT("yes"):TEXT("no"),uint32(::GetPriorityClass(::GetCurrentProcess())),int(Said));
#endif
}

// On a thread of its own: while the island is being built there is no picture in which to look. It is also who puts everything back at the end, so nobody waits for it.
void Watch(const island::samen::Halves::One* Other)
{
    constexpr double Look=.25, Smooth=55., Jerks=50.;           // pictures a second: he sees sixty, and what is left of that is for the one who comes back
    double Was=FPlatformTime::Seconds(), Pace=60., Quiet=0., Need=1., Slow=0., Whole=0.; uint32 Beat=Other->beat.load(); bool bFull=false; int Steps=0;
    while((How.load()&2) && !IsEngineExitRequested()) {
        FPlatformProcess::Sleep(float(Look));
        const double Now=FPlatformTime::Seconds(), Dt=FMath::Max(.05,Now-Was); const uint32 New=Other->beat.load(); const double Here=double(New-Beat)/Dt; Was=Now; Beat=New; Pace+=(Here-Pace)*.6; (bFull?Whole:Slow)+=Dt;
        if(!(How.load()&4)) continue;
        Quiet=Here>=Smooth && Pace>=Smooth?Quiet+Dt:0.;
        if(!bFull && Quiet>=Need) { bFull=true; Quiet=0.; ++Steps; First(false); }
        else if(bFull && (Here<Jerks*.8 || Pace<Jerks)) { bFull=false; Need=FMath::Min(Need*1.7,8.); Quiet=0.; First(true); }
    }
    if(!bFull) First(false);
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_KALM ready: %.1f s behind the other half, %.1f s at full speed, %d times"),Slow,Whole,Steps);
}
}

// In the package he never sees a line of the engine over his game ("Video memory has been exhausted"): only the drawing stops, the log keeps everything. A workshop
// does see them, unless it asks for this with -IslandStil. Not at once: the engine turns them on itself after it has started this module (LaunchEngineLoop.cpp), and then
// all was as before. When the engine is ready, just before the world begins, is late enough.
void wie::Stil()
{
#if WITH_EDITOR
    if(!FParse::Param(FCommandLine::Get(),TEXT("IslandStil"))) return;
#endif
    FCoreDelegates::GetOnPostEngineInit().AddLambda([] { GAreScreenMessagesEnabled=false; });
}

void wie::KalmBegin()
{
    int Sum=Usual; const bool bAsked=FParse::Value(FCommandLine::Get(),TEXT("IslandKalm="),Sum);
    const auto* Two=bank::On()?bank::Shared():nullptr;
    if(Sum<=0 || (bank::On()?!Two || !Two->half[bank::Right()?0:1].ready.load():!bAsked)) return;          // nobody plays beside it yet
    How=Sum&7; UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_KALM %d"),How.load());
    if(How&1) bank::Calm(true);
    if(How&2) { First(true); if(Two) Valve=Async(EAsyncExecution::Thread,[Other=&Two->half[bank::Right()?0:1]] { Watch(Other); }); }
}
bool wie::Kalm() { return (How&1)!=0; }
void wie::KalmDicht() { How=0; if(Valve.IsValid()) { Valve.Wait(); Valve=TFuture<void>(); } }

// Every picture. bAway: still on its round over the island; bWaking: the curtain is shut. The pools are whole again before the curtain opens: it waits until the place is sharp.
void wie::KalmTik(bool bAway,bool bWaking)
{
    if((How&1) && !bAway) { How&=~1; bank::Calm(false); }
    if((How&2) && !bWaking) { How&=~6; if(!Valve.IsValid()) First(false); }
    // What it really is, not what was asked: the proof in the package reads this (Tools/spelers/pakblad.py).
    static bool bSaid=false; if(!bWaking && !bSaid) { bSaid=true; UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_STIL the lines of the engine on his screen are %s"),GAreScreenMessagesEnabled?TEXT("ON"):TEXT("off")); }
    // -IslandVolleKaart, only to see what he then sees: as if 134 MB do not fit. With it a workshop draws the engine's red line, and with -IslandStil beside it none.
    static const bool bFull=FParse::Param(FCommandLine::Get(),TEXT("IslandVolleKaart")); if(bFull) {
        GDemotedLocalMemorySize=134ull<<20; ENQUEUE_RENDER_COMMAND(IslandVolleKaart)([](FRHICommandListImmediate&) { GDemotedLocalMemorySize=134ull<<20; });       // the card itself says every picture that all is well
    }
    static double Next=0.; static uint64 Most=0; const uint64 Over=GDemotedLocalMemorySize;
    if(Over>0 && (Over>Most+(64ull<<20) || FPlatformTime::Seconds()>Next)) {
        Next=FPlatformTime::Seconds()+30.; Most=FMath::Max(Most,Over);
        UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_CARD %.0f MB does not fit on the card"),double(Over)/1048576.);
    }
}
double wie::Over() { return double(GDemotedLocalMemorySize)/1048576.; }
