// The roads outside the cities: included by IslandShape.cpp. A smooth line runs through the points. The third number is the
// height where that is fixed; Free: as the land goes; Join: the same as the road it comes out on.
// The points are found by werk/land/wegen.cpp: the easiest way over the land between two places, with bridges and tunnels where they are shorter.
constexpr double Free=-99.,Join=-88.;
struct Route { const char* id; const char* name; double half,speed,gap,offset; int rank; bool loop; std::vector<Waypoint> through; };
struct Spanning { const char* way; double x0,y0,x1,y1,least; const char* name; int look; };   // least: the deck lies at least this high
#include "IslandFoundRoads.inl"
// The road over the hill lies where it always lay (its feet since 27 December on the road through the valley): drawn by hand, not found.
inline Route Hillside() { return {"heuvel","De heuvelweg",5,13.4,140,2.38,1,false,{{-478,-118,Join},{-467,-136,10.0},{-430,-153,Free},{-378,-179,Free},{-320,-229,Free},{-260,-291,Free},{-200,-334,Free},{-140,-347,Free},{-80,-332,Free},{-20,-305,Free},{40,-282,Free},{100,-267,Free},{160,-253,Free},{220,-221,Free},{268,-182,Free},{318,-142,Join}}}; }
// Round the village: the road from the islets, the one to the rockets and the lane to the square all come together in it.
inline Route Rondweg() { return {"rondweg","Rondweg Zonnedorp",5.5,12,150,2.6,1,true,{{2330,2108,3},{2412,2112,3},{2474,2145,3},{2507,2205,3},{2514,2285,3},{2492,2340,3},{2436,2379,3},{2350,2390,3},{2262,2379,3},{2207,2332,3},{2189,2268,3},{2200,2190,3},{2250,2132,3}}}; }
// From the jetty of the Giants' Rock round the point and through the gully up to the meadows on top: without it he stands at the foot of the cliffs. As steep as he can walk.
inline Route Reuzenpad() { return {"reuspad","Het Reuzenpad",1.3,5,300,.8,3,false,{{-4370.7,-3597.9,1.5},{-4377,-3604.5,2.7},{-4382,-3613,4.5},{-4385,-3622,6.8},{-4381,-3634,10},{-4371,-3650,14.5},{-4357,-3660,19},{-4345,-3652,23.5},{-4337,-3640,28},{-4323,-3637,33},{-4305,-3643,38.5},{-4286,-3652,43}}}; }
