#pragma once
// Who plays, and how he likes it (round eight). Engine free. The game reads Game::wens, the save keeps it on the line "speler=" (IslandGarage.cpp),
// a new player starts with the same ones as everybody (Gewoon), and the gear in the pause changes them. Lists only grow at their end: an old line stays readable.
#include <cstdio>
#include <string>

namespace island::speler
{
enum Hulp { Gewoon=0, Groot=1 };      // the helping hand on the wheel: a light one, the same for every player; or none at all

struct Wensen
{
    int hulp=Groot;         // a game by itself (every test) helps nobody; the start screen and the save say otherwise
    bool oud=false;         // rides feel as they did in package 8: his father compares the two on the same road
    int invoer=0;           // the pictures of buttons: 0 whatever he touched last, 1 controller, 2 keyboard and mouse

    bool operator==(const Wensen&) const=default;
    std::string Pack() const { char s[48]; std::snprintf(s,sizeof s,"%d,%d,%d",hulp,int(oud),invoer); return s; }
    void Read(const char* s)
    {
        int v[3]={hulp,int(oud),invoer};
        if(s) std::sscanf(s,"%d,%d,%d",v,v+1,v+2);
        hulp=v[0]==Groot?Groot:Gewoon; oud=v[1]!=0; invoer=v[2]<0 || v[2]>2?0:v[2];
    }
};
}
