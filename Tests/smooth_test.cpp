// g++ -std=c++20 Tests/smooth_test.cpp -o smooth && ./smooth    Bodies never jump between two poses, without Unreal.
#include "../Source/Frames/Body/BLSmooth.h"
#include <cstdio>
#include <initializer_list>
static int Bad = 0;
static void Check(bool bOk, const char* What) { std::printf("%s  %s\n", bOk ? "ok   " : "FAIL ", What); Bad += !bOk; }
static void About(int Axis, float Angle, float (&Out)[4]) { Out[0] = Out[1] = Out[2] = 0.f; Out[Axis] = std::sin(Angle / 2); Out[3] = std::cos(Angle / 2); }
int main()
{
	using namespace BLSmooth;
	for (const float Step : { 1.f / 30, 1.f / 60, 1.f / 120, 1.f / 240 })
	{
		FJoint Joint; float Shown[4], Was[4]; float Worst = 0.f, Left = 9.f, Lag = 0.f;
		for (int I = 0; I * Step < 2.f; ++I) // runs, is thrown into another pose at 0.7 s and into a third while still melting
		{
			const float T = I * Step;
			About(T < 0.7f ? 1 : 0, T < 0.7f ? 0.8f * std::sin(T * 11.f) : T < 0.75f ? 2.6f : -0.9f, Shown);
			float Want[4] = { Shown[0], Shown[1], Shown[2], Shown[3] };
			Joint.Follow(Shown, Step);
			if (I) { const float Went = Angle(Shown, Was); Worst = Went / Step > Worst ? Went / Step : Worst; }
			if (T < 0.7f) { const float L = Angle(Shown, Want); Lag = L > Lag ? L : Lag; }
			Left = Angle(Shown, Want);
			for (int K = 0; K < 4; ++K) { Was[K] = Shown[K]; }
		}
		std::printf("       %3.0f fps: fastest %.0f rad/s, left over %.4f, lag while running %.4f\n", 1 / Step, Worst, Left, Lag);
		Check(Worst < 60.f, "a jump of half a turn becomes a movement");
		Check(Left < 0.01f, "and ends in the new pose");
		Check(Lag < 0.01f, "ordinary running is shown as it is");
	}
	for (const float Step : { 1.f / 30, 1.f / 144 })
	{
		FSpring Knees; Knees.Speed += FSpring::Kick(20.f); float Deep = 0.f, High = 0.f;
		for (float T = 0; T < 1.5f; T += Step) { Knees.Step(Step); Deep = Knees.Place > Deep ? Knees.Place : Deep; High = Knees.Place < High ? Knees.Place : High; }
		Check(Deep > 18.f && Deep < 20.5f && High > -0.01f && Knees.Place < 0.1f, "a landing bends the knees as deep as asked and lets them up again");
	}
	std::printf("%d failed\n", Bad); return Bad;
}
