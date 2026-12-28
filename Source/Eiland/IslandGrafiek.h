// How beautiful the picture is: four steps (low, medium, high, ultra) for PCs that carry less than the one it was made on, and "automatic", that picks one at the first
// start and goes a step down by itself when the picture stays slow. Kept per PC in Saved/Grafiek.txt, not in his saved game. Ultra is the game as it was before there was a choice.
#pragma once
#include "CoreMinimal.h"
namespace grafiek
{
enum Stand : int { Laag, Middel, Hoog, Ultra, Standen };
void Begin(int PixelsWide,int PixelsHigh,bool bHadGame=false);      // once the window has its size: read what was chosen, or look at the card, and set the dials
void Volgende();                                // the button: automatic, low, medium, high, ultra, automatic ...
void Kiezen(int Welke);                         // one of the four, or Standen: automatic
void Kijk(double Seconds,bool bCalm);           // every picture: how long it took. Only "automatic" does something with it. bCalm: nobody waits for a place that is being loaded
int Nu();                                       // which step it is now
bool Vanzelf();                                 // chosen by itself
const TCHAR* Naam();                            // what the button says
}
