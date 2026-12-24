// The Boemterrein: what stands still of it. A long straight run through crates, glass, old cars and barrels in the middle, as it always was; on the west
// side the press Hap with its open mouth, on the east side the paint cannons and the white wall, in the south the bunker with its two plungers and, behind
// a striped line, the flat with a face and the chimney. What moves is in IslandSloop.cpp and drawn by IslandSloopShow.cpp. Part of IslandWorld.cpp.

void FIslandBuilder::Wreckers()
{
    using B=Sloop; auto& G=Pawn->Game; auto& Show=Pawn->WerfShow.Boem; const TCHAR* const Kit=TEXT("Werf");
    FRandomStream Luck(6161);
    const double X=BoomX,Y=BoomY,Z=Ground,F=Ground+.09;
    const auto At=[&](double U,double V,double Up=0.) { return FVector(X+U,Y+V,F+Up); };
    const auto Floor=[&](double U,double V,double W,double D,double Top) { G.walls.push_back({X+U,Y+V,W*.5,D*.5,F+Top,-1.e9,true}); };
    const auto Plain=[](UStaticMeshComponent* One) { if(One) { One->SetCastShadow(false); One->SetCustomPrimitiveDataFloat(7,0.f); } return One; };

    // ---- The ground, and round it a fence of concrete blocks that give way.
    Put(Box,Dirt,{X,Y,Z},{110.,222.,.16}); Mark(X,Y,58.,115.,0.,3);
    Plain(KitPiece(nullptr,Kit,TEXT("SloopGrond"),{X,Y,Z+.07},0.));
    if(auto* Row=KitRow(Kit,TEXT("SloopRand"),42000.f)) {
        Row->SetNumCustomDataFloats(3);
        const auto Block4=[&](double U,double V,double Heading,int Nth) {
            const bool Side=Heading>45.; const double Turn=Heading+Luck.FRandRange(-1.6f,1.6f);
            Wall(X+U,Y+V,Side?.6:3.9,Side?3.9:.6,Z+1.05);
            Weak(Brittle::Barrier,[&]{
                const int i=Row->AddInstance(FTransform(FRotator(0.,Turn,0.),At(U,V)*100.)); const FLinearColor C=Pigment(Nth%2?0xf3b61f:0xd8382c);
                Row->SetCustomDataValue(i,0,C.R,false); Row->SetCustomDataValue(i,1,C.G,false); Row->SetCustomDataValue(i,2,C.B,false); Taken.Add({Row,i});
            },LastWall());
        };
        int Nth=0;
        for(int i=0;i<27;i++) { const double U=-52.+i*4.; if(FMath::Abs(U)<10.) continue; Block4(U,-112.6,0.,Nth++); Block4(U,113.2,0.,Nth++); }
        for(int i=0;i<55;i++) { const double V=-108.+i*4.; if(FMath::Abs(V)<6.) continue; Block4(-55.4,V,90.,Nth++); if(V<B::WallFrom-4. || V>B::WallTo+4.) Block4(55.4,V,90.,Nth++); }
    }
    WreckYard();

    // ---- The run: a wall of crates, then one of glass, then a row of old cars, then barrels up to a big heap.
    for(int i=0;i<15;i++) {
        const double Cx=X-18.2+i*2.6;
        Wall(Cx,Y-62.,2.2,2.2,Z+6.);
        Weak(Brittle::Stall,[&]{ for(int k=0;k<3;k++) {
            const double Side=2.2-k*.12, Cz=F+k*2.1+Side*.5, Turn=((i*7+k*5)%9-4)*2.;
            Put(Box,(i+k)%3==0?Boards:(i+k)%3==1?0x8a5a33:Straw,{Cx,Y-62.,Cz},FVector(Side),FRotator(0.,Turn,0.));
            for(double S:{-1.,1.}) Put(Box,0x6b4423,{Cx,Y-62.,Cz+S*(Side*.5-.12)},{Side+.08,Side+.08,.2},FRotator(0.,Turn,0.));
        } },LastWall());
    }
    for(int i=0;i<10;i++) {
        const double Cx=X-18.+i*4.;
        Wall(Cx,Y-44.,3.6,.5,Z+3.4);
        Weak(Brittle::Glass,[&]{
            Put(Box,0xd9ecf7,{Cx,Y-44.,Z+1.9},{3.6,.1,3.});
            for(double S:{-1.,1.}) Put(Box,Ink,{Cx+S*1.8,Y-44.,Z+1.8},{.14,.2,3.4});
            Put(Box,Ink,{Cx,Y-44.,Z+.3},{3.7,.24,.3}); Put(Box,Ink,{Cx,Y-44.,Z+3.45},{3.7,.2,.14});
        },LastWall());
    }
    static const TCHAR* Old[]={TEXT("roadveh/car_1972_a"),TEXT("roadveh/car_1955_a"),TEXT("roadveh/car_1984_a"),TEXT("roadveh/car_1965_a"),TEXT("roadveh/car_1995_a"),TEXT("roadveh/car_1972_b"),TEXT("roadveh/van_1968_a")};
    const auto Scrap1=[&](double Cx,double Cy,double Heading,int Nth,int High) {
        Wall(Cx,Cy,2.6,2.6,Z+1.2+High);
        Weak(Brittle::Scrapped,[&]{ for(int k=0;k<High;k++) Centre(Old[(Nth+k*3)%7],Cx,Cy,F+k*1.25,Heading+(k*Nth%5-2)*5.,1.,false); },LastWall());
    };
    for(int i=0;i<8;i++) Scrap1(X-14.+i*4.,Y-24.,90.,i,1);
    // Along the sides: old cars, and what the press made of others.
    UInstancedStaticMeshComponent* Cubes[3]; for(int k=0;k<3;k++) { Cubes[k]=KitRow(Kit,*FString::Printf(TEXT("PersKubus%d"),k),42000.f); if(Cubes[k]) Cubes[k]->SetNumCustomDataFloats(3); }
    const int Coats[]={0xd23b2e,0x2f7fd0,0xf3b61f,0x4f9a45,0xe9ecee,0xf2711c,0x8a4fbf,0x2f9d8f};
    const auto Cube=[&](double U,double V,int Nth,int High) {
        Wall(X+U,Y+V,1.6,1.6,F+High*1.42);
        Weak(Brittle::Scrapped,[&]{ for(int h=0;h<High;h++) { const int k=(Nth+h)%3; auto* Row=Cubes[k]; if(!Row) continue;
            const int i=Row->AddInstance(FTransform(FRotator(0.,Luck.FRandRange(-14.f,14.f)+90.*(Nth%4),0.),At(U+Luck.FRandRange(-.08f,.08f),V+Luck.FRandRange(-.08f,.08f),h*1.42)*100.)); const FLinearColor C=Pigment(Coats[(Nth*3+h*5)%8]);
            Row->SetCustomDataValue(i,0,C.R,false); Row->SetCustomDataValue(i,1,C.G,false); Row->SetCustomDataValue(i,2,C.B,false); Taken.Add({Row,i}); } },LastWall());
    };
    for(int i=0;i<9;i++) for(double S:{-1.,1.}) { const double V=-60.+i*11.+S*3.; if(S>0. && V>B::WallFrom-9.) continue; if((i+(S>0.))%3==1) { Cube(S*49.,V-1.,i,2); Cube(S*50.8,V+.7,i+4,1+i%2); } else Scrap1(X+S*50.,Y+V,S>0.?0.:180.,i+(S>0.?3:0),1+(i+(S>0.))%3); }
    for(int i=0;i<6;i++) Cube(B::HapX+6.4+(i%3)*1.9,B::HapY+12.4+(i/3)*1.9,i+1,1+(i*2)%3);                                     // fresh from the press
    if(auto* Heap=KitPiece(nullptr,Kit,TEXT("Schroot"),At(B::HapX+16.5,B::HapY+17.),30.)) { Heap->SetCullDistance(36000.f); Wall(X+B::HapX+16.5,Y+B::HapY+17.,3.6,3.6,F+1.5); }
    for(int i=0;i<10;i++) G.AddBarrel(X-17.+i*1.5,Y-10.+i*2.3+1.6*FMath::Sin(i*.9));
    for(int Level=0;Level<3;Level++) for(int i=0;i<3-Level;i++) for(int j=0;j<3-Level;j++)
        G.AddBarrel(X-1.+Level*.5+i*1.02,Y+16.+Level*.5+j*1.02,1.,Z+.1+Level*.9);
    const FVector2D Stacks[]={{-7.5,20.5},{7.5,19.5},{1.,26.5},{37.,-34.},{-46.,16.}};
    for(int i=0;i<5;i++) {
        const double Cx=X+Stacks[i].X, Cy=Y+Stacks[i].Y, Tall=15.+(i*3)%7;
        Wall(Cx,Cy,2.2,2.2,Z+Tall);
        Weak(Brittle::Chimney,[&]{
            Put(Cylinder,0x8a4b32,{Cx,Cy,Z+Tall*.3},{2.3,2.3,Tall*.6}); Put(Cylinder,0x8a4b32,{Cx,Cy,Z+Tall*.79},{1.9,1.9,Tall*.4});
            Put(Cylinder,White,{Cx,Cy,Z+Tall*.6},{2.4,2.4,.6}); Put(Cylinder,0xd8281f,{Cx,Cy,Z+Tall*.86},{2.02,2.02,1.2}); Put(Cylinder,Ink,{Cx,Cy,Z+Tall},{2.1,2.1,.5});
        },LastWall());
        if(i>2) for(int k=0;k<3;k++) G.AddBarrel(Cx+2.2*FMath::Cos(k*2.1+i),Cy+2.2*FMath::Sin(k*2.1+i));
    }
    Wall(X+20.,Y+14.,2.,2.,Z+2.8);
    Weak(Brittle::Scrapped,[&]{ Centre(TEXT("prop/load_tank_a"),X+20.,Y+14.,F,0.,1.2,false); },LastWall());
    for(int k=0;k<6;k++) G.AddBarrel(X+20.+(k%2?2.6:-2.6),Y+10.5+k*1.4);
    // A building under construction, east of the run: every column of it comes down by itself. Beside it the machines and the crane.
    for(int i=0;i<4;i++) for(int j=0;j<4;j++) {
        Wall(X+28.+i*4.,Y-18.+j*4.,1.2,1.2,Z+4.);
        Weak(Brittle::Scrapped,[&]{ for(int k=0;k<3-(i+j)%3;k++) Place(TEXT("prop/prop_site_frame_1960_a"),{X+28.+i*4.,Y-18.+j*4.,F+k*4.},90.,1.,false); },LastWall());
    }
    Centre(TEXT("prop/prop_site_crane_1960_a"),X-30.,Y+60.,F,0.);
    if(auto* Jib=Solo(nullptr,TEXT("prop/prop_site_crane_1960_a_jib"),{X-30.,Y+60.,Z+29.},90.)) Pawn->Jibs.Add(Jib);
    Lantern({X-30.,Y+60.,Z+31.},FLinearColor(1.f,.2f,.1f),0.,.8);
    for(const FVector2D& P:{FVector2D(-47.,106.),FVector2D(-38.,107.),FVector2D(12.,106.5),FVector2D(-46.,64.),FVector2D(44.,-96.)}) {
        Centre(TEXT("prop/prop_site_rubble_a"),X+P.X,Y+P.Y,Z+.05,P.X*7.,1.,false);
        // A hill to climb, in low steps that follow its slope. {half as wide, how high}
        for(const FVector2D& S:{FVector2D(2.2,.3),FVector2D(1.9,.6),FVector2D(1.6,.9),FVector2D(1.3,1.2),FVector2D(.95,1.5),FVector2D(.5,1.78)}) G.walls.push_back({X+P.X,Y+P.Y,S.X,S.X,Z+S.Y,Z,true});
    }
    for(int i=0;i<3;i++) Centre(TEXT("prop/prop_site_machine_1960_a"),X+22.+i*11.,Y-92.,F,90.);
    for(int i=0;i<26;i++) { const double U=(i%2?1.:-1.)*(24.+(i%5)*3.4),V=-74.+i*4.6; if((U<0. && V<-8.) || (U>0. && V>34.) || (U>27. && V>-22. && V<-2.)) continue; G.AddProp(i%3==0?Toy::Cone:i%3==1?Toy::Box:Toy::Tyre,X+U,Y+V,i*.6,1.3); }

    // ---- Hap, the press: cheeks on both sides, eyes on top, the handle for who helps.
    {
        const double Hx=B::HapX,Hy=B::HapY;
        Show.Body=KitPiece(nullptr,Kit,TEXT("HapLijf"),At(Hx,Hy),0.); Show.Jaw=KitPiece(nullptr,Kit,TEXT("HapKaak"),At(Hx,Hy,B::HapHigh),0.);
        for(int k=0;k<2;k++) { const FVector Q=At(Hx+(k?2.05:-2.05),Hy-3.3,B::HapHigh+5.75); Show.Eye[k]=KitPiece(nullptr,Kit,TEXT("HapOog"),Q,-90.); Show.Lid[k]=KitPiece(nullptr,Kit,TEXT("HapLid"),Q,-90.); }
        KitPiece(nullptr,Kit,TEXT("HapPaal"),At(Hx+B::LeverX,Hy+B::LeverY),0.); Show.Handle=KitPiece(nullptr,Kit,TEXT("HapHendel"),At(Hx+B::LeverX,Hy+B::LeverY,.92),0.);
        Wall(X+Hx+B::LeverX,Y+Hy+B::LeverY,.6,.7,F+1.05);
        for(double S:{-1.,1.}) Wall(X+Hx+S*(B::HapHalf+B::HapWall*.5),Y+Hy,B::HapWall,B::HapDeep*2.+.3,F+9.4);
        G.walls.push_back({X+Hx,Y+Hy,B::HapHalf,B::HapDeep+.3,F+9.4,F+B::HapHigh+.2});
        for(double S:{-1.,1.}) Lantern(At(Hx,Hy+S*2.4,B::HapHigh-.1),FLinearColor(1.f,.78f,.52f),700.,.3);
        Pawn->Galas.Add({At(Hx+3.,Hy-15.,9.),FLinearColor(1.f,.90f,.74f),2600.f,30.f,0});
    }

    // ---- The flat and the chimney. The pieces themselves are drawn by AnimateSloop(); here their feet, their walls, the face, the rubble that waits.
    {
        const double Fx=B::FlatX,Fy=B::FlatY,Px=B::PipeX,Py=B::PipeY;
        KitPiece(nullptr,Kit,TEXT("FlatVoet"),At(Fx,Fy),0.);
        Show.Rubble=KitPiece(nullptr,Kit,TEXT("SloopPuin"),At(Fx,Fy),0.); if(Show.Rubble) Show.Rubble->SetVisibility(false);
        const TCHAR* const Moods[]={TEXT("FlatMondBoos"),TEXT("FlatMondO"),TEXT("FlatMondBlij")};
        for(int k=0;k<3;k++) if(auto* One=Show.Mouth[k]=KitPiece(nullptr,Kit,Moods[k],At(Fx,Fy-B::FlatDeep*.5,1.55*B::Storey),-90.)) { One->SetCastShadow(false); One->SetVisibility(false); }
        for(int k=0;k<2;k++) {
            const FVector Q=At(Fx+(k?1.5:-1.5)*B::Bay,Fy-B::FlatDeep*.5,3.5*B::Storey);
            Show.Glance[k]=Plain(KitPiece(nullptr,Kit,TEXT("FlatOog"),Q,-90.)); Show.Pupil[k]=Plain(KitPiece(nullptr,Kit,TEXT("FlatPupil"),Q,-90.)); Show.Brow[k]=Plain(KitPiece(nullptr,Kit,TEXT("FlatBrauw"),Q,-90.));
        }
        Wall(X+Fx,Y+Fy,B::Bays*B::Bay,B::FlatDeep,Z+B::Storeys*B::Storey+.8); Wall(X+Px,Y+Py,2.7,2.7,Z+B::PipeHigh);
        G.walls.push_back({X+Px-B::PipeHigh*.5-1.,Y+Py,B::PipeHigh*.5,1.3,Z-60.});                                        // where the chimney lies when it lies
        for(double S:{-1.,1.}) { Pawn->Galas.Add({At(Fx+S*17.,Fy-19.,7.),FLinearColor(1.f,.92f,.78f),3000.f,34.f,0}); }
    }

    // ---- The bunker with the two plungers, the siren and the board that counts.
    {
        const double Kx=B::KnobX,Ky=B::KnobY;
        KitPiece(nullptr,Kit,TEXT("SloopBunker"),At(Kx,Ky),0.);
        for(int k=0;k<2;k++) {
            const double U=Kx+(k?.5:-.5)*B::KnobGap; const FLinearColor C=Pigment(k?0x2f7fd0:0xd8382c);
            KitPiece(nullptr,Kit,TEXT("SloopKnopkast"),At(U,Ky+.55),0.); Show.Knob[k]=KitPiece(nullptr,Kit,TEXT("SloopKnop"),At(U,Ky+.55,.80),0.);
            if(auto* Skin=PlekSkin(Show.Knob[k],TEXT("gloss"))) Skin->SetVectorParameterValue(TEXT("Tint"),C);
            Wall(X+U,Y+Ky+.55,.74,.6,F+.86);
        }
        Wall(X+Kx,Y+Ky+2.35,8.2,.7,F+1.12); for(double S:{-1.,1.}) Wall(X+Kx+S*4.6,Y+Ky+.2,.7,3.9,F+1.12); Wall(X+Kx-5.6,Y+Ky+2.35,.3,.3,F+6.2);
        const TCHAR* const Digits[]={TEXT("SloopDrie"),TEXT("SloopTwee"),TEXT("SloopEen"),TEXT("SloopBoem")};
        for(int k=0;k<4;k++) if(auto* One=Show.Digit[k]=KitPiece(nullptr,Kit,Digits[k],At(Kx+8.2,Ky+3.55,3.75),0.)) { One->SetCastShadow(false); One->SetVisibility(false); }
        for(double S:{-1.,1.}) Wall(X+Kx+8.2+S*1.5,Y+Ky+3.7,.24,.24,F+3.);
        Lantern(At(Kx,Ky+1.6,2.3),FLinearColor(1.f,.72f,.42f),420.,.2);
    }

    // ---- The platform of the cannons and the white wall that waits for colour.
    {
        const double U=B::GunX; KitPiece(nullptr,Kit,TEXT("VerfTerras"),At(U,48.),0.);
        Floor(U,48.,8.,24.,B::GunZ-.09); G.stairs.push_back({X+U-6.15,Y+48.,Z,X+U-3.95,Y+48.,Z+B::GunZ,3.05});
        for(double S:{-1.,1.}) { Wall(X+U+S*0.,Y+48.+S*12.05,8.1,.12,F+B::GunZ+1.); Wall(X+U-4.,Y+48.+S*7.6,.12,8.8,F+B::GunZ+1.); } Wall(X+U+4.,Y+48.,.12,24.1,F+B::GunZ+1.);
        for(int k=0;k<2;k++) {
            KitPiece(nullptr,Kit,TEXT("KanonVoet"),At(U,B::GunY[k],B::GunZ),0.); Show.Turret[k]=KitPiece(nullptr,Kit,TEXT("KanonToren"),At(U,B::GunY[k],B::GunZ),0.); Show.Barrel[k]=KitPiece(nullptr,Kit,TEXT("KanonLoop"),At(U,B::GunY[k],B::GunZ+B::GunHigh),0.);
            Wall(X+U,Y+B::GunY[k],1.5,1.5,F+B::GunZ+1.6);
        }
        Plain(KitPiece(nullptr,Kit,TEXT("VerfMuur"),At(B::WallX,(B::WallFrom+B::WallTo)*.5),0.));
        Wall(X+B::WallX,Y+(B::WallFrom+B::WallTo)*.5,.6,B::WallTo-B::WallFrom+.2,F+B::WallHigh);
        for(int k=0;k<5;k++) Wall(X+B::WallX+1.6,Y+B::WallFrom+5.+k*10.,2.4,.3,F+2.2);
        for(double V:{28.,54.}) Pawn->Galas.Add({At(B::WallX-9.,V,8.),FLinearColor(1.f,.97f,.92f),3200.f,30.f,0});
    }

    // ---- Light, the board at the gate, who works here and who comes to look; things to find.
    for(double S:{-1.,1.}) for(double E:{-1.,1.}) {
        Place(TEXT("building/prop_light_mast_1975_a"),{X+S*51.5,Y+E*103.,Z},S>0.?180.:0.,.7,true);
        Lantern({X+S*50.71,Y+E*103.,Z+19.05},FLinearColor(1.f,.93f,.8f),6500.,.9);
    }
    Welcome(TEXT("BOEMTERREIN"),X+18.,Y-122.,Z,-90.,0xb4372d,1.9);
    Street({{X,Y-114.},{X,Y-128.}},10.,Road,false);
    const auto Man=[&](EFigure Set,double U,double V,double Heading,int Which,double Reach=0.,bool Act=true,double Up=0.) { Pawn->AddFolk(Set,Which,X+U,Y+V,F+Up-.05,Heading,Reach,Act); };
    Man(EFigure::Crew,B::HapX+10.6,B::HapY-5.4,200.,3); Man(EFigure::Crew,B::HapX+10.2,B::HapY+8.,150.,8,5.,false); Man(EFigure::Crew,B::KnobX+6.2,B::KnobY-1.6,95.,1); Man(EFigure::Crew,B::KnobX-6.6,B::KnobY-.8,80.,6);
    Man(EFigure::Crew,30.5,48.4,0.,9,0.,true,B::GunZ); Man(EFigure::Kids,B::KnobX-7.4,B::KnobY+.9,88.,4); Man(EFigure::Kids,24.,66.5,-60.,7); Man(EFigure::Town,25.4,67.2,-80.,5); Man(EFigure::Crew,17.,-74.,190.,2,8.,false);
    G.AddPickup(Item::Star,X,Y+40.,Z+1.4); G.AddPickup(Item::Star,X-30.,Y+60.,Z+34.); G.AddPickup(Item::Pad,X,Y-84.,Z,PI*.5);
    // What moves gets no wall of its own where it was put down (IslandSolids.inl).
    for(auto* One:{Show.Jaw,Show.Eye[0],Show.Eye[1],Show.Lid[0],Show.Lid[1],Show.Handle,Show.Rubble,Show.Knob[0],Show.Knob[1],Show.Turret[0],Show.Turret[1],Show.Barrel[0],Show.Barrel[1]}) if(One) One->ComponentTags.Add(TEXT("Zacht"));
}
