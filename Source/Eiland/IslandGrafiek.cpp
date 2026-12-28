#include "IslandGrafiek.h"
#include "IslandSamenBank.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "RHI.h"
#include "RHIStats.h"

namespace grafiek
{
namespace
{
// Low, medium, high. Ultra is what the dial stood on when the game began. What weighs most stands on top: the light that bounces, the shadows, the clouds.
struct FDial { const TCHAR* Name; float Laag,Middel,Hoog; float Ultra=0.f; bool bThere=false; };
FDial Dials[]={
    {TEXT("r.DynamicRes.MinScreenPercentage"),40.f,45.f,50.f},{TEXT("r.DynamicRes.MaxScreenPercentage"),75.f,80.f,88.f},
    {TEXT("r.Lumen.DiffuseIndirect.Allow"),0.f,1.f,1.f},{TEXT("r.Lumen.Reflections.Allow"),0.f,1.f,1.f},{TEXT("r.LumenScene.DirectLighting.UpdateFactor"),64.f,64.f,32.f},{TEXT("r.LumenScene.Radiosity.UpdateFactor"),128.f,128.f,64.f},
    {TEXT("r.Lumen.ScreenProbeGather.DownsampleFactor"),32.f,32.f,16.f},{TEXT("r.Lumen.Reflections.DownsampleFactor"),2.f,2.f,1.f},{TEXT("r.Lumen.TraceMeshSDFs.Allow"),0.f,0.f,1.f},
    {TEXT("r.Shadow.Virtual.Enable"),0.f,1.f,1.f},{TEXT("r.Shadow.CSM.MaxCascades"),3.f,3.f,4.f},{TEXT("r.Shadow.MaxCSMResolution"),2048.f,2048.f,2048.f},{TEXT("r.Shadow.DistanceScale"),.35f,.8f,1.f},
    {TEXT("r.Shadow.Virtual.SMRT.RayCountDirectional"),2.f,4.f,6.f},{TEXT("r.Shadow.Virtual.SMRT.SamplesPerRayDirectional"),2.f,3.f,4.f},{TEXT("r.Shadow.Virtual.ResolutionLodBiasDirectional"),1.f,.5f,0.f},
    {TEXT("r.VolumetricFog"),0.f,1.f,1.f},{TEXT("r.VolumetricFog.GridPixelSize"),24.f,20.f,16.f},{TEXT("r.VolumetricFog.GridSizeZ"),48.f,64.f,80.f},
    {TEXT("r.VolumetricCloud.ViewRaySampleMaxCount"),32.f,64.f,96.f},{TEXT("r.VolumetricCloud.ShadowMap"),0.f,1.f,1.f},{TEXT("r.VolumetricRenderTarget.Mode"),0.f,0.f,1.f},
    {TEXT("r.Nanite.MaxPixelsPerEdge"),2.6f,1.6f,1.2f},{TEXT("r.ViewDistanceScale"),.6f,.8f,1.f},{TEXT("r.DistanceFieldAO"),0.f,1.f,1.f},
    {TEXT("r.AntiAliasingMethod"),2.f,4.f,4.f},{TEXT("r.TemporalAA.Upsampling"),1.f,1.f,1.f},{TEXT("r.TSR.History.R11G11B10"),1.f,1.f,1.f},
    {TEXT("r.MotionBlurQuality"),0.f,2.f,3.f},{TEXT("r.BloomQuality"),3.f,4.f,5.f},{TEXT("r.DepthOfFieldQuality"),0.f,1.f,2.f},{TEXT("r.MaxAnisotropy"),2.f,4.f,8.f},{TEXT("r.LightShaftQuality"),0.f,1.f,1.f},
    {TEXT("r.Water.SingleLayer.Reflection"),2.f,1.f,1.f},{TEXT("r.SkylightIntensityMultiplier"),1.f,1.f,1.f}};
int Kies=Standen, Stand_=Ultra, Breed=1920, Hoogte=1080; bool bBegun=false; double Slow=0., Seen=0., Rest=0.;
FString Boek() { return FPaths::ProjectSavedDir()/TEXT("Grafiek.txt"); }
void Schrijf() { FFileHelper::SaveStringToFile(FString::Printf(TEXT("%d %d"),Kies,Stand_),*Boek()); }

void Zet(int To)
{
    Stand_=FMath::Clamp(To,int(Laag),int(Ultra)); Slow=Seen=0.; Rest=6.;
    for(FDial& D:Dials) if(D.bThere) if(auto* Each=IConsoleManager::Get().FindConsoleVariable(D.Name)) {
        const float V=Stand_==Ultra?D.Ultra:Stand_==Hoog?D.Hoog:Stand_==Middel?D.Middel:D.Laag; if(Each->GetFloat()!=V) Each->Set(V,ECVF_SetByCode); }
    // How many textures fit: a third of the card at most, and never more than it was made for.
    FTextureMemoryStats Card; RHIGetTextureMemoryStats(Card); const float Has=float(FMath::Max<int64>(Card.DedicatedVideoMemory,int64(1)<<30)>>20);
    if(!bank::On()) if(auto* Pool=IConsoleManager::Get().FindConsoleVariable(TEXT("r.Streaming.PoolSize"))) Pool->Set(FMath::Clamp(Has*.36f,700.f,Stand_==Ultra?6000.f:Stand_==Hoog?4500.f:Stand_==Middel?2600.f:1300.f),ECVF_SetByCode);
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_GRAPHICS %d (%s)"),Stand_,Kies==Standen?TEXT("by itself"):TEXT("chosen"));
}

// What this card can do. The little test of the engine takes about a second; a card inside the processor never gets more than low.
// Measured: an RX 9070 XT gives 578 points (375 at 3440 x 1440) and plays ultra there with room to spare; the chip in its processor gives 24 and is indeed thirty times as slow; the other steps follow from that.
int Raad()
{
    double Points=-1.; if(auto* Own=GEngine?GEngine->GetGameUserSettings():nullptr) { Own->RunHardwareBenchmark(10,1.f,1.f); Points=Own->GetLastGPUBenchmarkResult(); }
    FTextureMemoryStats Card; RHIGetTextureMemoryStats(Card); const double Memory=Card.DedicatedVideoMemory/1073741824., Load=FMath::Sqrt(double(Breed)*Hoogte/(1920.*1080.)), Worth=Points/FMath::Max(.6,Load);
    int Out=Worth<0.?(Memory<5.5?Laag:Memory<7.5?Middel:Memory<11.?Hoog:Ultra):Worth<100.?Laag:Worth<190.?Middel:Worth<320.?Hoog:Ultra;
    if(GRHIDeviceIsIntegrated || Memory<3.5) Out=Laag; else if(Memory<5.5) Out=FMath::Min(Out,int(Middel)); else if(Memory<7.5) Out=FMath::Min(Out,int(Hoog));
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_CARD %s: %.0f points, %.1f GB, %s, %d x %d: %d"),*GRHIAdapterName,Points,Memory,GRHIDeviceIsIntegrated?TEXT("in the processor"):TEXT("a card of its own"),Breed,Hoogte,Out);
    return Out;
}
}

void Begin(int Wide,int High,bool bHadGame)
{
    Breed=FMath::Max(640,Wide); Hoogte=FMath::Max(360,High);
    if(bank::On()) return;                       // two halves on one PC have dials of their own (IslandSamenBank.cpp)
    if(!bBegun) for(FDial& D:Dials) if(auto* Each=IConsoleManager::Get().FindConsoleVariable(D.Name)) { D.Ultra=Each->GetFloat(); D.bThere=true; } else UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_GRAPHICS no dial %s"),D.Name);
    bBegun=true; int Asked=-1; FString Text; TArray<FString> Words;
    if(FParse::Value(FCommandLine::Get(),TEXT("IslandGrafiek="),Asked)) { Kies=FMath::Clamp(Asked,0,int(Standen)); Zet(Kies==Standen?Raad():Kies); return; }
    if(FFileHelper::LoadFileToString(Text,*Boek()) && Text.ParseIntoArrayWS(Words)>=2) { Kies=FMath::Clamp(FCString::Atoi(*Words[0]),0,int(Standen)); Zet(Kies==Standen?FCString::Atoi(*Words[1]):Kies); return; }
    // Who played before there was a choice keeps the picture he knows.
    Kies=Standen; Zet(bHadGame?int(Ultra):Raad()); Schrijf();
}

void Kiezen(int Welke)
{
    if(!bBegun) return;
    Kies=FMath::Clamp(Welke,int(Laag),int(Standen)); Zet(Kies==Standen?Raad():Kies); Schrijf();
}
void Volgende() { Kiezen(Kies==Standen?int(Laag):Kies+1); }

// Twenty seconds in a row under forty pictures a second, although the picture is as coarse as it may be: a step down. Never up by itself: that would go to and fro.
void Kijk(double Seconds,bool bCalm)
{
    if(!bBegun || Kies!=Standen || Stand_==Laag || !bCalm || Seconds<=0. || Seconds>.5) { Seen=Slow=0.; return; }
    if((Rest-=Seconds)>0.) return;
    Seen+=Seconds; Slow+=Seconds>1./40.?Seconds:0.;
    if(Seen<20.) return;
    const bool bDown=Slow>Seen*.7; Seen=Slow=0.; if(bDown) { Zet(Stand_-1); Schrijf(); }
}

int Nu() { return Stand_; }
bool Vanzelf() { return Kies==Standen; }
const TCHAR* Naam()
{
    static const TCHAR* Names[]={TEXT("Beeld laag"),TEXT("Beeld middel"),TEXT("Beeld hoog"),TEXT("Beeld ultra")};
    return Kies==Standen?TEXT("Beeld vanzelf"):Names[Stand_];
}
}
