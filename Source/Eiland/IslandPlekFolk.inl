// Who lives and works in the great buildings (IslandPlek.inl). Part of IslandWorld.cpp.
// The people on the grass: the goalkeeper of the east goal, who is led by IslandKeeper.cpp, two coaches and some photographers.
void FIslandBuilder::PlekFolk()
{
    StadiumFolk();                                                   // the square of the stadium (IslandStadionBouw.inl)
    using IslandTown::EDo;
    const double Z=Ground+.16;
    const auto Stand=[&](EFigure Set,int Nth,double X,double Y,double Heading,EDo Act) {
        const int Index=Pawn->AddFolk(Set,Nth,X,Y,Z,Heading,0.,true);
        Pawn->Folk[Index].bDeck=true;
        return &Pawn->Busy(Index,int(Act));
    };
    // The match brings its own goalkeepers (IslandStadionShow.cpp); without it the old one is there.
    auto* One=Stand(EFigure::Town,3,Pawn->Game.stadion.open?PitchX+59.4:PitchX+51.6,Pawn->Game.stadion.open?-15.:0.,180.,EDo::Stand);
    if(!Pawn->Game.stadion.open) One->Mate=FPlekShow::Keeper;
    One->Holds=255;
    // Not somebody from the street: the runner in orange and shorts, who stands out against all that black and white.
    for(int i=0;i<int(UE_ARRAY_COUNT(IslandTown::People));i++) if(FCString::Strstr(IslandTown::People[i].Mesh,TEXT("town_luuk")) && One->Person>=0) {
        One->Person=int16(i); One->Size=1.f; One->Luck=0.56895;       // (his lot in the dye of M_Hero: the orange shirt and the dark blue shorts)
        Pawn->Recast(int(One-Pawn->Folk.GetData()));
    }
    Stand(EFigure::Town,12,PitchX-4.4,-37.8,90.,EDo::Hips); Stand(EFigure::Town,27,PitchX+4.8,-37.6,90.,EDo::Stand);
    Stand(EFigure::Town,31,PitchX+58.6,12.4,200.,EDo::Stand); Stand(EFigure::Town,44,PitchX+58.8,-13.2,160.,EDo::Stand); Stand(EFigure::Kids,5,PitchX+57.4,15.4,200.,EDo::Stand);
    Stand(EFigure::Kids,8,PitchX-2.,37.4,-90.,EDo::Stand); Stand(EFigure::Kids,11,PitchX+22.,37.6,-90.,EDo::Stand);
    // The castle: sellers and buyers at the market, children who wave at the gate, and the court in the hall.
    const auto Here=[&](EFigure Set,int Nth,double X,double Y,double Up,double Heading,EDo Act) {
        const int Index=Pawn->AddFolk(Set,Nth,CastleX+X,CastleY+Y,CastleZ+Up,Heading,0.,true);
        Pawn->Folk[Index].bDeck=true;
        return &Pawn->Busy(Index,int(Act));
    };
    const EFigure Big=EFigure::Town, Small=EFigure::Kids;
    int n=60;
    for(const double Y:{-22.,-14.6,-7.2}) { Here(Big,n++,27.9,Y+.3,.06,180.,EDo::Talk); Here(n%2?Big:Small,n+3,24.1,Y-.6,.06,0.,EDo::Point); Here(n%2?Small:Big,n+9,24.2,Y+.6,.06,4.,EDo::Eat); }
    Here(Big,n++,10.0,-28.5,.06,90.,EDo::Talk); Here(Small,n++,9.4,-24.6,.06,-90.,EDo::Hop); Here(Big,n++,10.8,-24.5,.06,-95.,EDo::Stand);
    Here(Small,n++,-5.0,-29.6,.06,-80.,EDo::Wave); Here(Small,n++,5.0,-29.6,.06,-100.,EDo::Wave);
    Here(Small,n++,-16.6,-8.2,.06,-40.,EDo::Hop); Here(Big,n++,-16.9,-10.4,.06,5.,EDo::Stand);
    for(const double S:{-1.,1.}) { Here(Big,n++,S*2.5,9.6,.45,S>0.?180.:0.,EDo::Clap); Here(n%2?Small:Big,n+5,S*2.6,12.8,.45,S>0.?170.:10.,EDo::Cheer); Here(Big,n++,S*2.5,16.2,.45,S>0.?165.:15.,EDo::Clap); }
}
