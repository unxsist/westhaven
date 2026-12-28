#pragma once
// Who plays, as the game knows it: the screen "Wie speelt er?" at the start and out of the pause, and the list behind his father's door.
// The players themselves, their folders and their copies are in IslandSpelers.h; that part has no engine in it and has a test of its own.
#include "CoreMinimal.h"
#include "IslandSpelers.h"
#include "IslandSpelersPost.h"

struct FWieScherm
{
    enum class EPage : uint8 { Cards, Kids, Colours, Going, Lijst };
    EPage Page=EPage::Cards;
    bool bFirst=true;                    // at the start: there is no island yet
    bool bAway=false;                    // the other game is on its way, this one only shows a picture
    double Age=0., PageAge=0.;
    std::vector<island::spelers::Card> Cards;
    bool bRoom=false, bBin=false;
    int At=0, Kid=0, Kleur=0;            // the card he stands on (Cards.size() is the plus), the face and the colour
    int Going=island::spelers::Nobody; double GoingAge=0.;
    double Hold=0.; bool bHeld=false;    // his father puts somebody away
    int Nope=-1; double NopeAge=9.;      // a card that is taken shakes for a moment
    double Told=0.;                      // seconds the log was told about this page
    int Which() const { return At<int(Cards.size())?Cards[size_t(At)].id:island::spelers::Nobody; }
};

// His brother took the other controller and wants to join: the row with the faces (IslandSpelersErbij.cpp). The first one is whoever plays here.
struct FErbijScherm
{
    std::vector<island::spelers::Card> Cards; bool bRoom=false, bGift=false;          // bRoom: and a plus behind them, for somebody new; bGift: he gives something
    int At=0, Going=island::spelers::Nobody; bool bNieuw=false, bWeg=false, bHand=false, bStick=false, bSony=false;       // bHand: the other controller chooses, over a game that goes on
    double Age=0., GoingAge=0., Moved=0.; FString Handen;
};

// Small presents between the players (IslandSpelersCadeau.cpp).
struct FCadeau
{
    std::vector<island::spelers::Pakje> Had, Lies; island::spelers::Pakje Down;       // opened, waiting for him, and the one that hangs in the air or stands there
    bool bDown=false; double Look=2., Calm=0., Got=99., Thanked=99., Sent=99.; int Model=0;      // seconds since he opened one, since somebody thanked him, since he gave one
    island::spelers::Card From, Thanks, To; TSharedPtr<FErbijScherm> Row;            // Row: in the garage, for whom is it?
};

namespace bank { struct FErbijHand; }
namespace wie
{
bool Geef(int Aan,const island::spelers::Pakje& P);                                  // into the letter box of another player (IslandSpelersPost.h)
struct FPost { std::vector<island::spelers::Pakje> Lies; int Dank=island::spelers::Nobody; };
FPost Post(const std::vector<island::spelers::Pakje>& Had);                          // reads the disk: not on the thread of the game
void Gelezen(const std::vector<island::spelers::Pakje>& Had); void Dank(int Aan); bool Kaart(int Id,island::spelers::Card& C); void PostDicht();        // PostDicht: the game goes away, the postman is home
bool Open();                                         // the folders, once. False: nobody has ever played here
int Id();                                            // who plays, spelers::Nobody before that is known
int Side();                                          // -1 alone, 0 the left half, 1 the right one
int Asked();                                         // who has to play, without a question (-Speler=, a half that starts again, a run by itself), or Nobody
bool Take(int Id);                                   // he plays from now on: his folder is bank::Folder(). False: he plays already somewhere else
int New(int Kid,int Kleur);                          // a new one, or Nobody
bool Read(FString& Text);                            // his save, or the best copy of it
void Keep();                                         // and the copy of this evening. On the thread of the save
void Write(const FString& Text);                     // on that thread too
void Note();                                         // Speler.txt
bool Verzin(); extern bank::FErbijHand* ProefHand;             // the photographs (-IslandBroers): made-up players, and a controller that the robot holds
void Fill(FWieScherm& W);                                  // the cards as they are now
void Taken(FWieScherm& W);                                 // only who of them plays in the other half of the screen
bool Away(int Id,const FString& Naam,int Kleur);     // another name or colour
bool Remove(int Id); int Back();
FString Naam(const island::spelers::Card& C);        // what stands on the card: his name, or the word for his colour
class UTexture2D* Koppen(); void KoppenWeg();       // the sheet with the faces (IslandSpelersKop.cpp)
int32 Schilder(class FSlateWindowElementList& Out,int32 Layer,const struct FGeometry& G,const struct FSlateBrush& Page,const island::Look& L,FVector2D Mid,double D,double S);       // a face drawn by Slate
const TCHAR* Steps();                                // the key of what his hands know already (IslandHUD.cpp)
bool Mijn(island::spelers::Card& C);                 // the card of who plays now
bool Broer(island::spelers::Card& C);                // the card of his brother: who plays in the other half, else the child that played last of all but him. False: nobody but he plays here. Reads the disk: once, while the island is built
int& Kleur(); std::string& Zelf();                   // of who plays now: they go along in his save, as the line "wie="
bool Again(int Id);                                  // the game once more, straight into that player. False: Windows does not start it
void HoorDicht();                                    // at the end: the thread that reads the sounds is ready before the program is torn down
void Stil();                                         // no lines of the engine over his game (IslandSpelersKalm.cpp)
void GeheugenBegin();                                // -BankMeet=<seconds>: what lies on the card (IslandSpelersGeheugen.cpp)
void SpaarBegin();                                   // a package without the spare copies that nobody draws (IslandSpelersSpaar.cpp)
void Hap();                                          // what has been read so far goes to the card now, not everything in one go (IslandSpelersHap.cpp)
void KalmBegin(); void KalmDicht(); void KalmTik(bool bAway,bool bWaking); bool Kalm();       // the half that starts while the other one plays leaves it the card and the processor
double Over();                                       // how many MB do not fit on the card
int Waits();                                         // what became of it: 0 not there yet, 1 it shows its picture, -1 it fell over
void Here();                                         // the new one: my picture is on the screen, you may go. And it waits until the old one is gone
}
