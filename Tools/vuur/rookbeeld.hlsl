// The light of one point of a puff. t: the picture of smoke (PuffArt.py): which way it leans, what wears away first, how thick it is.
// In: t, Beeld, Kleur, Gloed, Kant, Zon, SunTint, SkyTint, Diep (how far something solid lies behind it, metres). Out: Licht, Dek
float2 lean=float2(t.x,t.y)*2.f-1.f; float3 n=float3(lean.x,lean.y,sqrt(saturate(1.f-dot(lean,lean))));
float face=saturate(dot(n,Zon)*.62f+.38f), through=pow(saturate(-Zon.z),5.f)*(1.15f-t.w);
float3 light=SkyTint*.92f+SunTint*(face+through);
float burst=.22f+.95f*saturate(dot(n,Kant)*.75f+.25f)+.35f*pow(saturate(-Kant.z),3.f)*(1.1f-t.w);
float gone=saturate(Beeld.w*1.15f-.1f);
float Dek=saturate(t.w*Beeld.z*lerp(1.f,smoothstep(gone*.8f-.25f,gone*.8f+.2f,t.z),saturate(gone*1.5f))*saturate(Diep*.4f));
float3 Licht=Kleur*(light+Gloed*burst);
