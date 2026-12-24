// The great buildings of the island. The parts come from Tools/plek (/Game/Plek); what moves in them is in IslandPlek.cpp.
// First the stadium: stands of pieces of ten metres with seats and supporters, a roof on white trusses, glass towers in the
// corners round the feet of the floodlights, and the front he drives through.
namespace plekkit
{
// A frame of its own: x along a front, y away from whoever looks at it.
struct FFront
{
    double X,Y,Yaw;
    FVector At(double Along,double Deep,double Z) const { const double A=FMath::DegreesToRadians(Yaw),C=FMath::Cos(A),S=FMath::Sin(A); return FVector(X+Along*C-Deep*S,Y+Along*S+Deep*C,Z); }
};
constexpr const TCHAR* Kit=TEXT("Plek");
}

// One more of a part that stands there often.
void FIslandBuilder::Plek(const TCHAR* Name,const FVector& At,double Heading,const FVector& Size,float Cull,bool bShadow)
{
    UInstancedStaticMeshComponent*& Row=PlekRows.FindOrAdd(Name);
    if(!Row) { Row=KitRow(plekkit::Kit,Name,Cull); if(Row) Row->SetCastShadow(bShadow); }
    if(Row) Row->AddInstance(FTransform(FRotator(0.,Heading,0.),At*100.,Size));
}

UMaterialInstanceDynamic* FIslandBuilder::PlekSkin(UPrimitiveComponent* Of,const TCHAR* Slot)
{
    const int Index=Of?Of->GetMaterialIndex(Slot):-1;
    return Index>=0?Of->CreateDynamicMaterialInstance(Index):nullptr;
}

void FIslandBuilder::Stadium()
{
    using namespace plekkit;
    constexpr double Front6=41.5;
    // The palms and trees that are planted after this keep the dice they always had.
    for(int i=0;i<1144;i++) Random.FRand();
    const double X=PitchX, G=Ground;
    Put(Box,plekveld::Pitch,{X,0.,2.98},{134.,84.,.36});
    Mark(X,0.,84.,68.,0.,3);
    auto& Show=Pawn->Plek;

    // ---- What stops him: where the walls of the stands always were.
    const bool bHall=StadiumHall();                                     // the north stand has a tunnel through it (IslandStadionBouw.inl)
    for(double S:{-1.,1.}) {
        if(S>0. || !bHall) { Wall(X,S*53.,130.,22.,G+5.); Wall(X,S*53.,130.,23.,24.); }
        Wall(X-71.,S*27.,15.,32.,22.);
        for(double T:{-1.,1.}) {
            Wall(X+T*69.,S*54.,1.,1.,49.);
            Wall(X+T*69.,S*54.,10.6,10.6,G+15.5);
            Wall(X+T*72.,S*46.4,14.8,4.8,G+3.2);
        }
    }
    Wall(X+72.,0.,15.,88.,24.);

    // ---- The seats, for the supporters below.
    TArray<FSeat> Seats; Seats.Reserve(11000);
    const auto Long=[&](const FFront& F,double Along) {
        for(int i=0;i<20;i++) {
            const bool Up=i>9; const int n=i%10;
            const double Deep=(Up?10.6:1.4)+n*.95+.42, Z=G+(Up?7.9+n*.62:.75+n*.45);
            for(int k=0;k<14;k++) Seats.Add({F.At(Along-3.49+k*.62,Deep,Z),F.Yaw,false});
        }
    };
    const auto Bank=[&](const FFront& F,double Along,double Thin) {
        for(int i=0;i<13;i++) for(int k=0;k<15;k++) Seats.Add({F.At(Along+(-4.+k*.63)*Thin,1.4+i*.95+.42,G+.75+i*.52),F.Yaw,true});
    };

    // ---- The long sides.
    for(double S:{1.,-1.}) {
        const FFront F{X,S*41.5,S>0.?0.:180.};
        for(int j=-6;j<=6;j++) {
            const bool bGap=bHall && S<0. && j==0;
            if(!bGap) Plek(FMath::Abs(j)%2?TEXT("Vak1"):TEXT("Vak0"),F.At(j*10.,0.,G),F.Yaw);
            Long(F,j*10.);
            if(bGap) Seats.RemoveAll([&](const FSeat& One) { return One.At.Y<-Front6 && One.At.Y>-Front6-8. && FMath::Abs(One.At.X-X)<2.7; });      // not in the tunnel
        }
        Plek(TEXT("VakEind"),F.At(65.,0.,G),F.Yaw); Plek(TEXT("VakEind"),F.At(-65.35,0.,G),F.Yaw);
        KitPiece(nullptr,Kit,TEXT("Naam"),F.At(0.,23.45,G+14.6),F.Yaw);
    }
    // ---- Behind the goals: the bank with the big screen in the east, and in the west one on either side of the gate.
    const FFront East{X+64.5,0.,-90.}, West{X-63.5,0.,90.};
    for(int i=0;i<8;i++) { Plek(i%2?TEXT("Kop1"):TEXT("Kop0"),East.At(-38.5+i*11.,0.,G),East.Yaw); Bank(East,-38.5+i*11.,1.); }
    for(double S:{-1.,1.}) for(int i=0;i<3;i++) {
        const double Along=S*(16.40+i*10.64);                              // eight centimetres behind the wall of the gate: its steps showed through it
        Plek(i%2?TEXT("KopW1"):TEXT("KopW0"),West.At(Along,0.,G),West.Yaw,FVector(.9673,1.,1.)); Bank(West,Along,.9673);
    }
    Plek(TEXT("KopEind"),East.At(44.,0.,G),East.Yaw); Plek(TEXT("KopEind"),East.At(-44.35,0.,G),East.Yaw);
    Plek(TEXT("KopEind"),West.At(43.,0.,G),West.Yaw); Plek(TEXT("KopEind"),West.At(-43.35,0.,G),West.Yaw);
    auto* Front=KitPiece(nullptr,Kit,TEXT("Voorkant"),FVector(West.X,0.,G),West.Yaw);
    // Behind the glass: the fan shop, the cafe, the cups, the stairs (Tools/stadion/kamers.py) instead of the cabins of the ship.
    // Sixteen rooms lie on one sheet, so the engine thinks a quarter of it is enough: in the package it was a blur behind the glass. Always all of it.
    if(auto* Sheet=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Stadion/T_StadionKamer_D.T_StadionKamer_D"),nullptr,LOAD_NoWarn|LOAD_Quiet)) Sheet->bForceMiplevelsToBeResident=true;
    const auto Rooms=[](UPrimitiveComponent* Of,const TCHAR* Which) {
        auto* Skin=LoadObject<UMaterialInterface>(nullptr,Which,nullptr,LOAD_NoWarn|LOAD_Quiet); const int Slot=Of&&Skin?Of->GetMaterialIndex(TEXT("kamer")):-1; if(Slot>=0) Of->SetMaterial(Slot,Skin);
    };
    Rooms(Front,TEXT("/Game/Stadion/MI_StadionKamerVoor.MI_StadionKamerVoor"));
    if(auto* Screen=KitPiece(nullptr,Kit,TEXT("Scherm"),East.At(0.,12.3,G+9.2),East.Yaw)) Show.Board=PlekSkin(Screen,TEXT("beeld"));
    // The same picture small in the boards behind the goal, where he sees it without looking up.
    if(auto* Row=KitPiece(nullptr,Kit,TEXT("LedRij"),East.At(0.,0.,G),East.Yaw)) { Row->SetCastShadow(false); if(Show.Board) Row->SetMaterial(Row->GetMaterialIndex(TEXT("beeld")),Show.Board); }

    // ---- Corners: a stair tower round the foot of every floodlight, a little shop beside it, and the light on the pitch.
    for(double S:{-1.,1.}) for(double T:{-1.,1.}) {
        const double Mx=S*69.,My=T*54.;
        Plek(TEXT("Mast"),{X+Mx,My,G},FMath::RadiansToDegrees(FMath::Atan2(-Mx,My)));
        Plek(TEXT("Hoek"),{X+Mx,My,G},S*T*22.);
        Plek(TEXT("Kassa"),{X+S*77.4,T*46.5,G},S>0.?-90.:90.);
        Pawn->Galas.Add({FVector(X+S*38.,T*24.,24.),FLinearColor(.95f,.97f,1.f),5200.f,75.f,0});
    }
    for(const TCHAR* Name:{TEXT("Vak0"),TEXT("Vak1"),TEXT("VakEind"),TEXT("Kop0"),TEXT("Kop1"),TEXT("KopW0"),TEXT("KopW1"),TEXT("KopEind"),TEXT("Hoek")}) if(auto* Row=PlekRows.Find(Name))
        Rooms(*Row,FCString::Strcmp(Name,TEXT("Hoek"))?TEXT("/Game/Stadion/MI_StadionKamerVak.MI_StadionKamerVak"):TEXT("/Game/Stadion/MI_StadionKamerHoek.MI_StadionKamerHoek"));
    // ---- On the grass.
    for(int k=0;k<2;k++) {
        const double S=k?1.:-1.;
        KitPiece(nullptr,Kit,TEXT("Doel"),{X+S*52.5,0.,G+.16},k?0.:180.);
        if(auto* Net=KitPiece(nullptr,Kit,TEXT("DoelNet"),{X+S*52.5,0.,G+.16},k?0.:180.)) {
            Net->SetCastShadow(false); Net->SetBoundsScale(1.8f);
            Show.Nets[k]=PlekSkin(Net,TEXT("net"));
            if(Show.Nets[k]) Show.Nets[k]->SetVectorParameterValue(TEXT("Out"),FLinearColor(float(S),0.f,0.f,0.f));
        }
        for(double T:{-1.,1.}) Plek(TEXT("HoekVlag"),{X+S*52.6,T*34.1,G+.16},T*S*40.);
        Plek(TEXT("Bank"),{X+S*11.,-39.6,G+.16},180.); Wall(X+S*11.,-39.8,9.,1.8,G+2.3);
        for(int j=0;j<5;j++) Plek(TEXT("VlagMast"),{X-83.,S*(11.6+7.5*j),G},58.+j*5.);
    }
    if(!KitMesh(TEXT("Stadion"),TEXT("Halo"),true)) for(int i=0;i<7;i++) for(double S:{-1.,1.}) Put(Box,White,{626.+i*8.,S*10.,3.09},{4.,1.8,.07});      // loose slabs beside the lane: not where the square lies (IslandStadionBouw.inl)

    // ---- The supporters: on three seats out of four, each with a number of its own; M_PlekFan dresses and moves them.
    auto* Dress=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Stadion/M_StadionFan.M_StadionFan"),nullptr,LOAD_NoWarn|LOAD_Quiet);      // they follow the ball, clap and sing (IslandStadionPubliek.cpp)
    if(auto* Skin=Dress?Dress:LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Plek/M_PlekFan.M_PlekFan"))) {
        Show.FanSkin=UMaterialInstanceDynamic::Create(Skin,Pawn);
        const bool bOwn=Dress && KitMesh(TEXT("Stadion"),TEXT("Fan0"),true) && KitMesh(TEXT("Stadion"),TEXT("Fan1"),true) && KitMesh(TEXT("Stadion"),TEXT("Fan2"),true); const TCHAR* const Of=bOwn?TEXT("Stadion"):Kit;      // the ones with a smile (Tools/stadion/fans.py)
        UInstancedStaticMeshComponent* Rows[3]={KitRow(Of,TEXT("Fan0"),520.f),KitRow(Of,TEXT("Fan1"),520.f),bOwn?KitRow(Of,TEXT("Fan2"),520.f):nullptr};
        TArray<FTransform> Places[3]; TArray<float> Data[3];
        FRandomStream Luck(1903);
        for(const FSeat& Seat:Seats) {
            if(Luck.FRand()>(Seat.bBank?.86:.76)) continue;
            const float Who=Luck.FRand(); const int k=bOwn?(Who<.36?1:Who<.60?2:0):Who<.42f?1:0;
            const double Turn=Seat.Yaw+Luck.FRandRange(-9.,9.), A=FMath::DegreesToRadians(Turn), Size=Luck.FRand()<.24?Luck.FRandRange(.74,.84):Luck.FRandRange(.93,1.06);
            Places[k].Add(FTransform(FRotator(0.,Turn,0.),Seat.At*100.+FVector(0.,0.,(1.-Size)*43.),FVector(Size)));
            Data[k].Append({float(FMath::Cos(A)),float(FMath::Sin(A)),float(Luck.FRand()),float(Seat.At.X-X),float(Seat.At.Y),float(Size)});
        }
        for(int k=0;k<3;k++) if(auto* Row=Rows[k]) {
            Row->SetNumCustomDataFloats(6);
            Row->SetMaterial(0,Show.FanSkin);
            Row->SetCastShadow(false); Row->SetAffectDynamicIndirectLighting(false); Row->bAffectDistanceFieldLighting=false; Row->SetReceivesDecals(false);
            Row->WorldPositionOffsetDisableDistance=30000;
            Row->AddInstances(Places[k],false,false,false);
            Row->SetCustomData(0,Places[k].Num()-1,TConstArrayView<float>(Data[k]),true);
            Row->MarkRenderStateDirty();
            Show.Fans.Add(Row);
        }
        UE_LOG(LogTemp,Display,TEXT("WESTHAVEN_FANS %d on %d seats"),Places[0].Num()+Places[1].Num()+Places[2].Num(),Seats.Num());
    }
    // Big flags on the banks, swung to and fro (IslandPlek.cpp).
    Show.Flags=KitRow(Kit,TEXT("Vlag"),520.f);
    if(Show.Flags) {
        FRandomStream Luck(74);
        for(int i=0;i<16;i++) {
            const bool bEast=i<10; const FFront& F=bEast?East:West;
            const double Along=bEast?-39.+i*8.7:(i%2?1.:-1.)*(15.+(i-10)/2*12.); const int Row=2+(i*5)%10;
            Show.FlagRest.Add(FTransform(FRotator(0.,F.Yaw+(i%2?180.:0.)+Luck.FRandRange(-14.,14.),0.),F.At(Along,1.4+Row*.95+.1,G+.75+Row*.52+1.5)*100.,FVector(Luck.FRandRange(.85,1.1))));
        }
        Show.Flags->AddInstances(Show.FlagRest,false,false,false);
        Show.Flags->SetCastShadow(false);
    }
    // The two teams come when he does (IslandStadion.cpp).
    Pawn->Game.stadion.open=FPackageName::DoesPackageExist(TEXT("/Game/Stadion/Meshes/SM_s_noor"));
    StadiumSquare();
    { TArray<FTransform> Laps; for(const FSeat& One:Seats) if(!One.bBank && One.At.Y>Front6) Laps.Add(FTransform(FRotator(0.,One.Yaw,0.),One.At)); StadiumPeople(Laps); }
    Show.bReady=true;
}
