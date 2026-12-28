// The play meadow opposite the fair as it stands there: the gate of two giant pins, the giant lane with its sling, the board, the tub, the
// pool of mud and the little bowling hall. Models: Tools/spel (Art/Spel, imported to /Game/Spel). Where everything is and how it moves is
// in IslandSpelWeide.h; IslandSpelWeideShow.cpp moves what moves. Fixed places, and no dice of anybody else.

void FIslandBuilder::Speelwei()
{
    using namespace island;
    using W=Weide;
    constexpr double Z=W::Ground,Grass=3.;      // the floors lie proud of the grass: a floor that lies in it presses the land down all round, and then the grass turns to beach
    const FRandomStream Kept=Random;
    auto& Walls=Pawn->Game.walls;
    auto& Toys=Pawn->WeideParts;
    Pawn->KartLoads();
    const TCHAR* Kit=TEXT("Spel");
    // A place in the frame of a toy, in the world.
    const auto In=[&](const W::Frame& F,double X,double Y,double High=0.) { double Wx=0.,Wy=0.; W::Out(F,X,Y,Wx,Wy); return FVector(Wx,Wy,Z+High); };
    const auto Stand=[&](const TCHAR* Name,const W::Frame& F,double X=0.,double Y=0.,double High=0.) { return KitPiece(nullptr,Kit,Name,In(F,X,Y,High),FMath::RadiansToDegrees(F.yaw)); };
    const auto Mover=[&](const TCHAR* Name,const W::Frame& F,double X,double Y,double High,bool bShadow=true,float Cull=0.f) -> UStaticMeshComponent* {
        auto* One=Stand(Name,F,X,Y,High); if(!One) return nullptr;
        One->bAffectDistanceFieldLighting=false; One->SetAffectDynamicIndirectLighting(false); One->SetAffectDistanceFieldLighting(false); One->SetCastShadow(bShadow);
        if(Cull>0.f) One->SetCullDistance(Cull*100.f);
        One->SetCustomPrimitiveDataFloat(7,0.f);      // no snow on what is played with: it lies on whatever looks up, so a swing upside down would turn white underneath
        return One;
    };
    // Snow only lies higher than this: what they fall in stays mud and hay, the lane of the cow stays a lane, and under a roof it is dry.
    const auto Swept=[&](UStaticMeshComponent* One,double High) { if(One) One->SetCustomPrimitiveDataFloat(8,float((Z+High)*100.)); };
    // Something solid, given in the frame of its toy (all of those stand square to the world).
    const auto Solid=[&](const W::Frame& F,double X0,double X1,double Y0,double Y1,double Top,double Low=-1.e9,bool bDeck=false) {
        const FVector A=In(F,X0,Y0),B=In(F,X1,Y1); Block One{(A.X+B.X)*.5,(A.Y+B.Y)*.5,FMath::Abs(A.X-B.X)*.5,FMath::Abs(A.Y-B.Y)*.5,Z+Top}; if(Low>-1.e8) One.low=Z+Low; One.deck=bDeck; Walls.push_back(One); return int(Walls.size())-1;
    };
    // A floor under it: that keeps the land below the model and the grass out of it.
    const auto Floor=[&](const W::Frame& F,double X0,double X1,double Y0,double Y1) { const FVector A=In(F,X0,Y0),B=In(F,X1,Y1); Put(Box,0x8c7d5e,{(A.X+B.X)*.5,(A.Y+B.Y)*.5,Z-.10},{FMath::Abs(A.X-B.X),FMath::Abs(A.Y-B.Y),.18}); };
    const auto Path=[&](double X0,double Y0,double X1,double Y1,double Wide) { const FVector2D Way(X1-X0,Y1-Y0); Put(Box,0x8c7d5e,{(X0+X1)*.5,(Y0+Y1)*.5,Z-.10},{Way.Size()+Wide*.25,Wide,.18},FRotator(0.,FMath::RadiansToDegrees(FMath::Atan2(Way.Y,Way.X)),0.)); };
    // A row of pale stones along an edge: the side of a floor is a hand high and dark, and that looked like a loose plank on the grass.
    const auto Kerb=[&](const FVector2D& A,const FVector2D& B) {
        const FVector2D Way=B-A; const int Count=FMath::Max(1,FMath::RoundToInt(Way.Size()/1.1)); const double Long=Way.Size()/Count,Turn=FMath::RadiansToDegrees(FMath::Atan2(Way.Y,Way.X));
        for(int i=0;i<Count;i++) { const FVector2D At=A+Way*((i+.5)/Count); Put(Box,i%2?0xe9dfc6:0xded2b6,{At.X,At.Y,Z-.145},{Long-.018,.21,.32},FRotator(0.,Turn,0.)); }
    };
    const auto Rim=[&](const W::Frame& F,double X0,double X1,double Y0,double Y1) { const FVector2D C[4]={FVector2D(In(F,X0,Y0)),FVector2D(In(F,X1,Y0)),FVector2D(In(F,X1,Y1)),FVector2D(In(F,X0,Y1))}; for(int i=0;i<4;i++) Kerb(C[i],C[(i+1)%4]); };
    const auto Glow=[&](const FVector& At,const FLinearColor& Tint,float Power,float Wide,int Beat=0) { Pawn->Galas.Add({At,Tint,Power,Wide,Beat}); };
    const FLinearColor Warm(1.f,.70f,.40f),Pink(1.f,.38f,.55f),Mint(.35f,1.f,.75f),Sky(.4f,.75f,1.f);

    // ---- The paths and the gate: from the road between the two giant pins, and from the star in the middle to every toy.
    const W::Frame World{at::KX(-712.),at::KY(88.),0.}; Stand(TEXT("Square"),World);
    static const double Ways[][5]={{at::KX(-689.),at::KY(62.),at::KX(-694.5),at::KY(62.4),3.1},{at::KX(-694.5),at::KY(62.4),at::KX(-700.),at::KY(62.9),3.1},{at::KX(-700.),at::KY(62.9),at::KX(-705.5),at::KY(62.6),3.1},{at::KX(-705.5),at::KY(62.6),at::KX(-710.4),at::KY(60.1),3.1},{at::KX(-704.),at::KY(63.),at::KX(-704.8),at::KY(68.6),2.9},{at::KX(-704.8),at::KY(68.6),at::KX(-706.1),at::KY(74.),2.9},{at::KX(-706.1),at::KY(74.),at::KX(-708.1),at::KY(79.3),2.9},{at::KX(-708.1),at::KY(79.3),at::KX(-709.),at::KY(84.8),2.9},{at::KX(-709.),at::KY(84.8),at::KX(-708.),at::KY(90.3),2.9},{at::KX(-708.),at::KY(90.3),at::KX(-706.5),at::KY(95.7),2.9},{at::KX(-706.5),at::KY(95.7),at::KX(-705.6),at::KY(101.2),2.9},{at::KX(-705.6),at::KY(101.2),at::KX(-705.1),at::KY(106.8),2.9},{at::KX(-705.1),at::KY(106.8),at::KX(-704.6),at::KY(112.4),2.9},{at::KX(-704.6),at::KY(112.4),at::KX(-704.),at::KY(118.),2.9},{at::KX(-703.5),at::KY(63.5),at::KX(-701.),at::KY(68.),2.3},{at::KX(-701.),at::KY(68.),at::KX(-700.),at::KY(73.),2.3},{at::KX(-709.),at::KY(84.),at::KX(-717.),at::KY(84.),2.3},{at::KX(-706.),at::KY(98.),at::KX(-710.2),at::KY(98.7),2.3},{at::KX(-710.2),at::KY(98.7),at::KX(-714.),at::KY(100.6),2.3},{at::KX(-706.5),at::KY(98.5),at::KX(-708.9),at::KY(103.6),2.3},{at::KX(-708.9),at::KY(103.6),at::KX(-712.1),at::KY(108.1),2.3},{at::KX(-712.1),at::KY(108.1),at::KX(-716.9),at::KY(111.),2.3},{at::KX(-716.9),at::KY(111.),at::KX(-722.),at::KY(113.4),2.3},{at::KX(-724.6),at::KY(115.8),at::KX(-727.9),at::KY(119.7),2.1},{at::KX(-727.9),at::KY(119.7),at::KX(-728.),at::KY(125.1),2.1},{at::KX(-728.),at::KY(125.1),at::KX(-728.),at::KY(130.4),2.1},{at::KX(-728.),at::KY(130.4),at::KX(-727.9),at::KY(135.7),2.1},{at::KX(-727.9),at::KY(135.7),at::KX(-727.2),at::KY(141.),2.1}};      // the same lines as ground() in Tools/spel/build.py: the slabs lie just inside the paving of the model
    for(const auto& Q:Ways) Path(Q[0],Q[1],Q[2],Q[3],Q[4]);
    Put(Box,0x8c7d5e,{at::KX(-704.),at::KY(63.),Z-.10},{4.8,4.8,.18});
    const W::Frame Gate{at::KX(-690.6),at::KY(62.05),PI}; Stand(TEXT("Gate"),Gate,0.,0.,Grass-Z);
    for(double S:{-1.,1.}) { Solid(Gate,-.80,.80,S*3.4-.80,S*3.4+.80,4.4); Solid(Gate,-.35,.35,S*3.4-.35,S*3.4+.35,4.6); Glow(In(Gate,-1.9,S*2.2,3.4),Warm,240.f,15.f); }

    // ---- The giant pins.
    {
        const W::Frame F=W::Stands(W::Reus); pins::Alley Big; Big.high=3.; Big.run=34.; Big.half=4.2; Big.ballR=1.1; const double End=Big.End();
        Stand(TEXT("Lane"),F); Floor(F,-9.6,End+1.3,-5.2,5.2); Rim(F,-9.6,End+1.3,-5.2,5.2); Floor(F,-.4,End-1.6,5.2,6.9);
        static const TCHAR* Faces[]={TEXT("PinA"),TEXT("PinB"),TEXT("PinC")};
        for(int k=0;k<3;k++) Toys.Faces[k]=TStrongObjectPtr<UStaticMesh>(KitMesh(Kit,Faces[k]));
        for(int i=0;i<pins::Alley::Count;i++) { const pins::V H=Big.Home(i); Toys.Pins[0].Add(Mover(TEXT("PinA"),F,H.x,H.y,0.)); }
        Toys.Ball=Mover(TEXT("Ball"),F,0.,0.,Big.ballR); Stand(TEXT("Cradle"),F); Toys.Handle=Mover(TEXT("Handle"),F,-.3,0.,.95);
        for(auto*& One:Toys.Rubber) One=Mover(TEXT("Rubber"),F,0.,0.,1.,false,200.f);
        // As long as they stand they are as solid as they look: ten walls in a row, let down for the throw by IslandSpelWeideShow.cpp.
        Toys.PinWalls=int(Walls.size()); for(int i=0;i<pins::Alley::Count;i++) { const pins::V H=Big.Home(i); Solid(F,H.x-.40,H.x+.40,H.y-.40,H.y+.40,2.75); }
        Toys.BallWall=Solid(F,-1.05,1.05,-1.05,1.05,2.1);
        for(double S:{-1.,1.}) {
            Solid(F,.32,1.35,S*2.85-.42,S*2.85+.42,3.3); Solid(F,1.2,Big.run+12.2,S*4.6-.42,S*4.6+.42,.78);
            Solid(F,Big.run-2.95,End+1.45,S*5.35-.34,S*5.35+.34,5.9);
            for(double X:{8.,17.,26.}) Solid(F,X-.12,X+.12,S*5.25-.14,S*5.25+.14,2.6);
            for(double X:{4.,14.,24.}) Glow(In(F,X,S*3.6,3.7),S<0.?Pink:Sky,190.f,15.f);
        }
        Solid(F,End+1.05,End+1.35,-5.4,5.4,5.9); Solid(F,Big.run-3.4,End+1.5,-5.7,5.7,7.1,5.5);
        Glow(In(F,Big.run-.5,0.,4.7),Warm,330.f,17.f); Glow(In(F,End-3.,0.,4.7),FLinearColor(.75f,.5f,1.f),260.f,15.f);      // white pins: a little is enough
    }

    // ---- The board.
    {
        const W::Frame F=W::Stands(W::Wip); Stand(TEXT("BoardFoot"),F); Toys.Board=Mover(TEXT("Board"),F,0.,0.,.5*(W::WipLow+W::WipHigh)-.145);
        Floor(F,-4.2,4.2,-2.8,2.8); Floor(F,-2.8,2.8,-4.2,4.2); Solid(F,-.62,.62,-.80,.80,.72);
        for(double S:{-1.,1.}) Glow(In(F,S*4.4,-4.4,3.1),S<0.?Pink:Mint,260.f,15.f);
    }

    // ---- The tub.
    {
        const W::Frame F=W::Stands(W::Plons); constexpr double X=W::PlonsFar; Swept(Stand(TEXT("Tub"),F),.5); Floor(F,-1.2,1.6,-1.8,1.8); Floor(F,X-2.2,X+3.,-4.4,4.4); Rim(F,X-2.2,X+3.,-4.4,4.4);
        Toys.Plank=Mover(TEXT("Plank"),F,X+.72,0.,1.505); Toys.Disc=Mover(TEXT("Disc"),F,X-.2,W::DiscY,W::DiscZ); Toys.Thrown=Mover(TEXT("Throwball"),F,.75,.75,1.1,true,160.f); Toys.Squirt=Mover(TEXT("Squirt"),F,X,0.,2.,false,160.f);
        static const TCHAR* Hats[]={TEXT("HatDuck"),TEXT("HatStarfish"),TEXT("HatOctopus"),TEXT("HatBucket"),TEXT("HatWeed"),TEXT("HatFish"),TEXT("HatCrab"),TEXT("HatMud"),TEXT("HatMud")};      // the mud twice: they both fall in
        for(const TCHAR* Name:Hats) { auto* One=Mover(Name,F,X,0.,2.); if(One) One->SetVisibility(false); Toys.Hats.Add(One); }
        Toys.Water=Mover(TEXT("Pool"),F,X,0.,1.12,false);
        Solid(F,X-1.45,X+1.45,-1.1,1.1,1.46); Solid(F,X-1.1,X+1.1,-1.45,1.45,1.46); Solid(F,X+2.52,X+2.74,-4.25,4.25,4.5); Solid(F,X+1.45,X+2.5,-.5,.5,.9); Solid(F,.45,1.05,-1.25,1.25,.84);
        // High: lower down they shine back from the wall as white spots on the cow and the clown.
        for(double S:{-1.,1.}) Glow(In(F,X-1.7,S*3.4,5.2),S<0.?Sky:Warm,240.f,14.f);
    }

    // ---- The rope over the mud.
    {
        const W::Frame F=W::Stands(W::Trek); Swept(Stand(TEXT("Mud"),F),.235);          // on the beams, not on the mud
        Floor(F,-8.2,8.2,-1.2,1.2); Floor(F,-2.3,2.3,-2.3,2.3);
        Toys.Knot=Mover(TEXT("Knot"),F,0.,0.,.85); Toys.Rope=KitRow(Kit,TEXT("Rope"),0.f); if(Toys.Rope) { Toys.Rope->SetCustomPrimitiveDataFloat(7,0.f); Toys.Rope->bAffectDistanceFieldLighting=false; Toys.Rope->SetAffectDynamicIndirectLighting(false); }
        for(int k=0;k<2;k++) Toys.Pails[k]=Mover(TEXT("Pail"),F,k?1.35:-1.35,0.,3.5);
        for(double S:{-1.,1.}) for(double T:{-1.,1.}) Solid(F,S*1.35-.13,S*1.35+.13,T*2.2-.18,T*2.2+.18,3.7);
        Glow(In(F,0.,-3.2,3.4),Warm,320.f,15.f); Glow(In(F,0.,3.4,3.4),Mint,240.f,14.f);
    }

    // ---- The swing with stiff arms, the hay and the cushion.
    {
        const W::Frame F=W::Stands(W::Zwaai); Stand(TEXT("SwingFrame"),F); Swept(Stand(TEXT("Hay"),F),1.7); Toys.Swing=Mover(TEXT("SwingArm"),F,0.,0.,W::ZwaaiTop); Toys.Cushion=Mover(TEXT("Cushion"),F,12.6,0.,0.); for(const TCHAR* Name:{TEXT("HatHay"),TEXT("HatHen")}) { auto* One=Mover(Name,F,0.,0.,2.); if(One) One->SetVisibility(false); Toys.Hats.Add(One); }
        Floor(F,-3.4,3.2,-2.4,2.4); Floor(F,3.2,18.3,-2.4,2.4); Rim(F,-3.4,18.3,-2.4,2.4); for(double X:{-1.75,1.75}) for(double Y:{-1.95,1.95}) Solid(F,X-.26,X+.26,Y-.26,Y+.26,2.2);
        Solid(F,6.6,10.4,-1.7,1.7,.9,-1.e9,true); Solid(F,11.3,13.9,-1.4,1.4,.8,-1.e9,true); Solid(F,15.,17.6,-1.6,1.6,.7,-1.e9,true); Solid(F,5.7,6.7,2.2,2.8,.52); Solid(F,10.3,11.3,-2.7,-2.1,.52);
        Glow(In(F,0.,-2.4,3.6),Warm,320.f,15.f); Glow(In(F,8.,2.8,3.2),Mint,260.f,15.f); Glow(In(F,13.,-2.6,3.2),Pink,300.f,15.f);
    }

    // ---- The cow for two: two lanes of felt, bales, a puddle, the barns they come out of and the heap they end in.
    {
        const W::Frame F=W::Stands(W::Koe); Swept(Stand(TEXT("Koebaan"),F),1.25); Floor(F,-2.7,35.2,-4.4,1.6); Rim(F,-2.7,35.2,-4.4,1.6);
        Toys.Suit[0]=Mover(TEXT("CowHead"),F,.47,0.,.57); Toys.Suit[1]=Mover(TEXT("CowFront"),F,0.,0.,-.27); Toys.Suit[2]=Mover(TEXT("CowMid"),F,-.88,0.,.27); Toys.Suit[3]=Mover(TEXT("CowRear"),F,-W::CowLong,0.,-.27); Toys.Suit[4]=Mover(TEXT("Sheep"),F,-.5,-2.6,-.25); Toys.Suit[5]=Mover(TEXT("Flop"),F,-2.,.4,.04,true,120.f); if(Toys.Suit[5]) Toys.Suit[5]->SetVisibility(false);
        Solid(F,-2.6,-2.12,.70,1.35,2.6); Solid(F,-2.6,-2.12,-1.98,-.70,2.4); Solid(F,-2.6,-2.12,-3.9,-3.28,2.2); Solid(F,-2.6,-2.36,-3.9,1.35,1.7); Solid(F,-1.65,30.65,-4.30,-4.20,1.05);
        for(int i=0;i<W::Hurdles;i++) { Solid(F,W::Hurdle(i)-.24,W::Hurdle(i)+.24,-1.,1.,.44,-1.e9,true); Solid(F,W::Hurdle(i)-.24,W::Hurdle(i)+.24,-3.55,-1.65,.36,-1.e9,true); }
        Solid(F,31.4,34.5,-1.2,1.2,.75,-1.e9,true); Solid(F,31.4,33.9,-3.7,-2.,.55,-1.e9,true);
        Glow(In(F,-1.6,0.,2.6),Warm,300.f,14.f); for(int i=0;i<4;i++) Glow(In(F,5.+8.*i,-3.9,2.9),i%2?Pink:Mint,240.f,15.f); Glow(In(F,32.5,-.8,3.2),Warm,340.f,15.f);
    }

    // ---- The little hall with two lanes.
    {
        const W::Frame F=W::Stands(W::Baan,1); pins::Alley Small; const double End=11.+4.3*Small.high; Small.run=11.; constexpr double Y0=-1.9-1.45,Y1=1.45;
        Swept(Stand(TEXT("Hall"),F),2.85); Floor(F,-4.4,End+1.4,Y0-.1,Y1+.1); Rim(F,-4.4,End+1.4,Y0-.1,Y1+.1);
        for(int l=0;l<2;l++) { const W::Frame Q=W::Stands(W::Baan,1+l); for(int i=0;i<pins::Alley::Count;i++) { const pins::V H=Small.Home(i); auto* One=Mover(TEXT("PinA"),Q,H.x,H.y,0.,true,120.f); if(One) One->SetRelativeScale3D(FVector(Small.high/3.)); Toys.Pins[1+l].Add(One); } Toys.Small[l]=Mover(l?TEXT("SmallBallB"):TEXT("SmallBallA"),Q,-.4,.3,Small.ballR,true,120.f); }
        for(double X:{-4.1,1.6,6.2}) for(double Y:{Y0+.1,Y1-.1}) Solid(F,X-.12,X+.12,Y-.12,Y+.12,2.95);
        for(double Y:{Y0+.12,Y1-.12}) { Solid(F,-3.2,10.4,Y-.09,Y+.09,.68); Solid(F,10.4,End+1.35,Y-.12,Y+.12,2.9); }
        Solid(F,End+1.15,End+1.4,Y0,Y1,2.95); Solid(F,-4.6,End+1.45,Y0-.3,Y1+.3,4.05,2.86); Solid(F,-1.3,-.3,-.95-.24,-.95+.24,.62);
        Glow(In(F,-2.,-.95,2.6),Warm,62.f,11.f); Glow(In(F,4.,-.95,2.6),Pink,52.f,11.f); Glow(In(F,9.6,-.95,2.4),Warm,62.f,10.f);
    }

    // ---- Something to sit on, tubs with flowers, and trees behind it all.
    auto* Seats=KitRow(TEXT("Park"),TEXT("Bench"),260.f); auto* Pots=KitRow(TEXT("Park"),TEXT("Planter"),260.f);
    const auto Bench=[&](double X,double Y,double Turn) { if(Seats) Seats->AddInstance(FTransform(FRotator(0.,Turn,0.),FVector(X,Y,Grass)*100.),false); const bool bAcross=FMath::Abs(FMath::Abs(Turn)-90.)<1.; Walls.push_back({X,Y,bAcross?1.:.32,bAcross?.32:1.,Z+.85}); };
    const auto Pot=[&](double X,double Y) { if(Pots) Pots->AddInstance(FTransform(FRotator(0.,X*37.,0.),FVector(X,Y,Grass)*100.),false); Walls.push_back({X,Y,.8,.8,Z+.75}); };
    Bench(at::KX(-707.6),at::KY(65.8),0.); Bench(at::KX(-722.),at::KY(90.6),-90.); Bench(at::KX(-711.4),at::KY(110.),-90.); Bench(at::KX(-715.6),at::KY(124.),180.); Bench(at::KX(-696.3),at::KY(122.),180.); Bench(at::KX(-696.3),at::KY(134.),180.); Bench(at::KX(-696.3),at::KY(146.),180.);
    Pot(at::KX(-700.4),at::KY(59.8)); Pot(at::KX(-708.9),at::KY(64.9)); Pot(at::KX(-708.9),at::KY(55.6)); Pot(at::KX(-693.2),at::KY(57.4)); Pot(at::KX(-693.2),at::KY(66.8)); Pot(at::KX(-698.4),at::KY(116.4)); Pot(at::KX(-711.6),at::KY(116.4));
    bPlanting=true;
    static const double Trees[][3]={{at::KX(-732.),at::KY(67.),6.8},{at::KX(-732.),at::KY(72.),7.4},{at::KX(-732.5),at::KY(95.),6.4},{at::KX(-731.5),at::KY(108.),7.},{at::KX(-736.5),at::KY(139.),6.6},{at::KX(-717.),at::KY(147.5),7.4},{at::KX(-737.),at::KY(152.),6.8},{at::KX(-736.),at::KY(167.),7.2},{at::KX(-716.6),at::KY(163.),6.6},{at::KX(-694.),at::KY(158.),6.4},{at::KX(-693.6),at::KY(170.),7.},{at::KX(-692.8),at::KY(100.),6.2},{at::KX(-693.4),at::KY(110.),6.6}};
    for(const auto& Q:Trees) Tree(Q[0],Q[1],Q[2]);
    bPlanting=false;
    for(auto* Row:{Seats,Pots}) if(Row) Row->MarkRenderStateDirty();
    Random=Kept;
}

// Whoever watches: on the benches, and along the giant lane, where they jump when the pins go over.
void FIslandBuilder::SpeelweiPeople()
{
    constexpr double Z=3.03; int n=0;
    const auto One=[&](EFigure Who,double X,double Y,double Turn) { Pawn->AddFolk(Who,n*11+5,X,Y,Z,Turn,0.,n%3==0); n++; };
    One(EFigure::Seated,at::KX(-722.),at::KY(90.6),-90.); One(EFigure::Seated,at::KX(-711.4),at::KY(110.),-90.); One(EFigure::Seated,at::KX(-696.3),at::KY(134.),180.);
    for(int i=0;i<6;i++) One(i%2?EFigure::Town:EFigure::Kids,at::KX(-697.7)-.3*(i%3),at::KY(127.)+i*4.1,184.-i*2.);
    for(int i=0;i<3;i++) One(i%2?EFigure::Town:EFigure::Kids,at::KX(-727.6)+.4*i,at::KY(86.2)+i*1.3,-20.);
    One(EFigure::Kids,at::KX(-705.6),at::KY(76.4),60.); One(EFigure::Town,at::KX(-706.4),at::KY(77.6),55.); One(EFigure::Kids,at::KX(-708.6),at::KY(58.),170.); One(EFigure::Town,at::KX(-713.),at::KY(107.),-90.);
}
