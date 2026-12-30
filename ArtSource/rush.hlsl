float2 Uv = GetViewportUV(Parameters);
float2 D = Uv - 0.5;
float Aspect = View.ViewSizeAndInvSize.x * View.ViewSizeAndInvSize.w;
float R = length(D * float2(Aspect, 1.0));
float3 C = SceneTextureLookup(ViewportUVToSceneTextureUV(Uv, 14), 14, false).rgb;
if (Rush > 0.05)
{
	float3 Sum = C;
	for (int I = 1; I < 5; I++) { Sum += SceneTextureLookup(ViewportUVToSceneTextureUV(Uv - D * float(I) * 0.012 * Rush * smoothstep(0.3, 0.95, R), 14), 14, false).rgb; }
	C = Sum / 5.0;
	float A = atan2(D.y, D.x * Aspect) * 26.0, Id = floor(A), F = frac(A) - 0.5;
	float H = frac(sin(Id * 91.7) * 43758.5), H3 = frac(sin((Id + 3.0) * 91.7) * 43758.5), H7 = frac(sin((Id + 7.0) * 91.7) * 43758.5);
	float Lines = step(0.62, H) * (1.0 - smoothstep(0.0, 0.5 * H3 + 0.001, abs(F))) * smoothstep(0.5 + 0.25 * H7, 1.05, R + 0.16 * sin(Clock * (9.0 + 7.0 * H) + H * 40.0));
	C += Lines * Rush * float3(0.55, 0.72, 0.85) * 0.35;
}
float Rim = smoothstep(0.3, 1.0, smoothstep(0.42, 1.05, length(D * float2(min(Aspect, 1.6), 1.0))));
return lerp(C, C * float3(0.75, 0.12, 0.08) + float3(0.09, 0.002, 0.0), Rim * Pain);
