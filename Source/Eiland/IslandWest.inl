// The towns (round six): drawn after the plans in IslandCityPlan.cpp, which grew from the land. The streets bend and climb, the houses stand
// along them (the placing table in IslandCityLots.cpp), and between them are squares, quays, a church on a hill and parks. Nothing here knows
// where a town lies: whatever there is one of asks for its place by name (IslandCityPlaces.h).
// Whatever is solid here has a block that is turned with it (Block::turn).
// Something solid that is turned: `HalfU` along `Yaw` (radians), `HalfV` across it.
void FIslandBuilder::Bar(double X,double Y,double HalfU,double HalfV,double Yaw,double Top,double Low)
{
    Block B{X,Y,HalfU,HalfV,Top,Low}; B.turn=Yaw;
    if(HalfU*HalfV>.5) Mark(X,Y,HalfU+1.2,HalfV+1.2,FMath::RadiansToDegrees(Yaw),3);
    Pawn->Game.walls.push_back(B);
}

// The floor itself: made in IslandCityFloor.cpp, dressed here.
void FIslandBuilder::TownFloor()
{
    using namespace wijkplan;
    const auto Skin_=[](const TCHAR* Name) { return LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Island/Stad/%s.%s"),Name,Name)); };
    int Triangles=0;
    for(const Sheet& S:Floor(InTown)) {
        TArray<FVector> P,N; TArray<FVector2D> Uv,Way_; TArray<FLinearColor> Tint; TArray<FProcMeshTangent> Lean; TArray<int32> I;
        const int Many=int(S.corners.size());
        P.Reserve(Many); N.Reserve(Many); Uv.Reserve(Many); Way_.Reserve(Many); Tint.Reserve(Many);
        for(const Corner& C:S.corners) {
            P.Add(FVector(C.x,C.y,C.z)*100.); N.Add(FVector(C.nx,C.ny,C.nz)); Uv.Add({C.u,C.v}); Way_.Add({C.s,C.t}); Tint.Add(FLinearColor(C.r,C.g,C.b,C.a));
        }
        I.Reserve(int(S.faces.size()));
        for(int F:S.faces) I.Add(F);
        // Which way the pattern runs, for its bumps.
        TArray<FVector> Along,Down; Along.SetNumZeroed(Many); Down.SetNumZeroed(Many);
        for(int F=0;F+2<I.Num();F+=3) {
            const int A=I[F],B=I[F+1],C=I[F+2];
            const FVector E=P[B]-P[A],G=P[C]-P[A]; const FVector2D U=Uv[B]-Uv[A],V=Uv[C]-Uv[A];
            const double Det=U.X*V.Y-U.Y*V.X;
            if(FMath::Abs(Det)<1.e-7) continue;
            const FVector T=(E*V.Y-G*U.Y)/Det,D=(G*U.X-E*V.X)/Det;
            for(int K:{A,B,C}) { Along[K]+=T; Down[K]+=D; }
        }
        for(int K=0;K<Many;K++) {
            const FVector T=(Along[K]-N[K]*(Along[K]|N[K])).GetSafeNormal(1.e-6,FVector(1.,0.,0.));
            Lean.Add(FProcMeshTangent(T,((N[K]^T)|Down[K])<0.));
        }
        UMaterialInterface* Worn=nullptr;
        switch(S.skin) {
        case Skin::Road: Worn=Skin_(TEXT("M_WijkStraat")); break;
        case Skin::Side: Worn=Skin_(*FString::Printf(TEXT("MI_WijkStoep%d"),S.kind)); break;
        case Skin::Path: Worn=Skin_(*FString::Printf(TEXT("MI_WijkPad%d"),S.kind)); break;
        case Skin::Square: Worn=Skin_(*FString::Printf(TEXT("MI_WijkPlein%d"),FMath::Min(S.kind,3))); break;
        case Skin::Stone: Worn=Finishes.FindRef(S.kind?Ashlar:0x855844); break;
        case Skin::Grass: Worn=Finishes.FindRef(stad::Mown); break;
        }
        auto* Mesh=Part<UProceduralMeshComponent>();
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCastShadow(S.skin==Skin::Stone || S.skin==Skin::Path);
        Mesh->CreateMeshSection_LinearColor(0,P,I,N,Uv,Way_,TArray<FVector2D>(),TArray<FVector2D>(),Tint,Lean,false,false);
        if(Worn) Mesh->SetMaterial(0,Worn);
        Triangles+=I.Num()/3;
    }
    // Where he drives and where no plant grows.
    const Plan& Map=island::wijk::Of(InTown);
    for(const island::wijk::Street& S:Map.streets) {
        const bool bWalk=S.way==island::wijk::Way::Walk;
        for(double At=2.5;At<S.Length()+2.4;At+=5.) {
            const Waypoint Q=S.At(FMath::Min(At,S.Length())); const double A=Deg(S.Yaw(FMath::Min(At,S.Length())));
            Mark(Q.x,Q.y,4.2,S.half+S.walk+1.2,A,3);
            if(!bWalk) Mark(Q.x,Q.y,3.,S.half,A,4);
        }
    }
    for(const Node& N:Map.nodes) if(N.ring>0.) { for(double A=0.;A<180.;A+=22.5) { Mark(N.x,N.y,N.ring+12.,(N.ring+12.)*.2,A,1); Mark(N.x,N.y,N.ring+9.,(N.ring+9.)*.2,A,4); } }
    for(const Crossroad& C:Crossroads(InTown)) if(!C.edge.empty()) Mark(C.x,C.y,10.,10.,45.,7);
    for(const Patch& F:Map.patches) if(island::wijk::Paved(F.kind)) {
        FBox2D Box_(ForceInit); for(const Waypoint& Q:F.edge) Box_+=FVector2D(Q.x,Q.y);
        for(double Y=Box_.Min.Y;Y<Box_.Max.Y;Y+=2.) for(double X=Box_.Min.X;X<Box_.Max.X;X+=2.) if(island::wijk::Inside(F.edge,X,Y)) Mark(X,Y,1.4,1.4,0.,3);
    }
    for(const Canal& C:Map.canals) for(size_t K=0;K+1<C.line.size();K+=2) { const Waypoint &A=C.line[K],&B=C.line[K+1]; Mark(A.x,A.y,5.,C.half+5.5,Deg(FMath::Atan2(B.y-A.y,B.x-A.x)),3); }
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_WIJK floor %d triangles"),Triangles);
}

// How far the land goes down under what is laid there, and where the canals are dug.
double FIslandBuilder::TownLand(double X,double Y,double H)
{
    using namespace island::wijk;
    if(!Planned(X,Y)) return H;
    const Plan& Map=island::wijk::Of(island::wijk::TownAt(X,Y));
    if(Canalside(Map,X,Y,8.)<4.3) return CanalFloor-.35;
    // Under a deck in the air the land stays out of it, and lies under the street that passes there.
    if(double Lift=0.;Over(X,Y,Lift)) H=FMath::Min(H,Ground+Lift-1.);
    if(!island::wijk::Beyond(X,Y) && Clear(Map,X,Y,2.,true,false)<-.6) return FMath::Min(H,Ground+Level(X,Y)-.6);
    for(const Patch& F:Map.patches) if(island::wijk::Paved(F.kind) && island::wijk::Inside(F.edge,X,Y)) return Ground+Level(X,Y)-.5;
    return H;
}

// The houses: everything from the placing table.
void FIslandBuilder::TownHouses()
{
    using namespace wijkplan;
    using stad::Unit; using stad::Shop; using stad::Storey;
    TArray<int> Deck_; int LastHue=-1,LastHome=0;
    FRandomStream Luck(97563+InTown*1571);
    const auto NextShop=[&] {
        if(!Deck_.Num()) { for(int i=1;i<=16;i++) Deck_.Add(i); for(int i=15;i>0;i--) Deck_.Swap(i,Luck.RandRange(0,i)); }
        return Deck_.Pop();
    };
    const auto NextHue=[&] { int H=Luck.RandRange(0,15); if(H==LastHue) H=(H+3)%16; return LastHue=H; };
    static const int Feet[]={0x855844,0xa7a297,0x918675,0x8a4b32};
    int Which=0;
    // The pizza of the story comes out of the house behind the place where it waits.
    const Lot* Pizza=nullptr; if(constexpr Stek At=island::wijk::Place("pizza");At.town==InTown) for(const Lot& L:Lots(InTown)) if(L.kind==Build::Row && (!Pizza || FMath::Square(L.x-At.x)+FMath::Square(L.y-At.y)<FMath::Square(Pizza->x-At.x)+FMath::Square(Pizza->y-At.y))) Pizza=&L;
    for(const Lot& L:Lots(InTown)) {
        FRandomStream Dice(L.seed*37+11+Which); Which++;
        const double H=Deg(L.yaw),Z=Ground+L.z+WalkTop;
        const FVector2D Out=Dir(L.yaw),Side(-Out.Y,Out.X),Front(L.x,L.y),Mid=Front-Out*(L.depth*.5);
        // A building with a face brings its own foot, steps and walls (IslandGevel.inl).
        double Yard=0.; for(bool bRoom=true;bRoom && Yard<3.7;) { for(double E:{-.45,0.,.45}) { const FVector2D Q=Front-Out*(L.depth+Yard+.5)+Side*(E*L.front); bRoom=bRoom && Crust(Q.X,Q.Y)<=0. && !Housed(Q.X,Q.Y) && !HofAt(Q.X,Q.Y,.4); } if(bRoom) Yard+=.5; }      // the room behind it, before a path or another house begins
        const char* Name=L.kind!=Build::Gate && L.kind!=Build::Mark?GevelFor(UTF8_TO_TCHAR(L.name),L.front,L.depth,Mid,Yard):nullptr;
        if(Gevel(Name?Name:L.name,Front,L.yaw,Z,L.kind==Build::Row?NextHue():-1)) { if(L.garden) FrontGarden(L.x,L.y,L.yaw,L.front,L.street,Which); continue; }
        // Its foot goes down as far as the ground does.
        if(L.low>.08 && L.kind!=Build::Gate && L.kind!=Build::Mark) {
            const double Deep_=L.low+.35;
            Put(Box,Feet[Dice.RandRange(0,3)],{Mid.X,Mid.Y,Z-.02-Deep_*.5},{L.depth-.12,L.front-.06,Deep_},FRotator(0.,H,0.));
        }
        // Where the pavement lies lower than its floor: steps along the front.
        if(const double Drop=L.z-Level(L.x+Out.X*.6,L.y+Out.Y*.6);Drop>.17 && L.kind!=Build::Gate && L.kind!=Build::Mark) {
            const int Many=FMath::Min(5,FMath::FloorToInt(Drop/.17));
            for(int n=0;n<Many;n++) {
                const double Top=Z-Drop*(n+1)/(Many+1); const FVector2D C=Front+Out*(.16+.32*n);
                Put(Box,0x9a9488,{C.X,C.Y,Top-.4},{.33,L.front-.1,.8},FRotator(0.,H,0.));
                Bar(C.X,C.Y,.165,L.front*.5-.05,L.yaw,Top,Top-.8); Pawn->Game.walls.back().deck=true;
            }
        }
        switch(L.kind) {
        case Build::Row: {
            int Sells=L.home?17+(LastHome=(LastHome+Dice.RandRange(1,3))%4):NextShop();
            if(&L==Pizza) Sells=4;
            const int Hue=NextHue(),Storeys=L.storeys;
            const double High=House(L.x,L.y,Z,H,L.front/Unit,Sells,Storeys,Hue,L.gables,Dice);
            Bar(Mid.X,Mid.Y,L.depth*.5,L.front*.5,L.yaw,Z+High);
            LineFronts.push_back({L.x,L.y,Z,L.yaw,L.front*.5,Z+Shop+Storeys*Storey,bWestern});
            // With its back to a square it has a second front there: a shop, and windows with flowers above it.
            const FVector2D Rear=Front-Out*L.depth;
            const auto Open=[&](double Far) { const FVector2D P=Rear-Out*Far; for(const Patch& F:island::wijk::Of(InTown).patches) if(F.kind==Field::Square && island::wijk::Inside(F.edge,P.X,P.Y)) return true; return false; };
            if(L.low<.3 && Storeys && (Open(1.5) || Open(4.))) {
                const int Other=NextShop();
                Stad(*FString::Printf(TEXT("Winkel%02d"),Other),Rear.X,Rear.Y,Z,H+180.,Hue,-1,L.front/Unit);
                Pawn->Town.Doors.Add({FVector(Rear.X,Rear.Y,Z),L.yaw+PI,Other}); BurgerDoor(Rear.X,Rear.Y,Z,H+180.,Other,L.front/Unit);
                const int Kind=Dice.RandRange(1,4);
                for(int n=0;n<Storeys;n++) Stad(*FString::Printf(TEXT("Boven%d"),Kind),Rear.X,Rear.Y,Z+Shop+n*Storey,H+180.,Hue,-1,L.front/Unit);
            }
            else {
                // A kitchen or a shed behind it only where two metres stay free up to the next pavement: on a corner it stood across the way of everybody who walks there.
                bool bRoom=L.low<.5;
                for(double U:{-.38,0.,.38}) { const FVector2D P=Rear-Out*2.2+FVector2D(-Out.Y,Out.X)*U*L.front; bRoom=bRoom && Clear(island::wijk::Of(InTown),P.X,P.Y,3.,true,false)>.2; }
                Behind(Rear,H,Z,L.front/Unit,Storeys,Hue,bRoom);
                if(L.low<.5) BackGarden(Rear,L.yaw,L.front,Which);
            }
            const double Tall=Shop+Storeys*Storey;             // (what hangs on its side walls: Walls(), below)
            // The roofs of the kit rest on their neighbours: between the wall and the tiles a band of stone, or one looks through it.
            const double Up=High-Tall,Fill=!Storeys?0.:Up>3.3?.52:Up>3.15?.19:Up>3.?.49:Up>2.?.24:0.;
            if(Fill>0.) { const FVector2D C=Mid-Out*.16; Put(Box,0xd9d0be,{C.X,C.Y,Z+Tall+Fill*.5},{L.depth-.352,L.front-.022,Fill-.006},FRotator(0.,H,0.)); }
            if(L.street>=0 && island::wijk::Of(InTown).streets[size_t(L.street)].lane) Alley(L,Which);
            // Signs that hang over the pavement, in the narrow streets.
            if(!L.home && Dice.FRand()<.45) { const FVector2D Q=Front+Side*(L.front*.5-.35)+Out*.02; Stad(*FString::Printf(TEXT("Uithang%d"),Dice.RandRange(1,12)),Q.X,Q.Y,Z+Shop+1.9,H,-1,-1,1.,.8); }
            if(L.garden) FrontGarden(L.x,L.y,L.yaw,L.front,L.street,Which);
            break; }
        case Build::Gate:
            Stad(TEXT("Poort"),L.x,L.y,Z,H,NextHue(),-1,L.front/Unit);
            for(double E:{-1.,1.}) { const FVector2D Q=Front+Side*(E*3.55*L.front/Unit); Bar(Q.X,Q.Y,.35,.35,L.yaw,Z+4.); }
            break;
        case Build::Free: case Build::Tower:
            Centre(UTF8_TO_TCHAR(L.name),Mid.X,Mid.Y,Z,H,L.scale);
            if(L.garden) FrontGarden(L.x,L.y,L.yaw,L.front,L.street,Which);
            break;
        case Build::Mark: Monument(L.name,Front,Mid,L.yaw,Z); break;
        }
    }
    // The side walls, wherever one shows.
    for(const island::wijk::Dressing& W:island::wijk::Walls(InTown)) {
        const double H=Deg(W.yaw),Z=Ground+W.z+WalkTop; const int Hue=(W.lot*7+3)%16;
        switch(W.what) {
        case island::wijk::Hang::Window: Stad(*FString::Printf(TEXT("Zij%d"),W.pick),W.x,W.y,Z,H,Hue); break;
        case island::wijk::Hang::Foot: Stad(*FString::Printf(TEXT("Laag%d"),W.pick),W.x,W.y,Z,H,Hue); break;
        case island::wijk::Hang::Ivy: Stad(TEXT("Zij8"),W.x,W.y,Z,H); break;
        case island::wijk::Hang::Painted: Stad(*FString::Printf(TEXT("Verf%d"),W.pick),W.x,W.y,Z,H,-1,-1,1.,W.size); break;
        case island::wijk::Hang::Painting: Stad(TEXT("Schildering"),W.x+FMath::Cos(W.yaw)*.01,W.y+FMath::Sin(W.yaw)*.01,Z,H,-1,W.pick,1.,W.size); break;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_WIJK %d buildings, %d things on their side walls"),int(Lots(InTown).size()),int(island::wijk::Walls(InTown).size()));
}

// In an alley, where two houses meet: a lamp on the wall, and what the neighbours put outside. It stands against the wall, so that a car comes past.
void FIslandBuilder::Alley(const island::wijk::Lot& L,int Nth)
{
    using namespace wijkplan;
    const FVector2D Out=Dir(L.yaw),Side_(-Out.Y,Out.X),P=FVector2D(L.x,L.y)+Side_*(L.front*.5);
    // Only where somebody lives next door: a corner of the street keeps its view.
    if(const FVector2D Next=P+Side_*1.2-Out*1.;!island::wijk::Housed(Next.X,Next.Y)) return;
    const FVector2D Q=P+Out*.4; const double Z=Ground+Level(Q.X,Q.Y)+WalkTop,H=Deg(L.yaw);
    if(Nth%2) {
        Stad(TEXT("Steeg6"),P.X+Out.X*.02,P.Y+Out.Y*.02,Z,H);
        Lantern({P.X+Out.X*.52,P.Y+Out.Y*.52,Z+2.84},FLinearColor(1.f,.72f,.40f),300.,.16);
    }
    // Not on the steps before a door, and not on a steep piece, where a pot rolls away.
    const double Slope=FMath::Abs(Level(Q.X+Side_.X,Q.Y+Side_.Y)-Level(Q.X-Side_.X,Q.Y-Side_.Y))*.5;
    if(FMath::Abs(L.z-Level(Q.X,Q.Y))>.17 || Slope>.07) return;
    static const int What[]={1,3,2,1,4,7,1,8,3,5,2,1,4,8}; const int Piece=What[(L.seed+Nth)%14];
    Bar(P.X+Out.X*.27,P.Y+Out.Y*.27,.27,Piece==7?.3:.95,L.yaw,Z+(Piece==5?2.2:.8));
    Weak(Piece==7?Brittle::Bollard:Piece==3?Brittle::Bench:Piece==5?Brittle::Fence:Brittle::Stall,[&]{ Stad(*FString::Printf(TEXT("Steeg%d"),Piece),P.X+Out.X*.03,P.Y+Out.Y*.03,Z,H); },LastWall());
}

// The back of a house for any direction: what Backside() does on the four sides of a block.
void FIslandBuilder::Behind(const FVector2D& At,double Heading,double Z,double Wide,int Storeys,int Hue,bool bYard)
{
    using namespace stad;
    const double A=FMath::DegreesToRadians(Heading);
    const FVector2D In(-FMath::Cos(A),-FMath::Sin(A)), Across(-FMath::Sin(A),FMath::Cos(A));
    const int Seed=FMath::Abs(int(At.X*1.3)+int(At.Y*2.1)*7), Kind=1+Seed%5;
    if(bYard) {
        Stad(*FString::Printf(TEXT("Achter%d"),Kind),At.X,At.Y,Z,Heading+180.,Hue,-1,Wide);
        if(Kind==1 || Kind==4) {
            const double U=(Kind==1?-1.45:-2.32)*Wide, Half=(Kind==1?2.05:1.22)*Wide;
            const FVector2D C=At+In*.49+Across*U;
            Bar(C.X,C.Y,.49,Half,A,Z+2.5);
        }
    }
    for(int n=0;n<Storeys;n++) if((Seed/5+n*3)%4!=3 || !n) Stad(*FString::Printf(TEXT("Achterop%d"),1+(Seed/5+n)%4),At.X,At.Y,Z+Shop+n*Storey,Heading+180.,Hue,-1,Wide);
}

// Behind the house: a mown lawn, tiles to sit on, beds with vegetables and flowers. All of it flat, so that he can run and drive through.
void FIslandBuilder::BackGarden(const FVector2D& At,double Yaw,double Wide,int Seed)
{
    using namespace wijkplan;
    const FVector2D In=-Dir(Yaw),Side(-In.Y,In.X);
    const double Deep_=5.+Seed%4*.8,Broad=Wide*.5-.35,H=Deg(Yaw);
    if(Seed%6==0) return;                                         // some leave theirs wild
    double High=-1.e9,Low=1.e9;
    for(double U:{.6,Deep_*.5,Deep_+.4}) for(double V:{-Broad,0.,Broad}) {
        const FVector2D P=At+In*U+Side*V;
        if(Housed(P.X,P.Y) || Crust(P.X,P.Y)>0. || stad::Kept(P.X,P.Y,.6)) return;
        const double L=Level(P.X,P.Y); High=FMath::Max(High,L); Low=FMath::Min(Low,L);
    }
    if(High-Low>.12) return;
    const FVector2D C=At+In*(.1+Deep_*.5);
    for(const Opening& O:Openings(InTown)) if(O.r>=6. && FMath::Square(O.x-C.X)+FMath::Square(O.y-C.Y)<FMath::Square(O.r+Deep_*.6)) return;
    const double Z=Ground+High+.03;
    const auto Slab=[&](int Tint,double U,double V,double Du,double Dv,double Up,double Thick) { const FVector2D P=At+In*U+Side*V; Put(Box,Tint,{P.X,P.Y,Z+Up-Thick*.5},{Du,Dv,Thick},FRotator(0.,H,0.)); };
    const auto Bloom=[&](double U,double V,double Size,int k) { const FVector2D P=At+In*U+Side*V; if(auto* Bed_=Stock(k%2?TEXT("nature/flowers_patch_a"):TEXT("nature/flowers_patch_b")).Group) Bed_->AddInstance(FTransform(FRotator(0.,k*71.+Seed*13.,0.),FVector(P.X,P.Y,Z)*100.,FVector(Size))); };
    Mark(C.X,C.Y,Deep_*.5,Broad,H,3);
    Slab(stad::Mown,.1+Deep_*.5,0.,Deep_,Broad*2.,.02,.16);
    const int Kind=Seed*7/3%5; const double E=Seed%2?1.:-1.;
    if(Kind!=1) Slab(stad::Squares+Seed%3,1.35,E*.6,2.3,Broad*1.3,.05,.12);                           // the terrace
    if(Kind==1 || Kind==3) for(int k=0;k<3;k++) {                                                    // the vegetables
        const double U=Deep_-.9-k*1.15;
        Slab(0x5a3f2a,U,-E*Broad*.45,.72,Broad*.95,.10,.2);
        for(int j=0;j<3;j++) Bloom(U,-E*Broad*.45+(j-1)*Broad*.3,.5,k*3+j);
    }
    if(Kind==0 || Kind==2) for(int k=0;k<4;k++) Bloom(1.6+k*(Deep_-1.8)/3.,-E*(Broad-.35),.75,k);      // a border
    if(Kind==2) Slab(Seed%4<2?0xe8574a:0x3f8fd0,Deep_-1.7,E*.8,1.7,2.1,.045,.05);                      // a cloth on the grass
    if(Kind==4) { for(int k=0;k<3;k++) Slab(0xb9b2a2,2.9+k*.85,E*.6,.55,.7,.045,.08); Bloom(Deep_-.6,-E*Broad*.5,.9,1); }      // stepping stones
}

// A little garden between the pavement and the door: a path, a hedge with an opening, flowers.
void FIslandBuilder::FrontGarden(double X,double Y,double Yaw,double Wide,int Street_,int Seed)
{
    using namespace wijkplan;
    const Plan& Map=island::wijk::Of(InTown);
    if(Street_<0) return;
    const FVector2D Out=Dir(Yaw),Side(-Out.Y,Out.X);
    // How far is the pavement?
    double Far=0.;
    while(Far<9. && Clear(Map,X+Out.X*Far,Y+Out.Y*Far,12.)>.25) Far+=.25;
    if(Far<2.2 || Far>8.8) return;
    FRandomStream Dice(Seed*13+5);
    const double H=Deg(Yaw);
    const auto Soil=[&](const FVector2D& P) { return Ground+Level(P.X,P.Y); };
    { const FVector2D C=FVector2D(X,Y)+Out*(Far*.5); Put(Box,0x93918a,{C.X,C.Y,Soil(C)+.02},{Far+.3,1.5,.14},FRotator(FMath::RadiansToDegrees(FMath::Atan2(Soil(FVector2D(X,Y)+Out*Far)-Soil({X,Y}),Far)),H,0.)); }
    // The hedge or the fence stands on the edge of the pavement.
    const bool bFence=Seed%3==0;
    for(double E:{-1.,1.}) {
        const double Long=Wide*.5-1.15; if(Long<1.2) continue;
        const FVector2D C=FVector2D(X,Y)+Out*(Far-.35)+Side*(E*(1.15+Long*.5));
        const double Z=Soil(C);
        Bar(C.X,C.Y,.25,Long*.5,Yaw,Z+(bFence?.95:.9));
        const int Made=LastWall();
        if(bFence) Weak(Brittle::Fence,[&]{
            for(double S=-Long*.5+.08;S<Long*.5;S+=.36) { const FVector2D P=C+Side*S; Put(Box,White,{P.X,P.Y,Soil(P)+.45},{.05,.13,.9},FRotator(0.,H,0.)); }
            for(double T:{.28,.68}) Put(Box,White,{C.X-Out.X*.05,C.Y-Out.Y*.05,Z+T},{.04,Long,.08},FRotator(0.,H,0.));
        },Made);
        else {
            for(double S=-Long*.5+.55;S<Long*.5;S+=1.05) {
                const FVector2D P=C+Side*S;
                for(const TCHAR* Half:{TEXT("_wood"),TEXT("_foliage")}) if(auto* Group=Stock(FString(TEXT("nature/bush_"))+(int(S*7.+Seed)%2?TEXT("a"):TEXT("b"))+Half).Group) Group->AddInstance(FTransform(FRotator(0.,S*77.+Seed*31.,0.),FVector(P.X,P.Y,Soil(P)-.1)*100.,FVector(.5,.5,.46)));
            }
        }
    }
    for(int k=0;k<3;k++) {
        const FVector2D P=FVector2D(X,Y)+Out*Dice.FRandRange(.8f,float(FMath::Max(1.,Far-1.)))+Side*((k%2?1.:-1.)*Dice.FRandRange(1.4f,float(FMath::Max(1.5,Wide*.5-.6))));
        if(auto* Bed_=Stock(k%2?TEXT("nature/flowers_patch_a"):TEXT("nature/flowers_patch_b")).Group) Bed_->AddInstance(FTransform(FRotator(0.,k*71.,0.),FVector(P.X,P.Y,Soil(P))*100.,FVector(Dice.FRandRange(.8,1.2))));
    }
}

// What there is only one of.
void FIslandBuilder::Monument(const char* Name,const FVector2D& Front,const FVector2D& Mid,double Yaw,double Z)
{
    using namespace wijkplan;
    const FString Id=UTF8_TO_TCHAR(Name);
    const double H=Deg(Yaw);
    const FTurned F{FVector(Mid,Z),Yaw};
    // A house with a plain roof, for the helicopter: `Deep` along the way it looks.
    const auto Ward=[&](int C,double Deep,double Wide,double Tall) {
        Put(Box,C,F(0.,0.,Tall*.5-1.),{Deep,Wide,Tall+2.},F.Turn()); Bar(Mid.X,Mid.Y,Deep*.5,Wide*.5,Yaw,Z+Tall+.65);
        Put(Box,0xf0ede4,F(0.,0.,Tall+.3),{Deep+1.,Wide+1.,.7},F.Turn());
    };
    // Those with a face of their own (Tools/gevel). On the roof of the hospital the helicopter lands.
    if(Id==TEXT("politie") && Gevel("gevel/Politie",Front,Yaw,Z)) return;
    if(Id==TEXT("ziekenhuis") && Gevel("gevel/Ziekenhuis",Front,Yaw,Z)) {
        if(const FVector4* Own=Pawn->Gevel.Roofs.Find(TEXT("Ziekenhuis"))) {
            Pawn->Game.heliport={Own->X,Own->Y,Own->Z,0.}; auto* Pad=Piece(nullptr,TEXT("SM_Helipad")); Pad->SetRelativeLocation(Point(Own->X,Own->Y,Own->Z+.02));
            for(double U:{-1.,1.}) for(double V:{-1.,1.}) Put(Sphere,0x35ff7a,{Own->X+U*7.,Own->Y+V*7.,Own->Z+.25},FVector(.4),FRotator::ZeroRotator,false);
            UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_HOSPITAL %.0f %.0f %.0f"),Own->X,Own->Y,Own->Z);
        }
        return;
    }
    if(Id==TEXT("politie")) {
        Ward(0xe4dcc8,30.,44.,13.);
        for(int n=0;n<3;n++) { Put(Box,0x24364c,F(0.,0.,2.6+n*4.),{30.16,40.,1.9},F.Turn()); for(int k=-5;k<=5;k++) Put(Box,0xe4dcc8,F(0.,k*4.,2.6+n*4.),{30.3,.7,2.},F.Turn()); }
        for(int n=0;n<4;n++) Put(Box,0x1546b0,F(0.,0.,.5+n*4.),{30.3,44.3,.35},F.Turn());
        // The sign over the door, a blue lamp on both sides of it.
        Put(Box,0x1546b0,F(15.2,0.,9.2),{.3,16.,2.8},F.Turn()); Put(Box,0xf4f4f0,F(15.24,0.,7.6),{.3,16.,.3},F.Turn());
        Label(TEXT("POLITIE"),F(15.4,0.,9.2),1.9,H,0xffffff);
        for(double S:{-1.,1.}) { Put(Sphere,0x2f7dff,F(15.5,S*9.,10.2),FVector(.8),FRotator::ZeroRotator,false); Lantern(F(16.4,S*9.,9.6),FLinearColor(.3f,.55f,1.f),420.,.3); }
        Put(Box,0x14191e,F(15.12,0.,1.7),{.2,5.,3.4},F.Turn()); Put(Box,0x9fc6d8,F(15.2,0.,1.7),{.12,4.4,3.},F.Turn()); Put(Box,0x1546b0,F(16.6,0.,3.7),{3.4,6.4,.25},F.Turn()); Lantern(F(16.6,0.,3.2),FLinearColor(1.f,.86f,.62f),500.,.0);
    } else if(Id==TEXT("uitkijktoren")) Landmark(Mid.X,Mid.Y,!bWestern);
    else if(Id==TEXT("ziekenhuis")) {
        Ward(0xeef0ee,42.,50.,24.);
        for(int n=0;n<6;n++) { Put(Box,0x7fb4c8,F(0.,0.,2.4+n*3.9),{42.16,46.,2.},F.Turn()); for(int k=-6;k<=6;k++) Put(Box,0xeef0ee,F(0.,k*3.6,2.4+n*3.9),{42.3,.5,2.1},F.Turn()); }
        for(double S:{-1.,1.}) Put(Box,0x3fae9a,F(21.1,S*22.,12.),{.5,5.,25.},F.Turn());
        // A red cross and the word, over the door where the ambulance stops.
        Put(Box,0xf4f4f0,F(21.3,0.,17.),{.3,19.,4.8},F.Turn()); Put(Box,0xe02020,F(21.5,-6.6,17.),{.12,.95,3.2},F.Turn(),false); Put(Box,0xe02020,F(21.5,-6.6,17.),{.12,3.2,.95},F.Turn(),false);
        Label(TEXT("ZIEKENHUIS"),F(21.5,1.9,17.),1.75,H,0x117a46);
        Put(Box,0x14191e,F(21.12,0.,1.8),{.2,7.,3.6},F.Turn()); Put(Box,0xa8d4de,F(21.2,0.,1.8),{.12,6.4,3.2},F.Turn()); Put(Box,0xe02020,F(23.4,0.,4.),{4.6,10.,.35},F.Turn()); Lantern(F(23.,0.,3.4),FLinearColor(1.f,.9f,.75f),700.,.0);
        for(double S:{-1.,1.}) { Put(Cylinder,0xf4f4f0,F(25.2,S*4.6,2.),{.3,.3,4.},F.Turn()); const FVector P=F(25.2,S*4.6); Wall(P.X,P.Y,.3,.3,P.Z+4.); }
        // Where the helicopter lands: on the roof, with green lamps at the corners.
        auto& G=Pawn->Game; const double Roof=Z+24.66;
        G.heliport={Mid.X,Mid.Y,Roof,0.};
        auto* Pad=Piece(nullptr,TEXT("SM_Helipad")); Pad->SetRelativeLocation(Point(Mid.X,Mid.Y,Roof+.02));
        for(double U:{-1.,1.}) for(double V:{-1.,1.}) Put(Sphere,0x35ff7a,F(U*20.,V*24.,25.),FVector(.5),FRotator::ZeroRotator,false);
        UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_HOSPITAL %.0f %.0f %.0f"),Mid.X,Mid.Y,Roof);
    }
    else if(Id==TEXT("molen")) {
        const double Big=1.35;
        Put(Cylinder,0x9a968c,{Mid.X,Mid.Y,Z+.4},{15.,15.,2.4}); Bar(Mid.X,Mid.Y,5.2,5.2,Yaw,Z+1.6);
        Centre(TEXT("building/windmill_tower_a"),Mid.X,Mid.Y,Z+1.6,H,Big);
        // The sails turn in the wind (IslandTown.cpp).
        const FStock& Body=Stock(TEXT("building/windmill_tower_a"));
        const FVector Hub=FVector(Mid.X,Mid.Y,Z+1.6+12.9*Big)+FVector(Dir(Yaw),0.)*(4.6*Big);
        (void)Body;
        if(auto* Wings=Solo(nullptr,TEXT("building/windmill_tower_a_sails"),Hub,H,Big)) { Wings->SetCullDistance(160000.f); auto& New=Pawn->Town.Mills.AddDefaulted_GetRef(); New.Sails=Wings; New.Yaw=H-90.; }
    } else if(Id==TEXT("kerk")) Church(Mid,Yaw,Z);
    else Centre(Id,Mid.X,Mid.Y,Z,H);
}

// The church on the hill: a nave with a steep roof, and a tower with a spire that he sees from everywhere.
void FIslandBuilder::Church(const FVector2D& Mid,double Yaw,double Z)
{
    using namespace wijkplan;
    const FVector2D Out=Dir(Yaw),Side(-Out.Y,Out.X);
    const double H=Deg(Yaw);
    const auto At=[&](double U,double V,double Up) { const FVector2D P=Mid+Out*U+Side*V; return FVector(P.X,P.Y,Z+Up); };
    const auto Stone=[&](int C,double U,double V,double Up,double Du,double Dv,double Dz) { Put(Box,C,At(U,V,Up+Dz*.5),{Du,Dv,Dz},FRotator(0.,H,0.)); };
    const auto Hold=[&](double U,double V,double Hu,double Hv,double Top) { const FVector P=At(U,V,0.); Bar(P.X,P.Y,Hu,Hv,Yaw,Z+Top); };
    constexpr int Wall_=0x8a4b32,Trim=0xe6dcc6,Slate=0x39434f;
    if(const FVector Step=At(17.,0.,0.);Gevel("gevel/Kerk",FVector2D(Step),Yaw,Z)) {
        // The church of IslandGevel.inl: only what turns and rings is put on it here.
        for(int s=0;s<4;s++) {
            const FRotator Turn_(0.,H+s*90.,0.);
            auto& Dial=Pawn->Town.Dials.AddDefaulted_GetRef(); Dial.At=At(11.6+FMath::Cos(s*HALF_PI)*3.82,FMath::Sin(s*HALF_PI)*3.82,13.); Dial.Yaw=H+s*90.;
            for(int k=0;k<2;k++) {
                auto* Pin=Part<USceneComponent>(); Pin->SetRelativeLocation((Dial.At+Turn_.RotateVector({.12+k*.05,0.,0.}))*100.); Pin->SetRelativeRotation(Turn_); Dial.Hand[k]=Pin;
                if(auto* Hand=Solo(Pin,k?TEXT("gevel/WijzerMin"):TEXT("gevel/WijzerUur"),FVector::ZeroVector,0.,1.6)) Hand->SetCullDistance(60000.f);
            }
        }
        Belfry(At(11.6,0.,0.),Yaw); Pawn->Town.Porch=At(17.2,0.,0.); Tops.Add(FTop{At(11.6,0.,49.),1.6,false});
        return;
    }
    // The nave behind, the tower in front.
    Stone(Wall_,-4.,0.,-3.,24.,13.,12.); Hold(-4.,0.,12.,6.5,9.);
    for(double E:{-1.,1.}) Put(Box,Slate,At(-4.,E*3.5,12.2),{24.8,9.9,.4},FRotator(0.,H,E*47.));
    for(double U:{-16.02,8.02}) for(int k=0;k<7;k++) Stone(Wall_,U*.998,0.,9.+k,.3,12.4-k*1.8,1.02);
    for(double E:{-1.,1.}) for(int k=0;k<5;k++) {
        const double U=-13.6+k*4.8;
        Stone(0x9a968c,U-2.4,E*6.8,-3.,.9,.9,10.6);                                     // buttresses
        Stone(Pane,U,E*6.52,1.6,2.,.16,5.);                                             // tall windows
        Put(Cylinder,Pane,At(U,E*6.52,6.6),{2.,2.,.16},FRotator(0.,H,90.));
        Stone(Trim,U,E*6.54,1.35,2.5,.24,.25);
        Lantern(At(U,E*7.6,4.),FLinearColor(1.f,.72f,.36f),160.,.0);
    }
    Stone(Wall_,11.6,0.,-3.,7.4,7.4,29.); Hold(11.6,0.,3.7,3.7,26.);
    for(double Up:{8.,16.,25.6}) Stone(Trim,11.6,0.,Up,7.9,7.9,.45);
    for(int s=0;s<4;s++) {
        const FVector2D W(FMath::Cos(s*HALF_PI),FMath::Sin(s*HALF_PI));
        const FRotator Turn_(0.,H+s*90.,0.);
        const auto Face=[&](int C,double Off,double Up,const FVector& Size,bool bLit=true) { const FVector P=At(11.6+W.X*Off,W.Y*Off,Up); Put(Box,C,P,Size,Turn_,bLit); };
        Face(0x241a14,3.72,21.6,{.12,2.9,4.6});                                         // where the bells hang
        Face(0x9a968c,3.95,24.1,{.7,3.3,.3}); Face(0x9a968c,3.95,19.1,{.7,3.3,.3});
        const FVector P=At(11.6+W.X*3.82,W.Y*3.82,13.);
        Put(Cylinder,0xf4f4f0,P,{3.4,3.4,.18},FRotator(90.,H+s*90.,0.)); Put(Cylinder,0x20344b,P-FVector(W.X*Out.X-W.Y*Out.Y,0.,0.)*0.,{3.8,3.8,.1},FRotator(90.,H+s*90.,0.));
        auto& Dial=Pawn->Town.Dials.AddDefaulted_GetRef(); Dial.At=P; Dial.Yaw=H+s*90.;
        for(int k=0;k<2;k++) {
            auto* Pin=Part<USceneComponent>(); Pin->SetRelativeLocation((P+Turn_.RotateVector({.12+k*.03,0.,0.}))*100.); Pin->SetRelativeRotation(Turn_); Dial.Hand[k]=Pin;
            Moving(Pin,Box,Ink,{0.,0.,k?.62:.42},{.04,k?.14:.2,k?1.4:1.})->SetCullDistance(60000.f);
        }
    }
    Belfry(At(11.6,0.,0.),Yaw); Pawn->Town.Porch=At(17.2,0.,0.);
    // The spire, eight-sided to the eye, with a golden cock on top.
    Put(Cone,Slate,At(11.6,0.,26.+11.),{8.2,8.2,22.}); Hold(11.6,0.,1.6,1.6,40.);
    Put(Cylinder,0xf2c230,At(11.6,0.,48.6),{.12,.12,2.4}); Put(Sphere,0xf2c230,At(11.6,0.,48.2),FVector(.7)); Put(Box,0xf2c230,At(11.6,0.,49.9),{1.3,.08,.7},FRotator(0.,H+35.,0.));
    // The door, open and warm, with steps.
    Stone(0x5a3a20,15.34,0.,.1,.14,2.6,3.6); Put(Cylinder,0x5a3a20,At(15.34,0.,3.7),{2.6,2.6,.14},FRotator(90.,H,0.)); Stone(Trim,15.36,0.,-.05,.3,3.4,.2);
    Lantern(At(17.,0.,3.6),FLinearColor(1.f,.74f,.42f),500.,.3);
    for(int k=0;k<4;k++) Lantern(At(11.6+(k%2?5.:-3.),(k/2?5.:-5.),1.),FLinearColor(1.f,.80f,.52f),900.,.0);
    Tops.Add(FTop{At(11.6,0.,49.),1.6,false});
}

// Lamps, trees, parked cars, benches and terraces along the kerb of every street, and the flags of the Vlaggenlaan.
void FIslandBuilder::TownKerbs()
{
    using namespace wijkplan;
    const Plan& Map=island::wijk::Of(InTown);
    FRandomStream Dice(5519+InTown*1048);
    int Cars_=0;
    for(const Stretch& R:Stretches(InTown)) {
        const island::wijk::Street& S=Map.streets[size_t(R.street)];
        const bool bMain=S.way==Way::Boulevard,bWide=S.way==Way::Avenue,bFlags=!FCStringAnsi::Strcmp(S.name,bWestern?"Vissersweg":"Skylinelaan");
        if(S.lane) continue;                    // an alley has no trees and no lamp posts: what stands there belongs to the houses (Alley)
        for(int Side:{-1,1}) {
            const auto Spot=[&](double Run,double Edge) { return Beside(S,Run,Side*(S.half+Edge)); };
            // Free: nothing of the game stands here, and it is no crossing of a walk or a bridge.
            const auto Free=[&](const FPlace& P,double Round) {
                double Lift=0.;
                if(stad::Kept(P.At.X,P.At.Y,Round) || Canalside(Map,P.At.X,P.At.Y,20.)<4. || Over(P.At.X,P.At.Y,Lift)) return false;
                for(const island::wijk::Street& W:Map.streets) if(W.way==Way::Walk && P.At.X>W.x0-6. && P.At.X<W.x1+6. && P.At.Y>W.y0-6. && P.At.Y<W.y1+6.) for(size_t k=0;k<W.line.size();k+=2) if(FMath::Square(W.line[k].x-P.At.X)+FMath::Square(W.line[k].y-P.At.Y)<30.) return false;
                return true;
            };
            int Nth=0;
            for(double Run=R.from+15.;Run<R.to-12.;Run+=6.,Nth++) {
                const double Roll=Dice.FRand(),Roll2=Dice.FRand();
                const FPlace P=Spot(Run,bMain?1.3:1.15);
                const double In=Deg(P.Yaw)+(Side>0?-90.:90.);              // towards the street
                const double Z=P.Z+WalkTop;
                if(!Free(P,1.2)) continue;
                if(bMain) {
                    if(Nth%5==2) TallLamp(P.At,P.Yaw+(Side>0?-HALF_PI:HALF_PI),Z,!bWestern);
                    else if(!bWestern && (Nth%5==0 || Nth%5==4)) { bDry=false; Palm(P.At.X,P.At.Y,Dice.FRandRange(.9f,1.4f)); }
                    else if(Nth%5==0 || Nth%5==4) StreetTree(P.At.X,P.At.Y,Z,Dice.FRandRange(6.6,8.6),Dice);
                    else if(Roll<.25) Loose(TEXT("Bank"),Brittle::Bench,P.At.X,P.At.Y,Z,In+180.,.4,.6);
                    else if(Roll<.40) Loose(TEXT("Bloemkuip"),Brittle::Bollard,P.At.X,P.At.Y,Z,In,.8,1.);
                    else if(Roll<.52) Loose(TEXT("Mupi"),Brittle::Glass,P.At.X,P.At.Y,Z,In+90.,.3,2.4,-1,Dice.RandRange(0,5));
                    else if(Roll<.62) Loose(TEXT("Peperbus"),Brittle::Sign,P.At.X,P.At.Y,Z,In,.75,3.);
                    else if(Roll<.74) { Bar(P.At.X,P.At.Y,2.3,.7,P.Yaw,Z+2.8); Weak(Brittle::Glass,[&]{ Stad(TEXT("Bushok"),P.At.X,P.At.Y,Z,In); },LastWall()); }
                    else if(Roll<.86) Rack(P.At,P.Yaw,In+180.,Z);
                    if(Roll2<.30) { const FPlace Q=Spot(Run,S.walk-1.75); if(Free(Q,2.4)) Loose(*FString::Printf(TEXT("Terras%d"),1+Dice.RandRange(0,2)),Brittle::Parasol,Q.At.X,Q.At.Y,Q.Z+WalkTop,In); }
                    continue;
                }
                if(bFlags && Nth%2==0) {
                    // A street with flags: on every pole another colour (stad/Vlag0 to 3).
                    const FPlace Q=Spot(Run+1.5,.55);
                    Bar(Q.At.X,Q.At.Y,.2,.2,0.,Q.Z+4.);
                    Weak(Brittle::Flag,[&]{ Stad(*FString::Printf(TEXT("Vlag%d"),(Nth/2+(Side>0?2:0))%4),Q.At.X,Q.At.Y,Q.Z+WalkTop,In+90.,Nth%16,-1,1.,1.15); },LastWall());
                }
                if(Nth%4==0) {
                    const FPlace Q=Spot(Run-1.4,.55);
                    Wall(Q.At.X,Q.At.Y,.4,.4,Q.Z+4.);
                    Weak(Brittle::Lamp,[&]{ Stad(TEXT("Lantaarn"),Q.At.X,Q.At.Y,Q.Z+WalkTop,In); Lantern({Q.At.X,Q.At.Y,Q.Z+4.95},FLinearColor(1.f,.74f,.42f),420.,.3); Festoon(Q.At.X,Q.At.Y,Q.Z+WalkTop,In,5.); },LastWall());
                }
                if(Nth%3==1) { StreetTree(P.At.X,P.At.Y,Z,Dice.FRandRange(5.6,bWide?8.:7.2),Dice); continue; }
                // In a narrow street the cars stand on one side only: on the other the people walk (and he too).
                const double Park=S.walk>3.6?.52:Side<0?.74:0.;
                if(Roll<Park) {
                    const FPlace Q=Spot(Run,bWide?1.18:1.02);
                    ParkedCar(Q.At.X,Q.At.Y,Q.Z+WalkTop,Deg(P.Yaw)+(Side>0?0.:180.),Dice,Deg(FMath::Atan(P.Slope))*(Side>0?1.:-1.));
                    Cars_++;
                }
                const double Rest=.52+.48*(Roll-Park)/(1.-Park);
                if(Roll<Park) {}
                else if(Rest<.64) Rack(P.At,P.Yaw,In+180.,Z);
                else if(Rest<.74) Loose(TEXT("Bank"),Brittle::Bench,P.At.X,P.At.Y,Z,In+180.,.4,.6);
                else if(Rest<.82 && FMath::Abs(P.Slope)<.03) { Bar(P.At.X,P.At.Y,2.4,.7,P.Yaw,Z+1.); Weak(Brittle::Bollard,[&]{ Stad(TEXT("Perk"),P.At.X,P.At.Y,Z,In); },LastWall()); }
                else if(Rest<.88) Loose(Rest<.85?TEXT("Bak"):TEXT("Brievenbus"),Brittle::Bollard,P.At.X,P.At.Y,Z,In+180.,.35,1.);
            }
            // Near the crossing: a clock, a bin, a tub of flowers.
            for(double E:{0.,1.}) {
                if(R.to-R.from<30.) continue;
                const FPlace P=Spot(E>0.?R.to-8.4:R.from+8.4,.8);
                const double Roll=Dice.FRand(),In=Deg(P.Yaw)+(Side>0?-90.:90.);
                if(!Free(P,.8)) continue;
                if(Roll<.22) Loose(TEXT("Bak"),Brittle::Bollard,P.At.X,P.At.Y,P.Z+WalkTop,In,.35,.9);
                else if(Roll<.50) Loose(TEXT("Bloemkuip"),Brittle::Bollard,P.At.X,P.At.Y,P.Z+WalkTop,In,.7,1.);
                else if(Roll<.56) Loose(TEXT("Klok"),Brittle::Lamp,P.At.X,P.At.Y,P.Z+WalkTop,In+90.,.3,3.);
            }
        }
    }
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_WIJK %d parked cars"),Cars_);
}

void FIslandBuilder::Rack(const FVector2D& At,double Yaw,double Heading,double Z)
{
    Bar(At.X,At.Y,1.5,.6,Yaw,Z+1.);
    Weak(Brittle::Fence,[&]{ Stad(TEXT("Rek"),At.X,At.Y,Z,Heading); },LastWall());
}

// A tall lamp of the boulevard with its banner. `In`: towards the street, in radians.
void FIslandBuilder::TallLamp(const FVector2D& P,double In,double Z,bool East)
{
    const FVector2D To(FMath::Cos(In),FMath::Sin(In));
    const double H=FMath::RadiansToDegrees(In);
    // Under the viaduct of the train there is no room for its head.
    for(double Off:{0.,2.,4.}) if(double Along=0.,Side=0.,Rails=0.;island::RailNear(P.X+To.X*Off,P.Y+To.Y*Off,4.2,Along,Side,Rails) && Rails>Z+2. && Rails-2.8<Z+8.9) return;
    Wall(P.X,P.Y,.4,.4,Z+5.);
    Weak(Brittle::Lamp,[&]{
        const auto At=[&](double Off,double Up) { return FVector(P.X+To.X*Off,P.Y+To.Y*Off,Z+Up); };
        Put(Cylinder,0x333739,At(0.,4.1),{.16,.16,8.42});
        Festoon(P.X,P.Y,Z,H,8.);
        Beam(At(0.,8.28),At(3.1,8.63),.14,0x373c40);
        Put(Box,Ink,At(3.34,8.57),{1.61,.47,.14},FRotator(0.,H,0.));
        Put(Box,White,At(3.34,8.48),{1.42,.43,.053},FRotator(0.,H,0.),false);
        Lantern(At(3.34,8.34),East?FLinearColor(.92f,.94f,1.f):FLinearColor(1.f,.74f,.42f),640.,.42);
        Put(Box,East?0x17a3b8:0xf2711c,At(-.68,6.05),{1.24,.08,2.65},FRotator(0.,H,0.));
        Put(Box,White,At(-.68,4.96),{1.24,.091,.16},FRotator(0.,H,0.));
        // A picture on it, the same on both sides: a sun, a fish, a balloon or a flower.
        const auto Dot=[&](double Off,double Up,int Tint,double Wide,double High,double Thick) { Put(Cylinder,Tint,At(Off-.68,Up+6.12),{High,Wide,Thick},FRotator(90.,H+90.,0.)); };
        const int Fair=East?0xffc52e:White;
        switch((FMath::RoundToInt(P.X/7.)+FMath::RoundToInt(P.Y/5.))&3) {
        case 0:
            for(int k=0;k<4;k++) Put(Box,0xffc52e,At(-.68,6.2),{1.14,.088,.11},FRotator(45.*k,H,0.));
            Dot(0.,.08,White,.8,.8,.094); Dot(0.,.08,0xffc52e,.66,.66,.1);
            break;
        case 1:
            Dot(.09,.08,Fair,.88,.54,.09); Dot(-.43,.08,Fair,.24,.56,.09); Dot(.34,.17,Ink,.1,.1,.1);
            break;
        case 2:
            Dot(0.,.36,East?0xe8362f:0x2f7fd0,.92,1.04,.09); Dot(0.,.36,White,.34,1.04,.096);
            Put(Box,0xffc52e,At(-.68,5.82),{.3,.09,.22},FRotator(0.,H,0.));
            break;
        default:
            for(int k=0;k<5;k++) Dot(.31*FMath::Cos(k*TWO_PI/5.+.31),.08+.31*FMath::Sin(k*TWO_PI/5.+.31),White,.38,.38,.09);
            Dot(0.,.08,0xffc52e,.36,.36,.1);
        }
    },LastWall());
}

// The traffic lights of the boulevard: a pole behind the crossing with an arm over the lanes.
void FIslandBuilder::TownSignals()
{
    using namespace wijkplan;
    const Plan& Map=island::wijk::Of(InTown);
    for(const Arm& A:Map.arms) {
        const Node& N=Map.nodes[size_t(A.node)];
        const island::wijk::Street& S=Map.streets[size_t(A.street)];
        if(!N.lamps || S.way!=Way::Boulevard) continue;
        const double Run=A.s+A.dir*(A.trim-.8);
        if(Run<0. || Run>S.Length()) continue;
        // On the right of whoever drives away here: there arrive those who come from the other side.
        const FPlace P=Beside(S,Run,A.dir*(S.half+.7));
        const FPlace L=Beside(S,Run,A.dir*4.2);
        const double Away=P.Yaw+(A.dir>0?0.:PI);
        const FVector2D To=Dir(Away);
        const double Z=P.Z;
        auto& Junction=Pawn->Intersections.AddDefaulted_GetRef();
        Junction.X=N.x; Junction.Y=N.y;
        Wall(P.At.X,P.At.Y,.36,.36,Z+4.);
        Junction.Weak=Weak(Brittle::Signal,[&]{
            Put(Cylinder,Ink,{P.At.X,P.At.Y,Z+3.21},{.15,.15,6.45});
            const FPlace M=Beside(S,Run,A.dir*1.4);
            Beam({P.At.X,P.At.Y,Z+6.42},{M.At.X,M.At.Y,Z+6.42},.124,Ink);
            Put(Box,Black,{L.At.X,L.At.Y,Z+5.48},{.51,.72,1.98},FRotator(0.,Deg(Away),0.));
            for(int Lamp=0;Lamp<3;Lamp++) Put(Cylinder,0x1c2528,{L.At.X-To.X*.27,L.At.Y-To.Y*.27,Z+6.02-Lamp*.54},{.42,.42,.105},FRotator(90.,Deg(Away),0.));
        },LastWall());
        constexpr int Bulbs[]={0xf33114,0xffac20,0x14e68a};
        for(int Lamp=0;Lamp<3;Lamp++) Junction.Lamp[Lamp]=Moving(nullptr,Cylinder,Bulbs[Lamp],{L.At.X-To.X*.34,L.At.Y-To.Y*.34,Z+6.02-Lamp*.54},{.39,.39,.066},FRotator(90.,Deg(Away),0.),false);
    }
}

// Along the water: a railing, lamps, trees, boats at the quay, and the stone bridges.
void FIslandBuilder::TownWater()
{
    using namespace wijkplan;
    const Plan& Map=island::wijk::Of(InTown);
    FRandomStream Dice(771);
    for(const Canal& C:Map.canals) {
        if(!bWestern) { Harbour(C); continue; }
        double Turn_=0.;
        for(size_t k=0;k+1<C.line.size();k++) Turn_+=C.line[k].x*C.line[k+1].y-C.line[k+1].x*C.line[k].y;
        const double Whole=C.run.back(),Inner=Turn_>0.?1.:-1.;
        const auto On=[&](double Run) { Run=C.closed?FMath::Fmod(Run+Whole,Whole):FMath::Clamp(Run,0.,Whole); size_t k=1; while(k+1<C.run.size() && C.run[k]<Run) k++; const double T=(Run-C.run[k-1])/FMath::Max(1.e-6,C.run[k]-C.run[k-1]); return FVector2D(FMath::Lerp(C.line[k-1].x,C.line[k].x,T),FMath::Lerp(C.line[k-1].y,C.line[k].y,T)); };
        for(double Side:{-1.,1.}) {
            std::vector<Waypoint> Rail_;
            const auto Close=[&] { if(Rail_.size()>1) WallAlong(Pawn->Game.walls,Rail_,.14,1.0,.4); Rail_.clear(); };
            FVector Last=FVector::ZeroVector;
            const int Pieces=int(Whole/2.9);
            for(int k=0;k<=Pieces;k++) {
                const double Run=Whole*k/Pieces;
                const FVector2D Q=On(Run),T=(On(Run+1.)-On(Run-1.)).GetSafeNormal(),O(-T.Y*Side,T.X*Side),P=Q+O*(C.half+.28);
                // No railing where a street crosses, and none where it runs out into the sea.
                const bool bStreet=Clear(Map,P.X,P.Y,3.,false)<.15 || Ground+Level(P.X+O.X*1.5,P.Y+O.Y*1.5)<.6 || Surface(P.X-O.X*2.,P.Y-O.Y*2.)>0.;
                // Every so often an opening, with steps down to the water.
                const bool bGap=C.closed && !bStreet && (k%46==(Side*Inner>0.?9:31) || k%46==(Side*Inner>0.?10:32));
                const double Z=Ground+Level(P.X,P.Y)+PathTop+.02;
                if(bStreet || bGap || QuayGate(P.X,P.Y)) { Close(); Last=FVector::ZeroVector; continue; }
                Rail_.push_back({P.X,P.Y,Z});
                const FVector Now(P.X,P.Y,Z);
                Put(Cylinder,0x24352f,Now+FVector(0.,0.,.5),{.07,.07,1.}); Put(Sphere,0x24352f,Now+FVector(0.,0.,1.03),FVector(.13));
                if(!Last.IsZero()) for(double Up:{.52,.94}) Beam(Last+FVector(0.,0.,Up),Now+FVector(0.,0.,Up),.05,0x24352f);
                Last=Now;
                if(k%7==3) {
                    const FVector2D V=Q+O*(C.half+1.7);
                    if(k%14==3) { Wall(V.X,V.Y,.4,.4,Z+4.); Weak(Brittle::Lamp,[&]{ Stad(TEXT("Lantaarn"),V.X,V.Y,Z,Deg(FMath::Atan2(-O.Y,-O.X))); Lantern({V.X,V.Y,Z+4.8},FLinearColor(1.f,.74f,.42f),420.,.3); },LastWall()); }
                    else StreetTree(V.X,V.Y,Z,Dice.FRandRange(6.,8.),Dice);
                }
            }
            Close();
        }
        // Boats at the quay.
        static const TCHAR* Moored[]={TEXT("ship/ship_narrowboat_1850_a"),TEXT("prop/prop_life_rowboat"),TEXT("ship/ship_launch_1880_a"),TEXT("prop/prop_life_punt")};
        const int Berths=C.closed?18:int(Whole/34.);
        for(int k=0;k<Berths;k++) {
            const double Run=Whole*(k+.4)/Berths,Side=k%2?1.:-1.;
            const FVector2D Q=On(Run),T=(On(Run+4.)-On(Run-4.)).GetSafeNormal(),O(-T.Y*Side,T.X*Side);
            const TCHAR* Id=Moored[(k*5+k/4)%4];
            const FVector2D Size=Footprint(Id);
            if(Size.X<.1) continue;
            const double Beam_=FMath::Min(Size.X,Size.Y),Long_=FMath::Max(Size.X,Size.Y);
            const FVector2D P=Q+O*(C.half-.5-Beam_*.5);
            bool bBridge=false;
            for(const island::wijk::Bridge& B:Map.bridges) bBridge|=FVector2D::Distance(P,{B.x,B.y})<Long_*.5+B.half+3.;
            for(double E:{-.5,0.,.5}) bBridge|=QuayTaken(P.X+T.X*Long_*E,P.Y+T.Y*Long_*E,Beam_*.5+1.);      // the barges (IslandKade)
            if(bBridge || Terrain(P.X,P.Y)>-1.2 || Ground+Level(P.X+O.X*(Beam_*.5+2.),P.Y+O.Y*(Beam_*.5+2.))<.6) continue;
            Centre(Id,P.X,P.Y,-.25,Deg(FMath::Atan2(T.Y,T.X))+(Size.Y>Size.X?0.:90.),1.,false);
            Bar(P.X,P.Y,Long_*.5,Beam_*.5,FMath::Atan2(T.Y,T.X),1.,-1.);
        }
    }
    for(const island::wijk::Bridge& B:Map.bridges) { if(bWestern) StoneBridge(B.x,B.y,B.yaw,B.half,B.reach,B.street,B.s); else HarbourBridge(B.half,B.reach,B.street,B.s); }
}

// One arch of brick from quay to quay, and a parapet on both sides.
void FIslandBuilder::StoneBridge(double X,double Y,double Yaw,double Half,double Reach,int Street_,double Run)
{
    using namespace wijkplan;
    const island::wijk::Street& S=island::wijk::Of(InTown).streets[size_t(Street_)];
    (void)X; (void)Y; (void)Yaw;
    constexpr int Pieces=14;
    // The vault: slabs across, following a flat arch; it stands on the quays at both ends.
    for(int k=0;k<Pieces;k++) {
        const double U0=-Reach+2.*Reach*k/Pieces,U1=-Reach+2.*Reach*(k+1)/Pieces;
        const auto Under=[&](double U) { const double T=U/Reach; return 2.42-1.7*T*T; };     // above the water
        const FPlace A=Beside(S,Run+U0,0.),C=Beside(S,Run+U1,0.);
        const FVector P(A.At.X,A.At.Y,Under(U0)+.17),Q(C.At.X,C.At.Y,Under(U1)+.17);
        Beam(P,Q,2.*Half-.06,0x855844,.34);
        // The walls beside the vault, up to the street.
        for(double E:{-1.,1.}) {
            const FPlace M=Beside(S,Run+(U0+U1)*.5,E*(Half-.17));
            const double Low=FMath::Min(Under(U0),Under(U1)),High=M.Z+WalkTop+.02;
            Put(Box,0x855844,{M.At.X,M.At.Y,(Low+High)*.5},{2.*Reach/Pieces+.05,.36,High-Low},FRotator(0.,Deg(M.Yaw),0.));
            Put(Box,0x9a968c,{M.At.X,M.At.Y,High+.42},{2.*Reach/Pieces+.05,.30,.84},FRotator(Deg(FMath::Atan(M.Slope)),Deg(M.Yaw),0.));
            Put(Box,0xa7a297,{M.At.X,M.At.Y,High+.89},{2.*Reach/Pieces+.07,.46,.14},FRotator(Deg(FMath::Atan(M.Slope)),Deg(M.Yaw),0.));
        }
    }
    for(double E:{-1.,1.}) {
        std::vector<Waypoint> Line;
        for(int k=0;k<=8;k++) { const FPlace P=Beside(S,Run-Reach+2.*Reach*k/8.,E*(Half-.17)); Line.push_back({P.At.X,P.At.Y,P.Z+WalkTop}); }
        WallAlong(Pawn->Game.walls,Line,.2,.95,1.2);
        for(double End:{-1.,1.}) {
            const FPlace P=Beside(S,Run+End*(Reach+.3),E*(Half-.17));
            Put(Box,0xa7a297,{P.At.X,P.At.Y,P.Z+.75},{.62,.62,1.6},FRotator(0.,Deg(P.Yaw),0.)); Put(Sphere,0xa7a297,{P.At.X,P.At.Y,P.Z+1.75},FVector(.5));
            Wall(P.At.X,P.At.Y,.5,.5,P.Z+1.7);
            Lantern({P.At.X,P.At.Y,P.Z+2.1},FLinearColor(1.f,.76f,.45f),260.,.34);
        }
    }
}

// Between the houses: parks, playgrounds, a pitch, gardens and trees, each in an open place of the plan.
void FIslandBuilder::TownGreen()
{
    using namespace wijkplan;
    const Plan& Map=island::wijk::Of(InTown);
    FRandomStream Dice(4242);
    int Nth=0,Fun=0;
    for(const Opening& O:Openings(InTown)) {
        if(HofAt(O.x,O.y,0.)) continue;                      // a play garden of Tools/gevel/hof.py lies here (IslandHof.cpp)
        double Low=1.e9,High=-1.e9;
        for(int k=0;k<8;k++) for(double R:{.5,.95}) { const double L=Level(O.x+FMath::Cos(k*PI/4.)*O.r*R,O.y+FMath::Sin(k*PI/4.)*O.r*R); Low=FMath::Min(Low,L); High=FMath::Max(High,L); }
        const bool bFlat=High-Low<.35,bInner=InRing(O.x,O.y);
        const double Z=Ground+High+.05;
        Nth++;
        if(O.r>=13. && bFlat && bInner && Nth%2==0) {
            const double R=FMath::Min(O.r-1.,14.),Top=Z+.05;
            const auto Bench=[&](double A) { const FVector2D P=FVector2D(O.x,O.y)+Dir(A)*(R-1.3); if(!stad::Kept(P.X,P.Y,1.2)) Loose(TEXT("Bank"),Brittle::Bench,P.X,P.Y,Top,Deg(A)+180.,.4,.6); };
            const auto Rug=[&](int Tint,double U,double V,double Size) { Put(Cylinder,Tint,{O.x+U,O.y+V,Top+.012},{Size,Size,.03}); };
            Put(Cylinder,0xd8d2c4,{O.x,O.y,Z-.02},{2.*R,2.*R,.12}); PlayRounds.Add(FVector(O.x,O.y,R));
            const int Kind=Fun++%7;
            Put(Cylinder,Kind==1 || Kind==4?stad::Squares+(Kind==1?1:2):stad::Mown,{O.x,O.y,Z-.01},{2.*R-.5,2.*R-.5,.12});
            switch(Kind) {
            case 0: Rug(0x3f9fc8,0.,0.,9.4); Trampoline({O.x,O.y},Top,90.*Dice.RandRange(0,3)); for(double E:{-1.,1.}) { Rug(0xffc52e,E*(R-4.),E*2.,3.6); SpringDuck({O.x+E*(R-4.),O.y+E*2.},Top,Dice.FRandRange(0.f,360.f)); } break;
            case 1: Stad(TEXT("Fontein"),O.x,O.y,Top,0.); Fountain({O.x,O.y,Top+.06},0.); break;
            case 2: Rug(0x5fbf6a,-4.4,0.,8.6); Rug(0xff8a5a,4.4,0.,7.); Slide({O.x-4.4,O.y-1.8},Top,90.); Swings({O.x+4.4,O.y},Top,90.); break;
            case 3: Pitch(O.x,O.y,R*.78,R*.56,Top); break;
            case 4: for(double E:{-1.,1.}) for(double T:{-1.,1.}) Loose(*FString::Printf(TEXT("Terras%d"),1+Dice.RandRange(0,2)),Brittle::Parasol,O.x+E*R*.42,O.y+T*R*.42,Top,90.*Dice.RandRange(0,3)); Loose(TEXT("Kiosk"),Brittle::Stall,O.x,O.y,Top,90.*Dice.RandRange(0,3),1.5,3.2); break;
            case 5: Centre(TEXT("building/park_1890_bandstand_a"),O.x,O.y,Top,0.); Lantern({O.x,O.y,Top+4.},FLinearColor(1.f,.78f,.5f),700.,.3); break;
            default: for(double E:{-1.,0.,1.}) { const FVector2D P(O.x+E*5.6,O.y+(E==0.?-4.5:3.)); Wall(P.X,P.Y,4.8,1.4,Top+1.); Weak(Brittle::Bollard,[&]{ Stad(TEXT("Perk"),P.X,P.Y,Top,90.); },LastWall()); } break;
            }
            for(double A:{.6,2.2,3.9,5.4}) Bench(A);
            for(int k=0;k<4;k++) { const FVector2D P=FVector2D(O.x,O.y)+Dir(k*HALF_PI+.0)*(R-1.7); if(!stad::Kept(P.X,P.Y,1.2)) StreetTree(P.X,P.Y,Top-.02,Dice.FRandRange(6.4,9.),Dice); }
            { const FVector2D P=FVector2D(O.x,O.y)+Dir(.78)*(R-1.5); Wall(P.X,P.Y,.4,.4,Top+4.); Weak(Brittle::Lamp,[&]{ Stad(TEXT("Lantaarn"),P.X,P.Y,Top,45.); Lantern({P.X,P.Y,Top+4.8},FLinearColor(1.f,.76f,.45f),520.,.3); },LastWall()); }
            Mark(O.x,O.y,R,R*.7,0.,3); Mark(O.x,O.y,R,R*.7,60.,3); Mark(O.x,O.y,R,R*.7,120.,3);
            continue;
        }
        // Trees and bushes; in the parks close together, behind the houses in ones and twos.
        const int Many=O.park?int(O.r*.45):O.r>10.?3:O.r>6.?2:Nth%2;
        for(int k=0;k<Many;k++) {
            const double A=k*2.4+Dice.FRandRange(0.f,1.f),R=O.r*(Many==1?0.:Dice.FRandRange(.25f,.72f));
            const FVector2D P=FVector2D(O.x,O.y)+Dir(A)*R;
            if(stad::Kept(P.X,P.Y,2.)) continue;
            if(k%4==3) { for(const TCHAR* Half:{TEXT("_wood"),TEXT("_foliage")}) if(auto* Group=Stock(FString(TEXT("nature/bush_a"))+Half).Group) Group->AddInstance(FTransform(FRotator(0.,A*57.,0.),FVector(P.X,P.Y,Ground+Level(P.X,P.Y)-.1)*100.,FVector(Dice.FRandRange(.5,.8)))); }
            else StreetTree(P.X,P.Y,Ground+Level(P.X,P.Y)-.02,Dice.FRandRange(O.park?8.:6.,O.park?13.:9.),Dice,false);
        }
    }
}

// Among the houses, not at the edge of the town. (It used to look for a street called "singel" to be inside of; the grown cities have none, so that nothing was ever inside.)
bool FIslandBuilder::InRing(double X,double Y) { return island::wijk::Amid(X,Y)>.7; }

// The market square: stalls in rows round a fountain, terraces before the houses, strings of light, a clock.
void FIslandBuilder::TownMarket(const island::wijk::Patch& F)
{
    using namespace wijkplan;
    const double Top=Ground+F.z+SquareTop+.01;
    FRandomStream Dice(6060);
    const FVector2D Mid(F.x,F.y);
    const auto Fits=[&](const FVector2D& P,double R) { for(int k=0;k<8;k++) if(!island::wijk::Inside(F.edge,P.X+R*FMath::Cos(k*PI/4.),P.Y+R*FMath::Sin(k*PI/4.))) return false; return !stad::Kept(P.X,P.Y,R) && !Driven(P.X,P.Y); };
    MarketFountain(Mid,Top);
    for(int k=0;k<8;k++) { const FVector2D P=Mid+Dir(k*PI/4.+PI/8.)*12.6; if(k%2) Loose(TEXT("Bank"),Brittle::Bench,P.X,P.Y,Top,Deg(k*PI/4.+PI/8.)+180.,.4,.6); else StreetTree(P.X,P.Y,Top,Dice.FRandRange(6.5,8.),Dice); }
    // Trees and terraces along its edge, wherever that runs; and where it reaches furthest a board for giants.
    double Best=0.,Wide_=0.;
    for(int k=0;k<36;k++) if(const double A=k*PI/18.,R=Reach(F,A);R>Wide_) { Wide_=R; Best=A; }
    if(const FVector2D P=Mid+Dir(Best)*(Wide_-9.4);Wide_>40. && Fits(P,7.)) GiantChess(P,Top);
    for(int k=0;k<30;k++) {
        const double A=k*PI/15.,R=Reach(F,A); if(FMath::Abs(FMath::FindDeltaAngleRadians(A,Best))<.42) continue;
        const FVector2D P=Mid+Dir(A)*(R-(k%2?4.6:2.6));
        if(k%2) { if(R>33. && Fits(P,2.6)) Loose(*FString::Printf(TEXT("Terras%d"),1+Dice.RandRange(0,2)),Brittle::Parasol,P.X,P.Y,Top,Deg(A)+180.); }
        else if(k%4==0 && Fits(P,1.3)) StreetTree(P.X,P.Y,Top,Dice.FRandRange(6.8,8.6),Dice);
    }
    // Two half rings of stalls, open towards the boulevard and the town hall.
    TArray<FVector> Stalls;
    for(double E:{-1.,1.}) for(int k=0;k<5;k++) {
        const double A=(E>0.?0.:PI)+(k-2)*.30;
        for(double R:{21.,28.5}) {
            const FVector2D P=Mid+Dir(A+Best+HALF_PI)*R;
            if(!Fits(P,1.9)) continue;
            Loose(*FString::Printf(TEXT("Kraam%d"),(k+int(R))%4+1),Brittle::Stall,P.X,P.Y,Top,Deg(A+Best+HALF_PI)+(R<25.?0.:180.),1.,2.4);
            Stalls.Add({P.X,P.Y,A+Best+HALF_PI+(R<25.?0.:PI)});
        }
    }
    Hours(Mid,Top,Stalls);
    // Lamps with strings of bulbs between them, all round.
    TArray<FVector> Posts;
    for(int k=0;k<10;k++) { const double A=k*PI/5.; const FVector2D P=Mid+Dir(A)*FMath::Min(34.,Reach(F,A)-1.6); Posts.Add({P.X,P.Y,Top}); }
    for(int k=0;k<Posts.Num();k++) {
        const FVector A=Posts[k],B=Posts[(k+1)%Posts.Num()];
        Wall(A.X,A.Y,.3,.3,A.Z+4.); Weak(Brittle::Lamp,[&]{ Put(Cylinder,0x1f4a3c,A+FVector(0.,0.,3.1),{.14,.14,6.2}); Put(Sphere,0xffe6b0,A+FVector(0.,0.,6.3),FVector(.34),FRotator::ZeroRotator,false); Lantern(A+FVector(0.,0.,6.),FLinearColor(1.f,.78f,.5f),420.,.3); },LastWall());
        Garland(A+FVector(0.,0.,6.1),B+FVector(0.,0.,6.1),1.4,true);
    }
    { const FVector2D P=Mid+Dir(Best+2.6)*17.4; if(Fits(P,.6)) Loose(TEXT("Klok"),Brittle::Lamp,P.X,P.Y,Top,Deg(Best+2.6)+90.,.3,3.); }
    for(double E:{-1.,1.}) if(const FVector2D P=Mid+Dir(Best+2.6+E*.5)*17.4;Fits(P,.9)) Loose(TEXT("Bloemkuip"),Brittle::Bollard,P.X,P.Y,Top,0.,.8,1.);
}

// The heart of the market: three bowls above each other in a round basin, and a golden sun on top. The water jumps up when he comes near.
// One spout of a big fountain: water you can look through. It sleeps until IslandTown.cpp lets it rise.
UStaticMeshComponent* FIslandBuilder::Straal(const FVector& Foot,float Cull)
{
    static UMaterialInterface* Water=nullptr;
    if(!Water && FPackageName::DoesPackageExist(TEXT("/Game/Island/Stad/M_WijkStraal"))) {
        Water=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Island/Stad/M_WijkStraal.M_WijkStraal"));
        if(Water) Water->AddToRoot();
    }
    auto* Jet=Moving(nullptr,Water?Cylinder:Cone,0xcdeeff,Foot,{.1,.1,.1},FRotator::ZeroRotator,false);
    if(Water) Jet->SetMaterial(0,Water);
    Jet->SetVisibility(false); Jet->SetCullDistance(Cull); Jet->SetAffectDynamicIndirectLighting(false); Jet->SetCastShadow(false);
    return Jet;
}

void FIslandBuilder::MarketFountain(const FVector2D& Mid,double Z)
{
    using namespace wijkplan;
    constexpr int Pale=0xe6e0d2,Dim=0xcfc7b4,Gold=0xf2c230,Water_=0x49aee0;
    constexpr double R=6.4; constexpr int Sides=20;
    // Two steps all round, low enough to walk and to drive up.
    for(int n=0;n<2;n++) {
        const double Wide_=R+1.5-n*.7,Top=Z+.12+n*.12;
        Put(Cylinder,n?Pale:Dim,{Mid.X,Mid.Y,Top-.06},{2.*Wide_,2.*Wide_,.12});
        for(int k=0;k<4;k++) { Block B{Mid.X,Mid.Y,Wide_*.98,Wide_*.42,Top,Z-.5}; B.turn=k*PI/4.; B.deck=true; Pawn->Game.walls.push_back(B); }
    }
    for(int k=0;k<Sides;k++) {
        const double A=k*2.*PI/Sides,Long=2.*R*FMath::Tan(PI/Sides); const FVector2D P=Mid+Dir(A)*R;
        Put(Box,k%2?Pale:Dim,{P.X,P.Y,Z+.62},{.6,Long+.05,.84},FRotator(0.,Deg(A),0.));
        Put(Box,0xf4efe4,{P.X,P.Y,Z+1.08},{.86,Long+.12,.12},FRotator(0.,Deg(A),0.));
        Bar(P.X,P.Y,.38,Long*.5,A,Z+1.14);
        if(k%5==0) Put(Sphere,Gold,{P.X,P.Y,Z+1.42},FVector(.62));
    }
    Put(Cylinder,Water_,{Mid.X,Mid.Y,Z+.62},{2.*R-.4,2.*R-.4,.5},FRotator::ZeroRotator,false);
    // The bowls: a foot, a cup that widens, and water to the brim.
    double Up=Z+.3;
    static const double Wide[]={5.6,3.6,2.},High_[]={2.5,2.,1.6};
    for(int n=0;n<3;n++) {
        const double Foot_=Wide[n]*.2;
        Put(Cylinder,Pale,{Mid.X,Mid.Y,Up+High_[n]*.5},{Foot_,Foot_,High_[n]});
        Put(Cylinder,Dim,{Mid.X,Mid.Y,Up+High_[n]*.32},{Foot_*1.5,Foot_*1.5,.2});
        Up+=High_[n];
        for(int k=0;k<4;k++) { const double W=Wide[n]*(.42+.58*FMath::Sin((k+1)*PI/8.)); Put(Cylinder,k==3?0xf4efe4:Pale,{Mid.X,Mid.Y,Up+.09+k*.17},{W,W,.18}); }
        Put(Cylinder,Water_,{Mid.X,Mid.Y,Up+.67},{Wide[n]-.36,Wide[n]-.36,.08},FRotator::ZeroRotator,false);
        // Water that falls from the brim, all round.
        Waterkraag({Mid.X,Mid.Y,Up+.70},Wide[n]*.5,n==0?High_[0]+.1:High_[n]+.05);
        Up+=.6;
    }
    Bar(Mid.X,Mid.Y,.9,.9,0.,Up+1.); Bar(Mid.X,Mid.Y,2.5,2.5,0.,Z+3.7,Z+2.8); Bar(Mid.X,Mid.Y,2.5,2.5,PI/4.,Z+3.7,Z+2.8);
    Put(Cylinder,Pale,{Mid.X,Mid.Y,Up+.5},{.34,.34,1.});
    const double Sun=Up+2.1;
    Put(Sphere,Gold,{Mid.X,Mid.Y,Sun},FVector(1.7));
    for(int k=0;k<12;k++) { const double A=k*PI/6.; const FVector To(Mid.X+FMath::Cos(A)*(k%2?1.35:1.75),Mid.Y,Sun+FMath::Sin(A)*(k%2?1.35:1.75)); Beam({Mid.X,Mid.Y,Sun},To,.17,Gold); }
    Tops.Add(FTop{{Mid.X,Mid.Y,Sun+1.8},1.,false});
    for(int k=0;k<4;k++) Lantern({Mid.X+FMath::Cos(k*HALF_PI+.4)*4.4,Mid.Y+FMath::Sin(k*HALF_PI+.4)*4.4,Z+1.1},k%2?FLinearColor(1.f,.82f,.5f):FLinearColor(.45f,.8f,1.f),900.,0.);
    auto& New=Pawn->Town.Spouts.AddDefaulted_GetRef();
    New.At={Mid.X,Mid.Y,Z+.8}; New.Reach=26.; New.Tall=1.5;
    for(int k=0;k<14;k++) {
        const FVector Foot_=New.At+FVector(Dir(k*PI/7.)*(R-1.5),0.);
        New.Jets.Add(Straal(Foot_,20000.f)); New.Feet.Add(Foot_);
    }
}

// A chess board for giants. The pieces are as tall as he is; whoever drives in topples them, and a while later they stand up again.
void FIslandBuilder::GiantChess(const FVector2D& Mid,double Z)
{
    using namespace wijkplan;
    constexpr double Cell=1.7;
    for(int i=0;i<8;i++) for(int j=0;j<8;j++) Put(Box,(i+j)%2?0x2e3a46:0xf2ead8,{Mid.X+(i-3.5)*Cell,Mid.Y+(j-3.5)*Cell,Z+.012},{Cell,Cell,.05});
    for(double E:{-1.,1.}) { Put(Box,0x8a5a33,{Mid.X+E*(4.*Cell+.14),Mid.Y,Z+.02},{.28,8.*Cell+.56,.09}); Put(Box,0x8a5a33,{Mid.X,Mid.Y+E*(4.*Cell+.14),Z+.02},{8.*Cell,.28,.09}); }
    // Where they stand: a game half played, with the rook, the knight, the bishop, king and queen of both sides.
    struct FMan { int I,J,Kind; bool White_; };
    static const FMan Men[]={{0,0,1,true},{4,0,5,true},{3,1,4,true},{5,2,2,true},{1,1,0,true},{2,2,0,true},{4,3,0,true},{6,1,0,true},{7,1,0,true},{2,4,3,true},
        {0,7,1,false},{4,7,5,false},{3,6,4,false},{2,5,2,false},{7,7,1,false},{1,6,0,false},{4,4,0,false},{5,6,0,false},{6,5,0,false},{7,6,0,false}};
    for(const FMan& M:Men) {
        const FVector A(Mid.X+(M.I-3.5)*Cell,Mid.Y+(M.J-3.5)*Cell,Z+.03);
        const int C=M.White_?0xf6d04a:0xd8413a,D=M.White_?0xe0a92e:0xa82c2a;
        const double Tall=M.Kind==0?1.25:M.Kind==5?2.3:M.Kind==4?2.1:1.7;
        Bar(A.X,A.Y,.34,.34,0.,A.Z+Tall);
        const auto Turned=[&](double Low,double High,double Wide,int Hue) { Put(Cylinder,Hue,A+FVector(0.,0.,(Low+High)*.5),{Wide,Wide,High-Low}); };
        Weak(Brittle::Bollard,[&]{
            Turned(0.,.16,1.,D); Turned(.16,.28,.82,C);
            Put(Cone,C,A+FVector(0.,0.,.28+Tall*.33),{.72,.72,Tall*.66});
            Turned(Tall*.62,Tall*.62+.09,.56,D);
            if(M.Kind==0) Put(Sphere,C,A+FVector(0.,0.,Tall-.22),FVector(.5));
            if(M.Kind==1) { Turned(Tall*.68,Tall-.16,.56,C); for(int k=0;k<4;k++) Put(Box,D,A+FVector(FMath::Cos(k*HALF_PI)*.2,FMath::Sin(k*HALF_PI)*.2,Tall-.08),{.17,.17,.16}); }
            if(M.Kind==2) { const double S=M.White_?1.:-1.; Put(Box,C,A+FVector(0.,0.,Tall-.42),{.28,.36,.6},FRotator(0.,0.,S*14.)); Put(Box,C,A+FVector(0.,S*.26,Tall-.24),{.26,.52,.26},FRotator(0.,0.,S*-18.)); for(double E:{-1.,1.}) Put(Cone,D,A+FVector(E*.08,-S*.06,Tall-.02),{.1,.1,.2}); }
            if(M.Kind==3) { Put(Sphere,C,A+FVector(0.,0.,Tall-.36),{.46,.46,.66}); Put(Sphere,D,A+FVector(0.,0.,Tall-.02),FVector(.15)); }
            if(M.Kind>=4) { Turned(Tall*.68,Tall-.34,.46,C); Turned(Tall-.34,Tall-.2,.62,D); for(int k=0;k<6;k++) Put(Sphere,C,A+FVector(FMath::Cos(k*PI/3.)*.24,FMath::Sin(k*PI/3.)*.24,Tall-.14),FVector(.16)); }
            if(M.Kind==5) { Put(Box,C,A+FVector(0.,0.,Tall+.1),{.1,.1,.42}); Put(Box,C,A+FVector(0.,0.,Tall+.14),{.1,.32,.1}); }
        },LastWall());
    }
}

// In the middle of every roundabout something to drive round.
void FIslandBuilder::TownRings()
{
    using namespace wijkplan;
    int Nth=0;
    // A giant on a round foot, with flowers at `Bloom` metres and light from below.
    const auto Giant=[&](double X,double Y,double Bloom,double Yaw) {
        const double Z=Ground+Level(X,Y)+WalkTop+.82;
        Bar(X,Y,2.6,2.6,0.,Z+3.); Bar(X,Y,2.6,2.6,PI/4.,Z+3.);
        static const int Giants[]={12,2,15,5,8,11};
        Put(Cylinder,0xd8d2c4,{X,Y,Z-.1},{6.,6.,1.}); Put(Cylinder,0xa7a297,{X,Y,Z+.42},{5.4,5.4,.2});
        Stad(*FString::Printf(TEXT("Beeld%02d"),Giants[(Nth+InTown*3)%6]),X,Y,Z+.5,Yaw,-1,-1,1.,3.2);
        for(int k=0;k<10;k++) { const FVector2D P=FVector2D(X,Y)+Dir(k*PI/5.)*Bloom; if(auto* Bed_=Stock(k%2?TEXT("nature/flowers_patch_a"):TEXT("nature/flowers_patch_b")).Group) for(int j=0;j<3;j++) Bed_->AddInstance(FTransform(FRotator(0.,k*71.+j*40.,0.),FVector(P.X+(j-1)*.9,P.Y+(j%2)*.7,Ground+Level(P.X,P.Y)+WalkTop+.12)*100.,FVector(1.25))); }
        for(int k=0;k<4;k++) Lantern({X+FMath::Cos(k*HALF_PI)*4.2,Y+FMath::Sin(k*HALF_PI)*4.2,Z+.6},FLinearColor(1.f,.84f,.6f),600.,0.);
        Nth++;
    };
    for(const Node& N:island::wijk::Of(InTown).nodes) if(N.ring>0.) {
        if(N.ring>15.) { StarFountain(N.x,N.y,Ground+Level(N.x,N.y)+WalkTop,N.ring); continue; }
        Giant(N.x,N.y,N.ring-3.4,-90.);
    }
    // On the broad crossings of the boulevard one stands at the corner, where there is most room.
    static constexpr Stek Broad[]={island::wijk::Place("nieuw/hart"),island::wijk::Place("nieuw/oost1")};
    if(InTown==NewTown) for(const Stek& At:Broad) {
        double Most=4.4; FVector2D Best(0.,0.);
        for(int k=0;k<48;k++) for(double R=18.;R<38.;R+=2.) {
            const FVector2D P=FVector2D(At.x,At.y)+Dir(k*PI/24.)*R;
            double Room=island::wijk::Clear(island::wijk::Of(InTown),P.X,P.Y,8.)-R*.04; double Low=1.e9,High=-1.e9;
            for(int a=0;a<8 && Room>Most;a++) { const FVector2D Q=P+Dir(a*PI/4.)*4.; if(island::wijk::Housed(Q.X,Q.Y) || island::wijk::Housed(P.X,P.Y)) Room=0.; const double H=Level(Q.X,Q.Y); Low=FMath::Min(Low,H); High=FMath::Max(High,H); }
            if(Room>Most && High-Low<.8) { Most=Room; Best=P; }
        }
        if(Most>4.4) Giant(Best.X,Best.Y,3.5,Deg(FMath::Atan2(At.y-Best.Y,At.x-Best.X)));
    }
}

// Who stands about here. Whoever walks through the streets lives there and has a day of his own (IslandBurgers.h).
void FIslandBuilder::TownPeople()
{
    using namespace wijkplan;
    const Plan& Map=island::wijk::Of(InTown);
    FRandomStream Dice(881+InTown);
    // On every square a few who stay: they chat, and look at whoever comes by.
    for(const Patch& F:Map.patches) if(F.kind==Field::Square && FCStringAnsi::Strncmp(F.name,"Aanloop",7) && FCStringAnsi::Strncmp(F.name,"Landing",7)) {
        double Round=1.e9; for(int k=0;k<16;k++) Round=FMath::Min(Round,Reach(F,k*PI/8.));
        const bool bMarket=!FCStringAnsi::Strcmp(F.name,"Markt");
        if(Round>9.) Mill(F.x,F.y,Round*.86,Round*.86,bMarket?14:int(Round*.2),.25,EFigure::Town,Dice,Ground+F.z+SquareTop);
    }
}

// A court behind the houses: a tree or a pump in the middle, things to play with, and places to hide in. Two ways lead out of it, so that whoever is
// found can still get away. What stands here is solid, and nowhere between two things is a gap in which he could get stuck.
void FIslandBuilder::TownCourt(const island::wijk::Patch& F,int Nth)
{
    using namespace wijkplan;
    const Plan& Map=island::wijk::Of(InTown);
    FRandomStream Dice(3301+Nth*97+InTown*7);
    const double Z=Ground+F.z+SquareTop;
    // Where the two ways come in: nothing stands there.
    TArray<double> Ways;
    for(const island::wijk::Street& W:Map.streets) if(W.steps) for(const Waypoint* Q:{&W.line.front(),&W.line.back()}) if(island::wijk::Inside(F.edge,Q->x,Q->y)) {
        const Waypoint& Far=Q==&W.line.front()?W.line.back():W.line.front(); Ways.Add(FMath::Atan2(Far.y-F.y,Far.x-F.x));
        // The way in is marked: a lamp on the wall and flowers, so that he sees from the street that something is there.
        const FVector2D In=(FVector2D(F.x,F.y)-FVector2D(Far.x,Far.y)).GetSafeNormal(),Side_(-In.Y,In.X); const double Run=Q==&W.line.front()?W.Length():0.,Sign=Q==&W.line.front()?-1.:1.;
        const island::wijk::Near Edge=island::wijk::Nearest(Map,Far.x,Far.y,14.,false); const double Half_=Edge.street>=0?Map.streets[size_t(Edge.street)].half+Map.streets[size_t(Edge.street)].walk:9.;
        const Waypoint G=W.At(Run+Sign*(Half_+1.3));
        for(double E:{-1.,1.}) { const FVector2D P=FVector2D(G.x,G.y)+Side_*(E*(W.half+.42)); if(island::wijk::Housed(P.X,P.Y)) continue; Wall(P.X,P.Y,.35,.35,Ground+Level(P.X,P.Y)+1.5); Weak(Brittle::Bollard,[&]{ Stad(E<0.?TEXT("Hofzuil1"):TEXT("Hofzuil2"),P.X,P.Y,Ground+Level(P.X,P.Y),Deg(FMath::Atan2(-In.Y,-In.X))); },LastWall()); }
    }
    // The places along the edge, in turn, as far as they are free.
    double Least=1.e9; for(int k=0;k<24;k++) Least=FMath::Min(Least,Reach(F,k*PI/12.));
    TArray<double> Spots; const int Many=Least>10.?9:Least>8.?8:7;
    for(int k=0;k<Many;k++) { const double A=(k+.5)*2.*PI/Many+Nth*.7; bool bFree=true; for(double W:Ways) bFree=bFree && FMath::Abs(FMath::FindDeltaAngleRadians(A,W))*Least>3.1; if(bFree) Spots.Add(A); }
    const auto At=[&](double A,double In) { return FVector2D(F.x,F.y)+Dir(A)*(Reach(F,A)-In); };
    const auto Piece=[&](const TCHAR* Name,Brittle Kind,double A,double In,double Stop,double High,double Turn=180.) { const FVector2D P=At(A,In); Loose(Name,Kind,P.X,P.Y,Z,Deg(A)+Turn,Stop,High); };
    // To hide in: a house of planks, a barrel as large as he is, a hollow tree, a hedge like a snail, sheets on the line.
    const auto Den=[&](int Kind,double A) {
        const double In=Kind==4?2.3:1.75; const FVector2D P=At(A,In),Out=Dir(A),Side_(-Out.Y,Out.X); const double H=Deg(A)+180.,Yaw=A+PI;       // it looks at the middle
        const auto Side=[&](double U,double V,double Hu,double Hv,double Top) { const FVector2D Q=P-Out*U+Side_*V; Bar(Q.X,Q.Y,Hu,Hv,Yaw,Z+Top); };
        switch(Kind) {
        case 0: Side(-1.05,0.,.08,1.25,2.2); Side(0.,-1.2,1.05,.08,2.2); Side(0.,1.2,1.05,.08,2.2); Side(1.05,-.9,.08,.34,2.2); Side(1.05,.9,.08,.34,2.2); break;
        case 1: Side(0.,-1.12,1.3,.1,2.1); Side(0.,1.12,1.3,.1,2.1); break;
        case 2: for(int k=0;k<9;k++) { const double B=(k-4)*.62+PI; Side(1.15*FMath::Cos(B),1.15*FMath::Sin(B),.2,.36,2.3); } break;
        case 3: for(int k=0;k<9;k++) { const double B=(k-4)*.6+PI; Side(1.45*FMath::Cos(B),1.45*FMath::Sin(B),.3,.45,1.5); } break;
        default: for(double U:{-1.1,.5}) for(double V:{-1.9,1.9}) Side(U,V,.07,.07,2.1); break;
        }
        Stad(*FString::Printf(TEXT("Hofden%d"),Kind+1),P.X,P.Y,Z,H,Dice.RandRange(0,5));
        Pawn->Town.Dens.Add({FVector(P.X,P.Y,Z)});
    };
    // The middle.
    const int Theme=Nth%5;
    const auto Disc=[&](int Tint,double Size) { Put(Cylinder,Tint,{F.x,F.y,Z-.02},{Size,Size,.09}); };
    if(Theme==0 || Theme==3) {
        Disc(stad::Mown,6.4); StreetTree(F.x,F.y,Z,Theme?12.5:10.5,Dice,false); Stad(TEXT("Hofbank"),F.x,F.y,Z,Nth*40.); Bar(F.x,F.y,1.05,1.05,Nth*.7,Z+.5);
    } else if(Theme==1) { Stad(TEXT("Fontein"),F.x,F.y,Z,0.,-1,-1,.8); Fountain({F.x,F.y,Z+.05},0.); }
    else if(Theme==2) { Disc(0xffc52e,5.6); Trampoline({F.x,F.y},Z,Nth*31.); }
    else { Disc(stad::Mown,7.4); Slide({F.x,F.y},Z,Deg(Ways.Num()?Ways[0]:0.)+90.); }
    // Round it: dens and other things take turns.
    for(int k=0;k<Spots.Num();k++) {
        const double A=Spots[k];
        if(k%2==0) { Den((Nth*2+k/2)%5,A); continue; }
        switch((Nth+k/2)%6) {
        case 0: Piece(TEXT("Steeg3"),Brittle::Bench,A,.5,.5,.6); break;
        case 1: Piece(TEXT("Steeg7"),Brittle::Bollard,A,1.1,.4,1.3); break;
        case 2: { const FVector2D P=At(A,1.3); SpringDuck(P,Z,Deg(A)+90.); break; }
        case 3: Piece(TEXT("Steeg8"),Brittle::Stall,A,.6,.6,.7); break;
        case 4: Piece(TEXT("Bloemkuip"),Brittle::Bollard,A,1.2,.85,1.); break;
        default: Piece(TEXT("Steeg2"),Brittle::Stall,A,.5,.6,.8); break;
        }
    }
    // Light in the evening, warm and low.
    { const double A=Ways.Num()>1?.5*(Ways[0]+Ways[1])+(FMath::Abs(Ways[0]-Ways[1])>PI?PI:0.):0.; const FVector2D P=At(A,.6); Wall(P.X,P.Y,.3,.3,Z+4.); Weak(Brittle::Lamp,[&]{ Stad(TEXT("Lantaarn"),P.X,P.Y,Z,Deg(A)+180.); Lantern({P.X,P.Y,Z+4.8},FLinearColor(1.f,.72f,.40f),480.,.3); },LastWall()); }
}

// Everything of one town.
void FIslandBuilder::Enter(int Town)
{
    InTown=Town; bWestern=island::wijk::Of(Town).kind!=island::wijk::Kind::New;
}
void FIslandBuilder::Settle(int Town)
{
    using namespace wijkplan;
    Enter(Town);
    TownFloor(); TownHouses(); TownSignals();
    for(const Patch& F:island::wijk::Of(Town).patches) if(F.kind==Field::Square) {
        if(!FCStringAnsi::Strncmp(F.name,"Aanloop",7) || !FCStringAnsi::Strncmp(F.name,"Landing",7)) continue;           // to jump from
        if(!FCStringAnsi::Strcmp(F.name,"Markt")) TownMarket(F); else Plaza(F);
    }
    { int Nth=0; for(const Patch& F:island::wijk::Of(Town).patches) if(F.kind==Field::Garden) TownCourt(F,Nth++); }
    TownRings(); TownWater(); TownKerbs(); TownGreen();
    for(const island::wijk::Flyover& F:island::wijk::Of(Town).overs) Skyway(F);
    if(Town==island::wijk::OldTown) {
        constexpr Stek Piano=island::wijk::Place("piano/oud"),View=island::wijk::Place("oud/Burchtplein"),Gate=island::wijk::Place("oud/poort-noord");
        PavementPiano({Piano.x,Piano.y},Piano.z+.01,Deg(Piano.yaw));
        // On the top of the hill, over the roofs to the bay.
        if(const Patch* F=wijkplan::Square(Town,"Burchtplein")) { const double A=-1.9,R=Reach(*F,A); Lookout(View.x+(R-3.)*FMath::Cos(A),View.y+(R-3.)*FMath::Sin(A),A,5.4); }
        SingingStairs("Trap2"); SingingStairs("Trap10");
        StartArch(Town);
        // The gate stands on the road along the bay, where the first houses begin.
        (void)Gate;
        if(double Run=0.;const island::wijk::Street* S=Inward(Town,Gate.x,Gate.y,46.,Run)) { const Waypoint Q=S->At(Run); TownGate(FVector(Q.x,Q.y,Ground+Q.z),S->Yaw(Run),S->half+.2); }
    } else if(Town==NewTown) {
        constexpr Stek Piano=island::wijk::Place("piano/nieuw"),Cape=island::wijk::Place("nieuw/Kaapplein"),Hill=island::wijk::Place("nieuw/Zonnepark");
        PavementPiano({Piano.x,Piano.y},Piano.z+.01,Deg(Piano.yaw));
        if(const Patch* F=wijkplan::Square(Town,"Kaapplein")) { const double A=2.2,R=Reach(*F,A); Lookout(Cape.x+(R-3.)*FMath::Cos(A),Cape.y+(R-3.)*FMath::Sin(A),A,6.); }
        SingingStairs("Trap2"); GlowStreet("Regenboogstraat");
        StartArch(Town);
        Pinwheels(Hill.x-6.,Hill.y+4.,2.6,4);
    }
}
// The street that comes in at the gate near (X,Y), and the place on it `Far` metres inside.
const island::wijk::Street* FIslandBuilder::Inward(int Town,double X,double Y,double Far,double& Run)
{
    const island::wijk::Street* Found=nullptr; double Best=30.;
    for(const auto& S:island::wijk::Of(Town).streets) if(S.way!=island::wijk::Way::Walk && S.Length()>Far+20.) for(int E:{0,1}) {
        const Waypoint& Q=E?S.line.back():S.line.front();
        if(const double D=FMath::Sqrt(FMath::Square(Q.x-X)+FMath::Square(Q.y-Y));D<Best) { Best=D; Found=&S; Run=E?S.Length()-Far:Far; }
    }
    return Found;
}

// A row of pinwheels from as tall as he is to twice as tall. They turn with the wind, and like mad when he comes past (IslandTown.cpp).
// `Yaw`: where they look; `Many` to either side of the middle one.
void FIslandBuilder::Pinwheels(double X,double Y,double Yaw,int Many)
{
    using namespace wijkplan;
    static const int Tints[]={0xff3b30,0xffc52e,0x35c48a,0x3aa6f0,0x9a55e8,0xff6fb0};
    const FVector2D Face=Dir(Yaw),Aside(-Face.Y,Face.X);
    for(int k=-Many;k<=Many;k++) {
        const FVector2D P=FVector2D(X,Y)+Aside*(k*1.9)-Face*(.16*k*k);
        const double Z=Ground+Level(P.X,P.Y),High=2.3+1.05*((k+Many)%3)+.1*FMath::Abs(k),Big=.78+.16*((k+Many)%3);
        Put(Cylinder,0xf4f4f0,{P.X,P.Y,Z+High*.5-.2},{.11,.11,High+.4}); Wall(P.X,P.Y,.16,.16,Z+High);
        auto* Pin=Part<USceneComponent>();
        const FVector Hub(P.X+Face.X*.16,P.Y+Face.Y*.16,Z+High);
        Pin->SetRelativeLocation(Hub*100.); Pin->SetRelativeRotation(FRotator(0.,Deg(Yaw),0.));
        for(int j=0;j<6;j++) {
            // A sail, folded over: a wide half in front and a narrow half behind it.
            const double A=j*PI/3.,Up=FMath::Cos(A),Side=FMath::Sin(A);
            for(int Fold=0;Fold<2;Fold++) {
                auto* Sail=Moving(Pin,Box,Tints[(j+Fold*3+k+Many)%6],{Fold?-.02:.05,(Side*.56+Up*(Fold?-.17:.12))*Big,(Up*.56-Side*(Fold?-.17:.12))*Big},{.03,(Fold?.2:.34)*Big,(Fold?.82:1.)*Big},(FQuat(FVector::ForwardVector,-A)*FQuat(FVector::UpVector,Fold?-.25:.3)).Rotator());
                Sail->SetCullDistance(26000.f); Sail->SetAffectDynamicIndirectLighting(false);
            }
        }
        auto* Knob=Moving(Pin,Sphere,0xffffff,{.1,0.,0.},FVector(.24*Big)); Knob->SetCullDistance(26000.f);
        auto& New=Pawn->Town.Vanes.AddDefaulted_GetRef(); New.Pin=Pin; New.At=Hub; New.Yaw=Deg(Yaw); New.Turned=k*37.;
    }
    for(int k=-Many;k<Many;k++) { const FVector2D P=FVector2D(X,Y)+Aside*((k+.5)*1.9)-Face*(.16*k*k-.4); if(auto* Bed_=Stock(k%2?TEXT("nature/flowers_patch_a"):TEXT("nature/flowers_patch_b")).Group) Bed_->AddInstance(FTransform(FRotator(0.,k*71.,0.),FVector(P.X,P.Y,Ground+Level(P.X,P.Y)-.02)*100.,FVector(1.2))); }
}

// A street with lights in its pavements: they wake up beside whoever comes past, each with its own colour and its own note (IslandTown.cpp).
void FIslandBuilder::GlowStreet(const char* Name)
{
    using namespace wijkplan;
    const Plan& Map=Of(InTown);
    static const int Tints[]={0xff4b3e,0xff9a2e,0xffd92e,0x5fd35a,0x35c4c0,0x4a8cff,0x9a62e8,0xff6fb0};
    for(const island::wijk::Street& S:Map.streets) if(!FCStringAnsi::Strcmp(S.name,Name)) {
        auto& New=Pawn->Town.Glows.AddDefaulted_GetRef();
        FBox Round(ForceInit);
        for(double Run=8.;Run<S.Length()-8.;Run+=4.2) for(int Side:{-1,1}) {
            const FPlace P=Beside(S,Run,Side*(S.half+.62));
            bool bFree=!Driven(P.At.X,P.At.Y) && Clear(Map,P.At.X,P.At.Y,4.)<-.3;
            for(const Node& N:Map.nodes) bFree&=FMath::Square(N.x-P.At.X)+FMath::Square(N.y-P.At.Y)>17.*17.;
            if(double Lift=0.;Over(P.At.X,P.At.Y,Lift)) bFree=false;
            if(!bFree) continue;
            const FVector At(P.At.X,P.At.Y,P.Z+WalkTop);
            const FRotator Lean(Deg(FMath::Atan(P.Slope)),Deg(P.Yaw),0.);
            Put(Cylinder,0xc8ccd0,At+FVector(0.,0.,.004),{.66,.66,.03},Lean); Put(Cylinder,0xeef2f4,At+FVector(0.,0.,.012),{.5,.5,.03},Lean);
            New.At.Add(At); New.Till.Add(-9.); Round+=At;
        }
        // Three lamps of every colour are enough: they go along with him.
        for(int k=0;k<24;k++) {
            auto* Lamp=Moving(nullptr,Sphere,Tints[k%8],FVector::ZeroVector,{.62,.62,.26},FRotator::ZeroRotator,false);
            Lamp->SetVisibility(false); Lamp->SetCastShadow(false); Lamp->SetAffectDynamicIndirectLighting(false); Lamp->SetCullDistance(20000.f);
            New.Lit.Add(Lamp);
        }
        New.Mid=Round.GetCenter(); New.Round=Round.GetExtent().Size2D()+12.;
        UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_WIJK %d lights in a street"),New.At.Num());
    }
}

// Where the race through the city begins and ends: an arch over the boulevard, with the line on the asphalt under it.
void FIslandBuilder::StartArch(int Town)
{
    using namespace wijkplan;
    const RacePlace& R=RaceStart(Town);
    const FTurned F{FVector(R.line.x,R.line.y,Ground+R.line.z),R.yaw};
    const Near Under=Nearest(island::wijk::Of(Town),R.line.x,R.line.y,20.,false);
    const double Half=Under.street>=0?island::wijk::Of(Town).streets[size_t(Under.street)].half:8.;
    const double Out=Half+1.9,Low=6.6,Z=WalkTop;
    for(double E:{-1.,1.}) {
        for(int k=0;k<8;k++) Put(Cylinder,k%2?0xf6f6f2:0xe8262e,F(0.,E*Out,Z+.5+k),{1.1,1.1,1.});
        Put(Sphere,0xffd21f,F(0.,E*Out,Z+8.4),{1.2,1.2,1.2});
        Put(Box,0x2a2e34,F(0.,E*Out,Z+.09),{1.7,1.7,.18},F.Turn());
        const FVector P=F(0.,E*Out); for(double A:{0.,PI*.25}) Bar(P.X,P.Y,.5,.5,F.Yaw+A,P.Z+8.);
    }
    // The beam: chequered, with a word on it that he also knows from the track.
    const double Long=2.*Out-1.1,Cell=.95; const int Wide=int(Long/Cell); const double Word=FMath::Min(9.6,Long*.62);
    Put(Box,0x14161c,F(0.,0.,Z+Low+.95),{.72,Long,1.9},F.Turn());
    for(int k=0;k<Wide;k++) for(int n=0;n<2;n++) {
        const double V=(k-(Wide-1)*.5)*Long/Wide;
        if((k+n)%2 || FMath::Abs(V)<Word*.51) continue;
        for(double S:{-1.,1.}) Put(Box,White,F(S*.37,V,Z+Low+.475+n*.95),{.03,Long/Wide,.95},F.Turn());
    }
    for(double S:{-1.,1.}) {
        Put(Box,0xe8262e,F(S*.39,0.,Z+Low+.95),{.05,Word,1.7},F.Turn());
        Label(TEXT("S T A R T"),F(S*.45,0.,Z+Low+.95),1.25*Word/9.6,Deg(F.Yaw)+(S>0.?0.:180.),0xffffff);
    }
    Bar(F.At.X,F.At.Y,.4,Long*.5,F.Yaw,F.At.Z+Z+Low+1.9,F.At.Z+Z+Low);
    // On the road: two rows of squares from kerb to kerb.
    const int Many=int(2.*Half/.95); const double Each=2.*Half/Many;
    for(int k=0;k<Many;k++) for(int n=0;n<2;n++) { const FVector P=F((n-.5)*.95,(k-(Many-1)*.5)*Each); Put(Box,(k+n)%2?0xf4f4f0:0x17181a,{P.X,P.Y,Ground+Level(P.X,P.Y)+RoadTop+.012},{.95,Each,.012},F.Turn()); }
    for(double E:{-1.,1.}) for(int k=0;k<4;k++) {                    // little flags on top
        const double V=E*(1.3+k*2.1); if(FMath::Abs(V)>Long*.5) continue;
        Put(Cylinder,0xd8dcde,F(0.,V,Z+Low+2.5),{.05,.05,1.2}); Put(Box,k%2?0xffd21f:0x2f7de0,F(.32,V,Z+Low+2.85),{.62,.03,.42},F.Turn());
    }
}

// The gate of the old city: two round towers with pointed roofs and a wall with an arch between them, over the road he comes in by.
void FIslandBuilder::TownGate(const FVector& At_,double Yaw,double Half)
{
    using namespace wijkplan;
    // Made as if the road ran east through the middle, and then turned to how it really runs.
    const FTurned F{At_,Yaw}; constexpr double X=0.,Y=0.;
    const auto Set=[&](Shape Type,int C,const FVector& P,const FVector& Size,const FRotator& Own=FRotator::ZeroRotator,bool bLit=true) { Put(Type,C,F(P.X,P.Y,P.Z),Size,F.Turn(Own),bLit); };
    const auto Rib=[&](const FVector& A,const FVector& B,double Thick,int C) { Beam(F(A.X,A.Y,A.Z),F(B.X,B.Y,B.Z),Thick,C); };
    const auto Hold=[&](double U,double V,double HalfU,double HalfV,double Own,double Top,double Low=-1.e9) { const FVector P=F(U,V); Bar(P.X,P.Y,HalfU,HalfV,Yaw+Own,P.Z+Top,Low<-1.e8?Low:P.Z+Low); };
    constexpr int Baked=0x8a4b32,Pale=0xa7a297,Slate=0x39434f,Gold=0xf2c230,Glow_=0xffd98a;
    const double Z=.02,Out=Half+5.6,Wide=8.6,Tall=15.5,Deep_=4.6,Inner=Out-Wide*.5+.5;
    // The wall: columns of stone that follow the arch from below. The arch stands on the towers at five metres and is nine high in the middle.
    constexpr int Many=23; const double Each=2.*Inner/Many,Wall_=13.2;
    const auto Arch=[&](double V) { return 5.4+3.9*FMath::Sqrt(FMath::Max(0.,1.-FMath::Square(V/(Inner+.4)))); };
    for(int k=0;k<Many;k++) {
        const double V=(k-(Many-1)*.5)*Each,Low=Arch(V);
        Set(Box,Baked,{X,Y+V,Z+(Low+Wall_)*.5},{Deep_,Each+.02,Wall_-Low});
        for(double S:{-1.,1.}) Set(Box,k%2?Pale:0xcfc7b4,{X+S*(Deep_*.5+.02),Y+V,Z+Low+.38},{.24,Each-.03,.76});                         // the stones of the arch
        if(k%2==0) for(double S:{-1.,1.}) Set(Box,Baked,{X+S*(Deep_*.5-.25),Y+V,Z+Wall_+1.},{.5,Each*1.05,1.1});                            // the teeth on top
        if(k%4==1 && FMath::Abs(V)>3.) for(double S:{-1.,1.}) { Set(Box,Pale,{X+S*(Deep_*.5+.02),Y+V,Z+11.5},{.16,1.25,2.2}); Set(Box,Glow_,{X+S*(Deep_*.5+.07),Y+V,Z+11.5},{.12,.85,1.75},FRotator::ZeroRotator,false); }
    }
    for(int k=0;k<5;k++) { const double V=(k-2)*Inner*.4,Low=FMath::Min(Arch(V-Inner*.2),Arch(V+Inner*.2)); Hold(0.,V,Deep_*.5,Inner*.2,0.,Z+Wall_+1.4,Z+Low); }
    for(double At:{9.75,Wall_}) for(double S:{-1.,1.}) Set(Box,Pale,{X+S*(Deep_*.5+.03),Y,Z+At+.12},{.3,2.*Inner,.26});
    // Above the middle a golden sun on a blue shield, on both sides.
    for(double S:{-1.,1.}) {
        const double A=X+S*(Deep_*.5+.16);
        Set(Box,Pale,{A,Y,Z+11.6},{.2,3.4,3.1}); Set(Box,0x2f62b8,{A+S*.08,Y,Z+11.6},{.16,3.,2.7});
        Set(Sphere,Gold,{A+S*.14,Y,Z+11.6},{.34,1.15,1.15});
        for(int k=0;k<12;k++) { const double R=k*PI/6.; Rib({A+S*.18,Y+FMath::Cos(R)*.5,Z+11.6+FMath::Sin(R)*.5},{A+S*.18,Y+FMath::Cos(R)*(k%2?.95:1.2),Z+11.6+FMath::Sin(R)*(k%2?.95:1.2)},.14,Gold); }
    }
    for(double E:{-1.,1.}) {
        const FVector Foot_(X,Y+E*Out,Z);
        const auto Round=[&](int C,double Low,double High,double W) { Set(Cylinder,C,Foot_+FVector(0.,0.,(Low+High)*.5),{W,W,High-Low}); };
        Round(Pale,-1.,1.3,Wide+.7); Round(Baked,1.3,Tall,Wide); Round(Pale,8.,8.35,Wide+.25); Round(Pale,Tall-1.1,Tall,Wide+.9); Round(Baked,Tall,Tall+.5,Wide+.7);
        for(int k=0;k<14;k++) { const double A=k*PI/7.; Set(Box,k%2?Baked:Pale,Foot_+FVector(FMath::Cos(A)*(Wide*.5+.1),FMath::Sin(A)*(Wide*.5+.1),Tall+1.),{.55,.95,1.1},FRotator(0.,FMath::RadiansToDegrees(A),0.)); }
        Set(Cone,Slate,Foot_+FVector(0.,0.,Tall+5.4),{Wide+.1,Wide+.1,9.8});
        Set(Sphere,Gold,Foot_+FVector(0.,0.,Tall+10.5),FVector(.8)); Set(Cylinder,0xd8dcde,Foot_+FVector(0.,0.,Tall+11.9),{.08,.08,2.4});
        Set(Box,E<0.?0xe8262e:0x2f7de0,Foot_+FVector(.8,0.,Tall+12.6),{1.5,.05,.9});
        Tops.Add(FTop{F(Foot_.X,Foot_.Y,Tall+13.2),1.,false});
        // Little windows that glow, climbing round like the stairs behind them; a long banner towards the road on both sides.
        for(int k=0;k<9;k++) { const double A=k*2.2+.4*E; const FVector W=Foot_+FVector(FMath::Cos(A)*(Wide*.5+.01),FMath::Sin(A)*(Wide*.5+.01),2.9+k*1.25); Set(Box,Pale,W,{.2,.95,1.75},FRotator(0.,FMath::RadiansToDegrees(A),0.)); Set(Box,Glow_,W,{.28,.55,1.3},FRotator(0.,FMath::RadiansToDegrees(A),0.),false); }
        for(double S:{-1.,1.}) {
            const FVector B=Foot_+FVector(S*(Wide*.5+.18),0.,0.);
            Set(Box,0x443832,B+FVector(S*.05,0.,13.1),{.16,2.5,.16});
            for(int k=0;k<3;k++) Set(Box,k==1?0xfff0d2:E<0.?0xe8262e:0x2f7de0,B+FVector(0.,(k-1)*.72,10.6),{.05,.72,4.8});
            Set(Sphere,Gold,B+FVector(S*.03,0.,11.),{.12,1.1,1.1});
            // Lanterns beside the way through.
            const FVector L(X+S*(Deep_*.5+.5),Y+E*(Inner-.5),Z+6.4);
            Set(Box,0x24352f,L+FVector(-S*.25,0.,.5),{.6,.1,.1}); Set(Box,0xffe2a4,L,{.42,.42,.7},FRotator::ZeroRotator,false); Set(Cone,0x24352f,L+FVector(0.,0.,.5),{.62,.62,.34}); Lantern(F(L.X,L.Y,L.Z),FLinearColor(1.f,.78f,.45f),700.,.4);
        }
        for(double A:{0.,PI*.25}) Hold(Foot_.X,Foot_.Y,Wide*.46,Wide*.46*.42,A,Z+Tall+2.); for(double A:{PI*.5,PI*.75}) Hold(Foot_.X,Foot_.Y,Wide*.46,Wide*.46*.42,A,Z+Tall+2.);
        // What is left of the old wall runs on for a bit, lower and lower, with flowers at its foot.
        for(int k=0;k<4;k++) {
            const double V=Y+E*(Out+Wide*.5+1.4+k*2.9),High=4.6-k*.95;
            Set(Box,k%2?Baked:0x855844,{X,V,Z+High*.5-.5},{1.7,3.,High+1.}); Set(Box,Pale,{X,V,Z+High+.1},{2.,3.05,.24}); Hold(X,V,.85,1.5,0.,Z+High+.2);
            for(double S:{-1.,1.}) if(auto* Bed_=Stock(k%2?TEXT("nature/flowers_patch_a"):TEXT("nature/flowers_patch_b")).Group) Bed_->AddInstance(FTransform(FRotator(0.,k*71.,0.),F(X+S*1.6,V)*100.));
        }
        { const FVector P=F(0.,E*(Out+4.)); Mark(P.X,P.Y,3.,Wide*.5+8.,Deg(Yaw),3); }
    }
}

// Stairs in the colours of the rainbow, from red at the bottom to violet at the top. Every step he sets his foot on has its own note
// (IslandTown.cpp): whoever runs up plays a scale.
void FIslandBuilder::SingingStairs(const char* Name)
{
    using namespace wijkplan;
    TArray<Step> Rising;
    for(const Step& S:StairSteps(InTown)) if(!FCStringAnsi::Strcmp(Of(InTown).streets[size_t(S.street)].name,Name)) Rising.Add(S);
    if(Rising.Num()<8) return;
    if(Rising[0].z>Rising.Last().z) Algo::Reverse(Rising);           // from the bottom to the top
    auto& New=Pawn->Town.Stairs.AddDefaulted_GetRef();
    New.Half=Rising[0].half;
    static const int Tints[]={0xff3b30,0xff6a26,0xff9a2e,0xffc52e,0xffe52e,0xb8dc3c,0x5fd35a,0x35c48a,0x35c4c0,0x3aa6f0,0x4a7cff,0x6a5cf0,0x9a55e8,0xd45ad8};
    FBox Round(ForceInit);
    for(int k=0;k<Rising.Num();k++) {
        const Step& S=Rising[k];
        const Step &Under=Rising[FMath::Max(0,k-1)],&Over_=Rising[FMath::Max(1,k)];
        const double High=Ground+S.z, Up=FMath::Atan2(Over_.y-Under.y,Over_.x-Under.x);
        const double Yaw=FMath::Cos(Up-S.yaw)>0.?S.yaw:S.yaw+PI, C=FMath::Cos(Yaw),D=FMath::Sin(Yaw);
        New.Treads.Add({S.x,S.y,High}); Round+=FVector(S.x,S.y,High);
        // The face of the step, and a narrow edge on its nose that he also sees from above.
        const int Tint=Tints[k*int(UE_ARRAY_COUNT(Tints))/Rising.Num()];
        const double Nose=S.tread*.5+.012;
        Put(Box,Tint,{S.x-C*Nose,S.y-D*Nose,High-.079},{.03,S.half*2.-.12,.15},FRotator(0.,Deg(Yaw),0.));
        Put(Box,Tint,{S.x-C*(S.tread*.5-.05),S.y-D*(S.tread*.5-.05),High+.004},{.13,S.half*2.-.12,.012},FRotator(0.,Deg(Yaw),0.));
    }
    New.Mid=Round.GetCenter(); New.Round=Round.GetExtent().Size()+8.;
}

// A round terrace on the edge of a hill, with a railing where it goes down, and something to look through. `Yaw`: where the view is.
void FIslandBuilder::Lookout(double X,double Y,double Yaw,double R)
{
    using namespace wijkplan;
    double High=-1.e9,Low=1.e9;
    for(int k=0;k<16;k++) for(double F:{0.,.5,1.}) { const double L=Level(X+FMath::Cos(k*PI/8.)*R*F,Y+FMath::Sin(k*PI/8.)*R*F); High=FMath::Max(High,L); Low=FMath::Min(Low,L); }
    const double Top=Ground+High+.17,Foot_=Ground+Low-.8;
    Put(Cylinder,0x855844,{X,Y,(Top-.2+Foot_)*.5},{2.*R-.3,2.*R-.3,Top-.2-Foot_}); Put(Cylinder,0xa7a297,{X,Y,Top-.16},{2.*R+.1,2.*R+.1,.3}); Put(Cylinder,stad::Squares,{X,Y,Top-.02},{2.*R-.7,2.*R-.7,.06});
    for(int k=0;k<4;k++) { Block B{X,Y,R*.98,R*.42,Top,Foot_}; B.turn=Yaw+k*PI/4.; B.deck=true; Pawn->Game.walls.push_back(B); }
    Mark(X,Y,R+.5,R+.5,0.,3);
    std::vector<Waypoint> Line; FVector Last=FVector::ZeroVector;
    for(int k=-9;k<=9;k++) {
        const double A=Yaw+k*.215; const FVector2D P=FVector2D(X,Y)+Dir(A)*(R-.25); const FVector Now(P.X,P.Y,Top);
        Put(Cylinder,0x24352f,Now+FVector(0.,0.,.5),{.08,.08,1.}); Put(Sphere,0xf2c230,Now+FVector(0.,0.,1.08),FVector(.15));
        if(k>-9) for(double Up:{.3,.62,.96}) Beam(Last+FVector(0.,0.,Up),Now+FVector(0.,0.,Up),.05,0x24352f);
        Last=Now; Line.push_back({P.X,P.Y,Top});
        if(k==-9 || k==9 || k==0) Lantern(Now+FVector(0.,0.,1.3),FLinearColor(1.f,.8f,.5f),240.,k?.22:.0);
    }
    WallAlong(Pawn->Game.walls,Line,.14,1.05,.4);
    // Whoever lives here comes for the view as well: behind the two telescopes, and at the railing between them (IslandBurgers.h).
    for(double E:{-.5,0.,.5}) { const double Off=E==0.?R-.75:R-1.75; Pawn->Burg.Live.offered.push_back({Burgers::Sort::View,X+FMath::Cos(Yaw+E)*Off,Y+FMath::Sin(Yaw+E)*Off,Top,Yaw+E,0,1.,-1}); }
    for(double E:{-1.,1.}) {
        const FVector2D P=FVector2D(X,Y)+Dir(Yaw+E*.5)*(R-1.1);
        Put(Cylinder,0x3a4a52,{P.X,P.Y,Top+.55},{.14,.14,1.1}); Put(Cylinder,0x2f6f9f,{P.X+FMath::Cos(Yaw+E*.5)*.1,P.Y+FMath::Sin(Yaw+E*.5)*.1,Top+1.2},{.22,.22,.72},FRotator(82.,Deg(Yaw+E*.5),0.)); Wall(P.X,P.Y,.3,.3,Top+1.3);
        const FVector2D Q=FVector2D(X,Y)+Dir(Yaw+E*1.5)*(R-1.5);
        Loose(TEXT("Bank"),Brittle::Bench,Q.X,Q.Y,Top,Deg(Yaw)+180.,.4,.6);
    }
    { const FVector2D P=FVector2D(X,Y)+Dir(Yaw+PI)*(R-1.); Wall(P.X,P.Y,.25,.25,Top+4.); Weak(Brittle::Flag,[&]{ Stad(TEXT("Vlag2"),P.X,P.Y,Top,Deg(Yaw)+90.,3,-1,1.,1.2); },LastWall()); }
}

// Four bells, each before an opening of the tower. They swing when he comes to the door (IslandTown.cpp).
void FIslandBuilder::Belfry(const FVector& At,double Yaw)
{
    for(int s=0;s<4;s++) {
        const double A=Yaw+s*HALF_PI;
        auto* Pin=Part<USceneComponent>();
        Pin->SetRelativeLocation((At+FVector(FMath::Cos(A)*4.15,FMath::Sin(A)*4.15,23.8))*100.); Pin->SetRelativeRotation(FRotator(0.,wijkplan::Deg(A),0.));
        const auto Piece_=[&](Shape Type,int C,const FVector& Where,const FVector& Size) { Moving(Pin,Type,C,Where,Size)->SetCullDistance(40000.f); };
        Piece_(Cylinder,0x4a3524,{0.,0.,-.25},{.12,.12,.5});
        Piece_(Sphere,0xd9a52a,{0.,0.,-.95},{1.15,1.15,1.3});
        Piece_(Cylinder,0xd9a52a,{0.,0.,-1.45},{1.5,1.5,1.1});
        Piece_(Cylinder,0xb8861c,{0.,0.,-1.98},{1.8,1.8,.2});
        Piece_(Sphere,0x3a2c1c,{0.,0.,-2.2},{.4,.4,.5});
        auto& New=Pawn->Town.Bells.AddDefaulted_GetRef(); New.Pin=Pin; New.Yaw=wijkplan::Deg(A); New.Late=s*1.1;
    }
}

// The goods on the stalls: another market in the morning, in the afternoon and in the evening. `Stalls`: x, y and where it looks (radians).
void FIslandBuilder::Hours(const FVector2D& Mid,double Top,const TArray<FVector>& Stalls)
{
    Pawn->Town.Market=FVector(Mid,Top);
    static const double Times[3][2]={{6.,12.5},{12.5,17.5},{17.5,23.}};
    for(int Part_=0;Part_<3;Part_++) {
        auto* Root=Part<USceneComponent>();
        TMap<int,UInstancedStaticMeshComponent*> Rows;
        const auto Add=[&](Shape Type,int C,const FVector& At,const FVector& Size,bool bLit=true,double Turn=0.) {
            auto*& Row=Rows.FindOrAdd((int(Type)<<25)|C);
            if(!Row) {
                Row=Part<UInstancedStaticMeshComponent>(Root);
                Row->SetCollisionEnabled(ECollisionEnabled::NoCollision); Row->SetStaticMesh(Meshes[Type]); Row->SetMaterial(0,Color(C,bLit,true));
                Row->SetCastShadow(false); Row->SetAffectDynamicIndirectLighting(false); Row->SetCullDistances(14000,16000);
            }
            Row->AddInstance(FTransform(FRotator(0.,Turn,0.),At*100.,Size));
        };
        FRandomStream Dice(88+Part_);
        for(int k=0;k<Stalls.Num();k++) {
            const double A=Stalls[k].Z,H=wijkplan::Deg(A);
            const FVector2D Out=wijkplan::Dir(A),Side(-Out.Y,Out.X),Q(Stalls[k].X,Stalls[k].Y);
            const auto On=[&](double U,double V,double Up) { const FVector2D P=Q+Out*U+Side*V; return FVector(P.X,P.Y,Top+Up); };
            if(Part_==0) {
                // Buckets with flowers before the counter.
                static const int Bloom[]={0xe8362f,0xffc52e,0xff8fb8,0xf4f1e8,0x8a5ad0,0xff8a3c};
                for(int j=0;j<4;j++) {
                    const double V=-.84+j*.56; const int C=Bloom[(k+j*2)%6];
                    Add(Cylinder,0x7f8a8e,On(.86,V,.17),{.3,.3,.34});
                    for(int n=0;n<4;n++) Add(Sphere,C,On(.86+Dice.FRandRange(-.12f,.12f),V+Dice.FRandRange(-.13f,.13f),.46+Dice.FRandRange(0.f,.16f)),FVector(.17));
                }
            } else if(Part_==1) {
                // Crates of fruit, and a bunch of balloons above every third stall.
                static const int Fruit[]={0xff8a1c,0xd8262a,0x8cc63f,0xffd23c};
                for(int j=0;j<3;j++) {
                    const double V=-.72+j*.72; const int C=Fruit[(k+j)%4];
                    Add(Box,0xa9793f,On(.84,V,.16),{.42,.62,.32},true,H);
                    for(int n=0;n<6;n++) Add(Sphere,C,On(.76+(n/3)*.17,V-.17+(n%3)*.17,.38),FVector(.17));
                }
                if(k%3==1) for(int n=0;n<9;n++) {
                    static const int Skins[]={0xe8362f,0x2f7fd0,0xffc52e,0x36b38a,0xff8fb8};
                    const double B=n*2.4,R=.16+.07*n; const FVector P=On(-.3+FMath::Cos(B)*R,FMath::Sin(B)*R,3.5+(n%4)*.33);
                    Add(Sphere,Skins[n%5],P,{.42,.42,.5}); Add(Cylinder,0xf4f4f0,(P+On(-.3,0.,2.35))*.5,{.015,.015,P.Z-Top-2.35});
                }
            } else {
                // Paper lanterns along the edge of the roof.
                static const int Glow[]={0xffb23c,0xff6a3c,0xffe08a,0xff8fb8};
                for(int j=0;j<5;j++) Add(Sphere,Glow[(k+j)%4],On(1.02,-.96+j*.48,1.86),{.24,.24,.28},false);
            }
        }
        auto& New=Pawn->Town.Hours.AddDefaulted_GetRef(); New.Root=Root; New.From=Times[Part_][0]; New.To=Times[Part_][1];
    }
}

// A balcony round the restaurant, 178 metres up, with a glass lift on the outside of the tower.
void FIslandBuilder::Gallery(double X,double Y)
{
    constexpr double Deck_=181.5,Rim=24.4,Far=27.3; const double Low_=Ground+island::wijk::Level(X,Y+Far);                                    // the floor, the railing, and where the lift stops
    auto& G=Pawn->Game;
    // He stands on it: sixteen planks through the middle, like the spokes of a wheel, are as good as round.
    for(int k=0;k<16;k++) { Block B{X,Y,24.5,2.6,Deck_,Deck_-1.8}; B.deck=true; B.turn=k*PI/16.; G.walls.push_back(B); }
    // The railing, with an opening for the lift in the south and one for the diving board in the west.
    std::vector<Waypoint> Line;
    const auto Open=[](double A) { return FMath::Abs(FMath::FindDeltaAngleRadians(A,HALF_PI))<.062 || FMath::Abs(FMath::FindDeltaAngleRadians(A,PI))<.042; };
    FVector Last=FVector::ZeroVector;
    for(int k=0;k<=120;k++) {
        const double A=k*TWO_PI/120.; const FVector P(X+FMath::Cos(A)*Rim,Y+FMath::Sin(A)*Rim,Deck_);
        if(Open(A)) { if(Line.size()>1) WallAlong(G.walls,Line,.12,1.15,.4); Line.clear(); Last=FVector::ZeroVector; continue; }
        Line.push_back({P.X,P.Y,P.Z});
        if(k%2==0) Put(Cylinder,0xe4e7e8,P+FVector(0.,0.,.55),{.07,.07,1.1});
        if(!Last.IsZero()) for(double Up:{.35,.72,1.1}) Beam(Last+FVector(0.,0.,Up),P+FVector(0.,0.,Up),Up>1.?.09:.04,0xe4e7e8);
        Last=P;
    }
    if(Line.size()>1) WallAlong(G.walls,Line,.12,1.15,.4);
    // The landing of the lift, and its mast down to the ground.
    { const double Long=Far+1.4-Rim+1.; Put(Box,0xcacfd0,{X,Y+Rim-1.+Long*.5,Deck_-.12},{3.4,Long,.24}); Block B{X,Y+Rim-1.+Long*.5,1.7,Long*.5,Deck_,Deck_-.3}; B.deck=true; G.walls.push_back(B); }
    for(double E:{-1.,1.}) { Put(Box,0xe4e7e8,{X+E*1.62,Y+Far,Deck_+.55},{.08,2.9,1.1}); Wall(X+E*1.62,Y+Far,.16,2.9,Deck_+1.15); G.walls.back().low=Deck_-.2; }
    Put(Box,0xe4e7e8,{X,Y+Far+1.4,Deck_+.55},{3.3,.08,1.1}); Wall(X,Y+Far+1.45,3.4,.16,Deck_+1.15); G.walls.back().low=Deck_-.2;
    for(double E:{-1.,1.}) { Put(Box,0xe8462c,{X+E*1.95,Y+Far,(Low_+Deck_)*.5},{.34,.34,Deck_-Low_+3.}); Wall(X+E*1.95,Y+Far,.4,.4,Deck_); }
    for(int k=1;k<9;k++) { const double Z=Low_+k*(Deck_-Low_)/9.,R=5.8-k*.36; for(double E:{-1.,1.}) Beam({X+E*1.95,Y+Far,Z},{X+E*R*.5,Y+R,Z},.22,0xe4e7e8); Put(Box,0xe4e7e8,{X,Y+Far+.1,Z},{3.9,.16,.3}); }
    // The cabin: a floor, a roof and big panes with thin frames.
    auto* Cage=Part<USceneComponent>();
    Cage->SetRelativeLocation(Point(X,Y+Far,Low_+.2));
    const auto Bit=[&](Shape Type,int C,const FVector& At,const FVector& Size,bool bLit=true) { Moving(Cage,Type,C,At,Size,FRotator::ZeroRotator,bLit)->SetCullDistance(90000.f); };
    Bit(Box,0xf4f4f0,{0.,0.,-.06},{3.1,2.6,.12}); Bit(Box,0xe8462c,{0.,0.,2.85},{3.2,2.7,.22}); Bit(Cylinder,0xffe9b8,{0.,0.,2.72},{1.1,1.1,.06},false);
    for(double E:{-1.,1.}) for(double S:{-1.,1.}) Bit(Box,0xf4f4f0,{E*1.5,S*1.25,1.4},{.1,.1,2.8});
    for(double E:{-1.,1.}) Bit(Box,0xf4f4f0,{E*1.5,0.,1.},{.06,2.4,.07}); Bit(Box,0xf4f4f0,{0.,1.25,1.},{2.9,.06,.07});
    { Chute R{"torenlift",{{X,Y+Far,Low_+.2},{X,Y+Far,Deck_+.02}},{0.,Deck_-.18-Low_},13.,true,false}; G.chutes.push_back(std::move(R)); }
    auto& New=Pawn->Town.Cages.AddDefaulted_GetRef(); New.Body=Cage; New.Lift=FName(TEXT("torenlift")); New.At=FVector(X,Y+Far,Low_+.2); New.Up=Deck_-Low_-.2;
    Put(Cylinder,0xf4f1e8,{X,Y+Far,Low_+.1},{4.6,4.6,.2}); Put(Cylinder,0xffc52e,{X,Y+Far,Low_+.12},{3.9,3.9,.2});
    // A diving board: nothing below it but air, and his parachute.
    { Block B{X-Rim-1.6,Y,2.8,.75,Deck_,Deck_-.25}; B.deck=true; G.walls.push_back(B); Put(Box,0xffd23c,{X-Rim-1.6,Y,Deck_-.1},{5.6,1.5,.2}); for(int k=0;k<4;k++) Put(Box,0x20344b,{X-Rim+.4-k*1.25,Y,Deck_+.005},{.45,1.52,.02}); }
    // Telescopes and benches with their back to the glass.
    for(int k=0;k<6;k++) {
        const double A=.45+k*TWO_PI/6.; const FVector P(X+FMath::Cos(A)*(Rim-1.),Y+FMath::Sin(A)*(Rim-1.),Deck_);
        Put(Cylinder,0x39424c,P+FVector(0.,0.,.6),{.14,.14,1.2}); Put(Cylinder,0x2f7fd0,P+FVector(FMath::Cos(A)*.1,FMath::Sin(A)*.1,1.32),{.24,.24,.8},FRotator(84.,wijkplan::Deg(A),0.));
        Bar(P.X,P.Y,.2,.2,A,Deck_+1.5,Deck_-.2);
    }
}
