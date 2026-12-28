// The way out of every screen. Esc, the circle and the button on the screen close what is open; should that ever fail, a third press, or holding
// for a moment, shuts everything there is and he stands in the world again. What opens, what closes and by which hand is in the log.
#include "IslandGame.h"
#include "IslandPotloodShow.h"
#include "IslandSamenGame.h"
#include "IslandSamenBank.h"
#include "IslandSpelersSpel.h"
#include "Engine/GameViewportClient.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/SViewport.h"

using namespace island;

namespace
{
const TCHAR* const Screens[]={TEXT("pause"),TEXT("places"),TEXT("garage"),TEXT("map"),TEXT("wardrobe"),TEXT("together"),TEXT("film"),TEXT("toybox"),TEXT("pencil"),TEXT("wheel"),TEXT("weather"),TEXT("papa"),TEXT("players")};
constexpr int Solid=((1<<6)-1)|15<<9;   // the ones that have his hands, without the film: three presses, or holding, always end them
FString Named(int Mask) { FString S; for(int i=0;i<int(UE_ARRAY_COUNT(Screens));i++) if(Mask>>i&1) S+=(S.IsEmpty()?TEXT(""):TEXT("+"))+FString(Screens[i]); return S.IsEmpty()?FString(TEXT("the world")):S; }
struct FWay { int Was=0,Presses=0,Fewest=99; double Held=0.,Lost=0.; bool bActive=true,bKnown=false; } Way;
}

int AIslandPilot::ScreensOpen() const
{
    return int(bHelp)|int(bBrowse)<<1|int(bGarage)<<2|int(bMap)<<3|int(bDress)<<4|int(bSamen)<<5|int(bFilm)<<6|int(Game.toybox.open)<<7|int(Game.pencil.open)<<8|int(Wiel.Ring.open)<<9|int(Wiel.bSky)<<10|int(bPapa)<<11|int(bWie)<<12;
}

// Everything shut, whatever state it was in. Nothing of his world changes by it.
void AIslandPilot::ShutAll(const TCHAR* Why)
{
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_SCREEN way out (%s) from %s"),Why,*Named(ScreensOpen()));
    Game.used=-1;
    if(bGarage) BrowseGarage(0.,0,0,false,false,true);
    if(bDress) CloseWardrobe();
    if(bWie && Wie->Page!=FWieScherm::EPage::Going) WieSluit();
    bGarage=bDress=bHelp=bBrowse=bMap=bSamen=bPapa=false; WielShut(); Lore.bPin=false;
    if(Samen) { Samen->Book.bOpen=false; Samen->Hand.bRow=false; }
    Game.toybox.open=Game.pencil.open=false;
    RestartProgress=0.; ButtonAge=0.; Way.Presses=0; Way.Fewest=99; Way.Held=0.;
}

// Every frame, before the screens themselves look at the keys. True: everything has just been shut.
bool AIslandPilot::WayOut(bool bBack,bool bHeld,double Dt)
{
    const int Open=ScreensOpen(), Count=FMath::CountBits(uint64(Open&Solid));
    if(Open!=Way.Was) { UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_SCREEN %s, was %s, at %.1f"),*Named(Open),*Named(Way.Was),Game.time); Way.Was=Open; }
    if(!Count) { Way.Presses=0; Way.Fewest=99; Way.Held=0.; return false; }
    if(Count<Way.Fewest) { Way.Fewest=Count; Way.Presses=0; }
    // A press that shut nothing counts; the wardrobe of the very first time walks back tab by tab, and may take one more.
    if(bBack && ++Way.Presses>=(bDress && Wardrobe.bFirst?6:3)) { ShutAll(TEXT("pressed again and again")); return true; }
    Way.Held=bHeld?Way.Held+Dt:0.;
    if(Way.Held>1.2) { ShutAll(TEXT("held")); return true; }
    return false;
}

// Another window came in front, or his game came back: no key may stay down, and the keyboard belongs to the game again.
void AIslandPilot::WatchFocus(APlayerController* PC,double Dt)
{
    if(!FSlateApplication::IsInitialized()) return;
    FSlateApplication& Slate=FSlateApplication::Get(); const bool bActive=Slate.IsActive();
    if(!Way.bKnown) { Way.bKnown=true; Way.bActive=bActive; }
    if(bActive!=Way.bActive) {
        Way.bActive=bActive; PC->FlushPressedKeys(); bMouseGo=bMouseStop=false; Way.Held=0.;
        UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_SCREEN the window %s"),bActive?TEXT("is in front again"):TEXT("lost the keyboard"));
    }
    if(!bActive || bTest || bank::On()) { Way.Lost=0.; return; }
    auto* Client=GetWorld()?GetWorld()->GetGameViewport():nullptr; const auto Widget=Client?Client->GetGameViewportWidget():nullptr;
    Way.Lost=Widget && !Widget->HasAnyUserFocusOrFocusedDescendants()?Way.Lost+Dt:0.;
    if(Way.Lost>.4) { Way.Lost=0.; Slate.SetAllUserFocusToGameViewport(); UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_SCREEN the keyboard was somewhere else, now the game has it")); }
}
