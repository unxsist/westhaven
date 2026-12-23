// What the button of the horn shows, from the second ten rides on. Included in the chain of AIslandPilot::WagenTricks (IslandWagensShow.cpp),
// which has all the names: Is, New, U (0 to 1 through the trick), Since (seconds), Spot (a point of the ride), Way (a direction of it), Often, Roll.
    else if(Is("Scooter")) {
        // Bubbles out of the picnic box, as many as fit in the street.
        if(New) Say(ESound::bubbles,.42,0.,1.25);
        for(int k=Often(46.*(1.-U*.6));k>0;k--) Bubble(Spot(-.80,Roll(-.12,.12),1.05),Going*.45+FVector(Roll(-1.,1.),Roll(-1.,1.),Roll(.8,2.2)),Roll(.05,.17));
    } else if(Is("Bakfiets")) {
        // Tring, tring, tring, and the flowers on its box let go of their petals.
        if(New) for(int k=0;k<3;k++) After(.34*k,ESound::wagen_fiets_bel,ESound::ding,.42,1.+.06*k);
        for(int k=Often(U<.5?40.:0.);k>0;k--) Petal(Spot(Roll(.2,1.),Roll(-.35,.35),.72),Going*.55+FVector(Roll(-1.4,1.4),Roll(-1.4,1.4),Roll(1.2,3.4)));
    } else if(Is("Tandem")) {
        if(New) { After(0.,ESound::wagen_fiets_bel,ESound::ding,.40,1.1); Say(ESound::whoosh,.22,0.,1.3); }
        for(int k=Often(54.*(1.-U));k>0;k--) Petal(Spot(1.12,Roll(-.12,.12),1.06),Going*.55+FVector(Roll(-1.,1.),Roll(-1.,1.),Roll(.8,2.6)));
    } else if(Is("Rolschaatsen")) {
        if(New) Say(ESound::magic_sparkle,.34,0.,1.2);
        for(int k=Often(120.*(1.-U));k>0;k--) { const double A=Since*22.+Roll(-.4,.4); Glitter(FVector(P.x+FMath::Cos(A)*.55,P.y+FMath::Sin(A)*.55,P.z+.1+1.5*U),Going*.4+FVector(-FMath::Sin(A)*2.2,FMath::Cos(A)*2.2,Roll(.2,1.2)),Party[k%6]); }
    } else if(Is("Ballonquad")) {
        if(New) { Say(ESound::boing,.5,0.,.8); Dust(26,1.4,3.4); }
    } else if(Is("Dragster")) {
        // Two parachutes; and the tyres smoke where they hold it.
        if(New) { Say(ESound::parachute_open,.6,0.,1.); Say(ESound::tyre_skid,.22,0.,.8); }
        if(Pace>8. && !bFlies) for(int k=Often(80.);k>0;k--) Fx.Emit(Spot(-2.5,k%2?.72:-.72,.06),Going*.25+FVector(Roll(-.8,.8),Roll(-.8,.8),Roll(.4,1.6)),FLinearColor(.88f,.89f,.92f,.42f),Mask::Smoke,Roll(.8,1.5),Roll(.22,.4),1.4,.0,Roll(-1.,1.));
    } else if(Is("Zilverpijl")) {
        if(New) { Say(ESound::boost_whoosh,.4,0.,.7); Say(ESound::pop,.35,0.,.5); }
        for(int k=Often(110.*(1.-U));k>0;k--) Flame(Spot(-1.95,.62,.50),Going*.75-Ahead*Roll(2.,7.)+Side*Roll(-.4,.4)+FVector(0.,0.,Roll(-.2,.8)),Roll(.07,.15));
    } else if(Is("Tuktuk")) {
        if(New) { Say(ESound::horn_small,.30,0.,1.35); After(.22,ESound::horn_small,ESound::horn_small,.30,1.6); Say(ESound::tyre_skid,.14,0.,1.3); }
        if(!bFlies) for(int k=Often(26.*FMath::Min(1.,Pace/9.));k>0;k--) Fx.Emit(Spot(-.95,.56,.05),Going*.3+FVector(Roll(-.5,.5),Roll(-.5,.5),Roll(.3,1.)),FLinearColor(.80f,.76f,.66f,.36f),Mask::Smoke,Roll(.5,1.),Roll(.12,.26),1.,.1,Roll(-1.,1.));
    } else if(Is("Kampeerbus")) {
        if(New) { Say(ESound::door_slide,.42,0.,Show.keeps?.8:1.1); if(Show.keeps) for(int k=0;k<4;k++) After(.5+.14*k,ESound::ding,ESound::ding,.16,1.+.12*k); }
    } else if(Is("Treintje")) {
        // Tuut, tuuut! The steam comes out of the whistle, straight up.
        if(New) After(0.,ESound::wagen_stoomfluitje,ESound::train_horn,.55,1.);
        for(int k=Often(U<.75?130.:0.);k>0;k--) Fx.Emit(Spot(.02,.13,1.62),Going*.45+FVector(Roll(-.35,.35),Roll(-.35,.35),Roll(3.2,5.4)),White,Mask::Smoke,Roll(.7,1.5),Roll(.10,.18),1.5,-.4,Roll(-1.,1.));
    } else if(Is("Roadtrain")) {
        if(New) After(0.,ESound::wagen_roadtrain_hoorn,ESound::horn_truck,.60,1.);
        for(int k=Often(U<.6?70.:0.);k>0;k--) Fx.Emit(Spot(-1.14,k%2?.98:-.98,3.52),Going*.5+FVector(Roll(-.3,.3),Roll(-.3,.3),Roll(2.,4.4)),FLinearColor(.34f,.34f,.36f,.55f),Mask::Smoke,Roll(1.2,2.2),Roll(.16,.26),1.1,-.2,Roll(-1.,1.));
    } else if(Is("Mijntruck")) {
        // Stones and crystals tumble out behind while its bed goes up.
        if(New) { Say(ESound::lift_hum,.40,0.,.7); if(Show.keeps) After(1.1,ESound::crunch_roll,ESound::crunch_roll,.55,.7); }
        if(Show.keeps && Since>.9 && Since<3.6) for(int k=Often(70.);k>0;k--) {
            const FVector From=Spot(-4.6,Roll(-1.7,1.7),Roll(1.9,2.5)),Go=Going*.4-Ahead*Roll(.6,2.6)+FVector(0.,0.,Roll(-.5,1.));
            if(k%5==0) Glitter(From,Go,k%2?FLinearColor(.35f,1.f,.85f,1.f):FLinearColor(1.f,.45f,.85f,1.f));
            else if(k%2) Fx.Emit(From,Go,FLinearColor(.36f,.25f,.16f,1.f),Mask::Leaf,Roll(1.,1.7),Roll(.12,.26),.0,9.,Roll(-6.,6.));
            else Fx.Emit(From-FVector(0.,0.,1.6),Go*.5+FVector(0.,0.,Roll(.2,1.2)),FLinearColor(.66f,.56f,.42f,.40f),Mask::Smoke,Roll(1.2,2.2),Roll(.4,.8),1.3,.0,Roll(-1.,1.));
        }
    } else if(Is("Maaidorser")) {
        if(New) Say(ESound::straw_burst,.55,0.,.9);
        for(int k=Often(150.*(1.-.5*U));k>0;k--) Fx.Emit(Spot(-3.45,Roll(-.8,.8),1.3),Going*.4-Ahead*Roll(2.5,7.)+Side*Roll(-2.,2.)+FVector(0.,0.,Roll(1.5,5.)),FLinearColor(1.f,float(Roll(.74,.86)),.26f,1.f),Mask::Leaf,Roll(1.4,2.6),Roll(.05,.12),.0,3.6,Roll(-8.,8.));
    } else if(Is("Popcornwagen")) {
        // The lid comes off and it does not stop.
        if(New) After(0.,ESound::wagen_popcorn,ESound::pop,.55,1.);
        for(int k=Often(190.*FMath::Sin(PI*FMath::Clamp(U,.05,.98)));k>0;k--) {
            const double A=Roll(0.,2.*PI),Far=Roll(.2,2.6);
            Fx.Emit(Spot(-1.02+.4*FMath::Cos(A),.4*FMath::Sin(A),2.55),Going*.8+FVector(FMath::Cos(A)*Far,FMath::Sin(A)*Far,Roll(4.,8.)),k%3?FLinearColor(1.f,.97f,.86f,1.f):FLinearColor(1.f,.86f,.45f,1.f),Mask::Foam,Roll(1.4,2.1),Roll(.05,.10),.0,9.,Roll(-7.,7.));
        }
    } else if(Is("Hotdogwagen")) {
        // Ketchup on the right, mustard on the left, in long bows.
        if(New) { Say(ESound::mud_splash,.42,0.,1.4); After(.55,ESound::mud_splash,ESound::mud_splash,.36,1.7); }
        for(int k=Often(150.);k>0;k--) { const double S1=k%2?1.:-1.,Pump=.6+.4*FMath::Abs(FMath::Sin(T*5.)); Fx.Emit(Spot(-1.55,S1*1.05,2.12),Going*.8+Side*S1*Roll(2.2,3.4)*Pump-Ahead*Roll(-.3,.6)+FVector(0.,0.,Roll(4.2,5.4)*Pump),S1>0.?FLinearColor(1.f,.74f,.05f,1.f):FLinearColor(.86f,.05f,.03f,1.f),Mask::Drop,Roll(1.1,1.5),Roll(.07,.13),.05,9.,0.); }
    } else if(Is("Bank")) {
        if(New) { Say(ESound::door_slide,.22,0.,1.5); After(.35,ESound::boing,ESound::boing,.16,.7); }
    } else if(Is("Winkelwagen")) {
        // Two bottles of cola with a peppermint in them.
        if(New) { Say(ESound::boost_whoosh,.5,0.,1.2); Say(ESound::bubbles,.42,0.,1.6); }
        for(int k=Often(230.*(1.-.7*U));k>0;k--) Fx.Emit(Spot(-.72,k%2?.17:-.17,.58),Going*.7-Ahead*Roll(5.,10.)+Side*Roll(-.8,.8)+FVector(0.,0.,Roll(-.4,1.4)),k%3?FLinearColor(1.f,.93f,.80f,.90f):FLinearColor(.42f,.20f,.08f,.85f),k%3?Mask::Foam:Mask::Drop,Roll(.6,1.2),Roll(.06,.13),.5,5.,Roll(-1.,1.));
    } else if(Is("Schoen")) {
        if(New) Say(ESound::whoosh,.32,0.,.7);
    } else if(Is("Skippybal")) {
        if(New) { After(0.,ESound::wagen_skippy,ESound::boing,.60,.72); Dust(22,.7,3.); }
    } else if(Is("Monowiel")) {
        if(New) Say(ESound::whoosh,.42,0.,.7);
        for(int k=Often(120.*(1.-U));k>0;k--) { const double A=Roll(0.,2.*PI); Glitter(Spot(1.*FMath::Cos(A),0.,1.+1.*FMath::Sin(A)),Going*.7+Ahead*-FMath::Sin(A)*3.+FVector(0.,0.,FMath::Cos(A)*3.),k%2?FLinearColor(.2f,.95f,1.f,1.f):FLinearColor(1.f,.35f,.9f,1.f)); }
    }
    // ---- The fourth ten.
    else if(Is("Hamsterbal")) {
        if(New) { Say(ESound::boing,.55,0.,.9); Dust(24,1.,3.); for(int k=0;k<30;k++) Glitter(FVector(P.x,P.y,P.z+1.05)+FVector(Roll(-1.,1.),Roll(-1.,1.),Roll(-1.,1.)),Going*.6+FVector(Roll(-2.,2.),Roll(-2.,2.),Roll(1.,4.)),Party[k%6]); }
    } else if(Is("Zeilwagen") || Is("Catamaran")) {
        // The wind can be seen for a moment.
        if(New) { Say(ESound::wind_gusts,.5,0.,1.25); After(.1,ESound::whoosh,ESound::whoosh,.34,.6); }
        for(int k=Often(44.*(1.-U));k>0;k--) Fx.Emit(FVector(P.x,P.y,P.z)-Ahead*Roll(2.,5.)+Side*Roll(-3.,3.)+FVector(0.,0.,Roll(.4,5.)),Going+Ahead*Roll(5.,10.)+Side*Roll(-.6,.6),FLinearColor(.95f,.98f,1.f,.20f),Mask::Smoke,Roll(.7,1.2),Roll(.18,.4),1.1,.0,0.);
        if(Is("Catamaran") && Pace>4.) for(int k=Often(40.);k>0;k--) Fx.Emit(Spot(2.3,k%2?1.18:-1.18,-.05),Going*.8+Side*(k%2?1.:-1.)*Roll(.6,2.4)+FVector(0.,0.,Roll(1.2,3.4)),White,k%3?Mask::Foam:Mask::Drop,Roll(.5,.9),Roll(.06,.18),.3,9.,Roll(-1.,1.));
    } else if(Is("Bobslee")) {
        if(New) { for(int k=0;k<4;k++) After(.13*k,ESound::snow_step,ESound::snow_step,.42,1.2+.1*k); After(.5,ESound::whoosh,ESound::whoosh,.4,.9); }
        for(int k=Often(80.*(1.-U));k>0;k--) Fx.Emit(Spot(-1.2,k%2?.31:-.31,.04),Going*.5+Side*Roll(-1.4,1.4)+FVector(0.,0.,Roll(.6,2.8)),FLinearColor(.86f,.95f,1.f,.85f),k%2?Mask::Spray:Mask::Paper,Roll(.4,.9),Roll(.04,.12),.4,7.,Roll(-5.,5.));
    } else if(Is("Hondenslee")) {
        if(New) { After(0.,ESound::wagen_husky,ESound::dog_bark,.62,1.); After(.9,ESound::sleigh_bells,ESound::sleigh_bells,.3,1.1); }
    } else if(Is("Pistenbully")) {
        // The cannon behind the cab: a cloud of real snow, high over whoever comes after him.
        if(New) { Say(ESound::whoosh,.42,0.,.55); Say(ESound::snow_wind,.5,0.,1.3); }
        const FVector Out=Way(-.80,0.,.60);
        for(int k=Often(210.*FMath::Min(1.,(1.-U)*4.));k>0;k--) {
            const FVector Loose(Roll(-1.5,1.5),Roll(-1.5,1.5),Roll(-1.2,1.2));
            if(k%3) Fx.Emit(Spot(-1.76,0.,2.06),Going*.7+Out*Roll(9.,14.)+Loose,FLinearColor(.95f,.98f,1.f,.62f),Mask::Smoke,Roll(1.4,2.6),Roll(.22,.40),1.7,2.6,Roll(-1.,1.));
            else Fx.Emit(Spot(-1.76,0.,2.06),Going*.7+Out*Roll(8.,15.)+Loose*1.4,FLinearColor(1.f,1.f,1.f,1.f),Mask::Paper,Roll(2.2,3.8),Roll(.03,.06),.0,3.,Roll(-5.,5.));
        }
    } else if(Is("Rupsauto")) {
        // The two horns on its roof play a little tune.
        if(New) { const double Tune[]={1.,1.26,1.5,1.26,1.5}; for(int k=0;k<5;k++) After(.28*k,ESound::horn_boat,ESound::horn_boat,.34,1.35*Tune[k]); }
        for(int k=Often(26.*(1.-U));k>0;k--) Glitter(Spot(1.25,k%2?-.30:.06,2.32),Going*.8+Ahead*Roll(1.5,3.5)+Side*Roll(-1.4,1.4)+FVector(0.,0.,Roll(.6,2.6)),Party[k%6]);
    } else if(Is("Zwaan")) {
        if(New) { Say(ESound::magic_sparkle,.4,0.,.9); Say(ESound::chime_star,.26,0.,1.3); }
        for(int k=Often(13.*(1.-.5*U));k>0;k--) Heart(Spot(1.3+Roll(-.4,.4),Roll(-.6,.6),2.5),Going*.6+FVector(Roll(-.7,.7),Roll(-.7,.7),Roll(.9,1.9)),Roll(.10,.20),k%2?FLinearColor(1.f,.22f,.42f,1.f):FLinearColor(1.f,.48f,.70f,1.f));
    } else if(Is("Kajak")) {
        if(New) { Say(ESound::splash_small,.55,0.,1.1); After(.55,ESound::surface_up,ESound::splash_small,.45,1.2); }
        for(int k=Often(130.*(1.-.6*U));k>0;k--) Fx.Emit(FVector(P.x,P.y,P.z)+Ahead*Roll(-1.6,1.6)+Side*Roll(-.6,.6),Going*.7+Side*Roll(-2.2,2.2)+FVector(0.,0.,Roll(1.,3.6)),White,k%3?Mask::Foam:Mask::Drop,Roll(.5,1.),Roll(.05,.15),.3,9.,Roll(-1.,1.));
    } else if(Is("Vleugelboot")) {
        if(New) { Say(ESound::boost_whoosh,.45,0.,.8); Say(ESound::splash_big,.32,0.,1.2); }
        for(int k=Often(150.*(1.-U));k>0;k--) Fx.Emit(FVector(P.x,P.y,FMath::Max(.0,P.z-1.2))+Ahead*(k%2?1.6:-3.2)+Side*Roll(-1.4,1.4),Going*.5+Side*Roll(-2.,2.)+FVector(0.,0.,Roll(1.,4.2)),White,k%4?Mask::Foam:Mask::Drop,Roll(.6,1.2),Roll(.10,.28),.5,8.,Roll(-1.,1.));
    }
    // ---- The fifth.
    else if(Is("Moerasboot")) {
        // Its great propeller blows everything behind it away: water, reed, leaves.
        if(New) { Say(ESound::whoosh,.5,0.,.6); Say(ESound::leaf_burst,.4,0.,.9); }
        for(int k=Often(190.*(1.-.5*U));k>0;k--) {
            const FVector From=Spot(-2.4,Roll(-.8,.8),Roll(.2,1.9)),Go=Going*.4-Ahead*Roll(8.,15.)+Side*Roll(-2.6,2.6)+FVector(0.,0.,Roll(-.6,2.4));
            if(k%4==0) Fx.Emit(From,Go,FLinearColor(float(Roll(.25,.6)),float(Roll(.55,.8)),.16f,1.f),Mask::Leaf,Roll(1.1,2.),Roll(.05,.10),.0,2.4,Roll(-9.,9.));
            else Fx.Emit(From,Go,bSwims?FLinearColor(.90f,.97f,1.f,.6f):FLinearColor(.76f,.70f,.56f,.30f),bSwims?(k%3?Mask::Foam:Mask::Spray):Mask::Smoke,Roll(.6,1.2),Roll(.12,.34),1.3,bSwims?5.:.3,Roll(-1.,1.));
        }
    } else if(Is("Sleepboot")) {
        // Two cannons draw a bow of water on both sides.
        if(New) Say(ESound::water_hose,.55,0.,.9);
        const double Full=FMath::Min(1.,FMath::Min(U*8.,(1.-U)*5.)),Wave=.25*FMath::Sin(T*1.1);
        for(int k=Often(250.*Full);k>0;k--) { const double S1=k%2?1.:-1.; Fx.Emit(Spot(1.35,S1*.95,4.15),Going+Way(.62,S1*(.52+Wave*S1),.72).GetSafeNormal()*(13.*Full+Roll(-.7,.7))+FVector(Roll(-.3,.3),Roll(-.3,.3),Roll(-.3,.3)),FLinearColor(.88f,.96f,1.f,.85f),k%5?Mask::Foam:Mask::Drop,Roll(1.7,2.3),Roll(.10,.20),.45,9.,Roll(-1.,1.)); }
    } else if(Is("Vikingschip")) {
        if(New) for(int k=0;k<6;k++) After(.95*k,ESound::wagen_viking_trommel,ESound::drum_fill,k%2?.42:.55,1.);
        const double Beat=FMath::Fmod(Since,.95);
        if(Beat<.30) for(int k=Often(200.);k>0;k--) Fx.Emit(Spot(Roll(-3.8,3.8),(k%2?1.:-1.)*Roll(2.7,3.4),-.1),Going*.4-Ahead*Roll(.5,2.)+FVector(0.,0.,Roll(.8,2.6)),White,k%3?Mask::Foam:Mask::Drop,Roll(.4,.8),Roll(.06,.18),.4,9.,Roll(-1.,1.));
    } else if(Is("Surfplank")) {
        // A wave of his own that rolls along behind him, and he is always just in front of it.
        if(New) { After(0.,ESound::wagen_surf_golf,ESound::splash_big,.6,1.); Say(ESound::splash_big,.4,0.,.8); }
        const double Tall=2.6*FMath::Sin(PI*FMath::Clamp(U,0.,1.));
        for(int k=Often(230.);k>0;k--) { const double A=Roll(.0,1.),Wide=Roll(-4.2,4.2),H=Tall*(1.-.045*Wide*Wide); Fx.Emit(FVector(P.x,P.y,P.z)-Ahead*(1.6+1.5*FMath::Cos(A*2.6))+Side*Wide+FVector(0.,0.,H*FMath::Sin(A*1.6)),Going+Ahead*A*A*2.6+FVector(0.,0.,(1.-A)*2.),A>.75?FLinearColor(1.f,1.f,1.f,.9f):FLinearColor(.30f,.80f,.86f,.55f),A>.6?Mask::Foam:Mask::Spray,Roll(.35,.7),Roll(.22,.46),.7,3.,Roll(-1.,1.)); }
    } else if(Is("Zweefvliegtuig")) {
        if(New) Say(ESound::wind_gusts,.4,0.,.8);
        for(int k=Often(60.);k>0;k--) { const double A=T*2.4+k*2.1,Rr=Roll(3.,7.); Fx.Emit(FVector(P.x,P.y,P.z-Roll(1.,5.))+(Ahead*FMath::Cos(A)+Side*FMath::Sin(A))*Rr,Going*.92+FVector(0.,0.,Roll(5.,9.)),k%3?FLinearColor(1.f,.86f,.55f,.16f):FLinearColor(1.f,.95f,.7f,.8f),k%3?Mask::Smoke:Mask::Paper,Roll(1.,1.8),k%3?Roll(.4,.8):Roll(.03,.05),.6,-1.,Roll(-2.,2.)); }
    } else if(Is("Deltavlieger")) {
        if(New) Say(ESound::kids_yay,.28,0.,1.1);
        for(int k=Often(90.*(1.-.6*U));k>0;k--) Glitter(Spot(-1.2,Roll(-3.8,3.8),1.8),Going*.12+FVector(Roll(-.6,.6),Roll(-.6,.6),Roll(-.8,.6)),Party[k%6],3.4);
    } else if(Is("Gyrocopter")) {
        if(New) { Say(ESound::whoosh,.45,0.,1.1); Dust(24,1.,4.); }
    } else if(Is("Stuntjet")) {
        // Red, white and blue, side by side, for as long as he likes to look at it.
        if(New) Say(ESound::whoosh,.4,0.,.6);
        const FLinearColor Flag3[]={{.95f,.06f,.05f,.85f},{1.f,1.f,1.f,.85f},{.05f,.16f,.85f,.85f}};
        for(int k=Often(135.);k>0;k--) { const int I=k%3; Fx.Emit(Spot(-4.9,(I-1)*1.1,.9)-Ahead*Roll(0.,P.speed*Dt),Going*.04+FVector(Roll(-.3,.3),Roll(-.3,.3),Roll(-.2,.2)),Flag3[I],Mask::Smoke,Roll(4.6,6.),Roll(.40,.55),.7,.0,Roll(-.5,.5)); }
    } else if(Is("Luchtschip")) {
        // Lights chase each other round the whole ship, and out of its belly fall six rubber ducks as big as a dog (Deed::lays).
        if(New) { Say(ESound::magic_sparkle,.42,0.,.7); Say(ESound::fair_bell,.24,0.,1.); for(int k=0;k<6;k++) After(.7+.5*k,ESound::duck_quack,ESound::duck_quack,.34,.78+.09*(k%4)); }
        const double Full=FMath::Min(1.,FMath::Min(U*10.,(1.-U)*8.));
        const FVector Right=Camera->GetRightVector(),Up=Camera->GetUpVector();
        for(int k=0;k<54;k++) {
            const double X=-9.+2.*(k%9)*1.12,A=2.*PI*(k/9)/6.+T*.7,Rr=3.08*FMath::Sqrt(FMath::Max(.05,1.-FMath::Square((X+.2)/11.2)));
            const FVector At=Spot(X,Rr*FMath::Cos(A),6.55+Rr*FMath::Sin(A));
            const double On=.25+.75*FMath::Square(FMath::Sin(T*4.+k*.7)),Big=.36*Full*On;
            const FLinearColor C=Ribbons[(k+int(T*3.))%7].CopyWithNewOpacity(float(.9*Full));
            Fx.Light.Quad(At-Right*Big-Up*Big,At-Right*Big+Up*Big,At+Right*Big+Up*Big,At+Right*Big-Up*Big,C,C,Mask::Halo);
        }
        for(int k=Often(26.*Full);k>0;k--) Glitter(Spot(Roll(-8.,8.),Roll(-2.6,2.6),2.6),Going*.6+FVector(Roll(-.8,.8),Roll(-.8,.8),Roll(-1.,.2)),Party[k%6],3.);
    } else if(Is("Jetpack")) {
        if(New) Say(ESound::boost_whoosh,.5,0.,1.2);
        for(int k=Often(150.);k>0;k--) { const double S1=k%2?.165:-.165; if(k%3) Flame(Spot(-.27,S1,.20),Going*.6+Way(0.,0.,-1.)*Roll(5.,9.)+FVector(Roll(-.5,.5),Roll(-.5,.5),0.),Roll(.06,.12)); else Fx.Emit(Spot(-.22,S1,.2),Going*.3+Way(0.,0.,-1.)*Roll(3.,6.)+FVector(Roll(-1.,1.),Roll(-1.,1.),0.),White,Mask::Smoke,Roll(.8,1.6),Roll(.14,.26),1.3,-.1,Roll(-1.,1.)); }
    } else if(Is("Drone")) {
        if(New) Say(ESound::whoosh,.36,0.,1.5);
        for(int k=Often(90.*(1.-U));k>0;k--) Glitter(Spot(k%2?1.:-1.,k%4<2?1.:-1.,.7),Going*.6+FVector(Roll(-1.,1.),Roll(-1.,1.),Roll(-1.,1.)),k%2?FLinearColor(.2f,1.f,.5f,1.f):FLinearColor(1.f,.25f,.2f,1.f));
    } else if(Is("Schotel")) {
        // The ray: a cone of light to the ground, with everything that glitters going up in it.
        if(New) { After(0.,ESound::wagen_ufo_straal,ESound::magic_sparkle,.55,1.); }
        const double Full=FMath::Min(1.,FMath::Min(U*7.,(1.-U)*5.)),Floor=FMath::Max(double(Terrain(P.x,P.y)),0.),Deep=FMath::Clamp(P.z-Floor,1.5,26.);
        const FVector Top=Spot(0.,0.,.35),Low(Top.X,Top.Y,P.z-Deep+.05);
        for(int k=0;k<20;k++) {
            const double A=2.*PI*k/20.+T*.8,B=A+2.*PI/20.,Hi=.75,Wide=1.1+Deep*.30;
            const auto Ring=[&](const FVector& C,double Rr,double E) { return C+FVector(FMath::Cos(E)*Rr,FMath::Sin(E)*Rr,0.); };
            const float On=float(Full*(k%2?.16:.28));
            Fx.Light.Quad(Ring(Low,Wide,A),Ring(Top,Hi,A),Ring(Top,Hi,B),Ring(Low,Wide,B),FLinearColor(.35f,1.f,.75f,On*.25f),FLinearColor(.55f,1.f,.85f,On),Mask::Core);
        }
        for(int k=Often(80.*Full);k>0;k--) { const double A=Roll(0.,2.*PI),Rr=Roll(.2,1.)*(1.+Deep*.28); Glitter(FVector(Low.X+FMath::Cos(A)*Rr,Low.Y+FMath::Sin(A)*Rr,Low.Z+Roll(0.,.4)),Going+FVector(-FMath::Sin(A)*1.2-FMath::Cos(A)*Rr*.5,FMath::Cos(A)*1.2-FMath::Sin(A)*Rr*.5,Deep*Roll(.5,.9)),k%2?FLinearColor(.5f,1.f,.8f,1.f):FLinearColor(1.f,.95f,.5f,1.f),1.2,0.); }
    } else if(Is("Zijspan")) {
        // Up it goes: the tyres squeal, and whoever sits in the boat throws confetti.
        if(New) { Say(ESound::tyre_skid,.20,0.,1.2); Say(ESound::whoosh,.34,0.,.9); After(.45,ESound::horn_small,ESound::horn_small,.24,1.3); }
        if(U>.12 && U<.85) for(int k=Often(44.);k>0;k--) Glitter(Spot(-.25,.55,1.25),Going*.55+FVector(Roll(-1.4,1.4),Roll(-1.4,1.4),Roll(1.4,3.6)),k%3==0?FLinearColor(1.f,.25f,.2f,1.f):k%3==1?FLinearColor(1.f,.85f,.2f,1.f):FLinearColor(.3f,.8f,1.f,1.f),2.);
        if(!bFlies) for(int k=Often(30.*FMath::Min(1.,Pace/9.));k>0;k--) Fx.Emit(Spot(-.76,-.46,.05),Going*.3+FVector(Roll(-.5,.5),Roll(-.5,.5),Roll(.3,1.)),FLinearColor(.80f,.80f,.82f,.36f),Mask::Smoke,Roll(.5,1.),Roll(.12,.26),1.,-.1,Roll(-1.,1.));
    } else if(Is("Spuitwagen")) {
        // The brass bell, by hand: ting-ting-ting-ting, while the ladder goes up or comes down.
        if(New) { for(int k=0;k<7;k++) After(.21*k,ESound::wagen_brandbel,ESound::ship_bell,.40-.02*k,1.5+.03*(k%2)); Say(ESound::lift_hum,.26,0.,1.3); }
    } else if(Is("Harmonicabus")) {
        // It plays: every time the bellows are pressed in, the next bar, with notes that fly up out of the folds.
        if(New) { if(Sounds.Has(ESound::wagen_harmonica)) Say(ESound::wagen_harmonica,.62,0.,1.); else for(int k=0;k<12;k++) After(.36*k,ESound::ding,ESound::ding,.26,(k%4==0?1.:k%4==1?1.26:k%4==2?1.5:2.)*(k<8?1.:1.12)); }
        for(int k=Often(26.*FMath::Min(1.,6.*(1.-U)));k>0;k--) Glitter(Spot(-4.3,Roll(-1.1,1.1),2.9),Going*.7+FVector(Roll(-.6,.6),Roll(-.6,.6),Roll(1.6,3.2)),k%2?FLinearColor(1.f,.82f,.25f,1.f):FLinearColor(1.f,.45f,.75f,1.f),2.4,-.3);
    }
