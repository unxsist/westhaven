// Where he can walk in. The halls of the towers: a floor of eight tiles that play a tune under his feet, a machine that hands out
// balls, a sofa that throws him up (lobby() in Tools/gevel/torens.py). And three big rooms (zalen.py): the church with an organ for his
// feet, the library with a book to jump on, the toy shop with a train and a bear. Sliding doors are ordinary leaves (IslandGevel.cpp).
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "IslandStir.h"

double IslandTune(const TCHAR* Key,double Value);                  // the numbers behind a line of the photo list (IslandTale.cpp)

using namespace island;

// By day a hall lives on what falls in through its door, and that is little: whoever stands on the steps looks into a dark hole. Two
// lamps go along to the hall he is nearest to. After dark they are out: then the lanterns of the house itself burn (IslandWeather.cpp).
template<class TGevel> static void HallLamps(TGevel& G,AActor* Pilot,const FVector& Eye,double Day)
{
    int Best=-1; double Least=18.;
    if(Day>.02) for(int h=0;h<G.Halls.Num();h++) {
        const auto& H=G.Halls[h];
        if(FMath::Abs(Eye.Z-H.At.Z)>H.High+3.) continue;
        const FVector Mid=H.At-FVector(FMath::Cos(H.Yaw),FMath::Sin(H.Yaw),0.)*H.Deep*.5;
        const double Far=FMath::Max(0.,FVector::Dist2D(Eye,Mid)-.5*FMath::Max(H.Wide,H.Deep));
        if(Far<Least) { Least=Far; Best=h; }
    }
    for(int k=0;k<2;k++) {
        auto*& Lamp=G.Room[k];
        const auto* H=Best<0?nullptr:&G.Halls[Best];
        const bool bOn=H && (!k || FMath::Max(H->Wide,H->Deep)>8.);
        if(!bOn) { if(Lamp && Lamp->IsVisible()) Lamp->SetVisibility(false); continue; }
        if(!Lamp) {
            Lamp=NewObject<UPointLightComponent>(Pilot); Lamp->SetupAttachment(Pilot->GetRootComponent()); Lamp->SetMobility(EComponentMobility::Movable);
            Lamp->IntensityUnits=ELightUnits::Candelas; Lamp->Intensity=0.f; Lamp->SourceRadius=30.f; Lamp->SpecularScale=.25f; Lamp->CastShadows=false; Lamp->SetUsingAbsoluteLocation(true); Lamp->RegisterComponent();
            Lamp->SetLightColor(FLinearColor(1.f,.90f,.74f));
        }
        const FVector2D Out(FMath::Cos(H->Yaw),FMath::Sin(H->Yaw)),Side(Out.Y,-Out.X);
        const bool bWide=H->Wide>H->Deep,bPair=FMath::Max(H->Wide,H->Deep)>8.;
        const double Off=bPair?(k?.25:-.25)*FMath::Max(H->Wide,H->Deep):0.,X=bWide?Off:0.,Y=-H->Deep*.5+(bWide?0.:Off),Up=FMath::Min(H->High*.6,4.2);      // well below the ceiling, or a white spot burns above it
        Lamp->SetWorldLocation(FVector(H->At.X+Side.X*X+Out.X*Y,H->At.Y+Side.Y*X+Out.Y*Y,H->At.Z+Up)*100.);
        Lamp->SetAttenuationRadius(float(100.*FMath::Clamp(.62*FMath::Max(H->Wide,H->Deep)+Up*.5,4.5,14.)));
        Lamp->SetIntensity(float(IslandTune(TEXT("hallamp"),2.4)*Up*Up*Day*(1.-FMath::SmoothStep(12.,18.,Least))));
        if(!Lamp->IsVisible()) Lamp->SetVisibility(true);
    }
}

void AIslandPilot::AnimateHalls(double Dt)
{
    auto& G=Gevel;
    if(!G.Halls.Num()) return;
    const double T=Game.time;
    // The tile that lights up goes out again.
    for(int k=0;k<G.Tiles.Num();k++) if(G.Tiles[k] && G.Tiles[k]->IsVisible() && (T>G.TileTill[k] || G.TileTill[k]>T+2.)) G.Tiles[k]->SetVisibility(false);
    const Pose& P=Game.Player();
    const bool bFoot=Game.active==Foot && !Game.space.aboard && !Game.Swimming();
    const FVector Me(P.x,P.y,P.z),Eye=Camera->GetComponentLocation()*.01;
    HallLamps(G,this,Eye,1.-Game.weather.Night());
    auto& Dice=Effects.Random;
    static const int Scale[8]={0,2,4,5,7,9,11,12};
    for(int h=0;h<G.Halls.Num();h++) {
        auto& H=G.Halls[h];
        if(FVector::DistSquared2D(Eye,H.At)>45.*45.) continue;
        const FVector2D Out(FMath::Cos(H.Yaw),FMath::Sin(H.Yaw)),Side(Out.Y,-Out.X);
        const auto On=[&](double X,double Y,double Up) { return FVector(H.At.X+Side.X*X+Out.X*Y,H.At.Y+Side.Y*X+Out.Y*Y,H.At.Z+Up); };
        const double Near=FMath::Square(FMath::Clamp(1.-FVector::Dist(Eye,H.At)/32.,0.,1.));
        const bool bOrgan=H.Kind==4;
        // ---- The floor of a tower and the pedals of the organ: he himself is walker 0, his friends come after him.
        const int Walkers=H.Kind==0 || bOrgan?FMath::Min(4,1+G.Others.Num()):0;
        for(int w=0;w<Walkers;w++) {
            int Tile=-1;
            const FVector Who=w?G.Others[w-1]:Me;
            if(w || (bFoot && !Game.airborne)) {
                const FVector2D Rel(Who.X-H.At.X,Who.Y-H.At.Y); const double X=Rel.X*Side.X+Rel.Y*Side.Y,Y=Rel.X*Out.X+Rel.Y*Out.Y;
                if(FMath::Abs(Who.Z-H.At.Z)<.6) {
                    if(!bOrgan && FMath::Abs(X)<1.05 && Y<-.32 && Y>-3.20) Tile=FMath::Clamp(int((-Y-.32)/.36),0,7);
                    if(bOrgan && FMath::Abs(X)<2.55 && Y<-20.2 && Y>-22.0) Tile=FMath::Clamp(int(X/.62+4.),0,7);
                }
            }
            if(Tile>=0 && Tile!=H.Last[w]) {
                const FVector Mid=bOrgan?On((Tile-3.5)*.62,-21.1,.082):On(0.,-.32-.36*(Tile+.5),.03);
                const double Here=FMath::Square(FMath::Clamp(1.-FVector::Dist(Eye,Mid)/32.,0.,1.));
                const FLinearColor Tint=FLinearColor::MakeFromHSV8(uint8(Tile*30),185,255);
                H.Rang[Tile]=T;
                if(Here>.01) {
                    if(bOrgan) {                             // a voice of three pipes at once, deep and full
                        const double Low=FMath::Pow(2.,(Scale[Tile]-12)/12.);
                        Sounds.Play(ESound::piano_note,.75*Here,0.,Low); Sounds.Play(ESound::piano_note,.40*Here,0.,Low*2.); Sounds.Play(ESound::piano_note,.26*Here,0.,Low*3.); Sounds.Play(ESound::horn_boat,.10*Here,0.,Low*2.6);
                        const double Top=1.9+2.*(1.25+.95*FMath::Abs(Tile-3.5)/3.5);
                        for(int n=0;n<9;n++) Effects.Emit(On((Tile-3.5)*.62,-23.,Top+.1),{Dice.FRandRange(-.5f,.5f),Dice.FRandRange(-.5f,.5f),Dice.FRandRange(1.f,2.6f)},Tint,n%3?EIslandMask::Core:EIslandMask::Paper,1.8,.07,.03,.5);
                    } else {
                        Sounds.Play(ESound::piano_note,.7*Here,0.,FMath::Pow(2.,(Scale[Tile]+(H.Key%5)-4)/12.));
                        for(int n=0;n<6;n++) Effects.Emit(Mid+FVector(Side,0.)*Dice.FRandRange(-.9f,.9f)+FVector(0.,0.,.05),{Dice.FRandRange(-.3f,.3f),Dice.FRandRange(-.3f,.3f),Dice.FRandRange(1.f,2.f)},Tint,EIslandMask::Core,.8,.045,.02,1.2);
                    }
                }
                if(G.Tiles.IsValidIndex(Tile) && G.Tiles[Tile]) {
                    G.Tiles[Tile]->SetWorldTransform(FTransform(FRotator(0.,FMath::RadiansToDegrees(H.Yaw)-90.,0.),Mid*100.,bOrgan?FVector(.55,1.56,.02):FVector(1.84,.34,.02))); G.Tiles[Tile]->SetVisibility(true); G.TileTill[Tile]=T+.5;
                }
                // Up the whole scale without a mistake: the hall is glad.
                if(!w) {
                    H.Run=Tile==H.Run?H.Run+1:Tile==0?1:0;
                    if(H.Run==8) {
                        H.Run=0; Sounds.Play(ESound::chime_win,.5*Here);
                        for(int n=0;n<60;n++) Effects.Emit(bOrgan?On(Dice.FRandRange(-4.f,4.f),-16.-6.*Dice.FRand(),6.5):On(Dice.FRandRange(-1.f,1.f)*H.Wide*.4,-H.Deep*Dice.FRand(),H.High-.3),{Dice.FRandRange(-.6f,.6f),Dice.FRandRange(-.6f,.6f),Dice.FRandRange(-1.f,0.f)},FLinearColor::MakeFromHSV8(uint8(n*31%256),190,255),EIslandMask::Paper,bOrgan?6.:3.4,.06,0.,1.1,Dice.FRandRange(-6.f,6.f));
                    }
                }
            }
            H.Last[w]=Tile;
        }
        const auto Pose_=[&](int Which,double X,double Y,double Up,const FQuat& Turn) { if(H.Parts.IsValidIndex(Which) && H.Parts[Which]) H.Parts[Which]->SetWorldLocationAndRotation(On(X,Y,Up)*100.,FQuat(FRotator(0.,FMath::RadiansToDegrees(H.Yaw)-90.,0.))*Turn); };
        // The pipes hop on their own note.
        if(bOrgan) for(int k=0;k<8;k++) { const double S=T-H.Rang[k]; if(S<1.4) Pose_(k,(k-3.5)*.62,-23.,1.9+.30*FMath::Abs(FMath::Sin(S*9.))*FMath::Exp(-S*3.2),FQuat(FVector::ForwardVector,.05*FMath::Sin(S*17.)*FMath::Exp(-S*3.))); }
        // Where he is, in this room.
        const FVector2D From(Me.X-H.At.X,Me.Y-H.At.Y); const double Hx=From.X*Side.X+From.Y*Side.Y,Hy=From.X*Out.X+From.Y*Out.Y;
        const bool bInside=Hy<.2 && Hy>-H.Deep-.3 && FMath::Abs(Hx)<H.Wide*.5+.3 && FMath::Abs(Me.Z-H.At.Z)<4.;
        // A thing to jump on: higher every time. Returns true on the bounce itself.
        const auto Springs=[&](double X,double Y,double Half,double Long,double Up,double Least,double More) {
            if(!bFoot || Dt<=0. || Game.airborne || Game.riding>=0 || FMath::Abs(Hx-X)>Half || FMath::Abs(Hy-Y)>Long || FMath::Abs(Me.Z-H.At.Z-Up)>.16) return false;
            H.Boing=T-H.Sat<2.4 && T>H.Sat?FMath::Min(1.,H.Boing+.25):0.; H.Sat=T;
            Game.fleet[Foot].vz=Least+More*H.Boing; Game.airborne=true;
            return true;
        };
        // ---- The library: a book as big as a bed throws him up, and small books fly out of it like birds.
        if(H.Kind==2) {
            if(Springs(-3.6,-5.2,1.8,1.2,.42,5.4,2.2)) {
                Sounds.Play(ESound::boing,.6,0.,.8+.3*H.Boing); Sounds.Play(ESound::whoosh,.3,0.,1.5);
                if(T>H.Next) { H.Next=T+9.5; Sounds.Play(ESound::magic_sparkle,.5); }
                for(int n=0;n<14;n++) Effects.Emit(On(-3.6+Dice.FRandRange(-1.4f,1.4f),-5.2+Dice.FRandRange(-1.f,1.f),.5),{Dice.FRandRange(-.8f,.8f),Dice.FRandRange(-.8f,.8f),Dice.FRandRange(1.2f,3.2f)},FLinearColor(1.f,.97f,.88f),EIslandMask::Paper,2.2,.09,0.,1.6,Dice.FRandRange(-5.f,5.f));
            }
            const double S=9.5-(H.Next-T);                   // seconds since they flew out
            if(S>=0. && S<9.6) for(int k=0;k<6;k++) {
                const double U=S-.18*k,Up_=FMath::SmoothStep(0.,1.4,U)*(1.-FMath::SmoothStep(7.4,9.1,U)),A=U*(1.5+.13*k)+k*1.05,R=(1.3+.32*k)*Up_;
                const double X=-3.6+2.2*Up_+R*1.5*FMath::Cos(A),Y=-5.2+R*FMath::Sin(A),Z_=.55+Up_*(1.5+.28*k+.22*FMath::Sin(U*2.1+k));
                const double Dx=-1.5*FMath::Sin(A),Dy=FMath::Cos(A),Lift=.15+.75*FMath::Sin(U*(13.+k));
                const FQuat Course=FQuat(FVector::UpVector,FMath::Atan2(-Dx,Dy))*FQuat(FVector::RightVector,-.35);
                for(int e=0;e<2;e++) {
                    const int At_=k*2+e; if(!H.Parts.IsValidIndex(At_) || !H.Parts[At_]) continue;
                    const bool bFlies=U>.02 && U<9.;
                    if(H.Parts[At_]->IsVisible()!=bFlies) H.Parts[At_]->SetVisibility(bFlies);
                    if(bFlies) Pose_(At_,X,Y,Z_,Course*(e?FQuat(FVector::RightVector,Lift)*FQuat(FVector::UpVector,PI):FQuat(FVector::RightVector,-Lift)));
                }
            }
        }
        // ---- The toy shop: a train that goes round and round, a drum to jump on and a bear that waves.
        if(H.Kind==3) {
            constexpr double Mx=8.2,My=9.3,R=.5,A0=My-R-.25,Q0=R*HALF_PI,B0=2.*(Mx-R),Whole=2.*A0+2.*Q0+B0;
            const auto Track=[&](double S,double& X,double& Y,double& Dx,double& Dy) {
                if(S<A0) { X=-Mx; Y=-.25-S; Dx=0.; Dy=-1.; return; } S-=A0;
                if(S<Q0) { const double A=S/R; X=-Mx+R-R*FMath::Cos(A); Y=-My+R-R*FMath::Sin(A); Dx=FMath::Sin(A); Dy=-FMath::Cos(A); return; } S-=Q0;
                if(S<B0) { X=-Mx+R+S; Y=-My; Dx=1.; Dy=0.; return; } S-=B0;
                if(S<Q0) { const double A=S/R; X=Mx-R+R*FMath::Sin(A); Y=-My+R-R*FMath::Cos(A); Dx=FMath::Cos(A); Dy=FMath::Sin(A); return; } S-=Q0;
                X=Mx; Y=-My+R+S; Dx=0.; Dy=1.;
            };
            const double Head=FMath::Fmod(T*1.45,Whole+5.5);
            for(int k=0;k<5;k++) {
                const double S=Head-(k?.10+.52*k:0.); auto* C=H.Parts.IsValidIndex(2+k)?H.Parts[2+k]:nullptr; if(!C) continue;
                const bool bShown=S>.02 && S<Whole-.02; if(C->IsVisible()!=bShown) C->SetVisibility(bShown);
                if(!bShown) continue;
                double X,Y,Dx,Dy; Track(S,X,Y,Dx,Dy);
                Pose_(2+k,X,Y,2.56,FQuat(FVector::UpVector,FMath::Atan2(-Dx,Dy)));
                if(!k && T>H.Puff && Near>.02) { H.Puff=T+.28; Effects.Emit(On(X+Dx*.18,Y+Dy*.18,3.02),{0.,0.,.5},FLinearColor(1.f,1.f,1.f,.7f),EIslandMask::Smoke,1.1,.05,.16,-.2); }
            }
            if(bInside!=H.bIn) { H.bIn=bInside; if(bInside) Sounds.Play(ESound::train_horn,.22,0.,2.1); }
            if(bInside) Sounds.Hold(ESound::coaster_clack,.05,1.9);
            if(Springs(-4.6,-4.4,1.2,1.2,.5,5.6,2.4)) {
                Sounds.Play(ESound::boing,.5,0.,.8+.3*H.Boing); Sounds.Play(ESound::stadium_drum,.6,0.,.9+.2*H.Boing);
                for(int n=0;n<12;n++) { const double A=n*.5236; Effects.Emit(On(-4.6+1.2*FMath::Cos(A),-4.4+1.2*FMath::Sin(A),.55),{FMath::Cos(A)*1.4,FMath::Sin(A)*1.4,1.8},FLinearColor::MakeFromHSV8(uint8(n*21),190,255),EIslandMask::Core,.8,.06,.02,2.4); }
            }
            const double Bx=Hx-5.4,By=Hy+7.,Off=FMath::Sqrt(Bx*Bx+By*By);
            const bool bSees=bInside && Off<9.;
            H.Look=FMath::FInterpTo(H.Look,bSees?FMath::Clamp(FMath::Atan2(-Bx,FMath::Max(.5,By)),-1.05,1.05):.25*FMath::Sin(T*.5),Dt,3.);
            H.Hail=FMath::FInterpTo(H.Hail,bSees && Off<6.5?1.:0.,Dt,4.);
            const double Hug=FMath::Max(0.,1.-(T-H.Rang[0])*.5);
            Pose_(0,5.4,-7.,1.62+.03*FMath::Sin(T*1.7),FQuat(FVector::UpVector,H.Look)*FQuat(FVector::ForwardVector,(bSees?-.10:0.)+.05*FMath::Sin(T*1.7)+.22*Hug*FMath::Sin(T*11.))*FQuat(FVector::RightVector,.09*FMath::Sin(T*1.1)));
            Pose_(1,6.24,-6.95,1.52,FQuat(FVector::RightVector,-(.12+2.35*H.Hail+.34*H.Hail*FMath::Sin(T*6.5))));
            if(bInside && bFoot && Off<2.3 && T>H.Rang[0]+5.) {
                H.Rang[0]=T; Sounds.Play(ESound::dino_glad,.5,0.,.72); Sounds.Play(ESound::kids_yay,.2,0.,1.1);
                for(int n=0;n<12;n++) Effects.Emit(On(5.4+Dice.FRandRange(-.8f,.8f),-6.,1.4+Dice.FRand()),{Dice.FRandRange(-.4f,.4f),Dice.FRandRange(-.4f,.4f),Dice.FRandRange(.6f,1.5f)},FLinearColor(1.f,.35f,.5f),EIslandMask::Core,1.5,.09,.02,.1);
            }
        }
        // ---- The police: the bell on the counter, and everything turns blue. The hospital: two beds that bounce.
        if(H.Kind==5) {
            const double S=T-H.Rang[0];
            if(bInside && bFoot && FMath::Abs(Hx)<2.9 && Hy<-1.5 && (S>7. || S<0.)) { H.Rang[0]=T; Sounds.Play(ESound::ding,.6,0.,1.5); Sounds.Play(ESound::siren_nl,.22,0.,1.15); }
            if(S>.25 && S<4.5 && T>H.Puff) {
                H.Puff=T+.055; const double A=S*7.;
                for(int e=0;e<2;e++) { const double B=A+e*PI; Effects.Emit(On(1.9+1.5*FMath::Cos(B),-3.+1.5*FMath::Sin(B)*.6,1.45+.25*FMath::Sin(S*3.)),{0.,0.,.25},e?FLinearColor(.95f,.98f,1.f):FLinearColor(.12f,.38f,1.f),EIslandMask::Core,.55,.12,.05,0.); }
            }
        }
        if(H.Kind==6) for(double E:{-1.,1.}) if(Springs(E*5.,-3.4,1.15,.62,.53,5.,2.6)) {
            Sounds.Play(ESound::boing,.6,0.,.9+.35*H.Boing); Sounds.Play(ESound::radio_beep,.25,0.,1.3+.5*H.Boing);
            for(int n=0;n<8;n++) Effects.Emit(On(E*5.+Dice.FRandRange(-.8f,.8f),-3.4,.7),{Dice.FRandRange(-.4f,.4f),Dice.FRandRange(-.4f,.4f),Dice.FRandRange(.8f,2.f)},FLinearColor(1.f,.25f,.4f),EIslandMask::Core,1.1,.08,.02,.3);
            break;
        }
        if(H.Kind || !bFoot || Dt<=0.) continue;
        const double X=Hx,Y=Hy;
        if(!bInside) { H.Turns=0; continue; }
        // ---- The machine: he touches it, it shakes, and balls roll out. Every third time a whole lot of them.
        const FVector2D Box(X-H.BoxX,Y-(-H.Deep+.68));
        if(Box.SizeSquared()<1.05*1.05 && T>H.Next) {
            H.Next=T+2.6; H.Turns++;
            const int Many=H.Turns%3==0?16:4;
            Sounds.Play(ESound::coin_get,.45); Sounds.Play(ESound::pop,.5,0.,H.Turns%3==0?.6:1.);
            if(H.Turns%3==0) Sounds.Play(ESound::kids_yay,.3,0.,1.2);
            for(int n=0;n<Many && G.Balls;n++) {
                // the one that has the least time left
                int Pick=0; for(int k=1;k<int(UE_ARRAY_COUNT(G.Ball));k++) if(G.Ball[k].Left<G.Ball[Pick].Left) Pick=k;
                auto& K=G.Ball[Pick];
                K.At=On(H.BoxX+Dice.FRandRange(-.1f,.1f),-H.Deep+1.22,.42+.12*(n%4)); K.Door=-1; K.R=Dice.FRandRange(.14f,.20f); K.Left=22.+6.*Dice.FRand();
                K.Go=FVector(Out,0.)*Dice.FRandRange(1.f,2.8f)+FVector(Side,0.)*Dice.FRandRange(-.4f,1.5f)+FVector(0.,0.,Dice.FRandRange(.6f,2.4f));
                K.Turn=FQuat::Identity;
                const FLinearColor C=FLinearColor::MakeFromHSV8(uint8((Pick*37)%256),205,255); const float D[4]={C.R,C.G,C.B,0.f}; for(int c=0;c<4;c++) G.Balls->SetCustomDataValue(Pick,c,D[c],false);
                stir::Put(G.Balls,Pick,FTransform(K.Turn,K.At*100.,FVector(K.R/.2)),true,false);
            }
            if(G.Balls) { if(!G.BallsLive) { G.BallsLive=true; G.Balls->SetVisibility(true); } G.Balls->MarkRenderStateDirty(); }
        }
        // ---- The sofa: hop, hop, hop, a little higher every time.
        if(Springs(H.SofaX,-H.Deep+.62,.95,.60,.47,4.6,2.6)) {
            Sounds.Play(ESound::boing,.55,0.,.95+.35*H.Boing);
            for(int n=0;n<6;n++) Effects.Emit(On(H.SofaX+Dice.FRandRange(-.7f,.7f),-H.Deep+.62,.5),{Dice.FRandRange(-.5f,.5f),Dice.FRandRange(-.5f,.5f),Dice.FRandRange(.6f,1.6f)},FLinearColor(1.f,1.f,1.f,.6f),EIslandMask::Smoke,.8,.06,.12,.6);
        }
    }
}
