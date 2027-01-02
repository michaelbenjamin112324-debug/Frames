#pragma once

#include "CoreMinimal.h"

/**
 * How people move: Epic's rifle animations for Manny (they come with Unreal, `Tools\frames people` brings them), read once into plain
 * turns per bone. BLBody blends them by speed and direction and stays in charge of every joint, so aiming, stairs, hits and falls keep working.
 */
namespace BLWalk
{
	enum EBone : int32
	{
		Pelvis, Spine1, Spine2, Spine3, Spine4, Spine5, Neck1, Neck2, Head,
		ClavL, UpperL, LowerL, HandL, FingersL, // fifteen of them
		ClavR = FingersL + 15, UpperR, LowerR, HandR, FingersR,
		ThighL = FingersR + 15, CalfL, FootL, BallL, ThighR, CalfR, FootR, BallR, NumBones
	};
	FName NameOf(int32 Bone);
	int32 ParentOf(int32 Bone);

	struct FPose
	{
		FQuat4f Turn[NumBones]; // the bone's own turn, seen from the man who faces +X
		FVector3f Hips = FVector3f::ZeroVector; // where the pelvis is, against Manny standing still
	};
	constexpr int32 NumClips = 19, FirstStep = 2, AfterSteps = 18; // standing, falling, eight ways to walk, eight to run, rising
	struct FMood // what he is doing, smoothed
	{
		float Weight[NumClips] = { 1.f };
		float Phase = 0.f; // 0 to 1, one step right and one left
	};
	/** False when the animations are not there. */
	bool Ready();
	/** Way: direction of travel against the facing, radians. Metres walked since the last call move the legs. Up: m/s, tells rising from falling. */
	void Advance(FMood& Mood, float Speed, float Way, float Metres, bool bAir, float Up, float DeltaSeconds);
	void Blend(const FMood& Mood, float Time, FPose& Out);
	enum class EAct : uint8 { Reload, Num }; // things done once, from 0 to 1
	/** False when that animation is not there. */
	bool Act(EAct What, float Part, FPose& Out);
	/** Manny (0) and Quinn (1) as they were modelled: what has to be taken off before a turn fits our own mesh. */
	const FQuat4f& Modelled(int32 Who, int32 Bone);
}
