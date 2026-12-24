// What is set down by hand in the land that rivers made (IslandLandGrid.inl): included by IslandShape.cpp. Metres; x east, y south.
// Small level places on the finished land, roads and all: middle, radius, height, and over how many metres the slope begins again.
struct Plot { double x,y,r,z,edge; bool early=false; };       // early: before the roads and the railway are dug in
constexpr std::array<Plot,4> Plots{{
    {-4312,-2684,24,-5.5,22},          // a reef right under the surface, on the way of the boats to the west coast
    {2372,1995,38,3.8,22,true},        // the islet where the road to the village crosses the railway on the level
    {3050,2250,13,2.3,16},             // the hidden beach before the Dragon's Hole
    {-190,-2590,26,243.2,18,true}}};        // the terrace of the hot springs, in the snow above the steppe
// Lay-bys with a view, level with the road beside them: where the bench stands, the height, which way one looks, and is there a telescope?
constexpr std::array<Bay,0> Bays{};
// A small round lake or a hot spring: the height of its edge, how deep, and how far the water stands under the edge. cave: it lies in one.
struct Bowl { double x,y,r,z,deep,under; bool cave; };
constexpr std::array<Bowl,5> Bowls{{
    {-196,-2592,9.5,243.2,1.9,.25,false},{-174,-2578,7.,243.2,1.5,.25,false},{-180,-2609,6.5,243.2,1.3,.25,false},{-214,-2576,7.5,243.2,1.5,.25,false},
    {3066,2347,11.5,3.3,3.4,.2,true}}};      // the lake in the cave under the Old Fire Mountain
// A cave: its middle line, half its width and how high the vault is. It begins in the open and ends in the rock.
struct Cavern { double x,y,z,half,high; };
struct Grot { std::array<Cavern,8> line; bool through; };     // through: it comes out into the open at both ends
constexpr std::array<Grot,2> Caverns{{
    {{{{3050,2261,2.3,3.6,5.2},{3050,2278,3.6,3.6,5.2},{3052,2299,3.5,4.4,6.4},{3058,2319,3.4,9.5,9.},{3066,2347,3.3,18.,13.5},{3073,2369,3.6,12.,9.},{3079,2382,4.,2.,3.}}},false},
    // the river cave under the station of the Golden City: the ledges on both sides lie a hand above the water
    {{{{2093,-1973,41.75,8.6,7.},{2112,-1970,41.6,8.4,6.6},{2136,-1961,41.45,9.5,8.},{2166,-1947,41.25,14.,11.5},{2200,-1935,41.,11.,9.},{2232,-1922,40.8,8.6,7.},{2262,-1906,40.6,8.4,6.8},{2286,-1887,40.4,8.8,7.2}}},true}}};
// Where a river of the generator stopped at the pass and began anew behind it: by hand, from the end of the one to the beginning of the other.
// Where, how high the water, half its width, how much of a gorge (0: a valley, 1: walls), and does it run through the river cave there?
struct Bend { double x,y,z,half,gorge; bool under=false; };
constexpr std::array<Bend,30> Course{{
    {1592,-2173,70.9,3.7,.2},{1618,-2163,69.6,3.9,.4},{1650,-2160,67.6,4.1,.6},{1686,-2165,65.2,4.2,.7},{1720,-2162,62.9,4.3,.8},{1756,-2155,60.6,4.4,.8},{1794,-2160,58.3,4.4,.8},{1830,-2163,56.,4.5,.8},{1866,-2157,53.8,4.5,.8},{1902,-2161,51.8,4.6,.8},
    {1938,-2163,49.7,4.6,.9},{1974,-2162,47.6,4.7,1.},{2006,-2154,45.8,4.8,1.},{2032,-2143,44.6,4.9,1.},{2056,-2124,43.7,5.,1.},{2072,-2098,43.1,5.2,.7},{2075,-2068,42.7,5.4,.4},{2062,-2040,42.4,5.6,.3},{2050,-2014,42.1,5.6,.3},{2052,-1991,41.8,5.5,.4},{2068,-1977,41.55,5.4,.7},{2084,-1973,41.4,5.3,1.},
    {2096,-1973,41.3,5.2,1.,true},{2136,-1961,41.05,5.6,1.,true},{2166,-1947,40.85,6.4,1.,true},{2200,-1935,40.6,6.,1.,true},{2232,-1922,40.4,5.4,1.,true},{2262,-1906,40.2,5.4,1.,true},{2280,-1893,40.05,5.6,1.,true},{2292,-1880,39.4,6.1,.6}}};
constexpr std::array<int,5> Dry{3,4,5,6,7};                      // brooks of the generator that lie under a road or in a town now: not there
struct Ragged { const char* site; double wide,reach,seed; };      // how far outside its place its shore lies now, how far the capes run out from there
constexpr std::array Rags{Ragged{"raketbasis",66.,230.,3.},Ragged{"dorp",56.,170.,41.}};
struct Aside { double x,y,reach,dx,dy; };
constexpr std::array Asides{Aside{818.,-2480.,75.,0.,-8.}};      // a river that would run under the shoulder of a road goes round it
constexpr int CourseAfter=9,CourseBefore=8;                    // the numbers of the two in RiverBeds
// A bar of sand between two shores. The sea washes over the low places: he wades or drives through.
struct Sand { double x,y,z,half; };
constexpr std::array<Sand,9> Sandbar{{{-482,3364,2.,18.},{-444,3370,.6,14.},{-408,3378,-.24,11.},{-376,3380,-.24,11.},{-344,3374,.5,13.},{-314,3368,.5,13.},{-292,3364,-.2,11.},{-270,3364,-.2,11.},{-236,3368,2.2,18.}}};      // from the Kettle to Treasure Island
// The red plateau in the lee of the snow, built up in layers: where, and how far.
struct Layered { double x,y,r; }; constexpr Layered Strata{2300,-2150,1650};
constexpr double StrataKeeps[][2]={{2445,-2540},{1890,-2110},{3315,-730}};      // hamlets on it: they keep the ground they were built on
constexpr double SaltLake[3]={2640.,-2490.,128.};      // the mirror between the red walls (IslandZuidPlekken.inl): its floor stays level
