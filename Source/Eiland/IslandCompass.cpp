// The little round map in the corner, and everything that moves on it and on the big one. The paper comes from
// IslandChartRoom.cpp; here is what lies over it: cars, trains, boats and planes where they are now, his way with the next bend,
// his friends, his dog, his rides, and along the rim an arrow to whatever he cannot see from here.
#include "IslandPotloodShow.h"
#include "IslandBlokShow.h"
#include "IslandPaint.h"
#include "IslandChartRoom.h"
#include "ChartArt.inl"
#include "IslandKabel.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;

namespace compass
{
// Many small shapes in one go: all of them out of the sheet of the interface, so the card gets one list.
struct FPot
{
    const FSketch& Pen;
    TArray<FCanvasUVTri> List;
    explicit FPot(const FSketch& Who) : Pen(Who) { List.Reserve(512); }
    static FVector2D Uv(Dash::Part P,double U,double V) { return {(P.X+P.W*U)/Dash::Wide,(P.Y+P.H*V)/Dash::High}; }
    void Tri(FVector2D A,FVector2D B,FVector2D C,FLinearColor Ca,FLinearColor Cb,FLinearColor Cc,FVector2D Ua,FVector2D Ub,FVector2D Uc)
    {
        FCanvasUVTri T; T.V0_Pos=A*Pen.S; T.V1_Pos=B*Pen.S; T.V2_Pos=C*Pen.S; T.V0_UV=Ua; T.V1_UV=Ub; T.V2_UV=Uc; T.V0_Color=Ca; T.V1_Color=Cb; T.V2_Color=Cc;
        List.Add(T);
    }
    void Plain(FVector2D A,FVector2D B,FVector2D C,FLinearColor Ca,FLinearColor Cb,FLinearColor Cc) { const FVector2D U=Uv(Dash::Flat,.5,.5); Tri(A,B,C,Ca,Cb,Cc,U,U,U); }
    void Plain(FVector2D A,FVector2D B,FVector2D C,FLinearColor Ink1) { Plain(A,B,C,Ink1,Ink1,Ink1); }
    // Middle, half of it ahead, half of it aside.
    void Quad(FVector2D M,FVector2D L,FVector2D W,Dash::Part P,FLinearColor Ink1)
    {
        const FVector2D A=M+L-W,B=M+L+W,C=M-L+W,D=M-L-W;
        Tri(A,B,C,Ink1,Ink1,Ink1,Uv(P,0,0),Uv(P,1,0),Uv(P,1,1)); Tri(A,C,D,Ink1,Ink1,Ink1,Uv(P,0,0),Uv(P,1,1),Uv(P,0,1));
    }
    void Pour() { if(List.Num() && Pen.Sheet && Pen.Sheet->GetResource()) Pen.Triangles(List,Pen.Sheet->GetResource()); List.Reset(); }
};
FVector2D Aside(const FVector2D& Along) { return FVector2D(-Along.Y,Along.X); }
constexpr uint32 Street[]={0xf4f6f8,0xe8503a,0x2f7be0,0xffc52e,0x3c4654,0x49b06a,0xc9d2dc,0xff8a3c,0x7a5bd0,0xf4f6f8};
}

void FSketch::Art(Dash::Part P,double X,double Y,double A,double B,double Spin,FLinearColor Color) const
{
    UTexture2D* Own=Pawn->MapRoom?Pawn->MapRoom->Art.Get():nullptr;
    if(!Own) return;
    const double K=FMath::Min(A/P.W,B/P.H), Wide=P.W*K, High=P.H*K, N=Dash::Kaart::Wide, M=Dash::Kaart::High;
    Hud->DrawTexture(Own,(X-Wide*.5)*S,(Y-High*.5)*S,Wide*S,High*S,P.X/N,P.Y/M,P.W/N,P.H/M,Color,BLEND_Translucent,1.f,false,float(Spin),{.5f,.5f});
}

void FSketch::Sheet2(FChartPaper& Paper,const TArray<FCanvasUVTri>& List) const
{
    if(!List.Num() || !Paper.Look || !Paper.Look->GetResource()) return;
    UMaterialInterface* Skin=Pawn->MapRoom->Dress(Paper);
    FCanvasTriangleItem Item(List,Paper.Look->GetResource());
    if(Skin) Item.MaterialRenderProxy=Skin->GetRenderProxy();
    else {
        // Without the material: the picture itself, a little darker at night.
        const FLinearColor Dim=FMath::Lerp(FLinearColor::White,FLinearColor(.10f,.15f,.36f),Pawn->MapRoom->Night());
        for(auto& T:Item.TriangleList) for(FLinearColor* C:{&T.V0_Color,&T.V1_Color,&T.V2_Color}) { C->R*=Dim.R; C->G*=Dim.G; C->B*=Dim.B; }
    }
    Item.BlendMode=Skin?SE_BLEND_Translucent:SE_BLEND_Opaque;
    Canvas->DrawItem(Item);
}

// ---- What moves
void FSketch::Living(FOn On,double Least,double Night) const
{
    using namespace compass;
    FPot Pot(*this);
    const auto& G=Pawn->Game;
    // Where it is on the desk, and how a metre ahead looks there.
    const auto Find=[&](double X,double Y,double Yaw,FVector2D& At,FVector2D& Ahead) {
        if(!On(X,Y,At)) return false;
        FVector2D Next; On(X+FMath::Cos(Yaw)*2.,Y+FMath::Sin(Yaw)*2.,Next); Ahead=(Next-At)*.5;
        return !Ahead.IsNearlyZero();
    };
    const FLinearColor Dusk=FMath::Lerp(FLinearColor::White,FLinearColor(.24f,.29f,.50f),float(Night));
    const auto Lit=[&](uint32 Rgb,float Alpha=1.f) { FLinearColor C=Ink(Rgb)*Dusk; C.A=Alpha; return C; };
    const FLinearColor Under=Ink(0x071533,.34f);
    Pawn->PenShow->Chart(*this,On,Least,Night);                  // what he drew with the magic pencil
    // What he built stays small: a coloured block for each piece.
    for(const auto& P:G.toybox.pieces) if(!P.given && P.out<.5) {
        FVector2D At,Ahead; if(!Find(P.x,P.y,P.yaw,At,Ahead)) continue;
        using build::Part;
        static constexpr double Long[]={.7,3.,7.5,.8,.7,1.2,1.4,1.4,2.4,1.6,4.,5.,5.,1.6,1.,2.4,1.4,2.8,.8,1.}, Wide[]={.7,1.8,3.2,.8,.7,1.2,.9,1.4,2.4,1.6,2.4,4.,2.6,1.3,1.6,.8,1.4,.8,3.5,1.};
        static constexpr uint32 Dyes[]={0xff5031,0xffc52e,0x36b45c,0x2f8bff,0x9b6bff,0xff6fb1};
        const int K=int(P.part); if(K>=build::Parts) continue;
        const double Unit=Ahead.Size(), Up=FMath::Max(1.,Least*.32/(Long[K]*Unit));
        const FVector2D L=Ahead*Long[K]*Up, Br=Aside(Ahead)*Wide[K]*Up;
        Pot.Quad(At+FVector2D(.7,1.1),L,Br,Dash::Body,Under); Pot.Quad(At,L,Br,Dash::Body,Lit(Dyes[(K+P.look)%6]));
    }
    // Boats: a hull with a point, and the white they leave behind.
    const auto Boat=[&](double X,double Y,double Yaw,double Long,uint32 Deck,double Speed,bool bSail) {
        FVector2D At,Ahead; if(!Find(X,Y,Yaw,At,Ahead)) return;
        const double Up=FMath::Max(1.15,Least*.62/(Long*.5*Ahead.Size())), Half=Long*.5*Up, Broad=FMath::Max(Long*.17,1.1)*Up;
        const FVector2D L=Ahead*Half, Br=Aside(Ahead)*Broad;
        const float Foam=float(FMath::Clamp(Speed/7.,0.,1.))*.75f;
        if(Foam>.05f) { const FLinearColor Near=Ink(0xffffff,Foam*(1.f-.5f*float(Night))), Far=Ink(0xffffff,0.f); for(int Side:{-1,1}) Pot.Plain(At+L*.4,At-L*.9+Br*.5*Side,At-L*3.4+Br*2.7*Side,Near,Near,Far); }
        Pot.Plain(At+L+FVector2D(1.,1.5),At+Br+FVector2D(1.,1.5),At-Br+FVector2D(1.,1.5),Under); Pot.Quad(At-L*.42+FVector2D(1.,1.5),L*.58,Br,Dash::Flat,Under);
        const auto Hull=[&](double K,FLinearColor C) { Pot.Plain(At+L*K,At+L*.18+Br*K,At+L*.18-Br*K,C); Pot.Quad(At-L*(.40),L*.58*K,Br*K,Dash::Flat,C); };
        Hull(1.,Lit(0xffffff)); Hull(.72,Lit(Deck));
        if(bSail) Pot.Plain(At+L*.55,At-L*.35+Br*1.5,At-L*.35,Lit(0xfffaf0)); else Pot.Quad(At-L*.25,L*.26,Br*.62,Dash::Body,Lit(0xf7fbff));
    };
    static constexpr uint32 Decks[]={0xe8503a,0x2f7be0,0xf0a63a,0x2aa39a};
    for(int j=0;j<Pawn->Flotilla.Num() && j<SeaCount;j++) {
        const USceneComponent* C=Pawn->Flotilla[j]; if(!C) continue;
        const FVector P=C->GetRelativeLocation()*.01; FVector2D Near;
        if(!On(P.X,P.Y,Near)) continue;
        const auto Route=SeaTraffic(j,Pawn->LastClock);
        Boat(P.X,P.Y,FMath::DegreesToRadians(C->GetRelativeRotation().Yaw),(Route.model==Vessel::Ferry?46.:Route.model==Vessel::Yacht?27.:Route.model==Vessel::Sailing?12.:9.)*Route.size,Route.model==Vessel::Ferry?0xd9e4f2:Decks[j%4],Route.pose.speed,Route.model==Vessel::Sailing);
    }
    for(const USceneComponent* C:Pawn->RaceCraft) if(C && C->IsVisible()) { const FVector P=C->GetRelativeLocation()*.01; Boat(P.X,P.Y,FMath::DegreesToRadians(C->GetRelativeRotation().Yaw),8.,0xff5031,14.,false); }
    // Trains, carriage by carriage, so that they bend with the rails. In a hill they are only a shimmer.
    for(const Train& T:G.rail.trains) for(int k=T.cars;k>=0;k--) {
        const double Mid=T.Middle(k); const RailPoint Q=RailAt(Mid); FVector2D At,Ahead;
        if(!Find(Q.x,Q.y,Q.yaw,At,Ahead)) continue;
        const RailSpan* Span=RailSpanAt(FMath::Fmod(Mid+RailLength(),RailLength())); const float Seen=Span && Span->on==Footing::Tunnel?.38f:1.f;
        const double Unit=Ahead.Size(), Broad=FMath::Max(2.5,Least*.34/Unit);
        const FVector2D L=Ahead*FMath::Max((k?T.Car():T.Engine())*.5,Least*.55/Unit), Br=Aside(Ahead)*Broad;
        const uint32 Coat=T.look==Train::Express?(k==0 || k==T.cars?(0xffc52e):0xf4f6f8):T.look==Train::Steam?(k?0xb23a2e:0x2c3a33):k==0?0xf08a24:Decks[(k*7)%4];
        Pot.Quad(At+FVector2D(1.,1.6),L,Br,Dash::Body,Faded(Under,Seen)); Pot.Quad(At,L*1.04,Br*1.18,Dash::Body,Lit(0xffffff,Seen)); Pot.Quad(At,L,Br*.92,Dash::Body,Lit(Coat,Seen));
        if(k==0) Pot.Quad(At+L*.62,L*.16,Br*.66,Dash::Body,Lit(0x18305e,Seen)); else Pot.Quad(At,L*.80,Br*.34,Dash::Body,Lit(T.look==Train::Express?(0xffc52e):0xd8dee8,Seen*.8f));
    }
    // Everybody on the road.
    const auto Car=[&](const Pose& P,double Long,double Wide,uint32 Coat,bool bBeam) {
        FVector2D At,Ahead; if(!Find(P.x,P.y,P.yaw,At,Ahead)) return;
        // Seen from far away a street full of cars is only a mess of colours: there they fade, last of all those near him.
        const double Unit=Ahead.Size(), Off=FMath::Sqrt(FMath::Square(P.x-G.Player().x)+FMath::Square(P.y-G.Player().y));
        const float Seen=float(FMath::Max(FMath::Clamp((4.6*Unit-1.5)/1.2,0.,1.),Unit>.2?FMath::Clamp(1.6-Off/150.,0.,1.):0.));
        if(Seen<.02f) return;
        const double Up=FMath::Clamp(Least*.5/(Long*.5*Unit),1.25,2.4);
        const FVector2D L=Ahead*Long*.5*Up, Br=Aside(Ahead)*Wide*.5*Up*1.08;
        if(bBeam && Night>.15) { const FLinearColor Warm=Ink(0xfff0b0,float(Night)*.55f*Seen), None=Ink(0xfff0b0,0.f); Pot.Plain(At+L,At+L*4.6+Br*2.4,At+L*4.6-Br*2.4,Warm,None,None); }
        Pot.Quad(At+FVector2D(.7,1.2),L,Br,Dash::Body,Faded(Under,Seen)); Pot.Quad(At,L,Br,Dash::Body,Lit(Coat,Seen));
        if(L.Size()>2.4) { Pot.Quad(At-L*.12,L*.52,Br*.80,Dash::Body,Lit(0x223456,Seen)); Pot.Quad(At-L*.16,L*.34,Br*.72,Dash::Body,Lit(Coat,Seen)); }
    };
    for(const Driver& D:Pawn->Roads.Cars()) {
        const bool bBus=D.type==Body::Bus;
        Car(D.p,bBus?11.5:D.type==Body::Van?5.6:4.6,bBus?2.6:1.95,D.type==Body::Cab?0xffb81e:bBus?0xe2402f:compass::Street[D.paint%10],true);
    }
    for(const Racer& R:Pawn->Contest.racers) Car(R.p,4.6,2.,0xff5031,true);
    if(const auto* Engine=Pawn->Wonders.bEngine?Pawn->Wonders.Engine.Root:nullptr) { const FVector P=Engine->GetRelativeLocation()*.01; Pose Q; Q.x=P.X; Q.y=P.Y; Q.yaw=FMath::DegreesToRadians(Engine->GetRelativeRotation().Yaw); Car(Q,8.5,2.6,FMath::Frac(Now*2.)<.5?0xe2202f:0xff5a45,true); }
    // And what flies, over all of it, its shadow farther away the higher it is.
    const auto Wings=[&](const USceneComponent* C,bool bBalloon,int Tint) {
        if(!C || !C->IsVisible()) return;
        const FVector P=C->GetComponentLocation()*.01; FVector2D At,Ahead;
        if(!Find(P.X,P.Y,FMath::DegreesToRadians(C->GetComponentRotation().Yaw),At,Ahead)) return;
        const FVector2D Low=At+FVector2D(1.,1.35)*FMath::Clamp(P.Z*.035,2.,9.);
        if(bBalloon) {
            const double D=FMath::Max(16.*Ahead.Size(),Least*1.9); const FVector2D X(D*.5,0.), Y(0.,D*.5);
            Pot.Quad(Low,X,Y,Dash::Circle,Under); Pot.Quad(At,X,Y,Dash::Circle,Lit(Decks[Tint%4])); Pot.Quad(At,X*.34,Y*.98,Dash::Circle,Lit(0xfff3d6)); Pot.Quad(At,X*.3,Y*.3,Dash::Circle,Lit(Decks[(Tint+1)%4]));
            return;
        }
        const double Up=FMath::Max(1.2,Least*1.15/(6.*Ahead.Size())); const FVector2D L=Ahead*6.*Up, Br=Aside(Ahead)*6.6*Up;
        for(int Pass=0;Pass<2;Pass++) {
            const FVector2D M=Pass?At:Low; const FLinearColor Skin=Pass?Lit(0xffffff):Under, Tail=Pass?Lit(Decks[Tint%4]):Under;
            Pot.Plain(M+L*.34,M-L*.18+Br,M-L*.22,Skin); Pot.Plain(M+L*.34,M-L*.18-Br,M-L*.22,Skin);
            Pot.Plain(M-L*.55,M-L*.98+Br*.40,M-L*.86,Tail); Pot.Plain(M-L*.55,M-L*.98-Br*.40,M-L*.86,Tail);
            Pot.Quad(M,L,Aside(L)*.15,Dash::Body,Skin);
        }
    };
    for(int j=0;j<Pawn->AirShow.Num();j++) Wings(Pawn->AirShow[j],j<AirCount && AirTraffic(j,Pawn->LastClock).model==Airframe::Balloon,j);
    for(int j=0;j<5;j++) if(Pawn->Wonders.bPlanes) Wings(Pawn->Wonders.Plane[j],false,j);
    if(Pawn->Wonders.bBalloons) for(int j=0;j<Pawn->Wonders.Balloon.Num();j++) Wings(Pawn->Wonders.Balloon[j],true,j);
    Pot.Pour();
}

// ---------------------------------------------------------------- the little round map
// It turns with him, so that ahead is always up. On foot it is close by, the faster he goes the more it shows, and in the air
// it leans back, so that he looks far ahead over the island.
void MapKnows(const std::array<uint64_t,3>& Seen);      // IslandMap.cpp: which places he has found, so that the big map can light up the new ones
void FSketch::Compass()
{
    MapKnows(Pawn->Saga.Seen());
    FChartRoom* Room=Pawn->MapRoom.Get();
    if(!Room || !Room->Ready()) return;
    const auto& G=Pawn->Game;
    AIslandPilot::FZeeView Zee(*Pawn);                 // on the cruise ship at sea he is where she is
    const Pose& Me=G.Player();
    const double R=98., X=126., Y=H-126., Speed=FMath::Abs(Me.speed);
    const bool Up=(G.Aloft() && G.airborne) || G.skydive || G.chute, Sails=G.Sailing(), Aboard=G.rail.aboard>=0;
    // Out at sea or high over it he looks as far as the nearest shore, so that there is always somewhere to go.
    const double Coast=(Up || Sails) && Room->Plan?FMath::Max(0.,Room->Plan->Offing(Me.x,Me.y)):0.;
    const double Want=Up?FMath::Clamp(430.+FMath::Max(0.,Me.z)*.9+Coast*.8,470.,1500.):Aboard?300.:Sails?FMath::Min(210.+Speed*4.,372.)+FMath::Min(Coast*1.25,900.):G.active==Foot?FMath::Min(92.+Speed*4.,140.):FMath::Min(150.+Speed*3.7,376.);
    const double Show=glass::Slide(glass::Id(450),Want,1.7), Lean=glass::Slide(glass::Id(451),Up?1.:0.,1.7);     // metres to the edge, and how far it leans back
    const double K=R/Show, Turn=-Pawn->ViewYaw-PI*.5, C=FMath::Cos(Turn), Sn=FMath::Sin(Turn), Bend=.40*Lean, Low=.42*Lean;
    const FVector2D Mid(X,Y), Him(X,Y+Low*R);
    // A place in the world: turned, and when it leans back what is far away is small and high up.
    const auto On=[&](double Wx,double Wy) {
        const double Dx=(Wx-Me.x)*K, Dy=(Wy-Me.y)*K, U=Dx*C-Dy*Sn, A=-(Dx*Sn+Dy*C)/R, Q=1./FMath::Max(.10,1.+Bend*A);
        return FVector2D(X+U*Q,Y+(Low-A*Q)*R);
    };
    const auto Under=[&](const FVector2D& D) {
        const double T=Low-D.Y/R, Q=1./FMath::Max(.12,1.-Bend*T), U=D.X*Q, V=-T*Q*R;
        return FVector2D(Me.x+(U*C+V*Sn)/K,Me.y+(-U*Sn+V*C)/K);
    };
    const double Night=G.weather.Night(), Rain=G.weather.rain;
    Room->Weather(Night,G.weather.white,G.weather.wet);
    Coin(X,Y,2.*R+16.,White); Disc(X,Y,2.*R+8.,Ink(0x173780));
    // ---- The paper: what is sharp enough for this distance, and the whole island as long as that is not ready.
    {
        const int Rings=Lean>.01?7:1; constexpr int Spokes=64;
        TArray<FVector2D> Desk1,World1; Desk1.Reserve((Rings+1)*Spokes); World1.Reserve((Rings+1)*Spokes);
        static const TArray<FVector2D> Round=[] { TArray<FVector2D> A; for(int i=0;i<Spokes;i++) A.Add(FVector2D(FMath::Cos(i*2.*PI/Spokes),FMath::Sin(i*2.*PI/Spokes))); return A; }();
        for(int n=0;n<=Rings;n++) for(const FVector2D& Way:Round) { const FVector2D D=Way*(R*n/Rings); Desk1.Add((Mid+D)*S); World1.Add(Under(D)); }
        double Reach=Show; if(Lean>.01) Reach=1.e6;
        const FVector2D Ahead=FVector2D(FMath::Cos(Me.yaw),FMath::Sin(Me.yaw))*Me.speed;
        Room->Follow(FVector2D(Me.x,Me.y),Ahead,Reach);
        const auto Paper=[&](FChartPaper& Sheet1,TFunctionRef<FVector2D(const FVector2D&)> Uv,float Alpha) {
            TArray<FCanvasUVTri> Fan; Fan.Reserve(Rings*Spokes*2);
            TArray<FVector2D,TInlineAllocator<512>> Uvs; for(const FVector2D& P:World1) Uvs.Add(Uv(P));
            const FLinearColor Tone(1.f,1.f,1.f,Alpha);
            const auto Add=[&](int A,int B,int D) { FCanvasUVTri T; T.V0_Pos=Desk1[A]; T.V1_Pos=Desk1[B]; T.V2_Pos=Desk1[D]; T.V0_UV=Uvs[A]; T.V1_UV=Uvs[B]; T.V2_UV=Uvs[D]; T.V0_Color=T.V1_Color=T.V2_Color=Tone; Fan.Add(T); };
            for(int n=0;n<Rings;n++) for(int i=0;i<Spokes;i++) { const int J=(i+1)%Spokes, A=n*Spokes; if(n) Add(A+i,A+J,A+Spokes+J); Add(A+i,A+Spokes+J,A+Spokes+i); }
            Sheet2(Sheet1,Fan);
        };
        static double Ripe[2]={};                                    // a scroll comes up softly as soon as all of it is there, and goes at once
        for(int n=0;n<2;n++) Ripe[n]=Room->Rolls[n].bGood?FMath::Min(1.,Ripe[n]+Dt*4.):0.;
        const double In0=Ripe[0], In1=Ripe[1];
        const bool bPlain=!Room->Dress(Room->Whole);                 // then nothing can shine through
        if(In0<.999 && In1<.999) Paper(Room->Whole,[](const FVector2D& P) { return FChartRoom::WholeUV(P.X,P.Y); },1.f);
        if(In0<.999 && In1>.01) Paper(Room->Rolls[1].Paper,[&](const FVector2D& P) { return Room->Rolls[1].UV(P.X,P.Y); },bPlain?1.f:float(In1));
        if(In0>.01) Paper(Room->Rolls[0].Paper,[&](const FVector2D& P) { return Room->Rolls[0].UV(P.X,P.Y); },bPlain?1.f:float(In0));
        Pawn->BlokShow->Kompas(*this,Desk1,World1,Rings,Spokes,Night);      // the island of blocks, with what he built on it
        // Far away the air is light.
        if(Lean>.05) {
            TArray<FCanvasUVTri> Haze; const FLinearColor Sky=FMath::Lerp(Ink(0xcdeafc),Ink(0x24356b),float(Night));
            for(int i=Spokes/2;i<Spokes;i++) {
                const FVector2D &A=Round[i], &B=Round[(i+1)%Spokes]; const auto Tone=[&](double T) { return Faded(Sky,.75*Lean*FMath::Square(FMath::Clamp((T-.45)/.55,0.,1.))); };
                FCanvasUVTri T; T.V0_UV=T.V1_UV=T.V2_UV=FVector2D(.5,.5);
                const FVector2D P[]={A*R,B*R,FVector2D(A.X,A.Y*.4)*R,FVector2D(B.X,B.Y*.4)*R};
                const auto Put=[&](int a,int b,int c) { T.V0_Pos=(Mid+P[a])*S; T.V1_Pos=(Mid+P[b])*S; T.V2_Pos=(Mid+P[c])*S; T.V0_Color=Tone(-P[a].Y/R); T.V1_Color=Tone(-P[b].Y/R); T.V2_Color=Tone(-P[c].Y/R); Haze.Add(T); };
                Put(0,1,3); Put(0,3,2);
            }
            Triangles(Haze,nullptr);
        }
    }
    const auto Inside=[&](double Wx,double Wy,FVector2D& At) { At=On(Wx,Wy); return FVector2D::DistSquared(At,Mid)<FMath::Square(R-6.); };
    // His own lights, a wide beam that fades away.
    if(Night>.1 && (G.Driving() || G.Sailing())) {
        const double A=Me.yaw-Pawn->ViewYaw-PI*.5; TArray<FCanvasUVTri> Beam; const FLinearColor Warm=Ink(0xfff2b8,float(.60*Night)), None=Ink(0xfff2b8,0.f);
        const double Far=FMath::Min(70.*K,R*.6);
        for(int i=-3;i<3;i++) { const double A0=A+i*.11, A1=A+(i+1)*.11; FCanvasUVTri T; T.V0_Pos=Him*S; T.V1_Pos=(Him+FVector2D(FMath::Cos(A0),FMath::Sin(A0))*Far)*S; T.V2_Pos=(Him+FVector2D(FMath::Cos(A1),FMath::Sin(A1))*Far)*S; T.V0_UV=T.V1_UV=T.V2_UV=FVector2D(.5,.5); T.V0_Color=Warm; T.V1_Color=T.V2_Color=None; Beam.Add(T); }
        Triangles(Beam,nullptr);
    }
    // ---- The way: a yellow line with a dark edge, and light arrows that run along it to where he should go.
    TArray<FVector2D> Path;
    const auto& Scout=Pawn->Scout;
    if(Scout.on && Scout.route.Valid() && !Aboard) {
        const auto& Line=Scout.route.line; Path.Add(Him);
        for(size_t i=FMath::Min(Scout.Index()+1,Line.size()-1);i<Line.size();i++) {
            const FVector2D P=On(Line[i].x,Line[i].y), Last=Path.Last();
            if(FVector2D::Distance(P,Mid)>R-4.) {
                // Cut off exactly on the rim.
                double A=0.,B=1.; for(int n=0;n<9;n++) { const double M=(A+B)*.5; if(FVector2D::Distance(FMath::Lerp(Last,P,M),Mid)>R-4.) B=M; else A=M; }
                Path.Add(FMath::Lerp(Last,P,A)); break;
            }
            if(i+1==Line.size() || FVector2D::Distance(P,Last)>2.) Path.Add(P);
        }
        Stroke(Path,11.,Navy); Stroke(Path,6.8,Lemon);
        compass::FPot Pot(*this); double Along=0., Next=FMath::Frac(Now*1.1)*24.+15.;
        for(int i=0;i+1<Path.Num();i++) {
            const FVector2D D=Path[i+1]-Path[i]; const double Long=D.Size(); if(Long<.01) continue;
            const FVector2D L=D/Long, Br=compass::Aside(L);
            for(;Next<Along+Long;Next+=24.) { const FVector2D P=Path[i]+L*(Next-Along); Pot.Plain(P+L*3.6,P-L*2.2+Br*2.9,P-L*.6,White); Pot.Plain(P+L*3.6,P-L*.6,P-L*2.2-Br*2.9,White); }
            Along+=Long;
        }
        Pot.Pour();
    }
    // The zip lines over the city, red and blue, and the giraffes they hang on: as far as the glass reaches.
    if(!G.Swimming()) {
        const auto Posts=kabel::Posts(); Dash::Part Neck=Dash::Kaart::Giraffe; Neck.X+=Dash::Other;
        for(const kabel::Line& Each:kabel::Lines()) {
            const Waypoint &P0=Each.path[0].front(),&Q0=Each.path[0].back(); const double Long=std::hypot(Q0.x-P0.x,Q0.y-P0.y);
            if(std::hypot((P0.x+Q0.x)*.5-Me.x,(P0.y+Q0.y)*.5-Me.y)>Long*.5+R*2.2/FMath::Max(.05,K)) continue;
            for(int e:{0,1}) {
                const Waypoint &P1=Each.path[e].front(),&Q1=Each.path[e].back(); TArray<FVector2D> Run; FVector2D At;
                for(int n=0;n<=48;n++) { if(Inside(P1.x+(Q1.x-P1.x)*n/48.,P1.y+(Q1.y-P1.y)*n/48.,At)) Run.Add(At); else if(Run.Num()) break; }
                if(Run.Num()>1) { Stroke(Run,4.6,Ink(0x102246,.5f)); Stroke(Run,2.6,Ink(e?0x2f8bff:0xff5031)); }
            }
        }
        for(int i=0;i<int(Posts.size());i++) if(i!=0 && i!=7 && i!=11) if(FVector2D At;Inside(Posts[i].x,Posts[i].y,At)) Mark(Neck,At.X,At.Y-9.,30.,33.);
    }
    Living(Inside,9.,Night);
    // ---- Small pictures that would lie on top of one another step aside, each its own way.
    struct FSign { FVector2D At,Own; double Size; int Id; double Weight; TFunction<void(double,double)> Draw; };
    TArray<FSign,TInlineAllocator<24>> Signs;
    const auto Put=[&](int Id,double Wx,double Wy,double Size,double Weight,TFunction<void(double,double)>&& Draw) {
        FVector2D At=On(Wx,Wy); if(FVector2D::Distance(At,Mid)>R-10.) return;
        Signs.Add({At,At,Size,Id,Weight,MoveTemp(Draw)});
    };
    // Along the rim: what he cannot see from here.
    struct FRim { double Angle; int Weight; FLinearColor Rim; TFunction<void(double,double,double)> Draw; };
    TArray<FRim,TInlineAllocator<8>> Rims;
    const auto Edge=[&](double Wx,double Wy,int Weight,FLinearColor Tone,TFunction<void(double,double,double)>&& Draw) { const FVector2D D=On(Wx,Wy)-Him; Rims.Add({FMath::Atan2(D.Y,D.X),Weight,Tone,MoveTemp(Draw)}); };
    const auto Seen=[&](double Wx,double Wy) { return FVector2D::Distance(On(Wx,Wy),Mid)<=R-10.; };
    if(!Pawn->Contest.Active()) {
        const auto& All=Atlas::Spots();
        for(int i=0;i<int(All.size());i++) {
            const island::Spot& Each=All[i];
            const bool Found=Pawn->Saga.Found(Each.mark);
            const Dash::Part Picture=Emblem(FString(UTF8_TO_TCHAR(Each.name)),Each.sort);
            // Where he has not been yet the picture is still a shadow, blue as the evening.
            Put(300+i,Each.x,Each.y,31.,Each.rank?.7:1.,[this,Picture,Found](double A,double B) { Mark(Picture,A,B,36.,34.,0.,Found?FLinearColor::White:FLinearColor(.16f,.24f,.52f)); });
        }
        for(int i=0;i<int(Stations().size());i++) { const RailPoint Q=RailAt(Stations()[i].at); Put(100+i,Q.x,Q.y,17.,.6,[this](double A,double B) { Coin(A,B,17.,White); Mark(Dash::Play::Train,A,B-1.,17.,16.); }); }
        // His own rides, wherever he left them: the last one also when it is far away.
        int Last=-1; double Least=1.e18; TArray<TPair<double,int>,TInlineAllocator<64>> Mine;
        for(int i=1;i<VehicleCount;i++) if(G.present[i] && i!=G.active) {
            const Pose& P=G.fleet[i]; const double D=FMath::Square(P.x-Me.x)+FMath::Square(P.y-Me.y);
            if(D<Least && D>25.) { Least=D; Last=i; }
            if(D>64. && D<FMath::Square(300.)) Mine.Emplace(D,i);
        }
        Mine.Sort([](const TPair<double,int>& A,const TPair<double,int>& B) { return A.Key<B.Key; });
        for(int k=0;k<Mine.Num() && k<5;k++) {         // the nearest five: his whole garage would cover the map
            const int i=Mine[k].Value; const Pose& P=G.fleet[i]; const Dash::Part Picture=Family(G.KindOf(Vehicle(i)));
            Put(120+i,P.x,P.y,20.,.8,[this,Picture](double A,double B) { Coin(A,B,21.,Mint); Mark(Picture,A,B-.5,19.,18.); });
        }
        if(G.active==Foot && Last>0 && !G.Hauled() && !Seen(G.fleet[Last].x,G.fleet[Last].y)) {
            const Dash::Part Picture=Family(G.KindOf(Vehicle(Last)));
            Edge(G.fleet[Last].x,G.fleet[Last].y,1,Mint,[this,Picture](double A,double B,double D) { Mark(Picture,A,B-1.,D*.94,D*.88); });
        }
        if(Pawn->bStory) {
            int Calls=-1; double Near=1.e18;
            for(int i=1;i<int(Who::Flip);i++) {
                const Friend& F=FriendOf(Who(i)); const int Job=Pawn->Saga.OfferOf(Who(i)); const bool Asks=Job>=0 && Job<StoryQuests && Pawn->Saga.Asks();
                Put(200+i,F.x,F.y,30.,1.6,[this,i,Asks](double A,double B) {
                    Face(Who(i),A,B,30.,Asks?Lemon:Ink(0xffc27a));
                    if(Asks) { const double Hop=FMath::Abs(FMath::Sin(Now*3.))*3.; Coin(A+12.,B-14.-Hop,17.,Coral); Label(TEXT("!"),A+11.7,B-14.3-Hop,13.5,White,true); }
                });
                const double D=FMath::Square(F.x-Me.x)+FMath::Square(F.y-Me.y); if(Asks && D<Near) { Near=D; Calls=i; }
            }
            if(Calls>0 && !Scout.on) { const Friend& F=FriendOf(Who(Calls)); if(!Seen(F.x,F.y)) Edge(F.x,F.y,2,Ink(0xffc27a),[this,Calls](double A,double B,double D) { Mark(Dash::Play::Face[Calls-1],A,B,D*.94,D*.94,0.,FLinearColor::White,true); }); }
            if(Pawn->Saga.Asks()) for(int i=0;i<Pawn->Lore.Circles.Num();i++) if(Pawn->Saga.Open(Pawn->Lore.CircleJob[i])) {
                const FVector P=Pawn->Lore.Circles[i]->GetRelativeLocation()*.01;
                Put(240+i,P.X,P.Y,24.,1.2,[this](double A,double B) { Mark(Dash::Play::Gift,A,B,26.,26.); });
            }
        }
        // His dog: its face, and an arrow when it is not with him.
        if(G.pet.Visible() && G.pet.met && G.pet.ride<0) {
            const Pose P=G.pet.World(G); const int Breed=G.pet.breed; const double Far=FMath::Sqrt(FMath::Square(P.x-Me.x)+FMath::Square(P.y-Me.y));
            if(!Seen(P.x,P.y)) Edge(P.x,P.y,1,Ink(0xffd9a0),[this,Breed](double A,double B,double D) { Dog(Breed,A,B,D*.96); });
            else if(Far*K>17.) Put(260,P.x,P.y,22.,1.4,[this,Breed](double A,double B) { Coin(A,B,24.,White); Dog(Breed,A,B,22.); });
            else { const FVector2D At=On(P.x,P.y); Disc(At.X,At.Y+.8,6.6,Faded(Navy,.5)); Disc(At.X,At.Y,6.6,White); Disc(At.X,At.Y,4.8,Ink(0xd98a3d)); }
        }
        // Somebody needs help: the place of the call beats red and blue.
        if(G.call.stage>0 && G.call.stage<4 && G.call.story>=0) {
            const Pose& P=G.call.Target(); const bool Fire=G.call.service==Service::Fire; const FLinearColor Tone=FMath::Frac(Now*1.7)<.5?Coral:Ink(0x2f8bff);
            const Dash::Part Picture=Fire?Dash::Play::Flame:Dash::Play::Siren;
            if(Seen(P.x,P.y)) {
                const FVector2D At=On(P.x,P.y); const double T=FMath::Frac(Now*1.1); Stamp(Dash::Ring,At.X,At.Y,26.+46.*T,26.+46.*T,Faded(Tone,1.-T));
                Put(270,P.x,P.y,34.,3.,[this,Picture](double A,double B) { Mark(Picture,A,B-2.,38.+Beat*2.,38.+Beat*2.); });
            } else Edge(P.x,P.y,4,Tone,[this,Picture](double A,double B,double D) { Mark(Picture,A,B-1.,D*.98,D*.98); });
        }
        FVector Goal; double Reach=0.;
        if(Pawn->LedTo(Goal,Reach) && !(G.call.stage>0 && G.call.stage<4 && G.call.story>=0 && !Pawn->Lore.bPin)) {
            const Dash::Part Picture=Pawn->Lore.bPin?Dash::Play::Pin:Dash::Play::Star;
            if(Seen(Goal.X,Goal.Y)) Put(271,Goal.X,Goal.Y,38.,4.,[this,Picture](double A,double B) { const double T=FMath::Frac(Now*.9); Stamp(Dash::Ring,A,B,28.+38.*T,28.+38.*T,Faded(Lemon,.9*(1.-T))); Mark(Picture,A,B-4.,42.+Beat*2.,42.+Beat*2.); });
            else Edge(Goal.X,Goal.Y,5,Lemon,[this,Picture](double A,double B,double D) { Mark(Picture,A,B-1.,D*1.02+Beat,D*1.02+Beat); });
        }
    }
    for(int Pass=0;Pass<5;Pass++) for(int i=0;i<Signs.Num();i++) {
        FSign& A=Signs[i];
        for(int k=i+1;k<Signs.Num();k++) {
            FSign& B=Signs[k]; FVector2D D=B.At-A.At; const double Room1=(A.Size+B.Size)*.46, Long=D.Size();
            if(Long>=Room1) continue;
            D=Long>.5?D/Long:FVector2D(FMath::Cos(B.Id*2.4),FMath::Sin(B.Id*2.4));
            const double Push=(Room1-Long)*.6, Sum=A.Weight+B.Weight; A.At-=D*Push*B.Weight/Sum; B.At+=D*Push*A.Weight/Sum;
        }
        // And nobody lies on him.
        FVector2D D=A.At-Him; const double Long=D.Size(), Room1=A.Size*.5+12.;
        if(Long<Room1) A.At=Him+(Long>.5?D/Long:FVector2D(0.,-1.))*Room1;
        D=A.At-Mid; if(D.Size()>R-7.) A.At=Mid+D.GetSafeNormal()*(R-7.);
    }
    Signs.Sort([](const FSign& A,const FSign& B) { return A.Weight<B.Weight; });
    for(const FSign& Each:Signs) {
        const double Dx=glass::Slide(glass::Id(460,Each.Id),Each.At.X-Each.Own.X,8.), Dy=glass::Slide(glass::Id(461,Each.Id),Each.At.Y-Each.Own.Y,8.);
        Each.Draw(Each.Own.X+Dx,Each.Own.Y+Dy);
    }
    // ---- The glass: rain that falls on it, flakes that float by, and light along the rim, as on a watch.
    if(Rain>.05) for(int i=0;i<7;i++) {
        const double T=Now*.9+i*.143, Age=FMath::Frac(T); const int N=int(T)*7+i; const double A=N*2.39996, D=R*.88*FMath::Sqrt(FMath::Frac(N*.61803));
        Stamp(Dash::Thin,X+FMath::Cos(A)*D,Y+FMath::Sin(A)*D,5.+22.*Age,5.+22.*Age,Ink(0xdff3ff,float(.75*Rain*(1.-Age))));
    }
    if(G.weather.snow>.05) for(int i=0;i<11;i++) {
        const double T=Now*(.10+.02*(i%4))+i*.37, Fy=FMath::Frac(T)*2.-1., Fx=FMath::Sin(i*7.3+Now*.5)*.12+FMath::Frac(i*.377)*1.7-.85;
        if(Fx*Fx+Fy*Fy<.84) Stamp(Dash::Blur,X+Fx*R,Y+Fy*R,7.+i%3*2.,7.+i%3*2.,Ink(0xffffff,float(.95*G.weather.snow)));
    }
    Stamp(Dash::Thin,X,Y,2.*R+8.,2.*R+8.,Ink(0x173780));      // a soft dark line where the paper ends
    Stamp(Dash::Glint,X,Y,2.*R,2.*R,Faded(White,.34)); Stamp(Dash::Halo,X,Y,2.*R+16.,2.*R+16.,Faded(White,.9));
    if(G.siren) { const FLinearColor A=FMath::Frac(Now*2.)<.5?Coral:Ink(0x2f8bff); Stamp(Dash::Ring,Him.X,Him.Y,44.+5.*Beat,44.+5.*Beat,Faded(A,.9)); }
    Coin(Him.X,Him.Y,31.,White); Stamp(Dash::Nav,Him.X,Him.Y-1.,25.,25.,Blue,FMath::RadiansToDegrees(Me.yaw-Pawn->ViewYaw));
    // North, so that the big map and the small one belong together, and the key that opens it.
    const double N=Turn-PI*.5;
    Coin(X+FMath::Cos(N)*(R+4.),Y+FMath::Sin(N)*(R+4.),25.,Coral); Label(TEXT("N"),X+FMath::Cos(N)*(R+4.),Y+FMath::Sin(N)*(R+4.)-.5,15.,White);
    // The arrows along the rim: the most important one where it belongs, the others beside it.
    Rims.Sort([](const FRim& A,const FRim& B) { return A.Weight>B.Weight; });
    for(int i=0;i<Rims.Num() && i<4;i++) {
        FRim& Each=Rims[i];
        for(int Pass=0;Pass<4;Pass++) for(int k=0;k<i;k++) { const double Off=FMath::UnwindRadians(Each.Angle-Rims[k].Angle); if(FMath::Abs(Off)<.40) Each.Angle=Rims[k].Angle+(Off<0.?-.40:.40); }
        const FVector2D Way(FMath::Cos(Each.Angle),FMath::Sin(Each.Angle)), At=Mid+Way*(R-3.), Side=compass::Aside(Way); const double D=i==0 && Each.Weight>=4?36.:29.;
        compass::FPot Pot(*this); const FVector2D Tip=At+Way*(D*.5+9.+Beat*1.2);
        Pot.Plain(Tip+Way*3.,At+Way*D*.30+Side*(D*.40+2.),At+Way*D*.30-Side*(D*.40+2.),White); Pot.Plain(Tip,At+Way*D*.30+Side*D*.36,At+Way*D*.30-Side*D*.36,Each.Rim); Pot.Pour();
        Coin(At.X,At.Y,D+4.,White); Disc(At.X,At.Y,D,Each.Rim); Each.Draw(At.X,At.Y,D);
    }
#if __has_include("IslandSamen.h")
    SamenPins([&](double Wx,double Wy) { const FVector2D D=On(Wx,Wy)-Mid; return Mid+D.GetSafeNormal()*FMath::Min(D.Size(),R-4.); },30.,false);      // who plays along
#endif
    // The next bend: a small sign over the map that grows when it comes near. Only on the road, and only when it matters.
    if(Scout.on && Scout.route.roads && G.Driving() && !Scout.there && Speed>3.) {
        const double Bent=Scout.turn, Far=Scout.turnIn; const bool Soon=FMath::Abs(Bent)>.55 && Far<FMath::Max(70.,Speed*4.5) && Far>2.;
        const double Pop=glass::Slide(glass::Id(454),Soon?1.:0.,9.,0.);
        static double Kept=0.; if(Soon) Kept=Bent;
        if(Pop>.02) {
            const double D=(46.+10.*FMath::Clamp(1.-Far/60.,0.,1.))*Pop, Sx=X, Sy=Y-R-10.;
            Coin(Sx,Sy,D+7.,White); Coin(Sx,Sy,D,Lemon);
            const double A=-PI*.5+FMath::Clamp(Kept,-2.4,2.4), Q=D/52.; const FVector2D Foot1(Sx-FMath::Cos(A)*7.*Q,Sy+15.*Q), Knee(Foot1.X,Sy-1.*Q), Way(FMath::Cos(A),FMath::Sin(A)), Head=Knee+Way*13.*Q;
            Stroke({Foot1,Knee,Head},8.*Q,Navy); Disc(Foot1.X,Foot1.Y,8.*Q,Navy);
            compass::FPot Pot(*this); const FVector2D Br=compass::Aside(Way); Pot.Plain(Head+Way*11.*Q,Head+Br*10.*Q,Head-Br*10.*Q,Navy); Pot.Pour();
        }
    }
    if(!Pawn->Contest.Active()) {
        // The wheel, with its button. Until he has found it, it is large and hops.
        const bool Knows=Pawn->Wiel.Knows[Pawn->bPad].Knows(wiel::HetWiel,Pawn->Wiel.Today.day); const double Grown=glass::Slide(glass::Id(455),Knows?0.:1.,5.), Hop=Grown*6.*FMath::Abs(FMath::Sin(Now*2.6))*FMath::Max(0.,FMath::Sin(Now*.7)), D=46.+20.*Grown;
        WielSign(X-72.,Y+74.-Hop,D); Key(Pad?TEXT("Touch"):TEXT("Tab"),X-72.+D*.52,Y+74.+D*.36-Hop,26.+6.*Grown);
    }
}

// Through the periscope or a telescope: round glass in a ring of brass, dark about it, and marks along the top that slide past as he looks round.
void FSketch::Kijker() const
{
    static double In=0.;
    const auto& Life=Pawn->HomeLife;
    const bool bLooks=Life.Scope>0. && Pawn->Game.active==Foot;
    In=FMath::Clamp(In+(bLooks?Dt/.28:-Dt/.16),0.,1.);
    if(In<=0. || (!bLooks && In<.35)) { if(!bLooks) In=0.; return; }
    static bool bDeep=false; if(bLooks) bDeep=Life.bDeep;
    compass::FPot Pot(*this);
    const double K=FMath::SmoothStep(0.,1.,In), R=H*.465*(1.5-.5*K), C=FMath::Min(R*(bDeep?1.02:.66),FMath::Max(0.,W*.485-R));
    const FVector2D M(W*.5,H*.5);
    // Two rounds of glass: with the periscope one long window, with a telescope for two eyes.
    const auto Edge=[&](double A) {
        const double Co=FMath::Abs(FMath::Cos(A)), Si=FMath::Abs(FMath::Sin(A)), Round=C*Co+FMath::Sqrt(FMath::Max(0.,R*R-C*C*Si*Si));
        return bDeep && Si>1.e-6 && R*Co/Si<=C?R/Si:Round;
    };
    constexpr int N=96;
    const FLinearColor Dark=Ink(0x050b1c,.985f*float(K)), Clear=Ink(0x050b1c,0.f);
    for(int i=0;i<N;i++) {
        const double A=i*2.*PI/N, B=(i+1)*2.*PI/N, Ra=Edge(A), Rb=Edge(B);
        const FVector2D Da(FMath::Cos(A),FMath::Sin(A)), Db(FMath::Cos(B),FMath::Sin(B));
        const auto Band=[&](double From,double To,FLinearColor Ca,FLinearColor Cb,FLinearColor Cc,FLinearColor Cd) {      // from so far out to so far out, in units of the picture
            const FVector2D P0=M+Da*(Ra+From),P1=M+Db*(Rb+From),P2=M+Db*(Rb+To),P3=M+Da*(Ra+To);
            Pot.Plain(P0,P1,P2,Ca,Cb,Cc); Pot.Plain(P0,P2,P3,Ca,Cc,Cd);
        };
        const auto Brass=[&](double At,double Up) { return Faded(Mixed(Ink(0x6e4413),Ink(0xffe2a0),FMath::Pow(.5-.5*FMath::Sin(At)*Up,1.6)),K); };
        const FLinearColor Half=Faded(Dark,.55);
        Band(-58.,-12.,Clear,Clear,Half,Half); Band(-12.,0.,Half,Half,Dark,Dark);
        Band(0.,9.,Brass(A,-1.),Brass(B,-1.),Brass(B,1.),Brass(A,1.)); Band(9.,22.,Brass(A,1.),Brass(B,1.),Brass(B,.4),Brass(A,.4)); Band(22.,27.,Brass(A,.4),Brass(B,.4),Dark,Dark);
        Band(27.,W,Dark,Dark,Dark,Dark);
    }
    if(bDeep) {
        const double View=FMath::RadiansToDegrees(Pawn->ViewYaw), Wide=FMath::Tan(FMath::DegreesToRadians(36.));
        for(int k=-9;k<=9;k++) {
            const double Mark10=(FMath::FloorToDouble(View/5.)+k)*5., Off=Mark10-View; if(FMath::Abs(Off)>33.) continue;
            const double X=M.X+FMath::Tan(FMath::DegreesToRadians(Off))/Wide*W*.5; if(FMath::Abs(X-M.X)>C+R*.25) continue;
            const bool bLong=FMath::Abs(FMath::Fmod(Mark10,15.))<.1; const double Fade=K*FMath::Clamp(1.4-FMath::Abs(X-M.X)/FMath::Max(1.,C+R*.25)*1.4,0.,1.), Y=M.Y-R+16.;
            const FLinearColor Ink1=Ink(0xffe9b0,float(.85*Fade));
            Pot.Quad({X,Y+(bLong?11.:6.)},{0.,bLong?11.:6.},{bLong?1.8:1.2,0.},Dash::Flat,Ink1);
        }
        Pot.Plain({M.X-8.,M.Y-R+44.},{M.X+8.,M.Y-R+44.},{M.X,M.Y-R+57.},Ink(0xffd04a,float(K)));
    }
    Pot.Pour();
}
