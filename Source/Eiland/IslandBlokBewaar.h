#pragma once
// Where his island of blocks is kept: a file of its own beside his save, so that whatever happens to the one never costs him the other. First whole beside the old one, then in its place;
// the first time in every session the one that was there goes to the older copies, of which five stay. Without the engine: the disk comes from IslandSpelers.h, so a test can let it fail.
#include "IslandSpelers.h"
#include <functional>
#include <string>

namespace island::blok
{
struct Kluis
{
    std::string map;                                                   // the folder of whoever plays, with slashes
    std::string naam="Blokken";                                        // of the file, and of the folder with the older ones
    // Gives the bytes to `goed`, which says whether it can read them: his island, else the one that was just being written, else the newest copy that reads. False: there is nothing, he begins
    // with the island as it came. What cannot be read is put aside, never thrown away. `verteld` says what happened, for the log.
    bool Lees(spelers::Disk& disk,const std::string& stempel,const std::function<bool(const std::string&)>& goed,std::string& verteld);
    bool Schrijf(spelers::Disk& disk,const std::string& stempel,const std::string& bytes);
private:
    bool kopie=false;                                                  // the copy of this session was made
};
}
struct FBlokKluis { island::blok::Kluis K; };                              // for a pointer from the side of the engine
