#pragma once
// Everybody his own island (round eight). Engine free: which players there are on this PC, where each of them keeps what he did, how the one save of
// before became the first player, the older copies, the bin. Tests/Spelers.cpp pulls the plug at every single step of all this.
//
//   Saved/Westhaven.sav             the save of package 8 and before. Read once, copied to player 1 and never touched again: the old game still finds it.
//   Saved/Spelers/<1..6>/           Westhaven.sav, Fotoboek/, Kaart/, Speler.txt (what his card shows, for whoever looks in the folder), Kopie/ (five older ones)
//   Saved/Papa/                     his father, on the place where he always was. He counts as player 0.
//   Saved/Spelers/Bin/<when>-<n>/   whoever was put away. Nothing in here is ever thrown away by the game.
//   Saved/Spelers/Verhuisd.txt      the old save has been moved, and which one that was
//   Saved/Spelers/Laatst*.txt       who played last
#include "IslandStory.h"
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace island::spelers
{
constexpr int Most=6, Papa=0, Copies=5, Nobody=-1;
constexpr int Tints=6;
constexpr uint32_t Tint[Tints]={0xd9303c,0x27a352,0x2a63e6,0xf08a12,0x8a45d8,0x12a3b4};      // the colour of his card: red, green, blue, orange, purple, sea

// Everything goes through here, so that a test can let any step of it fail. Paths are UTF-8 with slashes.
struct Disk
{
    struct Entry { std::string name; bool folder=false; };
    virtual ~Disk()=default;
    virtual bool Read(const std::string& path,std::string& out)=0;
    virtual bool Write(const std::string& path,const std::string& bytes)=0;      // true: it is really on the disk, not only on its way there
    virtual bool Move(const std::string& from,const std::string& to)=0;          // in one go. A file takes the place of another one, a folder never does
    virtual bool Make(const std::string& folder)=0;                              // with everything above it. There already: true
    virtual bool Drop(const std::string& path)=0;                                // a file, or a folder with everything in it
    virtual bool There(const std::string& path)=0;
    virtual int64_t When(const std::string& path)=0;                             // seconds since 1970, 0 if it is not there
    virtual std::vector<Entry> List(const std::string& folder)=0;
    virtual std::shared_ptr<void> Claim(const std::string& path)=0;              // mine for as long as I keep it, also when I fall over; null: somebody else has it
};
Disk& Real();
std::string Stamp();                     // 2026-12-27_15-04-09: sorts by itself

// ---- The text of a save, as far as this has to know it.
enum class Health { Good, None, Broken };
Health Check(const std::string& bytes);              // None: empty or not there. Broken: cut off, full of zeros, something else
std::string Plain(const std::string& bytes);         // the game writes one byte a letter, or two as soon as there is a strange letter in it
std::string Packed(const std::string& text);         // and back into bytes that every version of the game reads
std::string Line(const std::string& text,const char* key);                       // behind "key=", or nothing
bool Shrunk(const std::string& now,const std::string& before);                   // so much less than before that it cannot be right

// What the card of a player shows.
struct Card
{
    int id=Nobody, kleur=0, stars=0, cups=0, music=2;       // music: how loud he likes it
    bool taken=false;                    // the other half of the screen plays with this one
    std::string naam, ride;
    Look look; int breed=-1;             // breed: his dog, once they know each other
    int64_t when=0;
};
Card CardOf(const std::string& bytes,int id);
std::string Wie(int kleur,const std::string& naam);              // the line "wie=" of a save, and back
void ReadWie(const std::string& value,int& kleur,std::string& naam);
extern const char* const Names[]; extern const int NameCount;    // ready-made, so that nobody has to type. In Dutch; the screen says them in the language that is on
std::string CleanName(const std::string& naam);                  // letters a file and the glass can carry, sixteen at most

// Six children to begin with. More faces and all clothes are in the wardrobe.
constexpr int Children=6;
Look Child(int which);
std::string Fresh(int child,int kleur);      // the save he begins with: nothing done, and exactly the game and the settings that a new game has

class Book
{
public:
    Book(Disk& disk,std::string saved): disk_(disk), saved_(std::move(saved)) {}
    // Once at the start, before anything is read. Moves the old save, and finishes or undoes what was cut off last time.
    // False: the other half of the screen is at it at this moment; ask again in a while.
    bool Open(const std::string& stamp);
    bool Old() const { return old_; }                    // this disk takes nothing: one player, on the place of package 8
    std::string Folder(int id) const;
    std::vector<int> All();                              // who has a save, his father last
    std::vector<Card> Cards(int mine=Nobody);            // `mine`: his own card is never taken
    bool Room() { return !old_ && int(All().size())<Most; }
    int New(int child,int kleur,const std::string& stamp);      // its number, or Nobody
    // The save as it can be read best: his own, else the one that was just being written, else the newest good copy. `told` says what happened when it was not
    // his own. A broken one is put beside the copies before anything can write over it.
    std::string Load(int id,const std::string& stamp,std::string& told);
    bool Keep(int id,const std::string& stamp,std::string& told);        // the copy of this evening, after a good Load. False with a reason, or true
    bool Save(int id,const std::string& bytes);          // his own
    void Note(int id);                                   // writes Speler.txt
    bool Name(int id,int kleur,const std::string& naam); // for one who does not play now
    bool Remove(int id,const std::string& stamp);
    int Back();                                          // the last one out of the bin again: its number, or Nobody
    bool Binned();
    int Last(int side); void Last(int side,int id);      // side: -1 alone, 0 left, 1 right. Whoever is asked for may be gone: then the last one who played
    std::shared_ptr<void> Claim(int id) { return disk_.Claim(Room_()+"/.bezet-"+std::to_string(id)); }
    std::vector<std::string> log;                        // for the log of the game
private:
    std::string Room_() const { return saved_+"/Spelers"; }
    bool CopyAll(const std::string& from,const std::string& to,int deep=0);
    bool Bring(int id);                                  // the old save, whole, to the place of `id`
    std::vector<std::string> Older(int id);              // names, the oldest first
    int Free();
    void Say(std::string what) { log.push_back(std::move(what)); }
    Disk& disk_; std::string saved_; bool old_=false;
};
}
