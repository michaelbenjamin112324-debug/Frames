struct FSkyMath
{
	float H(float2 P) { return frac(sin(dot(P, float2(127.1, 311.7))) * 43758.5453); }
	float N(float2 P) { float2 I = floor(P), F = frac(P); F = F * F * (3.0 - 2.0 * F); return lerp(lerp(H(I), H(I + float2(1, 0)), F.x), lerp(H(I + float2(0, 1)), H(I + 1.0), F.x), F.y); }
	float Fbm(float2 P) { float A = 0.5, S = 0.0; for (int I = 0; I < 5; I++) { S += A * N(P); P = float2(1.6 * P.x - 1.2 * P.y, 1.2 * P.x + 1.6 * P.y); A *= 0.5; } return S; }
};
FSkyMath M;
float3 V = normalize(-Eye.xzy); // Y up in here
float3 Sun = normalize(float3(0.61, 0.17, -0.775)), Orb = normalize(float3(0.80, 0.42, 0.43));
float Up = max(V.y, 0.0), S = max(dot(V, Sun), 0.0);
float3 C = lerp(float3(0.98, 0.60, 0.34), float3(0.30, 0.50, 0.56), smoothstep(0.0, 0.26, Up));
C = lerp(C, float3(0.05, 0.17, 0.27), smoothstep(0.16, 0.62, Up));
C = lerp(C, float3(0.012, 0.04, 0.09), smoothstep(0.5, 1.0, Up));
C = lerp(C, float3(1.25, 0.62, 0.28), pow(S, 5.0) * 0.55 * (1.0 - smoothstep(0.0, 0.6, Up)));
C += step(0.9975, M.H(floor(V.xz / (V.y + 0.4) * 260.0))) * smoothstep(0.35, 0.8, Up) * 0.55;

// The ringed giant with the broken limb, lit by the same sun
float3 Ax = normalize(cross(Orb, float3(0.22, 1.0, 0.1))), Ay = cross(Ax, Orb);
float Z = dot(V, Orb); float2 Q = float2(dot(V, Ax), dot(V, Ay)) / max(Z, 0.01); float R = 0.235, L = length(Q) / R;
if (Z > 0.0)
{
	float Cut = M.N(Q * 17.0 + 3.0) * 0.10 + M.N(Q * 46.0) * 0.04;
	float Whole = smoothstep(0.0, 0.02, Q.x * 0.75 + Q.y * 0.8 + R * 0.93 + Cut * R * 1.4);
	if (L < 1.0)
	{
		float3 N = normalize(float3(Q / R, sqrt(1.0 - L * L))), T = normalize(float3(dot(Sun, Ax), dot(Sun, Ay), 0.32));
		float Lit = smoothstep(-0.12, 0.75, dot(N, T)), Band = M.Fbm(float2(Q.x * 6.0 + Q.y * 2.0, Q.y * 24.0 + M.Fbm(Q * 13.0) * 2.2));
		float3 Body = lerp(float3(0.62, 0.50, 0.42), float3(0.90, 0.78, 0.64), Band) * (0.10 + 1.05 * Lit);
		Body = lerp(Body, C, 0.30 + 0.42 * (1.0 - Lit));
		C = lerp(C, Body, (1.0 - smoothstep(0.985, 1.0, L)) * Whole * 0.92);
	}
	else { C += float3(0.5, 0.42, 0.36) * exp(-(L - 1.0) * 11.0) * 0.16; }
	for (int I = 0; I < 7; I++)
	{
		float F = float(I); float2 O = float2(-0.72 - 0.055 * F * (1.0 + 0.3 * M.H(float2(F, 2.0))), -0.80 - 0.04 * F + 0.13 * M.H(float2(F, 5.0))) * R;
		float K = 0.030 * R * (1.9 - 0.2 * F) * (1.0 + 0.6 * M.N(Q * 70.0 + F));
		C = lerp(C, float3(0.58, 0.48, 0.42) * (0.55 + 0.5 * M.H(float2(F, 9.0))), (1.0 - smoothstep(K * 0.8, K, length((Q - O) * float2(1.0, 1.4)))) * 0.7);
	}
	float2 E = float2(0.94 * Q.x - 0.34 * Q.y, 0.34 * Q.x + 0.94 * Q.y); float El = length(E * float2(1.0, 4.6)) / R;
	float Ring = smoothstep(1.32, 1.36, El) * (1.0 - smoothstep(2.06, 2.12, El)) * (0.45 + 0.55 * M.N(float2(El * 46.0, 1.0))) * (1.0 - 0.85 * smoothstep(1.66, 1.68, El) * (1.0 - smoothstep(1.72, 1.74, El)));
	if (E.y < 0.0 || L > 1.0) { C = lerp(C, float3(0.95, 0.80, 0.64), Ring * 0.55); }
}
float2 W = V.xz / (V.y + 0.13);
float Cl = M.Fbm(W * float2(0.9, 2.1) + float2(Clock * 0.006, 0.0) + M.Fbm(W * 1.7) * 0.9);
Cl = smoothstep(0.50, 0.86, Cl) * smoothstep(0.015, 0.13, V.y) * (1.0 - smoothstep(0.45, 0.95, V.y) * 0.7);
C = lerp(C, lerp(float3(0.34, 0.36, 0.42), float3(1.35, 0.84, 0.52), smoothstep(0.0, 0.9, S * S * 0.8 + 0.22)), Cl * 0.82);
C += float3(9.0, 5.4, 2.6) * smoothstep(0.9993, 0.9997, S) + float3(1.4, 0.75, 0.35) * pow(S, 260.0) + float3(0.5, 0.26, 0.12) * pow(S, 28.0);
if (V.y < 0.0) { C = lerp(float3(0.56, 0.40, 0.32), float3(0.16, 0.13, 0.11), 1.0 - smoothstep(-0.25, 0.0, V.y)); }
return C * Bright;
