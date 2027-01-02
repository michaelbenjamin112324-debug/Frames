// The grapple's rope without Unreal: g++ -std=c++20 Tests/swing_test.cpp -o swing && ./swing
#include "../Source/Frames/Player/BLSwing.h"
#include <cstdio>
#include <initializer_list>

struct FV { double X, Y, Z; };
static int Failed = 0;
static void Check(bool b, const char* What) { std::printf("%s %s\n", b ? "ok   " : "WRONG", What); Failed += !b; }

int main()
{
	using namespace BLSwing;
	const FRope Rope;
	for (const double Seconds : { 1.0 / 30.0, 1.0 / 60.0, 1.0 / 120.0, 1.0 / 240.0 })
	{
		// Runs off a roof at 1200 and hooks something 9 m up and 9 m ahead, looking level
		FV At{ 0, 0, 0 }, Speed{ 1200, 0, 0 }; const FV Hook{ 900, 0, 900 }, Look{ 1, 0, 0 }, None{ 0, 0, 0 };
		double Length = 1e9, Lowest = 0, Fastest = 0, Stretch = 0, Top = -1e9; bool bPast = false, bFinite = true;
		for (double T = 0; T < 1.6; T += Seconds)
		{
			Step(Rope, At, Hook, Look, None, Seconds, Speed, Length);
			At = { At.X + Speed.X * Seconds, At.Y + Speed.Y * Seconds, At.Z + Speed.Z * Seconds };
			const double Far = Size(FV{ At.X - Hook.X, At.Y - Hook.Y, At.Z - Hook.Z });
			if (Far - Length > Stretch) { Stretch = Far - Length; }
			if (At.Z < Lowest) { Lowest = At.Z; }
			if (Size(Speed) > Fastest) { Fastest = Size(Speed); }
			bPast |= At.X > Hook.X + 300; if (bPast && At.Z > Top) { Top = At.Z; }
			bFinite &= std::isfinite(At.X + At.Z + Speed.X);
		}
		std::printf("  %3.0f fps: lowest %.0f, past the hook up to %.0f, fastest %.0f, stretch %.0f\n", 1 / Seconds, Lowest, Top, Fastest, Stretch);
		Check(bFinite && bPast, "He swings through below the hook and out on the other side");
		Check(Lowest > -420, "The rope holds him: no fall to the street");
		Check(Top > 150, "and he comes up again in front");
		Check(Fastest < 2401 && Fastest > 1350, "He gains speed, and not without end");
		Check(Stretch < 60, "The rope does not stretch");

		// Looking at the hook it is the old grapple: straight there
		FV A{ 0, 0, 0 }, S{ 0, 0, 350 }; double L = 1e9, Near = 1e9;
		for (double T = 0; T < 1.5; T += Seconds)
		{
			const FV To{ Hook.X - A.X, Hook.Y - A.Y, Hook.Z - A.Z }; const double D = Size(To); if (D < Near) { Near = D; } if (D < 170) { break; }
			Step(Rope, A, Hook, FV{ To.X / D, To.Y / D, To.Z / D }, None, Seconds, S, L); A = { A.X + S.X * Seconds, A.Y + S.Y * Seconds, A.Z + S.Z * Seconds };
		}
		Check(Near < 170, "Looking at the hook pulls him all the way");
	}
	const FV Low{ -50, -50, -50 }, High{ 50, 50, 50 };
	Check(std::abs(EnterBox(FV{ -200, 0, 0 }, FV{ 1, 0, 0 }, Low, High) - 150) < 1e-6, "A ray finds the near side of a box");
	Check(EnterBox(FV{ -200, 80, 0 }, FV{ 1, 0, 0 }, Low, High) < 0 && EnterBox(FV{ -200, 0, 0 }, FV{ -1, 0, 0 }, Low, High) < 0 && EnterBox(FV{ 0, 0, 0 }, FV{ 1, 0, 0 }, Low, High) < 0, "Beside it, behind it or inside it there is no hook");
	std::printf("%d failed\n", Failed);
	return Failed;
}
