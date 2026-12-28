#pragma once
// A small present from one brother to the other (round eight). Engine free. The one who gives never touches the save of the other: he puts a note in his letter box,
//   Saved/Spelers/<n>/Post/pakje-<from>.txt       one of every giver: a new one takes the place of one that was not opened yet
//   Saved/Spelers/<n>/Post/dank-<from>.txt        the other one has opened it, and thanks him
// and the game of the one who gets it lets it come down in front of him. What he opened stands in his own save (cadeau=). Only when that save has been READ again
// is the note thrown away: whatever goes wrong in between, the parcel comes once more, and never twice. Tests/Post.cpp.
#include "IslandSpelers.h"

namespace island::spelers
{
struct Pakje { std::string id; int van=Nobody; std::string rit; int verf=-1; };        // which ride, and in which colour (rgb; -1: its own)
constexpr size_t Bewaard=24;                                                          // so many rides keep the colour they were given

std::string PakjesPack(const std::vector<Pakje>& had);
std::vector<Pakje> PakjesUnpack(const std::string& line);                             // takes anything, also nonsense
void Krijgt(std::vector<Pakje>& had,const Pakje& nieuw);                              // the newest first, one for every ride

class Post
{
public:
    Post(Disk& disk,Book& book): disk_(disk), book_(book) {}
    bool Geef(int aan,Pakje p,const std::string& stamp);
    std::vector<Pakje> Kijk(int id,const std::vector<Pakje>& had);                    // what lies there and was not opened yet
    void Gelezen(int id,const std::vector<Pakje>& had);                               // these stand in the save that was just read: their notes may go
    bool Dank(int aan,int van);
    int Bedankt(int id);                                                              // who thanks him, once; or Nobody
private:
    std::string Box(int id) const { return book_.Folder(id)+"/Post"; }
    bool Put(int id,const std::string& name,const std::string& text);
    Disk& disk_; Book& book_;
};
}
