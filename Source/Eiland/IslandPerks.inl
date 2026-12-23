// What makes a ride more than a body on wheels: doors with hinges, and the things that belong to one ride alone.
// Called by BuildRig, moved by IslandPerks.cpp. Included by IslandWorld.cpp.
template<class FAdd> void FIslandBuilder::Doors(AIslandPilot::FRig& R,const Model& M,FAdd& Add)
{
    const FString Id=M.body?M.body:M.id;
    const Fitting* Fits=M.kind==Kind::Car && !M.shifts?FittingOf(TCHAR_TO_UTF8(*Id)):nullptr;
    if(!Fits || Fits->opens<1 || !Fitting::Has(Fits->left)) return;
    UStaticMesh* Rest=VehiclePart(Id,TEXT("_Open"));
    if(!Rest) return;
    const auto Hide=[](UStaticMeshComponent* C) { C->SetHiddenInGame(true); return C; };
    R.Ajar[0]=Hide(Add(R.Body,Rest));
    if(auto* Glass=VehiclePart(Id,TEXT("_OpenGlass"))) { R.Ajar[1]=Hide(Add(R.Body,Glass)); R.Ajar[1]->SetCastShadow(false); }
    for(int k=0;k<2;k++) {
        const double (&Hinge)[3]=k?Fits->right:Fits->left;
        if(!Fitting::Has(Hinge)) continue;
        R.Door[k]=Part<USceneComponent>(R.Body);
        R.Door[k]->SetRelativeLocation(Point(Hinge[0],Hinge[1],Hinge[2]));
        if(auto* Leaf=VehiclePart(Id,k?TEXT("_DoorR"):TEXT("_DoorL"))) Hide(Add(R.Door[k],Leaf));
        if(auto* Window=VehiclePart(Id,k?TEXT("_DoorRGlass"):TEXT("_DoorLGlass"))) Hide(Add(R.Door[k],Window))->SetCastShadow(false);
    }
}

void FIslandBuilder::Perk(AIslandPilot::FRig& R,const Model& M)
{
    const auto Is=[&](const char* Id) { return !FCStringAnsi::Strcmp(M.id,Id); };
    const FString Id=M.body?M.body:M.id;
    // The red one of the picture on the box: two yellow stripes from nose to tail.
    if(Is("Sport")) {
        // The model has black bands of its own over the same place, in its second paint. The doors have none: they are
        // measured from their hinge.
        TArray<USceneComponent*> Under;
        R.Body->GetChildrenComponents(true,Under);
        for(auto* Each:Under) if(auto* Shape=Cast<UStaticMeshComponent>(Each); Shape && Shape->GetAttachParent()!=R.Door[0] && Shape->GetAttachParent()!=R.Door[1]) {
            const TArray<FName> Slots=Shape->GetMaterialSlotNames();
            for(int i=0;i<Slots.Num();i++) if(Slots[i].ToString().StartsWith(TEXT("Paint")))
                if(auto* Coat=Shape->CreateDynamicMaterialInstance(i)) Coat->SetScalarParameterValue(TEXT("Stripe"),1.f);
        }
    }
    if(Is("IJscowagen")) {
        // Our own van of ice cream (Tools/ritten/build.py): drops of melted ice, a hatch with an awning and a cone that nods.
        KitPiece(R.Body,TEXT("Ride"),TEXT("Dress"),FVector::ZeroVector,0.);
        KitPiece(R.Body,TEXT("Ride"),TEXT("Hatch"),FVector::ZeroVector,0.);
        R.Toy=Part<USceneComponent>(R.Body);
        R.Toy->SetRelativeLocation(Point(-.55,0.,2.13));
        KitPiece(R.Toy,TEXT("Ride"),TEXT("Cone"),FVector::ZeroVector,0.);
    } else if(Is("Watervliegtuig")) {
        // A plane on floats: they stand on the ground, the plane half a metre above it.
        R.Rest=FVector(0.,0.,52.);
        KitPiece(R.Body,TEXT("Ride"),TEXT("Floats"),{0.,0.,-.52},0.);
    } else if(Is("Crossmotor")) {
        // The fork turns about the head of the frame.
        if(auto* Steer=VehiclePart(Id,TEXT("_Steer"))) {
            const Fitting* Fits=FittingOf(TCHAR_TO_UTF8(*Id));
            const FVector Head(.42,0.,.95), Hinge=Fits?FVector(Fits->steer[0],Fits->steer[1],Fits->steer[2]):FVector::ZeroVector;
            R.Fork=Part<USceneComponent>(R.Body);
            R.Fork->SetRelativeLocation(Head*100.);
            auto* C=Part<UStaticMeshComponent>(R.Fork);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            C->SetStaticMesh(Steer);
            C->SetRelativeLocation((Hinge-Head)*100.);
            Dress(C,&R,M.paint,0,true);
        }
    }
    // The sign on the roof of a taxi (IslandWorld.cpp gives the taxis in the street the same one).
    if(Is("Taxi")) KitPiece(R.Body,TEXT("Ride"),TEXT("TaxiSign"),FVector(-.28,0.,1.368),0.,true);
    // What the eye makes of a rim that turns fast (Tools/ritten/extra.py, blur): a plate over the outside of each wheel.
    if(const Fitting* Fits=M.kind==Kind::Car && !M.shifts?FittingOf(M.body?M.body:M.id):nullptr; Fits && Fits->Rolls() && !Is("Crossmotor")) for(int j=0;j<4;j++) if(R.Axle[j]) {
        double Wide=0.;
        for(USceneComponent* Each:R.Axle[j]->GetAttachChildren()) if(auto* Shape=Cast<UStaticMeshComponent>(Each); Shape && Shape->GetStaticMesh()) {
            const FBox Tyre=Shape->GetStaticMesh()->GetBoundingBox();
            Wide=Shape->GetRelativeRotation().Yaw>90. || Shape->GetRelativeRotation().Yaw<-90.?-Tyre.Min.Y:Tyre.Max.Y;
            if(!(j%2)) Wide=Shape->GetRelativeRotation().Yaw>90. || Shape->GetRelativeRotation().Yaw<-90.?Tyre.Max.Y:-Tyre.Min.Y;
        }
        auto* Plate=Wide>1.?KitPiece(R.Axle[j],TEXT("Ride"),TEXT("Blur"),FVector(0.,(j%2?1.:-1.)*(Wide*.01-.006),0.),0.,true):nullptr;
        if(!Plate) continue;
        const double Rim=Fits->round[j>=2]*.70;
        Plate->SetRelativeScale3D(FVector(Rim,1.,Rim));
        Plate->SetCastShadow(false); Plate->SetHiddenInGame(true);
        R.Smear[j]=Plate;
    }
    // The haze of a propeller at speed (Tools/ritten/hall.py, Disc): a disc of a metre, made as big as the blades.
    if(M.kind==Kind::Plane || M.kind==Kind::Heli) for(int k=0;k<2;k++) if(auto* Hub=R.Spin[k]) {
        FBoxSphereBounds Blades(ForceInit);
        for(USceneComponent* Each:Hub->GetAttachChildren()) if(auto* Shape=Cast<UStaticMeshComponent>(Each); Shape && Shape->GetStaticMesh()) Blades=Shape->GetStaticMesh()->GetBounds();
        const double Radius=FMath::Max3(Blades.BoxExtent.X,Blades.BoxExtent.Y,Blades.BoxExtent.Z)*.01;
        if(Radius<.2) continue;
        auto* Disc=KitPiece(R.Body,TEXT("Ride"),TEXT("Disc"),Hub->GetRelativeLocation()*.01,0.,true);
        if(!Disc) continue;
        Disc->SetRelativeScale3D(FVector(1.,Radius,Radius));
        if(R.SpinAxis[k]==1) Disc->SetRelativeRotation(FRotator(90.,0.,0.));
        else if(R.SpinAxis[k]==0) Disc->SetRelativeRotation(FRotator(0.,90.,0.));
        Disc->SetCastShadow(false); Disc->SetHiddenInGame(true);
        R.Haze[k]=Disc;
    }
}

// A boat of our own making (Tools/ritten): a hull in the lacquer of the garage, and everything else on it in its own colours.
UMaterialInstanceDynamic* FIslandBuilder::Keel(USceneComponent* Parent,const TCHAR* Name,int Tint,float Cull)
{
    UMaterialInstanceDynamic* Coat=nullptr;
    for(const TCHAR* Which:{TEXT("Hull"),TEXT("Trim")}) {
        auto* One=KitPiece(Parent,TEXT("Ride"),*(FString(Name)+Which),FVector::ZeroVector,0.);
        if(!One) return nullptr;
        if(Cull>0.f) One->SetCullDistance(Cull);
        if(Coat) break;
        if(auto* Lacquer=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Island/Mods/M_ModPaint.M_ModPaint"))) {
            Coat=UMaterialInstanceDynamic::Create(Lacquer,Pawn);
            Coat->SetVectorParameterValue(TEXT("Tint"),Pigment(Tint));
            One->SetMaterial(0,Coat);
        }
    }
    return Coat;
}

// The submarine with the window as big as its nose, the sailing yacht and the ferry.
void FIslandBuilder::Vessel(AIslandPilot::FRig& R,const Model& M)
{
    if(M.trick==Trick::Gift) {
        // The sleigh of the Kerstman (Tools/kerst/slee.py): two pairs of reindeer, and the one with the red nose in front.
        KitPiece(R.Body,TEXT("Kerst"),TEXT("Slee"),FVector::ZeroVector,0.);
        static const double Team[5][2]={{-.42,.46},{-.42,-.46},{1.52,.44},{1.52,-.44},{3.36,0.}};
        for(int k=0;k<5;k++) {
            auto* Deer=KitPiece(R.Body,TEXT("Kerst"),TEXT("Rendier"),FVector(Team[k][0],Team[k][1],0.),0.);
            if(!Deer) continue;
            Deer->SetDefaultCustomPrimitiveDataFloat(0,0.f); Deer->SetDefaultCustomPrimitiveDataFloat(1,k==4?.5f:.19f*k);
            if(auto* Nose=KitPiece(Deer,TEXT("Kerst"),k==4?TEXT("NeusRood"):TEXT("NeusBruin"),FVector(1.205,0.,1.38),0.)) Nose->SetCastShadow(false);
            R.Deer[k]=Deer;
        }
        return;
    }
    const bool Sails=!FCStringAnsi::Strcmp(M.id,"Sail"),Ferries=!FCStringAnsi::Strcmp(M.id,"Ferry");
    if(auto* Coat=Keel(R.Body,Sails?TEXT("Sail"):Ferries?TEXT("Ferry"):TEXT("Sub"),M.paint)) R.Coat.Add(Coat);
    if(Ferries) if(auto* Glass=KitPiece(R.Body,TEXT("Ride"),TEXT("FerryPane"),FVector::ZeroVector,0.)) Glass->SetCastShadow(false);
    if(Ferries) {                                    // a crate before the wheel of the big ship, to see over it (IslandSeats.inl)
        Moving(R.Body,Box,0xb07a42,FVector(6.93,0.,5.03),{.56,.70,.12});
        for(const double Side:{-.24,0.,.24}) Moving(R.Body,Box,0xc99257,FVector(6.93,Side,5.08),{.57,.20,.03});
    }
    if(Sails || Ferries) return;
    if(auto* Dome=KitPiece(R.Body,TEXT("Ride"),TEXT("SubDome"),FVector::ZeroVector,0.)) Dome->SetCastShadow(false);
    auto* Hub=Part<USceneComponent>(R.Body);
    Hub->SetRelativeLocation(Point(-3.10,0.,.35));
    R.Spin[0]=Hub; R.SpinAxis[0]=2;
    KitPiece(Hub,TEXT("Ride"),TEXT("SubProp"),FVector::ZeroVector,0.);
}
