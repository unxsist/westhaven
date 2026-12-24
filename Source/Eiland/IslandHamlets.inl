// The hamlets of the islands without a city (IslandHamlets.h says what stands where): the houses come out of the same table as those of the cities, and between
// them lie the stones, boards, shells and round wood of their paths, with a lantern now and then. On every square stands something that answers
// (IslandHamletSpel.h); what moves and sounds there is in IslandHamletShow.cpp. `-GehuchtKaal`: without them, to measure what they cost.
void FIslandBuilder::Hamlets()
{
    namespace hm=island::hamlet;
    static const bool bBare=FParse::Param(FCommandLine::Get(),TEXT("GehuchtKaal"));
    if(bBare) return;
    auto& G=Pawn->Game;
    for(const hm::House& Each:hm::Houses()) {
        // A house under half a metre of snow has a sister with a roof of grass, for where no snow lies (Tools/gevel/verre.py: zomers).
        const char* Model=Each.model;
        if(!FCStringAnsi::Strncmp(Model,"gevel/Sneeuw",12) && Each.z<Snowline(Each.x,Each.y)+20. && Stock(TEXT("gevel/Gras1")).Group && Stock(TEXT("gevel/Gras2")).Group) Model=Model[12]=='1'?"gevel/Gras1":"gevel/Gras2";
        Gevel(Model,{Each.x,Each.y},Each.yaw,Each.z,Each.hue);
        // No grass and no trees under it. (A house on legs in the water needs neither.)
        const double U=(Each.x0+Each.x1)*.5,V=(Each.y0+Each.y1)*.5,Ox=FMath::Cos(Each.yaw),Oy=FMath::Sin(Each.yaw);
        Mark(Each.x+Oy*U+Ox*V,Each.y-Ox*U+Oy*V,(Each.y1-Each.y0)*.5+.6,(Each.x1-Each.x0)*.5+.6,FMath::RadiansToDegrees(Each.yaw),3);
    }
    for(const hm::Tread& Each:hm::Treads()) Mark(Each.x,Each.y,.7,.7,0.,3);
    for(const hm::Place& Each:hm::Places()) Mark(Each.x,Each.y,4.6,4.6,0.,1);                       // room on the square; the grass may stay
    hm::Solid(G.walls);
    for(const hm::Lamp& Each:hm::Lamps()) { Block Post{Each.x,Each.y,.12,.12,Each.z+1.5}; G.walls.push_back(Post); }
    if(bDry) return;
    // ---- The paths.
    static const TCHAR* const Wear[5][3]={{TEXT("gevel/TegelA"),TEXT("gevel/TegelB"),TEXT("gevel/TegelC")},{TEXT("gevel/PadPlank"),TEXT("gevel/PadPlank"),TEXT("gevel/PadPlank")},{TEXT("gevel/PadSchelp"),TEXT("gevel/PadSchelp"),TEXT("gevel/PadSchelp")},
        {TEXT("gevel/PadSneeuw"),TEXT("gevel/PadSneeuw"),TEXT("gevel/PadSneeuw")},{TEXT("gevel/PadHout"),TEXT("gevel/PadHout"),TEXT("gevel/PadHout")}};
    const auto Lay=[&](const TCHAR* Id,const FTransform& At,float Cull,bool bShadow) {
        const FStock& Item=Stock(Id); if(!Item.Group) return;
        if(!Item.Group->GetInstanceCount()) { Item.Group->SetCullDistances(int32(Cull*80.f),int32(Cull*100.f)); Item.Group->SetCastShadow(bShadow); Item.Group->bAffectDistanceFieldLighting=false; }
        Item.Group->AddInstance(At); };
    int Nth=0;
    for(const hm::Tread& Each:hm::Treads()) {
        const int Look=FMath::Clamp(Each.look,0,4); const bool bBoard=Look==1; Nth++;
        const FVector Up=FVector(Drawn(Each.x-.5,Each.y)-Drawn(Each.x+.5,Each.y),Drawn(Each.x,Each.y-.5)-Drawn(Each.x,Each.y+.5),1.).GetSafeNormal();
        // A board and a disc of wood are as long as they are; only stone, shells and snow differ in size.
        const double Big=bBoard?1.:Look==4?.80+.22*(Each.size-.86)/.30:Each.size;
        Lay(Wear[Look][Nth%3],FTransform(FQuat::FindBetweenNormals(FVector::UpVector,Up)*FQuat(FVector::UpVector,Each.yaw),FVector(Each.x,Each.y,Drawn(Each.x,Each.y)-(Look==3?.02:.01))*100.,FVector(Big,Big,1.)),130.f,false);
    }
    // ---- Their lanterns, each kind with a light of its own.
    static const struct { double Out,Up,Glow; FLinearColor Tint; double Power,Size; } Light[5]={{0.,1.05,.78,{1.f,.72f,.40f},300.,.3},{.28,1.55,1.02,{1.f,.80f,.52f},300.,.35},{0.,1.85,1.60,{1.f,.58f,.24f},330.,.3},{0.,.35,.26,{1.f,.74f,.44f},260.,.4},{0.,1.25,.78,{1.f,.84f,.44f},280.,.4}};
    for(const hm::Lamp& Each:hm::Lamps()) {
        const int Look=FMath::Clamp(Each.look,0,4); const auto& L=Light[Look]; const double Z=Drawn(Each.x,Each.y);
        Lay(*FString::Printf(TEXT("gevel/Licht%d"),Look),FTransform(FRotator(0.,FMath::RadiansToDegrees(Each.yaw)-90.,0.),FVector(Each.x,Each.y,Z)*100.),260.f,true);
        // The light itself hangs higher, or it would burn a white spot on the ground; what glows is the lamp he sees. (One ball for both hung in the air over a metre above every toadstool.)
        const FVector Spot(Each.x+FMath::Cos(Each.yaw)*L.Out,Each.y+FMath::Sin(Each.yaw)*L.Out,Z);
        Lantern(Spot+FVector(0.,0.,L.Up+.9),L.Tint,L.Power,-1.); Lantern(Spot+FVector(0.,0.,L.Glow),L.Tint,0.,L.Size);
    }
    // ---- What stands on the squares. What does not move is one copy in a batch, what does is another one that the game lifts, turns and squeezes.
    auto& Life=Pawn->Hamlets; const auto All=hm::Plays(); Life.Toys.SetNum(int32(All.size()));
    static const FLinearColor Bow[12]={{.86f,.05f,.03f},{.90f,.13f,.02f},{.93f,.28f,.02f},{.95f,.50f,.02f},{.55f,.62f,.03f},{.10f,.50f,.07f},{.03f,.46f,.28f},{.03f,.42f,.55f},{.03f,.19f,.68f},{.13f,.07f,.62f},{.36f,.06f,.58f},{.72f,.07f,.38f}};
    for(int32 K=0;K<Life.Toys.Num();K++) {
        const hm::Play& P=All[size_t(K)]; auto& T=Life.Toys[K]; const double Turned=FMath::RadiansToDegrees(P.yaw)-(P.kind==hm::Toy::Seesaw?0.:90.);
        const FQuat Q(FRotator(0.,Turned,0.)); const FVector Foot(P.x,P.y,P.z);
        const auto Stand=[&](const TCHAR* Id) { Lay(Id,FTransform(Q,Foot*100.,FVector(P.size)),240.f,true); };
        const auto Hang=[&](const TCHAR* Id,const FVector& Pivot) {
            const FStock& Item=Stock(Id); if(!Item.Group) return;
            if(!Item.Group->GetInstanceCount()) { Item.Group->SetCullDistances(19000,24000); Item.Group->SetHasPerInstancePrevTransforms(true); Item.Group->bAffectDistanceFieldLighting=false; if(P.kind==hm::Toy::Key || P.kind==hm::Toy::Tulip || P.kind==hm::Toy::Buoy) Item.Group->SetNumCustomDataFloats(3); }
            T.Body=Item.Group; T.Rest=FTransform(Q,(Foot+Q.RotateVector(Pivot)*P.size)*100.,FVector(P.size)); T.Index=Item.Group->AddInstance(T.Rest);
            const FLinearColor C=Bow[(P.note%12+12)%12];                 // the same tone has the same colour everywhere
            if(Item.Group->NumCustomDataFloats>=3) { Item.Group->SetCustomDataValue(T.Index,0,C.R); Item.Group->SetCustomDataValue(T.Index,1,C.G); Item.Group->SetCustomDataValue(T.Index,2,C.B); } };
        switch(P.kind) {
        case hm::Toy::Drum: Hang(TEXT("gevel/Trommel"),FVector::ZeroVector); break;
        case hm::Toy::Mushroom: Hang(TEXT("gevel/Paddo"),FVector::ZeroVector); break;
        case hm::Toy::Jelly: Hang(TEXT("gevel/Pudding"),FVector::ZeroVector); break;
        case hm::Toy::Gong: Stand(TEXT("gevel/Gongrek")); Hang(TEXT("gevel/Gong"),{0.,0.,2.60}); break;
        case hm::Toy::Horn: Hang(TEXT("gevel/Alphoorn"),FVector::ZeroVector); break;
        case hm::Toy::Honk: Hang(TEXT("gevel/Toeter"),FVector::ZeroVector); break;
        case hm::Toy::Shell: Hang(TEXT("gevel/Schelphoorn"),FVector::ZeroVector); break;
        case hm::Toy::Buoy: Stand(TEXT("gevel/Boeirek")); Hang(TEXT("gevel/Boei"),{0.,.55,2.05}); break;
        case hm::Toy::Ice: Hang(TEXT("gevel/Pijp"),FVector::ZeroVector); break;
        case hm::Toy::Key: Hang(TEXT("gevel/Klankplank"),FVector::ZeroVector); break;
        case hm::Toy::Tulip: Stand(TEXT("gevel/Tulpsteel")); Hang(TEXT("gevel/Tulpkop"),{0.,0.,1.55}); break;
        case hm::Toy::Wheel: Stand(TEXT("gevel/Molenrek")); Hang(TEXT("gevel/Molen"),{0.,0.,1.05}); break;
        case hm::Toy::Seesaw: Stand(TEXT("gevel/Wipvoet")); Hang(TEXT("gevel/Wip"),{0.,0.,.66}); break;
        case hm::Toy::Pump: Stand(TEXT("gevel/Pomp")); Hang(TEXT("gevel/Zwengel"),{0.,-.16,1.20}); break;
        case hm::Toy::Fire: Stand(TEXT("gevel/Vuurkuil")); Lantern({P.x,P.y,P.z+3.2},FLinearColor(1.f,.52f,.20f),620.,-1.); Lantern({P.x,P.y,P.z+.62},FLinearColor(1.f,.52f,.20f),0.,.6); break;
        case hm::Toy::Jar: Hang(TEXT("gevel/Kruikje"),FVector::ZeroVector); break;
        case hm::Toy::Swing: {
            // The seats belong to the swings of the city: he sits down on them in the same way, and so does a friend.
            Stand(TEXT("gevel/Schommelrek")); const double Heading=FMath::RadiansToDegrees(P.yaw); const FVector2D Face(FMath::Cos(P.yaw),FMath::Sin(P.yaw)),Aside(Face.Y,-Face.X);
            for(double E:{-1.,1.}) {
                const FVector2D S=FVector2D(P.x,P.y)+Aside*E; auto* Seat=Solo(nullptr,TEXT("stad/Zitje"),{S.X,S.Y,P.z+2.36},Heading); if(!Seat) continue;
                Seat->SetCullDistance(12000.f); auto& New=Pawn->Town.Swings.AddDefaulted_GetRef(); New.Seat=Seat; New.At=FVector(S.X,S.Y,P.z); New.Yaw=Heading-90.; New.Speed=E>0.?1.4:0.;
                const FVector2D B=S-Face*1.2,F=S+Face*1.2;
                G.chutes.push_back(Chute{"schommel",{{B.X,B.Y,P.z+.6},{S.X,S.Y,P.z+2.36},{F.X,F.Y,P.z+.6}},{0.,1.,2.},1.,false,true,true});
            }
            break; }
        case hm::Toy::Count: break;
        }
    }
    // What the seesaw is started with: a melon that falls on the other end.
    Life.Melon=Solo(nullptr,TEXT("gevel/Bal"),{0.,0.,-90.},90.); if(Life.Melon) { Life.Melon->SetVisibility(false); Life.Melon->SetCullDistance(9000.f); for(int C=0;C<3;C++) Life.Melon->SetCustomPrimitiveDataFloat(C,C==1?.34f:.05f); }
    UE_LOG(LogTemp,Display,TEXT("GEHUCHTEN %d places, %d houses, %d stones, %d lanterns, %d things to play with"),int(hm::Places().size()),int(hm::Houses().size()),int(hm::Treads().size()),int(hm::Lamps().size()),Life.Toys.Num());
}
