#pragma once

// How firmly a thrown body holds itself together. Plain numbers, so Tests/fall_test.cpp can check them without Unreal.
// The idea of joints that stiffen with speed is from LocoDev's ragdoll tutorial and ALS; the code is ours.
namespace BLFall
{
	constexpr float LetGo = 0.55f;      // seconds from the last pose to a loose body
	constexpr float FastFrom = 900.f;   // cm/s at which he braces fully
	constexpr float LeastDown = 0.9f;   // seconds on the floor before he may stand up
	constexpr float MostDown = 3.5f;    // then he stands up wherever he is
	constexpr float CalmFor = 0.25f;    // has to lie still this long first
	constexpr float CalmSpeed = 60.f;   // cm/s that count as still
	constexpr float RiseTime = 1.0f;    // seconds from the floor to his feet
	constexpr float KnockFrom = 25.f;   // damage of a blast that takes his feet away
	constexpr float Duck = 44.f;        // cm the hips stay low while he gets up

	constexpr float Clamp01(float V) { return V < 0.f ? 0.f : V > 1.f ? 1.f : V; }
	constexpr float Smooth(float From, float To, float V) { const float T = Clamp01((V - From) / (To - From)); return T * T * (3.f - 2.f * T); }

	/** 1 the joints keep the pose, 0 they hang loose. Speed in cm/s. */
	constexpr float Grip(float Age, float Speed, bool bAlive)
	{
		const float Shock = 1.f - Smooth(0.f, LetGo, Age), Brace = Clamp01(Speed / FastFrom) * (bAlive ? 0.6f : 0.28f), Least = bAlive ? 0.18f : 0.f;
		const float Most = Shock > Brace ? Shock : Brace;
		return Most > Least ? Most : Least;
	}

	constexpr bool MayRise(float Age, float Still) { return Age >= MostDown || (Age >= LeastDown && Still >= CalmFor); }
}
