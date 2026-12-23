// Smoke of the fireworks, on the graphics card: where puff number q hangs, how big and how thick it is, and which light falls on it.
// In:  UV (which quad, which corner), Weg0 (camera minus the middle, metres), Cam (camera, metres), Klok, D0..D8 (IslandVuurshow.cpp Smoke), L0..L3 (the last bursts: place in metres,
//      how far their light carries), K0..K3 (their colour), Zonkant (where the sun is)
// Out: Schuif (metres from the middle), Beeld (place in the picture, thickness, wear), Kleur, Gloed (light of the bursts), Kant (where that comes from) and Zon (the sun), both seen from the puff; Soort: which of the three clouds
struct Rook {
    uint seed;
    uint stir(uint v) { v^=v>>16u; v*=0x7feb352du; v^=v>>15u; v*=0x846ca68bu; v^=v>>16u; return v; }
    float rnd(uint i,uint salt) { return float(stir(i*747796405u+salt*2891336453u+seed)>>8u)*5.9604645e-8f; }
    float3 ball(uint i,uint salt) { float z=rnd(i,salt)*2.f-1.f,a=rnd(i,salt+1u)*6.2831853f,r=sqrt(max(0.f,1.f-z*z)); return float3(cos(a)*r,sin(a)*r,z); }
};
Rook V;
float2 hoek=floor(UV+.5f);
uint cx=uint(hoek.x)&1u, cy=uint(hoek.y)&1u, q=(uint(hoek.y)>>1u)*64u+(uint(hoek.x)>>1u);
V.seed=uint(D0.z);
float t=Klok-D0.x; if(t<-2048.f) t+=4096.f;
uint how=uint(D0.y), N=uint(D4.z), M=uint(D4.w);
float3 Schuif=float3(0.f,0.f,0.f); float4 Beeld=float4(0.f,0.f,0.f,0.f); float3 Kleur=float3(0.f,0.f,0.f), Gloed=float3(0.f,0.f,0.f), Kant=float3(0.f,0.f,1.f), Zon=float3(0.f,0.f,1.f); float Soort=0.f;
if(q<N*M && t>0.f) {
    uint j=q%N, m=q/N; float te=float(m)*D5.z, a=t-te, life=D0.w*(.75f+.5f*V.rnd(q,3u)), u=a/life;
    if(how==3u && D6.w>0.f && te>D6.w) a=-1.f;                 // a fountain that is out leaves nothing more
    if(how==2u) { a=t-D6.w*(1.f-sqrt(max(0.f,1.f-(float(m)+.5f)/float(M)))); u=a/life; }      // hung there while the rocket came by
    if(a>0.f && u<1.f) {
        float3 p; float thick=D1.w;
        if(how==0u) { float far_=pow(V.rnd(j,5u),.45f); p=V.ball(j,7u)*(far_*D3.x*(1.f-exp(-D3.y*a))/D3.y); thick*=1.f-.45f*far_; }
        else if(how==1u) {
            float z=1.f-1.35f*(float(j)+.5f)/float(N), an=float(j)*2.3999632f, r=sqrt(max(0.f,1.f-z*z)); float3 way=normalize(float3(cos(an)*r,sin(an)*r,z)+V.ball(j,7u)*.12f);
            float s=te+.05f, E=(1.f-exp(-D3.y*s))/D3.y; p=way*(D3.x*E)+float3(0.f,0.f,-D3.z/D3.y*(s-E)); thick*=1.f-.55f*float(m)/float(M);
        } else if(how==2u) { float U=(float(m)+.5f)/float(M), T_=1.f-sqrt(1.f-U); p=float3(D7.x*T_,D7.y*T_,D7.z*U)+V.ball(q,7u)*.5f; thick*=1.f-.6f*U; }
        else p=V.ball(q,7u)*(D3.x*(1.f-exp(-D3.y*a))/D3.y)+float3(0.f,0.f,D4.x);
        float fresh=1.f-exp(-a*1.1f);
        p=p+float3(D5.x,D5.y,0.f)*max(0.f,a-.8f*fresh)*(.75f+.5f*V.rnd(q,9u))+float3(0.f,0.f,D3.w*a);
        p=p+float3(sin(a*.35f+float(q)*2.4f),cos(a*.29f+float(q)*1.7f),.4f*sin(a*.41f+float(q)))*(D4.y*.16f*fresh);
        float size=lerp(D4.x,D4.y,1.f-exp(-a*(how==1u?.8f:.42f)))*(.72f+.56f*V.rnd(q,11u));
        float fade=min(1.f,a*(how==2u?3.f:2.2f))*(1.f-u)*(1.f-u*.3f);
        float3 to=Weg0-p; float away=length(to); to=to*(1.f/max(.01f,away));
        float3 side=normalize(cross(float3(0.f,0.f,1.f),to)+float3(1.e-5f,0.f,0.f)), up=cross(to,side);
        float turn=V.rnd(q,13u)*6.2831853f+(V.rnd(q,15u)-.5f)*.22f*a, c=cos(turn), s_=sin(turn); float3 ax=side*c+up*s_, ay=side*-s_+up*c;
        float X=cx==1u?1.f:-1.f, Y=cy==1u?1.f:-1.f; float3 at=p+(ax*X+ay*Y)*size;
        // The light of the bursts, for every corner by itself: so one side of a cloud lights up.
        float3 P=at-Weg0+Cam, from=float3(0.f,0.f,0.f); float4 L[4]; float3 K[4]; L[0]=L0; L[1]=L1; L[2]=L2; L[3]=L3; K[0]=K0.xyz; K[1]=K1.xyz; K[2]=K2.xyz; K[3]=K3.xyz;
        for(int i=0;i<4;i++) if(L[i].w>.5f) { float3 d=float3(L[i].x,L[i].y,L[i].z)-P; float l2=dot(d,d), w=1.f/(1.f+l2/(L[i].w*L[i].w)); w=w*w; Gloed=Gloed+K[i]*w; from=from+d*((K[i].x+K[i].y+K[i].z)*w/sqrt(l2+1.f)); }
        from=normalize(from+float3(0.f,0.f,1.e-4f));
        Kant=float3(dot(from,ax),dot(from,ay),dot(from,to)); Zon=float3(dot(Zonkant,ax),dot(Zonkant,ay),dot(Zonkant,to));
        Soort=V.rnd(q,19u); Schuif=at; Beeld=float4(X,Y,thick*fade*saturate((away-size*.35f)/(size*1.2f+4.f)),u);
        float half_=float(j%3u==2u?1u:0u); Kleur=lerp(lerp(float3(D1.x,D1.y,D1.z),float3(D2.x,D2.y,D2.z),half_),float3(.80f,.82f,.86f),D2.w);
        Kleur=Kleur*(1.f-.25f*V.rnd(q,17u));
    }
}
