#pragma once
#include <iterator>

// The places in the towns by name: where the police car waits, where he brings a pizza, where the piano stands. The towns grow from the
// land (plan/groei) and nobody knows beforehand where a street will run, so these are looked up in the finished plan by
// plan/groei/plekken.cpp and stand in a table. Whoever puts something in a town asks for a name here, never for a number.
// "oud/..." lies in the old town, "nieuw/..." in the new city; every square, park and named crossing is in it as well ("oud/Markt").
namespace island::wijk
{
constexpr int NewTown=0,OldTown=1;          // the two cities; the small places come after them
struct Stek {
    const char* name;
    double x,y,z;       // z: the ground there, metres above the sea
    double yaw;         // along the street, the way the traffic goes; of a square: towards the water
    int town;
    double room;        // how far round it nothing else may stand
};
inline constexpr Stek Steden[]={
#ifndef WIJK_PLEKKEN
#include "IslandCityPlaces.inl"
#else
    {"",0.,0.,3.,0.,0,0.}
#endif
};
constexpr bool Same(const char* a,const char* b) { while(*a && *a==*b) { ++a; ++b; } return *a==*b; }
// A name that is not there does not compile.
consteval Stek Place(const char* name)
{
    for(const Stek& s:Steden) if(Same(s.name,name)) return s;
#ifdef WIJK_PLEKKEN
    return {"",0.,0.,3.,0.,0,0.};           // the program that makes the table runs before it is there
#else
    throw "no such place in IslandCityPlaces.inl";
#endif
}
// The same while the game runs; none: nullptr.
inline const Stek* Find(const char* name) { for(const Stek& s:Steden) if(Same(s.name,name)) return &s; return nullptr; }
}
