// The lake in the hall, after knal's lake in the crater (Tools/vuur/meer.hlsl): crust in pieces that drift about, fire only in the cracks between them.
// In: Px, Py (metres, from the middle), Klok, Ver (metres from the eye), Ruw and Schil (the rock that drifts along: noise, loose scales; 0..1), Oever (1 at the shore), Nies (0..1: how hard she sneezes).
// Out: Gloed (light), Korst (0 fire .. 1 black crust), Rand (how deep the crack at this place cuts).
struct Barst {
  float worp(float x,float y) { float s=sin(x*127.1f+y*311.7f)*43758.5453f; return s-floor(s); }
  float voeg(float px,float py,float t) {
    float ix=floor(px),iy=floor(py),fx=px-ix,fy=py-iy; float a=9.f,b=9.f;
    for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++) {
      float hx=worp(ix+x,iy+y),hy=worp(ix+x+61.f,iy+y+17.f); float dx=x+.5f+.40f*sin(t+6.2832f*hx)-fx,dy=y+.5f+.40f*sin(t*1.1f+6.2832f*hy)-fy; float n=sqrt(dx*dx+dy*dy);
      if(n<a) { b=a; a=n; } else b=min(b,n);
    }
    return b-a;
  }
} S;
float qx=Px/10.5f,qy=Py/10.5f;
float wx=qx+.30f*sin(qy*2.3f+Klok*.11f)+.13f*sin(qy*5.9f+qx*3.1f)+Klok*.012f, wy=qy+.30f*sin(qx*2.1f-Klok*.09f)+.13f*sin(qx*6.7f-qy*2.7f)+Klok*.008f;
float dichtbij=smoothstep(60.f,10.f,Ver), ruw=(Ruw-.5f)*lerp(.4f,1.f,smoothstep(160.f,40.f,Ver));
float groot=S.voeg(wx,wy,Klok*.13f)+ruw*(.05f+.08f*dichtbij), midden=S.voeg(wx*2.9f+7.f,wy*2.9f,Klok*.2f)+ruw*.16f, klein=dichtbij>.01f?S.voeg(wx*8.7f+3.f,wy*8.7f+5.f,Klok*.1f)+ruw*.30f:1.f;
float wel=saturate(smoothstep(.35f,1.f,.5f+.5f*sin(qx*1.3f+Klok*.07f)*sin(qy*1.1f-Klok*.05f)+.25f*sin(qx*2.7f+qy*2.2f+Klok*.1f))+.8f*Nies);
float wijd=.06f+.17f*wel+.13f*Oever*Oever+.16f*Nies;
float vuur=smoothstep(wijd,wijd*.12f,groot), barst=.50f*smoothstep(.15f,0.f,midden)*(.18f+.75f*wel), haar=.40f*dichtbij*smoothstep(.18f,.02f,klein)*(.08f+.85f*wel);
float c=saturate(vuur+barst+haar), heet=saturate(smoothstep(wijd*.5f,0.f,groot)*(.45f+.6f*wel));
float schil=smoothstep(.46f,.70f,Schil+.10f*sin(qx*9.f+qy*7.f))*(1.f-.55f*heet); c=c*(1.f-schil*lerp(.35f,.80f,dichtbij)); heet=heet*(1.f-.75f*schil);
Gloed=float3(c*(1.f+2.2f*heet)+.010f,.045f*c+.34f*c*c+.85f*heet*heet,.004f*c+.03f*c*c+.13f*heet*heet);
Korst=1.f-saturate(c*1.6f); Rand=smoothstep(.0f,.22f,min(groot,midden+.03f));
