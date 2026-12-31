// Made by ArtSource/split_models.py. Centimetres, X forward, Y right, Z up.
// name, bone, class, lowest corner and size measured from the bone
static const FBLBodyPart GBodyParts[] =
{
	{ TEXT("SM_Body_Hips"), 0, 0, { -11.75f, -18.10f, -7.08f }, { 24.75f, 36.49f, 18.33f } },
	{ TEXT("SM_Vanguard_Chest"), 1, 0, { -25.65f, -18.09f, -5.50f }, { 43.01f, 36.18f, 44.52f } },
	{ TEXT("SM_Vanguard_Head"), 2, 0, { -12.73f, -12.80f, -5.55f }, { 25.38f, 25.60f, 31.64f } },
	{ TEXT("SM_Vanguard_ArmR"), 3, 0, { -10.94f, -6.20f, -26.10f }, { 21.77f, 20.35f, 38.29f } },
	{ TEXT("SM_Vanguard_ForeR"), 4, 0, { -2.99f, -23.19f, -6.77f }, { 28.53f, 28.37f, 16.98f } },
	{ TEXT("SM_Vanguard_ArmL"), 5, 0, { -10.94f, -14.11f, -24.60f }, { 33.54f, 20.31f, 36.79f } },
	{ TEXT("SM_Vanguard_ForeL"), 6, 0, { -3.29f, -4.08f, -7.01f }, { 32.48f, 36.66f, 16.96f } },
	{ TEXT("SM_Vanguard_LegR"), 7, 0, { -9.27f, -8.35f, -41.60f }, { 23.05f, 21.73f, 52.00f } },
	{ TEXT("SM_Vanguard_ShinR"), 8, 0, { -11.41f, -9.18f, -37.53f }, { 21.46f, 18.70f, 44.67f } },
	{ TEXT("SM_Body_FootR"), 9, 0, { -7.75f, -5.10f, -9.45f }, { 24.50f, 10.20f, 16.95f } },
	{ TEXT("SM_Vanguard_LegL"), 10, 0, { -9.27f, -13.38f, -41.60f }, { 23.05f, 21.73f, 52.00f } },
	{ TEXT("SM_Vanguard_ShinL"), 11, 0, { -11.41f, -9.52f, -37.53f }, { 21.46f, 18.70f, 44.67f } },
	{ TEXT("SM_Body_FootL"), 12, 0, { -7.75f, -5.10f, -9.45f }, { 24.50f, 10.20f, 16.95f } },
	{ TEXT("SM_Body_Gun"), 13, 0, { -27.87f, -2.80f, -13.58f }, { 76.87f, 5.60f, 22.63f } },
	{ TEXT("SM_Rusher_Hips"), 0, 1, { -11.75f, -18.10f, -7.08f }, { 24.75f, 36.49f, 18.33f } },
	{ TEXT("SM_Rusher_Chest"), 1, 1, { -39.15f, -18.09f, -7.97f }, { 53.45f, 36.18f, 42.33f } },
	{ TEXT("SM_Rusher_Head"), 2, 1, { -16.84f, -10.85f, -5.55f }, { 27.43f, 21.71f, 32.74f } },
	{ TEXT("SM_Rusher_ArmR"), 3, 1, { -7.16f, -6.20f, -26.10f }, { 17.98f, 18.95f, 34.57f } },
	{ TEXT("SM_Rusher_ForeR"), 4, 1, { -3.04f, -23.19f, -5.18f }, { 28.58f, 33.59f, 13.60f } },
	{ TEXT("SM_Rusher_ArmL"), 5, 1, { -8.48f, -11.71f, -24.60f }, { 31.08f, 17.91f, 34.64f } },
	{ TEXT("SM_Rusher_ForeL"), 6, 1, { -3.64f, -12.49f, -5.35f }, { 32.83f, 45.06f, 13.39f } },
	{ TEXT("SM_Rusher_LegR"), 7, 1, { -9.27f, -8.35f, -41.60f }, { 22.57f, 20.17f, 52.00f } },
	{ TEXT("SM_Rusher_ShinR"), 8, 1, { -14.80f, -7.77f, -41.36f }, { 23.14f, 15.81f, 48.49f } },
	{ TEXT("SM_Rusher_FootR"), 9, 1, { -9.02f, -5.10f, -9.45f }, { 25.77f, 10.20f, 16.95f } },
	{ TEXT("SM_Rusher_LegL"), 10, 1, { -9.27f, -11.82f, -41.60f }, { 22.57f, 20.17f, 52.00f } },
	{ TEXT("SM_Rusher_ShinL"), 11, 1, { -14.80f, -8.03f, -41.36f }, { 23.14f, 15.81f, 48.49f } },
	{ TEXT("SM_Rusher_FootL"), 12, 1, { -9.02f, -5.10f, -9.45f }, { 25.77f, 10.20f, 16.95f } },
	{ TEXT("SM_Body_Gun"), 13, 1, { -27.87f, -2.80f, -13.58f }, { 76.87f, 5.60f, 22.63f } },
	{ TEXT("SM_Body_Hips"), 0, 2, { -11.75f, -18.10f, -7.08f }, { 24.75f, 36.49f, 18.33f } },
	{ TEXT("SM_Marksman_Chest"), 1, 2, { -26.05f, -29.45f, -68.69f }, { 40.52f, 58.86f, 102.76f } },
	{ TEXT("SM_Marksman_Head"), 2, 2, { -17.42f, -12.14f, -5.55f }, { 29.73f, 24.54f, 42.35f } },
	{ TEXT("SM_Marksman_ArmR"), 3, 2, { -8.86f, -6.20f, -26.10f }, { 19.69f, 18.95f, 35.97f } },
	{ TEXT("SM_Body_ForeR"), 4, 2, { -2.99f, -23.19f, -5.18f }, { 28.53f, 26.50f, 13.57f } },
	{ TEXT("SM_Marksman_ArmL"), 5, 2, { -8.86f, -10.25f, -24.60f }, { 31.46f, 16.45f, 34.47f } },
	{ TEXT("SM_Marksman_ForeL"), 6, 2, { -3.29f, -2.93f, -5.35f }, { 32.48f, 35.50f, 13.76f } },
	{ TEXT("SM_Marksman_LegR"), 7, 2, { -9.27f, -8.35f, -41.60f }, { 21.34f, 21.22f, 52.00f } },
	{ TEXT("SM_Marksman_ShinR"), 8, 2, { -11.41f, -7.77f, -37.53f }, { 19.56f, 15.81f, 44.67f } },
	{ TEXT("SM_Body_FootR"), 9, 2, { -7.75f, -5.10f, -9.45f }, { 24.50f, 10.20f, 16.95f } },
	{ TEXT("SM_Body_LegL"), 10, 2, { -9.27f, -11.74f, -41.60f }, { 21.34f, 20.10f, 52.00f } },
	{ TEXT("SM_Marksman_ShinL"), 11, 2, { -11.41f, -8.03f, -37.53f }, { 19.56f, 15.81f, 44.67f } },
	{ TEXT("SM_Body_FootL"), 12, 2, { -7.75f, -5.10f, -9.45f }, { 24.50f, 10.20f, 16.95f } },
	{ TEXT("SM_Body_Gun"), 13, 2, { -27.87f, -2.80f, -13.58f }, { 76.87f, 5.60f, 22.63f } },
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
