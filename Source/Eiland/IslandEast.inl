// What only the new city has: towers round the water, white bridges, a street that flies over another one, squares with a view of the boats.
// The floor, the houses, the kerbs and the traffic lights are those of every town (IslandWest.inl).

// Round the harbour: a white railing with lamps and trees, jetties with boats, broad steps at both squares, and fountains in the water.
void FIslandBuilder::Harbour(const island::wijk::Canal& C)
{
    using namespace wijkplan;
    const Plan& Map=island::wijk::Of(InTown);
    FRandomStream Dice(772);
    constexpr int Steel=0xe8ecee,Timber=0x9a7a58,Pale=0xd8d2c4,Warm=0xc9bfae;
    const double Off=C.half+.28,Whole=Circuit(C,Off);
    const auto Rim=[&](double S,double More,FVector2D& Out) { Waypoint O; const Waypoint Q=island::wijk::Round(C,Off+More,S/Whole*Circuit(C,Off+More),&O); Out={O.x,O.y}; return FVector2D(Q.x,Q.y); };
    // Where the steps are: at the ends of the water, if it ends on land.
    struct FEnd { FVector2D Mid,Out; }; TArray<FEnd> Ends;
    for(int E=0;E<2;E++) {
        const Waypoint &A=E?C.line.back():C.line.front(),&B=E?C.line[C.line.size()-3]:C.line[2];
        const FVector2D Out=(FVector2D(A.x,A.y)-FVector2D(B.x,B.y)).GetSafeNormal(),Behind_=FVector2D(A.x,A.y)+Out*(C.half+3.);
        if(Ground+Level(Behind_.X,Behind_.Y)>1.) Ends.Add({{A.x,A.y},Out});
    }
    const auto Stairs=[&](const FVector2D& P) { for(const FEnd& E:Ends) { const FVector2D D=P-E.Mid; if((D|E.Out)>D.Size()*.42) return FVector2D::Distance(P,E.Mid)<C.half+3.; } return false; };
    // The jetties: far from the bridges, where the quay is low.
    TArray<double> Piers;
    // No wall, no railing: there the water runs out into the sea.
    const auto Wild=[&](const FVector2D& P,const FVector2D& Out) { return Ground+Level(P.X+Out.X*1.5,P.Y+Out.Y*1.5)<.6 || Terrain(P.X-Out.X*2.,P.Y-Out.Y*2.)>-1.; };
    if(C.half>10.) for(double S=72.;S<Whole-20.;S+=118.) {
        FVector2D Out; const FVector2D P=Rim(S,0.,Out);
        bool bFree=!Stairs(P) && !Wild(P,Out);
        for(const island::wijk::Bridge& B:Map.bridges) bFree&=FVector2D::Distance(P,{B.x,B.y})>46.;
        if(bFree) Piers.Add(S);
    }
    std::vector<Waypoint> Line;
    const auto Close=[&] { if(Line.size()>1) WallAlong(Pawn->Game.walls,Line,.12,1.05,.4); Line.clear(); };
    FVector Last=FVector::ZeroVector;
    const int Pieces=int(Whole/2.6);
    for(int k=0;k<=Pieces;k++) {
        const double S=Whole*k/Pieces;
        FVector2D Out; const FVector2D P=Rim(S,0.,Out);
        const double Z=Ground+Level(P.X,P.Y)+PathTop+.02;
        bool bGap=Clear(Map,P.X,P.Y,3.,false)<.15 || Stairs(P) || Wild(P,Out);
        for(double J:Piers) bGap|=FMath::Abs(S-J)<1.7;
        bGap|=QuayGate(P.X,P.Y);                                                 // a barge lies here with its gangway (IslandKade)
        if(bGap) { Close(); Last=FVector::ZeroVector; continue; }
        Line.push_back({P.X,P.Y,Z});
        const FVector Now(P.X,P.Y,Z);
        const double H=Deg(FMath::Atan2(Out.Y,Out.X));
        Put(Box,Steel,Now+FVector(0.,0.,.52),{.10,.06,1.06},FRotator(0.,H,0.));
        if(!Last.IsZero()) {
            for(double Up:{.34,.60,.84}) Beam(Last+FVector(0.,0.,Up),Now+FVector(0.,0.,Up),.03,0xaab4ba);
            Beam(Last+FVector(0.,0.,1.07),Now+FVector(0.,0.,1.07),.13,Timber,.06);
        }
        Last=Now;
        if(k%7==3) {
            FVector2D Skip; const FVector2D V=Rim(S,1.5,Skip);
            const double Up=Ground+Level(V.X,V.Y)+PathTop;
            if(k%14==3) { Wall(V.X,V.Y,.3,.3,Up+4.); Weak(Brittle::Lamp,[&]{
                // A slim white mast that leans over the water, with a light of its own.
                Beam({V.X,V.Y,Up},{V.X-Out.X*.7,V.Y-Out.Y*.7,Up+5.2},.13,Steel); Beam({V.X-Out.X*.7,V.Y-Out.Y*.7,Up+5.2},{V.X-Out.X*2.,V.Y-Out.Y*2.,Up+5.5},.10,Steel);
                Lantern({V.X-Out.X*1.7,V.Y-Out.Y*1.7,Up+5.3},FLinearColor(.95f,.92f,.86f),460.,.30); },LastWall()); }
            else if(k%28==10) { bDry=false; Palm(V.X,V.Y,Dice.FRandRange(.8f,1.15f)); }
            else StreetTree(V.X,V.Y,Up,Dice.FRandRange(6.,8.),Dice);
        }
        if(k%19==8) { FVector2D Skip; const FVector2D V=Rim(S,1.25,Skip); Loose(TEXT("Bank"),Brittle::Bench,V.X,V.Y,Ground+Level(V.X,V.Y)+PathTop,H+180.,.4,.6); }
    }
    Close();
    // Broad steps from the square to the water. He can sit there, walk into the water and climb out again.
    for(const FEnd& E:Ends) {
        const double Mid_=FMath::Atan2(E.Out.Y,E.Out.X);
        for(int R=0;R<8;R++) {
            const double Far=C.half+.35-.84*(R+.5),Arc=.206,Chord=2.*Far*FMath::Tan(Arc*.5)+.04;
            for(int k=-5;k<=5;k++) {
                const double A=Mid_+k*Arc; const FVector2D O=Dir(A),P=E.Mid+O*Far,Up=E.Mid+O*(C.half+1.);
                const double Top=Ground+Level(Up.X,Up.Y)+PathTop-.375*(R+1);
                const int Tint=(R*3+k+40)%11==0?0xf2c230:(R*5+k*3+60)%13==0?0x38b6a8:R%2?Warm:Pale;
                Put(Box,Tint,{P.X,P.Y,(Top-2.6)*.5},{.86,Chord,Top+2.6},FRotator(0.,Deg(A),0.));
                Block B{P.X,P.Y,.43,Chord*.5,Top,-2.6}; B.turn=A; B.deck=true; Pawn->Game.walls.push_back(B);
            }
        }
        // At both sides of the steps the quay ends with a post.
        for(double S:{-1.,1.}) { const double A=Mid_+S*5.62*.206; const FVector2D P=E.Mid+Dir(A)*(C.half+.4); const double Z=Ground+Level(P.X,P.Y)+PathTop; Put(Box,Steel,{P.X,P.Y,Z+.6},{.5,.5,1.5},FRotator(0.,Deg(A),0.)); Bar(P.X,P.Y,.25,.25,A,Z+1.3); Lantern({P.X,P.Y,Z+1.5},FLinearColor(1.f,.82f,.56f),240.,.26); }
    }
    // Jetties: down a few steps, and there are the boats.
    static const TCHAR* Moored[]={TEXT("ship/ship_launch_1880_a"),TEXT("prop/prop_life_rowboat"),TEXT("ship/ship_narrowboat_1850_a"),TEXT("prop/prop_life_punt")};
    int Nth=0;
    for(double J:Piers) {
        FVector2D Out; const FVector2D P=Rim(J,0.,Out);
        const FVector2D In=-Out,Side(-Out.Y,Out.X);
        const double A=FMath::Atan2(In.Y,In.X),H=Deg(A),High=Ground+Level(P.X,P.Y)+PathTop;
        const int Steps=FMath::CeilToInt((High-.72)/.4);
        const auto Floor_=[&](double U0,double U1,double Half,double Top,double Low,int Tint) {
            const FVector2D M=P+In*((U0+U1)*.5);
            Put(Box,Tint,{M.X,M.Y,(Top+Low)*.5},{U1-U0,2.*Half,Top-Low},FRotator(0.,H,0.));
            Block B{M.X,M.Y,(U1-U0)*.5,Half,Top,Low}; B.turn=A; B.deck=true; Pawn->Game.walls.push_back(B);
        };
        for(int k=0;k<Steps;k++) Floor_(.1+k*.46,.1+(k+1)*.46+.02,1.45,High-(High-.72)*(k+1)/Steps,-1.,k%2?Warm:Pale);
        const double From=.1+Steps*.46,To=9.6;
        Floor_(From,To,1.2,.72,.46,Timber);
        for(double U=From+.3;U<To;U+=.62) { const FVector2D M=P+In*U; Put(Box,0x7e6248,{M.X,M.Y,.725},{.05,2.38,.012},FRotator(0.,H,0.)); }
        for(double U:{From+.2,(From+To)*.5,To-.2}) for(double S:{-1.,1.}) { const FVector2D M=P+In*U+Side*(S*1.24); Put(Cylinder,0x5d4a38,{M.X,M.Y,.2},{.24,.24,2.6}); Put(Sphere,White,{M.X,M.Y,1.5},FVector(.26)); Wall(M.X,M.Y,.22,.22,1.5); }
        Lantern({(P+In*To).X,(P+In*To).Y,1.4},FLinearColor(1.f,.78f,.48f),260.,.24);
        for(double S:{-1.,1.}) {
            const TCHAR* Id=Moored[(Nth*3+(S>0.?1:0))%4]; Nth+=S>0.;
            const FVector2D Size=Footprint(Id); if(Size.X<.1) continue;
            const double Long_=FMath::Max(Size.X,Size.Y),Broad=FMath::Min(Size.X,Size.Y);
            // Beside the jetty, along the quay.
            const FVector2D M=P+In*(From+1.+Broad*.5)+Side*(S*(1.7+Long_*.5));
            if(FMath::Abs(C.half-Canalside(Map,M.X,M.Y,60.))<0.) continue;
            const double Turn=FMath::Atan2(Side.Y,Side.X);
            Centre(Id,M.X,M.Y,-.25,Deg(Turn)+(Size.Y>Size.X?0.:90.),1.,false);
            Bar(M.X,M.Y,Long_*.5,Broad*.5,Turn,.95,-1.);
        }
    }
    // In the middle of the water, between the bridges: spouts as high as a house, that rise when he comes along.
    const double Run=C.run.back();
    if(C.half>10.) for(double F:{.10,.19,.335,.42,.58,.665,.81,.90}) {
        size_t k=1; while(k+1<C.run.size() && C.run[k]<F*Run) k++;
        const Waypoint &Q=C.line[k],&W=C.line[k-1];
        const double A=FMath::Atan2(Q.y-W.y,Q.x-W.x);
        bool bBridge=false; for(const island::wijk::Bridge& B:Map.bridges) bBridge|=FVector2D::Distance({Q.x,Q.y},{B.x,B.y})<34.;
        if(bBridge || !Planned(Q.x,Q.y)) continue;
        auto& New=Pawn->Town.Spouts.AddDefaulted_GetRef();
        New.At={Q.x,Q.y,.0}; New.Reach=58.; New.Tall=4.2;
        for(int j=0;j<9;j++) {
            const FVector Foot_=New.At+FVector(FMath::Cos(A)*(j-4)*2.1,FMath::Sin(A)*(j-4)*2.1,0.);
            New.Jets.Add(Straal(Foot_,26000.f)); New.Feet.Add(Foot_);
        }
    }
    // Halfway along the widest water: a rubber duck as big as a house. It looks where he is and quacks at him (IslandTown.cpp).
    if(C.half>10.) {
        size_t k=1; while(k+1<C.run.size() && C.run[k]<.5*Run) k++;
        for(bool bClose=true;bClose && k+4<C.line.size();) { bClose=false; for(const island::wijk::Bridge& B:Map.bridges) bClose|=FVector2D::Distance({C.line[k].x,C.line[k].y},{B.x,B.y})<30.; if(bClose) k++; }
        const Waypoint& Q=C.line[k];
        if(auto* Mesh=Piece(nullptr,TEXT("SM_Duck"))) {
            Mesh->SetRelativeLocation(FVector(Q.x,Q.y,-1.1)*100.); Mesh->SetRelativeScale3D(FVector(3.9)); Mesh->SetCullDistance(90000.f);
            auto& New=Pawn->Town.Giants.AddDefaulted_GetRef(); New.Mesh=Mesh; New.At={Q.x,Q.y,-1.1}; New.Yaw=180.;
            for(double A:{0.,PI*.25}) Bar(Q.x,Q.y,2.75,2.75,A,5.2,-1.4);
        }
    }
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_WIJK harbour: %d jetties, %d pieces of railing"),Piers.Num(),Pieces);
}

// A white bridge of our own time: a slim deck, on each side an arch that leans out with cables down to it, and one pier in the water.
void FIslandBuilder::HarbourBridge(double Half,double Reach,int Street_,double Run)
{
    using namespace wijkplan;
    const island::wijk::Street& S=island::wijk::Of(InTown).streets[size_t(Street_)];
    constexpr int Steel=0xf1f3f3,Under=0xb9c1c6; constexpr int Pieces=20;
    const double Span=Reach+1.;
    const auto On=[&](double U,double V,double Up) { const FPlace P=Beside(S,Run+U,V); return FVector(P.At.X,P.At.Y,Ground+S.At(Run+U).z+Up); };
    // Where the railway flies over (Stadsboog), the arches stay below its deck: the train came straight through them.
    double Rise=9.6;
    for(double E:{-1.,1.}) for(int k=1;k<40;k++) for(double Out:{0.,.6,1.3}) {
        const double U=-Span+Span*k/20.; const FVector P=On(U,E*(Half+Out),0.); double Along=0.,Side=0.,Rails=0.;
        if(island::RailNear(P.X,P.Y,4.6,Along,Side,Rails)) Rise=FMath::Min(Rise,FMath::Max(1.6,(Rails-3.-P.Z-.4)/(1.-FMath::Square(U/Span))));
    }
    for(int k=0;k<Pieces;k++) {
        const double U0=-Span+2.*Span*k/Pieces,U1=-Span+2.*Span*(k+1)/Pieces,Thick=.62+.5*FMath::Square((U0+U1)*.5/Span);
        Beam(On(U0,0.,-.10-Thick*.5),On(U1,0.,-.10-Thick*.5),2.*Half-.5,Under,Thick);
        for(double E:{-1.,1.}) {
            Beam(On(U0,E*(Half-.12),-.28),On(U1,E*(Half-.12),-.28),.30,Steel,1.1);                                  // the white edge
            // The arch, and a cable from it to the deck.
            const auto High=[&](double U) { return .4+Rise*(1.-FMath::Square(U/Span)); };
            const auto Lean=[&](double U) { return Half+.05+.12*High(U); };
            Beam(On(U0,E*Lean(U0),High(U0)),On(U1,E*Lean(U1),High(U1)),.55,Steel,.7);
            if(k>1) Beam(On(U0,E*(Half-.05),.2),On(U0,E*Lean(U0),High(U0)),.055,0xcfd8dd);
            // The railing.
            Beam(On(U0,E*(Half-.2),1.12),On(U1,E*(Half-.2),1.12),.12,0x9a7a58,.06);
            for(double Up:{.42,.66,.88}) Beam(On(U0,E*(Half-.2),Up),On(U1,E*(Half-.2),Up),.03,0xaab4ba);
            for(double T:{0.,.5}) { const FVector P=On(FMath::Lerp(U0,U1,T),E*(Half-.2),.62); Put(Box,Steel,P,{.07,.07,1.05},FRotator(0.,Deg(S.Yaw(Run+U0)),0.)); }
            if(k%4==2) Lantern(On(U0,E*(Half-.3),.5),k%8==2?FLinearColor(.45f,.80f,1.f):FLinearColor(1.f,.62f,.85f),300.,.16);
        }
    }
    for(double E:{-1.,1.}) {
        std::vector<Waypoint> Line;
        for(int k=0;k<=12;k++) { const FVector P=On(-Span+2.*Span*k/12.,E*(Half-.2),WalkTop); Line.push_back({P.X,P.Y,P.Z}); }
        WallAlong(Pawn->Game.walls,Line,.18,1.,1.4);
        for(double End:{-1.,1.}) {
            const FVector P=On(End*(Span+.1),E*(Half+.25),0.);
            const double A=S.Yaw(Run+End*Span);
            Put(Box,Steel,P+FVector(0.,0.,-.9),{2.,1.3,3.6},FRotator(0.,Deg(A),0.)); Bar(P.X,P.Y,1.,.65,A,P.Z+.9,P.Z-3.);
        }
    }
    // The pier in the middle: the boats pass on both sides of it.
    const FVector M=On(0.,0.,0.); const double A=S.Yaw(Run),Top=M.Z-.72;
    Put(Box,Steel,{M.X,M.Y,(Top-3.)*.5},{1.5,2.*Half-6.,Top+3.},FRotator(0.,Deg(A),0.)); Bar(M.X,M.Y,.75,Half-3.,A,Top,-3.);
    for(double E:{-1.,1.}) { const FVector P=On(0.,E*(Half-3.),0.); Put(Cylinder,Steel,{P.X,P.Y,(Top-3.)*.5},{1.5,1.5,Top+3.}); }
}

// The street that flies over the boulevard: a slim deck on round pillars, with a white edge that carries a line of light.
void FIslandBuilder::Skyway(const island::wijk::Flyover& F)
{
    using namespace wijkplan;
    const island::wijk::Street& S=island::wijk::Of(InTown).streets[size_t(F.street)];
    constexpr int Steel=0xf1f3f3,Under=0xb9c1c6;
    const double Half=S.half+S.walk,From=F.from+2.,To=F.to-2.,Top=Ground+F.z;
    const int Pieces=FMath::CeilToInt((To-From)/4.);
    const auto On=[&](double Run,double V,double Z) { const FPlace P=Beside(S,Run,V); return FVector(P.At.X,P.At.Y,Z); };
    for(int k=0;k<Pieces;k++) {
        const double R0=FMath::Lerp(From,To,double(k)/Pieces),R1=FMath::Lerp(From,To,double(k+1)/Pieces),Mid=(R0+R1)*.5,A=S.Yaw(Mid);
        Beam(On(R0,0.,Top-.42),On(R1,0.,Top-.42),2.*Half-1.2,Under,.72);
        Beam(On(R0,0.,Top-.95),On(R1,0.,Top-.95),2.*Half-9.,Under,.5);
        const FVector M=On(Mid,0.,0.);
        // One flat stone to drive on for every piece; the pavements lie a kerb higher.
        const double Long=(R1-R0)*.5+.35;
        Block Deck_{M.X,M.Y,Long,Half,Top+RoadTop,Top-1.1}; Deck_.turn=A; Deck_.deck=true; Pawn->Game.walls.push_back(Deck_);
        for(double E:{-1.,1.}) {
            Beam(On(R0,E*(Half-.1),Top-.2),On(R1,E*(Half-.1),Top-.2),.34,Steel,1.05);
            Beam(On(R0,E*(Half+.08),Top-.42),On(R1,E*(Half+.08),Top-.42),.04,k%2?0x5fd0ff:0xffd36a,.10);
            Beam(On(R0,E*(Half-.12),Top+1.2),On(R1,E*(Half-.12),Top+1.2),.11,Steel,.08);
            for(double Up:{.5,.74,.98}) Beam(On(R0,E*(Half-.12),Top+Up),On(R1,E*(Half-.12),Top+Up),.03,0xaab4ba);
            for(double T:{.0,.5}) { const FVector P=On(FMath::Lerp(R0,R1,T),E*(Half-.12),Top+.7); Put(Box,Steel,P,{.07,.07,1.05},FRotator(0.,Deg(A),0.)); }
            if(k%4==1) { const FVector P=On(Mid,E*(Half-.45),0.); Wall(P.X,P.Y,.3,.3,Top+4.); Pawn->Game.walls.back().low=Top; Weak(Brittle::Lamp,[&]{ const FVector Q=On(Mid,E*(Half-2.6),Top+7.4); Put(Cylinder,Steel,{P.X,P.Y,Top+3.7},{.15,.15,7.2}); Beam({P.X,P.Y,Top+7.2},Q,.1,Steel); Lantern(Q-FVector(0.,0.,.1),FLinearColor(.95f,.94f,.9f),560.,.34); },LastWall()); }
        }
    }
    for(double E:{-1.,1.}) {
        std::vector<Waypoint> Line;
        for(int k=0;k<=Pieces;k++) { const FVector P=On(FMath::Lerp(From,To,double(k)/Pieces),E*(Half-.12),Top+WalkTop); Line.push_back({P.X,P.Y,P.Z}); }
        WallAlong(Pawn->Game.walls,Line,.16,1.1,1.4);
    }
    // The pillars: in pairs, beside the pavements of the boulevard; and where the land takes over again, a wall in the slope.
    for(double Side:{-1.,1.}) {
        for(double Off:{17.6,33.}) for(double E:{-1.,1.}) {
            const FVector P=On(F.s+Side*Off,E*(Half-3.4),0.);
            const double Foot_=Ground+Level(P.X,P.Y)-.4;
            if(Foot_>Top-2.2 || Driven(P.X,P.Y)) continue;
            Put(Cylinder,Steel,{P.X,P.Y,(Foot_+Top-1.)*.5},{1.3,1.3,Top-1.-Foot_}); Put(Cone,Steel,{P.X,P.Y,Top-1.7},{3.,3.,1.5},FRotator(180.,0.,0.));
            Bar(P.X,P.Y,.6,.6,S.Yaw(F.s),Top-1.); Bar(P.X,P.Y,.6,.6,S.Yaw(F.s)+PI/4.,Top-1.);
            Pawn->Galas.Add({FVector(P.X+Side*1.6,P.Y,Foot_+1.),E>0.?FLinearColor(.45f,.78f,1.f):FLinearColor(1.f,.62f,.82f),1700.f,20.f,0});
        }
    }
}

// The great roundabout at the foot of the towers: a pool with a golden star over it, and a ring of water that leaps when he drives round.
void FIslandBuilder::StarFountain(double X,double Y,double Z,double Ring_)
{
    using namespace wijkplan;
    constexpr int Gold=0xf2c230,Pale=0xe6e2d6;
    const double Low=Z+.35,R=FMath::Min(9.2,Ring_-6.);
    constexpr int Sides=24;
    for(int k=0;k<Sides;k++) {
        const double A=k*2.*PI/Sides,Long=2.*R*FMath::Tan(PI/Sides); const FVector2D P=FVector2D(X,Y)+Dir(A)*R;
        Put(Box,k%2?Pale:0xd2cbba,{P.X,P.Y,Low+.25},{.7,Long+.06,1.9},FRotator(0.,Deg(A),0.)); Bar(P.X,P.Y,.35,Long*.5,A,Low+1.2);
    }
    Put(Cylinder,0x3f9fd6,{X,Y,Low+.42},{2.*R-.4,2.*R-.4,1.});
    // The star: five points, twice, across each other, on a slim white foot.
    const double Heart=Low+9.6;
    Put(Cylinder,Pale,{X,Y,Low+1.4},{2.4,2.4,2.4}); Put(Cone,White,{X,Y,Low+4.8},{1.6,1.6,5.4}); Bar(X,Y,1.2,1.2,0.,Low+5.);
    for(double Face:{0.,90.}) {
        const FVector2D Across=Dir(FMath::DegreesToRadians(Face+20.));
        const auto Tip=[&](int k) { const double A=HALF_PI+k*PI/5.,Far=k%2?2.05:4.9; return FVector(X+Across.X*FMath::Cos(A)*Far,Y+Across.Y*FMath::Cos(A)*Far,Heart+FMath::Sin(A)*Far); };
        for(int k=0;k<10;k++) { Beam(Tip(k),Tip(k+1),.42,Gold); if(k%2==0) { Beam({X,Y,Heart},Tip(k),.24,Gold); Put(Sphere,0xfff2c4,Tip(k),FVector(.62),FRotator::ZeroRotator,false); Lantern(Tip(k),FLinearColor(1.f,.82f,.42f),420.,.0); } }
    }
    Pawn->Game.walls.push_back({X,Y,1.8,1.8,Heart+4.6,Heart-3.8});
    for(int k=0;k<4;k++) Pawn->Galas.Add({FVector(X+FMath::Cos(k*HALF_PI+.4)*6.,Y+FMath::Sin(k*HALF_PI+.4)*6.,Low+1.),k%2?FLinearColor(1.f,.82f,.5f):FLinearColor(.45f,.80f,1.f),2600.f,26.f,0});
    auto& New=Pawn->Town.Spouts.AddDefaulted_GetRef();
    New.At={X,Y,Low+.9}; New.Reach=42.; New.Tall=2.3;
    for(int k=0;k<16;k++) {
        const FVector Foot_=New.At+FVector(Dir(k*PI/8.)*(R-2.4),0.);
        New.Jets.Add(Straal(Foot_,26000.f)); New.Feet.Add(Foot_);
    }
    // Flowers round the edge, in the colours of the rainbow.
    for(int k=0;k<30;k++) { const FVector2D P=FVector2D(X,Y)+Dir(k*PI/15.)*(Ring_-2.6); if(auto* Bed_=Stock(k%2?TEXT("nature/flowers_patch_a"):TEXT("nature/flowers_patch_b")).Group) Bed_->AddInstance(FTransform(FRotator(0.,k*47.,0.),FVector(P.X,P.Y,Z-.02)*100.)); }
    Tops.Add(FTop{{X,Y,Heart+5.},1.,false});
}

// A square of a town, dressed after what it is for. Everything keeps to the shape the square happens to have.
void FIslandBuilder::Plaza(const island::wijk::Patch& F)
{
    using namespace wijkplan;
    const double Top=Ground+F.z+SquareTop+.01;
    const FVector2D Mid(F.x,F.y);
    const auto Is=[&](const char* Name) { return !FCStringAnsi::Strcmp(F.name,Name); };
    FRandomStream Dice(6161+int(FMath::Abs(F.x)));
    const auto Fits=[&](const FVector2D& P,double R) { for(int k=0;k<8;k++) if(!island::wijk::Inside(F.edge,P.X+R*FMath::Cos(k*PI/4.),P.Y+R*FMath::Sin(k*PI/4.))) return false; return !stad::Kept(P.X,P.Y,R) && !Driven(P.X,P.Y); };
    double Round=1.e9; for(int k=0;k<24;k++) Round=FMath::Min(Round,Reach(F,k*PI/12.));
    const bool bChurch=Is("Kerkplein"),bFish=Is("Vismarkt"),bCastle=Is("Burchtplein"),bWater=Is("Waterplein"),bPort=Is("Havenplein");
    // The heart: water to run through, a statue, or nets that dry in the wind.
    if(bWater || bPort) { if(Fits(Mid,4.5)) { Stad(TEXT("Fontein"),Mid.X,Mid.Y,Top,0.); Fountain({Mid.X,Mid.Y,Top+.06},0.); } }
    else if(bChurch) { if(Fits(Mid,5.)) { Centre(TEXT("building/park_1890_bandstand_a"),Mid.X,Mid.Y,Top,0.); Lantern({Mid.X,Mid.Y,Top+4.},FLinearColor(1.f,.78f,.5f),700.,.3); } }
    else if(!bFish && !bCastle && Fits(Mid,2.)) { Stad(*FString::Printf(TEXT("Beeld%02d"),bWestern?7:14),Mid.X,Mid.Y,Top,90.,-1,-1,1.,2.); Wall(Mid.X,Mid.Y,1.8,1.8,Top+3.); }
    if(bFish) {
        // Two rows of stalls under striped roofs, with the boats behind them.
        TArray<FVector> Stalls;
        for(int k=0;k<8;k++) { const double A=k*PI/4.+.3; const FVector2D P=Mid+Dir(A)*FMath::Min(15.,Reach(F,A)-5.); if(!Fits(P,1.9)) continue; Loose(*FString::Printf(TEXT("Kraam%d"),k%4+1),Brittle::Stall,P.X,P.Y,Top,Deg(A)+180.,1.,2.4); Stalls.Add({P.X,P.Y,A+PI}); }
        for(int k=0;k<5;k++) { const double A=k*1.25; const FVector2D P=Mid+Dir(A)*(Reach(F,A)-2.2); if(Fits(P,1.)) Loose(k%2?TEXT("Bak"):TEXT("Bloemkuip"),Brittle::Bollard,P.X,P.Y,Top,Deg(A),.7,1.); }
    }
    if(bWater) { const FVector2D P=Mid+Dir(-.9)*15.; if(Fits(P,3.6)) Trampoline(P,Top+.02,0.); }
    if(bCastle && Fits(Mid,7.)) GiantChess(Mid,Top);
    // Round it: trees, benches, lamps, and where it is broad enough terraces.
    for(int k=0;k<20;k++) {
        const double A=k*PI/10.+.1,R=Reach(F,A);
        const FVector2D P=Mid+Dir(A)*(R-2.2);
        if(k%4==0) { if(Fits(P,.6)) { Wall(P.X,P.Y,.3,.3,Top+4.); Weak(Brittle::Lamp,[&]{ if(bWestern) { Stad(TEXT("Lantaarn"),P.X,P.Y,Top,Deg(A)+180.); Lantern({P.X,P.Y,Top+4.8},FLinearColor(1.f,.74f,.42f),460.,.3); } else { Put(Cylinder,0xe8ecee,{P.X,P.Y,Top+2.7},{.14,.14,5.4}); Put(Sphere,0xfff0d0,{P.X,P.Y,Top+5.5},FVector(.5),FRotator::ZeroRotator,false); Lantern({P.X,P.Y,Top+5.4},FLinearColor(1.f,.9f,.74f),460.,.3); } },LastWall()); } }
        else if(k%4==2) { if(Fits(P,1.3)) StreetTree(P.X,P.Y,Top,Dice.FRandRange(6.,8.4),Dice); }
        else if(k%4==1 && R>18.) { const FVector2D Q=Mid+Dir(A)*(R-5.); if(Fits(Q,2.6)) Loose(*FString::Printf(TEXT("Terras%d"),1+k%3),Brittle::Parasol,Q.X,Q.Y,Top,Deg(A)+180.); }
        else if(Fits(P,1.)) Loose(TEXT("Bank"),Brittle::Bench,P.X,P.Y,Top,Deg(A)+180.,.4,.6);
    }
    // The ice stall has a cone of eleven metres on its roof: it goes where the deck of the high station leaves room for that, else it stands nowhere.
    double Turn=2.9; const auto At=[&] { return Mid+Dir(Turn)*FMath::Min(14.,Round-3.); };
    const auto Roomy=[&] { return !bPort || island::RailCeiling(At().X,At().Y,3.4)>Top+11.2; };
    if(bPort) for(int k=0;k<24 && !(Roomy() && Fits(At(),2.));k++) Turn+=PI/12.;
    if(bWater || bPort || bChurch) { const FVector2D P=At(); if(Roomy() && Fits(P,2.)) Loose(bPort?TEXT("IJskiosk"):TEXT("Kiosk"),Brittle::Stall,P.X,P.Y,Top,Deg(Turn)+180.,1.6,2.6); }
}
