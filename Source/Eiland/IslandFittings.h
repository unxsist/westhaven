#pragma once
// Where everything sits in an imported model: wheels, seats, lamps, exhausts and doors. Written by Tools/GenerateMods.py.
// Metres, in the frame of the game: ahead, to the right, up from the ground between the axles.
#include <cstring>

namespace island
{
struct Fitting {
    const char* id;
    double low[3]={0.,0.,0.}, high[3]={0.,0.,0.};
    double axle[2]={0.,0.}, half[2]={0.,0.}, round[2]={0.,0.};      // front and rear: how far ahead, half the track, radius
    double seat[3]={0.,0.,0.}, guest[3]={0.,0.,0.}, wheel[3]={0.,0.,0.};
    double head[3]={0.,0.,0.}, tail[3]={0.,0.,0.}, siren[3]={0.,0.,0.};
    int pipes=0; double pipe[4][3]={};
    int props=0; double prop[4][3]={};                               // the hubs of the propellers
    double rotor[3]={0.,0.,0.}, fan[3]={0.,0.,0.};                  // a helicopter: the big one and the one on the tail
    double left[3]={0.,0.,0.}, right[3]={0.,0.,0.}, steer[3]={0.,0.,0.};   // the hinges of the doors, and the head of a motorbike
    int opens=0;                                                    // 0 no doors, 1 outward, 2 upward, 3 gull wings, 4 sliding
    bool Rolls() const { return round[0]>0.; }
    static bool Has(const double (&v)[3]) { return v[0]!=0. || v[1]!=0. || v[2]!=0.; }
};

inline const Fitting* FittingOf(const char* id)
{
    static const Fitting table[]={
#if __has_include("Mine/IslandFittings.inl")
#include "Mine/IslandFittings.inl"
#else
#include "IslandFittings.inl"
#endif
        {.id=""}        // so that the list is a list when nobody has imported anything
    };
    if(id) for(const Fitting& f:table) if(!std::strcmp(f.id,id)) return &f;
    return nullptr;
}
}
