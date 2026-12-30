// Made by ArtSource/prepare_guns.py, in centimetres and in the order of BLWeapons::Guns.
// back, bottom, length | muzzle X Z | optic X, top Z | foregrip X, underside Z | magazine X, bottom Z (0 = none)
static const FBLGunFit GGunFits[] =
{
	{ -39.6, -19.1, 80.0,  40.4, 6.5,  -2.8, 8.7,  29.2, -4.5,  13.6, -19.1 }, // AR
	{ -29.2, -15.8, 50.0,  20.8, 4.0,  6.8, 10.9,  9.8, -6.2,  0.0, 0.0 }, // Shotgun
	{ -40.6, -14.3, 68.0,  27.4, 5.6,  -5.2, 8.5,  18.6, -2.5,  7.0, -14.3 }, // SMG
	{ -53.4, -14.9, 120.0,  66.6, 3.0,  -3.0, 11.4,  21.0, -9.5,  0.0, 0.0 }, // Sniper
	{ -40.1, -18.0, 104.0,  63.9, -0.8,  3.6, 6.4,  24.4, -7.1,  3.6, -18.0 }, // DMR
	{ -37.5, -20.2, 52.0,  14.5, 4.2,  -2.1, 8.5,  -1.1, -4.1,  7.2, -20.2 }, // Compact
	{ -17.4, -12.7, 34.0,  16.6, 4.5,  1.3, 7.1,  7.0, -4.8,  0.0, 0.0 }, // Pistol
};
