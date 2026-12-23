#pragma once

// The moving parts of the work machines, in the order of FRig::Limb. See IslandWorkshop.inl and IslandWorkshop.cpp.
namespace limb
{
enum Digger { House, Boom, Stick, Bucket, Load, LinkA, LinkB, RamL, RodL, RamR, RodR, RamS, RodS, RamB, RodB, DiggerParts };
enum Garbage { Lid, Tail, SideL, SideR, SlideL, SlideR, CarryL, CarryR, BeamL, BeamR, HandL, HandR, FingerA, FingerB, FingerC, FingerD, GarbageParts };
enum Crane { Turn, Boom1, Boom2, Boom3, Luff, LuffRod, Hook, RopeA, RopeB, Sling0, Sling1, Sling2, Sling3, Leg0, Leg1, Leg2, Leg3, Foot0, Foot1, Foot2, Foot3, CraneParts };
enum Lorry { Frame, Flat, Bed, Gate, Sand, LorryParts };
enum Farm { Plough=0 };
constexpr int Count=22;
}
