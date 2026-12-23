#pragma once
// Two at one PC have half the screen each (1720 by 1440 on theirs): the height of the picture stays, so a third is missing at the
// sides (AspectRatio_MaintainYFOV). In the rides and the toys two faces have to be in it: there the lens opens until they are.
#include "GameFramework/PlayerController.h"
#include <algorithm>
#include <cmath>

namespace island
{
inline double HalfLens(const APawn& Who,double Fov)
{
    int32 W=0,H=0; if(const auto* PC=::Cast<APlayerController>(Who.GetController())) PC->GetViewportSize(W,H);
    if(W<=0 || H<=0) return Fov;
    const double More=std::clamp(16./9.*double(H)/W*.96,1.,1.5);
    return More<=1.?Fov:std::min(112.,2.*std::atan(std::tan(Fov*PI/360.)*More)*180./PI);
}
}
