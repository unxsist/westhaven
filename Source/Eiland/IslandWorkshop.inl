// The work machines and the two sand yards, as far as they are built once. Part of IslandWorld.cpp.
// What moves is in IslandWorkshop.cpp, what it does in IslandWork.cpp. The models: Tools/work/build.py.

// The parts of a machine that belong to nobody else. Called at the end of BuildRig.
void FIslandBuilder::Machine(AIslandPilot::FRig& R,const Model& M)
{
    const auto Kind=Work::Of(M);
    if(Kind==Work::None) return;
    const auto Piece3=[&](USceneComponent* To,const TCHAR* Name,const FVector& At,double Heading=0.) -> USceneComponent* { return KitPiece(To,TEXT("Work"),Name,At,Heading); };
    // The bodies and the cabs are ours (Tools/ritten/crane.py): you see him sit in them. What moves is still the work of Tools/work.
    const auto Ours=[&](USceneComponent* To,const TCHAR* Name,const FVector& At,bool Glass=false) { auto* One=KitPiece(To,TEXT("Ride"),Name,At,0.); if(One && Glass) One->SetCastShadow(false); return One; };
    const auto Bone=[&](USceneComponent* To,const FVector& At) { auto* C=Part<USceneComponent>(To); C->SetRelativeLocation(At*100.); return C; };
    auto& L=R.Limb;
    R.Kind=uint8(Kind);
    switch(Kind) {
    case Work::Digger: {
        Piece3(R.Body,TEXT("DiggerBase"),FVector::ZeroVector);
        L[limb::House]=Ours(R.Body,TEXT("GraafHouse"),{0.,0.,rig::Turn});
        if(L[limb::House]) Ours(L[limb::House],TEXT("GraafPane"),FVector::ZeroVector,true);
        auto* H=L[limb::House];
        if(!H) return;
        L[limb::Boom]=Piece3(H,TEXT("DiggerBoom"),{}); L[limb::Stick]=Piece3(H,TEXT("DiggerStick"),{});
        L[limb::Bucket]=Piece3(H,TEXT("DiggerBucket"),{}); L[limb::Load]=Piece3(L[limb::Bucket],TEXT("DiggerLoad"),{});
        L[limb::LinkA]=Piece3(H,TEXT("DiggerLink"),{}); L[limb::LinkB]=Piece3(H,TEXT("DiggerLink"),{});
        L[limb::RamL]=Piece3(H,TEXT("RamBarrel"),{}); L[limb::RodL]=Piece3(H,TEXT("RamRod"),{});
        L[limb::RamR]=Piece3(H,TEXT("RamBarrel"),{}); L[limb::RodR]=Piece3(H,TEXT("RamRod"),{});
        L[limb::RamS]=Piece3(H,TEXT("RamBarrel"),{}); L[limb::RodS]=Piece3(H,TEXT("RamRod"),{});
        L[limb::RamB]=Piece3(H,TEXT("RamSBarrel"),{}); L[limb::RodB]=Piece3(H,TEXT("RamSRod"),{});
        for(int k=0;k<2;k++) if(auto* Shoe=KitMesh(TEXT("Work"),TEXT("DiggerShoe"))) {
            auto* Row=Part<UInstancedStaticMeshComponent>(R.Body);
            Row->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Row->SetStaticMesh(Shoe);
            Row->SetRelativeLocation(Point(0.,k?1.3:-1.3,0.));
            for(int i=0;i<AIslandPilot::ShoeCount;i++) Row->AddInstance(AIslandPilot::ShoePlace(double(i)/AIslandPilot::ShoeCount));
            R.Chain[k]=Row;
        }
        break;
    }
    case Work::Garbage:
        Piece3(R.Body,TEXT("BinBody"),FVector::ZeroVector);
        L[limb::Lid]=Piece3(R.Body,TEXT("BinLid"),{.6,0.,3.42});
        L[limb::Tail]=Piece3(R.Body,TEXT("BinTail"),{-3.3,0.,3.4});
        for(int k=0;k<2;k++) {
            auto* Side=Bone(R.Body,{rig::ArmX,0.,0.});
            Side->SetRelativeScale3D(FVector(1.,k?1.:-1.,1.));
            L[limb::SideL+k]=Side;
            L[limb::SlideL+k]=Piece3(Side,TEXT("ArmSlide"),{0.,1.2,rig::ArmLow});
            if(!L[limb::SlideL+k]) return;
            auto* Carry=Bone(L[limb::SlideL+k],FVector::ZeroVector);
            L[limb::CarryL+k]=Carry;
            Piece3(Carry,TEXT("ArmSleeve"),{});
            L[limb::BeamL+k]=Piece3(Carry,TEXT("ArmBeam"),{});
            L[limb::HandL+k]=Piece3(Carry,TEXT("ArmHand"),{});
            for(int j=0;j<2;j++) {
                auto* F=Piece3(L[limb::HandL+k],TEXT("ArmFinger"),{j?.39:-.39,-.6,0.});
                if(F) F->SetRelativeScale3D(FVector(j?-1.:1.,1.,1.));
                L[limb::FingerA+k*2+j]=F;
            }
        }
        break;
    case Work::Crane: {
        Ours(R.Body,TEXT("KraanBase"),FVector::ZeroVector); Ours(R.Body,TEXT("KraanPane"),FVector::ZeroVector,true);
        L[limb::Turn]=Ours(R.Body,TEXT("KraanTurn"),{rig::RingX,0.,1.6});
        auto* T=L[limb::Turn];
        if(!T) return;
        Ours(T,TEXT("KraanTurnPane"),FVector::ZeroVector,true);
        L[limb::Boom1]=Piece3(T,TEXT("CraneBoom1"),{}); L[limb::Boom2]=Piece3(T,TEXT("CraneBoom2"),{}); L[limb::Boom3]=Piece3(T,TEXT("CraneBoom3"),{});
        if(L[limb::Boom1]) Ours(L[limb::Boom1],TEXT("KraanName"),FVector::ZeroVector);
        L[limb::Luff]=Piece3(T,TEXT("RamBarrel"),{}); L[limb::LuffRod]=Piece3(T,TEXT("RamRod"),{});
        L[limb::Hook]=Piece3(T,TEXT("CraneHook"),{});
        for(int k=0;k<2;k++) L[limb::RopeA+k]=Piece3(T,TEXT("Rope"),{});
        for(int k=0;k<4;k++) {
            L[limb::Sling0+k]=Piece3(T,TEXT("Sling"),{});
            const double X=k<2?2.02:-4.1; const bool Right=k%2!=0;
            L[limb::Leg0+k]=Piece3(R.Body,TEXT("CraneLeg"),{X,Right?1.1:-1.1,.89},Right?0.:180.);
            L[limb::Foot0+k]=Piece3(R.Body,TEXT("CraneFoot"),{X,Right?1.1:-1.1,.98});
        }
        break;
    }
    case Work::Farm:
        L[limb::Plough]=Piece3(R.Body,TEXT("Plough"),{-.5*M.wheelbase,0.,0.});
        break;
    default: break;
    }
    Pawn->PoseMachine(R,-1,0.);
}

// Everything in a yard that stands still, and the things that the jobs move about.
void FIslandBuilder::Yards()
{
    auto& G=Pawn->Game;
    auto& W=Pawn->Workshop;
    Work::Build(G);
    const auto Kit=[&](const TCHAR* Name,const FVector& At,double Heading=0.) { return KitPiece(nullptr,TEXT("Work"),Name,At,Heading); };
    auto* Fences=KitRow(TEXT("Work"),TEXT("Fence"),500.f);
    auto* Blocks=KitRow(TEXT("Work"),TEXT("Barrier"),500.f);
    Mark(Work::FarmLeft+Work::RowsX*.5,Work::FarmTop+Work::RowsY*.5,Work::RowsX*.5+.8,Work::RowsY*.5+.8,0.,3);
    W.Askers.Reset(); W.Askers.Add({FVector(FarmX+26.,FarmY+74.,Ground+1.9),13});          // the farmer, see IslandCountry.inl
    for(int i=0;i<Work::Sites;i++) {
        auto& S=G.yards.sites[size_t(i)];
        auto& V=W.Sites[i];
        const double X0=S.pit.x,Y0=S.pit.y;
        const auto On=[&](double X,double Y,double Z=0.) { return FVector(X0+X,Y0+Y,Ground+Z); };
        Mark(X0+19.,Y0+17.,31.,22.,0.,3);
        Kit(TEXT("Shed"),On(Work::ShedX,Work::ShedY),90.);
        Kit(TEXT("Belt"),On(37.6,Work::ShedY),180.);
        Kit(TEXT("Cabin"),On(23.,37.6),180.);
        // A fence round three sides. Whatever drives into it goes through.
        if(Fences) {
            const auto Run=[&](double X,double Y,double Heading,int Count) {
                const double C=FMath::Cos(FMath::DegreesToRadians(Heading)),D=FMath::Sin(FMath::DegreesToRadians(Heading));
                for(int k=0;k<Count;k++) {
                    const FVector At=On(X+C*3.45*k,Y+D*3.45*k);
                    const int32 Index=Fences->AddInstance(FTransform(FRotator(0.,Heading,0.),At*100.));
                    Pawn->Breakable(Fences,Index,Brittle::Fence);
                }
            };
            Run(-12.5,4.5,90.,10); Run(-12.5,39.2,0.,9); Run(27.,39.2,0.,7); Run(50.4,4.5,90.,10);
        }
        if(Blocks) for(double X:{-11.5,49.4}) for(int k=0;k<2;k++) {
            const FVector At=On(X,-4.+k*1.9);
            Pawn->Breakable(Blocks,Blocks->AddInstance(FTransform(FRotator(0.,90.,0.),At*100.)),Brittle::Barrier);
        }
        // The hole in the making: four stakes, and later the pool itself with its water.
        V.Stakes=Part<USceneComponent>();
        V.Stakes->SetRelativeLocation(On(Work::PitX,Work::PitY)*100.);
        for(double A:{-1.,1.}) for(double B:{-1.,1.}) KitPiece(V.Stakes,TEXT("Work"),TEXT("Stake"),{A*(Work::PitL+.35),B*(Work::PitW+.35),0.},A>0.?30.:150.);
        V.Pool=Part<USceneComponent>();
        V.Pool->SetRelativeLocation(On(Work::PitX,Work::PitY)*100.);
        if(auto* Basin3=KitPiece(V.Pool,TEXT("Work"),TEXT("Pool"),FVector::ZeroVector,0.)) Basin3->SetRelativeScale3D(FVector(.88));
        V.Pool->SetVisibility(false,true);
        V.Water=Moving(nullptr,Box,0x2f7fb5,On(Work::PitX,Work::PitY,-1.),{7.02,4.38,.02});
        if(auto* Wet=MaterialNamed(TEXT("Pool"))) V.Water->SetMaterial(0,Wet);
        V.Water->SetCastShadow(false);
        V.Water->SetVisibility(false);
        // Where he does best to stand: a ring of light on the ground.
        V.Ring=KitPiece(nullptr,TEXT("Work"),TEXT("Ring"),On(0.,0.),0.);
        if(V.Ring) { V.Ring->SetCastShadow(false); V.Ring->SetVisibility(false); }
        // The lorries: the cab of the Scania, one with a tipping back and one with a flat one.
        for(int k=0;k<2;k++) {
            auto& R=V.Lorries[k];
            BuildRig(R,FMath::Max(1,FindModel("Scania")),nullptr);
            auto& L=R.Limb;
            L[limb::Frame]=KitPiece(R.Body,TEXT("Work"),TEXT("LorryFrame"),FVector::ZeroVector,0.);
            if(k) L[limb::Flat]=KitPiece(R.Body,TEXT("Work"),TEXT("FlatBed"),FVector::ZeroVector,0.);
            else if((L[limb::Bed]=KitPiece(R.Body,TEXT("Work"),TEXT("TipBed"),{rig::BedHinge,0.,rig::BedZ},0.))!=nullptr) {
                L[limb::Gate]=KitPiece(L[limb::Bed],TEXT("Work"),TEXT("TipGate"),{-.12,0.,1.},0.);
                L[limb::Sand]=KitPiece(L[limb::Bed],TEXT("Work"),TEXT("TipSand"),{0.,0.,.12},0.);
            }
            const FLinearColor Coating=FLinearColor::FromSRGBColor(k?FColor(0x1d,0x76,0xad):FColor(0xe8,0x6a,0x17));
            for(auto* Coat:R.Coat) if(Coat) Coat->SetVectorParameterValue(R.CoatParam,Coating);
        }
        // The men and whoever comes to look. They step aside by themselves.
        Pawn->AddFolk(EFigure::Crew,i*4,X0+9.2,Y0+20.6,Ground+.03,20.,0.,true);
        Pawn->AddFolk(EFigure::Crew,i*4+1,X0-.4,Y0+8.2,Ground+.03,150.,0.,true);
        W.Askers.Add({On(9.2,20.6,1.85),0}); W.Askers.Add({On(-.4,8.2,1.85),16});
        if(i==0) { Pawn->AddFolk(EFigure::Crew,6,X0-6.2,Y0+3.4,Ground+.03,-100.,0.,true); W.Askers.Add({On(-6.2,3.4,1.85),12}); }
        Pawn->AddFolk(EFigure::Crew,i*4+2,X0+24.,Y0+36.1,Ground+.03,180.,9.);
        Pawn->AddFolk(EFigure::Crew,i*4+3,X0+Work::DumpX-5.,Y0+Work::DumpY+4.,Ground+.03,-60.,0.,true);
        for(int k=0;k<3;k++) Pawn->AddFolk(EFigure::Kids,i*3+k,X0+10.8+k*1.6,Y0+30.6+.3*(k%2),Ground+.03,-90.,0.,k!=1);
        Pawn->AddFolk(EFigure::Town,i*5+2,X0+16.4,Y0+31.,Ground+.03,-95.,0.,false);
        // The yard of the garbage truck: a square of concrete with three walls round a heap.
        const FVector Y1=On(Work::DumpX,Work::DumpY);
        Put(Box,Concrete,{Y1.X,Y1.Y,Ground+.02},{15.,12.,.06});
        Put(Box,0x8f979c,{Y1.X,Y1.Y+5.6,Ground+.9},{11.,.4,1.8}); Wall(Y1.X,Y1.Y+5.6,11.,.4,Ground+1.8);
        for(int k=0;k<3;k++) {
            static const TCHAR* Boxes[]={TEXT("BoxRed"),TEXT("BoxBlue"),TEXT("BoxYellow")};
            Kit(Boxes[k],{Y1.X-4.4+k*4.4,Y1.Y+7.3,Ground+1.25},0.);
        }
        Wall(Y1.X,Y1.Y+7.3,12.,2.5,Ground+2.5);
    }
    static const TCHAR* Names[Work::Things]={TEXT("BoxRed"),TEXT("BoxBlue"),TEXT("Crate"),TEXT("Crate"),TEXT("Pipes"),TEXT("Bell")};
    for(const auto& C:G.yards.cargo) W.Cargo.Add(Kit(Names[C.kind],{C.x.x,C.x.y,C.x.z}));
    static const TCHAR* Bins[3][2]={{TEXT("BinGreen"),TEXT("CapGreen")},{TEXT("BinBlue"),TEXT("CapBlue")},{TEXT("BinOrange"),TEXT("CapOrange")}};
    for(int i=0;i<int(Work::Street().size());i++) {
        const auto& B=Work::Street()[size_t(i)];
        const bool Across=B.y<-20. && B.y>-75.;
        const double Heading=Across?(Work::Facing(B).x>0.?0.:180.):(Work::Facing(B).y>0.?90.:-90.);
        auto* Bin=KitPiece(nullptr,TEXT("Work"),Bins[i%3][0],{B.x,B.y,Ground+.03},Heading);
        W.Bins.Add(Bin);
        W.Homes.Add(Bin?Bin->GetRelativeTransform():FTransform::Identity);
        W.Caps.Add(Bin?KitPiece(Bin,TEXT("Work"),Bins[i%3][1],{-.42,0.,1.2},0.):nullptr);
    }
    static const TCHAR* Sacks[3]={TEXT("BagA"),TEXT("BagB"),TEXT("BagC")};
    for(int i=0;i<int(G.yards.bags.size());i++) {
        auto* Bag=KitPiece(nullptr,TEXT("Work"),Sacks[i%3],{0.,0.,-90.},0.);
        if(Bag) Bag->SetVisibility(false);
        W.Bags.Add(Bag);
    }
    // The cart for behind the tractor, and the round bales beside the field.
    W.Cart=KitPiece(nullptr,TEXT("Work"),TEXT("Cart"),{Work::FarmLeft,Work::FarmTop,-90.},0.);
    if(W.Cart) {
        for(int k=0;k<2;k++) W.CartWheels[k]=KitPiece(W.Cart,TEXT("Work"),TEXT("CartWheel"),{0.,k?1.05:-1.05,.46},k?0.:180.);
        W.Cart->SetVisibility(false,true);
    }
    for(int i=0;i<Work::Rounds;i++) { const Pose At=Work::Home(i); W.Bales.Add(KitPiece(nullptr,TEXT("Work"),TEXT("Bale"),{At.x,At.y,At.z},FMath::RadiansToDegrees(At.yaw))); }
    W.Furrows=KitRow(TEXT("Work"),TEXT("Furrow"),420.f);
    if(W.Furrows) {
        TArray<FTransform> Rows;
        for(int j=0;j<Work::RowsY;j++) for(int i=0;i<Work::RowsX;i++) Rows.Add(FTransform(FRotator(0.,0.,0.),Point(Work::FarmLeft+i+.5,Work::FarmTop+j+.5,Ground-.6)));
        W.Furrows->AddInstances(Rows,false,false,false);
        W.Soil.Init(0,Rows.Num());
        W.Furrows->SetVisibility(false);
    }
    if(auto* Stalks=KitRow(TEXT("Work"),TEXT("Stubble"),190.f)) {
        W.Straw=Stalks;
        TArray<FTransform> Rows;
        for(int k=0;k<Work::RowsX*Work::RowsY;k++) Rows.Add(FTransform(FRotator(0.,k*7%2?180.:0.,0.),FVector(Work::FarmLeft+k%Work::RowsX+.5,Work::FarmTop+k/Work::RowsX+.5,Ground)*100.));
        Stalks->AddInstances(Rows,false,false,false);
        Stalks->SetCastShadow(false);
    }
}

// The sand itself. After the land, because it lies in the squares that were left out there.
void FIslandBuilder::Sandpits()
{
    Pawn->ShowLoading(.48);
    auto& G=Pawn->Game;
    for(int i=0;i<Work::Sites;i++) {
        const auto& Pit=G.yards.sites[size_t(i)].pit;
        auto& V=Pawn->Workshop.Sites[i];
        constexpr int Side=Work::Side;
        V.Base.SetNum(Side*Side);
        for(int y=0;y<Side;y++) for(int x=0;x<Side;x++) {
            const double X=Pit.x+x*Work::Cell,Y=Pit.y+y*Work::Cell,H=Drawn(X,Y);
            V.Base[y*Side+x]=float(H);
            V.P.Add(Point(X,Y,H)); V.N.Add(FVector::UpVector); V.UV.Add({X*.01,Y*.01}); V.Country.Add(FVector2D::ZeroVector);
            V.C.Emplace(0.f,float(Shading(X,Y)),1.f,1.f);
            if(x && y) { const int a=y*Side+x; V.I.Append({a-Side-1,a-1,a,a-Side-1,a,a-Side}); }
        }
        V.Sand=Part<UProceduralMeshComponent>();
        V.Sand->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        V.Sand->CreateMeshSection_LinearColor(0,V.P,V.I,V.N,V.UV,V.Country,TArray<FVector2D>(),TArray<FVector2D>(),V.C,TArray<FProcMeshTangent>(),false,false);
        V.Sand->SetMaterial(0,Pawn->Living(MaterialNamed(TEXT("Meadow"))));
    }
}
