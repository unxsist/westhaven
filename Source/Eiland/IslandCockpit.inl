// The buggy came without a steering wheel, and with a seat so deep that he would vanish in it. So it has the wheel of the jeep
// (Tools/dino/jeep.py) where his hands are, on a column of its own, and a cushion on both its chairs. Included in IslandWorld.cpp.
#pragma once

// Body: its bodywork, that lies Rest away from the middle of the ride. Gives back the wheel, that turns about its column.
USceneComponent* FIslandBuilder::Cockpit(USceneComponent* Body,const FVector& Rest)
{
    constexpr double Ahead=.21,Aside=-.36,High=1.10,Leans=1.10;                 // the same place as in IslandGrips.inl; how far it leans, as the jeep's
    auto* Helm=Part<USceneComponent>(Body);
    Helm->SetRelativeLocation(Point(Ahead,Aside,High)-Rest);
    KitPiece(Helm,TEXT("Jeep"),TEXT("Stuur"),FVector::ZeroVector,0.);
    const FVector Off=Rest*.01;
    constexpr double Long=.46;
    Moving(Body,Cylinder,Ink,FVector(Ahead+FMath::Sin(Leans)*Long*.5,Aside,High-FMath::Cos(Leans)*Long*.5)-Off,{.05,.05,Long},FRotator(FMath::RadiansToDegrees(Leans),0.,0.));
    // One for him, and one for whoever goes along.
    for(const double Side:{Aside,-Aside}) {
        Moving(Body,Box,0xd8352c,FVector(-.16,Side,.685)-Off,{.38,.36,.17});
        Moving(Body,Box,0xf4f1e6,FVector(-.16,Side,.685)-Off,{.385,.365,.035});     // piping round the middle
    }
    return Helm;
}
