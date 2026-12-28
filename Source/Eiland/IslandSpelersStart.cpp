// Who plays: from the folders on the disk to the game, and from one player to another. The choice comes before the island is built, so that nobody waits
// twice and nothing of one player can be left when the next one begins. Another player in the middle of a game is a new game as well: this program starts
// itself again, straight into him, and shows its painting until the new one shows the same. Everything that a game keeps in its memory goes with it.
#include "IslandGame.h"
#include "IslandSpelersSpel.h"
#include "IslandSamenBank.h"
#include "Async/Async.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformSplash.h"
#include "IslandSpeaker.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeLock.h"
#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#include <windows.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

using namespace island;
namespace sp=island::spelers;

namespace
{
FString From(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }
std::string To(const FString& S) { return std::string(TCHAR_TO_UTF8(*S)); }
FCriticalSection Lock;                               // the save is written on a thread of its own, and the screen reads the same folders
int Now=sp::Nobody, Known=sp::Nobody, Tint=0; std::string Name;      // Known: whose save has been read
std::shared_ptr<void> Mine;
std::string When;                                    // this evening: the name of its copies

sp::Book& Book()
{
    static sp::Book All(sp::Real(),[] { FString S=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()); FPaths::NormalizeDirectoryName(S); return To(S); }());
    return All;
}
void Told() { for(const std::string& Each:Book().log) UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_WIE %s"),*From(Each)); Book().log.clear(); }
FString Room() { return FPaths::ProjectSavedDir()/TEXT("Spelers"); }
FString Asks(int Side) { return Room()/(Side==1?TEXT("Kies-rechts.txt"):TEXT("Kies-links.txt")); }
}

bool wie::Open()
{
    FScopeLock On(&Lock);
    static bool bDone=false, bAny=false; if(bDone) return bAny;
    bDone=true; When=sp::Stamp();
    // Two halves start at the same moment: one of them moves the save of before, the other one waits until that is done.
    const double Since=FPlatformTime::Seconds(); while(!Book().Open(When) && FPlatformTime::Seconds()-Since<30.) FPlatformProcess::Sleep(.05f);
    const auto All=Book().All(); bAny=!All.empty();
    FString Who; for(const int Id:All) Who+=FString::Printf(TEXT(" %d"),Id);
    Told(); UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_WIE players:%s, last %d, looked in %.2f s"),*Who,Book().Last(Side()),FPlatformTime::Seconds()-Since);
    return bAny;
}
int wie::Id() { return Now; }
int wie::Side() { return !bank::On()?-1:bank::Right()?1:0; }
int& wie::Kleur() { return Tint; }
std::string& wie::Zelf() { return Name; }

int wie::Asked()
{
    FScopeLock On(&Lock);
    const auto All=Book().All(); const auto Has=[&](int Id) { return Id==sp::Papa || std::find(All.begin(),All.end(),Id)!=All.end(); };
    int Id=sp::Nobody;
    if(bank::On()) {
        // Half a screen that chose somebody else a moment ago and was started again by "Samen spelen".
        const FString File=Asks(Side()); FString Text; const double Old=(FDateTime::UtcNow()-IFileManager::Get().GetTimeStamp(*File)).GetTotalSeconds();
        if(FFileHelper::LoadFileToString(Text,*File,FFileHelper::EHashOptions::None,FILEREAD_Silent)) { IFileManager::Get().Delete(*File,false,true,true); if(Old<180. && Has(FCString::Atoi(*Text))) return FCString::Atoi(*Text); }
    }
    // And what "Samen spelen" says every time it starts this half comes after that (-Speler=, IslandSpelersErbij.cpp).
    if(FParse::Value(FCommandLine::Get(),TEXT("Speler="),Id) && Has(Id)) return Id;
    // A game that nobody sits in front of has nobody to choose either (-IslandWie: the test that does choose).
    const TCHAR* Words=FCommandLine::Get();
    if((FParse::Param(Words,TEXT("unattended")) || FParse::Param(Words,TEXT("IslandPlay")) || FParse::Param(Words,TEXT("IslandNoWake"))) && !FCString::Stristr(Words,TEXT("-IslandWie"))) {
        Id=Book().Last(Side()); if(Id==sp::Nobody) { Id=Book().New(0,0,When); Told(); }
        return Id==sp::Nobody?1:Id;
    }
    return sp::Nobody;
}

bool wie::Take(int Id)
{
    FScopeLock On(&Lock);
    if(Id==Now) return true;
    auto His=Book().Claim(Id); if(!His) { UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_WIE player %d plays already somewhere else"),Id); return false; }
    Mine=std::move(His); Now=Id; Book().Last(Side(),Id); bank::Plays(From(Book().Folder(Id))); Told();
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_WIE player %d plays"),Id);
    return true;
}
int wie::New(int Kid,int Kleur)
{
    FScopeLock On(&Lock); const int Id=Book().New(Kid,Kleur,sp::Stamp()); Told();
    // What his hands know already begins at nothing, also when somebody else had this place before.
    if(Id!=sp::Nobody && GConfig) { GConfig->SetInt(TEXT("Westhaven"),*FString::Printf(TEXT("FirstSteps%d"),Id),0,GGameUserSettingsIni); GConfig->Flush(false,GGameUserSettingsIni); }
    return Id;
}
bool wie::Read(FString& Text)
{
    FScopeLock On(&Lock); std::string Why; const std::string Bytes=Book().Load(Now,When,Why); Told();
    if(!Why.empty()) UE_LOG(LogTemp,Warning,TEXT("WESTHAVEN_WIE player %d: %s"),Now,*From(Why));
    const sp::Card C=sp::CardOf(Bytes,Now); Tint=C.kleur; Name=C.naam; Known=Now;
    Text=From(sp::Plain(Bytes)); return !Text.IsEmpty();
}
void wie::Keep()
{
    FScopeLock On(&Lock); if(Now==sp::Nobody) return;
    std::string Why; Book().Keep(Now,When,Why); Book().Note(Now); Told(); UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_WIE player %d: %s"),Now,*From(Why));
}
void wie::Write(const FString& Text)
{
    FScopeLock On(&Lock); if(Now==sp::Nobody) return;
    // Between choosing and building the game is still empty. Whatever asks for it then: an empty game never goes over what he has.
    if(Known!=Now) { UE_LOG(LogTemp,Warning,TEXT("WESTHAVEN_WIE nothing written for player %d: his save has not been read yet"),Now); return; }
    static bool bSaid=false; const bool bGood=Book().Save(Now,sp::Packed(To(Text)));
    if(!bGood && !bSaid) UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_WIE the disk does not take the save of player %d"),Now);
    bSaid=!bGood;
}
void wie::Note() { FScopeLock On(&Lock); if(Now!=sp::Nobody) Book().Note(Now); }
// For the photographs (-IslandBroers): four of them, and nobody of these exists.
namespace { const std::vector<sp::Card>& Verzonnen()
{
    static const std::vector<sp::Card> All=[] {
        std::vector<sp::Card> Out; if(!wie::Verzin()) return Out;
        for(int i=0;i<3;i++) { sp::Card C=sp::CardOf(sp::Fresh((i*2+1)%sp::Children,(i*2+2)%sp::Tints),i+1); C.stars=100+i*37; C.when=100-i; Out.push_back(C); }
        sp::Card C=sp::CardOf("",sp::Papa); C.look.grown=1; C.look.head=7; C.look.top=6; Out.push_back(C); return Out;
    }(); return All;
} }
bool wie::Verzin() { static const bool bOn=FParse::Param(FCommandLine::Get(),TEXT("IslandBroers")); return bOn; }
void wie::Fill(FWieScherm& W)
{
    if(Verzin()) { W.Cards=Verzonnen(); W.bRoom=true; return; }
    FScopeLock On(&Lock);
    W.Cards=Book().Cards(Now); W.bBin=Book().Binned(); W.bRoom=Book().Room();
    // On the right half his father has a place from the first time on, also before he has a save.
    if(Side()==1 && Now!=sp::Papa && std::none_of(W.Cards.begin(),W.Cards.end(),[](const sp::Card& C) { return C.id==sp::Papa; })) { sp::Card C=sp::CardOf("",sp::Papa); C.look.grown=1; C.look.head=7; C.look.top=6; C.look.lower=2; C.look.shoes=7; W.Cards.push_back(C); }
    const int Last=Now!=sp::Nobody?Now:Book().Last(Side()); W.At=0;
    for(size_t i=0;i<W.Cards.size();i++) if(W.Cards[i].id==Last) W.At=int(i);
    for(size_t i=0;i<W.Cards.size() && W.Cards[size_t(W.At)].taken;i++) W.At=(W.At+1)%int(W.Cards.size());      // not on somebody who sits in the other half
    Told();
}
namespace { sp::Post& Bus() { static sp::Post All(sp::Real(),Book()); return All; } }
bool wie::Geef(int Aan,const sp::Pakje& P) { FScopeLock On(&Lock); return Now!=sp::Nobody && Bus().Geef(Aan,P,sp::Stamp()); }
wie::FPost wie::Post(const std::vector<sp::Pakje>& Had) { FPost Out; FScopeLock On(&Lock); if(Now==sp::Nobody) return Out; Out.Lies=Bus().Kijk(Now,Had); Out.Dank=Bus().Bedankt(Now); return Out; }
void wie::Gelezen(const std::vector<sp::Pakje>& Had) { FScopeLock On(&Lock); if(Now!=sp::Nobody) Bus().Gelezen(Now,Had); }
void wie::Dank(int Aan) { FScopeLock On(&Lock); if(Now!=sp::Nobody) Bus().Dank(Aan,Now); }
bool wie::Kaart(int Id,sp::Card& C) { if(Verzin()) { for(const sp::Card& Each:Verzonnen()) if(Each.id==Id) { C=Each; return true; } return false; } FScopeLock On(&Lock); for(const sp::Card& Each:Book().Cards(Now)) if(Each.id==Id) { C=Each; return true; } if(Id!=sp::Papa) return false; C=sp::CardOf("",Id); C.look.grown=1; return true; }
bool wie::Mijn(sp::Card& C) { if(Verzin()) { C=Verzonnen()[0]; return true; } FScopeLock On(&Lock); if(Now==sp::Nobody) return false; for(const sp::Card& Each:Book().Cards(Now)) if(Each.id==Now) { C=Each; return true; } return false; }
bool wie::Broer(sp::Card& C)
{
    if(!Verzin() && Id()==sp::Nobody) return false;       // a run of the workshop: nobody plays
    const int Beside=bank::Beside(); if(Beside>=0 && Beside!=sp::Papa && Kaart(Beside,C)) return true;
    FWieScherm All; Fill(All); const int Me=Id(); bool bAny=false;
    for(const sp::Card& Each:All.Cards) if(Each.id!=Me && Each.id!=sp::Papa && (!bAny || Each.when>C.when)) { C=Each; bAny=true; }
    return bAny;
}
void wie::Taken(FWieScherm& W) { FScopeLock On(&Lock); for(sp::Card& C:W.Cards) C.taken=C.id!=Now && !Book().Claim(C.id); }
bool wie::Away(int Id,const FString& Naam,int Kleur) { FScopeLock On(&Lock); const bool bGood=Book().Name(Id,Kleur,To(Naam)); Told(); return bGood; }
bool wie::Remove(int Id) { FScopeLock On(&Lock); const bool bGood=Id!=Now && Book().Remove(Id,sp::Stamp()); Told(); return bGood; }
int wie::Back() { FScopeLock On(&Lock); const int Id=Book().Back(); Told(); return Id; }
FString wie::Naam(const sp::Card& C)
{
    static const TCHAR* Colours[sp::Tints]={TEXT("Rood"),TEXT("Groen"),TEXT("Blauw"),TEXT("Oranje"),TEXT("Paars"),TEXT("Zeegroen")};
    if(!C.naam.empty()) return From(C.naam);
    if(!C.look.name.empty()) return From(C.look.name);           // the name he typed himself in the wardrobe
    return Colours[FMath::Clamp(C.kleur,0,sp::Tints-1)];
}
const TCHAR* wie::Steps()
{
    static FString Key; Key=Now==sp::Papa || (Now==sp::Nobody && bank::Right())?TEXT("FirstStepsPapa"):Now>1?*FString::Printf(TEXT("FirstSteps%d"),Now):TEXT("FirstSteps");
    return *Key;
}

// ---------------------------------------------------------------- the game once more
#if PLATFORM_WINDOWS
static HANDLE Next=nullptr, Sign=nullptr;
#endif
bool wie::Again(int Id)
{
#if PLATFORM_WINDOWS
    // The same words as this one was started with, but for who plays.
    const FString All(::GetCommandLineW()); FString Program;
    const TCHAR* Rest=*All; FParse::Token(Rest,Program,false); FString Words;
    for(const TCHAR* P=Rest;*P;) {
        while(FChar::IsWhitespace(*P)) P++;
        FString Word; bool bQuoted=false; while(*P && (bQuoted || !FChar::IsWhitespace(*P))) { if(*P==TEXT('"')) bQuoted=!bQuoted; Word+=*P++; }
        if(!Word.IsEmpty() && !Word.StartsWith(TEXT("-Speler=")) && !Word.StartsWith(TEXT("-Na="))) Words+=TEXT(" ")+Word;
    }
    wchar_t Exe[2048]; const DWORD Long=::GetModuleFileNameW(nullptr,Exe,2048); if(!Long || Long>=2048) return false;
    const DWORD Me=::GetCurrentProcessId();
    if(!Sign) Sign=::CreateEventW(nullptr,1,0,*FString::Printf(TEXT("Local\\WesthavenWissel-%u"),uint32(Me))); if(!Sign) return false;
    ::ResetEvent(Sign);
    FString Line=FString::Printf(TEXT("\"%s\"%s -nosplash -Speler=%d -Na=%u"),Exe,*Words.Replace(TEXT(" -nosplash"),TEXT("")),Id,uint32(Me));
    STARTUPINFOW How{}; How.cb=sizeof How; PROCESS_INFORMATION Made{};
    if(!::CreateProcessW(Exe,Line.GetCharArray().GetData(),nullptr,nullptr,0,0,nullptr,nullptr,&How,&Made)) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_WIE it does not start again: %u"),uint32(::GetLastError())); return false; }
    ::AllowSetForegroundWindow(Made.dwProcessId);
    ::CloseHandle(Made.hThread); if(Next) ::CloseHandle(Next); Next=Made.hProcess;
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_WIE the game starts again for player %d"),Id);
    return true;
#else
    return false;
#endif
}
int wie::Waits()
{
#if PLATFORM_WINDOWS
    if(Sign && ::WaitForSingleObject(Sign,0)==WAIT_OBJECT_0) return 1;
    return !Next || ::WaitForSingleObject(Next,0)==WAIT_OBJECT_0?-1:0;
#else
    return -1;
#endif
}
void wie::Here()
{
#if PLATFORM_WINDOWS
    static bool bDone=false; if(bDone) return; bDone=true;
    uint32 Old=0; if(!FParse::Value(FCommandLine::Get(),TEXT("Na="),Old) || !Old) return;
    // The painting is on the screen: the old game may go. What it holds on the graphics card should be free before the island is built; it is done in 4 s, and
    // after that only an empty shell stands there while the driver tidies up (27 Dec 2026): nobody waits for that.
    HANDLE Was=::OpenProcess(SYNCHRONIZE,0,Old); const double Since=FPlatformTime::Seconds();
    if(HANDLE To1=::OpenEventW(EVENT_MODIFY_STATE,0,*FString::Printf(TEXT("Local\\WesthavenWissel-%u"),Old))) { ::SetEvent(To1); ::CloseHandle(To1); }
    if(!Was) return;
    const bool bGone=::WaitForSingleObject(Was,4000)==WAIT_OBJECT_0; ::CloseHandle(Was);
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_WIE the game before this one %s after %.2f s"),bGone?TEXT("has gone"):TEXT("is still there"),FPlatformTime::Seconds()-Since);
#endif
}

// ---------------------------------------------------------------- the pilot
// Before anything is built. True: first he has to say who he is, and Bouwen() waits until he has.
bool AIslandPilot::WieEerst()
{
    if(FParse::Param(FCommandLine::Get(),TEXT("WieKijk"))) { Wie=MakeShared<FWieScherm>(); bWie=true; Listen(); return true; }      // only pictures of the cards, no player and no disk (IslandSpelersTest.cpp)
    if(bTest) return false;
    wie::Open();
    if(const int Id=wie::Asked(); Id!=sp::Nobody && wie::Take(Id)) {
        if(!bank::Wacht(0.)) return false;
        // The other half is building: until it is far enough he sees his own card, large, on the painting.
        Wie=MakeShared<FWieScherm>(); Wie->bFirst=true; bWie=true; wie::Fill(*Wie); Wie->Going=Id; Wie->Page=FWieScherm::EPage::Going; Listen();
        for(size_t i=0;i<Wie->Cards.size();i++) if(Wie->Cards[i].id==Id) Wie->At=int(i);
        if(auto* View=GetWorld()->GetGameViewport()) View->bDisableWorldRendering=true;
        return true;
    }
    Wie=MakeShared<FWieScherm>(); Wie->bFirst=true; bWie=true; wie::Fill(*Wie);
    if(Wie->Cards.empty() || FParse::Param(FCommandLine::Get(),TEXT("SpelerNieuw"))) Wie->Page=FWieScherm::EPage::Kids;              // nobody yet: straight to the faces
    Listen(); bPad=!bank::Keys() || bank::Pads();
    if(auto* View=GetWorld()->GetGameViewport()) View->bDisableWorldRendering=true;      // nothing to see behind the painting yet
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_WIE who plays? %d cards"),int(Wie->Cards.size()));
    return true;
}

// The first screen, one picture at a time. There is no island and no player yet: nothing else of the game runs.
void AIslandPilot::WieWacht(double Real)
{
    FWieScherm& W=*Wie; const double Dt=FMath::Min(Real,.1);
    static bool bShown=false; if(!bShown && W.Age>.05) { bShown=true; FPlatformSplash::Hide(); wie::Here(); bank::Ready(); }
    if(bank::Stopped()) { static bool bGone=false; if(!bGone) { bGone=true; FPlatformMisc::RequestExit(false); } return; }
    if(Heard(false)) { Voice.Music(TEXT("mu_walk")); Voice.Tick(Dt); }
    W.Age+=Dt; W.PageAge+=Dt; W.NopeAge+=Dt; ButtonAge+=Dt;
    if(W.Page==FWieScherm::EPage::Going) {
        // His card comes forward for a moment; then the building starts, outside of the tick of the world, as it always did.
        W.GoingAge+=Dt; if(W.GoingAge<.55 || W.bAway || bank::Wacht(W.GoingAge)) return;
        if(W.GoingAge>1.) UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_BEURT waited %.1f s for the other half"),W.GoingAge-.55);
        W.bAway=true;
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this,[this](float) {
            if(auto* View=GetWorld()->GetGameViewport()) View->bDisableWorldRendering=false;
            bWie=false; Wie->bAway=false; Intro.Life=4.2; Bouwen(); return false; }));
        return;
    }
    if(auto* PC=Cast<APlayerController>(GetController())) WieLees(PC,Dt);
}

// He has chosen. At the start his island is built; in the middle of a game it is saved first and the game starts itself again.
void AIslandPilot::WieKiest(int Id)
{
    FWieScherm& W=*Wie;
    if(!W.bFirst && Id==wie::Id()) { WieSluit(); return; }
    if(W.bFirst) { if(!wie::Take(Id)) { wie::Fill(W); W.Nope=W.At; W.NopeAge=0.; return; } }
    else {
        for(const sp::Card& C:W.Cards) if(C.id==Id && C.taken) { W.Nope=W.At; W.NopeAge=0.; return; }
        // First of all: what he did is on the disk, and it reads.
        Lore.SaveAge=Making.SaveAge=9.; SaveProgress(); SaveDone();
    }
    W.Going=Id; W.GoingAge=0.; W.Page=FWieScherm::EPage::Going; W.PageAge=0.;
    Sounds.Click(ESound::magic_sparkle,.6);
}

// Another player in the middle of a game: the picture stays until the next game shows its own.
void AIslandPilot::WieGaat(double Dt)
{
    FWieScherm& W=*Wie; W.GoingAge+=Dt;
    if(!W.bAway) {
        if(W.GoingAge<.5) return;                                    // his card is large by now
        if(bank::On()) {
            // "Samen spelen" starts this half again, and the other one plays on meanwhile.
            W.bAway=true; FFileHelper::SaveStringToFile(FString::FromInt(W.Going),*Asks(wie::Side()));
            UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_WIE this half starts again for player %d"),W.Going); bank::Again(); return;
        }
        if(!wie::Again(W.Going)) { WieSluit(); return; }
        W.bAway=true; Samen.Reset();                                 // his friends see him go
        if(auto* View=GetWorld()->GetGameViewport()) View->bDisableWorldRendering=true;      // the card belongs to the next one now
        return;
    }
    static bool bGone=false; if(bGone || bank::On()) return;
    const int Is=wie::Waits();
    if(Is>0 || (Is==0 && W.GoingAge>60.)) { bGone=true; UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_WIE handed over after %.2f s"),W.GoingAge); FPlatformMisc::RequestExit(false); }
    else if(Is<0) {
        // It fell over before it showed anything. Nothing is lost: he simply plays on here.
        UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_WIE the next game did not come: back to player %d"),wie::Id());
        if(auto* View=GetWorld()->GetGameViewport()) View->bDisableWorldRendering=false;
        WieSluit();
    }
}

void AIslandPilot::WieSpeelt()
{
    if(bTest && !FCString::Stristr(FCommandLine::Get(),TEXT("-IslandWie"))) return;
    SaveDone(); Wie=MakeShared<FWieScherm>(); Wie->bFirst=false; wie::Fill(*Wie); bWie=true;
    bHelp=bBrowse=bGarage=bDress=bMap=bSamen=false; RestartProgress=0.; ButtonAge=0.;
    // His own card shows how he is now, not how he was when he was written down last.
    for(sp::Card& C:Wie->Cards) if(C.id==wie::Id()) { C.look=Saga.look; C.stars=Game.stars; }
    Sounds.Click(ESound::whoosh,.4,1.2);
}
void AIslandPilot::SpelersPapa() { WieSpeelt(); if(bWie) { Wie->Page=FWieScherm::EPage::Lijst; Wie->PageAge=0.; } }
void AIslandPilot::WieSluit()
{
    bWie=false; ButtonAge=0.; Fingers.Hush=true; bMouseGo=bMouseStop=false; Sounds.Click(ESound::pop,.4,.9);
}

// ---------------------------------------------------------------- half a thousand sounds and spoken lines, read while he looks at something else
namespace { struct FHeard { FIslandSounds Sounds; FIslandVoice Voice; }; TFuture<TSharedRef<FHeard,ESPMode::ThreadSafe>> Hearing; bool bHeard=false; }
void AIslandPilot::Listen()
{
    if(bHeard || Hearing.IsValid()) return;
    Hearing=Async(EAsyncExecution::Thread,[Folder=FPaths::ProjectContentDir()/TEXT("Sounds")]() mutable {
        auto Out=MakeShared<FHeard,ESPMode::ThreadSafe>();
#if WITH_EDITOR
        // A package has its sounds beside the pak. The editor reads them straight from Art, so that new ones are heard without being copied.
        const FString Fresh=FPaths::ProjectDir()/TEXT("Art/Sounds"); TArray<FString> Here, There;
        IFileManager::Get().FindFiles(Here,*(Folder/TEXT("*.wav")),true,false); IFileManager::Get().FindFiles(There,*(Fresh/TEXT("*.wav")),true,false);
        if(There.Num()>=Here.Num()) Folder=Fresh;
#endif
        Out->Sounds.Load(Folder); Out->Voice.Load(Folder);
        return Out;
    });
}
// He goes while they are still being read (on the cards nobody waits for them): a TFuture does not wait when it is destroyed, so it is done here.
void wie::HoorDicht() { KalmDicht(); PostDicht(); if(Hearing.IsValid()) { Hearing.Wait(); Hearing.Reset(); } }
// They are there: from now on he can be heard. On the first screen that is as soon as they are ready (bWait false), else when the island is built.
bool AIslandPilot::Heard(bool bWait)
{
    if(bHeard) return true;
    Listen(); if(!bWait && !Hearing.IsReady()) return false;
    { const auto All=Hearing.Get(); Sounds=MoveTemp(All->Sounds); Voice=MoveTemp(All->Voice); }
    Hearing.Reset(); bHeard=true; Speaker->Mixer=Sounds.Mixer; Voice.Mixer=Sounds.Mixer.Get();
    if(bWie && !bWait) {
        // As loud as whoever played last likes it: a house where the music is off stays quiet.
        for(const sp::Card& C:Wie->Cards) if(C.id==Wie->Which()) Voice.Volume=C.music;
        Speaker->Start();
    }
    return true;
}
