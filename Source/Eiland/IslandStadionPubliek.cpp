// The supporters do as real ones do: they look after the ball and get up when it comes near a goal, clap and stamp on the drum, sing with their arms in the
// air, throw rolls of paper, and hold up his name with three and a half thousand cards when he comes out of the tunnel. One shader and three rows of
// instances do all of it (Tools/StadionBouw.py: M_StadionFan, M_StadionKaart, M_StadionSlinger); here it is decided when. The blades of grass round his feet too.
#include "IslandStadionShow.h"
#include "IslandGame.h"
#include "IslandStadionSpelers.inl"
#include "Camera/CameraComponent.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TextureResource.h"

namespace plekshow { float WideOf(int Code); int CellOf(int Code); }      // IslandPlek.cpp
using namespace island;

namespace stadionvolk
{
enum : int { None, Drums, Hoe, Singing, Songs };
constexpr double Tempo=104./60.;                                   // beats a second
double To(double Now,double Aim,double Dt,double Rate) { return Now+(Aim-Now)*(1.-FMath::Exp(-Dt*Rate)); }
}

// His name between stripes, white on black, ten cards high. The stand is thirteen blocks with stairs between them, where nobody holds a card: the picture has only the blocks
// (M_StadionKaart leaves the stairs out) and every half block holds one letter, so that the stairs never cut through one.
void FStadionShow::PaintTifo()
{
    const FString Name=FString(UTF8_TO_TCHAR(Pawn.Saga.look.name.c_str())).ToUpper(); const int Number=Pawn.Game.stadion.number;
    if(Volk.Tifo && Name==Volk.TifoName && Number==Volk.TifoNumber) return;
    if(!Volk.Tifo) {
        Volk.Tifo=NewObject<UTextureRenderTarget2D>(&Pawn);
        Volk.Tifo->RenderTargetFormat=RTF_RGBA8; Volk.Tifo->ClearColor=FLinearColor::Black; Volk.Tifo->bAutoGenerateMips=true; Volk.Tifo->MipsSamplerFilter=TF_Bilinear; Volk.Tifo->Filter=TF_Trilinear;
        Volk.Tifo->InitAutoFormat(2048,128); Volk.Tifo->UpdateResourceImmediate(true); Volk.Tifo->AddToRoot();
    }
    if(!Letters) { Letters=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Plek/T_PlekLetters.T_PlekLetters")); if(Letters) { Letters->AddToRoot(); Letters->SetForceMipLevelsToBeResident(1.e7f); } }
    if(!Volk.Tifo->GetResource() || !Letters || !Letters->GetResource() || !Letters->IsFullyStreamedIn()) return;       // painted once, so only when they are sharp
    FCanvas Canvas(Volk.Tifo->GameThread_GetRenderTargetResource(),nullptr,Pawn.GetWorld(),GMaxRHIFeatureLevel);
    Canvas.Clear(FLinearColor::Black);
    constexpr int Halves=26; constexpr double Vak=2048./Halves, Hoog=160.;
    const FString Zin=(Name.IsEmpty()?FString(TEXT("KAMPIOEN")):FString::Printf(TEXT("%s %d"),*Name,Number)).Left(Halves); const int First=(Halves-Zin.Len())/2;
    const auto Bar=[&](int At) { FCanvasTileItem Tile(FVector2D(At*Vak,0.),GWhiteTexture,FVector2D(Vak,128.),FLinearColor::White); Canvas.DrawItem(Tile); };
    for(int i=0;i<First-1;i+=2) { Bar(i); Bar(Halves-1-i); }
    for(int i=0;i<Zin.Len();i++) {
        const int Which=plekshow::CellOf(int(Zin[i])); if(Which<0) continue;
        const double W=FMath::Min(128.,72./plekshow::WideOf(int(Zin[i]))); const FVector2D Uv(Which%10*.1,Which/10*.2);
        FCanvasTileItem Tile(FVector2D((First+i+.5)*Vak-W*.5,64.-Hoog*.56),Letters->GetResource(),FVector2D(W,Hoog),Uv,Uv+FVector2D(.1,.2),FLinearColor::White);
        Tile.BlendMode=SE_BLEND_Translucent; Canvas.DrawItem(Tile);
    }
    Canvas.Flush_GameThread(true); Volk.Tifo->UpdateResourceImmediate(false);
    Volk.TifoName=Name; Volk.TifoNumber=Number;
}

// He beats the big drum with his hands: his double does the blow, looks at the stand while it answers, and throws its arms up at the shout.
void FStadionShow::Drummer(double Dt)
{
    using IslandSpelers::EPas; using voetbal::Do;
    auto& Game=Pawn.Game; const auto& S=Game.stadion; const Pose& P=Game.Player();
    // Turned to the drum, and at the end back to how he stood: nobody sees the two change places.
    const double There=FMath::Atan2(Volk.DrumAt.Y+1.2-P.y,Volk.DrumAt.X-P.x), Aim=S.struck<.9?There:P.yaw;
    Volk.DrumYaw+=FMath::Clamp(FMath::UnwindRadians(Aim-Volk.DrumYaw)*(1.-FMath::Exp(-Dt*16.)),-Dt*14.,Dt*14.);
    voetbal::Shape Me; Me.x=float(P.x-PitchX); Me.y=float(P.y); Me.z=float(FMath::Max(0.,P.z-Ground-.17)); Me.yaw=float(Volk.DrumYaw); Me.on=true; Me.doing=uint8(Do::Stand); Me.age=float(S.struck);
    // The arm is already on its way down when the boom sounds.
    const bool bBlow=S.struck<.32; Double.Act.Force=bBlow?int(EPas::Gooi):-1; Double.Act.ForceAt=8.+S.struck*30.;
    Dress(Double,false); Act(Double,Me,Dt,Double.Body[1]!=nullptr);
}

void FStadionShow::AnimatePubliek(double Dt)
{
    using namespace stadionvolk;
    if(!Volk.bReady) return;
    auto& Game=Pawn.Game; auto& S=Game.stadion; auto& Sounds=Pawn.Sounds; auto* Fans=Pawn.Plek.FanSkin; auto& M=S.match;
    const Pose& P=Game.Player(); const FVector Eye=Pawn.Camera->GetComponentLocation()*.01;
    const double Far=FMath::Min(FVector2D::Distance({P.x,P.y},{PitchX,0.}),FVector2D::Distance({Eye.X,Eye.Y},{PitchX,0.}));
    Volk.RollAge+=Dt;
    if(Volk.Rolls) { const bool bFly=Volk.RollAge<13.; if(Volk.Rolls->IsVisible()!=bFly) Volk.Rolls->SetVisibility(bFly); if(bFly && Volk.RollSkin) Volk.RollSkin->SetScalarParameterValue(TEXT("Age"),float(Volk.RollAge)); }
    if(Far>300.) { Volk.Away+=Dt; Volk.Up=Volk.Hold=0.; Volk.Song=None; if(Volk.Cards && Volk.Cards->IsVisible()) Volk.Cards->SetVisibility(false); return; }
    using voetbal::Phase; using voetbal::Says;
    const bool bMatch=S.here && S.Busy() && M.phase!=Phase::Empty, bPlay=bMatch && (M.phase==Phase::Play || M.phase==Phase::Restart || M.phase==Phase::Penalties);
    const double Near=FMath::Clamp(1.25-Far/150.,0.,1.), Night=1.-Game.weather.Daylight();
    const auto Else=[&](ESound Which,ESound Other) { return Sounds.Has(Which)?Which:Other; };

    // ---- What happened.
    const bool bInside=FMath::Abs(P.x-PitchX)<64. && FMath::Abs(P.y)<41.5 && P.z<Ground+20.;
    const auto Throw=[&]{ if(Volk.RollAge>9.) { Volk.RollAge=0.; Sounds.Play(Else(ESound::stadion_rollen,ESound::whoosh),.55*FMath::Max(.3,Near)); } };
    const auto Cards=[&](double Seconds,bool bGold) { PaintTifo(); if(Volk.Hold<=0.) Sounds.Play(ESound::stadion_kaarten,.7*Near); Volk.Hold=Seconds; Volk.bGold=bGold; };
    // He comes out of the tunnel, or drives through the gate: his name goes up, and paper comes down.
    if(bInside && Volk.Away>(Volk.Under>2.?16.:50.)) { Cards(13.,false); Throw(); Sounds.Play(Else(ESound::stadion_opkomst,ESound::fanfare_hero),.45); Volk.Next=15.; Volk.Song=None; }
    Volk.Away=bInside?0.:Volk.Away+Dt;
    // On his way to the light, under the stand: over his head they stamp, all at once, harder the nearer he comes. Grains fall out of the ceiling, the lamps blink with it.
    const bool bUnder=Game.active==Foot && FMath::Abs(P.x-PitchX)<14.8 && P.y<-41.5 && P.y>-64.6 && P.z<Ground+2.5;
    Volk.Under=bUnder?Volk.Under+Dt:bInside?0.:FMath::Max(0.,Volk.Under-Dt); Volk.Thump*=FMath::Exp(-Dt*9.);
    if(bUnder) {
        const int Before=int(Volk.Steps); Volk.Steps+=Dt*1.8; const int Now=int(Volk.Steps), In=Now%4;
        const double Close=FMath::SmoothStep(-62.,-44.,P.y);
        if(Now!=Before && In!=3) {
            Sounds.Play(In<2?Else(ESound::stadion_trom,ESound::drum_fill):ESound::stadion_klap,In<2?.30+.45*Close:.10+.40*Close,0.,In<2?.72:.94);
            if(In<2) {
                Volk.Thump=.45+.55*Close; auto& Dice=Pawn.Effects.Random;
                const bool bTube=P.y>-53.6; const double Low=Ground+(bTube?3.15:3.55);
                if(P.y<-49.6) for(int i=0;i<4;i++) {
                    const FVector At(bTube?PitchX+Dice.FRandRange(-1.7f,1.7f):P.x+Dice.FRandRange(-2.6f,2.6f),FMath::Clamp(P.y+Dice.FRandRange(-1.f,4.5f),-63.,-49.7),Low);
                    Pawn.Effects.Emit(At,FVector(0.,0.,-.2),FLinearColor(.75f,.72f,.66f,.7f),EIslandMask::Core,.8,.012,0.,4.);
                    if(i==0) Pawn.Effects.Emit(At,FVector(0.,0.,-.25),FLinearColor(.75f,.72f,.66f,.10f),EIslandMask::Smoke,1.5,.10,.22,.12);
                }
            }
        }
    }
    for(const voetbal::Word& W:M.words) {
        if(W.what==Says::Near || W.what==Says::Post || W.what==Says::Save) Volk.Push=1.4;
        if(W.what==Says::Shot) Volk.Push=FMath::Max(Volk.Push,1.);
        if(W.what==Says::Goal) { Volk.Song=None; Volk.Next=8.; if(W.who>=voetbal::Men) Throw(); }
        if(W.what==Says::Lifted) { Cards(16.,true); Throw(); Volk.Song=None; Volk.Next=17.; }
    }

    // ---- The big drum: a boom, and they are up; and what he drummed comes back out of thousands of hands (IslandTrom.h).
    const bool bTrom=S.here && S.trom.Busy();
    {
        const double To2=FVector::Dist(Eye,Volk.DrumAt), Loud=1./(1.+FMath::Square(To2/55.)); auto& Dice=Pawn.Effects.Random; const FVector Skin=Volk.DrumAt+FVector(0.,0.,.66);
        const auto Paper=[&](int Count,double Wild) { for(int i=0;i<Count;i++) { const double A=Dice.FRandRange(0.f,6.283f), V=Dice.FRandRange(.3,1.)*Wild; Pawn.Effects.Emit(Skin+FVector(.6*FMath::Cos(A),.6*FMath::Sin(A),0.),FVector(V*FMath::Cos(A),V*FMath::Sin(A),Dice.FRandRange(1.2,3.4)),i%3==0?FLinearColor(1.f,.62f,.08f,1.f):i%3==1?FLinearColor(.95f,.95f,.93f,1.f):FLinearColor(.03f,.03f,.035f,1.f),EIslandMask::Paper,Dice.FRandRange(.8,1.5),.05,0.,3.4,Dice.FRandRange(-7.,7.)); } };
        Volk.DrumAge+=Dt; Volk.Flits=FMath::Max(0.,Volk.Flits-Dt);
        if(S.trom.said<Volk.DrumSaid) Volk.DrumSaid=S.trom.said;
        for(Volk.DrumSaid=FMath::Max(Volk.DrumSaid,S.trom.said-int(S.trom.words.size()));Volk.DrumSaid<S.trom.said;++Volk.DrumSaid) {
            const auto& W=S.trom.words[size_t(Volk.DrumSaid)%S.trom.words.size()];
            switch(W.what) {
            case Trom::Says::Boom:
                Sounds.Play(Else(ESound::stadion_trom,ESound::drum_fill),FMath::Min(1.,.80+.03*W.size)*Loud,0.,.80); Volk.DrumAge=0.; Volk.Push=FMath::Max(Volk.Push,.75+.5*S.trom.heat); Paper(3+FMath::Min(5,W.size/2),1.5); break;
            case Trom::Says::Clap: Sounds.Play(ESound::stadion_klap,(.62+.30*S.trom.heat)*FMath::Max(.3,Near)); Volk.Push=FMath::Max(Volk.Push,.55); break;
            case Trom::Says::Hoe: Sounds.Play(Else(ESound::stadion_hoe,ESound::crowd_cheer),.85*FMath::Max(.3,Near)); Volk.Push=1.4; Volk.Flits=.5+.5*W.size; Pawn.Plek.Cheer=FMath::Max(Pawn.Plek.Cheer,.9+.8*W.size); Paper(16*W.size,2.6); break;
            case Trom::Says::Wave: Sounds.Play(ESound::crowd_cheer,.75*FMath::Max(.3,Near)); Sounds.Play(ESound::kids_yay,.45*Loud); Volk.Push=1.4; Volk.Flits=4.; Pawn.Plek.Cheer=FMath::Max(Pawn.Plek.Cheer,3.4); Pawn.Plek.NextWave=.4; Cards(11.,true); Throw(); FeastFire(); Paper(40,3.4); break;
            }
        }
        if(Volk.Drum && Volk.DrumAge<1.) {                                       // the skin gives, and springs back
            const double Q=FMath::Exp(-Volk.DrumAge*9.)*FMath::Cos(Volk.DrumAge*46.)*FMath::Clamp((1.-Volk.DrumAge)*4.,0.,1.); Volk.Drum->SetRelativeScale3D(FVector(1.+.045*Q,1.+.045*Q,1.-.10*Q));
        }
    }

    // ---- What they sing. The drum gives the beat; between two songs there is a while with only the match.
    Volk.Next-=Dt;
    const bool bBusy=bTrom || bUnder || Volk.Hold>0. || Pawn.Plek.Joy>.5 || S.change>0. || !bMatch;
    if(Volk.Song!=None) {
        const int Before=int(Volk.Beat); Volk.Beat+=Dt*Tempo; Volk.Left-=Dt;
        const int Now=int(Volk.Beat);
        if(Now!=Before) {
            // Two on the drum, one with the hands; or all of them at once, slower: hoe!
            const int In=Now%4; const double Loud=.55*FMath::Max(.25,Near);
            if(Volk.Song==Drums) { if(In<2) Sounds.Play(Else(ESound::stadion_trom,ESound::drum_fill),Sounds.Has(ESound::stadion_trom)?Loud:0.); else if(In==2) Sounds.Play(ESound::stadion_klap,Loud*1.1); }
            else if(Volk.Song==Hoe) { if(In==0) { Sounds.Play(ESound::stadion_trom,Loud*1.1); Sounds.Play(ESound::stadion_klap,Loud); } if(In==1) Sounds.Play(ESound::stadion_hoe,Loud); }
        }
        if(Volk.Left<=0. || bBusy) { Volk.Song=None; Volk.Next=FMath::Max(Volk.Next,11.+7.*FMath::Frac(Game.time*.37)); }
    } else if(Volk.Next<=0. && !bBusy) {
        Volk.Was=Volk.Was%(Songs-1)+1; Volk.Song=Volk.Was; Volk.Beat=0.; Volk.Left=(Volk.Song==Singing?32.:16.)/Tempo;
        if(Volk.Song==Drums && !Sounds.Has(ESound::stadion_trom)) Sounds.Play(ESound::stadium_drum,.4*Near);
    }
    if(Volk.Song==Singing && Sounds.Has(ESound::stadion_zang)) Sounds.Hold(ESound::stadion_zang,.55*Near);
    const double Tact=FMath::Frac(Volk.Beat), In=FMath::Fmod(Volk.Beat,4.);
    Volk.Clap=To(Volk.Clap,Volk.Song==Drums || Volk.Song==Hoe || (bTrom && S.trom.Claps())?1.:0.,Dt,bTrom?11.:3.); Volk.Sing=To(Volk.Sing,Volk.Song==Singing?1.:0.,Dt,2.2);
    // On the other evenings they look at what drives, rolls or plays; at the concert the whole stand sings and claps with his drums.
    const auto& Show=S.arena; const bool bShow=S.here && Show.kind!=avond::Kind::None && Show.rise>.5; FVector2D Focus(P.x-PitchX,P.y);
    if(bShow) {
        if(Show.kind==avond::Kind::CarBall) Focus={Show.ball.x,Show.ball.y};
        else if(Show.kind==avond::Kind::Concert) Focus={avond::StageX0+4.,0.};
        else if(Game.active==Foot || !bInside) for(int i=0;i<Show.rigCount;i++) if(Show.rigs[size_t(i)].step>=0) Focus={Show.rigs[size_t(i)].x,Show.rigs[size_t(i)].y};
        if(Show.kind==avond::Kind::Concert && !bTrom) { const bool bDrums=Show.hits>.3; Volk.Beat=Show.Beat(); Volk.Clap=To(Volk.Clap,bDrums?1.:0.,Dt,2.); Volk.Sing=To(Volk.Sing,bDrums?0.:1.,Dt,1.6); if(bDrums && int(Volk.Beat*.5)!=Volk.Tact) { Volk.Tact=int(Volk.Beat*.5); Sounds.Play(ESound::stadion_klap,.34*Near); } }
    }
    Volk.Push=FMath::Max(0.,Volk.Push-Dt*.8); Volk.Look=To(Volk.Look,bPlay?1.:0.,Dt,1.5);
    // The hands meet when the beat is a whole number: for the drum song only on the third beat, for the slow one on the first.
    double Meet=Volk.Beat;
    if(bTrom) Meet=S.trom.Hands();
    else if(bShow && Show.kind==avond::Kind::Concert) Meet=Volk.Beat*.5; else if(Volk.Song==Drums) Meet=In>=1.5 && In<2.5?Volk.Beat:Volk.Beat-Tact+.5; else if(Volk.Song==Hoe) Meet=.25*Volk.Beat;
    // By night they hold up little lamps when they sing.
    Volk.Lamps=To(Volk.Lamps,Volk.Sing>.5 && Night>.5?1.:0.,Dt,1.2);

    // ---- The cards.
    Volk.Hold=FMath::Max(0.,Volk.Hold-Dt);
    Volk.Up=FMath::Clamp(Volk.Up+(Volk.Hold>0.?Dt/1.5:-Dt/1.1),0.,1.);
    if(Volk.Cards) {
        const bool bUp=Volk.Up>0.; if(Volk.Cards->IsVisible()!=bUp) Volk.Cards->SetVisibility(bUp);
        if(bUp) PaintTifo();
        if(bUp && Volk.CardSkin) { Volk.CardSkin->SetScalarParameterValue(TEXT("Up"),float(Volk.Up)); Volk.CardSkin->SetScalarParameterValue(TEXT("Goud"),Volk.bGold?1.f:0.f); if(Volk.Tifo) Volk.CardSkin->SetTextureParameterValue(TEXT("Map"),Volk.Tifo); }
    }
    if(Fans) {
        const double Bx=bPlay?M.ball.x:Focus.X, By=bPlay?M.ball.y:Focus.Y;
        const double Edge=FMath::Clamp((FMath::Abs(M.ball.x)-24.)/20.,0.,1.);
        const auto Set=[&](const TCHAR* Name,double Value) { Fans->SetScalarParameterValue(Name,float(Value)); };
        Fans->SetVectorParameterValue(TEXT("Bal"),FLinearColor(float(Bx),float(By),0.f,0.f));
        Set(TEXT("Kijk"),bPlay?Volk.Look:bShow?1.:bInside?.8:0.); Set(TEXT("Druk"),bPlay?FMath::Clamp(Edge*(.35+.65*M.heat)+Volk.Push*.7,0.,1.):FMath::Max(bShow?.75*Show.heat:0.,FMath::Min(1.,Volk.Push*.7)));
        Set(TEXT("Klap"),Volk.Clap); Set(TEXT("Zing"),Volk.Sing); Set(TEXT("Maat"),Volk.Sing>Volk.Clap?Volk.Beat*.5:Meet); Set(TEXT("Kaart"),Volk.Up*Volk.Up); Set(TEXT("Licht"),Volk.Lamps);
    }
    if(Volk.GrassSkin && Far<90.) {
        Volk.GrassSkin->SetVectorParameterValue(TEXT("Him"),Game.active==Foot && P.z<Ground+.5?FLinearColor(float(P.x-PitchX),float(P.y),0.f,0.f):FLinearColor(9999.f,9999.f,0.f,0.f));
        Volk.GrassSkin->SetVectorParameterValue(TEXT("Bal"),bMatch?FLinearColor(float(M.ball.x),float(M.ball.y),M.ball.z<.35?1.f:0.f,0.f):FLinearColor(9999.f,9999.f,0.f,0.f));
    }
}
