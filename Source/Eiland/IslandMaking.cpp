// The toy box on the screen: the row with pictures, the mouse that points at the ground, the see-through example, the
// things that stand fast, and what is heard and seen when he puts something down. What it all does is in IslandBuild.cpp.
#include "IslandPaint.h"
#include "IslandPotloodShow.h"
#include "IslandBuildIcons.inl"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

using namespace island;
using build::Part;
using build::Did;

namespace
{
// What a click on the interface means: a picture by its place in the row, or one of these.
enum : int32 { HitTurn=100, HitUndo, HitUpright, HitClear, HitShut };
constexpr double RowHigh=176.;                      // the mouse points at the world above this
// Fetched once, behind the dark curtain, and kept.
UTexture2D* BoxSheet()
{
    static UTexture2D* Sheet=nullptr;
    if(!Sheet) { Sheet=LoadObject<UTexture2D>(nullptr,Dash::Bouw::Asset); if(Sheet) Sheet->AddToRoot(); }
    return Sheet;
}
double Springy(double T) { return T>=1.?1.:1.-FMath::Exp(-7.*T)*FMath::Cos(T*9.); }
}

// ---------------------------------------------------------------- his hands
void AIslandPilot::ReadMaking(Control& C,APlayerController* PC,double Rx,double Dt)
{
    const auto Key=[&](FKey K) { return PC->IsInputKeyDown(K); };
    const auto Press=[&](FKey K) { return PC->WasInputKeyJustPressed(K); };
    auto& B=Game.toybox;
    auto& M=C.make;
    const bool Walking=Game.active==Foot, Click=Press(EKeys::LeftMouseButton), Down=Key(EKeys::LeftMouseButton);
    const bool OnRow=Target.Act==EAct::Build || Target.Act==EAct::Pencil, Low=Pointer.Y>Desk.Y-RowHigh;
    CameraWait=FMath::Max(0.,CameraWait-Dt);             // the picture goes on following him
    // The pad keeps its sticks and triggers; its other buttons belong to the box.
    C.use=C.reset=false;
    C.jump=Press(EKeys::SpaceBar);
    C.up=double(Key(EKeys::SpaceBar))-double(Key(EKeys::LeftControl)||Key(EKeys::RightControl));
    C.weather=Press(EKeys::T); C.clock=Press(EKeys::N);
    C.horn=Press(EKeys::H)||Press(EKeys::MiddleMouseButton);
    C.boost=Key(EKeys::LeftShift)||Key(EKeys::RightShift)||Key(EKeys::ThumbMouseButton2);
    C.build=C.build||Press(EKeys::Escape)||Press(EKeys::Gamepad_FaceButton_Right)||(Click && OnRow && Target.Value==HitShut);

    const FKey Digits[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::Zero};
    for(int i=0;i<10;i++) if(Press(Digits[i])) M.pick=i;
    if(Click && OnRow && Target.Value<build::Offered) M.pick=Target.Value;
    M.next=int(Press(EKeys::MouseScrollDown)||Press(EKeys::Gamepad_RightShoulder)||Press(EKeys::Gamepad_DPad_Right)||Press(EKeys::PageDown))-
           int(Press(EKeys::MouseScrollUp)||Press(EKeys::Gamepad_LeftShoulder)||Press(EKeys::Gamepad_DPad_Left)||Press(EKeys::PageUp));
    // On a controller the square takes back what he just did, here and with the pencil; the two triggers turn it and put it upright. In a ride those are gas and brake: there the right stick turns it.
    M.turn=Press(EKeys::RightMouseButton)||Press(EKeys::R)||(Walking && Press(EKeys::Gamepad_RightTrigger))||Press(EKeys::Gamepad_RightThumbstick)||(Click && OnRow && Target.Value==HitTurn);
    M.undo=Press(EKeys::Z)||Press(EKeys::BackSpace)||Press(EKeys::Gamepad_FaceButton_Left)||(Click && OnRow && Target.Value==HitUndo);
    M.upright=Press(EKeys::F)||(Walking && Press(EKeys::Gamepad_LeftTrigger))||(Click && OnRow && Target.Value==HitUpright);
    const bool Sweeping=Key(EKeys::C)||Key(EKeys::Delete)||Key(EKeys::Gamepad_FaceButton_Left)||(Down && OnRow && Target.Value==HitClear);
    Making.Held=Sweeping?Making.Held+Dt:0.;
    M.clear=FMath::Max(0.,Making.Held-.25);              // a tap is no beginning
    // Click or E puts one down, holding goes on. A click that began on a picture never does.
    if(Click) Making.bOnRow=OnRow||Low;
    M.place=(Click && !OnRow && !Low)||Press(EKeys::E)||Press(EKeys::Enter)||Press(EKeys::Gamepad_FaceButton_Bottom);
    M.hold=(Down && !Making.bOnRow)||Key(EKeys::E)||Key(EKeys::Enter)||Key(EKeys::Gamepad_FaceButton_Bottom);

    // The mouse points at the ground. Over the pictures the example waits a little above the middle.
    M.aimed=!bPad && PointerAge<8.;
    if(M.aimed) {
        int32 Wide=0,High=0;
        PC->GetViewportSize(Wide,High);
        const double S=FMath::Min(Wide/1280.,High/720.);
        const FVector2D At=Low?FVector2D(Desk.X*.5,Desk.Y*.6):Pointer;
        FVector Eye,Way;
        if(S>0. && PC->DeprojectScreenPositionToWorld(float(At.X*S),float(At.Y*S),Eye,Way)) {
            Eye=Camera->GetComponentLocation()*.01;
            M.eye[0]=Eye.X; M.eye[1]=Eye.Y; M.eye[2]=Eye.Z; M.line[0]=Way.X; M.line[1]=Way.Y; M.line[2]=Way.Z;
        } else M.aimed=false;
        // Near the sides the view turns along, softly; while he walks it bends towards where he points.
        const double Off=Low?0.:FMath::Clamp((Pointer.X-Desk.X*.5)/(Desk.X*.5),-1.,1.),Far=FMath::Abs(Off);
        const bool Strolls=Walking && Game.Player().speed>1.;
        const double Wish=FMath::Sign(Off)*(1.9*FMath::SmoothStep(.86,1.,Far)+(Strolls?1.15*FMath::SmoothStep(.22,.9,Far):0.));
        Making.Wait+=(Wish-Making.Wait)*(1.-FMath::Exp(-Dt*7.));
    } else Making.Wait*=FMath::Exp(-Dt*7.);
    if(FMath::Abs(Making.Wait)>.002) { ViewYaw=Wrap(ViewYaw+Making.Wait*Dt); if(!Walking) CameraWait=FMath::Max(CameraWait,.5); }
    const double Ry=PC->GetInputAnalogKeyState(EKeys::Gamepad_RightY);
    if(Rx!=0. || FMath::Abs(Ry)>.2) {
        ViewYaw=Wrap(ViewYaw+Rx*Dt*2.7);
        if(FMath::Abs(Ry)>.2) ViewPitch=FMath::Clamp(ViewPitch+Ry*Dt*1.6,-1.05,.34);
        CameraWait=1.35;
    } else if(Walking) CameraWait=FMath::Min(CameraWait,.3);
}

// Part of the input test in the packaged game: what a child's hands do with the box, from the keys onwards.
void AIslandPilot::CheckMaking(int32 Step,const Control& Input,TFunctionRef<void(FKey,bool)> Button,TFunctionRef<void(FKey,float)> Axis,TFunctionRef<void(bool)> Expect,TFunctionRef<void(int32)> Point)
{
    auto& B=Game.toybox;
    int32 Count=0;                                       // what is his: the examples beside the two boxes always stand there
    for(const build::Piece& P:B.pieces) Count+=!P.given;
    // The mouse to a place on the screen, 0 to 1.
    const auto Go=[&](double X,double Y) { Axis(EKeys::MouseX,float((X*Desk.X-Pointer.X)/.8)); Axis(EKeys::MouseY,float((Pointer.Y-Y*Desk.Y)/.8)); };
    static int32 Before=0;
    switch(Step) {
    // What is pressed in one picture is in the controls in the next, and done in the one after that.
    case 0: B.Clear(Game); Game.fleet[Foot]={at::PX(-1000.),at::PY(62.),Ground,0.}; ViewYaw=0.; break;
    case 6: Button(EKeys::B,true); break;
    case 7: Expect(Input.build); Button(EKeys::B,false); break;
    case 8: Expect(B.open && Count==0); break;
    case 10: Button(EKeys::Two,true); break;
    case 11: Button(EKeys::Two,false); break;
    case 12: Expect(B.Chosen()==Part::Domino); break;
    // A click on a picture chooses, and puts nothing down, however long he holds it.
    case 14: Point(10); break;
    case 15: Button(EKeys::LeftMouseButton,true); break;
    case 20: Expect(B.Chosen()==Part::Crate && Count==0); Button(EKeys::LeftMouseButton,false); break;
    case 22: Button(EKeys::MouseScrollUp,true); Button(EKeys::MouseScrollUp,false); break;
    case 24: Expect(B.Chosen()==Part::Giant); Button(EKeys::Two,true); Go(.5,.5); break;
    case 25: Button(EKeys::Two,false); break;
    // Click, click: two stones, the second one behind the first without moving the mouse.
    case 28: Expect(B.Chosen()==Part::Domino && B.ghost.shown && B.ghost.fits && Input.make.aimed); Button(EKeys::LeftMouseButton,true); break;
    case 29: Button(EKeys::LeftMouseButton,false); break;
    case 30: Expect(Count==1); break;
    case 34: Capture(TEXT("00-bouwdoos")); Button(EKeys::LeftMouseButton,true); break;
    case 35: Button(EKeys::LeftMouseButton,false); break;
    case 36: Expect(Count==2); break;
    // Holding E while he walks: a row. E does not get him into anything meanwhile.
    case 38: Go(.5,.3); Button(EKeys::S,true); Button(EKeys::E,true); Before=Count; break;
    case 39: Expect(!Input.use && Input.go+Input.brake>.5); break;
    case 78: Expect(Count>=Before+3 && B.open); Button(EKeys::E,false); Button(EKeys::S,false); break;
    case 82: Button(EKeys::Z,true); Before=Count; break;
    case 83: Button(EKeys::Z,false); break;
    case 84: Expect(Count==Before-1 && B.open); Button(EKeys::RightMouseButton,true); break;
    case 85: Expect(Input.make.turn && !Input.jump); Button(EKeys::RightMouseButton,false); break;
    case 87: Button(EKeys::F,true); break;
    case 88: Expect(Input.make.upright && !Input.use); Button(EKeys::F,false); break;
    // A tap on the sweeping button does nothing, holding it clears everything.
    case 90: Button(EKeys::C,true); Before=Count; break;
    case 93: Button(EKeys::C,false); break;
    case 96: Expect(Count==Before && Count>0); Button(EKeys::C,true); break;
    case 146: Expect(Count==0 && B.open); Button(EKeys::C,false); break;
    case 148: Button(EKeys::Escape,true); break;
    case 149: Button(EKeys::Escape,false); break;
    case 150: Expect(!B.open && !bHelp); break;
    // And the pad.
    case 152: Game.toybox.open=true; bPad=true; break;
    case 154: Expect(B.open && bPad); Button(EKeys::Gamepad_DPad_Right,true); break;
    case 155: Button(EKeys::Gamepad_DPad_Right,false); break;
    case 156: Expect(B.Chosen()==Part::Loop); Button(EKeys::Gamepad_DPad_Left,true); break;
    case 157: Button(EKeys::Gamepad_DPad_Left,false); break;
    case 158: Expect(B.Chosen()==Part::Domino); break;
    case 162: Button(EKeys::Gamepad_FaceButton_Bottom,true); break;
    case 163: Expect(!Input.jump); Button(EKeys::Gamepad_FaceButton_Bottom,false); break;
    case 164: Expect(Count==1); break;
    case 166: Button(EKeys::Gamepad_FaceButton_Left,true); break;
    case 167: Expect(!Input.use); Button(EKeys::Gamepad_FaceButton_Left,false); break;
    case 168: Expect(Count==0); Button(EKeys::Gamepad_FaceButton_Right,true); break;
    case 169: Button(EKeys::Gamepad_FaceButton_Right,false); break;
    case 170: Expect(!B.open); B.Clear(Game); break;
    }
}

// ---------------------------------------------------------------- what stands there
FTransform AIslandPilot::PiecePlace(const build::Piece& P,bool bFoot)
{
    double Pitch=0.,Long=1.,Up=0.;
    if(P.part==Part::Track || P.part==Part::Bend || P.part==Part::Boost) {
        // Track that climbs: turned round its middle and a hair longer, so that the ends still meet.
        const double Run=P.part==Part::Track?build::TrackLong:P.part==Part::Boost?build::BoostHalfU*2.:2.*build::BendR*FMath::Sin(build::BendTurn*.5);
        Pitch=FMath::Atan2(P.rise,Run); Long=FMath::Sqrt(Run*Run+P.rise*P.rise)/Run;
        if(P.part!=Part::Boost) Up=P.rise*.5;
    }
    const double Out=P.out*P.out*(3.-2.*P.out), Pop=P.born<.45?.55+.45*Springy(P.born/.45):1., Size=FMath::Max(.0001,(1.-Out)*Pop);
    if(bFoot) Pitch=0.;
    return FTransform(FRotator(FMath::RadiansToDegrees(Pitch),FMath::RadiansToDegrees(P.yaw),0.),FVector(P.x,P.y,P.z+Up)*100.,FVector(Size*Long,Size,Size));
}

void AIslandPilot::UpdateMaking(double Dt)
{
    auto& B=Game.toybox;
    auto& M=Making;
    M.SaveAge+=Dt; M.Jolt+=Dt;
    const double T=Game.time;
    if(B.open && (Contest.Active() || Game.splash>0.)) B.Shut(Game);
    BoxSheet();
    HearMaking();
    KeepClear(Dt);

    // No grass through his track: the patches there are sown again.
    for(const build::Spot& Where:B.stirred) {
        constexpr double Patch=FGrowth::PatchCell; constexpr int Side=FGrowth::Side;
        if(!Growth.bReady) break;
        const int I0=FMath::FloorToInt((Where.x-Where.z)/Patch),I1=FMath::FloorToInt((Where.x+Where.z)/Patch),J0=FMath::FloorToInt((Where.y-Where.z)/Patch),J1=FMath::FloorToInt((Where.y+Where.z)/Patch);
        for(int j=J0;j<=J1;j++) for(int i=I0;i<=I1;i++) {
            FIntPoint& At=Growth.Patches[((j%Side)+Side)%Side*Side+((i%Side)+Side)%Side].At;
            if(At==FIntPoint(i,j)) At=FIntPoint(MAX_int32);
        }
    }
    B.stirred.clear();

    // What stands fast: the first instances of every kind are his, the rest wait out of sight.
    static TArray<FTransform> One; One.SetNum(1);
    int Count[FMaking::Kinds]{};
    const auto Show=[&](int k,int At,const FTransform& Now) {
        auto* Row=M.Row[k];
        if(!Row) return;
        if(At>=M.Shown[k].Num()) { Row->AddInstance(Now); M.Shown[k].Add(Now); return; }
        if(M.Shown[k][At].Equals(Now,1.e-5)) return;
        M.Shown[k][At]=Now; One[0]=Now;
        Row->BatchUpdateInstancesTransforms(At,One,One,false,false,true);
    };
    const double Beat=.5+.5*FMath::Sin(T*18.);
    if(Shroud.Pieces.Num()!=int(B.pieces.size())) VeilPieces();
    M.Place.Init(FIntPoint(-1,0),int(B.pieces.size()));
    for(const build::Piece& P:B.pieces) {
        const int32 n=int32(&P-B.pieces.data());
        const bool Foot2=P.part==Part::Seesaw;
        if(build::Loose(P.part) && !Foot2) continue;
        const int k=Foot2?int(Part::Count):int(P.part);
        FTransform Now=PiecePlace(P,Foot2);
        if(P.part==Part::Rockets && P.lit>0.) Now.AddToTranslation(FVector((Beat-.5)*4.,(.5-Beat)*3.,0.));      // it trembles
        if(P.part==Part::Jump && P.ready>3.4) { FVector Size=Now.GetScale3D(); Size.Z*=1.-.5*FMath::Sin(PI*(4.-P.ready)/.6)*FMath::Exp(-3.*(4.-P.ready)); Now.SetScale3D(Size); }
        M.Place[n]=FIntPoint(k,Count[k]);
        if(Shroud.Pieces[n].bGone && M.Shown[k].IsValidIndex(Count[k])) { Count[k]++; continue; }           // the lens looks through it (IslandVeil.cpp)
        Show(k,Count[k]++,Now);
    }
    for(int k=0;k<FMaking::Kinds;k++) for(int i=Count[k];i<M.Shown[k].Num();i++) {
        if(M.Shown[k][i].GetScale3D().X<.001) continue;
        FTransform Away=M.Shown[k][i]; Away.SetScale3D(FVector(.0001));
        Show(k,i,Away);
    }
    // Loose things drop the last bit of the way, so that each one lands with a thud.
    for(const build::Piece& P:B.pieces) if(P.born<.2 && (!P.given || P.from>=0) && build::Loose(P.part)) {
        const double Left=FMath::Square(1.-P.born/.2);
        for(int i:P.toys) if(ToySlot.IsValidIndex(i) && !Game.props[size_t(i)].awake && !(Shroud.Toys.IsValidIndex(i) && Shroud.Toys[i].bGone)) {
            FTransform Now=ToyPlace(Game.props[size_t(i)]);
            Now.AddToTranslation(FVector(0.,0.,42.*Left));
            One[0]=Now;
            ToyMesh[int(Game.props[size_t(i)].kind)]->BatchUpdateInstancesTransforms(ToySlot[i],One,One,false,false,true);
            ToyShown[i].Was=Now; ToyShown[i].bMoving=true;
        }
    }

    // The see-through example: blue when it fits, red when something is in the way.
    const build::Ghost& G=B.ghost;
    const bool On=B.open && G.shown && M.Veil;
    if(!On) {
        if(M.Used) { for(int i=0;i<M.Used;i++) M.Shade[i]->SetVisibility(false); M.Used=0; M.Dressed=-1; }
        return;
    }
    M.Fits+=((G.fits?1.:0.)-M.Fits)*(1.-FMath::Exp(-Dt*14.));
    const FLinearColor Good(.16f,.62f,1.f),Bad(1.f,.16f,.1f);
    M.Veil->SetVectorParameterValue(TEXT("Tint"),FMath::Lerp(Bad,Good,float(M.Fits)));
    M.Veil->SetScalarParameterValue(TEXT("Glow"),float((.45+.2*FMath::Sin(T*5.))*(.35+.65*Game.weather.Daylight())));
    M.Veil->SetScalarParameterValue(TEXT("Clear"),float(.4+.08*FMath::Sin(T*5.)));
    build::Builder::Bit Bits[build::Builder::MostBits];
    const int N=build::Builder::Bits(G.part,G.look,Bits);
    const bool Firm=!N || G.part==Part::Seesaw;
    const int Dress=int(G.part)*32+G.look%20;
    const int Used=N+(Firm?1:0);
    if(Dress!=M.Dressed) {
        const auto Wear=[&](int At,UInstancedStaticMeshComponent* Row) {
            UStaticMesh* Mesh=Row?Row->GetStaticMesh().Get():nullptr;
            if(M.Shade[At]->GetStaticMesh()!=Mesh) {
                M.Shade[At]->SetStaticMesh(Mesh);
                for(int s=0;Mesh && s<Mesh->GetStaticMaterials().Num();s++) M.Shade[At]->SetMaterial(s,M.Veil);
            }
            M.Shade[At]->SetVisibility(Mesh!=nullptr);
        };
        for(int i=0;i<N;i++) Wear(i,ToyMesh[Bits[i].kind]);
        if(Firm) Wear(N,M.Row[G.part==Part::Seesaw?int(Part::Count):int(G.part)]);
        for(int i=Used;i<M.Used;i++) M.Shade[i]->SetVisibility(false);
        M.Dressed=Dress; M.Used=Used;
    }
    const double Co=FMath::Cos(G.yaw),Si=FMath::Sin(G.yaw);
    for(int i=0;i<N;i++) {
        island::Prop Toy1;
        Toy1.kind=Toy(Bits[i].kind); Toy1.size=Bits[i].size*1.012;
        Toy1.x=G.x+Bits[i].u*Co-Bits[i].v*Si; Toy1.y=G.y+Bits[i].u*Si+Bits[i].v*Co; Toy1.z=G.z+Bits[i].h;
        Toy1.q=body::Attitude(G.yaw+Bits[i].turn,G.part==Part::Seesaw?-.235:0.,0.);
        M.Shade[i]->SetRelativeTransform(ToyPlace(Toy1));
    }
    if(Firm) {
        build::Piece P;
        P.part=G.part; P.x=G.x; P.y=G.y; P.z=G.z; P.yaw=G.yaw; P.rise=G.rise; P.born=9.;
        FTransform Now=PiecePlace(P,G.part==Part::Seesaw);
        Now.SetScale3D(Now.GetScale3D()*1.004);
        M.Shade[N]->SetRelativeTransform(Now);
    }
}

// ---------------------------------------------------------------- what he hears, and the dust
void AIslandPilot::HearMaking()
{
    using S=ESound;
    auto& B=Game.toybox;
    auto& M=Making;
    auto& R=Effects.Random;
    const FVector Me(Game.Player().x,Game.Player().y,Game.Player().z);
    const auto Dust=[&](const FVector& At,double Round,int Count,double Fat) {
        if(Terrain(At.X,At.Y)<-.3 && At.Z<.8) {          // on the water it splashes
            for(int i=0;i<Count*2;i++) { const double A=R.FRandRange(0.f,6.28f); Effects.Emit(At+FVector(FMath::Cos(A),FMath::Sin(A),0.)*Round,FVector(FMath::Cos(A)*1.2,FMath::Sin(A)*1.2,R.FRandRange(1.5f,3.f)),FLinearColor(.9f,.97f,1.f,.8f),EIslandMask::Drop,.7,.06*Fat,.1,7.); }
            return;
        }
        for(int i=0;i<Count;i++) {
            const double A=(i+R.FRand())*2.*PI/Count;
            Effects.Emit(At+FVector(FMath::Cos(A),FMath::Sin(A),0.)*Round+FVector(0.,0.,.12),FVector(FMath::Cos(A)*1.1,FMath::Sin(A)*1.1,.35),FLinearColor(.78f,.72f,.6f,.3f),EIslandMask::Smoke,.75,.16*Fat,.9*Fat,-.05,R.FRandRange(-1.f,1.f));
        }
    };
    for(const build::Event& E:B.events) {
        const FVector At(E.x,E.y,E.z);
        const double Pan=FMath::Clamp(((E.y-Me.Y)*FMath::Cos(ViewYaw)-(E.x-Me.X)*FMath::Sin(ViewYaw))/30.,-1.,1.);
        const Part What=E.piece>=0 && E.piece<int(B.pieces.size())?B.pieces[size_t(E.piece)].part:Part::Crate;
        switch(E.what) {
        case Did::Open:
            Sounds.Play(S::chest_open,.5,0.,1.15); Sounds.Play(S::pop,.2,0.,1.3);
            Pointer=FVector2D(Desk.X*.5,Desk.Y*.56); PointerAge=0.; M.Up=0.; M.Wait=0.; M.bOnRow=true;
            if(!M.bKnown && !bTest) { M.bKnown=true; SpeakUp(Who::None,TEXT("Kies een plaatje en klik. Dan staat het er!"),TEXT("bouw_open")); }
            break;
        case Did::Shut: Sounds.Play(S::pop,.22,0.,.75); break;
        case Did::Pick: Sounds.Play(S::pop,.15,0.,1.25+.02*B.choice); M.Notes=0; break;
        case Did::Turn: Sounds.Play(S::whoosh,.12,0.,1.7); break;
        case Did::Put: case Did::Click: {
            HeroPuts();
            M.Jolt=0.;
            if(What==Part::Domino) {
                // Every next stone of a row sounds a step higher, like climbing stairs.
                static const double Steps[]={1.,1.122,1.26,1.498,1.682};
                const int n=M.Notes++%15;
                Sounds.Play(S::wood_smash,.1,Pan,1.9); Sounds.Play(S::piano_note,.3,Pan,Steps[n%5]*FMath::Pow(2.,double(n/5))*.75);
                Dust(At,.3,3,.5);
                break;
            }
            M.Notes=0;
            const bool Big=What==Part::Loop || What==Part::High, Solid=!build::Loose(What), Soft=What==Part::Beach || What==Part::Giant || What==Part::Tyre;
            // Wood on the ground, the bigger the deeper; and a click when two pieces hold on to each other.
            Sounds.Play(S::landing_thud,Big?.6:Solid?.32:.2,Pan,Big?.7:Solid?.95:1.25);
            if(Soft) Sounds.Play(S::ball_kick,.34,Pan,What==Part::Giant?.6:1.); else Sounds.Play(Big?Sounds.Or(S::blok_groot,S::pop):Sounds.Or(S::blok_hout,S::pop),Sounds.Has(S::blok_hout)?.55:.16,Pan,Big?1.:Solid?.86:1.12);
            if(E.what==Did::Click) { Sounds.Play(Sounds.Or(S::blok_klik,S::metal_clank),Sounds.Has(S::blok_klik)?.6:.2,Pan,Sounds.Has(S::blok_klik)?1.:1.7); Sounds.Play(S::ding,.14,Pan,1.5); }
            if(Big) Sounds.Play(S::kids_yay,.3,0.,1.);
            Dust(At,FMath::Min(3.5,build::Builder::Reach(What)*.6),Big?14:Solid?9:6,Big?1.6:1.);
            break;
        }
        case Did::Refused: Sounds.Play(S::pop,.2,0.,.5); break;
        case Did::Undo: Sounds.Play(S::poof_new,.28,Pan,1.5); Dust(At,.4,6,1.); M.Notes=FMath::Max(0,M.Notes-1); break;
        case Did::Upright: Sounds.Play(S::magic_sparkle,.4); Sounds.Play(S::drum_fill,.25,0.,1.3); break;
        case Did::Clear: Sounds.Play(S::poof_new,.5); Sounds.Play(S::whoosh,.3,0.,.8); Dust(At,2.5,14,1.6); break;
        case Did::Bounce: Sounds.Play(S::boing,.5,Pan,What==Part::Jump && E.piece>=0?1.-.07*B.pieces[size_t(E.piece)].out1:1.); break;
        case Did::Boost: break;                         // the cue of the boost pads
        case Did::Rocket:
            Sounds.Play(S::firework_launch,FMath::Clamp(1.1-FVector::Dist2D(At,Me)/220.,0.,.6),Pan,R.FRandRange(.95f,1.15f));
            if(Heavens.Shells.Num()<12) {
                FHeavens::FShell Shell;
                Shell.From=At+FVector(0.,0.,1.4); Shell.Born=Game.time; Shell.Height=R.FRandRange(6.f,12.f); Shell.Seed=uint32(R.RandRange(1,1<<30));
                // It bursts in front of him, in the middle of what he sees, also when he has driven on meanwhile.
                const Pose& He=Game.Player();
                const FVector2D Look(FMath::Cos(ViewYaw),FMath::Sin(ViewYaw)), Side(-Look.Y,Look.X);
                const double Pace=1.25*(Game.active==Foot?0.:He.speed);
                const FVector2D To=FVector2D(He.x+Pace*FMath::Cos(He.yaw),He.y+Pace*FMath::Sin(He.yaw))+Look*R.FRandRange(52.f,70.f)+Side*R.FRandRange(-19.f,19.f);
                Shell.Lean=FVector((To-FVector2D(At.X,At.Y)).GetClampedToMaxSize(95.),0.); Shell.Size=.27;
                Heavens.Shells.Add(Shell); Heavens.Launched++; Heavens.Whistle=0.;
            }
            Dust(At,.4,5,1.2);
            break;
        case Did::Finish: Lore.Confetti=FMath::Max(Lore.Confetti,1.4); Sounds.Play(S::kids_yay,.4); break;
        case Did::Loop: Sounds.Play(S::boost_whoosh,.3,0.,.8); break;
        }
    }
    if(B.loops!=M.Loops) { M.Loops=B.loops; Lore.Confetti=FMath::Max(Lore.Confetti,1.1); Sounds.Play(S::kids_yay,.45); Sounds.Play(S::chime_win,.25); }
}

// The goal, the race and the place where he has to be stay free: what he built there steps aside for as long as it lasts.
void AIslandPilot::KeepClear(double)
{
    auto& Needs=Game.toybox.needs;
    const bool Runs=Contest.Active();
    static int Beat=0;
    if(++Beat%30 && !(Runs && Needs.empty())) return;
    Needs.clear();
    if(Game.toybox.pieces.empty()) return;
    if(Runs) {
        const Loop& Line=Contest.Line();
        for(size_t i=0;i<Line.points.size();i+=3) Needs.push_back({Line.points[i].x,Line.points[i].y,Line.points[i].z,Line.half+3.});
        return;
    }
    FVector At; double Reach=0.;
    if(LedTo(At,Reach)) Needs.push_back({At.X,At.Y,At.Z,FMath::Min(12.,Reach)});
    if(Game.call.stage>0 && Game.call.stage<4) { const Pose& Q=Game.call.Target(); Needs.push_back({Q.x,Q.y,Q.z,9.}); }
}

// ---------------------------------------------------------------- the row with pictures
void FSketch::Toybox()
{
    auto& G=Pawn->Game;
    auto& B=G.toybox;
    auto& M=Pawn->Making;
    UTexture2D* const Sheet2=BoxSheet();
    if(!Sheet2) return;
    const auto Pic=[&](Dash::Part P,double X,double Y,double A,double Z,double Spin=0.,FLinearColor Color=FLinearColor::White) {
        const double K=FMath::Min(A/P.W,Z/P.H),Wide=P.W*K,High=P.H*K;
        for(int Pass=0;Pass<2;Pass++)
            Hud->DrawTexture(Sheet2,(X-Wide*.5)*S,(Y-High*.5+(Pass?0.:4.))*S,Wide*S,High*S,P.X/Dash::Bouw::Wide,P.Y/Dash::Bouw::High,P.W/Dash::Bouw::Wide,P.H/Dash::Bouw::High,
                Pass?Color:FLinearColor(Shade.R,Shade.G,Shade.B,Shade.A*.8f*Color.A),BLEND_Translucent,1.f,false,float(Spin),{.5f,.5f});
    };
    M.Up=B.open?FMath::Min(1.,M.Up+Dt*4.5):0.;
    const auto Grown=[&](int32 Value) { return Pointing && Pawn->Target.Act==EAct::Build && Pawn->Target.Value==Value; };
    if(!B.open) {
        // Closed: large where one stands (the small button beside the map is FSketch::Corner). It hops until he has tried it.
        bool Near=false;
        for(const build::Stand& Each:build::Stands) Near|=FMath::Abs(Each.x-G.Player().x)<17. && FMath::Abs(Each.y-G.Player().y)<17. && FMath::Abs(Each.z-G.Player().z)<6.;
        const double Hop=M.bKnown && !Near?0.:FMath::Abs(FMath::Sin(Now*3.2))*FMath::Max(0.,FMath::Sin(Now*.8));
        if(Near && G.active==Foot) {
            const double X=W-166.,Y=H-92.;
            Card(X,Y,256.,90.,Lemon,45.); Key(Pad?TEXT("Touch"):TEXT("B"),X-78.,Y-1.,Pad?44.:56.);         // on a controller the box is on the wheel Mark(Dash::Play::Toys,X+42.,Y-20.-Hop*16.,168.,150.,-4.+Hop*6.);
        }
        return;
    }
    const double Rise=1.-FMath::Square(1.-M.Up), Sink=(1.-Rise)*170.;
    // Twenty pictures of real things. The chosen one is large, its neighbours a bit, like beads that slide along.
    double Sum=0.;
    for(int i=0;i<build::Offered;i++) {
        const int Off=FMath::Abs(i-B.choice);
        const double Want=(Off==0?2.35:Off==1?1.5:Off==2?1.16:1.)*(Grown(i) && Off?1.28:1.);
        M.Swell[i]=M.Swell[i]<=0.?Want:M.Swell[i]+(Want-M.Swell[i])*(1.-FMath::Exp(-Dt*16.));
        Sum+=M.Swell[i];
    }
    const double Unit=FMath::Min(92.,(W-44.)/Sum), Base=H-12.+Sink;
    double X=X0-Sum*Unit*.5;
    Card(X0,Base-Unit*.52,Sum*Unit+30.,Unit*1.14,Glass,34.);
    const double Jump=FMath::Sin(PI*FMath::Clamp(M.Jolt/.22,0.,1.));
    for(int i=0;i<build::Offered;i++) {
        const double Size=M.Swell[i]*Unit, Mid=X+Size*.5, Y=Base-Size*.5-2.;
        const bool Mine=i==B.choice;
        Spot(EAct::Build,i,Mid,Y,Size,Size);
        if(Mine) { Coin(Mid,Y,Size*1.03,White); Coin(Mid,Y,Size*.95,Lemon); }
        else if(Grown(i)) Coin(Mid,Y,Size*.96,Blue);
        const double K=Size*(Mine?.86-.1*Jump:.9);
        Pic(Dash::Bouw::Thing[int(build::Row[i])],Mid,Y-(Mine?4.+2.5*Beat:0.),K,K,Mine?2.*Beat:0.);
        X+=Size;
    }
    // What else he can do, as big round buttons above the row: turn it on the left; take back, put upright and clear away on the right.
    const double Line=Base-Unit*2.35-34.;
    const auto Button=[&](int32 Value,Dash::Part What,const TCHAR* Name,double Bx,double By,double D,double Fill) {
        Spot(EAct::Build,Value,Bx,By,D+16.,D+22.);
        const bool Over=Grown(Value);
        const double E=D*Lift(EAct::Build,Value,Over,.1);
        Coin(Bx,By,E+8.,White); Coin(Bx,By,E,Over?Lemon:Ink(0x2f6fe0));
        if(Fill>0.) Arc(Dash::Ring,Bx,By,E+26.,-90.,-90.+360.*FMath::Min(1.,Fill),Coral,Coral);
        Pic(What,Bx,By-3.,E*.92,E*.88,Fill>0.?7.*FMath::Sin(Now*40.):0.);
        Key(Name,Bx-E*.38,By+E*.42,29.);
    };
    const bool Turns=B.Chosen()!=Part::Beach && B.Chosen()!=Part::Giant && B.Chosen()!=Part::Barrel && B.Chosen()!=Part::Tyre && B.Chosen()!=Part::Rockets;
    if(Turns) {
        Button(HitTurn,Dash::Bouw::Turn,!Pad?TEXT("R"):G.active==Foot?TEXT("RT"):TEXT("R3"),62.,Line,78.,0.);
        if(!Pad) Mark(Dash::Play::MouseRight,122.,Line+28.,30.,40.);
    }
    Button(HitUndo,Dash::Bouw::Undo,Pad?TEXT("X"):TEXT("Z"),W-246.,Line,78.,0.);
    Button(HitUpright,Dash::Bouw::Upright,Pad?TEXT("LT"):TEXT("F"),W-152.,Line,78.,0.);
    Button(HitClear,Dash::Bouw::Clear,Pad?TEXT("X"):TEXT("C"),W-58.,Line,78.,B.clearing);
    Pawn->PenShow->Offer(*this,84.,Line-138.);                  // the magic pencil
    // And the way out, where the menus have it.
    Button(HitShut,Dash::Bouw::Box,TEXT("B"),W-62.,62.,82.,0.);
    if(Pointing) {
        const bool OnRow=Pawn->Target.Act==EAct::Build || Pawn->Target.Act==EAct::Pencil || Pawn->Pointer.Y>H-RowHigh;
        if(OnRow) Finger();
        else { const double D=16.+2.*Beat; Disc(Pawn->Pointer.X,Pawn->Pointer.Y,D+7.,Navy); Disc(Pawn->Pointer.X,Pawn->Pointer.Y,D,B.ghost.fits?White:Coral); }
    }
}
