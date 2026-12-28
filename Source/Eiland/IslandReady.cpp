// Nobody likes to watch a place being built up. What he is about to see is got ready behind a dark curtain: at the very
// start, and for a moment after every jump over the map. And the clock of the picture: how long one picture stays.
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandPace.h"
#include "IslandGrafiek.h"
#include "IslandSamenBank.h"
#include "IslandSpelersSpel.h"
#include "IslandPaint.h"
#include "IslandBuildIcons.inl"
#include "Misc/CoreDelegates.h"
#include "Misc/PackageName.h"
#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Camera/CameraComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "PipelineStateCache.h"
#include "RHIStats.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

using namespace island;

namespace
{
void Dial(const TCHAR* Name,float Value)
{
    if(auto* Each=IConsoleManager::Get().FindConsoleVariable(Name)) Each->Set(Value,ECVF_SetByCode);
}

// Behind the curtain the card may be given more at once: nobody sees the picture that takes longer.
struct FHurry { const TCHAR* Name; float Fast; float Calm=0.f; };
FHurry Hurries[]={
    {TEXT("r.Streaming.FramesForFullUpdate"),1.f},
    {TEXT("r.Streaming.MaxTempMemoryAllowed"),400.f}};
bool bHurry=false;

void Hurry(bool On)
{
    On=On && !wie::Kalm();                           // the other half plays: no haste
    if(On==bHurry) return;
    bHurry=On;
    for(FHurry& Each:Hurries) if(auto* Var=IConsoleManager::Get().FindConsoleVariable(Each.Name)) {
        if(On) Each.Calm=Var->GetFloat();
        Var->Set(On?Each.Fast:Each.Calm,ECVF_SetByCode);
    }
}
}

// The beat of the screen he plays on, and the limits that belong to it.
void AIslandPilot::KeepTime()
{
    if(bTest) return;
    const int Rate=FMath::Clamp(FPlatformMisc::GetMaxRefreshRate(),50,240);
    const bool Screen=!bSession && !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"));
    Rhythm.beat=Screen?1./Rate:0.;
    // The sharpness gives way before a beat is missed, whatever the screen. The card aims a tenth below this number and the
    // rest of a picture takes a millisecond more; with 15.2 one picture in seventy came too late for sixty a second.
    // A faster screen gets every second picture (or every third) as long as that is sixty or more: a budget of five
    // milliseconds would only make the whole island blurred, and one beat long, the next one short.
    float Goal=float(Rate); for(int Each=2;Rate/float(Each)>=59.f;++Each) Goal=Rate/float(Each);
    Dial(TEXT("r.DynamicRes.FrameTimeBudget"),(bank::On()?435.f:870.f)/Goal);      // two halves share the card
    // The screen sets the pace. A fixed limit below it would skip a picture now and then; the one in WatchCurtain lies just
    // above it and only counts if the driver was told not to wait for the screen.
    // One picture fewer in the queue between his hands and the screen.
    Dial(TEXT("r.GTSyncType"),1.f);
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_PACE %d pictures a second, %s"),Rate,Screen?TEXT("with the screen"):TEXT("without a screen"));
}

// Is everything in the picture there? No shaders still being made, no textures still coming, and a card that has
// caught its breath. (The engine's own count of waiting textures stays at zero in a packaged game.)
bool AIslandPilot::PlaceReady(double Real) const
{
    static int64 Held=0; static int Still=0;
    FTextureMemoryStats Now; RHIGetTextureMemoryStats(Now);
    Still=FMath::Abs(int64(Now.StreamingMemorySize)-Held)<(2<<20)?Still+1:0;
    Held=int64(Now.StreamingMemorySize);
    return Real<.03 && Still>4 && PipelineStateCache::NumActivePrecacheRequests()==0;
}

void AIslandPilot::WatchCurtain(double Real)
{
    auto& Veil=Globe.Veil;
    static const bool Open=FParse::Param(FCommandLine::Get(),TEXT("IslandNoCurtain"));    // to see what it hides
    if(Open && !bWaking) { Veil.shut=false; Veil.cover=0.; }
    if(!bTest) Hurry(Veil.shut);
    if(Rhythm.beat>0.) {
        // Nobody looks at a game behind another window: it leaves the machine alone then.
        static double Away=0.; static float Limit=0.f;
        Away=FApp::HasFocus() || bank::On()?0.:Away+Real;           // of two halves only one can be in front
        const float Wanted=Away>3.?30.f:float(FMath::RoundToInt(1./Rhythm.beat))+5.f;
        if(Wanted!=Limit) { Limit=Wanted; Dial(TEXT("t.MaxFPS"),Limit); }
    }
    // Tidying up the memory takes a few milliseconds once a minute. Behind the curtain nobody sees them.
    static double Tidied=0.; Tidied+=Real;
    if(Veil.shut && Veil.age>0. && Tidied>15. && GEngine && !bTest) { Tidied=0.; GEngine->ForceGarbageCollection(false); }
    if(Veil.shut || Veil.cover>0.) Veil.Step(Real,PlaceReady(Real));
    pace::Dark(Veil.shut?1:0);
    grafiek::Kijk(Real,!Veil.shut && !bWaking && FApp::HasFocus() && !bTest);
}

// Everybody's heads, clothes and hats come in on the side while the island is built, so that nobody has to wait for the
// first hat he tries on.
void AIslandPilot::FetchCast()
{
    if(bTest) return;
    TArray<FAssetData> Found;
    FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get().GetAssetsByPath(TEXT("/Game/Generated/Hero/Meshes"),Found,false);
    FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get().GetAssetsByPath(TEXT("/Game/Generated/Pet/Meshes"),Found,false);    // and his dog, the kennel, the gulls
    FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get().GetAssetsByPath(TEXT("/Game/Generated/Dino/Meshes"),Found,false);   // and the dinosaurs
    FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get().GetAssetsByPath(TEXT("/Game/Generated/Dieren/Meshes"),Found,false); // and the animals he rides on
    FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get().GetAssetsByPath(TEXT("/Game/Stadion/Meshes"),Found,false);          // and the two teams of the stadium, with the zebra
    FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get().GetAssetsByPath(TEXT("/Game/Island/Held"),Found,false);           // and what comes out of the hands of his suits
    for(const FAssetData& Each:Found) {
        Fetching++;
        LoadPackageAsync(Each.PackageName.ToString(),FLoadPackageAsyncDelegate::CreateWeakLambda(this,[this,Name=Each.AssetName](const FName&,UPackage* Pack,EAsyncLoadingResult::Type) {
            Fetching--;
            if(UObject* Thing=Pack?StaticFindObjectFast(nullptr,Pack,Name):nullptr) Cupboard.Add(Thing);
        }));
    }
    // The sheets with the pictures of the map, the rides, the logo and the building tray as well: read at the moment he first
    // opened the map, they held the picture for a third of a second.
    const TCHAR* Sheets[]={Dash::Asset,Dash::Play::Asset,Dash::Play::Photos,Dash::Rides::Asset,Dash::Logo::Asset,Dash::Logo::Picture,Dash::Bouw::Asset,TEXT("/Game/Island/Scenery/T_WesthavenWork.T_WesthavenWork")};
    TArray<FString> Wanted; for(const TCHAR* Each:Sheets) Wanted.Add(Each);
    for(const char* Id:paws::BreedId) { const FString Name=FString(TEXT("T_face_"))+ANSI_TO_TCHAR(Id); Wanted.Add(FString::Printf(TEXT("/Game/Generated/Pet/Textures/%s.%s"),*Name,*Name)); }
    // What only shows once it is needed: tracks in the snow, the parachute of a present, and the glass of a ride he stands behind.
    for(const TCHAR* Each:{TEXT("Pootje"),TEXT("Voetstap"),TEXT("Bandspoor"),TEXT("Parachute"),TEXT("SnoerWarm"),TEXT("Sneeuwpop")}) Wanted.Add(FString::Printf(TEXT("/Game/Kerst/SM_Kerst%s.SM_Kerst%s"),Each,Each));
    Wanted.Add(TEXT("/Game/Island/Mods/M_ModGlass.M_ModGlass"));
    // And what every cabin has: the glass with rain on it, the dials, the mirrors, the wipers.
    for(const TCHAR* Each:{TEXT("M_CabinGlass"),TEXT("M_CabinDials"),TEXT("M_CabinPlain"),TEXT("M_CabinSpiegel"),TEXT("SM_Spiegel"),TEXT("SM_Poppetje"),TEXT("SM_Klokhuis"),TEXT("SM_Botskussen")}) Wanted.Add(FString::Printf(TEXT("/Game/Island/Cabin/%s.%s"),Each,Each));
    for(const TCHAR* Each:{TEXT("/Game/Stadion/SM_StadionBeker.SM_StadionBeker"),TEXT("/Game/Stadion/SM_StadionIjsBal.SM_StadionIjsBal"),TEXT("/Game/Stadion/Textures/T_held_bones.T_held_bones"),TEXT("/Game/Plek/SM_PlekBal.SM_PlekBal")}) Wanted.Add(Each);
    for(const FString& Each:Wanted) {
        const FString Pack_=FPackageName::ObjectPathToPackageName(Each);
        if(Each.IsEmpty() || !FPackageName::DoesPackageExist(Pack_)) continue;
        Fetching++;
        LoadPackageAsync(Pack_,FLoadPackageAsyncDelegate::CreateWeakLambda(this,[this,Name=FName(*FPackageName::ObjectPathToObjectName(Each))](const FName&,UPackage* Pack,EAsyncLoadingResult::Type) {
            Fetching--;
            if(UObject* Thing=Pack?StaticFindObjectFast(nullptr,Pack,Name):nullptr) Cupboard.Add(Thing);
        }));
    }
    // Whatever is still read on the spot while he plays stands in the log, with its name: that is a hitch to be won.
    FCoreDelegates::OnSyncLoadPackage.AddWeakLambda(this,[this](const FString& Name) { if(!bWaking && Game.time>0.) UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_LATE %s"),*Name); });
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_CAST %d to fetch"),Fetching);
}

// A shader that is needed for the first time holds up the picture until the card has it, and the engine cannot know all
// of them beforehand. So before he sees anything the whole island passes by once behind the curtain: his house, the
// ship, the towns, under water, in the sky, by day and by night, in rain and storm.
void AIslandPilot::Rouse(double Real)
{
    struct FLook { FString Name; Pose At; double Pitch; Climate Sky; double Hour; bool Map; };
    static TArray<FLook> Looks;
    static int Now=0, Frame=0;
    static Pose Home; static Weather Outside; static double Yaw=0., Pitch=0.; static bool Film=false, Swim=false, Loud=false;
    static FPSORuntimeCreationStats Made;
    constexpr int Mirrors=3;                                     // their place in the row: right after home
    if(bSession && !pace::bOn) { pace::Start(); pace::Scene(TEXT("wakker worden")); }
    if(!Looks.Num()) {
        Home=Game.Player(); Outside=Game.weather; Yaw=ViewYaw; Pitch=ViewPitch; Film=bFilm; Swim=Game.swim; Loud=Sounds.bReady;
        bFilm=false;
        const Climate Skies[]={Climate::Sunny,Climate::Storm,Climate::Cloudy,Climate::Sunny,Climate::Rain,Climate::Sunny,Climate::Mist};
        const double Hours[]={9.5,23.,14.,19.2,12.,1.5,7.};
        const auto Look=[&](const FString& Name,double X,double Y,double Z,double Turn,double Up) {
            const int N=Looks.Num();
            Pose P; P.x=X; P.y=Y; P.z=Z; P.yaw=Turn;
            Looks.Add({Name,P,Up,Skies[N%7],Hours[N%7],false});
        };
        const auto Around=[&](const FString& Name,double X,double Y) { Look(Name,X,Y,FMath::Max(0.,Surface(X,Y)),Looks.Num()*1.3,-.1); };
        // Where he is now comes first, and last as well.
        for(int i=0;i<3;i++) Look(TEXT("thuis"),Home.x,Home.y,Home.z,Home.yaw+i*2.1,-.12);
        for(const FHome& Place:Homes) if(Place.Plan) for(int i=0;i<Place.Plan->nookCount;i++) {
            const Nook& N=Place.Plan->nooks[i];
            static const char* Ids[]={"voordeur","hal","aquarium","zwembad","garageplek_2","kade","promenade","theater","helidek"};
            for(const char* Id:Ids) if(!FCStringAnsi::Strcmp(Id,N.id)) Look(UTF8_TO_TCHAR(Id),Place.Plan->x+N.x,Place.Plan->y+N.y,Place.Plan->z+N.z,N.yaw,-.12);
        }
        static const int Trips[]={0,4,11,12,15,20,21,22,23,25,26};      // and the farm and the waterfall: wool, manes and falling water have shaders of their own
        for(const Spot& Each:Atlas->Spots()) for(int Trip:Trips) if(Each.trip==Trip) Around(UTF8_TO_TCHAR(Each.name),Each.x,Each.y);
        Look(TEXT("dinopoort"),dino::Gate.X(),dino::Gate.Y()-20.,Ground,PI*.5,-.05); Look(TEXT("dinodal"),dino::Valley.X()+30.,dino::Valley.Y()-20.,Ground,2.2,-.05);
        for(double D=10.;D<500.;D+=10.) if(const double X=BeachX+(Terrain(BeachX+D,BeachY)<-6.?D:-D); Terrain(X,BeachY)<-6.) { Look(TEXT("onder water"),X,BeachY,-4.,0.,-.1); Looks.Last().Sky=Climate::Sunny; Looks.Last().Hour=12.; break; }
        Look(TEXT("stadion"),at::SX(664.),at::SY(-34.),Ground,.55,-.02); Look(TEXT("het veld"),PitchX,PitchY-20.,Ground+.16,UE_DOUBLE_HALF_PI,.05);
        Look(TEXT("raketbasis"),RocketX+9.,RocketY+137.1,3.06,-PI*.5,.3);
        Look(TEXT("ruimtestation"),Spaceport::StationX,Spaceport::StationY,Spaceport::StationZ+2.,0.,-.1);
        // Every sort of weather at every time of the day, by the quay of the ship and in the village.
        for(int Sort=0;Sort<int(Climate::Count);Sort++) for(const double Hour:{13.,19.,23.}) {
            Look(TEXT("weer"),LinerX-34.,LinerY-60.+Sort*12.,Ground,Sort*1.2,.05);
            Looks.Last().Sky=Climate(Sort); Looks.Last().Hour=Hour;
        }
        Look(TEXT("in de lucht"),Home.x,Home.y,180.,1.,-.35);
        Look(TEXT("wolken"),Home.x,Home.y,700.,1.,.1);
        Looks[1].Map=true;
        // The mirrors of a car take their first pictures early on, in the street, by day, in a wet night and in the snow: the very first one can
        // take the card many seconds (IslandSpiegel.cpp). Put in between afterwards, so that every other place keeps its own weather.
        for(int i=0;i<3;i++) {
            Pose P; P.x=-300.; P.y=0.; P.z=FMath::Max(0.,Surface(P.x,P.y)); P.yaw=0.;
            const Climate Sort[]={Climate::Sunny,Climate::Rain,Climate::Snow}; const double Hour[]={13.,22.5,16.5};
            Looks.Insert(FLook{TEXT("spiegel"),P,-.05,Sort[i],Hour[i],false},Mirrors+i);
        }
    }
    Waking+=Real;
    Intro.Load=.66+.34*Now/FMath::Max(1,Looks.Num()); bank::Loaded(Intro.Load);
    Sounds.bReady=false;
    // The way back has to be walked, also when the time is up between two pictures: without that he stood in the dark for 99 s, and then by the quay in a storm.
    static bool bBack=false; wie::KalmTik(!bBack,true);
    // How long the longest picture of each look stayed, by the clock on the wall: the time the game gets to hear is never more than .4 s.
    static double Clock=0., Longest=0.;
    { const double Is=FPlatformTime::Seconds(); if(Clock>0.) Longest=FMath::Max(Longest,Is-Clock); Clock=Is; }
    if(!bBack) {
        Pose& Me=Game.fleet[Game.active];
        if(Now<Looks.Num() && Waking<14.) {
        const FLook& L=Looks[Now];
        if(Frame==0) {
            Made=PipelineStateCache::GetPSORuntimeCreationStats();
            Me=L.At; Game.swim=L.At.z<-1.; ViewYaw=L.At.yaw; ViewPitch=L.Pitch;
            Game.weather.Set(L.Sky,L.Hour); Game.weather.flash=.6; Game.weather.bolts++; Game.weather.boltX=Me.x+200.*FMath::Cos(Me.yaw); Game.weather.boltY=Me.y+200.*FMath::Sin(Me.yaw);
            if(auto* PC=Cast<APlayerController>(GetController()); PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetGameCameraCutThisFrame();
        }
        else if(Frame==1 && Heavens.Moon && Heavens.Moon->IsVisible()) {
            // The moon, wherever it stands tonight.
            const FVector To=(Heavens.Moon->GetComponentLocation()-Camera->GetComponentLocation()).GetSafeNormal();
            ViewYaw=FMath::Atan2(To.Y,To.X); ViewPitch=FMath::Min(.5,FMath::Asin(To.Z));
        }
        bMap=L.Map;
        UpdateWorld(Frame==0?0.:1./60.);
        if(Now>=Mirrors && (Now<Mirrors+3 || Frame==1)) MirrorBuild(nullptr,nullptr);
        const FVector Ahead(FMath::Cos(Me.yaw),FMath::Sin(Me.yaw),0.);
        if(Frame==0 && Now<2) WarmVuurwerk(FVector(Me.x,Me.y,Me.z+1.6)+Ahead*9.);
        for(int i=0;i<8;i++) Effects.Emit(FVector(Me.x,Me.y,Me.z+1.)+Ahead*6.,FVector::ZeroVector,FLinearColor(1.f,1.f,1.f,.5f),EIslandMask(i),.2,.4,0.,0.);
        if(++Frame>=(FParse::Param(FCommandLine::Get(),TEXT("IslandSurvey"))?6:3)) {
            const auto Then=PipelineStateCache::GetPSORuntimeCreationStats();
            if(Now==12 && FParse::Param(FCommandLine::Get(),TEXT("IslandPlay")) && FCString::Strifind(FCommandLine::Get(),TEXT("IslandShow="))) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots/wakker.png"),true,false);
            UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_WAKING %-18s %d shaders, at %.2f s, longest %.0f ms"),*L.Name,int(Then.TotalPSOCreations-Made.TotalPSOCreations),Waking,Longest*1000.);
            Frame=0; Now++; Longest=0.;
        }
        if(Now<Looks.Num() && Waking<14.) return;
        }
        // Back to where he was, as if nothing happened.
        bBack=true; DouseVuurwerk();
        Me=Home; Game.swim=Swim; Game.weather=Outside; ViewYaw=Yaw; ViewPitch=Pitch; bMap=false;
        if(bTitle) OpenTitle(Film);
        UpdateWorld(0.);
        if(bTitle) TitleView();
        Globe.Veil.Fall(.2,FMath::Max(1.5,20.-Waking));
        return;
    }
    if(Fetching>0 && Waking<20.) Globe.Veil.good=0;
    if(Globe.Veil.shut) { UpdateWorld(1./60.); if(bTitle) TitleView(); return; }
    Sounds.bReady=Loud; bFilm=Film; bWaking=false; MirrorBuild(nullptr,nullptr); if(!bank::Right()) bank::Ready();      // his father first goes and stands beside him (SamenBank)
    if(bTitle) DropTitle();
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_WAKING done after %.2f s, %d in the cupboard"),Waking,Cupboard.Num());
}
