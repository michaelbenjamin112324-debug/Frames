#include "BLBody.h"
#include "BLFall.h"
#include "BLGunFit.h"
#include "ChaosClothAsset/ClothAssetBase.h"
#include "ChaosClothAsset/ClothComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "ReferenceSkeleton.h"
#include "Misc/ScopeExit.h"
#include "Materials/MaterialInstanceDynamic.h"

static const TCHAR* GMen[] = { TEXT("Plated"), TEXT("Runner"), TEXT("Coat") };
/** Which joint carries a bone. Spine and neck lie between two of them: Share is how far along. */
struct FCarry { EBLBone By, Next; float Share; };
static FCarry Carrier(int32 Bone)
{
	using namespace BLWalk;
	if (Bone == Pelvis) { return { EBLBone::Hips, EBLBone::Hips, 0.f }; }
	if (Bone <= Spine3) { return { EBLBone::Hips, EBLBone::Chest, 0.25f * (Bone - Pelvis) }; }
	if (Bone == Neck1 || Bone == Neck2) { return { EBLBone::Chest, EBLBone::Head, Bone == Neck1 ? 0.35f : 0.7f }; }
	EBLBone By = EBLBone::Chest;
	if (Bone == Head) { By = EBLBone::Head; }
	else if (Bone == UpperL) { By = EBLBone::ArmL; }
	else if (Bone == UpperR) { By = EBLBone::ArmR; }
	else if (Bone >= LowerL && Bone < ClavR) { By = EBLBone::ForeL; }
	else if (Bone >= LowerR && Bone < ThighL) { By = EBLBone::ForeR; }
	else if (Bone == ThighL) { By = EBLBone::LegL; }
	else if (Bone == CalfL) { By = EBLBone::ShinL; }
	else if (Bone == FootL || Bone == BallL) { By = EBLBone::FootL; }
	else if (Bone == ThighR) { By = EBLBone::LegR; }
	else if (Bone == CalfR) { By = EBLBone::ShinR; }
	else if (Bone == FootR || Bone == BallR) { By = EBLBone::FootR; }
	return { By, By, 0.f };
}
/** The bone that sits on each joint, in the order of EBLBone; the gun has none. */
static const int32 GSits[] = { BLWalk::Pelvis, BLWalk::Spine4, BLWalk::Head, BLWalk::UpperR, BLWalk::LowerR, BLWalk::UpperL, BLWalk::LowerL, BLWalk::ThighR, BLWalk::CalfR, BLWalk::FootR, BLWalk::ThighL, BLWalk::CalfL, BLWalk::FootL, INDEX_NONE };
static_assert(UE_ARRAY_COUNT(GSits) == static_cast<int32>(EBLBone::Num));
static const FVector GHold(-12.0, 0.0, -6.6); // the grip, seen from the gun's own origin
static int32 Carried(int32 Kit) { return Kit == 0 ? 0 : Kit == 1 ? 2 : 4; } // assault rifle, SMG, marksman rifle

int32 UBLBody::ParentOf(int32 Bone)
{
	//                                     hips chest head armR foreR armL foreL legR shinR footR legL shinL footL gun
	static const int32 Parents[] = { INDEX_NONE,   0,   1,   1,    3,   1,    5,   0,    7,    8,   0,   10,   11,  1 };
	return Parents[Bone];
}

bool UBLBody::Build(const FBLUniform& InUniform, int32 InKit)
{
	AActor* Owner = GetOwner();
	if (!Owner || !Joints.IsEmpty() ) { return false; }
	USkeletalMesh* Mesh = BLLook::FindMan(GMen[InKit]);
	if (!Mesh || !BLWalk::Ready()) { return false; }
	Uniform = InUniform;
	Kit = InKit;
	const FReferenceSkeleton& Skeleton = Mesh->GetRefSkeleton();
	TArray<FTransform> Modelled;
	int32 Found = 0;
	for (int32 Index = 0; Index < Skeleton.GetNum(); ++Index)
	{
		const int32 Parent = Skeleton.GetParentIndex(Index);
		Modelled.Add(Parent == INDEX_NONE ? Skeleton.GetRefBonePose()[Index] : Skeleton.GetRefBonePose()[Index] * Modelled[Parent]);
		int32 Bone = BLWalk::NumBones - 1;
		while (Bone >= 0 && Skeleton.GetBoneName(Index) != BLWalk::NameOf(Bone)) { --Bone; }
		Bones.Add(Bone); // INDEX_NONE is -1
		Rest.Add(Bone < 0 ? Modelled[Index] : FTransform(Modelled[Index].GetRotation(), FVector::ZeroVector, Modelled[Index].GetScale3D()));
		if (Bone >= 0) { Home[Bone] = Modelled[Index].GetLocation(); ++Found; }
	}
	if (Found != BLWalk::NumBones) { UE_LOG(LogTemp, Warning, TEXT("BOTLOG soldier %s has %d of %d bones: an old model?"), GMen[Kit], Found, static_cast<int32>(BLWalk::NumBones)); Bones.Reset(); Rest.Reset(); return false; }
	for (const bool bLeft : { false, true }) // the middle of the palm: between wrist and knuckles, on the side where the fingers curl
	{
		const int32 Hand = bLeft ? BLWalk::HandL : BLWalk::HandR, First = Hand + 1;
		const FVector Long = Home[First + 6] - Home[Hand], Curl = Home[First + 8] - Home[First + 6];
		FVector Out = FVector::CrossProduct(Long, Home[First + 3] - Home[First + 12]).GetSafeNormal();
		if (FVector::DotProduct(Out, Curl) < 0.0) { Out = -Out; }
		Palm[bLeft] = Home[Hand] + Long * 0.85 + Out * 3.2;
	}
	for (int32 Bone = 0; Bone < static_cast<int32>(EBLBone::Num); ++Bone)
	{
		const int32 Parent = ParentOf(Bone);
		USceneComponent* Made = NewObject<USceneComponent>(Owner);
		Made->SetMobility(EComponentMobility::Movable);
		Made->SetupAttachment(Parent == INDEX_NONE ? static_cast<USceneComponent*>(this) : Joints[Parent].Get());
		Made->SetRelativeLocation((GSits[Bone] < 0 ? Palm[0] : Home[GSits[Bone]]) - (Parent == INDEX_NONE ? FVector::ZeroVector : Home[GSits[Parent]]));
		Made->RegisterComponent();
		Joints.Add(Made);
	}
	for (int32 Bone = 0; Bone < BLWalk::NumBones; ++Bone)
	{
		const FCarry Carry = Carrier(Bone);
		Hangs[0][Bone] = FTransform(Home[Bone] - Home[GSits[static_cast<int32>(Carry.By)]]);
		Hangs[1][Bone] = FTransform(Home[Bone] - Home[GSits[static_cast<int32>(Carry.Next)]]);
	}
	{
		BLWalk::FPose Standing;
		BLWalk::Blend(BLWalk::FMood(), 0.f, Standing);
		Wrist = FQuat(Standing.Turn[BLWalk::HandR] * BLWalk::Modelled(Kit == 1, BLWalk::HandR)).Inverse(); // he aims straight ahead there
	}
	Man = NewObject<UPoseableMeshComponent>(Owner);
	Man->SetMobility(EComponentMobility::Movable);
	Man->SetupAttachment(this);
	Man->SetSkinnedAssetAndUpdate(Mesh);
	Man->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Man->SetGenerateOverlapEvents(false);
	Man->SetCanEverAffectNavigation(false);
	Man->bAffectDynamicIndirectLighting = false;
	Man->PrimaryComponentTick.bStartWithTickEnabled = false; // Show() says when
	Man->BoundsScale = 1.4f; // arms and coat swing further than the pose he was modelled in
	Man->RegisterComponent();
	if (Kit == 2)
	{
		UChaosClothAssetBase* Cloth = LoadObject<UChaosClothAssetBase>(nullptr, TEXT("/Game/Cloth/CA_CoatSkirt.CA_CoatSkirt"), nullptr, LOAD_Quiet | LOAD_NoWarn);
		USkeletalMesh* Stiff = Cloth ? nullptr : BLLook::FindMan(TEXT("CoatSkirt"));
		if (Cloth)
		{
			UChaosClothComponent* Moving = NewObject<UChaosClothComponent>(Owner);
			Moving->SetAsset(Cloth);
			Skirt = Moving;
		}
		else if (Stiff)
		{
			USkeletalMeshComponent* Following = NewObject<USkeletalMeshComponent>(Owner);
			Following->SetSkeletalMeshAsset(Stiff);
			Skirt = Following;
		}
		static bool bCoatSaid = false;
		if (!bCoatSaid) { bCoatSaid = true; UE_LOG(LogTemp, Display, TEXT("BOTLOG coat: %s"), Cloth ? TEXT("cloth") : Stiff ? TEXT("stiff, run Tools\\frames cloth") : TEXT("none")); }
		if (Skirt)
		{
			Skirt->SetMobility(EComponentMobility::Movable);
			Skirt->SetupAttachment(Man);
			Skirt->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Skirt->SetGenerateOverlapEvents(false);
			Skirt->SetCanEverAffectNavigation(false);
			Skirt->bAffectDynamicIndirectLighting = false;
			Skirt->SetLeaderPoseComponent(Man);
			Skirt->RegisterComponent();
		}
	}
	static bool bSaid = false;
	if (!bSaid) { bSaid = true; UE_LOG(LogTemp, Display, TEXT("BOTLOG soldier %s: %d bones, %d simpler copies"), GMen[Kit], Skeleton.GetNum(), Man->GetNumLODs() - 1); }
	// His gun. Its grip (GHold, as in the player's hand) sits in the right palm
	const FBLGunFit& Fit = GGunFits[Carried(Kit)];
	if (UStaticMesh* Model = BLLook::FindMesh(FString::Printf(TEXT("SM_%s"), BLWeapons::Guns[Carried(Kit)].Model)))
	{
		const FBox Box = Model->GetBoundingBox();
		const double Scale = Fit.Length / FMath::Max(0.01, Box.GetSize().X);
		Gun = NewObject<UStaticMeshComponent>(Owner);
		Gun->SetMobility(EComponentMobility::Movable);
		BLLook::OnlyForShow(Gun, true);
		Gun->SetupAttachment(Joint(EBLBone::Gun));
		Gun->SetStaticMesh(Model);
		Gun->SetRelativeScale3D(FVector(Scale));
		Gun->SetRelativeLocation(-GHold + FVector(Fit.Back - Box.Min.X * Scale, -Box.GetCenter().Y * Scale, Fit.Bottom - Box.Min.Z * Scale));
		Gun->RegisterComponent();
	}
	Wear(Uniform);
	Show();
	return true;
}

void UBLBody::Show()
{
	if (!Man || Bones.IsEmpty() || Man->BoneSpaceTransforms.Num() != Bones.Num()) { return; }
	const FTransform Here(GetComponentQuat(), Joint(EBLBone::Hips)->GetComponentLocation() - GetComponentQuat().RotateVector(Home[BLWalk::Pelvis])); // goes along with a body that flies
	Man->SetWorldTransform(Here);
	FTransform Carry[static_cast<int32>(EBLBone::Num)];
	for (int32 Bone = 0; Bone < Joints.Num(); ++Bone) { Carry[Bone] = Joints[Bone]->GetComponentTransform().GetRelativeTransform(Here); }
	TArray<FTransform, TInlineAllocator<64>> Now;
	const FReferenceSkeleton& Skeleton = Man->GetSkinnedAsset()->GetRefSkeleton();
	for (int32 Index = 0; Index < Bones.Num(); ++Index)
	{
		const int32 Parent = Skeleton.GetParentIndex(Index), Bone = Bones[Index];
		if (Bone < 0) { Now.Add(Rest[Index]); }
		else
		{
			const FCarry By = Carrier(Bone);
			FTransform At = Hangs[0][Bone] * Carry[static_cast<int32>(By.By)];
			if (By.Share > 0.f) { const FTransform Above = Hangs[1][Bone] * Carry[static_cast<int32>(By.Next)]; At.BlendWith(Above, By.Share); }
			Now.Add(Rest[Index] * At);
		}
		Man->BoneSpaceTransforms[Index] = Parent == INDEX_NONE ? Now[Index] : Now[Index].GetRelativeTransform(Now[Parent]);
	}
	Man->RefreshBoneTransforms();
}

void UBLBody::Wear(const FBLUniform& InUniform)
{
	Uniform = InUniform;
	Paints.Reset();
	if (UMaterialInstanceDynamic* Mat = Man ? BLLook::PaintMan(Man, GMen[Kit], Uniform) : nullptr) { Paints.Add(Mat); if (Skirt) { Skirt->SetMaterial(0, Mat); } }
	if (Gun)
	{
		FBLUniform Dark = Uniform;
		Dark.Glow = Uniform.Glow * 0.5f;
		if (UMaterialInstanceDynamic* Mat = BLLook::PaintMan(Gun, *Gun->GetStaticMesh()->GetName().RightChop(3), Dark)) { Paints.Add(Mat); }
	}
}

void UBLBody::Reach(TStaticArray<FTransform, BLWalk::NumBones>& All, const FTransform& Grip) const
{
	using namespace BLWalk;
	const FBLGunFit& Fit = GGunFits[Carried(Kit)];
	const FQuat Hand = All[HandL].GetRotation();
	const FVector Goal = Grip.TransformPositionNoScale(FVector(Fit.GripX, 0.0, Fit.Under - 1.0) - GHold) - Hand.RotateVector(Palm[1] - Home[HandL]);
	const FVector Shoulder = All[UpperL].GetLocation(), Elbow = All[LowerL].GetLocation(), Was = All[HandL].GetLocation();
	const double Upper = FVector::Dist(Shoulder, Elbow), Lower = FVector::Dist(Elbow, Was);
	const FVector Way = (Goal - Shoulder).GetSafeNormal();
	const double Far = FMath::Clamp(FVector::Dist(Goal, Shoulder), FMath::Abs(Upper - Lower) + 3.0, (Upper + Lower) * 0.995);
	FVector Bend = FVector::VectorPlaneProject(Elbow - Shoulder, Way).GetSafeNormal();
	if (Bend.IsNearlyZero()) { Bend = FVector(0, -0.5, -0.85); }
	const double Cos = FMath::Clamp((Upper * Upper + Far * Far - Lower * Lower) / (2.0 * Upper * Far), -1.0, 1.0);
	const FVector Bent = Shoulder + Way * (Upper * Cos) + Bend * (Upper * FMath::Sqrt(1.0 - Cos * Cos)), There = Shoulder + Way * Far;
	All[UpperL].SetRotation(FQuat::FindBetweenVectors(Elbow - Shoulder, Bent - Shoulder) * All[UpperL].GetRotation());
	All[LowerL] = FTransform(FQuat::FindBetweenVectors(Was - Elbow, There - Bent) * All[LowerL].GetRotation(), Bent);
	const FVector Moved = There - Was;
	for (int32 Bone = HandL; Bone < ClavR; ++Bone) { All[Bone].AddToTranslation(Moved); }
}

void UBLBody::Pose(const FBLStance& S)
{
	using namespace BLWalk;
	if (Joints.IsEmpty()) { return; }
	ON_SCOPE_EXIT { Show(); };
	const float DeltaSeconds = FMath::Min(GetWorld()->GetDeltaSeconds(), 0.05f);
	Swing(DeltaSeconds);
	const float Stood = static_cast<float>(GetWorld()->GetTimeSeconds() - RoseAt) / BLFall::RiseTime; // 0 on the floor, 1 on his feet
	const bool bRising = IsRising();
	Duck = bRising ? BLFall::Duck * (1.0 - BLFall::Smooth(0.45f, 1.f, Stood)) : 0.0;
	Advance(Mood, S.Speed, S.Way, FMath::Clamp(S.Stride - Walked, 0.f, 1.5f), S.bAir, DeltaSeconds);
	Walked = S.Stride;
	FPose Now;
	Blend(Mood, S.Time, Now);

	// From the animation's turns to where every bone is, seen from between his feet
	const double Lean = -Duck * 0.016 + Jolt.X; // gets up with his chest forward
	TStaticArray<FTransform, NumBones> All;
	for (int32 Bone = 0; Bone < NumBones; ++Bone)
	{
		FQuat Turn(Now.Turn[Bone] * Modelled(Kit == 1, Bone));
		const double Share = Bone == Spine2 ? 0.25 : Bone == Spine3 ? 0.5 : Bone == Spine4 ? 0.75 : Bone >= Spine5 && Bone < ThighL ? 1.0 : 0.0; // the back bends, arms and head go along
		if (Share > 0.0)
		{
			const double Head01 = Bone >= Neck1 && Bone <= Head ? 0.3 : 1.0; // his eyes stay on you
			Turn = FQuat(FVector::RightVector, Share * (Lean - S.Aim) * Head01) * FQuat(FVector::ForwardVector, -Share * Jolt.Y * Head01) * Turn;
		}
		const int32 Parent = BLWalk::ParentOf(Bone);
		const FVector At = Parent == INDEX_NONE ? Home[Pelvis] + FVector(Now.Hips) * (Home[Pelvis].Z / 95.9) : All[Parent].GetLocation() + All[Parent].GetRotation().RotateVector(Home[Bone] - Home[Parent]);
		All[Bone] = FTransform(Turn, At);
	}
	const FQuat Hand = All[HandR].GetRotation();
	const FTransform Grip(Hand * Wrist, All[HandR].GetLocation() + Hand.RotateVector(Palm[0] - Home[HandR]));
	if (Gun) { Reach(All, Grip); }
	const auto Place = [&](int32 Bone) { return GSits[Bone] < 0 ? Grip : All[GSits[Bone]]; };
	for (int32 Bone = 0; Bone < Joints.Num(); ++Bone)
	{
		const int32 Parent = ParentOf(Bone);
		const FTransform Mine = Parent == INDEX_NONE ? Place(Bone) : Place(Bone).GetRelativeTransform(Place(Parent));
		Joints[Bone]->SetRelativeLocationAndRotation(Mine.GetLocation(), Mine.GetRotation());
	}
	for (int32 Bone = 0; Bone < NumBones; ++Bone)
	{
		const FCarry Carry = Carrier(Bone);
		Hangs[0][Bone] = All[Bone].GetRelativeTransform(Place(static_cast<int32>(Carry.By)));
		if (Carry.Share > 0.f) { Hangs[1][Bone] = All[Bone].GetRelativeTransform(Place(static_cast<int32>(Carry.Next))); }
	}
	Plant(DeltaSeconds, S.bGround);
	if (!bRising) { return; }
	TArray<FTransform, TInlineAllocator<16>> Goal;
	for (const USceneComponent* One : Joints) { Goal.Add(One->GetComponentTransform()); }
	for (int32 Bone = 0; Bone < Joints.Num(); ++Bone) // legs under him first, then the chest, head and arms
	{
		const bool bLow = Bone == 0 || (Bone >= static_cast<int32>(EBLBone::LegR) && Bone <= static_cast<int32>(EBLBone::FootL));
		const float Alpha = bLow ? BLFall::Smooth(0.f, 0.6f, Stood) : BLFall::Smooth(0.1f, 0.8f, Stood);
		if (Bone == 0) { Joints[Bone]->SetWorldLocation(FMath::Lerp(Lain[Bone].GetLocation(), Goal[Bone].GetLocation(), Alpha)); }
		Joints[Bone]->SetWorldRotation(FQuat::Slerp(Lain[Bone].GetRotation(), Goal[Bone].GetRotation(), Alpha));
	}
}

void UBLBody::RiseFrom(const UBLBody* Lying)
{
	if (!Lying || Joints.Num() != Lying->Joints.Num()) { return; }
	Lain.Reset();
	for (const USceneComponent* One : Lying->Joints) { Lain.Add(One->GetComponentTransform()); }
	RoseAt = GetWorld()->GetTimeSeconds();
	Jolt = JoltSpeed = FVector::ZeroVector;
}

bool UBLBody::IsRising() const { return !Lain.IsEmpty() && GetWorld()->GetTimeSeconds() - RoseAt < BLFall::RiseTime; }

void UBLBody::Hit(const FVector& Blow)
{
	const FVector Local = GetComponentTransform().InverseTransformVectorNoScale(Blow);
	JoltSpeed = (JoltSpeed + FVector(Local.X, Local.Y, 0.0)).GetClampedToMaxSize(9.0);
}

void UBLBody::Swing(float DeltaSeconds)
{
	if (Jolt.IsNearlyZero(0.001) && JoltSpeed.IsNearlyZero(0.01)) { return; }
	JoltSpeed += (Jolt * -150.0 - JoltSpeed * 15.0) * DeltaSeconds;
	Jolt = (Jolt + JoltSpeed * DeltaSeconds).GetClampedToMaxSize(0.6);
}

void UBLBody::Plant(float DeltaSeconds, bool bGround)
{
	static const EBLBone Legs[2][3] = { { EBLBone::LegR, EBLBone::ShinR, EBLBone::FootR }, { EBLBone::LegL, EBLBone::ShinL, EBLBone::FootL } };
	const FVector Up = FVector::UpVector, Base = GetComponentLocation();
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(BLFeet), false, GetOwner());
	for (int32 Side = 0; Side < 2; ++Side)
	{
		double Want = 0.0;
		FVector Tilt = Up;
		if (bGround)
		{
			const FVector Foot = Joint(Legs[Side][2])->GetComponentLocation();
			FHitResult Floor;
			if (GetWorld()->LineTraceSingleByObjectType(Floor, FVector(Foot.X, Foot.Y, Base.Z + 50.0), FVector(Foot.X, Foot.Y, Base.Z - 36.0), FCollisionObjectQueryParams(ECC_WorldStatic), Params)
				&& !Floor.bStartPenetrating && Floor.ImpactNormal.Z > 0.6)
			{
				Want = Floor.ImpactPoint.Z - Base.Z;
				Tilt = Floor.ImpactNormal;
			}
		}
		Rise[Side] = FMath::FInterpTo(Rise[Side], Want, static_cast<double>(DeltaSeconds), 16.0);
		Slope[Side] = FMath::VInterpTo(Slope[Side], Tilt, DeltaSeconds, 14.f).GetSafeNormal();
	}
	Sink = FMath::FInterpTo(Sink, FMath::Min3(0.0, Rise[0], Rise[1]), static_cast<double>(DeltaSeconds), 12.0);
	if (Duck <= 0.0 && FMath::Abs(Rise[0]) + FMath::Abs(Rise[1]) < 0.4 && Slope[0].Z + Slope[1].Z > 1.9995) { return; } // level floor: the walk is right as it is

	FVector Ankle[2];
	for (int32 Side = 0; Side < 2; ++Side) { Ankle[Side] = Joint(Legs[Side][2])->GetComponentLocation() + Up * Rise[Side]; }
	Joint(EBLBone::Hips)->AddRelativeLocation(FVector(0.0, 0.0, Sink - Duck));
	for (int32 Side = 0; Side < 2; ++Side)
	{
		USceneComponent *Thigh = Joint(Legs[Side][0]), *Shin = Joint(Legs[Side][1]), *Sole = Joint(Legs[Side][2]);
		const FQuat Flat = Sole->GetComponentQuat();
		const FVector Hip = Thigh->GetComponentLocation(), Knee = Shin->GetComponentLocation();
		const double Upper = FVector::Dist(Hip, Knee), Lower = FVector::Dist(Knee, Sole->GetComponentLocation());
		const FVector Way = (Ankle[Side] - Hip).GetSafeNormal();
		const double Far = FMath::Clamp(FVector::Dist(Ankle[Side], Hip), FMath::Abs(Upper - Lower) + 4.0, (Upper + Lower) * 0.998);
		FVector Bend = FVector::VectorPlaneProject(Knee - Hip, Way).GetSafeNormal(); // the knee keeps pointing where the walk had it
		if (Bend.IsNearlyZero() || FVector::DotProduct(Bend, GetForwardVector()) < 0.0) { Bend = FVector::VectorPlaneProject(GetForwardVector(), Way).GetSafeNormal(); }
		const double Cos = FMath::Clamp((Upper * Upper + Far * Far - Lower * Lower) / (2.0 * Upper * Far), -1.0, 1.0);
		const FVector Bent = Hip + Way * (Upper * Cos) + Bend * (Upper * FMath::Sqrt(1.0 - Cos * Cos));
		Thigh->SetWorldRotation(FQuat::FindBetweenVectors(Knee - Hip, Bent - Hip) * Thigh->GetComponentQuat());
		const FVector Now = Shin->GetComponentLocation();
		Shin->SetWorldRotation(FQuat::FindBetweenVectors(Sole->GetComponentLocation() - Now, Hip + Way * Far - Now) * Shin->GetComponentQuat());
		Sole->SetWorldRotation(FQuat::FindBetweenNormals(Up, Slope[Side]) * Flat);
	}
}

void UBLBody::CopyPose(const UBLBody* Other)
{
	if (!Other || Joints.Num() != Other->Joints.Num()) { return; }
	SetWorldTransform(Other->GetComponentTransform());
	for (int32 Bone = 0; Bone < Joints.Num(); ++Bone) { Joints[Bone]->SetRelativeTransform(Other->Joints[Bone]->GetRelativeTransform()); }
	FMemory::Memcpy(Hangs, Other->Hangs, sizeof(Hangs));
	Show();
}

void UBLBody::SetGone(float Value)
{
	if (FMath::IsNearlyEqual(Value, Gone, 0.004f) && (Value > 0.f) == (Gone > 0.f)) { return; }
	Gone = Value;
	for (UMaterialInstanceDynamic* Mat : Paints) { Mat->SetScalarParameterValue(TEXT("Gone"), Gone); }
}
