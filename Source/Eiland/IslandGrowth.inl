// What stands fast on the land beside the trees: bushes at the edge of the wood, stumps and trunks, stones with moss.
// The grass and the flowers that travel with him are in IslandGrowth.cpp.

// The names the rest of the world uses for plants and stones, and what we have for them.
UStaticMesh* FIslandBuilder::LandMesh(const FString& Name)
{
    static const TMap<FString,FString> Ours={
        {TEXT("grass_tuft_a"),TEXT("tuft_a")},{TEXT("grass_tuft_b"),TEXT("tuft_b")},{TEXT("flowers_patch_a"),TEXT("flowers_mix")},{TEXT("flowers_patch_b"),TEXT("flowers_daisy")},
        {TEXT("reeds_clump_a"),TEXT("reeds_a")},{TEXT("lily_pads_a"),TEXT("lilypads_a")},
        {TEXT("rock_a"),TEXT("stone_moss_b7")},{TEXT("rock_a2"),TEXT("stone_moss_b5")},{TEXT("rock_a3"),TEXT("stone_moss_b6")},
        {TEXT("rock_b"),TEXT("stone_moss_b1")},{TEXT("rock_b2"),TEXT("stone_moss_b2")},{TEXT("rock_b3"),TEXT("stone_moss_b3")},
        {TEXT("rock_c"),TEXT("stone_moss_a1")},{TEXT("rock_c2"),TEXT("stone_moss_a2")},{TEXT("rock_c3"),TEXT("stone_moss_a3")}};
    const FString* Other=Ours.Find(Name);
    return AIslandPilot::LandModel(Other?*Other:Name);
}

UInstancedStaticMeshComponent* FIslandBuilder::Bed(const FString& Name,bool bShadow,float Cull)
{
    if(auto** Known=Beds2.Find(Name)) return *Known;
    auto* Row=AIslandPilot::LandModel(Name)?Pawn->LandRow(Name,bShadow,Cull):nullptr;
    if(Row) { Row->WorldPositionOffsetDisableDistance=6000; Row->MarkRenderStateDirty(); }
    return Beds2.Add(Name,Row);
}

// Nothing is built, driven or fetched within `Round` metres.
bool FIslandBuilder::Free(double X,double Y,double Round) const
{
    for(double Dy=-Round;Dy<=Round+.01;Dy+=FMath::Max(1.9,Round*.5)) for(double Dx=-Round;Dx<=Round+.01;Dx+=FMath::Max(1.9,Round*.5)) if(Pawn->GroundAt(X+Dx,Y+Dy)&3) return false;
    for(const Pickup& Each:Pawn->Game.pickups) if(FMath::Abs(Each.x-X)<Round+3. && FMath::Abs(Each.y-Y)<Round+3.) return false;
    return !Cleared(X,Y) && !InPark(X,Y);
}

void FIslandBuilder::Undergrowth()
{
    if(!AIslandPilot::LandModel(TEXT("bush_rhodo_foliage"))) return;
    // How many trees stand near every spot, in squares of twelve metres.
    TMap<FIntPoint,int32> Crowded;
    const auto Square=[](double X,double Y) { return FIntPoint(FMath::FloorToInt(X/12.),FMath::FloorToInt(Y/12.)); };
    for(int i=0;i<Planted;i++) if(const FVector& S=Stems[i];true) Crowded.FindOrAdd(Square(S.X,S.Y))++;
    const auto Around=[&](double X,double Y) { int N=0; const FIntPoint C=Square(X,Y); for(int j=-1;j<=1;j++) for(int i=-1;i<=1;i++) if(const int32* K=Crowded.Find(C+FIntPoint(i,j))) N+=*K; return N; };
    FRandomStream Luck(90210);
    TMap<FString,TArray<FTransform>> Rows,Shaded;      // deep in a wood a bush stands in the shade already: it throws none of its own
    int Bushes=0,Hard2=0;
    const auto Bush=[&](const TCHAR* Kind,double X,double Y,double Size,bool bShade) {
        const FTransform Where(FRotator(0.,Luck.FRandRange(0.f,360.f),0.),Point(X,Y,Drawn(X,Y)-.06),FVector(Size,Size,Size*Luck.FRandRange(.85f,1.15f)));
        for(const TCHAR* Half:{TEXT("_wood"),TEXT("_foliage")}) if(AIslandPilot::LandModel(FString(Kind)+Half)) (bShade?Shaded:Rows).FindOrAdd(FString(Kind)+Half).Add(Where);
        Bushes++;
    };
    const TArray<FVector> Trees(Stems.GetData(),Planted);       // the woods of the biomes have rows for their own bushes and stones
    for(const FVector& S:Trees) {
        const int Near=Around(S.X,S.Y);
        const double Z=Drawn(S.X,S.Y),Frost=Snowfield(S.X,S.Y,Z);
        if(Near<4 || Frost>.45) continue;
        // Bushes stand under and beside the trees, thickest along the edge of a wood.
        const bool Edge=Near<11;
        for(int k=0;k<(Edge?2:1);k++) if(Luck.FRand()<(Edge?.62:.34)) {
            const double A=Luck.FRandRange(0.f,6.2832f),D=Luck.FRandRange(2.2f,5.5f),X=S.X+FMath::Cos(A)*D,Y=S.Y+FMath::Sin(A)*D;
            if(!Free(X,Y,1.9)) continue;
            const float Pick=Luck.FRand();
            Bush(Pick<.42f?TEXT("bush_a"):Pick<.72f?TEXT("bush_b"):Pick<.86f?TEXT("bush_c"):TEXT("bush_rhodo"),X,Y,Luck.FRandRange(.65f,1.35f),!Edge);
        }
        const float Dice=Luck.FRand();
        const double A=Luck.FRandRange(0.f,6.2832f),D=Luck.FRandRange(2.6f,5.f),X=S.X+FMath::Cos(A)*D,Y=S.Y+FMath::Sin(A)*D;
        if(Dice>.19f || !Free(X,Y,6.)) continue;
        const double Here=Drawn(X,Y),Turn=Luck.FRandRange(0.f,360.f);
        const FVector Slope=FVector(Drawn(X-1.5,Y)-Drawn(X+1.5,Y),Drawn(X,Y-1.5)-Drawn(X,Y+1.5),3.).GetSafeNormal();
        const FQuat Lie=FQuat::FindBetweenNormals(FVector::UpVector,Slope)*FQuat(FRotator(0.,Turn,0.));
        if(Dice<.07f) Rows.FindOrAdd(Dice<.035f?TEXT("stone_stump_a"):TEXT("stone_stump_b")).Add(FTransform(Lie,Point(X,Y,Here-.05),FVector(Luck.FRandRange(.9f,1.5f))));
        else if(Dice<.10f) {
            // A tree that fell long ago: he can climb over it, a car stops against it.
            const double Size=Luck.FRandRange(1.1f,1.7f);
            Rows.FindOrAdd(TEXT("stone_trunk_b")).Add(FTransform(Lie,Point(X,Y,Here-.10),FVector(Size)));
            Bulk(X,Y,1.75*Size,.32*Size,Turn,Here+.62*Size); Hard2++;
        } else if(Dice<.14f) Rows.FindOrAdd(TEXT("stone_trunk_a")).Add(FTransform(Lie,Point(X,Y,Here-.02),FVector(Luck.FRandRange(1.f,1.9f))));
        else {
            static const TCHAR* Stones[]={TEXT("stone_moss_a1"),TEXT("stone_moss_a2"),TEXT("stone_moss_a4"),TEXT("stone_moss_a5"),TEXT("stone_moss_b1"),TEXT("stone_moss_b3"),TEXT("stone_moss_b6"),TEXT("stone_moss_a6")};
            const int Which=Luck.RandRange(0,7); const double Size=Luck.FRandRange(.45f,1.25f);
            Rows.FindOrAdd(Stones[Which]).Add(FTransform(Lie,Point(X,Y,Here-.16*Size),FVector(Size)));
            if(Size>.55) { Wall(X,Y,1.7*Size,1.7*Size,Here+.95*Size); Hard2++; }
        }
    }
    for(auto& Row:Rows) if(auto* Group=Bed(Row.Key)) Group->AddInstances(Row.Value,false,false);
    for(auto& Row:Shaded) if(auto* Group=Pawn->LandRow(Row.Key,false,0.f)) { Group->WorldPositionOffsetDisableDistance=6000; Group->MarkRenderStateDirty(); Group->AddInstances(Row.Value,false,false); }
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_GROWTH %d bushes, %d hard things in %d kinds"),Bushes,Hard2,Rows.Num());
    LeafHeaps(); RockFaces(); Shores(); Crops(); Falls(); Pond();
}

// Things to run through on the way: heaps of autumn leaves beside the paths, and puddles of mud where the ground is flat and shaded.
void FIslandBuilder::LeafHeaps()
{
    auto& Gr=Pawn->Growth;
    FRandomStream Luck(60611);
    const auto Beside=[&](double X,double Y,double Far) { for(int k=0;k<12;k++) if(Pawn->GroundAt(X+FMath::Cos(k*.5236)*Far,Y+FMath::Sin(k*.5236)*Far)&3) return true; return false; };
    const auto Level=[&](double X,double Y,double R) { const double Z=Drawn(X,Y); double Off=0.; for(int k=0;k<8;k++) Off=FMath::Max(Off,FMath::Abs(Drawn(X+FMath::Cos(k*.785)*R,Y+FMath::Sin(k*.785)*R)-Z)); return Off; };
    TArray<FTransform> Flat;
    const auto Heap=[&](double X,double Y) {
        const double Size=Luck.FRandRange(1.15f,1.75f),Z=Drawn(X,Y)-.03,Yaw=Luck.FRandRange(0.f,360.f);
        Gr.Heaps.Add({FVector(X,Y,Z),Size,Yaw,-1.});
        for(int k=0;k<4;k++) { const double A=Luck.FRandRange(0.f,6.28f),R=Size*Luck.FRandRange(.5f,1.5f),Px=X+FMath::Cos(A)*R,Py=Y+FMath::Sin(A)*R; Flat.Add(FTransform(FRotator(0.,A*57.,0.),Point(Px,Py,Drawn(Px,Py)-.01),FVector(Luck.FRandRange(.8f,1.2f)))); }
    };
    // First round his own house, then along the paths and roads that run by trees.
    const auto Apart=[&](double X,double Y,double Far) { for(const auto& H:Gr.Heaps) if(FMath::Abs(H.At.X-X)<Far && FMath::Abs(H.At.Y-Y)<Far) return false; for(const auto& M:Gr.Muds) if(FMath::Abs(M.At.X-X)<6. && FMath::Abs(M.At.Y-Y)<6.) return false; return true; };
    const FVector2D Home(-750.,480.);
    for(int i=0;i<900 && Gr.Heaps.Num()<9;i++) { const double A=Luck.FRandRange(0.f,6.2832f),R=Luck.FRandRange(26.f,120.f),X=Home.X+FMath::Cos(A)*R,Y=Home.Y+FMath::Sin(A)*R; if(Apart(X,Y,17.) && Free(X,Y,2.4) && Beside(X,Y,7.) && Level(X,Y,1.4)<.22 && Terrain(X,Y)>2.) Heap(X,Y); }
    const auto Shuffled=[&](int i) { return int((int64(i)*7919+13)%FMath::Max(1,Stems.Num())); };      // all over the world, not only in its first corner
    const auto Leafy=[](double X,double Y) { const shape::Biome B=shape::CountryAt(X,Y).first; return B==shape::Biome::Wood || B==shape::Biome::Meadow || B==shape::Biome::Flowers || B==shape::Biome::Town; };
    for(int i=0;i<Stems.Num() && Gr.Heaps.Num()<330;i++) {
        const FVector& S=Stems[Shuffled(i)]; if(!Leafy(S.X,S.Y)) continue; const double A=Luck.FRandRange(0.f,6.2832f),R=Luck.FRandRange(2.f,5.f),X=S.X+FMath::Cos(A)*R,Y=S.Y+FMath::Sin(A)*R;
        if(!Beside(X,Y,8.) || !Free(X,Y,2.4) || !Apart(X,Y,38.) || Level(X,Y,1.4)>.25 || Desert(X,Y)>.1 || Snowfield(X,Y,Drawn(X,Y))>.1 || Strand(X,Y)>.05) continue;
        Heap(X,Y);
    }
    if(Gr.Heaps.Num()) {
        TArray<FTransform> All; for(const auto& H:Gr.Heaps) All.Add(FTransform(FRotator(0.,H.Yaw,0.),H.At*100.,FVector(H.Size)));
        Gr.HeapRow=Pawn->LandRow(TEXT("leaves_heap"),true,0.f);
        if(Gr.HeapRow) { Gr.HeapRow->ShadowCacheInvalidationBehavior=EShadowCacheInvalidationBehavior::Auto; Gr.HeapRow->MarkRenderStateDirty(); Gr.HeapRow->AddInstances(All,false,false); }
        if(auto* Group=Bed(TEXT("leaves_flat"),false,80.f)) Group->AddInstances(Flat,false,false);
    }
    // The mud: one flat sheet for each, laid on the land as it is drawn.
    auto* Skin=MaterialAt(TEXT("M_Mud"));
    TArray<FVector> V,N; TArray<FVector2D> UV; TArray<int32> I;
    const auto Mud=[&](double X,double Y,double Size) {
        constexpr int Row=13; const int First=V.Num(); const double Z=Drawn(X,Y);
        for(int j=0;j<Row;j++) for(int i=0;i<Row;i++) {
            const double U=(double(i)/(Row-1)-.5)*2.,W=(double(j)/(Row-1)-.5)*2.,Px=X+U*Size*1.35,Py=Y+W*Size*1.35;
            V.Add(Point(Px,Py,FMath::Lerp(Drawn(Px,Py),Z,.35)+.045)); N.Add(FVector::UpVector); UV.Add({U*1.35,W*1.35});
            if(i && j) { const int A=First+j*Row+i; for(const int T:{A-Row-1,A-1,A,A-Row-1,A,A-Row}) I.Add(T); }
        }
        Gr.Muds.Add({FVector(X,Y,Z),Size,0.});
        Mark(X,Y,Size*.8,Size*.8,0.,2);         // no grass in it, and no road either
    };
    if(Skin) {
        const auto Lone=[&](double X,double Y,double Far) { for(const auto& M:Gr.Muds) if(FMath::Abs(M.At.X-X)<Far && FMath::Abs(M.At.Y-Y)<Far) return false; for(const auto& H:Gr.Heaps) if(FMath::Abs(H.At.X-X)<5. && FMath::Abs(H.At.Y-Y)<5.) return false; return true; };
        for(int i=0;i<900 && Gr.Muds.Num()<4;i++) { const double A=Luck.FRandRange(0.f,6.2832f),R=Luck.FRandRange(34.f,130.f),X=Home.X+FMath::Cos(A)*R,Y=Home.Y+FMath::Sin(A)*R; if(Lone(X,Y,30.) && Free(X,Y,3.6) && Beside(X,Y,11.) && Level(X,Y,2.2)<.12 && Terrain(X,Y)>2.) Mud(X,Y,Luck.FRandRange(1.5f,2.2f)); }
        for(int i=0;i<Stems.Num() && Gr.Muds.Num()<110;i+=3) {
            const FVector& S=Stems[Shuffled(i+1)]; const double A=Luck.FRandRange(0.f,6.2832f),R=Luck.FRandRange(3.f,7.f),X=S.X+FMath::Cos(A)*R,Y=S.Y+FMath::Sin(A)*R;
            if(!Beside(X,Y,12.) || !Lone(X,Y,85.) || !Free(X,Y,3.6) || Level(X,Y,2.2)>.13 || Desert(X,Y)>.1 || Snowfield(X,Y,Drawn(X,Y))>.1 || Strand(X,Y)>.05 || Terrain(X,Y)<2.) continue;
            Mud(X,Y,Luck.FRandRange(1.4f,2.7f));
        }
        if(V.Num()) {
            auto* Mesh=Part<UProceduralMeshComponent>(); Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); Mesh->SetCastShadow(false);
            Mesh->CreateMeshSection_LinearColor(0,V,I,N,UV,TArray<FVector2D>(),TArray<FVector2D>(),TArray<FVector2D>(),TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false);
            Mesh->SetMaterial(0,Skin);
        }
    }
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_HEAPS %d heaps of leaves, %d puddles, first heap %.0f %.0f, first mud %.0f %.0f"),Gr.Heaps.Num(),Gr.Muds.Num(),Gr.Heaps.Num()?Gr.Heaps[0].At.X:0.,Gr.Heaps.Num()?Gr.Heaps[0].At.Y:0.,Gr.Muds.Num()?Gr.Muds[0].At.X:0.,Gr.Muds.Num()?Gr.Muds[0].At.Y:0.);
}

// Every steep place gets real rock: scanned cliffs, half in the land, turned to where the slope looks. They change nothing
// about where he can go. In the red country they are red, high up they carry snow (the material knows).
void FIslandBuilder::RockFaces()
{
    struct FFace { const TCHAR* Id; double Wide,Deep,High; };
    static const FFace Plain[]={{TEXT("stone_coast_a"),40.9,8.6,9.8},{TEXT("stone_crag_a"),10.2,5.2,10.2},{TEXT("stone_face_a"),4.95,3.8,3.56}},
                       Rust[]={{TEXT("stone_redcliff_b"),20.2,6.6,7.},{TEXT("stone_redcliff_a"),8.3,4.4,4.8}};
    constexpr double Step=13.; constexpr int Nx=2*int(world::HalfX/Step),Ny=2*int(world::HalfY/Step);
    struct FSpot { int Face; bool bRust; FTransform At; Block Solid; bool bSolid; };
    TArray<TArray<FSpot>> Lines; Lines.SetNum(Ny);
    ParallelFor(Ny,[&](int32 J) {
        for(int I=0;I<Nx;I++) {
            const uint32 Seed=HashCombine(GetTypeHash(I*3+1),GetTypeHash(J*5+2));
            const auto Dice=[&](int K) { uint32 V=Seed+K*7919u; V^=V>>16; V*=0x7feb352du; V^=V>>15; V*=0x846ca68bu; V^=V>>16; return (V&0xffffff)/16777216.; };
            const double X=(I-Nx/2+Dice(1)*.8)*Step,Y=(J-Ny/2+Dice(2)*.8)*Step;
            const double Z=Drawn(X,Y); if(Z<.5) continue;
            FVector2D G((Drawn(X+7.,Y)-Drawn(X-7.,Y))/14.,(Drawn(X,Y+7.)-Drawn(X,Y-7.))/14.);
            const double Steep=G.Size(); if(Steep<.95) continue;
            if(shape::Part(shape::Biome::Lava,X,Y)>.2) continue;                                   // the volcano has walls of basalt of its own (IslandZuidWanden.inl): pale stone with moss does not belong there
            // In the snow the rock comes through in bands and heads with clean snow between them, large and small, and never as single slabs on a white slope.
            const double Cold=Snowfield(X,Y,Z);
            const double Head=FMath::PerlinNoise2D(FVector2D(X+Z*.6,Y-Z*.4)/83.)+.45*FMath::PerlinNoise2D(FVector2D(X-311.,Y+97.)/29.);
            const double Bare=FMath::Clamp((Head-.02)*3.4,0.,1.);
            const double Often=Steep>2.4?.95:Steep>1.5?.62:.26,Heads=Steep>2.4?.22+.73*Bare:Bare*(Steep>1.5?.95:.55);
            if(Dice(3)>FMath::Lerp(Often,Heads,FMath::Min(1.,Cold*1.5))) continue;
            if(dino::Near(X,Y) && FMath::Square(X-dino::Volcano.X())+FMath::Square(Y-dino::Volcano.Y())<88.*88.) continue;      // round a cone they stick out into the sky
            const FVector2D Out=-G/Steep;
            const double Drop=FMath::Clamp(Drawn(X-Out.X*11.,Y-Out.Y*11.)-Drawn(X+Out.X*11.,Y+Out.Y*11.),4.,60.);
            const bool bRust=Desert(X,Y)>.4 || shape::RedRock(X,Y)>.5;
            int Which=bRust?(Drop>13. && Dice(4)<.6?0:1):Drop>24. && Dice(4)<.55?0:Drop>11. || Dice(4)<.5?1:2;
            // Broad pieces need a wall that is straight over their whole width.
            if(!bRust && Which==0) {
                const FVector2D Along(-Out.Y,Out.X); double Bend=0.;
                for(double S:{-1.,1.}) { const double Zs=Drawn(X+Along.X*S*20.,Y+Along.Y*S*20.); Bend=FMath::Max(Bend,FMath::Abs(Zs-Z)); }
                if(Bend>Drop*.42) Which=1;
            }
            const FFace& F=bRust?Rust[Which]:Plain[Which];
            double Size=FMath::Clamp(Drop*(Which==0?1.25:.95)/F.High,.8,Which==0 && !bRust?2.4:3.)*FMath::Lerp(.85+.35*Dice(5),.5+.45*Bare+.35*Dice(5),FMath::Min(1.,Cold));      // large in the heart of a head, small at its edge
            const double Lean=(90.-FMath::RadiansToDegrees(FMath::Atan(Steep)))*.84+(Dice(9)-.5)*14.*Cold;
            // No rock stands out above the hill it belongs to: its top corners have land close behind them.
            const FVector2D Across(-Out.Y,Out.X);
            const auto Buried=[&](double K) {
                const double Up=F.High*K*.5*FMath::Cos(FMath::DegreesToRadians(Lean)),Back=F.High*K*.5*FMath::Sin(FMath::DegreesToRadians(Lean));
                for(double S:{-.42,0.,.42}) { double Best=-99.; for(double B:{0.,3.,7.}) Best=FMath::Max(Best,Drawn(X-Out.X*(Back+B)+Across.X*F.Wide*K*S,Y-Out.Y*(Back+B)+Across.Y*F.Wide*K*S)); if(Z+Up>Best+.35+.12*K) return false; }
                return true; };
            // Nor does its back come out on the other side of a thin ridge: there it stood as a smooth tooth against the sky.
            const auto Inside=[&](double K) {
                const double Ca=FMath::Cos(FMath::DegreesToRadians(Lean)),Sa=FMath::Sin(FMath::DegreesToRadians(Lean)),In=F.Deep*K*.9-(1.1+.25*K); int Bare=0;
                for(double S:{-.42,0.,.42}) for(double T:{-.3,.05,.42}) { const double Up=F.High*K*T,Off=-Up*Sa-In*Ca; Bare+=Z+Up*Ca-In*Sa>Drawn(X+Out.X*Off+Across.X*F.Wide*K*S,Y+Out.Y*Off+Across.Y*F.Wide*K*S)+1.; }
                return Bare<2; };
            const auto Fits=[&](double K) { return Buried(K) && Inside(K); };
            for(int Try=0;Try<5 && !Fits(Size);Try++) Size*=.72;
            if(Size<.55 || !Fits(Size)) continue;
            const double Round=F.Wide*Size*.5;
            bool Clear=true;
            for(double A=0.;A<6.2 && Clear;A+=.785) for(double R:{Round*.55,Round*1.05}) if(Pawn->GroundAt(X+FMath::Cos(A)*R,Y+FMath::Sin(A)*R)&3) { Clear=false; break; }
            if(!Clear || (Pawn->GroundAt(X,Y)&3)) continue;
            // The scans look along their own +Y, and lie back against the slope as Buried and Inside reckon. Until 24 December they leaned out of it, their smooth backs to the sky.
            const FQuat Turn=FQuat(FRotator(0.,FMath::RadiansToDegrees(FMath::Atan2(Out.Y,Out.X))-90.+(Dice(6)-.5)*22.,0.))*FQuat(FVector(1.,0.,0.),FMath::DegreesToRadians(Lean));
            const FVector Front=Turn.RotateVector(FVector(0.,1.,0.)),Tall=Turn.RotateVector(FVector(0.,0.,1.));
            const FVector Foot=FVector(X,Y,Z)-Tall*(F.High*Size*.5)-Front*(F.Deep*Size*.5-(1.1+.25*Size)*FMath::Lerp(1.,.35+.75*Dice(8),FMath::Min(1.,Cold)));
            // Where he can walk up to it from below, on a beach or along a road, the rock stops him where he sees it.
            const double Fore=.75+.2*Size,Ahead=Fore+3.; const FVector2D Low(X+Out.X*Ahead,Y+Out.Y*Ahead);
            const bool bSolid=Z>.2 && FMath::Abs(Drawn(Low.X+Out.X*3.,Low.Y+Out.Y*3.)-Drawn(Low.X,Low.Y))<1.9 && Drawn(Low.X,Low.Y)>-.6;
            Block Solid{X+Out.X*(Fore-2.2)*.5,Y+Out.Y*(Fore-2.2)*.5,(Fore+2.2)*.5,F.Wide*Size*.36,Z+F.High*Size*.42*FMath::Cos(FMath::DegreesToRadians(Lean))}; Solid.turn=FMath::Atan2(Out.Y,Out.X);
            if(const FVector Mid=Foot+Tall*(F.High*Size*.5),U=FVector::CrossProduct(Front,Tall)*(F.Wide*Size*.5),V=Front*(F.Deep*Size*.5),T=Tall*(F.High*Size*.5);brug::Steekt({Mid.X,Mid.Y,Mid.Z},{U.X,U.Y,U.Z},{V.X,V.Y,V.Z},{T.X,T.Y,T.Z})) continue;      // no rock through a tunnel or on a road, however wide it is
            Lines[J].Add({Which,bRust,FTransform(Turn,Foot*100.,FVector(Size*(Dice(7)<.5?-1.:1.),Size,Size)),Solid,bSolid});
        }
    });
    TMap<FString,TArray<FTransform>> Rows; int Count=0,Firm=0;
    for(const auto& Line:Lines) for(const FSpot& S:Line) { Rows.FindOrAdd((S.bRust?Rust:Plain)[S.Face].Id).Add(S.At); Count++; Firm+=S.bSolid; }          // solid as they are drawn: S(Solids), the last step. A flat slab behind each stood out beside it.
    for(auto& Row:Rows) if(auto* Group=Bed(Row.Key)) { Group->bAffectDistanceFieldLighting=true; Group->MarkRenderStateDirty(); Group->AddInstances(Row.Value,false,false); }
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_CLIFFS %d, %d of them he can walk up to"),Count,Firm);
}

// Reeds and lilies in the lakes, stones and shells and washed-up wood along the sea.
void FIslandBuilder::Shores()
{
    FRandomStream Luck(4711);
    TMap<FString,TArray<FTransform>> Rows;
    const auto Lay2=[&](const TCHAR* Id,double X,double Y,double Z,double Size,bool bLevel=false) {
        const FVector Slope=bLevel?FVector::UpVector:FVector(Drawn(X-1.,Y)-Drawn(X+1.,Y),Drawn(X,Y-1.)-Drawn(X,Y+1.),2.).GetSafeNormal();
        Rows.FindOrAdd(Id).Add(FTransform(FQuat::FindBetweenNormals(FVector::UpVector,Slope)*FQuat(FRotator(0.,Luck.FRandRange(0.f,360.f),0.)),Point(X,Y,Z),FVector(Size)));
    };
    // The beach.
    for(int i=0;i<900;i++) {
        const double X=BeachX+Luck.FRandRange(-84.f,14.f),Y=BeachY+Luck.FRandRange(-138.f,138.f),Z=Drawn(X,Y);
        if(Z<.25 || Z>3.4 || (Pawn->GroundAt(X,Y)&3)) continue;
        const float Dice=Luck.FRand();
        if(Z<1.5 && Dice<.40f) Lay2(TEXT("stone_shell_a"),X,Y,Z-.01,Luck.FRandRange(1.1f,2.6f));
        else if(Z<1.8 && Dice<.75f) Lay2(Dice<.58f?TEXT("stone_stone_a"):TEXT("stone_stone_b"),X,Y,Z-.02,Luck.FRandRange(.6f,1.6f));
        else if(Dice>.985f && Z>.8) Lay2(TEXT("stone_trunk_a"),X,Y,Z-.03,Luck.FRandRange(.9f,1.5f));
        else if(Dice>.975f && Z>1.4 && Free(X,Y,4.)) Lay2(TEXT("stone_trunk_b"),X,Y,Z-.12,Luck.FRandRange(.7f,1.f));
    }
    // The line the waves left: shells and pebbles close together, all along the beach, for him to look for.
    for(double Y=BeachY-136.;Y<BeachY+136.;Y+=.30) {
        const double Aim=.62+.42*FMath::PerlinNoise2D(FVector2D(Y/17.,3.7))+Luck.FRandRange(-.20f,.24f); double X=BeachX+30.;
        for(int k=0;k<260 && Drawn(X,Y)>Aim;k++) X-=.5;
        X+=Luck.FRandRange(-.5f,.5f); const double Z=Drawn(X,Y);
        if(Z<.2 || Z>1.7 || (Pawn->GroundAt(X,Y)&3)) continue;
        const float Dice=Luck.FRand();
        if(Dice<.62f) Lay2(TEXT("stone_shell_a"),X,Y,Z-.01,Luck.FRandRange(1.3f,3.2f)); else if(Dice<.93f) Lay2(Dice<.78f?TEXT("stone_stone_a"):TEXT("stone_stone_b"),X,Y,Z-.02,Luck.FRandRange(.5f,1.3f)); else if(Dice>.985f) Lay2(TEXT("stone_trunk_a"),X,Y,Z-.02,Luck.FRandRange(.8f,1.4f));
    }
    // And every other shore that is not a cliff: boulders half in the water, stones, now and then a shell.
    int Rocks=0;
    for(int i=0;i<90000 && Rocks<4200;i++) {
        const double X=Luck.FRandRange(-6400.f,6400.f),Y=Luck.FRandRange(-4900.f,4900.f),H=Terrain(X,Y);
        if(H<-1.6 || H>1.9 || dino::Near(X,Y) || (Pawn->GroundAt(X,Y)&3) || Strand(X,Y)>.02 || !Free(X,Y,5.)) continue;       // Dino-eiland has its own stones
        const float Dice=Luck.FRand(); const double Z=Drawn(X,Y); Rocks++;
        static const TCHAR* Big[]={TEXT("stone_moss_a1"),TEXT("stone_moss_a2"),TEXT("stone_moss_a3"),TEXT("stone_moss_a4"),TEXT("stone_moss_a5"),TEXT("stone_moss_a6")};
        if(Dice<.30f) { const double Size=Luck.FRandRange(.6f,1.9f); const int K=Luck.RandRange(0,5); Lay2(Big[K],X,Y,Z-.35*Size,Size); if(Size>.9 && Z>-.8) Wall(X,Y,1.8*Size,1.8*Size,Z+.85*Size); }
        else if(Dice<.75f) Lay2(TEXT("stone_moss_b5"),X,Y,Z-.12,Luck.FRandRange(.25f,.8f));
        else if(Z>.2) Lay2(TEXT("stone_shell_a"),X,Y,Z,Luck.FRandRange(1.1f,2.2f));
    }
    for(auto& Row:Rows) if(auto* Group=Bed(Row.Key,true,Row.Key.Contains(TEXT("shell")) || Row.Key.Contains(TEXT("stone_stone"))?90.f:0.f)) Group->AddInstances(Row.Value,false,false);
}

// The fields of the farm: tulips in rows, corn that is higher than he is, and sunflowers. He can run and drive through all of it;
// what he trod down stays down for minutes (IslandGrowth.cpp).
void FIslandBuilder::Crops()
{
    FRandomStream Luck(1151);
    TMap<FString,TArray<FTransform>> Rows;
    const auto Add=[&](const FString& Id,double X,double Y,double Turn,double Size,double High=1.) {
        Rows.FindOrAdd(Id).Add(FTransform(FRotator(0.,Turn,0.),Point(X,Y,Drawn(X,Y)-.02),FVector(Size,Size,Size*High)));
    };
    static const TCHAR* Kinds[]={TEXT("tulips_red"),TEXT("tulips_yellow"),TEXT("tulips_pink"),TEXT("tulips_violet"),TEXT("tulips_orange"),TEXT("tulips_white")};
    // A bed is four metres long: none lies with its middle or an end on the road that runs through the field.
    for(int i=0;i<14;i++) for(int k=0;k<3;k++) for(int n=0;n<47;n++) {
        const double X=FarmX-118.-92.+n*4.,Y=FarmY+18.+i*8.4-2.4+k*2.4,Turn=Luck.FRand()<.5f?0.:180.,High=Luck.FRandRange(.9f,1.12f);
        if((Pawn->GroundAt(X-1.9,Y)|Pawn->GroundAt(X,Y)|Pawn->GroundAt(X+1.9,Y))&3) continue;
        Add(Kinds[(i+k*2)%6],X,Y,Turn,1.,High);
    }
    static const TCHAR* Corn[]={TEXT("corn_a"),TEXT("corn_b"),TEXT("corn_c")}; static const TCHAR* Suns[]={TEXT("sunflower_a"),TEXT("sunflower_b"),TEXT("sunflower_c")};
    const auto& Fields=Pawn->Growth.Fields;
    if(Fields.Num()<3) return;
    const FBox2D& C=Fields[1]; const FBox2D& F=Fields[2];
    for(double Y=C.Min.Y+1.;Y<C.Max.Y-.5;Y+=.92) for(double X=C.Min.X+1.;X<C.Max.X-.7;X+=1.5) if(!(Pawn->GroundAt(X,Y)&3))
        Add(Corn[Luck.RandRange(0,2)],X+Luck.FRandRange(-.1f,.1f),Y+Luck.FRandRange(-.06f,.06f),Luck.FRand()<.5f?0.:180.,Luck.FRandRange(.92f,1.1f),Luck.FRandRange(.92f,1.12f));
    for(double Y=F.Min.Y+1.;Y<F.Max.Y-.5;Y+=1.12) for(double X=F.Min.X+1.;X<F.Max.X-.7;X+=1.28) if(!(Pawn->GroundAt(X,Y)&3))
        Add(Suns[Luck.RandRange(0,2)],X+Luck.FRandRange(-.12f,.12f),Y+Luck.FRandRange(-.08f,.08f),Luck.FRandRange(-14.f,14.f),Luck.FRandRange(.88f,1.1f),Luck.FRandRange(.9f,1.12f));
    for(auto& Row:Rows) if(auto* Group=Bed(Row.Key)) Group->AddInstances(Row.Value,false,false);
}

// The pond behind the farm: standing water with an uneven edge, reeds and lilies along it, stones. The ducks swim there, and it splashes round his feet.
void FIslandBuilder::Pond()
{
    Vijver(FarmX+150.,FarmY+96.,20.,12.,1152,-.55);
    Vijver(CircuitX+70.,CircuitY-8.,27.,15.,1153,.55);       // the pond in the middle of the kart track; its open side looks at the finish
}
void FIslandBuilder::Vijver(double X,double Y,double Rx,double Ry,int Seed,double Open)
{
    auto* Skin=MaterialAt(TEXT("M_Pond")); const double Z=Drawn(X,Y);
    if(!Skin) { Put(Cylinder,0x2f7fb5,{X,Y,Z+.05},{Rx*2.,Ry*2.,.06}); return; }
    constexpr int Rings=12,Row=49;
    TArray<FVector> V,N; TArray<FVector2D> UV; TArray<int32> I;
    for(int j=0;j<=Rings;j++) for(int i=0;i<Row;i++) {
        const double A=i*2.*PI/(Row-1),R=1.24*j/Rings,Px=X+FMath::Cos(A)*Rx*R,Py=Y+FMath::Sin(A)*Ry*R;
        V.Add(Point(Px,Py,(R>1.05?FMath::Lerp(Z,Drawn(Px,Py),FMath::Min(1.,(R-1.05)/.12)):Z)+.045)); N.Add(FVector::UpVector); UV.Add({FMath::Cos(A)*R,FMath::Sin(A)*R});
        if(i && j) { const int B=j*Row+i; for(const int T:{B-Row-1,B-1,B,B-Row-1,B,B-Row}) I.Add(T); }
    }
    for(int k=0;k<I.Num();k+=3) if(FVector::CrossProduct(V[I[k+2]]-V[I[k]],V[I[k+1]]-V[I[k]]).Z<0.) Swap(I[k+1],I[k+2]);
    auto* Mesh=Part<UProceduralMeshComponent>(); Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); Mesh->SetCastShadow(false);
    Mesh->CreateMeshSection_LinearColor(0,V,I,N,UV,TArray<FVector2D>(),TArray<FVector2D>(),TArray<FVector2D>(),TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false);
    Mesh->SetMaterial(0,Skin);
    for(double E:{-.45,0.,.45}) Pawn->Growth.Muds.Add({FVector(X+E*Rx,Y,Z),Ry*.79,0.,true});
    FRandomStream Luck(Seed);
    TMap<FString,TArray<FTransform>> Rows;
    const auto Lay2=[&](const TCHAR* Id,double Px,double Py,double Pz,double Size) { Rows.FindOrAdd(Id).Add(FTransform(FRotator(0.,Luck.FRandRange(0.f,360.f),0.),Point(Px,Py,Pz),FVector(Size))); };
    for(int i=0;i<150;i++) {
        const double A=Luck.FRandRange(0.f,6.2832f),Patch=FMath::PerlinNoise1D(A*1.6+4.),Edge=1.+.05*FMath::Sin(A*5.);
        const auto At=[&](double R) { return FVector2D(X+FMath::Cos(A)*Rx*R,Y+FMath::Sin(A)*Ry*R); };
        // On the side of the farm it stays open: there he runs in.
        if(Open<0.?FMath::Cos(A)<Open:FMath::Sin(A)>Open) continue;
        if(Patch>.0) { const auto P=At(Edge*Luck.FRandRange(.90f,1.06f)); Lay2(TEXT("reeds_a"),P.X,P.Y,Z-.12,Luck.FRandRange(.75f,1.2f)); }
        else if(i%5==0) { const auto P=At(Edge*Luck.FRandRange(.62f,.84f)); Lay2(TEXT("lilypads_a"),P.X,P.Y,Z+.06,Luck.FRandRange(.8f,1.3f)); }
        else if(i%5==1) { const auto P=At(Edge*Luck.FRandRange(1.02f,1.12f)); Lay2(i%2?TEXT("stone_moss_b1"):TEXT("stone_moss_b4"),P.X,P.Y,Z-.16,Luck.FRandRange(.35f,.75f)); }
    }
    for(auto& Item:Rows) if(auto* Group=Bed(Item.Key,true,Item.Key.Contains(TEXT("stone"))?90.f:0.f)) Group->AddInstances(Item.Value,false,false);
}

// ---- The waterfall in the canyon: a stream with stones comes down to the edge, seventy metres of falling water, and behind it a
// cave with crystals. A path of planks leads there from the landing stage, dry-shod.
// The bed of the stream is pressed into the land before that is drawn, so this part is called from Lands().
static TArray<FVector> FallStream()
{
    const FVector2D Way[]={{142.,17.},{128.,15.},{113.,13.},{98.,17.},{83.,16.},{68.,9.},{53.,6.},{40.,10.},{28.,10.},{16.,3.},{5.,0.},{-3.,0.}};
    TArray<FVector> Out; double Last=1.e9;
    for(int i=0;i+1<UE_ARRAY_COUNT(Way);i++) for(int k=0;k<6;k++) {
        const auto P=[&](int n) { return Way[FMath::Clamp(n,0,int(UE_ARRAY_COUNT(Way))-1)]; };
        const FVector2D Q=FMath::CubicCRSplineInterpSafe(P(i-1),P(i),P(i+1),P(i+2),-1.,0.,1.,2.,k/6.);
        const double X=FallX+Q.X,Y=FallY+Q.Y;
        Last=FMath::Min(Last-.004,Terrain(FMath::Max(X,FallX+6.),Y)-.07);
        Out.Add({X,Y,Last});
    }
    return Out;
}
void FIslandBuilder::FallBed()
{
    const auto Line=FallStream();
    for(int i=0;i+1<Line.Num();i++) {
        const FVector A=Line[i],B=Line[i+1],D=B-A; if(A.X<FallX+4.) continue;
        const FRotator Way(FMath::RadiansToDegrees(FMath::Atan2(D.Z,D.Size2D())),D.Rotation().Yaw,0.);
        Floors.Add({(A+B)*.5-FVector(0.,0.,.42),{D.Size()+1.5,6.4,.3},Way,false,0});
        Mark((A.X+B.X)*.5,(A.Y+B.Y)*.5,D.Size()*.5+1.,3.9,Way.Yaw,3);
    }
}
void FIslandBuilder::Falls()
{
    auto* Brook=MaterialAt(TEXT("M_Brook")); auto* Water=MaterialAt(TEXT("M_Fall")); auto* Froth=MaterialAt(TEXT("M_Foam")); auto* Bow=MaterialAt(TEXT("M_Bow"));
    if(!Brook || !Water || !Froth) return;
    const auto Line=FallStream();
    const double X=FallX,Y=FallY,Lip=Line.Last().Z;
    const auto Sheet=[&](const TArray<FVector>& P,const TArray<FVector2D>& UV,int Row,UMaterialInterface* Skin,FVector Face=FVector::ZeroVector) {
        TArray<int32> I; TArray<FVector> N; N.Init(FVector::ZeroVector,P.Num());
        for(int j=1;j<P.Num()/Row;j++) for(int i=1;i<Row;i++) { const int A=j*Row+i; for(const int T:{A-Row-1,A-1,A,A-Row-1,A,A-Row}) I.Add(T); }
        for(int k=0;k<I.Num();k+=3) { FVector Nn=FVector::CrossProduct(P[I[k+2]]-P[I[k]],P[I[k+1]]-P[I[k]]); if((Nn|(Face.IsZero()?FVector::UpVector:Face))<0.) { Swap(I[k+1],I[k+2]); Nn=-Nn; } for(int m=0;m<3;m++) N[I[k+m]]+=Nn; }
        for(FVector& V:N) { V=V.GetSafeNormal(); if(Face.IsZero()?V.Z<0.:(V|Face)<0.) V=-V; }
        auto* Mesh=Part<UProceduralMeshComponent>();
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); Mesh->SetCastShadow(false);
        Mesh->CreateMeshSection_LinearColor(0,P,I,N,UV,TArray<FVector2D>(),TArray<FVector2D>(),TArray<FVector2D>(),TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false);
        Mesh->SetMaterial(0,Skin);
        return Mesh;
    };
    // The stream.
    {
        TArray<FVector> P; TArray<FVector2D> UV; double Run=0.; constexpr int Row=9;
        for(int i=0;i<Line.Num();i++) {
            const FVector Ahead=(Line[FMath::Min(i+1,Line.Num()-1)]-Line[FMath::Max(i-1,0)]).GetSafeNormal2D(),Side(-Ahead.Y,Ahead.X,0.);
            if(i) Run+=(Line[i]-Line[i-1]).Size();
            const double Wide=2.5+.5*FMath::Sin(Run*.21)+(i<3?1.4:0.)+3.4*FMath::SmoothStep(15.,0.,(Line.Last()-Line[i]).Size2D());
            for(int k=0;k<Row;k++) { const double U=double(k)/(Row-1); P.Add((Line[i]+Side*((U-.5)*2.*Wide)+FVector(0.,0.,.03*FMath::Sin(Run*1.9+k)))*100.); UV.Add({U,Run}); }
        }
        Sheet(P,UV,Row,Brook);
    }
    for(int i=0;i<Line.Num()-2;i+=2) Pawn->Growth.Muds.Add({Line[i],2.3,0.,true});
    // Stones and green along both banks, and stones in the water that it runs round.
    FRandomStream Luck(2618);
    TMap<FString,TArray<FTransform>> Rows;
    const auto Put2=[&](const TCHAR* Id,FVector At,double Size,double Tilt=0.) { Rows.FindOrAdd(Id).Add(FTransform(FRotator(Luck.FRandRange(-1.f,1.f)*Tilt,Luck.FRandRange(0.f,360.f),Luck.FRandRange(-1.f,1.f)*Tilt),At*100.,FVector(Size))); };
    static const TCHAR* Stones[]={TEXT("stone_moss_b1"),TEXT("stone_moss_b2"),TEXT("stone_moss_b3"),TEXT("stone_moss_b4"),TEXT("stone_moss_b6"),TEXT("stone_moss_a6"),TEXT("stone_moss_a4")};
    for(int i=0;i+1<Line.Num();i++) {
        const FVector Ahead=(Line[i+1]-Line[i]).GetSafeNormal2D(),Side(-Ahead.Y,Ahead.X,0.);
        if(Line[i].X<X+4.) continue;
        for(double S:{-1.,1.}) {
            const FVector Bank=Line[i]+Side*(S*Luck.FRandRange(2.7f,3.3f)),Bank2=(Line[i]+Line[i+1])*.5+Side*(S*Luck.FRandRange(2.5f,3.6f));
            { // What is higher than his knee is solid, and flat enough on top to stand on.
                static const double High[]={.68,1.11,1.15,.66,.65,.97,1.11},Broad[]={1.5,1.2,1.5,1.2,1.4,1.9,2.2};
                const int K=Luck.RandRange(0,6); const double Size=Luck.FRandRange(.8f,1.7f),Top=Line[i].Z-.22+High[K]*Size;
                Put2(Stones[K],FVector(Bank.X,Bank.Y,Line[i].Z-.22),Size,14.);
                if(Top>Terrain(Bank.X,Bank.Y)+.55) Wall(Bank.X,Bank.Y,Broad[K]*Size*.8,Broad[K]*Size*.8,Top-.05);
            }
            Put2(Stones[Luck.RandRange(0,3)],FVector(Bank2.X,Bank2.Y,Bank2.Z-.16),Luck.FRandRange(.5f,1.2f),20.);
            if(Luck.FRand()<.8f) Put2(Luck.FRand()<.5f?TEXT("fern_a"):TEXT("grass_lush_a"),FVector(Bank.X+Side.X*S*1.7,Bank.Y+Side.Y*S*1.7,Drawn(Bank.X+Side.X*S*1.7,Bank.Y+Side.Y*S*1.7)-.05),Luck.FRandRange(.9f,1.4f));
            if(i<14 && Luck.FRand()<.6f) Put2(TEXT("reeds_a"),FVector(Bank.X,Bank.Y,Line[i].Z-.1),Luck.FRandRange(.6f,.9f));
        }
        if(Luck.FRand()<.6f) Put2(Stones[Luck.RandRange(0,3)],Line[i]+Side*Luck.FRandRange(-1.5f,1.5f)-FVector(0.,0.,.24),Luck.FRandRange(.5f,1.05f),18.);
    }
    // The water itself: three veils, one in front of the other, over the lip and down in a curve; and where stones part the stream at the edge
    // a narrow one comes down on either side. Off, Thick: where it leaves the edge, how wide it is there and at the foot, how loose it hangs.
    const double Foot=X-19.;
    const auto Veil=[&](double Off,double Wide0,double Wide1,double Out,double Lift,float Thin,float Shift,int Sort) {
        TArray<FVector> P; TArray<FVector2D> UV; constexpr int Row=25,Steps=52; double Run=0.; FVector Last;
        for(int j=0;j<Steps;j++) {
            const double T=double(j)/(Steps-1),Fall=T*T;          // seconds go evenly, metres do not
            const FVector Mid(FMath::Lerp(X+3.6,Foot,T)-Out*T,Y+Off*(1.+.10*T),FMath::Lerp(Lip+.12+Lift,-.25,Fall)); if(j) Run+=(Mid-Last).Size(); Last=Mid;
            const double Wide=FMath::Lerp(Wide0,Wide1,FMath::Pow(T,.8));
            for(int i=0;i<Row;i++) {
                const double U=double(i)/(Row-1),Bulge=.13*FMath::Sin(U*13.+Shift*4.)+.05*FMath::Sin(U*29.+Shift*9.+T*2.);      // shallow: from the side deep pleats lay over each other like scales
                P.Add((Mid+FVector(-1.3*FMath::Sin(U*PI)*(.3+T)+Bulge*(.25+T),(U-.5)*2.*Wide,-.10*FMath::Abs(FMath::Sin(U*13.+Shift))*(1.-T)))*100.); UV.Add({U,Run});
            }
        }
        auto* Skin=UMaterialInstanceDynamic::Create(Water,Pawn);
        Skin->SetScalarParameterValue(TEXT("Shift"),Shift); Skin->SetScalarParameterValue(TEXT("Thin"),Thin); Skin->SetScalarParameterValue(TEXT("Wide"),float(Wide0+Wide1));
        Sheet(P,UV,Row,Skin,FVector(-1.,0.,0.))->SetTranslucentSortPriority(Sort);
    };
    Veil(0.,7.2,12.4,0.,0.,0.f,0.f,1); Veil(.5,6.4,11.,.9,.05,.32f,1.37f,2); Veil(-.6,5.4,9.4,1.9,.10,.62f,2.74f,3);
    Veil(-9.2,1.9,3.8,.3,-.5,.10f,4.1f,1); Veil(10.,2.4,4.7,.2,-.4,.05f,5.3f,1);
    // Spray: cards that live in the shader (M_Spray), points in the mesh.
    if(auto* Mist=MaterialAt(TEXT("M_Spray"))) {
        TArray<FVector> P,N; TArray<FVector2D> UV,Kind; TArray<int32> I;
        for(int k=0;k<30;k++) {
            const bool Veils=k>=23; const FVector At=Veils?FVector(Foot-3.,Y+(k-26)*3.6,3.+4.*(k%3)):FVector(Foot-.6-1.8*(k%4),Y+(k-11)*1.02,.4);
            const int A=P.Num(); for(int c=0;c<4;c++) { P.Add(At*100.); N.Add(FVector::UpVector); UV.Add({double(c==1 || c==2),double(c>=2)}); Kind.Add({FMath::Frac(k*.6180339),Veils?1.:0.}); }
            for(const int c:{0,1,2,0,2,3}) I.Add(A+c);
        }
        auto* Mesh=Part<UProceduralMeshComponent>();
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); Mesh->SetCastShadow(false); Mesh->SetBoundsScale(3.f);
        Mesh->CreateMeshSection_LinearColor(0,P,I,N,UV,Kind,TArray<FVector2D>(),TArray<FVector2D>(),TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false);
        Mesh->SetMaterial(0,Mist); Mesh->SetTranslucentSortPriority(6);
        Pawn->Ocean.Above.Add(Mesh);
    }
    // Foam on the sea round the foot of it.
    {
        TArray<FVector> P; TArray<FVector2D> UV; constexpr int Row=33;
        for(int j=0;j<Row;j++) for(int i=0;i<Row;i++) { const double U=(double(i)/(Row-1)-.5)*46.,V=(double(j)/(Row-1)-.5)*62.; P.Add(FVector(Foot+U,Y+V,.30)*100.); UV.Add({U,V}); }
        Sheet(P,UV,Row,Froth);
    }
    // A rainbow stands in the spray by day.
    if(Bow) {
        TArray<FVector> P; TArray<FVector2D> UV; constexpr int Row=9,Steps=49;
        for(int j=0;j<Steps;j++) for(int i=0;i<Row;i++) { const double A=PI*(.02+.96*j/(Steps-1)),K=double(i)/(Row-1),R=13.4+K*2.6; P.Add(FVector(Foot-9.,Y+FMath::Cos(A)*R*1.15,FMath::Sin(A)*R-1.)*100.); UV.Add({double(j)/(Steps-1),K}); }
        auto* Arc=Sheet(P,UV,Row,Bow,FVector(-1.,0.,0.)); Arc->SetTranslucentSortPriority(9); Pawn->Ocean.Above.Add(Arc);
    }
    // The wall of the canyon beside it: rock from the water to the edge.
    const auto Rock2=[&](const TCHAR* Id,double Px,double Py,double Pz,double Size,double Turn,double Lean=6.) { Rows.FindOrAdd(Id).Add(FTransform(FQuat(FRotator(0.,Turn,0.))*FQuat(FVector(1.,0.,0.),FMath::DegreesToRadians(-Lean)),FVector(Px,Py,Pz)*100.,FVector(Size))); };
    // A scan has no back: seen from the land above, nothing of it may stand out over the edge.
    const auto Under=[&](double Py,double Half,double Tall) { double Low=1.e9; for(double B=-1.;B<=1.01;B+=.25) for(double A:{5.,9.,14.}) Low=FMath::Min(Low,Drawn(X+A,Py+B*Half)); return Low-Tall+.3; };
    for(int k=0;k<4;k++) for(double S:{-1.,1.}) { const double Py=Y+S*(39.+k*1.3); Rock2(TEXT("stone_coast_a"),(k==0 && S<0.?X+1.8:X-3.6+k*2.4),Py,FMath::Min(-3.+k*17.,Under(Py,40.,20.2)),2.05,90.+S*5.); }
    for(int k=0;k<4;k++) { const double Py=Y+(k%2?-2.:2.); Rock2(TEXT("stone_crag_a"),X-.5+k*2.5,Py,FMath::Min(13.+k*14.5,FMath::Min(Lip-1.2,Under(Py,8.,0.))-17.9),1.75,90.+(k%2?8.:-7.),4.); }
    // Over the ledge it leans out: that is the roof of the cave.
    Rock2(TEXT("stone_coast_a"),X-8.4,Y-4.,Ground+5.0,1.,92.,-4.); Rock2(TEXT("stone_coast_a"),X-7.6,Y-9.,Ground+12.,.95,87.,3.);
    for(double S:{-1.,1.}) { Rock2(TEXT("stone_moss_a5"),X+4.2,Y+S*6.6,Lip-1.1,1.9,S*70.,0.); Rock2(TEXT("stone_moss_a1"),X+8.,Y+S*5.6,Lip-.7,1.25,S*20.,0.); }
    // Boulders where it lands, wet and dark.
    if(auto* Wet=MaterialAt(TEXT("Skins/MI_Stone_wet"))) {
        auto* Damp=Pawn->LandRow(TEXT("stone_moss_a2"),true,0.f); auto* Damp2=Pawn->LandRow(TEXT("stone_moss_a4"),true,0.f);
        if(Damp && Damp2) {
            Damp->SetMaterial(0,Wet); Damp2->SetMaterial(0,Wet);
            for(int i=0;i<16;i++) { const double A=i*2.4,R=9.+1.6*(i%5); const double Px=Foot-1.5+FMath::Cos(A)*R*.62,Py=Y+FMath::Sin(A)*R*1.12; if(FMath::Abs(Py-Y)<5.5 && Px<Foot+4.) continue; if(Py<Y-15.) continue;
                (i%2?Damp:Damp2)->AddInstance(FTransform(FRotator(Luck.FRandRange(-9.f,9.f),i*71.,Luck.FRandRange(-9.f,9.f)),FVector(Px,Py,-1.5)*100.,FVector(1.2+.35*(i%4)))); }
        }
    }
    // ---- The way in: planks from the landing stage round behind the water, and the cave.
    auto& G=Pawn->Game;
    const auto Deck=[&](double X0,double X1,double Y0,double Y1,double Deep=.5) { Block B{(X0+X1)*.5,(Y0+Y1)*.5,(X1-X0)*.5,(Y1-Y0)*.5,Ground,Ground-Deep}; B.deck=true; G.walls.push_back(B); };
    const double Back=X-7.6,Edge=X-15.2;
    const auto Planks=[&](double X0,double X1,double Y0,double Y1,bool Across) {
        const double Long=Across?X1-X0:Y1-Y0;
        for(double A=.2;A<Long;A+=.42) Put(Box,int(A*7.)%3?0xc08d56:0xa8753f,Across?FVector(X0+A,(Y0+Y1)*.5,Ground-.06):FVector((X0+X1)*.5,Y0+A,Ground-.06),Across?FVector(.38,Y1-Y0,.12):FVector(X1-X0,.38,.12));
        for(double A=1.;A<Long;A+=4.) for(double S:{-1.,1.}) {
            const FVector At=Across?FVector(X0+A,(Y0+Y1)*.5+S*(Y1-Y0)*.46,0.):FVector((X0+X1)*.5+S*(X1-X0)*.46,Y0+A,0.);
            Put(Cylinder,0x5d452c,{At.X,At.Y,(-3.+Ground+.9)*.5},{.24,.24,Ground+3.9});
        }
        Deck(X0,X1,Y0,Y1);
    };
    // The cliff runs aslant: in the south the ledge stands further out, and draws in where there is room behind it.
    const double Out=Edge-5.,Bend=Y-31.,Turn=11.;
    const auto Rim=[&](double Py) { return FMath::Lerp(Out,Edge,FMath::Clamp((Py-Bend)/Turn,0.,1.)); };
    const auto Face=[&](double Py) { double A=Out+2.; while(A<Back && Terrain(A+.3,Py)<Ground+6.) A+=.3; return A; };
    Planks(X-38.,X-34.2,Y-38.2,Y-28.6,false); Planks(X-38.,Out+1.,Y-42.,Y-38.2,true);
    // Lanterns show the way in: on the posts of the planks, along the ledge and in the cave.
    const auto Lamp=[&](double Px,double Py,double High) {
        Stad(TEXT("Lantaarntje"),Px,Py,Ground,Px*70.,-1,-1,1.,High/1.25);
        Pawn->Lanterns.Add({{Px,Py,Ground+High+.7},FLinearColor(1.f,.74f,.42f),420.f,.4f});
    };
    Lamp(X-34.4,Y-36.4,1.25); Lamp(X-37.7,Y-37.9,1.25);      // not at the start of the planks: there it stood before the lens when he arrives Lamp(X-29.,Y-38.5,1.25); Lamp(X-22.6,Y-38.5,1.25);
    for(int i=0;i<4;i++) Lamp(Rim(Y-33.+i*8.)+.35,Y-33.+i*8.,1.25);
    Lamp(Back-.6,Y+7.4,1.6); Lamp(Edge+.6,Y+8.8,1.25);
    // The ledge along the wall is stone: flat slabs that he walks on, with boulders for an edge.
    // Solid down to the bottom: who swims against it is pulled up on to it, and nobody swims under it.
    const auto Slab=[&](double Y0,double Y1) { const double West=Rim((Y0+Y1)*.5); Deck(West,Back,Y0,Y1,8.); Put(Box,Cliffs,{(West+Back)*.5,(Y0+Y1)*.5,Ground-3.52},{Back-West,Y1-Y0,7.}); };
    Slab(Y-41.4,Bend); for(int i=0;i<11;i++) Slab(Bend+i*Turn/11.,Bend+(i+1)*Turn/11.); Slab(Bend+Turn,Y+11.);
    // South of the planks the rock goes on until it meets the cliff: no corner to be caught in, and a place to look at the sea.
    const double Foot2=Y-54.;
    const auto Cliff=[&](double Py) { double A=X-36.; while(A<Back && Terrain(A,Py)<Ground+6.) A+=.2; return A; };
    const double Tip=Cliff(Foot2);
    const auto Brow=[&](double Py) { return FMath::Lerp(Tip,Out,(Py-Foot2)/(Y-41.4-Foot2)); };
    for(int i=0;i<11;i++) {
        const double Long=(Y-41.4-Foot2)/11.,Y0=Foot2+i*Long,Mid=Y0+Long*.5,West=Brow(Mid),East=FMath::Max(West+.6,Cliff(Mid)+2.);
        Deck(West,East,Y0,Y0+Long,8.); Put(Box,Cliffs,{(West+East)*.5,Mid,Ground-3.52},{East-West,Long,7.});
        Rock2(Stones[(i*2)%7],West-.5-.3*(i%3),Mid,Ground-1.1-.3*(i%2),1.1+.2*(i%3),i*67.,0.); if(i%2) Rock2(Stones[(i*3+1)%7],West-1.2,Mid,-1.3,2.1+.2*(i%3),i*41.,0.);
    }
    // A railing where the planks run along the open sea.
    const auto Rail=[&](double X0,double X1,double Y0,double Y1) {
        for(double High:{.86,.48}) Put(Box,0x7d5230,{(X0+X1)*.5,(Y0+Y1)*.5,Ground+High},{FMath::Max(.09,X1-X0),FMath::Max(.09,Y1-Y0),.10});
        Block B{(X0+X1)*.5,(Y0+Y1)*.5,FMath::Max(.08,(X1-X0)*.5),FMath::Max(.08,(Y1-Y0)*.5),Ground+1.,Ground-.2}; G.walls.push_back(B);
    };
    Rail(X-38.,Out-.2,Y-41.9,Y-41.9); Rail(X-37.9,X-37.9,Y-41.9,Y-29.);
    for(int i=0;i<17;i++) Rock2(Stones[(i*3)%7],Rim(Y-40.+i*3.15)-1.1-.5*(i%2),Y-40.+i*3.15,-1.5+.3*(i%3),2.1+.3*(i%3),i*53.,0.);
    for(int i=0;i<30;i++) { const double Py=Y-40.+i*1.75; Rock2(Stones[i%7],Rim(Py)-.55-.35*(i%3),Py,Ground-1.05-.25*(i%2),1.05+.18*(i%4),i*77.,0.); }
    for(int i=0;i<12;i++) Rock2(TEXT("stone_face_a"),Face(Y-40.+i*4.3)+2.1,Y-40.+i*4.3,Ground-1.6+(i%2)*.5,1.55,90.+(i%3-1)*9.,3.);
    // The end of the cave.
    Rock2(TEXT("stone_face_a"),X-11.,Y+11.6,Ground-1.8,1.9,180.,0.); Wall(X-11.4,Y+11.8,8.,1.6,Ground+7.);
    Wall(Back+1.2,Y-15.,2.4,53.,60.);
    Wall(Back-.2,Y+1.6,1.6,19.,60.);        // he and the lens stay clear of the crystals on the wall: one of them filled the picture
    // Crystals that wake up when he comes near (UpdateGrowth), and a chest between them.
    Pawn->Growth.Cave=FVector(X-10.2,Y+2.,Ground);
    if(auto* Shine2=MaterialAt(TEXT("M_Crystal"))) {
        static const FLinearColor Hues[]={{.16f,.62f,1.f},{.62f,.22f,1.f},{.12f,1.f,.62f}};
        for(int h=0;h<3;h++) {
            auto* Glow=UMaterialInstanceDynamic::Create(Shine2,Pawn); Glow->SetVectorParameterValue(TEXT("Tint"),Hues[h]); Glow->SetScalarParameterValue(TEXT("Glow"),.8f);
            Pawn->GrowthSkins.Add(Glow); Pawn->Growth.Crystals.Add(Glow);
            auto* Row=Part<UInstancedStaticMeshComponent>(); Row->SetCollisionEnabled(ECollisionEnabled::NoCollision); Row->SetStaticMesh(Pawn->LandModel(TEXT("crystal_a")));
            if(!Row->GetStaticMesh()) break;
            for(int m=0;m<Row->GetNumMaterials();m++) Row->SetMaterial(m,Glow);
            for(int i=h;i<21;i+=3) Row->AddInstance(FTransform(FRotator(-14.+(i%4)*7.,i*53.,-10.+(i%3)*9.),FVector(i<14?Back-.25:Edge+1.4+(i-14)*.95,i<14?Y-6.6+i*1.28:Y+9.6,Ground-.1+(i<14?.55*(i%3):0.))*100.,FVector(.55+.22*(i%4))));
        }
        for(int k=0;k<3;k++) Pawn->Galas.Add({FVector(X-10.6,Y-4.5+k*5.,Ground+1.7),Hues[k],900.f,9.f,k});
    }
    // The chest stands open, full of gold.
    {
        const double Cx=X-9.6,Cy=Y+2.2;
        Put(Box,0x6b4423,{Cx,Cy,Ground+.30},{.80,1.30,.60}); Put(Box,0xffc21e,{Cx,Cy,Ground+.56},{.66,1.14,.14});
        for(double S:{-1.,0.,1.}) Put(Box,0xd9a520,{Cx,Cy+S*.52,Ground+.31},{.84,.09,.64});
        Put(Box,0x7d5230,{Cx+.46,Cy,Ground+.92},{.16,1.30,.68}); Put(Box,0xd9a520,{Cx-.42,Cy,Ground+.46},{.05,.18,.20});
        for(int i=0;i<22;i++) Put(Cylinder,i%5?0xffd23a:0xfff0a8,{Cx-.24+.024*((i*7)%22),Cy-.48+.045*((i*13)%22),Ground+.64+.02*(i%4)},{.13,.13,.03});
        Wall(Cx,Cy,.9,1.4,Ground+.7);
    }
    for(auto& Row:Rows) if(auto* Group=Bed(Row.Key)) Group->AddInstances(Row.Value,false,false);
}
UMaterialInterface* FIslandBuilder::MaterialAt(const TCHAR* Name)
{
    const FString Path=FString::Printf(TEXT("/Game/Land/%s"),Name);
    if(!FPackageName::DoesPackageExist(Path)) return nullptr;
    return LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("%s.%s"),*Path,*FPaths::GetBaseFilename(Path)));
}

