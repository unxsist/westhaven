// The three islands in the middle, dressed (round eight, step 2): wherever he steps out, drives on or comes ashore he sees at once what this island is.
// What stands still is put down here, what moves is drawn in IslandKleedShow.cpp. The models: Tools/rail/eiland.py. Part of IslandWorld.cpp.
// The places are those of the map of 28 December (Pendel::X, Pendel::Y): when the airfield is moved they go along.

void FIslandBuilder::Kleed() { if(!KitMesh(TEXT("Rail"),TEXT("EilPendelKop"),true)) return; Pawn->Game.werf.Settle(Pawn->Game); KleedVlucht(); KleedUitkijk(); KleedHangar(); KleedBal(); KleedSkate(); KleedStunt(); KleedStrand(); KleedKermis(); KleedSteigers(); KleedSpook(); KleedVallei(); KleedSkyline(); }

UStaticMeshComponent* FIslandBuilder::KleedStuk(const TCHAR* Name,double X,double Y,double Z,double Heading,float Cull) { auto* One=KitPiece(nullptr,TEXT("Rail"),Name,{X,Y,Z},Heading); if(One && Cull>0.f) One->SetCullDistance(Cull*100.f); return One; }
void FIslandBuilder::KleedPaal(double X,double Y,double Half,double Top) { Pawn->Game.walls.push_back({X,Y,Half,Half,Top}); }
// A round board with a picture, read from both sides, and an arrow to where that is: he cannot read yet.
void FIslandBuilder::KleedBord(const TCHAR* Kind,double X,double Y,double Z,double Heading,int Arrow)
{
    if(!KleedStuk(*FString::Printf(TEXT("EilBord%s"),Kind),X,Y,Z,Heading,420.f)) return;
    KleedPaal(X,Y,.12,Z+3.); Mark(X,Y,1.2,1.2,0.,8); if(Arrow) KleedStuk(TEXT("EilPijl"),X,Y,Z,Heading+(Arrow<0?180.:0.),420.f);
}
// The highest ground within so many metres: a floor on it never has grass coming through.
double FIslandBuilder::KleedGrond(double X,double Y,double Half) const { double Z=Terrain(X,Y); if(Half>0.) for(double U:{-1.,-.5,.5,1.}) Z=FMath::Max3(Z,double(Terrain(X+U*Half,Y)),double(Terrain(X,Y+U*Half))); return Z; }
// A path over the land through these points, round in the bends and calm over the bumps, never under the ground it lies on.
TArray<FVector> FIslandBuilder::KleedPad(const TArray<FVector2D>& Points,double Width,double Step) const
{
    TArray<FVector2D> P=Points;
    for(int k=0;k<4 && P.Num()>2;k++) { TArray<FVector2D> Q{P[0]}; for(int i=0;i+1<P.Num();i++) { if(i) Q.Add(P[i]*.75+P[i+1]*.25); if(i+2<P.Num()) Q.Add(P[i]*.25+P[i+1]*.75); } Q.Add(P.Last()); P=MoveTemp(Q); }
    double Long=0.; for(int i=0;i+1<P.Num();i++) Long+=FVector2D::Distance(P[i],P[i+1]);
    const int n=FMath::Max(1,FMath::RoundToInt(Long/Step)); TArray<FVector> Path; int At=0; double Run=0.;
    for(int i=0;i<=n;i++) {
        const double S=Long*i/n; while(At+2<P.Num() && Run+FVector2D::Distance(P[At],P[At+1])<S) { Run+=FVector2D::Distance(P[At],P[At+1]); ++At; }
        const double D=FVector2D::Distance(P[At],P[At+1]); const FVector2D A=P[At]+(P[At+1]-P[At])*(D>0.?FMath::Clamp((S-Run)/D,0.,1.):0.), T=(P[At+1]-P[At]).GetSafeNormal(), N(-T.Y,T.X);
        double Z=Terrain(A.X,A.Y); for(double U:{-1.,-.6,-.3,.3,.6,1.}) Z=FMath::Max(Z,double(Terrain(A.X+N.X*U*Width*.5,A.Y+N.Y*U*Width*.5))); Path.Add({A.X,A.Y,Z});
    }
    const TArray<FVector> Raw=Path; for(int k=0;k<3;k++) { const TArray<FVector> Was=Path; for(int i=1;i+1<Path.Num();i++) { double Sum=0.; for(int j=-2;j<=2;j++) Sum+=Was[FMath::Clamp(i+j,0,Was.Num()-1)].Z; Path[i].Z=FMath::Max(Raw[i].Z,Sum*.2); } }
    return Path;
}
// A gate over a road: it stands square to it, on its own feet down to the ground, and he drives through. Where it stands comes back: +x is the way in.
FTransform FIslandBuilder::KleedPoort(const TCHAR* Name,const char* Way,const FVector2D& Near,double Side,double Half,double Tall)
{
    const CountryRoad& R=RoadOf(Way); double Best=1.e9,At=0.; for(double S=1.;S<RoadLength(R)-1.;S+=.5) { const Waypoint W=RoadAt(R,S); const double D=FMath::Square(W.x-Near.X)+FMath::Square(W.y-Near.Y); if(D<Best) { Best=D; At=S; } }
    const Waypoint A=RoadAt(R,At-1.),P=RoadAt(R,At),B=RoadAt(R,At+1.); const double Heading=FMath::RadiansToDegrees(FMath::Atan2(B.y-A.y,B.x-A.x)),Z=P.z+.05; const FVector N=FRotator(0.,Heading+90.,0.).Vector();
    KleedStuk(Name,P.x,P.y,Z,Heading);
    for(double S:{-1.,1.}) {
        const FVector C=FVector(P.x,P.y,0.)+N*(S*Side); const double Low=Terrain(C.X,C.Y);
        if(Low<Z-.12) { const double Foot=FMath::Max(Low,-3.)-1.2,H=Z-.02-Foot; Put(Cylinder,0xb9b2a4,{C.X,C.Y,Foot+H*.5},{Half*2.5,Half*2.5,H}); }
        KleedPaal(C.X,C.Y,Half,Z+Tall); Mark(C.X,C.Y,Half+1.,Half+1.,0.,3); Lantern({C.X,C.Y,Z+5.},FLinearColor(1.f,.86f,.62f),700.,.4);
    }
    return FTransform(FRotator(0.,Heading,0.),FVector(P.x,P.y,Z)*100.);
}

// ---- The airport: from the train under the wings of the old airliner, onto the little train, over the runway, to the doors of the hall.
void FIslandBuilder::KleedVlucht()
{
    const auto X=[](double V) { return Pendel::X(V); }; const auto Y=[](double V) { return Pendel::Y(V); };
    auto& Show=Pawn->WerfShow.Kleed; const auto& Werf_=Pawn->Game.werf;
    constexpr int Teal=0x12a19c,Paint=0xe9e7df,Sun=0xf2b81e;
    const auto Stands=[&](const TCHAR* Name,double Px,double Py,double Z,double Heading,float Cull=0.f) { return KleedStuk(Name,Px,Py,Z,Heading,Cull); };
    const auto Post=[&](double Px,double Py,double Half,double Top) { KleedPaal(Px,Py,Half,Top); };
    const auto Board=[&](const TCHAR* Kind,double Px,double Py,double Heading,int Arrow) { KleedBord(Kind,Px,Py,Pendel::Ground(Px,Py),Heading,Arrow); };

    // ---- The way of the little train: two lanes of asphalt with a teal line along either edge. Not on the runway and not on the road: there are only lines.
    for(const auto& R:Werf_.riders) if(R.what==werf::What::Pendel) {
        TArray<FVector> Path; const double Long=R.way.Long(); const auto& C=Werf_.pendel.cross;
        const auto End=[&] { if(Path.Num()>1) Pave(Path,3.2,Road,.02,1.42,Teal,.4); Path.Reset(); };
        const double Begin=C[0].after[0]+20.;                                  // begin somewhere in the middle of the grass, so that no seam lies on a square
        for(double S=0.;S<=Long+1.;S+=2.) {
            const auto A=R.way.On(Begin+FMath::Min(S,Long)); bool bOver=false; for(const auto& One:C) bOver|=FMath::Abs(A.y-One.y)<One.reach-(&One==&C[0]?1.0:.6) && FMath::Abs(A.x-One.x)<12.;
            if(bOver) End(); else Path.Add({A.x,A.y,A.z-.032});
        }
        End(); break;
    }
    for(size_t c=0;c<Werf_.pendel.cross.size();c++) {
        const auto& C=Werf_.pendel.cross[c]; const double Top=c?3.082:Surface(C.x,C.y)+.012;
        for(double Lane:{Pendel::Up,Pendel::Down}) for(double S:{-1.,1.}) for(double V=-C.reach+1.;V<C.reach-.9;V+=c?3.6:2.2) Put(Box,c?Sun:Paint,{Lane+S*1.36,C.y+V+.7,(c?Top:Surface(Lane+S*1.36,C.y+V+.7)+.075)-.01},{.16,c?1.8:1.1,.02});
        for(int e=0;e<Pendel::Arms;e++) {
            const auto B=Werf_.pendel.Arm(int(c),e); const double Z=B.z-1.05; Stands(TEXT("EilBoomPaal"),B.x,B.y,Z,FMath::RadiansToDegrees(B.yaw),420.f); Post(B.x-.16*FMath::Sin(B.yaw),B.y+.16*FMath::Cos(B.yaw),.2,Z+3.4);
            Lantern({B.x,B.y,Z+4.4},FLinearColor(1.f,.86f,.62f),380.,.3); Mark(B.x,B.y,1.6,1.6,0.,8);
        }
    }

    // ---- The square of the station. The airliner itself is the building (Tools/rail/haltes2.py); its propellers turn here.
    {
        const auto& Q=Pendel::Station; TArray<FVector> Path; const double Mid=(Q.x0+Q.x1)*.5; for(double V=Q.y1;V>=Q.y0-.01;V-=2.) Path.Add({Mid,V,Terrain(Mid,V)}); Pave(Path,Q.x1-Q.x0,plekveld::Square,.03,0.,0,.5);
        const Station& Stop=Stations()[13]; const RailPoint M=RailAt(Stop.at); const double Facing=FMath::RadiansToDegrees(M.yaw)+(Stop.side>0?0.:180.); const FVector2D H=[&] { const double Out=Stop.side*(Rail::Edge+Rail::Width+2.); return FVector2D(M.x-FMath::Sin(M.yaw)*Out,M.y+FMath::Cos(M.yaw)*Out); }();
        const FTransform Site(FRotator(0.,Facing,0.),FVector(H.X,H.Y,M.z+Rail::Floor-.45)*100.);
        for(double S:{-1.,1.}) Show.Props.Add({Site.TransformPosition(FVector(5.62,3.5+S*5.6,5.55-1.02)*100.)*.01,FRotator(0.,Facing,0.),1.,S*160.});
        // Where the little train stops: a shelter, a board that says where it goes, people with their cases.
        const double Sy=Y(-934.5),Sz=Pendel::Ground(Pendel::StopX,Sy);
        Stands(TEXT("EilAbri"),Pendel::StopX-3.,Sy,Sz,0.,600.f); Wall(Pendel::StopX-3.,Sy+.95,6.2,.2,Sz+2.3); Lantern({Pendel::StopX-3.,Sy-.6,Sz+2.6},FLinearColor(1.f,.86f,.62f),700.,.3);
        Board(TEXT("Vlieg"),Pendel::StopX+3.4,Sy-.6,0.,1);
        int n=0; for(const FVector2D& At:{FVector2D(-5.2,-.9),FVector2D(-3.7,-1.2),FVector2D(-1.2,-.8),FVector2D(-.4,-1.4),FVector2D(1.8,.6)}) Pawn->AddFolk(n%3==1?EFigure::Kids:EFigure::Travel,3+n*4,Pendel::StopX+At.X,Sy+At.Y,Sz+.02,-90.+(n%2?35.:-25.),0.,n%2==0),n++;
        Stroll({X(1003.4),Y(-917.)},{X(1008.),Y(-934.)},Sz+.3,EFigure::Travel,8); Stroll({X(990.),Y(-932.)},{X(1034.),Y(-929.)},Sz+.1,EFigure::Travel,17); Stroll({X(1030.),Y(-917.)},{X(1024.),Y(-934.)},Sz+.3,EFigure::Kids,6);
        for(const FVector2D& At:{FVector2D(976.,-918.),FVector2D(976.,-933.),FVector2D(1040.,-918.),FVector2D(1036.,-927.)}) StreetLight(X(At.X),Y(At.Y),At.X<1000.?0.:180.,2,Pendel::Ground(X(At.X),Y(At.Y)));
        Pawn->Galas.Add({FVector(X(1008.),Y(-926.),Sz+5.5),FLinearColor(1.f,.90f,.72f),1500.f,26.f,0});
    }

    // ---- The square before the hall: the plane that climbs out of the flowers on its own white trail, another over the doors, taxis and a bus, and the little train that turns round it.
    {
        const auto& Q=Pendel::Hall; const double Z=3.064; Put(Box,plekveld::Square,{(Q.x0+Q.x1)*.5,(Q.y0+Q.y1)*.5,Z-.08},{Q.x1-Q.x0,Q.y1-Q.y0,.16});
        for(int k=0;k<56;k++) Put(Box,k%2?Teal:0xf4f3ee,{Q.x0+1.+k*2.,Q.y0-.15,Z-.02},{1.98,.34,.2});
        Stands(TEXT("EilMonument"),X(858.),Y(-1217.5),Z,180.); for(double S:{-1.,0.,1.}) Pawn->Game.walls.push_back({X(858.),Y(-1217.5),S==0.?2.5:S<0.?3.4:1.4,S==0.?2.5:S<0.?1.4:3.4,Z+.5}); Post(X(862.2),Y(-1217.5),.7,Z+2.6);
        const FVector Over(Pendel::HallX,Y(-1209.2),Z+8.4); const int Nth=Show.Signs.Add({Over,FRotator(4.,180.,-8.),1.,0.,-1}); for(double S:{-1.,1.}) Show.Props.Add({FVector(5.62,S*5.6,-1.02)*.40,FRotator::ZeroRotator,.40,S*420.,Nth});
        Put(Cylinder,0xf4f5f3,{Over.X,Y(-1207.7),Z+3.55},{.24,.24,7.1}); Put(Cylinder,Teal,{Over.X,Y(-1207.7),Z+.2},{.9,.9,.4}); Post(Over.X,Y(-1207.7),.3,Z+7.);
        Stands(TEXT("EilAbri"),Pendel::HallX,Y(-1214.4),Z,180.,600.f); Wall(Pendel::HallX,Y(-1214.4)-.95,6.2,.2,Z+2.3); Lantern({Pendel::HallX,Y(-1213.6),Z+2.6},FLinearColor(1.f,.86f,.62f),700.,.3);
        Board(TEXT("Trein"),Pendel::HallX+6.6,Y(-1213.6),180.,-1);
        // A taxi and the bus stand ready before the doors: real ones, he can take them (IslandWagensLots.inl).
        for(const FVector2D& At:{FVector2D(803.,3.1),FVector2D(842.,6.6)}) for(double S:{-1.,1.}) { Put(Box,Sun,{X(At.X),Y(-1230.5)+S*1.7,Z+.004},{At.Y*2.,.12,.02}); Put(Box,Sun,{X(At.X)+S*At.Y,Y(-1230.5),Z+.004},{.12,3.5,.02}); }
        for(int k=0;k<5;k++) Put(Box,Paint,{X(868.+k*3.4),Y(-1230.4),Z+.004},{.14,5.2,.02});
        int n=0; for(const FVector2D& At:{FVector2D(823.6,-1212.9),FVector2D(826.2,-1213.1),FVector2D(831.6,-1213.2),FVector2D(845.,-1212.8),FVector2D(808.,-1227.2),FVector2D(818.,-1227.6),FVector2D(849.6,-1214.6),FVector2D(850.4,-1213.6)}) { Pawn->AddFolk(n%3==2?EFigure::Kids:EFigure::Travel,2+n*3,X(At.X),Y(At.Y),Z+.01,n<4?90.:n<6?-90.:-20.+n*8.,0.,n%2==1); n++; }
        Stroll({X(821.),Y(-1206.6)},{X(813.),Y(-1228.)},Z+.01,EFigure::Travel,5); Stroll({X(837.4),Y(-1206.6)},{X(843.),Y(-1228.)},Z+.01,EFigure::Travel,11); Stroll({X(796.),Y(-1208.)},{X(796.),Y(-1229.)},Z+.01,EFigure::Travel,14); Stroll({X(870.),Y(-1214.)},{X(894.),Y(-1214.)},Z+.01,EFigure::Kids,9);
        for(double Px:{798.,824.,850.,876.,898.}) StreetLight(X(Px),Y(-1234.),90.,0,Z);
        for(double Px:{808.,838.,872.}) Pawn->Galas.Add({FVector(X(Px),Y(-1218.),Z+7.),FLinearColor(1.f,.92f,.78f),2200.f,30.f,0});
    }
    // The bare backs of the three hangars along the coast road carry a painting: what flies here.
    { const FVector2D Backs[]={{-268.,-1200.76},{-222.,-1200.76},{216.,-1200.66}}; int k=0; for(const FVector2D& B:Backs) KleedStuk(++k%2?TEXT("EilWandBallon"):TEXT("EilWandVlieg"),Pendel::X(B.X),Pendel::Y(B.Y),6.6,180.,900.f); }
    // ---- By road: two tail fins with an aeroplane over them, at the end of the bridge. By air: a row of lights that runs ahead of him to the runway.
    {
        const FTransform At=KleedPoort(TEXT("EilPoortVlieg"),"noord",{616.8,-945.},9.4,.62,9.5); const int Nth=Show.Signs.Add({At.TransformPosition(FVector(0.,0.,960.))*.01,FRotator(4.,At.Rotator().Yaw,-8.),1.,0.,-1});
        for(double S:{-1.,1.}) Show.Props.Add({FVector(5.62,S*5.6,-1.02)*.40,FRotator::ZeroRotator,.40,S*420.,Nth});
        Pawn->Galas.Add({At.TransformPosition(FVector(-600.,0.,1300.))*.01,FLinearColor(1.f,.93f,.80f),2600.f,30.f,0}); KleedBord(TEXT("Vlieg"),627.2,-953.6,KleedGrond(627.2,-953.6),0.,1);
        for(int k=0;k<12;k++) { const double Px=X(66.-k*13.),Py=Y(-1128.),Z=FMath::Max(0.,double(Terrain(Px,Py))); if(Terrain(Px,Py)<.2) continue; Stands(TEXT("EilLicht"),Px,Py,Z,0.,300.f); Show.Blinks.Add({{Px,Py,Z+.86},0,1.,1.6,-k*.075,.10}); }
        for(double S:{-1.,1.}) for(int k=0;k<2;k++) Show.Blinks.Add({{X(78.),Y(-1128.)+S*(20.+k*5.),4.0},2,.8,0.,0.,1.});
    }
}

// ---- The island of sports: from the train through the goal along a row of balls that give light; from the road round a golden cup, straight at the gates of the stadium.
void FIslandBuilder::KleedBal()
{
    const auto X=[](double V) { return at::SX(V-3168.); }; const auto Y=[](double V) { return at::SY(V); };
    auto& Show=Pawn->WerfShow.Kleed; constexpr int White=0xeceeed,Black=0x1b1e22,Paint=0xe9e7df;
    // Kerb stones in black and white along both sides of a path, and lamps with a ball every so many metres.
    const auto Edge=[&](const TArray<FVector>& Path,double Half,double From,double To) {
        double Run=0.; int n=0; for(int i=0;i+1<Path.Num();i++) { const FVector A=Path[i],B=Path[i+1],D=B-A,N=FVector(-D.Y,D.X,0.).GetSafeNormal(); const double L=D.Size(); if(Run>=From && Run<=To) for(double S:{-1.,1.}) Put(Box,n%2?White:Black,(A+B)*.5+N*(S*Half)+FVector(0.,0.,.0),{L-.03,.34,.22},D.Rotation()); Run+=L; ++n; }
    };
    const auto Lamps=[&](const TArray<FVector>& Path,double Out,double Every,double From,bool bBoth) {
        double Run=0.,Next=From; int n=0; for(int i=0;i+1<Path.Num();i++) { const FVector D=Path[i+1]-Path[i],N=FVector(-D.Y,D.X,0.).GetSafeNormal(); Run+=D.Size(); if(Run<Next) continue; Next+=Every; ++n;
            for(double S:{-1.,1.}) { if(!bBoth && (n%2>0)!=(S>0.)) continue; const FVector At=Path[i]+N*(S*Out); if(OnRoad(At.X,At.Y)) continue; const double Z=FMath::Max(double(Terrain(At.X,At.Y)),0.); KleedStuk(TEXT("EilBalLamp"),At.X,At.Y,Z,FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X))+(S>0.?0.:180.),420.f); KleedPaal(At.X,At.Y,.14,Z+4.9); Mark(At.X,At.Y,.9,.9,0.,8); Lantern({At.X,At.Y,Z+5.3},FLinearColor(1.f,.95f,.86f),620.,.42); } }
    };
    const auto People_=[&](double Px,double Py,double Yaw,int Nth) { Pawn->AddFolk(Nth%3==1?EFigure::Kids:EFigure::Town,3+Nth*5,X(Px),Y(Py),KleedGrond(X(Px),Y(Py))+.06,Yaw,0.,Nth%2==0); };

    // ---- By road: the scarf across the way in, a ball on a board, and where the road comes past the stadium a square with the cup in its middle.
    { const FTransform At=KleedPoort(TEXT("EilPoortBal"),"sport",{3589.,397.5},9.4,.5,10.); Pawn->Galas.Add({At.TransformPosition(FVector(-500.,0.,1100.))*.01,FLinearColor(1.f,.95f,.86f),2400.f,28.f,0}); }
    KleedBord(TEXT("Bal"),3608.,366.5,KleedGrond(3608.,366.5),90.,-1);
    // The cup stands where the lane to the doors begins: whoever drives past on the ring sees it over the water of the bay.
    {
        const FVector C(X(3743.),Y(-21.),KleedGrond(X(3743.),Y(-21.),3.)+.05); KleedStuk(TEXT("EilBeker"),C.X,C.Y,C.Z,60.); Show.Balls.Add({C+FVector(0.,0.,6.9),FRotator::ZeroRotator,2.3,14.,-1}); Mark(C.X,C.Y,6.,6.,0.,3);
        Put(Cylinder,plekveld::Square,C+FVector(0.,0.,-.55),{11.,11.,1.1}); for(int k=0;k<18;k++) { const double T=k*PI/9.; Put(Box,k%2?White:Black,C+FVector(FMath::Cos(T)*5.55,FMath::Sin(T)*5.55,-.3),{.3,1.94,.8},FRotator(0.,FMath::RadiansToDegrees(T),0.)); }
        for(double S:{0.,1.}) Pawn->Game.walls.push_back({C.X,C.Y,S>0.?1.5:2.75,S>0.?2.75:1.5,C.Z+.42}); Pawn->Game.walls.push_back({C.X,C.Y,1.7,1.7,C.Z+6.});
        Pawn->Galas.Add({C+FVector(-6.,2.,9.),FLinearColor(1.f,.93f,.80f),3400.f,30.f,0}); People_(3749.6,-18.,150.,1); People_(3750.2,-19.4,170.,4); People_(3748.4,-24.,130.,2);
    }
    // From the lane straight on through the gate onto the grass, and a pavement along the lane before the doors.
    {
        const TArray<FVector> In=KleedPad({{X(3788.),Y(-1.)},{X(3806.),Y(0.)},{X(3826.),Y(0.)}},14.,2.); Pave(In,14.,plekveld::Square,.10,0.,0,1.2); Edge(In,7.1,18.,900.); Lamps(In,8.,9.,14.,true);
        const TArray<FVector> Side_=KleedPad({{X(3821.6),Y(-70.)},{X(3821.6),Y(-40.)},{X(3821.6),Y(-8.4)}},6.4,2.); Pave(Side_,6.4,plekveld::Square,.05,0.,0,1.); People_(3821.,-30.,170.,3); People_(3820.4,-31.4,120.,1); People_(3821.4,-52.,180.,6);
        Stroll({X(3822.),Y(-66.)},{X(3822.),Y(-12.)},KleedGrond(X(3822.),Y(-40.),3.)+.07,EFigure::Town,21); Stroll({X(3820.6),Y(-14.)},{X(3820.6),Y(-60.)},KleedGrond(X(3820.6),Y(-40.),3.)+.07,EFigure::Kids,8);
    }
    Mark(X(3788.),Y(-8.),52.,46.,0.,8);                                          // no giant of the jungle before its name
    // ---- Parking places in the bend of the lane, with his own cars in two of them.
    {
        const TArray<FVector> Lot=KleedPad({{X(3767.),Y(-34.)},{X(3784.),Y(-34.)},{X(3801.),Y(-34.)}},40.,2.),In=KleedPad({{X(3801.),Y(-34.)},{X(3805.),Y(-34.)},{X(3809.),Y(-34.)}},9.,2.);
        Pave(Lot,40.,Road,.06,19.7,Paint,1.6); Pave(In,9.,Road,.07,0.,0,1.);
        const auto Top=[&](double Px) { double Z=0.; for(int i=0;i+1<Lot.Num();i++) if(Px>=Lot[i].X-.01) Z=FMath::Lerp(Lot[i].Z,Lot[i+1].Z,FMath::Clamp((Px-Lot[i].X)/(Lot[i+1].X-Lot[i].X),0.,1.)); return Z+.06; };
        for(double Row_:{-17.,-2.9,2.9,17.}) for(int k=0;k<=9;k++) Put(Box,Paint,{X(3769.6)+k*3.2,Y(-34.)+Row_,Top(X(3769.6)+k*3.2)+.004},{.13,5.6,.02});
        for(double Px:{3776.,3792.}) StreetLight(X(Px),Y(-34.),90.,0,Top(X(Px))); KleedBord(TEXT("Bal"),X(3803.6),Y(-26.),KleedGrond(X(3803.6),Y(-26.)),-90.,1);
    }
    // ---- By train: through the net of the goal, and then the balls show the way to the noise.
    {
        const TArray<FVector> Way=KleedPad({{X(3930.),Y(123.)},{X(3924.),Y(108.)},{X(3900.),Y(96.)},{X(3874.),Y(90.)},{X(3862.),Y(75.4)}},6.,2.);
        const TArray<FVector> Before=KleedPad({{X(3930.),Y(133.4)},{X(3930.),Y(126.)},{X(3930.),Y(122.4)}},24.,2.); Pave(Before,24.,plekveld::Square,.06,0.,0,1.);
        Pave(Way,6.,plekveld::Square,.03,0.,0,.8); Edge(Way,3.1,8.,900.); Lamps(Way,4.0,9.,5.,true); KleedBord(TEXT("Bal"),X(3925.4),Y(122.),KleedGrond(X(3925.4),Y(122.)),0.,-1);
        for(int i=2;i+2<Way.Num();i+=2) { const FVector D=(Way[i+1]-Way[i]).GetSafeNormal(),N(-D.Y,D.X,0.); Put(Cylinder,(i/2)%2?Black:White,Way[i]+N*(1.5*FMath::Sin(i*.62))+FVector(0.,0.,.036),{.62,.62,.012},D.Rotation()); }      // where a ball has bounced along it
        const double Z=KleedGrond(X(3900.),Y(96.),3.)+.05; Stroll({X(3926.),Y(112.)},{X(3902.),Y(97.)},Z,EFigure::Kids,7); Stroll({X(3896.),Y(95.)},{X(3874.),Y(89.)},Z,EFigure::Town,12); Stroll({X(3800.),Y(3.)},{X(3820.),Y(3.)},KleedGrond(X(3806.),Y(3.),3.)+.05,EFigure::Town,21);
        for(const FVector2D& P:{FVector2D(3912.,101.),FVector2D(3882.,91.)}) Pawn->Galas.Add({FVector(X(P.X),Y(P.Y),Z+6.),FLinearColor(1.f,.95f,.86f),1300.f,22.f,0});
        People_(3921.,105.6,40.,3); People_(3920.,104.4,60.,1);
    }
    // ---- From the sea: a ball as large as a house on the hill, that turns and gives light after dark.
    {
        const double Px=X(4290.),Py=Y(-36.),Z=Terrain(Px,Py); Put(Cylinder,0xb9b2a4,{Px,Py,Z+.35},{7.6,7.6,1.5}); Put(Cylinder,Black,{Px,Py,Z+1.35},{5.4,5.4,.6}); Put(Cylinder,White,{Px,Py,Z+1.95},{4.4,4.4,.6});
        Show.Balls.Add({{Px,Py,Z+8.0},FRotator::ZeroRotator,6.2,7.,-1}); for(double S:{0.,1.}) Pawn->Game.walls.push_back({Px,Py,S>0.?2.:3.5,S>0.?3.5:2.,Z+1.1}); Pawn->Game.walls.push_back({Px,Py,4.4,4.4,Z+14.}); Mark(Px,Py,7.,7.,0.,3);
        Pawn->Galas.Add({FVector(Px-9.,Py,Z+4.),FLinearColor(1.f,.95f,.86f),4200.f,40.f,0});
    }
}

// ---- The island of the fair: the gate over the road with its star, a street of lamps up to the entrance, a place for the car, and an arrow for whoever cannot read.
void FIslandBuilder::KleedKermis()
{
    const auto X=[](double V) { return at::KX(V+16.); }; const auto Y=[](double V) { return at::KY(V-1600.); };
    auto& Show=Pawn->WerfShow.Kleed; constexpr int Paint=0xe9e7df,Pink=0xff5d9e;
    const FTransform At=KleedPoort(TEXT("EilPoortKermis"),"kermis",{-836.,1659.5},10.2,1.35,9.5); Show.Stars.Add({At.TransformPosition(FVector(0.,0.,1200.))*.01,At.Rotator(),1.,38.,-1});
    Pawn->Galas.Add({At.TransformPosition(FVector(-900.,0.,1000.))*.01,FLinearColor(1.f,.80f,.90f),3600.f,34.f,0});
    // The street of lamps: an arch every so many metres, not where the road joins something.
    if(auto* Row=KitRow(TEXT("Rail"),TEXT("EilBoog"),900.f)) {
        const CountryRoad& R=RoadOf("kermis"); double From=0.,Best=1.e9; for(double S=0.;S<RoadLength(R);S+=1.) { const Waypoint W=RoadAt(R,S); const double D=FMath::Square(W.x-At.GetLocation().X*.01)+FMath::Square(W.y-At.GetLocation().Y*.01); if(D<Best) { Best=D; From=S; } }
        for(double S=From+27.;S<RoadLength(R)-8.;S+=26.) {
            const Waypoint P=RoadAt(R,S),Q=RoadAt(R,S+1.); const double Heading=FMath::RadiansToDegrees(FMath::Atan2(Q.y-P.y,Q.x-P.x)); const FVector N=FRotator(0.,Heading+90.,0.).Vector(); if(P.y>Y(1700.) && P.x>X(-705.)) break;
            Row->AddInstance(FTransform(FRotator(0.,Heading,0.),FVector(P.x,P.y,P.z-.08)*100.)); for(double T:{-1.,1.}) { const FVector C=FVector(P.x,P.y,P.z)+N*(T*8.7); KleedPaal(C.X,C.Y,.26,P.z+7.); Mark(C.X,C.Y,1.,1.,0.,8); if(Terrain(C.X,C.Y)<P.z-.1) Put(Cylinder,0x8a4fd0,{C.X,C.Y,P.z-.68},{1.1,1.1,1.3}); }
            Lantern({P.x,P.y,P.z+5.6},FLinearColor(1.f,.78f,.62f),900.,.5);
        }
    }
    // ---- The parking place in the bend, with two cars that he may take, and the way over the road to the entrance.
    {
        const TArray<FVector> Lot=KleedPad({{X(-740.),Y(1634.)},{X(-724.),Y(1634.)},{X(-709.),Y(1634.)}},30.,2.),In=KleedPad({{X(-709.),Y(1634.)},{X(-705.),Y(1634.)},{X(-701.),Y(1634.)}},8.,2.);
        Pave(Lot,30.,Road,.04,14.7,Paint,1.6); Pave(In,8.,Road,.05,0.,0,1.); const double Z=(Lot.Num()?Lot[Lot.Num()/2].Z:3.)+.04;
        for(double S:{-1.,1.}) for(int k=0;k<=9;k++) Put(Box,k%3==0?Pink:Paint,{X(-739.)+k*3.2,Y(1634.)+S*11.6,Z+.006},{.13,5.6,.02});
        for(double Px:{-738.,-712.}) StreetLight(X(Px),Y(1649.6),-90.,2); KleedBord(TEXT("Rad"),X(-706.4),Y(1645.),KleedGrond(X(-706.4),Y(1645.)),-90.,-1);
        for(int k=-6;k<=6;k++) if(k) Put(Box,Paint,{X(-696.)+k*1.04,Y(1652.),float(Surface(X(-696.)+k*1.04,Y(1652.)))+.075},{.52,3.4,.02});
        const TArray<FVector> Foot_=KleedPad({{X(-688.4),Y(1652.)},{X(-664.),Y(1652.)},{X(-640.),Y(1653.)},{X(-625.4),Y(1655.)}},4.6,2.); Pave(Foot_,4.6,plekveld::Square,.03,0.,0,.8);
        const TArray<FVector> Side_=KleedPad({{X(-714.6),Y(1648.9)},{X(-711.),Y(1651.6)},{X(-707.),Y(1652.)},{X(-703.4),Y(1652.)}},3.4,1.5); Pave(Side_,3.4,plekveld::Square,.03,0.,0,.8);
        for(int i=1;i+1<Foot_.Num();i+=5) for(double S:{-1.,1.}) { const FVector L=Foot_[i]+FVector(0.,S*3.1,0.); StreetLight(L.X,L.Y,S>0.?-90.:90.,3,Terrain(L.X,L.Y)); }
        const double Zf=KleedGrond(X(-660.),Y(1652.),3.)+.05; Stroll({X(-684.),Y(1651.)},{X(-634.),Y(1652.6)},Zf,EFigure::Town,4); Stroll({X(-630.),Y(1654.4)},{X(-680.),Y(1653.2)},Zf,EFigure::Kids,9);
        int n=0; for(const FVector2D& P:{FVector2D(-724.,1628.),FVector2D(-722.8,1628.4),FVector2D(-681.,1649.4),FVector2D(-634.,1650.6),FVector2D(-633.,1651.6)}) { Pawn->AddFolk(n%2?EFigure::Kids:EFigure::Town,5+n*3,X(P.X),Y(P.Y),KleedGrond(X(P.X),Y(P.Y))+.06,30.+n*50.,0.,n%2==0); ++n; }
    }
}

// ---- The look-out on the hill beside the runway: a round floor with a rail, three pairs of binoculars that really look (the same as the telescope at home), and
// a clearing in the wood in front of it. The hill is flat there (skate::Lookout), so what he stands on is the ground.
void FIslandBuilder::KleedUitkijk()
{
    using skate::Lookout; const double Heading=FMath::RadiansToDegrees(skate::LookoutTurn),Z=Lookout.z;
    if(!KitMesh(TEXT("Rail"),TEXT("EilUitkijk"),true)) return;
    const auto At=[&](double U,double V) { const double C=FMath::Cos(skate::LookoutTurn),S=FMath::Sin(skate::LookoutTurn); return FVector2D(Lookout.x+U*C-V*S,Lookout.y+U*S+V*C); };
    KleedStuk(TEXT("EilUitkijk"),Lookout.x,Lookout.y,Z-.10,Heading);
    for(int k=-3;k<=3;k++) { const double V=k*1.72,Half=FMath::Sqrt(FMath::Max(1.,36.-FMath::Square(FMath::Abs(V)-.4))); const FVector2D P=At(0.,V); Floors.Add({{P.X,P.Y,Z-.20},{Half*2.,1.9,.2},FRotator(0.,Heading,0.),false,0}); }
    Mark(Lookout.x,Lookout.y,6.6,6.6,Heading,3);
    // The rail stops him; behind it is open. The posts stand where the model has them.
    for(int k=0;k<=52;k++) { const double A=-PI+.42+k*(2.*PI-.84)/52.; const FVector2D P=At(5.82*FMath::Cos(A),5.82*FMath::Sin(A)); KleedPaal(P.X,P.Y,.17,Z+1.0); }
    for(double S:{-1.,1.}) { const FVector2D P=At(-2.75,S*3.55); KleedPaal(P.X,P.Y,.55,Z+.5); }
    // To the tower and the hall; to the planes on the runway; to the gate where the road comes in.
    struct FKijk { double At,X,Y; }; for(const FKijk& K:{FKijk{-.24,Pendel::HallX,Pendel::Y(-1236.)},FKijk{.22,430.,-1128.},FKijk{.72,120.,-1120.}}) {
        const FVector2D P=At(4.7*FMath::Cos(K.At),4.7*FMath::Sin(K.At)); const double Yaw=FMath::Atan2(K.Y-P.Y,K.X-P.X),Deg_=FMath::RadiansToDegrees(Yaw);
        KleedStuk(TEXT("EilKijker"),P.X,P.Y,Z,Deg_,300.f); KleedPaal(P.X,P.Y,.22,Z+1.25); Pawn->Game.spots.push_back({"telescoop",P.X-.72*FMath::Cos(Yaw),P.Y-.72*FMath::Sin(Yaw),Z,Yaw,1.2});
    }
    // A clearing towards the runway: grass and flowers, no trees before his eyes.
    for(int k=0;k<9;k++) { const FVector2D P=At(12.+k*11.,k*2.5); Mark(P.X,P.Y,6.2,9.+k*5.5,Heading,8); }
    for(int k=0;k<4;k++) { const FVector2D P=At(-7.55+k*.46,0.); Put(Box,k%2?0xb07a48:0xc08a55,{P.X,P.Y,Z-.055},{.44,3.1,.13},FRotator(0.,Heading,0.)); }
    int n=0; for(const FVector2D& Q:{FVector2D(3.6,-3.4),FVector2D(2.6,-3.9),FVector2D(-1.2,3.4)}) { const FVector2D P=At(Q.X,Q.Y); Pawn->AddFolk(n%2?EFigure::Kids:EFigure::Travel,4+n*7,P.X,P.Y,Z,Heading+(n<2?-25.:35.),0.,n==1); ++n; }
    for(double S:{-1.,1.}) { const FVector2D P=At(-5.6,S*3.2); Lantern({P.X,P.Y,Z+1.9},FLinearColor(1.f,.86f,.62f),420.,.25); }
    KleedBord(TEXT("Vlieg"),57.4,-1289.6,KleedGrond(57.4,-1289.6),180.,1);
}

// ---- His own hangar: the doors stand open, the lamps burn, a biplane waits with its nose to a strip of its own. What is solid of it: IslandHangar.inl.
void FIslandBuilder::KleedHangar()
{
    using skate::Home; if(!KitMesh(TEXT("Rail"),TEXT("EilHangar"),true)) return; Furnish(HangarInside,TEXT("Rail"));
    constexpr int Paint=0xe9e7df,Sun=0xf2b81e; auto& Show=Pawn->WerfShow.Kleed; const double Z=Home.z;
    Floors.Add({{Home.x,Home.y,Z-.1},{19.2,15.2,.2},FRotator::ZeroRotator,false,0}); Mark(Home.x,Home.y,9.8,7.8,0.,35);      // no ferns through his floor
    for(double S:{-1.,1.}) Lantern({Home.x+S*9.9,Home.y+8.2,Z+4.6},FLinearColor(1.f,.84f,.56f),760.,.35);
    Pawn->Galas.Add({{Home.x,Home.y+15.,Z+8.},FLinearColor(1.f,.90f,.72f),2600.f,30.f,0});
    // From its doors over the apron to the strip, with a yellow line to follow, and lamps along the strip.
    const TArray<FVector> Door=KleedPad({{Home.x,Home.y+7.3},{Home.x,Home.y+18.},{Home.x,Home.y+28.}},17.,2.),Lane=KleedPad({{126.,-1311.},{180.,-1311.6},{240.,-1311.},{316.,-1310.}},16.,2.);
    Pave(Door,17.,Runway,.05,0.,0,1.2); Pave(Lane,16.,Runway,.07,7.5,Paint,1.2); for(int i=0;i+1<Door.Num();i++) Put(Box,Sun,(Door[i]+Door[i+1])*.5+FVector(0.,0.,.062),{2.02,.22,.02},(Door[i+1]-Door[i]).Rotation());
    for(int i=3;i+2<Lane.Num();i+=4) Put(Box,Paint,(Lane[i]+Lane[i+1])*.5+FVector(0.,0.,.082),{3.2,.32,.02},(Lane[i+1]-Lane[i]).Rotation());
    for(double End:{0.,1.}) for(int k=-3;k<=3;k++) { const int i=End>0.?Lane.Num()-3:2; Put(Box,Paint,Lane[i]+FVector(0.,k*2.,.082),{5.,.9,.02},(Lane[i+1]-Lane[i-1]).Rotation()); }
    for(int i=1;i+1<Lane.Num();i+=6) for(double S:{-1.,1.}) { const FVector P=Lane[i]+FVector(0.,S*8.9,0.); Show.Blinks.Add({{P.X,P.Y,FMath::Max(P.Z,double(Terrain(P.X,P.Y)))+.16},i<4?1:i+8>Lane.Num()?2:0,.34,0.,0.,1.}); }
    KitPiece(nullptr,TEXT("Werf"),TEXT("WindzakMast"),{232.,-1324.,Terrain(232.,-1324.)},0.); KitPiece(nullptr,TEXT("Werf"),TEXT("Windzak"),{232.,-1324.,Terrain(232.,-1324.)},0.); KleedPaal(232.,-1324.,.2,Terrain(232.,-1324.)+7.); Mark(232.,-1324.,1.2,1.2,0.,8);
    KleedBord(TEXT("Vlieg"),219.4,-1268.6,KleedGrond(219.4,-1268.6),180.,-1);
    // The mechanic, and somebody who has come to look.
    Pawn->AddFolk(EFigure::Town,31,Home.x-6.2,Home.y+1.2,Z+.02,20.,0.,false); Pawn->AddFolk(EFigure::Kids,12,Home.x+7.2,Home.y+11.6,Terrain(Home.x+7.2,Home.y+11.6)+.06,-120.,0.,true);
}

// ---- The bowl for skateboards by the ring road of the island of sports. The ground itself has its shape (IslandSkate.cpp); here is what one sees of it.
void FIslandBuilder::KleedSkate()
{
    if(!KitMesh(TEXT("Rail"),TEXT("EilBak"),true)) return; const double Heading=FMath::RadiansToDegrees(skate::Turn);
    const auto At=[](double U,double V) { double X,Y; skate::Map(U,V,X,Y); return FVector2D(X,Y); };
    KleedStuk(TEXT("EilBak"),skate::X,skate::Y,skate::Floor+.012,Heading);
    // The drawn land stays under it everywhere, down to the bottom, and nothing grows on it.
    for(double U=-24.;U<=25.;U+=1.5) for(double V=-13.;V<=14.;V+=1.5) {
        double Low=99.; bool bIn=false; for(double Du:{-1.,0.,1.}) for(double Dv:{-1.,0.,1.}) { const double E=skate::Edge(U+Du*.95,V+Dv*.95); bIn|=E<skate::Deck-.3; Low=FMath::Min(Low,skate::Rise(U+Du*.95,V+Dv*.95)); }
        if(!bIn) continue; const FVector2D P=At(U,V); Floors.Add({{P.X,P.Y,skate::Floor+Low-.16},{1.7,1.7,.2},FRotator(0.,Heading,0.),false,0}); Mark(P.X,P.Y,1.4,1.4,Heading,3);
    }
    // Lamps over it on four masts, and the children on the edge who wait for their turn.
    for(double A:{.35,2.5,3.8,5.8}) {
        double Far=0.; for(double R=0.;R<45.;R+=.05) if(skate::Edge(R*FMath::Cos(A),1.+R*FMath::Sin(A))<skate::Deck-.55) Far=R; const FVector2D P=At(Far*FMath::Cos(A),1.+Far*FMath::Sin(A)),In=At(Far*.6*FMath::Cos(A),1.+Far*.6*FMath::Sin(A));
        const double Top=skate::Floor+skate::High; KleedPaal(P.X,P.Y,.16,Top+6.4); Lantern({FMath::Lerp(P.X,In.X,.05),FMath::Lerp(P.Y,In.Y,.05),Top+6.1},FLinearColor(1.f,.95f,.86f),1100.,.4); Pawn->Galas.Add({{In.X,In.Y,Top+5.5},FLinearColor(1.f,.95f,.88f),1500.f,18.f,0});
    }
    const double Deck=skate::Floor+skate::High+.01; const auto Edge=[&](double U,double S,double Out) { double V=0.; while(skate::Edge(U,V)<Out && FMath::Abs(V)<20.) V+=S*.05; return At(U,V); };
    int n=0; for(const FVector2D& Q:{FVector2D(-15.,1.),FVector2D(-13.8,1.),FVector2D(5.,1.),FVector2D(16.,-1.),FVector2D(17.1,-1.),FVector2D(-9.,-1.)}) { const FVector2D P=Edge(Q.X,Q.Y,1.5); Pawn->AddFolk(n%3==2?EFigure::Town:EFigure::Kids,2+n*5,P.X,P.Y,Deck,Heading+(Q.Y>0.?-90.:90.)+n%2*24.,0.,n%2==0); ++n; }
    for(const FVector2D& Q:{FVector2D(-4.,1.),FVector2D(10.,1.)}) { const FVector2D P=Edge(Q.X,Q.Y,2.5); Loose(TEXT("Bank"),Brittle::Bench,P.X,P.Y,Deck,Heading+90.,.4,.6); }
    // From the ring road up to the edge, past the board with the picture.
    const TArray<FVector> Way=KleedPad({{3660.4,81.},{3672.,86.},{3684.,90.},{3692.6,92.2}},4.6,1.5); Pave(Way,4.6,plekveld::Square,.03,0.,0,.8); const FVector2D B(3666.6,87.6); KleedBord(TEXT("Skate"),B.X,B.Y,KleedGrond(B.X,B.Y),-28.,-1);
    { const FVector P(3671.4,79.6,KleedGrond(3671.4,79.6,1.)-.04); KleedStuk(TEXT("EilPlank"),P.X,P.Y,P.Z,206.); for(double S:{-1.,0.,1.}) KleedPaal(P.X+S*.44,P.Y-S*.90,.45,P.Z+9.); Mark(P.X,P.Y,4.,4.,0.,8); Pawn->Galas.Add({P+FVector(-6.,-3.,4.),FLinearColor(1.f,.95f,.86f),900.f,16.f,0}); }
}

// ---- The stunt park: a gate on two piles of giant tyres, wide open to the ring road; every ramp a beast in its own colour with as many stars as it is high, and that colour on the
// ground before it; stands with children who cheer when he flies (FKleedShow::Stunt), tall flags, and tubes full of air that dance.
void FIslandBuilder::KleedStunt()
{
    if(!KitMesh(TEXT("Rail"),TEXT("EilStuntPoort"),true)) return;
    const auto X=[](double V) { return at::PX(V); }; const auto Y=[](double V) { return at::PY(V); }; auto& Show=Pawn->WerfShow.Kleed; constexpr int White=0xf4f2ec;
    // ---- The gates, one at each end of the asphalt; from the ring road one drives straight in.
    for(double E:{-1414.,-738.}) { KleedStuk(TEXT("EilStuntPoort"),X(E),Y(62.),Ground,E<-1000.?0.:180.); for(double S:{16.,108.}) { KleedPaal(X(E),Y(S),1.75,Ground+7.6); Mark(X(E),Y(S),3.2,3.2,0.,3); Pawn->Galas.Add({{X(E)-5.,Y(S),6.},FLinearColor(1.f,.93f,.82f),1500.f,22.f,0}); } Pawn->Galas.Add({{X(E)-9.,Y(62.),12.},FLinearColor(1.f,.95f,.86f),4200.f,46.f,0}); }
    { const TArray<FVector> In=KleedPad({{X(-1455.),Y(62.)},{X(-1435.),Y(62.)},{X(-1415.),Y(62.)}},36.,2.); Pave(In,36.,Road,.0,0.,0,1.6); }
    KleedBord(TEXT("Stunt"),X(-1446.),Y(84.4),KleedGrond(X(-1446.),Y(84.4)),0.,1); KleedBord(TEXT("Stunt"),X(-1438.),Y(39.6),KleedGrond(X(-1438.),Y(39.6)),0.,1);
    // ---- The ramps. The highest one stands on the grass beside the asphalt: it gets a lane of its own, before it and where he lands.
    struct FLook { const TCHAR* Name; double Run,Rise; int Stars,Tint,Light; };
    static const FLook Looks[]={{TEXT("EilSchansKikker"),24.,7.,1,0x43b449,0xa6ec86},{TEXT("EilSchansHaai"),32.,13.,2,0x2f86d8,0x9fd6fa},{TEXT("EilSchansRaket"),44.,22.,3,0xe8432f,0xffc91f},{TEXT("EilSchansMonster"),34.,16.,3,0x8a4fd0,0xffc91f}};
    for(const Ramp& R:Ramps) {
        if(R.north || R.base!=Ground || R.start<X(-1430.) || R.start>X(-740.) || FMath::Abs(R.y-Y(50.))>70.) continue;
        for(const FLook& L:Looks) if(L.Run==R.run && L.Rise==R.rise) {
            KleedStuk(L.Name,R.start,R.y,Ground,R.dir>0.?0.:180.); double Z=3.024; const double D=R.dir;
            if(R.y<Y(9.)) { const TArray<FVector> Up=KleedPad({{R.start-D*150.,R.y},{R.start-D*70.,R.y},{R.start+D*2.,R.y}},15.,2.),Down=KleedPad({{R.start+D*(R.run-1.),R.y},{R.start+D*160.,R.y},{R.start+D*300.,R.y}},15.,2.); Pave(Up,15.,Road,.02,0.,0,1.); Pave(Down,15.,Road,.02,0.,0,1.); Z=3.034; }
            for(double S:{-1.,1.}) Put(Box,L.Tint,{R.start-D*31.,R.y+S*(R.half-.3),Z},{61.,.42,.02});
            for(int k=0;k<6;k++) for(double S:{-1.,1.}) Put(Box,k%2?L.Light:L.Tint,{R.start-D*(9.+k*6.),R.y+S*1.40,Z+.002},{3.5,1.0,.02},FRotator(0.,FMath::RadiansToDegrees(FMath::Atan2(S*2.8,-D*2.1)),0.));      // arrows
            for(int k=0;k<L.Stars;k++) KleedStuk(TEXT("EilVerfSter"),R.start-D*56.,R.y+(k-(L.Stars-1)*.5)*4.4,Z+.004,D>0.?90.:-90.,300.f);
            Pawn->Galas.Add({{R.start-D*8.,R.y,Ground+8.},FLinearColor(1.f,.95f,.86f),2600.f,30.f,0}); Pawn->Galas.Add({{R.start+D*(R.run+9.),R.y,Ground+7.},FLinearColor(1.f,.93f,.82f),2600.f,30.f,0});
        }
    }
    // ---- The stands: beside where he lands from the giant one, and along the lane of the highest one.
    const FVector2D Stand[]={{X(-1232.),Y(115.)},{X(-1060.),Y(-13.)}};
    for(int k=0;k<2;k++) { Mark(Stand[k].X,Stand[k].Y+(k?-7.:7.),33.,9.5,0.,3); Tribune(Stand[k].X,Stand[k].Y,KleedGrond(Stand[k].X,Stand[k].Y+(k?-6.:6.),20.)-.02,k?90.:-90.,60.,k?1:2,2); }
    // ---- Tall flags along the kerbs, and the tubes that dance: beside the gate he comes in by, and at the ends of the stands.
    int n=0; for(double Px=-1396.;Px<-760.;Px+=16.) for(double S:{-1.,1.}) { const double Qx=X(Px),Qy=S>0.?Y(111.6):Y(12.2); ++n; if(S<0. || FMath::Abs(Qx-Stand[0].X)<34.) continue; static const TCHAR* const Flags[]={TEXT("EilVaanA"),TEXT("EilVaanB"),TEXT("EilVaanC")}; KleedStuk(Flags[(n/2)%3],Qx,Qy,Terrain(Qx,Qy)-.02,(n*37)%50+65.,340.f); Mark(Qx,Qy,.8,.8,0.,8); }
    const struct { double X,Y,Yaw,Size; } Pops[]={{-1409.,21.4,90.,1.25},{-1409.,102.6,-90.,1.25},{-1266.,117.,-90.,1.1},{-1198.,117.,-90.,1.1},{-1026.,-12.,90.,1.1}};
    for(const auto& P:Pops) { const double Qx=X(P.X),Qy=Y(P.Y),Z=FMath::Max(double(Terrain(Qx,Qy)),P.Y>14. && P.Y<110.?3.015:0.); KleedStuk(TEXT("EilPopVoet"),Qx,Qy,Z,0.,450.f); KleedPaal(Qx,Qy,.8,Z+.7); Mark(Qx,Qy,1.6,1.6,0.,8); Show.Dancers.Add({{Qx,Qy,Z+.45},P.Yaw,P.Size}); }
    // ---- People: at the fence, on their way to the stand, and a boy who points.
    const double Zs=KleedGrond(X(-1300.),Y(114.),4.)+.05; Stroll({X(-1350.),Y(114.6)},{X(-1270.),Y(114.6)},Zs,EFigure::Kids,11); Stroll({X(-1272.),Y(116.)},{X(-1356.),Y(116.)},Zs,EFigure::Town,17);
    int Nth=0; for(const FVector2D& P:{FVector2D(-1312.,112.4),FVector2D(-1310.6,112.6),FVector2D(-1290.,112.3),FVector2D(-1190.,112.5),FVector2D(-1188.8,112.9),FVector2D(-1404.,113.6)}) { Pawn->AddFolk(Nth%2?EFigure::Town:EFigure::Kids,2+Nth*3,X(P.X),Y(P.Y),KleedGrond(X(P.X),Y(P.Y))+.05,-90.+(Nth%3-1)*24.,0.,Nth%2==0); ++Nth; }
}

// ---- The beach on the south coast of the island of sports, seen from the ring road through an opening in the trees: a net to play at, huts in a row, ice cream, castles of sand and balls.
void FIslandBuilder::KleedStrand()
{
    const auto X=[](double V) { return at::SX(V-3168.); }; const auto Y=[](double V) { return at::SY(V); }; const auto G=[&](double Px,double Py) { return double(Terrain(X(Px),Y(Py))); };
    Mark(X(3890.),Y(390.),46.,41.,0.,8); Mark(X(3890.),Y(408.),46.,30.,0.,8);
    { const TArray<FVector> Way=KleedPad({{X(3890.),Y(348.)},{X(3888.),Y(362.)},{X(3891.),Y(376.)},{X(3890.),Y(386.)}},5.,2.); Pave(Way,5.,plekveld::Square,.03,0.,0,.8); for(int i=2;i+1<Way.Num();i+=6) for(double S:{-1.,1.}) KleedStuk(TEXT("EilVaanB"),Way[i].X+S*3.4,Way[i].Y,G(Way[i].X-X(0.)+S*3.4,Way[i].Y-Y(0.))-.02,80.,300.f); }
    KleedBord(TEXT("Bal"),X(3896.),Y(351.5),G(3896.,351.5),0.,0);
    // The net stands across the beach; four who play and three who look on.
    Stad(TEXT("Strandnet"),X(3866.),Y(397.),G(3866.,397.),90.); int n=0;
    for(const FVector& P:{FVector(3861.5,394.,0.),FVector(3861.,400.,10.),FVector(3870.5,394.5,180.),FVector(3871.,400.4,170.),FVector(3866.,389.6,90.),FVector(3864.6,389.2,90.),FVector(3868.,389.4,90.)}) { Pawn->AddFolk(n%2?EFigure::Town:EFigure::Kids,4+n*3,X(P.X),Y(P.Y),G(P.X,P.Y)+.03,P.Z,0.,n%2==0); ++n; }
    // Who watches the water, and the ice cream.
    { const double H=G(3906.,404.); Stad(TEXT("Reddertoren"),X(3906.),Y(404.),H,90.); Wall(X(3906.),Y(404.),3.4,3.4,H+4.2); }
    { const double H=G(3899.,379.); Stad(TEXT("IJskiosk"),X(3899.),Y(379.),H+.02,-90.); Wall(X(3899.),Y(379.),4.2,4.2,H+3.2); Lantern({X(3899.),Y(375.6),H+2.6},FLinearColor(1.f,.80f,.55f),520.,.4); for(int k=0;k<3;k++) Pawn->AddFolk(k==1?EFigure::Town:EFigure::Kids,6+k*5,X(3897.6+k*1.3),Y(374.8-k*.5),G(3897.6+k*1.3,374.8)+.03,90.,0.,true); }
    for(int k=0;k<5;k++) { const double Px=3910.+k*5.4,Py=379.6-.4*FMath::Sin(k*1.7),H=G(Px,Py)+.08; Stad(*FString::Printf(TEXT("Strandhuis%d"),(k*3+1)%8),X(Px),Y(Py),H,90.); Wall(X(Px),Y(Py),3.6,3.6,H+3.); if(k%2) Lantern({X(Px),Y(Py)+2.3,H+2.7},FLinearColor(1.f,.80f,.55f),240.,.3); }
    // Umbrellas, castles as big as he is that may fall over, and balls.
    n=0; for(int i=0;i<34;i++) { const double Px=3852.+(i*47%79),Py=389.+(i*29%31)+(i%3)*.7,H=G(Px,Py); if(H<1.0 || H>2.75 || (FMath::Abs(Px-3866.)<12.5 && Py<407.) || FMath::Square(Px-3906.)+FMath::Square(Py-404.)<30. || FMath::Abs(Px-3890.)<5.) continue; if(n<15) BeachShade(n++,X(Px),Y(Py),H); }
    const double Castles[][2]={{3890.,410.},{3878.,412.},{3914.,411.},{3925.,407.}};
    for(int i=0;i<4;i++) { const double Px=X(Castles[i][0]),Py=Y(Castles[i][1]),H=Terrain(Px,Py),W=1.5+.25*(i%3); Wall(Px,Py,W*2.3,W*2.3,H+W); Weak(Brittle::Hay,[&]{ Stad(*FString::Printf(TEXT("Zandkasteel%d"),i%4),Px,Py,H,180.+i*13.-39.,-1,-1,1.,W); },LastWall()); }
    for(int i=0;i<5;i++) Pawn->Game.AddProp(Toy::Ball,X(3884.+(i%3)*3.6),Y(395.+(i/3)*4.4),i*.7,1.2+.35*(i%3));
    Stroll({X(3856.),Y(415.)},{X(3928.),Y(415.)},G(3892.,415.)+.03,EFigure::Kids,13); Stroll({X(3926.),Y(387.)},{X(3896.),Y(388.)},G(3911.,387.5)+.05,EFigure::Town,8);
    for(double Px:{3866.,3912.}) Pawn->Galas.Add({{X(Px),Y(390.),8.},FLinearColor(1.f,.90f,.74f),2200.f,30.f,0});
}

// ---- The jetties of the boats between the islands (IslandVeer.h): a floating one the boat lies against, a gangway to the shore, a board with a picture of where it goes.
void FIslandBuilder::KleedSteigers()
{
    if(!KitMesh(TEXT("Rail"),TEXT("EilSteiger"),true)) return; auto& G=Pawn->Game; int n=0;
    for(const veer::Jetty& J:veer::Jetties) {
        // From along and away from the water side to the map.
        const auto At=[&](double U,double V) { return J.along?FVector2D(J.x+U,J.y-J.side*V):FVector2D(J.x-J.side*V,J.y+U); };
        const auto Slab_=[&](double U,double V,double HalfU,double HalfV,double Top,double Low,bool bDeck) { const FVector2D P=At(U,V); G.walls.push_back({P.X,P.Y,J.along?HalfU:HalfV,J.along?HalfV:HalfU,Top,Low,bDeck}); };
        KleedStuk(TEXT("EilSteiger"),J.x,J.y,0.,J.along?(J.side>0.?180.:0.):(J.side>0.?90.:-90.));
        Slab_(0.,0.,8.,1.5,.95,.4,true); for(double S:{-1.,1.}) { Slab_(S*4.75,1.40,3.05,.06,1.85,.95,false); Slab_(S*7.8,.05,.06,1.35,1.85,.95,false); Slab_(S*6.9,1.1,.07,.07,3.6,.95,false); const FVector2D L=At(S*6.9,1.1); Lantern({L.X,L.Y,3.82},FLinearColor(1.f,.90f,.70f),900.,.5); }
        { const double Way=J.along?(J.side>0.?-1.:1.):(J.side>0.?1.:-1.); Slab_(Way*(J.along?-4.5:-4.5),.98,1.5,.26,1.42,.95,true); }
        const int Pieces=int(J.gang/6.+.5); for(int k=0;k<Pieces;k++) { const FVector2D P=At(0.,4.5+k*6.); KleedStuk(TEXT("EilLoopbrug"),P.X,P.Y,.95,J.along?90.:0.); }
        Slab_(0.,1.5+J.gang*.5,1.25,J.gang*.5,.95,.6,true); for(double S:{-1.,1.}) Slab_(S*1.18,1.5+J.gang*.5,.06,J.gang*.5,1.82,.95,false);
        // The board on the shore: a wheel or a ball where one goes there, a boat on the side of the fair and the stadium.
        const bool bBack=n%2==1; const FVector2D B=At(3.4,J.gang+3.2),F=At(-2.6,J.gang+2.6); if(Terrain(B.X,B.Y)>.3) KleedBord(bBack?TEXT("Boot"):n<2?TEXT("Rad"):TEXT("Bal"),B.X,B.Y,KleedGrond(B.X,B.Y),J.along?-90.*J.side:J.side>0.?180.:0.,1);
        if(Terrain(F.X,F.Y)>.3) Pawn->AddFolk(n%2?EFigure::Kids:EFigure::Town,7+n*3,F.X,F.Y,Terrain(F.X,F.Y)+.02,(J.along?90.*J.side:J.side>0.?0.:180.)+15.,0.,true);
        { const FVector2D Q=At(5.2,.4); Pawn->AddFolk(n%2?EFigure::Town:EFigure::Kids,12+n*5,Q.X,Q.Y,.95,(J.along?90.*J.side:J.side>0.?0.:180.),0.,n%2==0); }
        ++n;
    }
    // From the pier at home, from the road to the stadium and from the bowl a path leads to them (that of the fair goes on to the ghost house). A board where it begins.
    const auto Trail=[&](const TArray<FVector2D>& Points,const TCHAR* Kind,double Heading,int Arrow) {
        const TArray<FVector> Path=KleedPad(Points,3.2,1.5); Pave(Path,3.2,plekveld::Square,.03,0.,0,.7); const FVector A=Path[1],D=(Path[1]-Path[0]).GetSafeNormal(); const double Bx=A.X-D.Y*2.6,By=A.Y+D.X*2.6;
        KleedBord(Kind,Bx,By,KleedGrond(Bx,By),Heading,Arrow); for(int i=4;i+2<Path.Num();i+=9) { const FVector T=(Path[i+1]-Path[i]).GetSafeNormal(); const double Lx=Path[i].X-T.Y*2.5,Ly=Path[i].Y+T.X*2.5; StreetLight(Lx,Ly,FMath::RadiansToDegrees(FMath::Atan2(-T.X,T.Y)),3,Terrain(Lx,Ly)); }
    };
    const veer::Jetty &H=veer::Jetties[0],&C=veer::Jetties[2],&B=veer::Jetties[3];
    Trail({{-397.,95.},{-384.,102.},{-368.,112.},{H.x,122.},{H.x,H.y-H.gang-1.}},TEXT("Rad"),-60.,1); Trail({{3222.,780.},{3224.,806.},{3231.,834.},{3239.,C.y-1.},{C.x-C.gang-1.,C.y}},TEXT("Bal"),20.,1);
    Trail({{at::SX(466.),at::SY(94.)},{at::SX(448.),at::SY(90.)},{at::SX(430.),at::SY(84.)},{B.x,B.y+B.gang+1.}},TEXT("Boot"),200.,1);
}

// ---- The ghost house of the fair (IslandSpook.inl): the first thing one sees from the boat. A paved square before it, pumpkins that show the way, the path to the gate of the fair.
void FIslandBuilder::KleedSpook()
{
    if(!KitMesh(TEXT("Rail"),TEXT("EilSpookhuis"),true)) return; using namespace spook; Furnish(SpookInside,TEXT("Rail"));
    Floors.Add({{X,Y+10.,Z-.12},{28.6,20.6,.2},FRotator::ZeroRotator,false,0}); Mark(X,Y+6.,14.6,14.8,0.,35); Put(Box,0x6d5f86,{X,Y-4.2,Z-.07},{29.,8.4,.14});
    const auto Pumpkin=[&](double Px,double Py,double Size,double Heading) { if(auto* One=KitPiece(nullptr,TEXT("Rail"),TEXT("EilPompoen"),{Px,Py,double(Terrain(Px,Py))+.02},Heading)) { One->SetRelativeScale3D(FVector(Size)); One->SetCullDistance(30000.f); } Mark(Px,Py,.8,.8,0.,8); if(Size>1.2) { KleedPaal(Px,Py,.30*Size,Terrain(Px,Py)+.55*Size); Lantern({Px,Py,Terrain(Px,Py)+.9*Size},FLinearColor(1.f,.62f,.22f),260.,.3); } };
    // From the jetty straight to its nose; there to the right, to the gate of the fair.
    const veer::Jetty& J=veer::Jetties[1]; const double Shore=J.y+1.5+J.gang; const TArray<FVector> Way=KleedPad({{J.x,Shore-1.2},{J.x,Shore+20.},{X-3.,Y-34.},{X-1.,Y-16.},{X-1.,Y-8.2}},5.,2.),Gate=KleedPad({{X-3.,Y-22.},{X-24.,Y-17.},{X-62.,Y+2.},{X-98.,Y+34.},{at::KX(-601.4),at::KY(53.)}},5.,2.);
    Pave(Way,5.,plekveld::Square,.04,0.,0,.8); Pave(Gate,5.,plekveld::Square,.03,0.,0,.8);
    for(int i=4;i+3<Way.Num();i+=4) for(double S:{-1.,1.}) { const FVector D=(Way[i+1]-Way[i]).GetSafeNormal(); Pumpkin(Way[i].X-D.Y*S*3.4,Way[i].Y+D.X*S*3.4,i%8==0?1.6:1.0,FMath::RadiansToDegrees(FMath::Atan2(-D.X*S,D.Y*S))+S*30.); }
    for(int i=6;i+2<Gate.Num();i+=8) { const FVector D=(Gate[i+1]-Gate[i]).GetSafeNormal(); const double S=(i/8)%2?1.:-1.,Lx=Gate[i].X-D.Y*S*3.4,Ly=Gate[i].Y+D.X*S*3.4; StreetLight(Lx,Ly,FMath::RadiansToDegrees(FMath::Atan2(-D.X*S,D.Y*S)),3,Terrain(Lx,Ly)); }
    for(const FVector& P:{FVector(-12.6,-8.8,2.2),FVector(12.8,-8.8,2.2),FVector(-15.8,-1.,1.4),FVector(15.8,-1.2,1.4)}) Pumpkin(X+P.X,Y+P.Y,P.Z,-90.);
    KleedBord(TEXT("Spook"),X-8.6,Y-12.6,KleedGrond(X-8.6,Y-12.6),-90.,1); KleedBord(TEXT("Rad"),X-9.4,Y-26.6,KleedGrond(X-9.4,Y-26.6),-60.,1); KleedBord(TEXT("Boot"),at::KX(-597.),at::KY(49.),KleedGrond(at::KX(-597.),at::KY(49.)),180.,-1);
    for(double S:{-7.,7.}) Lantern({X+S,Y-5.4,Z+2.95},FLinearColor(1.f,.66f,.28f),900.,.35); Pawn->Galas.Add({{X,Y-15.,Z+3.},FLinearColor(.80f,.58f,1.f),340.f,40.f,0}); Pawn->Galas.Add({{X+7.,Y-9.,Z+12.},FLinearColor(1.f,.96f,.86f),260.f,24.f,0});
    int n=0; for(const FVector2D& P:{FVector2D(-5.4,-4.6),FVector2D(-4.3,-4.8),FVector2D(-3.2,-4.4),FVector2D(4.8,-4.7),FVector2D(-10.8,-9.6),FVector2D(3.4,-11.8)}) { Pawn->AddFolk(n%3==1?EFigure::Town:EFigure::Kids,1+n*4,X+P.X,Y+P.Y,P.Y>-5.6?Z+.30:FMath::Max(double(Terrain(X+P.X,Y+P.Y))+.03,Z+.0),n<4?85.+n*12.:70.,0.,n%2==0); ++n; }
    const double Zs=KleedGrond(X-60.,Y+2.,4.)+.05; Stroll({X-26.,Y-15.4},{X-94.,Y+30.},Zs,EFigure::Kids,13); Stroll({X-98.,Y+35.},{X-30.,Y-13.},Zs,EFigure::Town,9);
}

// ---- The green in the valley at home: the house of his brother (IslandBroer.inl) with its garden on the play street, swings, a trampoline and two ducks to ride on, lamps, a bench.
void FIslandBuilder::KleedVallei()
{
    if(!KitMesh(TEXT("Rail"),TEXT("EilHuisje"),true)) return; Furnish(BroerInside,TEXT("Rail"));
    const double X=BroerInside.x,Y=BroerInside.y,Z=BroerInside.z;
    Floors.Add({{X,Y-5.,Z-.12},{12.2,10.2,.2},FRotator::ZeroRotator,false,0}); Mark(X-3.,Y+3.,34.,18.,0.,8); Mark(X-24.,Y-5.,15.,16.,0.,8);      // bit 8: a lawn, mown and green, no trees on it (bits 1 and 2 would lay gravel)
    const TArray<FVector> Path=KleedPad({{X,Y+9.4},{X-.4,Y+13.},{X-1.,Y+17.},{X-1.2,Y+22.4}},2.6,1.); Pave(Path,2.6,Cobbles,.03,0.,0,.5);
    const auto Down=[&](double Dx,double Dy) { return FVector(X+Dx,Y+Dy,KleedGrond(X+Dx,Y+Dy,1.)); };
    { const FVector A=Down(-24.,-13.),B=Down(-27.,-1.),C=Down(-21.6,7.),D=Down(-18.6,9.6); Swings({A.X,A.Y},A.Z,20.); Trampoline({B.X,B.Y},B.Z,0.); SpringDuck({C.X,C.Y},C.Z,60.); SpringDuck({D.X,D.Y},D.Z,30.); }
    // Lamps along the play street, and his brother in front of the gate with two friends; their mother on the way to the swings.
    { const CountryRoad& R=RoadOf("speelstraat"); int n=0; for(double S=18.;S<RoadLength(R)-14.;S+=22.) { const Waypoint A=RoadAt(R,S),B=RoadAt(R,S+1.); if(A.x>-690. && A.x<-512.) continue; ++n; const double H=FMath::Atan2(B.y-A.y,B.x-A.x),Side=n%2?1.:-1.,Lx=A.x-FMath::Sin(H)*Side*4.6,Ly=A.y+FMath::Cos(H)*Side*4.6; StreetLight(Lx,Ly,FMath::RadiansToDegrees(H)+(n%2?90.:-90.)+180.,3,Terrain(Lx,Ly)); } }
    int n=0; for(const FVector& P:{FVector(2.6,11.6,95.),FVector(-4.2,12.4,60.),FVector(-18.,-7.,200.),FVector(-21.,2.,190.)}) { const FVector G=Down(P.X,P.Y); Pawn->AddFolk(n==3?EFigure::Town:EFigure::Kids,2+n*5,G.X,G.Y,G.Z+.02,P.Z,0.,n<2); ++n; }
    Lantern({X-1.75,Y+.36,Z+1.95},FLinearColor(1.f,.82f,.52f),260.,.13); for(double S:{-1.3,1.3}) Lantern({X+S,Y+10.,Z+1.25},FLinearColor(1.f,.90f,.72f),240.,.17);
    Pawn->Galas.Add({{X,Y+7.,Z+5.},FLinearColor(1.f,.88f,.68f),420.f,18.f,0});
}

// ---- From the sea and out of the air each of the three tells what it is, at night as well: the light of the control tower that turns from white to green, the light masts of the stadium.
void FIslandBuilder::KleedSkyline()
{
    auto& Show=Pawn->WerfShow.Kleed; const double Tx=at::VX(705.-392.),Ty=at::VY(-1071.+1128.);
    Put(Cylinder,0xd9d6cc,{Tx,Ty,34.1},{.5,.5,2.6}); Show.Blinks.Add({{Tx,Ty,35.9},0,3.2,3.2,0.,.40}); Show.Blinks.Add({{Tx,Ty,35.9},1,3.2,3.2,.5,.40});
    // The giant aeroplane at the end of the island (Tools/rail/eiland6.py): over the trees from the train, the bridge, the boat and the city. It climbs towards who arrives.
    if(KitMesh(TEXT("Rail"),TEXT("EilReus"),true)) {
        const FTransform At(FRotator(0.,155.,0.),FVector(1190.,-1036.,Terrain(1190.,-1036.))*100.); const auto On=[&](double A,double B,double C) { return At.TransformPosition(FVector(A,B,C)*100.)*.01; };
        KleedStuk(TEXT("EilReus"),1190.,-1036.,Terrain(1190.,-1036.),155.); const FVector Bed=On(-25.5,0.,0.); Mark(Bed.X,Bed.Y,12.5,12.5,0.,3); Mark(1190.,-1036.,34.,14.,155.,8);
        Show.Blinks.Add({On(23.4,-18.0,38.6),2,2.2,1.8,0.,.5}); Show.Blinks.Add({On(23.4,18.0,43.6),1,2.2,1.8,0.,.5}); Show.Blinks.Add({On(5.6,0.,41.6),0,2.4,1.8,.5,.3});
        for(const FVector& L:{FVector(-8.,-15.,5.),FVector(-8.,15.,5.),FVector(26.,0.,20.)}) Pawn->Galas.Add({On(L.X,L.Y,L.Z),FLinearColor(1.f,.95f,.88f),L.Z>9.?7000.f:5000.f,46.f,0});
        for(int k=0;k<8;k++) { const double A=k*PI/4.+.2; const FVector P=On(-25.5+13.2*FMath::Cos(A),13.2*FMath::Sin(A),0.); if(k%2) continue; Put(Cylinder,0xd8d2c4,{P.X,P.Y,P.Z+.4},{.24,.24,1.3}); Lantern({P.X,P.Y,P.Z+1.2},FLinearColor(1.f,.90f,.72f),520.,.22); KleedPaal(P.X,P.Y,.15,P.Z+1.3); }
        const FVector2D Kids_[]={{-38.4,1.},{-37.8,2.6},{-27.,14.2}}; int n=0; for(const FVector2D& K:Kids_) { const FVector P=On(K.X,K.Y,0.); Pawn->AddFolk(n==2?EFigure::Travel:EFigure::Kids,6+n*5,P.X,P.Y,KleedGrond(P.X,P.Y)+.02,155.+(n==2?-90.:0.),0.,n%2==0); ++n; }
    }
    for(double U:{692.,830.}) for(double V:{-54.,54.}) Show.Blinks.Add({{at::SX(U),at::SY(V),54.6},2,1.7,2.2,U>700.?.5:0.,.55});
    // ---- Three signs in the sky (Tools/rail/eiland7.py): from two kilometres out at sea he sees which island it is, and at night they shine. All three stand still and stop him.
    auto& Walls=Pawn->Game.walls; const auto Loose=[&](const TCHAR* Name,double X_,double Y_,double Z_,double Heading) { auto* One=KleedStuk(Name,X_,Y_,Z_,Heading); if(One && Z_>20.) One->SetCastShadow(false); return One; };
    // The airship at its mast: beside the ring road, its nose towards the hall, so that whoever steps out of the train sees it at once.
    if(KitMesh(TEXT("Rail"),TEXT("EilLuchtschip"),true)) {
        const double Mx=1036.,My=-1206.,Mz=Terrain(1036.,-1206.)-.17,Tall=44.,Heading=155.; const FTransform At(FRotator(0.,Heading,0.),FVector(Mx,My,Mz+Tall)*100.);
        const auto On=[&](double A,double B,double C) { return At.TransformPosition(FVector(A,B,C)*100.)*.01; }; const Askew Turn=Askew(FMath::DegreesToRadians(Heading));
        KleedStuk(TEXT("EilMast"),Mx,My,Mz,Heading); Loose(TEXT("EilLuchtschip"),Mx,My,Mz+Tall,Heading);
        Mark(Mx,My,10.5,10.5,0.,3); const FVector Mid=On(-44.,0.,0.); Mark(Mid.X,Mid.Y,48.,20.,Heading,8);
        for(const auto& B:{FVector(3.5,-1.e6,15.),FVector(2.5,15.,30.),FVector(1.7,30.,41.),FVector(2.7,40.9,42.3)}) Walls.push_back({Mx,My,B.X,B.X,Mz+B.Z,B.Y<0.?-1.e9:Mz+B.Y,false,Turn});
        const auto Thick=[](double S) { const double U=FMath::Clamp(S/84.,0.,1.); return 11.5*FMath::Sqrt(U)*FMath::Pow(1.-U,.60)/(FMath::Sqrt(.4545)*FMath::Pow(.5455,.60)); };
        for(double S=3.5;S<82.;S+=7.) { const double R=Thick(S); const FVector P=On(-S,0.,0.); for(const auto& B:{FVector2D(.94,.42),FVector2D(.74,.74),FVector2D(.42,.94)}) Walls.push_back({P.X,P.Y,3.6,R*B.X,P.Z+R*B.Y,P.Z-R*B.Y,false,Turn}); }
        { const FVector P=On(-37.6,0.,-12.3); Walls.push_back({P.X,P.Y,8.4,1.6,P.Z+1.7,P.Z-1.7,false,Turn}); }
        for(double S:{-1.,1.}) { const FVector P=On(-49.6,S*9.6,-9.),Q=On(-73.,S*8.6,0.),V=On(-73.,0.,S*8.6); Walls.push_back({P.X,P.Y,2.,1.2,P.Z+1.,P.Z-1.,false,Turn}); Walls.push_back({Q.X,Q.Y,6.4,4.3,Q.Z+.3,Q.Z-.3,false,Turn}); Walls.push_back({V.X,V.Y,6.4,.3,V.Z+4.3,V.Z-4.3,false,Turn}); }
        for(const FVector2D& W:{FVector2D(-66.,-17.),FVector2D(-66.,17.),FVector2D(-22.,-15.),FVector2D(-22.,15.)}) { const FVector P=On(W.X,W.Y,0.); KleedPaal(P.X,P.Y,1.3,Mz+.9); }
        Show.Blinks.Add({On(.9,0.,1.2),2,2.4,2.2,0.,.5}); Show.Blinks.Add({On(-84.4,0.,0.),0,2.2,1.8,.5,.35}); Show.Blinks.Add({On(-78.,13.2,0.),1,2.,1.8,0.,.5}); Show.Blinks.Add({On(-78.,-13.2,0.),2,2.,1.8,0.,.5}); Show.Blinks.Add({On(-38.,0.,11.8),0,2.2,1.8,.25,.35});
        for(int k=0;k<6;k++) { const double A=k*PI/3.+.3; Lantern({Mx+7.6*FMath::Cos(A),My+7.6*FMath::Sin(A),Mz+1.1},FLinearColor(1.f,.90f,.72f),420.,.22); Put(Cylinder,0xd8d2c4,{Mx+7.6*FMath::Cos(A),My+7.6*FMath::Sin(A),Mz+.65},{.22,.22,1.}); KleedPaal(Mx+7.6*FMath::Cos(A),My+7.6*FMath::Sin(A),.14,Mz+1.2); }
        const FVector2D Look[]={{Mx-12.,My-2.},{Mx-12.6,My-.4},{Mx-9.6,My+9.8}}; int n=0; for(const FVector2D& L:Look) { Pawn->AddFolk(n==2?EFigure::Travel:EFigure::Kids,3+n*4,L.X,L.Y,KleedGrond(L.X,L.Y)+.02,n==2?-60.:0.,0.,n%2==0); ++n; }
    }
    // The giant ball over the entrance of the stadium, on four lines: two to the light masts, two to weights on the square.
    if(KitMesh(TEXT("Rail"),TEXT("EilReuzebal"),true)) {
        const FVector Ball(3812.,0.,90.); constexpr double R=21.; Loose(TEXT("EilReuzebal"),Ball.X,Ball.Y,Ball.Z,0.);
        for(int k=-2;k<=2;k++) { const double High=k*8.2,Half=FMath::Sqrt(R*R-High*High); Walls.push_back({Ball.X,Ball.Y,Half*.92,Half*.52,Ball.Z+High+4.1,Ball.Z+High-4.1}); Walls.push_back({Ball.X,Ball.Y,Half*.52,Half*.92,Ball.Z+High+4.1,Ball.Z+High-4.1}); }
        const FVector Ends[]={{at::SX(692.),at::SY(-54.),54.3},{at::SX(692.),at::SY(54.),54.3},{3797.,-31.,Terrain(3797.,-31.)+1.1},{3806.,34.,Terrain(3806.,34.)+1.1}};
        for(const FVector& E:Ends) {
            const FVector Way=(E-Ball).GetSafeNormal(),From=Ball+Way*(R-.3); const bool bLow=E.Z<20.; Put(Cylinder,0xc9ced0,(From+E)*.5,{.18,.18,(E-From).Size()},FRotationMatrix::MakeFromZ(E-From).Rotator()); Put(Cylinder,0xffc91f,From+Way*.4,{2.,2.,1.2},FRotationMatrix::MakeFromZ(Way).Rotator());
            if(bLow) { Put(Cylinder,0xffc91f,{E.X,E.Y,E.Z-.75},{2.8,2.8,1.7}); KleedPaal(E.X,E.Y,1.35,E.Z+.1); Mark(E.X,E.Y,2.4,2.4,0.,8); }
        }
        Show.Blinks.Add({Ball+FVector(0.,0.,R+.5),2,2.4,2.2,0.,.5});
    }
    // The present on the hill of the fair, and what flies out of it.
    if(KitMesh(TEXT("Rail"),TEXT("EilTros"),true)) {
        const double Px=-906.,Py=1764.,Pz=Terrain(Px,Py)-.1; Loose(TEXT("EilTros"),Px,Py,Pz,0.); Mark(Px,Py,24.,24.,0.,8); Walls.push_back({Px,Py,4.1,4.1,Pz+4.9}); Walls.push_back({Px,Py,4.35,4.35,Pz+6.4,Pz+4.9});
        static const double Tros[][4]={{0,0,73,7.4},{-13.5,3,62,6.4},{12.5,-4,61,6.6},{3,13.5,58.5,6.},{-2.5,-13.5,57.5,6.2},{-15.5,-10.5,48.5,5.2},{15.5,9.5,47,5.3},{-12,14,46,5.},{13,-16,45,4.9},{0,1,46,5.6}};
        for(const auto& B:Tros) for(double S:{-1.,1.}) Walls.push_back({Px+B[0],Py+B[1],B[3]*(S>0.?.86:.5),B[3]*(&B==&Tros[0]?.45:S>0.?.5:.86),Pz+B[2]+B[3]*.8,Pz+B[2]-B[3]*.9});
        Show.Blinks.Add({{Px,Py,Pz+84.},2,2.,2.2,0.,.5}); int n=0; for(const FVector2D& L:{FVector2D(-7.4,-3.),FVector2D(-7.9,-1.2),FVector2D(-5.,-8.6)}) { Pawn->AddFolk(n==2?EFigure::Town:EFigure::Kids,9+n*5,Px+L.X,Py+L.Y,KleedGrond(Px+L.X,Py+L.Y)+.02,n==2?60.:10.,0.,n%2==0); ++n; }
    }
    // Over the back of the dragon a light runs after its train, from one end of the line to the other.
    const double Long=DragonLength(); const int Many=int(Long/13.);
    for(int k=0;k<Many;k++) { const TrackPoint P=DragonAt(Long*k/Many); if(P.z>9.) Show.Blinks.Add({{P.x-P.ux*2.7,P.y-P.uy*2.7,P.z-P.uz*2.7},0,.85,2.8,-double(k%8)/8.,.38}); }
}
