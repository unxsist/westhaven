// Dino-eiland, built: the jetty, the big gate, the landing places, the falls, the burning mountain, the jungle and everything small.
// The land itself is IslandDinoLand.cpp, who lives there IslandDino.cpp. Two calls from Build(): Dinoland() before the land is drawn,
// DinoGreen() when the trees stand.

// A model of Tools/dino without bones, as often as it is needed.
UInstancedStaticMeshComponent* FIslandBuilder::Relic(const TCHAR* Name,const FTransform& At,float Cull)
{
    const FString Key=FString(TEXT("dino/"))+Name;
    auto*& Row=Relics.FindOrAdd(Key);
    if(!Row) {
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Generated/Dino/Meshes/SM_dino_%s.SM_dino_%s"),Name,Name),nullptr,LOAD_NoWarn|LOAD_Quiet);
        if(!Mesh) { UE_LOG(LogTemp,Warning,TEXT("WESTHAVEN_MODEL_MISSING dino/%s"),Name); return nullptr; }
        Row=Part<UInstancedStaticMeshComponent>();
        Row->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Row->SetStaticMesh(Mesh);
        Row->SetNumCustomDataFloats(7);
        Row->bAffectDistanceFieldLighting=true;
        if(Cull>0.f) Row->SetCullDistance(Cull*100.f);
    }
    const int32 I=Row->AddInstance(At,false);
    const float Data[7]={.3f,1.f,-1.f,-1.f,-1.f,-1.f,0.f};
    for(int d=0;d<7;d++) Row->SetCustomDataValue(I,d,Data[d],false);
    return Row;
}

// It looks along `Heading` (degrees; -90 is north).
static FTransform DinoSet(double X,double Y,double Z,double Heading,double Size=1.) { return FTransform(FRotator(0.,Heading-90.,0.),FVector(X,Y,Z)*100.,FVector(Size)); }

void FIslandBuilder::Dinoland()
{
    using namespace island::dino;
    auto& G=Pawn->Game;
    bPlanting=true;                                                 // nobody else plants here (Cleared), but this does
    const auto High=[](double Px,double Py) { return Terrain(Px,Py); };
    // ---- The way of the jeep: earth, with puddles that splash.
    for(const auto* Line:{&Track(),&Path()}) {
        double Run=0.; int Wet=0;
        for(size_t i=0;i+1<Line->size();i++) {
            const Waypoint A=(*Line)[i],B=(*Line)[i+1];
            const double Dx=B.x-A.x,Dy=B.y-A.y,L=FMath::Sqrt(Dx*Dx+Dy*Dy),Yaw=FMath::RadiansToDegrees(FMath::Atan2(Dy,Dx));
            Mark((A.x+B.x)*.5,(A.y+B.y)*.5,L*.5+1.2,2.9,Yaw,3);
            Mark((A.x+B.x)*.5,(A.y+B.y)*.5,L*.5+1.2,5.6,Yaw,1);
            Run+=L;
            const double Px=A.x-Dy/L*(Wet%2?1.:-1.),Py=A.y+Dx/L*(Wet%2?1.:-1.),Z=High(Px,Py);
            if(Run>58. && Z>.6 && FMath::Abs(High(Px+2.,Py)-High(Px-2.,Py))+FMath::Abs(High(Px,Py+2.)-High(Px,Py-2.))<.34) { Puddles.Add({Px,Py,1.7+.3*(Wet%3)}); Run=0.; Wet++; }
        }
    }
    // ---- The jetty: solid down to the bottom, so that who swims against it climbs out.
    {
        const double X0=Jetty.X(),Y0=JettyEnd.Y(),Y1=Jetty.Y()+7.;
        Block Deck{X0,(Y0+Y1)*.5,2.6,(Y1-Y0)*.5,Ground+.02,-9.}; Deck.deck=true; G.walls.push_back(Deck);
        Block Head{X0,Y0+3.,8.,3.,Ground+.02,-9.}; Head.deck=true; G.walls.push_back(Head);
        for(double A=.2;A<Y1-Y0;A+=.44) { const bool End=A<6.; Put(Box,int(A*7.)%3?0x9a6a3e:0x7c5130,{X0,Y0+A,Ground-.06},{End?16.:5.2,.40,.14}); }
        for(double A=1.;A<Y1-Y0-4.;A+=5.) for(double S:{-1.,1.}) {
            const double Px=X0+S*(A<6.?7.6:2.5);
            Put(Cylinder,0x5d452c,{Px,Y0+A,-1.6},{.36,.36,2.*(Ground+2.5)});
            if(A>6.) { Put(Cylinder,0xd8c08a,{Px,Y0+A,Ground+.86},{.42,.42,.14}); if(A+5.<Y1-Y0-4.) Beam({Px,Y0+A,Ground+.80},{Px,Y0+A+5.,Ground+.80},.05,0xcfb27a,.05); }
        }
        for(double S:{-1.,1.}) { Relic(TEXT("torch"),DinoSet(X0+S*7.3,Y0+5.4,Ground,-90.),900.f); Flames.Add({X0+S*7.3,Y0+5.4,Ground+2.42}); G.walls.push_back({X0+S*7.3,Y0+5.4,.22,.22,Ground+2.4,Ground-.2}); }
    }
    // ---- The gate, with a palisade that bends away on both sides.
    {
        const double X0=Gate.X(),Y0=Gate.Y(),Z=High(X0,Y0);
        Relic(TEXT("gate"),DinoSet(X0,Y0,Z,-90.),0.f);
        for(double S:{-1.,1.}) {
            G.walls.push_back({X0+S*5.9,Y0,.95,.80,Z+9.,Z-2.});
            G.walls.push_back({X0+S*7.4,Y0,.7,.4,Z+3.2,Z-2.});
            G.walls.push_back({X0+S*5.75,Y0+2.7,.42,2.5,Z+5.4,Z-1.});                     // where the open door stands: before he is there it is open
            for(double F:{-1.,1.}) Flames.Add({X0+S*5.9,Y0+F*1.44,Z+4.74});
            Mark(X0+S*6.5,Y0,2.6,3.,0.,3);
            double Px=X0+S*6.6,Py=Y0,Way=0.;
            for(int i=0;i<(S<0.?5:8);i++) {
                Way+=S<0.?8.5:5.;
                const double A=FMath::DegreesToRadians(Way),Cx=Px+S*2.*FMath::Cos(A),Cy=Py+2.*FMath::Sin(A);
                Px+=S*4.*FMath::Cos(A); Py+=4.*FMath::Sin(A);
                const double H=FMath::Min3(High(Cx,Cy),High(Cx-S*2.,Cy),High(Cx+S*2.,Cy));
                Relic(TEXT("pale"),DinoSet(Cx,Cy,H,-90.+S*Way),0.f);
                Bulk(Cx,Cy,2.,.36,S*Way,H+4.);
            }
        }
        Mark(X0,Y0,5.,9.,0.,3);
        Pawn->Galas.Add({FVector(X0,Y0-8.4,Z+5.2),FLinearColor(1.f,.62f,.32f),1150.f,34.f,0});
        Pawn->Galas.Add({FVector(X0,Y0+7.4,Z+5.2),FLinearColor(1.f,.62f,.32f),950.f,30.f,0});
        // Torches all along the way in.
        for(double D:{12.,26.,40.}) for(double S:{-1.,1.}) { const double Px=X0+S*5.4,Py=Y0-D; Relic(TEXT("torch"),DinoSet(Px,Py,High(Px,Py),-90.),900.f); Flames.Add({Px,Py,High(Px,Py)+2.42}); G.walls.push_back({Px,Py,.22,.22,High(Px,Py)+2.4,High(Px,Py)-1.}); Mark(Px,Py,1.,1.,0.,1); }
    }
    // ---- Where he lands.
    if(auto* Landing=Piece(nullptr,TEXT("SM_Helipad"))) Landing->SetRelativeLocation(Point(Pad.X(),Pad.Y(),High(Pad.X(),Pad.Y())+.03));
    Mark(Pad.X(),Pad.Y(),11.,11.,0.,3);
    {
        const double A=StripWest.X(),B=StripEast.X(),Y0=StripWest.Y();
        Mark((A+B)*.5,Y0,(B-A)*.5+3.,9.5,0.,1);
        for(double Px=A;Px<=B;Px+=14.) for(double S:{-1.,1.}) Put(Box,White,{Px,Y0+S*9.2,High(Px,Y0+S*9.2)+.05},{3.,.5,.10});
        Mark(A+4.,Y0,2.,8.,0.,3); Mark(B-4.,Y0,2.,8.,0.,3);
        for(double E:{A+4.,B-4.}) for(int k=-3;k<=3;k++) Put(Box,White,{E,Y0+k*2.3,High(E,Y0)+.04},{5.,1.,.05});
    }
    // ---- The mountain that burns: lava in the crater; the streams that run out of it are laid on the land when that is drawn (DinoFalls).
    {
        const double Z=ConeHigh*.78+3.2+.6;
        double Low=1.e9; for(int k=0;k<8;k++) Low=FMath::Min(Low,High(Volcano.X()+8.*FMath::Cos(k*.785),Volcano.Y()+8.*FMath::Sin(k*.785)));
        Put(Cylinder,0xff4a0a,{Volcano.X(),Volcano.Y(),FMath::Max(Low+.8,Low)},{34.,34.,.8});
        (void)Z;
        Mark(Volcano.X(),Volcano.Y(),CraterR+15.,CraterR+15.,0.,2);
        Pawn->Galas.Add({FVector(Volcano.X(),Volcano.Y(),Low+16.),FLinearColor(1.f,.30f,.05f),26000.f,150.f,0});
    }
    Mark(X+14.,Y-181.,2.4,3.6,0.,2);                                // no flowers through the floor of the jeep
    // ---- The nest, the cart with melons, a stool of a tree for whoever wants to sit.
    Relic(TEXT("nest"),DinoSet(Nest.X(),Nest.Y(),High(Nest.X(),Nest.Y())-.02,-60.),260.f); Mark(Nest.X(),Nest.Y(),3.2,3.2,0.,3);
    {
        const double Px=Melons.X(),Py=Melons.Y(),Z=High(Px,Py);
        Relic(TEXT("crate"),DinoSet(Px,Py,Z,160.),500.f); Bulk(Px,Py,1.35,.90,70.,Z+1.05); Mark(Px,Py,1.7,1.4,-20.,3);
    }
    // ---- Signs without a word: the animal itself points the way. They stand on the right of the track, a few metres before the turn to it.
    {
        struct FPost { const TCHAR* Of; At To; };
        const FPost Posts[]={{TEXT("sign_tric"),Horns},{TEXT("sign_klein"),Troop},{TEXT("sign_rex"),RexField},{TEXT("sign_lang"),Valley},{TEXT("sign_egg"),Nest},{TEXT("sign_stego"),Plates},{TEXT("sign_ptero"),dino::Falls}};
        const auto& Line=Track();
        for(const FPost& P:Posts) {
            // The place on the track nearest to it, and a little before that.
            size_t Best=0; double Near2=1.e18; for(size_t i=0;i+1<Line.size();i++) { const double D=FMath::Square(Line[i].x-P.To.X())+FMath::Square(Line[i].y-P.To.Y()); if(D<Near2) { Near2=D; Best=i; } }
            const size_t N=Line.size()-1, I=(Best+N-5)%N; const Waypoint A=Line[I],B=Line[(I+1)%N];
            const double L=FMath::Max(.01,FMath::Sqrt(FMath::Square(B.x-A.x)+FMath::Square(B.y-A.y))),Dx=(B.x-A.x)/L,Dy=(B.y-A.y)/L, S=((P.To.X()-A.x)*-Dy+(P.To.Y()-A.y)*Dx)>0.?1.:-1.;
            const double Px=A.x-Dy*S*5.2,Py=A.y+Dx*S*5.2,Z=High(Px,Py);
            if(Z<.7) continue;
            Relic(P.Of,DinoSet(Px,Py,Z,FMath::RadiansToDegrees(FMath::Atan2(-Dy,-Dx))+S*14.),420.f);
            G.walls.push_back({Px,Py,.24,.24,Z+2.6,Z-1.}); Mark(Px,Py,1.6,1.6,0.,3);
        }
        // And one far from here, where his own jetty begins: what is that? The card of the map has the same animal on it.
        const double Hx=-627.,Hy=517.6,Hz=High(Hx,Hy);
        Relic(TEXT("sign_rex"),DinoSet(Hx,Hy,Hz,176.),0.f); G.walls.push_back({Hx,Hy,.24,.24,Hz+2.6,Hz-1.}); Mark(Hx,Hy,1.4,1.4,0.,3);
    }
    // ---- Stepping stones through the river, below the waterfall: flat on top, so close that he walks over them with dry feet. Under water each is broader,
    // in two ledges, so that he who stands chest-deep beside it walks up again.
    {
        static const TCHAR* Kind[]={TEXT("step1"),TEXT("step2"),TEXT("step3")};
        for(int i=0;i<StepCount;i++) {
            const At Lies=StepStone(i); const double Px=Lies.X(),Py=Lies.Y();
            FTransform Stone=DinoSet(Px,Py,.33,-67.+(i%2?180.:0.)+7.*FMath::Sin(i*2.7));
            Stone.SetScale3D(FVector(1.,1.,FMath::Clamp((.55-High(Px,Py))/.96,1.,1.7)));            // down to the bottom, however deep it is there
            Relic(Kind[(i*2)%3],Stone,420.f);
            for(const double* B:StepBlocks) { Block Step{Px,Py,B[0],B[1],B[2],-9.}; Step.deck=true; G.walls.push_back(Step); }
        }
    }
    // ---- The jungle. Its own dice, so that no tree elsewhere moves.
    FRandomStream Luck(660601);
    const auto Clear=[&](double Px,double Py,double Room2) {
        const double x=Px-X,y=Py-Y;
        const auto Out=[&](const At& P,double R) { return FMath::Square(x-P.x)+FMath::Square(y-P.y)>R*R; };
        return TrackOff(Px,Py)>Room2 && Out(Gate,30.) && Out(Pad,24.) && Out(Horns,40.) && Out(RexField,32.) && Out(Plates,30.) && Out(Nest,11.) && Out(Melons,9.) && Out(Troop,38.) && Out(Pool,40.) && Out(Valley,62.) &&
               !(x>StripWest.x-16. && x<StripEast.x+16. && FMath::Abs(y-StripWest.y)<24.) && FMath::Abs(x-Jetty.x)>9. && !(y<Gate.y+4. && FMath::Abs(x-Gate.x)<25.) && !(y<-20. && FMath::Abs(x-Gate.x-(y-Gate.y)*.145)<14.) && River(Px,Py)>1.35 && Out(Volcano,96.);
    };
    TArray<FVector2D> Stand;
    const auto Apart=[&](double Px,double Py,double R) { for(const FVector2D& S:Stand) if(FMath::Square(S.X-Px)+FMath::Square(S.Y-Py)<R*R) return false; return true; };
    const int Broad[]={2,3,4,18,20,4,20,18};                        // oak, beech, lime, plane: big round crowns; no maple, that one is orange
    int Big=0;
    for(int i=0;i<6400 && Big<470;i++) {
        const double A=Luck.FRandRange(0.f,6.2832f),D=FMath::Sqrt(Luck.FRand())*.93,Px=X+Rx*D*FMath::Cos(A),Py=Y+Ry*D*FMath::Sin(A),Z=High(Px,Py);
        const float Dice=Luck.FRand(),Turn=Luck.FRandRange(-180.f,180.f),Tall=Luck.FRand();
        if(Z<2.2 || Z>52. || !Clear(Px,Py,7.5)) continue;
        // Thick here and open there.
        const double Dense=FMath::PerlinNoise2D(FVector2D(Px,Py)*.013);
        if(!Apart(Px,Py,Dense>.05?5.2:9.5) || Dense<-.42) continue;
        const double Slope=FMath::Abs(High(Px+2.,Py)-High(Px-2.,Py))+FMath::Abs(High(Px,Py+2.)-High(Px,Py-2.));
        if(Slope>4.6) continue;
        Stand.Add({Px,Py}); Big++;
        const bool Coast=D>.80 || Z<3.1;
        if(Coast?Dice<.78f:Dice<.26f) { Weak(Brittle::Tree,[&]{ Put(PalmTree,0,{Px,Py,Z-.1},FVector(1.+.85*Tall),FRotator(0.,Turn,0.)); }); }
        else if(Dice<.52f) DinoTrees.Add({TEXT("tree_varen_a"),TEXT("tree_varen_b"),Px,Py,1.+.55*Tall,Turn,Tall>.45f,3.6});
        else if(Dice<.60f) DinoTrees.Add({TEXT("tree_apen_a"),TEXT("tree_apen_b"),Px,Py,.62+.38*Tall,Turn,Tall<.5f,14.});
        else Saplings.Add({Px,Py,11.+7.*Tall,Turn,true,Broad[int(Dice*97.f)%8]});
    }
    // Between the meadows the way goes through real jungle: tree ferns and broad crowns right beside it, that close over his head.
    int Lane=0;
    {
        const auto& Line=Track(); double Next[2]={3.,8.};
        double Run=0.;
        for(size_t i=0;i+1<Line.size();i++) {
            const Waypoint A=Line[i],B=Line[i+1]; const double L=FMath::Max(.01,FMath::Sqrt(FMath::Square(B.x-A.x)+FMath::Square(B.y-A.y))),Dx=(B.x-A.x)/L,Dy=(B.y-A.y)/L;
            for(int k=0;k<2;k++) if(Run>=Next[k]) {
                const double S=k?1.:-1.,Far=Luck.FRandRange(6.1f,9.4f),Px=A.x-Dy*S*Far,Py=A.y+Dx*S*Far,Z=High(Px,Py); const float Dice=Luck.FRand(),Turn=Luck.FRandRange(-180.f,180.f),Tall=Luck.FRand();
                Next[k]=Run+Luck.FRandRange(5.5f,9.5f);
                if(Z<1.4 || !Clear(Px,Py,5.9) || !Apart(Px,Py,4.4)) continue;
                Stand.Add({Px,Py}); Lane++;
                if(Dice<.58f) DinoTrees.Add({TEXT("tree_varen_a"),TEXT("tree_varen_b"),Px,Py,1.05+.65*Tall,Turn,Tall>.5f,3.6});
                else if(Dice<.84f) Saplings.Add({Px,Py,12.+6.*Tall,Turn,true,Broad[int(Dice*97.f)%8]});
                else Weak(Brittle::Tree,[&]{ Put(PalmTree,0,{Px,Py,Z-.1},FVector(1.05+.7*Tall),FRotator(0.,Turn,0.)); });
            }
            Run+=L;
        }
    }
    // Tree ferns with their feet in the swamp.
    for(int i=0;i<60;i++) {
        const double A=Luck.FRandRange(0.f,6.2832f),D=FMath::Sqrt(Luck.FRand()),Px=Swamp.X()+60.*D*FMath::Cos(A),Py=Swamp.Y()+48.*D*FMath::Sin(A),Z=High(Px,Py);
        if(Z<.05 || Z>1.6 || TrackOff(Px,Py)<6.5 || !Apart(Px,Py,8.)) continue;
        Stand.Add({Px,Py}); Lane++; DinoTrees.Add({TEXT("tree_varen_a"),TEXT("tree_varen_b"),Px,Py,.8+.7*Luck.FRand(),Luck.FRandRange(-180.f,180.f),i%2==0,3.6});
    }
    // The five the long-necks eat from: monkey-puzzle trees, as high as their heads reach.
    for(const Leaves& T:dino::Trees()) DinoTrees.Add({TEXT("tree_apen_a"),TEXT("tree_apen_a"),T.x,T.y,T.high/25.,40.*T.x,false,14.});
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_DINOLAND %d trees, %d along the way, %d flames"),Big,Lane,Flames.Num());
    for(const FVector& F:Flames) Pawn->DinoFires.Add(F);
    bPlanting=false;
}

// After the land is drawn: what grows on it and what lies about.
void FIslandBuilder::DinoGreen()
{
    using namespace island::dino;
    FRandomStream Luck(424201);
    TMap<FString,TArray<FTransform>> Rows,Soft;
    // The trees of the jungle, with their trunks solid.
    for(const FDinoTree& T:DinoTrees) {
        const FString Id=T.bOther?T.Other:T.Id;
        double Z=Drawn(T.X,T.Y); for(double Dx:{-.4,.4}) for(double Dy:{-.4,.4}) Z=FMath::Min(Z,Drawn(T.X+Dx,T.Y+Dy));
        const FTransform At(FRotator(0.,T.Turn,0.),Point(T.X,T.Y,Z-.10),FVector(T.Size,T.Size,T.Size*(1.+.06*FMath::Sin(T.X))));
        Rows.FindOrAdd(Id+TEXT("_wood")).Add(At); Rows.FindOrAdd(Id+TEXT("_foliage")).Add(At);
        Wall(T.X,T.Y,.55,.55,Z+T.High*T.Size);
    }
    const auto Slope=[&](double Px,double Py) { return FVector(Drawn(Px-1.,Py)-Drawn(Px+1.,Py),Drawn(Px,Py-1.)-Drawn(Px,Py+1.),2.).GetSafeNormal(); };
    const auto Lay2=[&](TMap<FString,TArray<FTransform>>& In,const TCHAR* Id,double Px,double Py,double Sink,double Size,bool bLevel) {
        const FQuat Turn(FRotator(0.,Luck.FRandRange(0.f,360.f),0.));
        In.FindOrAdd(Id).Add(FTransform(bLevel?Turn:FQuat::FindBetweenNormals(FVector::UpVector,Slope(Px,Py))*Turn,Point(Px,Py,Drawn(Px,Py)-Sink),FVector(Size)));
    };
    const auto Bare=[&](double Px,double Py,double R) { for(double Dx:{-R,0.,R}) for(double Dy:{-R,0.,R}) if(Pawn->GroundAt(Px+Dx,Py+Dy)&2) return false; return true; };
    // Where he comes in he has to see the jeep, the track and the valley: only low things there, and nothing round the jeep. Nothing tall at the ford either.
    const auto Shut=[&](double Px,double Py) { const double x=Px-Gate.X(),y=Py-Gate.Y(); return (FMath::Square(Px-Melons.X())+FMath::Square(Py-Melons.Y())<10.*10.) || (FMath::Square(x+6.)+FMath::Square(y-15.)<8.5*8.5) || (FMath::Abs(x)<8. && y>-16. && y<46.); };
    const auto Low=[&](double Px,double Py) { const double x=Px-Gate.X(),y=Py-Gate.Y(); return (FMath::Abs(x)<24. && y>-70. && y<44.) || FMath::Square(Px-Ford.X())+FMath::Square(Py-Ford.Y())<20.*20. || FMath::Square(Px-Nest.X())+FMath::Square(Py-Nest.Y())<13.*13. || FMath::Square(Px-StepsMid.X())+FMath::Square(Py-StepsMid.Y())<14.*14.; };
    // Green walls along the way: big leaves, ferns and flowers right beside the track, so that he drives through a jungle.
    for(const auto* Line:{&Track(),&Path()}) for(size_t i=0;i+1<Line->size();i++) {
        const Waypoint A=(*Line)[i],B=(*Line)[i+1]; const double Dx=B.x-A.x,Dy=B.y-A.y,L=FMath::Max(.01,FMath::Sqrt(Dx*Dx+Dy*Dy));
        for(double T=0.;T<L;T+=1.7) for(double S:{-1.,1.}) for(int k=0;k<2;k++) {
            const double Far=3.9+k*2.4+Luck.FRandRange(0.f,2.2f),Px=A.x+Dx/L*T-Dy/L*S*Far,Py=A.y+Dy/L*T+Dx/L*S*Far,Z=Drawn(Px,Py);
            const float Dice=Luck.FRand(); const double Patch=FMath::PerlinNoise2D(FVector2D(Px,Py)*.055)+(k?.12:0.);
            if(TrackOff(Px,Py)<3.5 || !Bare(Px,Py,.5) || Z<.35 || (Patch<-.12 && Dice<.8f) || Shut(Px,Py)) continue;
            if(Low(Px,Py)) { if(Dice<.45f) Lay2(Soft,Dice<.12f?TEXT("bush_hibis_foliage"):Dice<.3f?TEXT("fern_a"):TEXT("fern_b"),Px,Py,.05,Luck.FRandRange(.55f,.85f),true); continue; }
            // Meadows stay open: from the car he has to see who walks there.
            const auto In=[&](const At& P,double R) { return FMath::Square(Px-P.X())+FMath::Square(Py-P.Y())<R*R; };
            const bool Open=In(RexField,44.) || In(Horns,56.) || In(Troop,58.) || In(Plates,42.) || In(Valley,82.) || In(Pool,34.);
            if(Open && Dice>.30f) continue;
            const bool Wet=Z<1.1;
            if(Wet && Dice<.24f) Lay2(Soft,TEXT("paardestaart_a"),Px,Py,.05,Luck.FRandRange(.28f,.52f),true);
            else if(Open) Lay2(Soft,Dice<.12f?TEXT("bush_hibis_foliage"):Dice<.2f?TEXT("fern_a"):TEXT("grass_tall_a"),Px,Py,.05,Luck.FRandRange(.8f,1.2f),true);
            else if(Dice<.30f) Lay2(Soft,Dice<.15f?TEXT("fern_reus_a"):TEXT("fern_reus_b"),Px,Py,.05,Luck.FRandRange(.62f,1.12f),true);
            else if(Dice<.52f) Lay2(Soft,Dice<.41f?TEXT("blad_a"):TEXT("blad_b"),Px,Py,.05,Luck.FRandRange(.75f,1.3f),true);
            else if(Dice<.62f) Lay2(Soft,Dice<.57f?TEXT("cycad_a"):TEXT("cycad_b"),Px,Py,.05,Luck.FRandRange(.75f,1.15f),true);
            else if(Dice<.70f) Lay2(Soft,TEXT("bush_hibis_foliage"),Px,Py,.05,Luck.FRandRange(.8f,1.3f),true);
            else if(Dice<.90f) Lay2(Soft,Dice<.8f?TEXT("fern_a"):TEXT("fern_b"),Px,Py,.05,Luck.FRandRange(1.1f,1.9f),true);
            else Lay2(Rows,TEXT("stone_moss_b5"),Px,Py,.12,Luck.FRandRange(.4f,.9f),false);
        }
    }
    // Under the trees.
    for(const FVector& S:Stems) if(dino::Near(S.X,S.Y)) for(int k=0;k<2;k++) {
        const double A=Luck.FRandRange(0.f,6.2832f),D=Luck.FRandRange(1.5f,4.5f),Px=S.X+FMath::Cos(A)*D,Py=S.Y+FMath::Sin(A)*D; const float Dice=Luck.FRand();
        if(!Bare(Px,Py,.6) || Drawn(Px,Py)<.8 || Low(Px,Py)) continue;
        Lay2(Soft,Dice<.4f?TEXT("fern_reus_a"):Dice<.7f?TEXT("blad_a"):TEXT("fern_b"),Px,Py,.05,Luck.FRandRange(.7f,1.2f),true);
    }
    for(const FDinoTree& T:DinoTrees) if(Luck.FRand()<.8f) {
        const double A=Luck.FRandRange(0.f,6.2832f),D=Luck.FRandRange(1.2f,3.2f),Px=T.X+FMath::Cos(A)*D,Py=T.Y+FMath::Sin(A)*D;
        if(Bare(Px,Py,.6) && Drawn(Px,Py)>.3 && !Low(Px,Py)) Lay2(Soft,Luck.FRand()<.5f?TEXT("fern_reus_b"):TEXT("blad_b"),Px,Py,.05,Luck.FRandRange(.7f,1.2f),true);
    }
    // The meadows are no lawns: here and there a palm fern with its little ones round it, flowers and a mossy stone. Nothing of it is solid.
    {
        struct FOpen { At To; double From,Till; int Many; };
        const FOpen Fields[]={{Valley,30.,84.,17},{Horns,24.,54.,10},{RexField,22.,44.,7},{Plates,22.,44.,9},{Troop,26.,54.,8}};
        for(const FOpen& F:Fields) for(int i=0;i<F.Many;i++) {
            const double A=(i+Luck.FRandRange(-.35f,.35f))*6.2832/F.Many,R=Luck.FRandRange(float(F.From),float(F.Till)),Cx=F.To.X()+R*FMath::Cos(A),Cy=F.To.Y()+R*FMath::Sin(A); const float Kind=Luck.FRand();
            if(TrackOff(Cx,Cy)<7. || Drawn(Cx,Cy)<1.6 || !Bare(Cx,Cy,2.) || Low(Cx,Cy) || Shut(Cx,Cy)) continue;
            Lay2(Soft,Kind<.3f?TEXT("cycad_a"):Kind<.55f?TEXT("cycad_b"):Kind<.75f?TEXT("fern_reus_a"):TEXT("bush_hibis_foliage"),Cx,Cy,.05,Luck.FRandRange(.65f,1.0f),true);
            for(int k=0;k<7;k++) {
                const double B=Luck.FRandRange(0.f,6.2832f),D=Luck.FRandRange(1.1f,3.4f),Px=Cx+D*FMath::Cos(B),Py=Cy+D*FMath::Sin(B); const float Dice=Luck.FRand();
                if(Dice<.13f) Lay2(Rows,TEXT("stone_moss_b5"),Px,Py,.12,Luck.FRandRange(.35f,.7f),false);
                else Lay2(Soft,Dice<.45f?TEXT("fern_a"):Dice<.72f?TEXT("fern_b"):Dice<.86f?TEXT("bush_hibis_foliage"):TEXT("grass_tall_a"),Px,Py,.05,Luck.FRandRange(.6f,1.15f),true);
            }
        }
    }
    // The swamp and the river: horsetails and reeds, lilies on the still water.
    for(int i=0;i<1500;i++) {
        const double A=Luck.FRandRange(0.f,6.2832f),D=FMath::Sqrt(Luck.FRand()),Px=Swamp.X()+66.*D*FMath::Cos(A),Py=Swamp.Y()+54.*D*FMath::Sin(A),Z=Drawn(Px,Py); const float Dice=Luck.FRand();
        const double Patch=FMath::PerlinNoise2D(FVector2D(Px,Py)*.07);
        if(TrackOff(Px,Py)<4.6 || !Bare(Px,Py,.5)) continue;
        if(Z>-.45 && Z<.5 && Patch>.06) { const bool Tail=Dice<.42f; Lay2(Soft,Tail?TEXT("paardestaart_a"):TEXT("reeds_a"),Px,Py,.05,Tail?Luck.FRandRange(.30f,.62f):Luck.FRandRange(.8f,1.2f),true); }
        else if(Z>.35 && Dice<.34f) Lay2(Soft,Dice<.12f?TEXT("fern_reus_a"):Dice<.2f?TEXT("blad_a"):TEXT("fern_b"),Px,Py,.05,Luck.FRandRange(.6f,1.1f),true);
        else if(Z<-.22 && Z>-1.6 && Dice<.40f) Soft.FindOrAdd(TEXT("lilypads_a")).Add(FTransform(FRotator(0.,Dice*3000.,0.),Point(Px,Py,.03),FVector(Luck.FRandRange(.9f,1.7f))));
        else if(Z>.4 && Z<1.6 && Dice<.10f) Lay2(Rows,TEXT("stone_stump_a"),Px,Py,.05,Luck.FRandRange(.9f,1.4f),false);
    }
    // Stones: along the river, round the pool, on the foot of the mountain and on the shore.
    static const TCHAR* Stones[]={TEXT("stone_moss_a1"),TEXT("stone_moss_a2"),TEXT("stone_moss_a4"),TEXT("stone_moss_b1"),TEXT("stone_moss_b3"),TEXT("stone_moss_a5")};
    const auto Rock2=[&](double Px,double Py,double Size,double Sink) {
        const int K=Luck.RandRange(0,5); Lay2(Rows,Stones[K],Px,Py,Sink*Size,Size,false);
        if(Size>.55) Wall(Px,Py,1.55*Size,1.55*Size,Drawn(Px,Py)+(.95-Sink)*Size);
    };
    for(int i=0;i<2600;i++) {
        const double Px=X+Luck.FRandRange(float(-Rx*1.1),float(Rx*1.1)),Py=Y+Luck.FRandRange(float(-Ry*1.1),float(Ry*1.1)),Z=Drawn(Px,Py),W=River(Px,Py); const float Dice=Luck.FRand(); const float Size=Luck.FRandRange(.45f,1.6f);
        if(TrackOff(Px,Py)<5.5 || !Bare(Px,Py,1.6)) continue;
        const bool Bank=W>.92 && W<1.35 && Z>-.6, Shore=Z>-.9 && Z<1.1 && Sand(Px,Py)<.3 && W>1.4, Mountain=Z>16. && Dice<.35f;
        if(FMath::Abs(Px-Ford.X())<17. && FMath::Abs(Py-Ford.Y())<16.) continue;
        if(FMath::Square(Px-StepsMid.X())+FMath::Square(Py-StepsMid.Y())<11.*11.) continue;
        if(!Bank && !Shore && !Mountain) continue;
        if(FMath::Square(Px-Swamp.X())+FMath::Square(Py-Swamp.Y())<70.*70.) continue;
        Rock2(Px,Py,Mountain?Size*1.5:Size,.34);
    }
    // Shells and pebbles on the sand.
    for(int i=0;i<1400;i++) {
        const double Px=X+Luck.FRandRange(float(-Rx),float(Rx)),Py=Y+Luck.FRandRange(float(-Ry*1.05),float(-Ry*.55)),Z=Drawn(Px,Py); const float Dice=Luck.FRand();
        if(Z<.25 || Z>2.4 || Sand(Px,Py)<.4 || !Bare(Px,Py,.3)) continue;
        Lay2(Rows,Dice<.55f?TEXT("stone_shell_a"):Dice<.8f?TEXT("stone_stone_a"):TEXT("stone_stone_b"),Px,Py,.01,Luck.FRandRange(.8f,2.2f),false);
    }
    // Round the nest: ferns that keep the wind off, and a ring of stones.
    for(int i=0;i<9;i++) { const double A=-.75+i*.26,R=5.4+.9*(i%3),Px=Nest.X()+R*FMath::Cos(A),Py=Nest.Y()+R*FMath::Sin(A); if(TrackOff(Px,Py)<4.) continue; Lay2(Soft,i%2?TEXT("fern_reus_a"):TEXT("blad_a"),Px,Py,.05,.85+.1*(i%3),true); }      // behind it only: from the way he looks right into it
    for(auto& Row:Rows) if(auto* Group=Pawn->LandRow(Row.Key,true,0.f)) { Group->WorldPositionOffsetDisableDistance=6000; Group->MarkRenderStateDirty(); Group->AddInstances(Row.Value,false,false); }
    for(auto& Row:Soft) {
        // A bush has its wood apart.
        if(auto* Group=Pawn->LandRow(Row.Key,!Row.Key.StartsWith(TEXT("grass")) && !Row.Key.StartsWith(TEXT("lily")),170.f)) { Group->WorldPositionOffsetDisableDistance=5000; Group->MarkRenderStateDirty(); Group->AddInstances(Row.Value,false,false); }
        if(Row.Key==TEXT("bush_hibis_foliage") && AIslandPilot::LandModel(TEXT("bush_hibis_wood"))) if(auto* Stick=Pawn->LandRow(TEXT("bush_hibis_wood"),true,170.f)) Stick->AddInstances(Row.Value,false,false);
    }
    // The puddles on the way, laid on the land as it is drawn; they splash like the others (IslandGrowth.cpp).
    if(auto* Skin=MaterialAt(TEXT("M_Mud"))) {
        TArray<FVector> V,N; TArray<FVector2D> UV; TArray<int32> I;
        for(const FVector& M:Puddles) {
            constexpr int Row=13; const int First=V.Num(); const double Z=Drawn(M.X,M.Y);
            for(int j=0;j<Row;j++) for(int i=0;i<Row;i++) {
                const double U=(double(i)/(Row-1)-.5)*2.,W=(double(j)/(Row-1)-.5)*2.,Px=M.X+U*M.Z*1.35,Py=M.Y+W*M.Z*1.35;
                V.Add(Point(Px,Py,FMath::Lerp(Drawn(Px,Py),Z,.35)+.045)); N.Add(FVector::UpVector); UV.Add({U*1.35,W*1.35});
                if(i && j) { const int A=First+j*Row+i; for(const int T:{A-Row-1,A-1,A,A-Row-1,A,A-Row}) I.Add(T); }
            }
            Pawn->Growth.Muds.Add({FVector(M.X,M.Y,Z),M.Z,0.});
        }
        if(V.Num()) {
            auto* Mesh=Part<UProceduralMeshComponent>(); Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); Mesh->SetCastShadow(false);
            Mesh->CreateMeshSection_LinearColor(0,V,I,N,UV,TArray<FVector2D>(),TArray<FVector2D>(),TArray<FVector2D>(),TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false);
            Mesh->SetMaterial(0,Skin); Mesh->SetCullDistance(26000.f);
        }
    }
    int Many=0; for(const auto& Row:Soft) Many+=Row.Value.Num(); for(const auto& Row:Rows) Many+=Row.Value.Num();
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_DINOGREEN %d things in %d kinds"),Many,Rows.Num()+Soft.Num());
    DinoFalls();
}

// The falls: a stream over the shoulder of the mountain, three veils of water, foam on the pool, stones, and a rainbow by day.
void FIslandBuilder::DinoFalls()
{
    using namespace island::dino;
    auto* Brook=MaterialAt(TEXT("M_Brook")); auto* Water2=MaterialAt(TEXT("M_Fall")); auto* Froth=MaterialAt(TEXT("M_Foam")); auto* Bow=MaterialAt(TEXT("M_Bow"));
    if(!Brook || !Water2 || !Froth) return;
    const auto Sheet=[&](const TArray<FVector>& P,const TArray<FVector2D>& UV,int Row,UMaterialInterface* Skin,FVector Face=FVector::ZeroVector) {
        TArray<int32> I; TArray<FVector> N; N.Init(FVector::ZeroVector,P.Num());
        for(int j=1;j<P.Num()/Row;j++) for(int i=1;i<Row;i++) { const int A=j*Row+i; for(const int T:{A-Row-1,A-1,A,A-Row-1,A,A-Row}) I.Add(T); }
        for(int k=0;k<I.Num();k+=3) { FVector Nn=FVector::CrossProduct(P[I[k+2]]-P[I[k]],P[I[k+1]]-P[I[k]]); if((Nn|(Face.IsZero()?FVector::UpVector:Face))<0.) { Swap(I[k+1],I[k+2]); Nn=-Nn; } for(int m=0;m<3;m++) N[I[k+m]]+=Nn; }
        for(FVector& V:N) { V=V.GetSafeNormal(); if(Face.IsZero()?V.Z<0.:(V|Face)<0.) V=-V; }
        auto* Mesh=Part<UProceduralMeshComponent>();
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); Mesh->SetCastShadow(false);
        Mesh->CreateMeshSection_LinearColor(0,P,I,N,UV,TArray<FVector2D>(),TArray<FVector2D>(),TArray<FVector2D>(),TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false);
        Mesh->SetMaterial(0,Skin);
        Mesh->SetCullDistance(90000.f);
        return Mesh;
    };
    const auto MidX=[](double y) { return dino::Falls.X()+5.*FMath::Sin((y-dino::Falls.y)*.05); };
    // Where the edge is: from the pool towards the mountain, the first place where the land is high.
    double Edge=dino::Falls.y+2.; while(Edge<dino::Falls.y+30. && Drawn(MidX(Edge),Y+Edge)<FallTop-1.6) Edge+=.25;
    double Foot=dino::Falls.y; while(Foot>dino::Falls.y-30. && Drawn(MidX(Foot),Y+Foot)>.6) Foot-=.25;
    const double Lip=Drawn(MidX(Edge+1.5),Y+Edge+1.5)+.42;
    // The stream on top.
    {
        TArray<FVector> P; TArray<FVector2D> UV; constexpr int Row=9; double Run=0.,Level=Lip;
        for(double y=Edge-.6;y<dino::Falls.y+82.;y+=1.8) {
            const double Px=MidX(y); if(y>Edge+1.) Level=FMath::Max(Level+.006,Drawn(Px,Y+y)+.30); Level=FMath::Min(Level,Drawn(Px,Y+y)+.95);
            const double Half=3.3*FMath::Clamp((dino::Falls.y+84.-y)/14.,.1,1.); Run+=1.8;
            for(int k=0;k<Row;k++) { const double U=double(k)/(Row-1); P.Add(FVector(Px+(U-.5)*2.*Half,Y+y,Level+.03*FMath::Sin(Run*1.9+k))*100.); UV.Add({U,-Run}); }
        }
        if(P.Num()>=2*Row) Sheet(P,UV,Row,Brook);
    }
    // Three veils. They fall towards the north: into the pool, where he stands.
    const double Ex=MidX(Edge),Out=Foot-3.4;
    for(int Veil=0;Veil<3;Veil++) {
        TArray<FVector> P; TArray<FVector2D> UV; constexpr int Row=13,Steps=40; double Run=0.; FVector Last;
        for(int j=0;j<Steps;j++) {
            const double T=double(j)/(Steps-1),Py=FMath::Lerp(Edge+.9,Out,FMath::Pow(T,.62))-Veil*.5*T,Pz=FMath::Lerp(Lip+.05,-.2,T*T);
            const FVector Mid(Ex,Y+Py,Pz); if(j) Run+=(Mid-Last).Size(); Last=Mid;
            const double Half=(3.1+3.2*T)*(1.-.13*Veil);
            for(int i=0;i<Row;i++) { const double U=double(i)/(Row-1); P.Add(FVector(Ex+(U-.5)*2.*Half,Mid.Y-.9*FMath::Sin(U*PI)*(.4+T)-.30*FMath::Sin(U*17.+Veil*2.)*T,Pz)*100.); UV.Add({U,Run}); }
        }
        auto* Skin=UMaterialInstanceDynamic::Create(Water2,Pawn);
        Skin->SetScalarParameterValue(TEXT("Shift"),float(Veil)*1.37f+.4f); Skin->SetScalarParameterValue(TEXT("Much"),Veil?.62f:.95f); Skin->SetScalarParameterValue(TEXT("Wide"),8.f);
        Sheet(P,UV,Row,Skin,FVector(0.,-1.,0.))->SetTranslucentSortPriority(1+Veil);
    }
    {
        TArray<FVector> P; TArray<FVector2D> UV; constexpr int Row=33;
        for(int j=0;j<Row;j++) for(int i=0;i<Row;i++) { const double U=(double(i)/(Row-1)-.5)*34.,V=(double(j)/(Row-1)-.5)*30.; P.Add(FVector(Ex+U,Y+Out-2.+V,.26)*100.); UV.Add({U*1.3,V*1.5}); }
        Sheet(P,UV,Row,Froth);
    }
    if(Bow) {
        TArray<FVector> P; TArray<FVector2D> UV; constexpr int Row=9,Steps=49;
        for(int j=0;j<Steps;j++) for(int i=0;i<Row;i++) { const double A=PI*(.02+.96*j/(Steps-1)),K=double(i)/(Row-1),R=11.4+K*2.3; P.Add(FVector(Ex+FMath::Cos(A)*R*1.2,Y+Out-6.,FMath::Sin(A)*R-1.)*100.); UV.Add({double(j)/(Steps-1),K}); }
        Sheet(P,UV,Row,Bow,FVector(0.,-1.,0.))->SetTranslucentSortPriority(9);
    }
    Pawn->DinoSpray=FVector(Ex,Y+Out-1.5,.3);
    // Lava: it finds its own way down from the rim, as water would, and stops long before the jungle. One stream he sees from the gate.
    UMaterialInterface* Fire=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/Dino/Materials/M_DinoLava.M_DinoLava")); if(!Fire) Fire=MaterialNamed(TEXT("Lava"));
    if(Fire) for(double A0:{-1.98,.62,2.4}) {
        double Px=Volcano.X()+(CraterR+3.)*FMath::Cos(A0),Py=Volcano.Y()+(CraterR+3.)*FMath::Sin(A0); FVector2D Way(FMath::Cos(A0),FMath::Sin(A0)); double Run=0.;
        TArray<FVector> P,Crust; TArray<FVector2D> UV,UV2; constexpr int Row=9; const double Long=A0<0.?46.:66.;
        while(Run<Long) {
            const FVector2D Down(Drawn(Px-3.5,Py)-Drawn(Px+3.5,Py),Drawn(Px,Py-3.5)-Drawn(Px,Py+3.5)),Out2=FVector2D(Px-Volcano.X(),Py-Volcano.Y()).GetSafeNormal();
            Way=(Way*1.6+Down.GetSafeNormal()*.7+Out2*.5).GetSafeNormal();
            const double Left=Long-Run,Half=(2.05+.60*FMath::Sin(Run*.23+A0*7.)+.30*FMath::Sin(Run*.71))*FMath::Clamp(Left/5.,.12,1.)*FMath::Clamp(.75+.5*Run/Long,0.,1.2);
            for(int k=0;k<Row;k++) { const double U=(double(k)/(Row-1)-.5)*2.,X1=Px-Way.Y*U*Half,Y1=Py+Way.X*U*Half; P.Add(Point(X1,Y1,Drawn(X1,Y1)+.84-.54*U*U)); UV.Add({U,Run});
                const double W=Half*1.06+.42+.22*FMath::Sin(Run*.9+(U<0.?0.:2.))*FMath::Sin(Run*.37),X2=Px-Way.Y*U*W,Y2=Py+Way.X*U*W; Crust.Add(Point(X2,Y2,Drawn(X2,Y2)+.62+.10*FMath::Sin(Run*1.7+U*5.)-1.25*U*U*U*U*FMath::Abs(U))); UV2.Add({U*W*.3,Run*.3}); }
            Px+=Way.X*1.1; Py+=Way.Y*1.1; Run+=1.1;
        }
        Sheet(P,UV,Row,Fire);
        if(auto* Cold=MaterialAt(TEXT("Skins/MI_Stone_wet"))) Sheet(Crust,UV2,Row,Cold);           // cooled along its edges
    }
    // Rock beside the water: crags from the pool to the edge. A scan has no back, so nothing may stand out above the land behind it.
    TMap<FString,TArray<FTransform>> Rows;
    const auto Crag=[&](const TCHAR* Id,double Px,double y,double Pz,double Size,double Turn,double Lean) { Rows.FindOrAdd(Id).Add(FTransform(FQuat(FRotator(0.,Turn,0.))*FQuat(FVector(1.,0.,0.),FMath::DegreesToRadians(-Lean)),FVector(Px,Y+y,Pz)*100.,FVector(Size))); };
    for(double S:{-1.,1.}) for(int k=0;k<3;k++) {
        const double Px=Ex+S*(11.5+k*13.); double y=Foot; while(y<dino::Falls.y+40. && Drawn(Px,Y+y)<4.) y+=.5;
        double Top=1.e9; for(double B:{-4.,0.,4.}) for(double D:{10.,14.}) Top=FMath::Min(Top,Drawn(Px+B,Y+y+D));
        if(Top<9.) continue;
        Crag(TEXT("stone_crag_a"),Px,y+1.5,FMath::Min(-1.,Top-19.),1.12+.1*(k%2),180.+S*(4.+k*5.),3.);
        Crag(TEXT("stone_crag_a"),Px+S*5.,y+5.5,FMath::Min(6.,Top-18.),1.05,180.-S*7.,5.);
    }
    for(auto& Row:Rows) if(auto* Group=Bed(Row.Key)) Group->AddInstances(Row.Value,false,false);
    if(auto* Wet=MaterialAt(TEXT("Skins/MI_Stone_wet"))) if(auto* Damp=Pawn->LandRow(TEXT("stone_moss_a2"),true,0.f)) {
        Damp->SetMaterial(0,Wet);
        for(int i=0;i<13;i++) { const double A=i*2.4,R=6.4+1.2*(i%4),Px=Ex+FMath::Cos(A)*R*1.25,Py=Y+Out+FMath::Sin(A)*R*.6; if(FMath::Abs(Px-Ex)<4. && Py<Y+Out+3.) continue; Damp->AddInstance(FTransform(FRotator(0.,i*71.,0.),FVector(Px,Py,FMath::Max(-1.1,Drawn(Px,Py)-.7))*100.,FVector(.95+.3*(i%4)))); }
    }
}

// The open jeep of the island (Tools/dino/jeep.py): green lacquer from the garage, everything else in its own colours.
void FIslandBuilder::Safari(AIslandPilot::FRig& R,const Model& M)
{
    if(auto* Hull=KitPiece(R.Body,TEXT("Jeep"),TEXT("Hull"),FVector::ZeroVector,0.)) if(auto* Lacquer=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Island/Mods/M_ModPaint.M_ModPaint"))) {
        auto* Coat=UMaterialInstanceDynamic::Create(Lacquer,Pawn);
        Coat->SetVectorParameterValue(TEXT("Tint"),Pigment(M.paint));
        Hull->SetMaterial(0,Coat);
        R.Coat.Add(Coat);
    }
    KitPiece(R.Body,TEXT("Jeep"),TEXT("Trim"),FVector::ZeroVector,0.);
    if(auto* Glass=KitPiece(R.Body,TEXT("Jeep"),TEXT("Pane"),FVector::ZeroVector,0.)) Glass->SetCastShadow(false);
    R.Helm=Part<USceneComponent>(R.Body);
    R.Helm->SetRelativeLocation(Point(.20,-.40,1.13));
    KitPiece(R.Helm,TEXT("Jeep"),TEXT("Stuur"),FVector::ZeroVector,0.);
    for(int j=0;j<4;j++) {
        auto* Hub=Part<USceneComponent>(R.Root);
        Hub->SetRelativeLocation(Point((j<2?.5:-.5)*M.wheelbase,(j%2?.5:-.5)*M.track,M.wheel));
        R.Axle[j]=Hub;
        KitPiece(Hub,TEXT("Jeep"),TEXT("Wheel"),FVector::ZeroVector,j%2?0.:180.);
    }
}
