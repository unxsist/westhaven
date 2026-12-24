// A stream of lava, seen from anywhere. In: U (across, in halves of its width: 1 is where the fire ends, 1.7 where the crust beside it ends), Run (from
// the spring, see below), Heet 0..1, Steil (fall per metre), Half (metres), Klok, Ver (metres from the eye), Ruw (noise 0..1), Hoog (relief of the rock 0..1), Nacht 0..1.
// Out: Gloed (light), Korst (0 fire .. 1 black crust), Gat (0 where the ground shows again).
struct Barst {
  float los(float x,float y) { float s=sin(x*127.1f+y*311.7f)*43758.5453f; return s-floor(s); }
  // How far from the nearest crack between the plates: 0 on it.
  float rand(float px,float py) {
    float ix=floor(px),iy=floor(py),fx=px-ix,fy=py-iy; float a=9.f,b=9.f;
    for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++) {
      float hx=los(ix+x,iy+y),hy=los(ix+x+61.f,iy+y+17.f); float dx=x+.12f+.76f*hx-fx,dy=y+.12f+.76f*hy-fy; float n=sqrt(dx*dx+dy*dy);
      if(n<a) { b=a; a=n; } else b=min(b,n);
    }
    return b-a;
  }
  float zacht(float x,float y) {
    float ix=floor(x),iy=floor(y),fx=x-ix,fy=y-iy; fx=fx*fx*(3.f-2.f*fx); fy=fy*fy*(3.f-2.f*fy);
    return lerp(lerp(los(ix,iy),los(ix+1.f,iy),fx),lerp(los(ix,iy+1.f),los(ix+1.f,iy+1.f),fx),fy);
  }
} S;
float u=abs(U), w2=max(Half,.4f), dwars=U*w2, val=saturate(Steil*1.1f);
float midden=saturate(1.f-u*u);
// Run is no plain length but how far it gets in the time it needs (metres at .8 a second): so what floats on it is carried along for ever, draws out by itself
// where the lava falls and piles up where it is slow, without anything changing shape (natuur-zuid's idea). In arcs, for the middle is ahead; along the banks the crust stands still.
float bank=smoothstep(.66f,.90f,u); float heel=0.f, fijn=0.f, veeg=0.f;
for(int k=0;k<2;k++) {
  float deel=k==0?1.f-bank:bank; if(deel<=.001f) continue;
  float langs=Run-(k==0?.8f*Klok:0.f)+2.4f*u*u+k*41.7f;
  float x=dwars+.55f*sin(langs*.55f+k*2.f)+.25f*sin(langs*1.7f+dwars*1.3f), y=langs+.45f*sin(dwars*.9f+k);
  heel+=deel*S.rand(x/2.9f,y/2.9f); fijn+=deel*S.rand(x/1.05f+9.f,y/1.05f); veeg+=deel*S.zacht(x*1.35f+k*5.f,langs*.16f);
}
// How much of it is open: wide open at the spring and where it falls, black with cracks further down, and always closed along its sides.
float plek=S.zacht(Run*.045f+3.f,U*.6f+7.f);
// Down the middle of it a river stays open all the way, now here, now there, narrower as it cools; it is what one sees from the town.
float geul=.16f+.42f*Heet, naast=abs(U-.30f*sin(Run*.052f)-.16f*sin(Run*.147f+2.f)); float rivier=smoothstep(geul,geul*.35f,naast+(Ruw-.5f)*.16f+(veeg-.5f)*.18f)*smoothstep(.02f,.25f,Heet);
float open=saturate(Heet*1.02f-.34f+.60f*rivier+.42f*val*Heet+.34f*(midden-.45f)+(plek-.5f)*.75f+(veeg-.5f)*.35f);
float punt=Ver*.0012f;                                  // as thick as one dot of the screen
float wijd=lerp(.045f,.85f,open*open)*saturate(.25f+1.6f*(1.f-u)+.1f);
float groot=smoothstep(wijd+punt/2.9f,wijd*.25f-punt/2.9f,heel), klein=smoothstep(.13f+.35f*open+punt,-punt,fijn)*(.18f+.82f*open);
float vuur=saturate(groot+.65f*klein*(1.f-groot))*smoothstep(1.06f,.90f,u+(Ruw-.5f)*.22f);
// Yellow where it wells up from below, orange, and deep red where the crust closes over it.
float heet=saturate(vuur*(.42f+.58f*Heet)*(.55f+.60f*open+.45f*(veeg-.35f)+.18f*val)*lerp(1.f,.66f,smoothstep(.10f,.55f,fijn)));
float adem=.90f+.10f*sin(Klok*.7f+Run*.09f);
Gloed=float3(1.f,.035f+.44f*heet*heet,.002f+.085f*heet*heet*heet)*(vuur*(.22f+2.9f*heet*heet))*adem;
// The thin crust still glows a little from below, near the cracks most.
float schil=smoothstep(.55f,0.f,heel)*(1.f-vuur)*smoothstep(1.12f,.75f,u)*Heet; Gloed=Gloed+float3(.30f,.016f,.001f)*schil*lerp(.10f,.55f,Nacht);
// From far away the cracks are smaller than a dot: what they give together stays.
Gloed=Gloed*(1.f+1.6f*smoothstep(120.f,1100.f,Ver)*Nacht);
// Beside it: loose black blocks, with fire deep between them as long as it is hot.
float oever=smoothstep(.93f,1.05f,u)*smoothstep(1.55f,1.02f,u); Gloed=Gloed+float3(.9f,.09f,.006f)*oever*Heet*smoothstep(.42f,.10f,Hoog)*smoothstep(.35f,.75f,Ruw+.2f*sin(Run*.8f+U*5.f))*.9f;
Korst=1.f-vuur;
Gat=1.f-smoothstep(1.30f,1.66f,u+(Ruw-.5f)*.55f+.10f*sin(Run*.63f+U*4.f));
// Whoever stands in it with his eyes almost at the crust looks at the ground, never through a sheet of fire.
Gat=Gat*smoothstep(.55f,.95f,Ver);
