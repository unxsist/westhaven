// The controller: which of the two buttons belongs to what stands before him, and walking over the pictures of the pause without a mouse.
// What every button does is in ReadInput (IslandGame.cpp) and in TOETSEN.md; how the sticks feel is in IslandHandig.h.
#include "IslandGame.h"

using namespace island;

// Is it something to get into or out of (the triangle), or something for his hands (the square)?
bool AIslandPilot::Boarding() const
{
    static const TSet<FString> Words={TEXT("Instappen"),TEXT("Uitstappen"),TEXT("Vliegen"),TEXT("Varen"),TEXT("Opstappen"),TEXT("Afstappen"),TEXT("Meerijden"),TEXT("Machinist"),TEXT("Stoker"),
        TEXT("Aan boord"),TEXT("Springen"),TEXT("Landen"),TEXT("Opstaan"),TEXT("Klaar"),TEXT("Parachute"),TEXT("Achterop"),TEXT("Naar huis"),TEXT("Naar de ruimte"),TEXT("Op de kwal"),TEXT("Op het vlot"),
        TEXT("In de sneeuwbal"),TEXT("In het kanon"),TEXT("Vleugels om"),TEXT("Op de eend"),TEXT("Op de walvis"),TEXT("Op de wolk"),TEXT("In de bel"),TEXT("Op zijn hand"),TEXT("Op zijn neus"),TEXT("Eraf"),
        TEXT("Meevliegen"),TEXT("Meeroeien"),TEXT("Roeien"),TEXT("Ruimteslee"),TEXT("Zweven"),TEXT("Hijskraan"),TEXT("De trein stopt voor jou"),TEXT("Vaar naar de kant"),TEXT("Aan het touw"),TEXT("Gaan zitten")};
    if(Game.active!=Foot) return true;
    FString Word=Prompt(); Word.RemoveFromEnd(TEXT("!"));
    return Words.Contains(Word);
}

// The key that goes with the word on the screen, as FSketch::Key wants it: E on the keyboard, and on a controller one of the two.
const TCHAR* AIslandPilot::UseSign() const { return !Knoppen()?TEXT("E"):Boarding()?TEXT("Y"):TEXT("X"); }

// The pause with the d-pad or the stick: from the picture he is on to the nearest one that way.
void AIslandPilot::WalkFocus(FVector2D Way)
{
    if(!Zones.Num()) return;
    const auto Find=[&](EAct Act,int32 Value) { return Zones.FindByPredicate([&](const FZone& Z) { return Z.Act==Act && Z.Value==Value; }); };
    const FZone* At=Focus.Act==EAct::None?nullptr:Find(Focus.Act,Focus.Value);
    if(!At) At=Find(EAct::Resume,0);
    if(!At) At=&Zones[0];
    if(!Way.IsNearlyZero()) {
        const FZone* Best=nullptr; double Least=1.e9; const FVector2D From=At->Area.GetCenter(), Mine=At->Area.GetExtent();
        for(const FZone& Z:Zones) {
            if(Z.Act==At->Act && Z.Value==At->Value) continue;
            const FVector2D D=Z.Area.GetCenter()-From, Its=Z.Area.GetExtent(); const bool bSide=Way.X!=0.;
            const double Along=bSide?D.X*Way.X:D.Y*Way.Y, Aside=FMath::Abs(bSide?D.Y:D.X), Over=FMath::Max(0.,Aside-(bSide?Mine.Y+Its.Y:Mine.X+Its.X)*.5);
            if(Along<12. || Over>Along*2.5 || (bSide && Over>0. && Z.Act==EAct::Papa)) continue;      // at the end of a row he stays there, and does not land in quite another one
            const double Cost=(bSide && Over>0.?1.e5:0.)+Along+Over*3.+Aside*.12;        // sideways: whatever stands in the same row first, however far away
            if(Cost<Least) { Least=Cost; Best=&Z; }
        }
        // The small gear stands far aside in its corner: below everything, so down always leads there in the end.
        if(!Best && Way.Y>0. && At->Act!=EAct::Papa) Best=Find(EAct::Papa,0);
        ButtonAge=0.; Sounds.Click(ESound::pop,.22,Best?1.35:.8);
        if(Best) At=Best;
    }
    Focus=Target=*At;
}
