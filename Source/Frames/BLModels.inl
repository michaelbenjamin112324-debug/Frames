// Made by ArtSource/split_models.py. Centimetres, X forward, Y right, Z up.
// name, bone, class (-1 = everyone), lowest corner and size measured from the bone
static const FBLBodyPart GBodyParts[] =
{
	{ TEXT("SM_Body_Hips"), 0, -1, { -11.75f, -18.10f, -7.08f }, { 24.75f, 36.19f, 18.33f } },
	{ TEXT("SM_Body_Chest"), 1, -1, { -22.27f, -18.09f, -5.50f }, { 38.00f, 36.18f, 33.96f } },
	{ TEXT("SM_Body_Head"), 2, -1, { -12.02f, -10.90f, -5.55f }, { 24.25f, 21.80f, 35.62f } },
	{ TEXT("SM_Body_ArmR"), 3, -1, { -7.16f, -6.20f, -26.10f }, { 17.76f, 18.47f, 34.57f } },
	{ TEXT("SM_Body_ForeR"), 4, -1, { -2.99f, -23.19f, -4.33f }, { 28.53f, 26.50f, 12.35f } },
	{ TEXT("SM_Body_ArmL"), 5, -1, { -7.16f, -9.85f, -24.60f }, { 29.76f, 16.05f, 33.07f } },
	{ TEXT("SM_Body_ForeL"), 6, -1, { -3.29f, -2.93f, -4.37f }, { 32.48f, 35.50f, 11.75f } },
	{ TEXT("SM_Body_LegR"), 7, -1, { -9.08f, -9.09f, -41.60f }, { 21.38f, 20.20f, 49.80f } },
	{ TEXT("SM_Body_ShinR"), 8, -1, { -8.91f, -6.53f, -37.46f }, { 16.67f, 14.83f, 43.21f } },
	{ TEXT("SM_Body_FootR"), 9, -1, { -7.75f, -5.10f, -9.00f }, { 24.50f, 10.20f, 10.30f } },
	{ TEXT("SM_Body_LegL"), 10, -1, { -9.08f, -11.11f, -41.60f }, { 21.38f, 20.20f, 49.80f } },
	{ TEXT("SM_Body_ShinL"), 11, -1, { -8.91f, -8.30f, -37.46f }, { 16.67f, 14.83f, 43.21f } },
	{ TEXT("SM_Body_FootL"), 12, -1, { -7.75f, -5.10f, -9.00f }, { 24.50f, 10.20f, 10.30f } },
	{ TEXT("SM_Body_Gun"), 13, -1, { -27.87f, -2.80f, -13.58f }, { 76.87f, 5.60f, 22.63f } },
	{ TEXT("SM_Marksman_Chest"), 1, 2, { -26.05f, -29.45f, -68.69f }, { 37.82f, 58.86f, 102.76f } },
	{ TEXT("SM_Marksman_Head"), 2, 2, { -17.42f, -12.14f, 1.42f }, { 27.09f, 24.27f, 24.28f } },
	{ TEXT("SM_Rusher_Chest"), 1, 1, { -28.12f, -11.18f, 12.78f }, { 13.79f, 22.36f, 21.10f } },
	{ TEXT("SM_Rusher_Head"), 2, 1, { -14.89f, -1.24f, 20.68f }, { 20.53f, 2.49f, 9.07f } },
	{ TEXT("SM_Rusher_ForeR"), 4, 1, { -1.66f, -2.90f, -1.61f }, { 14.47f, 12.60f, 6.40f } },
	{ TEXT("SM_Rusher_ForeL"), 6, 1, { -2.01f, -11.32f, -1.57f }, { 17.26f, 18.82f, 6.12f } },
	{ TEXT("SM_Rusher_FootR"), 9, 1, { -11.41f, -2.45f, -4.21f }, { 6.08f, 4.90f, 12.32f } },
	{ TEXT("SM_Rusher_FootL"), 12, 1, { -11.41f, -2.45f, -4.21f }, { 6.08f, 4.90f, 12.32f } },
	{ TEXT("SM_Vanguard_Chest"), 1, 0, { -12.61f, -14.36f, 8.50f }, { 28.81f, 28.73f, 27.99f } },
	{ TEXT("SM_Vanguard_ArmR"), 3, 0, { -9.59f, -2.17f, -4.97f }, { 18.18f, 14.39f, 16.42f } },
	{ TEXT("SM_Vanguard_ArmL"), 5, 0, { -9.59f, -12.22f, -4.97f }, { 18.18f, 14.39f, 16.42f } },
};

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
