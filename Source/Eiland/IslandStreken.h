#pragma once
// The regions of the island by ear: with his eyes shut he should know where he is. What always sounds in a place, and what calls there now
// and then, from somewhere in it. One table (IslandStreken.cpp), in the coordinates of the old island; gehoor::Moved says where each lies now.
// No engine types.
#include <vector>

namespace gehoor
{
// When something is heard: by the light, the season and the weather.
enum class When : unsigned char { Always, Day, Night, Evening, Summer, Winter, Fog, Windy };
struct Call { int key; double every, gain, close, away, high; When when; };     // about every so many seconds, from between close and away metres off
struct Region
{
    const char* name;
    double x,y,along,reach;              // its middle, half its length from west to east, and how far it carries
    int bed; double loud; When when;     // -1: no bed of its own
    std::vector<Call> calls;
    double late=1.;                      // how much of its bed is left in the night
};
const std::vector<Region>& Regions();

// Every kind of country its own voice, by day and by night, and its own ground under his feet. The numbers are those of the map (shape::Biome);
// what lives in every garden of the middle of the island (blackbird, cuckoo, owl) stands in IslandGehoor.cpp and is only heard where it is `home`.
namespace soort { enum : int { Sea, Meadow, Wood, Pine, Snow, Desert, Jungle, Swamp, Lava, Heath, Flowers, Town, Savanna, Giants, Palms, Tundra, Steppe, Count }; }
struct Nature { int day, night; double loud, dark, home; std::vector<Call> calls; };
const std::vector<Nature>& Natures();
}
