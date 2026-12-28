// Free play, built by FIslandBuilder after the island itself: every model as a
// drivable rig, the sky showroom, the stunt park and everything to find or knock over.

UStaticMesh* FIslandBuilder::Scenery(const TCHAR* Name)
{
    // The loose things have better models now, with the same measures (Tools/stad/speelgoed.py).
    static const TCHAR* Better[][2]={{TEXT("SM_Bale"),TEXT("Baal")},{TEXT("SM_Crate"),TEXT("Krat")},{TEXT("SM_Barrel"),TEXT("Ton")},{TEXT("SM_Fuel"),TEXT("Vat")},{TEXT("SM_Cone"),TEXT("Pion")},{TEXT("SM_Bin"),TEXT("Kliko")}};
    for(const auto& Own:Better) if(!FCString::Strcmp(Name,Own[0])) {
        if(auto* Found=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Island/Stad/SM_StadToy%s.SM_StadToy%s"),Own[1],Own[1]))) return Found;
        if(&Own==&Better[3]) Name=TEXT("SM_Barrel");
    }
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Island/Scenery/%s.%s"),Name,Name));
    if(!Mesh) UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MISSING_MESH %s"),Name);
    return Mesh;
}

UMaterialInstanceDynamic* FIslandBuilder::Shine(int C)
{
    const int Key=C+(1<<27);
    if (auto* Cached=Materials.Find(Key)) return *Cached;
    auto* M=UMaterialInstanceDynamic::Create(Paint,Pawn);
    M->SetVectorParameterValue(TEXT("Tint"),Pigment(C));
    M->SetScalarParameterValue(TEXT("Roughness"),.2f);
    Materials.Add(Key,M);
    return M;
}

// Finish a mesh from its material slot names. C_rrggbb is a flat colour, G_ a glossy
// one and L_ glows. The fleet's named groups get the local finishes. An imported
// model keeps its own materials and only has its paint made tintable.
// Stars, hoops and arrows: glossy, with a light of their own (M_Jewel in Tools/Light.py).
UMaterialInstanceDynamic* FIslandBuilder::Jewel(int C)
{
    auto*& Kept=Jewels.FindOrAdd(C);
    if(!Kept) { Kept=UMaterialInstanceDynamic::Create(MaterialNamed(TEXT("Jewel")),Pawn); Kept->SetVectorParameterValue(TEXT("Tint"),Pigment(C)); }
    return Kept;
}

void FIslandBuilder::Dress(UMeshComponent* Model,AIslandPilot::FRig* Rig,int Tint,int Contrast,bool Imported)
{
    if(const auto* Solid=Cast<UStaticMeshComponent>(Model); Solid && Solid->GetStaticMesh() && Solid->GetStaticMesh()->GetName().StartsWith(TEXT("SM_StadToy"))) return;     // those wear their own
    const auto Slots=Model->GetMaterialSlotNames();
    UMaterialInstanceDynamic* Coat=nullptr;
    for(int i=0;i<Slots.Num();++i) {
        const FString Slot=Slots[i].ToString();
        if(Imported) {
            if(Rig && TakesPaint(Model,i,Slot))
                if(auto* Finish=Model->CreateDynamicMaterialInstance(i)) Rig->Coat.Add(Finish);
            continue;
        }
        if(Slot.Len()==8 && Slot[1]=='_') {
            const int C=FParse::HexNumber(*Slot.Mid(2));
            Model->SetMaterial(i,Slot[0]=='J'?Jewel(C):Slot[0]=='L'?Color(C,false):Slot[0]=='G'?Shine(C):Color(C));
            continue;
        }
        const bool Coated=Slot.StartsWith(TEXT("Auto")) || Slot.StartsWith(TEXT("Enamel"));
        const bool Rear=Slot.StartsWith(TEXT("Rear"));
        const bool Lens=Slot.StartsWith(TEXT("Lens"));
        const int C=Coated?Tint:
            Slot.StartsWith(TEXT("Pearl"))?0xe8e8e4:Slot.StartsWith(TEXT("Accent"))?Contrast:
            Slot.StartsWith(TEXT("Alloy"))?0x92979d:Rear?0x930c0d:Lens?0xeaf0ff:
            Slot.StartsWith(TEXT("Amber"))?0xe6861a:Slot.StartsWith(TEXT("Plate"))?0xeab33a:
            Slot.StartsWith(TEXT("Glass"))?0x122632:Slot.StartsWith(TEXT("Saddle"))?0xb28765:
            Slot.StartsWith(TEXT("Rubber"))||Slot.StartsWith(TEXT("Tire"))?0x181818:0x101114;
        UMaterialInstanceDynamic* Finish=Slot.StartsWith(TEXT("Alloy"))?Shine(C):Color(C,!Lens);
        if(Rig && Coated) {
            if(!Coat) {
                Coat=UMaterialInstanceDynamic::Create(Paint,Pawn);
                Coat->SetVectorParameterValue(TEXT("Tint"),Pigment(C));
                Coat->SetScalarParameterValue(TEXT("Roughness"),.21f);
                Rig->Coat.Add(Coat);
            }
            Finish=Coat;
        } else if(Coated) Finish=Shine(C);
        else if(Rig && Rear && !Rig->Tail) {
            Finish=UMaterialInstanceDynamic::Create(Light,Pawn);
            Finish->SetVectorParameterValue(TEXT("Tint"),FLinearColor(.24f,.003f,.003f));
            Rig->Tail=Finish;
        }
        Model->SetMaterial(i,Finish);
    }
}

UStaticMeshComponent* FIslandBuilder::Piece(USceneComponent* Parent,const TCHAR* Name,AIslandPilot::FRig* Rig,int Tint)
{
    auto* Mesh=Part<UStaticMeshComponent>(Parent);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetStaticMesh(Scenery(Name));
    Dress(Mesh,Rig,Tint);
    return Mesh;
}

UInstancedStaticMeshComponent* FIslandBuilder::Crowd(const TCHAR* Name,float Cull)
{
    auto* Group=Part<UInstancedStaticMeshComponent>();
    Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Group->SetStaticMesh(Scenery(Name));
    Dress(Group);
    if(Cull>0.f) Group->SetCullDistances(int32(Cull*.8f),int32(Cull));
    return Group;
}

void FIslandBuilder::BuildRig(AIslandPilot::FRig& R,int Index,USceneComponent* Parent)
{
    const Model& M=ModelAt(Index);
    const FString Look=M.look;
    R.Model=Index;
    R.Root=Part<USceneComponent>(Parent);
    R.Body=Part<USceneComponent>(R.Root);
    R.CoatParam=TEXT("Tint");
    double Roof=1.5;
    auto Hub=[&](int j,FVector At) {
        auto* H=Part<USceneComponent>(R.Root);
        H->SetRelativeLocation(At);
        R.Axle[j]=H;
        return H;
    };
    auto Spinner=[&](int k,FVector At,int Axis) {
        auto* S=Part<USceneComponent>(R.Body);
        S->SetRelativeLocation(At);
        R.Spin[k]=S; R.SpinAxis[k]=Axis;
        return S;
    };
    if(Look==TEXT("Sport")) {
        auto* Panels=Fit(R.Body,TEXT("/Game/Vehicles/SportsCar/SM_SportsCar.SM_SportsCar"));
        R.Tail=Panels->CreateDynamicMaterialInstance(0);
        R.bTailPower=true;
        if(auto* Finish=Panels->CreateDynamicMaterialInstance(1)) R.Coat.Add(Finish);
        R.CoatParam=TEXT("Paint Tint");
        Fit(R.Body,TEXT("/Game/Vehicles/SportsCar/SM_SportsCar_Glass.SM_SportsCar_Glass"));
        R.Rest=Pawn->RestOffsets[2];
        for(int j=0;j<4;j++) {
            auto* Wheel=Fit(Hub(j,Pawn->Wheels[2][j]->GetRelativeLocation()),
                TEXT("/Game/Vehicles/SportsCar/SM_SportsCar_Wheel.SM_SportsCar_Wheel"));
            Wheel->SetRelativeRotation(FRotator(0,j%2?180.:0.,0.));
        }
        Roof=1.15;
    } else if(Look==TEXT("Buggy")) {
        auto* Suspension=Part<USkeletalMeshComponent>(R.Body);
        Suspension->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Suspension->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Vehicles/OffroadCar/SKM_Offroad.SKM_Offroad")));
        auto* Shell=Fit(R.Body,TEXT("/Game/Vehicles/OffroadCar/SM_Offroad_Body.SM_Offroad_Body"));
        for(int i=0;i<Shell->GetNumMaterials();i++)
            if(auto* Finish=Shell->CreateDynamicMaterialInstance(i)) R.Coat.Add(Finish);
        R.CoatParam=TEXT("Paint Tint");
        R.Rest=Pawn->RestOffsets[0];
        for(int j=0;j<4;j++) {
            auto* Wheel=Fit(Hub(j,Pawn->Wheels[0][j]->GetRelativeLocation()),
                TEXT("/Game/Vehicles/OffroadCar/SM_Offroad_Tire.SM_Offroad_Tire"));
            Wheel->SetRelativeRotation(FRotator(0,j%2?180.:0.,0.));
        }
        R.Helm=Cockpit(R.Body,R.Rest);
        Roof=1.9;
    } else if(Look==TEXT("Rio") || Look==TEXT("Taxi")) {
        Piece(R.Body,TEXT("SM_Rio"),&R,M.paint);
        R.Rest=FVector(0,0,5.);
        for(int j=0;j<4;j++) {
            auto* Wheel=Piece(Hub(j,FVector(j<2?139.1:-127.,j%2?77.5:-77.5,36.26)),TEXT("SM_RioWheel"),nullptr,M.paint);
            Wheel->SetRelativeRotation(FRotator(0,j%2?180.:0.,0.));
        }
        if(Look==TEXT("Taxi")) {
            Moving(R.Body,Box,Ink,{-.23,0,1.503},{.4,.74,.072});
            Moving(R.Body,Box,0xffc845,{-.23,0,1.623},{.31,.68,.197},FRotator::ZeroRotator,false);
        }
        Roof=1.47;
    } else if(Look==TEXT("Suv") || Look==TEXT("Van") || Look==TEXT("Bus")) {
        const bool Bus=Look==TEXT("Bus"),Van=Look==TEXT("Van");
        Piece(R.Body,Bus?TEXT("SM_Bus"):Van?TEXT("SM_Courier"):TEXT("SM_Uplander"),&R,M.paint);
        R.Rest=FVector(0,0,Bus?9.:6.);
        for(int j=0;j<4;j++) {
            const double Axle=Bus?(j<2?2.74:-2.67):(j<2?1.:-1.)*(Van?1.79:1.49);
            const double Width=Bus?1.23:Van?1.:.93;
            auto* Wheel=Piece(Hub(j,Point(Axle,j%2?Width:-Width,Bus?.531:.418)),TEXT("SM_RoadWheel"));
            if(Bus) Wheel->SetRelativeScale3D(FVector(1.30));
        }
        Roof=Bus?3.2:Van?2.45:1.83;
        if(M.trick==Trick::Hose) {
            // A ladder and a water cannon turn the courier van into a fire engine.
            for(double S:{-1.,1.}) Moving(R.Body,Box,0xd8dadd,{-.6,S*.32,2.5},{3.6,.06,.08});
            for(int k=-4;k<=4;k++) Moving(R.Body,Box,0xd8dadd,{-.6+k*.4,0.,2.5},{.05,.64,.06});
            Moving(R.Body,Cylinder,0xf4c21c,{1.2,0.,2.52},{.2,.2,.3});
            Moving(R.Body,Cylinder,0x30353b,{1.55,0.,2.62},{.11,.11,.7},FRotator(-72.,0.,0.));
            Moving(R.Body,Box,0xf4f4f0,{0.,0.,1.25},{5.63,2.075,.22});
        } else if(M.trick==Trick::Siren) {
            Moving(R.Body,Box,0x1a56c4,{0.,0.,1.05},{4.83,1.975,.2});
            Moving(R.Body,Box,0xff5a14,{0.,0.,.84},{4.84,1.98,.1});
        }
    } else if(Look==TEXT("Plane")) {
        auto* Hull=Craft(R.Body,true);
        auto* Finish=UMaterialInstanceDynamic::Create(Paint,Pawn);
        Hull->SetMaterial(0,Finish);
        R.Coat.Add(Finish);
        auto* Prop=Spinner(0,Point(2.94,0.,1.52),2);
        for (double S:{-1.,1.}) {
            Moving(Prop,Box,Ink,{0.,0.,S*.73},{.077,.135,1.14});
            Moving(Prop,Box,White,{0.,0.,S*1.27},{.083,.141,.064});
            Moving(R.Body,Sphere,S<0?Red:0x45ff73,{.16,S*6.23,1.70},{.12,.13,.083},FRotator::ZeroRotator,false);
        }
        Roof=2.4;
    } else if(Look==TEXT("Liner")) {
        Piece(R.Body,TEXT("SM_Skybus"),&R,M.paint);
        Roof=3.;
    } else if(Look==TEXT("Balloon")) {
        Piece(R.Body,TEXT("SM_Aerostat"),&R,M.paint);
        Moving(R.Body,Sphere,0xffae2b,{0.,0.,3.7},{.44,.44,1.45},FRotator::ZeroRotator,false);
    } else if(Look==TEXT("Chopper")) {
        Piece(R.Body,TEXT("SM_Chopper"),&R,M.paint);
        Piece(Spinner(0,Point(0.,0.,2.62),1),TEXT("SM_ChopperRotor"));
        Piece(Spinner(1,Point(-5.45,.16,2.05),0),TEXT("SM_ChopperTail"));
        Roof=2.3;
    } else if(Look==TEXT("Boat")) {
        auto* Hull=Craft(R.Body,false);
        auto* Finish=UMaterialInstanceDynamic::Create(Paint,Pawn);
        Finish->SetScalarParameterValue(TEXT("Roughness"),.16f);
        Hull->SetMaterial(0,Finish);
        R.Coat.Add(Finish);
        R.Seat=Coxswain(R.Root,0x293544);
    } else if(Look==TEXT("Yacht")) {
        Piece(R.Body,TEXT("SM_Sundancer"),&R,M.paint);
    } else if(const auto Sort=Work::Of(M); Sort==Work::Digger || Sort==Work::Crane) {
        // A work machine of our own: Machine() below hangs everything on it but the wheels.
        if(Sort==Work::Crane) for(int j=0;j<6;j++) {
            auto* Wheel=KitPiece(Hub(j,Point(j<2?2.9:j<4?-3.:-1.55,j%2?1.06:-1.06,M.wheel)),TEXT("Ride"),TEXT("KraanWheel"),FVector::ZeroVector,j%2?0.:180.);
            (void)Wheel;
        }
    } else if(!FCStringAnsi::Strcmp(M.id,"Dinojeep")) {
        Safari(R,M);
    } else if(Look==TEXT("Wagen")) {
        Wagen(R,M);          // its own, or the one that it borrows (IslandStandIn.h)
    } else if(Look==TEXT("Kit") || Look==TEXT("Ferry") || Look==TEXT("Sail")) {
        Vessel(R,M);
    } else {
        // An imported model. Its parts sit beside each other under one folder.
        const FString Id=M.body?M.body:M.id;
        auto Part3=[&](const TCHAR* Suffix) {
            return VehiclePart(Id,Suffix);
        };
        auto Add=[&](USceneComponent* To,UStaticMesh* Mesh) {
            auto* C=Part<UStaticMeshComponent>(To);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            C->SetStaticMesh(Mesh);
            Dress(C,&R,M.paint,0,true);
            // The garbage lorry wears the cab of a red one: its bumper and wings get the green of its own body.
            if(!FCStringAnsi::Strcmp(M.id,"Vuilniswagen")) { const auto Names=C->GetMaterialSlotNames(); for(int k=0;k<Names.Num();k++) if(Names[k].ToString().StartsWith(TEXT("Paint2"))) if(auto* Green=C->CreateDynamicMaterialInstance(k)) Green->SetVectorParameterValue(TEXT("Tint"),Pigment(0x1c8f4a)); }
            return C;
        };
        const bool Bike=!FCStringAnsi::Strcmp(M.id,"Crossmotor");
        if(auto* Shell=Part3(Bike?TEXT("_Open"):TEXT(""))) {
            R.Shut[0]=Add(R.Body,Shell);
            Roof=Shell->GetBoundingBox().Max.Z*.01;
        } else UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MISSING_MODEL %s"),*Id);
        if(auto* Glass=Part3(TEXT("_Glass"))) { R.Shut[1]=Add(R.Body,Glass); R.Shut[1]->SetCastShadow(false); }
        Doors(R,M,Add);
        if(auto* Wheel=Part3(TEXT("_Wheel"))) {
            auto* Rear=Part3(TEXT("_WheelRear"));
            const int Count=M.thirdAxle!=0.?6:4;
            // A better body on a ride that was there before: the wheels stand where that body wants them, and the
            // ride goes on driving with the measures it always had.
            const Fitting* Fits=M.body && !M.shifts && !Work::Of(M)?FittingOf(M.body):nullptr;
            if(Fits && !Fits->Rolls()) Fits=nullptr;
            for(int j=0;j<Count;j+=Bike?2:1) {
                const bool Back=j>=2;
                const double X=j>=4?M.thirdAxle:Fits?Fits->axle[Back]:(j<2?.5:-.5)*M.wheelbase;
                const double Radius=Fits?Fits->round[Back]:Back && M.rearWheel>0.?M.rearWheel:M.wheel;
                const double Half=Fits?Fits->half[Back]:.5*M.track;
                auto* Tyre=Add(Hub(j,Point(X,(j%2?1.:-1.)*Half,Radius)),Back && Rear?Rear:Wheel);
                Tyre->SetRelativeRotation(FRotator(0,j%2?180.:0.,0.));
            }
        }
        // A ride in a borrowed body turns its rotors where that body has them.
        const Fitting* Hubs=M.body?FittingOf(M.body):nullptr;
        const double* Above=Hubs && Fitting::Has(Hubs->rotor)?Hubs->rotor:M.rotor;
        const double* Behind=Hubs && Fitting::Has(Hubs->fan)?Hubs->fan:M.tail;
        if(auto* Rotor=Part3(TEXT("_Rotor"))) Add(Spinner(0,Point(Above[0],Above[1],Above[2]),1),Rotor);
        else if(auto* Prop=Part3(TEXT("_Prop"))) {
            // One mesh for every engine. The table of the rides knows the first hub, the fittings know them all.
            const Fitting* Fits=FittingOf(TCHAR_TO_UTF8(*Id));
            const int Engines=Fits?FMath::Min(Fits->props,2):0;
            if(Engines<1) Add(Spinner(0,Point(M.rotor[0],M.rotor[1],M.rotor[2]),2),Prop);
            for(int k=0;k<Engines;k++) Add(Spinner(k,Point(Fits->prop[k][0],Fits->prop[k][1],Fits->prop[k][2]),2),Prop);
        }
        if(auto* Tail=Part3(TEXT("_TailRotor"))) Add(Spinner(1,Point(Behind[0],Behind[1],Behind[2]),0),Tail);
    }
    if(M.shifts && M.trick!=Trick::Gift) for(int k=0;k<2;k++) {
        // Each part is modelled for the right-hand side and mirrored for the left.
        const double D=k?1.:-1.;
        const auto Side=[&](const TCHAR* Name,USceneComponent* To,FVector At) {
            auto* C=Part<USceneComponent>(To);
            C->SetRelativeLocation(Point(At.X,At.Y*D,At.Z));
            auto* Mesh=Piece(C,Name,&R,M.paint);
            Mesh->SetRelativeScale3D(FVector(1.,D,1.));
            return C;
        };
        Side(TEXT("SM_FlyJet"),R.Body,{-1.38,.74,1.21});
        R.Wing[k]=Side(TEXT("SM_FlyWing"),R.Body,{-.12,.94,.5});
        R.Fan[k]=Side(TEXT("SM_FlyFan"),R.Wing[k],{.02,.62,.05});
        R.Float[k]=Side(TEXT("SM_FlyFloat"),R.Body,{.05,1.34,.06});
        for(int j=k;j<4;j+=2) if(R.Axle[j]) {
            R.Hub[j]=R.Axle[j]->GetRelativeLocation();
            R.Glow[j]=Part<USceneComponent>(R.Root);
            R.Glow[j]->SetRelativeLocation(R.Hub[j]);
            Piece(R.Glow[j],TEXT("SM_FlyGlow"));
            R.Glow[j]->SetVisibility(false,true);
        }
        R.Wing[k]->SetVisibility(false,true); R.Float[k]->SetVisibility(false,true);
    }
    if(Look==TEXT("Mod")) Perk(R,M);
    else if(!FCStringAnsi::Strcmp(M.id,"Taxi")) KitPiece(R.Body,TEXT("Ride"),TEXT("TaxiSign"),FVector(-.28,0.,1.76),0.,true);
    else if(!FCStringAnsi::Strcmp(M.id,"IJscowagen")) {
        R.Toy=Part<USceneComponent>(R.Body); R.Toy->SetRelativeLocation(Point(-.55,0.,2.40));
        KitPiece(R.Toy,TEXT("Ride"),TEXT("Cone"),FVector::ZeroVector,0.);
    } else if(!FCStringAnsi::Strcmp(M.id,"Watervliegtuig")) {
        R.Rest=FVector(0.,0.,52.); KitPiece(R.Body,TEXT("Ride"),TEXT("Floats"),{0.,0.,-.52},0.);
    }
    R.Body->SetRelativeLocation(R.Rest);
    Machine(R,M);
    // Imported emergency vehicles bring their own light bar. The glow is drawn over it.
    if((M.trick==Trick::Siren || M.trick==Trick::Hose) && Look!=TEXT("Mod")) {
        for(int k=0;k<2;k++) {
            // A helicopter carries its lights under the cabin, clear of the rotor.
            const FVector At=M.kind==Kind::Heli?FVector(.9,(k?.5:-.5)*M.width,.55):FVector(.25,(k?.42:-.42),Roof+.1);
            R.Beacon[k]=Moving(R.Body,Sphere,M.trick==Trick::Hose && k?0xff2a1a:0x1d6bff,
                At,{.3,.3,.24},FRotator::ZeroRotator,false);
            R.Beacon[k]->SetVisibility(false);
        }
    }
}

void FIslandBuilder::Garage()
{
    auto& G=Pawn->Game;
    Pawn->Stock.SetNum(ModelCount());
    // Group the shelf by family so left and right stay among similar rides.
    // The detailed imported models lead each family: they are what he comes for.
    for(Kind Family:{Kind::Car,Kind::Plane,Kind::Heli,Kind::Boat})
        for(int Group:{0,1,2})                                       // the detailed ones, the strange ones of round six, the old ones
            for(int i=1;i<ModelCount();i++) {
                const Model& Each=ModelAt(i);
                if(Each.garage && Each.kind==Family && AIslandPilot::ShelfGroup(Each)==Group) Pawn->Shelf.Add(i);
            }
    for(int i=1;i<ModelCount();i++) {
        BuildRig(Pawn->Stock[i],i,Pawn->Rides[island::Garage]);
        Pawn->Stock[i].Root->SetVisibility(false,true);
    }
    for(int i=0;i<ParkedCount;i++) {
        BuildRig(Pawn->Lots[i],G.model[Parked+i],Pawn->Rides[Parked+i]);
        Pawn->Operators[Parked+i]=Pawn->Lots[i].Seat;
        auto* Arrow=Piece(nullptr,TEXT("SM_Pointer"));
        Arrow->SetCastShadow(false);
        Arrow->SetCullDistance(26000.f);
        Pawn->Markers.Add(Arrow);
    }
    // The showroom floats high above the island, with the whole map as its backdrop.
    auto* Stage=Part<USceneComponent>();
    Stage->SetRelativeLocation(Point(0.,0.,2000.));
    Pawn->Stage=Stage;
    Moving(Stage,Cylinder,0x101a33,{0.,0.,-.62},{58.,58.,1.2});
    Moving(Stage,Cylinder,0xffd21f,{0.,0.,-.66},{60.,60.,1.2},FRotator::ZeroRotator,false);
    Moving(Stage,Cylinder,0x1c2c55,{0.,0.,-.6},{40.,40.,1.2});
    for(int i=0;i<36;i++) {
        const double A=i*PI/18.;
        Moving(Stage,Box,i%2?0xffffff:0x2ff2ff,{27.3*FMath::Cos(A),27.3*FMath::Sin(A),.02},{.5,1.7,.05},
            FRotator(0.,i*10.+90.,0.),false);
    }
    Stage->SetVisibility(false,true);
}

// A floating ramp for the boats: a deck on pontoons, with buoys leading in.
void FIslandBuilder::FloatingRamp(const Ramp& R)
{
    const double End=R.start+R.dir*R.run;
    const FRotator Along(0.,90.,0.);
    Beam({R.y,R.start,Afloat-.05},{R.y,End,Afloat+R.rise-.05},2.*R.half,0xf4f4f0,.2);
    for(double S:{-1.,1.}) {
        Beam({R.y+S*R.half,R.start,Afloat+.05},{R.y+S*R.half,End,Afloat+R.rise+.05},.35,0xff5a14,.5);
        Put(Cylinder,0xf4c21c,{R.y+S*(R.half-.6),(R.start+End)*.5,.05},{1.6,1.6,R.run*.92},FRotator(90.,90.,0.));
        for(int k=1;k<=3;k++) {
            const double Y=R.start-R.dir*k*16.;
            Put(Sphere,k%2?0xff5a14:0xf4f4f0,{R.y+S*(R.half+.7+k*.3),Y,.25},{1.1,1.1,1.1});
        }
    }
    for(int k=0;k<5;k++) {
        const double T=(k+.5)/5.;
        Put(Box,0x1d6bff,{R.y,R.start+R.dir*T*R.run,Afloat+T*R.rise+.07},{2.*R.half-.8,.5,.05},
            FRotator(0.,0.,-R.dir*FMath::RadiansToDegrees(FMath::Atan(R.rise/R.run))),false);
    }
    for(int k=0;k<4;k++) {
        const double T=(k+.6)/4.;
        Put(Box,0x8d9aa5,{R.y,R.start+R.dir*T*R.run,(Afloat+T*R.rise)*.5-.2},{2.*R.half-1.2,.4,T*R.rise+.4});
    }
}

void FIslandBuilder::StuntPark()
{
    auto& G=Pawn->Game;
    // A wide apron. Nothing else drives here. All numbers are those of the place where it stood before 27 December (at::PX, at::PY).
    Put(Box,Runway,{at::PX(-1078.2),at::PY(62.),2.955},{676.4,96.,.12});
    Put(Box,Road,{at::PX(-1078.2),at::PY(17.),2.95},{676.4,10.,.12});
    for(int i=1;i<=34;i++) {
        const double X=at::PX(-1425.)+i*20.;
        for(double Y:{at::PY(14.5),at::PY(109.5)}) Put(Box,i%2?0xf4f4f0:0xd81e1e,{X+10.,Y,3.12},{20.,1.,.28});
    }
    for(double Y:{at::PY(50.),at::PY(75.)}) for(int i=1;i<46;i++)
        Put(Box,White,{at::PX(-1420.)+i*15.,Y,3.022},{7.,.22,.02});
    // Gate arches with the park's name at both ends (the ones on tyres of KleedStunt, when they are there).
    if(!KitMesh(TEXT("Rail"),TEXT("EilStuntPoort"),true)) for(double X:{at::PX(-1414.),at::PX(-738.)}) {
        for(double Y:{at::PY(16.),at::PY(108.)}) Put(Cylinder,0xff5a14,{X,Y,8.},{1.3,1.3,10.});
        Put(Box,0x16233f,{X,at::PY(62.),13.6},{1.6,95.,3.2});
        Label(TEXT("S T U N T P A R K"),{X+(X<at::PX(-1000.)?.9:-.9),at::PY(62.),13.6},2.5,X<at::PX(-1000.)?0.:180.,0xffd21f);
    }
    int& Group=Formation;
    auto Pins=[&](double X,double Y,double Size,double Dir) {
        X=at::PX(X); Y=at::PY(Y);
        for(int Row=0;Row<4;Row++) for(int K=0;K<=Row;K++)
            G.AddProp(Toy::Pin,X+Dir*Row*.95*Size,Y+(K-Row*.5)*.95*Size,0.,Size,Group);
        ++Group;
    };
    auto Stack=[&](Toy Kind,double X,double Y,int Wide,int High,double Size,double Step) {
        X=at::PX(X); Y=at::PY(Y);
        for(int H=0;H<High;H++) for(int K=0;K<Wide;K++)
            G.AddProp(Kind,X+(H%2)*.12,Y+(K-(Wide-1)*.5)*Step,Kind==Toy::Box?((K*5+H*3)%7-3)*.008:(K+H)*.07,Size,Group,Ground+H*Size*(Kind==Toy::Tyre?.26:Kind==Toy::Barrel?.9:Kind==Toy::Bale?.84:1.));
        ++Group;
    };
    // Lane one: small ramp, a wall of boxes to burst through.
    Stack(Toy::Box,-1230.,38.,7,3,1.,1.05);
    Pins(-1150.,38.,1.6,1.);
    Stack(Toy::Box,-1160.,38.,5,3,1.,1.05);
    Pins(-1260.,38.,1.6,-1.);
    // Lane two: the medium ramp lands in a field of giant pins.
    Pins(-1195.,62.,2.6,1.);
    Stack(Toy::Barrel,-1120.,62.,6,2,1.3,.95);
    Stack(Toy::Tyre,-1010.,62.,8,4,1.5,1.3);
    // Lane three: the giant ramp over a row of buses, then a huge strike.
    for(int k=0;k<4;k++) {
        auto* Bus=Piece(nullptr,TEXT("SM_Bus"),nullptr,k%2?0xb82e1c:0x1d76ad);
        Bus->SetRelativeLocationAndRotation(Point(at::PX(-1238.)+k*3.4,at::PY(88.),Ground+.09),FRotator(0.,90.,0.));
        for(int j=0;j<4;j++) {
            auto* Wheel=Piece(Bus,TEXT("SM_RoadWheel"));
            Wheel->SetRelativeLocation(Point(j<2?2.74:-2.67,j%2?1.23:-1.23,.441));
            Wheel->SetRelativeScale3D(FVector(1.3));
        }
    }
    Wall(at::PX(-1233.),at::PY(88.),13.4,10.8,Ground+3.1);
    Pins(-1090.,88.,3.4,1.);
    Pins(-945.,88.,3.4,1.);
    Stack(Toy::Box,-880.,88.,9,3,1.25,1.31);
    // A cone slalom and loose toys along the south edge.
    for(int i=0;i<24;i++) G.AddProp(Toy::Cone,at::PX(-1400.)+i*13.,at::PY(24.)+(i%2?2.2:-2.2),0.,1.3);
    for(int i=0;i<10;i++) G.AddProp(Toy::Ball,at::PX(-980.)+i*6.,at::PY(96.)+3.*FMath::Sin(i*1.7),i*.8,1.5+.5*(i%3));
    for(int i=0;i<8;i++) G.AddProp(Toy::Bale,at::PX(-900.)+(i%4)*4.2,at::PY(40.)+(i/4)*3.2,(i%2)*.2,1.);
    Stack(Toy::Bale,-860.,62.,5,3,1.,1.4);
    Pins(-820.,88.,2.,1.);
    // Red barrels: hit one and they all go, one after the other.
    for(int Row=0;Row<3;Row++) for(int K=0;K<3;K++) G.AddBarrel(at::PX(-806.)+Row*1.1,at::PY(36.)+K*1.1);
    for(int Row=0;Row<2;Row++) for(int K=0;K<2;K++) G.AddBarrel(at::PX(-805.5)+Row*1.1,at::PY(36.5)+K*1.1,1.,Ground+.9);
    for(int k=0;k<4;k++) G.AddBarrel(at::PX(-797.)+k*7.5,at::PY(37.)+3.*FMath::Sin(k*1.4));
    Stack(Toy::Box,-788.,44.,4,2,1.,1.05);
    for(const Ramp& R:Ramps) if(!R.north && R.start>at::PX(-1430.) && R.start<at::PX(-740.) && R.y>at::PY(20.) && R.y<at::PY(110.)) {
        const double Lead=R.start-R.dir*46.;
        G.AddPickup(Item::Pad,Lead,R.y,Ground,R.dir>0.?0.:PI);
        G.AddPickup(Item::Ring,R.start+R.dir*(R.run+16.+R.rise*1.4),R.y,Ground+R.rise+5.+R.rise*.32,R.dir>0.?0.:PI);
        G.AddPickup(Item::Star,R.start+R.dir*(R.run+9.),R.y,Ground+R.rise+3.6);
    }
}

void FIslandBuilder::Pickups()
{
    auto& G=Pawn->Game;
    // A star on the ground, on whatever roof is there, or floating at a height.
    const auto Star=[&](double X,double Y,double Lift=1.3,bool Roof=true) {
        const double Base=Roof?G.Floor(X,Y,2000.):FMath::Max(Surface(X,Y),0.);
        G.AddPickup(Item::Star,X,Y,Base+Lift);
    };
    const auto Hoop=[&](double X,double Y,double Z,double Yaw) { G.AddPickup(Item::Ring,X,Y,Z,Yaw); };
    // The run-up before the airfield teaches collecting: a star straight ahead and one over the jump.
    Star(at::VX(-520.),JumpY);
    Star(at::VX(-378.),JumpY,24.,false);
    Star(at::VX(-300.),JumpY);
    Star(at::VX(-181.),at::VY(22.));
    Star(at::VX(120.),JumpY,34.,false);
    Star(at::VX(430.),JumpY);
    Star(PitchX,0.,1.4);
    Star(PitchX+49.,9.5,1.4);        // beside the goal and not before it: there the keeper stands
    Star(PitchX-49.,0.,1.4);
    Star(PitchX,30.,1.3);
    Star(at::SX(640.),at::SY(-30.));
    // Harbour, bridges and the three boat courses.
    Star(PierX,120.,1.5);
    Star(PierX+7.,300.,1.6,false);
    for(const Ramp& R:Ramps) if(R.base<=Afloat)
        G.AddPickup(Item::Star,R.y,R.start+R.dir*(R.run+11.),Afloat+R.rise+2.6);
    Star(PierX+7.,640.,1.6,false);
    Star(-388.,820.,1.6,false);
    Star(-410.,242.,1.4,false);
    for(const Lake& L:Lakes) {
        Star(L.x+7.,L.y,1.6,false);
        Star(L.x-L.rx*.49,L.y+L.ry*.18,2.,true);
        Star(L.x+L.rx*.6,L.y+L.ry*.2,1.6,false);
        Star(L.x-L.rx*.2,L.y-L.ry*.55,1.6,false);
    }
    Star(1209.,-90.,1.4,false);
    Star(1209.,-150.,1.6,false);
    Star(1190.,400.,1.6,false);
    Star(1150.,-420.,1.6,false);
    // The old jumps and the mountain road.
    Star(at::PX(-1010.),at::PY(0.),21.,false);
    // In the towns: above the water behind the ramp, where he flies through it.
    for(int k:{2,3}) { const Ramp& R=Ramps[k]; const double Along=R.start+R.dir*(R.run+16.),Up=R.base-Ground+R.rise+6.; if(R.north) Star(R.y,Along,Up,false); else Star(Along,R.y,Up,false); }
    // Seven along the mountain road, from the sea up to the winter village.
    const CountryRoad& Pass=RoadOf("pas");
    for(double Part:{.08,.22,.36,.5,.64,.78,.92}) { const Waypoint P=RoadAt(Pass,RoadLength(Pass)*Part); Star(P.x,P.y,1.4,false); }
    Star(10.,-347.,2.);
    Star(-175.,-300.,2.);
    Star(325.,313.,2.);
    Star(SummitX,SummitY,3.);
    for(const shape::Peak& Top2:shape::Peaks()) Star(Top2.x,Top2.y,3.);
    // High in the sky for the aircraft, and one for a long parachute drop.
    Star(at::VX(-181.),JumpY,160.,false);
    Star(300.,-600.,260.,false);
    Star(-1200.,900.,220.,false);
    Star(1900.,600.,240.,false);
    Star(0.,1500.,300.,false);
    Star(Lakes[0].x,Lakes[0].y,180.,false);
    // In the towns, on the squares and in the parks. Each star lands on whatever is built there.
    for(const wijk::Stek& S:{wijk::Place("oud/Kerkplein"),wijk::Place("oud/Vismarkt"),wijk::Place("oud/Burchtplein"),wijk::Place("oud/Stadspark"),wijk::Place("nieuw/Waterplein"),wijk::Place("nieuw/Kaapplein"),wijk::Place("nieuw/Havenplein"),wijk::Place("nieuw/Stadspark")}) Star(S.x,S.y);
    // The six tallest towers of each city carry a star for a helicopter or a parachute, and
    // the highest large flat roof is a helipad with a machine waiting on it.
    for(int Town:{wijk::OldTown,wijk::NewTown}) {
        TArray<const FTop*> Towers;
        for(const FTop& T:Tops) if(wijk::Planned(T.At.X,T.At.Y) && wijk::TownAt(T.At.X,T.At.Y)==Town && T.At.Z-Terrain(T.At.X,T.At.Y)>(Town==wijk::OldTown?9.:25.)) Towers.Add(&T);
        Towers.Sort([](const FTop& A,const FTop& B){ return A.At.Z>B.At.Z; });
        const FTop* Landing=nullptr;
        for(const FTop* T:Towers) if(!Landing && T->bFlat && T->Half>=7. && Town==wijk::NewTown) Landing=T;
        if(Landing) {
            const FVector P=Landing->At;
            Put(Box,0x8d9298,{P.X,P.Y,P.Z+.3},{16.,16.,.6});
            for(double S:{-1.,1.}) {
                Put(Box,0xf2c21c,{P.X+S*7.9,P.Y,P.Z+.5},{.25,16.,.28});
                Put(Box,0xf2c21c,{P.X,P.Y+S*7.9,P.Z+.5},{16.,.25,.28});
                for(double R:{-1.,1.}) {
                    Put(Sphere,0x35ff7a,{P.X+S*7.7,P.Y+R*7.7,P.Z+.75},{.42,.42,.42},FRotator::ZeroRotator,false);
                    Lantern({P.X+S*7.2,P.Y+R*7.2,P.Z+1.6},FLinearColor(.5f,1.f,.7f),120.,.25);
                }
            }
            Wall(P.X,P.Y,16.,16.,P.Z+.6);
            auto* Pad=Piece(nullptr,TEXT("SM_Helipad"));
            Pad->SetRelativeLocation(Point(P.X,P.Y,P.Z+.62));
            G.base[Parked+16]={P.X,P.Y,P.Z+.6,0.};
            G.AddPickup(Item::Star,P.X+6.,P.Y,P.Z+2.);
            UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_HELIPAD %.0f %.0f %.0f"),P.X,P.Y,P.Z);
        }
        int Placed=Landing?1:0;
        TArray<FVector2D> Used;
        if(Landing) Used.Add(FVector2D(Landing->At));
        for(const FTop* T:Towers) {
            bool Near=false;
            for(const auto& U:Used) Near|=FVector2D::Distance(U,FVector2D(T->At))<70.;
            if(Near) continue;
            Used.Add(FVector2D(T->At));
            G.AddPickup(Item::Star,T->At.X,T->At.Y,T->At.Z+1.4);
            if(++Placed==6) break;
        }
    }
    // Rings: a climbing line off the runway, a dive under the harbour bridge, gates
    // along the bridge sprint and the pass, and a slalom over the west lake.
    for(int i=0;i<7;i++) Hoop(at::VX(40.)+i*110.,JumpY+i*i*2.2,26.+i*13.,FMath::Atan2(4.4*i,110.));
    for(double Y:{205.,242.,290.,350.,420.}) Hoop(PierX+7.,Y,7.2,PI*.5);
    for(int i=0;i<6;i++) {
        const double X=960.+i*100.;
        Hoop(X,-90.,Crossing(X)+5.,0.);
    }
    for(int i=0;i<12;i++) {
        const CountryRoad& Up=RoadOf("pas"); double Turn=0.,Along=RoadLength(Up)*(i+.6)/12.6; if(const RoadSpan* In=RoadSpanAt(int(&Up-CountryRoads().data()),Along); In && In->look==2) Along=In->to+45.;      // not in a tunnel: the ring would stick through its roof (bruggen)
        const Waypoint P=RoadAt(Up,Along,&Turn);
        Hoop(P.x,P.y,P.z+5.,Turn);
    }
    for(int i=0;i<8;i++) {
        const double A=i*PI/4.;
        const double X=Lakes[0].x+420.*FMath::Cos(A),Y=Lakes[0].y+270.*FMath::Sin(A); Hoop(X,Y,FMath::Max(70.+30.*FMath::Sin(A*2.),Terrain(X,Y)+34.),A+PI*.5);
    }
    for(int i=0;i<8;i++) {
        const double A=i*PI/4.;
        const double X=Lakes[1].x+500.*FMath::Cos(A),Y=Lakes[1].y+300.*FMath::Sin(A); Hoop(X,Y,FMath::Max(90.+40.*FMath::Cos(A*2.),Terrain(X,Y)+34.),A+PI*.5);
    }
    // Boost pads on the long empty straights and the boat courses.
    G.AddPickup(Item::Pad,at::PX(-895.),at::PY(0.),Ground,PI);
    for(int k:{2,3}) { const Ramp& R=Ramps[k]; const double Along=R.start-R.dir*26.; G.AddPickup(Item::Pad,R.north?R.y:Along,R.north?Along:R.y,R.base,R.north?R.dir*PI*.5:R.dir>0.?0.:PI); }
    for(double Y:{250.,520.}) G.AddPickup(Item::Pad,PierX+7.,Y,Afloat,PI*.5);
    G.AddPickup(Item::Pad,PierX+12.,400.,Afloat,PI*.5);
    for(const Lake& L:Lakes) {
        const double Start=L.y-L.side*(L.ry-90.);
        G.AddPickup(Item::Pad,L.x+7.,Start+L.side*120.,Afloat,L.side*PI*.5);
        G.AddPickup(Item::Pad,L.x+19.,Start+L.side*150.,Afloat,L.side*PI*.5);
        G.AddPickup(Item::Pad,L.x+7.,Start+L.side*420.,Afloat,L.side*PI*.5);
    }
    // A course of rings through each of the cities: in the old one along the bay, up between the houses to the church and down again; in the
    // new one between the towers and round the water. Whoever keeps going gets them all in one go.
    struct FLeg { const char* Street; double From,To; };
    const auto Tour=[&](int Town,const TArray<FLeg>& Legs) {
        int Many=0;
        for(const FLeg& Leg:Legs) {
            // The longest piece with that name.
            const island::wijk::Street* S=nullptr; for(const auto& Each:wijk::Of(Town).streets) if(!FCStringAnsi::Strcmp(Each.name,Leg.Street) && (!S || Each.Length()>S->Length())) S=&Each;
            if(!S) { UE_LOG(LogTemp,Warning,TEXT("WESTHAVEN_WIJK no street %s for the rings"),UTF8_TO_TCHAR(Leg.Street)); continue; }
            const double Long=S->Length(),Way_=Leg.To>Leg.From?1.:-1.,Span=FMath::Abs(Leg.To-Leg.From)*Long; const int Rings_=FMath::Max(1,FMath::RoundToInt(Span/64.));
            for(int k=0;k<Rings_;k++) {
                const double Run=Leg.From*Long+Way_*Span*(k+.5)/Rings_,Yaw_=S->Yaw(Run); const Waypoint Q=S->At(Run);
                const double X=Q.x-Way_*S->half*.42*FMath::Sin(Yaw_),Y=Q.y+Way_*S->half*.42*FMath::Cos(Yaw_);
                Hoop(X,Y,Ground+Q.z+2.3,Way_>0.?Yaw_:Yaw_+PI); Many++;
            }
        }
        UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_WIJK a course of %d rings"),Many);
    };
    Tour(wijk::OldTown,{{"Kustweg",.92,.10},{"Zigzag",.06,.94},{"Kerkweg",.55,.06},{"Oosthelling",.42,.05}});
    Tour(wijk::NewTown,{{"Skylinelaan",.05,.95},{"Westkade",.12,.62},{"Oostlaan",.80,.10},{"Zonnelaan",.94,.08},{"Noordlaan",.36,.06}});
}

// Things to knock over with a run-up, in places where he passes anyway. They stand up again by themselves when he is away.
void FIslandBuilder::Heaps()
{
    auto& G=Pawn->Game;
    int& Group=Formation;
    const auto Level=[&](double X,double Y) { return G.Floor(X,Y,Surface(X,Y)+.5); };
    // Crates stand a hand apart, each turned a little, as somebody stacked them.
    const auto Pyramid=[&](double X,double Y,int Wide,double Size) {
        const double Z=Level(X,Y);
        for(int H=0;H<Wide;H++) for(int K=0;K<Wide-H;K++)
            G.AddProp(Toy::Box,X+(K-(Wide-H-1)*.5)*1.06*Size,Y,((K*5+H*3)%7-3)*.01,Size,Group,Z+H*Size);
        ++Group;
        Mark(X,Y,Wide*.6*Size+2.,3.,0.,3);
    };
    const auto Tower=[&](double X,double Y,int Wide,int Deep,int High,double Size) {
        const double Z=Level(X,Y);
        for(int H=0;H<High;H++) for(int K=0;K<Wide;K++) for(int J=0;J<Deep;J++)
            G.AddProp(Toy::Box,X+(K-(Wide-1)*.5)*1.05*Size,Y+(J-(Deep-1)*.5)*1.05*Size,((K*5+H*3+J*2)%7-3)*.01,Size,Group,Z+H*Size);
        ++Group;
        Mark(X,Y,Wide*.6*Size+2.,Deep*.6*Size+2.,0.,3);
    };
    const auto Dominoes=[&](double X,double Y,double Yaw,double Bend,int Count,double Size) {
        const double Step=1.3*Size;
        for(int i=0;i<Count;i++) {
            G.AddProp(Toy::Domino,X,Y,Yaw,Size,Group,Level(X,Y));
            Mark(X,Y,1.6*Size,1.6*Size,0.,3);
            Yaw+=Bend; X+=Step*FMath::Cos(Yaw); Y+=Step*FMath::Sin(Yaw);
        }
        ++Group;
    };
    // Behind the gap in the stands, a few seconds from where he starts.
    Pyramid(at::VX(-514.5),at::VY(38.),7,1.25);
    Dominoes(at::VX(-557.),at::VY(34.),0.,.03,20,1.2);
    {
        // Barrels that lie on a ramp: one push and they all come rolling down.
        const double X=at::VX(-536.),Y=at::VY(76.),Z=Level(X,Y),Run=12.,Rise=3.,Half=2.6;
        G.stairs.push_back({X,Y,Z,X+Run,Y,Z+Rise,Half});
        G.stairs.push_back({X+Run,Y,Z+Rise,X+Run+6.,Y,Z+Rise,Half});
        const double Steep=FMath::Atan2(Rise,Run),Long=FMath::Sqrt(Run*Run+Rise*Rise);
        Put(Box,Boards,{X+Run*.5,Y,Z+Rise*.5-.1},{Long,Half*2.,.2},FRotator(FMath::RadiansToDegrees(Steep),0.,0.));
        Put(Box,Straw,{X+Run+3.,Y,Z+Rise-.1},{6.,Half*2.,.2});
        // Closed with planks: nobody has to crawl out from under it. The sides are thin, so that
        // a ride can drive up without its nose hitting a filling.
        const auto Fence=[&](double Fx,double Fy,double HalfX,double HalfY,double Top) {
            Block Plank{Fx,Fy,HalfX,HalfY,Top};
            Plank.deck=true;
            G.walls.push_back(Plank);
        };
        for(int i=1;i<12;i++) for(double S:{-1.,1.}) Fence(X+i+.5,Y+S*(Half-.12),.5,.06,Z+i/Run*Rise-.04);
        for(double S:{-1.,1.}) Fence(X+Run+3.,Y+S*(Half-.12),3.,.06,Z+Rise-.04);
        Fence(X+Run+5.88,Y,.06,Half-.06,Z+Rise-.04);
        for(int i=2;i<36;i++) for(double S:{-1.,1.}) {
            const double At=X+.25+i*.5,High=FMath::Min(Rise,i*.5/Run*Rise)-.1;
            Put(Box,i%3?0x6b4423:0x7d5230,{At,Y+S*(Half-.12),Z+High*.5},{.46,.1,High});
        }
        for(int i=0;i<10;i++) Put(Box,i%3?0x6b4423:0x7d5230,{X+Run+5.88,Y+(i-4.5)*.5,Z+Rise*.5-.05},{.1,.46,Rise-.1});
        for(int i=0;i<7;i++) {
            const double At=X+3.+i*1.3,Size=1.4,Lift=.335*Size/FMath::Cos(Steep);
            const int Barrel=G.AddProp(Toy::Barrel,At,Y+(i%2?.55:-.55),0.,Size,Group,Z+(At-X)/Run*Rise+Lift-ToyMiddle(Toy::Barrel)*Size);
            G.Lay(Barrel,0.,PI*.5);
        }
        // And three big tyres on their tread, at the top.
        for(int i=0;i<3;i++) {
            const double Size=1.9;
            const int Tyre=G.AddProp(Toy::Tyre,X+Run+1.1+i*1.9,Y+(i-1)*.9,0.,Size,Group,Z+Rise+(.43-ToyMiddle(Toy::Tyre))*Size);
            G.Lay(Tyre,0.,PI*.5);
        }
        ++Group;
        Mark(X+Run*.5+3.,Y,12.,5.,0.,3);
    }
    // West of the ducks by the pier, beside the line of the boat race: crates that float half and
    // barrels that lie on the water.
    for(int i=0;i<7;i++) {
        const double X=-470.+i*7.3,Y=201.-(i*5)%13;
        if(Terrain(X,Y)>-1.) continue;
        const bool bWood=i%3!=2;
        const int Drifter=G.AddProp(bWood?Toy::Box:Toy::Barrel,X,Y,i*.9,bWood?1.3:1.4,-1,bWood?-.65:-.47);
        if(!bWood) G.Lay(Drifter,0.,PI*.5);
    }
    // In his own garden, beside the pitch.
    // Two slim towers, so that he can push them over on foot as well.
    Tower(-702.5,577.,2,1,6,1.);
    Tower(-697.5,577.,2,1,6,1.);
    Dominoes(-713.,589.,0.,-.02,14,.9);
    {
        const double X=-688.,Y=569.,Yaw=1.1,Size=1.3,Z=Level(X,Y);
        const int Board=G.AddSeesaw(X,Y,Yaw,Size);
        Put(Cylinder,BoardsRed,{X,Y,Z+.31*Size},{.5*Size,.5*Size,1.1*Size},FRotator(0.,FMath::RadiansToDegrees(Yaw),90.));
        const double Pitch=-FMath::Asin(.64*Size/(2.7*Size)),Out=2.1*Size;
        const int Crate=G.AddProp(Toy::Box,X+Out*FMath::Cos(Yaw),Y+Out*FMath::Sin(Yaw),Yaw,.8,-1,
            G.props[size_t(Board)].z+.07*Size+Out*FMath::Tan(Pitch)+(.07*Size+.4)/FMath::Cos(Pitch)-.4+.01);
        G.Lay(Crate,Pitch,0.);
        Mark(X,Y,6.,6.,0.,3);
    }
    {
        // The heavy ball on its chain, with a wall of crates behind it.
        const double X=BoomX-44.,Y=BoomY+38.,Z=Ground+.09,High=9.2;                     // out of the picture of the flat
        for(double S:{-1.,1.}) {
            Put(Box,Yellow,{X+S*6.,Y,Z+High*.5+.2},{.7,.9,High+.4});
            Put(Box,Ink,{X+S*6.,Y,Z+.4},{1.5,1.7,.8});
            Wall(X+S*6.,Y,.9,1.1,Z+High);
        }
        Put(Box,Yellow,{X,Y,Z+High+.35},{13.6,.8,.7});
        G.AddWrecker(X,Y,Z+High,6.6,1.1);
        Tower(X,Y+5.2,6,1,4,1.2);
    }
}

void FIslandBuilder::Playground()
{
    auto& G=Pawn->Game;
    StuntPark();
    for(const Ramp& R:Ramps) if(R.base<=Afloat) FloatingRamp(R);
    const auto Open=[&](double X,double Y,double Radius=1.,double Higher=.6) {
        const double H=Surface(X,Y);
        return H>2.6 && H<Ground+Higher && !G.Obstructed(X,Y,H+.4,Radius);
    };
    // The football waits on the centre spot. Beach balls and giant ducks float about.
    G.AddProp(Toy::Football,PitchX,0.,0.,1.);
    G.AddProp(Toy::Football,PitchX+41.5,0.,0.,Keeper::Size);        // and a small one on the penalty spot, for his feet (IslandKeeper.cpp)
    if(G.stadion.caged) G.AddProp(Toy::Football,Stadion::CageX,Stadion::CageY,0.,Keeper::Size);        // and one in the cage on the square of the stadium (IslandStadion.cpp)
    for(int i=0;i<7;i++) {
        const double X=PierX-34.+i*9.,Y=196.+14.*FMath::Sin(i*2.1);
        if(Terrain(X,Y)< -1.) G.AddProp(Toy::Duck,X,Y,i*1.3,1.+.35*(i%3),-1,.02);
    }
    for(const Lake& L:Lakes) for(int i=0;i<8;i++) {
        const double A=i*.8;
        const double X=L.x+26.+18.*FMath::Cos(A),Y=L.y-L.side*(L.ry-150.-i*24.);
        if(Terrain(X,Y)< -1.) G.AddProp(Toy::Duck,X,Y,A,1.2+.5*(i%2),-1,.02);
    }
    // Things to bump into beside the quiet roads: only where nothing else stands.
    int& Group=Formation;
    FRandomStream Dice(9021);
    for(int i=0;i<16;i++) {
        const double X=at::VX(-530.)+i*5.5,Y=JumpY+(i%2?9.5:-9.5);
        if(X<at::VX(-456.) && Open(X,Y)) G.AddProp(Toy::Cone,X,Y,0.,1.2);
    }
    for(int i=0;i<10;i++) for(int k=0;k<=i%4;k++) {
        const double X=at::VX(-300.)+i*52.,Y=at::VY(-34.)-k*1.1;
        if(Open(X,Y)) G.AddProp(i%2?Toy::Barrel:Toy::Box,X,Y,k*.3,1.,Group+i);
    }
    Group+=20;
    if(Open(at::SX(650.),at::SY(-30.),5.,1.4)) {
        for(int Row=0;Row<4;Row++) for(int K=0;K<=Row;K++)
            G.AddProp(Toy::Pin,at::SX(668.)+Row*1.5,at::SY(-30.)+(K-Row*.5)*1.5,0.,1.6,Group);
        ++Group;
    }
    // In the cities they stand along the bending boulevard, near the kerb.
    for(int Town:{wijk::OldTown,wijk::NewTown}) for(const auto& S:wijk::Of(Town).streets) if(S.way==(Town==wijk::OldTown?wijk::Way::Avenue:wijk::Way::Boulevard)) for(int i=0;i*46.+20.<S.Length();i++) for(double Side:{-1.,1.}) {
        const double Run=i*46.+20.,Yaw_=S.Yaw(Run); const Waypoint Q=S.At(Run);
        const double X=Q.x-Side*(S.half+1.4)*FMath::Sin(Yaw_),Y=Q.y+Side*(S.half+1.4)*FMath::Cos(Yaw_);
        if(!wijk::Driven(X,Y) && Surface(X,Y)>2.6 && !G.Obstructed(X,Y,Surface(X,Y)+.4,.7)) G.AddProp(i%3?Toy::Bin:Toy::Cone,X,Y,Dice.FRandRange(0.,6.28),1.,-1,Surface(X,Y));
    }
    for(int i=0;i<60;i++) {
        double Turn=0.; const CountryRoad& Over=RoadOf("pas"); const Waypoint P=RoadAt(Over,RoadLength(Over)*Dice.FRandRange(.05,.95),&Turn);
        const double X=P.x-FMath::Sin(Turn)*(i%2?9.:-9.),Y=P.y+FMath::Cos(Turn)*(i%2?9.:-9.);
        if(Surface(X,Y)>20. && !G.Obstructed(X,Y,Surface(X,Y)+.4,1.)) G.AddProp(Toy::Bale,X,Y,Dice.FRandRange(0.,3.),1.,-1,Surface(X,Y));
    }
    for(int i=0;i<10;i++) {
        const double X=PierX-26.+i*4.4,Y=92.+(i%3)*1.6;
        if(Open(X,Y)) G.AddProp(i%2?Toy::Ball:Toy::Box,X,Y,i*.7,1.);
    }
    Heaps();
    Pickups();
    // Small fires for the fire engine. One or two burn at a time.
    for(const FVector2D Spot:{FVector2D(at::VX(-398.),at::VY(-58.)),FVector2D(at::SX(648.),at::SY(44.)),FVector2D(at::PX(-1250.),at::PY(116.)),FVector2D(1800.,-62.),FVector2D(-380.,74.)}) {
        if(!Open(Spot.X,Spot.Y,2.,1.4)) continue;
        G.fires.push_back({Spot.X,Spot.Y,Surface(Spot.X,Spot.Y)});
        auto* Hearth=Piece(nullptr,TEXT("SM_Campfire"));
        Hearth->SetRelativeLocation(Point(Spot.X,Spot.Y,Surface(Spot.X,Spot.Y)));
        Hearth->SetRelativeScale3D(FVector(1.5));
        Pawn->Hearths.Add(Hearth);
    }
    for(int i=0;i<int(G.fires.size());i++) if(i%2) G.fires[i].heat=-20.-i*9.;
    G.Settle();

    const TCHAR* Shapes[]={TEXT("SM_Cone"),TEXT("SM_Crate"),TEXT("SM_Barrel"),TEXT("SM_BeachBall"),TEXT("SM_Pin"),
        TEXT("SM_Bale"),TEXT("SM_Bin"),TEXT("SM_Tyre"),TEXT("SM_Football"),TEXT("SM_Duck"),TEXT("SM_Fuel")};
    for(int k=0;k<int(Toy::Count);k++) {
        // The blocks and stones of the toy box, and the plank of its seesaw, have models of their own.
        const TCHAR* Built[]={TEXT("BrickRed"),TEXT("BrickYellow"),TEXT("BrickBlue"),TEXT("BrickGreen"),TEXT("DominoRed"),TEXT("DominoYellow"),TEXT("DominoGreen"),TEXT("DominoBlue"),TEXT("DominoPink")};
        if(k>=int(Toy::BrickRed) || k==int(Toy::Plank)) Pawn->ToyMesh[k]=KitRow(TEXT("Build"),k==int(Toy::Plank)?TEXT("Plank"):Built[k-int(Toy::BrickRed)],520.f);
        if(k==int(Toy::Football)) Pawn->ToyMesh[k]=KitRow(TEXT("Plek"),TEXT("Bal"));
        if(Pawn->ToyMesh[k]) {}
        else if(k<int(Toy::Domino)) Pawn->ToyMesh[k]=Crowd(Shapes[k],k==int(Toy::Football)?0.f:52000.f);
        else {
            // A block, a plank and a ball need no model of their own.
            auto* Blocks=Part<UInstancedStaticMeshComponent>();
            Blocks->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Blocks->SetStaticMesh(Meshes[k==int(Toy::Wrecker)?Sphere:Box]);
            Blocks->SetMaterial(0,k==int(Toy::Domino)?Shine(0xffb31a):k==int(Toy::Plank)?static_cast<UMaterialInterface*>(Color(Straw)):Shine(0x2a2d31));
            Blocks->SetCullDistances(42000,52000);
            Pawn->ToyMesh[k]=Blocks;
        }
        Pawn->ToyMesh[k]->SetHasPerInstancePrevTransforms(true);
    }
    Redden(Pawn->ToyMesh[int(Toy::Fuel)]);
    Pawn->GuiseWhite=Shine(0xf4f6fa);                    // the eyes of a crate: hide and seek (IslandSamenPretShow.cpp)
    for(const Prop& Item:G.props) {
        const FTransform At=AIslandPilot::ToyPlace(Item);
        Pawn->ToySlot.Add(Pawn->ToyMesh[int(Item.kind)]->AddInstance(At));
        auto& Shown=Pawn->ToyShown.AddDefaulted_GetRef();
        Shown.Was=At; Shown.bMoving=true;
    }
    for(const auto& H:G.hooks) if(H.length>0.) {
        auto* Chain=Part<UStaticMeshComponent>();
        Chain->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Chain->SetStaticMesh(Meshes[Cylinder]);
        Chain->SetMaterial(0,Shine(0x2a2d31));
        Pawn->Chains.Add(Chain);
    }
    Pawn->PickupMesh[0]=Crowd(TEXT("SM_Treasure"));
    Pawn->PickupMesh[1]=Crowd(TEXT("SM_Hoop"));
    Pawn->PickupMesh[2]=Crowd(TEXT("SM_Pad"));
    for(auto* Mesh:Pawn->PickupMesh) Mesh->SetCastShadow(false);
    for(const Pickup& Item:G.pickups) {
        const double Size=Item.kind==Item::Ring?(Item.z-G.Floor(Item.x,Item.y,Item.z)>20.?1.55:.86):1.;
        Pawn->PickupSlot.Add(Pawn->PickupMesh[int(Item.kind)]->AddInstance(
            FTransform(FRotator(0.,FMath::RadiansToDegrees(Item.yaw),0.),Point(Item.x,Item.y,Item.z+(Item.kind==Item::Pad?.06:0.)),FVector(Size))));
        Pawn->PickupShown.Add(1);
        Pawn->PickupSize.Add(float(Size));
    }
    Pawn->Canopy=Piece(Pawn->Rides[Foot],TEXT("SM_Chute"));
    Pawn->Canopy->SetVisibility(false);
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_PLAY %d stars, %d pickups, %d toys, %d fires, %d models"),
        G.starTotal,int(G.pickups.size()),int(G.props.size()),int(G.fires.size()),ModelCount());
}

// Homes for the three emergency services, and the cast of their calls.
void FIslandBuilder::Services()
{
    Pawn->ShowLoading(.24);
    auto& G=Pawn->Game;
    // The fire station: a brick hall with three doors, a hose tower and a yard that opens onto the road.
    {
        const double X=StationX+6.,Y=StationY-20.;
        Put(Box,Concrete,{StationX,StationY-.5,2.94},{62.,23.,.16});
        Put(Box,Concrete,{StationX-24.,StationY+15.5,2.94},{12.,10.,.16});
        for(double S:{-1.,1.}) Put(Box,Yellow,{StationX,StationY-.5+S*11.3,3.03},{62.,.22,.02});
        // The station with real doors (IslandGevel.inl); the box below only when its model is not there.
        if(!Gevel("gevel/Brandweer",{X,Y+8.},HALF_PI,Ground)) {
        Solid(0xa3362a,X,Y,Ground,32.,16.,8.4);
        Put(Box,0xe9e6dc,{X,Y,Ground+8.65},{32.8,16.8,.5});
        Put(Box,0x3a4046,{X,Y,Ground+8.96},{31.,15.,.2});
        for(int i=-1;i<=1;i++) {
            const double DX=X+i*9.6;
            Put(Box,0xf2f0ea,{DX,Y+8.02,Ground+2.9},{7.4,.16,5.8});
            for(int k=0;k<4;k++) Put(Box,0xc3c8cc,{DX,Y+8.12,Ground+.9+k*1.4},{7.2,.05,.06});
            for(int k=-1;k<=1;k++) Put(Box,Pane,{DX+k*2.2,Y+8.13,Ground+4.35},{1.5,.05,.9});
            Put(Box,0xd9261c,{DX,Y+8.1,Ground+6.05},{7.8,.14,.32});
        }
        Label(TEXT("BRANDWEER"),{X,Y+8.3,Ground+7.35},1.25,90.,0xfff4d6);
        Solid(0x9a3026,X+19.,Y-1.,Ground,5.,5.,17.);
        Put(Box,0xe9e6dc,{X+19.,Y-1.,Ground+17.2},{5.8,5.8,.4});
        for(int k=0;k<4;k++) Put(Box,Pane,{X+19.,Y+1.53,Ground+4.+k*3.4},{1.6,.06,1.8});
        Put(Sphere,0xff3b1f,{X+19.,Y-1.,Ground+18.1},{.9,.9,.9},FRotator::ZeroRotator,false);
        }
        // Hose reels and a row of cones make it a working yard.
        for(int k=0;k<3;k++) {
            Put(Cylinder,0xd9261c,{X-13.+k*1.6,Y+8.9,Ground+.55},{1.1,1.1,.5},FRotator(0.,0.,90.));
            Put(Cylinder,0xf2c21c,{X-13.+k*1.6,Y+8.9,Ground+.55},{.5,.5,.56},FRotator(0.,0.,90.));
        }
    }
    // The hospital and its landing place are drawn with the houses (IslandWest.inl). Here the bay of the ambulance: a white box with a red
    // cross painted on the street.
    {
        constexpr wijk::Stek Bay=wijk::Place("ziekenhuis"); const wijkplan::FTurned F=wijkplan::Named(Bay,.012);
        // The street slopes there: the paint lies along it, or one end hangs in the air.
        const auto Rise=[&](double U,double V) { const FVector A=F(U,V),B=F(-U,-V); return FVector(A.X-B.X,A.Y-B.Y,FMath::Clamp(Surface(A.X,A.Y)-Surface(B.X,B.Y),-1.2,1.2)); };
        const FRotator Lies=FRotationMatrix::MakeFromXY(Rise(4.6,0.),Rise(0.,2.)).Rotator();
        Put(Box,0xf4f4f0,F(0.,0.),{9.6,4.4,.02},Lies);
        Put(Box,0xe02020,F(0.,0.,.008),{3.4,1.,.02},Lies,false);
        Put(Box,0xe02020,F(0.,0.,.008),{1.,3.4,.02},Lies,false);
    }

    auto& C=Pawn->Callout;
    const auto Hidden=[](USceneComponent* Obj) { Obj->SetVisibility(false,true); return Obj; };
    // Somebody to find, to help or to bring home: his place here, he himself comes with the people of the town (CrewCalls).
    C.Person=Hidden(Part<USceneComponent>());
    C.Duck=Hidden(Piece(nullptr,TEXT("SM_Duck")));
    C.Football=Hidden(Piece(nullptr,TEXT("SM_Football")));
    C.BeachBall=Hidden(Piece(nullptr,TEXT("SM_BeachBall")));
    C.Bin=Hidden(Piece(nullptr,TEXT("SM_Bin")));
    C.Camp=Hidden(Piece(nullptr,TEXT("SM_Campfire")));
    {
        auto* Stack=Part<USceneComponent>();
        for(int k=0;k<3;k++) {
            auto* Bale=Piece(Stack,TEXT("SM_Bale"));
            Bale->SetRelativeLocationAndRotation(Point(k==2?0.:k?1.2:-1.2,k==2?.1:0.,k==2?1.05:0.),FRotator(0.,k*23.,0.));
        }
        C.Bales=Hidden(Stack);
    }
    C.Balloon=Hidden(Piece(nullptr,TEXT("SM_Aerostat")));
    {
        // The runaway toy: the kart, a third of its size.
        auto* Root=Part<USceneComponent>();
        if(auto* Small=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Island/Mods/Kart/SM_Kart_Low.SM_Kart_Low"))) {
            auto* Body=Part<UStaticMeshComponent>(Root);
            Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Body->SetStaticMesh(Small);
        } else {
            Moving(Root,Box,0xe82118,{0.,0.,.32},{2.4,1.2,.4});
            for(int j=0;j<4;j++) Moving(Root,Cylinder,Ink,{j<2?.8:-.8,j%2?.7:-.7,.22},{.44,.44,.3},FRotator(0.,0.,90.));
        }
        Moving(Root,Sphere,0xffe14a,{-.9,0.,1.25},{.34,.34,.34},FRotator::ZeroRotator,false);
        Moving(Root,Cylinder,0xd8dadd,{-.9,0.,.75},{.04,.04,1.});
        Root->SetRelativeScale3D(FVector(.62));
        C.Toycar=Hidden(Root);
    }
    {
        // A small tree with something stuck in its crown, for the ladder.
        auto* Root=Part<USceneComponent>();
        Moving(Root,Cylinder,0x7a5a3c,{0.,0.,2.6},{.55,.55,5.2});
        for(int k=0;k<4;k++)
            Moving(Root,Sphere,k%2?0x3f8a36:0x4c9c3e,{k==3?0.:(k-1)*1.5,k==3?0.:(k%2?.9:-.7),k==3?7.4:6.},{3.6,3.6,3.});
        C.TreeTop=Hidden(Root);
    }
    {
        auto* Root=Part<USceneComponent>();
        Moving(Root,Cylinder,0xff6a13,{0.,0.,.14},{3.,3.,.34});
        Moving(Root,Cylinder,0x2a2f36,{0.,0.,.2},{2.1,2.1,.3});
        C.Raft=Hidden(Root);
    }
    C.Line=Hidden(Moving(nullptr,Box,0xf2f2f2,{0.,0.,0.},{.05,.05,1.}));
    constexpr int Lights[4]={0xffffff,0x2f7dff,0xff5a1f,0x35e07a};
    for(int k=1;k<4;k++) C.Beam[k]=Hidden(Moving(nullptr,Cylinder,Lights[k],{0.,0.,0.},{1.1,1.1,150.},FRotator::ZeroRotator,false));
    C.Arrow=Hidden(Piece(nullptr,TEXT("SM_Pointer")));
    CastChecked<UStaticMeshComponent>(C.Arrow)->SetCastShadow(false);
}
