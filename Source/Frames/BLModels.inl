// Made by ArtSource/split_models.py. Centimetres, X forward, Y right, Z up.
// name, bone, class (-1 = everyone), lowest corner and size measured from the bone
static const FBLBodyPart GBodyParts[] =
{
	{ TEXT("SM_Body_Hips"), 0, -1, { -11.75f, -18.10f, -7.08f }, { 24.75f, 36.49f, 18.33f } },
	{ TEXT("SM_Body_Chest"), 1, -1, { -22.27f, -18.09f, -5.50f }, { 34.38f, 36.18f, 33.96f } },
	{ TEXT("SM_Body_Head"), 2, -1, { -7.18f, -6.04f, -5.55f }, { 12.75f, 12.09f, 10.06f } },
	{ TEXT("SM_Body_ArmR"), 3, -1, { -7.16f, -6.20f, -26.10f }, { 17.98f, 18.95f, 34.57f } },
	{ TEXT("SM_Body_ForeR"), 4, -1, { -2.99f, -23.19f, -5.18f }, { 28.53f, 26.50f, 13.57f } },
	{ TEXT("SM_Body_ArmL"), 5, -1, { -7.16f, -10.25f, -24.60f }, { 29.76f, 16.45f, 33.07f } },
	{ TEXT("SM_Body_ForeL"), 6, -1, { -3.29f, -2.93f, -5.35f }, { 32.48f, 35.50f, 13.39f } },
	{ TEXT("SM_Body_LegR"), 7, -1, { -9.27f, -8.35f, -41.60f }, { 21.34f, 20.10f, 52.00f } },
	{ TEXT("SM_Body_ShinR"), 8, -1, { -11.41f, -7.77f, -37.53f }, { 19.56f, 15.81f, 44.67f } },
	{ TEXT("SM_Body_FootR"), 9, -1, { -7.75f, -5.10f, -9.45f }, { 24.50f, 10.20f, 16.95f } },
	{ TEXT("SM_Body_LegL"), 10, -1, { -9.27f, -11.74f, -41.60f }, { 21.34f, 20.10f, 52.00f } },
	{ TEXT("SM_Body_ShinL"), 11, -1, { -11.41f, -8.03f, -37.53f }, { 19.56f, 15.81f, 44.67f } },
	{ TEXT("SM_Body_FootL"), 12, -1, { -7.75f, -5.10f, -9.45f }, { 24.50f, 10.20f, 16.95f } },
	{ TEXT("SM_Body_Gun"), 13, -1, { -27.87f, -2.80f, -13.58f }, { 76.87f, 5.60f, 22.63f } },
	{ TEXT("SM_Marksman_Chest"), 1, 2, { -26.05f, -29.45f, -68.69f }, { 40.52f, 58.86f, 102.76f } },
	{ TEXT("SM_Marksman_Head"), 2, 2, { -17.42f, -12.14f, 1.42f }, { 29.73f, 24.54f, 35.38f } },
	{ TEXT("SM_Marksman_ArmR"), 3, 2, { -8.86f, -2.88f, -3.91f }, { 15.73f, 11.04f, 13.78f } },
	{ TEXT("SM_Marksman_ArmL"), 5, 2, { -8.86f, -8.16f, -3.91f }, { 15.73f, 11.04f, 13.78f } },
	{ TEXT("SM_Marksman_ForeL"), 6, 2, { 5.82f, -0.60f, -2.98f }, { 19.27f, 19.99f, 11.40f } },
	{ TEXT("SM_Marksman_LegR"), 7, 2, { -4.52f, 7.26f, -22.27f }, { 13.67f, 5.60f, 12.30f } },
	{ TEXT("SM_Marksman_ShinR"), 8, 2, { 1.21f, -7.02f, -17.62f }, { 6.91f, 14.48f, 23.21f } },
	{ TEXT("SM_Marksman_ShinL"), 11, 2, { 1.21f, -7.46f, -17.62f }, { 6.91f, 14.48f, 23.21f } },
	{ TEXT("SM_Rusher_Hips"), 0, 1, { -6.21f, -18.07f, 2.90f }, { 14.91f, 36.15f, 7.20f } },
	{ TEXT("SM_Rusher_Chest"), 1, 1, { -39.15f, -14.37f, -7.97f }, { 53.45f, 28.74f, 42.33f } },
	{ TEXT("SM_Rusher_Head"), 2, 1, { -16.84f, -10.85f, 3.85f }, { 27.43f, 21.71f, 23.34f } },
	{ TEXT("SM_Rusher_ArmR"), 3, 1, { -3.04f, -2.36f, -16.27f }, { 11.79f, 11.98f, 10.65f } },
	{ TEXT("SM_Rusher_ForeR"), 4, 1, { -3.04f, -18.07f, -1.91f }, { 22.48f, 28.46f, 10.32f } },
	{ TEXT("SM_Rusher_ArmL"), 5, 1, { -8.48f, -11.71f, -2.88f }, { 15.69f, 11.01f, 12.92f } },
	{ TEXT("SM_Rusher_ForeL"), 6, 1, { -3.64f, -12.49f, -2.69f }, { 21.73f, 32.10f, 9.83f } },
	{ TEXT("SM_Rusher_LegR"), 7, 1, { 2.97f, -6.94f, -22.49f }, { 10.33f, 18.75f, 10.43f } },
	{ TEXT("SM_Rusher_ShinR"), 8, 1, { -14.80f, -3.86f, -41.36f }, { 23.14f, 7.71f, 48.01f } },
	{ TEXT("SM_Rusher_FootR"), 9, 1, { -9.02f, -3.83f, -5.27f }, { 23.82f, 7.65f, 4.56f } },
	{ TEXT("SM_Rusher_LegL"), 10, 1, { 2.97f, -11.82f, -22.49f }, { 10.33f, 18.75f, 10.43f } },
	{ TEXT("SM_Rusher_ShinL"), 11, 1, { -14.80f, -3.86f, -41.36f }, { 23.14f, 7.71f, 48.01f } },
	{ TEXT("SM_Rusher_FootL"), 12, 1, { -9.02f, -3.83f, -5.27f }, { 23.82f, 7.65f, 4.56f } },
	{ TEXT("SM_Vanguard_Chest"), 1, 0, { -25.65f, -16.30f, -2.97f }, { 43.01f, 32.60f, 41.99f } },
	{ TEXT("SM_Vanguard_Head"), 2, 0, { -12.73f, -12.80f, 3.00f }, { 25.38f, 25.60f, 23.09f } },
	{ TEXT("SM_Vanguard_ArmR"), 3, 0, { -10.94f, -1.22f, -11.77f }, { 20.89f, 15.37f, 23.96f } },
	{ TEXT("SM_Vanguard_ForeR"), 4, 0, { 2.25f, -7.67f, -6.77f }, { 13.69f, 12.84f, 16.98f } },
	{ TEXT("SM_Vanguard_ArmL"), 5, 0, { -10.94f, -14.11f, -11.77f }, { 20.89f, 15.33f, 23.96f } },
	{ TEXT("SM_Vanguard_ForeL"), 6, 0, { 3.43f, -4.08f, -7.01f }, { 15.34f, 16.98f, 16.96f } },
	{ TEXT("SM_Vanguard_LegR"), 7, 0, { 1.94f, -6.10f, -21.91f }, { 11.84f, 19.48f, 18.11f } },
	{ TEXT("SM_Vanguard_ShinR"), 8, 0, { -1.76f, -9.18f, -35.73f }, { 11.81f, 18.70f, 42.85f } },
	{ TEXT("SM_Vanguard_LegL"), 10, 0, { 1.94f, -13.38f, -21.91f }, { 11.84f, 19.48f, 18.11f } },
	{ TEXT("SM_Vanguard_ShinL"), 11, 0, { -1.76f, -9.52f, -35.73f }, { 11.81f, 18.70f, 42.85f } },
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
