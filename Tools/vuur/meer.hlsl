// The lake in the crater, from the rim and from its own shore. In: Px, Py (metres, seen from above, from the middle), Klok, Ver (metres from the eye), Ruw, Hoog and Schil (the rock
// that drifts along: noise, relief, loose scales; 0..1). Out: Gloed (light), Korst (0 fire .. 1 black crust), Rand (how deep the crack at this place cuts, for the light).
struct Barst {
  float los(float x,float y) { float s=sin(x*127.1f+y*311.7f)*43758.5453f; return s-floor(s); }
  float rand(float px,float py,float t) {
    float ix=floor(px),iy=floor(py),fx=px-ix,fy=py-iy; float a=9.f,b=9.f;
    for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++) {
      float hx=los(ix+x,iy+y),hy=los(ix+x+61.f,iy+y+17.f); float dx=x+.5f+.40f*sin(t+6.2832f*hx)-fx,dy=y+.5f+.40f*sin(t*1.1f+6.2832f*hy)-fy; float n=sqrt(dx*dx+dy*dy);
      if(n<a) { b=a; a=n; } else b=min(b,n);
    }
    return b-a;
  }
} S;
float qx=Px/13.f,qy=Py/13.f;
float wx=qx+.30f*sin(qy*2.3f+Klok*.11f)+.13f*sin(qy*5.9f+qx*3.1f)+Klok*.012f, wy=qy+.30f*sin(qx*2.1f-Klok*.09f)+.13f*sin(qx*6.7f-qy*2.7f)+Klok*.008f;
// The nearer he stands the more there is to see: broken edges, small plates between the large ones, thin cracks in those.
float dichtbij=smoothstep(70.f,12.f,Ver), ruw=(Ruw-.5f)*lerp(.3f,1.f,smoothstep(220.f,50.f,Ver));
float groot=S.rand(wx,wy,Klok*.13f)+ruw*(.05f+.07f*dichtbij), midden=S.rand(wx*2.9f+7.f,wy*2.9f,Klok*.2f)+ruw*.16f, klein=dichtbij>.01f?S.rand(wx*8.7f+3.f,wy*8.7f+5.f,Klok*.1f)+ruw*.30f:1.f;
float wel=smoothstep(.25f,1.f,.5f+.5f*sin(qx*1.3f+Klok*.07f)*sin(qy*1.1f-Klok*.05f)+.25f*sin(qx*2.7f+qy*2.2f+Klok*.1f));
float ver=sqrt(Px*Px+Py*Py)/43.5f, kant=ver<1.2f?smoothstep(.86f,1.f,ver):0.f;
float wijd=.07f+.26f*wel+.35f*kant;
float vuur=smoothstep(wijd,wijd*.12f,groot), barst=.55f*smoothstep(.16f,0.f,midden)*(.25f+.75f*wel), haar=.42f*dichtbij*smoothstep(.20f,.02f,klein)*(.15f+.85f*wel);
float c=saturate(vuur+barst+haar), heet=saturate(smoothstep(wijd*.5f,0.f,groot)*(.6f+.6f*wel));
// On the open fire float scales of crust, close together where it is slow; seen from the rim they are only a duller yellow.
float schil=smoothstep(.46f,.70f,Schil+.10f*sin(qx*9.f+qy*7.f))*(1.f-.55f*heet); c=c*(1.f-schil*lerp(.30f,.80f,dichtbij)); heet=heet*(1.f-.75f*schil);
Gloed=float3(c*(1.f+2.6f*heet)+.012f,.05f*c+.42f*c*c+1.1f*heet*heet,.004f*c+.03f*c*c+.16f*heet*heet);
Korst=1.f-saturate(c*1.6f); Rand=smoothstep(.0f,.22f,min(groot,midden+.03f));
