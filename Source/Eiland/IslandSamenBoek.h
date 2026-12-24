#pragma once
// "Samen gedaan": a picture book of everything he did together with somebody, kept in the save of both. It fills by playing, never
// empties, counts nothing and asks for nothing: a page with a sticker, and with whom it was. No engine.
#include <string>
#include <vector>
#include "IslandSamen.h"

namespace island
{
struct Gedaan
{
    // The order on the pages. `id` is what stands in the save: never change one, new ones may come anywhere.
    enum Deed : int { Five, Hug, Back, Dance, Throw, Hand, Selfie, Ride, Wheel, Call, Mission, Build,
                      Race, Boats, Tag, Hide, Dash, Fight, Rocket, Football, Fair, Animal, Voyage, Train,
                      Chest, Launch, Octopus, Pillow, Bounce, Spray, Fly, Dive, Cup, Swing, Karts, Summit,
                      Cable, Sledge, Mine, Pencil, Sleep, Pancake, Stoke, Gold, Sail, Duck, Lifeboat, Fire, Volcano, Chute, Swim, Space, Many };
    static constexpr int Page=12, Leaves=(Many+3*Page-1)/(2*Page);       // on one page; and how often it lies open differently: the last page is for the two of them
    struct Kind { const char* id; const char* words; };
    static const Kind& Of(int deed);

    struct Sticker { bool has=false; samen::Face with; int order=0; };      // with: how his friend looked then
    Sticker stickers[Many];
    int All() const { int n=0; for(const auto& s:stickers) n+=s.has; return n; }
    int newest=-1; bool fresh=false;                     // the last one he got; and he has not looked in the book since

    bool Did(int deed,const samen::Face& with);          // true: for the first time
    std::string Pack() const;
    void Unpack(const std::string& line);
private:
    std::vector<std::string> strange;                    // stickers of a newer game: they stay in the save
};
}
