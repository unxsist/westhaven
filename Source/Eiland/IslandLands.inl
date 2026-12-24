// The far corners of the map, so there is always somewhere new to go: a race circuit
// on its own island, a volcano, a treasure island with a wreck, a castle in the bay,
// a platform at sea, a farm with windmills and tulips, a beach and the summit jump.
void FIslandBuilder::Lands()
{
    auto& G=Pawn->Game;
    constexpr int KSand=0xd8c38f, KStone=0x9a968c, KRoof=0xb4372d, KSlate=0x39434f, KPlank=0x8a5a33, KDark=0x2d2a26,
                  KLeaf=0x3f7d2c, KGold=0xf2c230, KBrick=0x8a4b32, KCream=0xf1ead6, KDeck=0x3d4a57, KSteel=0xe0b420;
    bPlanting=true;
    const auto Height=[](double X,double Y) { return FMath::Max(0.,Terrain(X,Y)); };
    const auto Gem=[&](double X,double Y,double Up) { G.AddPickup(Item::Star,X,Y,Height(X,Y)+Up); };
    const auto Pennant=[&](double X,double Y,double Z,int Tint) {
        Weak(Brittle::Flag,[&]{
            Stad(Tint==0xf2c230?TEXT("Vlag2"):Tint==0xe13b3a?TEXT("Vlag0"):int(X+Y)%2?TEXT("Vlag1"):TEXT("Vlag3"),X,Y,Z,90.);
        });
    };
    // A name board on two posts. The words face `Heading` degrees.
    const auto Board=[&](const TCHAR* Words,double X,double Y,double Heading,int Tint,double Size=1.5) {
        const double Z=Height(X,Y), A=FMath::DegreesToRadians(Heading);
        const FVector Face(FMath::Cos(A),FMath::Sin(A),0.), Along(-Face.Y,Face.X,0.);
        const double Wide=FMath::Max(7.,FCString::Strlen(Words)*Size*.74+2.);
        for(double S:{-1.,1.}) Put(Cylinder,White,FVector(X,Y,Z+2.6)+Along*(S*(Wide*.5-.5)),{.3,.3,5.2});
        Put(Box,Tint,{X,Y,Z+5.4},{Wide,.3,Size*1.9},FRotator(0.,Heading+90.,0.));
        Label(Words,FVector(X,Y,Z+5.4)+Face*.2,Size,Heading);
        Label(Words,FVector(X,Y,Z+5.4)-Face*.2,Size,Heading+180.);
    };
    // A track or lane laid over whatever ground is there.
    const auto Lane=[&](FVector2D From,FVector2D To,double Width,int Tint) {
        const int Steps=FMath::Max(1,int(FVector2D::Distance(From,To)/7.));
        FVector Last(From.X,From.Y,Height(From.X,From.Y)+.04);
        for(int i=1;i<=Steps;i++) {
            const FVector2D Q=FMath::Lerp(From,To,double(i)/Steps);
            const FVector Next(Q.X,Q.Y,Height(Q.X,Q.Y)+.04);
            Beam(Last,Next,Width,Tint,.16);
            Last=Next;
        }
    };
    const auto Jetty=[&](FVector2D From,FVector2D To) {
        Beam({From.X,From.Y,1.15},{To.X,To.Y,1.15},4.2,KPlank,.3);
        // The planks carry him; a swimmer and a small boat go through between the posts.
        const FVector2D Mid=(From+To)*.5; const double Half=FVector2D::Distance(From,To)*.5;
        G.walls.push_back({Mid.X,Mid.Y,Half,2.1,1.3,.95,true,Askew(FMath::Atan2(To.Y-From.Y,To.X-From.X))});
        const int Posts=int(FVector2D::Distance(From,To)/6.);
        const FVector2D Across=FVector2D(-(To-From).Y,(To-From).X).GetSafeNormal()*2.;
        for(int i=0;i<=Posts;i++) for(double S:{-1.,1.}) {
            const FVector2D Q=FMath::Lerp(From,To,double(i)/FMath::Max(1,Posts))+Across*S;
            Mooring(Q.X,Q.Y,1.28,i+(S>0.?1:0),FMath::RadiansToDegrees(FMath::Atan2(-Across.Y*S,-Across.X*S)),.8);
        }
    };
    const auto Shore=[&](double Cx,double Cy,double Rx,double Ry,int Count,double From,double To,double Clear) {
        for(int i=0;i<Count;i++) {
            const double A=Random.FRandRange(0.,2.*PI), D=Random.FRandRange(From,To);
            const double X=Cx+FMath::Cos(A)*Rx*D, Y=Cy+FMath::Sin(A)*Ry*D;
            if(Terrain(X,Y)<2.4 || FVector2D(X-Cx,Y-Cy).Size()<Clear) continue;
            Palm(X,Y,Random.FRandRange(.9,1.7));
        }
    };

    // ---- The circuit island: two long straights and two banked-looking bends.
    {
        const double Cx=CircuitX, Cy=CircuitY, Half=150., Bend=110., Wide=18.;
        for(double S:{-1.,1.}) {
            Put(Box,Road,{Cx,Cy+S*Bend,2.95},{Half*2.+2.,Wide,.18});
            for(double X=-Half+6.;X<Half;X+=12.) Put(Box,White,{Cx+X,Cy+S*Bend,3.051},{5.,.22,.02});
            for(double E:{-1.,1.}) Put(Box,White,{Cx,Cy+S*Bend+E*(Wide*.5-.3),3.051},{Half*2.,.3,.02});
            constexpr int Arc=26;
            for(int i=0;i<Arc;i++) {
                const double A=-PI*.5+(i+.5)*PI/Arc, Chord=2.*Bend*FMath::Sin(PI/(2.*Arc));
                const FVector Mid(Cx+S*(Half+FMath::Cos(A)*Bend),Cy+FMath::Sin(A)*Bend,2.95);
                const double Yaw=FMath::RadiansToDegrees(A)+90.;
                Put(Box,Road,Mid,{Chord+1.6,Wide,.18},FRotator(0.,S>0?Yaw:180.-Yaw,0.));
                // Red and white kerbs on the inside, a tyre wall to knock over on the outside.
                const FVector In(Cx+S*(Half+FMath::Cos(A)*(Bend-Wide*.5-.7)),Cy+FMath::Sin(A)*(Bend-Wide*.5-.7),3.04);
                Put(Box,i%2?Red:White,In,{Chord*.9,1.4,.12},FRotator(0.,S>0?Yaw:180.-Yaw,0.));
                if(i%3==1) G.AddProp(Toy::Tyre,Cx+S*(Half+FMath::Cos(A)*(Bend+Wide*.5+3.)),Cy+FMath::Sin(A)*(Bend+Wide*.5+3.),A,1.3);
                // Bright boards behind them. Whoever misses the bend goes straight through.
                const double Off=Bend+Wide*.5+6.4;
                Weak(Brittle::Bench,[&]{
                    const FVector At(Cx+S*(Half+FMath::Cos(A)*Off),Cy+FMath::Sin(A)*Off,0.);
                    const FRotator Way(0.,S>0?Yaw:180.-Yaw,0.);
                    const int Ads[]={0x1f63d8,0xf2b81e,0xd8281f,0x1f9d4d};
                    Put(Box,Ads[i%4],At+FVector(0.,0.,3.75),{Chord*.94,.14,1.3},Way);
                    Put(Box,White,At+FVector(0.,0.,3.75),{Chord*.7,.17,.34},Way);
                    for(double E:{-1.,1.}) Put(Box,0x4a4f55,At+Way.RotateVector({E*Chord*.4,0.,3.4}),{.14,.3,1.},Way);
                });
            }
            G.AddPickup(Item::Pad,Cx+S*70.,Cy+S*Bend,Ground,S>0?0.:PI);
            G.AddPickup(Item::Ring,Cx+S*(Half+Bend),Cy,Ground+2.4,S>0?-PI*.5:PI*.5);
        }
        // Start and finish.
        for(int i=0;i<18;i++) for(int k=0;k<2;k++)
            Put(Box,(i+k)%2?White:Ink,{Cx-18.+k*1.,Cy+Bend-Wide*.5+.5+i,3.055},{1.,1.,.02});
        RaceGate(Cx-18.,Cy+Bend,Ground,180.);
        // Grandstand along the start straight, and the pits on the inside.
        Tribune(Cx,Cy+Bend+17.5,Ground,-90.,150.,3,1);
        Pits(Cx+20.,Cy+Bend-21.5,Ground,90.,9,false);
        RacePost(Cx-40.,Cy+Bend-27.,Ground,90.,.82);
        RaceScreen(Cx+90.,Cy+Bend-19.,Ground,118.);
        for(int i=0;i<12;i++) Pennant(Cx-132.+i*24.,Cy+Bend+13.,Ground,i%2?0xe13b3a:0xf2c230);
        Board(TEXT("CIRCUIT"),Cx-86.,Cy+66.,90.,0x1c2f6b,2.4);
        // The infield: a pond, palms, a helicopter pad and cones to slalom through.
        Put(Cylinder,0x2f7fb5,{Cx+70.,Cy-8.,3.04},{92.,54.,.06});
        Put(Cylinder,KSand,{Cx+70.,Cy-8.,3.02},{100.,62.,.05});
        auto* Landing=Piece(nullptr,TEXT("SM_Helipad"));
        if(Landing) Landing->SetRelativeLocation(Point(Cx-70.,Cy-20.,Ground+.03));
        Mark(Cx-70.,Cy-20.,11.,11.,0.,3);
        for(int i=0;i<14;i++) G.AddProp(Toy::Cone,Cx-120.+i*18.,Cy-Bend+(i%2?4.:-4.),0.,1.3);
        for(int i=0;i<46;i++) {
            const double X=Cx+Random.FRandRange(-190.,190.),Y=Cy+Random.FRandRange(-78.,58.);
            if(FVector2D((X-Cx-70.)/56.,(Y-Cy+8.)/38.).Size()<1. || FVector2D(X-Cx+70.,Y-Cy+20.).Size()<16. ||
               (FMath::Abs(X-Cx)>Half && FVector2D(FMath::Abs(X-Cx)-Half,Y-Cy).Size()>Bend-18.)) continue;
            Palm(X,Y,Random.FRandRange(.9,1.6));
        }
        Shore(Cx,Cy,390.,235.,90,.8,.93,0.);
        Gem(Cx+Half+Bend,Cy,1.4); Gem(Cx-Half-Bend,Cy,1.4); Gem(Cx-70.,Cy-20.,1.4); Gem(Cx+70.,Cy-8.,46.);
        Jetty({Cx+120.,Cy-222.},{Cx+120.,Cy-262.});
    }

    // ---- The volcano: lava in the crater, palms round the foot, a pad and a jetty.
    {
        const double Vx=VolcanoX, Vy=VolcanoY;
        Put(Cylinder,0xff4a0b,{Vx,Vy,LavaHeight+.3},{88.,86.,.6});
        for(int i=0;i<34;i++) {
            const double A=i*2.*PI/34.+Random.FRandRange(-.06,.06), D=Random.FRandRange(44.,58.);
            const double X=Vx+FMath::Cos(A)*D, Y=Vy+FMath::Sin(A)*D;
            Put(Boulder,0,{X,Y,Terrain(X,Y)-.6},FVector(Random.FRandRange(2.4,5.5)),FRotator(0.,i*47.,0.));
        }
        // Lava comes out of the flank under the lowest side of the rim and finds its own way down, the longest one all the way into the sea; glowing at night.
        // No road comes there (Tools/land/plan.txt: the road climbs round the other side).
        for(int k=0;k<3;k++) {
            const double A=(k==0?266.:k==1?28.:152.)*PI/180.; FVector2D At(Vx+FMath::Cos(A)*(k?142.:132.),Vy+FMath::Sin(A)*(k?142.:132.)),Way(FMath::Cos(A),FMath::Sin(A));
            const int Most=k==0?150:26;
            for(int i=0;i<Most;i++) {
                // Downhill, with some slowness in its bends.
                const FVector2D Down=FVector2D(Terrain(At.X-5.,At.Y)-Terrain(At.X+5.,At.Y),Terrain(At.X,At.Y-5.)-Terrain(At.X,At.Y+5.)).GetSafeNormal();
                const FVector2D Off=(At-FVector2D(Vx,Vy)).GetSafeNormal(); Way=(Way*.5+Down*.6+Off*.35).GetSafeNormal();
                const FVector2D Next=At+Way*5.; const double Z=Terrain(At.X,At.Y),Z2=Terrain(Next.X,Next.Y); if(Z<.1 || GroundUsed(Next.X,Next.Y)) break;
                const double Wide=k==0?3.4+1.3*FMath::Sin(i*.37)+.015*i:FMath::Max(1.2,4.2-i*.11);
                Put(Box,0xff4a0a,{(At.X+Next.X)*.5,(At.Y+Next.Y)*.5,(Z+Z2)*.5+.05},{FVector2D::Distance(At,Next)*1.12+FMath::Abs(Z2-Z)*.4,Wide,.5},FVector(Next.X-At.X,Next.Y-At.Y,Z2-Z).Rotation());
                if(i%3==1) Pawn->Vuur.Berg.Stream.Add(FVector4(At.X,At.Y,Z,Wide));
                if(k==0) { Pawn->Vuur.Berg.Sea=FVector(Next.X,Next.Y,0.); Pawn->Vuur.Berg.bSea=Z2<2.5; }
                Mark(At.X,At.Y,4.,Wide*.5+1.,FMath::RadiansToDegrees(FMath::Atan2(Way.Y,Way.X)),2);
                if(i%9==4) Pawn->Galas.Add({FVector(At.X,At.Y,Z+3.),FLinearColor(1.f,.32f,.06f),1300.f,22.f,0});
                At=Next;
            }
        }
        // Where the boat lands: the black beach in the north-west, with the helipad beside it.
        const double Px=at::vulkaanstrand.X(2964.),Py=at::vulkaanstrand.Y(2332.);
        auto* Landing=Piece(nullptr,TEXT("SM_Helipad"));
        if(Landing) Landing->SetRelativeLocation(Point(Px,Py,Ground+.03));
        Mark(Px,Py,11.,11.,0.,3);
        Board(TEXT("VULKAAN"),Px-18.,Py-28.,225.,0x7a1d12,2.2);
        Jetty({Px-40.,Py-46.},{Px-72.,Py-76.});
        for(int i=0;i<150;i++) {
            const double A=Random.FRandRange(0.,2.*PI), D=Random.FRandRange(12.,95.);
            const double X=Px+FMath::Cos(A)*D, Y=Py+FMath::Sin(A)*D;
            if(Terrain(X,Y)<2.5 || Terrain(X,Y)>8. || D<17. || i>60) continue;
            Palm(X,Y,Random.FRandRange(.9,1.8));
        }
        Gem(Vx+56.,Vy,2.); Gem(Vx,Vy-56.,2.); Gem(Px+16.,Py-22.,1.4);
        G.AddPickup(Item::Star,Vx,Vy,LavaHeight+46.);
        G.AddPickup(Item::Ring,Vx,Vy,LavaHeight+70.,0.);
    }

    // ---- Treasure island: a wreck on the beach, a cross on the sand and a chest on the hill.
    {
        const double Tx=TreasureX, Ty=TreasureY;
        const FVector Wreck(Tx+130.,Ty+28.,1.1);
        Pirates();
        for(int i=0;i<7;i++) G.AddProp(i%2?Toy::Barrel:Toy::Box,Tx+98.+(i%4)*3.4,Ty+2.+(i/4)*3.6,i*.5,1.1);
        // The cross marks the spot.
        for(double Turn:{45.,-45.}) Put(Box,Red,{Tx+44.,Ty-62.,Height(Tx+44.,Ty-62.)+.08},{11.,1.7,.1},FRotator(0.,Turn,0.));
        Put(Cylinder,KPlank,{Tx+50.,Ty-58.,Height(Tx+50.,Ty-58.)+.9},{.16,.16,1.8},FRotator(0.,0.,24.));
        const double Hx=Tx-38., Hy=Ty+18., Hz=Height(Hx,Hy);
        Put(Box,0x6b4423,{Hx,Hy,Hz+.7},{2.6,1.7,1.4});
        Put(Box,KGold,{Hx,Hy,Hz+1.42},{2.7,1.8,.12});
        Put(Box,0x6b4423,{Hx,Hy-.9,Hz+2.},{2.6,.3,1.3},FRotator(0.,0.,-24.));
        for(int i=0;i<16;i++) Put(Sphere,KGold,{Hx+Random.FRandRange(-1.1,1.1),Hy+Random.FRandRange(-.6,.6),Hz+1.55+Random.FRandRange(0.,.3)},FVector(.42),FRotator::ZeroRotator,false);
        for(int i=0;i<9;i++) Put(Boulder,0,{Hx+FMath::Cos(i*.7)*7.,Hy+FMath::Sin(i*.7)*7.,Height(Hx+FMath::Cos(i*.7)*7.,Hy+FMath::Sin(i*.7)*7.)-.4},FVector(Random.FRandRange(1.2,2.6)),FRotator(0.,i*61.,0.));
        Board(TEXT("SCHATEILAND"),Tx+10.,Ty-118.,-90.,0x6b4423,1.8);
        Jetty({Tx,Ty-142.},{Tx,Ty-178.});
        for(int i=0;i<120;i++) {
            const double A=Random.FRandRange(0.,2.*PI), D=Random.FRandRange(.1,.84);
            const double X=Tx+FMath::Cos(A)*190.*D, Y=Ty+FMath::Sin(A)*150.*D;
            if(Terrain(X,Y)<2.5 || FVector2D(X-Tx-44.,Y-Ty+62.).Size()<12. || FVector2D(X-Hx,Y-Hy).Size()<9. ||
               FVector2D(X-Tx-30.,Y-Ty+40.).Size()<9. || FVector2D(X-Wreck.X,Y-Wreck.Y).Size()<33. || FMath::Abs(X-Tx)<5.) continue;
            Palm(X,Y,Random.FRandRange(.9,1.9));
        }
        Gem(Tx+44.,Ty-62.,1.4); Gem(Hx,Hy,4.2); Gem(Tx-120.,Ty-30.,1.4);
        for(int i=0;i<5;i++) G.AddBarrel(Tx+88.+(i%3)*1.1,Ty-6.+(i/3)*1.1);
    }

    // ---- The castle in the bay (IslandPlekCastle.inl), and what lies round it.
    {
        const double Kx=CastleX, Ky=CastleY, Yard=CastleZ, Side=33.;
        Castle();
        for(int i=0;i<6;i++) G.AddProp(i%2?Toy::Barrel:Toy::Bale,Kx+14.+(i%3)*3.,Ky-16.+(i/3)*3.2,i*.4,1.);
        Lane({Kx,Ky-Side-19.},{Kx,Ky-118.},5.,KSand);
        Jetty({Kx,Ky-122.},{Kx,Ky-156.});
        for(int i=0;i<60;i++) {
            const double A=Random.FRandRange(0.,2.*PI), D=Random.FRandRange(.5,.9);
            const double X=Kx+FMath::Cos(A)*150.*D, Y=Ky+FMath::Sin(A)*130.*D;
            // What would stand in the moat is drawn all the same, so that every other tree keeps its place.
            const double Off=FMath::Max(FMath::Abs(X-Kx),FMath::Abs(Y-Ky));
            const bool bMoat=Off<Side+19.;
            if((!bMoat && Terrain(X,Y)<2.5) || Off<Side+9. || FMath::Abs(X-Kx)<7.) continue;
            if(bMoat) { Random.FRand(); Random.FRand(); if(i%3) Random.FRand(); continue; }
            if(i%3) Tree(X,Y,Random.FRandRange(7.,14.)); else Palm(X,Y,Random.FRandRange(.9,1.5));
        }
        Gem(Kx+10.,Ky-8.,1.4); Gem(Kx-60.,Ky+70.,1.4);
        G.AddPickup(Item::Star,Kx-7.6,Ky+11.2,Yard+22.4);     // before the nose of the dragon
        G.AddPickup(Item::Star,Kx+Side,Ky+Side,Yard+31.);
    }

    Platform();                        // at sea: IslandPlekRig.inl

    // ---- The beach on the west coast, at the end of a road out of the west city.
    {
        const double Bx=BeachX, By=BeachY;
        // From the square of the beach station down to the huts, and on to the car park where the road from the west
        // city ends. (It used to run on for 600 m in one flat plane: through the platform and deep under the hills.)
        Street({{Bx+90.,0.},{Bx+22.,0.}},10.,Road,false);
        for(double X=Bx+26.;X<Bx+74.;X+=12.) Put(Box,White,{X,0.,Ground+.125},{4.,.2,.02});
        Put(Box,Road,{Bx+36.,19.,Ground-.02},{9.,31.,.18}); Mark(Bx+36.,19.,6.,17.,0.,3);
        Put(Box,Road,{Bx+39.,By+22.,2.565},{24.,16.,.6},FRotator(1.07,0.,1.15));       // the car park lies on the slope of the dune
        for(int i=0;i<12;i++) {
            const double Y=By-88.+i*9.;
            if(FMath::Abs(Y)<10. || (Y>By+10. && Y<By+38.)) continue;
            BeachHut(i,Bx+12.,Y);
        }
        for(int i=0;i<34;i++) {
            const double X=Bx+Random.FRandRange(-78.,-6.), Y=By+Random.FRandRange(-96.,112.);
            const double Z=Terrain(X,Y);
            if(Z<1.1 || Z>3.4 || FMath::Abs(Y)<7. || (X>Bx-50. && X<Bx-24. && Y>By-72. && Y<By-38.)) continue;
            BeachShade(i,X,Y,Z);
        }
        // Sandcastles as big as he is. They may be driven through.
        const FVector2D Castles[]={{-22.,-18.},{-34.,6.},{-18.,58.},{-40.,-84.},{-26.,86.},{-56.,-30.},{-16.,-70.}};
        for(int i=0;i<UE_ARRAY_COUNT(Castles);i++) {
            const double X=Bx+Castles[i].X, Y=By+Castles[i].Y, Z=Terrain(X,Y), W=1.5+.25*(i%3);
            if(Z<1.2) continue;
            Wall(X,Y,W*2.3,W*2.3,Z+W);
            Weak(Brittle::Hay,[&]{ Stad(*FString::Printf(TEXT("Zandkasteel%d"),i%4),X,Y,Z,180.+i*13.-39.,-1,-1,1.,W); },LastWall());
        }
        // The lifeguard's tower, a kiosk with a giant ice cream, and a net.
        const double Lx=Bx-34., Ly=By+34., Lz=Height(Lx,Ly);
        Stad(TEXT("Reddertoren"),Lx,Ly,Lz,180.);
        Wall(Lx,Ly,3.4,3.4,Lz+4.2);
        // It stood 20 m further on, two metres up in the air over the lower sand.
        const double Ky=By+24., Kz=Terrain(Bx+12.,Ky);
        Wall(Bx+12.,Ky,4.2,4.2,Kz+3.2); Stad(TEXT("IJskiosk"),Bx+12.,Ky,Kz+.02,180.); Lantern({Bx+8.6,Ky,Kz+2.6},FLinearColor(1.f,.80f,.55f),520.,.4);
        Stad(TEXT("Strandnet"),Bx-52.,By-52.,Height(Bx-52.,By-52.),0.);
        ParkEdge({Bx+39.,By+22.,2.565},{24.,16.,.6},FRotator(1.07,0.,1.15));
        for(int i=0;i<9;i++) G.AddProp(Toy::Ball,Bx-30.-(i%3)*7.,By-64.+(i/3)*9.,i*.7,1.3+.4*(i%3));
        Board(TEXT("STRAND"),Bx+52.,By-34.,0.,0x1fb5c9,2.);
        for(int i=0;i<44;i++) {
            const double X=Bx+Random.FRandRange(18.,70.), Y=By+Random.FRandRange(-110.,125.);
            if(FMath::Abs(Y)<9. || (Y>By+8. && Y<By+40. && X<Bx+56.) || (Y>0. && Y<40. && FMath::Abs(X-Bx-36.)<7.)) continue;
            Palm(X,Y,Random.FRandRange(1.,1.9));
        }
        Gem(Bx-40.,By-20.,1.4); Gem(Bx-60.,By+84.,1.4);
        G.AddPickup(Item::Star,Bx-220.,By+40.,1.6);
        G.AddPickup(Item::Ring,Bx-190.,By-30.,2.4,PI*.5);
    }

    DorpTop();              // the summit: IslandDorpPlek.inl

    // ---- The waterfall: a stream over the cliff across the water from the circuit.
    {
        const double Wx=FallX, Wy=FallY;
        FallBed();          // the stream, the water and the cave behind it: Falls() in IslandGrowth.inl
        Board(TEXT("WATERVAL"),Wx+34.,Wy-16.,180.,0x1f6fbf,1.5);
        // The landing stage across the water, where the boat waits.
        Beam({Wx-83.,Wy-26.,Ground-.13},{Wx-32.,Wy-26.,Ground-.13},5.4,KPlank,.26);
        for(int i=0;i<=8;i++) for(double S:{-1.,1.}) if(S>0. || i<7) Mooring(Wx-80.+i*6.,Wy-26.+S*2.6,Ground,i+(S>0.?1:0),S>0.?-90.:90.);      // none behind him where he arrives: a lantern stood before the lens
        Board(TEXT("WATERVAL"),Wx-88.,Wy-16.,180.,0x1f6fbf,1.3);
        for(int i=0;i<18;i++) {
            const double X=Wx+Random.FRandRange(12.,200.), Y=Wy+Random.FRandRange(-46.,70.);
            if(FMath::Abs(Y-(Wy+(X-Wx)*.18))>11.) Tree(X,Y,Random.FRandRange(9.,16.));
        }
        Gem(Wx+60.,Wy+18.,1.4); Gem(Wx+190.,Wy+48.,1.4);
        G.AddPickup(Item::Star,Wx-22.,Wy,2.2);
        G.AddPickup(Item::Ring,Wx-40.,Wy,8.,0.);
        G.AddPickup(Item::Ring,Wx-34.,Wy-70.,2.4,PI*.5);
    }
    bPlanting=false;
    // ---- The small harbours of the islands without a bridge (IslandHavens.h): a jetty with a light at its end, a bench to look over the water from, the name on a board.
    for(const Haven& Bay:Havens) {
        const auto At=[&](double Out,double Beside) { return FVector2D(Bay.Along(Out,Beside),Bay.Across(Out,Beside)); };
        const double Far=Bay.Long();
        Jetty(At(-3.,0.),At(Far,0.));
        const FVector2D Post=At(Far-.6,-1.7), Seat=At(-6.,-5.2), Name=At(-11.,8.), Crates=At(-4.5,4.6), Mast=At(-2.5,-2.9);
        const bool bLanding=Landing_(Bay,int(&Bay-Havens));      // the gate with the animal of this island, a shelter and a light (IslandBruggenWeg.inl)
        if(!bLanding) {
            Put(Cylinder,KPlank,{Post.X,Post.Y,2.6},{.16,.16,2.7});
            Put(Box,KDark,{Post.X,Post.Y,4.05},{.34,.34,.44});
            Lantern({Post.X,Post.Y,4.05},FLinearColor(1.f,.72f,.36f),260.,.34);
        }
        if(!bLanding && Height(Seat.X,Seat.Y)>.6) Place(TEXT("prop/prop_life_bench_a"),{Seat.X,Seat.Y,Height(Seat.X,Seat.Y)},Bay.dir-90.);
        if(Height(Crates.X,Crates.Y)>.6) Place(TEXT("prop/prop_life_crates"),{Crates.X,Crates.Y,Height(Crates.X,Crates.Y)},Bay.dir+20.);
        Pennant(Mast.X,Mast.Y,Height(Mast.X,Mast.Y),KGold);
        if(!bLanding) Board(*FString(Bay.name).ToUpper(),Name.X,Name.Y,Bay.dir,0x6b4423,.9);      // the animal on the gate says where he is
    }
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_LANDS circuit, volcano, treasure island, castle, platform, farm, beach, summit, village and waterfall"));
}
