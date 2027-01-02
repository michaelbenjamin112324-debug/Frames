// Made by ArtSource/Blender/make_guns.py, in centimetres and in the order of BLWeapons::Guns.
// back, bottom, length | muzzle X Z | optic X, top Z | foregrip X, underside Z | magazine X, bottom Z (0 = none)
static const FBLGunFit GGunFits[] =
{
	{ -38.7, -20.1, 84.7,  46.0, 2.1,  -5.0, 5.5,  20.0, -0.6,  2.0, -19.6 }, // AR
	{ -39.3, -12.2, 81.4,  42.0, 2.6,  -4.0, 5.0,  21.5, -2.6,  0.0, 0.0 }, // Shotgun
	{ -33.2, -25.2, 70.2,  37.0, 2.2,  -5.0, 5.2,  18.0, -0.3,  1.4, -24.4 }, // SMG
	{ -45.7, -14.7, 122.2,  76.5, 2.6,  -1.0, 5.2,  16.0, -2.2,  0.6, -14.6 }, // Sniper
	{ -40.5, -17.8, 106.1,  65.6, 2.2,  -3.0, 5.6,  18.0, -0.6,  1.0, -17.6 }, // DMR
	{ -29.9, -23.5, 56.3,  26.4, 2.2,  -6.0, 5.3,  13.0, -2.6,  2.3, -22.8 }, // Compact
	{ -18.8, -12.7, 28.5,  9.6, 2.7,  -13.0, 4.5,  -10.0, -6.6,  0.0, 0.0 }, // Pistol
};
