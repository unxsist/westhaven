// The little cone in the lake of the crater: black rock out of which the fire runs down in cracks, from the glowing mouth to the lake. In: Px, Py (metres from the middle), Klok, Ver (metres
// from the eye), Ruw (the noise of the rock, 0..1). Out: Gloed (light), Korst (0 fire .. 1 black rock), Rood (how much the rock is burnt red, round the mouth). Nothing jumps where the circle closes: all
// that goes round counts whole pieces.
struct Barst {
  float los(float x,float y) { float s=sin(x*127.1f+y*311.7f)*43758.5453f; return s-floor(s); }
  float rand(float px,float py,float rond) {
    float ix=floor(px),iy=floor(py),fx=px-ix,fy=py-iy; float a=9.f,b=9.f;
    for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++) {
      float k=ix+x; k=k-rond*floor(k/rond); float hx=los(k,iy+y),hy=los(k+61.f,iy+y+17.f); float dx=x+.5f+.42f*sin(6.2832f*hx)-fx,dy=y+.5f+.42f*sin(6.2832f*hy)-fy; float n=sqrt(dx*dx+dy*dy);
      if(n<a) { b=a; a=n; } else b=min(b,n);
    }
    return b-a;
  }
} S;
float r=sqrt(Px*Px+Py*Py), a=atan2(Py,Px), u=a/6.2831853f, ruw=Ruw-.5f, dichtbij=smoothstep(60.f,10.f,Ver);
float bocht=.26f*sin(r*.55f+2.f*sin(a*3.f))+.10f*sin(r*1.7f+3.f*sin(a*5.f)), v=(22.f-r)/17.f;
float b=S.rand(u*13.f+bocht,v+.35f*sin(a*4.f),13.f)+ruw*.11f;
float wel=smoothstep(.15f,1.f,.5f+.5f*sin(a*5.f+1.3f)*sin(r*.31f+a*2.f+1.f)+.35f*smoothstep(14.f,9.f,r)), wijd=.06f+.15f*wel;
float puls=.72f+.28f*sin(r*1.9f-Klok*1.2f+5.f*sin(a*4.f));
float hoofd=smoothstep(wijd,wijd*.12f,b)*puls, bij=smoothstep(.55f,.02f,b);
float midden=S.rand(u*34.f+bocht*3.f+5.f,v*4.2f+.6f*sin(a*7.f),34.f)+ruw*.20f, klein=dichtbij>.01f?S.rand(u*96.f+bocht*8.f,v*13.f,96.f)+ruw*.34f:1.f;
float tak=.62f*smoothstep(.15f,0.f,midden)*bij, haar=.5f*dichtbij*smoothstep(.17f,.02f,klein)*bij*(.3f+.7f*wel);
float lip=smoothstep(9.4f,7.7f,r+ruw*2.2f), voet=.36f*smoothstep(21.6f,22.7f,r+ruw*1.2f+.35f*sin(a*9.f+2.f*sin(a*4.f)));
float c=saturate(max(hoofd,max(lip,voet))+tak+haar), heet=saturate(smoothstep(wijd*.5f,0.f,b)*(.5f+.5f*wel)*puls+.8f*smoothstep(8.5f,7.5f,r));
Gloed=float3(c*(1.f+2.6f*heet)+.012f,.05f*c+.42f*c*c+1.1f*heet*heet,.004f*c+.03f*c*c+.16f*heet*heet);
Korst=1.f-saturate(c*1.6f); Rood=.75f*smoothstep(16.f,8.8f,r+ruw*5.f);
