// The light of one spark, for one point of the picture: a white-hot heart in a coloured glow. In: Tint, Vorm (from vonk.hlsl). Out: Licht.
float dwars=Vorm.x, langs=max(abs(Vorm.y)-Vorm.z,0.f), ver=sqrt(dwars*dwars+langs*langs), rand_=saturate(1.f-ver/Vorm.w);
float hart=exp(-ver*ver*1.9f), gloed=.20f*exp(-ver*1.25f)*rand_, som=(Tint.x+Tint.y+Tint.z)*.42f, wit=Tint.w*hart*hart*.8f;
float3 kleur=float3(Tint.x,Tint.y,Tint.z);
float3 Licht=(lerp(kleur,float3(som,som*.96f,som*.88f),wit)*hart+kleur*gloed);
