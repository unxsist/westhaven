// The building kit: real models from our own library, placed by name. Windows and
// lamps switch to the materials that wake up after dark, leaves to the ones that move in
// the wind. Everything placed marks the ground, so no tree ever grows through a house.

// Which part of a library model wears one of the game's own living materials.
UMaterialInterface* FIslandBuilder::Dressed(UStaticMesh* Mesh,int Slot,bool Nearby)
{
    UMaterialInterface* Source=Mesh->GetMaterial(Slot);
    const FString Name=Mesh->GetStaticMaterials()[Slot].MaterialSlotName.ToString();
    const bool Glass=Name.StartsWith(TEXT("glass_")) && !Name.StartsWith(TEXT("glass_water")) && !Name.StartsWith(TEXT("glass_lamp")) && !Name.StartsWith(TEXT("glass_car"));
    const bool Lamp=Name.StartsWith(TEXT("emit_")), Leaf=Name.StartsWith(TEXT("foliage_"));
    // The tall buildings: concrete and panels in light colours, and rooms behind their glass (Tools/StadArt.py).
    const FString Whole=Mesh->GetPathName();
    const bool bHouse=Whole.Contains(TEXT("/Assets/building/"));
    if(bHouse && !Glass && !Lamp && !Leaf && (Whole.Contains(TEXT("/tower_")) || Whole.Contains(TEXT("/office_")) || Whole.Contains(TEXT("/flats_")) || Whole.Contains(TEXT("/block_")) || Whole.Contains(TEXT("/building_20")))) {
        const bool Wall_=Name.StartsWith(TEXT("m_stone_concrete")) || Name.StartsWith(TEXT("m_plaster")) || Name==TEXT("m_stone_precast"), Panel=Name==TEXT("m_alu") || Name==TEXT("m_paint");
        const bool Gaudy=Name==TEXT("m_timber_clad"), Bricked=Name.StartsWith(TEXT("m_brick"));
        const TCHAR* Coat=Bricked?TEXT("/Game/Island/Stad/MI_StadToren3.MI_StadToren3"):Gaudy?TEXT("/Game/Island/Stad/MI_StadToren2.MI_StadToren2"):Panel?TEXT("/Game/Island/Stad/MI_StadToren1.MI_StadToren1"):TEXT("/Game/Island/Stad/MI_StadToren0.MI_StadToren0");
        if(Wall_ || Panel || Bricked || Gaudy) if(auto* Own=LoadObject<UMaterialInterface>(nullptr,Coat)) return Own;
    }
    // Containers in the colours of a box of blocks.
    if(Name.StartsWith(TEXT("m_box_"))) {
        const FName Key(Name);
        if(auto* Known=Wardrobe.Find(Key)) return *Known;
        if(auto* Coat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Island/Stad/MI_StadToren1.MI_StadToren1"))) {
            auto* Skin=UMaterialInstanceDynamic::Create(Coat,Pawn);
            Skin->SetScalarParameterValue(TEXT("Crate"),float(1+(Name.Len()*5+Name[Name.Len()-1]+Name[6]*3)%7));
            return Wardrobe.Add(Key,Skin);
        }
    }
    if(!Glass && !Lamp && !Leaf) return Source?Source:Color(Grey);
    const bool Tall=Glass && (Whole.Contains(TEXT("tower")) || Whole.Contains(TEXT("office")));
    const FName Key(Glass?Name+(bHouse?(Tall?TEXT("_hoog"):TEXT("_huis")):TEXT("")):(Source?Source->GetName():Name));
    if(auto* Known=Wardrobe.Find(Key)) return *Known;
    auto* Skin=UMaterialInstanceDynamic::Create(Glass && bHouse?LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Island/Stad/M_StadRaam.M_StadRaam")):MaterialNamed(Glass?TEXT("Pane"):Lamp?TEXT("Bulb"):TEXT("Leaf")),Pawn);
    FLinearColor Tint(1.f,.8f,.5f);
    if(!Source && Leaf) Tint=FLinearColor::White;
    if(Source) Source->GetVectorParameterValue(FHashedMaterialParameterInfo(TEXT("Tint")),Tint);
    if(Glass) {
        Skin->SetScalarParameterValue(TEXT("Wide"),Tall?340.f:170.f);
        Skin->SetScalarParameterValue(TEXT("High"),Tall?380.f:290.f);
        Skin->SetScalarParameterValue(TEXT("Share"),Tall?.42f:.5f);
        Skin->SetScalarParameterValue(TEXT("Power"),Tall?1.9f:2.1f);
        Skin->SetScalarParameterValue(TEXT("Mirror"),Tall?1.f:.25f);
    } else if(Lamp) {
        const bool Room=Name.Contains(TEXT("room")) || Name.Contains(TEXT("window")) || Name.Contains(TEXT("shop")) || Name.Contains(TEXT("cabin"));
        const bool Sign=Name.Contains(TEXT("neon")) || Name.Contains(TEXT("screen")) || Name.Contains(TEXT("display")) || Name.Contains(TEXT("strip"));
        // An empty white panel becomes a sea-blue poster.
        if(Name.Contains(TEXT("display"))) Tint=FLinearColor(.1f,.42f,.8f);
        Skin->SetVectorParameterValue(TEXT("Tint"),Tint);
        Skin->SetScalarParameterValue(TEXT("Day"),Room?.22f:Sign?.7f:.8f);
        Skin->SetScalarParameterValue(TEXT("Dark"),Room?2.f:Sign?3.2f:11.f);
    } else {
        UTexture* Sheet=nullptr;
        if(Source && Source->GetTextureParameterValue(FHashedMaterialParameterInfo(TEXT("BaseColor")),Sheet) && Sheet)
            Skin->SetTextureParameterValue(TEXT("BaseColor"),Sheet);
        else if(!Source) if(auto* Paints=FlowerPaints()) Skin->SetTextureParameterValue(TEXT("BaseColor"),Paints);
        Skin->SetVectorParameterValue(TEXT("Tint"),Tint);
        const bool Low=Name.Contains(TEXT("grass")) || Name.Contains(TEXT("herbs")) || Name.Contains(TEXT("reeds")) || Name.Contains(TEXT("flowers"));
        if(Low) {
            Skin->SetScalarParameterValue(TEXT("Tall"),80.f);
            Skin->SetScalarParameterValue(TEXT("Sway"),7.f);
            Skin->SetScalarParameterValue(TEXT("Flutter"),.8f);
            Skin->SetVectorParameterValue(TEXT("Fresh"),Name.Contains(TEXT("herbs")) || Name.Contains(TEXT("flowers"))?FLinearColor(1.15f,1.15f,1.05f):FLinearColor(1.04f,1.02f,.8f));
            if(Name.Contains(TEXT("herbs"))) Skin->SetScalarParameterValue(TEXT("Petals"),1.f);
        } else Skin->SetVectorParameterValue(TEXT("Fresh"),FLinearColor(1.2f,1.18f,1.f));
        if(Name.Contains(TEXT("blossom"))) Skin->SetVectorParameterValue(TEXT("Fresh"),FLinearColor(1.5f,1.35f,1.4f));
    }
    return Wardrobe.Add(Key,Skin);
}

UStaticMesh* FIslandBuilder::Library(const FString& Id)
{
    FString Group,Name;
    if(!Id.Split(TEXT("/"),&Group,&Name)) return nullptr;
    // Trees, bushes, stones and flowers are those of Tools/Land.py wherever there is one.
    if(Group==TEXT("nature")) if(auto* Own=LandMesh(Name)) return Own;
    // The flowers are our own (IslandBloom.cpp): those of the library are torn rags from close by.
    // Without a picture (-nullrhi) the engine refuses to build a mesh; then the old ones will do.
    if(Name.StartsWith(TEXT("flowers_patch_")) && FApp::CanEverRender()) {
        auto*& Own=Posies[Name.EndsWith(TEXT("b"))?1:0];
        if(!Own) Own=FlowerBed(Name.EndsWith(TEXT("b")));
        return Own;
    }
    if(Group==TEXT("stad")) {
        auto* Own=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Island/Stad/SM_Stad%s.SM_Stad%s"),*Name,*Name));
        if(!Own) UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING %s"),*Id);
        return Own;
    }
    if(Group==TEXT("gevel")) {
        auto* Own=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Island/Gevel/SM_Gevel%s.SM_Gevel%s"),*Name,*Name));
        if(!Own) UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING %s"),*Id);
        return Own;
    }
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Generated/Assets/%s/%s/SM_%s.SM_%s"),*Group,*Name,*Name,*Name));
    if(!Mesh) UE_LOG(LogTemp,Error,TEXT("WESTHAVEN_MODEL_MISSING %s"),*Id);
    return Mesh;
}

// Whoever builds the game from the public code hasn't got the library of models. Where one of our own can do its work, it stands there: turned and sized
// so that it takes the place of the other, a Step to the front or up. Null: nothing of ours looks like it, and the spot stays empty.
static UStaticMesh* StandIn(const FString& Id,FTransform& Own)
{
    struct FCover { const TCHAR* Id; const TCHAR* Path; double Turn,Size,Ahead,Up; };
    static const FCover Covers[]={
        {TEXT("prop/prop_road_lamp_led"),TEXT("Island/Stad/SM_StadLantaarn"),90.,1.35,0.,0.},{TEXT("prop/prop_road_lamp_1960"),TEXT("Island/Stad/SM_StadLantaarn"),90.,1.35,0.,0.},
        {TEXT("prop/prop_road_lamp_1930"),TEXT("Rail/SM_RailLamp"),0.,1.1,0.,0.},{TEXT("prop/prop_road_lamp_gas"),TEXT("Rail/SM_RailLamp"),0.,.8,0.,0.},
        {TEXT("building/prop_light_mast_1975_a"),TEXT("Werf/SM_WerfMast"),0.,1.45,0.,0.},{TEXT("prop/prop_air_floodlight_a"),TEXT("Werf/SM_WerfMast"),0.,1.,0.,0.},
        {TEXT("prop/prop_life_bench_a"),TEXT("Island/Stad/SM_StadBank"),0.,.9,0.,0.},{TEXT("prop/prop_life_well"),TEXT("Island/Stad/SM_StadPut"),0.,1.,0.,0.},
        {TEXT("prop/prop_life_crates"),TEXT("Island/Stad/SM_StadToyKrat"),0.,.9,0.,0.},{TEXT("prop/prop_life_trunks"),TEXT("Island/Stad/SM_StadToyKrat"),0.,.8,0.,0.},
        {TEXT("prop/prop_quay_crates_a"),TEXT("Island/Stad/SM_StadToyKrat"),0.,1.2,0.,0.},{TEXT("prop/prop_air_uld_a"),TEXT("Island/Stad/SM_StadToyKrat"),0.,1.9,0.,0.},
        {TEXT("prop/prop_life_sacks"),TEXT("Island/Stad/SM_StadToyBaal"),0.,.9,0.,.03},{TEXT("prop/prop_life_milk_churns"),TEXT("Island/Stad/SM_StadToyTon"),0.,.8,0.,0.},
        {TEXT("prop/load_drums_a"),TEXT("Island/Stad/SM_StadToyVat"),0.,1.2,0.,0.},{TEXT("prop/prop_life_cart_hay"),TEXT("Island/Dorp/SM_DorpKar"),0.,1.6,0.,0.},
        {TEXT("prop/prop_life_wagon_delivery"),TEXT("Island/Dorp/SM_DorpKar"),0.,1.6,0.,0.},{TEXT("prop/prop_town_playground_1965_a"),TEXT("Island/Stad/SM_StadSpeeltoren"),0.,1.,0.,0.},
        {TEXT("prop/prop_life_rowboat"),TEXT("Island/Stad/SM_StadVissloep2"),90.,.85,0.,0.},{TEXT("prop/prop_life_punt"),TEXT("Island/Stad/SM_StadVissloep3"),90.,1.,0.,0.},
        {TEXT("ship/ship_launch_1880_a"),TEXT("Island/Stad/SM_StadViskotter"),90.,1.7,0.,0.},{TEXT("ship/ship_narrowboat_1850_a"),TEXT("Island/Stad/SM_StadVissloep1"),90.,1.5,0.,0.},
        {TEXT("building/windmill_tower_a"),TEXT("Island/Dorp/SM_DorpMolen"),0.,1.373,3.25,0.},{TEXT("building/windmill_tower_a_sails"),TEXT("Island/Dorp/SM_DorpWieken"),0.,1.04,0.,0.},
        {TEXT("building/wind_turbine_1995_a"),TEXT("Island/Dorp/SM_DorpWindmolen"),0.,5.27,0.,0.},{TEXT("building/wind_turbine_1995_a_rotor"),TEXT("Island/Dorp/SM_DorpWindrad"),0.,12.,0.,0.},
        {TEXT("building/container_stack_1975_a"),TEXT("Werf/SM_WerfBak0"),0.,.66,0.,0.},{TEXT("building/container_stack_1975_b"),TEXT("Werf/SM_WerfBak1"),0.,.66,0.,0.},
        {TEXT("prop/prop_site_machine_1960_a"),TEXT("Werf/SM_WerfHeftruck"),90.,1.6,0.,0.},
        // The airfield: his toy planes at the size of real ones.
        {TEXT("airport/terminal_2000_a"),TEXT("Werf/SM_WerfHal"),0.,.65,0.,0.},{TEXT("airport/hangar_1960_a"),TEXT("Werf/SM_WerfBotenloods"),90.,.95,0.,0.},
        {TEXT("airport/hangar_1930_a"),TEXT("Werf/SM_WerfBotenloods"),90.,.72,0.,0.},{TEXT("airport/airport_windsock_a"),TEXT("Werf/SM_WerfWindzakMast"),0.,1.,0.,0.},
        {TEXT("aircraft/aircraft_1922_biplane_a"),TEXT("Werf/SM_WerfZoef"),90.,1.9,0.,0.},{TEXT("aircraft/aircraft_1928_trimotor_a"),TEXT("Werf/SM_WerfZoef"),90.,2.8,0.,0.},
        {TEXT("aircraft/aircraft_1933_feeder_a"),TEXT("Werf/SM_WerfZoef"),90.,2.,0.,0.},{TEXT("aircraft/aircraft_1962_commuter_a"),TEXT("Werf/SM_WerfZoef"),90.,3.6,0.,0.},
        {TEXT("prop/prop_air_fuel_a"),TEXT("Werf/SM_WerfTankwagen"),90.,1.,0.,0.},{TEXT("prop/prop_air_tug_a"),TEXT("Werf/SM_WerfTrekker"),90.,.8,0.,0.},
        {TEXT("prop/prop_air_stairs_a"),TEXT("Werf/SM_WerfTrapwagen"),90.,1.,0.,0.},
        // The little train of the sunny village: the steam engine of the great railway and a coach of it, sized to its bends.
        {TEXT("rolling/loco_mixed_1906_a"),TEXT("Rail/SM_RailStoom"),90.,.7,0.,0.},{TEXT("rolling/loco_mixed_1906_a_driver"),TEXT("Rail/SM_RailStoomWiel"),90.,.98,0.,0.},
        {TEXT("rolling/loco_mixed_1906_a_lead_wheelset"),TEXT("Rail/SM_RailLoopWiel"),90.,1.,0.,0.},{TEXT("rolling/coach_saloon_1905_a"),TEXT("Rail/SM_RailRijtuig"),90.,.8,0.,0.},
        {TEXT("rolling/coach_a_wheelset"),TEXT("Rail/SM_RailWiel"),90.,1.,0.,0.}};
    for(const FCover& Each:Covers) if(Id==Each.Id) {
        const FString Path(Each.Path); FString Dir,Name; Path.Split(TEXT("/"),&Dir,&Name,ESearchCase::CaseSensitive,ESearchDir::FromEnd);
        Own=FTransform(FRotator(0.,Each.Turn,0.),FVector(0.,Each.Ahead,Each.Up)*100.,FVector(Each.Size));
        return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/%s.%s"),Each.Path,*Name),nullptr,LOAD_NoWarn|LOAD_Quiet);
    }
    return nullptr;
}

// One instanced component per model, however often it is used.
const FIslandBuilder::FStock& FIslandBuilder::Stock(const FString& Id)
{
    if(const auto* Known=Depot.Find(Id)) return **Known;
    auto& Item=*Depot.Add(Id,MakeShared<FStock>());
    auto* Mesh=Library(Id);
    if(!Mesh) {
        Mesh=StandIn(Id,Item.Own);
        // How big the buildings of the library are is known all the same, so the plots stay what they are and one of our own comes to stand there (Centre, GevelFor).
        for(const FRoof& Roof:Roofs) if(Id==Roof.Id) for(int k=0;k<Roof.Count;k++) {
            const auto& B=Roof.Blocks[k];
            Item.Lo=k?Item.Lo.ComponentMin(FVector(B[0],B[1],0.)):FVector(B[0],B[1],0.); Item.Hi=k?Item.Hi.ComponentMax(FVector(B[2],B[3],B[4])):FVector(B[2],B[3],B[4]);
        }
        if(!Mesh) return Item;
    }
    if(Item.Hi.X<=Item.Lo.X) {
        const FBox Box=Mesh->GetBoundingBox().TransformBy(Item.Own);
        Item.Lo=Box.Min*.01; Item.Hi=Box.Max*.01;
    }
    for(const FRoof& Roof:Roofs) if(Id==Roof.Id) Item.Shape=&Roof;
    Item.Group=NewObject<UInstancedStaticMeshComponent>(Pawn);
    Item.Group->SetupAttachment(Pawn->GetRootComponent());
    Item.Group->SetMobility(EComponentMobility::Movable);
    Item.Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Item.Group->SetStaticMesh(Mesh);
    for(int i=0;i<Item.Group->GetNumMaterials();i++) Item.Group->SetMaterial(i,Dressed(Mesh,i));
    if(Id.StartsWith(TEXT("roadveh/"))) {
        // Cars and lorries come in white. Every make gets a colour of its own.
        static const int Coats[]={0x2f6fb8,0xc8452c,0xd9a520,0x3f8a52,0x7fb4c9,0x8d5a3a,0xe07a2c,0x6b4a86};
        const int Coat=Coats[(Id[Id.Len()-3]*4+Id[Id.Len()-4]+Id[Id.Len()-1]*4)%8];
        const auto& Slots=Mesh->GetStaticMaterials();
        for(int i=0;i<Slots.Num();i++) {
            const FString Slot=Slots[i].MaterialSlotName.ToString();
            if(Slot.StartsWith(TEXT("m_car_paint")) || Slot.StartsWith(TEXT("m_lorry_paint")) || Slot.StartsWith(TEXT("m_van_paint"))) Item.Group->SetMaterial(i,Shine(Slot.Contains(TEXT("paint2"))?0xf1ead6:Coat));
        }
    }
    if(Mesh->GetPathName().StartsWith(TEXT("/Game/Land/"))) for(int i=0;i<Item.Group->GetNumMaterials();i++) Item.Group->SetMaterial(i,Pawn->Living(Mesh->GetMaterial(i)));
    const bool Green=Id.StartsWith(TEXT("nature/")) && !Id.Contains(TEXT("rock")) && !Id.Contains(TEXT("haystack")) && !Id.Contains(TEXT("log_pile"));
    if(Green) {
        // Leaves move only where he can see it, and never slow the bounced light down.
        Item.Group->WorldPositionOffsetDisableDistance=6000;
        Item.Group->bAffectDistanceFieldLighting=false;
        Item.Group->ShadowCacheInvalidationBehavior=EShadowCacheInvalidationBehavior::Static;
        if(Id.Contains(TEXT("tuft")) || Id.Contains(TEXT("flowers"))) { Item.Group->SetCastShadow(false); Item.Group->SetCullDistances(14000,17000); }
    }
    if(Id.StartsWith(TEXT("stad/"))) {
        // Every copy carries the colour of its walls and which picture it shows. Only houses count for the bounced light.
        Item.Group->SetNumCustomDataFloats(2);
        const FVector Size=Item.Hi-Item.Lo;
        if(Size.X<6.5 || Size.Z<2.) {
            Item.Group->SetAffectDynamicIndirectLighting(false);
            Item.Group->bAffectDistanceFieldLighting=false;
            const double Far=FMath::Clamp(Size.GetMax()*13000.,16000.,52000.);
            Item.Group->SetCullDistances(int32(Far*.9),int32(Far));
        }
    }
    if(Id.StartsWith(TEXT("gevel/"))) Item.Group->SetNumCustomDataFloats(Id.StartsWith(TEXT("gevel/Bla")) || Id==TEXT("gevel/Bal")?4:2);     // the colour of its walls, and a spare one; a door and a ball have a colour of their own
    if(Id.StartsWith(TEXT("building/"))) Item.Group->SetNumCustomDataFloats(1);   // its colour
    Item.Group->RegisterComponent();
    return Item;
}

// A wall the simulation knows about. Its blocks follow the axes, so a turned building
// becomes a row of small ones.
void FIslandBuilder::Bulk(double X,double Y,double HalfX,double HalfY,double Yaw,double Top)
{
    const double A=FMath::DegreesToRadians(Yaw), C=FMath::Cos(A), S=FMath::Sin(A);
    if(FMath::Abs(C)<.03 || FMath::Abs(S)<.03) {
        const bool Across=FMath::Abs(C)<.03;
        Wall(X,Y,2.*(Across?HalfY:HalfX),2.*(Across?HalfX:HalfY),Top);
        return;
    }
    // Turned with the building; a hair smaller than its outline.
    Bar(X,Y,HalfX*.985,HalfY*.985,A,Top);
}

// Where something stands or lies. Bit 1 keeps trees away, bit 2 keeps grass away, bit 4 is where cars drive (no guest runs across it).
void FIslandBuilder::Mark(double X,double Y,double HalfX,double HalfY,double Yaw,uint8 Bits)
{
    constexpr double Cell=AIslandPilot::CoverCell;
    const double A=FMath::DegreesToRadians(Yaw), C=FMath::Cos(A), S=FMath::Sin(A);
    const double Ex=FMath::Abs(C)*HalfX+FMath::Abs(S)*HalfY, Ey=FMath::Abs(S)*HalfX+FMath::Abs(C)*HalfY;
    const int W=AIslandPilot::CoverW,H=AIslandPilot::CoverH;
    const int X0=FMath::Clamp(int((X-Ex)/Cell+W/2),0,W-1),X1=FMath::Clamp(int((X+Ex)/Cell+W/2)+1,0,W-1);
    const int Y0=FMath::Clamp(int((Y-Ey)/Cell+H/2),0,H-1),Y1=FMath::Clamp(int((Y+Ey)/Cell+H/2)+1,0,H-1);
    for(int j=Y0;j<=Y1;j++) for(int i=X0;i<=X1;i++) {
        const double Dx=(i+.5-W/2)*Cell-X, Dy=(j+.5-H/2)*Cell-Y;
        if(FMath::Abs(Dx*C+Dy*S)<=HalfX && FMath::Abs(Dy*C-Dx*S)<=HalfY) Pawn->Cover[j*W+i]|=Bits;
    }
}

// Street furniture from the library gives way when something drives into it.
static bool Frailty(const FString& Id,Brittle& Kind)
{
    static const struct { const TCHAR* Part; Brittle Kind; } Soft[]={
        {TEXT("life_bench"),Brittle::Bench},{TEXT("town_bikes"),Brittle::Fence},{TEXT("life_postbox"),Brittle::Bollard},{TEXT("road_bus_stop"),Brittle::Glass},
        {TEXT("town_kiosk"),Brittle::Stall},{TEXT("town_planter"),Brittle::Bollard},{TEXT("market_stall"),Brittle::Stall},{TEXT("fence_picket"),Brittle::Bench},
        {TEXT("rail_fence"),Brittle::Bench},{TEXT("garden_shed"),Brittle::Stall},{TEXT("life_crates"),Brittle::Stall},{TEXT("life_sacks"),Brittle::Hay},
        {TEXT("life_trunks"),Brittle::Stall},{TEXT("life_milk_churns"),Brittle::Sign},{TEXT("life_luggage"),Brittle::Stall},{TEXT("life_woodpile"),Brittle::Stall},
        {TEXT("life_beehives"),Brittle::Stall},{TEXT("life_water_trough"),Brittle::Stall},{TEXT("life_scarecrow"),Brittle::Hay},{TEXT("life_plough"),Brittle::Sign},
        {TEXT("life_signpost"),Brittle::Sign},{TEXT("life_cart_hay"),Brittle::Hay},{TEXT("life_wagon_delivery"),Brittle::Stall},{TEXT("crossing_barrier"),Brittle::Sign},
        {TEXT("rail_signal"),Brittle::Sign},{TEXT("haystack"),Brittle::Hay},{TEXT("air_uld"),Brittle::Barrier},{TEXT("air_cart"),Brittle::Barrier},{TEXT("windsock"),Brittle::Flag}};
    for(const auto& Each:Soft) if(Id.Contains(Each.Part)) { Kind=Each.Kind; return true; }
    return false;
}

// Put a model down with its front towards `Heading` degrees.
bool FIslandBuilder::Place(const FString& Id,const FVector& At,double Heading,double Scale,bool Stands)
{
    const FStock& Item=Stock(Id);
    if(!Item.Group) return false;
    if(bDry) return true;
    const FRotator Turn(0.,Heading-90.,0.);
    const int32 Index=Item.Group->AddInstance(Item.Own*FTransform(Turn,At*100.,FVector(Scale)));
    if(Item.Group->NumCustomDataFloats==1) Item.Group->SetCustomDataValue(Index,0,float(FMath::Abs(FMath::RoundToInt(At.X*.13)*7+FMath::RoundToInt(At.Y*.11)*5)%12));
    if(bTaking) Taken.Add({Item.Group,Index});
    const FVector Mid=Turn.RotateVector((Item.Lo+Item.Hi)*.5*Scale), Half=(Item.Hi-Item.Lo)*.5*Scale;
    const double Top=At.Z+Item.Hi.Z*Scale;
    const bool Small=Half.X<.9 && Half.Y<.9;
    if(bCity && Stands && Half.X>2. && Half.Y>2.) {
        const FVector2D Foot_=FMath::Abs(FMath::Cos(FMath::DegreesToRadians(Turn.Yaw)))>.5?FVector2D(Half.X,Half.Y):FVector2D(Half.Y,Half.X), C(At.X+Mid.X,At.Y+Mid.Y);
        Standing.Add(FBox2D(C-Foot_,C+Foot_));
    }
    Brittle Kind=Brittle::Stall;
    if(!bTaking && Frailty(Id,Kind)) {
        // One block stops whoever is too slow to knock it over.
        const double Side=FMath::Min(Half.X,Half.Y)*1.7;
        if(Stands) Wall(At.X+Mid.X,At.Y+Mid.Y,Side,Side,Top);
        Pawn->Breakable(Item.Group,Index,Kind,Stands?LastWall():-1);
        if(!Small) Mark(At.X+Mid.X,At.Y+Mid.Y,Half.X+1.2,Half.Y+1.2,Turn.Yaw,3);
        return true;
    }
    if(Stands && Item.Shape && Half.X>2.) {
        // A building is as wide as its walls and as high as each of its roofs.
        const FRoof& Roof=*Item.Shape;
        const auto Spot=[&](double X,double Y,double Z) { return At+Turn.RotateVector(FVector(X,Y,Z)*Scale); };
        double High=0.;
        const FVector Deck=Spot(Roof.Deck[0],Roof.Deck[1],Roof.Deck[2]);
        bool Flat=Roof.Deck[3]>0.f;
        for(int k=0;k<Roof.Count;k++) {
            const auto& B=Roof.Blocks[k];
            const FVector C=Spot((B[0]+B[2])*.5,(B[1]+B[3])*.5,B[4]);
            Bulk(C.X,C.Y,FMath::Max(.2,(B[2]-B[0])*.5*Scale),FMath::Max(.2,(B[3]-B[1])*.5*Scale),Turn.Yaw,C.Z);
            High=FMath::Max(High,C.Z);
            Flat&=B[4]<=Roof.Deck[2]+.5f || FMath::Abs(Roof.Deck[0]-(B[0]+B[2])*.5f)>(B[2]-B[0])*.5f || FMath::Abs(Roof.Deck[1]-(B[1]+B[3])*.5f)>(B[3]-B[1])*.5f;
        }
        if(High>At.Z+12.) {
            const auto& B=Roof.Blocks[Roof.Count-1];
            Tops.Add(Flat?FTop{Deck,Roof.Deck[3]*Scale,true}:FTop{Spot((B[0]+B[2])*.5,(B[1]+B[3])*.5,B[4]),FMath::Min(B[2]-B[0],B[3]-B[1])*.5*Scale,false});
        }
    } else if(Stands) Bulk(At.X+Mid.X,At.Y+Mid.Y,FMath::Max(.2,Half.X-.15),FMath::Max(.2,Half.Y-.15),Turn.Yaw,Top);
    if(!Small && Item.Hi.Z-Item.Lo.Z>.05) Mark(At.X+Mid.X,At.Y+Mid.Y,Half.X+1.2,Half.Y+1.2,Turn.Yaw,3);
    return true;
}
// The same model as a part of its own, for things that turn, roll or fly.
UStaticMeshComponent* FIslandBuilder::Solo(USceneComponent* Parent,const FString& Id,const FVector& At,double Heading,double Scale)
{
    FTransform Own;
    auto* Mesh=Library(Id);
    if(!Mesh) Mesh=StandIn(Id,Own);
    if(!Mesh) return nullptr;
    auto* Body=Part<UStaticMeshComponent>(Parent);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetStaticMesh(Mesh);
    for(int i=0;i<Body->GetNumMaterials();i++) Body->SetMaterial(i,Dressed(Mesh,i));
    Body->SetRelativeTransform(Own*FTransform(FRotator(0.,Heading-90.,0.),At*100.,FVector(Scale)));
    return Body;
}
FVector2D FIslandBuilder::Footprint(const FString& Id)
{
    const FStock& Item=Stock(Id);
    return FVector2D(Item.Hi.X-Item.Lo.X,Item.Hi.Y-Item.Lo.Y);
}

// A real lamp. The nearest ones light the road, the rest only glow.
void FIslandBuilder::Lantern(const FVector& At,const FLinearColor& Tint,double Power,double Size)
{
    Pawn->Lanterns.Add({At,Tint,float(Power),float(Size)});
}
// A street light from the library with its lamp. The arm reaches towards `Heading`.
void FIslandBuilder::StreetLight(double X,double Y,double Heading,int Kind,double Z)
{
    struct FPost { const TCHAR* Id; FVector Lamp; FLinearColor Tint; double Power; };
    static const FPost Posts[]={
        {TEXT("prop/prop_road_lamp_led"),FVector::ZeroVector,FLinearColor(.95f,.95f,1.f),620.},
        {TEXT("prop/prop_road_lamp_1960"),FVector::ZeroVector,FLinearColor(1.f,.7f,.36f),560.},
        {TEXT("prop/prop_road_lamp_1930"),FVector::ZeroVector,FLinearColor(1.f,.78f,.5f),460.},
        {TEXT("prop/prop_road_lamp_gas"),FVector::ZeroVector,FLinearColor(1.f,.72f,.4f),400.}};
    const FPost& Post=Posts[FMath::Clamp(Kind,0,3)];
    if(bDry) return;
    // Never in the road itself: then it steps back to the kerb, away from where it shines.
    const double Back=FMath::DegreesToRadians(Heading);
    for(int k=0;k<16 && OnRoad(X,Y);k++) { X-=FMath::Cos(Back)*.5; Y-=FMath::Sin(Back)*.5; }
    if(Z<0.) Z=Terrain(X,Y);
    const FStock& Item=Stock(Post.Id);
    if(!Item.Group) return;
    // The lamp hangs at the far end of the arm, just under the top.
    const FVector Head=FRotator(0.,Heading-90.,0.).RotateVector(FVector((Item.Lo.X+Item.Hi.X)*.5,Item.Hi.Y*.86,Item.Hi.Z-.35));
    Weak(Brittle::Lamp,[&]{ Place(Post.Id,{X,Y,Z},Heading,1.,false); Lantern(FVector(X,Y,Z)+Head,Post.Tint,Post.Power,.42); Festoon(X,Y,Z,Heading,Item.Hi.Z); });
}

// Trees and bushes wait until everything stands. Then each one that still has room gets
// the kind that belongs there: spruces up high, willows by the lakes, cactus in the red country.
void FIslandBuilder::Canopy()
{
    struct FKind { const TCHAR* Id; double Tall; };
    static const FKind Kinds[]={
        {TEXT("tree_oak_a"),15.2},{TEXT("tree_oak_b"),16.},{TEXT("tree_oak_c"),17.1},{TEXT("tree_beech_a"),18.6},{TEXT("tree_lime_a"),20.1},{TEXT("tree_lime_b"),20.9},
        {TEXT("tree_birch_a"),16.9},{TEXT("tree_birch_b"),17.3},{TEXT("tree_poplar_a"),21.3},{TEXT("tree_poplar_b"),21.6},
        {TEXT("tree_willow_a"),11.1},{TEXT("tree_willow_b"),12.1},{TEXT("tree_apple_a"),5.4},{TEXT("tree_apple_b"),5.9},
        {TEXT("tree_spruce_a"),22.4},{TEXT("tree_spruce_b"),22.9},{TEXT("tree_spruce_c"),18.5},{TEXT("tree_pine_a"),19.2},
        // Others may count on the numbers above: new kinds only at the end.
        {TEXT("tree_oak_d"),13.4},{TEXT("tree_beech_b"),16.5},{TEXT("tree_plane_a"),14.},{TEXT("tree_birch_c"),12.5},{TEXT("tree_maple_a"),13.6},{TEXT("tree_maple_b"),12.2},{TEXT("tree_cherry_a"),8.2},
        {TEXT("tree_spruce_d"),11.},{TEXT("tree_pine_b"),16.4}};
    const bool bOwn=AIslandPilot::LandModel(TEXT("tree_oak_d_wood"))!=nullptr;
    TMap<FString,TArray<FTransform>> Beds;
    int Grown=0;
    const auto Grow=[&](const FString& Id,const FTransform& Where) { return Beds.FindOrAdd(Id).Add(Where); };
    // Every tree goes down when a car means it. Its parts are known once all beds are filled.
    struct FTimber { FString Id; int32 Wood,Leaves,Bloom; int Block; bool bBig; };
    TArray<FTimber> Timber;
    Timber.Reserve(Saplings.Num());
    for(const FSapling& S:Saplings) {
        if(!S.bPaved && (Pawn->GroundAt(S.X,S.Y)&1)) continue;
        if(TrackDistance(S.X,S.Y)<TrackWidth*.5+6.) continue;      // no trunk right behind the kerb of the racetrack: whoever takes the bend too wide finds grass
        // On a slope the lowest side of the foot counts, or it would stand on air there.
        double Z=Drawn(S.X,S.Y);
        for(double Dx:{-.45,.45}) for(double Dy:{-.45,.45}) Z=FMath::Min(Z,Drawn(S.X+Dx,S.Y+Dy));
        const uint32 Dice=HashCombine(GetTypeHash(int(S.X*7.)),GetTypeHash(int(S.Y*13.)));
        const double Luck=(Dice%1000)*.001, Luck2=((Dice>>11)%1000)*.001;
        const FRotator Turn(0.,S.Turn,0.);
        const double Dry=Desert(S.X,S.Y);
        if(Dry>.45) {
            // Few things grow in the red country.
            if(Luck<.075) Cactus(S.X,S.Y,Z,.8+Luck2*.9,S.Turn);
            else if(bOwn && Luck<.3) {
                if(Luck<.17) Grow(TEXT("nature/agave_a"),FTransform(Turn,Point(S.X,S.Y,Z-.05),FVector(1.1+Luck2*.9)));
                else if(Luck<.24) Grow(TEXT("nature/tumble_a"),FTransform(Turn,Point(S.X,S.Y,Z-.04),FVector(.8+Luck2*.5)));
                else { Grow(TEXT("nature/tree_bare_a_wood"),FTransform(Turn,Point(S.X,S.Y,Z-.1),FVector(.8+Luck2*.5))); if(S.Collider) Wall(S.X,S.Y,.5,.5,Z+3.); }
            }
            else if(Luck<.3) { Grow(Luck<.2?TEXT("nature/bush_b_wood"):TEXT("nature/bush_a_wood"),FTransform(Turn,Point(S.X,S.Y,Z-.1),FVector(.5+Luck2*.5))); }
            else if(Luck<.52) {
                const double Big=.5+Luck2*Luck2*2.4;
                Grow(bOwn?Luck<.38?TEXT("nature/stone_boulder_b"):Luck<.45?TEXT("nature/stone_boulder_c"):TEXT("nature/stone_boulder_d"):Luck<.38?TEXT("nature/rock_c"):Luck<.45?TEXT("nature/rock_c2"):TEXT("nature/rock_b"),FTransform(Turn,Point(S.X,S.Y,Z-.3),FVector(Big)));
                Hard(S.X,S.Y,Z-.3,Big);
            }
            continue;
        }
        int Pick;
        const double Frost=Snowfield(S.X,S.Y,Z), High=FMath::SmoothStep(70.,150.,Z+60.*(Luck-.5));
        double Shore=9.;
        for(const Lake& L:Lakes) if(FMath::Abs(S.X-L.x)<L.rx+300. && FMath::Abs(S.Y-L.y)<L.ry+300.) Shore=1.+FMath::Max(0.,shape::Shore(S.X,S.Y))/520.;
        if(const double Stream=shape::Stream(S.X,S.Y);Stream<4.5) Shore=FMath::Min(Shore,1.05);
        const double Patch=FMath::PerlinNoise2D(FVector2D(S.X,S.Y)*.0031)+.25*(Luck-.5);
        const bool NorthWest=S.X<-1150. && S.Y>700.;
        if(Frost>.3 || High>.5 || (NorthWest && Patch>-.12)) Pick=Luck2<.12?17:14+int(Luck2*13.)%3;
        else if(Shore<1.2 && Z<4.4 && Luck<.5) Pick=10+(Luck2>.5);
        else if(S.H<7.6 && Luck<.5) Pick=12+(Luck2>.5);
        else if(Patch>.22) Pick=6+(Luck2>.5);
        else if(Patch<-.28) Pick=Luck<.4?17:8+(Luck2>.5);
        else Pick=int(Luck2*5.99);
        if(bOwn && S.Kind<0) {
            // Some of every kind are younger or grew otherwise; and here and there stands a wood in its autumn colours.
            const uint32 Other=(Dice>>5)%10;
            const double Gold=FMath::PerlinNoise2D(FVector2D(S.X+4000.,S.Y)*.0052);
            if(Pick<=5 && Gold>.30) Pick=Other<6?22:23;
            else if(Pick<=5 && S.H<9. && Other<3) Pick=24;
            else if(Pick<=5 && Other<3) Pick=18+int(Other);
            else if((Pick==6 || Pick==7) && Other<4) Pick=21;
            else if(Pick>=14 && Pick<=16 && (S.H<10. || Other<2)) Pick=25;
            else if(Pick==17 && Other<5) Pick=26;
        }
        if(S.Kind>=0) Pick=S.Kind;
        const double Size=FMath::Clamp(S.H*1.16/Kinds[Pick].Tall,.42,1.3)*((Pick>=14 && Pick<18) || Pick>24?1.08:1.);
        const FTransform Where(Turn,Point(S.X,S.Y,Z-.12),FVector(Size,Size,Size*(.92+.16*Luck)));
        const FString Id=FString(TEXT("nature/"))+Kinds[Pick].Id;
        FTimber New{Id,Grow(Id+TEXT("_wood"),Where),Grow(Id+TEXT("_foliage"),Where),-1,-1,Kinds[Pick].Tall*Size>12.};
        if((Pick>=12 && Pick<14) || Pick==24) New.Bloom=Grow(Id+TEXT("_blossom"),Where);
        if(S.Collider) { Wall(S.X,S.Y,.5,.5,Z+Kinds[Pick].Tall*Size*.5); New.Block=LastWall(); }
        Timber.Add(New);
        Stems.Add({S.X,S.Y,Kinds[Pick].Tall*Size});
        Grown++;
    }
    TMap<FString,int32> Roots;
    for(auto& Bed:Beds) if(auto* Group=Stock(Bed.Key).Group) {
        Roots.Add(Bed.Key,Group->GetInstanceCount());
        Group->AddInstances(Bed.Value,false,false);
    }
    for(const FTimber& T:Timber) {
        int Id=-1;
        const auto Join=[&](const TCHAR* Half,int32 Nth) {
            const FString Name=T.Id+Half;
            const int32* Root=Nth<0?nullptr:Roots.Find(Name);
            if(Root) Id=Pawn->Breakable(Stock(Name).Group,*Root+Nth,T.bBig?Brittle::Oak:Brittle::Tree,Id<0?T.Block:-1,-1,Id);
        };
        Join(TEXT("_wood"),T.Wood); Join(TEXT("_foliage"),T.Leaves); Join(TEXT("_blossom"),T.Bloom);
    }
    // Palms, rocks and tufts that were put down one by one.
    for(const FSeed& Seed:Seeds) {
        if(Seed.bWild && (Pawn->GroundAt(Seed.At.X,Seed.At.Y)&1)) continue;
        // They were put down on the land as it is meant; they grow on the land as it is drawn.
        FSeed Here=Seed;
        const double Land=Terrain(Here.At.X,Here.At.Y);
        if(FMath::Abs(Here.At.Z-Land)<1.2) Here.At.Z+=Drawn(Here.At.X,Here.At.Y)-Land;
        Plant(Here);
    }
    UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_TREES %d of %d, %d other plants, %d lanterns"),Grown,Saplings.Num(),Seeds.Num(),Pawn->Lanterns.Num());
    Saplings.Empty(); Seeds.Empty();
}

// The grass and flowers that travel with him (IslandGrowth.cpp).
void FIslandBuilder::Meadow()
{
    // The picture of the land first: everything that grows looks at it.
    Pawn->MapLand(Stems);
    Pawn->HearWoods(Stems);           // his ears know the woods (IslandHearing.cpp)
    Pawn->Growth.Z=MoveTemp(LandZ); Pawn->Growth.Fine=MoveTemp(LandFine); Pawn->Growth.Cut=MoveTemp(LandCut);
    Pawn->Growth.NX=LandNX; Pawn->Growth.NY=LandNY; Pawn->Growth.Row=LandRow;
    Pawn->StartGrowth();
}

void FIslandBuilder::Cactus(double X,double Y,double Z,double Size,double Turn)
{
    constexpr int Green=0x4f7a3a;
    const FRotator Way(0.,Turn,0.);
    Wall(X,Y,.7*Size,.7*Size,Z+5.*Size);
    Weak(Brittle::Tree,[&]{
    if(Library(TEXT("nature/cactus_a"))) {
        const FString Id=Size>1.15?TEXT("nature/cactus_a"):TEXT("nature/cactus_b");
        auto* Group=Stock(Id).Group; Taken.Add({Group,Group->AddInstance(FTransform(Way,Point(X,Y,Z-.05),FVector(Size*(Size>1.15?.95:1.25))))});
        return;
    }
    const auto Limb=[&](FVector From,FVector To,double Wide) {
        const FVector A=FVector(X,Y,Z)+Way.RotateVector(From*Size), B=FVector(X,Y,Z)+Way.RotateVector(To*Size), D=B-A;
        Put(Cylinder,Green,(A+B)*.5,{Wide*Size,Wide*Size,D.Size()},FRotationMatrix::MakeFromZ(D).Rotator());
        Put(Sphere,Green,B,FVector(Wide*Size));
    };
    Limb({0.,0.,-.3},{0.,0.,5.2},.72);
    Limb({0.,0.,2.2},{1.35,0.,2.5},.46); Limb({1.35,0.,2.5},{1.4,0.,4.1},.46);
    if(Size>1.15) { Limb({0.,0.,2.9},{-1.2,0.,3.1},.42); Limb({-1.2,0.,3.1},{-1.25,0.,4.4},.42); }
    },LastWall());
}

// A road over any ground, along points that already lie on it.
void FIslandBuilder::Lay(const TArray<FVector>& Path,double Width,int Tint,bool Lines)
{
    for(int i=0;i+1<Path.Num();i++) {
        const FVector A=Path[i],B=Path[i+1],D=(B-A).GetSafeNormal();
        if(Lines && i%2==0) Beam(A+D*.1+FVector(0.,0.,.07),A+(B-A)*.6+FVector(0.,0.,.07),.2,0xd4ac62,.027);
    }
    Pave(Path,Width,Tint,.06,Lines?Width*.5-.6:0.,0xd1ccbb);
}

void FIslandBuilder::Pave(const TArray<FVector>& Path,double Width,int Tint,double Top,double Line,int LineTint,double Depth,const double* Skew)
{
    const int Num=Path.Num();
    if(Num<2) return;
    const bool Round=FVector::DistSquared(Path[0],Path.Last())<.01;
    const bool Driven=Tint==Road || Tint==Runway || Tint==Dirt;
    for(int i=0;i+1<Num;i++) {
        // What the wheels feel, where nothing grows and what the land stays under: the same as a box of road.
        const FVector Way=(Path[i+1]-Path[i]).GetSafeNormal(), A=Path[i]-Way*(Skew && !i?FMath::Max(Skew[0],Skew[1]):0.), B=Path[i+1]+Way*(Skew && i+2==Num?FMath::Max(Skew[2],Skew[3]):0.);
        const FVector D=B-A, Mid=(A+B)*.5+FVector(0.,0.,Top-Depth*.5), Size(D.Size()+.6,Width,Depth);
        Pawn->RoadDeck.Add(Mid,Size,D.Rotation());
        if(Driven) { Ways.Add(Mid,Size,D.Rotation()); Mark(Mid.X,Mid.Y,Size.X*.5,Width*.5,D.Rotation().Yaw,4); }
        Mark(Mid.X,Mid.Y,Size.X*.5+1.6,Width*.5+1.6,D.Rotation().Yaw,3);
        if(Path[i].Z<Terrain(Path[i].X,Path[i].Y)+1.5) Floors.Add({Mid,Size,D.Rotation(),true,Tint});
    }
    UMaterialInterface* Skin=Finishes.FindRef(Tint);
    if(!Skin) Skin=Color(Tint,true,true);
    struct FSide { double Off,Z; int Face; };
    const double H=Width*.5;
    const FSide Profile[]={{-H,-Depth,-1},{-H,0.,-1},{-H,0.,0},{H,0.,0},{H,0.,1},{H,-Depth,1}};
    constexpr int Chunk=48;
    double Run=0.;
    for(int From=0;From+1<Num;From+=Chunk) {
        const int To=FMath::Min(Num-1,From+Chunk);
        TArray<FVector> Pt,Nm,LinePt,LineNm; TArray<int32> Id,LineId; TArray<FVector2D> Uv,LineUv; TArray<FProcMeshTangent> Tg,LineTg;
        for(int i=From;i<=To;i++) {
            const FVector In=i>0?Path[i]-Path[i-1]:Round?Path[Num-1]-Path[Num-2]:Path[1]-Path[0];
            const FVector Out=i+1<Num?Path[i+1]-Path[i]:Round?Path[1]-Path[0]:In;
            const FVector Along=(In.GetSafeNormal()+Out.GetSafeNormal()).GetSafeNormal();
            const FVector Side=FVector(-Along.Y,Along.X,0.).GetSafeNormal(), Up=FVector::CrossProduct(Along,Side).GetSafeNormal();
            if(i>From) Run+=In.Size();
            const FVector At=Path[i]+FVector(0.,0.,Top);
            const double* Askew=!Skew?nullptr:i==0?Skew:i==Num-1?Skew+2:nullptr;
            const auto On=[&](double Off) { return Askew?Along*((i?1.:-1.)*FMath::Lerp(Askew[0],Askew[1],(Off+H)/Width)):FVector::ZeroVector; };
            for(const FSide& S:Profile) {
                Pt.Add((At+Side*S.Off+On(S.Off)+FVector(0.,0.,S.Z))*100.); Nm.Add(S.Face?Side*double(S.Face):Up);
                Uv.Add({Run/6.6,S.Off/6.6}); Tg.Emplace(Along,false);
            }
            if(i>From) for(int k:{0,2,4}) { const int A=Pt.Num()-6+k; Id.Append({A-6,A-5,A+1,A-6,A+1,A}); }
            if(Line<=0.) continue;
            for(double S:{-1.,1.}) for(double E:{-1.,1.}) {
                LinePt.Add((At+Side*(S*Line+E*.08)+On(S*Line)+Up*.012)*100.); LineNm.Add(Up); LineUv.Add({Run/6.6,E}); LineTg.Emplace(Along,false);
            }
            if(i>From) for(int k:{0,2}) { const int A=LinePt.Num()-4+k; LineId.Append({A-4,A-3,A+1,A-4,A+1,A}); }
        }
        auto* Strip=Part<UProceduralMeshComponent>();
        Strip->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Strip->SetCastShadow(false);
        Strip->CreateMeshSection_LinearColor(0,Pt,Id,Nm,Uv,TArray<FLinearColor>(),Tg,false,false);
        Strip->SetMaterial(0,Skin);
        if(Line>0.) {
            Strip->CreateMeshSection_LinearColor(1,LinePt,LineId,LineNm,LineUv,TArray<FLinearColor>(),LineTg,false,false);
            Strip->SetMaterial(1,Color(LineTint,true,true));
        }
    }
}
