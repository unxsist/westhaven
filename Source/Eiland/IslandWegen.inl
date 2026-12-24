// The roads outside the cities, drawn along the lines of IslandShapeRoads.inl: asphalt, bridges, guard rails, signs before the bends, lay-bys
// with a view. Included by IslandWorld.cpp. What stops him there stands in Game.walls, what falls over is Weak().
void FIslandBuilder::Countryside()
{
    // Where the floor of a city with a plan lies already (IslandCityFloor), that is the road: mine begins at its edge.
    const auto Paved=[](double X,double Y) {
#if __has_include("IslandCityFloor.h")
        return wijk::Planned(X,Y) && wijk::Crust(X,Y)>0.;
#else
        (void)X; (void)Y; return false;
#endif
    };
    const auto& All=CountryRoads();
    for(int Nth=0;Nth<int(All.size());Nth++) {
        const CountryRoad& R=All[size_t(Nth)];
        const bool Main=R.rank>1; const double Half=R.half;
        // The asphalt lies eight centimetres over the ground, and over a bridge on the line of its deck. In the red country it is a dirt track.
        TArray<FVector> Path; bool Dusty=false; double Skew[4]={};
        const auto Done=[&] {
            ON_SCOPE_EXIT { for(double& Each:Skew) Each=0.; };
            if(Path.Num()<2) return;
            if(R.rank==3) { Pave(Path,2.4,0xb59a6a,.05); return; }
            Pave(Path,Half*2.,Dusty?Dirt:Road,.08,Dusty?0.:Main?5.96:Half-.6,Main?White:0xd1ccbb,Main?.88:.72,Skew);
            if(!Dusty) for(int i=0;i+1<Path.Num();i++) {
                const FVector D=Path[i+1]-Path[i];
                if(Main) Beam(Path[i]+FVector(0.,0.,.092),Path[i+1]+FVector(0.,0.,.092),.21,0xd4ac62,.023);
                else if(i%2==0) Beam(Path[i]+D*.1+FVector(0.,0.,.092),Path[i]+D*.75+FVector(0.,0.,.092),.18,White,.023);
            }
        };
        const auto High=[&](int i) { const Waypoint& P=R.line[size_t(i)]; return RoadSpanAt(Nth,R.run[size_t(i)]) || brug::Aanloop(Nth,R.run[size_t(i)])?P.z+brug::Hoger(P.x,P.y):Terrain(P.x,P.y); };
        const auto Hung=[&](int i) { const RoadSpan* On=RoadSpanAt(Nth,R.run[size_t(i)]); return On && On->look==3; };
        for(int i=0;i<int(R.line.size());i++) {
            const Waypoint& P=R.line[size_t(i)]; const FVector Spot(P.x,P.y,High(i));
            if(Hung(i)) { Done(); Path.Reset(); continue; }      // the planks of the rope bridge
            // The leaves of the drawbridge bring their own asphalt: here the road stops at the one hinge and goes on at the other.
            bool bGap=false; if(i) for(const auto& G:brug::Overgangen().gat) if(G.weg==Nth) {
                const double A=R.run[size_t(i-1)],B=R.run[size_t(i)]; const auto Cut=[&](double S) { const Waypoint W=RoadAt(R,S); return FVector(W.x,W.y,W.z); };
                if(A<G.van && B>=G.van) { Path.Add(Cut(G.van)); Done(); Path.Reset(); }
                if(A<G.tot && B>=G.tot) { Path.Reset(); Path.Add(Cut(G.tot)); }
                bGap|=B>=G.van && B<G.tot;
            }
            if(bGap) continue;
            const auto Edge=[&](int In,int Off) { FVector A(R.line[size_t(In)].x,R.line[size_t(In)].y,High(In)),B(R.line[size_t(Off)].x,R.line[size_t(Off)].y,High(Off)); for(int k=0;k<7;k++) { const FVector M=(A+B)*.5; (Paved(M.X,M.Y)?A:B)=M; } return A; };
            // The asphalt it ends at (the street of a city, or another road) mostly lies at a slant to it: there the end is cut along that edge, or a wedge of bare ground lies across the lane. (vorm)
            const auto Reach=[&](const FVector& A,int In,int Off,int End) {
                const Waypoint &I=R.line[size_t(In)],&O=R.line[size_t(Off)]; const FVector2D To=FVector2D(I.x-O.x,I.y-O.y).GetSafeNormal(),Side=FVector2D(-To.Y,To.X)*(End?1.:-1.);
                const auto Beside=[](const CountryRoad& W,double X,double Y) {
                    double Best=1.e9; for(size_t k=0;k+1<W.line.size();k++) { const Waypoint &U=W.line[k],&V=W.line[k+1]; if(FMath::Abs(U.x-X)>60. || FMath::Abs(U.y-Y)>60.) continue;
                        const double Dx=V.x-U.x,Dy=V.y-U.y,L=Dx*Dx+Dy*Dy; if(L<1.e-9) continue; const double At=((X-U.x)*Dx+(Y-U.y)*Dy)/L; if(At>=0. && At<=1.) Best=FMath::Min(Best,FMath::Sqrt(FMath::Square(U.x+Dx*At-X)+FMath::Square(U.y+Dy*At-Y))); }
                    return Best;
                };
                const CountryRoad* Meets=nullptr; for(const CountryRoad& W:All) if(&W!=&R && Beside(W,A.X,A.Y)<W.half+3.) Meets=&W;
                const double Far=Meets?12.:4.;
                const auto Gap=[&](double S) { const FVector2D E=FVector2D(A.X,A.Y)+Side*(S*(Half-.1)); double T=-8.; while(T<Far && !Paved(E.X+To.X*T,E.Y+To.Y*T) && !(Meets && Beside(*Meets,E.X+To.X*T,E.Y+To.Y*T)<Meets->half)) T+=.1; return T; };
                const double L=Gap(-1.),M=Gap(0.),Q=Gap(1.);      // left, middle, right; only where it is one straight cut
                if(FMath::Max(L,Q)<.1 || FMath::Max(L,Q)>=Far || FMath::Min(L,Q)<-7.9 || FMath::Abs((L+Q)*.5-M)>1.) return;
                // Shorter only where the other road goes on past it: two roads that meet end to end would both step back from the same corner.
                const auto Past=[&](const Waypoint& W) { return FMath::Square(W.x-A.X)+FMath::Square(W.y-A.Y)>100.; }; const double Least=Meets && Past(Meets->line.front()) && Past(Meets->line.back())?-8.:0.;
                Skew[End]=FMath::Max(Least,L+.15); Skew[End+1]=FMath::Max(Least,Q+.15);
            };
            if(Paved(P.x,P.y)) {
                if(Path.Num()) { Path.Add(Edge(i,i-1)); Reach(Path.Last(),i,i-1,2); Done(); Path.Reset(); }
                if(i+1<int(R.line.size()) && !Paved(R.line[size_t(i+1)].x,R.line[size_t(i+1)].y)) { Path.Add(Edge(i,i+1)); Reach(Path.Last(),i,i+1,0); Dusty=!Main && Desert(P.x,P.y)>.6; }
                continue;
            }
            const bool Dust=!Main && Desert(P.x,P.y)>.6;
            if(Path.Num() && Dust!=Dusty) { Path.Add(Spot); Done(); Path.Reset(); }
            Dusty=Dust; Path.Add(Spot); if(!i) Reach(Spot,0,1,0); else if(i+1==int(R.line.size())) Reach(Spot,i,i-1,2);
        }
        Done();
        // White posts with a red eye along both sides. Where a guard rail stands (shape::Guards) there is none.
        if(R.rank==3) continue;
        for(int i=2;i+2<int(R.line.size());i+=1) {
            if(i%(Main?5:8)) continue;
            const Waypoint &P=R.line[size_t(i)],&Q=R.line[size_t(i+1)]; const double L=FMath::Max(.1,FMath::Sqrt(FMath::Square(Q.x-P.x)+FMath::Square(Q.y-P.y)));
            const FVector2D Way((Q.x-P.x)/L,(Q.y-P.y)/L),Out(-Way.Y,Way.X);
            if(RoadSpanAt(Nth,R.run[size_t(i)]) || RoadSpanAt(Nth,R.run[size_t(i+1)])) continue;
            for(double S:{-1.,1.}) {
                const FVector2D E=FVector2D(P.x,P.y)+Out*S*(Half+1.); const double Z=Terrain(E.X,E.Y);
                if((GroundUsed(E.X,E.Y) && OnRoad(E.X,E.Y)) || Paved(E.X,E.Y) || RailKeep(E.X,E.Y)) continue;
                bool Joined=false; for(const CountryRoad& O:All) if(&O!=&R) for(const Waypoint& End:{O.line.front(),O.line.back()}) Joined|=FMath::Square(End.x-P.x)+FMath::Square(End.y-P.y)<FMath::Square(26.);
                for(const shape::Guard& G:shape::Guards()) Joined|=FMath::Square(G.a.x-E.X)+FMath::Square(G.a.y-E.Y)<9. || FMath::Square(G.b.x-E.X)+FMath::Square(G.b.y-E.Y)<9.;
                if(Joined || Kat_(E.X,E.Y,Z,FMath::RadiansToDegrees(FMath::Atan2(Way.Y,Way.X))+(S>0.?0.:180.),i)) continue;
                Weak(Brittle::Bollard,[&]{
                    Put(Box,0xd9d3c3,{E.X,E.Y,Z+.5},{.13,.14,1.});
                    Put(Box,0xc0392b,{E.X,E.Y,Z+.84},{.142,.16,.14});
                });
            }
        }
    }
    // The guard rails: a band of steel on posts; along the footpath a handrail of wood.
    for(const shape::Guard& G:shape::Guards()) {
        const FVector A(G.a.x,G.a.y,G.a.z),B(G.b.x,G.b.y,G.b.z),D=B-A;
        if((GroundUsed(A.X,A.Y) && OnRoad(A.X,A.Y)) || Paved(A.X,A.Y) || Paved(B.X,B.Y)) continue;
        if(Rail_(A,B,G.wood)) { Fence_(A,B,G.wood?1.1:.95,G.wood?.2:.3); continue; }
        if(G.wood) { for(double U:{.55,1.05}) Beam(A+FVector(0.,0.,U),B+FVector(0.,0.,U),.09,0x8a5a33); Put(Cylinder,0x6b4423,A+FVector(0.,0.,.5),{.16,.16,1.3}); Fence_(A,B,1.1,.2); continue; }
        Beam(A+FVector(0.,0.,.68),B+FVector(0.,0.,.68),.07,0xb9bfc4,.26);
        Put(Box,0x8b9298,A+FVector(0.,0.,.38),{.1,.12,.82},FRotator(0.,D.Rotation().Yaw,0.));
        Fence_(A,B,.95);
    }
    for(const RoadSpan& S:RoadSpans()) if(S.look!=2 && S.look!=3 && !brug::Eigen(S)) Spanned(S);
}

// A long thin thing beside a road that stops him: a rail, a parapet, the foot of a wall.
void FIslandBuilder::Fence_(const FVector& A,const FVector& B,double Tall,double Thick,double Low)
{
    const FVector D=B-A; const int Bits=FMath::Max(1,FMath::CeilToInt(FMath::Abs(D.Z)/.3));
    for(int i=0;i<Bits;i++) { const FVector P=A+D*((i+.5)/Bits); Block One{P.X,P.Y,.5*D.Size2D()/Bits+.02,.5*Thick,P.Z+Tall,Low<-1.e8?Low:P.Z+Low}; One.turn=FMath::Atan2(D.Y,D.X); Pawn->Game.walls.push_back(One); }
}

// A stone bridge along the line of its road: round arches between piers, a parapet on both sides. Over a ravine the piers are high and slender.
void FIslandBuilder::Spanned(const RoadSpan& S)
{
    const CountryRoad& R=CountryRoads()[size_t(S.way)];
    const bool High=S.look==1 || S.look==4 || S.look==5; const double Half=R.half+.9,Long=S.to-S.from,Bay=High?25.4:20.6,Pier=High?1.7:1.3;
    const int Bays=!FCStringAnsi::Strcmp(S.name,"De Rivierbrug")?(Long<56.?1:3):FMath::Max(1,FMath::RoundToInt(Long/Bay));      // over a river one arch from bank to bank, or one in the middle: he floats through under it
    const double Each=Long/Bays;
    const auto At=[&](double Along,double Side,double Down) { double Turn=0.; const Waypoint P=RoadAt(R,Along,&Turn); return FVector(P.x-FMath::Sin(Turn)*Side,P.y+FMath::Cos(Turn)*Side,P.z-Down); };
    const auto Turn=[&](double Along) { double A=0.; RoadAt(R,Along,&A); return FMath::RadiansToDegrees(A); };
    UMaterialInterface* Skin=Finishes.FindRef(0xa7a297); if(!Skin) Skin=MaterialNamed(TEXT("StoneWall")); if(!Skin) Skin=Color(0xa7a297,true);
    const auto Mesh=[&](TArray<FVector>& P,TArray<FVector>& N,TArray<int32>& I,TArray<FVector2D>& U) {
        if(!I.Num()) return;
        auto* Part2=Part<UProceduralMeshComponent>(); Part2->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part2->CreateMeshSection_LinearColor(0,P,I,N,U,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false,false); Part2->SetMaterial(0,Skin);
        P.Reset(); N.Reset(); I.Reset(); U.Reset();
    };
    TArray<FVector> P,N; TArray<int32> I; TArray<FVector2D> U;
    // Four corners, seen from the side the normal points to. Both ways round, so that nothing is open from below.
    const auto Quad=[&](const FVector& A,const FVector& B,const FVector& C,const FVector& D,const FVector& Out,const FVector2D& Ua,const FVector2D& Ub,const FVector2D& Uc,const FVector2D& Ud) {
        const int K=P.Num(); for(const FVector& V:{A,B,C,D}) { P.Add(V*100.); N.Add(Out); } for(const FVector2D& V:{Ua,Ub,Uc,Ud}) U.Add(V);
        if(FVector::DotProduct(FVector::CrossProduct(C-A,B-A),Out)>0.) I.Append({K,K+1,K+2,K,K+2,K+3}); else I.Append({K,K+2,K+1,K,K+3,K+2});
    };
    constexpr double Slab=.62;                                              // the arch begins this far under the asphalt
    for(int b=0;b<Bays;b++) {
        const double From=S.from+Each*b,To=From+Each,Open0=From+(b?Pier:1.),Open1=To-(b+1<Bays?Pier:1.),Wide=(Open1-Open0)*.5,Mid=(Open0+Open1)*.5;
        const double Ground0=Surface(At(Mid,Half+3.,0.).X,At(Mid,Half+3.,0.).Y),Room=RoadAt(R,Mid).z-FMath::Max(Ground0,0.)-Slab;
        const double Rise=FMath::Min(Wide,FMath::Max(1.4,Room*(High?.8:.62)));
        const auto Under=[&](double Along) { const double T=(Along-Mid)/Wide; return Slab+Rise*(1.-FMath::Sqrt(FMath::Max(0.,1.-T*T))); };
        constexpr int Steps=18; const double Foot=Slab+Rise;
        for(int k=0;k<Steps;k++) {
            // Closer together towards the springing, where the curve is steep.
            const auto Cut=[&](int j) { return Mid-Wide*FMath::Cos(PI*j/Steps); };
            const double A=Cut(k),B=Cut(k+1),Da=Under(A),Db=Under(B);
            for(double Side:{-1.,1.}) { const FVector Out=FVector(At(Mid,Side,0.)-At(Mid,0.,0.)).GetSafeNormal2D();
                Quad(At(A,Side*Half,.05),At(B,Side*Half,.05),At(B,Side*Half,Db),At(A,Side*Half,Da),Out,{A/3.,.05/3.},{B/3.,.05/3.},{B/3.,Db/3.},{A/3.,Da/3.}); }
            const FVector La=At(A,-Half,Da),Lb=At(B,-Half,Db),Ra=At(A,Half,Da),Rb=At(B,Half,Db); const FVector Along=(Lb-La).GetSafeNormal(),Sideways=(Ra-La).GetSafeNormal();
            FVector Down=FVector::CrossProduct(Along,Sideways).GetSafeNormal(); if(Down.Z>0.) Down=-Down;
            Quad(La,Lb,Rb,Ra,Down,{A/3.,0.},{B/3.,0.},{B/3.,Half*2./3.},{A/3.,Half*2./3.});
        }
        // The piers, down to the ground or the bottom of the water, wider at the foot.
        for(int End=0;End<2;End++) {
            const bool Shore=(End==0 && b==0) || (End==1 && b+1==Bays); if(End==1 && !Shore) continue;
            const double C=End?To:From,Thick=Shore?1.:Pier; const FVector Top=At(C,0.,0.); const double Floor=Terrain(Top.X,Top.Y)-1.4,Up=Top.Z-.05;
            const double Yaw=Turn(C);
            Put(Box,0xa7a297,{Top.X,Top.Y,(Floor+Up)*.5},{Thick*2.,Half*2.-.02,Up-Floor},FRotator(0.,Yaw,0.));
            if(High) for(double Part2:{.33,.66}) { const double H=(Up-Slab-Rise-Floor)*Part2; if(H>5.) Put(Box,0xa7a297,{Top.X,Top.Y,Floor+H*.5},{Thick*2.+1.6*(1.-Part2),Half*2.+1.6*(1.-Part2),H},FRotator(0.,Yaw,0.)); }
            else Put(Cylinder,0xa79b87,{Top.X,Top.Y,FMath::Max(Floor,-6.)*.5+.4},{Thick*2.+1.6,Half*2.+1.4,FMath::Abs(FMath::Max(Floor,-6.))+1.6},FRotator(0.,Yaw,0.));
            for(double K:{-.75,-.25,.25,.75}) Wall_(At(C,K*Half,0.),Yaw,Thick,Half*.26,Up-Slab-1.);
            Mark(Top.X,Top.Y,Thick+1.,Half+1.,Yaw,3);
        }
        Mesh(P,N,I,U);
    }
    // The parapet: a low wall with a coping, a pillar with a lamp over every pier.
    const int Bits=FMath::CeilToInt(Long/3.);
    for(double Side:{-1.,1.}) {
        for(int i=0;i<Bits;i++) {
            const FVector A=At(S.from+Long*i/Bits,Side*(Half-.2),0.),B=At(S.from+Long*(i+1)/Bits,Side*(Half-.2),0.);
            Beam(A+FVector(0.,0.,.42),B+FVector(0.,0.,.42),.34,0xa7a297,1.06); Beam(A+FVector(0.,0.,1.),B+FVector(0.,0.,1.),.5,0xd3c8b4,.14);
            Fence_(A,B,1.07,.5,-1.2);
        }
        for(int b=0;b<=Bays;b++) {
            const FVector C=At(S.from+Each*b,Side*(Half-.2),0.);
            Put(Box,0xc4b8a3,C+FVector(0.,0.,.6),{.8,.8,1.5},FRotator(0.,Turn(S.from+Each*b),0.)); Put(Box,0xe0d6c2,C+FVector(0.,0.,1.4),{.96,.96,.14},FRotator(0.,Turn(S.from+Each*b),0.));
            Put(Cylinder,Ink,C+FVector(0.,0.,2.5),{.1,.1,2.1}); Put(Sphere,0xfff0d0,C+FVector(0.,0.,3.66),FVector(.38),FRotator::ZeroRotator,false);
            Lantern(C+FVector(0.,0.,3.6),FLinearColor(1.f,.76f,.46f),360.,.38);
        }
    }
}

// Every lane of the traffic is kept free: no grass, no plant, no stone of anybody grows there (they all ask GroundAt). And the log says where a lane has
// no asphalt under it and no deck of a bridge: the piece before a gate of the city was missing for a day, and the school bus drove through the ferns.
void FIslandBuilder::KeepLanes()
{
    int Bare=0; FString Where; FVector2D Last(1.e9,1.e9);
    for(const auto& R:Pawn->Roads.Lines()) for(size_t i=0;i+1<R.line.size();i++) {
        const Waypoint &P=R.line[i],&Q=R.line[i+1]; const double Long=FMath::Sqrt(FMath::Square(Q.x-P.x)+FMath::Square(Q.y-P.y)); if(Long<.05) continue;
        const double Ux=(Q.x-P.x)/Long,Uy=(Q.y-P.y)/Long;
        for(double S=0.;S<Long;S+=5.) {
            const double X=P.x+Ux*S,Y=P.y+Uy*S,Off=R.half*.6,Z=P.z+(Q.z-P.z)*S/Long; if(Z-Terrain(X,Y)>1.2) continue;         // over a bridge
            for(double V:{-Off,Off}) { const double Px=X-Uy*V,Py=Y+Ux*V; if((Pawn->GroundAt(Px,Py)&4) || OnRoad(Px,Py) || Surface(Px,Py)>Terrain(Px,Py)+.05) continue;
                ++Bare; if(FVector2D::DistSquared(Last,{Px,Py})>900. && Where.Len()<1500) { Where+=FString::Printf(TEXT(" (%.0f,%.0f)"),Px,Py); Last={Px,Py}; } }
            Mark(X+Ux*2.5,Y+Uy*2.5,3.2,R.half+.6,FMath::RadiansToDegrees(FMath::Atan2(Uy,Ux)),3);
        }
    }
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_BAAN %d points on the lanes of the traffic without a road under them%s"),Bare,*Where);
}

// Something solid that stands at an angle.
void FIslandBuilder::Wall_(const FVector& At,double Heading,double HalfX,double HalfY,double Top)
{
    Block One{At.X,At.Y,HalfX,HalfY,Top}; One.turn=FMath::DegreesToRadians(Heading); Pawn->Game.walls.push_back(One);
}

// The avenue between the west city and the harbour: a long swing round the fields, under two rows of trees.
void FIslandBuilder::Avenue()
{
    const auto At=[](double X) { return FVector(X,shape::Avenue(X),Ground); };
    TArray<FVector> Path; for(int i=0;i<=68;i++) Path.Add(At(FMath::Lerp(-1290.,-742.,i/68.)));
    Pave(Path,23.4,Road,.06,10.98,0xd1ccbb,.60);
    for(int i=0;i+1<Path.Num();i++) { const FVector D=Path[i+1]-Path[i]; Beam(Path[i]+D*.2+FVector(0.,0.,.094),Path[i]+D*.7+FVector(0.,0.,.094),.21,0xcac9be,.027); }
    for(double X=-1284.;X<-748.;X+=17.) {
        const FVector P=At(X),D=(At(X+1.)-At(X-1.)).GetSafeNormal(),S(-D.Y,D.X,0.); const int Nth=FMath::RoundToInt((X+1284.)/17.);
        for(double E:{-1.,1.}) {
            const FVector T=P+S*E*17.2; if(E<0. && FMath::Abs(T.X-(FarmX+24.))<9.) continue;      // the lane of the farm
            if(!GroundUsed(T.X,T.Y)) Tree(T.X,T.Y,Random.FRandRange(11.5,14.5));
            if((Nth+(E>0.?1:0))%2==0) { const FVector L=P+D*8.5+S*E*13.6; StreetLight(L.X,L.Y,FMath::RadiansToDegrees(FMath::Atan2(-S.Y*E,-S.X*E)),1,Ground); }
        }
    }
}
