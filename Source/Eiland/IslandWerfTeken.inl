// The little picture on his button at the airfield, the harbour, the rig and the rocket cape: it shows what is going to happen. Part of IslandHUD.cpp.
static Dash::Part WerfPicture(const island::Game& G,const FString& Says)
{
    using O=island::Werf::Offer; namespace P=Dash::Play;
    if(Says==TEXT("Springen!")) return P::Glide;
    if(Says==TEXT("Klaar")) return P::Walk;                 // on his own feet again: at the wheel of wind, the cannon, the lamp
    switch(G.werf.Near(G)) {
    case O::Board: case O::Wand: case O::Zoef: return P::Plane;
    case O::Crane: case O::Winch: return P::Crane;
    case O::Lever: return P::Dino;
    case O::Flat: case O::Pipe: return P::Boom;
    case O::Cannon: return P::Paint;
    case O::Boat: case O::Sail: case O::Row: return P::Boat;
    case O::Strike: return P::Anchor;
    case O::Valve: case O::Swap: return P::Again;
    case O::Duck: return P::Swan;
    case O::Foam: return P::Cloud;
    case O::Shine: return P::Lighthouse;
    case O::Drill: return P::Digger;
    case O::Hole: case O::Float: return P::Jump;
    case O::Wheel: return G.werf.wind.power>=island::Windhal::Hardest?P::Rocket:P::Wheel;
    default: return P::StepOut;
    }
}
