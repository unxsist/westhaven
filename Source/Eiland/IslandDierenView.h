#pragma once

// The camera while one of his animals carries him (IslandDieren.h). No engine types; the pilot copies the result.
#include "IslandSim.h"

namespace island
{
// The picture while one of them carries him: calm, level, never in a wall, and it comes round behind him by itself.
struct DierenView
{
    double x=0.,y=0.,z=0.,yaw=0.,pitch=0.,fov=78.;
    // `fresh`: the other camera made the picture until now; x, y, z, yaw, pitch and fov hold what it saw, and this goes on from there.
    void Step(const Game& g,const Dieren& d,double dx,double dy,double dt,bool fresh);
private:
    double lookX=0.,lookY=0.,still=9.,way=0.,swing=0.,fx=0.,fy=0.,fz=0.,vx=0.,vy=0.,vz=0.,back=7.,tilt=-.2,arm=1.,lift=0.,wet=0.,near=0.;
};
}
