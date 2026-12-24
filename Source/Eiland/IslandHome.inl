// His own house and the biggest cruise ship in the world: the models, the doors, the lamps, the
// water in the pools and whatever stands around them. Part of IslandWorld.cpp. What it does while
// he plays is in IslandHome.cpp. The plans come from Tools/house and Tools/ship.

static const Nook* NookNamed(const Inside& Plan,const char* Id)
{
    for(int i=0;i<Plan.nookCount;i++) if(!FCStringAnsi::Strcmp(Plan.nooks[i].id,Id)) return Plan.nooks+i;
    return nullptr;
}

void FIslandBuilder::Furnish(const Inside& Plan,const TCHAR* Folder)
{
    Pawn->Game.Furnish(Plan);
    auto& Home=Pawn->Homes.AddDefaulted_GetRef();
    Home.Plan=&Plan;
    Home.Plot=FBox2D(ForceInit);
    const FVector Base(Plan.x,Plan.y,Plan.z);
    // What sails when the cruise ship sails; the quay, the terminal and the gangway stay.
    const bool bLiner=!FCStringAnsi::Strcmp(Plan.id,"schip");
    const auto Deck=[&](const FString& Id,double X,double Z) -> USceneComponent* {
        if(!bLiner || Id.Contains(TEXT("Quay")) || Id.Contains(TEXT("Terminal")) || Id.Contains(TEXT("Gangway")) || (X>24.2 && Z<19.)) return nullptr;
        if(!Pawn->Dek) { Pawn->Dek=NewObject<USceneComponent>(Pawn); Pawn->Dek->SetupAttachment(Pawn->GetRootComponent()); Pawn->Dek->SetMobility(EComponentMobility::Movable); Pawn->Dek->RegisterComponent(); }
        return Pawn->Dek;
    };
    const auto Load=[&](const char* Name) {
        const FString Id=ANSI_TO_TCHAR(Name);
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/%s/%s.%s"),Folder,*Id,*Id));
        if(!Mesh) UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MISSING_MESH %s/%s"),Folder,*Id);
        return Mesh;
    };
    for(int i=0;i<Plan.slabCount;i++) {
        const Slab& S=Plan.slabs[i];
        Home.Plot+=FVector2D(Plan.x+S.x-S.halfX,Plan.y+S.y-S.halfY);
        Home.Plot+=FVector2D(Plan.x+S.x+S.halfX,Plan.y+S.y+S.halfY);
        // No grass through the floors, and no trees against the walls.
        if(S.low<2.) Mark(Plan.x+S.x,Plan.y+S.y,S.halfX+.4,S.halfY+.4,0.,3);
    }
    // The timber path to the beach and the football pitch have no floor of their own in the plan.
    if(&Plan==&HouseInside) { Mark(Plan.x+65.,Plan.y+2.,30.,2.9,0.,3); Mark(Plan.x-18.5,Plan.y+45.5,9.,13.6,0.,2); }
    for(int i=0;i<Plan.basinCount;i++) Mark(Plan.x+Plan.basins[i].x,Plan.y+Plan.basins[i].y,Plan.basins[i].halfX+1.,Plan.basins[i].halfY+1.,0.,3);
    const auto Body=[&](UStaticMesh* Mesh,USceneComponent* Parent,const FVector& At,double Yaw) {
        auto* Model=Part<UStaticMeshComponent>(Parent);
        Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Model->SetStaticMesh(Mesh);
        Model->SetRelativeLocationAndRotation(At*100.,FRotator(0.,FMath::RadiansToDegrees(Yaw),0.));
        return Model;
    };
    // ---- The parts of the building. What turns is told by its name.
    FVector Hub=FVector::ZeroVector;
    for(int i=0;i<Plan.pieceCount;i++) {
        const island::Piece& Q=Plan.pieces[i];
        auto* Mesh=Load(Q.mesh);
        if(!Mesh) continue;
        const FString Id=ANSI_TO_TCHAR(Q.mesh);
        auto* Model=Body(Mesh,Deck(Id,Q.x,Q.z),Base+FVector(Q.x,Q.y,Q.z),Q.yaw);
        // Parts that share a plane with their neighbour (Tools/keur/wereld.cpp) stand three millimetres further out, or the card shows jagged pieces of both.
        if(!Q.x && !Q.y && !Q.z) for(const TCHAR* Out:{TEXT("SM_ShipSide"),TEXT("SM_ShipDome"),TEXT("SM_ShipBridge"),TEXT("SM_ShipPark"),TEXT("SM_ShipToneel"),TEXT("SM_Roof")}) if(Id.StartsWith(Out)) { Model->SetRelativeScale3D(FVector(1.00015)); break; }
        if(bLiner && Id.Contains(TEXT("Gangway"))) Pawn->Loopplank.Add(Model);
        if(Id.StartsWith(TEXT("SM_ShipRontgen"))) { if(!Pawn->Thuiswerk) Pawn->Thuiswerk=MakeShared<FThuis>(); auto& Belt=Pawn->Thuiswerk->Koffers; Belt.Screens[Belt.Screens[0]?1:0]=Model; Model->SetCastShadow(false); }
        if(Id==TEXT("SM_ShipStempel")) { if(!Pawn->Thuiswerk) Pawn->Thuiswerk=MakeShared<FThuis>(); Pawn->Thuiswerk->Koffers.Stamp=Model; }
        if(Id.StartsWith(TEXT("SM_ShipTerminalKwal"))) Pawn->HomeLife.Kwallen.Add(Model);
        if(Q.inside) Home.Rooms.Add(Model);
        else {
            // Snow lies on what is outside (Tools/Sneeuw.py): on the walls and window frames only above the roof, on the ship only on her open deck.
            const bool bHouse=&Plan==&HouseInside, bAired=!Id.Contains(TEXT("Deck")) && !Id.Contains(TEXT("Side")) && !Id.Contains(TEXT("Hull")) && !Id.Contains(TEXT("Shop")) && !Id.Contains(TEXT("Lounge")) && !Id.Contains(TEXT("Dome")) && !Id.Contains(TEXT("Lift"));
            const double Above=bHouse?(Id==TEXT("SM_Shell") || Id==TEXT("SM_Frames") || Id==TEXT("SM_Cladding")?Plan.z+9.1:Id==TEXT("SM_Pool")?Plan.z-.06:-100.):bAired?-100.:Plan.z+20.6;
            Model->SetCustomPrimitiveDataFloat(7,Id==TEXT("SM_LiftCar") || Id==TEXT("SM_Upper")?0.f:1.f); Model->SetCustomPrimitiveDataFloat(8,float(Above*100.));
        }
        if(Id==TEXT("SM_PlekKHoog")) Model->SetAffectDistanceFieldLighting(false);      // a stair winds round it: its coarse shape would take the light of the sky from every step
        if(Id.EndsWith(TEXT("CarouselTop"))) Home.Turning.Add({Model,0,Base+FVector(Q.x,Q.y,Q.z),0.,0.});
        else if(Id.EndsWith(TEXT("DishTop"))) Home.Turning.Add({Model,3,Base+FVector(Q.x,Q.y,Q.z),FMath::RadiansToDegrees(Q.yaw),0.});
        else if(Id==TEXT("SM_ShipWheel")) { Hub=Base+FVector(Q.x,Q.y,Q.z); Home.Turning.Add({Model,1,Hub,0.,0.}); }
        else if(Id==TEXT("SM_ShipGondola")) {
            const FVector Off=Base+FVector(Q.x,Q.y,Q.z)-Hub;
            Home.Turning.Add({Model,2,Hub,FMath::Atan2(Off.Y,Off.Z),FVector2D(Off.Y,Off.Z).Size()});
        } else if(Id.Contains(TEXT("Lift")) && Mesh->GetBounds().BoxExtent.X<260.) {
            // The car of a lift goes up and down with him.
            for(int k=0;k<Plan.glideCount;k++) if(Plan.glides[k].lift && FMath::Abs(Plan.glides[k].line[0].x-Q.x)<1.5 && FMath::Abs(Plan.glides[k].line[0].y-Q.y)<1.5)
                Home.Cars.Add({Model,FName(ANSI_TO_TCHAR(Plan.glides[k].id)),Plan.z+Plan.glides[k].line[0].z,Model->GetRelativeLocation().Z*.01,Plan.glides[k].line[Plan.glides[k].count-1].z-Plan.glides[k].line[0].z,0.});
        }
        // The television, and the fish behind the glass.
        const auto Slots=Model->GetMaterialSlotNames();
        for(int k=0;k<Slots.Num();k++) if(Slots[k]==FName(TEXT("Screen")) && !Pawn->HomeLife.Screen) {
            Pawn->HomeLife.Screen=Model->CreateDynamicMaterialInstance(k);
            Pawn->HomeLife.ScreenAt=Base+FVector(-.84,4.7,2.42);
        }
    }
    for(int i=0;i<Plan.doorCount;i++) {
        const Door& D=Plan.doors[i];
        auto* Mesh=Load(D.mesh);
        if(!Mesh) continue;
        auto* Model=Body(Mesh,Deck(ANSI_TO_TCHAR(D.mesh),D.x,D.z),Base+FVector(D.x,D.y,D.z),D.yaw);
        Home.Rooms.Add(Model);
        const FBox Size=Mesh->GetBoundingBox();
        Home.Doors.Add({Model,Base+FVector(D.x,D.y,D.z),Base+FVector(D.x,D.y,D.z)+FRotator(0.,FMath::RadiansToDegrees(D.yaw),0.).RotateVector(Size.GetCenter()*.01)*FVector(1.,1.,0.),
                        D.yaw,D.width,0.,D.sort,1.,Size.Max.Z*.01,Size.Min.Z*.01});
    }
    for(int i=0;i<Plan.lampCount;i++) {
        const Lamp& L=Plan.lamps[i];
        auto* Glow=NewObject<UPointLightComponent>(Pawn);
        auto* Hold=Deck(FString(),L.x,L.z);
        Glow->SetupAttachment(Hold?Hold:Pawn->GetRootComponent());
        Glow->SetMobility(EComponentMobility::Movable);
        Glow->SetRelativeLocation((Base+FVector(L.x,L.y,L.z))*100.);
        Glow->SetIntensityUnits(ELightUnits::Candelas);
        Glow->SetIntensity(0.f);
        Glow->SetAttenuationRadius(float(L.reach*100.));
        Glow->SetLightColor(FLinearColor(float(L.red),float(L.green),float(L.blue)));
        Glow->SetSourceRadius(14.f);
        Glow->SetCastShadows(false);
        Glow->SetVisibility(false);
        Glow->RegisterComponent();
        // Outside they only burn after dark.
        bool Roof=false;
        for(int k=0;k<Plan.slabCount && !Roof;k++) {
            const Slab& S=Plan.slabs[k];
            Roof=S.low>L.z-.4 && FMath::Abs(L.x-S.x)<S.halfX && FMath::Abs(L.y-S.y)<S.halfY;
        }
        // In the open they burn at full strength, however low they hang: the glass hall on the quay was one white glare
        // at night. No floor gets more than three lux from one of them.
        double Power=L.power;
        if(!Roof) {
            double Under=-1.e9;
            for(int k=0;k<Plan.slabCount;k++) { const Slab& S=Plan.slabs[k]; if(S.top<L.z && FMath::Abs(L.x-S.x)<S.halfX && FMath::Abs(L.y-S.y)<S.halfY) Under=FMath::Max(Under,S.top); }
            if(Under>-100.) Power=FMath::Min(Power,3.*FMath::Square(FMath::Max(1.5,L.z-Under)));
        }
        Home.Lamps.Add({Glow,Base+FVector(L.x,L.y,L.z),float(Power),L.reach,0.,Roof,false});
    }
    // ---- The water in the pools. It lies in a shallow sheet that only he disturbs.
    auto* Wet=MaterialNamed(TEXT("Pool"));
    for(int i=0;i<Plan.basinCount && FCStringAnsi::Strcmp(Plan.id,"kasteel");i++) {          // the moat has a sheet of its own (IslandPlekCastle.inl)
        const Basin& B=Plan.basins[i];
        auto* Sheet=Part<UProceduralMeshComponent>(Deck(FString(),B.x,Plan.z+B.level));
        Sheet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Sheet->SetCastShadow(false);
        TArray<FVector> P,N; TArray<int32> I; TArray<FVector2D> UV;
        const int Nx=FMath::Max(1,int(B.halfX)),Ny=FMath::Max(1,int(B.halfY));
        for(int y=0;y<=Ny;y++) for(int x=0;x<=Nx;x++) {
            const double X=B.x-B.halfX+2.*B.halfX*x/Nx, Y=B.y-B.halfY+2.*B.halfY*y/Ny;
            P.Add(Point(Plan.x+X,Plan.y+Y,Plan.z+B.level)); N.Add(FVector::UpVector); UV.Add({X,Y});
            if(x && y) { const int a=P.Num()-1, Row=Nx+1; I.Append({a-Row-1,a-1,a,a-Row-1,a,a-Row}); }
        }
        Sheet->CreateMeshSection_LinearColor(0,P,I,N,UV,TArray<FVector2D>(),TArray<FVector2D>(),TArray<FVector2D>(),TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false);
        Sheet->SetMaterial(0,Wet);
        Home.Rooms.Add(Sheet);
    }
}

void FIslandBuilder::Residences()
{
    auto& Life=Pawn->HomeLife;
    // ---- The road to his house, and the one over the quay.
    for(int r=0;r<Drives;r++) {
        const auto& K=Drive(r);
        // A single continuous strip, with a shared edge at each bend. Sample
        // both sides of the physical road so the tyres and asphalt agree even
        // where the land banks. Only the verge drops into the grass.
        TArray<FVector> Path,P,N;
        TArray<int32> I;
        TArray<FVector2D> UV;
        TArray<FProcMeshTangent> Tangents;
        constexpr int Across=8,Row=Across+3;
        double Run=0.;
        for(size_t i=0;i+1<K.size();i++) {
            const Waypoint A=K[i?i-1:0],B=K[i],C=K[i+1],D=K[FMath::Min(i+2,K.size()-1)];
            const int Steps=FMath::Max(2,FMath::CeilToInt(FMath::Sqrt(FMath::Square(C.x-B.x)+FMath::Square(C.y-B.y))));
            for(int k=0;k<Steps+(i+2==K.size());k++) {
                const double T=double(k)/Steps;
                const auto Curve=[T](double a,double b,double c,double d) { return .5*(2.*b+(c-a)*T+(2.*a-5.*b+4.*c-d)*T*T+(3.*b-a-3.*c+d)*T*T*T); };
                const double X=Curve(A.x,B.x,C.x,D.x),Y=Curve(A.y,B.y,C.y,D.y);
                Path.Add({X,Y,Surface(X,Y)});
            }
        }
        for(int i=0;i<Path.Num();i++) {
            const FVector Q=Path[i];
            const FVector Along=(Path[FMath::Min(i+1,Path.Num()-1)]-Path[FMath::Max(0,i-1)]).GetSafeNormal();
            const FVector Side=FVector(-Along.Y,Along.X,0.).GetSafeNormal();
            if(i) Run+=(Q-Path[i-1]).Size();
            for(int j=-1;j<=Across+1;j++) {
                const double Offset=DriveWidth*(double(FMath::Clamp(j,0,Across))/Across-.5);
                const FVector At=Q+Side*Offset;
                const bool Edge=j<0 || j>Across;
                const double Z=Surface(At.X,At.Y)+(Edge?-.38:.018);
                P.Add(Point(At.X,At.Y,Z));
                N.Add(Edge?Side*(j<0?-1.:1.):FVector::CrossProduct(Along,Side));
                UV.Add({Run/6.6,Offset/6.6});
                Tangents.Emplace(Along,false);
                if(i && j>=0) {
                    const int a=P.Num()-1;
                    I.Append({a-Row-1,a-Row,a,a-Row-1,a,a-1});
                }
            }
            if(i%4==0) Mark(Q.X,Q.Y,DriveWidth*.5+1.,3.2,0.,3);
            if(r && i) {
                for(double Offset:{-3.4,0.,3.4}) {
                    if(Offset==0. && i%10>=6) continue;
                    const auto Stripe=[&](int AtIndex) {
                        FVector Pos=Path[AtIndex]+Side*Offset;
                        Pos.Z=Surface(Pos.X,Pos.Y)+.038;
                        return Pos;
                    };
                    Beam(Stripe(i-1),Stripe(i),Offset==0.?.2:.15,Offset==0.?0xd4ac62:0xd1ccbb,.01);
                }
            }
        }
        auto* Asphalt=Part<UProceduralMeshComponent>();
        Asphalt->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Asphalt->SetCastShadow(false);
        Asphalt->CreateMeshSection_LinearColor(0,P,I,N,UV,TArray<FLinearColor>(),Tangents,false,false);
        Asphalt->SetMaterial(0,Finishes.FindRef(Road));
        // Lamps along it: they light the way home.
        for(int i=14;i+10<Path.Num();i+=21) {
            const FVector Way=(Path[i+1]-Path[i]).GetSafeNormal();
            FVector At=Path[i]+FVector(-Way.Y,Way.X,0.)*(i%2?1.:-1.)*(DriveWidth*.5+.9);
            At.Z=Terrain(At.X,At.Y);
            Put(Cylinder,0x23262c,At+FVector(0.,0.,.5),{.16,.16,1.1});
            Put(Cylinder,0xfff0cc,At+FVector(0.,0.,1.1),{.2,.2,.14},FRotator::ZeroRotator,false);
            Pawn->Lanterns.Add({At+FVector(0.,0.,1.5),FLinearColor(1.f,.78f,.5f),340.f,.4f});
        }
    }
#if __has_include("IslandHouse.inl")
    Furnish(HouseInside,TEXT("House"));
    OwnHouse();
    {
        // Round the west end of the court the square tiles make a ragged border, and their corners stick out under the
        // kerb. One band of cobbles inside the kerb and one outside follow the curve (Tools/house/outside.py, court()).
        TArray<FRib> Edge; double Run=0.;
        const auto Rib=[&](double X,double Y,double Yaw) {
            const FVector At(HomeX+X,HomeY+Y,HomeZ+.012);
            if(Edge.Num()) Run+=FVector::Dist(Edge.Last().At,At);
            Edge.Add({At,Yaw,FLinearColor::White,Run});
        };
        constexpr double Bend=13.;
        for(int i=0;i<4;i++) Rib(-28.5-i*4.4,13.+Bend,PI);
        for(int i=0;i<=64;i++) {
            const double A=PI*.5+PI*i/64.;
            if(i==32) for(double Y:{13.,-13.}) Rib(-42.-Bend,Y,A+PI*.5);
            else Rib(-42.+FMath::Cos(A)*Bend,(i<32?13.:-13.)+FMath::Sin(A)*Bend,A+PI*.5);
        }
        Rib(-39.1,-13.-Bend,PI*2.);
        Ribbon(Edge,{{-.98,0.},{1.27,0.}},Finishes.FindRef(0x857c6d));
        Ribbon(Edge,{{-1.68,-.14},{-1.68,.02},{-1.15,.02}},Finishes.FindRef(0x857c6d));
    }
    {
        const Inside& H=HouseInside;
        const FVector Base(H.x,H.y,H.z);
        // His name, on the gate, over the door and over his bed.
        for(const char* Id:{"naambord","naambord2","naambord3"}) if(const Nook* N=NookNamed(H,Id)) {
            auto* Words=Part<UTextRenderComponent>();
            Words->SetHorizontalAlignment(EHTA_Center); Words->SetVerticalAlignment(EVRTA_TextCenter);
            Words->SetTextRenderColor(Pigment(Life.Names.Num()==2?0xffd21c:0xffffff).ToFColorSRGB());
            if(auto* Neon=MaterialNamed(TEXT("Sign"))) Words->SetTextMaterial(Neon);
            Words->SetCullDistance(30000.f);
            Words->SetRelativeLocationAndRotation((Base+FVector(N->x,N->y,N->z))*100.,FRotator(0.,FMath::RadiansToDegrees(N->yaw),0.));
            Life.Names.Add(Words);
        }
        // Golden stars for what he did in the story, and cups for the races he won.
        const auto Shelf=[&](const char* Stem,int Count,const TCHAR* Mesh,double High,double Size,TArray<UStaticMeshComponent*>& Into) {
            for(int i=1;i<=Count;i++) {
                char Id[24]; FCStringAnsi::Snprintf(Id,sizeof(Id),"%s_%d",Stem,i);
                const Nook* N=NookNamed(H,Id);
                if(!N) { Into.Add(nullptr); continue; }
                auto* Model=Piece(nullptr,Mesh);
                Model->SetRelativeLocation((Base+FVector(N->x,N->y,N->z+High))*100.);
                Model->SetRelativeScale3D(FVector(Size));
                Model->SetVisibility(false);
                Into.Add(Model);
            }
        };
        Shelf("ster",13,TEXT("SM_Treasure"),.3,.22,Life.Trophies);
        Shelf("beker",5,TEXT("SM_Trophy"),.02,.3,Life.Cups);
        // ---- His garden: poplars along the drive, palms by the pool and a wood in his back.
        {
            FRandomStream Luck(60601);
            bPlanting=true;
            // Every kind has its number in Canopy().
            const auto Grows=[&](double X,double Y,int Kind,double High) { Species=Kind; Tree(H.x+X,H.y+Y,High,false); Species=-1; };
            const auto Bushes=[&](double X,double Y,double Wide,int Count) {
                for(int i=0;i<Count;i++) {
                    const double A=Luck.FRandRange(0.,6.28),R=Wide*FMath::Sqrt(Luck.FRand()),Px=H.x+X+R*FMath::Cos(A),Py=H.y+Y+R*FMath::Sin(A);
                    Put(Shrub,0,{Px,Py,Terrain(Px,Py)-.1},FVector(Luck.FRandRange(.8,1.7)),FRotator(0.,Luck.FRandRange(0.,360.),0.));
                }
            };
            const auto& Lane=Drive(0);
            double Left=14.; int Side=0;
            for(size_t i=0;i+1<Lane.size();i++) {
                const FVector2D A(Lane[i].x,Lane[i].y),B(Lane[i+1].x,Lane[i+1].y);
                const double Long=FVector2D::Distance(A,B); if(Long<.1) continue;
                const FVector2D Way=(B-A)/Long, Out(-Way.Y,Way.X);
                for(;Left<Long;Left+=15.) for(double S:{-1.,1.}) {
                    const FVector2D At=A+Way*Left+Out*S*(DriveWidth*.5+4.6);
                    Species=8+(Side++%3==0); Tree(At.X,At.Y,Luck.FRandRange(13.,16.),false); Species=-1;
                }
                Left-=Long;
            }
            // The wood round three sides. The view of the bay stays open.
            static const int Mixed[]={0,1,2,3,4,5,0,3,6,7,14,17};
            const auto Forest=[&](double X,double Y,double HalfX,double HalfY,int Count,double Low,double High) {
                for(int i=0;i<Count;i++) Grows(X+Luck.FRandRange(-HalfX,HalfX),Y+Luck.FRandRange(-HalfY,HalfY),Mixed[Luck.RandRange(0,11)],Luck.FRandRange(Low,High));
            };
            Forest(-76.,4.,11.,52.,34,13.,21.);         // the west
            Forest(-20.,-72.,44.,13.,24,11.,19.);        // the north, behind the gate
            Forest(-22.,88.,48.,14.,30,12.,20.);         // the south, behind the pitch
            Forest(52.,66.,16.,16.,9,9.,14.);
            Forest(48.,-58.,14.,14.,8,9.,14.);
            for(const FVector2D& Q:{FVector2D(-61.,-34.),FVector2D(-61.,34.),FVector2D(-48.,40.),FVector2D(5.,-34.),FVector2D(19.,-36.),FVector2D(-22.,-37.)}) {
                Grows(Q.X,Q.Y,12+(int(Q.X*Q.X)&1),6.5); Bushes(Q.X,Q.Y,3.4,6);
            }
            for(double S:{-1.,1.}) for(int i=0;i<5;i++) Palm(H.x+42.+i*10.5,H.y+2.+S*(6.2+(i%2)*1.6),.85+.1*(i%3));
            for(const FVector2D& Q:{FVector2D(39.5,-17.),FVector2D(40.5,-25.),FVector2D(39.5,28.5),FVector2D(32.,-29.),FVector2D(24.,-29.5)}) { Palm(H.x+Q.X,H.y+Q.Y,1.05); Bushes(Q.X,Q.Y,2.2,4); }
            Bushes(-62.,0.,2.5,8); Bushes(-60.,16.,2.5,6); Bushes(-60.,-16.,2.5,6); Bushes(46.,40.,4.,8);
            bPlanting=false;
        }
        // The jetty with a boat of his own at the end of the beach path.
        if(const Nook* N=NookNamed(H,"strand")) {
            const double Jx=H.x+N->x, Jy=H.y+N->y;
            double Shore=Jx;
            while(Shore<Jx+90. && Terrain(Shore,Jy)>-.2) Shore+=1.;
            const double From=FMath::Min(Jx+3.,Shore-4.), To=Shore+26.;
            const double Deck=1.15;
            for(double X=From;X<To;X+=.62) Put(Box,int(X*7.)%3?0x9b7a52:0x8b6b46,{X,Jy,Deck-.06},{.56,3.2,.12});
            for(double S:{-1.,1.}) Put(Box,0x6d5336,{(From+To)*.5,Jy+S*1.35,Deck-.24},{To-From,.22,.26});
            for(double X=From+2.;X<To+.1;X+=6.) for(double S:{-1.,1.}) {
                const double Low=FMath::Min(Terrain(X,Jy+S*1.7),0.)-1.;
                Put(Cylinder,0x5d452c,{X,Jy+S*1.7,(Low+Deck+.9)*.5},{.3,.3,Deck+.9-Low});
                Put(Cylinder,0xfff0cc,{X,Jy+S*1.7,Deck+.98},{.2,.2,.16},FRotator::ZeroRotator,false);
                Pawn->Lanterns.Add({{X,Jy+S*1.7,Deck+1.3},FLinearColor(1.f,.78f,.5f),240.f,.4f});
            }
            Block Walk{(From+To)*.5,Jy,(To-From)*.5,1.6,Deck,Deck-.3};
            Walk.deck=true;
            Pawn->Game.walls.push_back(Walk);
            Pawn->Game.stairs.push_back({From-3.4,Jy,FMath::Max(.2,Terrain(From-3.4,Jy)),From,Jy,Deck,1.6});
            Put(Box,0x8b6b46,{From-1.6,Jy,(FMath::Max(.2,Terrain(From-3.4,Jy))+Deck)*.5-.06},{3.6,3.2,.12},
                FRotator(FMath::RadiansToDegrees(FMath::Atan2(Deck-FMath::Max(.2,Terrain(From-3.4,Jy)),3.4)),0.,0.));
        }
        // The ball pit beside the trampoline, and something that floats in his pool: a beach ball and two ducks as big as he is.
        if(const Nook* N=NookNamed(H,"ballenbak")) BallPit(Base+FVector(N->x,N->y,N->z),0.,false);
        for(int i=0;i<H.basinCount;i++) if(const Basin& B=H.basins[i]; B.depth>1.2 && B.halfX>2.5 && B.halfY>2.5) {
            for(int k=0;k<4;k++) Pawn->Game.AddProp(k%2?Toy::Ball:Toy::Duck,H.x+B.x+(k-1.5)*B.halfX*.4,H.y+B.y+(k%2?-.35:.35)*B.halfY,k*1.7,k%2?.55:1.1,-1,H.z+B.level-.1);
            break;
        }
        // Balls on his own pitch.
        if(const Nook* N=NookNamed(H,"voetbal")) for(int i=0;i<3;i++) Pawn->Game.AddProp(Toy::Ball,H.x+N->x+2.+i*2.2,H.y+N->y+3.+(i%2)*2.,i*.8,.8,-1,H.z+N->z);
        Pawn->Galas.Add({Base+FVector(28.,0.,6.),FLinearColor(.5f,.85f,1.f),800.f,26.f,0});
    }
#endif
#if __has_include("IslandShip.inl")
    Furnish(ShipInside,TEXT("Ship"));
    OwnShip();
    if(const Nook* N=NookNamed(ShipInside,"ballenbak")) BallPit(FVector(LinerX+N->x,LinerY+N->y,N->z),180.,true);
    {
        const Inside& S=ShipInside;
        const FVector Base(S.x,S.y,S.z);
        auto& G=Pawn->Game;
        // Round trips: three turns on the horses, and once round in the big wheel.
        const auto Circle=[&](const char* Id,const FVector& Middle,double Radius,int Turns,double Speed,bool Upright) {
            Chute C{Id,{},{},Speed,Upright,true};
            const int Steps=48*Turns;
            for(int i=0;i<=Steps;i++) {
                const double A=2.*PI*i/48.;
                const FVector Q=Upright?Middle+FVector(0.,-FMath::Sin(A)*Radius,-FMath::Cos(A)*Radius):Middle+FVector(FMath::Sin(A)*Radius,FMath::Cos(A)*Radius,.16*FMath::Sin(A*3.));
                C.line.push_back({Q.X,Q.Y,Q.Z});
                C.far.push_back(C.far.empty()?0.:C.far.back()+FVector::Dist(Q,FVector(C.line[i-1].x,C.line[i-1].y,C.line[i-1].z)));
            }
            G.chutes.push_back(std::move(C));
        };
        for(int i=0;i<S.pieceCount;i++) {
            const island::Piece& Q=S.pieces[i];
            if(!FCStringAnsi::Strcmp(Q.mesh,"SM_ShipWheel")) Circle("reuzenrad",Base+FVector(Q.x,Q.y,Q.z-WheelSeat),8.2,1,2.6,true);
            if(!FCStringAnsi::Strcmp(Q.mesh,"SM_ShipCarouselTop")) Circle("draaimolen",Base+FVector(Q.x,Q.y,Q.z+.95),2.9,4,4.2,false);
        }
        // Passengers everywhere, and a crew that has work to do.
        FRandomStream Luck(50505);
        const auto Guests=[&](double X,double Y,double HalfX,double HalfY,double Z,int Count,double Children,EFigure Set) {
            for(int n=0,Tries=0;n<Count && Tries<Count*14;Tries++) {
                const double Px=Base.X+X+Luck.FRandRange(-HalfX,HalfX), Py=Base.Y+Y+Luck.FRandRange(-HalfY,HalfY), High=Base.Z+Z;
                const auto Free=[&](double Qx,double Qy) {
                    return !G.Obstructed(Qx,Qy,High,.8) && !G.Pool(Qx,Qy,High-.5) && FMath::Abs(G.Floor(Qx,Qy,High+.3)-High)<.08;
                };
                if(!Free(Px,Py)) continue;
                const double Heading=Luck.FRandRange(0.,360.), A=FMath::DegreesToRadians(Heading), Reach=Luck.FRandRange(5.,13.);
                const EFigure Who=Luck.FRand()<Children?EFigure::Kids:Set;
                const int Nth=Luck.RandRange(0,999);
                bool Way=Luck.FRand()<.5;
                for(int k=1;k<=8 && Way;k++) Way=Free(Px+FMath::Cos(A)*Reach*k/8.,Py+FMath::Sin(A)*Reach*k/8.);
                if(Way) Stroll({Px,Py},{Px+FMath::Cos(A)*Reach,Py+FMath::Sin(A)*Reach},High,Who,Nth,true);
                else Pawn->Folk[Pawn->AddFolk(Who,Nth,Px,Py,High,Heading,0.,Luck.FRand()<.5)].bDeck=true;
                n++;
            }
        };
        Guests(0.,-2.,8.,33.,9.,20,.35,EFigure::Travel);          // the promenade
        Guests(0.,0.,6.,30.,21.,12,.3,EFigure::Town);             // the park
        Guests(0.,-62.,15.,26.,43.,18,.45,EFigure::Town);         // round the pools
        Guests(0.,36.,17.,34.,43.,14,.5,EFigure::Town);
        Guests(0.,92.,18.,10.,43.,10,.5,EFigure::Town);
        Guests(0.,160.,9.,18.,21.,8,.3,EFigure::Travel);          // the stern
        // The bridge: the captain where he can be talked to, and two mates at the desks who look out ahead. In uniform with a cap.
        const auto Sailor=[&](double X,double Y,double Heading,int Nth,int Does) {
            const int Id=Pawn->AddFolk(EFigure::Crew,Nth,Base.X+X,Base.Y+Y,Base.Z+37.5,Heading,0.,true); auto& F=Pawn->Folk[Id]; F.bDeck=true;
            if(F.Person>=0) { Pawn->CastTown(F,Nth,int(IslandTown::ERole::Post)); F.Reach=0.; Pawn->Recast(Id); Pawn->Busy(Id,Does); }
            return Id;
        };
        Pawn->HomeLife.Skipper=Sailor(4.6,-129.75,-90.,3,int(IslandTown::EDo::Stand));
        if(auto& F=Pawn->Folk[Pawn->HomeLife.Skipper]; F.Person>=0) for(int i=0;i<int(UE_ARRAY_COUNT(IslandTown::People));i++) if(FCString::Strstr(IslandTown::People[i].Mesh,TEXT("SM_town_kapitein."))) { F.Person=int16(i); Pawn->Recast(Pawn->HomeLife.Skipper); }      // as soon as he has a white uniform of his own
        Sailor(-8.6,-134.1,-90.,8,int(IslandTown::EDo::Point)); Sailor(8.6,-134.1,-90.,11,int(IslandTown::EDo::Stand));
        Guests(42.,10.,7.,60.,3.03,16,.3,EFigure::Travel);        // the quay
        Guests(38.,-70.,5.,40.,3.03,7,0.,EFigure::Crew);
        // The roof of the terminal: some who dance beside the jellyfish, some on the beach and by the turtle, every one on the wave itself.
        static const struct { double X,Y,Heading; bool bChild; int Does; } Roof[]={{51.6,2.4,20.,true,int(IslandTown::EDo::Hop)},{52.4,3.6,-10.,true,int(IslandTown::EDo::Cheer)},{57.6,14.2,-100.,false,int(IslandTown::EDo::Photo)},{66.4,-14.8,170.,false,int(IslandTown::EDo::Clap)},
            {54.4,-32.6,-80.,false,int(IslandTown::EDo::Talk)},{54.9,-33.9,100.,false,int(IslandTown::EDo::Talk)},{70.6,-33.6,-120.,true,int(IslandTown::EDo::Hips)},{67.2,-36.9,40.,true,int(IslandTown::EDo::Point)},{49.6,50.2,180.,false,int(IslandTown::EDo::Wave)},{49.6,51.4,180.,true,int(IslandTown::EDo::Wave)},{56.2,29.4,150.,true,int(IslandTown::EDo::Cheer)}};
        for(int i=0;i<int(UE_ARRAY_COUNT(Roof));i++) {
            const auto& R=Roof[i]; const double Stand=G.Floor(Base.X+R.X,Base.Y+R.Y,Base.Z+17.6);
            const int Id=Pawn->AddFolk(R.bChild?EFigure::Kids:EFigure::Town,i*7+3,Base.X+R.X,Base.Y+R.Y,Stand,R.Heading,0.,true); Pawn->Folk[Id].bDeck=true; if(Pawn->Folk[Id].Person>=0) Pawn->Busy(Id,R.Does);
        }
        // The hall of the suitcases: two at the desk, a family that waits by the window, one who waves at whoever rides past.
        static const struct { double X,Y,Heading; int Sort,Does; } Hall[]={{62.7,12.4,180.,0,int(IslandTown::EDo::Stand)},{62.7,15.6,180.,0,int(IslandTown::EDo::Wave)},{59.6,15.7,0.,1,int(IslandTown::EDo::Talk)},{58.9,16.6,-20.,2,int(IslandTown::EDo::Hop)},
            {53.5,1.6,0.,1,int(IslandTown::EDo::Photo)},{53.6,.4,10.,2,int(IslandTown::EDo::Cheer)},{53.4,-9.6,20.,1,int(IslandTown::EDo::Wave)},{61.6,-8.4,170.,1,int(IslandTown::EDo::Clap)},{53.7,19.4,-60.,1,int(IslandTown::EDo::Stand)}};
        for(int i=0;i<int(UE_ARRAY_COUNT(Hall));i++) {
            const auto& R=Hall[i]; const double Stand=G.Floor(Base.X+R.X,Base.Y+R.Y,Base.Z+3.6);
            const int Id=Pawn->AddFolk(R.Sort==0?EFigure::Crew:R.Sort==1?EFigure::Travel:EFigure::Kids,i*5+2,Base.X+R.X,Base.Y+R.Y,Stand,R.Heading,0.,true); Pawn->Folk[Id].bDeck=true; if(Pawn->Folk[Id].Person>=0) Pawn->Busy(Id,R.Does);
        }
        // Lights over the water in every colour when it gets dark.
        const FLinearColor Tints[]={{1.f,.3f,.5f},{.2f,.7f,1.f},{1.f,.75f,.2f},{.5f,.35f,1.f},{.2f,1.f,.6f}};
        for(int i=0;i<10;i++) Pawn->Galas.Add({Base+FVector(i%2?44.:-44.,-140.+i*31.,9.),Tints[i%5],i%2?700.f:3000.f,31.f,i%3});   // on the quay they hang six metres over his head
    }
#endif
    Pawn->Game.Settle();          // his own rides stand on their new floors
}
