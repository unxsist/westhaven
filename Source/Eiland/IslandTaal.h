// The language: Dutch, as it was made, or English. Everything is written and thought in Dutch; what is drawn or stands on a board passes by here on its way to
// the screen and comes out in English when that was chosen. The words are in Tools/taal/tekst.en.txt and Tools/taal/stem.en.json (what is spoken), and
// Tools/taal/maak.py makes IslandTaal.inl of them. What has no English yet stays Dutch and is in the log once (WESTHAVEN_TAAL_MIST). Kept per PC in Saved/Taal.txt.
#pragma once
#include "CoreMinimal.h"
class AActor;
namespace taal
{
enum Welke : int { Nederlands, Engels, Talen };
void Begin(bool bHadGame);                      // read what was chosen. The very first start on a PC of somebody who has no Dutch Windows begins in English
int Nu();
inline bool Anders() { return Nu()!=Nederlands; }
void Volgende();                                // the button
FString Zeg(const FString& Words);              // in the language that is on: also with numbers and names in it
void Ken(const FString& Words);                 // this is a piece of something that was translated already
void Borden(AActor* Of);                        // the boards in the world: once after building, and after every change
}
