#pragma once
// The barges that lie along the quays of both cities (models: Tools/gevel/schuiten.py): where there is room for one, where the railing opens for its gangway,
// and what stands on its deck to play with. No engine types: IslandSchuiten.inl moors them, Tests/Kade.cpp walks on board and climbs out of the water.
#include <span>
#include <vector>

namespace island::hamlet { struct Play; }
namespace island::kade
{
// (x, y): the gate on the edge of the quay, z the pavement there; yaw: from the water to the street.
struct Berth { const char* model; double x,y,z,yaw,length; int town; };
std::span<const Berth> Berths();
bool Gate(double x,double y);                               // the railing along the water is open here
bool Moored(double x,double y,double more=0.);              // one of them lies here
void Toys(std::vector<hamlet::Play>& out,int group);        // drums, planks, puddings and horns on their decks; group: the first number that is free
}
