// -IslandBroers (with -IslandTest): his brother wants to join, a parcel comes down and is opened, one is given in the garage, and somebody thanks him. With the
// real keys, on a whole screen and on half of one, and a photograph of every step in Saved/Screenshots/hand/broers-*.png. The players are made up (wie::Fill),
// nothing touches a save or a letter box, and nobody leaves for the two halves. At the end BROERS_PASS <good> of <all>.
#include "IslandPaint.h"
#include "IslandSpelersSpel.h"
#include "IslandSamenBank.h"
#include "IslandSamenGreep.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"
#include "UnrealEngine.h"

using namespace island;
namespace sp=island::spelers;

namespace
{
struct FBroerStap { FString Name; double Life; TFunction<void(double,bool)> Do; TFunction<bool()> Good, Until; };       // Until: ready before its time is over
TArray<FBroerStap> Stappen; int Nu=0, Goed=0; double Tijd=0.; TArray<FKey> Tikken, TikkenOud; bank::FErbijHand Proef;
}

bool AIslandPilot::BroersTest()
{
    static const bool bOn=FParse::Param(FCommandLine::Get(),TEXT("IslandBroers")); if(!bOn) return false;
    APlayerController* PC=CastChecked<APlayerController>(GetController()); FViewport* Viewport=GetWorld()->GetGameViewport()->Viewport;
    const auto Send=[PC,Viewport](const FKey& Key,bool bDown) { PC->InputKey(FInputKeyEventArgs(Viewport,FInputDeviceId::CreateFromInternalId(0),Key,bDown?IE_Pressed:IE_Released,bDown?1.f:0.f,false,FPlatformTime::Cycles64())); };
    for(const FKey& Key:TikkenOud) Send(Key,false);
    TikkenOud=Tikken; Tikken.Reset(); const double Frame=1./30.;
    if(!Stappen.Num()) {
        const auto Tap=[Send](const FKey& Key) { Send(Key,true); Tikken.Add(Key); };
        const auto At=[](double T,double When) { return T>=When-1.e-6 && T<When+1./30.-1.e-6; };
        const auto Then=[](const FString& Name,double Life,TFunction<void(double,bool)> Do,TFunction<bool()> Good,TFunction<bool()> Until=nullptr) { Stappen.Add({Name,Life,MoveTemp(Do),MoveTemp(Good),MoveTemp(Until)}); };
        for(const FIntPoint Size:{FIntPoint(1920,1080),FIntPoint(1720,1440)}) {
            const FString Maat=FString::FromInt(Size.X);
            const auto Photo=[Maat](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/TEXT("hand")/FString::Printf(TEXT("broers-%s-%s.png"),*Maat,Name),true,false); };
            Then(TEXT("maat ")+Maat,3.,[this,Size](double,bool F) {
                if(!F) return;
                FSystemResolution::RequestResolutionChange(Size.X,Size.Y,EWindowMode::Windowed); Game.Restart(); Game.Recover(); Game.kerst.gifts.clear(); Cadeau=MakeShared<FCadeau>(); Erbij.Reset(); UpdateWorld(0.);
            },[] { return true; });
            // ---- He takes the other controller and presses a button.
            Then(TEXT("de rij met gezichten"),1.5,[=](double T,bool F) { if(F) { Proef=bank::FErbijHand(); Proef.bSony=true; wie::ProefHand=&Proef; } if(At(T,1.1)) Photo(TEXT("rij")); },[this] { return Erbij && Erbij->Cards.size()==4 && Erbij->At==1 && !InMenu(); });
            Then(TEXT("een verder"),.9,[=](double,bool F) { if(F) Proef.Press=samen::Greep::Right; },[this] { return Erbij && Erbij->At==2; });
            Then(TEXT("en weer terug"),.9,[=](double,bool F) { if(F) Proef.Press=samen::Greep::Left; },[this] { return Erbij && Erbij->At==1; });
            Then(TEXT("dat ben ik"),.7,[=](double T,bool F) { if(F) Proef.Press=samen::Greep::A; if(At(T,.45)) Photo(TEXT("samen")); },[this] { return Erbij && Erbij->Going==2; });
            Then(TEXT("alles weer gewoon"),.6,[this](double,bool F) { if(F) { wie::ProefHand=nullptr; Erbij.Reset(); } },[this] { return !Erbij; });
            // ---- A parcel comes down, he walks into it.
            Then(TEXT("er komt een pakje"),40.,[this](double,bool F) { if(F) { Cadeau=MakeShared<FCadeau>(); sp::Pakje P; P.id="proef-2"; P.van=2; P.rit=ModelAt(Shelf[FMath::Min(3,Shelf.Num()-1)]).id; P.verf=0x8a45d8; Cadeau->Lies.push_back(P); } },[this] { return Cadeau->bDown; },[this] { return Cadeau->bDown; });
            Then(TEXT("het hangt in de lucht"),1.8,[=](double T,bool) { if(At(T,1.4)) Photo(TEXT("valt")); },[this] { return Cadeau->bDown && Game.kerst.gifts.size()==1; });
            Then(TEXT("het staat er"),20.,nullptr,[this] { return Game.kerst.gifts.size()==1 && Game.kerst.gifts[0].landed; },[this] { return !Game.kerst.gifts.empty() && Game.kerst.gifts[0].landed; });
            Then(TEXT("zijn hoofd erboven"),1.4,[=](double T,bool) { if(At(T,1.)) Photo(TEXT("staat")); },[this] { return Cadeau->bDown; });
            Then(TEXT("hij loopt erin"),3.,[this](double T,bool F) { if(F && !Game.kerst.gifts.empty()) { auto& Q=Game.fleet[Foot]; const auto& G=Game.kerst.gifts[0]; const double A=std::atan2(G.y-Q.y,G.x-Q.x); Q.x=G.x-1.2*FMath::Cos(A); Q.y=G.y-1.2*FMath::Sin(A); UpdateWorld(0.); } },
                [this] { return !Cadeau->bDown && Cadeau->Model>0; },[this] { return !Cadeau->bDown; });
            Then(TEXT("open: de kaart en de auto"),7.5,[=](double T,bool) { if(At(T,1.2)) Photo(TEXT("open")); if(At(T,3.6)) Photo(TEXT("open2")); },[this] { return Cadeau->Had.size()==1 && Game.present[Garage] && Game.model[Garage]==Cadeau->Model && Game.paint[Garage]==0x8a45d8; });
            // ---- In the garage: it keeps that colour, and he gives one himself.
            Then(TEXT("de garage"),2.6,[=,this](double T,bool F) { if(F) { OpenGarage(); ShelfIndex=FMath::Min(3,Shelf.Num()-1); ShelfPaint=-1; } if(At(T,2.2)) Photo(TEXT("garage")); },[this] { return bGarage && CadeauVerf(Shelf[ShelfIndex])==0x8a45d8; });
            Then(TEXT("K: voor wie"),1.4,[=](double T,bool F) { if(F) Tap(EKeys::K); if(At(T,1.)) Photo(TEXT("voor-wie")); },[this] { return bGarage && Cadeau->Row && Cadeau->Row->Cards.size()==4 && Cadeau->Row->At==1; });
            Then(TEXT("pijl: iemand anders, en niet een andere auto"),.6,[=](double,bool F) { if(F) Tap(EKeys::Right); },[this] { return Cadeau->Row && Cadeau->Row->At==2 && ShelfIndex==FMath::Min(3,Shelf.Num()-1); });
            Then(TEXT("Enter: het vliegt weg"),2.2,[=](double T,bool F) { if(F) Tap(EKeys::Enter); if(At(T,.6)) Photo(TEXT("weg")); if(At(T,1.7)) Photo(TEXT("weg2")); },[this] { return bGarage && !Cadeau->Row && Cadeau->To.id==3 && Cadeau->Sent<3.; });
            Then(TEXT("driehoek en rondje: toch niet"),1.6,[=](double T,bool F) { if(F) Tap(EKeys::Gamepad_FaceButton_Top); if(At(T,.8)) Tap(EKeys::Gamepad_FaceButton_Right); },[this] { return bGarage && !Cadeau->Row; });
            Then(TEXT("Esc: de garage dicht"),1.,[=](double,bool F) { if(F) Tap(EKeys::Escape); },[this] { return !bGarage; });
            Then(TEXT("bedankt!"),1.8,[=,this](double T,bool F) { if(F) { wie::Kaart(3,Cadeau->Thanks); Cadeau->Thanked=0.; } if(At(T,1.2)) Photo(TEXT("bedankt")); },[this] { return Cadeau->Thanks.id==3; });
        }
    }
    if(Nu>=Stappen.Num()) return true;
    FBroerStap& S=Stappen[Nu]; const bool bFirst=Tijd==0.;
    if(S.Do) S.Do(Tijd,bFirst);
    Tijd+=Frame; if(Tijd<S.Life-1.e-6 && !(S.Until && S.Until())) return true;
    const bool bGood=S.Good(); Goed+=bGood; Tijd=0.; ++Nu;
    if(bGood) { UE_LOG(LogTemp,Display,TEXT("BROERS_GOOD %s"),*S.Name); } else { UE_LOG(LogTemp,Error,TEXT("BROERS_FAIL %s"),*S.Name); }
    if(Nu==Stappen.Num()) { UE_LOG(LogTemp,Display,TEXT("%s %d of %d"),Goed==Nu?TEXT("BROERS_PASS"):TEXT("BROERS_FAIL"),Goed,Nu); FPlatformMisc::RequestExit(false); }
    return true;
}
