// Neon noir, the look Mike chose: halfway between "half street film, half noir" and "mostly noir".
// What has little colour (concrete, sky, rain) goes grey, what has much (neon, screens, red metal) gets louder.
float2 Uv = GetViewportUV(Parameters);
float3 C = SceneTextureLookup(ViewportUVToSceneTextureUV(Uv, 14), 14, false).rgb;
float L = dot(C, float3(0.3, 0.59, 0.11)), Loud = max(C.r, max(C.g, C.b)) - min(C.r, min(C.g, C.b));
float3 Quiet = lerp(C, L * float3(0.96, 0.99, 1.06), 0.85);
C = saturate(lerp(Quiet, L + (C - L) * 1.375, smoothstep(0.12, 0.35, Loud)));
return lerp(C, C * C * (3.0 - 2.0 * C), 0.575); // black blacks
