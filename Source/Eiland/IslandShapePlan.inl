// What is set down by hand in the land that rivers made (IslandLandGrid.inl): included by IslandShape.cpp. Metres; x east, y south.
// Small level places on the finished land, roads and all: middle, radius, height, and over how many metres the slope begins again.
struct Plot { double x,y,r,z,edge; bool early=false; };       // early: before the roads and the railway are dug in
constexpr std::array<Plot,4> Plots{{
    {-4312,-2684,24,-5.5,22},          // a reef right under the surface, on the way of the boats to the west coast
    {2372,1995,38,3.8,22,true},        // the islet where the road to the village crosses the railway on the level
    {3050,2250,13,2.3,16},             // the hidden beach before the Dragon's Hole
    {-190,-2590,26,243.2,18,true}}};        // the terrace of the hot springs, in the snow above the steppe
// Lay-bys with a view, level with the road beside them: where the bench stands, the height, which way one looks, and is there a telescope?
constexpr std::array Bays{                   // measured by bruggen on this land: room beside the asphalt, a drop in front, nothing near
    Bay{-1108.9,-1922.8,182.99,91,true},Bay{758.4,2576.4,52.17,65,true},Bay{-6.0,-284.5,87.79,112,false},Bay{428.4,-2455.5,126.33,-51,true},
    Bay{1295.2,-2294.9,86.71,116,false},Bay{2983.9,-1249.5,9.57,7,false},Bay{-1963.2,-1523.6,17.76,176,false},Bay{-2452.8,975.9,22.6,-8,false}};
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
struct Ragged { const char* site; double wide,reach,seed,x0=-9999.,y0=-9999.,x1=9999.,y1=9999.,head=1.; };      // how far outside its place its shore lies now, how far the capes run out from there; only between these corners; how much of the height of the heads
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
// A shelf of rock at the edge of the sea: the tide left pools in it, and at its end stands a rock to climb. On the waterline, which way the sea lies (degrees),
// how far it runs out and to each side, how high its rock is. Found with werk/Poelplek.cpp: nothing stands there, no road, jetty or river near.
struct Shelf { double x,y,dir,out,wide,knoll,seed; };
constexpr std::array Shelves{
    Shelf{-672,694,2,46,34,4.6,3},Shelf{198,2006,-179,56,58,7.,7},Shelf{-1174,928,42,30,60,0,11},Shelf{-1258,-710,-92,44,38,4.2,13},Shelf{1962,-1186,86,40,32,3.8,17},      // below his house; black lava at the foot of the volcano; south and north shore of home; the new city
    Shelf{-768,-4098,-47,54,46,6.5,19},Shelf{506,-3412,-135,46,36,5.8,23},Shelf{5588,3980,180,34,62,1.6,29},Shelf{3768,2930,178,30,56,0,31},Shelf{-3190,3728,47,50,44,5.2,37},      // the cold north, the giants' wood, the ring of palms, the rockets, the dinosaurs
    Shelf{4594,1936,-26,44,34,3.4,41},Shelf{-2938,-52,150,38,50,2.6,43},Shelf{-3554,-1662,-177,34,58,3.6,47},Shelf{-936,-1382,-61,44,36,5.,53},Shelf{3180,998,17,44,30,3.,59}};
// Headlands on shores that ran too straight: where it leaves the shore, which way it points, how long, half its width at the shore and at its end, how high the rock at the end, and how far it bends aside.
struct Head { double x,y,dir,far,wide,tip,high,bend,seed; };
constexpr std::array Heads{
    Head{966,40,-8,118,50,17,11.,26.,3},Head{964,296,24,84,40,22,5.,-14.,9},      // the beach of the airfield on the strait: a cove between two capes
    Head{1236,-742,188,78,52,20,12.,-20.,14}};                                      // across from it, before the dunes
