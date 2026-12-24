// The choir in the shop windows of his ship, as he sees and hears it (the rules: IslandKoor.h, the models: Tools/ship/koor.py). Asleep they lean against each other and
// breathe; whoever stands before them wakes them, one after another; they look at him and jump when he jumps; and when they sing every note is a hop of the one whose note it is.
#include "IslandGame.h"
#include "IslandInside.h"
#include "IslandThuis.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"

using namespace island;

double IslandTune(const TCHAR* Key,double Value);                  // the numbers behind a line of the photo list (IslandTale.cpp)

namespace IslandKoorShow
{
    const FVector Ship(LinerX,LinerY,0.);
    constexpr double Floor=9.;
    // A voice for every kind of shop. The sounds that stand in are all in C; `Down` brings them to the same octave, a high voice stays a high one.
    struct FVoice { const TCHAR* Own; ESound Else; int Down; double Loud; };
    const FVoice Voices[Koor::Sorts]={{TEXT("koor_boek"),ESound::piano_note,0,.85},{TEXT("koor_sok"),ESound::dorp_tulp,0,.5},{TEXT("koor_brood"),ESound::speeldoos,-12,.7},
        {TEXT("koor_snoep"),ESound::lijn_noot,0,.42},{TEXT("koor_pizza"),ESound::dorp_bel,0,.45},{TEXT("koor_doos"),ESound::speeldoos,0,.6}};
    constexpr int Tints[7]={0xff3b30,0xff9a1f,0xffd62e,0x34d95a,0x2fb4ff,0x9a5cff,0xff5cc0};
}

void AIslandPilot::KoorPress()
{
    using namespace IslandKoorShow;
    Koor& K=Thuiswerk->Koortje.K; const Pose& P=Game.Player();
    const int Window=Koor::Nearest(P.x-LinerX,P.y-LinerY,2.4);
    if(Window<0) return;
    const bool bSings=K.Press(Window);
    Sounds.Play(bSings?ESound::pop:ESound::poof_new,bSings?.4:.25,0.,bSings?1.5:1.6);
    if(HomeOthers.Num() && HomeTold.Num()<16) HomeTold.Add({FName(TEXT("speel")),6u|uint32(Window)<<4,FVector(P.x,P.y,P.z),float(bSings?K.Sung(Window):0.),bSings?1.f:0.f});
}

void AIslandPilot::AnimateKoor(double Dt)
{
    using namespace IslandKoorShow;
    if(!Thuiswerk || !Thuiswerk->Koortje.bBuilt) return;
    auto& T=Thuiswerk->Koortje; Koor& K=T.K; auto& Luck=Effects.Random;
    const double Now=Game.time; const FVector Eye=Camera->GetComponentLocation()*.01-Ship;
    if(bTest && Dt>0.) if(const int Which=int(IslandTune(TEXT("koor"),0.)); Which!=T.Set) { T.Set=Which; for(int i=0;i<Which && i<6;i++) if(!K.Singing(2+i)) K.Press(2+i); }      // koor=4: four windows sing
    K.Around(Dt);
    const bool bNear=FMath::Abs(Eye.X)<24. && FMath::Abs(Eye.Y)<44. && Eye.Z>8. && Eye.Z<24.;
    if(bNear!=T.bSeen || Dt==0.) { T.bSeen=bNear; for(auto* Row:T.Rows) if(Row) Row->SetVisibility(bNear); }
    if(!bNear) { T.Parties=K.parties; T.bAir=Game.airborne; return; }
    // ---- Who stands at which window, and who jumps there.
    const Pose& P=Game.Player(); const FVector Me(P.x-LinerX,P.y-LinerY,P.z);
    const bool bFoot=Game.active==Foot && Game.riding<0 && FMath::Abs(Me.Z-Floor)<3.; const bool bJumps=bFoot && Game.airborne && !T.bAir; T.bAir=Game.airborne;
    FVector Whom[Koor::Count]; double Gap[Koor::Count];
    for(int w=0;w<Koor::Count;w++) {
        const FVector2D Mid(Koor::At[w].side*8.4,Koor::At[w].y); Gap[w]=99.;
        const auto Look=[&](const FVector& One) { const double D=FMath::Sqrt(FMath::Square(One.X-Mid.X)+FMath::Square(FMath::Max(0.,FMath::Abs(One.Y-Mid.Y)-2.))); if(D<Gap[w]) { Gap[w]=D; Whom[w]=One; } };
        if(bFoot) Look(Me);
        for(const FOther& Mate:HomeOthers) if(Mate.bFoot && FMath::Abs(Mate.At.Z-Floor)<3.) Look(Mate.At-Ship);
    }
    // ---- The song: every note heard as far as it is, and the one who sings it hops.
    const double Many=1./FMath::Sqrt(double(FMath::Max(1,K.together)));
    for(const Koor::Tone& N:K.tones) {
        T.Hop[N.window][N.head]=1.; T.Long[N.window][N.head]=FMath::Clamp(N.length*Koor::Beat*.9,.2,.6);
        const FVector From(Koor::At[N.window].side*9.,Koor::HeadY(N.window,N.head),10.2); const double Far=FVector::Dist(Eye,From), Soft=FMath::Pow(FMath::Clamp(1.-(Far-4.)/34.,0.,1.),1.5);
        const FVoice& V=Voices[Koor::At[N.window].sort];
        const ESound Voice=Klank(V.Own,V.Else);
        if(Soft>.02) Sounds.Play(Voice,V.Loud*Soft*Many*.62,0.,FMath::Pow(2.,(N.half+(Voice==V.Else?V.Down:0))/12.));
        if(Far<24. && Dt>0.) for(int i=0;i<2;i++) Effects.Emit(Ship+From+FVector(-Koor::At[N.window].side*(.25+.3*Luck.FRand()),Luck.FRandRange(-.15f,.15f),.35),FVector(0.,Luck.FRandRange(-.2f,.2f),Luck.FRandRange(.5f,1.1f)),
            FLinearColor(FColor::FromHex(FString::Printf(TEXT("%06x"),Tints[(N.head+N.window*2)%7])))*1.4f,EIslandMask::Halo,Luck.FRandRange(.6f,1.1f),Luck.FRandRange(.03f,.06f),0.f,0.f);
    }
    if(K.parties!=T.Parties) {
        T.Parties=K.parties;
        if(Dt>0.) { Sounds.Play(ESound::kids_yay,.45); Lore.Confetti=FMath::Max(Lore.Confetti,.9); Cast2.Cheer=1.6; AlbumAsk(TEXT("koor"),HomeOthers.Num()?0:-1,-1,1.2); }
    }
    // ---- Where they stand and how. A window whose five have not moved is left alone.
    int Used[12]{};
    for(int w=0;w<Koor::Count;w++) {
        const Koor::Window& W=Koor::At[w]; const bool bSings=K.Singing(w), bBy=Gap[w]<2.3, bUp=bSings || bBy;
        if(bUp && !T.bUp[w] && Dt>0. && bBy) Sounds.Play(ESound::pop,.16,0.,1.9);
        T.bUp[w]=bUp;
        for(int h=0;h<Koor::Heads;h++) {
            double& Wake=T.Wake[w][h]; double& Hop=T.Hop[w][h]; double& Turn=T.Turn[w][h]; double& Wait=T.Wait[w][h];
            Wake+=((bUp?1.:0.)-Wake)*(1.-FMath::Exp(-Dt*(bUp?9.-1.3*h:2.2+.3*h)));
            if(bJumps && bBy && !bSings) Wait=.06+.07*h;
            if(Wait>0. && (Wait-=Dt)<=0.) { Hop=1.; T.Long[w][h]=.45; }
            Hop=FMath::Max(0.,Hop-Dt/FMath::Max(.15,T.Long[w][h]));
            const FVector Stand(W.side*Koor::SillX,Koor::HeadY(w,h),Koor::SillZ);
            const double Out=W.side<0?0.:UE_DOUBLE_PI;                                                    // facing the hall
            double Want=.22*FMath::Sin(Now*UE_DOUBLE_PI/(2.*Koor::Beat)+w)*(bSings?1.:0.);
            if(bBy) Want=FMath::Clamp(FMath::FindDeltaAngleRadians(Out,FMath::Atan2(Whom[w].Y-Stand.Y,Whom[w].X-Stand.X)),-.95,.95)*(bSings?.5:1.);
            Turn+=(Want*Wake-Turn)*(1.-FMath::Exp(-Dt*8.));
            const double Sleep=1.-Wake, Arc=4.*Hop*(1.-Hop), Breath=.02*FMath::Sin(Now*1.5+h*.7+w);
            const double Lean=(h%2?-1.:1.)*.30*Sleep+(bSings?.10*FMath::Sin(Now*UE_DOUBLE_PI/Koor::Beat*.5+h*.4)*Wake:0.), Tall=(1.-.16*Sleep)*(1.+Breath*Sleep+.17*Arc-.10*(Hop>.86?1.:0.));
            const double Size=1.24+.12*((h*7+w*3)%4)/3.;
            const int Row=int(W.sort)*2+h%2;
            if(T.Rows[Row] && Used[Row]<T.Rows[Row]->GetInstanceCount()) {
                const FQuat Q=FQuat(FVector::UpVector,Out+Turn)*FQuat(FVector(1.,0.,0.),Lean);
                T.Rows[Row]->UpdateInstanceTransform(Used[Row]++,FTransform(Q,(Ship+Stand+FVector(0.,0.,.17*Arc*Wake))*100.,FVector(Size*(1.+.06*Sleep-.05*Arc),Size*(1.+.06*Sleep-.05*Arc),Size*Tall)),false,false,true);
            }
        }
    }
    for(int i=0;i<12;i++) if(T.Rows[i] && Used[i]) T.Rows[i]->MarkRenderInstancesDirty();
}
