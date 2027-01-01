#pragma once

// A man as the physics sees him: thirteen limbs and a gun, their sizes, weights and how far each joint goes. Plain numbers, tested in Tests/physics_test.cpp.
#include "../FramesPhysics/BLPhysics.h"
#include <cmath>

namespace BLMan
{
	// The same order as EBLBone; the feet belong to the shins
	enum EBone { Hips, Chest, Head, ArmR, ForeR, ArmL, ForeL, LegR, ShinR, FootR, LegL, ShinL, FootL, Gun, NumLimbs };

	struct FPart
	{
		int Parent;
		float Joint[3];   // at rest, from the floor between his feet
		float End[3];     // the limb runs from Joint to here
		float Half[3];    // along, across, thick. A capsule when bRound
		bool bRound;
		float Mass;
		float Axis[3], Side[3];
		float TurnFrom, TurnTo, LeanSide, LeanOver;
	};

	// X forwards, Y right, Z up. A joint turns around Axis between TurnFrom and TurnTo and leans by the other two
	constexpr FPart Parts[NumLimbs] =
	{
		{ -1,   { 0, 0, 84 },        { 0, 0, 98 },        { 10, 15, 10 },  false, 13.f, { 0, 0, 1 }, { 0, 1, 0 }, 0, 0, 0, 0 },
		{ Hips, { 0, 0, 100 },       { -2, 0, 126 },      { 14, 18, 12 },  false, 24.f, { 0, 0, 1 }, { 0, 1, 0 }, -0.5f, 0.5f, 0.35f, 0.6f },
		{ Chest,{ 1, 0, 130 },       { 2, 0, 156 },       { 11, 9, 10 },   false, 6.f,  { 0, 0, 1 }, { 0, 1, 0 }, -0.9f, 0.9f, 0.45f, 0.6f },
		{ Chest,{ 0, 22.5f, 120 },   { 6, 30, 98.5f },    { 12, 5, 5 },    true,  3.5f, { 0, 0, 1 }, { 0, 1, 0 }, -0.9f, 0.9f, 1.2f, 1.3f },
		{ ArmR, { 6, 30, 98.5f },    { 25, 13, 103 },     { 13, 4.5f, 4.5f }, true, 2.5f, { 0, 1, 0 }, { 0, 0, 1 }, -1.2f, 1.0f, 0.5f, 0.35f },
		{ Chest,{ 2, -22.5f, 120 },  { 20, -27, 100 },    { 13, 5, 5 },    true,  3.5f, { 0, 0, 1 }, { 0, 1, 0 }, -0.9f, 0.9f, 1.2f, 1.3f },
		{ ArmL, { 20, -27, 100 },    { 43, -1, 104 },     { 17, 4.5f, 4.5f }, true, 2.5f, { 0, 1, 0 }, { 0, 0, 1 }, -1.2f, 1.0f, 0.5f, 0.35f },
		{ Hips, { 0, 10, 82 },       { 2.5f, 11.5f, 46 }, { 18, 7.5f, 7.5f }, true, 9.f, { 0, 0, 1 }, { 0, 1, 0 }, -0.4f, 0.4f, 0.55f, 1.3f },
		{ LegR, { 2.5f, 11.5f, 46 }, { -2, 12, 3 },       { 22, 6, 6 },    true,  6.f,  { 0, 1, 0 }, { 0, 0, 1 }, -0.03f, 2.3f, 0.06f, 0.06f },
		{ ShinR,{ -2, 12, 9 },       { 14, 12, 4 },       { 0, 0, 0 },     false, 0.f,  { 0, 1, 0 }, { 0, 0, 1 }, 0, 0, 0, 0 },
		{ Hips, { 0, -10, 82 },      { 2.5f, -11.5f, 46 },{ 18, 7.5f, 7.5f }, true, 9.f, { 0, 0, 1 }, { 0, 1, 0 }, -0.4f, 0.4f, 0.55f, 1.3f },
		{ LegL, { 2.5f, -11.5f, 46 },{ -2, -12, 3 },      { 22, 6, 6 },    true,  6.f,  { 0, 1, 0 }, { 0, 0, 1 }, -0.03f, 2.3f, 0.06f, 0.06f },
		{ ShinL,{ -2, -12, 9 },      { 14, -12, 4 },      { 0, 0, 0 },     false, 0.f,  { 0, 1, 0 }, { 0, 0, 1 }, 0, 0, 0, 0 },
		{ Chest,{ 25, 10, 108 },     { 41, 10, 108 },     { 33, 2.5f, 5 }, false, 4.f,  { 1, 0, 0 }, { 0, 1, 0 }, -0.3f, 0.3f, 0.4f, 0.4f },
	};

	inline void Times(const float* A, const float* B, float* Out) // turns: first B, then A
	{
		const float X = A[3] * B[0] + A[0] * B[3] + A[1] * B[2] - A[2] * B[1], Y = A[3] * B[1] - A[0] * B[2] + A[1] * B[3] + A[2] * B[0];
		const float Z = A[3] * B[2] + A[0] * B[1] - A[1] * B[0] + A[2] * B[3], W = A[3] * B[3] - A[0] * B[0] - A[1] * B[1] - A[2] * B[2];
		Out[0] = X; Out[1] = Y; Out[2] = Z; Out[3] = W;
	}
	inline void Turned(const float* Q, const double* V, double* Out)
	{
		const double Tx = 2 * (Q[1] * V[2] - Q[2] * V[1]), Ty = 2 * (Q[2] * V[0] - Q[0] * V[2]), Tz = 2 * (Q[0] * V[1] - Q[1] * V[0]);
		const double X = V[0] + Q[3] * Tx + Q[1] * Tz - Q[2] * Ty, Y = V[1] + Q[3] * Ty + Q[2] * Tx - Q[0] * Tz, Z = V[2] + Q[3] * Tz + Q[0] * Ty - Q[1] * Tx;
		Out[0] = X; Out[1] = Y; Out[2] = Z;
	}
	/** The limb in the pose of rest, Up cm above the floor. */
	inline FBLLimb AtRest(int Bone, double Up = 0)
	{
		const FPart& P = Parts[Bone];
		FBLLimb Out;
		Out.Parent = P.Parent; Out.bRound = P.bRound; Out.Mass = P.Mass;
		Out.TurnFrom = P.TurnFrom; Out.TurnTo = P.TurnTo; Out.LeanSide = P.LeanSide; Out.LeanOver = P.LeanOver;
		double Way[3], Long = 0;
		for (int I = 0; I < 3; ++I)
		{
			Out.Half[I] = P.Half[I]; Out.Axis[I] = P.Axis[I]; Out.Side[I] = P.Side[I]; Out.Joint[I] = P.Joint[I];
			Out.Place.At[I] = (P.Joint[I] + P.End[I]) * 0.5; Way[I] = P.End[I] - P.Joint[I]; Long += Way[I] * Way[I];
		}
		Out.Joint[2] += Up; Out.Place.At[2] += Up;
		if (P.bRound) // X along the limb: the shortest turn from X to Way
		{
			Long = std::sqrt(Long);
			const double W = 1 + Way[0] / Long, Y = -Way[2] / Long, Z = Way[1] / Long, Size = std::sqrt(W * W + Y * Y + Z * Z);
			Out.Place.Turn[1] = static_cast<float>(Y / Size); Out.Place.Turn[2] = static_cast<float>(Z / Size); Out.Place.Turn[3] = static_cast<float>(W / Size);
		}
		return Out;
	}
	/** Where a point that sat on the limb at Was is now that the limb is at Is. */
	inline void Seen(const FBLPlace& Was, const double* Point, const FBLPlace& Is, double* Out)
	{
		const float Back[4] = { -Was.Turn[0], -Was.Turn[1], -Was.Turn[2], Was.Turn[3] };
		const double Off[3] = { Point[0] - Was.At[0], Point[1] - Was.At[1], Point[2] - Was.At[2] };
		double Own[3]; Turned(Back, Off, Own); Turned(Is.Turn, Own, Out);
		for (int I = 0; I < 3; ++I) { Out[I] += Is.At[I]; }
	}
	/** How far a limb has turned around Y against its parent since the pose of rest. */
	inline float Between(const FBLPlace& Parent, const FBLLimb& ParentRest, const FBLPlace& Child, const FBLLimb& ChildRest)
	{
		float A[4], B[4], C[4];
		const float PR[4] = { -ParentRest.Place.Turn[0], -ParentRest.Place.Turn[1], -ParentRest.Place.Turn[2], ParentRest.Place.Turn[3] }, CR[4] = { -ChildRest.Place.Turn[0], -ChildRest.Place.Turn[1], -ChildRest.Place.Turn[2], ChildRest.Place.Turn[3] };
		Times(Parent.Turn, PR, A); Times(Child.Turn, CR, B);
		const float AI[4] = { -A[0], -A[1], -A[2], A[3] };
		Times(AI, B, C);
		return 2.f * std::atan2(C[1], C[3]);
	}
}
