#include "BLWalk.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Engine/SkeletalMesh.h"
#include "ReferenceSkeleton.h"
#include "UObject/Package.h"

namespace BLWalk
{
	static constexpr int32 Looks = 32; // poses kept of every clip
	struct FClip
	{
		TArray<FPose> Poses; // evenly over one step right and one left
		float Seconds = 1.f, Metres = 1.f;
	};
	static FClip GClips[NumClips], GActs[static_cast<int32>(EAct::Num)];
	static FQuat4f GModelled[2][NumBones];
	static const TCHAR* GWays[8] = { TEXT("Fwd"), TEXT("Fwd_Right"), TEXT("Right"), TEXT("Bwd_Right"), TEXT("Bwd"), TEXT("Bwd_Left"), TEXT("Left"), TEXT("Fwd_Left") };
	static const TCHAR* GBase = TEXT("/Game/Characters/Mannequins/");

	FName NameOf(int32 Bone)
	{
		static TArray<FName> Names;
		if (Names.IsEmpty())
		{
			for (const TCHAR* One : { TEXT("pelvis"), TEXT("spine_01"), TEXT("spine_02"), TEXT("spine_03"), TEXT("spine_04"), TEXT("spine_05"), TEXT("neck_01"), TEXT("neck_02"), TEXT("head") }) { Names.Add(One); }
			for (const TCHAR* Side : { TEXT("l"), TEXT("r") })
			{
				for (const TCHAR* One : { TEXT("clavicle"), TEXT("upperarm"), TEXT("lowerarm"), TEXT("hand") }) { Names.Add(*FString::Printf(TEXT("%s_%s"), One, Side)); }
				for (const TCHAR* One : { TEXT("thumb"), TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("pinky") }) { for (int32 N = 1; N <= 3; ++N) { Names.Add(*FString::Printf(TEXT("%s_%02d_%s"), One, N, Side)); } }
			}
			for (const TCHAR* Side : { TEXT("l"), TEXT("r") }) { for (const TCHAR* One : { TEXT("thigh"), TEXT("calf"), TEXT("foot"), TEXT("ball") }) { Names.Add(*FString::Printf(TEXT("%s_%s"), One, Side)); } }
			check(Names.Num() == NumBones);
		}
		return Names[Bone];
	}

	int32 ParentOf(int32 Bone)
	{
		if (Bone == Pelvis) { return INDEX_NONE; }
		if (Bone == ClavL || Bone == ClavR) { return Spine5; }
		if (Bone == ThighL || Bone == ThighR) { return Pelvis; }
		for (const int32 First : { static_cast<int32>(FingersL), static_cast<int32>(FingersR) }) { if (Bone >= First && Bone < First + 15 && (Bone - First) % 3 == 0) { return First - 1; } }
		return Bone - 1;
	}

	const FQuat4f& Modelled(int32 Who, int32 Bone) { return GModelled[Who][Bone]; }

	/** Every bone of the animation at one moment, from the floor up, the root held still. */
	static void Sample(const UAnimSequence* Clip, const FReferenceSkeleton& Skeleton, const TArray<int32>& Mine, double Time, TArray<FTransform>& All)
	{
		All.SetNum(Skeleton.GetNum());
		const FAnimExtractContext At(Time, false);
		for (int32 Index = 0; Index < Skeleton.GetNum(); ++Index)
		{
			const int32 Parent = Skeleton.GetParentIndex(Index);
			FTransform Own = Skeleton.GetRefBonePose()[Index];
			if (Parent != INDEX_NONE && Clip && Mine[Index])
			{
				FTransform Moved;
				Clip->GetBoneTransform(Moved, FSkeletonPoseBoneIndex(Index), At, false);
				Own.SetRotation(Moved.GetRotation().GetNormalized());
				if (Skeleton.GetBoneName(Index) == NameOf(Pelvis)) { Own.SetLocation(Moved.GetLocation()); }
			}
			All[Index] = Parent == INDEX_NONE ? Own : Own * All[Parent];
		}
	}

	static FQuat4f Ours(const FQuat& Theirs) // he faces +Y over there
	{
		static const FQuat Round(FVector::UpVector, -UE_DOUBLE_HALF_PI);
		return FQuat4f(Round * Theirs);
	}

	static bool Read(FClip& To, const FString& Path, bool bSteps, FVector& Stood, int32 Looks = BLWalk::Looks)
	{
		const UAnimSequence* Clip = LoadObject<UAnimSequence>(nullptr, *(GBase + Path + TEXT(".") + FPaths::GetBaseFilename(Path)));
		if (!Clip || !Clip->GetSkeleton()) { UE_LOG(LogTemp, Warning, TEXT("BOTLOG no animation %s"), *Path); return false; }
		const FReferenceSkeleton& Skeleton = Clip->GetSkeleton()->GetReferenceSkeleton();
		TArray<int32> Where, Needed;
		Needed.SetNumZeroed(Skeleton.GetNum());
		for (int32 Bone = 0; Bone < NumBones; ++Bone)
		{
			const int32 Index = Skeleton.FindBoneIndex(NameOf(Bone));
			if (Index == INDEX_NONE) { return false; }
			Where.Add(Index);
			for (int32 Up = Index; Up != INDEX_NONE; Up = Skeleton.GetParentIndex(Up)) { Needed[Up] = 1; }
		}
		const double Length = FMath::Max(0.1, static_cast<double>(Clip->GetPlayLength()));
		TArray<FTransform> All;
		double Start = 0.0, Cycle = Length;
		if (bSteps) // where does one pair of steps begin and end? The right foot rises above the left once in each
		{
			const int32 Count = FMath::RoundToInt32(Length * 60.0);
			TArray<double> Rises;
			bool bHigh = true;
			for (int32 Frame = 0; Frame < Count * 2; ++Frame)
			{
				Sample(Clip, Skeleton, Needed, Length * (Frame % Count) / Count, All);
				const double Higher = All[Where[FootR]].GetLocation().Z - All[Where[FootL]].GetLocation().Z;
				if (!bHigh && Higher > 3.0) { bHigh = true; if (Frame >= Count) { Rises.Add(Length * (Frame - Count) / Count); } }
				else if (bHigh && Higher < -3.0) { bHigh = false; }
			}
			if (!Rises.IsEmpty()) { Start = Rises[0]; Cycle = Length / Rises.Num(); }
			FTransform From, Until;
			Clip->GetBoneTransform(From, FSkeletonPoseBoneIndex(0), FAnimExtractContext(0.0, false), false);
			Clip->GetBoneTransform(Until, FSkeletonPoseBoneIndex(0), FAnimExtractContext(Length, false), false);
			const double Went = FVector::Dist2D(From.GetLocation(), Until.GetLocation()) / 100.0;
			To.Metres = static_cast<float>(FMath::Min(Went > 0.3 ? Went * Cycle / Length : 2.6, Cycle * 6.3)); // one of them slides twice as far as its legs go
		}
		To.Seconds = static_cast<float>(Cycle);
		To.Poses.SetNum(Looks);
		for (int32 Look = 0; Look < Looks; ++Look)
		{
			Sample(Clip, Skeleton, Needed, bSteps || Looks == BLWalk::Looks ? FMath::Fmod(Start + Cycle * Look / Looks, Length) : Length * Look / (Looks - 1), All);
			for (int32 Bone = 0; Bone < NumBones; ++Bone) { To.Poses[Look].Turn[Bone] = Ours(All[Where[Bone]].GetRotation()); }
			const FVector Hips = All[Where[Pelvis]].GetLocation() - Stood;
			To.Poses[Look].Hips = FVector3f(static_cast<float>(Hips.Y), static_cast<float>(-Hips.X), static_cast<float>(Hips.Z));
		}
		UE_LOG(LogTemp, Display, TEXT("BOTLOG animation %s: %.2f s and %.2f m for two steps"), *FPaths::GetBaseFilename(Path), To.Seconds, To.Metres);
		return true;
	}

	bool Ready()
	{
		static int32 State = -1;
		if (State >= 0) { return State > 0; }
		State = 0;
		FVector Stood = FVector::ZeroVector;
		for (int32 Who = 0; Who < 2; ++Who)
		{
			const TCHAR* Name = Who ? TEXT("SKM_Quinn_Simple") : TEXT("SKM_Manny_Simple");
			const USkeletalMesh* Mesh = LoadObject<USkeletalMesh>(nullptr, *FString::Printf(TEXT("%sMeshes/%s.%s"), GBase, Name, Name));
			if (!Mesh) { UE_LOG(LogTemp, Warning, TEXT("BOTLOG Manny and Quinn are missing: run Tools\\frames people")); return false; }
			TArray<FTransform> All;
			TArray<int32> None;
			None.SetNumZeroed(Mesh->GetRefSkeleton().GetNum());
			Sample(nullptr, Mesh->GetRefSkeleton(), None, 0.0, All);
			for (int32 Bone = 0; Bone < NumBones; ++Bone)
			{
				const int32 Index = Mesh->GetRefSkeleton().FindBoneIndex(NameOf(Bone));
				if (Index == INDEX_NONE) { return false; }
				GModelled[Who][Bone] = Ours(All[Index].GetRotation()).Inverse();
				if (!Who && Bone == Pelvis) { Stood = All[Index].GetLocation(); }
			}
		}
		if (!Read(GClips[0], TEXT("Anims/Rifle/MF_Rifle_Idle_ADS"), false, Stood) || !Read(GClips[1], TEXT("Anims/Rifle/Jump/MM_Rifle_Jump_Fall_Loop"), false, Stood)) { return false; }
		for (int32 Way = 0; Way < 8; ++Way)
		{
			if (!Read(GClips[2 + Way], FString::Printf(TEXT("Anims/Rifle/Walk/MF_Rifle_Walk_%s"), GWays[Way]), true, Stood) || !Read(GClips[10 + Way], FString::Printf(TEXT("Anims/Rifle/Jog/MF_Rifle_Jog_%s"), GWays[Way]), true, Stood)) { return false; }
		}
		if (!Read(GClips[AfterSteps], TEXT("Anims/Rifle/Jump/MM_Rifle_Jump_Start_Loop"), false, Stood)) { GClips[AfterSteps] = GClips[1]; } // falls upwards, then
		Read(GActs[static_cast<int32>(EAct::Reload)], TEXT("Anims/Rifle/MM_Rifle_Reload"), false, Stood, 100);
		State = 1;
		return true;
	}

	bool Act(EAct What, float Part, FPose& Out)
	{
		const TArray<FPose>& Poses = GActs[static_cast<int32>(What)].Poses;
		if (!Ready() || Poses.Num() < 2) { return false; }
		const float At = FMath::Clamp(Part, 0.f, 1.f) * (Poses.Num() - 1);
		const int32 One = FMath::Min(static_cast<int32>(At), Poses.Num() - 2);
		const FPose &A = Poses[One], &B = Poses[One + 1];
		for (int32 Bone = 0; Bone < NumBones; ++Bone) { Out.Turn[Bone] = FQuat4f::FastLerp(A.Turn[Bone], B.Turn[Bone], At - One).GetNormalized(); }
		Out.Hips = FMath::Lerp(A.Hips, B.Hips, At - One);
		return true;
	}

	void Advance(FMood& Mood, float Speed, float Way, float Metres, bool bAir, float Up, float DeltaSeconds)
	{
		float Want[NumClips] = {};
		const float Going = FMath::Clamp(Speed / 1.3f, 0.f, 1.f), Run = FMath::Clamp((Speed - 2.2f) / 1.8f, 0.f, 1.f);
		const float Turned = FMath::Fmod(Way / UE_TWO_PI * 8.f + 16.f, 8.f);
		const int32 One = static_cast<int32>(Turned) % 8;
		const float Part = Turned - FMath::FloorToFloat(Turned);
		const float Rising = FMath::SmoothStep(-1.5f, 2.5f, Up);
		if (bAir) { Want[AfterSteps] = Rising; Want[1] = 1.f - Rising; } else { Want[0] = 1.f - Going; }
		if (!bAir)
		{
			for (const bool bNext : { false, true })
			{
				const float Share = Going * (bNext ? Part : 1.f - Part);
				Want[2 + (One + bNext) % 8] += Share * (1.f - Run);
				Want[10 + (One + bNext) % 8] += Share * Run;
			}
		}
		const float Alpha = 1.f - FMath::Exp(-DeltaSeconds * 11.f);
		float Sum = 0.f, Long = 0.f, Legs = 0.f;
		for (int32 Clip = 0; Clip < NumClips; ++Clip)
		{
			Mood.Weight[Clip] += (Want[Clip] - Mood.Weight[Clip]) * Alpha;
			if (Mood.Weight[Clip] < 0.004f) { Mood.Weight[Clip] = 0.f; }
			Sum += Mood.Weight[Clip];
			if (Clip >= FirstStep && Clip < AfterSteps) { Long += GClips[Clip].Metres * Mood.Weight[Clip]; Legs += Mood.Weight[Clip]; }
		}
		if (Sum < 0.01f) { Mood.Weight[0] = 1.f; }
		if (Legs > 0.01f) { Mood.Phase = FMath::Frac(Mood.Phase + Metres * Legs / FMath::Max(0.2f, Long)); }
	}

	void Blend(const FMood& Mood, float Time, FPose& Out)
	{
		float Sum = 0.f;
		for (int32 Clip = 0; Clip < NumClips; ++Clip)
		{
			const float Weight = Mood.Weight[Clip];
			if (Weight <= 0.f) { continue; }
			const FClip& It = GClips[Clip];
			const float At = (Clip >= FirstStep && Clip < AfterSteps ? Mood.Phase : FMath::Frac(Time / It.Seconds)) * Looks;
			const FPose &A = It.Poses[static_cast<int32>(At) % Looks], &B = It.Poses[(static_cast<int32>(At) + 1) % Looks];
			const float Between = At - FMath::FloorToFloat(At);
			Sum += Weight;
			const float Share = Weight / Sum; // the first one takes all, each next one its part
			for (int32 Bone = 0; Bone < NumBones; ++Bone)
			{
				const FQuat4f Turn = FQuat4f::FastLerp(A.Turn[Bone], B.Turn[Bone], Between).GetNormalized();
				Out.Turn[Bone] = Share >= 1.f ? Turn : FQuat4f::FastLerp(Out.Turn[Bone], Turn, Share).GetNormalized();
			}
			const FVector3f Hips = FMath::Lerp(A.Hips, B.Hips, Between);
			Out.Hips = Share >= 1.f ? Hips : FMath::Lerp(Out.Hips, Hips, Share);
		}
	}
}
