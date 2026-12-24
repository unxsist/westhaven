// The great lamps: two at the rocket, one at the pier, the airfield, the marina and the oil rig. How they turn is in IslandSchijn.cpp, drawn by
// IslandSchijnShow.cpp; models: Tools/werf/schijn.py. Part of IslandWorld.cpp.

void FIslandBuilder::CloudLamps()
{
    using S=Schijn; auto& G=Pawn->Game; auto& Show=Pawn->WerfShow.Lampen; const TCHAR* const Kit=TEXT("Werf"); const FRandomStream Kept=Random;
    const auto Loose=[&](const TCHAR* Name,const FVector& At,bool bSeen) { auto* One=KitPiece(nullptr,Kit,Name,At,0.); if(One) { One->SetMobility(EComponentMobility::Movable); One->ComponentTags.Add(TEXT("Zacht")); One->SetCustomPrimitiveDataFloat(7,0.f); if(!bSeen) One->SetVisibility(false); } return One; };
    const auto Light=[&](UStaticMeshComponent* One) { if(One) { One->SetCastShadow(false); One->SetAffectDynamicIndirectLighting(false); One->SetAffectDistanceFieldLighting(false); One->SetBoundsScale(1.f); } return One; };
    if(!KitPiece(nullptr,Kit,TEXT("SchijnVoet"),{S::Feet[0].x,S::Feet[0].y,S::Feet[0].z},0.)) { G.werf.schijn.gone=true; Random=Kept; return; }
    S::Stand(G);
    for(int i=0;i<S::Lamps;i++) {
        const auto& F=S::Feet[i]; const FVector Foot(F.x,F.y,F.z),Eye=Foot+FVector(0.,0.,S::Axle); auto& L=Show.Of[i];
        if(i) KitPiece(nullptr,Kit,TEXT("SchijnVoet"),Foot,0.);
        Mark(F.x,F.y,2.1,2.1,0.,3);
        L.Fork=Loose(TEXT("SchijnVork"),Foot,true); L.Head=Loose(TEXT("SchijnKop"),Eye,true); L.Wheel=Loose(TEXT("SchijnWiel"),Eye,true); L.Glass=Loose(TEXT("SchijnGlas"),Eye,false);
        L.Beam=Light(Loose(TEXT("SchijnStraal"),Eye,false)); L.Sky=Light(Loose(TEXT("SchijnBeeld0"),Eye,false)); L.BeamSkin=PlekSkin(L.Beam,TEXT("wolkstraal")); L.SkySkin=PlekSkin(L.Sky,TEXT("wolkbeeld"));
        G.werf.schijn.lamps[size_t(i)].yaw=G.werf.schijn.lamps[size_t(i)].toYaw=F.yaw;
    }
    for(int k=0;k<S::Pictures;k++) Show.Drawing[k]=Light(Loose(*FString::Printf(TEXT("SchijnBeeld%d"),k),{S::Feet[0].x,S::Feet[0].y,-60.},false));
    Show.bReady=Show.Of[0].Head && Show.Of[0].Sky && Show.Drawing[S::Pictures-1];
    Random=Kept;
}
