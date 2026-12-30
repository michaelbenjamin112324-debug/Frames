float3 H = max(HalfSize, 0.5);
float3 P = LocalPos * (H / 50.0);
float3 Q = abs(P) / H;
float3 S = float3(P.x < 0.0 ? -1.0 : 1.0, P.y < 0.0 ? -1.0 : 1.0, P.z < 0.0 ? -1.0 : 1.0);
float3 N; float2 UV; float3 E = H - abs(P);
float Side = 1.0;
if (Q.z >= Q.x && Q.z >= Q.y) { N = float3(0.0, 0.0, S.z); UV = P.xy; E.z = 999.0; Side = 0.0; }
else if (Q.x >= Q.y) { N = float3(S.x, 0.0, 0.0); UV = float2(P.y, -P.z); E.x = 999.0; }
else { N = float3(0.0, S.y, 0.0); UV = float2(P.x, -P.z); E.y = 999.0; }
float3 C = Texture2DSample(TexC, TexCSampler, UV / Tile).rgb;
float3 M = Texture2DSample(TexM, TexMSampler, UV / Tile).rgb;
float3 Far = Texture2DSample(TexC, TexCSampler, UV / (Tile * 5.3) + 0.37).rgb;
float2 T = (M.rg * 2.0 - 1.0) * 1.1;
float3 Nd = Side < 0.5 ? float3(T.x, T.y, 0.0) : (abs(N.x) > 0.5 ? float3(0.0, T.x, -T.y) : float3(T.x, 0.0, -T.y));
float R = min(3.0, min(H.x, min(H.y, H.z)) * 0.3);
float3 B = saturate(1.0 - E / R);
float Edge = min(E.x, min(E.y, E.z));
float Smallest = min(H.x, min(H.y, H.z));
float WearW = min(7.0, Smallest * 0.35);
float Worn = Wear * smoothstep(0.42, 0.62, (1.0 - saturate(Edge / WearW)) * 0.75 + (0.5 - C.g) * 1.5 + (Far.g - 0.5) * 0.8);
float3 Base = Color * C * 2.0 * lerp(0.78, 1.18, Far.g);
float Grime = Side * saturate(1.0 - (P.z + H.z) / 90.0) * step(60.0, H.z) * 0.45;
Base = lerp(Base, Base * float3(0.42, 0.37, 0.31), Grime * (0.5 + Far.g));
Base = lerp(Base, WornColor, Worn);
OutNormal = normalize(N + Nd * (1.0 - Worn * 0.5) + S * B * B * 0.9) / (H / 50.0);
OutRough = saturate(lerp(M.b * Rough, 0.38, Worn) + Grime * 0.2);
OutMetal = lerp(Metal, 0.9, Worn * WornMetal);
return Base;
