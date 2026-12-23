// What hangs in the air in the cold half. Included by IslandDrift.cpp. The rows are drawn with one instanced row a model.
constexpr Sort NoordDrift[]={
    // Blossom comes down all day, and more in a gust. It stays lying on his car.
    {.biome=shape::Biome::Flowers,.model="leaves_val_bloesem",.many=120.,.fall=.55,.sway=.55,.low=2.2,.high=6.,.shade=.75,.sticks=true},
    // Larch needles like gold dust, and in the old wood now and then a leaf.
    {.biome=shape::Biome::Pine,.model="leaves_val_lariks",.many=55.,.fall=.7,.sway=.22,.low=4.,.high=14.,.shade=.8,.sticks=true},
    {.biome=shape::Biome::Wood,.model="leaves_val_blad",.many=26.,.fall=.75,.sway=.7,.when=When::Dry,.low=4.,.high=12.,.shade=1.,.sticks=true},
    {.biome=shape::Biome::Giants,.model="leaves_val_lariks",.many=22.,.fall=.55,.sway=.25,.low=4.,.high=18.,.shade=.7,.sticks=true},
    // Seeds with a parachute over the meadow, cotton over the tundra.
    {.biome=shape::Biome::Meadow,.model="leaves_val_zaad",.many=30.,.fall=.06,.sway=.8,.from=9.,.to=20.,.when=When::Dry,.low=.5,.high=3.5,.shade=-.7},
    {.biome=shape::Biome::Steppe,.model="leaves_val_zaad",.many=34.,.fall=.05,.sway=.6,.from=8.,.to=20.5,.when=When::Dry,.low=.4,.high=2.5},
    {.biome=shape::Biome::Tundra,.model="leaves_val_zaad",.many=26.,.fall=.05,.sway=.5,.when=When::Dry,.low=.3,.high=1.8},
    // Loose snow that runs over the ground in a gust.
    {.biome=shape::Biome::Snow,.model="leaves_val_sneeuw",.many=60.,.fall=.9,.sway=.12,.when=When::Gust,.go=Go::Blow,.low=.05,.high=.7},
    // Lamps of the evening.
    {.biome=shape::Biome::Meadow,.model="mushroom_vuurvlieg",.many=34.,.sway=1.1,.from=20.5,.to=2.5,.when=When::Dry,.go=Go::Hover,.low=.3,.high=1.9,.glow=true},
    {.biome=shape::Biome::Wood,.model="mushroom_vuurvlieg",.many=40.,.sway=1.0,.from=20.5,.to=3.,.when=When::Dry,.go=Go::Hover,.low=.3,.high=2.6,.glow=true},
    {.biome=shape::Biome::Flowers,.model="mushroom_vuurvlieg",.many=30.,.sway=1.0,.from=20.5,.to=3.,.when=When::Dry,.go=Go::Hover,.low=.3,.high=2.6,.glow=true},
    {.biome=shape::Biome::Giants,.model="mushroom_vuurvlieg",.many=46.,.sway=1.3,.from=19.5,.to=5.,.when=When::Dry,.go=Go::Hover,.low=.3,.high=4.5,.glow=true},
    // Dust in the light between the giants: hangs, hardly falls.
    {.biome=shape::Biome::Giants,.model="leaves_val_zaad",.many=24.,.fall=.03,.sway=.4,.from=7.,.to=19.,.when=When::Dry,.go=Go::Hover,.low=.5,.high=5.,.size=.45,.shade=.5},
};
