// What the finished picture is made of: brush strokes, printed dots, one colour in the dark, muted streets under loud neon, or five inks on paper.
float2 Uv = GetViewportUV(Parameters);
float2 Px = View.ViewSizeAndInvSize.zw;
float Scale = View.ViewSizeAndInvSize.y / 1080.0;
float2 At = Uv * View.ViewSizeAndInvSize.xy / Scale; // in pixels of a 1080 line picture
float3 C = SceneTextureLookup(ViewportUVToSceneTextureUV(Uv, 14), 14, false).rgb;
const float3 Eye = float3(0.3, 0.59, 0.11);
if (Paint > 0.01) // of four patches around the pixel the calmest one wins: flat strokes with sharp borders
{
	float3 Best = C; float Calm = 1e9;
	for (int K = 0; K < 4; K++)
	{
		float2 Way = float2(K == 0 || K == 3 ? -1.0 : 1.0, K < 2 ? -1.0 : 1.0);
		float3 Sum = 0.0, Square = 0.0;
		for (int I = 0; I < 4; I++) for (int J = 0; J < 4; J++)
		{
			float3 S = SceneTextureLookup(ViewportUVToSceneTextureUV(Uv + Way * float2(I, J) * Px * Scale * 2.3, 14), 14, false).rgb;
			Sum += S; Square += S * S;
		}
		Sum /= 16.0; Square = abs(Square / 16.0 - Sum * Sum);
		float Busy = Square.r + Square.g + Square.b;
		if (Busy < Calm) { Calm = Busy; Best = Sum; }
	}
	C = lerp(C, Best, Paint);
}
if (Keep > 0.01) // everything grey, only hot colours stay
{
	float L = dot(C, Eye);
	float Hot = saturate((C.r - max(C.g * 1.12, C.b)) * 5.0);
	float3 Grey = L * float3(0.96, 0.99, 1.06);
	C = lerp(C, lerp(Grey, float3(C.r * 1.15, C.g * 0.8, C.b * 0.7), Hot), Keep);
}
if (Mute > 0.01) // the quiet colours go grey, the loud ones get louder: 1 is the look Mike chose, 0.5 is nearer to the street film
{
	float L = dot(C, Eye), Loud = max(C.r, max(C.g, C.b)) - min(C.r, min(C.g, C.b));
	float3 Quiet = lerp(C, L * float3(0.96, 0.99, 1.06), saturate(1.0 - pow(0.15, Mute)));
	C = saturate(lerp(Quiet, L + (C - L) * (1.0 + 0.375 * saturate(Mute)), smoothstep(0.12 * Mute, 0.35 * Mute, Loud)));
	C = lerp(C, C * C * (3.0 - 2.0 * C), saturate(0.575 * Mute)); // black blacks
}
if (Dots > 0.01) // dots that grow in the shadows
{
	float2 R = float2(At.x * 0.866 - At.y * 0.5, At.x * 0.5 + At.y * 0.866) / 5.0;
	float Far = length(frac(R) - 0.5), L = dot(C, Eye);
	float Size = 0.52 * sqrt(saturate((0.34 - L) / 0.34)) * smoothstep(0.0, 0.05, L);
	C *= 1.0 - Dots * (1.0 - smoothstep(Size - 0.10, Size + 0.10, Far)) * step(0.02, Size) * 0.75;
}
if (Print > 0.01) // five inks, mixed by a coarse grid of dots
{
	static const float3 Inks[6] = { float3(0.035, 0.035, 0.085), float3(0.055, 0.19, 0.27), float3(0.02, 0.55, 0.58), float3(0.93, 0.27, 0.07), float3(0.84, 0.07, 0.33), float3(0.96, 0.88, 0.72) };
	float2 R = float2(At.x * 0.7071 - At.y * 0.7071, At.x * 0.7071 + At.y * 0.7071) / 3.2;
	float2 F = abs(frac(R) - 0.5);
	float3 Want = saturate(pow(saturate(C), 0.80) * 1.12 + (F.x + F.y - 0.5) * 0.30);
	float Near = 1e9; float3 Ink = Want;
	for (int I = 0; I < 6; I++)
	{
		float3 Off = Want - Inks[I];
		float Far = dot(Off * Off, float3(0.36, 0.44, 0.20));
		if (Far < Near) { Near = Far; Ink = Inks[I]; }
	}
	C = lerp(C, Ink, Print);
}
return C;
