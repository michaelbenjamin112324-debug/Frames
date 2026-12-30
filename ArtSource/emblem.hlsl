// Red is the main colour, green the ground colour inside the drawing, blue the shade.
float Sum = max(Mask.r + Mask.g + Mask.b, 0.001);
float3 Ink = (Main * Mask.r + Ground * Mask.g + Shade * Mask.b) / Sum;
return lerp(Back, Ink, saturate(Cover));
