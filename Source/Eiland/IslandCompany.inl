// Parties of people who are doing something, on the places where he comes most: a terrace, a queue for ice cream, a child on a swing, somebody
// who takes a picture of the family, supporters on their way to the match, children on bicycles round the fountain, a walk with the pram or
// the dog. Who they are and how they answer him is in IslandTownsfolk.cpp.

// The nearest place to (X,Y) with room for a circle of `R`: nothing solid, no road, nothing to fetch and no other group.
bool FIslandBuilder::Room(double& X,double& Y,double R,double Far,bool bSquare) const
{
    const auto Fits=[&](double Px,double Py) {
        if(!Roomy(Px,Py,R)) return false;
        for(int k=0;k<8;k++) { const double Ex=Px+FMath::Cos(k*PI/4.)*(R+1.2),Ey=Py+FMath::Sin(k*PI/4.)*(R+1.2); if(bSquare?OnStreet(Ex,Ey):OnRoad(Ex,Ey)) return false; }
        for(const Pickup& Each:Pawn->Game.pickups) if(FMath::Square(Each.x-Px)+FMath::Square(Each.y-Py)<FMath::Square(R+2.)) return false;
        for(const Prop& Each:Pawn->Game.props) if(FMath::Square(Each.x-Px)+FMath::Square(Each.y-Py)<FMath::Square(R+.8)) return false;
        for(const FVector& Each:Taken2) if(FMath::Square(Each.X-Px)+FMath::Square(Each.Y-Py)<FMath::Square(R+Each.Z+.6)) return false;
        const double H=Terrain(Px,Py);
        for(int k=0;k<4;k++) if(FMath::Abs(Terrain(Px+FMath::Cos(k*PI/2.)*R,Py+FMath::Sin(k*PI/2.)*R)-H)>.35) return false;
        return true;
    };
    for(int i=0;i<160;i++) {
        const double Out=Far*FMath::Sqrt(i/160.), Turn=i*2.39996;
        const double Px=X+FMath::Cos(Turn)*Out, Py=Y+FMath::Sin(Turn)*Out;
        if(Fits(Px,Py)) { X=Px; Y=Py; return true; }
    }
    return false;
}

void FIslandBuilder::Company()
{
    using IslandTown::EDo; using IslandTown::EHold; using IslandTown::EGear; using IslandTown::ERole;
    if(!AIslandPilot::TownReady()) return;
    FRandomStream Luck(41217);
    int Parties=0;
    const auto Floor=[&](double X,double Y,double Z) { return Z>-50.?Z:FMath::Max(0.,Terrain(X,Y))+.05; };
    // In the frame of a group: ahead of it and to its left.
    const auto At=[](double X,double Y,double Heading,double Ahead,double Left) { const double A=FMath::DegreesToRadians(Heading); return FVector2D(X+FMath::Cos(A)*Ahead-FMath::Sin(A)*Left,Y+FMath::Sin(A)*Ahead+FMath::Cos(A)*Left); };
    const auto Somebody=[&](EFigure Set,const FVector2D& P,double Z,double Heading,int Do,int Hold=-1,int Rolls=-1,int Role=-1) -> AIslandPilot::FFolk& {
        const int Nth=Luck.RandRange(0,9999), Id=Pawn->AddFolk(Set,Nth,P.X,P.Y,Floor(P.X,P.Y,Z),Heading,0.,true);
        auto& One=Pawn->Folk[Id];
        if(Role>=0) { Pawn->CastTown(One,Nth,Role); Pawn->Recast(Id); }
        return Pawn->Busy(Id,Do,Hold,Rolls);
    };
    const auto Stall=[&](EGear What,double X,double Y,double Z,double Heading) { Pawn->Stalls.Add({uint8(What),FVector(X,Y,Floor(X,Y,Z)),Heading}); };
    const auto Claim=[&](double X,double Y,double R) { Taken2.Add(FVector(X,Y,R)); Parties++; };

    // Tables with two people each, under parasols.
    const auto Terrace=[&](double X,double Y,double Z,int Tables,double Heading) {
        for(int i=0;i<Tables;i++) {
            FVector2D P=At(X,Y,Heading,0.,(i-(Tables-1)*.5)*3.1);
            if(!Room(P.X,P.Y,1.25,7.)) continue;
            const double Turn=Heading+90.+Luck.FRandRange(-14.,14.);
            Stall(EGear::Terrace,P.X,P.Y,Z,Turn);
            Pawn->Game.walls.push_back({P.X,P.Y,.34,.34,Floor(P.X,P.Y,Z)+.72});
            for(double S:{-1.,1.}) if(Luck.FRand()<.86) Somebody(Luck.FRand()<.2?EFigure::Kids:EFigure::Town,At(P.X,P.Y,Turn,S*.66,0.),Z,Turn+(S>0.?180.:0.),int(Luck.FRand()<.55?EDo::Sittalk:EDo::Sit)).Rest=uint8(EDo::Sit);
            Claim(P.X,P.Y,1.3);
        }
    };
    // The ice-cream cart, somebody behind it, a queue in front of it, and the lucky ones beside it.
    const auto Ices=[&](double X,double Y,double Z,double Heading) {
        if(!Room(X,Y,2.4,9.)) return;
        Stall(EGear::Icecart,X,Y,Z,Heading);
        const bool Along=FMath::Abs(FMath::Cos(FMath::DegreesToRadians(Heading)))>.7;
        Pawn->Game.walls.push_back({X,Y,Along?.40:.68,Along?.68:.40,Floor(X,Y,Z)+1.1});
        Somebody(EFigure::Town,At(X,Y,Heading,-.95,0.),Z,Heading,int(EDo::Talk),-1,-1,int(ERole::Baker));
        for(int i=0;i<4;i++) Somebody(i%2?EFigure::Town:EFigure::Kids,At(X,Y,Heading,.95+i*.78,Luck.FRandRange(-.12,.12)),Z,Heading+180.+Luck.FRandRange(-9.,9.),int(i==0?EDo::Point:i==2?EDo::Hop:EDo::Stand));
        for(int i=0;i<3;i++) { const double A=i*120.+20.; const FVector2D C=At(X,Y,Heading,1.6,2.7); Somebody(i==1?EFigure::Town:EFigure::Kids,At(C.X,C.Y,A,.62,0.),Z,A+180.,int(EDo::Eat),int(EHold::Ice)); }
        Claim(X,Y,3.2);
    };
    // A picture of the family.
    const auto Picture=[&](double X,double Y,double Z,double Heading) {
        if(!Room(X,Y,1.9,8.)) return;
        Somebody(EFigure::Town,At(X,Y,Heading,-1.6,0.),Z,Heading,int(EDo::Photo),int(EHold::Camera),-1,int(ERole::Photo));
        const int Do[]={int(EDo::Wave),int(EDo::Cheer),int(EDo::Hips)};
        for(int i=0;i<3;i++) Somebody(i==1?EFigure::Kids:EFigure::Town,At(X,Y,Heading,1.4+.2*(i==1?-1:1),(i-1)*.68),Z,Heading+180.,Do[i]);
        Claim(X,Y,2.);
    };
    // Friends in a ring, who talk, or sing for their club.
    const auto Ring=[&](double X,double Y,double Z,int Count,bool Fans,double Children) {
        const double R=.55+Count*.11;
        if(!Room(X,Y,R+.5,9.)) return;
        const double Turn=Luck.FRandRange(0.,360.);
        for(int i=0;i<Count;i++) {
            const double A=Turn+i*360./Count;
            const bool Child=Luck.FRand()<Children;
            Somebody(Child?EFigure::Kids:EFigure::Town,At(X,Y,A,R,0.),Z,A+180.,int(Fans?(i%3==0?EDo::Clap:i%3==1?EDo::Cheer:EDo::Dance):Child && i%2?EDo::Hop:i%3==2?EDo::Eat:EDo::Talk),-1,-1,Fans?int(ERole::Fan):-1);
            if(!Fans && Pawn->Folk.Last().Does==uint8(EDo::Eat)) Pawn->Folk.Last().Holds=uint8(EHold::Ice);
        }
        Claim(X,Y,R+.6);
    };
    // A swing with a child on it, and somebody who pushes.
    const auto Swing=[&](double X,double Y,double Z,double Heading) {
        if(!Room(X,Y,2.3,10.)) return;
        Stall(EGear::Swing,X,Y,Z,Heading);
        for(double S:{-1.,1.}) { const FVector2D P=At(X,Y,Heading,0.,S*1.); Pawn->Game.walls.push_back({P.X,P.Y,.16,.16,Floor(X,Y,Z)+2.1}); }
        auto& Rider=Somebody(EFigure::Kids,{X,Y},Z,Heading,int(EDo::Sit)); Rider.Rolls=uint8(EGear::Swingseat); Rider.Rest=uint8(EDo::Sit); Rider.bDeck=true;
        Somebody(EFigure::Town,At(X,Y,Heading,-1.55,0.),Z,Heading,int(EDo::Swing)).Rest=uint8(EDo::Swing);
        Claim(X,Y,2.6);
    };
    // Somebody who rides or walks in a circle: a bicycle round the fountain, a skateboard on the square.
    const auto Round=[&](double X,double Y,double Z,double R,EGear What,bool Child,double Start) {
        for(int k=0;k<24;k++) if(const FVector2D P=At(X,Y,k*15.,R,0.);!Roomy(P.X,P.Y,.55) || OnRoad(P.X,P.Y)) return;
        auto& One=Somebody(Child?EFigure::Kids:EFigure::Town,{X,Y},Z,Start,int(EDo::Stand),-1,int(What),!Child && What==EGear::Bike?int(ERole::Bike):-1);
        One.Round=R; One.Along=FMath::DegreesToRadians(Start)*R; One.Clip=1;
        Parties++;
    };
    // To and fro with a pram, a dog, on a bicycle or at a run, where there is nothing in the way.
    const auto Walk=[&](FVector2D From,FVector2D To,double Z,int Rolls,int Role,bool Dog) {
        const double Long=FVector2D::Distance(From,To);
        for(double S=0.;S<=Long;S+=1.5) { const FVector2D P=FMath::Lerp(From,To,S/Long); if(!Roomy(P.X,P.Y,.8) || OnRoad(P.X,P.Y)) return; }
        Stroll(From,To,Floor(From.X,From.Y,Z),EFigure::Town,Luck.RandRange(0,9999));
        const int Id=Pawn->Folk.Num()-1;
        Pawn->Folk[Id].ZEnd=Floor(To.X,To.Y,Z);
        if(Role>=0) { Pawn->CastTown(Pawn->Folk[Id],Luck.RandRange(0,9999),Role); Pawn->Recast(Id); }
        if(Rolls>=0) Pawn->Busy(Id,int(EDo::Stand),-1,Rolls);
        if(Dog) { const int Pet=Pawn->AddFolk(EFigure::Dog,0,From.X,From.Y,Floor(From.X,From.Y,Z),0.); Pawn->Folk[Pet].Leash=Id; Pawn->Folk[Pet].bDeck=true; }
        Parties++;
    };

    // A child with a ball, who plays with him (IslandMate.cpp).
    const auto Football=[&](double X,double Y,double Heading) {
        if(!Room(X,Y,3.2,14.)) return;
        auto& One=Somebody(EFigure::Kids,{X,Y},-100.,Heading,int(EDo::Stand));
        One.Holds=255; One.Mate=Pawn->Game.mates.Add(Pawn->Game,X,Y,FMath::DegreesToRadians(Heading));
        Claim(X,Y,5.);
    };

    const double Z=Ground+.1;
    // The market square of the old town.
    Terrace(TownX-35.,TownY+17.,Z,4,0.); Terrace(TownX+43.,TownY+17.,Z,3,180.); Terrace(TownX+26.,TownY-26.,Z,3,90.);
    Ices(TownX-6.,TownY+17.,Z,-90.); Picture(TownX,TownY+24.,Z,90.); Picture(TownX-30.,TownY-6.,Z,30.);
    Ring(TownX-32.,TownY-16.,Z,5,true,.2); Ring(TownX-4.,TownY-17.,Z,4,false,.5); Ring(TownX+38.,TownY-2.,Z,4,false,.3); Ring(TownX-34.,TownY+2.,Z,3,false,.8);
    Round(TownX-20.,TownY,Z,7.2,EGear::Bikered,true,0.); Round(TownX-20.,TownY,Z,8.6,EGear::Bike,false,140.); Round(TownX-20.,TownY,Z,10.2,EGear::Board,false,250.);
    Walk({TownX-38.,TownY-22.},{TownX+36.,TownY-22.},Z,int(EGear::Pram),-1,false); Walk({TownX-36.,TownY+13.},{TownX-9.,TownY+13.},Z,-1,-1,true);
    Swing(TownX+58.,TownY+98.,Z,0.); Swing(TownX+66.,TownY+98.,Z,0.);
    Walk({TownX+52.,TownY-66.},{TownX+96.,TownY-66.},Z,-1,int(ERole::Jog),false);
    Terrace(TownX+74.,TownY-84.,Z,3,90.); Picture(TownX+74.,TownY-54.,Z,-90.); Ring(TownX+88.,TownY-58.,Z,6,false,.6);
    Football(TownX-6.,TownY-2.,200.); Football(TownX+78.,TownY-48.,0.);
    // The fair.
    Ices(FairX-14.,FairY+10.,-100.,180.); Ices(FairX+20.,FairY-14.,-100.,90.); Terrace(FairX+4.,FairY+22.,-100.,4,-90.);
    Ring(FairX-20.,FairY-14.,-100.,6,false,.7); Ring(FairX+10.,FairY-2.,-100.,5,true,.3); Picture(FairX-6.,FairY+2.,-100.,60.); Picture(FairX+26.,FairY+12.,-100.,200.);
    // Round his own house and along the street there.
    Ices(HomeX+26.,HomeY-26.,-100.,-90.); Swing(HomeX-24.,HomeY+18.,-100.,0.); Ring(HomeX+22.,HomeY-14.,-100.,4,false,.9); Ring(HomeX-30.,HomeY-24.,-100.,3,false,.4);
    Football(HomeX-2.,HomeY-34.,90.); Football(FairX+30.,FairY+24.,200.); Football(BeachX-34.,BeachY-14.,35.); Football(WinterX+10.,WinterY+18.,180.);
    // The beach, the winter village, the country and the space centre.
    Ices(BeachX+58.,BeachY+39.,-100.,180.); Ring(BeachX+20.,BeachY+26.,-100.,5,false,.7); Picture(BeachX-4.,BeachY-6.,-100.,127.); Terrace(BeachX+76.,BeachY+76.,-100.,4,180.);
    Terrace(WinterX-20.,WinterY+10.,WinterHigh+.05,3,0.); Ring(WinterX-14.,WinterY-16.,WinterHigh+.05,5,false,.6); Picture(WinterX+4.,WinterY-10.,WinterHigh+.05,120.);
    Ices(RocketX-176.,RocketY-8.,-100.,0.); Picture(RocketX-160.,RocketY-14.,-100.,180.); Ring(RocketX-184.,RocketY+16.,-100.,5,false,.7);
    Ring(CircuitX-50.,CircuitY+44.,-100.,5,true,.3); Ices(CircuitX-34.,CircuitY+46.,-100.,-90.);
    // Before the hall of the airfield: whoever waits for a taxi, says goodbye or has just landed, all with their bags.
    {
        const double X=HalInside.x,Y=HalInside.y-18.;
        Ring(X-14.,Y,-100.,4,false,.4); Picture(X+22.,Y,-100.,-90.); Ices(X-30.,Y,-100.,-90.);
        const auto Bags=[&](double Px,double Py,double Heading,double Far) {
            for(double S=0.;S<=Far;S+=1.) { const FVector2D P=At(Px,Py,Heading,S,0.); if(!Roomy(P.X,P.Y,.5) || OnRoad(P.X,P.Y)) return; }
            Pawn->AddFolk(EFigure::Travel,Luck.RandRange(0,9999),Px,Py,Floor(Px,Py,-100.),Heading,Far,Far<=0. && Luck.FRand()<.6);
        };
        for(int i=0;i<4;i++) Bags(X-6.+i*1.3,Y-.6+.3*(i%2),-90.+Luck.FRandRange(-9.,9.),0.);      // one behind the other, for the taxi
        Bags(X-26.,Y+2.6,0.,17.); Bags(X+4.,Y+3.2,0.,19.); Bags(X+27.,Y+1.4,180.,14.); Bags(X+12.,Y-1.6,200.,0.); Bags(X+13.2,Y-1.9,20.,0.); Bags(X-20.4,Y-2.,-70.,0.);
    }
    // On the pier: there his boat lies, so he comes there from the first day on.
    {
        const auto Board=[&](EFigure Set,double X,double Y,double Heading,int Do,int Hold=-1,double Reach=0.) {
            const double Up=Pawn->Game.Floor(X,Y,8.); if(Up<.6) return -1;
            for(double S=0.;S<=Reach;S+=1.) { const FVector2D P=At(X,Y,Heading,S,0.); for(const Block& W:Pawn->Game.walls) if(!W.deck && W.top>Up+.3 && W.low<Up+1.6 && W.Touches(P.X,P.Y,.45)) return -1; }
            const int Id=Pawn->AddFolk(Set,Luck.RandRange(0,9999),X,Y,Up,Heading,Reach,Reach<=0.); Pawn->Folk[Id].bDeck=true; if(Do>=0) Pawn->Busy(Id,Do,Hold); return Id;
        };
        constexpr double X=PierX;
        Board(EFigure::Town,X-2.3,74.,90.,-1,-1,70.); Board(EFigure::Town,X+2.4,152.,-90.,-1,-1,64.); Board(EFigure::Kids,X+1.5,151.,-90.,-1,-1,62.);
        if(const int Boss=Board(EFigure::Town,X-1.2,140.,-90.,-1,-1,58.);Boss>=0) { const int Pet=Pawn->AddFolk(EFigure::Dog,3,X-1.2,140.,Pawn->Folk[Boss].Z,0.); Pawn->Folk[Pet].Leash=Boss; Pawn->Folk[Pet].bDeck=true; }
        Board(EFigure::Town,X-3.7,106.,180.,int(EDo::Eat),int(EHold::Ice)); Board(EFigure::Kids,X-3.7,107.1,186.,int(EDo::Point)); Board(EFigure::Town,X+3.7,121.,0.,int(EDo::Hips)); Board(EFigure::Kids,X+3.7,122.,-8.,int(EDo::Hop)); Board(EFigure::Kids,X+3.6,123.2,6.,int(EDo::Point));
        Board(EFigure::Town,X-3.6,134.,-172.,int(EDo::Phone),int(EHold::Phone)); Board(EFigure::Town,X-3.3,92.,20.,int(EDo::Talk)); Board(EFigure::Town,X-2.3,92.4,200.,int(EDo::Talk)); Parties+=3;
    }
    // The new cities (IslandWest.inl, IslandEast.inl): on the squares, at the water and on top of the hills.
    {
        using namespace wijkplan;
        // Somebody who plays in the street, with a hat for the coins, and people who dance to it.
        const auto Band=[&](double X,double Y,double Zz,double Heading,int Tune) {
            if(!Room(X,Y,2.6,9.)) return;
            const double A=FMath::DegreesToRadians(Heading),Foot_=Floor(X,Y,Zz);
            Put(Box,0x20344b,{X,Y,Foot_+.80},{.36,1.36,.13},FRotator(0.,Heading,0.)); Put(Box,White,{X-FMath::Cos(A)*.06,Y-FMath::Sin(A)*.06,Foot_+.875},{.20,1.24,.03},FRotator(0.,Heading,0.));
            for(double E:{-.45,.45}) { const FVector2D P=At(X,Y,Heading,0.,E); for(double T:{-28.,28.}) Put(Box,Ink,{P.X,P.Y,Foot_+.38},{.04,.04,.86},FRotator(T,Heading,0.)); }
            Bar(X,Y,.2,.68,A,Foot_+.9);
            { const FVector2D P=At(X,Y,Heading,1.1,.5); Put(Cylinder,0x3a2a20,{P.X,P.Y,Foot_+.02},{.42,.42,.03}); Put(Cylinder,0x3a2a20,{P.X,P.Y,Foot_+.09},{.24,.24,.15}); Put(Cylinder,0xf2c230,{P.X,P.Y,Foot_+.17},{.18,.18,.02}); }
            Somebody(EFigure::Town,At(X,Y,Heading,-.55,0.),Zz,Heading,int(EDo::Dance)).Rest=uint8(EDo::Dance);
            const int Do[]={int(EDo::Clap),int(EDo::Dance),int(EDo::Hop),int(EDo::Clap),int(EDo::Dance)};
            for(int i=0;i<5;i++) { const FVector2D P=At(X,Y,Heading,2.3+.35*(i%2),(i-2)*.95); if(Roomy(P.X,P.Y,.4)) Somebody(i==2 || i==3?EFigure::Kids:EFigure::Town,P,Zz,Heading+180.-(i-2)*14.,Do[i]).Rest=uint8(Do[i]); }
            Claim(X,Y,3.4);
            auto& New=Pawn->Town.Bands.AddDefaulted_GetRef(); New.At={X,Y,Foot_}; New.Tune=Tune;
        };
        // Round the heart of a square, `Far` metres out in direction `A` (degrees): what somebody does there looks at the middle.
        struct FSpot_ { FVector2D At; double Z,In; };
        const auto On=[&](const Patch& F,double A,double Far) { const double R=FMath::DegreesToRadians(A); return FSpot_{FVector2D(F.x,F.y)+Dir(R)*FMath::Min(Far,Reach(F,R)-4.),Ground+F.z+SquareTop+.02,A+180.}; };
        for(int Town=0;Town<Towns();Town++) for(const Patch& F:island::wijk::Of(Town).patches) if(F.kind==Field::Square && FCStringAnsi::Strncmp(F.name,"Aanloop",7) && FCStringAnsi::Strncmp(F.name,"Landing",7)) {
            const double Zf=Ground+F.z+SquareTop+.02; const bool bMarket=!FCStringAnsi::Strcmp(F.name,"Markt"); double Least=99.; for(int k=0;k<16;k++) Least=FMath::Min(Least,Reach(F,k*PI/8.));
            if(bMarket) { Round(F.x,F.y,Zf,12.6,EGear::Bikered,true,0.); Round(F.x,F.y,Zf,14.2,EGear::Bike,false,140.); Round(F.x,F.y,Zf,15.8,EGear::Board,false,250.); }
            else if(Least>13.) Round(F.x,F.y,Zf,Least-3.,Town%2?EGear::Bikered:EGear::Board,true,60.);
            const FSpot_ Music=On(F,100.,Least*.72),Ice=On(F,215.,Least*.78),Photo=On(F,300.,Least*.66),Friends=On(F,20.,Least*.74),More=On(F,160.,Least*.8),Ball=On(F,340.,Least*.82);
            Band(Music.At.X,Music.At.Y,Zf,Music.In,(Town+int(F.name[0]))%3); Ices(Ice.At.X,Ice.At.Y,Zf,Ice.In); Picture(Photo.At.X,Photo.At.Y,Zf,Photo.In); Ring(Friends.At.X,Friends.At.Y,Zf,5,true,.2); Ring(More.At.X,More.At.Y,Zf,4,false,.6); if(Least>20.) Football(Ball.At.X,Ball.At.Y,Ball.In);
        }
        // Who comes to watch the races through the city: beside the line, behind the kerb.
        for(int Town:{island::wijk::OldTown,NewTown}) {
            const RacePlace& R=RaceStart(Town); const FTurned F{FVector(R.line.x,R.line.y,Ground+R.line.z),R.yaw};
            const Near Under=Nearest(island::wijk::Of(Town),R.line.x,R.line.y,20.,false); if(Under.street<0) continue;
            const island::wijk::Street& S=island::wijk::Of(Town).streets[size_t(Under.street)];
            for(int i=0;i<9;i++) {
                const FVector Q=F(4.6+i*1.25,S.half+S.walk*.6+.4*(i%2)); const FVector2D P(Q.X,Q.Y);
                static const int Glad[]={int(EDo::Clap),int(EDo::Hop),int(EDo::Clap)};
                if(!stad::Kept(P.X,P.Y,.3) && Roomy(P.X,P.Y,.4)) Somebody(i%3==1?EFigure::Kids:EFigure::Town,P,Ground+Level(P.X,P.Y)+WalkTop,Deg(F.Yaw)-90.+(i-4)*5.,Glad[i%3]).Rest=uint8(Glad[i%3]);
            }
        }
        // In the open places of both cities, the largest first: a picnic of friends, a child with a ball, somebody who takes a picture, a swing.
        for(int Town=0;Town<Towns();Town++) {
            int Nth=0;
            for(const Opening& O:Openings(Town)) {
                if(O.r<7. || Nth>=26) break;
                const double Far=O.r*.55,A=Nth*2.4; const double X=O.x+FMath::Cos(A)*Far,Y=O.y+FMath::Sin(A)*Far;
                if(!InRing(X,Y)) continue;
                switch(Nth++%6) {
                case 0: Ring(X,Y,-100.,4,false,.5); break;
                case 1: Football(X,Y,Nth*50.); break;
                case 2: Swing(X,Y,-100.,Nth*40.); break;
                case 3: Picture(X,Y,-100.,Nth*70.); break;
                case 4: Ices(X,Y,-100.,(Nth%4)*90.); break;
                default: Ring(X,Y,-100.,5,true,.3); break;
                }
            }
        }
    }
    struct FStands { FVector2D At,Nose; double Long,Broad; };
    TArray<FStands> Rides;                                      // rides that wait for him on a pavement: nobody walks through those
    for(int v=0;v<VehicleCount;v++) if(Pawn->Game.present[size_t(v)] && Pawn->Game.KindOf(Vehicle(v))!=Kind::Walk) {
        const Pose& C=Pawn->Game.fleet[size_t(v)]; const Model& M=Pawn->Game.Ride(Vehicle(v));
        Rides.Add({{C.x,C.y},{FMath::Cos(C.yaw),FMath::Sin(C.yaw)},M.length*.5,M.width*.5});
    }
    // Who was there already and walked straight through a ride that is parked there: he keeps to the longest free part of his way.
    for(auto& F:Pawn->Folk) {
        if(F.Reach<3. || FMath::Abs(F.Z-Ground-.16)>.1 || F.Set>=uint8(EFigure::Cow)) continue;
        const FVector2D Path(FMath::Cos(FMath::DegreesToRadians(F.Heading)),FMath::Sin(FMath::DegreesToRadians(F.Heading)));
        for(const FStands& C:Rides) {
            const FVector2D Off=C.At-F.Home;
            if(FMath::Abs(Path^Off)>C.Long+1.5 || (Off|Path)<-C.Long-1.5 || (Off|Path)>F.Reach+C.Long+1.5) continue;
            double Lo=0.,Hi=0.,From=0.;
            for(double S=0.;S<=F.Reach+.5;S+=.5) {
                const FVector2D To=F.Home+Path*S-C.At;
                const bool bShut=S>F.Reach || (FMath::Abs(To|C.Nose)<C.Long+.7 && FMath::Abs(C.Nose^To)<C.Broad+.7);
                if(bShut) { if(S-.5-From>Hi-Lo) { Lo=From; Hi=S-.5; } From=S+.5; }
            }
            if(Hi-Lo>F.Reach-1.) continue;
            F.Home+=Path*Lo; F.Along=FMath::Clamp(F.Along-Lo,0.,FMath::Max(0.,Hi-Lo)); F.Reach=FMath::Max(.5,Hi-Lo);
        }
    }
    // Somebody at the water who feeds the ducks, with a child that points at them.
    for(const Lake& L:Lakes) for(int i=0;i<7;i++) {
        const double A=i*.61*3.+.2, Dx=FMath::Cos(A),Dy=FMath::Sin(A);
        for(double K=.86;K<1.5;K+=.01) {
            const double X=L.x+Dx*L.rx*K, Y=L.y+Dy*L.ry*K;
            if(Terrain(X,Y)<.45 || !Roomy(X,Y,1.) || OnRoad(X,Y)) continue;
            const double Turn=FMath::RadiansToDegrees(FMath::Atan2(-Dy*L.ry,-Dx*L.rx));
            Somebody(EFigure::Town,{X,Y},-100.,Turn,int(EDo::Scatter),int(EHold::Bag)); Somebody(EFigure::Kids,At(X,Y,Turn,-.2,.95),-100.,Turn-12.,int(i%2?EDo::Point:EDo::Hop));
            Claim(X,Y,1.6);
            break;
        }
    }
    PlekFolk(); HofFolk();
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_COMPANY %d groups, %d people in all"),Parties,Pawn->Folk.Num());
}
