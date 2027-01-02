#pragma once

// What keeps a body from jumping between two poses. Plain numbers, tested in Tests/smooth_test.cpp without Unreal.
#include <cmath>

namespace BLSmooth
{
	constexpr float Fastest = 24.f;  // radians per second: no joint of a running man turns faster, so what does is a jump
	constexpr float HalfLife = 0.055f; // seconds until half of a jump has melted away

	inline void Times(const float (&A)[4], const float (&B)[4], float (&Out)[4]) // turns: first B, then A
	{
		const float X = A[3] * B[0] + A[0] * B[3] + A[1] * B[2] - A[2] * B[1], Y = A[3] * B[1] - A[0] * B[2] + A[1] * B[3] + A[2] * B[0];
		const float Z = A[3] * B[2] + A[0] * B[1] - A[1] * B[0] + A[2] * B[3], W = A[3] * B[3] - A[0] * B[0] - A[1] * B[1] - A[2] * B[2];
		const float Size = std::sqrt(X * X + Y * Y + Z * Z + W * W), One = Size > 1e-6f ? 1.f / Size : 0.f;
		Out[0] = X * One; Out[1] = Y * One; Out[2] = Z * One; Out[3] = One > 0.f ? W * One : 1.f;
	}
	inline float Angle(const float (&A)[4], const float (&B)[4])
	{
		const float Dot = std::fabs(A[0] * B[0] + A[1] * B[1] + A[2] * B[2] + A[3] * B[3]);
		return 2.f * std::acos(Dot > 1.f ? 1.f : Dot);
	}

	/** One joint. Whenever the wanted pose jumps, the difference is kept and melts away, so what is shown never jumps. */
	struct FJoint
	{
		float Last[4] = { 0, 0, 0, 1 }, Off[4] = { 0, 0, 0, 1 };
		bool bKnown = false;

		/** Turn goes in as wanted and comes out as shown. */
		void Follow(float (&Turn)[4], float Seconds)
		{
			if (bKnown && Angle(Turn, Last) > Fastest * Seconds + 0.02f)
			{
				float Shown[4];
				Times(Off, Last, Shown);
				const float Back[4] = { -Turn[0], -Turn[1], -Turn[2], Turn[3] };
				Times(Shown, Back, Off);
				if (Off[3] < 0.f) { for (float& V : Off) { V = -V; } } // the short way round
			}
			for (int I = 0; I < 4; ++I) { Last[I] = Turn[I]; }
			bKnown = true;
			const float Keep = std::exp2(-Seconds / HalfLife);
			for (int I = 0; I < 3; ++I) { Off[I] *= Keep; }
			Off[3] = 1.f + (Off[3] - 1.f) * Keep;
			const float Was[4] = { Turn[0], Turn[1], Turn[2], Turn[3] }, Extra[4] = { Off[0], Off[1], Off[2], Off[3] };
			Times(Extra, Was, Turn);
		}
	};

	/** A spring without overshoot: knees that take up a landing. Push it with Speed += Kick(cm). */
	struct FSpring
	{
		float Place = 0.f, Speed = 0.f;
		static constexpr float Hard = 11.f;
		static constexpr float Kick(float Deepest) { return Deepest * Hard * 2.71828f; }
		void Step(float Seconds) // exact, so the frame rate does not matter
		{
			const float E = std::exp(-Hard * Seconds), C = Speed + Hard * Place;
			Place = (Place + C * Seconds) * E;
			Speed = C * E - Hard * Place;
		}
	};
}
