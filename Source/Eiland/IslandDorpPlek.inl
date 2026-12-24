// The winter village and the gold town, what stands still of them: houses, trodden ground, the cable car over the valley, the sledge run from the summit, the red
// rock with the mine and its rails, lamps, tents. The tables are those of IslandDorp.h, so that what he sees is what he walks on. What moves is drawn in
// IslandDorpShow.cpp. Part of IslandWorld.cpp.
UStaticMeshComponent* FIslandBuilder::DorpStuk(const TCHAR* Name,const FVector& At,double Heading,float Cull)
{
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Island/Dorp/SM_Dorp%s.SM_Dorp%s"),Name,Name));
    if(!Mesh) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MISSING_MESH Dorp/%s"),Name); return nullptr; }
    auto* One=Part<UStaticMeshComponent>();
    One->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    One->SetStaticMesh(Mesh);
    One->SetRelativeLocationAndRotation(At*100.,FRotator(0.,Heading,0.));
    One->SetCustomPrimitiveDataFloat(7,1.f);                                   // snow lies on it
    if(Cull>0.f) One->SetCullDistance(Cull*100.f);
    return One;
}
UInstancedStaticMeshComponent* FIslandBuilder::DorpRij(const TCHAR* Name,float Cull)
{
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Island/Dorp/SM_Dorp%s.SM_Dorp%s"),Name,Name));
    if(!Mesh) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MISSING_MESH Dorp/%s"),Name); return nullptr; }
    auto* Row=Part<UInstancedStaticMeshComponent>();
    Row->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Row->SetStaticMesh(Mesh);
    if(Cull>0.f) Row->SetCullDistances(int32(Cull*80.f),int32(Cull*100.f));
    Row->SetCustomPrimitiveDataFloat(7,1.f);
    return Row;
}
// A model whose front looks along `Yaw` (radians), as in the tables.
static double DorpFront(double Yaw) { return FMath::RadiansToDegrees(Yaw)-90.; }

// A filling station on a country road: lamps along the road, somebody to help him, a family choosing at the shop, and where there is room the car wash,
// straight through from the pumps to the grass behind it.
void FIslandBuilder::DorpTank(const dorp::Huis& H)
{
    const double Turn=FMath::RadiansToDegrees(H.yaw),Z=H.z; const int n=int(FMath::Abs(H.x))%7;
    const auto P=[&](double U,double V) { const dorp::V At=dorp::Buiten(H,U,V,0.); return FVector2D(At.x,At.y); };
    if(FMath::Abs(FMath::Fmod(Turn,90.))<.01) CarWash(P(13.6,-7.2),Z+.03,FMath::Abs(FMath::Sin(H.yaw))>.5?90.:0.);
    for(double U:{-19.,0.,19.}) { const FVector2D L=P(U,13.6); StreetLight(L.X,L.Y,Turn,0,Z); }
    const auto Stands=[&](EFigure Who,int Nth,double U,double V,double Side) { const FVector2D At=P(U,V); Pawn->AddFolk(Who,Nth,At.X,At.Y,Z+.05,Turn+Side,0.,true); };
    Stands(EFigure::Crew,41+n,.6,-4.4,0.); Stands(EFigure::Kids,43+n,-7.,-4.1,-20.); Stands(EFigure::Town,46+n*2,-5.9,-4.,15.);
}

// The houses of one place with their lamps, and the ground they take.
void FIslandBuilder::DorpHuizen(int Gebied)
{
    for(const dorp::Huis& H:dorp::Huizen()) {
        if(H.gebied!=Gebied) continue;
        DorpStuk(ANSI_TO_TCHAR(H.naam),FVector(H.x,H.y,H.z),DorpFront(H.yaw),0.f);
        if(!H.vorm) continue;
        for(int i=0;i<H.vorm->nLampen;i++) {
            const dorp::Licht& L=H.vorm->lampen[i]; const dorp::V At=dorp::Buiten(H,L.x,L.y,L.z);
            Lantern(FVector(At.x,At.y,At.z),FLinearColor(L.r,L.g,L.b),L.power,L.size);
        }
        double X0=1e9,X1=-1e9,Y0=1e9,Y1=-1e9;
        for(int i=0;i<H.vorm->nDozen;i++) { const dorp::Doos& D=H.vorm->dozen[i]; X0=FMath::Min(X0,double(D.x0)); X1=FMath::Max(X1,double(D.x1)); Y0=FMath::Min(Y0,double(D.y0)); Y1=FMath::Max(Y1,double(D.y1)); }
        const dorp::V Mid=dorp::Buiten(H,(X0+X1)*.5,(Y0+Y1)*.5,0.);
        Mark(Mid.x,Mid.y,(X1-X0)*.5+1.4,(Y1-Y0)*.5+1.4,DorpFront(H.yaw),3);
        if(!FCStringAnsi::Strcmp(H.naam,"Tankplek")) DorpTank(H);
    }
    for(const dorp::Pad& P:dorp::Voetpaden()) if(P.gebied==Gebied) Mark(P.x,P.y,P.halfx+.3,P.halfy+.3,P.yaw,3);
}

// A cord from A to B: thin, straight, one cylinder.
void FIslandBuilder::DorpTouw(const FVector& A,const FVector& B,double Thick,int Tint)
{
    const FVector D=B-A; const double L=D.Size(); if(L<.01) return;
    Put(Cylinder,Tint,(A+B)*.5,{Thick,Thick,L},FRotationMatrix::MakeFromZ(D/L).Rotator());
}

// What lies between the villages: the ropes and masts of the cable car, the gutter of the sledge run on its trestles, the rails of the mine and the rock.
void FIslandBuilder::DorpLijnen()
{
    for(const dorp::Stuk& S:dorp::Stukken()) DorpStuk(ANSI_TO_TCHAR(S.naam),FVector(S.x,S.y,S.z),0.,0.f);
    // Whoever drives sees the laughing signs from afar: no tree takes root in between (bit 8: the grass stays).
    for(const dorp::Zicht& S:dorp::Bordzicht()) Mark((S.x0+S.x1)*.5,(S.y0+S.y1)*.5,FMath::Sqrt(FMath::Square(S.x1-S.x0)+FMath::Square(S.y1-S.y0))*.5,1.1,FMath::RadiansToDegrees(FMath::Atan2(S.y1-S.y0,S.x1-S.x0)),8);

    // ---- The cable car.
    const auto& Rope=dorp::Rope(); const int Last=dorp::Masts-1;
    const double Way=FMath::RadiansToDegrees(FMath::Atan2(Rope[Last].foot.y-Rope[0].foot.y,Rope[Last].foot.x-Rope[0].foot.x))-90.;
    auto *Head=DorpRij(TEXT("Kabelmast"),1800.f),*Leg=DorpRij(TEXT("Kabelpoot"),1800.f),*Foot_=DorpRij(TEXT("Kabelvoet"),500.f);
    const auto Spot=[&](UInstancedStaticMeshComponent* Row,double X,double Y,double Z) { if(Row) Row->AddInstance(FTransform(FRotator(0.,Way,0.),FVector(X,Y,Z)*100.)); };
    for(int i=1;i<Last;i++) {
        const dorp::Mast& M=Rope[size_t(i)];
        Spot(Head,M.foot.x,M.foot.y,M.rope);
        for(double Z=M.rope-12.;Z>M.foot.z+.2;Z-=4.) Spot(Leg,M.foot.x,M.foot.y,Z);
        Spot(Foot_,M.foot.x,M.foot.y,M.foot.z);
        Mark(M.foot.x,M.foot.y,3.,3.,Way,3);
        Lantern(FVector(M.foot.x,M.foot.y,M.rope+1.4),FLinearColor(1.f,.25f,.15f),0.,.5);         // a red light on top, as on every mast
    }
    const double Long=dorp::RopeLong(); const int Pieces=int(Long/7.);
    for(int Side:{-1,1}) for(int i=0;i<Pieces;i++) {
        const dorp::V A=dorp::OnRope(Long*i/Pieces,Side).at,B=dorp::OnRope(Long*(i+1)/Pieces,Side).at;
        DorpTouw(FVector(A.x,A.y,A.z),FVector(B.x,B.y,B.z),.075,0x24272a);
        const double Low=(A.z+B.z)*.5-dorp::Hang-Terrain((A.x+B.x)*.5,(A.y+B.y)*.5);
        if(Low<24.) Mark((A.x+B.x)*.5,(A.y+B.y)*.5,4.2,3.6,Way+90.,3);                              // no treetop where a cabin comes by
    }

    // ---- Nothing grows on the run, nor under a low bridge of it.
    const auto Clear=[&](const dorp::Baan& Line,double Half) {
        for(double S=0.;S<Line.Long();S+=5.) {
            const dorp::Punt P=Line.On(S); if(P.at.z-Terrain(P.at.x,P.at.y)>22.) continue;
            Mark(P.at.x,P.at.y,3.4,Half,FMath::RadiansToDegrees(FMath::Atan2(P.ahead.y,P.ahead.x)),3);
        }
    };
    Clear(dorp::Slee(),5.2); Clear(dorp::Slee(1),5.2); Clear(dorp::Vuurspoor(),4.); Clear(dorp::Mijn(),4.);

    // ---- A post with a bracket for every lump of gold beside the rails.
    const dorp::Baan& Rails=dorp::Mijn();
    for(const dorp::Bel& L:dorp::Klompen()) {
        const dorp::Punt P=Rails.On(L.s); const FVector At(P.at.x,P.at.y,P.at.z),Up(P.up.x,P.up.y,P.up.z),Ahead(P.ahead.x,P.ahead.y,P.ahead.z),Right=FVector::CrossProduct(Up,Ahead);
        const FVector Base=At+Right*L.w*1.55; const double Low=FMath::Max(-1.2,Terrain(Base.X,Base.Y)-.2-At.Z);
        DorpTouw(Base+FVector(0.,0.,Low),Base+Up*1.0,.13,0x6b4a2c); DorpTouw(Base+Up*.92,At+Right*L.w*1.1+Up*.92,.09,0x6b4a2c);
    }
}

void FIslandBuilder::DorpWinter()
{
    const double X=WinterX,Y=WinterY,Z=WinterHigh;
    DorpStuk(TEXT("GrondWinter"),{X,Y,Z},0.,0.f);
    DorpHuizen(dorp::Winter);
    for(const dorp::Paal& P:dorp::Lantaarns()) StreetLight(X+P.x,Y+P.y,P.yaw,3,Z);
}

void FIslandBuilder::DorpGoud()
{
    auto& G=Pawn->Game;
    const double X=WestX,Y=WestY,Z=WestHigh;
    dorp::Muren(G.walls);                                        // those of the winter village, the masts and the trestles as well: once
    DorpStuk(TEXT("GrondGoud"),{X,Y,Z},0.,0.f);
    DorpHuizen(dorp::Goud);
    DorpLijnen();
    const auto Loose_=[&](const TCHAR* Name,double U,double V,double Yaw,double Half,double High) {
        DorpStuk(Name,{X+U,Y+V,Z},Yaw-90.,0.f); if(Half>0.) { Wall(X+U,Y+V,Half*2.,Half*2.,Z+High); Mark(X+U,Y+V,Half+1.,Half+1.,0.,3); }
    };
    // The water towers: he can walk under them, their four feet stand in the way.
    for(const FVector2D& W:{FVector2D(-31.,33.),FVector2D(112.,-14.)}) {
        DorpStuk(TEXT("Watertoren"),{X+W.X,Y+W.Y,Z},180.,0.f); Mark(X+W.X,Y+W.Y,3.4,3.4,0.,3);
        for(double A:{-1.,1.}) for(double B:{-1.,1.}) Wall(X+W.X+A*1.95,Y+W.Y+B*1.95,.5,.5,Z+6.4);
        G.walls.push_back({X+W.X,Y+W.Y,2.6,2.6,Z+10.2,Z+6.3});
    }
    Loose_(TEXT("Windmolen"),-64.,38.,-90.,1.1,11.);
    Loose_(TEXT("Schachtbok"),-62.,-78.,-90.,0.,0.);
    { const double S=Terrain(X-62.,Y-78.); (void)S; for(double A:{-1.,1.}) for(double B:{-1.,1.}) Wall(X-62.+A*2.3,Y-78.+B*2.3,.6,.6,Z+13.); Mark(X-62.,Y-78.,4.,4.,0.,3); }
    Loose_(TEXT("Goudwagen"),-19.,27.,-90.,0.,0.); Wall(X-19.,Y+27.,4.6,2.6,Z+1.7); Mark(X-19.,Y+27.,3.6,3.,0.,3);
    DorpStuk(TEXT("Wasgoot"),{X+46.5,Y-20.,Z},0.,0.f); Wall(X+46.5,Y-20.4,8.6,1.3,Z+.8); Mark(X+46.5,Y-20.,5.5,2.6,0.,3);
    Centre(TEXT("prop/prop_life_well"),X-8.,Y+31.,Z+.03,0.,1.2);

    // The camp of the diggers: five tents round a fire, logs to sit on. Not further east: from 89 on the land goes down under the viaduct.
    static const double Tents[][3]={{66.5,41.,20.},{71.5,46.5,60.},{79.,46.5,110.},{84.,41.,150.},{84.5,33.,190.}};
    for(const auto& T:Tents) {
        const double Tx=X+T[0],Ty=Y+T[1],Yaw=FMath::RadiansToDegrees(FMath::Atan2(Y+36.-Ty,X+75.-Tx));
        DorpStuk(TEXT("Tent"),{Tx,Ty,Terrain(Tx,Ty)},Yaw-90.,0.f); Mark(Tx,Ty,2.6,2.6,Yaw,3);
        Bar(Tx,Ty,1.7,1.5,FMath::DegreesToRadians(Yaw),Z+1.7,Z-.5);
        Lantern({Tx+FMath::Cos(FMath::DegreesToRadians(Yaw))*1.1,Ty+FMath::Sin(FMath::DegreesToRadians(Yaw))*1.1,Z+1.3},FLinearColor(1.f,.6f,.28f),130.,.2);
    }
    for(int k=0;k<4;k++) { const double A=k*PI*.5+.6; Put(Cylinder,0x6b4a2c,{X+75.+FMath::Cos(A)*3.,Y+36.+FMath::Sin(A)*3.,Z+.24},{.46,.46,2.1},FRotator(90.,FMath::RadiansToDegrees(A)+90.,0.)); }
    Pawn->Galas.Add({FVector(X+75.,Y+36.,Z+1.6),FLinearColor(1.f,.5f,.2f),900.f,15.f,0});

    // The meadow beside the stable: rails all round, with an opening towards the street.
    const double Fx0=X+42.,Fx1=X+61.,Fy0=Y+21.,Fy1=Y+38.;
    const auto Rail=[&](FVector2D A,FVector2D B) {
        const double L=(B-A).Size(); const int N=FMath::Max(1,int(L/2.6)); const FVector2D D=(B-A)/L;
        for(int i=0;i<=N;i++) { const FVector2D P=A+D*(L*i/N); Put(Cylinder,0x7a5a3a,{P.X,P.Y,Z+.62},{.17,.17,1.5}); }
        for(double U:{.45,.85,1.22}) Put(Box,0x8d6b46,{(A.X+B.X)*.5,(A.Y+B.Y)*.5,Z+U},{L,.07,.15},FRotator(0.,FMath::RadiansToDegrees(FMath::Atan2(D.Y,D.X)),0.));
        Bar((A.X+B.X)*.5,(A.Y+B.Y)*.5,L*.5,.12,FMath::Atan2(D.Y,D.X),Z+1.3,Z-.4);
    };
    Rail({Fx0,Fy1},{Fx1,Fy1}); Rail({Fx0,Fy0},{Fx0,Fy1}); Rail({Fx1,Fy0},{Fx1,Fy1}); Rail({Fx0,Fy0},{Fx0+7.,Fy0}); Rail({Fx1-7.,Fy0},{Fx1,Fy0});
    Centre(TEXT("prop/prop_life_water_trough"),Fx0+3.,Fy1-3.,Z+.05,0.); Mark((Fx0+Fx1)*.5,(Fy0+Fy1)*.5,9.,8.,0.,1);
    for(int i=0;i<5;i++) G.AddProp(Toy::Bale,Fx1-2.5-(i%3)*1.5,Fy1-2.-(i/3)*1.5,i*.4,1.1);
}

// Who lives and works there. Everybody has a place in his own house, measured as in the tables: x to the right of whoever looks at the front, y towards them.
// The farm: its houses, the yard between them, a cow to milk and her friends in the stable. The rest of the farm is in Farm() (IslandCountry.inl).
void FIslandBuilder::DorpBoer()
{
    DorpStuk(TEXT("GrondBoer"),FVector(FarmX,FarmY,Ground),0.,0.f);
    DorpHuizen(dorp::Boer);
    for(const dorp::Huis& H:dorp::Huizen()) if(H.gebied==dorp::Boer) {
        const auto Stands=[&](EFigure Who,int Nth,double U,double V,double Up,double Turn,bool Act=true) { const dorp::V At=dorp::Buiten(H,U,V,Up); Pawn->AddFolk(Who,Nth,At.x,At.y,At.z+.02,FMath::RadiansToDegrees(H.yaw)+Turn,0.,Act); };
        const FString Is(ANSI_TO_TCHAR(H.naam));
        if(Is==TEXT("Koestal")) {
            // The one beside the pail stands still for him; the others eat with their heads through the bars.
            Stands(EFigure::Cow,1,4.9,-2.45,.1,178.);
            for(int i=0;i<4;i++) { Stands(EFigure::Cow,i+2,4.3,-6.4-i*3.72,.1,90.); if(i!=1) Stands(EFigure::Cow,i+6,-4.3,-6.4-i*3.72,.1,-90.); }
            Stands(EFigure::LyingCow,0,-5.,-3.1,.1,-80.);
        } else if(Is==TEXT("Molen")) Stands(EFigure::Farmer,3,3.6,1.4,0.,20.);
        else if(Is==TEXT("Kippenhok")) for(int i=0;i<4;i++) Stands(EFigure::Hen,i+3,.9+i*.55,-3.9+(i%2)*.8,.02,i*83.);
        else if(Is==TEXT("Hoeve")) { Stands(EFigure::Town,12,-2.9,1.6,0.,10.); Stands(EFigure::Dog,0,4.9,1.8,0.,-20.,false); }
    }
}
void FIslandBuilder::DorpVolk()
{
    int n=0;
    const auto Stands=[&](const dorp::Huis& H,EFigure Who,int Nth,double U,double V,double Up,double Turn,bool Act=true) {     // Turn 0: he looks out of the front
        const dorp::V At=dorp::Buiten(H,U,V,Up); Pawn->AddFolk(Who,Nth,At.x,At.y,At.z+.02,FMath::RadiansToDegrees(H.yaw)+Turn,0.,Act);
    };
    for(const dorp::Huis& H:dorp::Huizen()) {
        const FString Is(ANSI_TO_TCHAR(H.naam)); ++n;
        if(Is==TEXT("Saloon")) {
            Stands(H,EFigure::West,2,-6.1,-7.5,.16,-90.);                                        // behind the bar
            for(int i=0;i<3;i++) Stands(H,EFigure::West,i*3+1,-3.55,-9.6+i*2.2,.16,90.+i*7.,i!=1);     // and in front of it
            for(int i=0;i<4;i++) Stands(H,EFigure::West,i*2,1.9+i*1.3,-10.2-(i%2)*.7,.58,(i%2?-12.:12.));      // on the stage
            Stands(H,EFigure::Kids,1,3.4,-8.2,.16,180.); Stands(H,EFigure::Kids,4,4.6,-8.4,.16,170.);
        } else if(Is==TEXT("Smidse")) Stands(H,EFigure::West,5,-1.3,-3.2,0.,-70.);
        else if(Is==TEXT("Stal")) { for(int i=0;i<3;i++) Stands(H,EFigure::Horse,i+1,i==1?-4.5:4.5,i==0?-2.9:i==1?-6.3:-9.6,.03,i==1?-90.:90.,false); Stands(H,EFigure::Farmer,0,1.8,-1.2,.02,40.); }
        else if(Is==TEXT("School")) { for(int i=0;i<5;i++) Stands(H,EFigure::Kids,i,-3.+i*1.5,3.4+(i*7%3)*.8,.02,i*75.); }
        else if(Is==TEXT("Mijnstation")) { Stands(H,EFigure::Station,0,-3.2,1.2,0.,30.); Stands(H,EFigure::Crew,1,4.6,1.6,0.,-20.); }
        else if(Is==TEXT("Stampwerk")) { Stands(H,EFigure::Crew,2,-3.4,2.6,0.,15.); Stands(H,EFigure::Crew,0,3.6,3.2,0.,160.); }
        else if(Is==TEXT("Bakker")) { Stands(H,EFigure::Town,6,3.2,-.75,.05,0.); Stands(H,EFigure::Kids,2,2.6,1.7,0.,170.); Stands(H,EFigure::Town,11,3.9,1.9,0.,195.); }
        else if(Is==TEXT("Chocomok")) { Stands(H,EFigure::Town,9,0.,-1.25,.05,0.); Stands(H,EFigure::Kids,3,-.7,1.5,0.,185.); Stands(H,EFigure::Kids,0,.6,1.8,0.,175.); }
        else if(Is==TEXT("Schaatshut")) Stands(H,EFigure::Town,4,1.6,-.7,.05,0.);
        else if(Is==TEXT("Kabeldal") || Is==TEXT("Kabeltop")) { const double Up=Is==TEXT("Kabeldal")?3.2:1.6; Stands(H,EFigure::Station,0,.75,-6.1,Up,20.); }
        else if(Is==TEXT("Herberg")) { Stands(H,EFigure::Town,2,1.9,2.2,.16,25.); Stands(H,EFigure::Town,13,-7.3,2.3,.16,-50.); Stands(H,EFigure::Kids,5,-3.9,2.4,.16,60.); }
        else if(Is==TEXT("Sheriff")) { Stands(H,EFigure::Guard,0,-1.9,1.5,.16,12.); }
        else if(H.gebied==dorp::Goud && H.vorm && H.vorm->front<14.5) {
            // On the boardwalk in front of the shops: some look at what there is, some stroll to and fro.
            const double W=H.vorm->front*.5-1.3; const dorp::V A=dorp::Buiten(H,-W,1.75,.16),B=dorp::Buiten(H,W,1.75,.16);
            if(n%3==1) { Stands(H,EFigure::West,n*3,-.6,1.5,.16,95.); Stands(H,EFigure::West,n*3+1,.6,1.5,.16,-95.); }
            else Stroll({A.x,A.y},{B.x,B.y},A.z+.02,EFigure::West,n*5+1);
        } else if(H.gebied==dorp::Winter && n%2) Stands(H,EFigure::Town,n,2.6+(n%3)*.6,2.4,0.,n%4?18.:-24.);
    }
    // Round the fire of the diggers, at the pans, in the meadow.
    for(int k=0;k<4;k++) { const double A=k*PI*.5+.6; Pawn->AddFolk(EFigure::Seated,k,WestX+75.+FMath::Cos(A)*3.,WestY+36.+FMath::Sin(A)*3.,WestHigh+.02,FMath::RadiansToDegrees(A)+180.,0.,true); }
    Pawn->AddFolk(EFigure::West,3,WestX+42.6,WestY-18.6,WestHigh+.03,-90.,0.,true);
    for(int i=0;i<3;i++) Pawn->AddFolk(EFigure::Horse,i+2,WestX+47.+i*4.6,WestY+25.+i*3.4,WestHigh+.03,i*80.+20.,3.,i==1);
    for(int i=0;i<4;i++) Pawn->AddFolk(EFigure::Hen,i,WestX+38.+i*.9,WestY+18.6+(i%2)*1.2,WestHigh+.03,i*71.,2.,true);
}

// ---- The summit, 650 m up: the MEGASPRONG with its run-in, a tower with a cafe, the observatory, stands full of people. What is solid: dorp::Muren and Ramps.
void FIslandBuilder::DorpTop()
{
    auto& G=Pawn->Game;
    const double X=SummitX,Y=SummitY,Z=SummitTop; const Ramp& Leap=Ramps[SummitRamp];
    dorp::Bergbanen(G.chutes);
    DorpStuk(TEXT("GrondTop"),{X,Y,Z},0.,0.f); DorpStuk(TEXT("Schans"),{X,Y,Z},0.,0.f); DorpStuk(TEXT("Aanloop"),{X,Y,Z},0.,0.f); DorpStuk(TEXT("AanloopGlas"),{X,Y,Z},0.,400.f);       // the houses come with those of the winter village
    G.AddPickup(Item::Pad,X-4.,Y,Z,0.); G.AddPickup(Item::Ring,Leap.start+Leap.run+46.,Y,Z+Leap.rise+16.,0.);
    G.AddPickup(Item::Star,X-12.,Y+27.,Z+1.4); G.AddPickup(Item::Star,X-34.,Y-30.,Z+15.5);
    // Light for the evening: over the run-in, under the arch, along the jump, round the cafe.
    for(double S:{-1.,1.}) { StreetLight(X-10.,Y+S*10.4+(S>0.?1.8:0.),S>0.?-90.:90.,0,Z); StreetLight(X+13.,Y+S*12.6,S>0.?-90.:90.,0,Z); }
    for(double U:{-52.,-34.,-18.}) Lantern({X+U,Y+10.,Z+(-12.-U)*14./44.+4.6},FLinearColor(.72f,.88f,1.f),620.,.22);
    Lantern({X-77.,Y+8.5,Z+33.4},FLinearColor(1.f,.78f,.5f),900.,.3); Lantern({X-63.,Y+16.,Z+18.},FLinearColor(1.f,.86f,.64f),700.,.25);
    for(double S:{-1.,1.}) Lantern({X+68.,Y+S*9.6,Z+27.2},FLinearColor(1.f,.12f,.06f),0.,.6);
    // The edge on the north side, where one sees the sea: a fence of poles with ropes, and wood round a fire in front of the chalet.
    for(int i=0;i<10;i++) {
        const double Px=X-26.+i*6.4,Py=Y-43.5-1.2*FMath::Sin(i*.7),H=Terrain(Px,Py);
        const bool bOpen=island::tocht::NaarBal(Px,Py); if(!bOpen) { Put(Cylinder,0x6b4a2c,{Px,Py,H+.6},{.16,.16,1.5}); Wall(Px,Py,.3,.3,H+1.2); }      // open where he walks to the snowball (tocht)
        if(i) { const double Qx=X-26.+(i-1)*6.4,Qy=Y-43.5-1.2*FMath::Sin((i-1)*.7),K=Terrain(Qx,Qy); if(!bOpen && !island::tocht::NaarBal(Qx,Qy)) for(double U:{.55,1.12}) DorpTouw({Px,Py,H+U},{Qx,Qy,K+U},.09,0x8a6a44); }
    }
    for(int k=0;k<4;k++) { const double A=k*PI*.5+.5; Put(Cylinder,0x6b4a2c,{X-19.+FMath::Cos(A)*2.7,Y+28.+FMath::Sin(A)*2.7,Z+.27},{.46,.46,2.0},FRotator(90.,FMath::RadiansToDegrees(A)+90.,0.)); Pawn->AddFolk(EFigure::Seated,k+3,X-19.+FMath::Cos(A)*2.7,Y+28.+FMath::Sin(A)*2.7,Z+.05,FMath::RadiansToDegrees(A)+180.,0.,true); }
    Pawn->Galas.Add({FVector(X-19.,Y+28.,Z+1.4),FLinearColor(1.f,.5f,.2f),800.f,14.f,0}); Mark(X-19.,Y+28.,3.4,3.4,0.,3);
    // The people on the stands (some with a little flag: IslandDorpShow.cpp), and a few round the houses, on the platform and up in the cafe.
    int n=0; for(const dorp::Kijker& K:dorp::Kijkers()) { Pawn->AddFolk(n%4==1?EFigure::Kids:n%7==3?EFigure::Travel:EFigure::Town,n*5+2,K.at.x,K.at.y,K.at.z+.02,K.yaw,0.,n%3!=0); ++n; }
    struct FOne { EFigure Who; int Nth; double X,Y,Up,Turn; };
    static const FOne Ones[]={{EFigure::Crew,4,-58.2,-5.9,14.03,30.},{EFigure::Kids,3,-57.6,10.6,14.03,20.},{EFigure::Town,8,-58.6,11.4,14.03,-10.},{EFigure::Town,3,-80.6,8.5,31.02,0.},{EFigure::Town,12,-76.6,8.0,31.02,175.},{EFigure::Kids,6,-76.4,9.2,31.02,190.},
        {EFigure::Town,16,-77.,1.1,31.02,-90.},{EFigure::Kids,1,-78.2,1.3,31.02,-100.},{EFigure::Travel,2,-83.2,13.4,31.02,140.},{EFigure::Town,21,-34.8,-15.6,.05,80.},{EFigure::Kids,9,-33.,-15.2,.05,-90.},{EFigure::Town,5,35.8,-29.4,.05,-60.},{EFigure::Kids,2,-8.,-41.9,.05,-90.},{EFigure::Town,7,-5.6,-42.,.05,-85.}};
    for(const FOne& O:Ones) Pawn->AddFolk(O.Who,O.Nth,X+O.X,Y+O.Y,Z+O.Up,O.Turn,0.,true);
    Pawn->AddFolk(EFigure::Dog,0,X+4.,Y+30.,Z+.05,70.,8.);
}

// ---- The racing village behind the pits, and its small brother at the kart track. Houses, wheels and slides are those of dorp::Huizen(); here is what stands round them.
// The beach (Tools/dorp/kust.py): a boardwalk along the sand with houses and a hotel behind it, a pier into the bay with a pavilion, a tower with two slides and a
// jump on its head, the great bucket, the bar with the steel drums. (0, 0) is BeachX, BeachY.
void FIslandBuilder::DorpStrand()
{
    auto& G=Pawn->Game; FRandomStream Luck(8841);
    const double X=BeachX,Y=BeachY,Z=Ground;
    dorp::Zeebanen(G.chutes);
    DorpStuk(TEXT("Boulevard"),{X,Y,Z},0.,0.f); DorpStuk(TEXT("Pier"),{X,Y,Z},0.,0.f);
    DorpHuizen(dorp::Zee);
    // A place beside the boardwalk: `s` along it, `Out` metres to the land, or to the sea when below zero. `Sea`: the way to the water, radians.
    struct FBeside { FVector2D At; double Sea; };
    const auto Beside=[&](double S,double Out) { dorp::V2 D; const dorp::V2 P=dorp::Promenade(S,&D); return FBeside{FVector2D(X+P.x+D.y*Out,Y+P.y-D.x*Out),FMath::Atan2(D.x,-D.y)}; };
    const auto Deg=[](double A) { return FMath::RadiansToDegrees(A); };
    const auto Turned=[&](const FVector2D& At,double HalfX,double HalfY,double Turn,double Top) { Block B{At.X,At.Y,HalfX,HalfY,Top}; B.turn=Turn; G.walls.push_back(B); };
    const auto Square=FVector2D(X+65.,Y+47.);
    const auto OnPier=[&](const FVector2D& P,double Room) { return P.X<X+dorp::PierVan+6. && P.X>X+dorp::KopWest-4. && FMath::Abs(P.Y-Y-dorp::PierY)<4.+Room; };

    // ---- Behind the boardwalk: beach houses in a row, the hotel with its terraces round a garden, more houses past the square.
    struct FHome { const char* Name; double S,Out,Half; };
    // The side walls get their windows, ivy and paintings from the kit of the cities (IslandFlank.inl), in the style of the old town.
    const auto Sides=[&](const char* House,const FVector2D& Front,double Yaw,double Floor_) { const bool bWas=bWestern; bWestern=true; FlankOf(UTF8_TO_TCHAR(House+6),Front,Yaw,Floor_); bWestern=bWas; };
    static const FHome Homes[]={{"gevel/Strand1",24.,7.6,8.6},{"gevel/Huis8",41.,8.6,5.1},{"gevel/Huis8",54.,8.6,5.1},{"gevel/Huis8",292.,8.6,5.1},{"gevel/Strand1",308.,7.6,8.6},{"gevel/Huis8",325.,8.6,5.1}};
    int Hue=0;
    for(const FHome& H:Homes) { const FBeside P=Beside(H.S,H.Out); Gevel(H.Name,P.At,P.Sea,Z,Hue++); Sides(H.Name,P.At,P.Sea,Z); Mark(P.At.X-FMath::Cos(P.Sea)*5.,P.At.Y-FMath::Sin(P.Sea)*5.,H.Half+1.5,7.,Deg(P.Sea)-90.,3); }
    const FVector2D Hotel(X+21.8,Y-33.); const double Seaward=FMath::DegreesToRadians(127.);
    Gevel("gevel/Terrasblok",Hotel,Seaward,Z); Mark(Hotel.X-FMath::Cos(Seaward)*11.,Hotel.Y-FMath::Sin(Seaward)*11.,18.5,12.5,37.,3);
    Fountain({X+11.6,Y-19.4,Z+.02},127.);
    // The lawn past the square: everything that bounces.
    Trampoline({X+94.,Y+50.},Z,180.); Trampoline({X+100.,Y+54.},Z,180.); Swings({X+90.,Y+38.},Z,217.); SpringDuck({X+101.,Y+42.},Z,200.); SpringDuck({X+103.,Y+45.},Z,170.);
    Mark(X+96.,Y+46.,12.,12.,0.,3);

    // ---- Along the boardwalk: lamps with strings of little flags, palms, benches that look out over the sea.
    const double Long=dorp::PromenadeLang(); TArray<FVector> Tops;
    const auto Open=[&](double S) { const FBeside P=Beside(S,0.); return FVector2D::Distance(P.At,Square)>17. && FMath::Abs(P.At.Y-Y-dorp::PierY)>7.; };
    for(double S=6.;S<Long-3.;S+=17.) {
        if(!Open(S)) { Tops.Add(FVector::ZeroVector); continue; }
        const FBeside P=Beside(S,4.55); StreetLight(P.At.X,P.At.Y,Deg(P.Sea),3,Z); Wall(P.At.X,P.At.Y,.24,.24,Z+4.); Tops.Add({P.At.X,P.At.Y,Z+3.9});
    }
    for(int i=0;i+1<Tops.Num();i++) if(!Tops[i].IsZero() && !Tops[i+1].IsZero()) Garland(Tops[i],Tops[i+1],1.1,i%2==0);
    bPlanting=true;
    for(double S=12.;S<Long-3.;S+=8.5) {
        const FBeside P=Beside(S,5.9+Luck.FRandRange(0.f,.5f)); bool bRoom=FVector2D::Distance(P.At,Square)>17. && FMath::Abs(P.At.Y-Y-dorp::PierY)>7. && FVector2D::Distance(P.At,{X-20.4,Y-35.7})>9.5;
        for(const FHome& H:Homes) if(FMath::Abs(S-H.S)<H.Half*.62) bRoom=false;                  // not before a front door
        if(bRoom) Palm(P.At.X,P.At.Y,Luck.FRandRange(1.1f,1.7f));
    }
    // A hedge of palms between the hotel and the road, and a few on the lawn.
    for(int i=0;i<26;i++) {
        const double A=Luck.FRandRange(0.f,6.28f); const FVector2D P=i<14?FVector2D(X+21.8+13.*FMath::Sin(A)*1.7,Y-33.+18.*FMath::Cos(A)):FVector2D(X+Luck.FRandRange(82.f,112.f),Y+Luck.FRandRange(20.f,92.f));
        const double Land=dorp::Landzij(P.X-X,P.Y-Y); if(Land<8. || Land>42. || !Free(P.X,P.Y,2.4)) continue;
        Palm(P.X,P.Y,Luck.FRandRange(1.,1.8));
    }
    bPlanting=false;
    for(double S=15.;S<Long-6.;S+=21.) if(Open(S)) { const FBeside P=Beside(S,3.3); Centre(TEXT("prop/prop_life_bench_a"),P.At.X,P.At.Y,Z+dorp::Plank,Deg(P.Sea)+90.,1.); Turned(P.At,.9,.35,P.Sea-PI*.5,Z+.9); }
    for(int i=0;i<4;i++) { const double A=i*PI*.5+.45; const FVector2D P=Square+FVector2D(FMath::Cos(A),FMath::Sin(A))*11.4; Stad(TEXT("Bloemkuip"),P.X,P.Y,Z+.07,Deg(A)); Wall(P.X,P.Y,1.3,1.3,Z+.95); }
    Welcome(TEXT("STRAND"),X+78.,Y+24.,Z,0.,0x1fb5c9,1.4);

    // ---- On the sand.
    int Nth=0;
    for(const double S:{96.,104.,112.,136.,144.,152.}) {
        const FBeside P=Beside(S,-9.6); const double H=Terrain(P.At.X,P.At.Y)+.10; Turned(P.At,1.8,1.8,P.Sea,H+3.);
        Stad(*FString::Printf(TEXT("Strandhuis%d"),Nth%8),P.At.X,P.At.Y,H,Deg(P.Sea)); if(Nth%3==1) Lantern({P.At.X+FMath::Cos(P.Sea)*2.3,P.At.Y+FMath::Sin(P.Sea)*2.3,H+2.7},FLinearColor(1.f,.80f,.55f),240.,.3);
        Mark(P.At.X,P.At.Y,2.6,2.6,Deg(P.Sea),3); Nth++;
    }
    const auto Sand=[&](const FVector2D& P,double Low,double High) { const double H=Terrain(P.X,P.Y); return H>Low && H<High && dorp::Landzij(P.X-X,P.Y-Y)<-7. && !OnPier(P,3.) && FVector2D::Distance(P,{X+79.,Y+92.})>10.; };
    const FBeside Guard=Beside(168.,-26.),Net=Beside(62.,-30.),Ice=Beside(122.,-10.5);
    { const double H=Terrain(Guard.At.X,Guard.At.Y); Stad(TEXT("Reddertoren"),Guard.At.X,Guard.At.Y,H,Deg(Guard.Sea)); Turned(Guard.At,1.7,1.7,Guard.Sea,H+4.2); }
    { const double H=Terrain(Ice.At.X,Ice.At.Y); Stad(TEXT("IJskiosk"),Ice.At.X,Ice.At.Y,H+.02,Deg(Ice.Sea)+180.); Turned(Ice.At,2.1,2.1,Ice.Sea,H+3.2); Lantern({Ice.At.X-FMath::Cos(Ice.Sea)*3.4,Ice.At.Y-FMath::Sin(Ice.Sea)*3.4,H+2.6},FLinearColor(1.f,.80f,.55f),520.,.4); }
    Stad(TEXT("Strandnet"),Net.At.X,Net.At.Y,Terrain(Net.At.X,Net.At.Y),Deg(Net.Sea));
    const auto Busy=[&](const FVector2D& P,double R) { return FVector2D::Distance(P,Guard.At)<R+2.5 || FVector2D::Distance(P,Net.At)<R+7. || FVector2D::Distance(P,Ice.At)<R+3.; };
    for(int i=0,n=0;i<240 && n<44;i++) {
        const FBeside P=Beside(Luck.FRandRange(4.f,float(Long)-4.f),-Luck.FRandRange(9.f,48.f)); if(!Sand(P.At,1.1,2.9) || Busy(P.At,1.6)) continue;
        bool bHut=false; for(const double S:{96.,104.,112.,136.,144.,152.}) if(FVector2D::Distance(P.At,Beside(S,-9.6).At)<4.6) bHut=true;
        if(!bHut) { BeachShade(n,P.At.X,P.At.Y,Terrain(P.At.X,P.At.Y)); n++; }
    }
    // Sandcastles as big as he is. They may be driven through.
    const double Castles[][2]={{30.,-20.},{74.,-22.},{90.,-34.},{128.,-30.},{150.,-38.},{188.,-30.},{212.,-24.},{236.,-30.}};
    for(int i=0;i<UE_ARRAY_COUNT(Castles);i++) {
        const FVector2D P=Beside(Castles[i][0],Castles[i][1]).At; const double H=Terrain(P.X,P.Y),W=1.5+.25*(i%3); if(!Sand(P,1.,2.9) || Busy(P,1.)) continue;
        Wall(P.X,P.Y,W*2.3,W*2.3,H+W); Weak(Brittle::Hay,[&]{ Stad(*FString::Printf(TEXT("Zandkasteel%d"),i%4),P.X,P.Y,H,180.+i*13.-39.,-1,-1,1.,W); },LastWall());
    }
    for(int i=0;i<9;i++) { const FVector2D P=Beside(44.+(i%3)*8.,-18.-(i/3)*6.).At; G.AddProp(Toy::Ball,P.X,P.Y,i*.7,1.3+.4*(i%3)); }

    // ---- People: along the boardwalk, on the pier, at the bar, before the bucket.
    for(int i=0;i<9;i++) { const double S=8.+i*(Long-44.)/9.; const FVector2D A=Beside(S,i%2?1.4:-1.6).At,B=Beside(S+26.,i%2?1.4:-1.6).At; Stroll(A,B,Z+dorp::Plank,i%3==2?EFigure::Kids:EFigure::Town,i*3+1,true); }
    for(int i=0;i<3;i++) Stroll({X+90.-i*8.,Y+dorp::PierY-2.2+i*2.2},{X+2.+i*6.,Y+dorp::PierY-2.2+i*2.2},Z+dorp::Plank,i==1?EFigure::Kids:EFigure::Town,i*5+2,true);
    for(const dorp::Huis& H:dorp::Huizen()) {
        if(H.gebied!=dorp::Zee) continue;
        const auto Stands=[&](EFigure Who,int Nr,double U,double V,double Up,double Turn,bool Act=true) { const dorp::V At=dorp::Buiten(H,U,V,Up); Pawn->AddFolk(Who,Nr,At.x,At.y,At.z+.02,FMath::RadiansToDegrees(H.yaw)+Turn,0.,Act); };
        const FString Is(ANSI_TO_TCHAR(H.naam));
        if(Is==TEXT("Kiepemmer")) for(int i=0;i<6;i++) { const double A=-.5+i*.72; Stands(i%3==2?EFigure::Town:EFigure::Kids,i*3+2,6.*FMath::Cos(A),-7.+6.*FMath::Sin(A),.05,Deg(A)*-1.+180.+90.); }
        else if(Is==TEXT("Zeeprieel")) { Stands(EFigure::Town,6,0.,-7.05,.18,0.); Stands(EFigure::Kids,3,-.9,-3.6,.18,190.); Stands(EFigure::Town,9,.8,-3.4,.18,172.); }
        else if(Is==TEXT("Duiktoren")) { Stands(EFigure::Kids,5,-2.1,-9.9,6.62,185.); Stands(EFigure::Town,4,2.5,1.4,0.,170.); }
        else if(Is==TEXT("Strandbar")) { Stands(EFigure::Town,11,0.,-8.6,.12,0.,false); for(int i=0;i<4;i++) Stands(i==3?EFigure::Kids:EFigure::Town,i*4+3,-3.2+i*1.9,1.6+(i%2)*.8,.06,184.+i*9.); }
    }

    // ---- What he finds: on top of the slides, behind the jump, out in the bay.
    G.AddPickup(Item::Star,X-60.,Y+115.,Z+8.4); G.AddPickup(Item::Star,X-26.9,Y+128.3,Z+8.3); G.AddPickup(Item::Star,X-110.,Y+40.,1.6); G.AddPickup(Item::Ring,X-90.,Y+84.,2.4,PI*.5);     // three and one, in this order, as there were: the save counts them
}

void FIslandBuilder::DorpRace()
{
    const double X=TrackStartX,Y=TrackStartY,Z=Ground;
    dorp::Glijbanen(Pawn->Game.chutes);                          // those of the kart track as well: once
    DorpStuk(TEXT("GrondRace"),{X,Y,Z},0.,0.f);
    DorpHuizen(dorp::Race);
    // Tall lamps along the back of the pits, with strings of little flags across the street.
    for(int i=0;i<9;i++) StreetLight(X+51.2,Y+88.-i*23.,0.,0,Z);
    for(int i=0;i<6;i++) {
        const double At=Y+20.-i*21.; const FVector A(X+51.3,At,Z+6.2),B(X+66.6,At-4.,Z+5.4);
        Put(Cylinder,0xe8eaec,{B.X,B.Y,Z+2.7},{.12,.12,5.4}); Wall(B.X,B.Y,.25,.25,Z+5.4); Garland(A,B,.7,true);
    }
    // Benches and tubs with flowers round the cup.
    for(int k=0;k<6;k++) {
        const double A=k*PI/3.+.26,R=9.6,Bx=X+58.+FMath::Cos(A)*R,By=Y+52.+FMath::Sin(A)*R*.92;
if(k%2) Centre(TEXT("prop/prop_life_bench_a"),Bx,By,Z+.07,FMath::RadiansToDegrees(A)+90.,1.); else Stad(TEXT("Bloemkuip"),Bx,By,Z+.07,FMath::RadiansToDegrees(A));
        Wall(Bx,By,1.3,1.3,Z+.95);
    }
    // Two racing cars on show, on the way in.
    Motor(1,X+47.,Y+82.,Z+.03,200.,1); Motor(3,X+47.,Y+72.,Z+.03,160.,4);
    DorpRaceVolk(dorp::Race);
}

void FIslandBuilder::DorpKart()
{
    const double X=CircuitX,Y=CircuitY,Z=Ground;
    DorpStuk(TEXT("GrondKart"),{X,Y,Z},0.,0.f);
    DorpHuizen(dorp::Kart);
    for(int i=0;i<6;i++) StreetLight(X-58.+i*24.,Y+74.6,-90.,0,Z);
    for(int i=0;i<5;i++) {
        const double At=X-37.+i*18.8; const FVector A(At,Y+75.,Z+6.),B(At+4.,Y+60.8,Z+5.4);
        Put(Cylinder,0xe8eaec,{A.X,A.Y,Z+3.},{.12,.12,6.}); Wall(A.X,A.Y,.25,.25,Z+6.); Put(Cylinder,0xe8eaec,{B.X,B.Y,Z+2.7},{.12,.12,5.4}); Wall(B.X,B.Y,.25,.25,Z+5.4); Garland(A,B,.7,true);
    }
    DorpRaceVolk(dorp::Kart);
}

// Who works there and who comes to look: behind the bars, on the terraces, at the cars, waiting for chips.
void FIslandBuilder::DorpRaceVolk(int Gebied)
{
    int n=Gebied*3;
    for(const dorp::Huis& H:dorp::Huizen()) {
        if(H.gebied!=Gebied) continue;
        const FString Is(ANSI_TO_TCHAR(H.naam)); ++n;
        const auto Stands=[&](EFigure Who,int Nth,double U,double V,double Up,double Turn,bool Act=true) { const dorp::V At=dorp::Buiten(H,U,V,Up); Pawn->AddFolk(Who,Nth,At.x,At.y,At.z+.02,FMath::RadiansToDegrees(H.yaw)+Turn,0.,Act); };
        if(Is.StartsWith(TEXT("Teamhuis"))) {
            Stands(EFigure::Crew,n,-3.,-6.2,.35,0.); Stands(EFigure::Town,n*2,-3.9,-4.,.35,175.); Stands(EFigure::Crew,n+2,1.2,-3.6,.35,70.); Stands(EFigure::Town,n*2+3,2.2,-3.3,.35,-110.);
            Stands(EFigure::Kids,n,2.6,.35,3.44,10.); Stands(EFigure::Town,n+5,3.7,.3,3.44,-8.); Stands(EFigure::Town,n+8,1.9,-2.7,3.44,150.);
        } else if(Is==TEXT("Wisselplaats")) { Stands(EFigure::Crew,n,-3.3,-1.2,.04,-40.); Stands(EFigure::Crew,n+1,3.4,-7.,.04,140.); }
        else if(Is==TEXT("Bandentent")) { Stands(EFigure::Crew,n+1,-.2,-1.5,.02,180.); Stands(EFigure::Crew,n+3,2.1,-3.6,.02,30.); }
        else if(Is==TEXT("Frietkraam")) { Stands(EFigure::Town,n+4,.6,-.85,.02,0.); Stands(EFigure::Kids,n+1,1.7,1.5,.05,175.); Stands(EFigure::Town,n+7,2.4,2.3,.05,190.); Stands(EFigure::Kids,n+3,2.9,3.2,.05,185.); }
        else if(Is==TEXT("Helmkiosk")) { Stands(EFigure::Town,n+9,0.,-2.3,.14,0.); Stands(EFigure::Kids,n+2,-1.4,1.6,.05,170.); }
        else if(Is==TEXT("Reuzenbokaal")) for(int i=0;i<4;i++) { const double A=i*1.7+.4; const dorp::V At=dorp::Buiten(H,FMath::Cos(A)*3.6,-3.+FMath::Sin(A)*3.6,.06); Pawn->AddFolk(i%2?EFigure::Kids:EFigure::Town,n+i,At.x,At.y,At.z+.02,FMath::RadiansToDegrees(FMath::Atan2(-(At.y-dorp::Buiten(H,0.,-3.,0.).y),-(At.x-dorp::Buiten(H,0.,-3.,0.).x))),0.,true); }
        else if(Is.StartsWith(TEXT("Renwagen")) && n%2) Stands(EFigure::Crew,n,-3.,1.2,.05,20.);
    }
}

// ---- Zonnedorp, on level ground by the lagoon, inside the oval of its little steam train: a round square with the clock tower in the middle, rows of plastered
// houses shoulder to shoulder round it, open to the south-east where the sunflowers stand; behind it a path past the gardens; the station in the north.
void FIslandBuilder::DorpZon(FRandomStream& Luck)
{
    auto& G=Pawn->Game; const double X=VillageX,Y=VillageY,Z=Ground,Top=Z+.055;
    const auto Deg=[](double A) { return FMath::RadiansToDegrees(A); };
    const auto Dir=[](double A) { return FVector2D(FMath::Cos(A),FMath::Sin(A)); };
    const auto Turned=[&](const FVector2D& At,double HalfX,double HalfY,double Turn,double High) { Block B{At.X,At.Y,HalfX,HalfY,High}; B.turn=Turn; G.walls.push_back(B); };
    const FVector2D Mid(X,Y);
    DorpStuk(TEXT("Grondzon"),{X,Y,Z},0.,0.f); DorpStuk(TEXT("Zonneplein"),{X,Y,Z},0.,0.f); DorpHuizen(dorp::Zon);
    Mark(X,Y,32.,32.,0.,3); Mark(X-12.,Y-94.,25.,9.,0.,3);

    // The side walls get their windows, ivy and paintings from the kit of the cities (IslandFlank.inl), in the style of the old town. The backs of the rows: Zonrug1 to 6 (plan.json).
    const auto Sides=[&](const char* House,const FVector2D& Front,double Yaw,double Floor_) { const bool bWas=bWestern; bWestern=true; FlankOf(UTF8_TO_TCHAR(House+6),Front,Yaw,Floor_); bWestern=bWas; };
    // ---- Six straight rows on the sides of an eight-cornered square, three houses each. Every row stands with its shoulder to a corner; at the streets it leaves room.
    struct FHouse { const char* Name; double Wide; }; static const FHouse Rows[6][3]={{{"gevel/Berg5",8.0},{"gevel/Berg2",6.4},{"gevel/Berg1",5.6}},{{"gevel/Berg3",7.2},{"gevel/Berg6",6.8},{"gevel/Berg4",5.2}},{{"gevel/Berg6",6.8},{"gevel/Berg5",8.0},{"gevel/Berg4",5.2}},
        {{"gevel/Berg2",6.4},{"gevel/Berg3",7.2},{"gevel/Berg1",5.6}},{{"gevel/Berg3",7.2},{"gevel/Berg5",8.0},{"gevel/Berg4",5.2}},{{"gevel/Berg6",6.8},{"gevel/Berg2",6.4},{"gevel/Berg1",5.6}}};
    constexpr double In=32.6; const double Corner=In*FMath::Tan(PI/8.); int Hue=2;
    for(int k=0;k<6;k++) {
        // The middle of side k lies at 112.5 + 45k degrees. The corner it leans on is the one between two streets.
        const double A=PI*(.625+.25*k); const FVector2D Out=Dir(A),Along(-Out.Y,Out.X); const double Lean=k%2?-1.:1.; double S=Corner-.35;
        for(const FHouse& H:Rows[k]) { const FVector2D At=Mid+Out*In+Along*Lean*(S-H.Wide*.5); Gevel(H.Name,At,A+PI,Z+.05,Hue++); Sides(H.Name,At,A+PI,Z+.05); Mark(At.X+Out.X*4.2,At.Y+Out.Y*4.2,H.Wide*.5+.6,5.4,Deg(A)+90.,3); S-=H.Wide; }
        // What stands before the doors: a terrace under parasols, tubs with flowers, a bench.
        const FVector2D Front=Mid+Out*(In-5.4); Loose(*FString::Printf(TEXT("Terras%d"),1+k%3),Brittle::Parasol,Front.X,Front.Y,Top-.02,Deg(A)+180.);
        for(double E:{-1.,1.}) { const FVector2D P=Mid+Out*(In-3.4)+Along*(E*6.6); Loose(TEXT("Bloemkuip"),Brittle::Bollard,P.X,P.Y,Top-.02,Deg(A),.7,1.); Pawn->AddFolk((k+int(E))%3?EFigure::Town:EFigure::Kids,k*3+int(E)+4,Front.X+Along.X*E*2.6,Front.Y+Along.Y*E*2.6,Top,Deg(A)+90.-E*60.,0.,true); }
    }
    // Lamps round the square with strings of lights to the tower, a tree between every two on the outside.
    TArray<FVector> Lamps; for(int k=0;k<16;k++) { const double A=PI*(.0625+.125*k); if(FMath::Abs(FMath::Sin(2.*A))<.35 && k%2==0) { Lamps.Add(FVector::ZeroVector); continue; } const FVector2D P=Mid+Dir(A)*25.4; Lamps.Add({P.X,P.Y,Top+3.9}); if(k%2) { StreetLight(P.X,P.Y,Deg(A)+180.,3,Top-.02); Wall(P.X,P.Y,.24,.24,Z+4.); } }
    for(int k=1;k<16;k+=2) if(!Lamps[k].IsZero()) { const double A=PI*(.0625+.125*k); Garland(Lamps[k],{X+6.3*FMath::Cos(A),Y+6.3*FMath::Sin(A),Z+11.7},1.6,k%4==1); }
    for(int i=0;i<4;i++) { const double A=PI*(.25+.5*i); Pawn->Galas.Add({FVector(X+16.*FMath::Cos(A),Y+16.*FMath::Sin(A),Z+7.),FLinearColor(1.f,.74f,.44f),420.f,30.f,0}); }
    // The market on the north side, an ice cart, bicycles; the jets one can run through on the west.
    for(int i=0;i<4;i++) { const double A=PI*(1.60+.10*i)+(i>1?.10:-.06); const FVector2D P=Mid+Dir(A)*18.2; Loose(*FString::Printf(TEXT("Kraam%d"),i%4+1),Brittle::Stall,P.X,P.Y,Top,Deg(A)+180.,1.,2.4); const FVector2D Q=Mid+Dir(A)*19.7,V=Mid+Dir(A)*15.4; Pawn->AddFolk(EFigure::Town,i*5+1,Q.X,Q.Y,Top,Deg(A)+180.); Pawn->AddFolk(i%2?EFigure::Town:EFigure::Kids,i*3+2,V.X,V.Y,Top,Deg(A),0.,true); }
    for(int i=0;i<8;i++) G.AddProp(i%3?Toy::Box:Toy::Barrel,X+16.5+(i%4)*1.3,Y-20.6-(i/4)*1.3,(i%2)*.4,1.);
    Fountain({X-15.5,Y+13.5,Top},45.); PavementPiano({X-3.,Y+20.},Top,0.);
    Motor(3,X-21.,Y-10.5,Top,60.,0); Motor(3,X-20.2,Y-12.,Top,60.,1);

    // ---- Behind the rows a path runs round, with gardens along it. One has a tree house with a slide, one is a green hill he can walk over, out of one looks a giraffe.
    struct FHome { const char* Name; double At,Far,Half; }; static const FHome Homes[]={{"gevel/Huis4",290.,61.,5.},{"gevel/Huis5",316.,63.,6.},{"gevel/Huis7",340.,68.,7.},{"gevel/Huis1",197.,68.,6.},{"gevel/Huis9",222.,64.,5.},{"gevel/Huis6",247.,61.,5.},{"gevel/Huis2",108.,61.,6.},{"gevel/Huis11",131.,64.,7.}};
    int Nth=0; bPlanting=true;
    for(const FHome& H:Homes) {
        const double A=FMath::DegreesToRadians(H.At); const FVector2D Out=Dir(A),Along(-Out.Y,Out.X),Front=Mid+Out*H.Far; Gevel(H.Name,Front,A+PI,Z+.06,Hue++); Sides(H.Name,Front,A+PI,Z+.06); Mark(Front.X+Out.X*5.,Front.Y+Out.Y*5.,H.Half+2.,8.,Deg(A)+90.,3);
        Garden(Front.X,Front.Y,Z,Deg(A)+180.,H.Far-55.2,Luck); const FVector2D Back=Front+Out*13.;
        if(Nth%3==0) Pawn->AddFolk(EFigure::Washing,0,Back.X,Back.Y,Z,Deg(A)+192.); else if(Nth%3==1) Pawn->AddFolk(EFigure::Farmer,Nth,Back.X,Back.Y,Z,Deg(A)+50.,0.,true); else for(int i=0;i<3;i++) Pawn->AddFolk(EFigure::Hen,i,Back.X+i*1.3,Back.Y+(i%2)*1.6,Z,i*80.,2.5,true);
        for(double S:{-1.,1.}) if(const FVector2D P=Front+Out*3.+Along*S*(H.Half+4.4);FVector2D::Distance(P,Mid)>56. && !GroundUsed(P.X,P.Y)) Tree(P.X,P.Y,Luck.FRandRange(4.8,7.5),true);
        if(Nth%2) { const FVector2D P=Mid+Out*48.8+Along*4.; Loose(TEXT("Bank"),Brittle::Bench,P.X,P.Y,Z,Deg(A),.4,.6); if(Nth%4==1) Pawn->AddFolk(EFigure::Seated,Nth,P.X,P.Y,Z,Deg(A),0.,true); }
        Nth++;
    }
    // The meadow in the east: everything that bounces and swings.
    Swings({X+84.,Y-20.},Z+.03,90.); Trampoline({X+74.,Y-19.},Z+.03,0.); Trampoline({X+74.,Y-12.},Z+.03,0.); SpringDuck({X+81.,Y-10.},Z+.03,200.); SpringDuck({X+84.,Y-11.5},Z+.03,170.); Mark(X+78.,Y-15.,11.,9.,0.,3);
    for(int i=0;i<4;i++) Pawn->AddFolk(EFigure::Kids,i*3+1,X+71.+i*4.6,Y-24.5+(i%2)*1.2,Z,70.+i*30.,0.,true);

    // ---- The sunflowers: what stands still there is only grass and a bench by the giant. Who walks in it is looked at (IslandDorpShow.cpp).
    Mark(X+56.,Y+50.,30.,30.,0.,3); Wall(X+dorp::ReusX,Y+dorp::ReusY,.25,.25,Z+5.4);
    for(int i=0;i<3;i++) { const double A=.5+i*2.094; Loose(TEXT("Bank"),Brittle::Bench,X+dorp::ReusX+3.2*FMath::Cos(A),Y+dorp::ReusY+3.2*FMath::Sin(A),Z+.04,Deg(A)+180.,.4,.6); }
    for(int i=0;i<150;i++) {
        const double A=Luck.FRandRange(.30f,1.52f),R=Luck.FRandRange(33.5f,40.f); const FVector2D P=Mid+Dir(A)*R; if(FVector2D::Distance(P,Mid+Dir(.925)*R)<2.6) continue;
        Stock(i%2?TEXT("nature/flowers_patch_a"):TEXT("nature/flowers_patch_b")).Group->AddInstance(FTransform(FRotator(0.,i*61.,0.),FVector(P.X,P.Y,Terrain(P.X,P.Y))*100.,FVector(Luck.FRandRange(.8,1.4))));
    }
    // Trees and lamps between the houses and the railway: a double row of poplars and fruit trees, open where one wants to look through.
    for(int i=0;i<52;i++) {
        const double A=i*2.*PI/52.,Far=i%2?.875:.80,Tx=X+FMath::Cos(A)*RailX*Far,Ty=Y+FMath::Sin(A)*RailY*Far;
        if((Tx<X-60. && FMath::Abs(Ty-Y-26.)<18.) || (FMath::Abs(Tx-X+12.)<34. && Ty<Y-68.) || (Tx>X+60. && FMath::Abs(Ty-Y-7.)<9.) || GroundUsed(Tx,Ty)) continue;
        Tree(Tx,Ty,Luck.FRandRange(6.5,11.));
    }
    for(int i=0;i<7;i++) StreetLight(X-143.+i*17.,Y+36.+(i%2?0.:.4),-90.,2,Z);
    for(int i=0;i<4;i++) for(double E:{-1.,1.}) if((i+(E>0.))%2) StreetLight(X+E*3.6,Y-38.-i*13.,E>0.?180.:0.,3,Z);
    for(int i=0;i<4;i++) StreetLight(X+46.+i*18.,Y+1.5+i*1.1,90.,3,Z);

    // ---- People: they cross the square and walk to the train.
    for(int i=0;i<8;i++) { const double A=PI*(.125+.25*i),B=A+PI*(.32+.06*(i%3)); const FVector2D P=Mid+Dir(A)*23.,Q=Mid+Dir(B)*22.; if(FMath::Abs((P.X-X)*(Q.Y-P.Y)-(P.Y-Y)*(Q.X-P.X))/FMath::Max(1.,FVector2D::Distance(P,Q))<8.) continue; Stroll(P,Q,Top,i%3==2?EFigure::Kids:EFigure::Town,i*3+1,true); }
    for(int i=0;i<3;i++) Stroll({X-1.6+i*1.6,Y-34.-i*5.},{X-1.6+i*1.6,Y-78.},Z+.04,i==1?EFigure::Kids:EFigure::Travel,i*5+2,true);
    for(int i=0;i<4;i++) { const double A=PI*(.28+.22*i); const FVector2D P=Mid+Dir(A)*9.6; Pawn->AddFolk(i%2?EFigure::Kids:EFigure::Town,i*7+3,P.X,P.Y,Top,Deg(A)+180.,0.,true); }
    Pawn->AddFolk(EFigure::Dog,0,X-12.,Y+4.,Top,15.,14.);
    for(const dorp::Huis& H:dorp::Huizen()) if(!std::strcmp(H.naam,"Zonnestation")) {
        const auto Stands=[&](EFigure Who,int Nr,double U,double V,double Turn,bool Act=false) { const dorp::V At=dorp::Buiten(H,U,V,.80); Pawn->Folk[Pawn->AddFolk(Who,Nr,At.x,At.y,At.z,Deg(H.yaw)+Turn,0.,Act)].bDeck=true; };
        Stands(EFigure::Guard,8,4.2,3.6,10.); Stands(EFigure::Station,0,-3.4,1.2,-10.,true); for(int i=0;i<6;i++) Stands(i%3?EFigure::Travel:EFigure::Kids,i*2+1,-19.+i*6.6,2.5+(i%2)*.5,(i%3-1)*24.);
        for(double U:{-13.2,13.2}) { const dorp::V At=dorp::Buiten(H,U,1.05,.80); Pawn->Folk[Pawn->AddFolk(EFigure::Seated,int(U)+20,At.x,At.y,At.z,Deg(H.yaw),0.,true)].bDeck=true; }
    }
    Welcome(TEXT("ZONNEDORP"),X-144.,Y+44.,Z,180.,0x2f6b2c,1.6);
    G.AddPickup(Item::Ring,X-150.,Y+32.,Z+1.7,0.);
    bPlanting=false;
}

// ---- Treasure island: the skull that laughs, the way to its mouth between torches, the rope from its crown to the pirate ship, the camp of the crew.
void FIslandBuilder::DorpSchat()
{
    auto& G=Pawn->Game; const double X=TreasureX,Y=TreasureY,Z=Ground;
    dorp::Schatbanen(G.chutes); DorpHuizen(dorp::Buit);
    // Torches in pairs, from the jetty up to the teeth.
    if(auto* Row=DorpRij(TEXT("Fakkelpaal"),300.f)) for(int i=0;i<10;i++) { const dorp::V& F=dorp::Fakkels()[size_t(i)]; Row->AddInstance(FTransform(FRotator(0.,i*67.,0.),FVector(F.x,F.y,Z)*100.)); Wall(F.x,F.y,.12,.12,Z+2.2); Lantern({F.x,F.y,Z+2.9},FLinearColor(1.f,.60f,.26f),420.,.25); }
    // The rope over the heads of whoever stands on the beach; at its end a post and something soft that throws him up once more.
    const auto Rope=[&](double U) { const dorp::V P=dorp::Kabel(U); return FVector(P.x,P.y,P.z+2.1); };
    DorpTouw({X+4.1,Y+dorp::SchedelY+11.7,Z+27.96},Rope(0.),.05,0xb08a52); for(int i=0;i<20;i++) DorpTouw(Rope(i/20.),Rope((i+1)/20.),.05,0xb08a52);
    const FVector2D Way=FVector2D(dorp::KabelX-3.7,dorp::KabelY-dorp::SchedelY-11.7).GetSafeNormal(),Side(-Way.Y,Way.X),End(X+dorp::KabelX,Y+dorp::KabelY),Post=End+Way*6.; const FVector Top(Post.X,Post.Y,Z+5.2);
    DorpTouw(Rope(1.),Top,.05,0xb08a52); for(double S:{-1.,1.}) { const FVector2D Foot=Post+Side*S*1.7; DorpTouw({Foot.X,Foot.Y,Z-.3},Top+FVector(0.,0.,.25),.26,0x8a5e38); Wall(Foot.X,Foot.Y,.2,.2,Z+2.); } DorpTouw(Top,{Post.X+Way.X*4.,Post.Y+Way.Y*4.,Z},.05,0xb08a52);
    Trampoline(End+Way*2.6,Z,FMath::RadiansToDegrees(FMath::Atan2(Way.Y,Way.X)));
    // The camp: a fire, logs to sit on, tents, the crew and children who want to be one.
    const FVector2D Fire(X+dorp::KampX,Y+dorp::KampY); Wall(Fire.X,Fire.Y,.55,.55,Z+.5);
    for(int i=0;i<3;i++) { const double A=.5+i*1.55; const FVector2D P=Fire+FVector2D(FMath::Cos(A),FMath::Sin(A))*2.7,T(-FMath::Sin(A),FMath::Cos(A)); DorpTouw({P.X-T.X*1.1,P.Y-T.Y*1.1,Z+.24},{P.X+T.X*1.1,P.Y+T.Y*1.1,Z+.24},.46,0x7a5636); Block B{P.X,P.Y,1.1,.22,Z+.46}; B.turn=FMath::Atan2(T.Y,T.X); B.deck=true; G.walls.push_back(B); }
    if(auto* Tent=DorpRij(TEXT("Tent"),500.f)) for(int i=0;i<2;i++) { const FVector2D P=Fire+FVector2D(-6.5+i*1.2,-3.6+i*6.4); Tent->AddInstance(FTransform(FRotator(0.,-90.+(i?18.:-14.),0.),FVector(P.X,P.Y,Z)*100.)); Wall(P.X,P.Y,1.3,1.3,Z+1.7); }
    Pawn->AddFolk(EFigure::Crew,1,Fire.X+2.1,Fire.Y-1.6,Z,140.,0.,true); Pawn->AddFolk(EFigure::Kids,4,Fire.X-1.9,Fire.Y-1.4,Z,40.,0.,true); Pawn->AddFolk(EFigure::Kids,9,Fire.X+1.2,Fire.Y+2.5,Z,-110.,0.,true);
    Pawn->AddFolk(EFigure::Crew,2,X+7.4,Y+dorp::SchedelY-4.2,Z,-90.,0.,true); Pawn->AddFolk(EFigure::Crew,3,End.X+Side.X*4.6,End.Y+Side.Y*4.6,Z,200.,0.,true);
    G.AddPickup(Item::Ring,X,Y+dorp::SchedelY+15.6,Z+8.5,0.);                                  // on the way down into the gold
    Mark(Fire.X,Fire.Y,9.,8.,0.,3); Mark(X,Y-104.,5.4,38.,0.,3); Mark(End.X,End.Y,7.,5.,0.,3);
}

// ---- The volcano: a cabin that never leans takes him up to the rim, a floor of glass hangs over the crater, a needle feels him jump, and down it goes over the ash.
void FIslandBuilder::DorpVuur()
{
    auto& G=Pawn->Game; dorp::Vuurbanen(G.chutes); DorpHuizen(dorp::Vulkaan);
    const dorp::Huis *Below=nullptr,*Above=nullptr,*Pipe=nullptr;
    for(const dorp::Huis& H:dorp::Huizen()) { if(!std::strcmp(H.naam,"Vuurdal")) Below=&H; if(!std::strcmp(H.naam,"Vuurtop")) Above=&H; if(!std::strcmp(H.naam,"Geiserbron")) Pipe=&H; }
    if(!Below || !Above || !Pipe) return;
    DorpStuk(TEXT("Vuurglas"),FVector(Above->x,Above->y,Above->z),DorpFront(Above->yaw),0.f);
    const auto Deg=[](double A) { return FMath::RadiansToDegrees(A); };
    const auto Stands=[&](const dorp::Huis& H,EFigure Who,int Nr,double U,double V,double Turn,bool Act) { const dorp::V At=dorp::Buiten(H,U,V,.01); Pawn->Folk[Pawn->AddFolk(Who,Nr,At.x,At.y,At.z,Deg(H.yaw)+Turn,0.,Act)].bDeck=true; };
    Stands(*Below,EFigure::Station,1,-4.5,2.6,-60.,true); Stands(*Below,EFigure::Travel,3,4.4,3.4,30.,false); Stands(*Below,EFigure::Kids,5,3.7,5.2,150.,true);
    Stands(*Above,EFigure::Kids,2,2.6,11.2,-20.,true); Stands(*Above,EFigure::Kids,7,8.6,10.9,30.,true); Stands(*Above,EFigure::Travel,6,-10.8,-7.5,190.,true); Stands(*Above,EFigure::Travel,9,-31.6,1.4,150.,false); Stands(*Above,EFigure::Guard,4,15.4,.4,-90.,true);
    // From the end of the road to the steps: lamps on both sides, trodden ash, the name.
    const FVector2D Road(VolcanoX+150.,VolcanoY-262.),Steps=[&]{ const dorp::V At=dorp::Buiten(*Below,0.,14.5,0.); return FVector2D(At.x,At.y); }(),Way=(Steps-Road).GetSafeNormal(),Side(-Way.Y,Way.X); const double Long=FVector2D::Distance(Road,Steps),Turn=Deg(FMath::Atan2(Way.Y,Way.X));
    Mark(FMath::Lerp(Road.X,Steps.X,.5),FMath::Lerp(Road.Y,Steps.Y,.5),Long*.5+3.,4.5,Turn,3);
    for(int i=0;i<4;i++) { const FVector2D P=Road+Way*(6.+i*(Long-10.)/3.)+Side*(i%2?4.4:-4.4); StreetLight(P.X,P.Y,Turn+(i%2?-90.:90.),3,Terrain(P.X,P.Y)); }
    { const FVector2D P=Road+Side*8.; Welcome(TEXT("VULKAAN"),P.X,P.Y,Terrain(P.X,P.Y),Turn+180.,0x7a1d12,1.3); }
    Mark(Pipe->x,Pipe->y,4.5,4.5,0.,3); G.AddPickup(Item::Ring,Pipe->x,Pipe->y,Pipe->z+11.,0.);                       // up there only the geyser takes him
    { const FVector2D P(Pipe->x+4.6,Pipe->y+3.8); Pawn->AddFolk(EFigure::Kids,11,P.X,P.Y,Terrain(P.X,P.Y),220.,0.,true); }
    // Where the run ends: it brakes in the ash, a gate of flags, somebody who cheers.
    { const dorp::Punt E=dorp::Slee(1).On(dorp::Slee(1).Long()); const FVector2D A(E.ahead.x,E.ahead.y),S=FVector2D(-A.Y,A.X).GetSafeNormal(),At(E.at.x,E.at.y); for(int K:{-1,1}) { const FVector2D P=At+S*K*4.6-A*2.; Pawn->AddFolk(EFigure::Kids,13+K,P.X,P.Y,Terrain(P.X,P.Y),Deg(FMath::Atan2(-S.Y*K,-S.X*K)),0.,true); } Mark(At.X,At.Y,9.,7.,Deg(FMath::Atan2(A.Y,A.X)),3); }
}
