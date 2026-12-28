// -IslandWie: the screen "Wie speelt er?" through the real keys, mouse and controller, in an ordinary game (not -IslandTest) that starts itself again for
// another player. -WieKijk: only photographs, with made-up cards in every number and three sizes of the screen. What it has done so far stands in Saved/WieProef.txt, so that the next game goes on where this one stopped. The log says WIE_GOOD or
// WIE_FAIL for every step, and WIE_READY at the end. -WieFoto also takes a photograph of every page. Tools/spelers/proef.sh sets the table for it.
#include "IslandGame.h"
#include "IslandSpelersSpel.h"
#include "IslandSamenBank.h"
#include "IslandTaal.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"
#include "UnrealClient.h"
#include "UnrealEngine.h"

using namespace island;
namespace sp=island::spelers;

namespace
{
struct FWieStep { FString Name; double Life=2.; TFunction<void(double,bool)> Do; TFunction<bool()> Till, Good; bool bGoes=false; };      // Till: over as soon as this is true, Life is then the longest it may take
struct FWieProef { bool bOn=false, bBegun=false, bPhoto=false, bKijk=false; int At=0, Good=0, Bad=0; double T=0.; TMap<FString,FString> Kept; TArray<FKey> Taps, Old; TSet<FKey> Down; TArray<FWieStep> Plan; double Since=0.; } P;
const TCHAR* Half() { return !bank::On()?TEXT(""):bank::Right()?TEXT("-rechts"):TEXT("-links"); }
FString Page() { return FPaths::ProjectSavedDir()/FString::Printf(TEXT("WieProef%s.txt"),Half()); }
void Keep()
{
    FString S=FString::Printf(TEXT("at=%d\ngood=%d\nbad=%d\n"),P.At,P.Good,P.Bad); for(const auto& E:P.Kept) S+=E.Key+TEXT("=")+E.Value+TEXT("\n");
    FFileHelper::SaveStringToFile(S,*Page());
}
FString Sum(const FString& File) { const FMD5Hash H=FMD5Hash::HashFile(*File); return H.IsValid()?LexToString(H):FString(TEXT("none")); }
FString Save(int Id) { return FPaths::ProjectSavedDir()/(Id==sp::Papa?FString(TEXT("Papa")):FString::Printf(TEXT("Spelers/%d"),Id))/TEXT("Westhaven.sav"); }
}

void AIslandPilot::WieRobot(double Real)
{
    if(!P.bBegun) {
        // -WieWeg: this game goes away the way a half does that comes back as somebody else. The runner prints the number it leaves with: 77 (the build script <workshop> test "-WieWeg").
        if(FParse::Param(FCommandLine::Get(),TEXT("WieWeg"))) { P.bBegun=true; UE_LOG(LogTemp,Display,TEXT("WIE_WEG")); bank::Again(); return; }
        P.bBegun=true; P.bOn=FCString::Stristr(FCommandLine::Get(),TEXT("-IslandWie"))!=nullptr; P.bPhoto=FParse::Param(FCommandLine::Get(),TEXT("WieFoto")); if(FParse::Param(FCommandLine::Get(),TEXT("WieKijk"))) P.bOn=P.bPhoto=P.bKijk=true;
        if(!P.bOn) return;
        TArray<FString> Lines; if(!P.bKijk) FFileHelper::LoadFileToStringArray(Lines,*Page());
        for(const FString& L:Lines) { FString K,V; if(!L.Split(TEXT("="),&K,&V)) continue; if(K==TEXT("at")) P.At=FCString::Atoi(*V); else if(K==TEXT("good")) P.Good=FCString::Atoi(*V); else if(K==TEXT("bad")) P.Bad=FCString::Atoi(*V); else P.Kept.Add(K,V); }
        P.Since=FPlatformTime::Seconds()-GStartTime; UE_LOG(LogTemp,Display,TEXT("WIE_BEGIN step %d, first picture %.2f s after the program began"),P.At,P.Since);
    }
    auto* PC=Cast<APlayerController>(GetController()); if(!P.bOn || !PC || !GetWorld()->GetGameViewport()) return;
    FViewport* Viewport=GetWorld()->GetGameViewport()->Viewport; const auto Device=FInputDeviceId::CreateFromInternalId(0);
    const auto Send=[=](const FKey& K,bool bDown) { PC->InputKey(FInputKeyEventArgs(Viewport,Device,K,bDown?IE_Pressed:IE_Released,bDown?1.f:0.f,false,FPlatformTime::Cycles64())); };
    for(const FKey& K:P.Old) Send(K,false);
    P.Old=P.Taps; P.Taps.Reset();
    const auto Tap=[=](const FKey& K) { Send(K,true); P.Taps.Add(K); };
    const auto Hold=[=](const FKey& K,bool bDown) { if(bDown==P.Down.Contains(K)) return; Send(K,bDown); if(bDown) P.Down.Add(K); else P.Down.Remove(K); };
    // The mouse goes to what is drawn there, with the movements a real one makes; and then the button.
    const auto Aim=[=,this](EAct Act,int Value) {
        for(const FZone& Z:Zones) if(Z.Act==Act && Z.Value==Value) {
            const FVector2D Way=(Z.Area.GetCenter()-Pointer)/.8; const double Pace=Wie && Wie->bFirst?1.:MousePace==0?.55:MousePace==2?1.7:1.;
            PC->InputKey(FInputKeyEventArgs(Viewport,Device,EKeys::MouseX,float(Way.X/Pace),float(Real),1,FPlatformTime::Cycles64())); PC->InputKey(FInputKeyEventArgs(Viewport,Device,EKeys::MouseY,float(-Way.Y/Pace),float(Real),1,FPlatformTime::Cycles64()));
            return true;
        }
        UE_LOG(LogTemp,Error,TEXT("WIE_FAIL there is no picture %d %d to click on"),int(Act),Value); return false;
    };
    const auto Photo=[=](const TCHAR* Name) { if(P.bPhoto) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Screenshots/wie-%s%s%s.png"),Name,Half(),taal::Nu()==taal::Engels?TEXT("-en"):TEXT("")),true,false); };
    const auto Is=[this](FWieScherm::EPage Now) { return bWie && Wie->Page==Now; };
    const auto Free=[this] { return !bWie && !bWaking && !bTitle && wie::Id()!=sp::Nobody && Intro.Stage>=5; };
    // What is written down at this moment, and what his save says.
    const auto Stars=[](const FString& File) { FString T; FFileHelper::LoadFileToString(T,*File); TArray<FString> L; T.ParseIntoArrayLines(L); int N=0; for(const FString& Each:L) if(Each.StartsWith(TEXT("stars="))) for(const TCHAR C:Each) N+=C==TEXT('1'); return N; };

    auto& Plan=P.Plan;
    if(!Plan.Num()) {
        using EPage=FWieScherm::EPage;
        const auto Then=[&](const TCHAR* Name,double Life,TFunction<void(double,bool)> Do,TFunction<bool()> Good,TFunction<bool()> Till=nullptr,bool bGoes=false) { FWieStep S; S.Name=Name; S.Life=Life; S.Do=MoveTemp(Do); S.Good=MoveTemp(Good); S.Till=MoveTemp(Till); S.bGoes=bGoes; Plan.Add(MoveTemp(S)); };
        // A press at the start of a step; the pieces below need the lambdas of this very picture, so everything goes through P.
        const auto Key=[&](const TCHAR* Name,FKey K,TFunction<bool()> Good,const TCHAR* Seen=nullptr) { Then(Name,.9,[K](double T,bool F) { if(F) P.Kept.Add(TEXT("!tap"),K.ToString()); },Good); if(Seen) Then(*FString::Printf(TEXT("foto %s"),Seen),.5,[Name1=FString(Seen)](double,bool F) { if(F) P.Kept.Add(TEXT("!foto"),Name1); },nullptr); };
        const auto Click=[&](const TCHAR* Name,EAct Act,int Value,TFunction<bool()> Good,const TCHAR* Seen=nullptr) { Then(Name,1.2,[Act,Value](double T,bool F) { if(F) P.Kept.Add(TEXT("!aim"),FString::Printf(TEXT("%d %d"),int(Act),Value)); },Good); if(Seen) Then(*FString::Printf(TEXT("foto %s"),Seen),.5,[Name1=FString(Seen)](double,bool F) { if(F) P.Kept.Add(TEXT("!foto"),Name1); },nullptr); };
        const auto See=[&](const TCHAR* Name) { Then(*FString::Printf(TEXT("foto %s"),Name),.5,[Name1=FString(Name)](double,bool F) { if(F) P.Kept.Add(TEXT("!foto"),Name1); },nullptr); };
        // Tools/spelers/pakspelers.sh writes down how many stars each of the two saves has. They differ, so whoever gets the other one's save is found out here.
        const auto Has=[](const TCHAR* Who) { const FString* N=P.Kept.Find(Who); return N?FCString::Atoi(**N):-1; };
        // The wheel and "Voor papa": the black box has to know them by name, also in the package.
        const auto Boxed=[&] {
            Key(TEXT("het wiel"),EKeys::Tab,[this] { return Wiel.Busy() && !InMenu(); }); Key(TEXT("het wiel weer weg"),EKeys::Escape,[this] { return !Wiel.Busy() && !InMenu(); });
            Then(TEXT("voor papa"),1.,[this](double,bool F) { if(F) PapaOpen(true); },[this] { return bPapa; }); Key(TEXT("voor papa weer weg"),EKeys::Escape,[this] { return !bPapa && !InMenu(); });
        };
        const auto Where=[this](int At) { return [this,At] { return bWie && Wie->At==At; }; };

        // ---- two halves of one screen, each in a game of its own (Tools/spelers/twee.ps1 starts them, and starts one again that goes away with number 77).
        const auto Done=[](const TCHAR* Which) { return FPaths::ProjectSavedDir()/FString::Printf(TEXT("Klaar%s.txt"),Which); };
        const auto There=[](const FString& File) { return IFileManager::Get().FileExists(*File); };
        // Two whole games straight from the project do not fit in the PC any more (27 Dec 2026: 16 GB each and still growing). -WieLicht=links|rechts: that half only
        // takes its player and holds him, without an island, and the other one plays everything. Once like this and once the other way round.
        FString Light; FParse::Value(FCommandLine::Get(),TEXT("WieLicht="),Light);
        if(P.bKijk) {
            // Five cards, six, all seven, and nobody yet: his very first time. Nobody of these exists.
            const auto Table=[this](int Kids,bool bPapa,EPage To) {
                FWieScherm& W=*Wie; W=FWieScherm(); W.Page=To; W.Age=9.; W.PageAge=9.;
                static const char* const Naam[]={"","Kleine broer","Kapitein","Grote zus","","Racer"}; static const char* const Rides[]={"","jeep","","tractor","",""};
                for(int i=0;i<Kids;i++) { sp::Card C=sp::CardOf(sp::Fresh(i%sp::Children,i%sp::Tints),i+1); C.naam=Naam[i%6]; C.stars=i==0?1284:i*37; C.cups=i; C.ride=Rides[i%6]; C.breed=i%3-1; W.Cards.push_back(C); }
                if(bPapa) { sp::Card C=sp::CardOf("",sp::Papa); C.look.grown=1; C.look.head=7; C.look.top=6; C.stars=211; W.Cards.push_back(C); }
                W.bRoom=Kids<sp::Most; W.At=FMath::Max(0,int(W.Cards.size())-1); if(W.Cards.size()>3) W.Cards[1].taken=true;
            };
            struct FKijk { const TCHAR* Name; int Kids; bool bPapa; FWieScherm::EPage To; };
            for(const FIntPoint Size:{FIntPoint(1920,1080),FIntPoint(1720,1440),FIntPoint(3440,1440)}) {
                Then(TEXT("maat"),1.5,[Size](double,bool F) { if(F) FSystemResolution::RequestResolutionChange(Size.X,Size.Y,EWindowMode::Windowed); },nullptr);
                for(const FKijk& K:{FKijk{TEXT("vijf"),4,true,EPage::Cards},FKijk{TEXT("zes"),5,true,EPage::Cards},FKijk{TEXT("zeven"),6,true,EPage::Cards},FKijk{TEXT("zesmetplus"),5,false,EPage::Cards},FKijk{TEXT("eerste"),0,false,EPage::Kids},FKijk{TEXT("eerste-kleur"),0,false,EPage::Colours}}) {
                    Then(*FString::Printf(TEXT("%s %d"),K.Name,Size.X),.7,[Table,K](double,bool F) { if(F) Table(K.Kids,K.bPapa,K.To); },nullptr); See(*FString::Printf(TEXT("kijk-%d-%s"),Size.X,K.Name));
                }
                Then(TEXT("de eerste keer"),.4,[Table](double,bool F) { if(F) Table(0,false,EPage::Kids); },nullptr);
                Key(TEXT("Esc zonder iemand: hij blijft bij de gezichten"),EKeys::Escape,[Is] { return Is(EPage::Kids); }); Key(TEXT("een gezicht verder"),EKeys::Right,[this] { return Wie->Kid==1; });
                Key(TEXT("dit gezicht"),EKeys::Enter,[Is] { return Is(EPage::Colours); }); Key(TEXT("toch een ander gezicht"),EKeys::Escape,[Is] { return Is(EPage::Kids); });
            }
        }
        else if(bank::On() && Light==Half()+1) {
            const int Held=bank::Right()?sp::Papa:1; const FString Other=Done(bank::Right()?TEXT("-links"):TEXT("-rechts")); if(GEngine) GEngine->SetMaxFPS(20.f);
            Then(TEXT("licht: de kaarten"),6.,nullptr,[Is] { return Is(EPage::Cards); },[this] { return bWie && Wie->Age>1.6; });
            Then(TEXT("licht: neemt zijn speler"),1.,[Held](double,bool F) { if(F) { P.Kept.Add(TEXT("som1"),Sum(Save(Held))); wie::Take(Held); } },[Held] { return wie::Id()==Held; });
            Then(TEXT("licht: een leeg spel gaat niet over zijn save heen"),1.,[](double,bool F) { if(F) wie::Write(TEXT("land=2\n")); },[Held] { return Sum(Save(Held))!=TEXT("none") && Sum(Save(Held))==P.Kept.FindRef(TEXT("som1")); });
            if(bank::Right()) Then(TEXT("licht: zegt dat papa er is"),.2,[=](double,bool F) { if(F) FFileHelper::SaveStringToFile(TEXT("1"),*Done(TEXT("-rechts"))); },nullptr);
            Then(TEXT("licht: de andere helft heeft alles gespeeld"),800.,nullptr,[=] { return There(Other); },[=] { return There(Other); });
            Then(TEXT("licht: niemand kwam aan zijn save"),.2,nullptr,[Held] { return Sum(Save(Held))==P.Kept.FindRef(TEXT("som1")); });
        }
        else if(bank::On() && !bank::Right()) {
            Then(TEXT("links: zijn kaart staat vooraan"),6.,nullptr,[this,Is,Has] { return Is(EPage::Cards) && Wie->Cards[0].id==1 && Wie->At==0 && Wie->Cards[0].stars==Has(TEXT("sterren")) && Wie->Cards.back().stars==Has(TEXT("papa")); },[this] { return bWie && Wie->Age>1.6; }); See(TEXT("h1-kaarten"));
            Key(TEXT("links: Enter"),EKeys::Enter,[Is] { return !(Is(EPage::Kids) || Is(EPage::Colours)); });
            Then(TEXT("links: in het spel als speler 1"),200.,nullptr,[this] { return wie::Id()==1 && Game.stars==FCString::Atoi(*P.Kept.FindRef(TEXT("sterren"))); },Free); See(TEXT("h2-spel")); Boxed();
            Then(TEXT("links: de andere helft is papa geworden"),400.,nullptr,[=] { return There(Done(TEXT("-rechts"))); },[=] { return There(Done(TEXT("-rechts"))); });
            Then(TEXT("links: wie speelt er"),1.6,[this](double,bool F) { if(F) WieSpeelt(); },[this,Is] { return Is(EPage::Cards) && Wie->At==0 && Wie->Cards.back().id==sp::Papa && Wie->Cards.back().taken && (Wie->Cards.size()<3 || !Wie->Cards[1].taken); }); See(TEXT("h3-papa-bezet"));
            Then(TEXT("links: papa kan hij niet zijn"),1.2,[this](double,bool F) { if(F) WieKiest(sp::Papa); },[this,Is] { return Is(EPage::Cards) && wie::Id()==1; });
            Key(TEXT("links: gewoon verder"),EKeys::Escape,[this] { return !InMenu() && wie::Id()==1; });
            Then(TEXT("links: zegt dat hij klaar is"),.5,[=](double,bool F) { if(F) FFileHelper::SaveStringToFile(TEXT("1"),*Done(TEXT("-links"))); },nullptr);
        }
        else if(bank::On()) {
            Then(TEXT("rechts: papa staat vooraan"),6.,nullptr,[this,Is,Has] { return Is(EPage::Cards) && Wie->Cards[size_t(Wie->At)].id==sp::Papa && Wie->Cards[size_t(Wie->At)].stars==Has(TEXT("papa")); },[this] { return bWie && Wie->Age>1.6; });
            Then(TEXT("rechts: links heeft speler 1"),90.,nullptr,[this] { return bWie && Wie->Cards[0].taken; },[this] { return bWie && Wie->Cards[0].taken; }); See(TEXT("h1-bezet"));
            Then(TEXT("rechts: speler 1 kan hij niet zijn"),1.2,[this](double,bool F) { if(F) WieKiest(1); },[this,Is] { return Is(EPage::Cards) && wie::Id()==sp::Nobody; });
            Then(TEXT("rechts: naar de plus"),3.,[this](double T,bool F) { if(FMath::Frac(T/.6)<.02 || F) if(Wie->At!=2) P.Kept.Add(TEXT("!tap"),EKeys::Gamepad_DPad_Right.ToString()); },Where(2),nullptr);
            Key(TEXT("rechts: een nieuwe"),EKeys::Gamepad_FaceButton_Bottom,[Is] { return Is(EPage::Kids); },TEXT("h2-gezichten")); Key(TEXT("rechts: dit gezicht"),EKeys::Gamepad_FaceButton_Bottom,[Is] { return Is(EPage::Colours); }); Key(TEXT("rechts: spelen"),EKeys::Gamepad_FaceButton_Bottom,[Is] { return !Is(EPage::Colours); });
            Then(TEXT("rechts: in het spel als speler 2"),250.,nullptr,[this] { return wie::Id()==2 && Game.stars==0; },Free); See(TEXT("h3-spel"));
            Then(TEXT("rechts: wie speelt er"),1.6,[this](double,bool F) { if(F) WieSpeelt(); },[this,Is] { return Is(EPage::Cards) && Wie->Cards[0].taken && !Wie->Cards[1].taken && Wie->Cards[1].id==2 && !Wie->Cards[2].taken; }); See(TEXT("h4-kaarten"));
            Then(TEXT("rechts: dan maar papa"),60.,[this](double,bool F) { if(F) WieKiest(sp::Papa); },nullptr,nullptr,true);
            Then(TEXT("rechts: terug als papa, zonder vragen"),250.,nullptr,[this,Has] { return wie::Id()==sp::Papa && Game.stars==Has(TEXT("papa")); },Free); See(TEXT("h5-papa"));
            Then(TEXT("rechts: ieder heeft nog zijn eigen save"),.2,nullptr,[=] { return Has(TEXT("papa"))!=Has(TEXT("sterren")) && Stars(Save(1))==Has(TEXT("sterren")) && Stars(Save(sp::Papa))==Has(TEXT("papa")) && Stars(Save(2))==0 && Sum(Save(2))!=TEXT("none"); });
            Then(TEXT("rechts: zegt dat hij er is"),Light.IsEmpty()?45.:1.,[=](double,bool F) { if(F) FFileHelper::SaveStringToFile(TEXT("1"),*Done(TEXT("-rechts"))); },nullptr);
        }
        else {
        // ---- the first game: his save of before has moved, and he finds his card in front.
        Then(TEXT("de kaarten staan er"),6.,nullptr,[this,Is,Has] { return Is(FWieScherm::EPage::Cards) && Wie->Cards[0].stars==Has(TEXT("sterren")) && Wie->Cards[1].stars==Has(TEXT("papa")) && Wie->Cards.size()==2 && Wie->Cards[0].id==1 && Wie->Cards[1].id==sp::Papa && Wie->At==0 && Wie->bRoom; },[this] { return bWie && Wie->Age>1.6; });
        Then(TEXT("verhuisd, letter voor letter"),.2,nullptr,[] { return Sum(Save(1))==Sum(FPaths::ProjectSavedDir()/TEXT("Westhaven.sav")) && Sum(Save(1))!=TEXT("none") && IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/TEXT("Spelers/1/Fotoboek/proef.txt"))); });
        See(TEXT("1-kaarten"));
        Key(TEXT("pijl naar rechts"),EKeys::Right,Where(1),TEXT("2-papa")); Key(TEXT("D naar de plus"),EKeys::D,Where(2),TEXT("3-plus")); Key(TEXT("en rond, weer vooraan"),EKeys::Right,Where(0)); Key(TEXT("A terug naar de plus"),EKeys::A,Where(2));
        Key(TEXT("Enter op de plus"),EKeys::Enter,[Is] { return Is(EPage::Kids); },TEXT("4-gezichten"));
        Key(TEXT("omlaag, ander gezicht"),EKeys::Down,[this] { return Wie->Kid==3; }); Key(TEXT("spatie, naar de kleuren"),EKeys::SpaceBar,[Is] { return Is(EPage::Colours); },TEXT("5-kleuren"));
        Key(TEXT("Esc, terug naar de gezichten"),EKeys::Escape,[Is] { return Is(EPage::Kids); }); Key(TEXT("rondje, terug naar de kaarten"),EKeys::Gamepad_FaceButton_Right,[Is] { return Is(EPage::Cards); });
        Key(TEXT("Esc op de kaarten doet niets"),EKeys::Escape,[Is] { return Is(EPage::Cards); });
        Key(TEXT("kruisje van de controller"),EKeys::Gamepad_DPad_Right,[this] { return Wie->At==0 && bPad; },TEXT("6-controller"));
        Key(TEXT("de vakjes: kruis, en spelen"),EKeys::Gamepad_FaceButton_Bottom,[Is,this] { return !bWie || Is(EPage::Going) || wie::Id()==1; });
        Then(TEXT("in het spel als speler 1"),150.,nullptr,[this] { return wie::Id()==1 && Game.stars==FCString::Atoi(*P.Kept.FindRef(TEXT("sterren"))); },Free);
        See(TEXT("7-in-het-spel"));
        // What went in comes out again, line for line, but for what the clock and the new game add.
        Then(TEXT("zijn save erin en eruit"),1.,[this](double,bool F) { if(!F) return;
            FString Was; FFileHelper::LoadFileToString(Was,*(FPaths::ProjectSavedDir()/TEXT("Westhaven.sav"))); const FString Now=ProgressText(UTF8_TO_TCHAR(Saga.Pack().c_str())); TArray<FString> A,B; Was.ParseIntoArrayLines(A); Now.ParseIntoArrayLines(B);
            int Same=0; for(const FString& L:A) { FString K,V; L.Split(TEXT("="),&K,&V); const FString* Other=B.FindByPredicate([&](const FString& X) { return X.StartsWith(K+TEXT("=")); }); if(Other && *Other==L) Same++; else { const FString Then1=Other?*Other:FString(TEXT("(gone)")); int d=0; while(d<L.Len() && d<Then1.Len() && L[d]==Then1[d]) d++; UE_LOG(LogTemp,Display,TEXT("WIE_LINE %s differs from letter %d: %d letters, now %d"),*K,d,L.Len(),Then1.Len()); } }
            UE_LOG(LogTemp,Display,TEXT("WIE_LINES %d of %d the same"),Same,A.Num()); P.Kept.Add(TEXT("gelijk"),FString::FromInt(A.Num()-Same)); },[] { return FCString::Atoi(*P.Kept.FindRef(TEXT("gelijk")))<=4; });
        Then(TEXT("de kopie van vanavond"),3.,nullptr,[] { TArray<FString> F; IFileManager::Get().FindFiles(F,*(FPaths::ProjectSavedDir()/TEXT("Spelers/1/Kopie/*.sav")),true,false); return F.Num()==1; });

        // ---- another player out of the middle of his game.
        Then(TEXT("wie speelt er, uit het spel"),1.,[this](double,bool F) { if(F) WieSpeelt(); },[Is,this] { return Is(EPage::Cards) && Wie->At==0 && InMenu(); }); See(TEXT("8-uit-de-pauze"));
        Key(TEXT("Esc, gewoon verder"),EKeys::Escape,[this] { return !InMenu(); });
        Then(TEXT("nog eens"),1.,[this](double,bool F) { if(F) WieSpeelt(); },[Is] { return Is(EPage::Cards); });
        Key(TEXT("zijn eigen kaart, gewoon verder"),EKeys::Enter,[this] { return !InMenu() && wie::Id()==1; });
        Boxed(); Then(TEXT("hij speelt nog even"),18.,nullptr,nullptr);          // under twenty seconds of play the box writes nothing
        Then(TEXT("en nog eens"),1.,[this](double,bool F) { if(F) WieSpeelt(); },[Is] { return Is(EPage::Cards); });
        Click(TEXT("klik op de plus"),EAct::WieKaart,2,[Is] { return Is(EPage::Kids); }); Click(TEXT("klik op een gezicht"),EAct::WieKaart,104,[Is,this] { return Is(EPage::Colours) && Wie->Kid==4; });
        Click(TEXT("klik op een kleur"),EAct::WieKaart,204,[Is,this] { return Is(EPage::Colours) && Wie->Kleur==4; },TEXT("9-nieuwe-kaart"));
        Then(TEXT("klik op spelen: een nieuw spel voor speler 2"),90.,[](double T,bool F) { if(F) { P.Kept.Add(TEXT("!aim"),FString::Printf(TEXT("%d 0"),int(EAct::WieDoe))); P.Kept.Add(TEXT("t0"),FString::SanitizeFloat(FPlatformTime::ToSeconds64(FPlatformTime::Cycles64()))); } if(T>1.6 && T<1.7) P.Kept.Add(TEXT("!foto"),TEXT("10-onderweg")); },nullptr,nullptr,true);
        // ---- the second game: she has nothing yet, and nothing of him came along.
        Then(TEXT("speler 2 speelt, alles nieuw"),150.,[](double,bool F) { if(F) P.Kept.Add(TEXT("som1"),Sum(Save(1))); },[this] { return wie::Id()==2 && Game.stars==0 && Saga.xp==0 && Saga.done==0 && Game.toybox.Text().size()<4 && Game.pencil.lines.empty() && Saga.look==sp::Child(4) && Game.wens.hulp==speler::Gewoon; },[this] { return wie::Id()==2 && !bWaking && !bTitle && !bWie; });
        See(TEXT("11-nieuwe-speler"));
        Then(TEXT("de zwarte doos van speler 1 ligt er, met het wiel en voor papa"),.2,nullptr,[] {
            const FString Doos=FPaths::ProjectSavedDir()/TEXT("Doos"); TArray<FString> F; IFileManager::Get().FindFiles(F,*(Doos/TEXT("*_speler1.txt")),true,false); FString T; if(F.Num()!=1 || !FFileHelper::LoadFileToString(T,*(Doos/F[0]))) return false;
            return T.Contains(TEXT("scherm wiel n=1 ")) && T.Contains(TEXT("scherm voor-papa n=1 ")) && T.Contains(TEXT("scherm spelers n=")) && T.TrimEnd().EndsWith(TEXT("einde"));
        });
        Then(TEXT("speler 2 speelt even: een ster en een blok"),8.,[this](double T,bool F) { if(F) { bFilm=false; Cinema.bSkip=true; bDress=false; for(auto& I:Game.pickups) if(I.kind==Item::Star && !I.taken) { I.taken=true; ++Game.stars; break; } } },[Stars] { return Stars(Save(2))==1; });
        Then(TEXT("en de save van speler 1 is niet aangeraakt"),.2,nullptr,[] { return Sum(Save(1))!=TEXT("none") && Sum(Save(1))==P.Kept.FindRef(TEXT("som1")); });
        Then(TEXT("terug naar speler 1"),1.,[this](double,bool F) { if(F) { if(bDress) CloseWardrobe(); WieSpeelt(); } },[Is,this] { return Is(EPage::Cards) && Wie->Cards.size()==3 && Wie->At==1; }); See(TEXT("12-drie-kaarten"));
        Key(TEXT("stick naar links"),EKeys::Gamepad_DPad_Left,Where(0));
        Then(TEXT("kruis: het spel van speler 1"),90.,[](double T,bool F) { if(F) { P.Kept.Add(TEXT("!tap"),EKeys::Gamepad_FaceButton_Bottom.ToString()); P.Kept.Add(TEXT("t0"),FString::SanitizeFloat(FPlatformTime::ToSeconds64(FPlatformTime::Cycles64()))); } },nullptr,nullptr,true);
        // ---- the third one: his again, as he left it.
        Then(TEXT("A, B, A: zijn save is wat hij was"),20.,[](double,bool F) { if(F) P.Kept.Add(TEXT("som2"),Sum(Save(2))); },[] { return P.Kept.Contains(TEXT("som1")) && Sum(Save(1))==P.Kept.FindRef(TEXT("som1")); },[] { return true; });
        Then(TEXT("speler 1 speelt weer"),150.,nullptr,[this] { return wie::Id()==1 && Game.stars==FCString::Atoi(*P.Kept.FindRef(TEXT("sterren"))); },Free);
        Then(TEXT("en die van speler 2 ook"),.2,nullptr,[] { return P.Kept.FindRef(TEXT("som2"))!=TEXT("none") && Sum(Save(2))==P.Kept.FindRef(TEXT("som2")); });
        // ---- his father's list.
        Then(TEXT("de lijst van papa"),1.,[this](double,bool F) { if(F) SpelersPapa(); },[Is] { return Is(EPage::Lijst); }); See(TEXT("13-lijst"));
        Key(TEXT("omlaag naar speler 2"),EKeys::Gamepad_DPad_Down,Where(1)); Key(TEXT("een naam"),EKeys::Gamepad_DPad_Right,[this] { return Wie->Cards[1].naam==sp::Names[1]; }); Key(TEXT("een kleur"),EKeys::Gamepad_FaceButton_Left,[this] { return Wie->Cards[1].kleur==5; });
        Key(TEXT("kort drukken haalt niemand weg"),EKeys::Gamepad_FaceButton_Bottom,[this] { return Wie->Cards.size()==3; });
        Then(TEXT("twee seconden vast"),2.7,[](double T,bool F) { if(F) P.Kept.Add(TEXT("!vast"),EKeys::Gamepad_FaceButton_Bottom.ToString()); if(T>1. && T<1.05) P.Kept.Add(TEXT("!foto"),TEXT("14-vasthouden")); },[this] { return Wie->Cards.size()==2 && Wie->bBin && !IFileManager::Get().DirectoryExists(*(FPaths::ProjectSavedDir()/TEXT("Spelers/2"))); });
        Then(TEXT("loslaten"),.4,[](double,bool F) { if(F) P.Kept.Add(TEXT("!los"),TEXT("1")); },nullptr); See(TEXT("15-weg"));
        Key(TEXT("driehoek: terug uit de bak"),EKeys::Gamepad_FaceButton_Top,[this] { return Wie->Cards.size()==3 && Sum(Save(2))!=TEXT("none") && Wie->Cards[1].naam==sp::Names[1] && Wie->Cards[1].stars==1; });
        Key(TEXT("zichzelf haalt hij niet weg"),EKeys::Gamepad_DPad_Up,Where(0));
        Then(TEXT("ook niet als hij blijft drukken"),2.7,[](double T,bool F) { if(F) P.Kept.Add(TEXT("!vast"),EKeys::Gamepad_FaceButton_Bottom.ToString()); },[this] { return Wie->Cards.size()==3; });
        Then(TEXT("los"),.4,[](double,bool F) { if(F) P.Kept.Add(TEXT("!los"),TEXT("1")); },nullptr);
        Key(TEXT("rondje, terug in het spel"),EKeys::Gamepad_FaceButton_Right,[this] { return !InMenu(); });
        Then(TEXT("de oude save ligt er nog net zo"),.2,nullptr,[] { return Sum(FPaths::ProjectSavedDir()/TEXT("Westhaven.sav"))==P.Kept.FindRef(TEXT("oud")); });
        }
    }
    if(P.At>=Plan.Num()) return;
    FWieStep& S=Plan[P.At]; const bool bFirst=P.T==0.;
    if(bFirst && S.bGoes) { P.At++; Keep(); P.At--; }               // the next game begins after this step
    if(S.Do) S.Do(P.T,bFirst);
    // What the step asked for, with the hands of this picture.
    if(FString K; P.Kept.RemoveAndCopyValue(TEXT("!tap"),K)) Tap(FKey(*K));
    if(FString K; P.Kept.RemoveAndCopyValue(TEXT("!vast"),K)) Hold(FKey(*K),true);
    if(FString K; P.Kept.RemoveAndCopyValue(TEXT("!los"),K)) for(const FKey& Each:P.Down.Array()) Hold(Each,false);
    if(FString K; P.Kept.RemoveAndCopyValue(TEXT("!foto"),K)) Photo(*K);
    if(FString K; P.Kept.RemoveAndCopyValue(TEXT("!aim"),K)) { FString A,V; K.Split(TEXT(" "),&A,&V); Aim(EAct(FCString::Atoi(*A)),FCString::Atoi(*V)); P.Kept.Add(TEXT("!klik"),FString::SanitizeFloat(P.T+.4)); }
    else if(const FString* When=P.Kept.Find(TEXT("!klik")); When && P.T>FCString::Atod(**When)) { Tap(EKeys::LeftMouseButton); P.Kept.Remove(TEXT("!klik")); }
    P.T+=FMath::Max(1.e-4,Real);
    const bool bEnough=S.Till && S.Till(); if(P.T<S.Life && !bEnough) return;
    const bool bGood=!S.Good || S.Good();
    if(S.bGoes) { UE_LOG(LogTemp,Error,TEXT("WIE_FAIL %d %s: it is still this game after %.0f s"),P.At,*S.Name,P.T); P.Bad++; }
    else if(!bGood) { UE_LOG(LogTemp,Error,TEXT("WIE_FAIL %d %s after %.1f s: screen %d page %d card %d of %d, player %d, stars %d, xp %d, menu %d"),P.At,*S.Name,P.T,int(bWie),bWie?int(Wie->Page):-1,bWie?Wie->At:-1,bWie?int(Wie->Cards.size()):0,wie::Id(),Game.stars,Saga.xp,int(InMenu())); P.Bad++; }
    else if(S.Good) { UE_LOG(LogTemp,Display,TEXT("WIE_GOOD %d %s after %.1f s"),P.At,*S.Name,P.T); P.Good++; }
    P.At++; P.T=0.; if(!P.bKijk) Keep();
    if(P.At>=Plan.Num() || P.Bad>6) { P.At=Plan.Num(); UE_LOG(LogTemp,Display,TEXT("WIE_READY %d good, %d wrong"),P.Good,P.Bad); FPlatformMisc::RequestExit(false); }
}
