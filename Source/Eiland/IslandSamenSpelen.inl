        // -IslandShow=8: everything there is to do together, played from beginning to end by two games at once, each with its own robot
        // (Tools/samen/twee.ps1 -Flags '-IslandShow=8 -SamenDeel=1'). Every part writes down what came of it: SAMEN_DID <what> <good or not>.
        //   1 tag, hide and seek, who is there first, snowballs    2 the row of pictures, pointing, calling    3 to 6 the four races and the stage    7 a mission of the story    8 the chest with two locks    9 a whole evening (IslandSamenAvond.inl)    10 and 11 the races through the two cities    12 the dinosaurs (IslandSamenDino.inl)    13 and 14 the second half of their book (IslandSamenMeer.inl)    15 riding along out of their own eyes (IslandSamenStuur.inl)
        // Part of AIslandPilot::PlaySession (IslandSession.cpp), so that its keys and acts are at hand.
        if(PC->MyHUD) PC->MyHUD->bShowHUD=true;
        static int Part=1,Deel=1; FParse::Value(FCommandLine::Get(),TEXT("SamenRol="),Part); FParse::Value(FCommandLine::Get(),TEXT("SamenDeel="),Deel);
        static int Good=0,Bad=0; static bool bMark=false; static double Far1=0.;
        const auto Did=[](const TCHAR* What,bool bGood) { (bGood?Good:Bad)++; UE_LOG(LogTemp,Display,TEXT("SAMEN_DID %s %s"),What,bGood?TEXT("good"):TEXT("NOT GOOD")); };
        const auto Rust=[] { return !Taps.Num() && !TapsOld.Num(); };
        const auto He=[this]() -> const FSamen::FBuddy& { return Samen->Buddies[Samen->Link.slot==0?1:0]; };
        const auto Every=[Since1](double T,double Each) { return int(T/Each)!=int((T-Since1)/Each); };
        // On foot towards a spot; true when he is there.
        const auto Walks=[Hold,this](double X,double Y,double Near,bool bFast=true) {
            const Pose& Me=Game.Player(); const double Away=FMath::Sqrt(FMath::Square(X-Me.x)+FMath::Square(Y-Me.y));
            if(Away>.3) ViewYaw=FMath::Atan2(Y-Me.y,X-Me.x);
            Hold(EKeys::W,Away>Near); Hold(EKeys::LeftShift,bFast && Away>Near+4.); return Away<=Near;
        };
        const auto Tel=[&](const TCHAR* Name) { Then(Name,12.,[=,this](double T,bool) { static double Old=0.; const double Is=Samen?FMath::Fmod(Samen->Link.Clock(Samen->Clock)*.001,5.):0.; if(T>.2 && Is<Old) ActTime=1.e6; Old=Is; }); };
        const auto Yes=[=,this](double T) { if(Samen->Invite.Who>=0 && T>1. && Rust()) Tap(EKeys::U); };
        Sky(Climate::Sunny,11.);
        Then(TEXT("zoeken"),60.,[=,this](double T,bool F) {
            if(F) Put(at::VX(-300.)+(Part-1)*2.2,at::VY(-30.)-(Part-1)*2.2,Ground,0.);
            if(!Samen) return;
            const auto& Line=Samen->Link;
            if(T>2.5 && !Line.In() && Line.found.here && !Line.Wants() && Rust()) Tap(EKeys::U);
            if(Line.In() && Line.Company()>0) { Did(TEXT("samen"),true); ActTime=1.e6; }
        });
        const auto Race1=[&](int Where) {
            static const TCHAR* Names1[]={TEXT("racebaan"),TEXT("karten"),TEXT("bootrace"),TEXT("vliegrace"),TEXT("stadsrace oud"),TEXT("stadsrace nieuw")}; const TCHAR* Name=Names1[Where];
            Tel(TEXT("tel"));
            Then(Name,330.,[=,this](double T,bool F) {
                if(!Samen) return;
                static double Stage1=0.; static bool bRan=false; if(F) { Stage1=0.; bRan=false; if(Part==1) SamenRace(Where); }
                if(!Contest.Active()) Yes(T);
                if(Contest.Shared() && Contest.stage==Contest::Running) {
                    bRan=true; const Pose& P=Game.Player(); const Loop& Line=Contest.Line(); const auto To=Line.At(Contest.along+14.+P.speed*.7); const double Off=Wrap(FMath::Atan2(To.y-P.y,To.x-P.x)-P.yaw);
                    double Bend=0.; for(double Ahead=5.;Ahead<70.;Ahead+=8.) Bend=FMath::Max(Bend,FMath::Abs(Line.At(Contest.along+Ahead).bend));
                    const double Most=FMath::Min(Part==1?34.:30.,FMath::Sqrt(9./FMath::Max(.001,Bend)));
                    Hold(EKeys::W,P.speed<Most || Line.kind==Kind::Plane); Hold(EKeys::S,P.speed>Most+5. && Line.kind!=Kind::Plane); Hold(EKeys::D,Off>.05); Hold(EKeys::A,Off<-.05);
                } else for(const FKey& Key:{EKeys::W,EKeys::S,EKeys::A,EKeys::D}) Hold(Key,false);
                if(Contest.Podium()>=0.) { if(Stage1<=0.) UE_LOG(LogTemp,Display,TEXT("SAMEN_PODIUM place %d of %d, %.3f s, at %.0f"),Contest.result,Contest.starters,Contest.finishTime,Samen->Link.Clock(Samen->Clock)); Stage1+=Dt;
                    for(const double When:{.5,1.6,3.,6.,9.}) if(Stage1>=When && Stage1-Dt<When) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("%s_podium%02d.png"),Name,int(When*10.)),false,false); }
                if(bRan && !Contest.Active()) { Did(Name,Stage1>8.); ActTime=1.e6; } else if(T>329.8) Did(Name,false);
            });
            for(const double When:{4.,12.,16.,20.,35.,60.,90.}) Peek(Name,When,1);
        };
        if(Deel==1) {
            const auto Fun1=[&](const TCHAR* Name,samen::Fun Sort,double Most,TFunction<void(double)> Plays) {
                Then(TEXT("bij elkaar"),2.,[=,this](double,bool F) { if(F) Put(at::VX(-300.)+(Part-1)*2.2,at::VY(-30.)-(Part-1)*2.2,Ground,0.); });
                Tel(TEXT("tel"));
                Then(Name,Most,[=,this](double T,bool F) {
                    if(!Samen) return;
                    static double Over=0.; static bool bPlayed=false;
                    if(F) { Over=0.; bPlayed=false; bMark=false; if(Part==1) SamenFun(int(Sort)); }
                    const auto& R=Game.romp.round; if(!Game.romp.In()) Yes(T);
                    if(Game.romp.Is(Sort) && R.phase==samen::Phase::Plays) { bPlayed=true; Plays(T); } else { Hold(EKeys::W,false); Hold(EKeys::LeftShift,false); Hold(EKeys::A,false); Hold(EKeys::D,false); }
                    if(bPlayed && (!R.id || R.phase==samen::Phase::Over)) Over+=Dt;
                    if(Over>7.) { Did(Name,true); ActTime=1.e6; } else if(T>Most-.1) Did(Name,false);
                });
                for(const double When:{3.,9.,16.,24.,34.,46.,60.,80.}) if(When<Most) Peek(Name,When,1);
            };
            Fun1(TEXT("tikkertje"),samen::Fun::Tag,130.,[=,this](double T) {
                const auto& N=He().Now;
                if(Game.romp.It()) Walks(N.x,N.y,.5); else { const double A=T*.35+Part*2.; Walks(at::VX(-300.)+26.*FMath::Cos(A),at::VY(-45.)+16.*FMath::Sin(A),1.,int(T)%9<5); }
            });
            Fun1(TEXT("verstoppertje"),samen::Fun::Hide,170.,[=,this](double T) {
                const auto& N=He().Now; if(Game.romp.It()) { if(T>24.) Walks(N.x,N.y,.8); else Hold(EKeys::W,false); } else Hold(EKeys::W,int(T)%7==1);
            });
            Fun1(TEXT("wie eerst"),samen::Fun::Dash,120.,[=,this](double T) {
                const auto& R=Game.romp.round; Walks(R.x,R.y,.5); Hold(EKeys::A,int(T*.5)%5==4); if(Every(T,3.)) Tap(EKeys::SpaceBar);
            });
            Fun1(TEXT("sneeuwballen"),samen::Fun::Fight,90.,[=,this](double T) {
                const auto& N=He().Now; const Pose& Me=Game.Player(); ViewYaw=FMath::Atan2(N.y-Me.y,N.x-Me.x); Hold(EKeys::A,int(T*.7)%4==1); Hold(EKeys::D,int(T*.7)%4==3); if(Every(T,.9)) Tap(EKeys::E);
            });
        } else if(Deel==2) {
            using D=Twosome::Does; static const struct { D What; const TCHAR* Name; double Life; } Pairs1[]={{D::Five,TEXT("high five"),6.},{D::Hug,TEXT("knuffel"),8.},{D::Dance,TEXT("dansen"),14.},{D::Hands,TEXT("hand in hand"),12.},{D::Piggyback,TEXT("op de rug"),12.},{D::Ball,TEXT("overgooien"),14.},{D::Selfie,TEXT("selfie"),10.}};
            for(const auto& Each:Pairs1) {
                Then(TEXT("naast elkaar"),1.4,[=,this](double,bool F) { if(F) { Game.twosome.Let(Game); Put(at::VX(-300.)+(Part-1)*1.5,at::VY(-60.),Ground,Part==1?0.:PI); } });
                Tel(TEXT("tel"));
                Then(Each.Name,Each.Life,[=,this](double T,bool F) {
                    if(!Samen) return; auto& Two=Game.twosome;
                    if(F) { bMark=false; Far1=0.; } if(Part==1 && At(T,.6)) Two.Ask(Each.What,Samen->Link.slot==0?1:0,Game);
                    if(Two.what==Each.What) bMark=true;
                    if(Part==1 && (Each.What==D::Hands || Each.What==D::Piggyback)) { ViewYaw=0.; Hold(EKeys::W,T>2.5 && T<7.); }
                    if(Part==2 && Two.what==Each.What) Far1=FMath::Max(Far1,FMath::Abs(Game.Player().x+298.5));
                    if(Each.What==D::Ball && Every(T+Part*.9,1.8)) Tap(EKeys::E);
                    if(T>Each.Life-1. && Two.Busy() && Part==1 && Every(T,.4)) Two.Let(Game);
                    if(T>Each.Life-.05) { Hold(EKeys::W,false); Did(Each.Name,bMark && (Part==1 || (Each.What!=D::Hands && Each.What!=D::Piggyback) || Far1>3.)); ActTime=1.e6; }
                });
                for(const double When:{1.4,2.6,4.4,7.,10.}) if(When<Each.Life-.5) Peek(Each.Name,When,1);
            }
            Tel(TEXT("tel"));
            Then(TEXT("kijk daar"),7.,[=,this](double T,bool F) {
                if(!Samen) return; if(F) { bMark=false; ViewYaw=.7; ViewPitch=-.05; } if(Part==1) Hold(EKeys::U,T>.5 && T<1.2);
                for(const auto& Each:Samen->Kijk.Spots) bMark|=Each.bOn; if(T>6.9) { Did(TEXT("kijk daar"),bMark); ActTime=1.e6; }
            });
            Peek(TEXT("kijk daar"),2.4,1); Peek(TEXT("kijk daar"),4.,1);
            Then(TEXT("ver weg"),1.5,[=,this](double,bool F) { if(F && Part==2) Put(at::VX(-300.),at::VY(-100.),Ground,0.); });
            Tel(TEXT("tel"));
            Then(TEXT("kom"),12.,[=,this](double T,bool) {
                if(!Samen) return; if(Part==2 && At(T,.6)) SamenCall(Samen->Link.slot==0?1:0); if(Part==1 && T>4.) Yes(T);
                if(T>11.9) { const auto& N=He().Now; const Pose& Me=Game.Player(); Did(TEXT("kom"),FMath::Abs(N.x-Me.x)+FMath::Abs(N.y-Me.y)<30.); ActTime=1.e6; }
            });
            for(const double When:{2.,3.6,6.,9.}) Peek(TEXT("kom"),When,1);
        } else if((Deel>=3 && Deel<=6) || Deel==10 || Deel==11) {
            Race1(Deel<9?Deel-3:Deel-6);
        } else if(Deel==7) {
            // Swimming lessons: talk, into the water, through the rings, down to the chest. The first one asks, the second one says yes.
            Tel(TEXT("tel"));
            Then(TEXT("verhaal"),150.,[=,this](double T,bool F) {
                if(!Samen) return; static int Was1=0;
                if(F) { Was1=samen::Finished(Saga); Saga.done|=1u; if(Part==1) Saga.Start(1,Game); }
                if(Part==2 && Saga.quest<0) Yes(T);
                if(const Goal* Now1=Saga.Now()) {
                    Waypoint To=Saga.Place(0); double Best=1.e9; const Pose& P=Game.Player();
                    if(Saga.got.size()) for(size_t i=0;i<Saga.got.size();i++) if(!Saga.got[i]) { const Waypoint W=Saga.Place(i); const double Away=FMath::Sqrt(FMath::Square(W.x-P.x)+FMath::Square(W.y-P.y)); if(Away<Best) { Best=Away; To=W; } }
                    Walks(To.x,To.y,Now1->what==Do::Talk?1.5:.4); Hold(EKeys::C,Now1->what==Do::Dive && T>4.);
                }
                if(samen::Finished(Saga)>Was1 && T>5.) { Did(TEXT("verhaal"),true); ActTime=1.e6; } else if(T>149.8) Did(TEXT("verhaal"),false);
            });
            for(const double When:{3.,8.,15.,25.,40.,60.}) Peek(TEXT("verhaal"),When,1);
        }
        else if(Deel==12) {
#include "IslandSamenDino.inl"
        }
        else if(Deel==13 || Deel==14) {
#include "IslandSamenMeer.inl"
        }
        else if(Deel==15) {
#include "IslandSamenStuur.inl"
        }
        else if(Deel==9) {
#include "IslandSamenAvond.inl"
        }
        else if(Deel==8) {
            // Three chests: it comes, each walks to it from his own side, and opens a lock with E. When both are open, what is in it is there on both screens.
            static const TCHAR* Names1[]={TEXT("schat reus"),TEXT("schat eend"),TEXT("schat spring")};
            for(int Nth=0;Nth<3;Nth++) {
                const TCHAR* Name=Names1[Nth];
                Then(TEXT("bij elkaar"),2.,[=,this](double,bool F) { if(F) Put(at::VX(-300.)+(Part-1)*2.2,at::VY(-30.)-(Part-1)*2.2,Ground,0.); });
                Tel(TEXT("tel"));
                Then(Name,40.,[=,this](double T,bool F) {
                    if(!Samen) return; auto& C=Game.schat; static double Open1=0.; static bool bAlone=false,bTall=false;
                    if(F) { Open1=0.; bAlone=true; bTall=false; if(Game.words.Leads()) C.asks=Nth+1; }
                    if(C.phase==Schat::Phase::Stands) {
                        const double A=Samen->Kist.Yaw+(Part==1?.5:-.5); const bool bThere=Walks(C.x+1.9*FMath::Cos(A),C.y+1.9*FMath::Sin(A),.35); if(bThere) ViewYaw=A+PI;
                        // The first one is two seconds earlier, and presses twice: alone it stays shut.
                        if(bThere && C.Age(Game)>(Part==1?6.:9.) && Every(T,.8)) Tap(EKeys::E);
                    } else for(const FKey& Key:{EKeys::W,EKeys::LeftShift}) Hold(Key,false);
                    if(C.phase==Schat::Phase::Opens && C.Locks()<2) bAlone=false;
                    if(C.phase==Schat::Phase::Gift) {
                        if(Open1<=0.) UE_LOG(LogTemp,Display,TEXT("SAMEN_KIST %s open at %.0f"),Name,C.since*1000.);
                        Open1+=Dt; const int Me=Samen->Link.slot, Her=Me==0?1:0; if(Nth==0 && Open1>2.) bTall=FMath::Abs(FMath::Loge(SamenTall(Me,1.)/FMath::Max(.01,SamenTall(Her,1.))))>1.;
                        Hold(EKeys::W,Open1>2.5 && Open1<6.); if(Nth==2 && Open1>3. && Every(T,1.6)) Tap(EKeys::SpaceBar);
                        for(const double When:{.15,.8,2.,3.2,4.,5.,6.5,8.}) if(Open1>=When && Open1-Dt<When) FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("Screenshots")/FString::Printf(TEXT("%s_open%02d.png"),Name,int(When*10.)),true,false);
                        if(Open1>9.) { Hold(EKeys::W,false); Did(Name,bAlone && (Nth || bTall)); C.since-=200.; ActTime=1.e6; }
                    } else if(T>39.8) Did(Name,false);
                });
                for(const double When:{1.6,4.,6.5,9.,12.,15.,18.}) Peek(Name,When,1);
            }
        }
        Then(TEXT("klaar"),1.,[=](double T,bool F) { if(F) UE_LOG(LogTemp,Display,TEXT("SAMEN_ALL %d good, %d not good"),Good,Bad); (void)T; });
