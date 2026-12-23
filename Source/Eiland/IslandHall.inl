// The garage he walks into: a hall for the cars, a hangar for whatever flies and a quay for the boats. They stand in the
// bay itself, hidden while he plays, so his own island lies behind the windows in every weather and at every hour.
// The parts are made by Tools/ritten/hall.py. IslandHall.cpp moves them. Included by IslandWorld.cpp.
void FIslandBuilder::Hall()
{
    auto& H=Pawn->Hall;
    H.Root=Part<USceneComponent>();
    H.Root->SetRelativeLocationAndRotation(Point(AIslandPilot::HallX,AIslandPilot::HallY,0.),FRotator(0.,AIslandPilot::HallYaw,0.));
    const auto Hang=[&](USceneComponent* To,const TCHAR* Name) {
        auto* C=KitPiece(To,TEXT("Ride"),Name,FVector::ZeroVector,0.);
        if(C) C->SetAffectDistanceFieldLighting(true);
        return C;
    };
    for(int k=0;k<3;k++) H.Place[k]=Part<USceneComponent>(H.Root);
    // The hall stands on the quay, two metres above the water.
    for(int k=0;k<2;k++) H.Place[k]->SetRelativeLocation(FVector(0.,0.,AIslandPilot::HallFloor*100.));
    for(const TCHAR* Name:{TEXT("HallFloor"),TEXT("HallShell"),TEXT("HallThings"),TEXT("HallPane")}) Hang(H.Place[0],Name);
    H.Table=Hang(H.Place[0],TEXT("HallTable"));
    Hang(H.Place[1],TEXT("HangarFloor")); H.Roof=Hang(H.Place[1],TEXT("HangarShell")); Hang(H.Place[1],TEXT("HangarThings"));
    H.Pier=Hang(H.Place[2],TEXT("Quay"));
    // What stands there already: two cars on the lifts, and a small plane and a helicopter at the back of the hangar.
    const struct { const char* Id; int Where; FVector At; double Yaw; int Tint; } Guests[AIslandPilot::FHall::Visitors]={
        {"Kever",0,{13.6,-8.7,1.72},-.62*180./PI+180.,0x2f9be8},{"Porsche911",0,{13.6,8.7,1.76},.62*180./PI+180.,0xffc928},
        {"Cessna172",1,{21.,-13.5,0.},205.,0xf4f4f0},{"Ecureuil",1,{22.,13.,0.},150.,0xe82118}};
    for(int k=0;k<AIslandPilot::FHall::Visitors;k++) {
        const int Model=FindModel(Guests[k].Id);
        if(Model<1) continue;
        auto* Spot=Part<USceneComponent>(H.Place[Guests[k].Where]);
        Spot->SetRelativeLocationAndRotation(Point(Guests[k].At.X,Guests[k].At.Y,Guests[k].At.Z),FRotator(0.,Guests[k].Yaw,0.));
        BuildRig(H.Guest[k],Model,Spot);
        for(auto* Coat:H.Guest[k].Coat) if(Coat) Coat->SetVectorParameterValue(H.Guest[k].CoatParam,Pigment(Guests[k].Tint));
        for(TArray<USceneComponent*> Parts={Spot};Parts.Num();) { auto* Each=Parts.Pop(); if(auto* Shape=Cast<UPrimitiveComponent>(Each)) Shape->SetCustomPrimitiveDataFloat(7,1.f); Parts.Append(Each->GetAttachChildren()); }   // no snow in here (Tools/Sneeuw.py)
        H.Stand[k]=Spot;
    }
    H.Root->SetVisibility(false,true);
}
