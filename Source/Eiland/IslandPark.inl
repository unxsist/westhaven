// The fair as it stands there: De Draak with its hill, its cave and its station, seven other rides, stalls, lamps and paving.
// The models come from Tools/park (Art/Park, imported to /Game/Park). Where a ride stands and how it moves is in IslandPark.h;
// IslandParkShow.cpp moves what moves. Everything here stands on fixed places, and draws from no dice of anybody else.

void FIslandBuilder::Fairground()
{
    using namespace island;
    using P=Park;
    constexpr double Z=P::Ground;
    const FRandomStream Kept=Random;            // the trees of the rest of the world keep their places
    auto& Fair=Pawn->Fair;
    auto& Walls=Pawn->Game.walls;
    const TCHAR* Kit=TEXT("Park");
    const auto Glow=[&](double X,double Y,double High,const FLinearColor& Tint,float Power,float Wide,int Beat) { Pawn->Galas.Add({FVector(X,Y,High),Tint,Power,Wide,Beat}); };
    const FLinearColor Warm(1.f,.70f,.40f),Pink(1.f,.38f,.55f),Mint(.35f,1.f,.75f),Lilac(.65f,.45f,1.f);
    // What stands still and what moves. What moves leaves the slow kind of light alone.
    const auto Stand=[&](const TCHAR* Name,double X,double Y,double High,double Heading=0.) { return KitPiece(nullptr,Kit,Name,FVector(X,Y,High),Heading); };
    const auto Mover=[&](const TCHAR* Name,bool bShadow=true,float Cull=0.f) -> UStaticMeshComponent* {
        auto* One=KitPiece(nullptr,Kit,Name,FVector::ZeroVector,0.);
        if(!One) return nullptr;
        One->bAffectDistanceFieldLighting=false; One->SetAffectDynamicIndirectLighting(false); One->SetAffectDistanceFieldLighting(false);
        One->SetCastShadow(bShadow);
        if(Cull>0.f) One->SetCullDistance(Cull*100.f);
        return One;
    };
    TMap<FString,UInstancedStaticMeshComponent*> Rows;
    const auto Row=[&](const TCHAR* Name,const FTransform& At,float Cull=0.f,bool bShadow=true) {
        auto*& Group=Rows.FindOrAdd(Name);
        if(!Group) { Group=KitRow(Kit,Name,Cull); if(Group) { Group->SetCastShadow(bShadow); if(!bShadow) Group->SetAffectDynamicIndirectLighting(false); } }
        if(Group) Group->AddInstance(At,false);
    };
    // What a car can knock over: the last one of that row, with the last wall. It stands up again by itself.
    const auto Loose=[&](const TCHAR* Name,Brittle Kind) { if(auto* Group=Rows.FindOrAdd(Name)) Pawn->Breakable(Group,Group->GetInstanceCount()-1,Kind,int(Walls.size())-1); };
    const auto Set=[&](const TCHAR* Name,double X,double Y,double High,double Heading,float Cull=0.f,bool bShadow=true) { Row(Name,FTransform(FRotator(0.,Heading,0.),FVector(X,Y,High)*100.),Cull,bShadow); };
    const auto Thin=[&](double X0,double Y0,double X1,double Y1,double Top,double Half=.12) {
        // Something long and narrow that he walks into: short blocks where it does not run along a side of the world.
        const double Long=FMath::Sqrt(FMath::Square(X1-X0)+FMath::Square(Y1-Y0));
        const bool Straight=FMath::Min(FMath::Abs(X1-X0),FMath::Abs(Y1-Y0))<.05;
        const int Parts=Straight?1:FMath::Max(1,FMath::CeilToInt(Long/.8));
        for(int i=0;i<Parts;i++) {
            const double A=(i+.5)/Parts;
            Walls.push_back({FMath::Lerp(X0,X1,A),FMath::Lerp(Y0,Y1,A),FMath::Abs(X1-X0)*.5/Parts+Half,FMath::Abs(Y1-Y0)*.5/Parts+Half,Top});
        }
    };
    const auto Fence=[&](double X0,double Y0,double X1,double Y1,double High=island::Park::Ground) {
        const double Long=FMath::Sqrt(FMath::Square(X1-X0)+FMath::Square(Y1-Y0)),Turn=FMath::RadiansToDegrees(FMath::Atan2(Y1-Y0,X1-X0));
        const int Parts=FMath::Max(1,FMath::RoundToInt(Long*.5));
        for(int i=0;i<Parts;i++) Row(TEXT("Fence"),FTransform(FRotator(0.,Turn,0.),FVector(FMath::Lerp(X0,X1,double(i)/Parts),FMath::Lerp(Y0,Y1,double(i)/Parts),High)*100.,FVector(Long/(2.*Parts),1.,1.)),260.f);
        Thin(X0,Y0,X1,Y1,High+1.05);
    };
    // A round fence with one way in, under an arch with lamps.
    const auto Ring=[&](double X,double Y,double R,double Gate) {
        const double Open=1.15/R; const int Parts=FMath::RoundToInt((2.*PI-2.*Open)*R*.5);
        for(int i=0;i<Parts;i++) {
            const double A=Gate+Open+(2.*PI-2.*Open)*i/Parts,B=Gate+Open+(2.*PI-2.*Open)*(i+1)/Parts;
            Fence(X+R*FMath::Cos(A),Y+R*FMath::Sin(A),X+R*FMath::Cos(B),Y+R*FMath::Sin(B));
        }
        Set(TEXT("Arch"),X+R*FMath::Cos(Gate),Y+R*FMath::Sin(Gate),Z,FMath::RadiansToDegrees(Gate),400.f);
    };

    // ---- The ground. A slab under the paving keeps the land below it and the plants off it.
    Stand(TEXT("Square"),at::KX(-601.),at::KY(99.),Z+.004);          // not in the plane of the cobbles
    Put(Box,0x857c6d,{at::KX(-608.),at::KY(94.),2.90},{127.,87.,.18}); Put(Box,0x857c6d,{at::KX(-611.),at::KY(145.),2.90},{42.,14.,.18});
    Put(Box,0x857c6d,{at::KX(-601.),at::KY(55.),2.90},{16.,12.,.18});
    Pawn->RoadDeck.Add({at::KX(-608.),at::KY(94.),2.93},{127.,87.,.18},FRotator::ZeroRotator);

    // ---- The way in.
    Stand(TEXT("Gate"),P::GateX,P::GateY,Z);
    for(double S:{-1.,1.}) { Walls.push_back({P::GateX+S*6.6,P::GateY,1.75,1.75,Z+11.}); Walls.push_back({P::GateX+S*10.35,P::GateY,2.4,1.1,Z+3.2}); Glow(P::GateX+S*3.4,P::GateY-8.,Z+6.,Warm,240.f,22.f,0); }
    Fence(at::KX(-671.),at::KY(67.),at::KX(-614.),at::KY(67.)); Fence(at::KX(-588.),at::KY(67.),at::KX(-546.),at::KY(67.));
    for(double X=at::KX(-668.);X<at::KX(-615.);X+=2.1) if(FMath::Abs(X-P::SwingX)>9.) Set(TEXT("Hedge"),X,at::KY(66.2),Z,0.,220.f);
    for(double X=at::KX(-587.);X<at::KX(-547.);X+=2.1) Set(TEXT("Hedge"),X,at::KY(66.2),Z,0.,220.f);

    // ---- The carousel.
    Stand(TEXT("CarouselBase"),P::HorseX,P::HorseY,Z);
    Fair.Turn=Mover(TEXT("CarouselTurn")); if(Fair.Turn) Fair.Turn->SetRelativeLocation(Point(P::HorseX,P::HorseY,Z));
    static const TCHAR* Ponies[]={TEXT("HorseA"),TEXT("HorseB"),TEXT("HorseC"),TEXT("HorseD")};
    for(int i=0;i<P::HorsesAll;i++) Fair.Horses.Add(Mover(Ponies[i%4],i<P::HorsesOut,260.f));
    Walls.push_back({P::HorseX,P::HorseY,5.5,5.5,Z+7.}); Walls.push_back({P::HorseX,P::HorseY,7.6,2.9,Z+7.}); Walls.push_back({P::HorseX,P::HorseY,2.9,7.6,Z+7.});
    Glow(P::HorseX,P::HorseY-9.,Z+4.2,Warm,300.f,20.f,0); Glow(P::HorseX,P::HorseY+9.,Z+4.2,Warm,300.f,20.f,0);

    // ---- The flying swings.
    Stand(TEXT("SwingMast"),P::SwingX,P::SwingY,Z);
    Fair.Crown=Mover(TEXT("SwingCrown"));
    static const TCHAR* Seats[]={TEXT("SwingChairA"),TEXT("SwingChairB"),TEXT("SwingChairC"),TEXT("SwingChairD")};
    for(int i=0;i<P::SwingSeats;i++) Fair.Chairs.Add(Mover(Seats[i%4],false,300.f));
    Walls.push_back({P::SwingX,P::SwingY,3.1,3.1,Z+11.}); Ring(P::SwingX,P::SwingY,11.4,0.);
    Glow(P::SwingX+4.,P::SwingY-7.,Z+5.,Pink,420.f,24.f,0);

    // ---- The drop tower.
    Stand(TEXT("TowerMast"),P::TowerX,P::TowerY,Z);
    Fair.Lift=Mover(TEXT("TowerCar"));
    Walls.push_back({P::TowerX,P::TowerY,3.,3.,Z+48.}); Ring(P::TowerX,P::TowerY,7.4,PI);
    Glow(P::TowerX-4.,P::TowerY-5.,Z+7.,Lilac,500.f,26.f,0);

    // ---- The swinging ship. Its frame stands a little deep, so that the deck hangs low enough to step into.
    Stand(TEXT("ShipFrame"),P::ShipX,P::ShipY,Z-(11.5-P::ShipPivot),90.);
    Fair.Hull=Mover(TEXT("ShipHull"));
    for(double S:{-1.,1.}) for(double E:{-1.,1.}) Walls.push_back({P::ShipX+S*3.,P::ShipY+E*4.9,.9,1.2,Z+5.});
    Walls.push_back({P::ShipX,P::ShipY,1.4,3.3,Z+3.4});
    Fence(P::ShipX-5.6,P::ShipY-10.5,P::ShipX+5.6,P::ShipY-10.5); Fence(P::ShipX-5.6,P::ShipY-10.5,P::ShipX-5.6,P::ShipY+10.5); Fence(P::ShipX-5.6,P::ShipY+10.5,P::ShipX+5.6,P::ShipY+10.5);
    Fence(P::ShipX+5.6,P::ShipY-10.5,P::ShipX+5.6,P::ShipY-1.15); Fence(P::ShipX+5.6,P::ShipY+1.15,P::ShipX+5.6,P::ShipY+10.5);
    Set(TEXT("Arch"),P::ShipX+5.6,P::ShipY,Z,0.,400.f);
    Glow(P::ShipX+3.,P::ShipY-6.,Z+6.,Mint,380.f,22.f,0);

    // ---- The bumper cars.
    Stand(TEXT("Rink"),P::RinkX,P::RinkY,Z);
    static const TCHAR* Cars[]={TEXT("BumperA"),TEXT("BumperB"),TEXT("BumperC"),TEXT("BumperD"),TEXT("BumperE")};
    for(int i=0;i<P::BumperCount;i++) Fair.Bumpers.Add(Mover(Cars[i%5],true,300.f));
    Walls.push_back({P::RinkX,P::RinkY,P::RinkL+.4,P::RinkW+.4,Z+.2,-1.e9,true});
    for(double S:{-1.,1.}) Walls.push_back({P::RinkX,P::RinkY+S*(P::RinkW+.3),P::RinkL+.5,.2,Z+.72});
    Walls.push_back({P::RinkX+P::RinkL+.3,P::RinkY,.2,P::RinkW+.5,Z+.72});
    for(double S:{-1.,1.}) Walls.push_back({P::RinkX-P::RinkL-.3,P::RinkY+S*(P::RinkW*.5+1.),.2,P::RinkW*.5-1.,Z+.72});
    for(double X:{-P::RinkL-.62,-4.4,4.4,P::RinkL+.62}) for(double S:{-1.,1.}) Walls.push_back({P::RinkX+X,P::RinkY+S*(P::RinkW+.62),.34,.34,Z+5.});
    Walls.push_back({P::RinkX,P::RinkY,P::RinkL+1.1,P::RinkW+1.1,Z+6.2,Z+5.3});
    for(double S:{-1.,1.}) Glow(P::RinkX+S*6.5,P::RinkY,Z+4.4,S<0.?Pink:FLinearColor(.4f,.75f,1.f),300.f,14.f,1);

    // ---- The big wheel.
    Stand(TEXT("WheelFrame"),P::WheelX,P::WheelY,Z);
    Fair.Rim=Mover(TEXT("WheelRim")); if(Fair.Rim) Fair.Rim->SetRelativeLocation(Point(P::WheelX,P::WheelY,Z+P::WheelHub));
    Pawn->BigWheel=Fair.Rim;
    static const TCHAR* Coats[]={TEXT("CabinA"),TEXT("CabinB"),TEXT("CabinC"),TEXT("CabinD"),TEXT("CabinE"),TEXT("CabinF")};
    for(int i=0;i<P::Cabins;i++) Fair.Cabins.Add(Mover(Coats[i%6]));
    Walls.push_back({P::WheelX,P::WheelY,13.2,5.3,Z+7.}); Walls.push_back({P::WheelX,P::WheelY-6.6,1.8,1.4,Z+1.5});
    Glow(P::WheelX-6.,P::WheelY-9.,Z+9.,Warm,520.f,30.f,0); Glow(P::WheelX+6.,P::WheelY+9.,Z+9.,Warm,520.f,30.f,0);

    // ---- De Draak: the line in pieces of 46 metres, the chain hill, its pillars and the cave.
    const double Full=DragonLength(); const int N=FMath::RoundToInt(Full),Pieces=FMath::RoundToInt(N/46.);
    const auto Rounded=[](double V) { return FMath::RoundToDouble(V*100.)*.01; };
    const auto At=[&](double S) { const TrackPoint Q=DragonAt(S); return FVector(Rounded(Q.x),Rounded(Q.y),Rounded(Q.z)); };
    for(int k=0;k<Pieces;k++) {
        const FVector Q=At(FMath::RoundToInt(double(k)*N/Pieces)*Full/N);
        Stand(*FString::Printf(TEXT("Track%02d"),k),Q.X,Q.Y,Q.Z);
    }
    static const struct { const TCHAR* Name; double X,Y,Z; } Lumps[]={{TEXT("Hill0"),at::KX(-627.17),at::KY(164.05),4.48},{TEXT("Hill1"),at::KX(-588.95),at::KY(164.),25.42},{TEXT("Cave0"),at::KX(-552.12),at::KY(188.15),7.33},{TEXT("Cave1"),at::KX(-536.94),at::KY(174.92),6.39},
        {TEXT("Cave2"),at::KX(-539.77),at::KY(154.99),5.46},{TEXT("MouthIn"),at::KX(-552.12),at::KY(188.15),7.33},{TEXT("MouthOut"),at::KX(-557.),at::KY(146.23),4.62}};
    for(const auto& L:Lumps) Stand(L.Name,L.X,L.Y,L.Z);
    for(const island::Beam& B:DragonPillars()) {
        FVector A(B.ax,B.ay,B.az),C(B.bx,B.by,B.bz); if(A.Z>C.Z) Swap(A,C);
        const FVector Way=C-A; const double Long=Way.Size();
        Row(TEXT("Post"),FTransform(FRotationMatrix::MakeFromZ(Way).ToQuat(),A*100.,FVector(B.r,B.r,Long)));
        const double Land=Terrain(A.X,A.Y);
        if(B.r<.2) continue;
        if(A.Z<Land) {
            // A foot of concrete, on the sand or on the bottom of the bay.
            const double Wide=FMath::Clamp(B.r/.38,.7,1.25);
            Row(TEXT("Foot"),FTransform(FRotator::ZeroRotator,FVector(A.X,A.Y,Land)*100.,FVector(Wide,Wide,1.)),700.f);
            Walls.push_back({A.X,A.Y,FMath::Max(B.r,.42)+.1,FMath::Max(B.r,.42)+.1,FMath::Min(C.Z,Land+3.4)});
            if(C.Z>Land+3.4) { const double T=.5+1.7/Long; Walls.push_back({FMath::Lerp(A.X,C.X,T),FMath::Lerp(A.Y,C.Y,T),FMath::Abs(Way.X)*.5+B.r,FMath::Abs(Way.Y)*.5+B.r,C.Z,Land+3.4}); }
        }
        for(double S=6.;S<Long-2.;S+=6.) Row(TEXT("Joint"),FTransform(FRotationMatrix::MakeFromZ(Way).ToQuat(),(A+Way*(S/Long))*100.,FVector(B.r,B.r,FMath::Max(.8,B.r*2.4))),500.f,false);
    }
    // The rails are as solid as they look, wherever something could fly or climb into them.
    for(double S=0.;S<Full;S+=3.5) {
        const Dragon::On Part=DragonPart(S+1.7);
        double Low=1.e9,High=-1.e9,X0=1.e9,X1=-1.e9,Y0=1.e9,Y1=-1.e9;
        for(int k=0;k<3;k++) {
            const TrackPoint Q=DragonAt(S+k*1.75);
            const double Rx=Q.uy*Q.fz-Q.uz*Q.fy,Ry=Q.uz*Q.fx-Q.ux*Q.fz,Rz=Q.ux*Q.fy-Q.uy*Q.fx;
            for(double E:{-.75,.75}) for(double U:{-.95,-2.05}) {
                const double Px=Q.x+Rx*E+Q.ux*U,Py=Q.y+Ry*E+Q.uy*U,Pz=Q.z+Rz*E+Q.uz*U;
                Low=FMath::Min(Low,Pz); High=FMath::Max(High,Pz); X0=FMath::Min(X0,Px); X1=FMath::Max(X1,Px); Y0=FMath::Min(Y0,Py); Y1=FMath::Max(Y1,Py);
            }
        }
        const double Mx=(X0+X1)*.5,My=(Y0+Y1)*.5;
        if(Part==Dragon::On::Cave) Walls.push_back({Mx,My,FMath::Max(3.9,(X1-X0)*.5),FMath::Max(3.9,(Y1-Y0)*.5),High+4.4});
        else Walls.push_back({Mx,My,(X1-X0)*.5,(Y1-Y0)*.5,High,Low});
        if(Low<Z+6.) Mark(Mx,My,(X1-X0)*.5+1.6,(Y1-Y0)*.5+1.6,0.,3);
    }
    // ---- Its station.
    Stand(TEXT("Station"),at::KX(-611.),at::KY(146.),Z);
    const double Deck=Dragon::DeckZ;
    Walls.push_back({at::KX(-611.),(P::DeckY0+P::DeckY1)*.5,14.,(P::DeckY1-P::DeckY0)*.5,Deck,-1.e9,true}); Walls.push_back({at::KX(-611.),at::KY(148.375),14.,.925,Deck,-1.e9,true});
    Pawn->Game.stairs.push_back({at::KX(-611.),at::KY(137.36),Z,at::KX(-611.),at::KY(139.4),Deck,4.});
    Thin(at::KX(-624.9),at::KY(139.5),at::KX(-615.1),at::KY(139.5),Deck+.95); Thin(at::KX(-606.9),at::KY(139.5),at::KX(-597.1),at::KY(139.5),Deck+.95);
    for(double X:{at::KX(-624.9),at::KX(-597.1)}) Thin(X,at::KY(139.5),X,at::KY(144.3),Deck+.95);
    Fence(at::KX(-625.),at::KY(144.33),at::KX(-597.),at::KY(144.33),Deck);
    for(double X:{-12.6,-4.6,4.6,12.6}) for(double Y:{-6.25,2.6}) Walls.push_back({at::KX(-611.)+X,at::KY(146.)+Y,.3,.3,Deck+4.});
    Walls.push_back({at::KX(-600.3),at::KY(148.3),1.2,.7,Deck+1.07}); Walls.push_back({at::KX(-611.),at::KY(144.4),15.,8.5,Z+8.4,Z+5.});
    for(double X:{-4.6,-2.9,2.9,4.6}) Thin(at::KX(-611.)+X,at::KY(FMath::Abs(X)>4.?137.1:136.2),at::KX(-611.)+X,at::KY(131.9),Z+1.);
    for(double X:{-8.6,8.6}) Glow(at::KX(-611.)+X,at::KY(142.3),Z+4.4,Warm,230.f,17.f,0);
    Glow(at::KX(-611.),at::KY(134.),Z+5.,Warm,240.f,20.f,0);
    for(int t=0;t<2;t++) for(int k=0;k<Dragon::Cars;k++) {
        auto* Car=Mover(k==0?TEXT("Head"):k==Dragon::Cars-1?TEXT("Tail"):TEXT("Car"));
        Fair.Train[t].Add(Car);
        auto* Bar=Car?KitPiece(Car,Kit,TEXT("Bar"),FVector(.52,0.,.74),0.):nullptr;
        if(Bar) { Bar->SetCastShadow(false); Bar->SetAffectDynamicIndirectLighting(false); Bar->SetCullDistance(9000.f); }
        Fair.Bars[t].Add(Bar);
    }

    // ---- The log ride: a trough on trestles round a mountain, a pool, and the landing with its beaver.
    constexpr double StreamX=at::KX(-527.),StreamY=at::KY(104.);
    Stand(TEXT("Flume"),StreamX,StreamY,Z); Stand(TEXT("FlumeRock"),StreamX,StreamY,Z); Stand(TEXT("Beaver"),at::KX(-547.2),at::KY(94.55),Z,-72.);
    if(auto* Wet=Stand(TEXT("FlumeWater"),StreamX,StreamY,Z)) { Wet->SetCastShadow(false); Wet->SetAffectDistanceFieldLighting(false); }
    for(int i=0;i<Flume::Logs;i++) Fair.Logs.Add(Mover(TEXT("Log"),true,420.f));
    Walls.push_back({at::KX(-547.2),at::KY(94.55),1.05,1.05,Z+2.6});
    Walls.push_back({at::KX(-546.7),at::KY(101.2),2.3,4.6,Z+Flume::Landing,-1.e9,true}); Walls.push_back({at::KX(-545.33),at::KY(101.35),4.5,5.6,Z+6.8,Z+4.5}); Walls.push_back({at::KX(-549.8),at::KY(101.2),.2,4.4,Z+6.5,Z+4.7});
    for(double X:{at::KX(-548.7),at::KX(-541.95)}) for(double Y:{at::KY(97.2),at::KY(105.2)}) Walls.push_back({X,Y,.24,.24,Z+4.6});
    Thin(at::KX(-548.88),at::KY(96.7),at::KX(-548.88),at::KY(99.),Z+1.3); Thin(at::KX(-548.88),at::KY(103.2),at::KX(-548.88),at::KY(105.7),Z+1.3); Thin(at::KX(-548.88),at::KY(96.7),at::KX(-544.9),at::KY(96.7),Z+1.3); Thin(at::KX(-548.88),at::KY(105.7),at::KX(-544.9),at::KY(105.7),Z+1.3);
    for(double S=0.;S<FlumeLength();S+=1.6) {
        const FlumeSpot A=FlumeAt(S),B=FlumeAt(S+1.6);
        const double Low=FMath::Min(A.z,B.z)-.62;
        Walls.push_back({(A.x+B.x)*.5,(A.y+B.y)*.5,FMath::Abs(B.x-A.x)*.5+.35+.6*FMath::Abs(A.fy),FMath::Abs(B.y-A.y)*.5+.35+.6*FMath::Abs(A.fx),FMath::Max(A.z,B.z)+.62,Low<Z+1.9?-1.e9:Low});
        if(Low<Z+1.9) Mark((A.x+B.x)*.5,(A.y+B.y)*.5,FMath::Abs(B.x-A.x)*.5+1.2,FMath::Abs(B.y-A.y)*.5+1.2,0.,3);
    }
    for(double S=FlumeMark(0)+3.;S<FlumeMark(3)-3.;S+=4.) {
        // The legs of the trestles, as high as he reaches.
        const FlumeSpot A=FlumeAt(S); const double Flat=FMath::Sqrt(A.fx*A.fx+A.fy*A.fy),Out=1.02+(A.z-Z)*.09;
        if(A.z>Z+2.8) for(double E:{-1.,1.}) Walls.push_back({A.x+E*A.fy/Flat*Out,A.y-E*A.fx/Flat*Out,.34,.34,FMath::Min(A.z-.7,Z+5.)});
    }
    Walls.push_back({at::KX(-536.6),at::KY(88.2),8.1,2.5,Z+.84}); Walls.push_back({at::KX(-536.6),at::KY(88.2),6.6,4.1,Z+.84}); Walls.push_back({at::KX(-534.7),at::KY(96.8),2.4,2.4,Z+.6});
    static const double Steps3[][5]={{at::KX(-526.4),at::KY(104.2),8.1,6.2,2.2},{at::KX(-526.4),at::KY(104.2),5.6,9.4,2.2},{at::KX(-526.4),at::KY(104.2),6.1,5.2,5.},{at::KX(-526.4),at::KY(104.2),4.4,7.2,5.},{at::KX(-526.4),at::KY(104.2),3.4,3.8,8.7}};
    for(const auto& Q:Steps3) Walls.push_back({Q[0],Q[1],Q[2],Q[3],Z+Q[4]});
    Mark(at::KX(-526.4),at::KY(104.2),8.6,10.2,0.,3); Mark(at::KX(-536.6),at::KY(88.2),8.4,4.4,0.,3);
    Glow(at::KX(-546.),at::KY(100.8),Z+4.1,Warm,420.f,16.f,0); Glow(at::KX(-534.),at::KY(92.5),Z+2.6,FLinearColor(.35f,.8f,1.f),420.f,16.f,0); Glow(at::KX(-519.),at::KY(88.),Z+9.,Mint,320.f,18.f,0);

    static const TCHAR* Balls[]={TEXT("BalloonA"),TEXT("BalloonB"),TEXT("BalloonC"),TEXT("BalloonD"),TEXT("BalloonE")};
    for(const TCHAR* Name:Balls) Fair.Balloons.Add(Mover(Name,false,260.f));

    // ---- Stalls: sweets, balloons, cans to throw at and ducks to fish along the avenue; ice and chips on the square before De Draak.
    static const struct { const TCHAR* Name; double X,Y,Turn; } Stalls[]={{TEXT("StallSugar"),at::KX(-613.4),at::KY(73.5),90.},{TEXT("StallBalloon"),at::KX(-613.4),at::KY(81.5),90.},{TEXT("StallCans"),at::KX(-588.8),at::KY(73.5),-90.},{TEXT("StallDucks"),at::KX(-588.8),at::KY(81.5),-90.},
        {TEXT("StallIce"),at::KX(-622.5),at::KY(125.5),60.},{TEXT("StallFries"),at::KX(-592.),at::KY(125.5),-60.}};
    for(const auto& S:Stalls) {
        Stand(S.Name,S.X,S.Y,Z,S.Turn);
        const double C=FMath::Cos(FMath::DegreesToRadians(S.Turn)),N2=FMath::Sin(FMath::DegreesToRadians(S.Turn)),Mx=S.X-N2*.65,My=S.Y+C*.65;
        if(FMath::Abs(C)<.01 || FMath::Abs(N2)<.01) Walls.push_back({Mx,My,FMath::Abs(C)*2.2+FMath::Abs(N2)*1.45,FMath::Abs(N2)*2.2+FMath::Abs(C)*1.45,Z+3.4});
        else for(int i=0;i<6;i++) for(int k=0;k<4;k++) {
            // It stands askew: small blocks, so that he can come up to the counter everywhere.
            const double Lx=-1.85+i*.74,Ly=-.05+k*.62; Walls.push_back({S.X+Lx*C-Ly*N2,S.Y+Lx*N2+Ly*C,.38,.38,Z+3.4});
        }
        Glow(S.X+N2*2.2,S.Y-C*2.2,Z+3.,Warm,170.f,10.f,0);
    }
    // What he can be given there, the cans that fly and the bears for his room. IslandParkShow.cpp shows what is his.
    static const TCHAR* Gifts[Treats::Kinds]={nullptr,TEXT("BalloonA"),TEXT("Floss"),TEXT("Cornet"),TEXT("Chips"),TEXT("BearSmall"),TEXT("Duck")};
    const auto Small=[&](const TCHAR* Name) { auto* One=Mover(Name,true,60.f); if(One) One->SetVisibility(false); return One; };
    for(int i=1;i<Treats::Kinds;i++) Fair.Held[i]=Small(Gifts[i]);
    if(Fair.Held[Treats::Balloon]) Fair.Held[Treats::Balloon]->SetWorldScale3D(FVector(1.22));
    static const TCHAR* Tints[]={TEXT("BalloonA"),TEXT("BalloonB"),TEXT("BalloonC"),TEXT("BalloonD"),TEXT("BalloonE"),TEXT("BalloonF"),TEXT("BalloonG")};
    for(const TCHAR* Name:Tints) if(UStaticMesh* Mesh=KitMesh(Kit,Name)) Fair.Colours.Add(Mesh);
    static const TCHAR* Plush[Treats::BearsAll]={TEXT("BearSmall"),TEXT("BearPink"),TEXT("BearBlue"),TEXT("BearCream"),TEXT("BearGold")};
    static const double Beds[Treats::BearsAll][3]={{2.30,15.05,-84.},{2.86,15.12,-96.},{3.40,15.05,-88.},{3.92,15.10,-100.},{3.10,14.62,-78.}};
    for(int i=0;i<Treats::BearsAll;i++) {
        if(UStaticMesh* Mesh=KitMesh(Kit,Plush[i])) Fair.Plush.Add(Mesh);
        auto* One=Small(Plush[i]);           // on his bed, once he has won it
        if(One) One->SetWorldLocationAndRotation(FVector(HomeX+Beds[i][0],HomeY+Beds[i][1],HomeZ+5.62)*100.,FRotator(0.,Beds[i][2],0.));
        Fair.Bears.Add(One);
    }
    Fair.Thrown=Small(TEXT("BallThrown"));
    Fair.Cans=KitRow(Kit,TEXT("Can"),140.f);
    if(Fair.Cans) { Fair.Cans->SetAffectDynamicIndirectLighting(false); for(const auto& C:Pawn->Game.fair.treats.cans) Fair.Cans->AddInstance(FTransform(FVector(C.x,C.y,C.z)*100.),true); }

    // ---- In a golden frame at the foot of its steps: the photograph that was made of him in the drop.
    constexpr double PhotoX=at::KX(-602.6),PhotoY=at::KY(129.8),PhotoTurn=164.;
    Stand(TEXT("Photo"),PhotoX,PhotoY,Z,PhotoTurn);
    for(int i=-2;i<=2;i++) Walls.push_back({PhotoX+i*.86*FMath::Cos(FMath::DegreesToRadians(PhotoTurn)),PhotoY+i*.86*FMath::Sin(FMath::DegreesToRadians(PhotoTurn)),.44,.24,Z+3.8});
    Fair.AlbumAt=FVector(PhotoX,PhotoY,Z+2.55);
    for(const double Face:{1.,-1.}) if(auto* Glazing=Fit(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane"))) {        // on both sides: one looks at the steps, one at the square
        const double A=FMath::DegreesToRadians(PhotoTurn);
        const FVector Right(FMath::Cos(A),FMath::Sin(A),0.),Out=FVector(Right.Y,-Right.X,0.)*Face;        // the way it looks: its own -y
        Glazing->SetCastShadow(false); Glazing->SetAffectDynamicIndirectLighting(false); Glazing->SetCullDistance(16000.f);
        Glazing->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXY(Right*-Face,FVector(0.,0.,-1.)).ToQuat(),(Fair.AlbumAt+Out*(Face>0.?.03:.17))*100.,FVector(3.6,2.03,1.)));
        if(Fair.Album) Glazing->SetMaterial(0,Fair.Album);
        else if(auto* Emulsion=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/House/MI_House_Screen.MI_House_Screen"))) Fair.Album=Glazing->CreateDynamicMaterialInstance(0,Emulsion);
    }
    // And once more in the frame on the platform, where he steps out.
    if(auto* Print=Fair.Album?Fit(nullptr,TEXT("/Engine/BasicShapes/Plane.Plane")):nullptr) {
        Print->SetCastShadow(false); Print->SetAffectDynamicIndirectLighting(false); Print->SetCullDistance(9000.f);
        Print->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXY(FVector(1.,0.,0.),FVector(0.,0.,-1.)).ToQuat(),FVector(at::KX(-603.5),at::KY(139.4)+.33,P::Ground+.98+2.)*100.,FVector(2.66,1.72,1.)));
        Print->SetMaterial(0,Fair.Album);
    }
    Glow(PhotoX+.8,PhotoY+2.4,Z+3.4,Warm,150.f,8.f,0);

    // ---- The stage, with its back to the hedge. Whoever stands on it dances (IslandParkShow.cpp).
    Stand(TEXT("Podium"),P::StageX,P::StageY,Z,180.);
    Walls.push_back({P::StageX,P::StageY-2.3,4.5,2.3,Z+.9,-1.e9,true}); Walls.push_back({P::StageX,P::StageY-4.5,4.6,.18,Z+5.2});
    for(double S:{-1.,1.}) {
        Pawn->Game.stairs.push_back({P::StageX+S*6.2,P::StageY-2.3,Z,P::StageX+S*4.55,P::StageY-2.3,Z+.9,.8});
        Walls.push_back({P::StageX+S*4.05,P::StageY-1.05,.44,.34,Z+2.5}); Walls.push_back({P::StageX+S*4.85,P::StageY-.32,.12,.28,Z+5.9});
        Glow(P::StageX+S*2.6,P::StageY+.6,Z+4.2,S<0.?Pink:Mint,300.f,13.f,2);
    }
    Walls.push_back({P::StageX,P::StageY-3.4,.9,.5,Z+1.9}); Walls.push_back({P::StageX+2.5,P::StageY-2.7,.75,.4,Z+1.95});

    // ---- Lanterns along the avenue and round the square, with lamps and little flags from one to the next.
    const auto Lamp=[&](double X,double Y,double Turn) {
        Set(TEXT("Lantern"),X,Y,Z,Turn,600.f); Walls.push_back({X,Y,.24,.24,Z+4.8});
        Lantern({X,Y,Z+4.9},FLinearColor(1.f,.74f,.45f),420.,.40);
    };
    const auto String=[&](const TCHAR* Name,const FVector& A,const FVector& B,float Cull) {
        const FVector Way=B-A; Row(Name,FTransform(Way.Rotation(),A*100.,FVector(Way.Size()/12.,1.,1.)),Cull,false);
    };
    constexpr double L=at::KX(-607.4),R=at::KX(-594.6),Top=Z+5.15;
    const double Along[]={at::KY(57.),at::KY(72.),at::KY(85.),at::KY(113.),at::KY(124.5)};
    for(int i=0;i<5;i++) {
        Lamp(L,Along[i],180.); Lamp(R,Along[i],0.);
        String(TEXT("Bulbs"),{L,Along[i],Top},{R,Along[i],Top},420.f);
        if(i==4) continue;
        const bool Round=i==2;                  // past the carousel
        if(!Round) { String(TEXT("Flags"),{L,Along[i],Top},{L,Along[i+1],Top},320.f); String(TEXT("Flags"),{R,Along[i],Top},{R,Along[i+1],Top},320.f); String(TEXT("Bulbs"),{L,Along[i],Top},{R,Along[i+1],Top},420.f); }
    }
    static const double Square2[][3]={{at::KX(-618.5),at::KY(87.),200.},{at::KX(-583.5),at::KY(99.5),0.},{at::KX(-583.5),at::KY(112.),0.},{at::KX(-641.),at::KY(121.),90.},{at::KX(-645.),at::KY(104.),180.},{at::KX(-645.5),at::KY(88.),180.},{at::KX(-621.5),at::KY(70.5),180.},{at::KX(-627.),at::KY(133.),90.},{at::KX(-590.),at::KY(133.),90.},{at::KX(-569.),at::KY(106.),90.},{at::KX(-556.),at::KY(106.),90.},{at::KX(-586.),at::KY(71.),180.}};
    for(const auto& Q:Square2) Lamp(Q[0],Q[1],Q[2]);
    String(TEXT("Bulbs"),{at::KX(-618.5),at::KY(87.),Top},{L,85.,Top},420.f); String(TEXT("Bulbs"),{R,85.,Top},{at::KX(-583.5),at::KY(99.5),Top},420.f); String(TEXT("Bulbs"),{R,113.,Top},{at::KX(-583.5),at::KY(112.),Top},420.f);
    String(TEXT("Flags"),{L,113.,Top},{at::KX(-617.8),at::KY(117.),Top},320.f); String(TEXT("Bulbs"),{at::KX(-645.),at::KY(104.),Top},{at::KX(-641.),at::KY(121.),Top},420.f); String(TEXT("Flags"),{at::KX(-645.5),at::KY(88.),Top},{at::KX(-645.),at::KY(104.),Top},320.f);
    String(TEXT("Bulbs"),{at::KX(-627.),at::KY(133.),Top},{L,124.5,Top},420.f); String(TEXT("Bulbs"),{R,124.5,Top},{at::KX(-590.),at::KY(133.),Top},420.f); String(TEXT("Flags"),{at::KX(-621.5),at::KY(70.5),Top},{at::KX(-618.5),at::KY(87.),Top},320.f);
    String(TEXT("Bulbs"),{at::KX(-583.5),at::KY(99.5),Top},{at::KX(-569.),at::KY(106.),Top},420.f); String(TEXT("Flags"),{at::KX(-583.5),at::KY(112.),Top},{at::KX(-569.),at::KY(106.),Top},320.f); String(TEXT("Bulbs"),{at::KX(-569.),at::KY(106.),Top},{at::KX(-556.),at::KY(106.),Top},420.f);
    // ---- Two big pictures before the gate: De Draak for whoever comes, the balloons over the tents on the other.
    for(double S:{-1.,1.}) { Stand(TEXT("Poster"),P::GateX+S*16.4,at::KY(57.4),Z,S<0.?0.:180.); Walls.push_back({P::GateX+S*16.4,at::KY(57.4),2.8,.22,Z+4.9}); }
    // ---- Flower tubs, benches and bins.
    static const double Tubs[][2]={{at::KX(-608.8),at::KY(64.)},{at::KX(-593.2),at::KY(64.)},{at::KX(-613.5),at::KY(88.2)},{at::KX(-588.5),at::KY(88.5)},{at::KX(-613.6),at::KY(110.)},{at::KX(-588.4),at::KY(110.)},{at::KX(-596.),at::KY(130.2)},{at::KX(-618.),at::KY(130.4)},{at::KX(-581.8),at::KY(90.)},{at::KX(-581.8),at::KY(80.)},{at::KX(-645.6),at::KY(94.)},{at::KX(-645.6),at::KY(112.)},{at::KX(-637.8),at::KY(84.6)},{at::KX(-630.2),at::KY(84.6)},{at::KX(-625.),at::KY(121.)},{at::KX(-581.),at::KY(132.)},{at::KX(-572.),at::KY(97.8)},{at::KX(-560.),at::KY(97.8)},{at::KX(-566.),at::KY(106.4)},{at::KX(-579.),at::KY(72.)},{at::KX(-566.),at::KY(70.5)},{at::KX(-553.),at::KY(72.)}};
    for(const auto& Q:Tubs) { Set(TEXT("Planter"),Q[0],Q[1],Z,Q[0]*37.,260.f); Walls.push_back({Q[0],Q[1],.8,.8,Z+.75}); Loose(TEXT("Planter"),Brittle::Bench); }
    static const double Benches[][3]={{at::KX(-613.6),at::KY(92.6),0.},{at::KX(-613.6),at::KY(105.4),0.},{at::KX(-588.4),at::KY(92.6),180.},{at::KX(-588.4),at::KY(105.4),180.},{at::KX(-601.),at::KY(112.6),-90.},{at::KX(-643.2),at::KY(99.),0.},{at::KX(-583.8),at::KY(104.),180.},{at::KX(-619.),at::KY(133.8),-90.},{at::KX(-597.4),at::KY(133.8),-90.},{at::KX(-575.6),at::KY(97.6),90.},{at::KX(-563.6),at::KY(97.6),90.},{at::KX(-572.5),at::KY(71.4),-90.},{at::KX(-559.5),at::KY(71.4),-90.}};
    for(const auto& Q:Benches) { Set(TEXT("Bench"),Q[0],Q[1],Z,Q[2],260.f); const bool Turned=FMath::Abs(FMath::Abs(Q[2])-90.)<1.; Walls.push_back({Q[0],Q[1],Turned?1.:.32,Turned?.32:1.,Z+.85}); Loose(TEXT("Bench"),Brittle::Bench); }
    static const double Bins[][2]={{at::KX(-609.4),at::KY(78.)},{at::KX(-592.6),at::KY(78.)},{at::KX(-614.4),at::KY(102.8)},{at::KX(-587.6),at::KY(95.2)},{at::KX(-621.4),at::KY(131.8)},{at::KX(-583.6),at::KY(107.4)}};
    for(const auto& Q:Bins) { Set(TEXT("Bin"),Q[0],Q[1],Z,0.,160.f); Walls.push_back({Q[0],Q[1],.34,.34,Z+.84}); Loose(TEXT("Bin"),Brittle::Bollard); }
    // ---- And something green round the edges.
    bPlanting=true;
    static const double Trees[][3]={{at::KX(-672.5),at::KY(96.),6.4},{at::KX(-671.5),at::KY(106.),7.2},{at::KX(-672.),at::KY(131.),6.8},{at::KX(-646.),at::KY(134.5),6.2},{at::KX(-655.),at::KY(135.),7.}};
    for(const auto& Q:Trees) Tree(Q[0],Q[1],Q[2]);
    // And a few in the paving, each with a round bench about it.
    static const double Shades[][3]={{at::KX(-577.5),at::KY(107.2),6.4},{at::KX(-561.5),at::KY(109.4),6.8},{at::KX(-653.),at::KY(99.),6.4},{at::KX(-625.),at::KY(61.),6.2},{at::KX(-637.),at::KY(61.),7.},{at::KX(-649.),at::KY(61.),6.4},{at::KX(-577.),at::KY(61.),6.6},{at::KX(-565.),at::KY(61.),6.2},{at::KX(-553.),at::KY(61.),6.8}};
    for(const auto& Q:Shades) {
        const int Before=Saplings.Num();
        Set(TEXT("TreeSeat"),Q[0],Q[1],Z,Q[0]*23.,260.f); Tree(Q[0],Q[1],Q[2]);
        if(Saplings.Num()>Before) Saplings.Last().bPaved=true;
        Walls.push_back({Q[0],Q[1],1.22,.55,Z+.5}); Walls.push_back({Q[0],Q[1],.55,1.22,Z+.5}); Walls.push_back({Q[0],Q[1],.95,.95,Z+.5});
    }
    // Pines round the log ride.
    static const double Pines[][3]={{at::KX(-539.4),at::KY(111.6),6.2},{at::KX(-540.),at::KY(106.6),5.4},{at::KX(-535.6),at::KY(113.8),7.},{at::KX(-513.2),at::KY(113.4),7.4},{at::KX(-516.2),at::KY(96.4),6.6},{at::KX(-522.8),at::KY(92.6),5.6},{at::KX(-531.8),at::KY(125.4),7.6},{at::KX(-521.),at::KY(126.),6.6},{at::KX(-510.5),at::KY(124.6),7.},{at::KX(-542.),at::KY(122.),6.4},{at::KX(-544.2),at::KY(83.2),6.},{at::KX(-524.6),at::KY(82.8),6.8},{at::KX(-513.),at::KY(83.6),7.2}};
    int Fir=0; for(const auto& Q:Pines) { Species=14+Fir++%3; Tree(Q[0],Q[1],Q[2]); } Species=-1;
    bPlanting=false;
    for(auto& Pair:Rows) if(Pair.Value) Pair.Value->MarkRenderStateDirty();
    Random=Kept;
}

// Who is there: along the avenue and on the square, in the row for De Draak, at the stalls and round the floor of the bumper cars.
// Nobody stands under something that swings, drops or races.
void FIslandBuilder::ParkPeople()
{
    using P=Park;
    FRandomStream Luck(20262112);
    constexpr double Z=P::Ground+.03;
    auto& Walls=Pawn->Game.walls;
    const size_t Real=Walls.size();
    Walls.push_back({P::SwingX,P::SwingY,12.6,12.,9.}); Walls.push_back({P::ShipX,P::ShipY,6.6,11.5,9.}); Walls.push_back({P::TowerX,P::TowerY,8.,8.,9.}); Walls.push_back({P::WheelX,P::WheelY,23.,6.6,9.});
    Walls.push_back({P::RinkX-1.,P::RinkY,P::RinkL+3.4,P::RinkW+2.,9.}); Walls.push_back({P::HorseX,P::HorseY,8.6,8.6,9.}); Walls.push_back({at::KX(-611.),at::KY(146.),20.,9.,9.}); Walls.push_back({at::KX(-611.),at::KY(134.),5.4,4.,9.});
    Walls.push_back({P::WheelX,P::WheelY-9.,2.6,3.,9.}); Walls.push_back({P::GateX,P::GateY,7.,4.,9.}); Walls.push_back({P::StageX,P::StageY-1.5,7.,4.2,9.});
    Mill(at::KX(-601.),at::KY(76.),5.4,9.,12,.5,EFigure::Town,Luck,Z); Mill(at::KX(-601.),at::KY(99.),19.,17.,22,.5,EFigure::Town,Luck,Z); Mill(at::KX(-605.),at::KY(124.),20.,9.,14,.5,EFigure::Town,Luck,Z);
    Mill(at::KX(-634.),at::KY(120.),14.,12.,9,.5,EFigure::Town,Luck,Z); Mill(P::StageX,P::StageY+5.,7.,3.6,9,.5,EFigure::Town,Luck,Z); Mill(at::KX(-601.),at::KY(57.),9.,5.,5,.4,EFigure::Town,Luck,Z); Mill(at::KX(-567.),at::KY(102.5),13.,5.5,7,.5,EFigure::Town,Luck,Z);
    Walls.resize(Real);
    int n=0;
    const auto One=[&](EFigure Who,double X,double Y,double High,double Turn) { Pawn->AddFolk(Who,n*7+3,X,Y,High,Turn,0.,n%3==0); n++; };
    // Waiting for De Draak.
    for(int i=0;i<4;i++) { One(i%2?EFigure::Kids:EFigure::Town,at::KX(-614.75),at::KY(136.2)-i*1.25,Z,88.); One(i%2?EFigure::Town:EFigure::Kids,at::KX(-607.25),at::KY(136.)-i*1.3,Z,92.); }
    // Along the boards of the bumper cars and the fences of the rides.
    for(int i=0;i<6;i++) One(i%2?EFigure::Kids:EFigure::Town,P::RinkX-10.+i*3.6,P::RinkY+P::RinkW+1.9,Z,-90.);
    for(int i=0;i<3;i++) One(i%2?EFigure::Town:EFigure::Kids,P::SwingX+11.*FMath::Cos(.5+i*.32)+1.8,P::SwingY+11.*FMath::Sin(.5+i*.32)+1.4,Z,215.);
    for(int i=0;i<3;i++) One(i%2?EFigure::Town:EFigure::Kids,P::TowerX-8.2,P::TowerY-4.4-i*1.2,Z,40.);
    for(int i=0;i<3;i++) One(i%2?EFigure::Kids:EFigure::Town,P::ShipX+6.9,P::ShipY+4.+i*1.4,Z,180.);
    for(int i=0;i<3;i++) One(i%2?EFigure::Town:EFigure::Kids,at::KX(-550.4),at::KY(104.4)+i*1.2,Z,-20.);
    for(int i=0;i<4;i++) One(i%2?EFigure::Town:EFigure::Kids,at::KX(-545.9)-.2*(i%2),at::KY(86.2)+i*1.15,Z,4.-i*3.);
    // At the stalls, and somebody behind every counter.
    static const double Counters[][3]={{at::KX(-613.4),at::KY(73.5),90.},{at::KX(-613.4),at::KY(81.5),90.},{at::KX(-588.8),at::KY(73.5),-90.},{at::KX(-588.8),at::KY(81.5),-90.},{at::KX(-622.5),at::KY(125.5),60.},{at::KX(-592.),at::KY(125.5),-60.}};
    for(const auto& Q:Counters) {
        const double A=FMath::DegreesToRadians(Q[2]),Ox=FMath::Sin(A),Oy=-FMath::Cos(A);
        One(EFigure::Town,Q[0]-Ox*.62,Q[1]-Oy*.62,P::Ground+.02,Q[2]-90.);
        One(EFigure::Kids,Q[0]+Ox*1.9-Oy*.5,Q[1]+Oy*1.9+Ox*.5,Z,Q[2]+90.); if(n%2) One(EFigure::Town,Q[0]+Ox*2.1+Oy*.55,Q[1]+Oy*2.1-Ox*.55,Z,Q[2]+80.);
    }
    // On the benches.
    static const double Benches[][3]={{at::KX(-613.6),at::KY(92.6),0.},{at::KX(-588.4),at::KY(105.4),180.},{at::KX(-601.),at::KY(112.6),-90.},{at::KX(-643.2),at::KY(99.),0.},{at::KX(-619.),at::KY(133.8),-90.}};
    for(const auto& Q:Benches) One(EFigure::Seated,Q[0],Q[1],P::Ground,Q[2]);
    Pawn->AddFolk(EFigure::Dog,0,at::KX(-596.),at::KY(121.),Z,0.,12.);
}
