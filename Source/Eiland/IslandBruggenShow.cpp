// Keeps the crossings moving: places from the step (IslandBruggenStap.cpp) onto the models, and the sounds and splashes that go with it.
#include "IslandGame.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"

using namespace island;

void AIslandPilot::AnimateBruggen(double Dt)
{
    auto& B=Brug; if(!B.Los.Num() || Dt<=0.) return;
    using namespace brug;
    // The drawbridge never opens under a car, and the traffic waits as long as it is open.
    if(const auto& K=Overgangen().klapbrug; K.aan) {
        const Waypoint M=Overgangen().lijn[size_t(K.lijn)].Op(K.s); B.Leven.bezet=false;
        if(FMath::Square(M.x-Game.Player().x)+FMath::Square(M.y-Game.Player().y)<FMath::Square(600.)) for(const auto& Car:Roads.Cars()) if(FMath::Square(Car.p.x-M.x)+FMath::Square(Car.p.y-M.y)<FMath::Square(K.boom+3.) && FMath::Abs(Car.p.z-M.z)<4.) B.Leven.bezet=true;
        const int First=int(Crossings().size()); for(int i=0;i<int(Overgangen().poort.size()) && First+i<int(Roads.gates.size());i++) Roads.gates[size_t(First+i)].shut=B.Leven.Dicht();
    }
    B.Leven.Stap(Game,FMath::Min(Dt,.1));
    const Pose& P=Game.Player(); const FVector Ik(P.x,P.y,P.z);
    for(int i=0;i<B.Los.Num() && i<int(B.Leven.los.size());i++) {
        auto* One=B.Los[i]; if(!One) continue; const island::brug::Los& L=B.Leven.los[size_t(i)];
        if(One->IsVisible()==L.weg) One->SetVisibility(!L.weg);
        if(L.weg || FMath::Square(L.x-P.x)+FMath::Square(L.y-P.y)>FMath::Square(1400.)) { if(B.Was[i].X<1.e8 || L.weg) continue; }
        // Only what really moved: position, turn and size together as one number to compare.
        const FVector Now(L.x+L.yaw*.0137+L.lx*3.1,L.y+L.pitch*.0131+L.maat*2.7,L.z+L.roll*.0129+L.lz*1.9);
        if(!Now.Equals(B.Was[i],1.e-5)) { B.Was[i]=Now; One->SetRelativeTransform(FTransform(FRotator(L.pitch,L.yaw,L.roll),FVector(L.x,L.y,L.z)*100.,FVector(L.maat*L.lx,L.maat,L.maat*L.lz))); }
        if(FMath::Abs(B.Gloed[i]-L.gloed)>.004f) { B.Gloed[i]=L.gloed; One->SetCustomPrimitiveDataFloat(0,L.gloed); }
    }
    // The lamps: they light up round him, and a wave runs away from him when he drives on or sounds his horn.
    bool bOp=false; double Over=0.; for(const Lijn& L:Overgangen().lijn) if(L.span->look!=2) { double S=0.,Zij=0.; const Waypoint M=L.Op(L.L*.5); if(FMath::Square(M.x-P.x)+FMath::Square(M.y-P.y)<FMath::Square(L.L*.5+30.) && L.Waar(P.x,P.y,S,Zij) && S>4. && S<L.L-4. && FMath::Abs(Zij)<L.rand+7. && P.z>L.Boven(S)-3. && P.z<L.Boven(S)+9.) { bOp=true; Over=P.z-FMath::Max(0.,Terrain(P.x,P.y)); } }
    const bool bToet=HornEcho>B.Echo+.5; B.Echo=HornEcho;
    if((bOp && !B.bOp && B.RunAge>6.) || (bOp && bToet)) { B.RunAge=0.; B.RunFrom=FVector2D(P.x,P.y); Sounds.Play(ESound::magic_sparkle,bToet?.5:.32,0.,bToet?1.15:1.); }
    B.bOp=bOp; B.RunAge+=Dt;
    if(B.Lampen && (bOp || B.RunAge<9.)) {
        B.Lampen->SetVectorParameterValue(TEXT("At"),FLinearColor(float(B.RunFrom.X),float(B.RunFrom.Y),float(B.RunAge*105.),0.f));
        B.Lampen->SetScalarParameterValue(TEXT("Run"),float(FMath::SmoothStep(0.,.3,B.RunAge)*(1.-FMath::SmoothStep(5.,8.5,B.RunAge))));
    }
    // The flood on the Wadweg, and the fans of water that every car throws up while it stands on the road.
    if(const Wad& W=Overgangen().wad; W.aan && B.Vloed) {
        const auto& T=B.Leven.los[size_t(W.water)]; if(B.Vloed->IsVisible()==T.weg) B.Vloed->SetVisibility(!T.weg);
        if(!T.weg) B.Vloed->SetRelativeLocation(FVector(T.x,T.y,T.z)*100.);
        B.Waaier-=Dt; B.Ruis-=Dt; const double Film=B.Leven.Tij()-1.2;
        if(Film>.03 && B.Waaier<=0. && FMath::Square(P.x-T.x)+FMath::Square(P.y-T.y)<FMath::Square(420.)) {
            B.Waaier=.045; const Lijn* L=Overgangen().Van("De Wadweg"); int Left=9;
            const auto Fan=[&](const Pose& Q,double Long,double Wide,bool bMine) {
                double S=0.,Zij=0.; const double Speed=FMath::Abs(Q.speed); if(Speed<4. || Q.z>B.Leven.Tij()+.5 || !L->Waar(Q.x,Q.y,S,Zij) || S<0. || S>L->L || L->Boven(S)>B.Leven.Tij()) return;
                const double C=FMath::Cos(Q.yaw),D=FMath::Sin(Q.yaw),F=FMath::Min(1.,Speed/22.);
                for(double K:{-1.,1.}) for(int i=0;i<(bMine?3:1);i++) { const double Up=FMath::FRandRange(1.4,3.2)*(.5+F),Out=FMath::FRandRange(2.2,4.4)*(.45+F),A=Long*(i%2?-.32:.30);
                    Effects.Emit(FVector(Q.x+C*A-D*K*Wide,Q.y+D*A+C*K*Wide,B.Leven.Tij()+.1),FVector(C*Q.speed*.35-D*K*Out,D*Q.speed*.35+C*K*Out,Up),FLinearColor(.88f,.95f,1.f,.62f),i%3==2?EIslandMask::Foam:EIslandMask::Spray,.75,.28,1.5+F,8.5); }
                if(bMine && B.Ruis<=0.) { B.Ruis=.34; Sounds.Play(ESound::splash_small,.16+.3*F,0.,.8+.3*F); }
            };
            if(Game.active!=Foot && !Game.Flying()) Fan(P,Game.Ride().length,.9,true);
            for(const auto& Car:Roads.Cars()) { if(Left<=0) break; if(FMath::Square(Car.p.x-P.x)+FMath::Square(Car.p.y-P.y)<FMath::Square(130.)) { Fan(Car.p,RoadNetwork::HalfLength(Car.type)*2.,RoadNetwork::HalfWidth(Car.type)*.9,false); Left--; } }
        }
    }
    // High above the water one hears the wind.
    if(bOp && Over>14. && Sounds.Has(ESound::brug_wind)) Sounds.Hold(ESound::brug_wind,FMath::Clamp((Over-14.)/50.,.05,.5),.94+.06*FMath::Sin(Over*.1));
    B.Wind-=Dt; if(bOp && Over>18. && B.Wind<=0. && !Sounds.Has(ESound::brug_wind)) { B.Wind=5.5; Sounds.Play(ESound::wind_gusts,FMath::Clamp((Over-18.)/40.,.12,.42),0.,.92+.1*FMath::Sin(Over)); }
    if(const auto& T=Overgangen().tunnels; T.trolkop>=0) { const double Ver=FVector::Dist(FVector(T.vuur.x,T.vuur.y,T.vuur.z),Ik); if(Ver<60.) Sounds.Hold(ESound::fire_crackle,.35/(1.+FMath::Square(Ver/11.))); }
    // A glass ball that rolls up inside the arch.
    if(Overgangen().boog.aan) for(int i=0;i<2;i++) { const auto& Bol=B.Leven.los[size_t(Overgangen().boog.bol[i])]; const double Gang=FMath::Abs(B.Leven.stand.bolGang[i]),Ver=FVector::Dist(FVector(Bol.x,Bol.y,Bol.z),Ik); if(Gang>.3 && Ver<90.) Sounds.Hold(ESound::brug_bol,.55*FMath::Min(1.,Gang/4.)/(1.+FMath::Square(Ver/14.)),.8+.04*Gang); }
    // His horn in a tunnel comes back.
    if(bToet) for(const Lijn& L:Overgangen().lijn) if(L.span->look==2) { double S=0.,Zij=0.; if(L.Waar(P.x,P.y,S,Zij) && S>4. && S<L.L-4. && FMath::Abs(Zij)<L.weg->half+2. && FMath::Abs(P.z-L.Boven(S))<6.) { Sounds.Play(ESound::brug_toeter_tunnel,.7,0.,1.,.22); break; } }
    // What happened in this step.
    const auto Hoor=[&](ESound Which,const Geval& G,double Gain,double Rate=1.) { const double D=FMath::Sqrt(FMath::Square(G.x-P.x)+FMath::Square(G.y-P.y)+FMath::Square(G.z-P.z)); Sounds.Play(Which,Gain*G.kracht/(1.+FMath::Square(D/26.)),0.,Rate); };
    const auto Blijf=[&](ESound Which,const Geval& G,double Gain,double Seconds) { const double D=FMath::Sqrt(FMath::Square(G.x-P.x)+FMath::Square(G.y-P.y)+FMath::Square(G.z-P.z)); Sounds.Linger(Which,Gain*G.kracht/(1.+FMath::Square(D/26.)),Seconds); };
    const auto Eerst=[&](ESound Own,const Geval& G,double Gain,ESound Else,double ElseGain,double ElseRate) { if(Sounds.Has(Own)) Hoor(Own,G,Gain); else Hoor(Else,G,ElseGain,ElseRate); };      // the sound made for it, or what stood in for it
    for(const Geval& G:B.Leven.geval) {
        const FVector At(G.x,G.y,G.z);
        switch(G.wat) {
        case Gebeurt::Plons:
            Hoor(ESound::splash_big,G,.8,1.1);
            for(int i=0;i<16;i++) { const double A=i*.3927; Effects.Emit(At+FVector(FMath::Cos(A),FMath::Sin(A),0.)*.5,FVector(FMath::Cos(A)*2.6,FMath::Sin(A)*2.6,5.5+1.5*FMath::Sin(A*3.)),FLinearColor(.86f,.95f,1.f,.8f),i%2?EIslandMask::Spray:EIslandMask::Foam,1.1,.45,1.2,9.); }
            break;
        case Gebeurt::Tover: Hoor(ESound::magic_sparkle,G,.9); for(int i=0;i<14;i++) { const double A=i*.4488; Effects.Emit(At+FVector(FMath::Cos(A),FMath::Sin(A),0.)*1.3,FVector(FMath::Cos(A)*1.4,FMath::Sin(A)*1.4,1.6),FLinearColor(1.f,.86f,.9f,.9f),EIslandMask::Halo,1.6,.16,.1,.6); } break;
        case Gebeurt::Knip: Eerst(ESound::brug_schalen,G,.9,ESound::pop,.9,.62); break;
        case Gebeurt::Ratel: if(const ESound Own=G.toon?ESound::brug_mijnkar:ESound::brug_mand; Sounds.Has(Own)) Blijf(Own,G,.6,G.toon?.6:1.1); else Hoor(ESound::coaster_clack,G,.4,.8); break;
        case Gebeurt::Tel: Hoor(ESound::start_lamp,G,1.1,.8+.07*(5-G.toon)); break;
        case Gebeurt::Piep: Hoor(ESound::radio_beep,G,.5); break;
        case Gebeurt::Fontein:
            Hoor(ESound::firework_launch,G,1.); Hoor(ESound::chime_win,G,.8);
            for(int i=0;i<60;i++) { const double A=i*2.39996,R=2.+3.*FMath::Frac(i*.618); const FLinearColor C[4]={{1.f,.75f,.1f,1.f},{1.f,.25f,.12f,1.f},{.25f,.6f,1.f,1.f},{1.f,1.f,1.f,1.f}}; Effects.Emit(At,FVector(FMath::Cos(A)*R,FMath::Sin(A)*R,9.+4.*FMath::Frac(i*.377)),C[i%4],EIslandMask::Paper,3.2,.11,0.,5.,6.); }
            break;
        case Gebeurt::Bel: Hoor(ESound::church_bell,G,.8,1.+.12*G.toon); break;
        case Gebeurt::Blaas: Hoor(ESound::sheep_baa,G,1.4,1.25); break;
        case Gebeurt::Juich: Hoor(ESound::kids_yay,G,1.); break;
        case Gebeurt::Krak: if(G.toon) { Hoor(ESound::gate_creak,G,.35,.8); Blijf(ESound::brug_motor,G,.8,4.2); } else Eerst(ESound::brug_touw,G,.9,ESound::gate_creak,.7,1.2); break;
        case Gebeurt::Snurk: Eerst(ESound::brug_trol_snurk,G,1.,ESound::dragon_snore,1.,1.); break;
        case Gebeurt::Kreun: Eerst(ESound::brug_trol_wakker,G,1.1,ESound::dragon_purr,1.,.8); break;
        case Gebeurt::Fluit: if(G.toon) Eerst(ESound::brug_marmot,G,.8,ESound::hen_cluck,.5,2.1); else Eerst(ESound::brug_scholekster,G,.9,ESound::seagull,.7,1.5); break;
        case Gebeurt::Hoorn: Eerst(ESound::brug_schipshoorn,G,1.1,ESound::horn_boat,1.,1.); break;
        case Gebeurt::Koer: if(Sounds.Has(ESound::brug_papegaai)) { if(!G.toon) Hoor(ESound::brug_papegaai,G,1.2); } else { Hoor(ESound::parrot,G,G.toon?.8:1.2,G.toon?1.15:1.); if(!G.toon) Hoor(ESound::horn_small,G,.55,1.55); }
            for(int i=0;i<(G.toon?0:7);i++) { const FLinearColor C[3]={{.88f,.18f,.16f,1.f},{1.f,.77f,.18f,1.f},{.14f,.41f,.85f,1.f}}; Effects.Emit(At+FVector(0.,0.,-1.5),FVector(FMath::Cos(i*.9)*1.6,FMath::Sin(i*.9)*1.6,1.2),C[i%3],EIslandMask::Paper,4.,.16,0.,.9,3.); }
            break;
        case Gebeurt::Rinkel: if(Sounds.Has(ESound::brug_klok)) Blijf(ESound::brug_klok,G,.8,.8); else Hoor(ESound::ship_bell,G,.5,G.toon?1.5:1.32); break;
        case Gebeurt::Klap: Hoor(ESound::landing_thud,G,1.); break;
        case Gebeurt::Toon: { constexpr int Rij[5]={0,2,4,7,9}; const int N=G.toon<17?G.toon:32-G.toon; Hoor(ESound::magic_sparkle,G,.16,1.2); Hoor(ESound::piano_note,G,.5,FMath::Pow(2.,(Rij[FMath::Abs(N)%5]+12*(FMath::Abs(N)/5))/12.-.6)); break; }
        case Gebeurt::Brom: Eerst(G.toon==9?ESound::brug_sneeuwpop:ESound::brug_reus,G,1.1,ESound::dragon_purr,1.,G.toon==9?.5:.66); break;
        case Gebeurt::Parel: Eerst(ESound::brug_parel,G,1.,ESound::magic_sparkle,.9,1.); break;
        case Gebeurt::IJs: { constexpr int Rij[5]={0,2,4,7,9}; const int N=G.toon%20,K=N<=10?N:20-N; const double Hoog=FMath::Pow(2.,(Rij[K%5]+12*(K/5))/12.); if(Sounds.Has(ESound::brug_ijs)) Hoor(ESound::brug_ijs,G,.8,Hoog*.5); else Hoor(ESound::piano_note,G,.5,Hoog*.66); break; }
        case Gebeurt::Uil: Hoor(ESound::brug_uil,G,1.); break;
        case Gebeurt::Zeehond: Hoor(ESound::brug_zeehond,G,1.); break;
        case Gebeurt::Hap: Eerst(ESound::boem_hap,G,1.2,ESound::pop,1.,.6); break;                       // an animal in the river swallows him
        case Gebeurt::Boer: Eerst(ESound::boem_boer,G,1.3,ESound::dragon_purr,.8,1.6); break;            // and there he is again
        case Gebeurt::Kwaak: if(G.toon==0) Eerst(ESound::wagen_badeend_kwaak,G,1.2,ESound::duck_quack,1.2,1.); else if(G.toon==1) Eerst(ESound::brug_marmot,G,1.,ESound::hen_cluck,.7,1.6); else if(G.toon==2) Eerst(ESound::brug_zeehond,G,1.,ESound::seagull,.7,.8); else Hoor(ESound::dragon_purr,G,.9,G.toon==3?1.5:2.); break;      // the winner calls out
        case Gebeurt::Zang: Hoor(ESound::whale_song,G,1.1); break;
        case Gebeurt::Lucht: Eerst(ESound::brug_havik,G,1.,ESound::seagull,1.,.72); break;
        case Gebeurt::Vuur: // the campfire of the troll: two tongues, a spark now and then, and its crackle
            for(int i=0;i<2;i++) Effects.Emit(At+FVector(FMath::FRandRange(-.32,.32),FMath::FRandRange(-.32,.32),.1),FVector(FMath::FRandRange(-.15,.15),FMath::FRandRange(-.15,.15),FMath::FRandRange(1.2,2.2)),i?FLinearColor(1.f,.46f,.10f,.75f):FLinearColor(1.f,.74f,.24f,.8f),EIslandMask::Core,.62,.42,-.42,-.6);
            if(FMath::FRand()<.3f) Effects.Emit(At+FVector(0.,0.,.5),FVector(FMath::FRandRange(-.6,.6),FMath::FRandRange(-.6,.6),2.6),FLinearColor(1.f,.62f,.2f,1.f),EIslandMask::Halo,1.7,.07,-.02,-.3);
            break;
        case Gebeurt::Schuim: for(int i=0;i<4;i++) Effects.Emit(At,FVector(FMath::Cos(i*1.7)*1.8,FMath::Sin(i*1.7)*1.8,3.*G.kracht),FLinearColor(.9f,.96f,1.f,.6f),EIslandMask::Spray,.8,.4,1.1,8.); break;
        }
    }
}
