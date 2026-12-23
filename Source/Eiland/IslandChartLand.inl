// How each kind of country looks from above, for the painter (IslandChart.cpp): the colours of what grows there, stone where it is steep,
// snow, bands in the red rock, and a sea that is told by its depth and by what lies on its bed. Everything is asked of the land
// itself (chart::nature): no place, no edge and no island is known here.
namespace
{
// Two tints of every kind of country, and how much they are mixed up: a wood is mottled, snow is not. In the order of the land's own numbers.
struct Dress { uint32_t a,b; float rough,stone; uint32_t rock,steep; };
constexpr Dress Dresses[]={
    {0x98cc60,0x7ab64d,.10f,1.f,0xb0a698,0x776e66},     //  0 the sea: what lies just above it
    {0xa0cf62,0x7eb94e,.10f,1.f,0xb4aa9a,0x7b7168},     //  1 meadow
    {0x66a349,0x4a8a3d,.22f,.9f,0xaaa293,0x716960},     //  2 leaf wood
    {0x46835a,0x336a4a,.24f,.9f,0xa09c94,0x676462},     //  3 pine
    {0xe9f0f9,0xd9e5f4,.03f,.75f,0x9aa3b0,0x5f6673},    //  4 snow
    {0xe08c55,0xcd7343,.10f,.8f,0xb4563a,0x8a3a2b},     //  5 red desert
    {0x37974a,0x23793b,.26f,.5f,0x8b8f78,0x5e6654},     //  6 jungle
    {0x7a9a5b,0x5f8450,.20f,.6f,0x9a9680,0x6b6a58},     //  7 delta and mangrove
    {0x5a5356,0x463f43,.18f,.4f,0x524a4c,0x322d30},     //  8 lava
    {0xb6aa7e,0xa58c96,.20f,1.f,0xa89d8c,0x736a60},     //  9 heath
    {0xf0a9c8,0xb4d673,.55f,1.f,0xb4aa9a,0x7b7168},     // 10 blossom
    {0xb4c795,0xa5ba88,.08f,1.f,0xb4aa9a,0x7b7168},     // 11 town
    {0xe3c76e,0xcfb25c,.14f,.9f,0xc0a274,0x8d7150},     // 12 savanna
    {0x35704c,0x245540,.26f,.8f,0x8f968b,0x5c645c},     // 13 giant trees
    {0xf8e6b6,0xf0d9a0,.05f,.8f,0xd2bd92,0xa48d66},     // 14 warm beach
    {0xb0aa86,0x979273,.16f,1.f,0xa49c90,0x6e6862},     // 15 above the tree line
    {0xd6c98c,0xbfae74,.16f,1.f,0xb0a48c,0x7a7060},     // 16 steppe, in the lee of the mountain
};
constexpr int Kinds=int(sizeof(Dresses)/sizeof(Dresses[0]));
enum Of : int { Snow_=4,Desert_=5,Swamp_=7,Lava_=8,Flowers_=10,Reef=16,Lagoon=17,Kelp=18,Ice=19,Flats=20,Salt=21 };

// Floes: plates with crooked sides, packed close, and dark water in the cracks. 0 water, 1 ice; `tone` is a little different for each.
float Floe(double x,double y,float full,float& tone)
{
    constexpr double Plate=78.;
    const double u=x/Plate+.35*Grain(x,y,.02),v=y/Plate+.35*Grain(x+300.,y,.02); const int i=int(std::floor(u)),j=int(std::floor(v));
    double one=9.,two=9.; uint32_t mine=0;
    for(int b=-1;b<=1;b++) for(int a=-1;a<=1;a++) {
        const uint32_t h=Luck(i+a+401,j+b+977); const double dx=i+a+.15+.7*(h&255)/255.-u,dy=j+b+.15+.7*((h>>8)&255)/255.-v,d=dx*dx+dy*dy;
        if(d<one) { two=one; one=d; mine=h; } else if(d<two) two=d;
    }
    const float gap=float(std::sqrt(two)-std::sqrt(one)),here=float((mine>>16)&255)/255.f;
    tone=.93f+.07f*float((mine>>24)&255)/255.f;
    return here>full?0.f:Ease(.05,.13,gap);
}

Rgb Coat(int kind,double x,double y,double z,double slope)
{
    const Dress& d=Dresses[kind>=0 && kind<Kinds?kind:1];
    const double broad=Grain(x,y,.0032)*.7+Grain(x,y,.011)*.5,fine=Grain(x+kind*911.,y,.029)*.8+Grain(x,y+kind*577.,.061)*.5;
    // Flowers stand in fields, with green between them.
    Rgb c=kind==Flowers_?Mix(Mix(Hue(d.a),Hue(0xf7c9dc),Ease(0.,.6,fine)),Hue(d.b),Ease(-.22,.02,Grain(x,y,.0068)*.8+Grain(x+300.,y,.021)*.35)):Mix(Hue(d.a),Hue(d.b),Ease(-.55,.55,broad));
    if(kind!=Flowers_) c=c*float(1.+d.rough*fine);
    if(kind==Desert_) {
        // Layers of light and dark rock, one above the other, that come out where it is steep.
        const double band=.5+.5*std::sin((z+2.*broad)*.55); c=Mix(c,Hue(0xf0bd86),float(band*.42)*Ease(.02,.20,slope));
    }
    const double upright=1./std::sqrt(1.+slope*slope),bare=(1.-upright)*2.13*d.stone+max(0.,z-150.)*.0022*(kind==Snow_ || kind==Desert_?0.:1.)+broad*.08;
    return Mix(c,Mix(Hue(d.rock),Hue(d.steep),Ease(.7,1.9,slope)),Ease(.30,.78,bare)*(kind==Desert_?.85f:1.f));
}
// `inland` is how far the sea is.
Rgb Country(double x,double y,double z,double slope,double inland)
{
    // The border between two kinds of country frays.
    const double wx=x+14.*Grain(x,y,.017)+6.*Grain(x,y,.05),wy=y+14.*Grain(x+500.,y-900.,.017)+6.*Grain(x-70.,y,.05);
    const Lie at=nature.kind(wx,wy);
    int first=at.first?at.first:at.second?at.second:1,second=at.second?at.second:first;
    Rgb c=Coat(first,x,y,z,slope); const float share=second==first?0.f:Ease(.0,1.,at.share);
    if(share>.01f) c=Mix(c,Coat(second,x,y,z,slope),share);
    const auto part=[&](int kind) { return (first==kind?1.f-share:0.f)+(second==kind?share:0.f); };
    if(nature.bed && nature.bed(wx,wy)==Salt) {
        // A white crust in plates, pink where the water was last.
        float tone=1.f; const float plate=Floe(x*2.7,y*2.7,2.f,tone); return Mix(Hue(0xe3cfc0),Mix(Hue(0xfaf6ee),Hue(0xf6d9d6),Ease(.0,.6,Grain(x,y,.006)))*tone,.35f+.65f*plate);
    }
    // The beach: not in the ice, the mangrove or fresh lava, and not on low land far from the water.
    c=Mix(c,Hue(0xfbe7b4),float(clamp((2.85-z)*1.62,0.,1.))*Ease(.35,.18,slope)*Ease(95.,38.,inland+22.*Grain(x,y,.013))*(1.f-min(1.f,part(Snow_)+part(Swamp_)+part(Lava_)*.8f)));
    const double upright=1./std::sqrt(1.+slope*slope);
    const float white=float(clamp(nature.snow(x,y,z),0.,1.))*Ease(.42,.70,upright)*(1.f-part(Snow_));
    return Mix(c,Hue(0xe5edf8),white);
}
// What lies on the bed, over the colour of the water: coral, white sand, weed or mud.
Rgb Bedded(int kind,Rgb c,double x,double y,double off,double patch)
{
    switch(kind) {
    case Reef: {
        // Coral grows in banks with sand between them, denser on the side of the open sea.
        const double bank=Grain(x,y,.0075)*.8+Grain(x+210.,y,.021)*.45; const float outside=Ease(20.,160.,off);
        c=Mix(c,Hue(0x86e6d6),.38f); return Mix(c,Mix(Hue(0x4fb5a0),Hue(0x8fa57c),Ease(-.3,.5,Grain(x+77.,y,.012))),(.34f+.26f*outside)*Ease(-.10,.50,bank)); }
    case Lagoon: return Mix(c,Mix(Hue(0x8ff2e4),Hue(0x5fdfe0),Ease(-.4,.5,patch+.4*Grain(x,y,.008))),.80f);
    case Kelp: return Mix(c,Hue(0x2a7f78),.42f*Ease(-.15,.6,Grain(x*.55+y*.2,y*1.3-x*.2,.0085)*.9+Grain(x,y,.026)*.35));
    case Flats: { const double creek=std::abs(Grain(x,y,.0062)+.35*Grain(x,y,.017)); return Mix(Mix(Hue(0xd9cba0),Hue(0xc2b78f),Ease(-.4,.5,Grain(x,y,.011))),Hue(0x7fc4c6),.75f*Ease(.10,.02,creek)); }
    default: return c;
    }
}
// The sea: light over the sand, blue in the deep; green in the north, turquoise in the south.
Rgb Waters(double x,double y,double off,double deep)
{
    const float warm=float(clamp(((y-(MiddleY-High*.5))/High-.34)/.40,0.,1.));
    const Rgb thin=Mix(Hue(0x8fd0d4),Hue(0x86ecdc),warm),mid=Mix(Hue(0x3a93b8),Hue(0x2fb2d6),warm),far=Mix(Hue(0x17599c),Hue(0x1961ab),warm);
    const double patch=Grain(x,y,.0007)*.6+Grain(x+900.,y-300.,.0016)*.4;
    Rgb c=Mix(Mix(thin,mid,Ease(.4,9.,deep)),far,Ease(8.,42.,deep*(1.+.14*patch)));
    c=c*float(1.+.035*patch);
    // Right at the coast it is always light, however steep it goes down.
    c=Mix(c,thin,.62f*Ease(46.,6.,off));
    if(nature.bed) {
        // Asked at four spots round this one, so that one kind of bed runs over into the next.
        const double wx=x+16.*Grain(x,y,.02),wy=y+16.*Grain(x+500.,y,.02); int kinds[4]; bool any=false,same=true;
        for(int n=0;n<4;n++) { kinds[n]=nature.bed(wx+(n&1?11.:-11.),wy+(n&2?11.:-11.)); any|=kinds[n]!=0; same&=kinds[n]==kinds[0]; }
        if(any && same) c=Bedded(kinds[0],c,x,y,off,patch);
        else if(any) { Rgb sum; for(int kind:kinds) { const Rgb one=Bedded(kind,c,x,y,off,patch); sum.r+=one.r*.25f; sum.g+=one.g*.25f; sum.b+=one.b*.25f; } c=sum; }
    }
    const double rim=min(Wide*.5-std::abs(x-MiddleX),High*.5-std::abs(y-MiddleY));
    return Mix(c,Hue(Offshore),Ease(420.,20.,rim));
}
}
