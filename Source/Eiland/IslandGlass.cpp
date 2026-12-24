// What all screens share: things that slide and bounce, confetti, and the larger strokes of the brush.
#include "IslandPaint.h"
#include "IslandPotloodShow.h"
#include "ChartArt.inl"

using namespace island;

namespace glass
{
namespace
{
struct FSpring { double At=0., Pace=0.; int64 Frame=0; };
struct FCount { int64 Value=0; double Age=99.; };
TMap<uint32,FSpring> Springs;
TMap<uint32,FCount> Counts;
TMap<uint32,double> Taps;
TArray<FBit> Loose;
double Lasted=1./60.;
int64 Frame=0;
FSpring& Of(uint32 Key,double Want,double First,bool& bFresh)
{
    // Whatever was away from the screen for a while begins again.
    FSpring* Found=Springs.Find(Key);
    bFresh=!Found || Frame-Found->Frame>40;
    FSpring& Each=Found?*Found:Springs.Add(Key);
    if(bFresh) { Each.At=First>-1.e8?First:Want; Each.Pace=0.; }
    Each.Frame=Frame;
    return Each;
}
}

void Step(double Dt)
{
    Lasted=Dt; Frame++;
    for(auto& Each:Counts) Each.Value.Age+=Dt;
    for(auto& Each:Taps) Each.Value+=Dt;
    for(int i=Loose.Num()-1;i>=0;i--) {
        FBit& B=Loose[i];
        B.Age+=Dt; if(B.Age>=B.Life) { Loose.RemoveAtSwap(i); continue; }
        const double Air=FMath::Exp(-Dt*(B.Sort==1?1.2:2.4));
        B.Vx*=Air; B.Vy=B.Vy*Air+(B.Sort==1?240.:420.)*Dt; B.X+=B.Vx*Dt; B.Y+=B.Vy*Dt; B.Turn+=B.Spin*Dt;
    }
}
double Slide(uint32 Key,double Want,double Speed,double First)
{
    bool bFresh; FSpring& Each=Of(Key,Want,First,bFresh);
    Each.At+=(Want-Each.At)*(1.-FMath::Exp(-Lasted*Speed));
    if(FMath::Abs(Want-Each.At)<.0005) Each.At=Want;
    return Each.At;
}
double Spring(uint32 Key,double Want,double Stiff,double Damp)
{
    bool bFresh; FSpring& Each=Of(Key,Want,-1.e9,bFresh);
    for(int i=0;i<2;i++) { Each.Pace+=((Want-Each.At)*Stiff-Each.Pace*Damp)*Lasted*.5; Each.At+=Each.Pace*Lasted*.5; }
    return Each.At;
}
double Since(uint32 Key,int64 Value)
{
    FCount* Found=Counts.Find(Key);
    if(!Found) { Counts.Add(Key,{Value,99.}); return 99.; }
    if(Found->Value!=Value) { Found->Value=Value; Found->Age=0.; }
    return Found->Age;
}
void Tap(uint32 Zone) { Taps.Add(Zone,0.); Taps.Add(1u,0.); }
double Tapped(uint32 Zone) { const double* Found=Taps.Find(Zone); return Found?*Found:99.; }
void Burst(double X,double Y,int Count,double Speed,int Sort)
{
    static FRandomStream Dice(20261);
    constexpr uint32 Tints[]={0xffd92e,0xff5031,0x2f8bff,0x36d06b,0xff6fb1,0xffffff,0x9b6bff};
    for(int i=0;i<Count && Loose.Num()<260;i++) {
        const double Turn=Dice.FRandRange(0.f,2.f*PI), Hard=Speed*Dice.FRandRange(.35f,1.f);
        Loose.Add({X,Y,FMath::Cos(Turn)*Hard,FMath::Sin(Turn)*Hard-Speed*.35,Dice.FRandRange(0.f,360.f),Dice.FRandRange(-540.f,540.f),0.,Dice.FRandRange(.8f,1.9f),Dice.FRandRange(7.f,14.f),Sort==1 || i%6==0?1:0,Tints[Dice.RandRange(0,6)]});
    }
}
const TArray<FBit>& Bits() { return Loose; }
}

// A place that is known by something of its own shows that. Everything else shows its sort.
Dash::Part Emblem(const FString& Name,Sort Place)
{
    // The places of the archipelago have drawings of their own (Tools/kaart_plekken.py).
    using namespace Dash; const auto Far=[](Dash::Part P) { P.X+=Dash::Other; return P; };
    static const struct { const TCHAR* Part; Dash::Part Picture; } Lands[]={
        {TEXT("Bloemeneiland"),Far(Kaart::Flower)},{TEXT("Stenen Woud"),Far(Kaart::Pillars)},{TEXT("Papegaaiduikereiland"),Far(Kaart::Puffin)},{TEXT("Pinguineiland"),Far(Kaart::Penguin)},
        {TEXT("IJsbergeiland"),Far(Kaart::Glacier)},{TEXT("Atol"),Far(Kaart::Atoll)},{TEXT("Palmenring"),Far(Kaart::Palms)},{TEXT("Schildpadstrand"),Far(Kaart::Turtle)},
        {TEXT("Gletsjerhaven"),Far(Kaart::Glacier)},{TEXT("Reuzenrots"),Far(Kaart::Pillars)},{TEXT("Karsteiland"),Far(Kaart::Karst)},{TEXT("Bergtop"),Far(Kaart::Summit)},
        {TEXT("Bergpas"),Far(Kaart::Summit)},{TEXT("Duizend Rotsen"),Far(Kaart::Karst)},{TEXT("Zoutmeer"),Far(Kaart::Salt)},{TEXT("Het Wad"),Far(Kaart::Crab)},
        {TEXT("Delta"),Far(Kaart::Croc)},{TEXT("Oude Vuurberg"),Far(Kaart::OldFire)},{TEXT("Reuzenbos"),Far(Kaart::Giant)},{TEXT("Rode Kloof"),Far(Kaart::Canyon)},
        {TEXT("Bloesemdal"),Far(Kaart::Blossom)},{TEXT("Savanne"),Far(Kaart::Lion)},{TEXT("Warme bronnen"),Far(Kaart::Rainbow)},{TEXT("Touwbrug"),Far(Kaart::Bridge)},
        {TEXT("Papegaaibaai"),Far(Kaart::Puffin)},{TEXT("Bloemenhof"),Far(Kaart::Flower)},{TEXT("Pinguindorp"),Far(Kaart::Igloo)},{TEXT("Gletsjerhoek"),Far(Kaart::Turf)},
        {TEXT("IJsbaken"),Far(Kaart::Igloo)},{TEXT("Atolhutten"),Far(Kaart::Stilt)},{TEXT("Dorpje Palmenring"),Far(Kaart::Stilt)},{TEXT("Ananasbaai"),Far(Kaart::Stilt)},
        {TEXT("Zuilenkamp"),Far(Kaart::Clay)},{TEXT("Reuzenboom"),Far(Kaart::TreeHouse)},{TEXT("Fjordkaap"),Far(Kaart::Turf)},{TEXT("Joertenkamp"),Far(Kaart::Yurt)},
        {TEXT("Zoutoase"),Far(Kaart::Clay)},{TEXT("Roodrots"),Far(Kaart::Clay)},{TEXT("Deltahuizen"),Far(Kaart::HouseBoat)},{TEXT("Wadpost"),Far(Kaart::HouseBoat)},
        {TEXT("Drakentempel"),Far(Kaart::Pagoda)},{TEXT("Snoephuis"),Far(Kaart::Candy)},{TEXT("Meeuwenrots"),Far(Kaart::Turf)},{TEXT("Kaapkamp"),Far(Kaart::Yurt)},
        {TEXT("Savannekamp"),Far(Kaart::TreeHouse)},{TEXT("Klifweide"),Far(Kaart::Turf)},{TEXT("Marktplein"),Far(Kaart::Market)},{TEXT("Kerkplein"),Far(Kaart::Church)},
        {TEXT("Vismarkt"),Far(Kaart::Fish)},{TEXT("Oude Stadspark"),Far(Kaart::Park)},{TEXT("Waterplein"),Far(Kaart::Fountain)},{TEXT("Stadspark"),Far(Kaart::Park)},
        {TEXT("Zonnepark"),Far(Kaart::Sunny)},{TEXT("Krabbenbrug"),Far(Kaart::Crab)},{TEXT("Kwallenbrug"),Far(Kaart::Bridge)},{TEXT("Zeesterbrug"),Far(Kaart::Bridge)},
        {TEXT("Palmenbrug"),Far(Kaart::DrawBridge)},{TEXT("Schildpadbrug"),Far(Kaart::Turtle)},{TEXT("Dolfijnenbrug"),Far(Kaart::DrawBridge)},{TEXT("Raketbrug"),Far(Kaart::Bridge)},
        {TEXT("Racebrug"),Far(Kaart::Bridge)},{TEXT("Havikstunnel"),Far(Kaart::Tunnel)},{TEXT("Trollentunnel"),Far(Kaart::Tunnel)},{TEXT("Walvistunnel"),Far(Kaart::Whale)},
        {TEXT("Bergtunnel"),Far(Kaart::Tunnel)},{TEXT("Dassentunnel"),Far(Kaart::Tunnel)},{TEXT("Fjordviaduct"),Far(Kaart::Bridge)},{TEXT("Fjordbrug"),Far(Kaart::Bridge)},
        {TEXT("Reuzenviaduct"),Far(Kaart::Bridge)},{TEXT("Goudviaduct"),Far(Kaart::Bridge)},{TEXT("Wadweg"),Far(Kaart::Seal)},{TEXT("Schelpenbrug"),Far(Kaart::Bridge)},
        {TEXT("Drakenbrug"),Far(Kaart::Bridge)},{TEXT("IJsgrot"),Far(Kaart::IceCave)},{TEXT("Mammoet"),Far(Kaart::Mammoth)},{TEXT("Walvisbotten"),Far(Kaart::Bones)},
        {TEXT("Holle Reus"),Far(Kaart::Giant)},{TEXT("Hunebed"),Far(Kaart::Dolmen)},{TEXT("IJswaterval"),Far(Kaart::Glacier)},{TEXT("Boomboot"),Far(Kaart::TreeHouse)},
        {TEXT("Paddenstoelen"),Far(Kaart::Toadstool)},{TEXT("Oude Eik"),Far(Kaart::Park)},{TEXT("Beverburcht"),Far(Kaart::Giant)},{TEXT("Bloemendak"),Far(Kaart::Blossom)},
        {TEXT("Scheepsribben"),Far(Kaart::Bones)},{TEXT("Geiser"),Far(Kaart::Geyser)},{TEXT("Regenboogbron"),Far(Kaart::Rainbow)},{TEXT("Oase"),Far(Kaart::Palms)},
        {TEXT("Zingend Duin"),Far(Kaart::Dune)},{TEXT("Tempel"),Far(Kaart::Temple)},{TEXT("Baobab"),Far(Kaart::Baobab)},{TEXT("Leeuwenrots"),Far(Kaart::Lion)},
        {TEXT("Lachend Hoofd"),Far(Kaart::Temple)},{TEXT("Steenorgel"),Far(Kaart::Organ)},{TEXT("Lavabuis"),Far(Kaart::OldFire)},{TEXT("Diepe Put"),Far(Kaart::BlueHole)},
        {TEXT("Blauwe Gat"),Far(Kaart::BlueHole)},{TEXT("Zonnezaal"),Far(Kaart::SunHall)},{TEXT("Zeepoort"),Far(Kaart::RockGate)},
        {TEXT("Paaldorp"),Far(Kaart::Stilt)},{TEXT("Regenboogbaai"),Far(Kaart::Fishers)},{TEXT("Koepeldorp"),Far(Kaart::Domes)},
        {TEXT("Stadsgiraf"),Far(Kaart::Giraffe)},{TEXT("Havengiraf"),Far(Kaart::Giraffe)},{TEXT("Heuvelgiraf"),Far(Kaart::Giraffe)},
        {TEXT("Draak"),Far(Kaart::OldFire)},{TEXT("Klimbomen"),Far(Kaart::TreeHouse)},{TEXT("Wildwater"),Dash::Play::Swimmer}};      // the long adventure (tocht)
    static const TMap<FString,Dash::Part> Of=[] { TMap<FString,Dash::Part> All; for(const auto& Each:Lands) All.Add(Each.Part,Each.Picture); return All; }();
    if(const Dash::Part* Found=Of.Find(Name)) return *Found;
    static const struct { const TCHAR* Part; Dash::Part Picture; } Own[]={
        {TEXT("Drakenhol"),Dash::Play::Diving},{TEXT("Eendenrivier"),Dash::Play::Swimmer},{TEXT("bronnen"),Dash::Play::Swimmer},{TEXT("wrak"),Dash::Play::Anchor},{TEXT("Verrekijker"),Dash::Play::Look},{TEXT("Touwbrug"),Dash::Play::Walk},{TEXT("Zandbank"),Dash::Play::Palm},
        {TEXT("Ziekenhuis"),Dash::Play::Siren},{TEXT("kerst"),Dash::Play::Snowman},{TEXT("slee"),Dash::Play::Sleigh},{TEXT("bots"),Dash::Play::Dodgem},{TEXT("zwanen"),Dash::Play::Swan},{TEXT("broed"),Dash::Play::Egg},{TEXT("pretpark"),Dash::Play::Coaster},
        {TEXT("huis"),Dash::Play::House},{TEXT("Vulkaan"),Dash::Play::Volcano},{TEXT("Kasteel"),Dash::Play::Castle},{TEXT("Waterval"),Dash::Play::Falls},{TEXT("Boerderij"),Dash::Play::Tractor},
        {TEXT("Kartbaan"),Dash::Play::Kart},{TEXT("Containerhaven"),Dash::Play::Crane},{TEXT("Schateiland"),Dash::Play::Pirate},{TEXT("Booreiland"),Dash::Play::Rig},{TEXT("Stadion"),Dash::Play::Stadium},
        {TEXT("Winterdorp"),Dash::Play::Tree},{TEXT("Goudstad"),Dash::Play::Saloon},{TEXT("Brandweer"),Dash::Play::Flame},{TEXT("Boemterrein"),Dash::Play::Boom},{TEXT("Kermis"),Dash::Play::Ferris},{TEXT("Speelwei"),Dash::Play::Pins},{TEXT("Strand"),Dash::Play::Beach},
        {TEXT("Grot"),Dash::Play::Chest},{TEXT("Vuurtoren"),Dash::Play::Lighthouse},{TEXT("achtbaan"),Dash::Play::Coaster},{TEXT("dino"),Dash::Play::Dino},{TEXT("graaf"),Dash::Play::Digger},{TEXT("bouw"),Dash::Play::Digger},{TEXT("station"),Dash::Play::Train},{TEXT("politie"),Dash::Play::Siren},{TEXT("stadion"),Dash::Play::Stadium}};
    for(const auto& Each:Own) if(Name.Contains(Each.Part) && !(FCString::Strcmp(Each.Part,TEXT("station"))==0 && Place!=Sort::Fun && Place!=Sort::Town)) return Each.Picture;
    return Emblem(Place);
}

void FSketch::Photo(int Index,double X,double Y,double A,double B,FLinearColor Color) const
{
    UTexture2D* Sheet2=Hud->Album(0);
    if(!Sheet2 || Index<0 || Index>=Dash::Play::Places) return;
    Dash::Part P=Dash::Play::Place[Index];
    // As much of it as fits the frame, from the middle.
    const double Want=A/FMath::Max(1.,B), Have=double(P.W)/P.H;
    if(Want<Have) { const int Wide=int(P.H*Want); P.X+=(P.W-Wide)/2; P.W=Wide; } else { const int High=int(P.W/Want); P.Y+=(P.H-High)/2; P.H=High; }
    Hud->DrawTexture(Sheet2,(X-A*.5)*S,(Y-B*.5)*S,A*S,B*S,P.X/Dash::Play::PhotoWide,P.Y/Dash::Play::PhotoHigh,P.W/Dash::Play::PhotoWide,P.H/Dash::Play::PhotoHigh,Color,BLEND_Translucent);
}

void FSketch::Lens(int Index,double X,double Y,double D,double Alpha) const
{
    UTexture2D* Sheet2=Hud->Album(0);
    if(!Sheet2 || !Sheet2->GetResource() || Index<0 || Index>=Dash::Play::Places) return;
    const Dash::Part P=Dash::Play::Place[Index];
    TArray<FCanvasUVTri> Fan; constexpr int Spokes=36;
    const double R=D*.5, Half=P.H*.5-1.;
    const auto On=[&](int J,FVector2D& At,FVector2D& Uv) {
        const double A=J*2.*PI/Spokes, C=FMath::Cos(A), N=FMath::Sin(A);
        At=FVector2D(X+C*R,Y+N*R)*S; Uv=FVector2D((P.X+P.W*.5+C*Half)/Dash::Play::PhotoWide,(P.Y+P.H*.5+N*Half)/Dash::Play::PhotoHigh);
    };
    for(int i=0;i<Spokes;i++) {
        FCanvasUVTri T; T.V0_Pos=FVector2D(X,Y)*S; T.V0_UV=FVector2D((P.X+P.W*.5)/Dash::Play::PhotoWide,(P.Y+P.H*.5)/Dash::Play::PhotoHigh);
        On(i,T.V1_Pos,T.V1_UV); On(i+1,T.V2_Pos,T.V2_UV); T.V0_Color=T.V1_Color=T.V2_Color=FLinearColor(1.f,1.f,1.f,float(Alpha)); Fan.Add(T);
    }
    Triangles(Fan,Sheet2->GetResource());
}

bool FSketch::Ride(int Model,double X,double Y,double A,double B,double Spin,FLinearColor Color) const
{
    if(UTexture2D* Own=Hud->OwnRide(Model)) {
        const double Across=Own->GetSizeX(),Up=Own->GetSizeY(),K=FMath::Min(A/Across,B/Up),Wide=Across*K,High=Up*K;
        for(int Pass=0;Pass<2;Pass++)
            Hud->DrawTexture(Own,(X-Wide*.5)*S,(Y-High*.5+(Pass?0.:FMath::Max(2.,High*.04)))*S,Wide*S,High*S,0.f,0.f,1.f,1.f,
                Pass?Color:FLinearColor(Shade.R,Shade.G,Shade.B,Shade.A*Color.A*.8f),BLEND_Translucent,1.f,false,float(Spin),{.5f,.5f});
        return true;
    }
    UTexture2D* Sheet2=Hud->Album(1);
    static TArray<int> Where;
    if(!Where.Num()) for(int i=0;i<ModelCount();i++) {
        int Found=-1; for(int k=0;k<Dash::Rides::Count && Found<0;k++) if(!FCStringAnsi::Strcmp(Dash::Rides::All[k].Id,ModelAt(i).id)) Found=k;
        Where.Add(Found);
    }
    if(!Sheet2 || !Where.IsValidIndex(Model) || Where[Model]<0) return false;
    const Dash::Part P=Dash::Rides::All[Where[Model]].Where;
    const double K=FMath::Min(A/P.W,B/P.H),Wide=P.W*K,High=P.H*K;
    for(int Pass=0;Pass<2;Pass++)
        Hud->DrawTexture(Sheet2,(X-Wide*.5)*S,(Y-High*.5+(Pass?0.:FMath::Max(2.,High*.04)))*S,Wide*S,High*S,P.X/Dash::Rides::Wide,P.Y/Dash::Rides::High,P.W/Dash::Rides::Wide,P.H/Dash::Rides::High,
            Pass?Color:FLinearColor(Shade.R,Shade.G,Shade.B,Shade.A*Color.A*.8f),BLEND_Translucent,1.f,false,float(Spin),{.5f,.5f});
    return true;
}

// The name of the game. `Shine`: how far a band of light has come over it, from 0 to 1.
void FSketch::Logo(double X,double Y,double Wide,double Alpha,double Shine,double Spin) const
{
    UTexture2D* Sheet2=Hud->Album(2);
    if(!Sheet2 || !Sheet2->GetResource()) return;
    using namespace Dash::Logo;
    const double K=Wide/Whole.W, Tall=Whole.H*K;
    const auto Draw=[&](Dash::Part P,double Cx,double Cy,double A,double B,FLinearColor Color) {
        Hud->DrawTexture(Sheet2,(Cx-A*.5)*S,(Cy-B*.5)*S,A*S,B*S,P.X/Dash::Logo::Wide,P.Y/High,P.W/Dash::Logo::Wide,P.H/High,Color,BLEND_Translucent,1.f,false,float(Spin),{.5f,.5f});
    };
    Draw(Shadow,X,Y+Tall*.035,Shadow.W*2.*K,Shadow.H*2.*K,Ink(0x030c24,float(.7*Alpha)));
    Draw(Whole,X,Y,Wide,Tall,FLinearColor(1.f,1.f,1.f,float(Alpha)));
    if(Shine<=0. || Shine>=1. || Spin!=0.) return;
    // The band is cut out of the logo itself, so that it only lights the letters and the pictures.
    TArray<FCanvasUVTri> List;
    const auto At=[&](double U,double V) { return FVector2D(X+(U-.5)*Wide,Y+(V-.5)*Tall)*S; };
    const auto Uv=[&](double U,double V) { return FVector2D((Whole.X+U*Whole.W)/Dash::Logo::Wide,(Whole.Y+V*Whole.H)/High); };
    const double Mid=-.35+Shine*1.7, Lean=.16;
    for(int i=0;i<12;i++) {
        const double T0=-1.+i/6., T1=T0+1./6., Bright=(1.-FMath::Abs(T0+1./12.))*.75*Alpha;
        const auto Side=[&](double T,double V) { return FMath::Clamp(Mid+T*.085-(V-.5)*Lean,0.,1.); };
        const double A0=Side(T0,0.),A1=Side(T1,0.),B0=Side(T0,1.),B1=Side(T1,1.);
        if(A1-A0+B1-B0<.0001) continue;
        const FLinearColor C(1.f,1.f,.92f,float(Bright));
        const auto Tri=[&](double Ua,double Va,double Ub,double Vb,double Uc,double Vc) {
            FCanvasUVTri T; T.V0_Pos=At(Ua,Va); T.V1_Pos=At(Ub,Vb); T.V2_Pos=At(Uc,Vc); T.V0_UV=Uv(Ua,Va); T.V1_UV=Uv(Ub,Vb); T.V2_UV=Uv(Uc,Vc); T.V0_Color=T.V1_Color=T.V2_Color=C; List.Add(T);
        };
        Tri(A0,0.,A1,0.,B1,1.); Tri(A0,0.,B1,1.,B0,1.);
    }
    if(List.IsEmpty()) return;
    FCanvasTriangleItem Item(List,Sheet2->GetResource());
    Item.BlendMode=SE_BLEND_Additive;
    if(List.Num()) Canvas->DrawItem(Item);
}

void FSketch::Arc(Dash::Part P,double X,double Y,double D,double From,double To,FLinearColor A,FLinearColor B) const
{
    if(!Sheet->GetResource() || To-From<.05) return;
    TArray<FCanvasUVTri> Fan;
    const int Steps=FMath::Max(1,FMath::CeilToInt((To-From)/7.));
    const double R=D*.5+2., Mx=P.X+P.W*.5, My=P.Y+P.H*.5, K=P.W/D;
    const auto On=[&](double Turn,FVector2D& At,FVector2D& Uv) {
        const double T=FMath::DegreesToRadians(Turn); const FVector2D Off(FMath::Cos(T)*R,FMath::Sin(T)*R);
        At=(FVector2D(X,Y)+Off)*S; Uv=FVector2D((Mx+Off.X*K)/Dash::Wide,(My+Off.Y*K)/Dash::High);
    };
    for(int i=0;i<Steps;i++) {
        FCanvasUVTri T; T.V0_Pos=FVector2D(X,Y)*S; T.V0_UV=FVector2D(Mx/Dash::Wide,My/Dash::High);
        On(From+(To-From)*i/Steps,T.V1_Pos,T.V1_UV); On(From+(To-From)*(i+1)/Steps,T.V2_Pos,T.V2_UV);
        T.V1_Color=Mixed(A,B,double(i)/Steps); T.V2_Color=Mixed(A,B,double(i+1)/Steps); T.V0_Color=T.V1_Color; Fan.Add(T);
    }
    Triangles(Fan,Sheet->GetResource());
}

bool FSketch::Tile(EAct Act,int32 Value,Dash::Part Picture,const TCHAR* Button,const FString& Word,double X,double Y,double A,double B,FLinearColor Color,double Turn) const
{
    const bool Over=Spot(Act,Value,X,Y,A,B);
    const double K=Lift(Act,Value,Over,.045), Up=glass::Spring(Zone(Act,Value)+0x40000000u,Over?1.:0.,300.,16.);
    Soft(X,Y,A*K,B*K,28.); Plate(X,Y,A*K+8.,B*K+8.,Over?Lemon:White,30.); Plate(X,Y,A*K,B*K,Color,26.); Shine(X,Y,A*K,B*K,26.);
    // The picture comes out of its frame a little when he points at it.
    const double D=FMath::Min(A*.86,B*.80)*K;
    if(Act==EAct::Draw) UIslandPenShow::Sign(*this,X,Y-(Word.IsEmpty()?0.:B*.075)-Up*B*.04,D*(1.+.10*Up),Up*4.*FMath::Sin(Now*9.));       // the pencil has no picture of its own: it is drawn
    else Mark(Picture,X,Y-(Word.IsEmpty()?0.:B*.075)-Up*B*.04,D*(1.+.10*Up),D*(1.+.10*Up),Turn+Up*4.*FMath::Sin(Now*9.));
    if(!Word.IsEmpty()) Label(Word,X,Y+B*K*.5-17.,15.,White,false,A-20.);
    if(Button) Key(Button,X-A*K*.5+8.+KeyWide(Button,30.)*.5,Y-B*K*.5+21.,30.);
    return Over;
}

void FSketch::Pointer(double X,double Y,double D,double Angle,double Metres,FLinearColor Color) const
{
    Coin(X,Y,D+7.,White); Coin(X,Y,D,Color);
    // It leans on while it points.
    const double T=FMath::DegreesToRadians(Angle), Off=2.5+2.5*FMath::Sin(Now*5.);
    Stamp(Dash::Nav,X+FMath::Cos(T)*Off,Y+FMath::Sin(T)*Off+2.,D*.70,D*.70,Ink(0x04102d,.5f),Angle+90.);
    Stamp(Dash::Nav,X+FMath::Cos(T)*Off,Y+FMath::Sin(T)*Off,D*.66,D*.66,Lemon,Angle+90.);
    if(Metres<0.) return;
    const FString Far=Metres<950.?FString::Printf(TEXT("%d M"),FMath::RoundToInt(Metres/(Metres<100.?5.:10.))*(Metres<100.?5:10)):FString::Printf(TEXT("%.1f KM"),Metres*.001);
    Card(X,Y+D*.5+7.,86.,25.,White,12.5); Label(Far,X,Y+D*.5+6.5,15.,Navy,true,74.);
}

void FSketch::Confetti() const
{
    for(const auto& B:glass::Bits()) {
        const float A=float(FMath::Clamp((B.Life-B.Age)*3.,0.,1.));
        if(B.Sort==1) { Mark(Dash::Play::Star,B.X,B.Y,B.Size*2.,B.Size*2.,B.Turn,FLinearColor(1.f,1.f,1.f,A),true); continue; }
        // Paper that turns over while it falls.
        Stamp(Dash::Flat,B.X,B.Y,B.Size,B.Size*.62*FMath::Max(.18,FMath::Abs(FMath::Cos(FMath::DegreesToRadians(B.Turn*1.7)))),Ink(B.Tint,A),B.Turn);
    }
}
