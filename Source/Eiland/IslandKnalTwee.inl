        // -IslandShow=9: two children at the rack on the beach, each in his own game (Tools/samen/twee.ps1 -Flags '-IslandShow=9'). They light a fuse at the same moment, then two
        // seconds after each other, then at the same moment again: a heart, one in both colours, and the show for two. Each game writes down what it sees: KNAL_TWEE lines have to be the same in both.
        // Part of AIslandPilot::PlaySession (IslandSession.cpp), so that its keys and acts are at hand.
        if(PC->MyHUD) PC->MyHUD->bShowHUD=true;
        static int Part=1; FParse::Value(FCommandLine::Get(),TEXT("SamenRol="),Part);
        const auto Tel=[&](const TCHAR* Name) { Then(Name,12.,[=,this](double T,bool) { static double Old=0.; const double Is=Samen?FMath::Fmod(Samen->Link.Clock(Samen->Clock)*.001,5.):0.; if(T>.2 && Is<Old) ActTime=1.e6; Old=Is; }); };
        const auto Tell=[this](const TCHAR* When) {
            FString Runs; for(const auto& R:Vuur.Runs) { uint32 Sum=0; for(const auto& C:R.Show.cues) Sum=Sum*31u+C.shell.seed; Runs+=FString::Printf(TEXT(" [%d at %.0f %.0f %.0f, %d shells, %u]"),int(R.Stage),R.At.X,R.At.Y,R.At.Z,int(R.Show.cues.size()),Sum); }
            UE_LOG(LogTemp,Display,TEXT("KNAL_TWEE %s pairs %d%s"),When,Vuur.Pairs,*Runs);
        };
        Sky(Climate::Sunny,22.);
        Then(TEXT("zoeken"),60.,[=,this](double T,bool F) {
            if(F) Put(-300.+(Part-1)*2.2,-30.-(Part-1)*2.2,Ground,0.);
            if(!Samen) return;
            const auto& Line=Samen->Link;
            if(T>2.5 && !Line.In() && Line.found.here && !Line.Wants() && !Taps.Num() && !TapsOld.Num()) Tap(EKeys::U);
            if(Line.In() && Line.Company()>0) { UE_LOG(LogTemp,Display,TEXT("KNAL_TWEE together after %.1f s"),T); ActTime=1.e6; }
        });
        Then(TEXT("rek"),3.,[=,this](double,bool F) { if(F) Put(Kerst.Rack.X-1.6,Kerst.Rack.Y+(Part==1?-1.1:1.1),Kerst.Rack.Z,0.); });
        const auto Lights=[&](const TCHAR* Name,double Later,double Life,std::initializer_list<double> Looks) {
            Tel(TEXT("tel")); Then(Name,Life,[=,this](double T,bool) { if(At(T,.5+(Part==2?Later:0.))) Tap(EKeys::E); if(At(T,Later+2.5)) Tell(Name); });
            for(const double When:Looks) Peek(Name,When,1);
        };
        Lights(TEXT("hart"),0.,16.,{1.5,3.2,4.5,7.,11.,14.});
        Lights(TEXT("kleuren"),2.,16.,{3.,5.,6.5,9.,13.});
        Lights(TEXT("samen"),0.,42.,{1.,3.,5.,8.,11.,14.,17.,20.,23.,25.,27.,29.,32.,35.,38.});
        Then(TEXT("klaar"),1.,[=,this](double,bool F) { if(F) Tell(TEXT("na")); });
