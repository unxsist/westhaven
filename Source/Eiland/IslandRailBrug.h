#pragma once
// Where every piece and every leg of the special bridges of the railway comes (IslandRailBrug.cpp); laid by IslandRailway.inl, checked by Tests/Rail.cpp.
#include "IslandAtlas.h"
#include <vector>

namespace island
{
// The bridges as they are built (IslandRailBrug.cpp): the pieces of the deck and the legs under it, each with a place along the line.
struct RailBridge
{
    enum Look { Stone,White,Tall,Timber,Yellow,Red };        // Stone: the old one, arches of 12 m and steel over deep water and roads, laid by the drawing itself; its pieces, when it has any, are a bow in the middle of it
    static constexpr double Under=-2.28;                     // the underside of the white girder, from the top of the rails
    struct Piece { double from,to; Look look; int part; bool turned; };                       // part: which sixth of half a bow; turned: laid the other way round
    struct Leg { double s,top,foot; Look look; bool extra; double bad; bool back=false; double left=0.,right=0.,foot2=0.; };    // top: from the rails; foot: the ground there; extra: a bench round it, or a water barrel; left, right: a frame with a leg on either side of a road (metres beside the line; foot and foot2 their ground); bad: how much it stands in a road (0: not); back: a frame of timber whose crosses reach back, not on
    int span=0; Look look=Stone;
    std::vector<Piece> pieces; std::vector<Leg> legs;
    std::vector<Piece> truss;                                // big trusses of timber beside the deck, where a road leaves no room for a frame: part 0 the end, 1 between
};
std::vector<RailBridge> RailBridges(const std::vector<Street>& streets);
}
