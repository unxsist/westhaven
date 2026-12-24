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
    Clear(dorp::Slee(),5.2); Clear(dorp::Mijn(),4.);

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

    // The camp of the diggers: five tents round a fire, logs to sit on.
    static const double Tents[][3]={{71.5,41.,20.},{76.5,46.5,60.},{84.,46.5,110.},{89.,41.,150.},{89.5,33.,190.}};
    for(const auto& T:Tents) {
        const double Tx=X+T[0],Ty=Y+T[1],Yaw=FMath::RadiansToDegrees(FMath::Atan2(Y+36.-Ty,X+80.-Tx));
        DorpStuk(TEXT("Tent"),{Tx,Ty,Terrain(Tx,Ty)},Yaw-90.,0.f); Mark(Tx,Ty,2.6,2.6,Yaw,3);
        Bar(Tx,Ty,1.7,1.5,FMath::DegreesToRadians(Yaw),Z+1.7,Z-.5);
        Lantern({Tx+FMath::Cos(FMath::DegreesToRadians(Yaw))*1.1,Ty+FMath::Sin(FMath::DegreesToRadians(Yaw))*1.1,Z+1.3},FLinearColor(1.f,.6f,.28f),130.,.2);
    }
    for(int k=0;k<4;k++) { const double A=k*PI*.5+.6; Put(Cylinder,0x6b4a2c,{X+80.+FMath::Cos(A)*3.,Y+36.+FMath::Sin(A)*3.,Z+.24},{.46,.46,2.1},FRotator(90.,FMath::RadiansToDegrees(A)+90.,0.)); }
    Pawn->Galas.Add({FVector(X+80.,Y+36.,Z+1.6),FLinearColor(1.f,.5f,.2f),900.f,15.f,0});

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
    for(int k=0;k<4;k++) { const double A=k*PI*.5+.6; Pawn->AddFolk(EFigure::Seated,k,WestX+80.+FMath::Cos(A)*3.,WestY+36.+FMath::Sin(A)*3.,WestHigh+.02,FMath::RadiansToDegrees(A)+180.,0.,true); }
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
        Put(Cylinder,0x6b4a2c,{Px,Py,H+.6},{.16,.16,1.5}); Wall(Px,Py,.3,.3,H+1.2);
        if(i) { const double Qx=X-26.+(i-1)*6.4,Qy=Y-43.5-1.2*FMath::Sin((i-1)*.7),K=Terrain(Qx,Qy); for(double U:{.55,1.12}) DorpTouw({Px,Py,H+U},{Qx,Qy,K+U},.09,0x8a6a44); }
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
