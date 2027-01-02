#include "BLHands.h"
#include "BLBody.h"
#include "Components/PoseableMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Actor.h"
#include "ReferenceSkeleton.h"

using namespace BLWalk;
// Shoulders as the camera sees them: a little lower than they are, so that sleeves do not hang before his eyes
static const FVector GShoulder[2] = { FVector(-12, 22, -33), FVector(-6, -17, -36) };
static const FVector GElbow[2] = { FVector(-0.25, 0.55, -0.80), FVector(-0.20, -0.60, -0.78) }; // where they point

bool UBLHands::Build()
{
	if (IsBuilt()) { return true; }
	USkeletalMesh* Mesh[2] = { BLLook::FindMan(TEXT("HandR")), BLLook::FindMan(TEXT("HandL")) };
	if (!Mesh[0] || !Mesh[1] || !Ready()) { return false; }
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const FReferenceSkeleton& Skeleton = Mesh[Side]->GetRefSkeleton();
		TArray<FTransform> Modelled;
		for (int32 Index = 0; Index < Skeleton.GetNum(); ++Index)
		{
			const int32 Parent = Skeleton.GetParentIndex(Index);
			Modelled.Add(Parent == INDEX_NONE ? Skeleton.GetRefBonePose()[Index] : Skeleton.GetRefBonePose()[Index] * Modelled[Parent]);
			int32 Bone = NumBones - 1;
			while (Bone >= 0 && Skeleton.GetBoneName(Index) != NameOf(Bone)) { --Bone; }
			Bones[Side].Add(Bone);
			Rest[Side].Add(Bone < 0 ? Modelled[Index] : FTransform(Modelled[Index].GetRotation(), FVector::ZeroVector, Modelled[Index].GetScale3D()));
			if (Bone >= 0) { Home[Bone] = Modelled[Index].GetLocation(); }
		}
	}
	for (int32 Side = 0; Side < 2; ++Side) { Palm[Side] = UBLBody::MiddleOfPalm(Home, Side == 1); }
	FPose Aiming;
	Blend(FMood(), 0.f, Aiming);
	Wrist = FQuat(Aiming.Turn[HandR] * Modelled(0, HandR)).Inverse();
	Stand(Aiming, Calm, CalmGrip);
	for (int32 Side = 0; Side < 2; ++Side)
	{
		UPoseableMeshComponent* Made = NewObject<UPoseableMeshComponent>(GetOwner());
		Made->SetMobility(EComponentMobility::Movable);
		Made->SetupAttachment(this);
		Made->SetSkinnedAssetAndUpdate(Mesh[Side]);
		Made->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Made->SetGenerateOverlapEvents(false);
		Made->SetCanEverAffectNavigation(false);
		Made->SetCastShadow(false);
		Made->SetReceivesDecals(false);
		Made->bAffectDynamicIndirectLighting = false;
		Made->PrimaryComponentTick.bStartWithTickEnabled = false;
		Made->BoundsScale = 4.f; // always in front of his eyes
		Made->RegisterComponent();
		Arm[Side] = Made;
	}
	return true;
}

void UBLHands::Wear(const FBLUniform& OnRight, const FBLUniform& OnLeft)
{
	if (!IsBuilt()) { return; }
	BLLook::PaintMan(Arm[0], TEXT("HandR"), OnRight);
	BLLook::PaintMan(Arm[1], TEXT("HandL"), OnLeft);
}

void UBLHands::Stand(const FPose& Pose, TStaticArray<FTransform, NumBones>& All, FTransform& Grip) const
{
	for (int32 Bone = 0; Bone < ThighL; ++Bone)
	{
		const int32 Parent = BLWalk::ParentOf(Bone);
		const FVector At = Parent == INDEX_NONE ? Home[Pelvis] + FVector(Pose.Hips) : All[Parent].GetLocation() + All[Parent].GetRotation().RotateVector(Home[Bone] - Home[Parent]);
		All[Bone] = FTransform(FQuat(Pose.Turn[Bone] * Modelled(0, Bone)), At);
	}
	const FQuat Hand = All[HandR].GetRotation();
	Grip = FTransform(Hand * Wrist, All[HandR].GetLocation() + Hand.RotateVector(Palm[0] - Home[HandR]));
}

// When the hand of Epic's animation MM_Rifle_Reload does what, as parts of the whole
static constexpr float Grabs = 0.12f, LetsGo = 0.27f, Takes = 0.31f, Seats = 0.48f;

/** How far the left hand is moved over for this gun: fully at the fore-end, not at all once it has left it. */
static FTransform Shifted(const FTransform& Moved, const FTransform& Resting, const FVector& Off)
{
	const double Away = FMath::SmoothStep(3.0, 16.0, FVector::Dist(Moved.GetLocation(), Resting.GetLocation()));
	return FTransform(Moved.GetRotation(), Moved.GetLocation() + Off * (1.0 - Away));
}

FTransform UBLHands::LeftAt(float Reload) const
{
	FPose Moving;
	TStaticArray<FTransform, NumBones> All;
	FTransform Grip;
	if (!Act(EAct::Reload, Reload, Moving)) { return FTransform::Identity; }
	Stand(Moving, All, Grip);
	const FTransform Resting = Calm[HandL].GetRelativeTransform(CalmGrip);
	return Shifted(All[HandL].GetRelativeTransform(Grip), Resting, Left - UBLBody::GripAt() - Resting.TransformPositionNoScale(Palm[1] - Home[HandL])) * FTransform(UBLBody::GripAt());
}

UBLHands::EMagazine UBLHands::Magazine(float Reload, FTransform& OutMoved) const
{
	if (!IsBuilt() || Reload < Grabs || Reload >= Seats) { return EMagazine::InGun; }
	if (Reload >= LetsGo && Reload < Takes) { return EMagazine::Away; }
	OutMoved = FTransform::Identity.GetRelativeTransform(LeftAt(Reload < LetsGo ? Grabs : Seats)) * LeftAt(Reload);
	return EMagazine::InHand;
}

void UBLHands::Pose(const FTransform& Gun, float Reload, float DeltaSeconds)
{
	if (!IsBuilt()) { return; }
	if (Reload >= 0.f) { Part = Reload; }
	const float Want = Reload >= 0.f && Reload < 0.94f ? 1.f : 0.f;
	Busy += (Want - Busy) * (1.f - FMath::Exp(-DeltaSeconds * 16.f));
	if (Busy < 0.003f) { Busy = 0.f; }

	Clings += ((bClings && Busy < 0.3f ? 1.f : 0.f) - Clings) * (1.f - FMath::Exp(-DeltaSeconds * 18.f));
	if (Clings < 0.003f) { Clings = 0.f; }

	TStaticArray<FTransform, NumBones> Doing = Calm;
	FTransform DoingGrip = CalmGrip;
	FPose Moving;
	if (Busy > 0.f && Act(EAct::Reload, Part, Moving)) { Stand(Moving, Doing, DoingGrip); }

	const FTransform Grip = FTransform(UBLBody::GripAt()) * Gun; // the middle of the right palm, turned like the gun
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const int32 Clav = Side ? ClavL : ClavR, Upper = Clav + 1, Lower = Clav + 2, Hand = Clav + 3, After = Hand + 16;
		// The hand, seen from the gun. The right one never lets go; the left one rests where this gun wants it
		FTransform Held = Calm[Hand].GetRelativeTransform(CalmGrip);
		if (Side)
		{
			const FVector Middle = Held.TransformPositionNoScale(Palm[1] - Home[HandL]);
			const FVector Off = Left - UBLBody::GripAt() - Middle;
			if (Busy > 0.f)
			{
				const FTransform Moved = Doing[Hand].GetRelativeTransform(DoingGrip);
				const FTransform Goes = Shifted(Moved, Held, Off);
				Held.AddToTranslation(Off);
				Held.BlendWith(Goes, Busy);
			}
			else { Held.AddToTranslation(Off); }
		}
		FTransform At = Held * Grip;
		if (Side && Clings > 0.f) // flat against the wall, fingers up
		{
			const FVector Long = Home[Hand + 7] - Home[Hand], Face = Palm[1] - Home[Hand] - Long * 0.85;
			const FQuat Was = FRotationMatrix::MakeFromXZ(Long, Face).ToQuat(), Goes = FRotationMatrix::MakeFromXZ(WallUp, -WallOut).ToQuat();
			const FQuat Turn = Goes * Was.Inverse();
			At.BlendWith(FTransform(Turn, WallPoint + WallOut * 1.5 - Turn.RotateVector(Palm[1] - Home[Hand])), Clings);
		}

		// The arm: as long as it is, the shoulder comes along when the gun is too far out
		const double One = FVector::Dist(Home[Upper], Home[Lower]), Two = FVector::Dist(Home[Lower], Home[Hand]);
		FVector Shoulder = GShoulder[Side];
		const FVector To = At.GetLocation() - Shoulder;
		const double Far = FMath::Clamp(To.Size(), FMath::Abs(One - Two) + 6.0, (One + Two) * (Side ? 0.84 : 0.94)); // a bent elbow, not a pole
		const FVector Way = To.GetSafeNormal();
		Shoulder = At.GetLocation() - Way * Far;
		const FVector Bend = FVector::VectorPlaneProject(GElbow[Side], Way).GetSafeNormal();
		const double Cos = FMath::Clamp((One * One + Far * Far - Two * Two) / (2.0 * One * Far), -1.0, 1.0);
		const FVector Elbow = Shoulder + Way * (One * Cos) + Bend * (One * FMath::Sqrt(1.0 - Cos * Cos));

		TStaticArray<FTransform, NumBones> Now;
		Now[Hand] = At;
		const auto Turned = [&](int32 Bone, int32 Next, const FVector& Along) // as it sits on the hand in the animation, then turned to where it has to go
		{
			const FQuat Was = At.GetRotation() * (Calm[Hand].GetRotation().Inverse() * Calm[Bone].GetRotation());
			return FQuat::FindBetweenVectors(Was.RotateVector(Home[Next] - Home[Bone]), Along) * Was;
		};
		Now[Lower] = FTransform(Turned(Lower, Hand, At.GetLocation() - Elbow), Elbow);
		Now[Upper] = FTransform(Turned(Upper, Lower, Elbow - Shoulder), Shoulder);
		for (int32 Bone = Hand + 1; Bone < After; ++Bone)
		{
			FTransform Finger = Calm[Bone].GetRelativeTransform(Calm[Hand]);
			if (Busy > 0.f) { Finger.BlendWith(Doing[Bone].GetRelativeTransform(Doing[Hand]), Busy); }
			Now[Bone] = Finger * At;
		}
		for (int32 Bone = 0; Bone < NumBones; ++Bone) { if (Bone < Upper || Bone >= After) { Now[Bone] = FTransform(Home[Bone] - Home[Upper]) * Now[Upper]; } } // the rest of him goes with the shoulder: nothing of it is there to see

		UPoseableMeshComponent* Mesh = Arm[Side];
		const FReferenceSkeleton& Skeleton = Mesh->GetSkinnedAsset()->GetRefSkeleton();
		if (Mesh->BoneSpaceTransforms.Num() != Bones[Side].Num()) { continue; }
		TArray<FTransform, TInlineAllocator<64>> Set;
		for (int32 Index = 0; Index < Bones[Side].Num(); ++Index)
		{
			const int32 Parent = Skeleton.GetParentIndex(Index), Bone = Bones[Side][Index];
			Set.Add(Bone < 0 ? Rest[Side][Index] : Rest[Side][Index] * Now[Bone]);
			Mesh->BoneSpaceTransforms[Index] = Parent == INDEX_NONE ? Set[Index] : Set[Index].GetRelativeTransform(Set[Parent]);
		}
		Mesh->RefreshBoneTransforms();
	}
}
