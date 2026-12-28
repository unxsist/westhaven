#pragma once
// Everything wheels can land on, for the help while landing. It moves along with the places (IslandSites.inl): nobody writes a runway's numbers down again.
// No engine types. Tests/Verhuis.cpp looks whether each lies flat, high enough and free from end to end.
#include "IslandSim.h"
#include "IslandDinoLand.h"

namespace island::strook
{
/** The middle line from threshold to threshold, half its width, the height of its floor. ends: 1 only towards x1,y1, 2 only back, 3 both ways. */
struct Strip { const char* name; double x0,y0,x1,y1,half,z; int ends; };
inline constexpr Strip Strips[]={
    {"vliegveld",at::VX(-312.),at::VY(0.),at::VX(888.),at::VY(0.),19.,Ground+.07,3},          // 1200 m; the big jump stands 106 m before x0, in line with it, and between the two lies its ditch: water up to x0 - 46
    {"dinoeiland",dino::StripWest.X(),dino::StripWest.Y(),dino::StripEast.X(),dino::StripEast.Y(),9.,Ground,3}};      // 212 m of mown earth; over sea, but there are mountains from 320 m to the west and a rock from 480 m to the east: come in along a bend
}
