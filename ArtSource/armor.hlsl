struct FBurnMath
{
	float H(float3 P) { return frac(sin(dot(P, float3(12.98, 78.23, 37.71))) * 43758.5); }
	float N(float3 P)
	{
		float3 I = floor(P), F = frac(P); F = F * F * (3.0 - 2.0 * F);
		return lerp(lerp(lerp(H(I), H(I + float3(1, 0, 0)), F.x), lerp(H(I + float3(0, 1, 0)), H(I + float3(1, 1, 0)), F.x), F.y),
			lerp(lerp(H(I + float3(0, 0, 1)), H(I + float3(1, 0, 1)), F.x), lerp(H(I + float3(0, 1, 1)), H(I + 1.0), F.x), F.y), F.z);
	}
};
FBurnMath M;
// Gone: 0 whole, 1 nothing left. The body burns away along noise with a hot edge.
float Left = M.N(LocalPos * 0.19) * 0.7 + M.N(LocalPos * 0.47) * 0.3 - Gone * 1.12 + 0.06;
OutMask = Gone > 0.0 ? step(0.0, Left) : 1.0;
float Edge = Gone > 0.0 ? 1.0 - smoothstep(0.0, 0.09, Left) : 0.0;
// A thin rim in the team colour keeps soldiers readable in shadow. Up close the armour speaks for itself.
float Rim = pow(1.0 - saturate(dot(normalize(Normal), normalize(Eye))), 2.6) * RimPower * lerp(0.25, 1.0, saturate((Parameters.ScreenPosition.w - 300.0) / 1200.0));
return Hot * (Edge + Rim) + Color * Self;
