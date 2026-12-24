// The front doors of the villages, the farm and the mountain huts. Their leaves hang loose and are those of the city: whoever stands at a door rings, it swings
// open and somebody is at home (IslandGevelBel.cpp). Which doors there are comes out of the models (dorp::Vorm). Part of IslandWorld.cpp, after IslandGevel.inl.
void FIslandBuilder::DorpDeuren(const dorp::Huis& H)
{
    TArray<gevel::FBell> Doors;
    for(int i=0;i<H.vorm->nBladen;i++) { const dorp::Blad& B=H.vorm->bladen[i]; Doors.Add({B.x,B.y,B.z,B.yaw,B.wide,B.high,B.r,B.g,B.b,B.kind,B.leaves}); }
    if(!Doors.Num()) return;
    gevel::FShape S{}; S.Bells=Doors.GetData(); S.NumBells=Doors.Num();
    GevelBells(S,FVector2D(H.x,H.y),H.yaw,H.z);
}
