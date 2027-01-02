// g++ -std=c++20 Tests/air_test.cpp -o air && ./air [out.wav]    What the synthesized wind must do, without Unreal.
#include "../Source/Frames/World/BLAirDsp.h"
#include <cstdio>
#include <vector>
static int Bad = 0;
static void Check(bool bOk, const char* What) { std::printf("%s  %s\n", bOk ? "ok   " : "FAIL ", What); Bad += !bOk; }
static float Rms(const std::vector<float>& A, size_t From, size_t To) { double S = 0; for (size_t I = From; I < To; ++I) { S += A[I] * A[I]; } return static_cast<float>(std::sqrt(S / (To - From))); }
static float Bright(const std::vector<float>& A, size_t From, size_t To) { double D = 0, S = 0; for (size_t I = From + 2; I < To; I += 2) { D += std::pow(A[I] - A[I - 2], 2); S += A[I] * A[I]; } return static_cast<float>(std::sqrt(D / S)); }
int main(int Count, char** Words)
{
	const int Rate = 48000; const size_t Second = Rate * 2;
	FBLAirDsp Air; Air.Start(Rate); std::vector<float> All(Second * 10); float Peak = 0;
	for (int Part = 0; Part < 1000; ++Part) // blocks of 480 frames, as the mixer asks for them
	{
		const float T = Part * 0.01f; Air.Speed = T < 1 ? 0 : T < 3 ? 0.4f : T < 6 ? 1.f : 0.f; Air.Strain = T > 7 ? 1.f : 0.f;
		Air.Fill(&All[Part * 960], 960);
	}
	bool bFinite = true; for (float V : All) { bFinite &= std::isfinite(V); Peak = std::fmax(Peak, std::fabs(V)); }
	Check(bFinite, "every sample is a number"); Check(Peak < 1.f, "never clips"); Check(Rms(All, 0, Second) < 1e-4f, "silent when standing");
	const float Slow = Rms(All, Second * 2, Second * 3), Fast = Rms(All, Second * 5, Second * 6);
	std::printf("       level at 40 %% %.4f, at full speed %.4f, peak %.2f\n", Slow, Fast, Peak);
	Check(Fast > Slow * 3, "much louder at full speed"); Check(Bright(All, Second * 5, Second * 6) > Bright(All, Second * 2, Second * 3) * 1.2f, "brighter at full speed");
	Check(Rms(All, Second * 65 / 10, Second * 7) < Fast * 0.25f, "dies down after stopping"); Check(Rms(All, Second * 8, Second * 10) > 0.02f, "the heart can be heard");
	if (Count > 1) { FILE* F = std::fopen(Words[1], "wb"); const unsigned N = static_cast<unsigned>(All.size() * 2), H[11] = { 0x46464952u, 36 + N, 0x45564157u, 0x20746d66u, 16, 0x00020001u, Rate, Rate * 4, 0x00100004u, 0x61746164u, N }; std::fwrite(H, 4, 11, F); for (float V : All) { const short S = static_cast<short>(V * 32767); std::fwrite(&S, 2, 1, F); } std::fclose(F); }
	std::printf("%d failed\n", Bad); return Bad;
}
