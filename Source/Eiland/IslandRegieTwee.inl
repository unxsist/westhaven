        // -IslandShow=11: stories of the hidden director for two, in two real games at once (Tools/samen/twee.ps1 -Bank -Flags '-IslandShow=11'). The first game begins one, the second one has to get it
        // over the line; a robot sits at the keys of each and plays along (IslandRegieSpeler.h). Every five seconds of the shared clock both write down how the story stands (WONDER_TWEE), and that has to
        // be the same in both; WONDER_DID says whether both had it, and whether it came to its end.
        // Part of AIslandPilot::PlaySession (IslandSession.cpp), so that its keys and acts are at hand.
        if(PC->MyHUD) PC->MyHUD->bShowHUD=true;
        static int Part=1; FParse::Value(FCommandLine::Get(),TEXT("SamenRol="),Part);
        const auto Rust=[] { return !Taps.Num() && !TapsOld.Num(); };
        const auto Loose=[Hold] { for(const FKey& Key:{EKeys::W,EKeys::S,EKeys::A,EKeys::D,EKeys::SpaceBar}) Hold(Key,false); };
        const auto Tel=[&](const TCHAR* Name) { Then(Name,12.,[=,this](double T,bool) { static double Old=0.; const double Is=Samen?FMath::Fmod(Samen->Link.Clock(Samen->Clock)*.001,5.):0.; if(T>.2 && Is<Old) ActTime=1.e6; Old=Is; }); };
        Sky(Climate::Sunny,11.);
        Then(TEXT("zoeken"),60.,[=,this](double T,bool F) {
            if(F) Put(-655.+(Part-1)*2.2,72.-(Part-1)*2.2,Ground,PI);
            if(!Samen) return;
            const auto& Line=Samen->Link;
            if(T>2.5 && !Line.In() && Line.found.here && !Line.Wants() && Rust()) Tap(EKeys::U);
            if(Line.In() && Line.Company()>0) { UE_LOG(LogTemp,Display,TEXT("WONDER_TWEE together after %.1f s"),T); ActTime=1.e6; }
        });
        const auto Tells=[&](const TCHAR* Name,int What,double Hour,double X,double Y,double Life,std::initializer_list<double> Looks) {
            Sky(Climate::Sunny,Hour);
            Then(FString(TEXT("naar "))+Name,7.,[=,this](double,bool F) { if(F) { Loose(); Put(X+(Part-1)*.4,Y+(Part-1)*2.2,Game.Floor(X,Y,Terrain(X,Y)+3.),0.); } });
            Tel(TEXT("tel"));
            Then(Name,Life,[=,this](double T,bool F) {
                static RegieKid Kid; static bool bHad=false, bEnded=false; static double Told=0.,Over=0.; static int Tries=0;
                auto& G=Game.regie; if(F) { Kid=RegieKid(); Kid.dice=uint32_t(What*31+Part*7); bHad=bEnded=false; Told=Over=0.; Tries=0; } if(!Samen) return;
                // The one who began it has it as `mine`, his friend as one of `theirs`: ask for both, or the second game says that nothing came while it stands before his nose.
                const regie::Act* A=nullptr; for(int k=0;k<regie::Most && !A;k++) if(const auto* Q=G.ActOf(k); Q && Q->On() && int(Q->what)==What) A=Q; const bool bOn=A!=nullptr;
                if(Part==1 && !bHad && !bOn && T>.5+Tries*.5 && Tries<60) { Tries++; G.Begin(Game,regie::Story(What)); }
                bHad|=bOn; if(bHad && !bOn) { bEnded=true; Over+=T-FMath::Max(0.,T-Since1); }
                if(bOn) { Control C; Kid.Play(Game,C,Dt,Part-1); if(C.go>0.) ViewYaw=C.viewYaw; Hold(EKeys::W,C.go>.3); if(C.use && Rust()) Tap(EKeys::E); } else Loose();
                const double Clock=Samen->Link.Clock(Samen->Clock)*.001;
                if(bOn && int(Clock/5.)!=int(Told/5.)) UE_LOG(LogTemp,Display,TEXT("WONDER_TWEE %s clock %.0f late %.2f phase %d at %.1f done %x stage %.1f %.1f seat %d things %d"),Name,FMath::FloorToDouble(Clock/5.)*5.,FMath::Fmod(Clock,5.),A->phase,G.T(*A),A->done,A->x,A->y,G.part.seat,int(G.scene.props.size()));
                Told=Clock; const bool bLast=T+Dt>=Life;
                if(bLast || Over>3.) { UE_LOG(LogTemp,Display,TEXT("WONDER_DID %s %s, %s after %.0f s"),Name,bHad?TEXT("good"):TEXT("NOT GOOD: never came here"),bEnded?TEXT("over"):TEXT("still going on"),T); Loose(); ActTime=1.e6; }
            });
            for(const double When:Looks) Peek(Name,When,1);
        };
        // Close by first, and what they do together: a ship to mend, a cannon to sit in, a giant to tickle, a line of penguins, a cake to blow out, a star to throw.
        Tells(TEXT("kanon"),17,11.,-671.4,301.,100.,{4.,10.,16.,22.,28.,34.,42.,50.});
        Tells(TEXT("scheepje"),1,11.,-799.4,294.,135.,{7.,14.,22.,30.,38.,46.,56.,66.,78.,90.});
        Tells(TEXT("reus"),11,11.,-406.9,70.4,90.,{8.,16.,24.,32.,40.,50.,60.});
        Tells(TEXT("pinguins"),21,11.,39.1,335.,70.,{5.,12.,19.,26.,33.});
        Tells(TEXT("taart"),30,11.,-1065.7,803.2,90.,{8.,16.,24.,32.,42.,52.});
        Tells(TEXT("ster"),5,21.,-101.8,219.7,110.,{8.,16.,24.,34.,44.,56.,70.});
        Then(TEXT("klaar"),2.,[=,this](double,bool F) { if(F) Loose(); });
