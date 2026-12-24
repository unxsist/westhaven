#pragma once
// Tests/World.txt is as old as the last dump. Which walls of a place that stands there once (his house, the ship) came out of IslandPlugs.inl then, and are not laid
// any more because its owner took them out (OwnHome in IslandThuisRules.cpp)? Those go out here as well.
#include "IslandInside.h"
#include "IslandSolid.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
namespace huismuren
{
namespace raw { using island::Cut; struct Owned { const char* mesh; int count; };
#undef CUT_NAMES
inline const Cut Rows[]={
#include "IslandPlugs.inl"
    {}};
#define CUT_NAMES
inline const Owned Names[]={
#include "IslandPlugs.inl"
    {"",0}};
#undef CUT_NAMES
}
inline void Gone(std::vector<island::Block>& walls,const island::Inside& place)
{
    size_t many=0;
    for(int i=0;i<place.pieceCount;i++) {
        const island::Piece& p=place.pieces[i]; if(std::abs(p.yaw)>1e-6) continue;
        size_t first=0,count=0; for(const auto& n:raw::Names) { if(std::string(n.mesh)==p.mesh) { count=size_t(n.count); break; } first+=size_t(n.count); }
        island::Firm::Drawn drawn; const auto* now=island::PlugsOf(p.mesh,drawn);
        for(size_t k=first;k<first+count;k++) { const island::Cut& q=raw::Rows[k];
            if(now && std::any_of(now->begin(),now->end(),[&](const island::Cut& o) { return o.x==q.x && o.y==q.y && o.low==q.low; })) continue;
            const double x=place.x+p.x+q.x,y=place.y+p.y+q.y;
            many+=std::erase_if(walls,[&](const island::Block& b) { return b.firm && std::abs(b.x-x)<.03 && std::abs(b.y-y)<.03 && std::abs(b.halfX-q.halfX)<.03 && std::abs(b.halfY-q.halfY)<.03; }); }
    }
    if(many) std::printf("%zu walls of the last dump are not laid any more\n",many);
}
}
