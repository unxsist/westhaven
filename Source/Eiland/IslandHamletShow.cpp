// What stands on the squares of the hamlets comes to life here: IslandHamletSpel.cpp says how it stands and what is heard, this file moves the models, plays the
// tones, throws him up and lets sparks, water and coloured fire fly. IslandHamlets.inl puts all of it down.
#include "IslandGame.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"

using namespace island;
using HToy=hamlet::Toy;          // (a Toy is a box with a lid too)
using hamlet::Says;

namespace
{
// Which toys ask for the key with the yellow card. The others answer when he walks past or jumps on them; the key works there too, but nothing has to be said.
bool Asks(HToy K) { return K==HToy::Gong || K==HToy::Horn || K==HToy::Shell || K==HToy::Seesaw || K==HToy::Pump || K==HToy::Fire || K==HToy::Honk; }
// The voice of each, and how fast it is played for its lowest tone.
struct FVoice { ESound Own,Else; double Gain,Rate,ElseRate; };
FVoice VoiceOf(HToy K)
{
    switch(K) {
    case HToy::Drum: return {ESound::dorp_trommel,ESound::ton,.75,1.,.8};
    case HToy::Mushroom: return {ESound::dorp_pudding,ESound::boing,.55,1.5,1.};
    case HToy::Jelly: return {ESound::dorp_pudding,ESound::boing,.62,1.,.75};
    case HToy::Gong: return {ESound::dorp_gong,ESound::spoor_gong,.80,1.,.7};
    case HToy::Horn: return {ESound::dorp_alphoorn,ESound::foghorn,.70,1.,1.5};
    case HToy::Honk: return {ESound::brug_schipshoorn,ESound::horn_boat,.62,1.15,1.1};
    case HToy::Shell: return {ESound::dorp_schelp,ESound::foghorn,.62,1.,2.};
    case HToy::Buoy: return {ESound::ship_bell,ESound::ding,.50,.8,.7};
    case HToy::Ice: return {ESound::dorp_ijs,ESound::ding,.60,1.,1.};
    case HToy::Key: return {ESound::dorp_plank,ESound::piano_note,.72,1.,1.};
    case HToy::Tulip: return {ESound::dorp_tulp,ESound::magic_sparkle,.55,1.,1.};
    case HToy::Wheel: return {ESound::dorp_molen,ESound::ding,.50,1.,.8};
    case HToy::Jar: return {ESound::dorp_kruik,ESound::kokosnoot,.72,1.,.8};
    case HToy::Seesaw: return {ESound::dorp_plank,ESound::wood_smash,.55,.6,1.3};
    default: return {ESound::pop,ESound::pop,.3,1.,1.};
    }
}
const FLinearColor Flames[6]={{1.f,.46f,.07f},{.10f,.52f,1.f},{.16f,1.f,.30f},{1.f,.20f,.62f},{.62f,.22f,1.f},{1.f,.92f,.42f}};
FVector Way(double Yaw) { return FVector(FMath::Cos(Yaw),FMath::Sin(Yaw),0.); }
}

// Which toy the key belongs to where he stands: none when a ride, a bed or a door is nearer at hand.
int AIslandPilot::HamletToy() const
{
    if(!Hamlets.Toys.Num() || Game.active!=Foot || Game.riding>=0 || Game.Swimming() || Game.skydive || Game.nook>=0) return -1;
    const Pose& P=Game.Player(); const int I=Hamlets.Play.Within(P.x,P.y,P.z); if(I<0) return -1;
    const Vehicle Near=Game.Nearby();
    return Near!=Foot && Distance(P,Game.fleet[Near])<Game.Ride(Near).length*.5+1.6?-1:I;
}
const TCHAR* AIslandPilot::HamletWords() const
{
    const int I=HamletToy(); if(I<0) return nullptr;
    switch(hamlet::Plays()[size_t(I)].kind) {
    case HToy::Gong: return TEXT("Slaan!");
    case HToy::Horn: case HToy::Shell: return TEXT("Blazen!");
    case HToy::Honk: return TEXT("Toeteren!");
    case HToy::Seesaw: return TEXT("Lanceren!");
    case HToy::Pump: return TEXT("Spuiten!");
    case HToy::Fire: return TEXT("Toveren!");
    default: return nullptr;
    }
}
// He pressed the key. True when it is used up here.
bool AIslandPilot::HamletKey()
{
    const int I=HamletToy(); if(I<0) return false;
    if(!Asks(hamlet::Plays()[size_t(I)].kind) && !Prompt().IsEmpty()) return false;       // there is something here that he can read about: that goes first
    return Hamlets.bPress=true;
}
// A friend pressed it at this one.
void AIslandPilot::HamletHeard(const FVector& At,int I)
{
    const auto All=hamlet::Plays(); if(I<0 || I>=int(All.size()) || !Hamlets.Toys.IsValidIndex(I) || At.ContainsNaN()) return;
    const hamlet::Play& P=All[size_t(I)]; if(FVector::DistSquared(At,FVector(P.x,P.y,P.z))>9.) return;
    int Who=1; double Least=1.e12; for(int K=0;K<Gevel.Others.Num();K++) if(const double D=FVector::DistSquared2D(Gevel.Others[K],At);D<Least) { Least=D; Who=K+1; }
    Hamlets.Play.Heard(I,Who);
}

void AIslandPilot::AnimateHamlets(double Dt)
{
    auto& H=Hamlets; const auto All=hamlet::Plays();
    if(!H.Toys.Num() || H.Toys.Num()!=int32(All.size()) || Dt<=0.) { H.bPress=false; return; }
    const double T=Game.time; const FVector Eye=Camera->GetComponentLocation()*.01; const bool bFoot=Game.active==Foot; auto& Dice=Effects.Random;
    const auto Any=[&](double A,double B) { return A+(B-A)*Dice.FRand(); };
    // ---- Who is there: he himself, and the friends in this world.
    TArray<hamlet::Hand,TInlineAllocator<9>> Hands;
    if(const Pose& P=Game.Player(); Game.riding<0 && !Game.Swimming() && !(Game.Flying() && Game.airborne)) {
        hamlet::Hand& Me=Hands.AddDefaulted_GetRef(); Me.x=P.x; Me.y=P.y; Me.z=P.z; Me.vx=FMath::Cos(P.yaw)*P.speed; Me.vy=FMath::Sin(P.yaw)*P.speed; Me.vz=Game.airborne?P.vz:0.; Me.foot=bFoot; Me.press=H.bPress && bFoot;
    }
    H.bPress=false;
    if(H.Was.Num()!=Gevel.Others.Num()) H.Was=Gevel.Others;
    for(int K=0;K<Gevel.Others.Num() && K<8;K++) {
        const FVector Now=Gevel.Others[K],Go=(Now-H.Was[K])/FMath::Max(Dt,.004); H.Was[K]=Now; if(Go.SizeSquared()>1600.) continue;      // he was put somewhere else
        hamlet::Hand& Each=Hands.AddDefaulted_GetRef(); Each.x=Now.X; Each.y=Now.Y; Each.z=Now.Z; Each.vx=Go.X; Each.vy=Go.Y; Each.vz=Go.Z; Each.who=K+1;
    }
    AnimateHof(Dt,std::span<const hamlet::Hand>(Hands.GetData(),size_t(Hands.Num())));
    AnimateKabel(Dt,std::span<const hamlet::Hand>(Hands.GetData(),size_t(Hands.Num())));
    // ---- The rules.
    double Up=0.,Ax=0.,Ay=0.; H.Out.clear();
    H.Play.Step(FMath::Min(Dt,.1),std::span<const hamlet::Hand>(Hands.GetData(),size_t(Hands.Num())),H.Out,Up,Ax,Ay);
    for(int I:H.Play.told) { const hamlet::Play& P=All[size_t(I)]; Gevel.Told.Add(FVector4(P.x,P.y,P.z,1000.+I)); }      // the way the doors tell it, notes/samen.md
    H.Play.told.clear();
    if(Up>0. && bFoot && Game.riding<0 && !Game.Swimming()) { Game.fleet[Foot].vz=Up; Game.airborne=true; H.Toss=.60; H.Aside=FVector2D(Ax,Ay); }
    // A little to the side as well, once he is loose from the ground: onto the toadstool he ran against, or in from the end of the seesaw.
    if(H.Toss>0.) { H.Toss-=Dt; if(!Game.airborne || !bFoot) H.Toss=0.; else if(H.Toss<.50) { Pose& P=Game.fleet[Foot]; const double X=P.x+H.Aside.X*Dt,Y=P.y+H.Aside.Y*Dt; if(!Game.Obstructed(X,Y,P.z,.3)) { P.x=X; P.y=Y; } } }

    // ---- What is heard and seen of it.
    const auto Head=[&](const hamlet::Play& P) { return FVector(P.x,P.y,P.z+(P.kind==HToy::Gong || P.kind==HToy::Buoy || P.kind==HToy::Ice || P.kind==HToy::Tulip || P.kind==HToy::Wheel?1.6:P.kind==HToy::Horn || P.kind==HToy::Shell?1.1:FMath::Max(.2,hamlet::TopOf(P)))); };
    const auto Ring=[&](ESound Which,double Gain,const FVector& At,double Rate,double Near=14.) { Sounds.PlayAt(Which,Gain,At-Eye,ViewYaw,Near,Rate); };
    const auto Tone=[&](const hamlet::Play& P,int Note,double Strong) {
        const FVoice V=VoiceOf(P.kind); const bool bOwn=Sounds.Has(V.Own); double Rate=(bOwn?V.Rate:V.ElseRate)*FMath::Pow(2.,Note/12.); while(Rate>2.9) Rate*=.5;
        Ring(bOwn?V.Own:V.Else,V.Gain*FMath::Clamp(Strong,.2,1.5),Head(P),Rate,P.kind==HToy::Gong || P.kind==HToy::Horn || P.kind==HToy::Shell?34.:14.); };
    const auto Hue=[&](int Note,float A=1.f) { FLinearColor C=FLinearColor::MakeFromHSV8(uint8(((Note%12+12)%12)*21),190,255); C.A=A; return C; };
    for(const hamlet::Event& E:H.Out) {
        const hamlet::Play& P=All[size_t(E.toy)]; const FVector At=Head(P); const bool bNear=FVector::DistSquared(At,Eye)<90.*90.;
        switch(E.what) {
        case Says::Tone: case Says::Echo: {
            Tone(P,E.note,E.strong); if(!bNear) break;
            const int Many=E.alone?4:8; const FLinearColor C=Hue(P.note);
            // Every tone flies up as a little light in its own colour; and each toy has something of its own.
            for(int N=0;N<Many;N++) { const double A=Any(0.,6.28),R=P.kind==HToy::Drum || P.kind==HToy::Mushroom || P.kind==HToy::Jelly?hamlet::WideOf(P)*.9:.35; auto& M=Effects.Emit(At+FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,0.),FVector(FMath::Cos(A)*Any(.2,1.2),FMath::Sin(A)*Any(.2,1.2),Any(.8,2.4)),C,N%3?EIslandMask::Core:EIslandMask::Glint,Any(.6,1.2),Any(.03,.07),.01,.6); M.Drag=1.1; }
            if(P.kind==HToy::Drum && !E.alone) Toon(EToon::Stofring,FVector(P.x,P.y,P.z+.05),.5);
            else if(P.kind==HToy::Tulip) for(int N=0;N<(E.alone?6:16);N++) { auto& M=Effects.Emit(At+FVector(Any(-.15,.15),Any(-.15,.15),.35),FVector(Any(-.7,.7),Any(-.7,.7),Any(.9,2.2)),FLinearColor(1.f,.86f,.35f,1.f),EIslandMask::Core,Any(1.2,2.6),Any(.015,.035),0.,.35); M.Drag=1.; M.Wind=.7; }
            else if(P.kind==HToy::Ice) Toon(EToon::Sneeuw,At+FVector(0.,0.,.4),E.alone?.25:.45);
            else if(P.kind==HToy::Jelly && !E.alone) for(int N=0;N<10;N++) { const double A=Any(0.,6.28); Effects.Emit(At+FVector(FMath::Cos(A)*.8,FMath::Sin(A)*.8,-.2),FVector(FMath::Cos(A)*Any(1.,2.4),FMath::Sin(A)*Any(1.,2.4),Any(1.4,3.)),FLinearColor(1.f,.42f,.62f,.95f),EIslandMask::Drop,.8,Any(.03,.07),0.,9.); }
            else if(P.kind==HToy::Mushroom && !E.alone) for(int N=0;N<14;N++) { const double A=Any(0.,6.28); auto& M=Effects.Emit(FVector(P.x+FMath::Cos(A)*.9,P.y+FMath::Sin(A)*.9,P.z+.55*P.size),FVector(FMath::Cos(A)*Any(.5,1.4),FMath::Sin(A)*Any(.5,1.4),Any(-.1,.5)),FLinearColor(1.f,.90f,.62f,.5f),EIslandMask::Dust,Any(1.,1.9),.10,.32,-.05); M.Drag=1.4; M.Wind=.8; }
            break; }
        case Says::Boom: case Says::Horn: {
            Tone(P,E.note,E.strong); if(!bNear) break;
            if(E.what==Says::Boom) for(int N=0;N<26;N++) { const double A=N*TWO_PI/26.; const FVector Side(FMath::Sin(P.yaw),-FMath::Cos(P.yaw),0.),Out=Side*FMath::Cos(A)+FVector::UpVector*FMath::Sin(A); auto& M=Effects.Emit(At+Way(P.yaw)*.15+Out*.6,Out*Any(2.6,3.6)+Way(P.yaw)*.8,FLinearColor(1.f,.80f,.34f,E.alone?.5f:.95f),EIslandMask::Core,.7,.05,.02,0.); M.Drag=1.3; }
            else { const FVector Bell=FVector(P.x,P.y,P.z)+Way(P.yaw)*(P.kind==HToy::Horn?2.9:.9)*P.size+FVector(0.,0.,1.1); for(int N=0;N<(E.alone?7:15);N++) { auto& M=Effects.Emit(Bell+FVector(Any(-.15,.15),Any(-.15,.15),Any(-.15,.15)),Way(P.yaw+Any(-.35,.35))*Any(1.6,4.6)+FVector(0.,0.,Any(.5,1.8)),Hue(P.note+N*2,.9f),N%4?EIslandMask::Halo:EIslandMask::Glint,Any(1.2,2.4),Any(.05,.11),.05,-.2,Any(-2.,2.)); M.Drag=.9; M.Wind=.6; } }
            break; }
        case Says::Together: {
            // Two at once: everything on the square lights up, and it rains paper.
            Ring(ESound::chime_star,.55,At,1.+.12*(H.Fests%3)); if(H.Fests++%3==2) Ring(ESound::kids_yay,.35,At,1.1); if(!bNear) break;
            const FVector Mid(All[size_t(E.toy)].x,All[size_t(E.toy)].y,P.z+1.2); Toon(EToon::Confetti,Mid,.9); int Done=0;
            for(size_t K=0;K<All.size() && Done<9;K++) if(All[K].group==P.group) { Toon(EToon::Glitter,Head(All[K])+FVector(0.,0.,.3),.5); Done++; }
            break; }
        case Says::Launch: Ring(ESound::boing,.8,At,.9); Ring(ESound::whoosh,.45,At,.8); if(bNear) { Toon(EToon::Stofring,FVector(P.x,P.y,P.z+.1)+Way(P.yaw)*(H.Play.Of(E.toy).lean*2.15),.8); if(E.own) H.Trail=1.2; } break;
        case Says::Drop: H.Drop=T; H.DropOn=FVector(P.x,P.y,P.z+.45)+Way(P.yaw)*(E.note*2.15); Ring(ESound::whoosh,.25,At,1.4); break;
        case Says::Spray: Ring(ESound::splash_small,.5,At,1.1+.1*P.note); Ring(ESound::kikker_groot,.35,At,1.25+.12*P.note); break;
        case Says::Flame: Ring(ESound::vuur_woesj,.6,At,1.+.06*E.note); if(bNear) { const FLinearColor C=Flames[FMath::Clamp(E.note,0,5)]; Toon(EToon::Vonken,At+FVector(0.,0.,.4),.6); for(int N=0;N<30;N++) { auto& M=Effects.Emit(At+FVector(Any(-.3,.3),Any(-.3,.3),.1),FVector(Any(-.8,.8),Any(-.8,.8),Any(2.4,5.6)),C,EIslandMask::Core,Any(.5,1.1),Any(.10,.24),.05,-.6); M.Drag=1.2; } } break;
        }
    }
    // The melon on its way down to the other end.
    if(H.Melon) {
        const double Age=T-H.Drop; const bool bFalls=Age>=0. && Age<2.4;
        if(bFalls!=H.bMelon) { H.bMelon=bFalls; H.Melon->SetVisibility(bFalls); if(bFalls) H.bSquashed=false; }
        if(bFalls) {
            const double Left=.95-Age; FVector At=H.DropOn+FVector(0.,0.,Left>0.?.24+16.*.5*FMath::Square(Left)+Left*1.5:.24); if(Left<=0.) At+=FVector(FMath::Sin(H.DropOn.X)*1.6*-Left,FMath::Cos(H.DropOn.X)*1.6*-Left,FMath::Max(-.3,2.4*-Left-8.*Left*Left));
            H.Melon->SetRelativeLocationAndRotation(At*100.,FRotator(Age*260.,Age*90.,0.)); H.Melon->SetRelativeScale3D(FVector(1.25,1.25,1.05));
            if(Left<=0. && !H.bSquashed) { H.bSquashed=true; Ring(ESound::landing_thud,.7,At,1.2); }
        }
    }
    // Stars behind him while he flies.
    if(H.Trail>0.) { H.Trail-=Dt; if(!Game.airborne) H.Trail=0.; else Blijf(EBlijf::Sterrenspoor,FVector(Game.Player().x,Game.Player().y,Game.Player().z+.7),.8); }

    // ---- How they stand now. Only what is near and moves is touched.
    for(int32 K=0;K<H.Toys.Num();K++) {
        const hamlet::Play& P=All[size_t(K)]; auto& Each=H.Toys[K]; const double Far=FMath::Square(P.x-Eye.X)+FMath::Square(P.y-Eye.Y); if(Far>240.*240.) continue;
        const hamlet::State& S=H.Play.Of(K);
        if(P.kind==HToy::Fire) {
            const FVector At(P.x,P.y,P.z+.12); const int C=S.times?FMath::Clamp(S.colour,0,5):0; if(Far>140.*140.) continue;
            if(C==0) Blijf(EBlijf::Kampvuur,At,.75+.45*S.flow);
            else {                                                           // the fire in a colour of its own, until somebody throws in the next handful
                if(Dice.FRand()<Dt*46.) { const double A=Any(0.,6.28),R=.28*FMath::Sqrt(Any(0.,1.)); auto& M=Effects.Emit(At+FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,0.),FVector(-FMath::Cos(A)*R*1.2,-FMath::Sin(A)*R*1.2,Any(1.1,2.2)*(1.+.6*S.flow)),Flames[C],EIslandMask::Core,Any(.4,.75),Any(.16,.27),-.08,-.5); M.Wind=.5; }
                if(Dice.FRand()<Dt*7.) { auto& M=Effects.Emit(At+FVector(0.,0.,.5),FVector(Any(-.5,.5),Any(-.5,.5),Any(1.4,3.4)),Flames[C],EIslandMask::Core,Any(.8,1.8),.011,0.,-.7); M.Wind=1.; M.Drag=.7; }
                Effects.Emit(At+FVector(0.,0.,.4),FVector::ZeroVector,Flames[C]*FLinearColor(1.f,1.f,1.f,float(.05+.13*Game.weather.Night())),EIslandMask::Halo,Dt*1.6,1.5,0.,0.);
            }
            continue;
        }
        if(P.kind==HToy::Pump && S.flow>.03 && Far<90.*90.) {                 // out of the mouth of the frog, in an arc over the basin
            const double Hard=FMath::Min(1.4,S.flow); for(double N=Hard*150.*Dt;N>0.;N-=1.) if(N>=1. || Dice.FRand()<N) { auto& M=Effects.Emit(FVector(P.x,P.y,P.z+1.44*P.size)+Way(P.yaw)*.24*P.size,Way(P.yaw+Any(-.06,.06))*Any(2.2,2.9)*(1.+.9*Hard)+FVector(0.,0.,Any(2.4,3.1)),FLinearColor(.80f,.94f,1.f,.95f),Dice.FRand()<.8f?EIslandMask::Drop:EIslandMask::Spray,Any(.8,1.2),Any(.03,.07),.03,9.8); M.Drag=.1; }
            Sounds.Linger(ESound::water_hose,.16*Hard*FMath::Clamp(1.-FMath::Sqrt(Far)/40.,0.,1.),.15,1.4);
        }
        if(!Each.Body || Each.Index<0) continue;
        const bool bMoves=FMath::Abs(S.squash)>.002 || FMath::Abs(S.swing)>.002 || FMath::Abs(S.spin)>.004 || S.tilt!=Each.Tilt || S.open!=Each.Open;
        if(!bMoves && !Each.bMoved) continue;
        Each.bMoved=bMoves; Each.Tilt=S.tilt; Each.Open=S.open;
        FQuat Turn=FQuat::Identity; FVector Off=FVector::ZeroVector,Big(1.);
        const auto Squeeze=[&](double By) { const double Z=1.+By*S.squash; Big=FVector(1./FMath::Sqrt(FMath::Max(.4,Z)),1./FMath::Sqrt(FMath::Max(.4,Z)),Z); };
        switch(P.kind) {
        case HToy::Drum: Squeeze(.34); break;
        case HToy::Mushroom: Squeeze(.62); break;
        case HToy::Jelly: Squeeze(1.); Turn=FQuat(FVector::ForwardVector,S.swing*.07); break;
        case HToy::Gong: Turn=FQuat(FVector::ForwardVector,S.swing*.50); break;
        case HToy::Horn: case HToy::Shell: case HToy::Honk: Big=FVector(1.-.10*S.squash); Off=FVector(0.,.10*S.squash,0.); break;
        case HToy::Buoy: Turn=FQuat(FVector::ForwardVector,S.swing*.75)*FQuat(FVector::RightVector,S.squash*.5); break;
        case HToy::Ice: Big=FVector(1.-.05*S.squash,1.-.05*S.squash,1.+.10*S.squash); break;
        case HToy::Key: Off=FVector(0.,0.,FMath::Clamp(S.squash*.16,-.05,.03)); Turn=FQuat(FVector::RightVector,S.squash*.05); break;
        case HToy::Tulip: Turn=FQuat(FVector::ForwardVector,S.swing*.30)*FQuat(FVector::RightVector,S.squash*.35); Big=FVector(1.+.42*S.open,1.+.42*S.open,1.-.14*S.open+.12*S.squash); break;
        case HToy::Wheel: Turn=FQuat(FVector::UpVector,S.turn); break;
        case HToy::Seesaw: Turn=FQuat(FVector::RightVector,S.tilt*.245); break;
        case HToy::Pump: Turn=FQuat(FVector::ForwardVector,-S.tilt*.62); break;
        case HToy::Jar: Turn=FQuat(FVector::ForwardVector,S.swing*.13)*FQuat(FVector::RightVector,S.squash*.18); Squeeze(.12); break;
        default: break;
        }
        const FTransform& Rest=Each.Rest;
        Each.Body->UpdateInstanceTransform(Each.Index,FTransform(Rest.GetRotation()*Turn,Rest.GetLocation()+Rest.GetRotation().RotateVector(Off)*100.*P.size,Rest.GetScale3D()*Big),true,true,false);
    }
    // ---- Where nobody has touched anything for a while a glint runs over the toys, one after the other: that is where something can be done.
    if(T>=H.NextGlint || H.NextGlint>T+20.) {
        const Pose& P=Game.Player(); int Best=-1; double Least=42.*42.;
        for(int32 K=0;K<H.Toys.Num();K++) if(All[size_t(K)].kind!=HToy::Swing && All[size_t(K)].kind!=HToy::Fire) if(const double D=FMath::Square(All[size_t(K)].x-P.x)+FMath::Square(All[size_t(K)].y-P.y);D<Least) { Least=D; Best=K; }
        H.NextGlint=T+1.;
        if(Best>=0) {
            const int Group=All[size_t(Best)].group; int First=Best; while(First>0 && All[size_t(First-1)].group==Group) First--;
            bool bQuiet=true; int Last=First; for(int K=First;K<int(All.size()) && All[size_t(K)].group==Group;K++) { bQuiet&=H.Play.now-H.Play.Of(K).last>9.; Last=K; }
            H.Glint=(H.GlintIn==Group && bQuiet)?H.Glint+1:0; H.GlintIn=Group; const int Here=First+H.Glint%(Last-First+1+18);                     // once round, then a rest
            H.NextGlint=T+.22;
            if(bQuiet && Here<=Last) { auto& M=Effects.Emit(Head(All[size_t(Here)])+FVector(0.,0.,.35),FVector(0.,0.,.25),FLinearColor(1.f,.96f,.72f,1.f),EIslandMask::Glint,.7,.20,-.05,0.,1.5); M.bGlint=true; }
        }
    }
}
