        // -IslandShow=14: a father and his child, each in his own game (Tools/samen/twee.ps1 -Flags '-IslandShow=14'). He grows and takes the other in the palm of his hand, walks with him and
        // puts him down; on his own size he carries a mouse through the house; two mice race through it and share the bus on the lawn. KLEIN_TWEE lines tell how it went.
        // Part of AIslandPilot::PlaySession (IslandSession.cpp), so that its keys and acts are at hand.
        if(PC->MyHUD) PC->MyHUD->bShowHUD=true;
        static int Part=1; FParse::Value(FCommandLine::Get(),TEXT("SamenRol="),Part);
        const auto Tel=[&](const TCHAR* Name) { Then(Name,12.,[=,this](double T,bool) { static double Old=0.; const double Is=Samen?FMath::Fmod(Samen->Link.Clock(Samen->Clock)*.001,5.):0.; if(T>.2 && Is<Old) ActTime=1.e6; Old=Is; }); };
        const auto Ander=[this]() -> const klein::Vriend* { if(!Game.klein.in) return nullptr; for(const auto& V:Game.klein.in->samen.al) if(V.is) return &V; return nullptr; };
        const auto Naarhem=[this,Ander] { if(const auto* V=Ander()) { Pose& P=Game.fleet[Foot]; P.yaw=FMath::Atan2(V->at.y-P.y,V->at.x-P.x); ViewYaw=P.yaw; } };
        const auto Zeg=[this](const TCHAR* Wat) { const auto* In=Game.klein.in.get(); UE_LOG(LogTemp,Display,TEXT("KLEIN_TWEE %s: size %.3f at %.1f %.1f %.1f, holds %d, is held by %d, race %d %.1f m place %d, sits on %d"),Wat,Game.klein.size,Game.Player().x-HomeX,Game.Player().y-HomeY,Game.Player().z-HomeZ,In?In->samen.houdt:-9,In?In->samen.bij:-9,In?int(In->rit.race.stand):-9,In?In->rit.race.ver[0]:0.,In?In->rit.race.plek:0,In?int(In->zit.op):-9); };
        const auto Scene=[&](const TCHAR* Name,double Life,std::initializer_list<double> Looks,TFunction<void(double,bool)> Do) { Then(Name,Life,[=](double T,bool F) { Do(T,F); if(At(T,Life-.15)) Zeg(Name); }); for(const double When:Looks) Peek(Name,When,1); };
        const auto Thuis1=[=](double X,double Y,double Z,double Yaw) { Put(HomeX+X,HomeY+Y,HomeZ+Z,Yaw); };
        klein::VaderPakt=true;                                  // shut for whoever plays (IslandKleinIn.h); open in this show only, so that it can be seen before it opens for him
        Sky(Climate::Sunny,10.5);
        Then(TEXT("zoeken"),60.,[=,this](double T,bool F) {
            if(F) Put(-300.+(Part-1)*2.2,-30.-(Part-1)*2.2,Ground,0.);
            if(!Samen) return;
            const auto& Line=Samen->Link;
            if(T>2.5 && !Line.In() && Line.found.here && !Line.Wants() && !Taps.Num() && !TapsOld.Num()) Tap(EKeys::U);
            if(Line.In() && Line.Company()>0) { UE_LOG(LogTemp,Display,TEXT("KLEIN_TWEE together after %.1f s"),T); ActTime=1.e6; }
        });
        // ---- A giant, and a boy before his feet.
        Scene(TEXT("strand"),3.,{2.5},[=](double,bool F) { if(F) { if(Part==1) Thuis1(34.,10.,-2.,1.2); else Thuis1(38.,21.,-2.,-1.8); } });
        Tel(TEXT("tel een"));
        Scene(TEXT("groeit"),7.,{1.2,2.2,3.2,4.4,6.},[=,this](double T,bool F) { if(F && Part==1) Game.klein.Drink(Game,klein::Fles::Groot); if(Part==2 || T>5.2) Naarhem(); });
        Scene(TEXT("pakt"),7.,{.9,1.6,2.3,3.2,4.5,6.5},[=,this](double T,bool) { if(Part==1 && T<.7) Naarhem(); if(Part==1 && At(T,.8)) Tap(EKeys::E); });
        Scene(TEXT("wandelt"),9.,{1.5,3.,4.5,6.,8.},[=,this](double T,bool F) { if(Part==1) { if(F) ViewYaw=.6; Hold(EKeys::W,T<8.6); Look(T>3. && T<5.?.5:0.,0.); } });
        Scene(TEXT("staat"),6.,{2.,3.5,5.5},[](double,bool) {});
        Scene(TEXT("zet neer"),6.,{.8,1.6,2.6,5.},[=,this](double T,bool) { if(Part==1 && At(T,.3)) Tap(EKeys::E); });
        // ---- His father on his own size, and a mouse.
        Scene(TEXT("kamer"),5.,{4.6},[=,this](double T,bool F) { if(F && Game.klein.on) Game.klein.Drop(Game); if(At(T,.3)) { if(Part==1) Thuis1(8.,18.,5.02,.6); else Thuis1(9.1,18.7,5.02,-2.5); } if(Part==2 && At(T,1.)) Game.klein.Drink(Game,klein::Fles::Klein); });
        Tel(TEXT("tel twee"));
        Scene(TEXT("pakt muis"),6.,{.6,1.4,2.2,3.4,5.6},[=,this](double T,bool) { if(Part==1 && T<.6) Naarhem(); if(Part==1 && At(T,.8)) Tap(EKeys::E); });
        Scene(TEXT("door de kamer"),5.,{1.,2.5,4.5},[=,this](double T,bool F) { if(Part==1) { if(F) ViewYaw=-1.9; Hold(EKeys::W,T<1.8); } });
        Scene(TEXT("zet muis neer"),4.,{1.,2.,3.6},[=,this](double T,bool) { if(Part==1 && At(T,.3)) Tap(EKeys::E); });
        // ---- Two mice at the start.
        Scene(TEXT("beide klein"),4.5,{4.2},[=,this](double T,bool F) { if(F) Thuis1(9.3+.3*Part,12.4,5.02,3.14); if(F && Part==1) Game.klein.Drink(Game,klein::Fles::Klein); if(At(T,3.6)) KleinFilm(TEXT("kleinklaar"),double(Part),0.); });
        Tel(TEXT("tel drie"));
        Scene(TEXT("race"),46.,{1.5,2.6,3.6,4.6,6.,7.5,9.,11.,13.,15.,18.,21.,24.,28.,32.,36.,40.,45.},[=](double T,bool) { Hold(EKeys::W,true); Hold(EKeys::LeftShift,FMath::Fmod(T+Part*2.,8.)<2.5); });
        // ---- And the bus on the lawn.
        Scene(TEXT("gazon"),5.,{4.5},[=,this](double T,bool F) { if(F) KleinFilm(TEXT("kleineraf"),0.,0.); if(At(T,.3)) { const auto D=klein::Dorpje(); Put(D.x+.9+.2*Part,D.y-.5,D.z,2.6); } });
        Scene(TEXT("slak samen"),9.,{1.,2.5,4.,6.,8.5},[=,this](double T,bool F) { if(F && Part==1) KleinFilm(TEXT("kleinslak"),.4,.2); if(Part==2 && At(T,1.)) KleinFilm(TEXT("kleinslak"),.4,.2); if(Part==1) Hold(EKeys::W,T>2.); });
        Then(TEXT("klaar"),1.,[=](double,bool F) { if(F) Zeg(TEXT("klaar")); });
