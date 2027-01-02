// g++ -std=c++20 Tests/fall_test.cpp -o fall && ./fall    What a falling soldier must do, without Unreal.
#include "../Source/Frames/Body/BLFall.h"
#include <cstdio>
static int Bad = 0;
static void Check(bool bOk, const char* What) { std::printf("%s  %s\n", bOk ? "ok   " : "FAIL ", What); Bad += !bOk; }
int main()
{
	using namespace BLFall;
	Check(Grip(0.f, 0.f, false) == 1.f && Grip(0.f, 900.f, true) == 1.f, "starts from the exact pose he was in");
	Check(Grip(2.f, 0.f, false) == 0.f, "a dead body at rest is loose");
	Check(Grip(2.f, 0.f, true) > 0.f, "a living one never goes limp");
	Check(Grip(2.f, 800.f, true) > Grip(2.f, 200.f, true) && Grip(2.f, 800.f, true) > Grip(2.f, 800.f, false), "braces with speed, the living more");
	bool bIn = true; for (int I = 0; I < 4000; ++I) { const float G = Grip(I * 0.001f, I * 2.f, I & 1); bIn &= G >= 0.f && G <= 1.f; }
	Check(bIn, "always between 0 and 1");
	Check(!MayRise(0.5f, 0.5f) && !MayRise(2.f, 0.f) && MayRise(1.2f, 0.3f) && MayRise(3.6f, 0.f), "stands up when he lies still, or after 3.5 s at the latest");
	Check(Smooth(0.f, 1.f, 0.f) == 0.f && Smooth(0.f, 1.f, 1.f) == 1.f, "the way up starts on the floor and ends on his feet");
	std::printf("%d failed\n", Bad); return Bad;
}
