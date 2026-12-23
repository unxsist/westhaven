// The racetrack in the west: one smooth ribbon of asphalt, its kerbs, the grid with the lamps
// over it, pits, stands full of people, and the two small roads that came with the story.

// A strip of road that bends as smoothly as the line itself. Every rib lies square to the way
// it goes: how far out it reaches, how much it sinks there, and its colours.
struct FRib { FVector At; double Yaw; FLinearColor Coat; double Along; };
UProceduralMeshComponent* FIslandBuilder::Ribbon(const TArray<FRib>& Ribs,const TArray<FVector2D>& Profile,UMaterialInterface* Skin)
{
    TArray<FVector> P,N; TArray<int32> I; TArray<FVector2D> UV; TArray<FLinearColor> C;
    const int Wide=Profile.Num();
    for(int j=0;j<Ribs.Num();j++) {
        const FRib& R=Ribs[j];
        const FVector Side(-FMath::Sin(R.Yaw),FMath::Cos(R.Yaw),0.);
        const FVector Ahead=(Ribs[FMath::Min(j+1,Ribs.Num()-1)].At-Ribs[FMath::Max(j-1,0)].At).GetSafeNormal();
        const FVector Up=FVector::CrossProduct(Ahead,Side).GetSafeNormal();
        for(int k=0;k<Wide;k++) {
            P.Add((R.At+Side*Profile[k].X+FVector(0.,0.,Profile[k].Y))*100.);
            N.Add(Up.Z<0.?-Up:Up); UV.Add({Profile[k].X,R.Along}); C.Add(R.Coat);
            if(j && k) { const int A=P.Num()-1; I.Append({A-Wide-1,A,A-1,A-Wide-1,A-Wide,A}); }
        }
    }
    auto* Mesh=Part<UProceduralMeshComponent>();
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetCastShadow(false);
    Mesh->CreateMeshSection_LinearColor(0,P,I,N,UV,C,TArray<FProcMeshTangent>(),false,false);
    Mesh->SetMaterial(0,Skin);
    return Mesh;
}

void FIslandBuilder::Raceway()
{
    auto& G=Pawn->Game;
    const Loop& L=ArenaLoop(Arena::Grand);
    const int Count=int(L.points.size());
    constexpr double Half=TrackWidth*.5, Kerb=1.1;
    const auto Spot=[&](double Along,double Aside,double Up=0.) {
        const Loop::Point P=L.At(Along);
        return FVector(P.x-FMath::Sin(P.yaw)*Aside,P.y+FMath::Cos(P.yaw)*Aside,P.z+Up);
    };
    const auto Degrees=[&](double Along) { return FMath::RadiansToDegrees(L.At(Along).yaw); };

    // ---- The road. Kerbs where it bends, rubber where they drive.
    {
        TArray<FRib> Ribs;
        const auto Mean=[&](int i,int Reach) {
            double Sum=0.;
            for(int k=-Reach;k<=Reach;k++) Sum+=L.points[(i+k+Count*4)%Count].bend;
            return Sum/(2*Reach+1);
        };
        for(int j=0;j<=Count;j++) {
            const int i=j%Count;
            const auto& P=L.points[i];
            const double Near=Mean(i,3), Wide=Mean(i,12);
            const double Bend=FMath::SmoothStep(.0045,.0085,FMath::Abs(Near));
            // The inside of a bend always has a kerb, the outside where they run wide.
            const double Out=FMath::SmoothStep(.0045,.0085,FMath::Abs(Mean((i+Count-8)%Count,3)));
            const double Right=Near>0.?Bend:Out*.9, LeftSide=Near>0.?Out*.9:Bend;
            const double Line=FMath::Clamp(Wide*560.,-4.4,4.4);
            Ribs.Add({FVector(P.x,P.y,P.z+.075),P.yaw,FLinearColor(float(LeftSide),float(Right),float(.5+Line/15.),1.f),j==Count?L.length:j*L.step});
            if(j<Count) Mark(P.x,P.y,L.step*.5+1.,Half+Kerb+4.5,FMath::RadiansToDegrees(P.yaw),3);
            // Asphalt under the wheels too: without this they stood nine centimetres deep in it, and it gripped and dusted like grass.
            const auto& Next=L.points[(i+1)%Count];
            const FVector A(P.x,P.y,P.z), D=FVector(Next.x,Next.y,Next.z)-A;
            if(j<Count) Pawn->RoadDeck.Add(A+D*.5+FVector(0.,0.,.04),FVector(D.Size()+.6,2.*(Half+Kerb),.1),D.Rotation());
        }
        const TArray<FVector2D> Profile={{-Half-Kerb-3.4,-.7},{-Half-Kerb,-.02},{-Half-.12,.03},{-Half,.0},{0.,.02},{Half,.0},{Half+.12,.03},{Half+Kerb,-.02},{Half+Kerb+3.4,-.7}};
        constexpr int Piece=64;       // in parts, so that what lies behind him is not drawn
        for(int From=0;From<Count;From+=Piece) {
            TArray<FRib> Some;
            for(int j=From;j<=FMath::Min(Count,From+Piece);j++) Some.Add(Ribs[j]);
            Ribbon(Some,Profile,MaterialNamed(TEXT("Track")));
        }
    }

    // ---- The grid: a box for everybody, and the gantry with five red lamps.
    const double Z=Ground;
    for(int i=0;i<10;i++) {
        const double X=TrackStartX+(i%2?3.4:-3.4), Y=TrackStartY+4.+i*9.6;
        Put(Box,White,{X,Y,Z+.105},{2.6,.16,.02});
        for(double S:{-1.,1.}) Put(Box,White,{X+S*1.3,Y+1.1,Z+.105},{.16,2.3,.02});
    }
    {
        const double Y=TrackStartY-3.;
        RaceGate(TrackStartX,Y,Z,90.);
        for(int i=0;i<5;i++) {
            const FVector At(TrackStartX-2.4+i*1.2,Y+1.,Z+6.95);
            Pawn->StartLamps[i]=Moving(nullptr,Cylinder,0xff2412,At+FVector(0.,.05,0.),{.92,.92,.1},FRotator(0.,0.,90.),false);
            Pawn->GoLamps[i]=Moving(nullptr,Cylinder,0x2cff5a,At+FVector(0.,.06,0.),{.92,.92,.1},FRotator(0.,0.,90.),false);
            Pawn->StartLamps[i]->SetVisibility(false); Pawn->GoLamps[i]->SetVisibility(false);
        }
    }

    // ---- The pits: garages with coloured doors under a glass floor, the tower, and the yard behind.
    {
        const double X=at::racebaan.X(-2808.), Y=at::racebaan.Y(90.), Long=128.;
        Put(Box,Runway,{X-21.,Y+8.,Z-.16},{22.,Long+60.,.4});
        Put(Box,White,{X-30.4,Y+8.,Z+.05},{.18,Long+58.,.02});
        Pits(X-8.,Y,Z,180.,12,true);
        Mill(X-12.,Y,2.4,Long*.45,16,.1,EFigure::Crew,Random);
        // The tower, where the race is watched over.
        RacePost(X,Y-Long*.5-12.,Z,180.,1.);
        // Behind them the racing village: the homes of the teams along a street, and the square with the cup.
        DorpRace();
        Mill(X+13.,Y-20.,3.,68.,14,.3,EFigure::Town,Random); Mill(X+15.5,Y+140.,3.4,12.,6,.4,EFigure::Town,Random);
        // The podium beside the line, with the cup waiting.
        const double Wx=X-21.,Wy=Y-84.;
        RacePodium(Wx,Wy,Z,180.);
        if(auto* Cup=Piece(nullptr,TEXT("SM_Trophy"))) Cup->SetRelativeLocation(Point(Wx+.6,Wy,Z+1.5));
        Welcome(TEXT("RACEBAAN"),X+32.,TrackGateY,Z,0.,0xe13b3a,1.3);
    }
    Tribune(at::racebaan.X(-2868.5),at::racebaan.Y(132.),Z,0.,150.,0,0);
    Tribune(at::racebaan.X(-2868.5),at::racebaan.Y(-64.),Z,0.,110.,1,0);
    Tribune(at::racebaan.X(-2936.),at::racebaan.Y(666.),Z,-90.,84.,2,0);
    RaceScreen(at::racebaan.X(-2827.),at::racebaan.Y(-37.),Z,122.);

    // ---- Along the way: boards, arrows outside the bends, tyres, masts with lamps and flags.
    static const TCHAR* Words[]={TEXT("VROEM!"),TEXT("WESTHAVEN"),TEXT("PLANKGAS"),TEXT("BANDEN"),TEXT("TURBO"),TEXT("NOOR RACING")};
    const int Coat[]={0xe13b3a,0x2f7dff,0xf2c230,0x15191e,0x35b56a,0xff7a1a};
    const auto Free=[&](const FVector& At) { return At.X<at::racebaan.X(-2842.) && Roomy(At.X,At.Y,3.) && TrackDistance(At.X,At.Y)>Half+2.; };
    int Nth=0;
    for(double S=40.;S<L.length-120.;S+=26.) {
        const double Bend=L.At(S).bend;
        if(FMath::Abs(Bend)>.0025) continue;
        const double Side=Nth%2?1.:-1., Off=Side*(Half+Kerb+4.2);
        const FVector At=Spot(S,Off);
        if(!Free(At)) continue;
        const double Face=Degrees(S)+(Side>0.?-90.:90.), Low=Terrain(At.X,At.Y);
        const int W=Nth++%6;
        Weak(Brittle::Bench,[&]{
            Put(Box,Coat[W],{At.X,At.Y,Low+.8},{.2,12.,1.3},FRotator(0.,Face,0.));
            for(double E:{-1.,1.}) Put(Box,0x4a4f55,{At.X-FMath::Sin(FMath::DegreesToRadians(Face))*E*5.,At.Y+FMath::Cos(FMath::DegreesToRadians(Face))*E*5.,Low+.2},{.3,.16,.8},FRotator(0.,Face,0.));
        });
        const FVector Front=FVector(At.X,At.Y,Low+.8)+FRotator(0.,Face,0.).RotateVector(FVector(.12,0.,0.));
        Label(Words[W],Front,1.05,Face,W==2?0x15191e:White);
    }
    for(int i=0;i<Count;i++) {
        const double Bend=L.points[i].bend, Size=FMath::Abs(Bend), S=i*L.step;
        if(Size<.008) continue;
        const double Outside=Bend>0.?-1.:1.;
        if(i%3==0) {
            const FVector At=Spot(S,Outside*(Half+Kerb+5.4));
            if(Free(At)) G.AddProp(Toy::Tyre,At.X,At.Y,i*.7,1.5);
        }
        if(i%5==0) {
            // Red arrows that tell which way the road goes on.
            const FVector At=Spot(S,Outside*(Half+Kerb+8.6));
            if(!Free(At)) continue;
            const double Low=Terrain(At.X,At.Y), Face=Degrees(S)+(Outside>0.?-90.:90.)+Outside*38.;
            Weak(Brittle::Bench,[&]{
                Put(Box,Red,{At.X,At.Y,Low+2.1},{.2,5.2,1.9},FRotator(0.,Face,0.));
                for(double E:{-1.,1.}) Put(Cylinder,0x4a4f55,FVector(At.X,At.Y,Low+.7)+FRotator(0.,Face,0.).RotateVector(FVector(-.1,E*1.9,0.)),{.16,.16,2.4});
            });
            Label(Bend>0.?TEXT(">>>"):TEXT("<<<"),FVector(At.X,At.Y,Low+2.1)+FRotator(0.,Face,0.).RotateVector(FVector(.13,0.,0.)),2.1,Face);
        }
    }
    for(double S=90.;S<L.length-60.;S+=190.) {
        const double Side=FMath::Fmod(S,380.)<190.?1.:-1.;
        const FVector At=Spot(S,Side*(Half+15.));
        if(!Free(At)) continue;
        const double Low=Terrain(At.X,At.Y), Face=Degrees(S)+(Side>0.?-90.:90.);
        Centre(TEXT("building/prop_light_mast_1975_a"),At.X,At.Y,Low,Face,.8,true);
        const FVector Head=Spot(S,Side*(Half+14.12));       // right in front of its lamps
        Lantern({Head.X,Head.Y,Low+21.8},FLinearColor(.94f,.97f,1.f),15000.,1.2);
    }
    for(int i=0;i<16;i++) for(double S:{-1.,1.}) {
        const double X=TrackStartX+S*(Half+4.), Y=at::racebaan.Y(-118.+i*24.);
        if(S>0. && Y>at::racebaan.Y(0.)) continue;
        Weak(Brittle::Lamp,[&]{
            Put(Cylinder,0xe4e7e8,{X,Y,Z+3.},{.12,.12,6.});
            Put(Box,Coat[(i+(S>0.))%6],{X,Y+.75,Z+5.},{.05,1.4,1.9});
        });
    }
    // Pads that push him along on the straights, and something to find in the infield.
    for(double S:{500.,1390.,2420.,3330.}) { const Loop::Point P=L.At(S); G.AddPickup(Item::Pad,P.x,P.y,P.z,P.yaw); }
    { const double X=at::racebaan.X(-3256.),Y=at::racebaan.Y(-140.); G.AddPickup(Item::Star,X,Y,Terrain(X,Y)+1.4,0.); }

    // ---- The way in from the beach road, and the road to the lighthouse.
    const auto Lane=[&](std::initializer_list<FVector2D> Corners,double Wide,int Tint,bool Lines) {
        TArray<FVector2D> K(Corners);
        TArray<FVector> Path;
        for(int i=0;i+1<K.Num();i++) {
            const FVector2D A=K[FMath::Max(i-1,0)],B=K[i],C=K[i+1],D=K[FMath::Min(i+2,K.Num()-1)];
            const int Steps=FMath::Max(2,int((C-B).Size()/5.));
            for(int k=0;k<Steps+(i+2==K.Num());k++) {
                const double T=double(k)/Steps;
                const FVector2D Q=.5*(2.*B+(C-A)*T+(2.*A-5.*B+4.*C-D)*T*T+(3.*B-A-3.*C+D)*T*T*T);
                Path.Add({Q.X,Q.Y,Terrain(Q.X,Q.Y)+.06});
            }
        }
        Lay(Path,Wide,Tint,Lines);
    };
    Lane({{at::racebaan.X(-2772.),TrackGateY},{at::racebaan.X(-2808.),TrackGateY},{at::racebaan.X(-2846.),TrackGateY}},12.,Road,true);
    Lane({{-141.,236.},{-146.,316.},{-190.,372.},{-226.,384.}},8.,Road,true);
}
