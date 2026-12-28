#pragma once

// On one sofa ("bank"): this copy of the game is the left or the right half of the screen (-Bank=links, -Bank=rechts).
//   where its window stands, and that the Windows bar stays away
//   which hands it listens to: keyboard and mouse only, or a controller only, whichever window Windows thinks is in front
//   what it saves in: the child's progress is never written by the half of his father
//   what it lets hear: one sea and one rain out of one pair of speakers
// Without -Bank nothing in here does anything.
#include "CoreMinimal.h"

namespace island { namespace samen { struct Halves; } }

namespace bank
{
bool On();                                         // one of two halves
bool Right();                                      // his father's half
bool Keys();                                       // this half has the keyboard and the mouse now
bool Pads();                                       // there is a controller in the hands of this half
const FKey& Touch();                               // the touchpad of a PlayStation controller, pressed
bool Sony();                                       // and it is one with a cross, a circle, a square and a triangle
bool Five();                                       // of the PlayStation 5: the two small buttons have a sign instead of a name
int Helper();                                      // a program that meddles with it: 1 Steam, 2 DS4Windows, 0 nobody
bool Piped();                                      // a test plays with a controller that is no controller (-SonyPijp=)
FString Folder();                                  // where he keeps what he did: Saved/Spelers/<n>, his father in Saved/Papa (IslandSpelers.h). In a test: Saved
void Plays(const FString& Folder);                 // somebody has been chosen
void Again();                                      // this half stops and is started once more for somebody else (Tools/samen/starter); the other one plays on
FIntRect Place();                                  // of this half, in points of the screen
bool Wacht(double Waited);                           // he has chosen: does the other half first have to get on with its building? Asked every picture
island::samen::Halves* Shared();                   // may be null

void Pretend(int Sort);                            // for a photograph, where nobody holds one: 1 of the Xbox sort, 2 of the PlayStation 4, 3 of the 5
void Calm(bool bOn);                               // the pools of a half that wakes while the other one plays (IslandSpelersKalm.cpp)
void Picture();                                    // what half a card can carry (see Tools/samen/meet2.ps1)
void Begin();                                      // before there is a window (IslandSamenBank.cpp, at the start of the module)
void Loaded(double Part);                          // how far the island is built
void Ready();                                      // the curtain is open
void Told(int Slot);                               // which child he is for the server, for the other half (-1: not in)
void Where(double X,double Y,double Look,bool bMenu);      // for the tests: what came of it
int Beside();                                      // and which one the other half is, or -1
void Swap();                                       // the other one gets the keyboard
void Stop();                                       // both of them are done
bool Leave(bool bPress,bool bDown,double Dt);      // the button of a controller that ends it: in a half it is held for a moment, alone one press is enough
double Leaving();                                  // how far that is, for the picture
int Stopped();                                     // how often one of them pressed for it: once, good night (IslandMorgen.h); again, at once
bool Starter(FString& Program);                    // the program that puts two of them side by side, if it is there
bool StartTogether(const FString& Links=FString(),const FString& Rechts=FString());      // out of a game that runs already: it becomes the left half. With words for each of the two: who plays there
struct FErbijHand { uint16 Press=0; double X=0., Open=0.; bool bSony=false; };
bool Erbij(FErbijHand& Out);                       // his brother took another controller and pressed: he wants to join, and this is what he does (one game only)
void ErbijMag(bool bOn);                           // may he now? Not at the title, nor while something wakes
void ErbijDicht(bool bIk=false);                   // the row is gone. bIk: it was the same child, with another controller
FString Handen();                                  // which device each of the two holds, for -Handen=
}
