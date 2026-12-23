// The first tables: something that fits for every biome, with the models there are. As soon as natuur-noord or natuur-zuid has a row for a biome, the rows of that biome here are silent.
// Included by IslandBiomes.cpp. The fields: IslandBiomes.h.
constexpr Plant EerstPlants[]={
    // Meadows of the middle: groups of trees, an oak alone, bushes along nothing in particular
    {.biome=Biome::Meadow,.model="tree_oak_a",.many=5.,.small=.6,.big=1.2,.clump=.8,.wide=70.,.kin=11,.high=200.,.road=6.,.trunk=.3,.tall=15.2,.crown=5.,.apart=5.},
    {.biome=Biome::Meadow,.model="tree_lime_a",.many=4.,.small=.5,.big=1.1,.clump=.9,.wide=70.,.kin=11,.high=200.,.road=6.,.trunk=.3,.tall=20.1,.crown=5.,.apart=5.},
    {.biome=Biome::Meadow,.model="tree_oak_d",.many=1.2,.small=.8,.big=1.4,.high=200.,.road=6.,.trunk=.3,.tall=13.4,.crown=5.,.apart=6.},
    {.biome=Biome::Meadow,.model="tree_willow_a",.many=16.,.small=.7,.big=1.2,.high=60.,.damp=1.,.road=5.,.trunk=.3,.tall=11.1,.crown=4.,.apart=5.},
    {.biome=Biome::Meadow,.model="stone_moss_b2",.many=1.2,.small=.4,.big=1.4,.steep=1.2,.trunk=.5,.rock=true,.tilt=.6,.sink=.25},
    // Broad-leaved wood
    {.biome=Biome::Wood,.model="tree_oak_a",.many=26.,.small=.55,.big=1.25,.clump=.45,.wide=120.,.kin=21,.high=260.,.steep=.75,.road=6.,.trunk=.32,.tall=15.2,.crown=5.,.apart=4.4},
    {.biome=Biome::Wood,.model="tree_oak_b",.many=22.,.small=.6,.big=1.2,.clump=.45,.wide=120.,.kin=21,.high=260.,.steep=.75,.road=6.,.trunk=.32,.tall=16.,.crown=5.,.apart=4.4},
    {.biome=Biome::Wood,.model="tree_beech_a",.many=30.,.small=.55,.big=1.25,.clump=.8,.wide=120.,.kin=-21,.high=260.,.steep=.8,.road=6.,.trunk=.3,.tall=18.6,.crown=4.6,.apart=4.2},
    {.biome=Biome::Wood,.model="tree_beech_b",.many=22.,.small=.6,.big=1.2,.clump=.8,.wide=120.,.kin=-21,.high=260.,.steep=.8,.road=6.,.trunk=.3,.tall=16.5,.crown=4.6,.apart=4.2},
    {.biome=Biome::Wood,.model="tree_birch_a",.many=26.,.small=.6,.big=1.2,.clump=.95,.wide=55.,.kin=22,.high=280.,.steep=.8,.road=5.,.trunk=.22,.tall=16.9,.crown=3.,.apart=3.2},
    {.biome=Biome::Wood,.model="tree_maple_a",.many=20.,.small=.7,.big=1.25,.clump=1.,.wide=80.,.kin=23,.high=260.,.steep=.7,.road=6.,.trunk=.28,.tall=13.6,.crown=4.4,.apart=4.4},
    {.biome=Biome::Wood,.model="bush_a",.many=34.,.small=.6,.big=1.3,.clump=.5,.wide=34.,.steep=.8,.road=3.,.tall=2.2,.far=260.f},
    {.biome=Biome::Wood,.model="bush_hydra",.many=6.,.small=.7,.big=1.2,.clump=.8,.wide=40.,.steep=.6,.road=3.,.tall=1.8,.far=260.f},
    {.biome=Biome::Wood,.model="stone_moss_a2",.many=5.,.small=.4,.big=1.9,.steep=1.2,.trunk=.6,.rock=true,.tilt=.6,.sink=.3},
    {.biome=Biome::Wood,.model="stone_trunk_a",.many=1.5,.small=.8,.big=1.2,.steep=.35,.trunk=.4,.rock=true,.tilt=1.,.sink=.1},
    {.biome=Biome::Wood,.model="stone_stump_a",.many=2.,.small=.8,.big=1.2,.steep=.5,.trunk=.4,.rock=true,.sink=.1},
    // Pine wood
    {.biome=Biome::Pine,.model="tree_spruce_a",.many=52.,.small=.5,.big=1.25,.clump=.5,.wide=90.,.kin=31,.high=420.,.steep=.95,.road=5.,.trunk=.3,.tall=22.4,.crown=3.,.apart=3.6},
    {.biome=Biome::Pine,.model="tree_spruce_b",.many=48.,.small=.5,.big=1.2,.clump=.5,.wide=90.,.kin=31,.high=420.,.steep=.95,.road=5.,.trunk=.3,.tall=22.9,.crown=3.,.apart=3.6},
    {.biome=Biome::Pine,.model="tree_spruce_d",.many=34.,.small=.5,.big=1.1,.clump=.4,.wide=50.,.high=460.,.steep=1.,.road=4.,.trunk=.2,.tall=11.,.crown=2.4,.apart=2.8},
    {.biome=Biome::Pine,.model="tree_pine_a",.many=40.,.small=.6,.big=1.2,.clump=1.,.wide=90.,.kin=-31,.high=380.,.steep=.95,.road=5.,.trunk=.3,.tall=19.2,.crown=3.2,.apart=4.},
    {.biome=Biome::Pine,.model="tree_birch_c",.many=9.,.small=.6,.big=1.1,.clump=1.,.wide=40.,.high=300.,.steep=.8,.road=4.,.trunk=.18,.tall=12.5,.crown=2.4,.apart=3.},
    {.biome=Biome::Pine,.model="stone_moss_a4",.many=8.,.small=.5,.big=2.4,.steep=1.3,.trunk=.7,.rock=true,.tilt=.6,.sink=.35},
    {.biome=Biome::Pine,.model="stone_trunk_b",.many=2.,.small=.8,.big=1.2,.steep=.4,.trunk=.4,.rock=true,.tilt=1.,.sink=.1},
    // Snow: low spruces in groves below, stones above
    {.biome=Biome::Snow,.model="tree_spruce_c",.many=40.,.small=.45,.big=1.1,.clump=.95,.wide=80.,.kin=41,.high=290.,.steep=.8,.road=5.,.trunk=.28,.tall=18.5,.crown=2.8,.apart=3.8},
    {.biome=Biome::Snow,.model="tree_spruce_d",.many=34.,.small=.4,.big=1.1,.clump=.9,.wide=80.,.kin=41,.high=360.,.steep=.8,.road=4.,.trunk=.2,.tall=11.,.crown=2.2,.apart=3.},
    {.biome=Biome::Snow,.model="stone_boulder_b",.many=3.,.small=.6,.big=3.,.steep=1.6,.trunk=.7,.rock=true,.tilt=.7,.sink=.35},
    // Red desert
    {.biome=Biome::Desert,.model="cactus_a",.many=2.6,.small=.8,.big=1.7,.clump=.5,.wide=70.,.steep=.35,.road=4.,.trunk=.35,.tall=4.,.apart=5.},
    {.biome=Biome::Desert,.model="cactus_b",.many=2.,.small=.8,.big=1.5,.clump=.5,.wide=70.,.steep=.35,.road=4.,.trunk=.3,.tall=3.,.apart=4.},
    {.biome=Biome::Desert,.model="cactus_c",.many=3.,.small=.8,.big=1.5,.steep=.4,.road=3.,.tall=1.,.far=260.f},
    {.biome=Biome::Desert,.model="agave_a",.many=6.,.small=1.1,.big=2.,.clump=.4,.wide=50.,.steep=.5,.road=3.,.tall=1.,.far=260.f},
    {.biome=Biome::Desert,.model="tumble_a",.many=3.,.small=.8,.big=1.3,.steep=.3,.road=3.,.tall=.9,.far=260.f},
    {.biome=Biome::Desert,.model="tree_bare_a",.many=1.4,.small=.8,.big=1.3,.steep=.4,.road=5.,.trunk=.25,.tall=8.,.apart=5.},
    {.biome=Biome::Desert,.model="stone_redcliff_a",.many=.9,.small=.3,.big=1.3,.steep=1.6,.trunk=1.,.rock=true,.tilt=.4,.sink=.5},
    {.biome=Biome::Desert,.model="stone_boulder_c",.many=3.,.small=.4,.big=1.9,.steep=1.6,.trunk=.6,.rock=true,.tilt=.6,.sink=.3},
    {.biome=Biome::Desert,.model="tree_poplar_a",.many=26.,.small=.6,.big=1.1,.clump=.5,.wide=40.,.damp=1.,.road=5.,.trunk=.26,.tall=21.3,.crown=2.4,.apart=4.},
    // Jungle
    {.biome=Biome::Jungle,.model="tree_apen_a",.many=20.,.small=.7,.big=1.3,.clump=.3,.wide=90.,.steep=1.,.road=6.,.trunk=.4,.tall=24.,.crown=6.,.apart=6.},
    {.biome=Biome::Jungle,.model="tree_apen_b",.many=18.,.small=.7,.big=1.3,.clump=.3,.wide=90.,.steep=1.,.road=6.,.trunk=.4,.tall=20.,.crown=5.,.apart=6.},
    {.biome=Biome::Jungle,.model="tree_varen_a",.many=36.,.small=.7,.big=1.3,.clump=.5,.wide=50.,.steep=1.,.road=4.,.trunk=.2,.tall=6.,.crown=2.4,.apart=3.6},
    {.biome=Biome::Jungle,.model="palm",.many=18.,.small=.9,.big=1.6,.clump=.6,.wide=60.,.steep=.8,.road=4.,.trunk=.25,.tall=9.,.crown=2.4,.apart=4.},
    {.biome=Biome::Jungle,.model="cycad_a",.many=26.,.small=.7,.big=1.4,.clump=.4,.wide=40.,.steep=1.,.road=3.,.tall=1.6,.far=260.f},
    {.biome=Biome::Jungle,.model="fern_reus_a",.many=44.,.small=.7,.big=1.3,.clump=.4,.wide=30.,.steep=1.1,.road=3.,.tall=1.5,.far=260.f},
    {.biome=Biome::Jungle,.model="blad_a",.many=34.,.small=.7,.big=1.3,.clump=.5,.wide=36.,.steep=1.,.road=3.,.tall=1.5,.far=260.f},
    {.biome=Biome::Jungle,.model="stone_moss_a5",.many=5.,.small=.5,.big=2.4,.steep=1.4,.trunk=.7,.rock=true,.tilt=.6,.sink=.35},
    // Marsh
    {.biome=Biome::Swamp,.model="tree_willow_b",.many=16.,.small=.7,.big=1.2,.clump=.7,.wide=70.,.low=.5,.road=5.,.trunk=.3,.tall=12.1,.crown=4.,.apart=5.},
    {.biome=Biome::Swamp,.model="reeds_a",.many=90.,.small=.8,.big=1.4,.clump=.8,.wide=22.,.low=-.4,.high=1.6,.road=2.,.tall=1.8,.far=200.f},
    // Lava: nearly nothing
    {.biome=Biome::Lava,.model="stone_crag_a",.many=.8,.small=.3,.big=1.1,.steep=1.2,.trunk=1.,.rock=true,.tilt=.4,.sink=.5},
    {.biome=Biome::Lava,.model="fern_a",.many=5.,.small=.7,.big=1.2,.clump=.9,.wide=30.,.high=140.,.far=120.f},
    // Heath
    {.biome=Biome::Heath,.model="bush_heath",.many=170.,.small=.7,.big=1.5,.clump=.7,.wide=30.,.steep=.9,.road=1.5,.tall=.6,.far=220.f},
    {.biome=Biome::Heath,.model="tree_pine_b",.many=3.,.small=.4,.big=.9,.clump=.8,.wide=60.,.steep=.7,.road=5.,.trunk=.25,.tall=16.4,.crown=3.,.apart=5.},
    {.biome=Biome::Heath,.model="tree_birch_b",.many=2.,.small=.4,.big=.8,.clump=.6,.wide=60.,.steep=.6,.road=5.,.trunk=.2,.tall=17.3,.crown=2.6,.apart=5.},
    {.biome=Biome::Heath,.model="stone_stone_a",.many=4.,.small=.4,.big=2.,.steep=1.4,.trunk=.6,.rock=true,.tilt=.6,.sink=.3},
    // Blossom
    {.biome=Biome::Flowers,.model="tree_cherry_a",.many=34.,.small=.7,.big=1.3,.clump=.7,.wide=60.,.steep=.6,.road=5.,.trunk=.24,.tall=8.2,.crown=3.4,.apart=4.6},
    {.biome=Biome::Flowers,.model="tree_apple_a",.many=16.,.small=.8,.big=1.3,.clump=.7,.wide=60.,.steep=.6,.road=5.,.trunk=.2,.tall=5.4,.crown=2.4,.apart=4.4},
    {.biome=Biome::Flowers,.model="bush_rhodo",.many=16.,.small=.7,.big=1.4,.clump=.8,.wide=40.,.steep=.7,.road=3.,.tall=1.9,.far=260.f},
    // Grassland, warm and cold
    {.biome=Biome::Savanna,.model="tree_plane_a",.many=1.8,.small=.6,.big=1.2,.clump=.6,.wide=90.,.steep=.5,.road=6.,.trunk=.35,.tall=14.,.crown=5.,.apart=8.},
    {.biome=Biome::Savanna,.model="bush_b",.many=6.,.small=.5,.big=1.1,.clump=.6,.wide=40.,.steep=.6,.road=3.,.tall=1.8,.far=260.f},
    {.biome=Biome::Savanna,.model="stone_boulder_d",.many=1.,.small=.5,.big=2.4,.steep=1.2,.trunk=.7,.rock=true,.tilt=.5,.sink=.35},
    {.biome=Biome::Steppe,.model="tree_poplar_b",.many=1.2,.small=.5,.big=1.,.clump=.9,.wide=60.,.steep=.4,.road=6.,.trunk=.26,.tall=21.6,.crown=2.4,.apart=5.},
    {.biome=Biome::Steppe,.model="bush_b",.many=5.,.small=.4,.big=.9,.clump=.5,.wide=40.,.steep=.6,.road=3.,.tall=1.8,.far=260.f},
    {.biome=Biome::Steppe,.model="stone_boulder_d",.many=2.,.small=.4,.big=2.2,.steep=1.2,.trunk=.7,.rock=true,.tilt=.5,.sink=.35},
    // Giants: until the real ones come, the tallest there are, and the ferns under them
    {.biome=Biome::Giants,.model="tree_spruce_b",.many=34.,.small=1.3,.big=2.2,.clump=.3,.wide=90.,.high=330.,.steep=.9,.road=7.,.trunk=.7,.tall=22.9,.crown=5.,.apart=8.},
    {.biome=Biome::Giants,.model="tree_varen_b",.many=20.,.small=.7,.big=1.2,.clump=.6,.wide=50.,.high=200.,.steep=.8,.road=4.,.trunk=.2,.tall=5.,.crown=2.2,.apart=3.6},
    {.biome=Biome::Giants,.model="fern_reus_b",.many=50.,.small=.6,.big=1.1,.clump=.4,.wide=30.,.steep=1.,.road=3.,.tall=1.4,.far=260.f},
    {.biome=Biome::Giants,.model="stone_moss_b5",.many=10.,.small=.6,.big=2.6,.steep=1.4,.trunk=.7,.rock=true,.tilt=.6,.sink=.35},
    {.biome=Biome::Giants,.model="stone_trunk_a",.many=4.,.small=1.,.big=2.,.steep=.45,.trunk=.6,.rock=true,.tilt=1.,.sink=.1},
    // Palm beach
    {.biome=Biome::Palms,.model="palm",.many=26.,.small=.85,.big=1.6,.clump=.7,.wide=46.,.low=1.4,.steep=.4,.road=4.,.trunk=.22,.tall=9.,.crown=2.4,.apart=4.},
    {.biome=Biome::Palms,.model="bush_hibis",.many=8.,.small=.6,.big=1.2,.clump=.8,.wide=36.,.low=2.,.steep=.5,.road=3.,.tall=1.8,.far=260.f},
    {.biome=Biome::Palms,.model="stone_coast_a",.many=.8,.small=.4,.big=1.6,.low=.3,.steep=1.,.trunk=.7,.rock=true,.tilt=.5,.sink=.35},
    // Tundra
    {.biome=Biome::Tundra,.model="bush_heath",.many=60.,.small=.5,.big=1.,.clump=.7,.wide=26.,.steep=.9,.road=1.5,.tall=.6,.far=220.f},
    {.biome=Biome::Tundra,.model="tree_spruce_d",.many=2.,.small=.3,.big=.7,.clump=.9,.wide=60.,.high=200.,.steep=.6,.road=4.,.trunk=.18,.tall=11.,.crown=2.,.apart=3.},
    {.biome=Biome::Tundra,.model="stone_stone_b",.many=7.,.small=.4,.big=2.4,.steep=1.6,.trunk=.7,.rock=true,.tilt=.6,.sink=.35},
};
constexpr Low EerstLows[]={
    {.biome=Biome::Meadow,.model="grass_lush_a",.share=.9,.high=300.},{.biome=Biome::Meadow,.model="flowers_mix",.share=.12,.turn=1,.clump=.7,.wide=24.},{.biome=Biome::Meadow,.model="flowers_daisy",.share=.10,.turn=1,.clump=.7,.wide=30.},
    {.biome=Biome::Wood,.model="grass_short_a",.share=.4},{.biome=Biome::Wood,.model="fern_a",.share=.3,.clump=.6,.shade=.7},{.biome=Biome::Wood,.model="leaves_flat",.share=.25,.turn=1,.shade=1.},{.biome=Biome::Wood,.model="mushroom_brown",.share=.03,.turn=2,.shade=1.},
    {.biome=Biome::Pine,.model="fern_b",.share=.35,.clump=.6},{.biome=Biome::Pine,.model="grass_short_b",.share=.3},{.biome=Biome::Pine,.model="needles_flat",.share=.3,.turn=1,.shade=1.},{.biome=Biome::Pine,.model="mushroom_red",.share=.03,.turn=2,.shade=1.},
    {.biome=Biome::Snow,.model="tuft_a",.share=.05,.high=200.},
    {.biome=Biome::Desert,.model="grass_dry_a",.share=.16,.clump=.7},{.biome=Biome::Desert,.model="grass_lush_b",.share=.7,.damp=1.},
    {.biome=Biome::Jungle,.model="fern_a",.share=.5},{.biome=Biome::Jungle,.model="blad_b",.share=.3},{.biome=Biome::Jungle,.model="paardestaart_a",.share=.1,.turn=1},
    {.biome=Biome::Swamp,.model="grass_tall_a",.share=.7,.low=.4},{.biome=Biome::Swamp,.model="reeds_a",.share=.2,.turn=1,.low=.2},
    {.biome=Biome::Lava,.model="tuft_b",.share=.05,.high=160.},
    {.biome=Biome::Heath,.model="grass_dune_a",.share=.5},{.biome=Biome::Heath,.model="flowers_lupin",.share=.04,.turn=1,.clump=.8},
    {.biome=Biome::Flowers,.model="grass_lush_c",.share=.6},{.biome=Biome::Flowers,.model="flowers_lupin",.share=.22,.turn=1,.clump=.6},{.biome=Biome::Flowers,.model="flowers_poppy",.share=.2,.turn=1,.clump=.6},
    {.biome=Biome::Savanna,.model="grass_tall_b",.share=.8,.low=2.},{.biome=Biome::Steppe,.model="grass_dry_a",.share=.8,.low=2.},
    {.biome=Biome::Giants,.model="fern_a",.share=.55},{.biome=Biome::Giants,.model="needles_flat",.share=.3,.turn=1},{.biome=Biome::Giants,.model="mushroom_brown",.share=.05,.turn=2},
    {.biome=Biome::Palms,.model="grass_dune_b",.share=.3,.clump=.6,.low=1.8},
    {.biome=Biome::Tundra,.model="grass_dry_a",.share=.4,.clump=.4},{.biome=Biome::Tundra,.model="tuft_a",.share=.1,.turn=1},
};
constexpr Soil EerstSoils[]={
    {.biome=Biome::Meadow,.floor=1,.patch=2,.patches=.35,.wild=.6},{.biome=Biome::Wood,.floor=1,.patch=6,.patches=.45,.shade=6,.wild=.4},{.biome=Biome::Pine,.floor=3,.patch=5,.patches=.5,.shade=5,.grass={.80f,.90f,.80f},.wild=.4},
    {.biome=Biome::Snow,.floor=3,.patch=7,.patches=.5,.shade=5,.grass={.8f,.86f,.86f},.wild=.2,.snow=-75.},{.biome=Biome::Desert,.floor=13,.patch=13,.patches=.3,.shade=13,.wet=1,.earth=13,.rock=14,.rock2=14,.sand=13,.wild=.4},
    {.biome=Biome::Jungle,.floor=3,.patch=6,.patches=.4,.shade=6,.grass={.72f,1.02f,.62f},.wild=.8},{.biome=Biome::Swamp,.floor=3,.patch=4,.patches=.5,.shade=4,.wet=4,.grass={.8f,.9f,.6f},.wild=.8},
    {.biome=Biome::Lava,.floor=15,.patch=15,.patches=.2,.shade=15,.wet=15,.earth=15,.rock=15,.rock2=11,.sand=15,.wild=.1,.snow=900.},{.biome=Biome::Heath,.floor=2,.patch=3,.patches=.5,.grass={1.02f,.94f,.82f},.wild=.5},
    {.biome=Biome::Flowers,.floor=1,.patch=0,.patches=.4,.grass={.95f,1.08f,.8f},.wild=.5},{.biome=Biome::Town,.floor=0,.patch=1,.patches=.2,.wild=.1},{.biome=Biome::Savanna,.floor=2,.patch=4,.patches=.4,.grass={1.18f,1.02f,.62f},.wild=.9,.snow=900.},
    {.biome=Biome::Giants,.floor=3,.patch=5,.patches=.4,.shade=5,.grass={.72f,.92f,.66f},.wild=.6},{.biome=Biome::Palms,.floor=9,.patch=8,.patches=.4,.shade=9,.wet=8,.earth=8,.sand=9,.grass={1.05f,1.05f,.7f},.beach={1.08f,1.06f,1.f},.wild=.4,.snow=900.},
    {.biome=Biome::Tundra,.floor=2,.patch=7,.patches=.5,.shade=3,.grass={.98f,.92f,.72f},.wild=.2,.snow=150.},{.biome=Biome::Steppe,.floor=2,.patch=4,.patches=.35,.grass={1.22f,1.06f,.66f},.wild=.8,.snow=330.},
};
