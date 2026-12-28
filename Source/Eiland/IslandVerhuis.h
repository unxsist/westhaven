#pragma once
// What he made on a piece of land that moved, moves along (27 December 2026: the airfield, the stadium, the stunt park and the fair got islands of their own).
// Works on the text of a save, before anything is read out of it, so that nobody else has to know. No engine types; Tests/Verhuis.cpp.
#include <string>

namespace island::verhuis
{
constexpr int Land=3;                                  // which land the game writes down now: 1 the first island, 2 the great land of 23 December, 3 the middle in pieces
std::string Along(const std::string& save);            // the save as it has to be read on this land; one of land 1 or 3 comes back as it is
bool Shift(double x,double y,double& dx,double& dy);   // how far a place of land 2 moved, and whether it did
}
