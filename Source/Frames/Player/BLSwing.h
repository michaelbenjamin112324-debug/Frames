#pragma once

#include <cmath>

/** The rope of the grapple, and the boxes it can hold on to. Plain maths, so Tests/swing_test.cpp can run it without Unreal. V: FVector, or anything with X, Y, Z. */
namespace BLSwing
{
	template <class V> double Dot(const V& A, const V& B) { return A.X * B.X + A.Y * B.Y + A.Z * B.Z; }
	template <class V> double Size(const V& A) { return std::sqrt(Dot(A, A)); }

	struct FRope
	{
		double Pull = 4200.0;   // towards the hook while he looks at it
		double Gravity = 1250.0;
		double Steer = 0.42;    // of the keys' push
		double Reel = 240.0;    // cm a second the rope gets shorter by itself: every swing gains a little
		double Fastest = 2400.0;
	};

	/** How much of this is a zip (1, he looks at the hook) and how much a swing (0, he looks where he wants to go). */
	inline double Zip(double Cosine) { const double T = (Cosine - 0.80) / 0.15; return T < 0.0 ? 0.0 : T > 1.0 ? 1.0 : T; }

	/** One step: changes Speed, and Length, which only ever gets shorter. A taut rope turns the flight and takes none of the speed. */
	template <class V> void Step(const FRope& Rope, const V& At, const V& Hook, const V& Look, const V& Keys, double Seconds, V& Speed, double& Length)
	{
		const V To{ Hook.X - At.X, Hook.Y - At.Y, Hook.Z - At.Z };
		const double Far = Size(To);
		if (Far < 1.0 || Seconds <= 0.0) { return; }
		const V In{ To.X / Far, To.Y / Far, To.Z / Far };
		const double Z = Zip(Dot(Look, In)), Pulls = Rope.Pull * Z;
		Speed.X += (In.X * Pulls + Keys.X * Rope.Steer) * Seconds;
		Speed.Y += (In.Y * Pulls + Keys.Y * Rope.Steer) * Seconds;
		Speed.Z += (In.Z * Pulls + Keys.Z * Rope.Steer - Rope.Gravity * (1.0 - 0.7 * Z)) * Seconds;

		Length = (Length < Far ? Length : Far);
		if (Length > 250.0) { Length -= Rope.Reel * Seconds; }
		const double Had = Size(Speed), Away = -Dot(Speed, In);
		double May = (Length - Far) / Seconds; // how fast he may move away from the hook so that he ends at the end of the rope
		if (May < -700.0) { May = -700.0; }
		if (Away > May)
		{
			V Round{ Speed.X + In.X * Away, Speed.Y + In.Y * Away, Speed.Z + In.Z * Away }; // around the hook
			const double Turn = Size(Round), Want = Had * Had > May * May ? std::sqrt(Had * Had - May * May) : 0.0;
			const double More = Turn > 150.0 && Want > Turn ? (Want / Turn < 1.2 ? Want / Turn : 1.2) : 1.0;
			Speed.X = Round.X * More - In.X * May;
			Speed.Y = Round.Y * More - In.Y * May;
			Speed.Z = Round.Z * More - In.Z * May;
		}
		const double Now = Size(Speed);
		if (Now > Rope.Fastest) { const double Less = Rope.Fastest / Now; Speed.X *= Less; Speed.Y *= Less; Speed.Z *= Less; }
	}

	/** Where a ray enters a box that lies along the axes, in cm along Way; below 0 when it misses or starts inside. */
	template <class V> double EnterBox(const V& From, const V& Way, const V& Low, const V& High)
	{
		double First = -1.0e18, Last = 1.0e18;
		const double F[3] = { From.X, From.Y, From.Z }, W[3] = { Way.X, Way.Y, Way.Z }, L[3] = { Low.X, Low.Y, Low.Z }, H[3] = { High.X, High.Y, High.Z };
		for (int Axis = 0; Axis < 3; ++Axis)
		{
			if (std::abs(W[Axis]) < 1.0e-9) { if (F[Axis] < L[Axis] || F[Axis] > H[Axis]) { return -1.0; } continue; }
			double A = (L[Axis] - F[Axis]) / W[Axis], B = (H[Axis] - F[Axis]) / W[Axis];
			if (A > B) { const double C = A; A = B; B = C; }
			if (A > First) { First = A; }
			if (B < Last) { Last = B; }
		}
		return First <= Last && First > 0.0 ? First : -1.0;
	}
}
