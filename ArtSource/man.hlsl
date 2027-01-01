// A soldier's baked pictures in the colours of his team. Mix: rough, metal, how much of the spot is painted.
OutRough = clamp(Mix.r, 0.05, 1.0);
OutMetal = Mix.g;
return Pic * lerp(1.0, Paint * 1.55, Mix.b);
