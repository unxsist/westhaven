// The answer of a play garden to whoever comes down its slide (IslandHof.h says when and how strongly): the whale spouts, the dragon blows rings of smoke, the snail
// lets a rainbow run round its shell, the train whistles. Nothing here is solid and nothing is sent; every PC works it out from where everybody stands.
#include "IslandGame.h"
#include "IslandHof.h"
#include "Camera/CameraComponent.h"

using namespace island;

void AIslandPilot::AnimateHof(double Dt,std::span<const hamlet::Hand> Hands)
{
    static const bool bBare=FParse::Param(FCommandLine::Get(),TEXT("HofKaal")); auto& H=Hof;
    const auto Mouths=hof::Mouths(); if(bBare || Mouths.empty() || Dt<=0.) return;
    const FVector Eye=Camera->GetComponentLocation()*.01; auto& Dice=Effects.Random; const double T=Game.time;
    const auto Any=[&](double A,double B) { return A+(B-A)*Dice.FRand(); };
    const auto Ring=[&](ESound Which,ESound Else,double Gain,const FVector& At,double Rate,double Near=26.) { Sounds.PlayAt(Sounds.Has(Which)?Which:Else,Gain,At-Eye,ViewYaw,Near,Rate); };
    const auto Hue=[&](double Way,float A=1.f) { FLinearColor C=FLinearColor::MakeFromHSV8(uint8(int(Way*255.)&255),200,255); C.A=A; return C; };
    H.Said.clear(); H.Wonder.Step(FMath::Min(Dt,.1),Hands,H.Said);

    // ---- What is heard when it begins.
    for(const hof::Reply& R:H.Said) {
        const hof::Mouth* M=nullptr; for(const hof::Mouth& Each:Mouths) if(Each.garden==R.garden) { M=&Each; break; } if(!M) continue;
        const FVector At(M->x,M->y,M->z); const double Loud=R.why==hof::Why::Self?.30:R.why==hof::Why::Top?.42:R.why==hof::Why::Down?.62:.78,Turn=R.why==hof::Why::Third?1.12:R.why==hof::Why::Both?.94:1.+.03*(R.times%3);
        switch(M->act) {
        case hof::Act::Smoke: Ring(R.strong>.9?ESound::dier_draak_vuur:ESound::dragon_puff,ESound::dragon_puff,Loud,At,Turn); if(R.strong>1.2) Ring(ESound::dier_draak,ESound::dragon_purr,.5,At,1.1); break;
        case hof::Act::Spout: Ring(ESound::splash_big,ESound::splash_small,Loud*.8,At,Turn*1.1); if(R.strong>.9) Ring(ESound::whale_song,ESound::bubbles,.5,At,1.15*Turn); break;
        case hof::Act::Petals: Ring(ESound::magic_sparkle,ESound::ding,Loud*.8,At,Turn); Ring(ESound::noord_blaadjes,ESound::leaf_burst,Loud*.6,At,1.1); break;
        case hof::Act::Steam: Ring(ESound::wagen_stoomfluitje,ESound::spoor_stoom_sis,Loud*.7,At,1.35*Turn); break;
        case hof::Act::Bell: Ring(ESound::ship_bell,ESound::ding,Loud,At,Turn); H.Bells=R.strong>.9?(R.strong>1.2?5:3):1; H.BellAt=At; H.NextBell=T+.42; break;
        case hof::Act::Bubbles: Ring(ESound::bubbles,ESound::pop,Loud,At,Turn); if(R.strong>.9) Ring(ESound::haven_octopus,ESound::bubbles,.5,At,Turn); break;
        case hof::Act::Shower: Ring(ESound::dier_olifant_spuit,ESound::splash_small,Loud,At,Turn); if(R.strong>1.2) Ring(ESound::dier_olifant,ESound::elephant,.5,At,1.1); break;
        case hof::Act::Frogs: Ring(ESound::kikker_groot,ESound::splash_small,Loud,At,1.2*Turn); break;
        case hof::Act::Rainbow: Ring(ESound::lijn_regenboog,ESound::magic_sparkle,Loud,At,Turn); break;
        case hof::Act::Whistle: Ring(ESound::spoor_stoomfluit,ESound::train_horn,Loud*.8,At,1.2*Turn); break;
        case hof::Act::Fanfare: if(R.strong>.9) Ring(ESound::fanfare_hero,ESound::chime_star,Loud*.7,At,Turn); else Ring(ESound::chime_star,ESound::ding,Loud*.7,At,1.1); break;
        case hof::Act::Rain: Ring(ESound::magic_sparkle,ESound::ding,Loud*.6,At,1.2*Turn); Ring(ESound::splash_small,ESound::pop,Loud*.6,At,1.2); break;
        default: break;
        }
        if(FVector::DistSquared(At,Eye)>120.*120.) continue;
        if(R.why==hof::Why::Both) { Ring(ESound::kids_yay,ESound::chime_star,.4,At,1.05); const hof::Slide& S=hof::Slides()[size_t(R.garden)]; Toon(EToon::Hartjes,FVector(S.ex,S.ey,S.ez+1.4),1.); Toon(EToon::Confetti,FVector(S.ex,S.ey,S.ez+1.6),1.); }
        if(R.strong<.9) continue;
        if(M->act==hof::Act::Bell) Toon(EToon::Confetti,At,1.5);
        if(M->act==hof::Act::Fanfare) for(int K=0;K<4;K++) Toon(EToon::Confetti,At+FVector(FMath::Cos(K*1.5708+.6)*5.2,FMath::Sin(K*1.5708+.6)*5.2,-1.6),R.strong>1.2?1.2:.8);
        if(M->act==hof::Act::Rainbow) Toon(EToon::Glitter,At+FVector(0.,0.,1.9),1.2);
        if(M->act==hof::Act::Petals) Toon(EToon::Glitter,At,1.);
    }
    if(H.Bells>0 && T>=H.NextBell) { if(--H.Bells>0) Ring(ESound::ship_bell,ESound::ding,.5,H.BellAt,H.Bells%2?1.:1.12); H.NextBell=T+(H.Bells%2?.65:.34); }
    if(H.NextBell>T+5.) H.Bells=0;

    // ---- What is seen as long as it lasts.
    int Nth=0;
    for(const hof::Mouth& M:Mouths) {
        Nth++; const double Blow=H.Wonder.Blows(M.garden); if(Blow<=0.) continue; const FVector At(M.x,M.y,M.z),To(M.dx,M.dy,M.dz); const double Far=FVector::DistSquared(At,Eye); if(Far>160.*160.) continue;
        const double Few=(Far>70.*70.?.45:1.)*Effects.Thrift,Beat=H.Beat; const auto Many=[&](double Rate) { const double N=Rate*Few*Dt; return int(N)+(Dice.FRand()<FMath::Frac(N)?1:0); }; const auto Now=[&](double Each) { return FMath::FloorToInt((Beat+Dt)/Each+Nth*.37)>FMath::FloorToInt(Beat/Each+Nth*.37); };
        const auto Fountain=[&](double Speed,double Wide,double Rate) {
            for(int N=Many(Rate);N>0;N--) { const double A=Any(0.,6.283),R=Any(0.,Wide); auto& E=Effects.Emit(At+FVector(Any(-.1,.1),Any(-.1,.1),0.),To*Speed*Any(.82,1.05)+FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,0.),FLinearColor(.86f,.96f,1.f,.85f),N%3?EIslandMask::Drop:EIslandMask::Spray,Speed*.21,N%3?Any(.05,.10):Any(.16,.30),N%3?0.:.35,9.6); E.Drag=.04; } };
        switch(M.act) {
        case hof::Act::Spout: Fountain(8.8*FMath::Min(1.25,.45+.55*Blow),1.5,190.); if(Blow>.9 && Now(.5)) { const double A=Any(0.,6.283),R=Any(1.8,3.2); Toon(EToon::Plons,FVector(M.x+FMath::Cos(A)*R,M.y+FMath::Sin(A)*R,M.z-4.3),.4); } break;
        case hof::Act::Shower: Fountain(7.*FMath::Min(1.25,.5+.5*Blow),.8,170.); break;
        case hof::Act::Rain:
            for(int N=Many(150.*Blow);N>0;N--) { const double A=Any(0.,6.283),R=4.6*FMath::Sqrt(Any(0.,1.)); Effects.Emit(At+FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,Any(-.4,.4)),FVector(0.,0.,Any(-1.,.2)),N%7?FLinearColor(.80f,.93f,1.f,.85f):Hue(Any(0.,1.),.95f),N%7?EIslandMask::Drop:EIslandMask::Core,1.15,N%7?Any(.04,.08):Any(.03,.06),0.,9.); }
            if(Blow>.9 && Now(.8)) Toon(EToon::Bladeren,At-FVector(0.,0.,1.),.6); break;
        case hof::Act::Smoke:
            if(Now(.55)) { const FVector Side=FVector::CrossProduct(To,FVector::UpVector).GetSafeNormal(),Over=FVector::CrossProduct(Side,To); const FLinearColor C=(FMath::FloorToInt(Beat/.55)%2)?FLinearColor(1.f,.70f,.86f,.75f):FLinearColor(.80f,.74f,1.f,.75f);      // a ring that grows as it flies away
                for(int N=0;N<22;N++) { const double A=N*TWO_PI/22.; const FVector Out=Side*FMath::Cos(A)+Over*FMath::Sin(A); auto& E=Effects.Emit(At+Out*.28,To*(2.1+1.1*Blow)+Out*.62,C,EIslandMask::Smoke,1.9,.16,.16,-.12); E.Drag=.35; } }
            for(int N=Many(Blow>.9?26.:6.);N>0;N--) { auto& E=Effects.Emit(At,To*Any(2.,5.)+FVector(Any(-.7,.7),Any(-.7,.7),Any(0.,1.2)),N%2?FLinearColor(1.f,.62f,.16f,1.f):FLinearColor(1.f,.86f,.40f,1.f),EIslandMask::Core,Any(.7,1.5),Any(.02,.045),0.,-.4); E.Drag=.8; E.Wind=.5; }
            break;
        case hof::Act::Petals:
            for(int N=Many(34.*Blow+8.);N>0;N--) { static const FLinearColor Pink[4]={{1.f,.42f,.62f,1.f},{1.f,.92f,.96f,1.f},{1.f,.78f,.30f,1.f},{.98f,.60f,.80f,1.f}}; const double A=Any(0.,6.283); auto& E=Effects.Emit(At,FVector(FMath::Cos(A)*Any(1.4,4.6),FMath::Sin(A)*Any(1.4,4.6),Any(2.6,5.2)),Pink[Dice.RandRange(0,3)],EIslandMask::Leaf,Any(2.8,4.6),Any(.06,.10),0.,1.5,Any(-4.,4.)); E.Drag=1.; E.Wind=.6; }
            break;
        case hof::Act::Steam: case hof::Act::Whistle: {
            const bool bTrain=M.act==hof::Act::Whistle; Blijf(EBlijf::Stoom,At,.7+.5*Blow);
            if(Now(bTrain?.34:.5)) for(int N=0;N<5;N++) { auto& E=Effects.Emit(At+FVector(Any(-.15,.15),Any(-.15,.15),Any(0.,.2)),FVector(Any(-.5,.5),Any(-.5,.5),(bTrain?3.2:2.1)*(.7+.4*Blow)),FLinearColor(1.f,1.f,1.f,.80f),N%2?EIslandMask::Smoke:EIslandMask::Smoke2,Any(1.6,2.4),bTrain?.42:.30,.55,-.25,Any(-1.,1.)); E.Drag=.7; E.Wind=.6; }
            break; }
        case hof::Act::Bell: if(Now(.18)) { auto& E=Effects.Emit(At+FVector(Any(-.5,.5),Any(-.5,.5),0.),FVector(Any(-1.6,1.6),Any(-1.6,1.6),Any(1.2,2.8)),Hue(Any(0.,1.)),EIslandMask::Paper,Any(2.6,4.2),Any(.06,.10),0.,1.6,Any(-6.,6.)); E.Drag=1.; E.Wind=.6; } break;
        case hof::Act::Bubbles: if(Now(Blow>.9?.30:.6)) Toon(EToon::Bubbels,At+FVector(Any(-1.2,1.2),Any(-1.2,1.2),Any(-.4,.4)),.6+.5*Blow); break;
        case hof::Act::Frogs:                                          // out of every puddle frogs' leaps of water, one after the other
            if(Now(.42)) { Toon(EToon::Plons,At+FVector(Any(-.5,.5),Any(-.4,.4),0.),.35+.25*Blow); const double A=Any(0.,6.283); for(int N=0;N<9;N++) Effects.Emit(At,FVector(FMath::Cos(A)*Any(1.4,1.9),FMath::Sin(A)*Any(1.4,1.9),Any(4.2,4.9))*(.75+.25*Blow),N%4?FLinearColor(.80f,.94f,1.f,.9f):FLinearColor(.45f,.95f,.40f,1.f),N%4?EIslandMask::Drop:EIslandMask::Core,1.,Any(.05,.10),0.,9.6);
                if(Blow>.9 && Dice.FRand()<.45) Ring(ESound::kikker_groot,ESound::pop,.28,At,Any(1.2,1.7),14.); }
            break;
        case hof::Act::Rainbow: {                                      // seven colours run round its shell and fly off it
            const FVector Side(M.dy,-M.dx,0.); for(int N=Many(70.*Blow+10.);N>0;N--) { const int C=Dice.RandRange(0,6); const double A=Beat*5.2+C*.9,R=1.75+.16*C; const FVector Out=Side*FMath::Cos(A)+FVector::UpVector*FMath::Sin(A); if(Out.Z<-.75) continue;
                auto& E=Effects.Emit(At+Out*R+To*(Dice.FRand()<.5?1.25:-1.25),(FVector::UpVector*FMath::Cos(A)-Side*FMath::Sin(A))*Any(1.2,2.4)+Out*Any(.2,1.1),Hue(C/7.),EIslandMask::Core,Any(.7,1.4),Any(.05,.09),0.,-.2); E.Drag=.9; }
            break; }
        case hof::Act::Fanfare: if(Now(.22)) { const double A=Any(0.,6.283); auto& E=Effects.Emit(At+FVector(FMath::Cos(A)*2.,FMath::Sin(A)*2.,-.6),FVector(FMath::Cos(A)*1.2,FMath::Sin(A)*1.2,Any(2.,3.6)),Hue(Any(0.,1.)),EIslandMask::Paper,Any(2.6,4.4),Any(.06,.11),0.,1.6,Any(-6.,6.)); E.Drag=1.; E.Wind=.5; } break;
        default: break;
        }
    }
    H.Beat+=Dt; if(H.Beat>3600.) H.Beat=0.;
}
