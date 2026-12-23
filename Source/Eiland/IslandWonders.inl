// What is needed for the things that happen by themselves (IslandWonders.cpp), built once and hidden. Included by IslandWorld.cpp.
void FIslandBuilder::WonderParts()
{
    auto& V=Pawn->Wonders;
    // Five planes for the air show, each in the colour of its smoke.
    const int Dye[]={0xe01a14,0xf5a30c,0x17a83a,0x1f62e0,0xc22ab4};
    for(int k=0;k<5;k++) {
        auto* Root=Part<USceneComponent>();
        if(!Borrow(Root,"Plane",Dye[k],220000.f)) FleetModel(Root,TEXT("Skybus"),Dye[k]);
        V.Prop[k]=BorrowProp(Root,"Plane");
        Root->SetRelativeScale3D(FVector(1.7));                              // they pass far away, and he has to see who it is
        Root->SetVisibility(false,true);
        V.Plane[k]=Root;
    }
    const int Silk[][2]={{0xe22418,0xffd23a},{0x1f6fe0,0xf4f6fa},{0xf59a10,0x7a2fd0},{0x18a04a,0xffe05a},{0xd62f9a,0x33c5e8},{0xf4f0e4,0xe22418}};
    for(const auto& C:Silk) {
        auto* Root=Part<USceneComponent>();
        FleetModel(Root,TEXT("Aerostat"),C[0],C[1]);
        Root->SetVisibility(false,true);
        V.Balloon.Add(Root);
    }
    // The engine of the fire brigade, and the dark doorway it comes out of.
    if(const int Model=FMath::Max(FindModel("Brandweer"),FindModel("FireVan")); Model>0) {
        BuildRig(V.Engine,Model,nullptr);
        if(V.Engine.Seat) V.Engine.Seat->SetVisibility(false,true);
        V.Engine.Root->SetVisibility(false,true);
    }
    V.Gate=Moving(nullptr,Box,0x0a0b0d,{StationX+15.6,StationY-11.9,Ground+2.9},{7.1,.06,5.7},FRotator::ZeroRotator,false);
    V.Gate->SetVisibility(false,true);
    // The Kerstman comes by himself on winter evenings: his own sleigh, with him in it.
    if(const int Model=FindModel("Arrenslee"); Model>0) {
        BuildRig(V.Santa,Model,nullptr);
        if(V.Santa.Seat) V.Santa.Seat->SetVisibility(false,true);
        V.Santa.Root->SetRelativeScale3D(FVector(1.45));                     // he has to be seen from the ground
        V.Santa.Root->SetVisibility(false,true);
        // Warm light goes along with him, on the reindeer, on himself and on the snow under him.
        V.Lamp=NewObject<UPointLightComponent>(Pawn);
        V.Lamp->SetupAttachment(Pawn->GetRootComponent()); V.Lamp->SetMobility(EComponentMobility::Movable);
        V.Lamp->IntensityUnits=ELightUnits::Candelas; V.Lamp->Intensity=0.f; V.Lamp->AttenuationRadius=3400.f; V.Lamp->CastShadows=false; V.Lamp->VolumetricScatteringIntensity=.2f;
        V.Lamp->SetLightColor(FLinearColor(1.f,.78f,.48f)); V.Lamp->RegisterComponent(); V.Lamp->SetVisibility(false);
        if(AIslandPilot::TownReady()) {
            V.Rider=Pawn->AddFolk(EFigure::Town,3,WinterX,WinterY,WinterHigh-30.,0.,0.,true);
            PlayPerson(V.Rider,TEXT("kerstman")); Pawn->Busy(V.Rider,int(IslandTown::EDo::Wave));
            auto& F=Pawn->Folk[V.Rider]; F.bDeck=F.bHeld=true; F.bFaces=false; F.Size=.001;
        }
    }
    // The circus: the director in front, two clowns, an elephant (IslandWonders.cpp), two horses, and children who dance along.
    if(!AIslandPilot::TownReady()) return;
    using IslandTown::EDo;
    const auto Join=[&](EFigure Set,int Nth,const TCHAR* Who,double Behind,double Flank,double Size,bool bClown) {
        const int Id=Pawn->AddFolk(Set,Nth,TownX-70.,TownY,Ground+.12,0.,0.,false);
        if(Set==EFigure::Town || Set==EFigure::Kids) { if(Who) PlayPerson(Id,Who); Pawn->Busy(Id,int(EDo::Wave)); }
        auto& F=Pawn->Folk[Id];
        F.Parade=Behind; F.Flank=Flank; F.bDeck=true; F.Size=.001; F.bFaces=false;
        V.Parade.Add(Id); V.Sizes.Add(Size); if(bClown) V.Clowns.Add(Id);
    };
    Join(EFigure::Town,3,TEXT("directeur"),0.,0.,1.06,false);
    Join(EFigure::Town,8,TEXT("clown"),3.4,1.15,1.,true);
    Join(EFigure::Town,13,TEXT("clownin"),3.8,-1.15,1.,true);
    V.Trunk=8.6;
    Join(EFigure::Horse,0,nullptr,14.2,.95,1.,false); Join(EFigure::Horse,1,nullptr,14.8,-.95,1.,false);
    for(int i=0;i<5;i++) Join(EFigure::Kids,i*3+1,nullptr,18.4+i*1.25,i%2?.9:-.8,1.,false);
}
