// Checks the weapon balance in Source/Frames/Guns/BLWeaponData.h for every gun with every set of attachments that fits it.
// g++ -std=c++20 Tests/balance_test.cpp -o balance && ./balance
#include <algorithm>
#include <cstdio>
#include <vector>
#define TCHAR char
#define TEXT(x) x
#include "../Source/Frames/Guns/BLWeaponData.h"
using namespace BLWeapons;

int Failed = 0;
void Check(bool bOk, const char* What) { std::printf("%s  %s\n", bOk ? "ok  " : "FAIL", What); Failed += !bOk; }

int main()
{
	std::vector<std::vector<FStats>> All(NumGuns);
	size_t Total = 0;
	for (int G = 0; G < NumGuns; ++G)
	{
		for (int A = 0; A < 4; ++A) for (int B = 0; B < 4; ++B) for (int C = 0; C < 4; ++C) for (int D = 0; D < 4; ++D) for (int E = 0; E < 4; ++E)
			if (Fits(G, 0, A) && Fits(G, 1, B) && Fits(G, 2, C) && Fits(G, 3, D) && Fits(G, 4, E)) All[G].push_back(Build({ G, { A, B, C, D, E } }));
		Total += All[G].size();
	}
	const float Metres[] = { 3, 8, 12, 20, 30, 45, 60 };
	std::printf("%zu builds\n\nKill time in ms, body shots, standard guns (shotgun: all pellets)\n%-15s", Total, "");
	for (float M : Metres) std::printf("%7.0fm", M);
	for (int Head = 0; Head < 2; ++Head)
	{
		if (Head) std::printf("\n\nHeadshots only");
		for (int G = 0; G < NumGuns; ++G) { std::printf("\n%-15s", Guns[G].Name); for (float M : Metres) std::printf("%8.0f", Build({ G, {} }).TimeToKill(M, Head) * 1000); }
	}

	std::puts("\n");

	const auto Wins = [&](int Home, float M) { bool b = true; for (auto& Mine : All[Home]) for (int G = 0; G < NumGuns; ++G) if (G != Home) for (auto& S : All[G]) b &= Mine.TimeToKill(M) < S.TimeToKill(M); return b; };
	Check(Wins(Shotgun, 4), "Shotgun is fastest at 4 m, against every build");
	Check(Wins(SMG, 8), "SMG is fastest at 8 m, against every build");
	Check(Wins(AR, 20), "Assault rifle is fastest at 20 m, against every build");
	Check(Wins(DMR, 45), "DMR is fastest at 45 m, against every build");
	bool bHeads = true;
	for (auto& Mine : All[DMR]) for (int G = 0; G < NumGuns; ++G) if (G != DMR && G != Sniper) for (auto& S : All[G]) bHeads &= Mine.TimeToKill(45) < S.TimeToKill(45, true);
	Check(bHeads, "DMR body shots at 45 m beat everyone's headshots, sniper aside");

	bool bOne = true, bSniper = true, bBackup = true, bPure = true, bMag = true, bTrade = true, bRepair = true;
	for (int G = 0; G < NumGuns; ++G) for (auto& S : All[G])
	{
		for (int M = 1; M <= 120; ++M)
		{
			if (G != Sniper) bOne &= S.ShotsToKill(M, true) >= 2;
			else bSniper &= S.ShotsToKill(M, true) == 1 && S.ShotsToKill(M) == 2;
		}
		bPure &= S.Gun.ShotsPerSecond == Guns[G].ShotsPerSecond && std::equal(S.Gun.Damage, S.Gun.Damage + 3, Guns[G].Damage);
		bMag &= S.Gun.Magazine >= 2 * S.ShotsToKill(G == Shotgun ? 4.f : G == SMG || G == Compact ? 6.f : 20.f);
	}
	for (float M : { 8.f, 20.f, 45.f }) for (int G : { int(Compact), int(Pistol) }) bBackup &= Build({ G, {} }).TimeToKill(M) > std::min({ Build({ SMG, {} }).TimeToKill(M), Build({ AR, {} }).TimeToKill(M), Build({ DMR, {} }).TimeToKill(M) });
	Check(bOne, "Only the sniper can kill with one shot");
	Check(bSniper, "Sniper: always one to the head, always two to the body");
	Check(bBackup, "Backups never beat the best primary at 8, 20 and 45 m");
	Check(bPure, "No attachment changes damage or fire rate");
	Check(bMag, "Every build can win two fights at its own range on one magazine");
	for (int Slot = 0; Slot < NumSlots; ++Slot) for (int I = 1; I < 4 && Attachments[Slot][I].Name; ++I)
	{
		const auto& P = Attachments[Slot][I];
		const bool bPro = P.Range > 1 || P.RecoilUp < 1 || P.RecoilSide < 1 || P.HipSpread < 1 || P.AimTime < 1 || P.Mobility > 1 || P.Magazine > 1 || P.Reload < 1 || P.Noise < 1 || P.Head > 1 || (Slot == Optic && P.AimFov < 75);
		const bool bCon = P.Range < 1 || P.RecoilUp > 1 || P.RecoilSide > 1 || P.HipSpread > 1 || P.AimTime > 1 || P.Mobility < 1 || P.Magazine < 1 || P.Reload > 1;
		if (!(bPro && bCon)) { bTrade = false; std::printf("      one-sided: %s\n", P.Name); }
	}
	Check(bTrade, "Every attachment has an upside and a downside");
	const auto Legal = [](const FFrameSetup& S)
	{
		bool b = S.Weapons[0].Gun != S.Weapons[1].Gun && S.Gear[0] != S.Gear[1] && S.Trait >= 0 && S.Trait < NumTraits;
		for (int Part = 0; Part < NumBody; ++Part) b = b && S.Suit.Look[Part] >= 0 && S.Suit.Look[Part] < NumLooks && S.Suit.Color[Part] >= 0 && S.Suit.Color[Part] < NumColors;
		for (const FWeaponSetup& Weapon : S.Weapons) { b = b && Weapon.Gun >= 0 && Weapon.Gun < NumGuns; for (int Slot = 0; b && Slot < NumSlots; ++Slot) b = Fits(Weapon.Gun, Slot, Weapon.Parts[Slot]); }
		for (const int Kind : S.Gear) b = b && Kind > NoGear && Kind < NumGearKinds;
		return b;
	};
	const auto Same = [](const FFrameSetup& A, const FFrameSetup& B)
	{
		bool b = A.Trait == B.Trait && A.Suit == B.Suit && std::equal(A.Gear, A.Gear + NumGear, B.Gear);
		for (int W = 0; W < 2; ++W) b = b && A.Weapons[W].Gun == B.Weapons[W].Gun && std::equal(A.Weapons[W].Parts, A.Weapons[W].Parts + NumSlots, B.Weapons[W].Parts);
		return b;
	};
	bRepair &= Legal(Default) && Same(Repair(Default), Default);
	// Everything a file could say, right or wrong
	for (int A = -1; A <= NumGuns; ++A) for (int B = -1; B <= NumGuns; ++B) for (int P = -3; P <= 9; ++P) for (int G = -1; G <= 9; ++G) for (int H = -1; H <= 9; ++H)
	{
		FFrameSetup Try; Try.Weapons[0].Gun = A; Try.Weapons[1].Gun = B; Try.Gear[0] = G; Try.Gear[1] = H; Try.Trait = P; Try.Suit.Set(-1, G, P); Try.Suit.Set(BodyLegs, P, G);
		for (int Slot = 0; Slot < NumSlots; ++Slot) { Try.Weapons[0].Parts[Slot] = P; Try.Weapons[1].Parts[Slot] = 3 - P; }
		const FFrameSetup Fixed = Repair(Try);
		bRepair &= Legal(Fixed) && Same(Repair(Fixed), Fixed) && (A < 0 || A >= NumGuns || Fixed.Weapons[0].Gun == A) && (P < 0 || P >= NumTraits || Fixed.Trait == P);
	}
	for (const FSkin& Skin : Skins) { FFrameSetup Try = Default; Try.Suit = Skin.Suit; bRepair &= Legal(Try); }
	Check(bRepair, "Broken save files are repaired, legal setups stay as they are");
	return Failed;
}
