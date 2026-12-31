// The finish of soldiers and guns: hand painted tones, dirt, and a roughness that is never the same twice.
// Scale turns the model's own units into cm, so big and small models get the same grain.
struct FFinishMath
{
	float H(float3 P) { return frac(sin(dot(P, float3(12.98, 78.23, 37.71))) * 43758.5); }
	float N(float3 P)
	{
		float3 I = floor(P), F = frac(P); F = F * F * (3.0 - 2.0 * F);
		return lerp(lerp(lerp(H(I), H(I + float3(1, 0, 0)), F.x), lerp(H(I + float3(0, 1, 0)), H(I + float3(1, 1, 0)), F.x), F.y),
			lerp(lerp(H(I + float3(0, 0, 1)), H(I + float3(1, 0, 1)), F.x), lerp(H(I + float3(0, 1, 1)), H(I + 1.0), F.x), F.y), F.z);
	}
};
FFinishMath M;
float3 P = LocalPos * length(Scale);
float Big = M.N(P * 0.10 + 3.0), Mid = M.N(P * 0.42 + 7.0), Fine = M.N(P * 2.6 + 19.0);
float Tone = Big * 0.55 + Mid * 0.45;
Tone = lerp(Tone, (floor(Tone * 4.0) + smoothstep(0.3, 0.7, frac(Tone * 4.0))) * 0.25, 0.6); // laid on in strokes, not sprayed
float Dirt = smoothstep(0.50, 0.78, Big * 0.6 + Fine * 0.2 + (1.0 - Mid) * 0.25);
float Smear = smoothstep(0.52, 0.74, M.N(P * float3(0.9, 0.9, 0.16) + 31.0)); // hands and rain draw downwards
float Top = saturate(Normal.z);
OutRough = clamp(Rough * (1.0 + (Mid - 0.5) * 0.75 + (Fine - 0.5) * 0.35 - Smear * 0.38 + Dirt * 0.45) * lerp(1.0, 0.62, Top), 0.05, 0.95); // rain stands on what looks up
OutMetal = saturate(Metal * (1.0 - Dirt * 0.5));
float Chip = smoothstep(0.70, 0.76, Mid * 0.62 + Fine * 0.42) * step(0.03, dot(Color, 0.333)); // paint knocked off: bare dull metal below
float Runs = smoothstep(0.50, 0.80, M.N(P * float3(1.6, 1.6, 0.09) + 53.0)) * (1.0 - Top); // what the rain washed down
float3 C = Color * lerp(0.48, 0.96, Tone);
C = lerp(C, C * float3(0.42, 0.36, 0.29) + 0.003, saturate(Dirt * 0.70 + Runs * 0.45));
OutRough = lerp(OutRough, 0.38, Chip); OutMetal = lerp(OutMetal, 0.85, Chip);
return lerp(C, float3(0.105, 0.100, 0.095), Chip);
