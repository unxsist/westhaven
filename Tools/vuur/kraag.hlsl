// Water that runs over the brim of a round bowl and falls. In: Boog (metres along the brim), Val (metres fallen), Diep (how far it falls), Klok, Ver (metres from
// the eye), Schuin (1 where one looks straight at it, 0 where it turns away). Out: Dek (how much of it there is), Wit (how white), Zij (-1..1, which side of a thread).
struct Drup {
  float los(float x,float y) { float s=sin(x*127.1f+y*311.7f)*43758.5453f; return s-floor(s); }
  float zacht(float x,float y) {
    float ix=floor(x),iy=floor(y),fx=x-ix,fy=y-iy; fx=fx*fx*(3.f-2.f*fx); fy=fy*fy*(3.f-2.f*fy);
    return lerp(lerp(los(ix,iy),los(ix+1.f,iy),fx),lerp(los(ix,iy+1.f),los(ix+1.f,iy+1.f),fx),fy);
  }
} W;
// Everything it does was decided when it left the brim: so it draws out by itself as it falls faster.
float duur=sqrt(max(Val,0.f)*.2039f), weg=Klok-duur, los_=saturate((duur-.16f)/.34f);
Dek=0.f; Wit=0.f; Zij=0.f;
for(int laag=0;laag<3;laag++) {
  float cel=laag==0?.21f:laag==1?.13f:.085f, plaats=Boog/cel+laag*17.3f, nr=floor(plaats), in_=plaats-nr-.5f;
  float dun=W.los(nr,laag*3.f+1.f), sterk=saturate(.35f+1.1f*W.zacht(nr*3.7f+laag*9.f,weg*.9f)-(laag==0?.12f:.38f));      // now this thread runs, now that one
  float slinger=(W.zacht(nr*7.3f,weg*2.1f)-.5f)*lerp(.18f,.62f,saturate(duur*1.7f));
  float breed=lerp(.44f,.13f,saturate(duur*2.1f))*(.55f+.75f*dun)*(.72f+.56f*W.zacht(nr*3.1f+9.f,weg*7.f));
  float a=in_-slinger, draad=smoothstep(breed+.02f+Ver*.0009f/cel,breed*.45f,abs(a));
  // It breaks up: first beads on a string, then drops of all sizes.
  float kraal=W.zacht(nr*5.7f+3.f,weg*23.f), heel=lerp(1.f,smoothstep(.34f,.58f,kraal),los_);
  float dit=draad*sterk*heel*(laag==0?1.f:laag==1?.8f:.62f);
  Zij=lerp(Zij,saturate(a/max(breed,.02f)*.5f+.5f)*2.f-1.f,dit); Wit=max(Wit,dit*lerp(.30f,.95f,los_*.7f+.3f*kraal)); Dek=1.f-(1.f-Dek)*(1.f-dit*lerp(.62f,.86f,los_));
}
// Over the brim itself it is still one thin sheet that bends the light.
float vlies=smoothstep(.20f,.02f,Val)*(.30f+.35f*W.zacht(Boog*5.f,weg*5.f)); Dek=saturate(Dek+vlies*(1.f-Dek)); Wit=max(Wit,vlies*.45f);
// A mist of fine drops low down, where it meets the water.
float laagst=saturate((Val-Diep+.42f)/.42f); float nevel=laagst*laagst*smoothstep(.30f,.75f,W.zacht(Boog*4.f+Klok*.7f,Val*5.f+Klok*1.9f)); Dek=saturate(Dek+nevel*.34f); Wit=max(Wit,nevel*.9f);
Dek=Dek*smoothstep(0.f,.22f,Schuin);
