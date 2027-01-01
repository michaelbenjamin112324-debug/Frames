// Lines around shapes and light in steps. Runs before the picture is smoothed and scaled up, so the lines are steady.
float2 Uv = GetViewportUV(Parameters);
float2 Px = View.ViewSizeAndInvSize.zw * Width;
float3 C = Scene0.rgb; // from the node and not looked up: it knows about the exposure
float D0 = SceneTextureLookup(ViewportUVToSceneTextureUV(Uv, 1), 1, false).r;
float Line = 0.0;
if (Ink > 0.01 && D0 < 30000.0)
{
	float2 A = float2(Px.x, 0.0), B = float2(0.0, Px.y);
	float D1 = SceneTextureLookup(ViewportUVToSceneTextureUV(Uv + A, 1), 1, false).r, D2 = SceneTextureLookup(ViewportUVToSceneTextureUV(Uv - A, 1), 1, false).r;
	float D3 = SceneTextureLookup(ViewportUVToSceneTextureUV(Uv + B, 1), 1, false).r, D4 = SceneTextureLookup(ViewportUVToSceneTextureUV(Uv - B, 1), 1, false).r;
	// 1 / depth is straight on any flat surface, however steep: only real edges bend it
	float Bend = (abs(1.0 / D1 + 1.0 / D2 - 2.0 / D0) + abs(1.0 / D3 + 1.0 / D4 - 2.0 / D0)) * D0;
	float3 N1 = SceneTextureLookup(ViewportUVToSceneTextureUV(Uv + A, 8), 8, false).rgb, N2 = SceneTextureLookup(ViewportUVToSceneTextureUV(Uv - A, 8), 8, false).rgb;
	float3 N3 = SceneTextureLookup(ViewportUVToSceneTextureUV(Uv + B, 8), 8, false).rgb, N4 = SceneTextureLookup(ViewportUVToSceneTextureUV(Uv - B, 8), 8, false).rgb;
	float Turn = length(N1 - N2) + length(N3 - N4);
	Line = max(smoothstep(0.02, 0.07, Bend), smoothstep(0.75, 1.5, Turn) * 0.75);
	Line *= Ink * (1.0 - smoothstep(2500.0, 9000.0, D0));
}
if (Toon > 0.01)
{
	float L = dot(C, float3(0.3, 0.59, 0.11)) + 0.0005;
	float T = log2(L) * 0.9;
	float Q = floor(T) + smoothstep(0.30, 0.70, frac(T));
	C *= exp2((Q - T) / 0.9 * Toon);
}
return C * (1.0 - Line);
