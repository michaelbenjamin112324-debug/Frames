// Checks the weapon balance in Source/Frames/BLWeaponData.h for every gun with every set of attachments that fits it.
// g++ -std=c++20 Tests/balance_test.cpp -o balance && ./balance
#include <algorithm>
#include <cstdio>
#include <vector>
#define TCHAR char
#define TEXT(x) x
#include "../Source/Frames/BLWeaponData.h"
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

	// A class is as good as the better of its two guns. Every choice the player can make counts.
	std::printf("\n\nBest gun of each class, body shots, over all its builds");
	float Lo[3][61], Hi[3][61];
	for (int K = 0; K < NumClasses; ++K) for (int M = 1; M <= 60; ++M)
	{
		// The class is worst with the slowest build in both slots, best with the fastest in either.
		float Slow = 9, Fast = 9;
		for (int W = 0; W < 2; ++W)
		{
			float S = 0, F = 9;
			for (int O = 0; O < 2; ++O) if (Classes[K].Options[W][O] != None) for (auto& B : All[Classes[K].Options[W][O]]) { S = std::max(S, B.TimeToKill(M)); F = std::min(F, B.TimeToKill(M)); }
			Slow = std::min(Slow, S); Fast = std::min(Fast, F);
		}
		Lo[K][M] = Fast; Hi[K][M] = Slow;
	}
	for (int K = 0; K < NumClasses; ++K) { std::printf("\n%-15s", Classes[K].Name); for (float M : Metres) Lo[K][int(M)] == Hi[K][int(M)] ? std::printf("%8.0f", Lo[K][int(M)] * 1000) : std::printf(" %3.0f-%3.0f", Lo[K][int(M)] * 1000, Hi[K][int(M)] * 1000); }
	std::puts("\n");

	const auto Wins = [&](int Home, float M) { bool b = true; for (auto& Mine : All[Home]) for (int G = 0; G < NumGuns; ++G) if (G != Home) for (auto& S : All[G]) b &= Mine.TimeToKill(M) < S.TimeToKill(M); return b; };
	Check(Wins(Shotgun, 4), "Shotgun is fastest at 4 m, against every build");
	Check(Wins(SMG, 8), "SMG is fastest at 8 m, against every build");
	Check(Wins(AR, 20), "Assault rifle is fastest at 20 m, against every build");
	Check(Wins(DMR, 45), "DMR is fastest at 45 m, against every build");
	bool bHeads = true;
	for (auto& Mine : All[DMR]) for (int G = 0; G < NumGuns; ++G) if (G != DMR && G != Sniper) for (auto& S : All[G]) bHeads &= Mine.TimeToKill(45) < S.TimeToKill(45, true);
	Check(bHeads, "DMR body shots at 45 m beat everyone's headshots, sniper aside");

	float Worst = 0; int At = 0;
	for (int M = 1; M <= 60; ++M) { float L = 9, H = 0; for (int K = 0; K < 3; ++K) { L = std::min(L, Lo[K][M]); H = std::max(H, Hi[K][M]); } if (H / L > Worst) { Worst = H / L; At = M; } }
	std::printf("      worst class / best class, worst case: %.2f at %d m\n", Worst, At);
	Check(Worst <= 2.0f, "No class is ever more than twice as slow to kill, whatever it brought");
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
	for (int K = 0; K < NumClasses; ++K)
	{
		FClassSetup Bad; Bad.Weapons[0] = { 99, { 9, -3, 7, 1, 1 } }; Bad.Weapons[1] = { Classes[K].Options[1][0], { 2, 3, 3, 3, 3 } };
		for (const FClassSetup& Setup : { Repair(K, Bad), Repair(K, Defaults[K]) }) for (int W = 0; W < 2; ++W)
		{
			bRepair &= ClassHas(K, W, Setup.Weapons[W].Gun);
			for (int Slot = 0; Slot < NumSlots; ++Slot) bRepair &= Fits(Setup.Weapons[W].Gun, Slot, Setup.Weapons[W].Parts[Slot]);
		}
		for (int W = 0; W < 2; ++W) for (int Slot = 0; Slot < NumSlots; ++Slot) bRepair &= Repair(K, Defaults[K]).Weapons[W].Parts[Slot] == Defaults[K].Weapons[W].Parts[Slot];
	}
	Check(bRepair, "Broken save files are repaired, starting classes are legal");
	return Failed;
}
