        // -IslandShow=10: the fair, the meadow and the karts, played by two games at once (Tools/samen/twee.ps1 -Flags '-IslandShow=10'). A robot sits at the keys of each: what it wants goes
        // through real keys, so the whole way is walked: key, game, line, the other one's screen. Both write down what they see at the same tick of their shared clock (SPEL_TWEE): that has to
        // be the same in both, and SPEL_DID says of every part whether the two were in it together.
        // Part of AIslandPilot::PlaySession (IslandSession.cpp), so that its keys and acts are at hand.
        if(PC->MyHUD) PC->MyHUD->bShowHUD=true;
        static int Part=1; FParse::Value(FCommandLine::Get(),TEXT("SamenRol="),Part);
        const auto Rust=[] { return !Taps.Num() && !TapsOld.Num(); };
        const auto Tel=[&](const TCHAR* Name) { Then(Name,12.,[=,this](double T,bool) { static double Old=0.; const double Is=Samen?FMath::Fmod(Samen->Link.Clock(Samen->Clock)*.001,5.):0.; if(T>.2 && Is<Old) ActTime=1.e6; Old=Is; }); };
        const auto Loose=[Hold] { for(const FKey& Key:{EKeys::W,EKeys::S,EKeys::A,EKeys::D,EKeys::SpaceBar}) Hold(Key,false); };
        const auto Robot=[=,this](int What) {
            Control C; SpelRobotPlays(C,What,Part-1,Dt); const bool bSpace=C.up>.5 && !C.jump;
            Hold(EKeys::W,C.go>.3); Hold(EKeys::S,C.brake>.3); Hold(EKeys::A,C.steer<-.35); Hold(EKeys::D,C.steer>.35); Hold(EKeys::SpaceBar,bSpace);
            if(C.use) Tap(EKeys::E); else if(C.jump && Rust()) Tap(EKeys::SpaceBar);
        };
        Sky(Climate::Sunny,13.);
        Then(TEXT("zoeken"),60.,[=,this](double T,bool F) {
            if(F) Put(-655.+(Part-1)*2.2,72.-(Part-1)*2.2,Ground,PI);
            if(!Samen) return;
            const auto& Line=Samen->Link;
            if(T>2.5 && !Line.In() && Line.found.here && !Line.Wants() && Rust()) Tap(EKeys::U);
            if(Line.In() && Line.Company()>0) { UE_LOG(LogTemp,Display,TEXT("SPEL_TWEE together after %.1f s"),T); ActTime=1.e6; }
        });
        const auto Plays2=[&](const TCHAR* Name,int What,double Life,std::initializer_list<double> Looks) {
            Tel(TEXT("tel"));
            Then(Name,Life,[=,this](double T,bool F) {
                static double Both=0., Told=0.; static int Bops=0; if(F) { Both=0.; Told=0.; Bops=Game.fair.bops; } if(!Samen) return;
                const auto& G=Game.fair; const Weide& M=Game.spel.Play().weide; const bool bFair=What>10, bIn=bFair?G.on!=Park::None:M.me.on!=Weide::None;
                if(T<Life-5.) Robot(What); else { Loose(); if(bIn && Rust() && int(T*2.)!=int((T-Since1)*2.)) Tap(EKeys::E); }
                // On the bumper cars nobody sits beside him (Buddy says nobody): there his friend has a car of his own on the same floor, and they have to hit each other.
                const auto Rink=[&G] { if(G.on==Park::Bumpers) for(int i=0;i<Park::Mates;i++) if(G.mates[size_t(i)].on==Park::Bumpers) return i; return G.Buddy(); }; const int Bumps=G.bops-Bops;
                const int Pal=bFair?Rink():bIn?M.Who(M.me.on,1-M.Place(M.me)):-1; const bool bPal=bFair?Pal>=0:M.Real(Pal) && Pal!=Weide::Self; if(bPal) Both+=T-FMath::Max(0.,T-Since1);
                // Every five seconds of the shared clock: where the ride is, or how the toy stands.
                const double Clock=Samen->Link.Clock(Samen->Clock)*.001; if(bIn && int(Clock/5.)!=int(Told/5.)) {
                    if(bFair) { UE_LOG(LogTemp,Display,TEXT("SPEL_TWEE %s clock %.0f late %.2f seat %d train %d friend %d high %.2f turned %.3f"),Name,FMath::FloorToDouble(Clock/5.)*5.,FMath::Fmod(Clock,5.),G.seat,G.train,Pal,G.high,FMath::Fmod(G.angle[G.on],2.*PI)); }
                    else { UE_LOG(LogTemp,Display,TEXT("SPEL_TWEE %s clock %.0f late %.2f place %d with %d turns %d joy %d"),Name,FMath::FloorToDouble(Clock/5.)*5.,FMath::Fmod(Clock,5.),M.Place(M.me),Pal,M.turns[M.me.on],M.wins+M.lanes[0].throws+M.tub.n+M.board.n); }
                } Told=Clock;
                if(T+Dt>=Life) { UE_LOG(LogTemp,Display,TEXT("SPEL_DID %s %s: %.0f s of %.0f together%s"),Name,Both>Life*.5 && (What!=16 || Bumps>0)?TEXT("good"):TEXT("NOT GOOD"),Both,Life,What==16?*FString::Printf(TEXT(", %d bumps"),Bumps):TEXT("")); Loose(); if(bFair?G.on!=Park::None:M.me.on!=Weide::None) { Game.fair.Off(); Game.spel.Off(); Put(-655.+(Part-1)*2.2,72.-(Part-1)*2.2,Ground,PI); } }
            });
            for(const double When:Looks) Peek(Name,When,1);
        };
        Plays2(TEXT("draak"),11,84.,{8.,16.,24.,30.,35.,40.,45.,50.,56.,64.});
        Plays2(TEXT("toren"),14,44.,{8.,14.,20.,24.,27.,30.,36.});
        Plays2(TEXT("botsauto"),16,34.,{8.,13.,18.,23.,27.});
        Plays2(TEXT("reus"),1,44.,{6.,9.,11.,13.,16.,22.,28.,36.});
        Plays2(TEXT("wip"),2,26.,{6.,9.,12.,15.,18.,20.});
        Plays2(TEXT("plons"),3,40.,{6.,12.,16.,20.,25.,30.,34.});
        Plays2(TEXT("trek"),4,40.,{6.,12.,18.,24.,28.,34.});
        Plays2(TEXT("zwaai"),6,44.,{8.,14.,20.,25.,30.,36.});
        Plays2(TEXT("koe"),7,54.,{6.,12.,18.,24.,30.,36.,42.,48.});
        Tel(TEXT("tel"));
        Then(TEXT("karten"),120.,[=,this](double T,bool F) {
            static bool bRan=false; if(F) { bRan=false; if(Part==1) SamenRace(1); } if(!Samen) return;
            if(Contest.Active()) { bRan|=Contest.stage==Contest::Running; Robot(21); } else { Loose(); if(!bRan && Samen->Invite.Who>=0 && T>1. && Rust()) Tap(EKeys::U); if(bRan) { UE_LOG(LogTemp,Display,TEXT("SPEL_DID karten good")); ActTime=1.e6; } }
            if(T+Dt>=120.) { UE_LOG(LogTemp,Display,TEXT("SPEL_DID karten %s"),bRan?TEXT("good, still racing"):TEXT("NOT GOOD")); Loose(); }
        });
        for(const double When:{10.,18.,26.,34.,42.,52.,62.,74.,88.}) Peek(TEXT("karten"),When,1);
