// What bodies must do, without Unreal. From the project's folder:
//   g++ -std=c++20 -O2 -msse4.2 -DNDEBUG -fno-rtti -ISource/FramesPhysics Tests/physics_test.cpp Source/FramesPhysics/BLPhysics.cpp $(find Source/FramesPhysics/Jolt -name "*.cpp") -o physics -lpthread && ./physics
#include "../Source/FramesPhysics/BLPhysics.h"
#include "../Source/Frames/Body/BLManShape.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
static int Bad = 0;
static void Check(bool bOk, const char* What) { std::printf("%s  %s\n", bOk ? "ok   " : "FAIL ", What); Bad += !bOk; }
static double Dist(const double* A, const double* B) { return std::sqrt((A[0] - B[0]) * (A[0] - B[0]) + (A[1] - B[1]) * (A[1] - B[1]) + (A[2] - B[2]) * (A[2] - B[2])); }
static void Floor(FBLPhysics& World) { FBLPlace At; At.At[2] = -50; const float Half[3] = { 5000, 5000, 50 }; World.AddWall(At, Half); World.Ready(); }
static std::vector<FBLLimb> Standing(double Up = 0) { std::vector<FBLLimb> Man; for (int I = 0; I < BLMan::NumLimbs; ++I) { Man.push_back(BLMan::AtRest(I, Up)); } return Man; }

struct FFall { double Settled = -1, Lowest = 1e9, Loosest = 0, Far = 0, Head = 0; bool bSound = true; };
static FFall Fall(float PushX, float PushZ, float Grip, double Up = 0)
{
	FBLPhysics World; Floor(World);
	const std::vector<FBLLimb> Man = Standing(Up);
	const int First = World.AddMan(Man.data(), BLMan::NumLimbs);
	const float Push[3] = { PushX, 0, PushZ };
	for (int I = 0; I < BLMan::NumLimbs; ++I) { World.Push(First + I, Push); }
	FFall Out; double Calm = 0;
	for (int Frame = 0; Frame < 60 * 6; ++Frame)
	{
		const double Age = Frame / 60.0;
		World.Hold(First, Age < 0.4 ? 1.f : Grip);
		World.Step(1.f / 60);
		float V[3]; World.Speed(First + 1, V);
		const double Fast = std::sqrt(V[0] * V[0] + V[1] * V[1] + V[2] * V[2]);
		Calm = Fast < 40 ? Calm + 1.0 / 60 : 0;
		if (Calm > 0.3 && Out.Settled < 0) { Out.Settled = Age; }
		for (int I = 0; I < BLMan::NumLimbs; ++I)
		{
			if (Man[I].Mass <= 0) { continue; }
			const FBLPlace P = World.Where(First + I);
			Out.bSound &= std::isfinite(P.At[0]) && std::isfinite(P.Turn[3]);
			Out.Lowest = std::fmin(Out.Lowest, P.At[2]);
			if (Man[I].Parent >= 0) // the joint, as both limbs see it
			{
				double A[3], B[3]; BLMan::Seen(Man[I].Place, Man[I].Joint, P, A); const FBLPlace Q = World.Where(First + Man[I].Parent); BLMan::Seen(Man[Man[I].Parent].Place, Man[I].Joint, Q, B);
				Out.Loosest = std::fmax(Out.Loosest, Dist(A, B));
			}
		}
	}
	const FBLPlace Hips = World.Where(First), Head = World.Where(First + 2); Out.Far = Hips.At[0]; Out.Head = Head.At[2];
	return Out;
}

/** Hips one way, chest the other, as a man does who runs sideways. How far does a joint open in the first half second? */
static double Twisted(float Yaw)
{
	FBLPhysics World; Floor(World);
	std::vector<FBLLimb> Man = Standing(1);
	const float Turn[4] = { 0, 0, std::sin(Yaw / 2), std::cos(Yaw / 2) };
	for (int I = 0; I < BLMan::NumLimbs; ++I) // the hips and legs turn, the rest stays
	{
		const bool bLow = I == 0 || (I >= BLMan::LegR && I <= BLMan::FootL);
		if (!bLow) { if (Man[I].Parent == 0) { for (int K = 0; K < 4; ++K) { Man[I].Parents[K] = Turn[K]; } } continue; }
		double At[3], Joint[3]; BLMan::Turned(Turn, Man[I].Place.At, At); BLMan::Turned(Turn, Man[I].Joint, Joint); float Q[4]; BLMan::Times(Turn, Man[I].Place.Turn, Q);
		for (int K = 0; K < 3; ++K) { Man[I].Place.At[K] = At[K]; Man[I].Joint[K] = Joint[K]; }
		for (int K = 0; K < 4; ++K) { Man[I].Place.Turn[K] = Q[K]; Man[I].Own[K] = Turn[K]; if (I) { Man[I].Parents[K] = Turn[K]; } }
	}
	const int First = World.AddMan(Man.data(), BLMan::NumLimbs); World.Hold(First, 1.f);
	double Loosest = 0;
	for (int Frame = 0; Frame < 100; ++Frame)
	{
		World.Step(0.005f);
		for (int I = 1; I < BLMan::NumLimbs; ++I)
		{
			const int P = Man[I].Parent; if (Man[I].Mass <= 0 || P < 0) { continue; }
			double A[3], B[3]; BLMan::Seen(Man[I].Place, Man[I].Joint, World.Where(First + I), A); BLMan::Seen(Man[P].Place, Man[I].Joint, World.Where(First + P), B); Loosest = std::fmax(Loosest, Dist(A, B));
		}
	}
	return Loosest;
}

/** One shin has slipped under a thin floor, and a blast lifts the man. How long does the floor hold him by the leg? */
static double Stuck()
{
	FBLPhysics World;
	const float Thin[3] = { 2000, 2000, 5 };
	FBLPlace Under; Under.At[2] = -5; World.AddWall(Under, Thin); World.Ready();
	std::vector<FBLLimb> Man = Standing(1);
	Man[BLMan::ShinL].Place.At[2] -= 36; Man[BLMan::ShinL].Joint[2] -= 36; Man[BLMan::LegL].Place.At[2] -= 20;
	const int First = World.AddMan(Man.data(), BLMan::NumLimbs); World.Hold(First, 1.f);
	const float Up[3] = { 200, 0, 450 };
	for (int I = 0; I < BLMan::NumLimbs; ++I) { if (Man[I].Mass > 0) { World.Push(First + I, Up); } }
	for (int Frame = 0; Frame < 60; ++Frame) { World.Step(0.005f); }
	double Knee[3], Shin[3];
	BLMan::Seen(Man[BLMan::LegL].Place, Man[BLMan::ShinL].Joint, World.Where(First + BLMan::LegL), Knee); BLMan::Seen(Man[BLMan::ShinL].Place, Man[BLMan::ShinL].Joint, World.Where(First + BLMan::ShinL), Shin);
	return std::fmax(Dist(Knee, Shin), World.Where(First + BLMan::ShinL).At[2] < 0 ? 99 : 0);
}

/** Somebody walks right through him as he falls. How far does a joint open? */
static double Trampled(bool bKicked)
{
	FBLPhysics World; Floor(World);
	const std::vector<FBLLimb> Man = Standing();
	const int First = World.AddMan(Man.data(), BLMan::NumLimbs, bKicked), Friend = World.AddWalker(22, 88);
	double Loosest = 0;
	for (int Frame = 0; Frame < 90; ++Frame)
	{
		const double At[3] = { -60 + Frame * 4.0, 15, 90 }; const float Going[3] = { 240, 0, 0 };
		World.Walk(Friend, At, Going, true); World.Step(1.f / 60);
		for (int I = 1; I < BLMan::NumLimbs; ++I)
		{
			const int P = Man[I].Parent; if (Man[I].Mass <= 0 || P < 0) { continue; }
			double A[3], B[3]; BLMan::Seen(Man[I].Place, Man[I].Joint, World.Where(First + I), A); BLMan::Seen(Man[P].Place, Man[I].Joint, World.Where(First + P), B); Loosest = std::fmax(Loosest, Dist(A, B));
		}
	}
	return Loosest;
}

int main()
{
	for (const float Push : { 0.f, 300.f, 900.f })
	{
		const FFall F = Fall(Push, Push * 0.5f, 0.f);
		std::printf("       push %.0f: lies still after %.1f s, %.1f m away, head at %.0f cm, joints open %.1f cm at most, lowest %.1f cm\n", Push, F.Settled, F.Far / 100, F.Head, F.Loosest, F.Lowest);
		Check(F.bSound && F.Settled > 0 && F.Settled < 4.5, "falls and comes to rest"); Check(F.Lowest > 1, "never sinks into the floor"); Check(F.Loosest < 6, "his joints hold"); Check(F.Head < 60, "ends up lying down");
	}
	const double Strafing = Twisted(0.95f); std::printf("       hips turned by 54 degrees: joints open %.1f cm\n", Strafing); Check(Strafing < 3, "a man who runs sideways does not burst when he falls");
	const double Held = Stuck(); std::printf("       a shin under the floor: %.1f cm from the knee after 0.3 s\n", Held); Check(Held < 9, "a floor does not hold him by the leg");
	const double Friend = Trampled(false), Foe = Trampled(true); std::printf("       walked through: joints open %.1f cm, %.1f when he can be kicked\n", Friend, Foe); Check(Friend < 3 && Foe < 12, "a friend walking through him does not pull him apart");
	const FFall High = Fall(1400, 200, 0.2f, 900); Check(High.bSound && High.Lowest > 0 && High.Loosest < 12, "survives a fall of nine metres at 50 km/h in one piece");

	{ // the knee bends one way
		FBLPhysics World; const std::vector<FBLLimb> Man = Standing(5000); const int First = World.AddMan(Man.data(), BLMan::NumLimbs); World.Ready();
		float Turn[4] = { 0, std::sin(0.7f), 0, std::cos(0.7f) }; World.Hold(First, 1.f); World.Brace(First, BLMan::ShinR, Turn); for (int I = 0; I < 40; ++I) { World.Step(1.f / 60); }
		const float Bent = BLMan::Between(World.Where(First + BLMan::LegR), Man[BLMan::LegR], World.Where(First + BLMan::ShinR), Man[BLMan::ShinR]);
		Turn[1] = -Turn[1]; World.Brace(First, BLMan::ShinR, Turn); for (int I = 0; I < 60; ++I) { World.Step(1.f / 60); }
		const float Back = BLMan::Between(World.Where(First + BLMan::LegR), Man[BLMan::LegR], World.Where(First + BLMan::ShinR), Man[BLMan::ShinR]);
		std::printf("       knee asked for 80 degrees: %.0f; asked for -80: %.0f\n", Bent * 57.3, Back * 57.3);
		Check(Bent > 0.9f && Back > -0.15f, "a knee bends backwards and never forwards");
	}
	{ // a canister, a walker, a wall
		FBLPhysics World; Floor(World); FBLPlace At; At.At[2] = 200; const float Half[3] = { 20, 20, 30 }; const int Can = World.AddBox(At, Half, 14, 0.2f);
		float Hard = 0; for (int I = 0; I < 120; ++I) { World.Step(1.f / 60); Hard = std::fmax(Hard, World.Knock(Can)); }
		FBLPlace P = World.Where(Can); Check(P.At[2] > 15 && P.At[2] < 34, "a canister lands on the floor"); Check(Hard > 400 && Hard < 800, "and the landing is heard");
		const int Walker = World.AddWalker(34, 90); const double Before = P.At[0];
		for (int I = 0; I < 60; ++I) { const double Here[3] = { Before - 120 + I * 5.0, 0, 92 }; const float Going[3] = { 300, 0, 0 }; World.Walk(Walker, Here, Going, true); World.Step(1.f / 60); }
		P = World.Where(Can); std::printf("       walked into, it moved %.0f cm\n", P.At[0] - Before); Check(P.At[0] - Before > 80, "who walks into it pushes it along");
		const float Push[3] = { 0, 500, 0 }; World.Push(Can, Push); World.Step(1.f / 60); float V[3]; World.Speed(Can, V); Check(V[1] > 400, "a shot moves it");
	}
	{ // twelve men at once
		FBLPhysics World; Floor(World); std::vector<int> All; for (int I = 0; I < 12; ++I) { std::vector<FBLLimb> Man = Standing(I * 30); for (FBLLimb& L : Man) { L.Place.At[0] += I * 25; L.Joint[0] += I * 25; } All.push_back(World.AddMan(Man.data(), BLMan::NumLimbs)); }
		const auto T = std::chrono::steady_clock::now(); double Worst = 0; for (int I = 0; I < 300; ++I) { const auto A = std::chrono::steady_clock::now(); World.Step(1.f / 120); Worst = std::fmax(Worst, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - A).count()); }
		const double Ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - T).count() / 300;
		std::printf("       twelve men in a heap: %.2f ms a step, worst %.2f\n", Ms, Worst); Check(Ms < 1.5, "a heap of twelve is cheap enough");
		for (const int Man : All) { World.RemoveMan(Man); } World.Step(1.f / 60); Check(World.Awake() == 0, "nothing is left behind");
	}
	std::printf("%d failed\n", Bad); return Bad;
}
