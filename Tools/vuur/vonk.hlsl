// One spark of a firework, worked out on the graphics card: where the four corners of quad number q are at this moment, and what colour it has.
// The same text is compiled as C++ by proef/kijk.cpp, so that every kind can be judged without the engine: keep to what both languages know.
// In:  UV (which quad, which corner), Weg0 (camera minus the middle, metres), Klok (seconds), D0..D8 (nine rows of four numbers, IslandVuurwerk.cpp Dress), Fig (the figures)
// Out: Schuif (metres from the middle), Tint (light, red green blue; how white its heart is), Vorm (place across and along the spark, half its length, where it ends: all in half widths)
struct Vonk {
    uint seed; float drag; float3 fall, way, child; float splitAt, swing, phase;
    uint stir(uint v) { v^=v>>16u; v*=0x7feb352du; v^=v>>15u; v*=0x846ca68bu; v^=v>>16u; return v; }
    float rnd(uint i,uint salt) { return float(stir(i*747796405u+salt*2891336453u+seed)>>8u)*5.9604645e-8f; }
    float3 ball(uint i,uint salt) { float z=rnd(i,salt)*2.f-1.f,a=rnd(i,salt+1u)*6.2831853f,r=sqrt(max(0.f,1.f-z*z)); return float3(cos(a)*r,sin(a)*r,z); }
    float e(float t) { return (1.f-exp(-drag*t))/drag; }
    float f(float t) { return (1.f-exp(-3.f*t))/3.f; }
    // Which way it flies then (without the flutter): both pieces of a tail that meet there get the same answer, so they meet without a gap.
    float3 heen(float t) { float3 d=way*exp(-drag*t)+fall*(1.f-exp(-drag*t)); if(t>splitAt) d=d+child*exp(-drag*(t-splitAt)); return d; }
    float3 golf(float3 p,float far_,float klok) { float w1=sin(klok*2.3f+p.z*.11f+phase),w2=sin(klok*3.1f+p.z*.07f+phase*2.f),w3=sin(klok*4.7f+p.z*.55f+phase*3.f)*.4f; return p+float3(w1+w3,w2-w3,w1*w2*2.f)*far_; }
    // Where a star is, t seconds after the bang: thrown out, slowed by the air, falling, carried by the wind.
    float3 at(float t) {
        float E=e(t);
        float3 p=way*E+fall*(t-E);
        if(t>splitAt) p=p+child*e(t-splitAt);
        p=p+float3(sin(t*2.6f+phase),cos(t*2.1f+phase*1.7f),.35f*sin(t*5.2f+2.f*phase))*(swing*min(1.f,t*.5f));
        return p;
    }
};
Vonk V;
float2 hoek=floor(UV+.5f);
uint cx=uint(hoek.x)&1u, cy=uint(hoek.y)&1u, q=(uint(hoek.y)>>1u)*64u+(uint(hoek.x)>>1u);
uint kind=uint(D0.y); float flash=D0.y-floor(D0.y);
V.seed=uint(D0.z); V.drag=D3.y; V.fall=float3(D6.x,D6.y,-D3.z/D3.y); V.way=float3(0.f,0.f,0.f); V.child=float3(0.f,0.f,0.f); V.splitAt=1.e6f; V.swing=0.f; V.phase=0.f;
float t=Klok-D0.x; if(t<-2048.f) t+=4096.f;
float life=D0.w, bright=0.f, wide=D4.w, heat=0.f, ends=1.f, reach=3.4f, blob=0.f;
float3 A=float3(0.f,0.f,0.f), B=float3(0.f,0.f,0.f), bocht=float3(0.f,0.f,0.f), col=float3(D1.x,D1.y,D1.z);
float3 one=float3(D1.x,D1.y,D1.z), two=float3(D2.x,D2.y,D2.z);
// A frame round the axis of this shell.
float3 axis=normalize(float3(D7.x,D7.y,D7.z)+float3(0.f,0.f,1.e-4f));
float3 f1=normalize(cross(axis,abs(axis.z)>.9f?float3(1.f,0.f,0.f):float3(0.f,0.f,1.f))), f2=cross(axis,f1);
if(kind<5u) {
    uint S=uint(D4.y), M=uint(D4.z), role=2u, j=0u, m=0u, g=0u;
    if(q<S) { role=0u; j=q; } else if(q<S+S*M) { role=1u; j=(q-S)%S; m=(q-S)/S; } else { g=q-S-S*M; j=g%S; g=g/S; }
    float tj=t-D8.w*float(j), R=V.rnd(j,7u);
    bool core=false;
    float mine=life*(.84f+.30f*R);
    uint k=j, N=S;
    if(D6.w>0.f) { k=j/4u; N=S/4u; }            // four stars fly as one until they split
    if(kind==0u) {
        // A ball, evenly filled, with a smaller one inside it.
        uint inner=uint(float(N)*D3.w); core=k<inner;
        uint n=core?inner:N-inner, i=core?k:k-inner;
        float z=1.f-(2.f*float(i)+1.f)/float(n), a=float(i)*2.3999632f, r=sqrt(max(0.f,1.f-z*z));
        V.way=normalize(f1*(cos(a)*r)+f2*(sin(a)*r)+axis*z+V.ball(k,11u)*.10f)*(D3.x*(core?.46f:1.f-.13f*V.rnd(k,13u)));
        V.swing=D7.w;
    } else if(kind==1u) {
        // Rings: two through each other, or one round a ball.
        uint half_=S/2u; mine=life*(.94f+.1f*R);
        float a=float(j%half_)*6.2831853f/float(half_);
        if(j<half_) V.way=(f1*cos(a)+f2*sin(a))*D3.x;
        else if(D7.w<.5f) { core=true; V.way=(axis*(cos(a)*.93f)+f1*(sin(a)*.93f)+f2*(cos(a)*.36f))*(D3.x*.66f); }
        else { core=true; uint i=j-half_; float z=1.f-(2.f*float(i)+1.f)/float(half_), b=float(i)*2.3999632f, r=sqrt(max(0.f,1.f-z*z)); V.way=float3(cos(b)*r,sin(b)*r,z)*(D3.x*.50f); }
        V.way=V.way+V.ball(j,11u)*(D3.x*.012f);
    } else if(kind==2u) {
        // A palm: a few thick arms, each a string of stars.
        uint arms=uint(D7.w), arm=j%arms; float along=float(j/arms)/max(1.f,float(S/arms)-1.f);
        float a=(float(arm)+.35f*V.rnd(arm,17u))*6.2831853f/float(arms)+V.rnd(3u,18u)*6.28f, rise=(arm&1u)==1u?.95f:.42f; rise=rise+.25f*(V.rnd(arm,19u)-.5f);
        V.way=normalize(float3(cos(a)*cos(rise),sin(a)*cos(rise),sin(rise))+V.ball(j,11u)*.045f)*(D3.x*(1.f-.42f*along));
        mine=life*(1.f-.25f*along);
    } else if(kind==3u) {
        // Thrown up in a bundle: a horsetail, a mine, a candle.
        V.way=normalize(axis+V.ball(j,11u)*D7.w)*(D3.x*(1.f-D3.w*V.rnd(j,13u)));
    } else {
        // A picture. It always looks at him, wherever he goes.
        float4 dot_=Fig.Load(int3(int(uint(floor((float(j)+.5f)*256.f/float(S)))),int(D7.w),0));
        if(D7.w>=16.f) { uint at_=uint(D7.w)-16u; dot_=Fig.Load(int3(int((at_%4u)*64u+uint(floor((float(j)+.5f)*64.f/float(S)))),int(16u+at_/4u),0)); }
        float3 kijk=normalize(float3(-Weg0.x,-Weg0.y,-Weg0.z*.8f)), rechts=normalize(cross(float3(0.f,0.f,1.f),kijk)), op=normalize(cross(kijk,rechts)+float3(0.f,0.f,.35f));
        V.way=(rechts*((dot_.x-.5f)*2.f)+op*((dot_.y-.5f)*2.f)+V.ball(j,11u)*.012f)*D3.x;
        core=dot_.z>.5f; mine=dot_.w<.5f?0.f:life*(.92f+.14f*R);
    }
    if(D6.w>0.f) {
        float3 u1=normalize(cross(V.way,float3(.3f,.5f,.8f))), u2=normalize(cross(V.way,u1)); uint c=j%4u;
        V.child=(c==0u?u1:c==1u?u2:c==2u?u1*-1.f:u2*-1.f)*D6.w; V.splitAt=D6.z*(.94f+.12f*V.rnd(k,23u));
    }
    V.phase=R*6.2831853f;
    float u=tj/max(.01f,mine);
    col=lerp(core?two:one,core?one:two,D2.w>=1.f?0.f:smoothstep(D2.w-.05f,D2.w+.05f,u+.07f*(V.rnd(j,29u)-.5f)));
    float burn=(1.f-smoothstep(.70f,1.f,u))*(.86f+.28f*V.rnd(j,uint(Klok*22.f)));
    if(D8.z>0.f) { float beat=frac(tj*D8.z*(.8f+.4f*R)+R*7.f); burn=burn*(beat<.2f?3.f:.07f); }
    if(role==0u && tj>0.f && u<1.f) {
        A=V.at(tj); B=V.at(max(0.f,tj-.05f)); bright=D1.w*burn; heat=max(exp(-tj*3.2f),.55f);
        col=lerp(col,float3(1.f,.93f,.8f),exp(-tj*5.f));
    } else if(role==1u && tj>0.f && u<1.25f) {
        // The tail: a string of pieces that share their ends.
        float s0=float(m)/float(M), s1=float(m+1u)/float(M), long_=D4.x;
        float late=min(tj,mine); float ta=late-long_*s0, tb=late-long_*s1;
        if(ta>0.f) {
            A=V.at(ta); B=V.at(max(0.f,tb)); bocht=V.heen(cy==1u?max(0.f,tb):ta); ends=0.f; reach=2.2f;
            float s=cy==1u?s1:s0, out_=u<1.f?1.f:1.f-(u-1.f)*4.f;
            float left_=1.f-s; bright=D1.w*(long_>2.f?.62f*left_:.42f*left_*left_)*out_*(D8.z>0.f?.15f:burn*.6f+.4f)*(cy==1u&&tb<0.f?0.f:1.f);
            col=lerp(col,float3(1.f,.50f,.16f),s*.55f); wide=wide*(1.f-.5f*s); heat=.25f*(1.f-s);
        }
    } else if(role==2u && g==0u && j==0u && flash>0.f) {
        // The bang itself: a soft light in the middle that is gone at once.
        float r=saturate(t/.05f)*(1.f+t*2.f); if(t>0.f && t<.38f) { A=float3(0.f,0.f,0.f); blob=D3.x*.42f*r; bright=2.6f*flash*(1.f-t/.38f)*(1.f-t/.38f); col=lerp(one,float3(1.f,.93f,.82f),.6f); heat=.2f; }
    } else if(role==2u && D6.w<0.f) {
        // Eggs that crackle: every star bursts again into a handful of tiny ones, not all at the same moment.
        uint egg=g/7u, id=j*61u+egg; float ts=D6.z*(.86f+.28f*V.rnd(j,41u))+V.rnd(id,43u)*1.0f, a=tj-ts;
        if(a>0.f && a<.36f) {
            float3 mid=V.at(ts)+V.ball(id,45u)*(2.f+4.f*V.rnd(id,47u)), go=V.ball(q,49u)*(-D6.w*(.5f+.5f*V.rnd(q,51u)));
            A=mid+go*V.f(a); B=mid+go*V.f(max(0.f,a-.05f)); bright=D1.w*2.4f*(1.f-a/.36f); wide=wide*.75f; col=float3(1.f,.86f,.55f); heat=.8f;
        }
    } else if(role==2u && D5.w>0.f) {
        // What the stars lose on their way: glitter that hangs, twinkles and goes out. A quad that is done begins again further on.
        float T=D5.y*1.06f, o=V.rnd(q,3u)*T, n=floor((tj-o)/T), te=o+n*T, a=tj-te; uint z=uint(n+2.f)*7u;
        if(te>.05f && te<mine*.96f && a<D5.y) {
            float3 go=V.ball(q,61u+z)*(D5.x*(.3f+.7f*V.rnd(q,62u+z))), sink=float3(D6.x,D6.y,-D5.z/3.f); float E=V.f(a), E0=V.f(max(0.f,a-.04f)), a0=max(0.f,a-.04f);
            float3 from=V.at(te); A=from+go*E+sink*(a-E); B=from+go*E0+sink*(a0-E0);
            float left=1.f-a/D5.y, wink=V.rnd(q,uint(Klok*17.f)+77u); wide=wide*.62f; reach=2.6f;
            bright=D5.w*D1.w*left*(.12f+1.9f*wink*wink*wink)*(1.f-.55f*te/mine)*(D8.z>0.f?.4f:1.f); col=lerp(D2.w>=1.f?two:col,float3(1.f,.80f,.48f),.45f); heat=.35f;
        }
    }
} else {
    // What burns on for a while: a rocket on its way up, a fountain, a wheel, a curtain of sparks.
    float T=D5.y*1.04f, o=V.rnd(q,3u)*T, n=floor((t-o)/T), te=o+n*T, a=t-te, a0=max(0.f,a-D4.x); uint z=uint(n+2.f)*7u;
    float L=D5.y*(.55f+.45f*V.rnd(q,63u+z)), left=1.f-a/L, on=0.f; float3 from=float3(0.f,0.f,0.f), go=from, sink=V.fall;
    float r1=V.rnd(q,64u+z), r2=V.rnd(q,65u+z);
    if(kind==5u) {
        // Up it goes, turning round its own way, slower and slower, with a tail that crackles.
        float at_=q<2u?t:te, U=saturate(at_/life), up=1.f-(1.f-U)*(1.f-U);
        from=float3(D7.x*U,D7.y*U,D7.z*up)+float3(sin(at_*11.f+float(V.seed&7u)),cos(at_*11.f+float(V.seed&7u)),0.f)*(D7.w*U);
        if(q<2u) {
            if(t>0.f && t<life) { float U0=saturate((t-.05f)/life); A=from; B=float3(D7.x*U0,D7.y*U0,D7.z*(1.f-(1.f-U0)*(1.f-U0))); bright=D1.w*(q==0u?1.f:.22f)*(1.f-.5f*U); wide=wide*(q==0u?1.6f:7.f); col=one; heat=.7f; }
        } else {
            on=te<life?1.f:0.f; bool pop=r1<.10f; go=V.ball(q,66u+z)*(D3.x*(pop?3.4f:.5f+.5f*r2))+float3(0.f,0.f,-D3.x*.7f); if(pop) left=left*step(.4f,left)*1.5f; bright=pop?1.8f:1.f; bright=bright*(1.f-.6f*U);
        }
    } else if(kind==6u) {
        on=step(te,life)*smoothstep(0.f,.7f,te)*smoothstep(life+.01f,life-.9f,te);
        go=normalize(axis+V.ball(q,66u+z)*D7.w)*(D3.x*(.62f+.38f*r1)*(.35f+.65f*on)*(.93f+.07f*sin(te*9.f))); bright=1.f;
    } else if(kind==7u) {
        float U=te/life; on=step(te,life)*smoothstep(0.f,.5f,te)*smoothstep(1.f,.9f,U);
        float w=D6.z*(te-.8f*(1.f-exp(-te/.8f))), b=w+float(q%4u)*1.5707963f; float3 out_=f1*cos(b)+f2*sin(b), along=f2*cos(b)-f1*sin(b);
        from=out_*D7.w; go=(out_*(.30f+.30f*r1)-along*(.55f+.45f*r2)+V.ball(q,66u+z)*.09f)*D3.x; bright=1.f;
        col=(q&1u)==0u?one:two;
    } else {
        float x=V.rnd(q,68u+z); on=step(x*1.6f,te)*step(te,life-x*.8f);
        from=float3(D7.x,D7.y,D7.z)*x; from.z=from.z-D7.w*4.f*x*(1.f-x); go=V.ball(q,66u+z)*D3.x+float3(0.f,0.f,-1.5f); bright=1.f;
    }
    if(q>=2u || kind!=5u) {
        if(on>0.f && te>=0.f && left>0.f) {
            float E=V.e(a), E0=V.e(a0); A=from+go*E+sink*(a-E); B=from+go*E0+sink*(a0-E0);
            float wink=V.rnd(q,uint(Klok*19.f)+77u), under=min(A.z,B.z)-D8.x; bright=bright*D1.w*on*sqrt(left)*(.45f+1.1f*wink*wink);
            if(under<0.f) { float d_=A.z-B.z; A.z=D8.x+.03f+.12f*r2; B.z=A.z-d_*.25f; bright=bright*.45f; }      // it skips over the ground
            if(kind!=7u) col=lerp(two,one,smoothstep(.25f,.8f,left));
            heat=(kind==5u?.42f:.55f)*left*left; reach=2.8f;
        } else bright=0.f;
    }
}
// What a large one lets fall goes out where it meets the water or the ground: not on underneath, and not up out of the mirror.
if(kind<5u && D8.x<0.f && blob<=0.f) bright=bright*smoothstep(D8.x,D8.x+3.f,min(A.z,B.z));
float3 Schuif=float3(0.f,0.f,0.f); float4 Tint=float4(0.f,0.f,0.f,0.f), Vorm=float4(0.f,0.f,0.f,1.f);
// (A piece of tail may be dark at one end only: that end still has to lie in its place, or a hairline runs from it to the middle.)
if(bright>.004f || ends<.5f) {
    // The mirror in the water is the same firework upside down (and flatter: D8.y), a little restless. Every point sways by its own height, so a tail bends with the waves and stays one line.
    if(D8.y>0.f) { A.z=-A.z*D8.y; B.z=-B.z*D8.y; A=V.golf(A,length(A-Weg0)*.004f,Klok); B=V.golf(B,length(B-Weg0)*.004f,Klok); bocht.z=-bocht.z*D8.y; wide=wide*1.3f; }
    float3 p=cy==1u?B:A, view=p-Weg0; float away=length(view), side_=cx==1u?1.f:-1.f, end_=cy==1u?-1.f:1.f;
    float w=max(min(wide,away*(kind==4u?.0030f:.0019f)+.004f),away*(kind==4u?.0013f:.00075f));      // never thicker than a pencil held out at arm's length: close by a spark is a fine thread
    if(blob>0.f) { w=blob/3.4f; }
    float3 run=A-B; float long_=length(run); run=long_>.0004f?run*(1.f/long_):float3(0.f,0.f,1.f); if(blob>0.f) long_=0.f;
    float3 across=normalize(cross(run,view)+float3(1.e-5f,0.f,0.f)); if(long_<=.0004f) run=normalize(cross(view,across));
    // Where two pieces of a tail meet they share their corners, unless it turns too sharply: else a gap on the outside of the bend, a black dot in the glow.
    if(ends<.5f) { float3 samen=normalize(cross(bocht,view)+float3(1.e-5f,0.f,0.f)); if(dot(samen,across)>.5f) across=samen; }
    // One that flies straight at him is round.
    float seen=length(cross(run,view))/max(.01f,away); long_=long_*seen; float3 flat=normalize(cross(view,across)); if(dot(flat,run)<0.f) flat=flat*-1.f;
    Schuif=p+across*(side_*w*reach)+flat*(end_*w*reach*ends);
    Vorm=float4(side_*reach,ends>0.f?end_*(long_*.5f/w+reach):0.f,ends>0.f?long_*.5f/w:0.f,reach);
    // Close to the lens a spark may not cover the picture.
    float near_=saturate((away-1.2f)*.6f);
    Tint=float4(col.x*bright*near_,col.y*bright*near_,col.z*bright*near_,heat);
}
