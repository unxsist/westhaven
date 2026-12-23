// The long adventure, what stands still of it: the volcano from inside. The hall under the crater with its lake, the two tunnels, the rails, the head of stone
// that is the door. The shapes are those of IslandTochtHol.h, so that what he sees is what he walks on; what moves is drawn in IslandTochtShow.cpp.
// Part of IslandWorld.cpp.
UStaticMeshComponent* FIslandBuilder::TochtStuk(const TCHAR* Name,const FVector& At,double Yaw,float Cull)
{
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Island/Tocht/SM_Tocht%s.SM_Tocht%s"),Name,Name));
    if(!Mesh) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MISSING_MESH Tocht/%s"),Name); return nullptr; }
    auto* One=Part<UStaticMeshComponent>();
    One->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    One->SetStaticMesh(Mesh);
    One->SetRelativeLocationAndRotation(At*100.,FRotator(0.,Yaw,0.));
    if(Cull>0.f) One->SetCullDistance(Cull*100.f);
    return One;
}

void FIslandBuilder::TochtBerg()
{
    namespace krat=island::tocht::hol;
    const FVector Midden(krat::Cx,krat::Cy,0.);
    // The hall and the tunnels: seen only from inside (or through the open mouth), so they go away with the distance.
    static const TCHAR* Hal[]={TEXT("HalWand0"),TEXT("HalWand1"),TEXT("HalWand2"),TEXT("HalWand3"),TEXT("HalWand4"),TEXT("HalWand5"),TEXT("HalWand6"),TEXT("HalWand7"),TEXT("HalRing"),TEXT("HalEiland"),TEXT("HalBrug"),TEXT("HalLava"),TEXT("HalPijp"),
        TEXT("Gang0"),TEXT("Gang1"),TEXT("Gang2"),TEXT("Gang3"),TEXT("Gang4"),TEXT("Klim0"),TEXT("Klim1"),TEXT("Klim2"),TEXT("Klim3"),TEXT("Klim4"),
        TEXT("Spoor0"),TEXT("Spoor1"),TEXT("Spoor2"),TEXT("Spoor3"),TEXT("Spoor4"),TEXT("Spoor5"),TEXT("Spoor6"),TEXT("Spoor7"),TEXT("Spoor8"),TEXT("Spoor9"),TEXT("Perron"),TEXT("Tekening")};
    for(const TCHAR* Name:Hal) if(auto* One=TochtStuk(Name,Midden,0.,620.f)) if(!FCString::Strcmp(Name,TEXT("HalLava")) || !FCString::Strcmp(Name,TEXT("Tekening"))) One->SetCastShadow(false);
    // Up in the crater: the lake round the little cone. It wears the lava of the streams on the flank.
    TochtStuk(TEXT("HalKegel"),Midden,0.,0.f);
    if(auto* Lake=TochtStuk(TEXT("HalKrater"),Midden,0.,0.f)) { Lake->SetCastShadow(false); if(auto* Skin=Finishes.FindRef(0xff4a0b)) Lake->SetMaterial(0,Skin); }

    // The door: the head in the rock looks at the beach. Nothing grows or lies on the way in.
    const double Yaw=krat::Poort/krat::Rad; const auto Poort=krat::Voor(krat::PoortR,0.);
    TochtStuk(TEXT("Poort"),{Poort.x,Poort.y,4.6},Yaw,0.f);
    const auto Vrij=[&](double R,double W,double Lang,double Breed) { const auto Q=krat::Voor(R,W); Mark(Q.x,Q.y,Lang,Breed,Yaw,3); };
    Vrij(krat::PoortR+2.,0.,20.,19.); Vrij(krat::PoortR+28.,0.,14.,11.);
    // Her paws, from the beach up to the door: left, right, left, right.
    if(auto* Row=TochtRij(TEXT("Poot"),260.f)) { Row->SetCastShadow(false); for(int I=0;I<19;I++) {
        const double R=krat::PoortR+16.+I*4.1; const auto Q=krat::Voor(R,(I%2?1.:-1.)*2.1+3.*FMath::Sin(I*.35)); const double Z=island::Terrain(Q.x,Q.y); if(Z<.5) break;
        const FVector Op=FVector(island::Terrain(Q.x-1.,Q.y)-island::Terrain(Q.x+1.,Q.y),island::Terrain(Q.x,Q.y-1.)-island::Terrain(Q.x,Q.y+1.),2.).GetSafeNormal(); const FVector Weg(FMath::Cos(krat::Poort+PI),FMath::Sin(krat::Poort+PI),0.);
        Row->AddInstance(FTransform(FRotationMatrix::MakeFromZX(Op,Weg).ToQuat(),FVector(Q.x,Q.y,Z+.02)*100.,FVector(1.15))); } }
    // Families of mushrooms that shine, at the foot of the walls where one walks in the dark.
    if(auto* Row=TochtRij(TEXT("Paddo"),120.f)) { Row->SetCastShadow(false); for(int I=0;I<34;I++) {
        const double R=486.-I*11.6; int K=1; while(K<int(krat::Gang.size())-1 && krat::Gang[size_t(K)].r>R) ++K; const auto &A=krat::Gang[size_t(K-1)],&B=krat::Gang[size_t(K)]; const double T=FMath::Clamp((A.r-R)/FMath::Max(.1,A.r-B.r),0.,1.),W=FMath::Lerp(A.w,B.w,T),Half=FMath::Lerp(A.half,B.half,T),Z=FMath::Lerp(A.z,B.z,T);
        const double Kant=I%3==0?1.:-1.; const auto Q=krat::Voor(R,W+Kant*(Half-.55)); if(I%5==4) continue; Row->AddInstance(FTransform(FRotator(0.,I*137.,0.),FVector(Q.x,Q.y,Z-.02)*100.,FVector(.8+.5*FMath::Frac(I*.618)))); } }
    // What of the head stands on the ground is solid: the two sides of the jaw.
    for(double S:{-1.,1.}) { const auto Q=krat::Voor(krat::PoortR+3.5,S*9.6); Wall_({Q.x,Q.y,4.6},Yaw,8.4,4.1,20.); }
    for(double S:{-1.,1.}) { const auto Q=krat::Voor(krat::PoortR+16.,S*6.4); Lantern({Q.x,Q.y,7.4},FLinearColor(1.f,.62f,.25f),520.,.3); }
}

// The rest of the ring: the jetty and the rocks of the raft, the cannons, the climbing trees with their floors, the sunken city and the treasure hall.
UInstancedStaticMeshComponent* FIslandBuilder::TochtRij(const TCHAR* Name,float Cull)
{
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Island/Tocht/SM_Tocht%s.SM_Tocht%s"),Name,Name));
    if(!Mesh) { UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MISSING_MESH Tocht/%s"),Name); return nullptr; }
    auto* Row=Part<UInstancedStaticMeshComponent>();
    Row->SetCollisionEnabled(ECollisionEnabled::NoCollision); Row->SetStaticMesh(Mesh);
    if(Cull>0.f) Row->SetCullDistances(int32(Cull*80.f),int32(Cull*100.f));
    return Row;
}
void FIslandBuilder::TochtReis()
{
    namespace krat=island::tocht::hol; using island::tocht::V; using island::tocht::Bal; using island::tocht::Vlot; using island::tocht::Boom; using island::tocht::Kanon; using island::tocht::Diep;
    const auto Hier=[](const V& P) { return FVector(P.x,P.y,P.z); }; const auto Zet=[](const FVector& At,double Yaw,const FVector& Size=FVector(1.)) { return FTransform(FRotator(0.,FMath::RadiansToDegrees(Yaw),0.),At*100.,Size); };
    const auto Kaal=[&](double X,double Y,double R) { Mark(X,Y,R,R,0.,3); };

    // The snowball: its path is bare snow.
    { const auto& Pad=Bal::Pad(); for(double S=0.;S<Pad.lang;S+=6.) { const auto P=Pad.Op(S).at; Kaal(P.x,P.y,7.5); } const auto A=Bal::Start(); Kaal(A.x,A.y,9.); }

    // The raft: the jetty at the pool under the ice, the rocks in the river.
    const auto& Rivier=Vlot::Rivier(); { const auto A=Vlot::Steiger(); const auto Q=Rivier.loop.Op(Vlot::Begin); const double Yaw=FMath::Atan2(Q.at.y-A.y,Q.at.x-A.x); TochtStuk(TEXT("Steiger"),Hier(A),FMath::RadiansToDegrees(Yaw),500.f); Kaal(A.x,A.y,9.); Lantern(Hier(A)+FVector(-1.4,1.2,1.9),FLinearColor(1.f,.68f,.32f),220.,.15); }
    static const TCHAR* Kei_[]={TEXT("Kei0"),TEXT("Kei1"),TEXT("Kei2")}; UInstancedStaticMeshComponent* Kei[3]={}; int Nr=0;
    for(const auto& E:Vlot::Stenen()) {
        const int K=Nr++%3; if(!Kei[K]) Kei[K]=TochtRij(Kei_[K],600.f); if(!Kei[K]) continue;
        const auto Q=Rivier.loop.Op(E.s); const FVector At(Q.at.x-Q.ahead.y*E.w,Q.at.y+Q.ahead.x*E.w,Q.at.z-.04); Kei[K]->AddInstance(Zet(At,Nr*2.4,FVector(E.r,E.r,E.r*(.85+.1*(Nr%3)))));
    }

    // The two cannons.
    for(int I=0;I<Kanon::Stuks;I++) { const auto& P=Kanon::Van(I); if(auto* Row=TochtRij(TEXT("KanonVoet"),900.f)) Row->AddInstance(Zet(Hier(P.at),P.yaw)); if(P.soort==0) { Kaal(P.at.x,P.at.y,7.); Kaal(P.at.x-FMath::Cos(P.yaw)*7.,P.at.y-FMath::Sin(P.yaw)*7.,5.); } }

    // The climbing trees: real giants of the jungle, each turned so that a gap between its roots lies where the strip with the handholds comes down.
    UInstancedStaticMeshComponent *Greep=TochtRij(TEXT("Grepen"),350.f),*Luik=TochtRij(TEXT("Luik"),250.f),*Touw=TochtRij(TEXT("Touw"),500.f),*Voet=TochtRij(TEXT("Rotsvoet"),0.f);
    for(int I=0;I<Boom::Huizen;I++) {
        const auto& H=Boom::Van(I); const auto& T=Boom::Klimt(I); const bool bEen=I%2==0; const FString Boom_=bEen?TEXT("tree_kapok_a"):TEXT("tree_kapok_b"); bool bAny=false;
        // On a slope as steep as this half of its roots would hang over the edge: it stands on a ledge of the cliff that is solid as well (Boom::Rots_).
        const auto& Steen=Boom::Rots_(I); const double Laag=Steen.voet.z+.35; if(Voet) Voet->AddInstance(Zet({H.at.x,H.at.y,Steen.voet.z},Steen.koers+(I%3-1)*.5,FVector(Steen.r/5.,Steen.r/5.*(I%2?-1.:1.),1.)));
        for(int K=0;K<9;K++) {      // what grows on the ledge: along its edge, not where he walks round the trunk
            static const TCHAR* Groen[]={TEXT("fern_reus_a"),TEXT("bush_woud_b"),TEXT("fern_reus_a"),TEXT("bush_heliconia_a"),TEXT("bush_paraplu_b")}; const FString Plant=Groen[(K+I)%5]; const double W=Steen.koers+(K-4)*.36+.13*FMath::Sin(K*7.1+I),R=Steen.r-.75-.45*(K%3==1),X=H.at.x+FMath::Cos(W)*R,Y=H.at.y+FMath::Sin(W)*R,Top=FMath::Max(Steen.voet.z+Boom::RichelZ,island::Terrain(X,Y)); if(Top>Steen.voet.z+Boom::RichelZ+1.5) continue;
            for(const TCHAR* Deel:{TEXT(""),TEXT("_foliage"),TEXT("_wood")}) if(AIslandPilot::LandModel(Plant+Deel)) if(auto* Row=Bed(Plant+Deel,true,0.f)) Row->AddInstance(Zet({X,Y,Top-.10},K*2.4+I,FVector(.50+.10*((K*5+I)%4)))); }
        const FTransform At=Zet({H.at.x,H.at.y,Laag-.35},T.yaw-(bEen?1.05:.62)); for(const TCHAR* Deel:{TEXT("_wood"),TEXT("_foliage")}) if(AIslandPilot::LandModel(Boom_+Deel)) if(auto* Row=Bed(Boom_+Deel,true,0.f)) { Row->AddInstance(At); bAny=true; }
        if(!bAny) UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING tocht %s"),*Boom_);
        TochtStuk(*FString::Printf(TEXT("Vloer%d"),I),Hier(H.at),0.,900.f);
        const FTransform Hand=Zet(Hier(H.at),T.yaw); if(Greep) Greep->AddInstance(Hand); if(Luik) Luik->AddInstance(Hand);
        Kaal(H.at.x,H.at.y,H.r+3.); Kaal(H.at.x+FMath::Cos(T.yaw)*6.,H.at.y+FMath::Sin(T.yaw)*6.,5.);
        Lantern(Hier(H.at)+FVector(FMath::Cos(T.yaw+1.6)*2.1,FMath::Sin(T.yaw+1.6)*2.1,2.5),FLinearColor(1.f,.64f,.28f),260.,.15);
    }
    TochtStuk(TEXT("Tak"),Hier(Boom::Van(1).at),0.,900.f);
    if(Touw) for(int I=0;I<Boom::Touwen;I++) {
        // One metre at a time along the sag, and at both ends straight on to the trunk.
        const auto Recht=[&](const FVector& A,const FVector& B) { const FVector D=B-A; const double L=D.Size(); if(L>.02) Touw->AddInstance(FTransform(FRotationMatrix::MakeFromXZ(D/L,FVector::UpVector).ToQuat(),A*100.,FVector(L,1.,1.))); };
        const int N=FMath::Max(8,int(Boom::Lang(I)/1.6)); for(int K=0;K<N;K++) Recht(Hier(Boom::OpTouw(I,double(K)/N)),Hier(Boom::OpTouw(I,double(K+1)/N)));
        const FVector A=Hier(Boom::Lijn(I).van),B=Hier(Boom::Lijn(I).naar); const auto &M=Boom::Van(I).at,&N_=Boom::Van(I+1).at; Recht(FVector(M.x,M.y,A.Z+.5),A); Recht(B,FVector(N_.x,N_.y,B.Z+.5));
        // Little flags on a cord beside it, on the side of the valley: from afar he sees where each rope runs to, and as he flies along them they whizz past him, never through the lens.
        if(auto* Vlag=TochtRij(TEXT("Slinger"),700.f)) {
            const FVector Dwars=FVector::CrossProduct(FVector::UpVector,(B-A).GetSafeNormal2D()); const auto Koord=[&](int K,double Kant) { const double T=double(FMath::Min(N,K))/N; return Hier(Boom::OpTouw(I,T))+Dwars*Kant*(.9+1.1*FMath::Sin(T*PI))+FVector(0.,0.,.35); };
            double Lucht[2]={1.e9,1.e9}; for(int S=0;S<2;S++) for(int K=0;K<=N;K+=2) { const FVector P=Koord(K,S?1.:-1.); Lucht[S]=FMath::Min(Lucht[S],P.Z-island::Terrain(P.X,P.Y)); }
            const double Kant=Lucht[1]>Lucht[0]?1.:-1.; for(int K=0;K<N;K+=5) { const FVector P=Koord(K,Kant),D=Koord(K+5,Kant)-P; if(const double L=D.Size();L>2.) Vlag->AddInstance(FTransform(FRotationMatrix::MakeFromXZ(D/L,FVector::UpVector).ToQuat(),P*100.,FVector(L/5.,1.,1.))); }
        }
    }

    // The sunken city between the islands, and the dry hall of the treasure behind the gate of pearl.
    static const double Hoog[]={8.5,15.,9.,8.6,8.,7.5,1.6,12.}; TMap<FString,UInstancedStaticMeshComponent*> Stad;
    const auto Stuk=[&](const FString& Name,const FTransform& At) { auto*& Row=Stad.FindOrAdd(Name); if(!Row) Row=TochtRij(*Name,420.f); if(Row) Row->AddInstance(At); };
    for(const auto& B:Diep::Stad) {
        const double Bodem=island::Terrain(B.x,B.y)+B.onder; const bool bStomp=B.soort==3 && B.top<5.; const double Breed=B.soort==1?B.hx/3.1:1.;
        Stuk(bStomp?FString(TEXT("ZuilStuk")):FString::Printf(TEXT("Stad%d"),B.soort),Zet({B.x,B.y,Bodem-.15},B.yaw+(B.soort==7 && B.x>krat::SchatX?PI:0.),FVector(Breed,Breed,B.top/Hoog[B.soort]))); Mark(B.x,B.y,B.hx+1.5,B.hy+1.5,FMath::RadiansToDegrees(B.yaw),3);
    }
    Stuk(TEXT("Boogtop"),Zet({1829.,2424.,island::Terrain(1829.,2424.)+8.85},0.));
    TochtStuk(TEXT("Parelpoort"),Hier(Diep::Poort()),90.,420.f);
    for(double Y=2436.;Y>2272.;Y-=11.) Kaal(1829.,Y,8.);
    const FVector Zaal(krat::SchatX,krat::SchatZ_,krat::SchatVloer); TochtStuk(TEXT("SchatZaal"),Zaal,0.,160.f);
    for(int I=0;I<3;I++) { const auto& H=Diep::Bergen[I]; TochtStuk(*FString::Printf(TEXT("Goud%d"),I),{H.x,H.y,krat::SchatVloer},0.,160.f); }
    { const auto T=Diep::Troon(); TochtStuk(TEXT("Kist"),{T.x,T.y+.6,krat::SchatVloer+.42},0.,160.f); }
}

// Something to find in every part of it. Called last of all (LateStars()), so that the stars he already has keep their numbers.
void FIslandBuilder::TochtSterren()
{
    namespace krat=island::tocht::hol; using island::tocht::Bal; using island::tocht::Vlot; using island::tocht::Boom; using island::tocht::Diep; auto& G=Pawn->Game;
    for(double H:{150.,188.,312.}) { const auto Q=krat::Pool(krat::Oever(H*krat::Rad)+13.,H*krat::Rad); G.AddPickup(Item::Star,Q.x,Q.y,krat::Vloer(Q.x,Q.y)+1.15); }      // beside the halts and on the ring round the lake
    { const auto Q=Bal::Pad().Op(Bal::Pad().lang*.62).at; G.AddPickup(Item::Star,Q.x,Q.y,island::Terrain(Q.x,Q.y)+1.2); }      // in the last bend of the snowball
    { const auto& R=Vlot::Rivier().loop; const auto Q=R.Op(R.lang*.55).at; G.AddPickup(Item::Star,Q.x,Q.y,Q.z+1.1); }          // in the middle of the river
    { const auto& H=Boom::Van(2).at; G.AddPickup(Item::Star,H.x-2.6,H.y-2.6,H.z+1.1); }                                       // in the third tree
    if(island::tocht::open::Schat) { const auto& H=Diep::Bergen[0]; G.AddPickup(Item::Star,H.x,H.y,krat::SchatVloer+H.hoog+1.); }      // on the heap of gold
    else { const auto& L=Diep::Licht(); const auto Q=L.Op(L.lang*.62).at; G.AddPickup(Item::Star,Q.x,Q.y,Q.z+.6); }                    // as long as the hall is shut: in the streets of the sunken city (same place in the list)
}
