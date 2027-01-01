// Made by ArtSource/split_models.py. Centimetres, X forward, Y right, Z up.

// where each bone sits when the soldier stands still, measured from between the feet
static const FVector GBoneRest[] =
{
	FVector(0.00, 0.00, 84.00), // hips
	FVector(0.00, 0.00, 100.00), // chest
	FVector(1.00, 0.00, 130.00), // head
	FVector(0.00, 22.50, 120.00), // armR
	FVector(6.00, 30.00, 98.50), // foreR
	FVector(2.00, -22.50, 120.00), // armL
	FVector(20.00, -27.00, 100.00), // foreL
	FVector(0.00, 10.00, 82.00), // legR
	FVector(2.50, 11.50, 46.00), // shinR
	FVector(-2.00, 12.00, 9.00), // footR
	FVector(0.00, -10.00, 82.00), // legL
	FVector(2.50, -11.50, 46.00), // shinL
	FVector(-2.00, -12.00, 9.00), // footL
	FVector(25.00, 10.00, 108.00), // gun
};

// hands, scenery and loose props: lowest corner and size measured from their own origin
static const FBLModelFit GModelFits[] =
{
	{ TEXT("SM_HandL"), { -30.36f, -17.97f, -21.68f }, { 34.88f, 23.48f, 25.69f } },
	{ TEXT("SM_HandR"), { -32.76f, -4.12f, -19.85f }, { 39.66f, 19.28f, 25.16f } },
	{ TEXT("SM_Canister"), { -17.23f, -17.50f, -31.00f }, { 34.47f, 35.00f, 62.00f } },
	{ TEXT("SM_Case"), { -31.00f, -24.50f, -19.50f }, { 62.00f, 49.00f, 39.00f } },
	{ TEXT("SM_Crane"), { -3100.00f, -1027.34f, -9.56f }, { 7400.00f, 2054.67f, 5029.56f } },
	{ TEXT("SM_Lamp"), { 0.00f, -74.34f, -14.50f }, { 78.26f, 148.68f, 22.50f } },
	{ TEXT("SM_Pipes"), { -2.00f, -50.00f, -400.00f }, { 47.50f, 100.00f, 800.00f } },
	{ TEXT("SM_Ship"), { -1071.75f, -902.00f, -195.00f }, { 2276.01f, 1804.00f, 555.00f } },
	{ TEXT("SM_Spire"), { -2663.82f, -2631.22f, -100.00f }, { 5327.64f, 5262.43f, 13100.00f } },
	{ TEXT("SM_Vent"), { -1.00f, -100.00f, -70.00f }, { 28.00f, 200.00f, 140.00f } },
};
